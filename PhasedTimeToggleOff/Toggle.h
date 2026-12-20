#pragma once
#include <cstdint>

namespace ptto {
using U32 = std::uint32_t;
constexpr U32 spellId = 0x002C5A63;
constexpr U32 effectId = 0x002C5A71;
constexpr U32 started = 1u << 16, finished = 1u << 17, pending = 1u << 18;
constexpr U32 inactive = (1u << 15) | (1u << 31);

struct Match {
    U32 handle{};
    bool retiring{};
    bool ambiguous{};

    void consider(U32 magicEffect, U32 flags, U32 caster, U32 wildcard) noexcept {
        if (magicEffect != effectId || !(flags & started) || (flags & (inactive | finished))) return;
        if (!caster || caster == wildcard || (handle && handle != caster)) {
            ambiguous = true;
            return;
        }
        handle = caster;
        retiring |= (flags & pending) != 0;
    }
};

// True continues the original Power handler. Only a verified live match consumes input.
template<class Engine>
bool route(Engine& game, bool eligible, unsigned char source) noexcept {
    if (!eligible || source != 2 || !game.selectedAndIdle()) return eligible;
    const Match match = game.find();
    if (!match.handle || match.ambiguous || !game.retainPlayer(match.handle)) return true;
    const bool accepted = !match.retiring && game.dispel(match.handle);
    game.release();
    if (accepted) game.playCastSound();
    return false;
}
}
