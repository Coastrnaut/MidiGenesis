// MG-1535 Qt-free check: an accompaniment for a played part follows the played tempo map and the harmony of the played
// notes (CTest backlog.cap_0180.ac01_accompaniment_follows_played_tempo). Contract:
// specs/1535-mg-1535-generation-engines-musician-create-part-1-of-2/contracts/accompany.md.
// Steps: tempo (92 BPM; 92 then 76 BPM in 3/4; bar start times to the microsecond; a planted fixed-120 accompaniment is
// refused by the same check), harmony (planted D minor arpeggio: strong-beat chord tones, chord track tones, bass roots;
// transposed input changes the chords), refusals, late start, undeclared tempo and determinism.
#include "mg_test_main.h"
#include <cmath>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/harmonize.h"
#include "midigenesis/theory/theory.h"

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

constexpr int kBars = 8;

// A played song: one LEAD track arpeggiating Dm | Bb | F | C (twice), one note per beat, starting at `fromBar`.
mg::Composition played(double bpm, double laterBpm, int numerator, int transpose = 0, int fromBar = 0) {
    mg::Composition c;
    c.title = "Played";
    c.timeMap = mg::TimeMap(480);
    c.timeMap.setTempo(0, bpm);
    if (laterBpm > 0) c.timeMap.setTempo(c.timeMap.barToTick(2), laterBpm);
    if (numerator != 4) {
        c.timeMap.setMeter(0, numerator, 4);
        if (laterBpm > 0) {  // tempo change position follows the meter
            c.timeMap = mg::TimeMap(480);
            c.timeMap.setMeter(0, numerator, 4);
            c.timeMap.setTempo(0, bpm);
            c.timeMap.setTempo(c.timeMap.barToTick(2), laterBpm);
        }
    }
    c.key = mg::KeySignature{2, "minor"};
    mg::Track t;
    t.id = c.allocateId();
    t.name = "LEAD";
    t.role = mg::TrackRole::Lead;
    const std::vector<std::vector<int>> arps = {{62, 65, 69, 74}, {58, 62, 65, 70}, {65, 69, 72, 77}, {60, 64, 67, 72}};
    for (int bar = fromBar; bar < kBars; ++bar) {
        const auto& a = arps[static_cast<std::size_t>(bar % 4)];
        const mg::Tick b0 = c.timeMap.barToTick(bar);
        for (int beat = 0; beat < numerator; ++beat) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = b0 + beat * 480;
            n.duration = 440;
            n.pitch = a[static_cast<std::size_t>(beat % 4)] + transpose;
            n.velocity = 90;
            t.notes.push_back(n);
        }
    }
    c.tracks.push_back(t);
    return c;
}

// The tempo check: the same tempo map and meters, and every bar (0..kBars) starts at the same microsecond.
bool followsTempo(const mg::Composition& acc, const mg::Composition& src) {
    const auto& ta = acc.timeMap.tempos();
    const auto& ts = src.timeMap.tempos();
    const auto& ma = acc.timeMap.meters();
    const auto& ms = src.timeMap.meters();
    if (acc.timeMap.ppq() != src.timeMap.ppq() || ta.size() != ts.size() || ma.size() != ms.size()) return false;
    for (std::size_t i = 0; i < ta.size(); ++i)
        if (ta[i].tick != ts[i].tick || ta[i].microsPerQuarter != ts[i].microsPerQuarter) return false;
    for (std::size_t i = 0; i < ma.size(); ++i)
        if (ma[i].bar != ms[i].bar || ma[i].numerator != ms[i].numerator || ma[i].denominator != ms[i].denominator) return false;
    for (int b = 0; b <= kBars; ++b) {
        if (acc.timeMap.barToTick(b) != src.timeMap.barToTick(b)) return false;
        if (!(acc.timeMap.tickToMicros(acc.timeMap.barToTick(b)) == src.timeMap.tickToMicros(src.timeMap.barToTick(b)))) return false;
        if (acc.timeMap.bpmAt(acc.timeMap.barToTick(b)) != src.timeMap.bpmAt(src.timeMap.barToTick(b))) return false;
    }
    return true;
}

const mg::ChordEvent* chordAt(const mg::Composition& c, mg::Tick t) {
    for (const auto& ch : c.chords)
        if (t >= ch.start && t < ch.start + ch.duration) return &ch;
    return nullptr;
}

const mg::Track* trackNamed(const mg::Composition& c, const std::string& n) {
    for (const auto& t : c.tracks)
        if (t.name == n) return &t;
    return nullptr;
}

void stepTempo() {
    for (const auto& [bpm, later, num] : std::vector<std::tuple<double, double, int>>{{92, 0, 4}, {92, 76, 4}, {92, 76, 3}}) {
        const auto src = played(bpm, later, num);
        mg::gen::AccompanyReport rep;
        auto acc = mg::gen::accompanyPlayedPart(src, src.tracks[0].id, {}, &rep);
        const std::string tag = std::to_string(static_cast<int>(bpm)) + "/" + std::to_string(static_cast<int>(later)) + " " + std::to_string(num) + "/4";
        check(acc.ok(), "accompaniment ok " + tag + (acc.ok() ? "" : ": " + acc.error().code));
        if (!acc.ok()) continue;
        const auto& a = acc.value();
        check(followsTempo(a, src), "accompaniment follows the played tempo map and bar times " + tag);
        bool any120 = false;
        for (int b = 0; b < kBars; ++b) any120 = any120 || a.timeMap.bpmAt(a.timeMap.barToTick(b)) == 120.0;
        check(!any120, "no bar at 120 BPM " + tag);
        check(std::fabs(rep.firstBarBpm - bpm) < 1e-3, "report gives the first-bar tempo " + tag + " (tempo is stored as whole microseconds per quarter)");
        // planted failure: the same accompaniment at a fixed 120 BPM
        mg::Composition planted = a;
        planted.timeMap = mg::TimeMap(480);
        if (num != 4) planted.timeMap.setMeter(0, num, 4);
        check(!followsTempo(planted, src), "planted fixed-120 accompaniment is refused by the tempo check " + tag);
        // determinism
        auto again = mg::gen::accompanyPlayedPart(src, src.tracks[0].id);
        check(again.ok() && mg::toJson(again.value()).dump() == mg::toJson(a).dump(), "deterministic " + tag);
        std::printf("tempo %s: %zu tempo change(s), bar %d starts at %.6f s in both\n", tag.c_str(), a.timeMap.tempos().size(), kBars,
                    a.timeMap.tickToSeconds(a.timeMap.barToTick(kBars)));
    }
    // an undeclared tempo stays undeclared
    auto src = played(92, 0, 4);
    src.tempoDeclared = false;
    auto acc = mg::gen::accompanyPlayedPart(src, src.tracks[0].id);
    check(acc.ok() && !acc.value().tempoDeclared, "undeclared tempo stays undeclared");
}

void stepHarmony() {
    const auto src = played(92, 76, 4);
    mg::gen::AccompanyReport rep;
    auto acc = mg::gen::accompanyPlayedPart(src, src.tracks[0].id, {}, &rep);
    check(acc.ok(), "harmony accompaniment ok");
    if (!acc.ok()) return;
    const auto& a = acc.value();
    check(a.tracks.size() == 3 && a.tracks[0] == src.tracks[0] && trackNamed(a, "CHORDS") && trackNamed(a, "BASS"),
          "three tracks: the played part unchanged, CHORDS, BASS");
    check(a.key == src.key, "played key kept");
    // strong-beat played notes are chord tones (independent count)
    int strong = 0, tones = 0;
    for (const auto& n : src.tracks[0].notes) {
        const auto pos = src.timeMap.tickToBar(n.start);
        const mg::Tick inBar = n.start - src.timeMap.barToTick(pos.bar);
        if (inBar != 0 && inBar != 2 * 480) continue;
        ++strong;
        const auto* ch = chordAt(a, n.start);
        if (!ch) continue;
        for (int pc : ch->pitchClasses)
            if (mg::theory::pc(pc) == mg::theory::pc(n.pitch)) { ++tones; break; }
    }
    check(strong == 16 && tones == strong, "every strong-beat played note is a chord tone (" + std::to_string(tones) + "/" + std::to_string(strong) + ")");
    check(rep.strongShare == 1.0 && rep.spans >= kBars, "report: share 1.0 and a span per bar at least");
    for (const auto& n : trackNamed(a, "CHORDS")->notes) {
        const auto* ch = chordAt(a, n.start);
        bool ok = false;
        if (ch)
            for (int pc : ch->pitchClasses) ok = ok || mg::theory::pc(pc) == mg::theory::pc(n.pitch);
        check(ok && n.pitch >= 48 && n.pitch <= 67, "chord-track note is a tone of its chord, in 48..67");
    }
    const auto& bass = trackNamed(a, "BASS")->notes;
    check(bass.size() == a.chords.size(), "one bass note per chord");
    for (const auto& n : bass) {
        const auto* ch = chordAt(a, n.start);
        check(ch && ch->start == n.start && n.duration == ch->duration && mg::theory::pc(n.pitch) == mg::theory::pc(ch->root) && n.pitch >= 36 && n.pitch <= 52,
              "bass plays the chord root on the chord start, held for its span");
    }
    std::string romans;
    for (const auto& c : a.chords) romans += c.roman + " ";
    std::printf("harmony: %zu chords (%s), strong-beat share %.2f\n", a.chords.size(), romans.c_str(), rep.strongShare);
    // transposed input: the chords follow the played notes
    const auto up = played(92, 76, 4, 2);
    auto accUp = mg::gen::accompanyPlayedPart(up, up.tracks[0].id);
    check(accUp.ok() && accUp.value().chords != a.chords, "transposed played part gives different chords");
}

void stepEdges() {
    auto src = played(92, 0, 4);
    auto r1 = mg::gen::accompanyPlayedPart(src, 9999);
    check(!r1.ok() && r1.error().code == "accompany.unknown_track", "unknown track refused");
    auto drums = src;
    drums.tracks[0].role = mg::TrackRole::Drums;
    auto r2 = mg::gen::accompanyPlayedPart(drums, drums.tracks[0].id);
    check(!r2.ok() && r2.error().code == "accompany.unpitched_part", "drums refused");
    auto empty = src;
    empty.tracks[0].notes.clear();
    auto r3 = mg::gen::accompanyPlayedPart(empty, empty.tracks[0].id);
    check(!r3.ok() && r3.error().code == "accompany.empty_part", "empty part refused");
    auto late = played(92, 0, 4, 0, 4);
    mg::gen::AccompanyReport rep;
    auto r4 = mg::gen::accompanyPlayedPart(late, late.tracks[0].id, {}, &rep);
    bool inside = r4.ok();
    if (r4.ok())
        for (const auto& c : r4.value().chords) inside = inside && c.start >= late.timeMap.barToTick(4);
    check(inside && rep.firstBar == 4 && rep.lastBar == kBars - 1, "late-starting part: chords only over its bars");
}

}  // namespace

MG_TEST_MAIN(accompany_check) {
    stepTempo();
    stepHarmony();
    stepEdges();
    if (failures) {
        std::printf("accompany_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("accompany_check: OK\n");
    return 0;
}
