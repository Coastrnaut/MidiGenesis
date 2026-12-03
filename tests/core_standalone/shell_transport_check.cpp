// Qt-free global transport readout check (MG-396): links only mg_core; runs in every preset.
// Acceptance: shared across workspaces and survives view changes.
// - position: for random tempo maps (tempo changes) and meter changes, the readout of the snapshot position equals an
//   independent reference (seconds -> tick by stepping the tempo map, then bar/beat by walking the meters), 2,000 cases;
// - tempo, key and meter at the playhead follow tempo changes, key changes (later entry at the same bar wins) and meter
//   changes; key names; loop text; other owners show the song start; stale flag;
// - loop range: selection, whole song rounded up to a bar, empty song refused;
// - the readout depends only on (song, snapshot): view state cannot change it (no input exists for it).
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/shell/transport_bar.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

namespace {
struct Lcg {
    std::uint64_t s;
    std::uint32_t next() {
        s = s * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<std::uint32_t>(s >> 33);
    }
    std::uint32_t below(std::uint32_t n) { return next() % n; }
};

// Reference: tick of `seconds` by integrating the tempo map tick by tick (slow, independent).
Tick refTick(const TimeMap& tm, double seconds) {
    double t = 0;
    Tick k = 0;
    const double perTick = 1.0 / tm.ppq();
    while (true) {
        const double dt = 60.0 / tm.bpmAt(k) * perTick;
        if (t + dt > seconds + 1e-9) return k;
        t += dt;
        ++k;
    }
}
// Reference: bar.beat.tick by walking bars.
std::string refPos(const TimeMap& tm, Tick tick) {
    int bar = 0;
    Tick start = 0;
    while (start + tm.ticksPerBar(bar) <= tick) {
        start += tm.ticksPerBar(bar);
        ++bar;
    }
    const Tick inBar = tick - start;
    const Tick beatLen = tm.ticksPerBeat(bar);
    return std::to_string(bar + 1) + "." + std::to_string(inBar / beatLen + 1) + "." + std::to_string(inBar % beatLen);
}

transport::TransportSnapshot songAt(double seconds) {
    transport::TransportSnapshot s;
    s.owner = transport::TransportOwner::Song;
    s.state = transport::PlayState::Playing;
    s.duration = 1e6;
    s.position = seconds;
    return s;
}
}  // namespace

MG_TEST_MAIN(shell_transport_check) {
    // fixed example
    Composition c;
    c.timeMap = TimeMap(480);
    c.timeMap.setTempo(0, 120);
    c.timeMap.setTempo(480 * 8, 90);  // bar 3 (4/4)
    c.timeMap.setMeter(4, 6, 8);
    c.key = KeySignature{2, "minor"};
    c.keyChanges = {{3, KeySignature{7, "major"}}, {3, KeySignature{10, "major"}}};  // later entry at bar 3 wins
    auto r = transportReadout(c, songAt(0.0));
    CHECK(r.position == "1.1.0" && r.tempo == "120 BPM" && r.key == "D minor" && r.meter == "4/4" && r.state == "Playing");
    CHECK(r.owner == "song" && r.loop == "Loop off" && !r.stale);
    r = transportReadout(c, songAt(4.0 + 1e-6));  // 2 bars at 120 = 4 s -> bar 3 start, 90 BPM
    CHECK(r.position == "3.1.0" && r.tempo == "90 BPM" && r.key == "D minor");
    r = transportReadout(c, songAt(4.0 + 8.0 / 3.0 + 1e-6));  // one 4/4 bar at 90 = 8/3 s -> bar 4 (Bb major, 4/4)
    CHECK(r.position == "4.1.0" && r.key == "Bb major" && r.meter == "4/4");
    r = transportReadout(c, songAt(4.0 + 16.0 / 3.0 + 1e-6));  // bar 5 is the first 6/8 bar
    CHECK(r.position == "5.1.0" && r.meter == "6/8" && r.key == "Bb major");
    CHECK(keyName({1, "major"}) == "Db major" && keyName({6, "dorian"}) == "F# dorian" && keyName({0, "harmonic_minor"}) == "C harmonic minor");
    auto paused = songAt(1.0);
    paused.state = transport::PlayState::Paused;
    paused.loopStart = 0.0;
    paused.loopEnd = 4.0;
    paused.stale = true;
    r = transportReadout(c, paused);
    CHECK(r.state == "Paused" && r.loop == "Loop 1.1.0 - 3.1.0" && r.stale);
    CHECK(r.text().find("song changed") != std::string::npos);
    auto preview = songAt(30.0);
    preview.owner = transport::TransportOwner::InstrumentPreview;
    r = transportReadout(c, preview);
    CHECK(r.position == "1.1.0" && r.owner == "instrument preview" && r.loop == "Loop off");
    auto none = transport::TransportSnapshot{};
    CHECK(transportReadout(c, none).state == "Stopped" && transportReadout(c, none).owner == "nothing loaded");
    auto neg = songAt(-3.0);
    CHECK(transportReadout(c, neg).position == "1.1.0");

    // randomized tempo/meter maps against the reference
    Lcg rng{396};
    int cases = 0;
    for (int songIdx = 0; songIdx < 40; ++songIdx) {
        Composition s;
        s.timeMap = TimeMap(96);
        s.timeMap.setTempo(0, 60 + rng.below(120));
        for (int k = 0; k < 3; ++k) s.timeMap.setTempo(96 * (1 + rng.below(40)), 60 + rng.below(120));
        for (int k = 0; k < 2; ++k) {
            const int dens[] = {4, 8};
            s.timeMap.setMeter(1 + static_cast<int>(rng.below(10)), 2 + static_cast<int>(rng.below(6)), dens[rng.below(2)]);
        }
        for (int q = 0; q < 50; ++q) {
            const double sec = rng.below(60000) / 1000.0;
            const auto rd = transportReadout(s, songAt(sec));
            const Tick ref = refTick(s.timeMap, sec);
            if (std::llabs(rd.tick - ref) > 1) {
                std::fprintf(stderr, "tick %lld ref %lld at %.3f s\n", static_cast<long long>(rd.tick), static_cast<long long>(ref), sec);
                return 1;
            }
            CHECK(rd.position == refPos(s.timeMap, rd.tick));
            ++cases;
        }
    }
    CHECK(cases == 2000);

    // loop range
    Composition empty;
    CHECK(loopRange(empty, std::nullopt).error().code == "shell.transport.empty_song");
    Composition one;
    Track t;
    t.id = one.allocateId();
    Note n;
    n.id = one.allocateId();
    n.start = 480;
    n.duration = 480 * 5;  // ends inside bar 2 -> loop to the end of bar 2
    t.notes.push_back(n);
    one.tracks.push_back(t);
    auto lr = loopRange(one, std::nullopt);
    CHECK(lr.ok() && lr->start == 0.0 && std::fabs(lr->end - 4.0) < 1e-9);
    auto sel = loopRange(one, std::make_pair(Tick(1920), Tick(3840)));
    CHECK(sel.ok() && std::fabs(sel->start - 2.0) < 1e-9 && std::fabs(sel->end - 4.0) < 1e-9);
    auto badSel = loopRange(one, std::make_pair(Tick(3840), Tick(1920)));  // reversed: whole song
    CHECK(badSel.ok() && badSel->start == 0.0);
    std::printf("shell_transport_check: OK (%d random positions)\n", cases);
    return 0;
}
