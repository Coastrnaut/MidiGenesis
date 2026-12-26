// MG-2416 (backlog.r8_143.ac01..ac06): where a change between two versions lands. The songs are made up here (8 bars of
// I-IV-V-I with a lead and a piano, MG-272's planted-cluster design); one case per CTest entry. Planted faults live as
// patches outside the repository (MidiGenesis-tmp/spec-handover), never as switches here.
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../support/metric_reference_fixtures.h"
#include "midigenesis/analysis/change_localization.h"
#include "midigenesis/analysis/motif_search.h"

using namespace mg;
using namespace mg::analysis;
using namespace mg::testfx;

#define CL_CHECK(x) do { if (!(x)) { std::printf("mg2416_change_localization_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBar = 1920;
const char* kDiss = "harmony.dissonance_rate";

// 8 bars I-IV-V-I (fxBase): the lead arpeggiates chord tones, the piano holds the triad; a third "Keys" track plays the
// cluster C# D F# G# in each bar of `clusterBars`.
struct Song {
    Composition c;
    std::vector<StableId> cluster;
};

Song song(const std::vector<int>& clusterBars, int bars = 8) {
    Song s;
    s.c = fxBase(bars);
    Composition& c = s.c;
    Track lead = fxTrack(c, TrackRole::Lead, 0), piano = fxTrack(c, TrackRole::Piano, 1), keys = fxTrack(c, TrackRole::Other, 2);
    for (int b = 0; b < bars; ++b) {
        const auto& ch = c.chords[static_cast<std::size_t>(b % static_cast<int>(c.chords.size()))];
        std::vector<int> triad;
        for (int x : ch.pitchClasses) triad.push_back(60 + ((x % 12) + 12) % 12);
        std::sort(triad.begin(), triad.end());
        for (int x : triad) fxNote(c, piano, Tick(b) * kBar, 1800, x, 70);
        for (int q = 0; q < 4; ++q) fxNote(c, lead, Tick(b) * kBar + q * 480, 440, triad[static_cast<std::size_t>(q % 3)] + 12, 90);
    }
    for (int b : clusterBars)
        for (int x : {61, 62, 66, 68}) {
            fxNote(c, keys, Tick(b) * kBar, 1800, x, 80);
            s.cluster.push_back(keys.notes.back().id);
        }
    c.tracks = {lead, piano, keys};
    return s;
}

const BarChange* barRow(const ChangeLocalization& r, int bar) {
    for (const auto& b : r.bars)
        if (b.bar == bar) return &b;
    return nullptr;
}

int ac01() {
    const auto base = song({});
    // Identical: nothing changed.
    const auto same = localizeChange(base.c, base.c, kDiss).value();
    CL_CHECK(same.changedBars.empty());
    // A fix: one lead note of bar 5 moved a semitone (same id).
    auto fixed = base.c;
    for (auto& n : fixed.tracks[0].notes)
        if (n.start == 5 * kBar + 480) {
            n.pitch += 1;
            break;
        }
    const auto fix = localizeChange(base.c, fixed, kDiss).value();
    CL_CHECK(fix.changedBars == std::vector<int>{5});
    CL_CHECK(barRow(fix, 5)->modified == 1 && barRow(fix, 5)->added == 0 && barRow(fix, 5)->removed == 0);
    // A reroll: every bar-5 note replaced by new notes (new ids, other pitches).
    auto rerolled = base.c;
    int replaced = 0;
    for (auto& t : rerolled.tracks) {
        std::vector<Note> kept;
        for (const auto& n : t.notes) {
            if (n.start >= 5 * kBar && n.start < 6 * kBar) {
                Note m = n;
                m.id = rerolled.allocateId();
                m.pitch += 2;
                kept.push_back(m);
                ++replaced;
            } else {
                kept.push_back(n);
            }
        }
        t.notes = kept;
    }
    const auto re = localizeChange(base.c, rerolled, kDiss).value();
    CL_CHECK(re.changedBars == std::vector<int>{5});
    CL_CHECK(barRow(re, 5)->added == replaced && barRow(re, 5)->removed == replaced && barRow(re, 5)->modified == 0);
    // Deterministic.
    CL_CHECK(changeLocalizationJson(re).dump() == changeLocalizationJson(localizeChange(base.c, rerolled, kDiss).value()).dump());
    // SC-008: a 200-bar change report within 1 s.
    const auto big = song({}, 200), bigAfter = song({100}, 200);
    const auto t0 = std::chrono::steady_clock::now();
    const auto bigReport = localizeChange(big.c, bigAfter.c, kDiss);
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    std::printf("mg2416_change_localization_check: 200 bars in %.1f ms\n", ms);
    CL_CHECK(bigReport.ok() && bigReport->changedBars == std::vector<int>{100} && ms < 1000.0);
    return 0;
}

// A song whose motif (C E G C, quarters) is stated by a lead in bar 0, then restated by a piano's inner voice
// (3-note chords: 48 below, 84 above) in bars 3 and 9; other bars the inner voice repeats 55.
Composition innerVoiceSong(int chordWidthBar1 = 3) {
    Composition c = fxBase(12);
    Track lead = fxTrack(c, TrackRole::Lead, 0), piano = fxTrack(c, TrackRole::Piano, 1);
    const int figure[] = {60, 64, 67, 72};
    for (int q = 0; q < 4; ++q) fxNote(c, lead, q * 480, 440, figure[q] + 12, 90);
    for (int b = 0; b < 12; ++b)
        for (int q = 0; q < 4; ++q) {
            const Tick at = Tick(b) * kBar + q * 480;
            fxNote(c, piano, at, 440, 48, 70);
            fxNote(c, piano, at, 440, b == 3 || b == 9 ? figure[q] : 55, 70);
            fxNote(c, piano, at, 440, 84, 70);
            if (b == 1 && q == 0)
                for (int k = 0; k < chordWidthBar1 - 3; ++k) fxNote(c, piano, at, 440, 56 + k, 60);  // extra distinct pitches
        }
    c.tracks = {lead, piano};
    return c;
}

std::vector<Note> motifOf(const Composition& c) {
    std::vector<Note> m(c.tracks[0].notes.begin(), c.tracks[0].notes.begin() + 4);
    for (auto& n : m) n.pitch -= 12;
    return m;
}

int ac02(const std::string& fixtures) {
    // 3 + 17 = 20 distinct pitches at one onset of the piano: 4 beyond the 8 top and 8 bottom voices.
    const auto c = innerVoiceSong(20);
    const auto rep = searchMotifAllVoices(c, motifOf(c)).value();
    const auto lim = motifSearchLimits(c, rep);
    CL_CHECK(lim.voiceRankLimit == 8 && lim.limitReached);
    bool pianoSkipped = false;
    for (const auto& s : lim.skippedRanks) pianoSkipped = pianoSkipped || (s.trackIndex == 1 && s.skipped == 4);
    CL_CHECK(pianoSkipped);
    const Json with = motifSearchReportJson(c, rep, true);
    CL_CHECK(with.contains("limits") && with["limits"]["limitReached"].asBool() && with["limits"]["onsetToleranceTicks"].asInt() == rep.onsetToleranceTicks);
    // Without the option: the MG-687 report, byte for byte.
    const std::string plain = motifSearchReportJson(c, rep, false).dump();
    CL_CHECK(plain == motifSearchReportJson(rep).dump() && plain.find("limits") == std::string::npos);
    // FR-007: a report stored before this feature (tests/fixtures/mg2416) is read and written back unchanged, and has no
    // limits: a reader finds the field missing, never a made-up limit.
    std::ifstream f(fixtures + "/motif-report-mg687.json", std::ios::binary);
    const std::string stored((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    const auto old = Json::parse(stored);
    CL_CHECK(!stored.empty() && old.ok() && old.value().dump(1) + "\n" == stored);
    CL_CHECK(!old.value().contains("limits") && old.value()["schema"].asString() == kMotifSearchReportSchema);
    // Within the limit: not reached.
    const auto ok = innerVoiceSong(3);
    CL_CHECK(!motifSearchLimits(ok, searchMotifAllVoices(ok, motifOf(ok)).value()).limitReached);
    return 0;
}

int ac03() {
    const auto c = innerVoiceSong(3);
    const auto rep = searchMotifAllVoices(c, motifOf(c)).value();
    std::vector<const MotifSearchHit*> restated;
    for (const auto& h : rep.hits)
        if (h.trackIndex == 1 && (h.occurrence.type == "exact" || h.occurrence.type == "reharmonised")) restated.push_back(&h);  // bar 9 has IV
    if (restated.size() != 2)
        for (const auto& h : rep.hits)
            std::printf("hit: track %d voice %s type %s bar %d..%d ticks %lld..%lld\n", h.trackIndex, h.voice.c_str(), h.occurrence.type.c_str(),
                        h.occurrence.bar, h.occurrence.barLast, static_cast<long long>(h.occurrence.startTick), static_cast<long long>(h.occurrence.endTick));
    CL_CHECK(restated.size() == 2);
    // Bars [3,4) and [9,10) (0-based, half-open; the occurrence counts bars from 1), the inner voice, the tick ranges.
    CL_CHECK(restated[0]->occurrence.bar - 1 == 3 && restated[0]->occurrence.barLast == 4);
    CL_CHECK(restated[1]->occurrence.bar - 1 == 9 && restated[1]->occurrence.barLast == 10);
    CL_CHECK(restated[0]->voice == "top2" || restated[0]->voice == "bottom2");
    CL_CHECK(restated[0]->occurrence.startTick == 3 * kBar && restated[0]->occurrence.endTick == 3 * kBar + 3 * 480 + 440);
    CL_CHECK(restated[1]->occurrence.startTick == 9 * kBar);
    return 0;
}

int ac04() {
    const auto before = song({}), after = song({5});
    const auto r = localizeChange(before.c, after.c, kDiss).value();
    CL_CHECK(!r.ranked.empty() && r.bars[r.ranked.front()].bar == 5);
    const auto& top = r.bars[r.ranked.front()];
    CL_CHECK(top.change && *top.change > 0 && top.before && top.after);
    for (StableId id : after.cluster) CL_CHECK(std::find(top.noteIds.begin(), top.noteIds.end(), id) != top.noteIds.end());
    // Ties: by bar ascending.
    for (std::size_t i = 1; i < r.ranked.size(); ++i) {
        const auto& a = r.bars[r.ranked[i - 1]];
        const auto& b = r.bars[r.ranked[i]];
        CL_CHECK(std::abs(*a.change) > std::abs(*b.change) || (std::abs(*a.change) == std::abs(*b.change) && a.bar < b.bar));
    }
    // FR-009: refusals.
    const auto unknown = localizeChange(before.c, after.c, "no.such_metric");
    CL_CHECK(!unknown.ok() && unknown.error().code == "localization.unknown_metric");
    int audio = 0;
    for (const auto& spec : metricRegistry()) {
        if (spec.family != "audio") continue;
        const auto refused = localizeChange(before.c, after.c, spec.id);
        CL_CHECK(!refused.ok() && refused.error().code == "localization.unsupported_family");
        ++audio;
    }
    CL_CHECK(audio > 0);
    // US2 scenario 2: a bar whose metric is unknown in one version (every note of bar 4 gone) or that only one version has
    // (bar 8) is listed with its reason and is never ranked, nor part of a region.
    auto hole = song({}, 9).c;
    for (auto& t : hole.tracks)
        t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [](const Note& n) { return n.start >= 4 * kBar && n.start < 5 * kBar; }), t.notes.end());
    const auto gap = localizeChange(before.c, hole, kDiss).value();
    CL_CHECK(gap.changedBars == (std::vector<int>{4, 8}) && gap.bars.size() == 9 && gap.ranked.size() == 7);
    for (int b : {4, 8}) {
        const auto* row = barRow(gap, b);
        CL_CHECK(row && !row->change && row->after.has_value() == (b == 8) && row->before.has_value() == (b == 4) && !row->unknownReason.empty());
        for (std::size_t i : gap.ranked) CL_CHECK(gap.bars[i].bar != b);
        for (const auto& g : gap.regions) CL_CHECK(b < g.startBar || b >= g.endBar);
        const Json listed = changeLocalizationJson(gap)["bars"].asArray()[static_cast<std::size_t>(b)];
        CL_CHECK(listed["change"].isNull() && listed["unknownReason"].asString() == row->unknownReason);
    }
    LocalizationOptions zero;
    zero.flagThreshold = 0;
    const auto bad = localizeChange(before.c, after.c, kDiss, zero);
    CL_CHECK(!bad.ok() && bad.error().code == "localization.bad_options");
    // FR-006: the inputs are unchanged.
    CL_CHECK(toJson(after.c).dump() == toJson(song({5}).c).dump());
    return 0;
}

int ac05() {
    const auto before = song({}), after = song({2, 3, 7});
    const auto r = localizeChange(before.c, after.c, kDiss).value();
    CL_CHECK(r.regions.size() == 2);
    CL_CHECK(r.regions[0].startBar == 2 && r.regions[0].endBar == 4 && r.regions[1].startBar == 7 && r.regions[1].endBar == 8);
    CL_CHECK(r.regions[0].maxAbsChange >= r.threshold);
    CL_CHECK(localizeChange(before.c, before.c, kDiss).value().regions.empty());
    return 0;
}

const FindingStatus* finding(const ChangeLocalization& r, const std::string& kind, int index) {
    for (const auto& f : r.findings)
        if (f.kind == kind && f.index == index) return &f;
    return nullptr;
}

int ac06() {
    // Before: clusters in bars 2 and 5; after: bar 5 fixed (its cluster removed), bar 2 untouched.
    const auto before = song({2, 5});
    auto after = before.c;
    auto& keys = after.tracks[2].notes;
    keys.erase(std::remove_if(keys.begin(), keys.end(), [](const Note& n) { return n.start >= 5 * kBar && n.start < 6 * kBar; }), keys.end());
    const auto r = localizeChange(before.c, after, kDiss).value();
    CL_CHECK(r.changedBars == std::vector<int>{5});
    const auto* bar2 = finding(r, "bar", 2);
    CL_CHECK(bar2 && bar2->status == "stable");
    const auto* bar5 = finding(r, "bar", 5);
    CL_CHECK(bar5 && bar5->status == "gone");
    // A slice that overlaps the changed bars is never stable (the keys track spans bars 2-5).
    for (const auto& f : r.findings)
        if (f.kind == "track") CL_CHECK(f.status != "stable");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2416_change_localization_check, int argc, char** argv) {
    const std::string c = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (c == "ac01") rc = ac01();
    if (c == "ac02") rc = ac02(argc > 2 ? argv[2] : "");
    if (c == "ac03") rc = ac03();
    if (c == "ac04") rc = ac04();
    if (c == "ac05") rc = ac05();
    if (c == "ac06") rc = ac06();
    if (rc == 0) std::printf("mg2416_change_localization_check %s: OK\n", c.c_str());
    return rc;
}
