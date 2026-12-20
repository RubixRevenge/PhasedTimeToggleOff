#include "../PhasedTimeToggleOff/Toggle.h"
#include "../PhasedTimeToggleOff/Install.h"
#include <initializer_list>
#include <cstdio>
#include <cstdlib>

using namespace ptto;
unsigned checks{};
#define CHECK(expr) do { ++checks; if (!(expr)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #expr); std::exit(1); } } while (false)

struct Game {
    bool selected{true}, owner{true};
    Match match{77, false, false};
    bool accepted{};
    int sounds{};
    void playCastSound() { CHECK(releases == 1); ++sounds; }
    int scans{}, requests{}, releases{}, holds{};
    bool selectedAndIdle() const { return selected; }
    Match find() { ++scans; return match; }
    bool retainPlayer(U32 h) { CHECK(h == 77); ++holds; return owner; }
    bool dispel(U32 h) { CHECK(h == 77); ++requests; return accepted; }
    void release() { ++releases; }
};

void policy() {
    for (bool accepted : {false,true}) for (bool allowed : {false,true}) for (int source : {0,1,2,3})
    for (bool selected : {false,true}) for (bool live : {false,true})
    for (bool self : {false,true}) for (bool queued : {false,true}) {
        Game game;
        game.selected = selected;
        game.accepted = accepted;
        game.owner = self;
        game.match = {live ? 77u : 0u, queued, false};
        const bool scan = allowed && source == 2 && selected;
        const bool cancel = scan && live && self;
        const bool pass = route(game, allowed, static_cast<unsigned char>(source));
        CHECK(pass == (allowed && !cancel));
        CHECK(game.scans == int(scan));
        CHECK(game.holds == int(scan && live));
        CHECK(game.requests == int(cancel && !queued));
        CHECK(game.releases == int(cancel));
        CHECK(game.sounds == int(cancel && !queued && accepted));
    }
    for (U32 flags : {0u, started | finished, started | (1u << 15), started | (1u << 31)}) {
        Match m;
        m.consider(effectId, flags, 77, 99);
        CHECK(!m.handle);
    }
    Match m;
    m.consider(0x2A34F1, started, 77, 99);
    CHECK(!m.handle);
    m.consider(effectId, started, 77, 99);
    CHECK(m.handle == 77 && !m.ambiguous && !m.retiring);
    m.consider(effectId, started | pending, 77, 99);
    CHECK(m.retiring);
    for (auto h : {0u, 99u, 78u}) {
        Game game;
        game.match.consider(effectId, started, h, 99);
        CHECK(game.match.ambiguous && route(game, true, 2));
        CHECK(!game.requests && !game.holds);
    }
}

constexpr auto changed = redirected(-24);
struct Site {
    std::uint64_t bytes{original};
    bool deny{}, failFlush{}, failRecovery{}, failClose{}, failRetry{}, foreign{}, writable{};
    int stores{}, flushes{}, restores{};
    bool open() { writable = !deny; return writable; }
    bool replace(std::uint64_t from, std::uint64_t to) {
        CHECK(writable);
        if (bytes != from) return false;
        ++stores;
        bytes = to;
        return true;
    }
    bool flush() {
        if (foreign) bytes = 42;
        return ++flushes == 1 ? !failFlush : !failRecovery;
    }
    bool close() {
        writable = ++restores == 1 ? failClose : failRetry;
        return !writable;
    }
    std::uint64_t read() const { return bytes; }
};

void installation() {
    CHECK(changed == 0x74C084FFFFFFE8E8ULL);
    CHECK(redirected(0x6cdbc3) == original);
    Site ok;
    auto r = install(ok, changed);
    CHECK(r.installed && r.keepLoaded && !ok.writable && ok.bytes == changed);
    CHECK(!install(ok, changed).installed && ok.stores == 1);
    Site denied;
    denied.deny = true;
    CHECK(!install(denied, changed).keepLoaded && denied.stores == 0 && !denied.restores);
    Site conflict;
    conflict.bytes = 12;
    CHECK(!install(conflict, changed).installed && conflict.bytes == 12 && !conflict.writable);
    Site lost;
    lost.foreign = true;
    r = install(lost, changed);
    CHECK(!r.installed && r.keepLoaded && lost.bytes == 42 && lost.stores == 1 && !lost.writable);
    for (bool flush : {false,true}) for (bool recovery : {false,true})
    for (bool close : {false,true}) for (bool retry : {false,true}) {
        if (!flush && !close) continue;
        Site fake;
        fake.failFlush = flush;
        fake.failRecovery = recovery;
        fake.failClose = close;
        fake.failRetry = retry;
        r = install(fake, changed);
        CHECK(!r.installed && r.keepLoaded == recovery);
        CHECK(fake.bytes == original && fake.stores == 2 && fake.flushes == 2);
        CHECK(fake.writable == (close && retry));
        CHECK(r.rollback == State::passed);
    }
}

int main() {
    policy();
    installation();
    std::printf("PASS %u assertions (synthetic decision and hook transaction)\n", checks);
}
