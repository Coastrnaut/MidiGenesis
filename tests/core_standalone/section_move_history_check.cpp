// MG-1643 AC-3 (backlog.cap_0231.ac03_section_move_one_change): moving a section is reported in history as one move,
// not as many note changes. Qt-free; links only mg_core; memory workspace, fixed clock.
// Song: Intro (bars 1-4), Verse (5-8), Chorus (9-16), Bridge (17-24), one note per section on each of Piano and Bass.
// 1. the MG-437 section edit moves Chorus after Bridge, committed as one version: its history entry names 1 move
//    (Chorus, bar 9 -> bar 17, 2 notes) and no note change, while the identity diff (MG-383) still lists every shifted
//    note as moved (unchanged output);
// 2. the same move plus one pitch change inside the moved section: 1 move and exactly 1 changed note in the summary;
// 3. a plain shift of the Verse notes by one bar (no reorder): no move, summary as the identity diff gives it;
// 4. two moves in one version (Intro and Verse to the end): both named.
// Planted faults: (e) detection off -> step 1 lists note changes; (f) the rest of the version dropped -> step 2 hides
// the pitch change. Each fails this check.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <string>

#include "midigenesis/arrange/section_edit.h"
#include "midigenesis/workspace/history_search.h"
#include "midigenesis/workspace/version_diff.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

constexpr mg::Tick kBar = 1920;  // 4/4 at 480 ppq

mg::Composition song() {
    mg::Composition c;
    c.title = "Moves";
    for (const char* name : {"Piano", "Bass"}) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = name;
        t.program = std::string(name) == "Bass" ? 33 : 0;
        t.channel = static_cast<int>(c.tracks.size());
        c.tracks.push_back(t);
    }
    struct S { const char* label; const char* type; int start, bars; };
    for (const S s : {S{"Intro", "intro", 0, 4}, S{"Verse", "verse", 4, 4}, S{"Chorus", "chorus", 8, 8}, S{"Bridge", "bridge", 16, 8}}) {
        mg::Section sec;
        sec.label = s.label;
        sec.type = s.type;
        sec.startBar = s.start;
        sec.bars = s.bars;
        c.sections.push_back(sec);
        for (std::size_t t = 0; t < c.tracks.size(); ++t) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = (s.start + 1) * kBar + static_cast<mg::Tick>(t) * 480;
            n.duration = 240;
            n.pitch = 48 + static_cast<int>(t) * 12 + s.start;
            c.tracks[t].notes.push_back(n);
        }
    }
    for (auto& t : c.tracks) t.sortEvents();
    return c;
}

mg::Result<CommitResult> commitScore(WorkspaceService& s, const std::string& branch, const std::function<bool(mg::Composition&)>& change) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    mg::Composition score = snap->envelope.score;
    if (!change(score)) return mg::Result<CommitResult>::fail("test.change", "the edit was refused");
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = snap->token.str();
    auto env = envelopeFromScore(score, snap->envelope.constraints);
    if (!env.ok()) return env.error();
    r.proposed = std::move(env).take();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "edit";
    return s.commit(r, Actor::user());
}

// MG-437 move of the section at `index` to before `before` (sections.size() = after the last), notes and harmony follow.
bool moveSection(mg::Composition& c, std::size_t index, int before) {
    mg::arrange::SectionEditRequest r;
    r.op = mg::arrange::SectionOp::Move;
    r.section = index;
    r.value = before;
    auto p = mg::arrange::previewSectionEdit(c, r);
    if (!p.ok()) {
        std::fprintf(stderr, "section edit refused: %s\n", p.error().message.c_str());
        return false;
    }
    c = p->result;
    return true;
}

std::size_t indexOf(const mg::Composition& c, const std::string& label) {
    for (std::size_t i = 0; i < c.sections.size(); ++i)
        if (c.sections[i].label == label) return i;
    return c.sections.size();
}

const HistoryEntry* entryOf(const HistoryIndex& index, const RevisionId& rev) {
    for (const auto& e : index.entries())
        if (e.revision == rev) return &e;
    return nullptr;
}

bool contains(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

int run() {
    MemoryWorkspaceStore store;
    std::int64_t now = 1'800'000'000'000;
    auto svc = WorkspaceService::create(store, "Moves", processIdGenerator(), [&] { return UtcTime{now += 1000}; });
    CHECK(svc.ok());
    auto& s = svc.value();
    auto base = commitScore(s, "main", [](mg::Composition& c) { c = song(); return true; });
    CHECK(base.ok());
    CHECK(s.createBranch("pitch", BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(s.createBranch("shift", BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(s.createBranch("two", BranchKind::Draft, "main", Actor::user()).ok());

    // 1. One move.
    auto moved = commitScore(s, "main", [](mg::Composition& c) { return moveSection(c, indexOf(c, "Chorus"), static_cast<int>(c.sections.size())); });
    CHECK(moved.ok());
    // 2. Move plus one pitch change inside the moved section.
    mg::StableId changedNote = 0;
    auto pitch = commitScore(s, "pitch", [&](mg::Composition& c) {
        const mg::Tick chorusStart = 9 * kBar;  // the Chorus Piano note (bar 10) before the move
        for (auto& n : c.tracks[0].notes)
            if (n.start == chorusStart) { n.pitch += 1; changedNote = n.id; }
        return changedNote != 0 && moveSection(c, indexOf(c, "Chorus"), static_cast<int>(c.sections.size()));
    });
    CHECK(pitch.ok());
    // 3. A plain shift of the Verse notes by one bar.
    auto shift = commitScore(s, "shift", [](mg::Composition& c) {
        for (auto& t : c.tracks)
            for (auto& n : t.notes)
                if (n.start >= 4 * kBar && n.start < 8 * kBar) n.start += kBar;
        for (auto& t : c.tracks) t.sortEvents();
        return true;
    });
    CHECK(shift.ok());
    // 4. Two moves: Intro to the end, then Verse to the end.
    auto two = commitScore(s, "two", [](mg::Composition& c) {
        return moveSection(c, indexOf(c, "Intro"), static_cast<int>(c.sections.size())) &&
               moveSection(c, indexOf(c, "Verse"), static_cast<int>(c.sections.size()));
    });
    CHECK(two.ok());

    const auto seqBefore = store.read().value()->maxSequence().value();
    auto built = HistoryIndex::build(s);
    CHECK(built.ok());
    const HistoryIndex& index = built.value();
    CHECK(store.read().value()->maxSequence().value() == seqBefore);  // reading history writes nothing

    // 1.
    const HistoryEntry* e1 = entryOf(index, moved->revision);
    CHECK(e1 != nullptr);
    CHECK(e1->sectionMoves.size() == 1);
    CHECK((e1->sectionMoves[0] == SectionMove{"Chorus", 9, 17, 2}));
    CHECK(e1->summary == "Moved section 'Chorus' from bar 9 to bar 17 (2 notes).");
    CHECK(!contains(e1->summary, "Notes:"));
    // The two-version comparison is unchanged: every shifted Chorus and Bridge note is a moved note.
    auto diff = diffVersions(s, base->revision.str(), moved->revision.str());
    CHECK(diff.ok());
    CHECK(diff->count(DiffKind::Moved) == 4);
    CHECK(diff->notes.size() == 4);
    // 2.
    const HistoryEntry* e2 = entryOf(index, pitch->revision);
    CHECK(e2 != nullptr);
    CHECK(e2->sectionMoves.size() == 1);
    CHECK(e2->sectionMoves[0].label == "Chorus");
    CHECK(contains(e2->summary, "Moved section 'Chorus' from bar 9 to bar 17 (2 notes)."));
    CHECK(contains(e2->summary, "Notes: 0 added, 0 removed, 0 moved, 1 changed."));
    // 3.
    const HistoryEntry* e3 = entryOf(index, shift->revision);
    CHECK(e3 != nullptr);
    CHECK(e3->sectionMoves.empty());
    auto shiftDiff = diffVersions(s, base->revision.str(), shift->revision.str());
    CHECK(shiftDiff.ok());
    CHECK(e3->summary == shiftDiff->summary());
    // 4.
    const HistoryEntry* e4 = entryOf(index, two->revision);
    CHECK(e4 != nullptr);
    CHECK(e4->sectionMoves.size() == 2);
    CHECK((e4->sectionMoves[0] == SectionMove{"Intro", 1, 17, 2}));
    CHECK((e4->sectionMoves[1] == SectionMove{"Verse", 5, 21, 2}));
    CHECK(!contains(e4->summary, "Notes:"));
    // A version that changes no section order (the initial song) has no move.
    const HistoryEntry* e0 = entryOf(index, base->revision);
    CHECK(e0 != nullptr);
    CHECK(e0->sectionMoves.empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN(section_move_history_check) {
    if (run() != 0) return 1;
    std::printf("section_move_history_check: OK\n");
    return 0;
}
