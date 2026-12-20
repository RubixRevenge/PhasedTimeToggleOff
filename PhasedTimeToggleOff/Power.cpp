#include "Toggle.h"
#include "Runtime.h"
#include <cstddef>
#include <cstring>

namespace ptto {
namespace {
template<class T>
T read(const void* object, std::size_t offset) noexcept {
    T value;
    std::memcpy(&value, static_cast<const std::byte*>(object) + offset, sizeof value);
    return value;
}

struct EffectLock {
    void* list;
    explicit EffectLock(void* p) : list(p) { function<void(*)(void*)>(lockList)(list); }
    ~EffectLock() { function<void(*)(void*)>(unlockList)(list); }
    EffectLock(const EffectLock&) = delete;
    EffectLock& operator=(const EffectLock&) = delete;
};

struct PlayerPower {
    std::byte* actor;
    void* spell{};
    void* target{};
    void* owner{};

    bool selectedAndIdle() noexcept {
        if (!actor || actor != read<void*>(image, player) ||
            read<U32>(actor, 0x28) != 0x14 || read<unsigned char>(actor, 0x2E) != 0x4B) return false;
        spell = read<void*>(actor, 0x338);
        if (!spell || read<U32>(spell, 0x28) != spellId) return false;
        const auto caster = read<void*>(actor, 0x318);
        return caster && read<U32>(caster, 0x130) == 0;
    }

    Match find() noexcept {
        target = actor + 0xD8;
        if (read<void*>(read<void*>(actor, 0), 0x4E0) != image + targetGetter ||
            read<void*>(read<void*>(target, 0), 0x40) != image + listGetter) return {};
        const auto list = function<void*(*)(void*)>(listGetter)(target);
        if (!list) return {};
        const EffectLock guard(list);
        const auto count = read<U32>(list, 8);
        const auto entries = read<void* const*>(list, 0x10);
        if (count > 1024 || !entries) return {};
        Match match;
        for (U32 i = 0; i < count; ++i) {
            const auto effect = entries[i];
            if (!effect || read<void*>(effect, 0x58) != spell) continue;
            const auto item = read<void*>(effect, 0x60);
            const auto base = item ? read<void*>(item, 0x10) : nullptr;
            if (base) match.consider(read<U32>(base, 0x28), read<U32>(effect, 0x8C),
                read<U32>(effect, 0x44), read<U32>(image, wildcardHandle));
        }
        return match;
    }

    bool retainPlayer(U32 handle) noexcept {
        function<void**(*)(void**, const U32*)>(resolveHandle)(&owner, &handle);
        if (owner && owner == actor && actor == read<void*>(image, player) &&
            spell == read<void*>(actor, 0x338)) return true;
        release();
        return false;
    }

    void release() noexcept {
        if (owner) function<void(*)(void*)>(releaseRef)(owner);
        owner = nullptr;
    }

    void playCastSound() const noexcept {
        // Starfield.esm 002C5A71 ESSH Release, Starfield_FX, player audio object 2.
        using Post = U32(*)(U32, std::uint64_t, U32, void*, void*, U32, void*, U32);
        (void)function<Post>(postEvent)(2528068949u, 2, 0, nullptr, nullptr, 0, nullptr, 0);
    }

    bool dispel(U32 caster) const noexcept {
        // A refused or queued request must never be converted to a second cast.
        return function<bool(*)(void*, void*, U32, void*)>(dispelSpell)(target, spell, caster, nullptr);
    }
};
}

bool checkPower(std::byte* actor, unsigned char source) noexcept {
    const bool eligible = function<bool(*)(void*, unsigned char)>(eligibility)(actor, source);
    if (!active.load()) return eligible;
    PlayerPower game{actor};
    return route(game, eligible, source);
}
}
