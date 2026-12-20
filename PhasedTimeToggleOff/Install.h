#pragma once
#include <cstdint>

namespace ptto {
// Compare the aligned CALL plus three unchanged bytes as one unit. Never overwrite a competing hook.
constexpr std::uint64_t original = 0x74C084006CDBC3E8ULL;
constexpr std::uint64_t redirected(std::int32_t displacement) noexcept {
    return (original & 0xFFFFFF00000000FFULL) |
        (static_cast<std::uint64_t>(static_cast<std::uint32_t>(displacement)) << 8);
}

enum class State { skipped, passed, failed };
struct Report {
    State protect{}, write{}, flush{}, restore{}, verify{}, rollback{}, recoveryFlush{}, recoveryRestore{};
    bool installed{}, keepLoaded{};
};

template<class Site>
Report install(Site& code, std::uint64_t replacement) noexcept {
    Report r;
    const auto result = [](bool ok) { return ok ? State::passed : State::failed; };
    r.protect = result(code.open());
    if (r.protect == State::failed) return r;
    r.write = result(code.replace(original, replacement));
    if (r.write == State::passed) {
        r.flush = result(code.flush());
        r.verify = result(code.read() == replacement);
        if (r.flush == State::passed && r.verify == State::passed) {
            r.restore = result(code.close());
            if (r.restore == State::passed) {
                r.installed = r.keepLoaded = true;
                return r;
            }
        }
        // The page is still writable. Roll back only bytes we still own.
        r.rollback = result(code.replace(replacement, original));
        if (r.rollback == State::passed) r.recoveryFlush = result(code.flush());
        r.keepLoaded = r.rollback != State::passed || r.recoveryFlush != State::passed ||
                       code.read() != original;
    }
    if (r.restore == State::skipped) r.restore = result(code.close());
    if (r.restore == State::failed) r.recoveryRestore = result(code.close());
    return r;
}
}
