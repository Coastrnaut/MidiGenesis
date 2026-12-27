// MG-2277 (extends MG-017): an imported song's opening key and meter can be corrected before it is opened, and the
// correction never changes timing. The MIDI bytes are built here (format 0, 480 PPQ, 3/4 then 4/4 at tick 5760, C major
// key signature, paired notes) and read by the MG-017 importer; the notes it pairs are checked first, so reverting that
// behaviour fails this test. Planted control: re-anchoring by bar number instead of tick fails the tick comparisons.
// Prints "mg2277_notation_correction ac01: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/notation_correction.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"

using namespace mg;
using namespace mg::analysis;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {

void vlq(std::vector<std::uint8_t>& b, std::uint32_t v) {
    std::uint8_t tmp[5];
    int n = 0;
    tmp[n++] = v & 0x7F;
    while (v >>= 7) tmp[n++] = static_cast<std::uint8_t>(0x80 | (v & 0x7F));
    while (n) b.push_back(tmp[--n]);
}

struct Ev {
    std::uint32_t tick;
    std::vector<std::uint8_t> bytes;
};

std::vector<std::uint8_t> buildSmf(bool withKey) {
    std::vector<Ev> evs;
    evs.push_back({0, {0xFF, 0x51, 0x03, 0x07, 0xA1, 0x20}});        // 120 qpm
    evs.push_back({0, {0xFF, 0x58, 0x04, 3, 2, 24, 8}});              // 3/4
    if (withKey) evs.push_back({0, {0xFF, 0x59, 0x02, 0, 0}});        // C major
    evs.push_back({2880, {0xFF, 0x51, 0x03, 0x09, 0x27, 0xC0}});     // 100 qpm at tick 2880
    evs.push_back({5760, {0xFF, 0x58, 0x04, 4, 2, 24, 8}});           // 4/4 at tick 5760
    // 12 notes every 720 ticks, paired on/off; the 4th is held over the start of the 5th.
    for (std::uint32_t i = 0; i < 12; ++i) {
        const std::uint8_t pitch = static_cast<std::uint8_t>(i == 4 ? 62 : 60 + (i % 5));
        evs.push_back({i * 720, {0x90, pitch, static_cast<std::uint8_t>(70 + i)}});
        evs.push_back({i * 720 + (i == 3 ? 900u : 600u), {0x80, pitch, 0x40}});
    }
    std::stable_sort(evs.begin(), evs.end(), [](const Ev& a, const Ev& b) { return a.tick < b.tick; });
    std::vector<std::uint8_t> trk;
    std::uint32_t last = 0;
    for (const Ev& e : evs) {
        vlq(trk, e.tick - last);
        last = e.tick;
        trk.insert(trk.end(), e.bytes.begin(), e.bytes.end());
    }
    vlq(trk, 0);
    trk.insert(trk.end(), {0xFF, 0x2F, 0x00});
    std::vector<std::uint8_t> out = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0x01, 0xE0, 'M', 'T', 'r', 'k'};
    const auto n = static_cast<std::uint32_t>(trk.size());
    for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<std::uint8_t>((n >> s) & 0xFF));
    out.insert(out.end(), trk.begin(), trk.end());
    return out;
}

bool importSong(bool withKey, Composition& out) {
    auto smf = midi::readSmf(buildSmf(withKey));
    if (!smf.ok()) return false;
    midi::ImportReport report;
    auto song = midi::smfToComposition(smf.value(), report);
    if (!song.ok()) return false;
    out = std::move(song).take();
    return true;
}

struct NoteRow {
    Tick start, duration;
    int pitch, velocity;
    StableId track;
    bool operator==(const NoteRow&) const = default;
};
std::vector<NoteRow> noteRows(const Composition& c) {
    std::vector<NoteRow> r;
    for (const Track& t : c.tracks)
        for (const Note& n : t.notes) r.push_back({n.start, n.duration, n.pitch, n.velocity, t.id});
    return r;
}
std::vector<std::pair<Tick, std::uint32_t>> tempoRows(const Composition& c) {
    std::vector<std::pair<Tick, std::uint32_t>> r;
    for (const TempoChange& t : c.timeMap.tempos()) r.push_back({t.tick, t.microsPerQuarter});
    return r;
}
std::string text(const Composition& c) { return toJson(c).dump(); }

}  // namespace

MG_TEST_MAIN(mg2277_notation_correction) {
    Composition imported;
    CHECK(importSong(true, imported));
    // MG-017 behaviour this test stands on: 12 paired notes with their lengths, pitches and the meter and tempo changes.
    const auto rows = noteRows(imported);
    CHECK(rows.size() == 12);
    CHECK(rows[3].duration == 900 && rows[4].duration == 600 && rows[3].pitch == 63 && rows[4].pitch == 62);
    CHECK(imported.timeMap.meterAtBar(0).numerator == 3);
    CHECK(imported.timeMap.meters().size() == 2 && imported.timeMap.meters()[1].bar == 4);
    CHECK(tempoRows(imported).size() == 2);
    // A key change and a section at tick 5760 (bar 4 of 3/4), and a chord.
    imported.keyChanges.push_back({4, {7, "major"}});
    imported.sections.push_back({"verse", "verse", 4, 2});
    imported.chords.push_back({1440, 1440, "G", "V", 7, {7, 11, 2}, -1, false});
    const auto notes0 = noteRows(imported);
    const auto tempos0 = tempoRows(imported);

    // 1. Key correction: only the opening key changes, it is declared; notes, tempos, key changes, chords unchanged.
    {
        Composition s = imported;
        const auto o = correctNotation(s, {KeySignature{9, "minor"}, std::nullopt});
        CHECK(o.applied && o.changed && o.code.empty());
        CHECK(s.key == (KeySignature{9, "minor"}) && s.keyDeclared);
        CHECK(noteRows(s) == notes0 && tempoRows(s) == tempos0);
        CHECK(s.keyChanges == imported.keyChanges && s.chords == imported.chords && s.sections == imported.sections);
        CHECK(s.timeMap.meters().size() == 2);
    }
    // 2. Meter correction 3/4 -> 4/4: bar 4 of 3/4 (tick 5760) is bar 3 of 4/4; every item keeps its tick.
    {
        Composition s = imported;
        const auto o = correctNotation(s, {std::nullopt, NotationMeter{4, 4}});
        CHECK(o.applied && o.changed && o.code.empty());
        CHECK(s.timeMap.meterAtBar(0).numerator == 4 && s.timeMap.meterAtBar(0).denominator == 4);
        CHECK(noteRows(s) == notes0 && tempoRows(s) == tempos0 && s.chords == imported.chords);
        CHECK(s.timeMap.meters().size() == 2 && s.timeMap.barToTick(s.timeMap.meters()[1].bar) == 5760);
        CHECK(s.keyChanges.size() == 1 && s.timeMap.barToTick(s.keyChanges[0].bar) == 5760);
        CHECK(s.sections.size() == 1 && s.timeMap.barToTick(s.sections[0].startBar) == 5760 &&
              s.timeMap.barToTick(s.sections[0].startBar + s.sections[0].bars) == imported.timeMap.barToTick(6));
        CHECK(s.keyChanges[0].bar == 3);
    }
    // 2b. Meter correction 3/4 -> 6/8 (spec scenario 2): same bar length, so every bar number stays and every tick stays.
    {
        Composition s = imported;
        const auto o = correctNotation(s, {std::nullopt, NotationMeter{6, 8}});
        CHECK(o.applied && o.changed && o.code.empty());
        CHECK(s.timeMap.meterAtBar(0).numerator == 6 && s.timeMap.meterAtBar(0).denominator == 8);
        CHECK(noteRows(s) == notes0 && tempoRows(s) == tempos0 && s.chords == imported.chords);
        CHECK(s.timeMap.meters().size() == 2 && s.timeMap.meters()[1].bar == 4 && s.timeMap.barToTick(4) == 5760);
        CHECK(s.keyChanges == imported.keyChanges && s.sections == imported.sections);
        CHECK(!o.changes.empty() && o.changes.front() == "opening meter set to 6/8" && o.changes.back() == "chord labels are kept as imported");
    }
    // 3. 3/4 -> 5/4 would move the later meter change (tick 5760 is not a 5/4 bar start): refused, song unchanged.
    {
        Composition s = imported;
        const auto o = correctNotation(s, {KeySignature{2, "major"}, NotationMeter{5, 4}});
        CHECK(!o.applied && o.code == "notation.would_move");
        CHECK(o.reason.find("meter change at bar 5") != std::string::npos && o.reason.find("nothing was changed") != std::string::npos);
        CHECK(text(s) == text(imported));
    }
    // 4. Invalid key and meter: refused, unchanged.
    {
        Composition s = imported;
        CHECK(correctNotation(s, {KeySignature{12, "major"}, std::nullopt}).code == "notation.bad_key");
        CHECK(correctNotation(s, {KeySignature{0, "no-such-scale"}, std::nullopt}).code == "notation.bad_key");
        CHECK(correctNotation(s, {std::nullopt, NotationMeter{4, 3}}).code == "notation.bad_meter");
        CHECK(correctNotation(s, {std::nullopt, NotationMeter{0, 4}}).code == "notation.bad_meter");
        CHECK(text(s) == text(imported));
    }
    // 5. A correction that changes nothing.
    {
        Composition s = imported;
        const auto o = correctNotation(s, {imported.key, NotationMeter{3, 4}});
        CHECK(o.applied && !o.changed && o.reason.find("already has this notation") != std::string::npos);
        CHECK(text(s) == text(imported));
    }
    // 6. A file without a key signature: the key is not declared; a correction declares it, timing unchanged.
    {
        Composition s;
        CHECK(importSong(false, s));
        CHECK(!s.keyDeclared);
        const auto n0 = noteRows(s);
        const auto t0 = tempoRows(s);
        const auto o = correctNotation(s, {KeySignature{0, "major"}, std::nullopt});
        CHECK(o.applied && o.changed && s.keyDeclared && noteRows(s) == n0 && tempoRows(s) == t0);
    }
    std::printf("mg2277_notation_correction ac01: OK key and meter corrected with every note, tempo, chord and marked "
                "position at its imported tick; a moving meter, a bad key and a bad meter refused with the song unchanged\n");
    return 0;
}
