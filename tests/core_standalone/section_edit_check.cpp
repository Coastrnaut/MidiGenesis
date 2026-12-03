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
    CHECK(checkLocks() == 0);
    CHECK(checkStaleAndStructure() == 0);
    CHECK(checkPerformance() == 0);
    std::printf("section_edit_check: OK\n");
    return 0;
}
