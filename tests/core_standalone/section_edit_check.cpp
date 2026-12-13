// Qt-free section editing check (MG-437): links only mg_core and runs in every preset incl. core-only.
// Four-section fixture (A 1-4, B 5-8, C 9-12, D 13-16 in 4/4): every operation x note/harmony policy against an
// independent per-item oracle (bar arithmetic on the fixture), preview == commit, undo exact, outside material
// identical, every lock kind refused with the song unchanged, stale refusal, invalid arguments, overlap, meter
// refusal, tempo notice, determinism and a 10,000-note timing (printed as a measurement; asserted under 1 s).
#include "mg_test_main.h"
#include <chrono>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/timeline/hierarchy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::arrange;

namespace {

constexpr Tick L = 1920;  // 4/4 at 480 ppq

// Canonical comparison (Composition has no operator==): deterministic JSON of the whole song.
bool same(const Composition& a, const Composition& b) { return toJson(a).dump() == toJson(b).dump(); }

Composition fixture() {
    Composition c;
    c.title = "section edit fixture";
    const char* labels[] = {"A", "B", "C", "D"};
    for (int i = 0; i < 4; ++i) {
        Section s;
        s.label = labels[i];
        s.type = "theme";
        s.startBar = i * 4;
        s.bars = 4;
        s.energy = 0.2 + 0.2 * i;
        c.sections.push_back(s);
    }
    for (int t = 0; t < 2; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t == 0 ? "lead" : "bass";
        tr.channel = t;
        for (int bar = 0; bar < 16; ++bar) {
            Note n;
            n.id = c.allocateId();
            n.start = bar * L + (t == 0 ? 0 : 240);
            n.duration = 480;
            n.pitch = (t == 0 ? 60 : 36) + bar;
            n.velocity = 80 + bar;
            tr.notes.push_back(n);
        }
        tr.controls.push_back({0, ControlType::ControlChange, 7, 100});
        tr.controls.push_back({8 * L, ControlType::ControlChange, 64, 127});  // bar 9 (section C)
        c.tracks.push_back(tr);
    }
    // A long lead note from bar 7 (B) over bar 8 into bar 9 (C): owned by B.
    Note longNote;
    longNote.id = c.allocateId();
    longNote.start = 6 * L + 960;
    longNote.duration = 2 * L;
    longNote.pitch = 90;
    c.tracks[0].notes.push_back(longNote);
    c.tracks[0].sortEvents();
    for (int i = 0; i < 4; ++i) {
        ChordEvent ch;
        ch.start = i * 4 * L;
        ch.duration = 4 * L;
        ch.symbol = std::string(1, static_cast<char>('C' + i));
        ch.root = i;
        ch.pitchClasses = {i, (i + 4) % 12, (i + 7) % 12};
        c.chords.push_back(ch);
    }
    c.keyChanges.push_back({8, {7, "major"}});  // bar 9 (C)
    return c;
}

const Note* findNote(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

std::vector<std::string> labelsOf(const Composition& c) {
    std::vector<std::string> v;
    for (const auto& s : c.sections) v.push_back(s.label + "@" + std::to_string(s.startBar) + "+" + std::to_string(s.bars));
    return v;
}

// Commit through the contract and through an UndoHistory, check preview == commit and undo exact.
int roundTrip(const Composition& c, const SectionEditRequest& r, Composition* out) {
    const Composition before = c;
    auto pv = previewSectionEdit(c, r);
    CHECK(pv.ok());
    CHECK(same(c, before));  // preview never changes the song
    auto again = previewSectionEdit(c, r);
    CHECK(again.ok() && same(again->result, pv->result) && again->text() == pv->text());  // deterministic
    Composition work = c;
    UndoHistory h;
    h.push(work, "start");
    CHECK(commitSectionEdit(work, r, pv->baseFingerprint).ok());
    CHECK(same(work, pv->result));
    h.push(work, pv->label);
    const Composition* undone = h.undo();
    CHECK(undone && same(*undone, before));
    *out = work;
    return 0;
}

int refusedUnchanged(const Composition& c, const SectionEditRequest& r, const char* code) {
    auto pv = previewSectionEdit(c, r);
    CHECK(!pv.ok());
    if (pv.error().code != code) std::fprintf(stderr, "got %s: %s\n", pv.error().code.c_str(), pv.error().message.c_str());
    CHECK(pv.error().code == code);
    Composition work = c;
    const auto st = commitSectionEdit(work, r, tl::songFingerprint(c));
    CHECK(!st.ok() && st.error().code == code);
    CHECK(same(work, c));
    return 0;
}

// Oracle for move-like bar maps: expected start of an onset tick.
Tick mapMove(Tick t, int a0, int a1, int ad, int b0, int b1, int bd) {
    const int bar = static_cast<int>(t / L);
    if (bar >= a0 && bar < a1) return t + ad * L;
    if (bar >= b0 && bar < b1) return t + bd * L;
    return t;
}

int checkMove() {
    const Composition c = fixture();
    // C (index 2) before B (index 1): C [8,12) -> [4,8), B [4,8) -> [8,12).
    SectionEditRequest r{SectionOp::Move, 2, 1};
    Composition out;
    CHECK(roundTrip(c, r, &out) == 0);
    CHECK((labelsOf(out) == std::vector<std::string>{"A@0+4", "C@4+4", "B@8+4", "D@12+4"}));
    CHECK(out.sections[1].energy == c.sections[2].energy);
    int moved = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) {
            const Note* m = findNote(out, n.id);
            CHECK(m);
            Note expect = n;
            expect.start = mapMove(n.start, 8, 12, -4, 4, 8, 4);
            CHECK(*m == expect);  // only the start changes
            if (expect.start != n.start) ++moved;
        }
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        CHECK(out.tracks[i].notes.size() == c.tracks[i].notes.size());
        CHECK(out.tracks[i].controls.size() == c.tracks[i].controls.size());
    }
    CHECK(out.tracks[0].controls[1].tick == 4 * L);  // CC64 travels with C
    CHECK(out.chords.size() == 4 && out.chords[1].symbol == "E" && out.chords[1].start == 4 * L && out.chords[2].symbol == "D");
    CHECK(out.keyChanges.size() == 1 && out.keyChanges[0].bar == 4);
    auto pv = previewSectionEdit(c, r);
    CHECK(pv->summary.notesMoved == moved && pv->summary.chordsMoved == 2 && pv->summary.keyChangesMoved == 1);
    CHECK(pv->label == "Move section 'C' before 'B'");
    CHECK(pv->text().find("Sections after: 'A': bars 1-4; 'C': bars 5-8; 'B': bars 9-12; 'D': bars 13-16;") != std::string::npos);

    // B (index 1) to the end: B -> [12,16), C -> [4,8), D -> [8,12).
    SectionEditRequest toEnd{SectionOp::Move, 1, 4};
    CHECK(roundTrip(c, toEnd, &out) == 0);
    CHECK((labelsOf(out) == std::vector<std::string>{"A@0+4", "C@4+4", "D@8+4", "B@12+4"}));
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) CHECK(findNote(out, n.id)->start == mapMove(n.start, 4, 8, 8, 8, 16, -4));

    // A (index 0) before D: A -> [8,12), B,C -> [0,8).
    CHECK(roundTrip(c, SectionEditRequest{SectionOp::Move, 0, 3}, &out) == 0);
    CHECK((labelsOf(out) == std::vector<std::string>{"B@0+4", "C@4+4", "A@8+4", "D@12+4"}));

    // Notes stay in place: tracks identical, harmony follows.
    SectionEditRequest stay{SectionOp::Move, 2, 1, ContentPolicy::StayInPlace, ContentPolicy::FollowSection};
    CHECK(roundTrip(c, stay, &out) == 0);
    CHECK(out.tracks == c.tracks);
    CHECK(out.chords[1].symbol == "E");
    // Both stay: only markers.
    SectionEditRequest markers{SectionOp::Move, 2, 1, ContentPolicy::StayInPlace, ContentPolicy::StayInPlace};
    CHECK(roundTrip(c, markers, &out) == 0);
    CHECK(out.tracks == c.tracks && out.chords == c.chords && out.keyChanges == c.keyChanges);
    CHECK((labelsOf(out) == std::vector<std::string>{"A@0+4", "C@4+4", "B@8+4", "D@12+4"}));

    // No-change targets.
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Move, 1, 1}, "section.bad_target") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Move, 1, 2}, "section.bad_target") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Move, 1, 5}, "section.bad_target") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Move, 1, -1}, "section.bad_target") == 0);
    return 0;
}

int checkDuplicate() {
    const Composition c = fixture();
    Composition withLock = c;
    withLock.tracks[0].notes[5].locked = true;  // bar 6, inside B
    SectionEditRequest r{SectionOp::Duplicate, 1, 0};
    Composition out;
    CHECK(roundTrip(withLock, r, &out) == 0);
    CHECK((labelsOf(out) == std::vector<std::string>{"A@0+4", "B@4+4", "B (copy)@8+4", "C@12+4", "D@16+4"}));
    CHECK(!out.sections[2].locked && out.sections[2].energy == c.sections[1].energy);
    // Originals: bars >= 8 shift +4; copies of bars [4,8) at +4 with new ids, unlocked.
    std::size_t originals = 0, copies = 0;
    for (const auto& t : withLock.tracks)
        for (const auto& n : t.notes) {
            const Note* m = findNote(out, n.id);
            CHECK(m && m->start == (n.start >= 8 * L ? n.start + 4 * L : n.start) && m->locked == n.locked);
            ++originals;
            if (n.start >= 4 * L && n.start < 8 * L) ++copies;
        }
    std::size_t total = 0;
    for (const auto& t : out.tracks) total += t.notes.size();
    CHECK(total == originals + copies);
    for (const auto& t : out.tracks)
        for (const auto& n : t.notes)
            if (!findNote(withLock, n.id)) {
                CHECK(n.id >= withLock.nextId && !n.locked && n.start >= 8 * L && n.start < 12 * L);
            }
    CHECK(out.chords.size() == 5 && out.chords[2].symbol == "D" && out.chords[2].start == 8 * L && out.chords[3].symbol == "E");
    CHECK(out.keyChanges.size() == 1 && out.keyChanges[0].bar == 12);
    // Stay in place: new bars are empty (tracks unchanged).
    CHECK(roundTrip(c, SectionEditRequest{SectionOp::Duplicate, 1, 0, ContentPolicy::StayInPlace, ContentPolicy::StayInPlace}, &out) == 0);
    CHECK(out.tracks == c.tracks && out.chords == c.chords);
    return 0;
}

int checkResizeSplit() {
    const Composition c = fixture();
    Composition out;
    // Grow C to 6 bars: D shifts +2.
    CHECK(roundTrip(c, SectionEditRequest{SectionOp::Resize, 2, 6}, &out) == 0);
    CHECK((labelsOf(out) == std::vector<std::string>{"A@0+4", "B@4+4", "C@8+6", "D@14+4"}));
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) CHECK(findNote(out, n.id)->start == (n.start >= 12 * L ? n.start + 2 * L : n.start));

    // Shrink B to 3 bars: bar 8 (index 7) deleted; long note (onset bar 7) shortened by the overlap; later -1 bar.
    auto pv = previewSectionEdit(c, SectionEditRequest{SectionOp::Resize, 1, 3});
    CHECK(pv.ok());
    CHECK(roundTrip(c, SectionEditRequest{SectionOp::Resize, 1, 3}, &out) == 0);
    CHECK((labelsOf(out) == std::vector<std::string>{"A@0+4", "B@4+3", "C@7+4", "D@11+4"}));
    int removed = 0, shortened = 0;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) {
            const Note* m = findNote(out, n.id);
            if (n.start >= 7 * L && n.start < 8 * L) {
                CHECK(!m);
                ++removed;
                continue;
            }
            CHECK(m);
            const Tick overlap = std::max<Tick>(0, std::min(n.end(), 8 * L) - std::max(n.start, 7 * L));
            CHECK(m->duration == n.duration - overlap);
            if (overlap > 0) ++shortened;
            CHECK(m->start == (n.start >= 8 * L ? n.start - L : n.start));
        }
    CHECK(removed == 2 && shortened == 1);
    CHECK(pv->summary.notesRemoved == removed && pv->summary.notesShortened == shortened);
    CHECK(out.chords[1].duration == 3 * L && pv->summary.chordsShortened == 1 && out.chords[2].start == 7 * L);
    CHECK(out.keyChanges[0].bar == 7);

    // MG-1160 amendment 001: settings made in the removed bar that C relies on stay at the cut; the tempo stays where it was.
    Composition set = c;
    set.timeMap.setTempo(7 * L + L / 2, 90.0);
    set.keyChanges = {{7, {2, "minor"}}, {12, {7, "major"}}};
    set.tracks[0].controls.push_back({7 * L + 10, ControlType::ProgramChange, 40, 0});
    set.tracks[0].controls.push_back({7 * L + 20, ControlType::ControlChange, 11, 80});
    set.tracks[0].sortEvents();
    const SectionEditRequest shorter{SectionOp::Resize, 1, 3};
    CHECK(roundTrip(set, shorter, &out) == 0);
    CHECK((out.tracks[0].controls == std::vector<ControlEvent>{{0, ControlType::ControlChange, 7, 100},
                                                               {7 * L, ControlType::ProgramChange, 40, 0},
                                                               {7 * L, ControlType::ControlChange, 64, 127},
                                                               {7 * L, ControlType::ControlChange, 11, 80}}));
    CHECK((out.keyChanges == std::vector<KeyChange>{{7, {2, "minor"}}, {11, {7, "major"}}}));
    CHECK(out.timeMap.tempos().size() == 2 && out.timeMap.tempos()[1].tick == 7 * L + L / 2 && out.timeMap.microsAt(8 * L) == set.timeMap.microsAt(8 * L));
    pv = previewSectionEdit(set, shorter);
    CHECK(pv.ok() && pv->text().find("3 settings made in the removed bars stay for the music after them") != std::string::npos);
    SectionEditRequest notesStay = shorter;
    notesStay.notes = ContentPolicy::StayInPlace;
    CHECK(roundTrip(set, notesStay, &out) == 0);
    CHECK(out.tracks == set.tracks && out.keyChanges.size() == 2 && out.keyChanges[0].bar == 7);
    Composition tail = c;  // the same in the last section goes with the bar
    tail.keyChanges.push_back({15, {2, "minor"}});
    tail.tracks[0].controls.push_back({15 * L, ControlType::ProgramChange, 40, 0});
    CHECK(roundTrip(tail, SectionEditRequest{SectionOp::Resize, 3, 3}, &out) == 0);
    CHECK(out.keyChanges == c.keyChanges && out.tracks[0].controls == c.tracks[0].controls);

    // Split B after 1 bar: content identical.
    CHECK(roundTrip(c, SectionEditRequest{SectionOp::Split, 1, 1}, &out) == 0);
    CHECK((labelsOf(out) == std::vector<std::string>{"A@0+4", "B@4+1", "B (2)@5+3", "C@8+4", "D@12+4"}));
    CHECK(out.tracks == c.tracks && out.chords == c.chords && out.keyChanges == c.keyChanges);

    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Resize, 1, 0}, "section.bad_size") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Resize, 1, 4}, "section.bad_size") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Split, 1, 0}, "section.bad_split") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Split, 1, 4}, "section.bad_split") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Split, 9, 1}, "section.bad_index") == 0);
    return 0;
}

// MG-1160: deleting B (bars 5-8) or D; which material goes, what is kept for the music after the cut, every refusal.
// The channel events of `channel` in the exported file, as {tick, status kind, data...}, notes left out.
std::vector<std::vector<int>> exportedSettings(const Composition& c, int channel) {
    std::vector<std::vector<int>> out;
    const auto file = midi::readSmf(midi::writeSmf(midi::compositionToSmf(c)));
    if (!file.ok()) return out;
    for (const auto& track : file->tracks)
        for (const auto& e : track.events) {
            if (e.isMeta() || e.isSysEx() || e.channel() != channel || e.kind() == 0x90 || e.kind() == 0x80) continue;
            std::vector<int> row{static_cast<int>(e.tick), e.kind()};
            for (const auto b : e.data) row.push_back(b);
            out.push_back(row);
        }
    return out;
}

// Settings that only work in order: bank before program, and the sequences of parameter numbers and data.
int checkDeleteOrder() {
    const auto cc = [](Tick t, int a, int b) { return ControlEvent{t, ControlType::ControlChange, a, b}; };
    const auto program = [](Tick t, int p) { return ControlEvent{t, ControlType::ProgramChange, p, 0}; };
    const SectionEditRequest b{SectionOp::Delete, 1, 0};  // bars 5 to 8
    const int cut = static_cast<int>(4 * L);
    Composition plain = fixture();
    plain.tracks[0].controls.clear();
    Composition out;

    // Bank in bar 6, program in bar 7: the bank arrives one tick before the program, also in the file.
    Composition c = plain;
    c.tracks[0].controls = {cc(5 * L, 0, 2), cc(5 * L, 32, 1), program(6 * L, 40)};
    CHECK(roundTrip(c, b, &out) == 0);
    CHECK((out.tracks[0].controls == std::vector<ControlEvent>{cc(4 * L - 1, 0, 2), cc(4 * L - 1, 32, 1), program(4 * L, 40)}));
    CHECK((exportedSettings(out, 0) == std::vector<std::vector<int>>{
        {0, 0xC0, 0}, {cut - 1, 0xB0, 0, 2}, {cut - 1, 0xB0, 32, 1}, {cut, 0xC0, 40}}));

    // The program stands at the bar line after the cut; a bank sent with it belongs to a later program.
    c.tracks[0].controls = {cc(5 * L, 0, 2), program(8 * L, 40), cc(8 * L, 0, 3)};
    CHECK(roundTrip(c, b, &out) == 0);
    CHECK((exportedSettings(out, 0) == std::vector<std::vector<int>>{{0, 0xC0, 0}, {cut - 1, 0xB0, 0, 2}, {cut, 0xC0, 40}, {cut, 0xB0, 0, 3}}));

    // A bank after the last program waits for the next one and does not change the instrument at the cut.
    c.tracks[0].controls = {program(5 * L, 40), cc(6 * L, 0, 2), program(10 * L, 41)};
    CHECK(roundTrip(c, b, &out) == 0);
    CHECK((out.tracks[0].controls == std::vector<ControlEvent>{program(4 * L, 40), cc(4 * L, 0, 2), program(6 * L, 41)}));

    // The first section: the export sends the bank first at tick 0.
    c.tracks[0].controls = {cc(L, 0, 2), program(2 * L, 40)};
    CHECK(roundTrip(c, SectionEditRequest{SectionOp::Delete, 0, 0}, &out) == 0);
    CHECK((exportedSettings(out, 0) == std::vector<std::vector<int>>{{0, 0xB0, 0, 2}, {0, 0xC0, 40}}));

    // A bend range of twelve semitones, closed with the null parameter: the whole sequence, in order.
    const std::vector<std::pair<int, int>> range = {{101, 0}, {100, 0}, {6, 12}, {101, 127}, {100, 127}};
    const auto at = [&](Tick t, const std::vector<std::pair<int, int>>& values) {
        std::vector<ControlEvent> v;
        for (const auto& [a, value] : values) v.push_back(cc(t, a, value));
        return v;
    };
    c.tracks[0].controls = at(5 * L, range);
    CHECK(roundTrip(c, b, &out) == 0);
    CHECK(out.tracks[0].controls == at(4 * L, range));
    CHECK((exportedSettings(out, 0) == std::vector<std::vector<int>>{{0, 0xC0, 0},
                                                                     {cut, 0xB0, 101, 0},
                                                                     {cut, 0xB0, 100, 0},
                                                                     {cut, 0xB0, 6, 12},
                                                                     {cut, 0xB0, 101, 127},
                                                                     {cut, 0xB0, 100, 127}}));

    // Two parameters, bend range and fine tuning, both stay; data the next bar sends comes after them.
    const std::vector<std::pair<int, int>> two = {{101, 0}, {100, 0}, {6, 12}, {100, 1}, {6, 70}, {38, 5}};
    c.tracks[0].controls = at(5 * L, {two.begin(), two.begin() + 3});
    for (const ControlEvent& e : at(6 * L, {two.begin() + 3, two.end()})) c.tracks[0].controls.push_back(e);
    c.tracks[0].controls.push_back(cc(8 * L, 6, 71));
    CHECK(roundTrip(c, b, &out) == 0);
    auto expected = at(4 * L, two);
    expected.push_back(cc(4 * L, 6, 71));
    CHECK(out.tracks[0].controls == expected);

    // The same setup again in the deleted bars changes nothing.
    c.tracks[0].controls = at(0, range);
    for (const ControlEvent& e : at(5 * L, range)) c.tracks[0].controls.push_back(e);
    CHECK(roundTrip(c, b, &out) == 0);
    CHECK(out.tracks[0].controls == at(0, range));

    // A track that only holds controllers for another track on its channel has nothing of its own after the cut.
    c = plain;
    Track lane;
    lane.id = c.allocateId();
    lane.name = "controllers";
    lane.controls.push_back(cc(5 * L, 7, 40));
    c.tracks.push_back(lane);
    CHECK(roundTrip(c, b, &out) == 0);
    CHECK((out.tracks.back().controls == std::vector<ControlEvent>{cc(4 * L, 7, 40)}));

    // The first section holds a key change: it becomes the song's own key, also when it stands on the bar line at the cut.
    for (const int bar : {2, 4}) {
        c = plain;
        c.keyDeclared = false;
        c.keyChanges = {{bar, {9, "minor"}}, {8, {7, "major"}}};
        CHECK(roundTrip(c, SectionEditRequest{SectionOp::Delete, 0, 0}, &out) == 0);
        CHECK((out.key == KeySignature{9, "minor"} && out.keyDeclared && out.keyChanges == std::vector<KeyChange>{{4, {7, "major"}}}));
    }

    // Pickups: a note on the last beat before the section, or before the one after it.
    const auto noticeWith = [&](std::initializer_list<int> bars) {
        Composition song = plain;
        for (const int bar : bars) {
            song.tracks[1].notes.push_back({song.allocateId(), bar * L - 240, 240, 50, 90});
            for (Note& n : song.tracks[1].notes) {
                if (n.start == bar * L + 240) n.start = bar * L;        // the note the pickup leads to
                if (n.start == (bar - 1) * L + 240) n.duration = 0;     // marked: the bar of the pickup is empty before it
            }
            std::erase_if(song.tracks[1].notes, [](const Note& n) { return n.duration == 0; });
        }
        song.tracks[1].sortEvents();
        auto pv = previewSectionEdit(song, b);
        return pv.ok() ? pv->text() : std::string("refused");
    };
    CHECK(noticeWith({}).find("pickup") == std::string::npos);
    CHECK(noticeWith({4}).find("Note: the pickup into the deleted section stays before the cut\n") != std::string::npos);
    CHECK(noticeWith({8}).find("Note: the pickup into the next section goes with the deleted bars\n") != std::string::npos);
    CHECK(noticeWith({4, 8}).find("stays before the cut, and the pickup into the next section goes") != std::string::npos);
    return 0;
}

int checkDelete() {
    const Composition c = fixture();
    const SectionEditRequest b{SectionOp::Delete, 1, 0};
    Composition out;
    CHECK(roundTrip(c, b, &out) == 0);
    CHECK((labelsOf(out) == std::vector<std::string>{"A@0+4", "C@4+4", "D@8+4"}));
    for (std::size_t t = 0; t < 2; ++t)
        for (const Note& n : c.tracks[t].notes) {
            const Note* r = findNote(out, n.id);
            const int bar = static_cast<int>(n.start / L);
            if (bar >= 4 && bar < 8) { CHECK(r == nullptr); continue; }
            Note expected = n;
            if (bar >= 8) expected.start -= 4 * L;
            CHECK(r != nullptr && *r == expected);
        }
    CHECK((out.tracks[0].controls == std::vector<ControlEvent>{{0, ControlType::ControlChange, 7, 100}, {4 * L, ControlType::ControlChange, 64, 127}}));
    CHECK(out.chords.size() == 3 && out.chords[1].root == 2 && out.chords[1].start == 4 * L && out.chords[2].start == 8 * L);
    CHECK((out.keyChanges == std::vector<KeyChange>{{4, {7, "major"}}}));
    auto pv = previewSectionEdit(c, b);
    CHECK(pv.ok() && pv->label == "Delete section 'B'" && sectionOpName(SectionOp::Delete) == "delete");
    CHECK(pv->summary.notesRemoved == 9 && pv->summary.notesMoved == 16 && pv->summary.controlsRemoved == 0 && pv->summary.controlsMoved == 2);
    CHECK(pv->text().find("1 deleted note sounded past the deleted bars") != std::string::npos);

    // A note from A that sounds into B loses the time of B only.
    Composition held = c;
    const StableId heldId = held.allocateId();
    held.tracks[1].notes.push_back({heldId, 3 * L, 6 * L, 20, 90});  // bar 4 to the end of bar 9
    held.tracks[1].sortEvents();
    CHECK(roundTrip(held, b, &out) == 0);
    CHECK(findNote(out, heldId)->start == 3 * L && findNote(out, heldId)->duration == 2 * L);

    // Settings made in B that C relies on move to the cut; those C makes itself, and one-shot messages, do not.
    Composition set = c;
    set.timeMap.setTempo(5 * L, 90.0);
    set.timeMap.setTempo(6 * L, 140.0);
    set.timeMap.setTempo(10 * L, 100.0);
    set.timeMap.setMeter(6, 2, 2);  // same bar length
    set.keyChanges = {{5, {2, "minor"}}, {12, {7, "major"}}};
    auto& ctl = set.tracks[0].controls;  // has volume 100 at 0 and the pedal at bar 9
    ctl.push_back({2 * L, ControlType::PitchBend, 0, 512});
    ctl.push_back({5 * L, ControlType::ProgramChange, 40, 0});
    ctl.push_back({5 * L, ControlType::ControlChange, 11, 30});
    ctl.push_back({6 * L, ControlType::ControlChange, 11, 80});
    ctl.push_back({6 * L, ControlType::ControlChange, 7, 100});  // as before B
    ctl.push_back({6 * L, ControlType::ControlChange, 64, 1});   // C sets its own
    ctl.push_back({7 * L, ControlType::ControlChange, 123, 0});  // all notes off
    ctl.push_back({7 * L, ControlType::PolyPressure, 60, 9});
    ctl.push_back({7 * L, ControlType::PitchBend, 0, 0});
    set.tracks[0].sortEvents();
    CHECK(roundTrip(set, b, &out) == 0);
    CHECK((out.tracks[0].controls == std::vector<ControlEvent>{{0, ControlType::ControlChange, 7, 100},
                                                               {2 * L, ControlType::PitchBend, 0, 512},
                                                               {4 * L, ControlType::ProgramChange, 40, 0},
                                                               {4 * L, ControlType::ControlChange, 64, 127},
                                                               {4 * L, ControlType::ControlChange, 11, 80},
                                                               {4 * L, ControlType::PitchBend, 0, 0}}));
    CHECK(out.timeMap.tempos().size() == 3 && out.timeMap.microsAt(4 * L - 1) == set.timeMap.microsAt(0));
    CHECK(out.timeMap.microsAt(4 * L) == set.timeMap.microsAt(8 * L) && out.timeMap.microsAt(6 * L) == set.timeMap.microsAt(10 * L));
    CHECK(out.timeMap.meterAtBar(3).numerator == 4 && out.timeMap.meterAtBar(4).numerator == 2);
    CHECK((out.keyChanges == std::vector<KeyChange>{{4, {2, "minor"}}, {8, {7, "major"}}}));
    pv = previewSectionEdit(set, b);
    CHECK(pv.ok() && pv->text().find("6 settings made in the deleted bars stay for the music after them") != std::string::npos);
    CHECK(pv->text().find("1 tempo change goes with the deleted bars") != std::string::npos);

    // The same settings in the last section go with it.
    Composition tail = c;
    tail.timeMap.setTempo(13 * L, 90.0);
    tail.keyChanges.push_back({13, {2, "minor"}});
    tail.tracks[0].controls.push_back({13 * L, ControlType::ProgramChange, 40, 0});
    CHECK(roundTrip(tail, SectionEditRequest{SectionOp::Delete, 3, 0}, &out) == 0);
    CHECK(out.timeMap.tempos().size() == 1 && out.keyChanges == c.keyChanges && out.tracks[0].controls == c.tracks[0].controls);

    // The first section: the tempo of bar 2 becomes the song's first tempo, which the song then states itself.
    Composition head = c;
    head.tempoDeclared = false;
    head.timeMap.setTempo(L, 90.0);
    CHECK(roundTrip(head, SectionEditRequest{SectionOp::Delete, 0, 0}, &out) == 0);
    CHECK(out.tempoDeclared && out.timeMap.tempos().size() == 1 && out.timeMap.microsAt(0) == head.timeMap.microsAt(L));
    CHECK((out.tracks[0].controls.front() == ControlEvent{0, ControlType::ControlChange, 7, 100}));

    // Refusals.
    Composition one = c;
    one.sections.resize(1);
    CHECK(refusedUnchanged(one, SectionEditRequest{SectionOp::Delete, 0, 0}, "section.last_section") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Delete, 1, 0, ContentPolicy::StayInPlace, ContentPolicy::FollowSection}, "section.bad_policy") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Delete, 1, 0, ContentPolicy::FollowSection, ContentPolicy::StayInPlace}, "section.bad_policy") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Delete, 4, 0}, "section.bad_index") == 0);
    Composition mt = c;
    mt.timeMap.setMeter(10, 3, 4);
    CHECK(refusedUnchanged(mt, b, "section.meter_varies") == 0);
    CHECK(previewSectionEdit(mt, b).error().message.find("bar 11") != std::string::npos);
    Composition lt = c;
    lt.tracks[1].locked = true;
    CHECK(refusedUnchanged(lt, b, "section.locked") == 0);
    // Only a controller event of the locked track would change.
    Composition lctl = c;
    Track pedal;
    pedal.id = lctl.allocateId();
    pedal.name = "pedal";
    pedal.locked = true;
    pedal.controls.push_back({5 * L, ControlType::ControlChange, 64, 127});
    lctl.tracks.push_back(pedal);
    CHECK(refusedUnchanged(lctl, b, "section.locked") == 0);
    for (std::size_t i : {std::size_t{1}, std::size_t{2}}) {  // the section itself, or a later one that would move
        Composition ls = c;
        ls.sections[i].locked = true;
        CHECK(refusedUnchanged(ls, b, "section.locked") == 0);
    }
    Composition early = c;
    early.sections[0].locked = true;  // an earlier one is not touched
    CHECK(roundTrip(early, b, &out) == 0);
    Composition ln = c;
    for (auto& n : ln.tracks[0].notes)
        if (n.start == 5 * L) n.locked = true;
    CHECK(refusedUnchanged(ln, b, "section.locked") == 0);
    Composition lch = c;
    lch.chords[1].locked = true;
    CHECK(refusedUnchanged(lch, b, "section.locked") == 0);
    Composition range = c;
    RegionLock rl;
    rl.id = "rl1";
    rl.start = 9 * L;
    rl.end = 10 * L;
    rl.reason = "approved";
    CHECK(setRegionLocks(range, {rl}).ok());
    CHECK(refusedUnchanged(range, b, "section.locked") == 0);
    return 0;
}

int checkLocks() {
    const Composition c = fixture();
    // Locked track with notes after the edit: shifting them is refused; markers-only allowed.
    Composition lt = c;
    lt.tracks[1].locked = true;
    CHECK(refusedUnchanged(lt, SectionEditRequest{SectionOp::Move, 2, 1}, "section.locked") == 0);
    CHECK(refusedUnchanged(lt, SectionEditRequest{SectionOp::Duplicate, 3, 0}, "section.locked") == 0);  // copies on a locked track
    Composition out;
    CHECK(roundTrip(lt, SectionEditRequest{SectionOp::Move, 2, 1, ContentPolicy::StayInPlace, ContentPolicy::FollowSection}, &out) == 0);
    {
        auto pv = previewSectionEdit(lt, SectionEditRequest{SectionOp::Move, 2, 1});
        CHECK(!pv.ok() && pv.error().message.find("'bass'") != std::string::npos);
    }
    // Growing the last section moves nothing on the locked track: allowed.
    CHECK(roundTrip(lt, SectionEditRequest{SectionOp::Resize, 3, 5}, &out) == 0);

    // Locked note inside the moved range.
    Composition ln = c;
    ln.tracks[0].notes[9].locked = true;  // bar 10 (C)
    CHECK(refusedUnchanged(ln, SectionEditRequest{SectionOp::Move, 2, 1}, "section.locked") == 0);
    CHECK(refusedUnchanged(ln, SectionEditRequest{SectionOp::Resize, 0, 2}, "section.locked") == 0);
    CHECK(roundTrip(ln, SectionEditRequest{SectionOp::Resize, 3, 2}, &out) == 0);  // edit after it: allowed

    // Locked chord.
    Composition lc = c;
    lc.chords[2].locked = true;
    CHECK(refusedUnchanged(lc, SectionEditRequest{SectionOp::Move, 2, 1}, "section.locked") == 0);
    CHECK(roundTrip(lc, SectionEditRequest{SectionOp::Move, 2, 1, ContentPolicy::FollowSection, ContentPolicy::StayInPlace}, &out) == 0);
    // Shrinking the bars a locked chord spans shortens it: refused.
    CHECK(refusedUnchanged(lc, SectionEditRequest{SectionOp::Resize, 2, 3}, "section.locked") == 0);

    // Locked section: moving, resizing or splitting it, or shifting it, is refused; duplicating it is allowed.
    Composition ls = c;
    ls.sections[2].locked = true;
    CHECK(refusedUnchanged(ls, SectionEditRequest{SectionOp::Move, 2, 0}, "section.locked") == 0);
    CHECK(refusedUnchanged(ls, SectionEditRequest{SectionOp::Resize, 2, 5}, "section.locked") == 0);
    CHECK(refusedUnchanged(ls, SectionEditRequest{SectionOp::Split, 2, 2}, "section.locked") == 0);
    CHECK(refusedUnchanged(ls, SectionEditRequest{SectionOp::Duplicate, 0, 0}, "section.locked") == 0);
    CHECK(refusedUnchanged(ls, SectionEditRequest{SectionOp::Move, 3, 1, ContentPolicy::StayInPlace, ContentPolicy::StayInPlace}, "section.locked") == 0);  // shifts C
    CHECK(roundTrip(ls, SectionEditRequest{SectionOp::Duplicate, 2, 0}, &out) == 0);
    CHECK(out.sections[2].locked && !out.sections[3].locked);
    CHECK(roundTrip(ls, SectionEditRequest{SectionOp::Resize, 3, 6}, &out) == 0);

    // Many locked items: all reported (first 20, then a count), nothing applied.
    Composition many = c;
    for (auto& n : many.tracks[0].notes) n.locked = true;
    for (auto& n : many.tracks[1].notes) n.locked = true;
    auto pv = previewSectionEdit(many, SectionEditRequest{SectionOp::Move, 0, 4});
    CHECK(!pv.ok() && pv.error().code == "section.locked" && pv.error().message.find("more") != std::string::npos);
    return 0;
}

int checkStaleAndStructure() {
    const Composition c = fixture();
    const SectionEditRequest r{SectionOp::Move, 2, 1};
    auto pv = previewSectionEdit(c, r);
    CHECK(pv.ok());
    Composition changed = c;
    changed.tracks[0].notes[0].velocity = 1;
    const Composition snapshot = changed;
    const auto st = commitSectionEdit(changed, r, pv->baseFingerprint);
    CHECK(!st.ok() && st.error().code == "section.stale_preview" && same(changed, snapshot));

    Composition ov = c;
    ov.sections[1].bars = 5;  // B overlaps C
    CHECK(refusedUnchanged(ov, r, "section.overlap") == 0);
    CHECK(refusedUnchanged(c, SectionEditRequest{SectionOp::Move, 7, 0}, "section.bad_index") == 0);

    // Meter change after the affected bar: refused when content follows, markers-only allowed.
    Composition mt = c;
    mt.timeMap.setMeter(10, 3, 4);
    CHECK(refusedUnchanged(mt, r, "section.meter_varies") == 0);
    Composition out;
    CHECK(roundTrip(mt, SectionEditRequest{SectionOp::Move, 2, 1, ContentPolicy::StayInPlace, ContentPolicy::StayInPlace}, &out) == 0);
    // A meter change before the affected range is fine.
    Composition early = c;
    early.timeMap.setMeter(0, 4, 4);
    CHECK(roundTrip(early, r, &out) == 0);

    // Tempo change after the first affected bar: notice, tempo map unchanged.
    Composition tp = c;
    tp.timeMap.setTempo(9 * L, 90.0);
    auto tpv = previewSectionEdit(tp, r);
    CHECK(tpv.ok() && tpv->result.timeMap.tempos().size() == tp.timeMap.tempos().size());
    CHECK(tpv->text().find("tempo changes after bar 5 stay at their positions") != std::string::npos);
    return 0;
}

int checkPerformance() {
    Composition c = fixture();
    for (int t = 0; t < 7; ++t) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = "t" + std::to_string(t);
        for (int i = 0; i < 1500; ++i) tr.notes.push_back({c.allocateId(), static_cast<Tick>(i) * 20, 120, 40 + (i % 40), 90});
        c.tracks.push_back(tr);
    }
    const auto t0 = std::chrono::steady_clock::now();
    auto pv = previewSectionEdit(c, SectionEditRequest{SectionOp::Duplicate, 0, 0});
    const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    CHECK(pv.ok());
    std::printf("section_edit_check: preview of %d notes took %.2f ms (measurement)\n", 7 * 1500 + 33, ms);
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
    CHECK(ms < 1000.0);
#endif
    return 0;
}

}  // namespace

MG_TEST_MAIN(section_edit_check) {
    CHECK(checkMove() == 0);
    CHECK(checkDuplicate() == 0);
    CHECK(checkResizeSplit() == 0);
    CHECK(checkDelete() == 0);
    CHECK(checkDeleteOrder() == 0);
    CHECK(checkLocks() == 0);
    CHECK(checkStaleAndStructure() == 0);
    CHECK(checkPerformance() == 0);
    std::printf("section_edit_check: OK\n");
    return 0;
}
