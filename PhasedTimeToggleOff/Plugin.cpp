#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include "PluginAPI.h"
#include "Install.h"
#include "Runtime.h"
#pragma comment(lib, "bcrypt.lib")

namespace ptto {
namespace {
struct Log {
    HANDLE file = INVALID_HANDLE_VALUE;
    Log() noexcept {
        wchar_t path[MAX_PATH]{};
        const auto n = GetEnvironmentVariableW(L"LOCALAPPDATA", path, MAX_PATH);
        if (n && n < MAX_PATH && !wcscat_s(path, L"\\Starfield\\PhasedTimeToggleOff.log"))
            file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
                               FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    }
    void line(const char* text) const noexcept {
        DWORD written{};
        const auto size = static_cast<DWORD>(std::strlen(text));
        if (file == INVALID_HANDLE_VALUE || !WriteFile(file, text, size, &written, nullptr) ||
            written != size || !FlushFileBuffers(file)) OutputDebugStringA(text);
    }
    ~Log() { if (file != INVALID_HANDLE_VALUE) CloseHandle(file); }
};

bool hostMatches() noexcept {
    constexpr std::array<unsigned char, 32> expected{
        0x7E,0x9A,0xDB,0x14,0x14,0xA8,0xE1,0xB3,0x25,0xE5,0xE1,0xF0,0x97,0xB9,0xB1,0x7B,
        0x78,0xDE,0xB7,0xEE,0xBE,0xDA,0x37,0xA3,0x33,0x35,0x1A,0x43,0xA6,0x0F,0x9D,0x28};
    wchar_t path[32768];
    const auto n = GetModuleFileNameW(nullptr, path, 32768);
    if (!n || n >= 32768) return false;
    const auto file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    const auto mapping = GetFileSizeEx(file, &size) && size.QuadPart == 102476200 ?
        CreateFileMappingW(file, nullptr, PAGE_READONLY, 0, 0, nullptr) : nullptr;
    CloseHandle(file);
    if (!mapping) return false;
    auto data = static_cast<PUCHAR>(MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0));
    CloseHandle(mapping);
    if (!data) return false;
    std::array<unsigned char, 32> digest{};
    const auto status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0, data,
                                   size.LowPart, digest.data(), 32);
    UnmapViewOfFile(data);
    return status == 0 && digest == expected;
}

struct CallSite {
    DWORD prior{}, errors[5]{};
    unsigned failures{};
    bool record(BOOL ok) noexcept {
        if (!ok && failures < 5) errors[failures++] = GetLastError();
        return ok != FALSE;
    }
    bool open() noexcept {
        return record(VirtualProtect(image + site, 8, PAGE_EXECUTE_READWRITE, &prior));
    }
    bool close() noexcept {
        DWORD ignored{};
        return record(VirtualProtect(image + site, 8, prior, &ignored));
    }
    bool flush() noexcept { return record(FlushInstructionCache(GetCurrentProcess(), image + site, 8)); }
    std::uint64_t read() const noexcept {
        std::uint64_t bytes{};
        std::memcpy(&bytes, image + site, 8);
        return bytes;
    }
    bool replace(std::uint64_t from, std::uint64_t to) noexcept {
        static_assert(site % 8 == 0);
        return static_cast<std::uint64_t>(InterlockedCompareExchange64(
            reinterpret_cast<volatile LONG64*>(image + site),
            static_cast<LONG64>(to), static_cast<LONG64>(from))) == from;
    }
};

bool load(const SFSEInterface* api) noexcept {
    Log log;
    char text[512]{};
    sprintf_s(text, "PTTO schema=1 build=1 pid=%lu tick=%llu entry game=%08X sfse=%08X interface=%u expected=01100F40/00020150/1\n",
        GetCurrentProcessId(), GetTickCount64(), api ? api->runtimeVersion : 0u,
        api ? api->sfseVersion : 0u, api ? api->interfaceVersion : 0u);
    log.line(text);
    if (!api || api->interfaceVersion != SFSEInterface::kInterfaceVersion ||
        api->runtimeVersion != runtime || api->sfseVersion != extender ||
        !api->QueryInterface || !api->GetPluginHandle) {
        log.line("refused: unsupported game or SFSE API, no hook\n");
        return false;
    }
    image = reinterpret_cast<std::byte*>(GetModuleHandleW(nullptr));
    if (!image || !hostMatches()) {
        log.line("refused: verify Steam 1.16.244.0 executable identity and read access, no hook\n");
        return false;
    }
    struct Entry { std::size_t rva; std::uint32_t bytes; };
    constexpr Entry entries[]{
        {postEvent,0x245C8948}, {postEvent + 4,0x6C894808},
        {eligibility,0x28EC8348}, {targetGetter,0x8D48D233}, {listGetter,0x50898B48},
        {lockList,0x245C8948}, {unlockList,0x04C18348}, {resolveHandle,0x49DC8B4C},
        {releaseRef,0x245C8948}, {dispelSpell,0x4DDC8B4C}
    };
    for (const auto& entry : entries) {
        if (std::memcmp(image + entry.rva, &entry.bytes, 4)) {
            sprintf_s(text, "refused: native entry changed at RVA %zX, no hook\n", entry.rva);
            log.line(text);
            return false;
        }
    }
    CallSite code;
    if (code.read() != original) {
        log.line("refused: Power eligibility call changed at 12BE6D8, check competing plugins\n");
        return false;
    }
    const auto pool = static_cast<const SFSETrampolineInterface*>(api->QueryInterface(kInterface_Trampoline));
    const auto handle = api->GetPluginHandle();
    if (!pool || pool->interfaceVersion != SFSETrampolineInterface::kInterfaceVersion ||
        !pool->AllocateFromBranchPool || handle == kPluginHandle_Invalid) {
        log.line("refused: SFSE branch service or plugin handle unavailable, no hook\n");
        return false;
    }
    // SFSE owns this relay for the process lifetime.
    unsigned char jump[14]{0xFF, 0x25};
    const auto destination = &checkPower;
    std::memcpy(jump + 6, &destination, sizeof destination);
    auto relay = pool->AllocateFromBranchPool(handle, sizeof jump);
    const auto delta = reinterpret_cast<std::intptr_t>(relay) -
                       reinterpret_cast<std::intptr_t>(image + site + 5);
    if (!relay || delta < INT32_MIN || delta > INT32_MAX) {
        log.line("refused: no reachable SFSE branch allocation, no hook\n");
        return false;
    }
    std::memcpy(relay, jump, sizeof jump);
    if (!FlushInstructionCache(GetCurrentProcess(), relay, sizeof jump)) {
        const DWORD error = GetLastError();
        sprintf_s(text, "refused: relay written, cache flush failed win32=%lu, no hook\n", error);
        log.line(text);
        return false;
    }
    const auto r = install(code, redirected(static_cast<std::int32_t>(delta)));
    active.store(r.installed);
    sprintf_s(text, "%s site=12BE6D8 relay=written prior=%lu 0=skipped 1=pass 2=fail protect=%d write=%d flush=%d verify=%d restore=%d rollback=%d recoveryFlush=%d recoveryRestore=%d retained=%d win32=%lu,%lu,%lu,%lu,%lu\n",
        r.installed ? "active" : (r.keepLoaded || (r.restore == State::failed && r.recoveryRestore != State::passed)
            ? "unsafe: exit without saving" : "refused: inspect hook conflict or OS errors"),
        code.prior, int(r.protect), int(r.write), int(r.flush), int(r.verify), int(r.restore),
        int(r.rollback), int(r.recoveryFlush), int(r.recoveryRestore), int(r.keepLoaded),
        code.errors[0], code.errors[1], code.errors[2], code.errors[3], code.errors[4]);
    log.line(text);
    // Never let SFSE unload code while a reachable branch could still refer to it.
    return r.keepLoaded;
}
}
}

extern "C" {
__declspec(dllexport) SFSEPluginVersionData SFSEPlugin_Version{
    SFSEPluginVersionData::kVersion, 1, "Phased Time Toggle Off", "RubixRevenge",
    0, SFSEPluginVersionData::kStructureIndependence_1_14_70_Layout, {ptto::runtime}, ptto::extender, 0, 0
};
__declspec(dllexport) bool SFSEPlugin_Load(const SFSEInterface* api) { return ptto::load(api); }
}
