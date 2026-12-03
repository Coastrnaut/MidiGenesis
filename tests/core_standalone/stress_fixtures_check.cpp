// MG-543 stress-case catalogue check (Qt-free): named cases with exact total and per-track counts, exact reservation,
// ranges, recorded fingerprints, determinism, refusals before allocation, unchanged MG-430 generator content, SMF export
// and re-import per-channel counts (notes100k always, notes1m in optimized builds) and the creation-time bound of
// notes1m in optimized builds (the Qt-free core preset is a Debug build: there the time is printed only).
#include "mg_test_main.h"
#include <array>
#include <chrono>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "midigenesis/pianoroll/stress.h"

using namespace mg;
using namespace mg::roll;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", what.c_str());
    }
}

static_assert(kStressMaxNotes == 2'000'000);
static_assert(kStressMaxBars == 1000);
static_assert(kStressTracks == 7);

// Recorded fingerprints (oracle). A change here means the fixture content changed: version it explicitly.
const std::map<std::string, std::string> kFingerprints = {
    {"song160", "88ba3e636330fbe235cf6ad1e3b6442252686ae97e29e44cdcaa871a5d55228b"},
    {"notes100k", "d5a4f255fde946539568361b0d89ff012d6e684f5962065443c25354591d4394"},
    {"notes1m", "484323dc2241ea0ff0b97124892341b441b82f90f2612a5cc30e997265ef6fd7"},
};
// The MG-430/MG-431/MG-542 callers' content (stressSong(431, 7000, 160) and stressSong(542, 7000, 160)).
const char* const kGate431 = "d6e0daa38cbb2fdf07c3caaf790c181e78e4d81bce6434c59746c8c632be6c5d";
const char* const kBaseline542 = "c514daeaa077e177233f981585923a99645f25c1f2915313f5f1086117000470";

std::map<int, std::size_t> perChannel(const Composition& c) {
    std::map<int, std::size_t> m;
    for (const Track& t : c.tracks) m[t.channel] += t.notes.size();
    return m;
}

double msSince(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

#if defined(NDEBUG)
constexpr bool kOptimized = true;
#else
constexpr bool kOptimized = false;
#endif

void caseChecks(const StressCase& sc) {
    const auto t0 = std::chrono::steady_clock::now();
    auto made = makeStressCase(sc.name);
    const double ms = msSince(t0);
    check(made.ok(), std::string(sc.name) + ": created");
    if (!made.ok()) return;
    const Composition& c = made.value();
    std::printf("case %s: seed %llu, %zu notes, %d bars, created in %.1f ms (%s build)\n", std::string(sc.name).c_str(),
                static_cast<unsigned long long>(sc.seed), sc.notes, sc.bars, ms, kOptimized ? "optimized" : "debug");
    check(c.tracks.size() == kStressTracks, std::string(sc.name) + ": 7 tracks");
    const auto expected = stressTrackCounts(sc.notes);
    std::size_t total = 0, expectedTotal = 0;
    const Tick songEnd = Tick(sc.bars) * 4 * c.timeMap.ppq();
    bool ranges = true, capacity = true;
    for (std::size_t i = 0; i < c.tracks.size() && i < kStressTracks; ++i) {
        const Track& t = c.tracks[i];
        check(t.notes.size() == expected[i], std::string(sc.name) + ": track " + std::to_string(i) + " count " +
                                                 std::to_string(t.notes.size()) + " expected " + std::to_string(expected[i]));
        if (t.notes.capacity() != t.notes.size()) capacity = false;
        total += t.notes.size();
        expectedTotal += expected[i];
        for (const Note& n : t.notes)
            if (n.pitch < 0 || n.pitch > 127 || n.velocity < 1 || n.velocity > 127 || n.start < 0 || n.duration <= 0 ||
                n.end() > songEnd)
                ranges = false;
    }
    check(total == sc.notes && expectedTotal == sc.notes, std::string(sc.name) + ": total notes");
    check(capacity, std::string(sc.name) + ": note storage reserved exactly");
    check(ranges, std::string(sc.name) + ": every note inside the song and MIDI ranges");
    const std::string fp = stressFingerprint(c);
    std::printf("case %s fingerprint %s\n", std::string(sc.name).c_str(), fp.c_str());
    check(fp.size() == 64, std::string(sc.name) + ": fingerprint is 64 hex");
    check(kFingerprints.at(std::string(sc.name)) == fp, std::string(sc.name) + ": recorded fingerprint");
    if (sc.name == "notes1m") {
        if (kOptimized) check(ms <= 10000.0, "notes1m created within 10 s (optimized build)");
    }
    // SMF export and re-import keep per-channel counts (1M only in optimized builds: Debug is slow, same code path).
    if (sc.name == "notes100k" || (sc.name == "notes1m" && kOptimized)) {
        const auto smfStart = std::chrono::steady_clock::now();
        const std::vector<std::uint8_t> bytes = midi::writeSmf(midi::compositionToSmf(c));
        auto file = midi::readSmf(bytes);
        check(file.ok(), std::string(sc.name) + ": SMF readable");
        if (file.ok()) {
            midi::ImportReport rep;
            auto back = midi::smfToComposition(file.value(), rep);
            check(back.ok(), std::string(sc.name) + ": SMF converts back");
            if (back.ok()) {
                const auto a = perChannel(c), b = perChannel(back.value());
                check(a == b, std::string(sc.name) + ": per-channel counts survive SMF");
                if (a != b)
                    for (const auto& [ch, n] : a)
                        std::printf("  channel %d: %zu before, %zu after\n", ch, n, b.count(ch) ? b.at(ch) : std::size_t(0));
                std::printf("case %s SMF: %zu bytes, round trip %.1f ms, unmatched note-offs %d, dangling note-ons %d\n",
                            std::string(sc.name).c_str(), bytes.size(), msSince(smfStart), rep.unmatchedNoteOffs,
                            rep.danglingNoteOns);
            }
        }
    }
}

}  // namespace

MG_TEST_MAIN(stress_fixtures_check) {
    // Catalogue.
    const auto cat = stressCatalog();
    check(cat.size() == 3, "three cases");
    const char* names[] = {"song160", "notes100k", "notes1m"};
    const std::uint64_t seeds[] = {543001, 543100, 543999};
    const std::size_t sizes[] = {7000, 100000, 1000000};
    for (std::size_t i = 0; i < 3 && i < cat.size(); ++i) {
        check(cat[i].name == names[i] && cat[i].seed == seeds[i] && cat[i].notes == sizes[i] && cat[i].bars == 160,
              std::string("catalogue entry ") + names[i]);
        check(findStressCase(names[i]).has_value(), std::string("find ") + names[i]);
    }
    check(!findStressCase("notes10m").has_value(), "unknown name not found");
    {
        auto r = makeStressCase("notes10m");
        check(!r.ok() && r.error().code == "stress.unknown_case", "unknown case refused");
    }
    // Per-track formula.
    {
        const auto c = stressTrackCounts(100000);
        const std::array<std::size_t, 7> want = {30000, 8000, 20000, 10000, 5000, 12000, 15000};
        check(c == want, "per-track counts of 100,000");
        const auto d = stressTrackCounts(7001);
        std::size_t s = 0;
        for (std::size_t x : d) s += x;
        check(s == 7001 && d[0] == 2100 && d[6] == 7001 - (2100 + 560 + 1400 + 700 + 350 + 840), "per-track counts of 7,001");
    }
    // Bounds, refused before allocation (the refusal does not depend on memory being available).
    struct Bad {
        std::size_t notes;
        int bars;
        const char* code;
    };
    const Bad bad[] = {{0, 160, "stress.notes"},       {6, 160, "stress.notes"}, {kStressMaxNotes + 1, 160, "stress.notes"},
                       {7000, 0, "stress.bars"},        {7000, -3, "stress.bars"}, {7000, kStressMaxBars + 1, "stress.bars"},
                       {~std::size_t(0), 160, "stress.notes"}};
    for (const Bad& b : bad) {
        const Status st = checkStressBounds(b.notes, b.bars);
        check(!st.ok() && st.error().code == b.code, "bounds refuse " + std::to_string(b.notes) + "/" + std::to_string(b.bars));
        auto r = makeStressSong(1, b.notes, b.bars);
        check(!r.ok() && r.error().code == b.code, "makeStressSong refuses " + std::to_string(b.notes) + "/" + std::to_string(b.bars));
    }
    check(checkStressBounds(7, 1).ok() && checkStressBounds(kStressMaxNotes, kStressMaxBars).ok(), "bounds accept the limits");
    // Determinism and originality: same seed same content, different seed different content.
    {
        auto a = makeStressSong(77, 7000, 160), b = makeStressSong(77, 7000, 160), d = makeStressSong(78, 7000, 160);
        check(a.ok() && b.ok() && d.ok(), "seeded songs created");
        if (a.ok() && b.ok() && d.ok()) {
            check(stressFingerprint(a.value()) == stressFingerprint(b.value()), "same seed, same fingerprint");
            check(stressFingerprint(a.value()) != stressFingerprint(d.value()), "different seed, different fingerprint");
            check(toJson(a.value()).dump() == toJson(stressSong(77, 7000, 160)).dump(), "makeStressSong equals stressSong");
        }
    }
    // Existing callers' content unchanged (MG-431 gate, MG-542 baseline).
    {
        const std::string g = stressFingerprint(stressSong(431, 7000, 160)), b = stressFingerprint(stressSong(542, 7000, 160));
        std::printf("stressSong(431, 7000, 160) fingerprint %s\nstressSong(542, 7000, 160) fingerprint %s\n", g.c_str(), b.c_str());
        check(g == kGate431, "MG-431 gate content unchanged");
        check(b == kBaseline542, "MG-542 baseline content unchanged");
    }
    for (std::size_t i = 0; i < cat.size(); ++i) caseChecks(cat[i]);
    if (failures) {
        std::printf("stress_fixtures_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("stress_fixtures_check: OK\n");
    return 0;
}
