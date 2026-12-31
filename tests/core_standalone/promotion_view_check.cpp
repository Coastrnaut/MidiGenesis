// Qt-free MG-2481 check (specs/2481-mg-2481-extends-mg-388-candidate-promotion): promotion preview states and note
// delta, and the note lineage of a promoted alternative. An assistant (`bass`) saves a candidate that raises note 5,
// softens note 6, removes note 7 and adds one note; the person may then promote it with MG-388's promoteCandidate.
// Modes:
//   preview          AC-1: ready with exactly the 4 note changes and their values, target head named, stale, not a
//                    candidate, name taken, already promoted (after the person's promotion); unknown version refused;
//                    previews store nothing.
//   preview-planted  the same oracle against MG-388's view (hash check only, no delta) must fail.
//   lineage          AC-2: after promotion and one later edit of note 5 on the alternative, every head note's origin
//                    equals the oracle, the removed note is listed, main is refused; nothing stored.
//   lineage-planted  the same oracle with every note credited to the candidate must fail.
// MG-3025 (specs/3025-mg-3025-cap-workspace-locks-promotion-preview-eng):
//   timing     a moved, a lengthened and a new note with bar.beat.tick and length on both sides, worked out by hand; a
//              candidate that starts 3/4 in bar 5 and changes only the pitch of the note at tick 9600: 6.1.0, then 6.2.0.
//   conflicts  six pairs of a target edit and a candidate edit with the conflicts written down by hand, which are also those of
//              staging; no target, nothing to take, and a wrong content hash (not checked, never "no conflicts").
// MG-5379 (specs/5379-mg-5379-promote-window-shows-changes-and-conflicts):
//   words      the same in a person's words, each text written down by hand: removed, longer, other pitch, moved and new notes, a note that
//              goes to another part, a beat in 6/8; four conflicts, none, and conflicts that could not be checked.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/promotion_view.h"
#include "midigenesis/workspace/promotion_words.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

mg::Composition song() {
    mg::Composition c;
    c.title = "Promote view";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 40 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Result<CommitResult> edit(WorkspaceService& s, const std::string& branch, const std::function<void(mg::Composition&)>& f,
                              ChangeKind kind = ChangeKind::ManualEdit) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    mg::Composition c = snap.value().envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = snap.value().token.str();
    r.proposed = envelopeFromScore(c, snap.value().envelope.constraints).value();
    r.kind = kind;
    r.reason = "edit";
    return s.commit(r, Actor::user());
}

std::size_t events(WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    Snapshot base;
    SavedCandidate cand;
    mg::StableId n5 = 0, n6 = 0, n7 = 0, added = 0;
};

int build(Fixture& f) {
    f.svc.emplace(WorkspaceService::create(f.store, "Promote view").take());
    CHECK(edit(*f.svc, "main", [](mg::Composition& c) { c = song(); }).ok());
    f.base = f.svc->snapshot("main").take();
    mg::Composition c = f.base.envelope.score;
    auto& notes = c.tracks[0].notes;
    f.n5 = notes[5].id;
    f.n6 = notes[6].id;
    f.n7 = notes[7].id;
    notes[5].pitch += 7;
    notes[6].velocity = 60;
    notes.erase(notes.begin() + 7);
    mg::Note n;
    n.id = c.allocateId();
    n.start = 8 * 480;
    n.duration = 240;
    n.pitch = 52;
    notes.push_back(n);
    f.added = n.id;
    c.tracks[0].name = "Bass low";  // one non-note change
    auto saved = saveCandidate(*f.svc, f.base, "candidate/bass", envelopeFromScore(c).take(), "bass", "darker bass", "notes 5-8");
    CHECK(saved.ok());
    f.cand = saved.value();
    return 0;
}

PromotionRequest request(const Fixture& f, std::string name = "Darker") { return {f.cand.revision.str(), f.cand.hash, std::move(name), "", "keep", std::nullopt}; }

using PreviewFn = std::function<mg::Result<PromotionPreview>(WorkspaceService&, const PromotionRequest&, const std::optional<std::string>&)>;
// Planted fault: MG-388's view - the hash check only (ready or refused), no delta, no other states.
mg::Result<PromotionPreview> hashOnly(WorkspaceService& s, const PromotionRequest& r, const std::optional<std::string>& target) {
    auto snap = s.snapshotAt(r.candidate);
    if (!snap.ok()) return snap.error();
    PromotionPreview p;
    p.candidate = snap.value().revision.id;
    p.candidateHash = snap.value().revision.envelopeHash;
    p.chosenHash = r.candidateHash;
    p.author = snap.value().revision.author;
    if (p.author.rfind("agent:", 0) == 0) p.role = p.author.substr(6);
    if (!snap.value().revision.parents.empty()) {
        auto base = s.snapshotAt(snap.value().revision.parents.front().str());
        if (!base.ok()) return base.error();
        p.base = base.value().revision.id;
        p.baseHash = base.value().revision.envelopeHash;
    }
    if (target) {
        auto th = s.snapshot(*target);
        if (!th.ok()) return th.error();
        p.targetBranch = *target;
        p.targetHead = th.value().revision.id;
    }
    p.state = snap.value().revision.envelopeHash == r.candidateHash ? PromotionState::Ready : PromotionState::Stale;
    return p;
}

const mg::ws::NoteChange* changeOf(const PromotionPreview& p, mg::StableId id) {
    for (const auto& c : p.notes)
        if (c.note == id) return &c;
    return nullptr;
}

int checkPreview(const PreviewFn& preview) {
    Fixture f;
    if (build(f) != 0) return 1;
    auto& s = *f.svc;
    const std::size_t e0 = events(f.store);
    auto ready = preview(s, request(f), std::string("main"));
    CHECK(ready.ok() && ready.value().state == PromotionState::Ready && ready.value().deltaCurrent);
    const auto& p = ready.value();
    CHECK(p.role == "bass" && p.base == f.base.revision.id && p.baseHash == f.base.revision.envelopeHash && p.candidateHash == f.cand.hash);
    CHECK(p.targetHead == f.base.revision.id);
    CHECK(p.notes.size() == 4 && p.count(DiffKind::Added) == 1 && p.count(DiffKind::Removed) == 1 && p.count(DiffKind::Modified) == 2);
    const auto* c5 = changeOf(p, f.n5);
    CHECK(c5 && c5->before && c5->after && c5->before->pitch == 45 && c5->after->pitch == 52);
    const auto* c6 = changeOf(p, f.n6);
    CHECK(c6 && c6->after && c6->after->velocity == 60 && (c6->fields == std::vector<std::string>{"velocity"}));
    CHECK(changeOf(p, f.n7) && changeOf(p, f.n7)->kind == DiffKind::Removed && changeOf(p, f.added)->kind == DiffKind::Added);
    CHECK(p.otherChanges == 1 && p.text().find("1 added, 1 removed, 2 modified, 0 moved notes; 1 other changes") != std::string::npos);
    auto r = request(f);
    r.candidateHash = std::string(64, 'a');
    auto stale = preview(s, r, std::nullopt);
    CHECK(stale.ok() && stale.value().state == PromotionState::Stale && !stale.value().deltaCurrent && stale.value().notes.size() == 4);
    r = request(f);
    r.candidate = f.base.revision.id.str();
    r.candidateHash = f.base.revision.envelopeHash;
    CHECK(preview(s, r, std::nullopt).value().state == PromotionState::NotCandidate);
    CHECK(preview(s, request(f, "MAIN"), std::nullopt).value().state == PromotionState::NameTaken);
    r = request(f);
    r.candidate = "rev_" + std::string(36, '0');
    CHECK(!preview(s, r, std::nullopt).ok());
    CHECK(events(f.store) == e0);  // previews store nothing
    // The person promotes (MG-388, explicit act); the preview then says already promoted.
    auto done = s.promoteCandidate(request(f), Actor::user());
    CHECK(done.ok());
    auto again = preview(s, request(f, "Other"), std::nullopt);
    CHECK(again.ok() && again.value().state == PromotionState::AlreadyPromoted && again.value().promotedTo == done.value().branch.id.str());
    return 0;
}

using LineageFn = std::function<mg::Result<PromotionLineage>(WorkspaceService&, std::string_view)>;
// Planted fault: what the hash alone can say - every note came with the promoted candidate.
mg::Result<PromotionLineage> allCandidate(WorkspaceService& s, std::string_view branch) {
    auto real = promotionLineage(s, branch);
    if (!real.ok()) return real.error();
    auto l = real.value();
    for (auto& e : l.entries) {
        e.origin = NoteOrigin::Candidate;
        e.revision = l.candidate;
    }
    l.removed.clear();
    return l;
}

int checkLineage(const LineageFn& lineage) {
    Fixture f;
    if (build(f) != 0) return 1;
    auto& s = *f.svc;
    auto done = s.promoteCandidate(request(f), Actor::user());
    CHECK(done.ok());
    auto later = edit(s, "Darker", [&](mg::Composition& c) {
        for (auto& n : c.tracks[0].notes)
            if (n.id == f.n5) n.pitch -= 1;
    });
    CHECK(later.ok());
    const std::size_t e0 = events(f.store);
    auto l = lineage(s, "Darker");
    CHECK(l.ok() && l.value().candidate == f.cand.revision && l.value().base == f.base.revision.id && l.value().head == later.value().revision);
    std::map<mg::StableId, const LineageEntry*> by;
    for (const auto& e : l.value().entries) by[e.note] = &e;
    CHECK(by.size() == 8);
    for (const auto& [id, e] : by) {
        if (id == f.n5) {
            CHECK(e->origin == NoteOrigin::Later && e->revision == later.value().revision && e->alsoCandidate);
        } else if (id == f.n6 || id == f.added) {
            CHECK(e->origin == NoteOrigin::Candidate && e->revision == f.cand.revision);
        } else {
            CHECK(e->origin == NoteOrigin::Base && e->revision == f.base.revision.id && e->fields.empty());
        }
    }
    CHECK((l.value().removed == std::vector<mg::StableId>{f.n7}));
    CHECK(!promotionLineage(s, "main").ok() && promotionLineage(s, "main").error().code == "ws.promote.lineage");
    CHECK(events(f.store) == e0);
    f.store.setReadOnly(true);
    CHECK(promotionLineage(s, "Darker").ok());
    return 0;
}

using Edit = std::function<void(mg::Composition&)>;

// The song of the MG-2481 modes with a note at tick 9600 and a chord in bar 2; `mine` is stored on main after the candidate.
struct Pair {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    SavedCandidate cand;
    std::vector<mg::StableId> ids;  // notes 0..7 at tick i * 480, then the one at 9600
};
int buildPair(Pair& p, const Edit& mine, const Edit& theirs, ChangeKind kind = ChangeKind::ManualEdit) {
    p.svc.emplace(WorkspaceService::create(p.store, "Promote view").take());
    CHECK(edit(*p.svc, "main", [](mg::Composition& c) {
        c = song();
        mg::Note far = c.tracks[0].notes.back();
        far.id = c.allocateId();
        far.start = 9600;
        c.tracks[0].notes.push_back(far);
        mg::ChordEvent chord;
        chord.start = 1920;
        chord.duration = 1920;
        chord.symbol = "Am";
        c.chords.push_back(chord);
    }).ok());
    const Snapshot base = p.svc->snapshot("main").take();
    for (const auto& n : base.envelope.score.tracks[0].notes) p.ids.push_back(n.id);
    mg::Composition c = base.envelope.score;
    theirs(c);
    auto saved = saveCandidate(*p.svc, base, "candidate/bass", envelopeFromScore(c).take(), "bass", "darker bass", "notes 5-8");
    CHECK(saved.ok());
    p.cand = saved.value();
    if (mine) CHECK(edit(*p.svc, "main", mine, kind).ok());
    return 0;
}
mg::Result<PromotionPreview> previewOf(Pair& p, const std::optional<std::string>& target) {
    return previewPromotion(*p.svc, {p.cand.revision.str(), p.cand.hash, "Darker", "", "keep", std::nullopt}, target);
}
void addNote(mg::Composition& c, mg::Tick start, int pitch) {
    mg::Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = 240;
    n.pitch = pitch;
    c.tracks[0].notes.push_back(n);
}
bool has(const std::string& text, const std::string& line) { return ("\n" + text + "\n").find("\n" + line + "\n") != std::string::npos; }

int checkTiming() {
    Pair p;
    if (buildPair(p, nullptr, [](mg::Composition& c) {
            auto& n = c.tracks[0].notes;
            n[4].start += 960;     // 2.1.0 -> 2.3.0
            n[2].duration = 480;   // stays at 1.3.0
            addNote(c, 3840, 52);  // 3.1.0
        }) != 0) return 1;
    const auto preview = previewOf(p, std::nullopt);
    CHECK(preview.ok());
    const PromotionPreview& v = preview.value();
    CHECK(v.notes.size() == 3 && v.timing.size() == 3);
    for (std::size_t i = 0; i < 3; ++i) CHECK(v.timing[i].note == v.notes[i].note);
    const auto id = [&](std::size_t i) { return std::to_string(p.ids[i]); };
    const std::string text = v.detailText();
    CHECK(has(text, "note " + id(2) + ": 1.3.0 len 240 -> 1.3.0 len 480"));
    CHECK(has(text, "note " + id(4) + ": 2.1.0 len 240 -> 2.3.0 len 240"));
    CHECK(has(text, "note " + std::to_string(v.notes[2].note) + ": - -> 3.1.0 len 240"));
    CHECK(!v.timing[2].before && v.timing[2].after && v.timing[2].after->length == 240);

    Pair m;
    if (buildPair(m, nullptr, [](mg::Composition& c) {
            c.timeMap.setMeter(4, 3, 4);  // bar 5: tick 7680; bar 6: tick 9120
            c.tracks[0].notes[8].pitch += 1;
            c.tracks[0].notes.erase(c.tracks[0].notes.begin() + 7);
        }) != 0) return 1;
    const auto metre = previewOf(m, std::nullopt);
    CHECK(metre.ok() && metre.value().timing.size() == 2);
    const std::string moved = metre.value().detailText();
    CHECK(has(moved, "note " + std::to_string(m.ids[7]) + ": 2.4.0 len 240 -> -"));
    CHECK(has(moved, "note " + std::to_string(m.ids[8]) + ": 6.1.0 len 240 -> 6.2.0 len 240 (same place; the bar count changed)"));
    return 0;
}

int checkConflicts() {
    struct Case {
        const char* what;
        Edit mine, theirs;
        std::size_t note;           // the index of the note in conflict (npos: none)
        std::string line;           // the one conflict line, with # for the number of the note; empty: none
    };
    const auto pitch = [](std::size_t i, int by) { return Edit([=](mg::Composition& c) { c.tracks[0].notes[i].pitch += by; }); };
    const auto chord = [](const char* symbol) { return Edit([=](mg::Composition& c) { c.chords[0].symbol = symbol; }); };
    const Case cases[] = {
        {"the same change on both sides", pitch(5, 2), pitch(5, 2), 5, ""},
        {"a lock on the target only", [](mg::Composition& c) { c.tracks[0].notes[6].locked = true; },
         [](mg::Composition& c) { c.tracks[0].notes[6].velocity = 60; }, 6, "conflict note # (locked): target no field; candidate velocity"},
        {"removed on the target, changed in the candidate", [](mg::Composition& c) { c.tracks[0].notes.erase(c.tracks[0].notes.begin() + 7); },
         pitch(7, 3), 7, "conflict note # (delete_modify): target removed; candidate pitch"},
        {"new notes with one number", [](mg::Composition& c) { addNote(c, 3840, 52); }, [](mg::Composition& c) { addNote(c, 5760, 55); }, 0, ""},
        {"a chord changed on both sides", chord("F"), chord("Dm"), 0, "conflict chord 1920 (both_changed)"},
        {"a note changed on both sides, others on one", [](mg::Composition& c) { c.tracks[0].notes[3].pitch += 5; c.tracks[0].notes[1].pitch += 1; },
         [](mg::Composition& c) { c.tracks[0].notes[3].pitch -= 5; c.tracks[0].notes[3].duration = 480; c.tracks[0].notes[2].pitch += 1; }, 3,
         "conflict note # (both_changed): target pitch; candidate duration, pitch"},
    };
    for (const Case& k : cases) {
        Pair p;
        const bool locks = std::string(k.what) == "a lock on the target only";  // stored as the lock change it is
        if (buildPair(p, k.mine, k.theirs, locks ? ChangeKind::LockChange : ChangeKind::ManualEdit) != 0) return 1;
        const std::size_t before = events(p.store);
        const auto preview = previewOf(p, std::string("main"));
        CHECK(preview.ok() && preview.value().targetCompared && preview.value().conflictsUnknown.empty());
        const std::string text = preview.value().detailText();
        std::string want = k.line.empty() ? "no conflicting edits" : k.line;
        if (const auto at = want.find('#'); at != std::string::npos) want.replace(at, 1, std::to_string(p.ids[k.note]));
        if (!has(text, want)) std::fprintf(stderr, "%s: expected \"%s\" in:\n%s\n", k.what, want.c_str(), text.c_str());
        CHECK(has(text, want));
        const auto staged = stagePromotion(*p.svc, "main", p.cand.revision.str(), p.cand.hash);
        CHECK(staged.ok());
        const auto& listed = preview.value().conflicts;
        const auto& real = staged.value().merge.conflicts;
        CHECK(listed.size() == (k.line.empty() ? 0u : 1u) && listed.size() == real.size());
        for (std::size_t i = 0; i < real.size(); ++i)
            CHECK(listed[i].kind == real[i].kind && listed[i].identity == real[i].identity && listed[i].reason == real[i].reason);
        CHECK(events(p.store) == before);  // stores nothing
    }
    Pair p;
    if (buildPair(p, pitch(5, 2), pitch(5, 4)) != 0) return 1;
    const auto alone = previewOf(p, std::nullopt);
    CHECK(alone.ok() && !alone.value().targetCompared && alone.value().conflicts.empty() && has(alone.value().detailText(), "no target compared"));
    const auto contained = previewOf(p, p.cand.branch);  // the draft itself: staging says that there is nothing to take
    CHECK(contained.ok() && contained.value().targetCompared && has(contained.value().detailText(), "no conflicting edits"));
    PromotionRequest wrong{p.cand.revision.str(), std::string(64, 'a'), "Darker", "", "keep", std::nullopt};
    const auto unknown = previewPromotion(*p.svc, wrong, std::string("main"));
    CHECK(unknown.ok() && !unknown.value().targetCompared && unknown.value().conflictsUnknown == "ws.promote.hash");
    CHECK(has(unknown.value().detailText(), "conflicts could not be checked (ws.promote.hash)"));
    CHECK(!has(unknown.value().detailText(), "no conflicting edits") && unknown.value().timing.size() == 1);
    return 0;
}

int checkWords() {
    const auto is = [](Pair& p, const char* what, const PromotionRequest& request, const std::optional<std::string>& target, const std::string& want) {
        const std::size_t before = events(p.store);
        const auto preview = previewPromotion(*p.svc, request, target);
        const auto text = preview.ok() ? promotionWords(*p.svc, preview.value(), "main") : mg::Result<std::string>(preview.error());
        const bool same = text.ok() && text.value() == want && events(p.store) == before;
        if (!same) std::fprintf(stderr, "%s: expected\n%s\nbut got\n%s\n", what, want.c_str(), text.ok() ? text.value().c_str() : text.error().code.c_str());
        return same;
    };
    const auto chosen = [](const Pair& p) { return PromotionRequest{p.cand.revision.str(), p.cand.hash, "", "", "", std::nullopt}; };
    const std::string half = ", length 0.5 quarter notes", changes = "Notes that the candidate changes: ";
    Pair notes;
    if (buildPair(notes, nullptr, [](mg::Composition& c) {
            auto& n = c.tracks[0].notes;
            n[4].start += 960;
            n[2].duration = 480;
            n[5].pitch += 1;
            addNote(c, 3960, 52);
            c.tracks[0].notes.erase(c.tracks[0].notes.begin());
        }) != 0) return 1;
    CHECK(is(notes, "changed notes", chosen(notes), std::nullopt,
             changes + "5\nBass: removed note, bar 1, beat 1" + half + "\nBass: bar 1, beat 3" + half +
                 " -> bar 1, beat 3, length 1 quarter note (changed: duration)\nBass: bar 2, beat 2" + half + " -> bar 2, beat 2" + half +
                 " (changed: pitch)\nBass: bar 2, beat 1" + half + " -> bar 2, beat 3" + half + " (changed: start)\nBass: new note, bar 3, beat 1.25" + half));
    Pair metre;
    if (buildPair(metre, nullptr, [](mg::Composition& c) {
            c.timeMap.setMeter(2, 6, 8);  // bar 3: tick 3840, a beat of 240 ticks
            addNote(c, 4200, 52);
        }) != 0) return 1;
    CHECK(is(metre, "6/8", chosen(metre), std::nullopt,
             changes + "1\nBass: new note, bar 3, beat 2.5" + half + "\nOther changes (chords, sections, parts, locks or settings): 1"));
    Pair part;
    if (buildPair(part, nullptr, [](mg::Composition& c) {
            mg::Track keys;
            keys.id = c.allocateId();
            keys.name = "Keys";
            keys.notes.push_back(c.tracks[0].notes[1]);
            c.tracks[0].notes.erase(c.tracks[0].notes.begin() + 1);
            c.tracks.push_back(keys);
        }) != 0) return 1;
    CHECK(is(part, "another part", chosen(part), std::nullopt,
             changes + "1\nBass to Keys: bar 1, beat 2" + half + " -> bar 1, beat 2" + half +
                 " (changed: track)\nOther changes (chords, sections, parts, locks or settings): 1"));

    struct Case {
        const char* what;
        Edit mine, theirs;
        std::string end;  // after the changed notes
    };
    const auto pitch = [](std::size_t i, int by) { return Edit([=](mg::Composition& c) { c.tracks[0].notes[i].pitch += by; }); };
    const auto chord = [](const char* symbol) { return Edit([=](mg::Composition& c) { c.chords[0].symbol = symbol; }); };
    const std::string one = "\n\nConflicts with branch main: 1\n", both = ": Changed differently on both branches since they split.";
    const Case cases[] = {
        {"the same change on both sides", pitch(5, 2), pitch(5, 2),
         "1\nBass: bar 2, beat 2" + half + " -> bar 2, beat 2" + half + " (changed: pitch)\n\nNo conflicts with branch main."},
        {"a lock on the target only", [](mg::Composition& c) { c.tracks[0].notes[6].locked = true; }, pitch(6, 1),
         "1\nBass: bar 2, beat 3" + half + " -> bar 2, beat 3" + half + " (changed: pitch)" + one +
             "Note in Bass, bar 2, beat 3: Locked on the target branch; unlock it there first to take the incoming change."},
        {"removed on the target", [](mg::Composition& c) { c.tracks[0].notes.erase(c.tracks[0].notes.begin() + 7); }, pitch(7, 3),
         "1\nBass: bar 2, beat 4" + half + " -> bar 2, beat 4" + half + " (changed: pitch)" + one +
             "Note in Bass, bar 2, beat 4: Removed on one branch and changed on the other."},
        {"a chord changed on both sides", chord("F"), chord("Dm"),
         "0\nOther changes (chords, sections, parts, locks or settings): 1" + one + "Chord at bar 2, beat 1" + both},
        {"a note changed on both sides", pitch(3, 5), pitch(3, -5),
         "1\nBass: bar 1, beat 4" + half + " -> bar 1, beat 4" + half + " (changed: pitch)" + one + "Note in Bass, bar 1, beat 4" + both},
    };
    for (const Case& k : cases) {
        Pair p;
        const bool locks = std::string(k.what) == "a lock on the target only";
        if (buildPair(p, k.mine, k.theirs, locks ? ChangeKind::LockChange : ChangeKind::ManualEdit) != 0) return 1;
        CHECK(is(p, k.what, chosen(p), std::string("main"), changes + k.end));
    }
    // A draft of two versions: a promotion takes both, so both are listed, not only the last one.
    Pair two;
    if (buildPair(two, nullptr, pitch(5, 1)) != 0) return 1;
    const auto first = two.svc->snapshot(two.cand.branch);
    CHECK(first.ok());
    mg::Composition more = first->envelope.score;
    more.tracks[0].notes[6].pitch += 1;
    ChangeRequest next;
    next.branch = two.cand.branch;
    next.baseToken = first->token.str();
    next.proposed = envelopeFromScore(more, first->envelope.constraints).value();
    next.kind = ChangeKind::AgentPatch;
    next.reason = "one more note";
    CHECK(two.svc->commit(next, Actor::agent("bass")).ok());
    const auto last = two.svc->snapshot(two.cand.branch);
    CHECK(last.ok());
    const auto both2 = previewWholeDraft(*two.svc, {last->revision.id.str(), last->revision.envelopeHash, "", "", "", std::nullopt}, "main");
    CHECK(both2.ok());
    const auto listed = promotionWords(*two.svc, both2.value(), "main");
    CHECK(listed.ok() && listed.value() == changes + "2\nBass: bar 2, beat 2" + half + " -> bar 2, beat 2" + half + " (changed: pitch)\nBass: bar 2, beat 3" + half +
                                               " -> bar 2, beat 3" + half + " (changed: pitch)\n\nNo conflicts with branch main.");
    Pair p;
    if (buildPair(p, pitch(5, 2), pitch(5, 4)) != 0) return 1;
    PromotionRequest wrong = chosen(p);
    wrong.candidateHash = std::string(64, 'a');
    CHECK(is(p, "not checked", wrong, std::string("main"),
             changes + "1\nBass: bar 2, beat 2" + half + " -> bar 2, beat 2" + half +
                 " (changed: pitch)\n\nThe conflicts with branch main could not be checked (ws.promote.hash)."));
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(promotion_view_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "preview") {
            if (checkPreview(PreviewFn(&previewPromotion)) != 0) return 1;
            std::printf("promotion_view_check: OK preview (5 states, 4 note changes with values, nothing stored)\n");
            return 0;
        }
        if (mode == "lineage") {
            if (checkLineage(LineageFn(&promotionLineage)) != 0) return 1;
            std::printf("promotion_view_check: OK lineage (8 notes credited, 1 removed, later edit named)\n");
            return 0;
        }
        if (mode == "timing" || mode == "conflicts" || mode == "words") {
            if ((mode == "timing" ? checkTiming() : mode == "words" ? checkWords() : checkConflicts()) != 0) return 1;
            std::printf("promotion_view_check: OK %s\n", mode.c_str());
            return 0;
        }
        if (mode == "preview-planted" || mode == "lineage-planted") {
            std::fprintf(stderr, "planted run: the CHECK failure below is expected\n");
            const int rc = mode == "preview-planted" ? checkPreview(PreviewFn(&hashOnly)) : checkLineage(LineageFn(&allCandidate));
            CHECK(rc != 0);
            std::printf("promotion_view_check: OK planted (%s caught)\n", mode.c_str());
            return 0;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "usage: promotion_view_check preview|preview-planted|lineage|lineage-planted|timing|conflicts\n");
    return 2;
}
