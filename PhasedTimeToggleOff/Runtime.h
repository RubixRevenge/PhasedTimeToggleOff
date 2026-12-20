#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace ptto {
inline std::byte* image{};
inline std::atomic_bool active{false};
constexpr std::uint32_t runtime = 0x01100F40, extender = 0x00020150;
constexpr std::size_t postEvent = 0x2CD4E10;
constexpr std::size_t site = 0x12BE6D8, eligibility = 0x198C2A0, player = 0x5F43230;
constexpr std::size_t targetGetter = 0x199AA70, listGetter = 0x199A710;
constexpr std::size_t lockList = 0x22CC350, unlockList = 0x2C5C60;
constexpr std::size_t resolveHandle = 0x2B65E0, releaseRef = 0x384600;
constexpr std::size_t wildcardHandle = 0x61FAE94, dispelSpell = 0x17630A0;

template<class T> T function(std::size_t rva) noexcept {
    return reinterpret_cast<T>(image + rva);
}
bool checkPower(std::byte* actor, unsigned char source) noexcept;
}
