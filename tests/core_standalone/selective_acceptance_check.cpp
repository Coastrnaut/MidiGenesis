// Qt-free selective acceptance check (MG-508): links only mg_core and runs in every preset including core-only.
// An assistant's candidate (saved with saveCandidate from main v2) changes two tracks: Bass notes in bars 1-2 and 5,
// a Lead note moved from bar 3 to bar 7, a new Pad track, and the chord at bar 5. Previews: bars 1-2 of Bass is safe,
// its exact result equals an independent oracle (base + only those changes) and nothing is written; accepting commits
// one version whose content hash equals the preview hash, with one approve decision naming the candidate and the
// selection, single parent (the candidate is not a merge parent) and the candidate unchanged; the rest of the candidate
// stays acceptable later. Unsafe partial patches are refused with nothing written: a note moved outside the selection,
// notes without their changed chord, a note on an unselected new track, locked material, a selection with no change, a
// moved target (stale), a confirmed hash different from the preview, and invalid selections.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/selective_acceptance.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "Part";
    Track bass;
    bass.id = c.allocateId();  // 1
    bass.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();  // 2..9
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        bass.notes.push_back(n);
    }
    Track lead;
    lead.id = c.allocateId();  // 10
    lead.name = "Lead";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();  // 11..18
        n.start = b * kBar + 240;
        n.duration = 240;
        n.pitch = 72;
        lead.notes.push_back(n);
    }
    c.tracks = {bass, lead};
    for (int b = 0; b < 8; ++b) {
        ChordEvent ch;
        ch.start = b * kBar;
        ch.duration = kBar;
        ch.root = 0;
        ch.symbol = "C";
        c.chords.push_back(ch);
    }
    return c;
}

struct Counts {
    std::uint64_t sequence = 0;
    std::size_t events = 0, decisions = 0, blobs = 0;
    std::string mainToken;
    bool operator==(const Counts&) const = default;
};
Counts counts(ws::WorkspaceService& s, ws::MemoryWorkspaceStore& store) {
    auto rd = store.read();
    return Counts{rd.value()->maxSequence().value(), rd.value()->events(1000000).value().size(), rd.value()->decisions(100000).value().size(),
                  rd.value()->blobs().stats().blobs, s.snapshot("main")->token.str()};
}

Note* noteById(Composition& c, StableId id) {
    for (auto& t : c.tracks)
        for (auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

int run() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Part");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(song(), "seed").ok());
    {
        Composition e = person.score();
        e.tracks[0].notes[7].pitch = 41;  // v2: a person's edit in bar 8 (Bass)
        CHECK(person.edit(e, "v2").ok());
    }
    const auto base = s.snapshot("main").value();
    Composition cand = base.envelope.score;
    noteById(cand, 2)->pitch = 43;   // Bass bar 1
    noteById(cand, 3)->pitch = 45;   // Bass bar 2
    noteById(cand, 6)->pitch = 47;   // Bass bar 5
    noteById(cand, 13)->start = 6 * kBar + 240;  // Lead note of bar 3 moved to bar 7
    cand.chords[4].symbol = "Am";
    cand.chords[4].root = 9;
    Track pad;
    pad.id = cand.allocateId();
    pad.name = "Pad";
    Note pn;
    pn.id = cand.allocateId();
    pn.start = kBar;
    pn.duration = kBar;
    pn.pitch = 60;
    pad.notes.push_back(pn);
    cand.tracks.push_back(pad);
    auto saved = ws::saveCandidate(s, base, "candidate/arranger", ws::envelopeFromScore(cand).value(), "arranger", "fuller", "bars 1-8",
                                   ws::ProviderRef{"pp_fake0123456789", "qwen-label"});
    CHECK(saved.ok());
    const std::string cr = saved->revision.str(), ch = saved->hash;
    // The person keeps working after the candidate was prepared: bar 4 of Lead (outside every selection below).
    {
        Composition e = person.score();
        noteById(e, 14)->velocity = 70;
        CHECK(person.edit(e, "later").ok());
    }

    // ---- safe preview: Bass, bars 1-2 ----
    const Counts before = counts(s, store);
    AcceptanceSelection bassBars12{{1}, 1, 2, false, false};
    auto p = previewSelection(s, "main", cr, ch, bassBars12);
    CHECK(p.ok());
    CHECK(p->safe());
    CHECK(counts(s, store) == before);  // preview writes nothing
    {
        Composition expect = s.snapshot("main")->envelope.score;  // independent oracle: current + only those two notes
        noteById(expect, 2)->pitch = 43;
        noteById(expect, 3)->pitch = 45;
        auto env = ws::envelopeWithScore(s.snapshot("main")->envelope, expect, "oracle");
        CHECK(env.ok());
        CHECK(p->staged.merge.proposed.score.tracks == env->score.tracks);
        CHECK(p->staged.merge.proposed.score.chords == env->score.chords);
        CHECK(p->diff.notes.size() == 2);
    }
    CHECK(p->summary().find("Safe to accept") != std::string::npos);

    // ---- unsafe previews (nothing written) ----
    auto problem = [&](const AcceptanceSelection& sel, DependencyKind k) {
        auto r = previewSelection(s, "main", cr, ch, sel);
        if (!r.ok()) return false;
        for (const auto& pr : r->problems)
            if (pr.kind == k) return true;
        return false;
    };
    CHECK(problem({{10}, 3, 3, false, false}, DependencyKind::MovedOutside));  // Lead note moves bar 3 -> bar 7
    CHECK(problem({{1}, 5, 5, false, false}, DependencyKind::ChordDependency));  // Bass bar 5 without its changed chord
    CHECK(!problem({{1}, 5, 5, true, false}, DependencyKind::ChordDependency));  // with chords: no dependency problem
    {
        auto r = previewSelection(s, "main", cr, ch, {{}, 2, 2, false, false});  // the new Pad track: every track selected
        CHECK(r.ok() && r->safe());
    }
    CHECK(problem({{1}, 7, 8, false, false}, DependencyKind::Nothing));  // no Bass change in bars 7-8
    // Whole song, every track: the changed chord makes it unsafe without chords; with chords and sections it is safe.
    CHECK(problem({{}, 0, 0, false, false}, DependencyKind::ChordDependency));
    {
        auto whole = previewSelection(s, "main", cr, ch, {{}, 0, 0, true, true});
        CHECK(whole.ok() && whole->safe() && whole->staged.merge.proposed.score.tracks.size() == 3);
    }
    CHECK(CODE(previewSelection(s, "main", cr, ch, {{1}, 3, 2, false, false}), "cand.partial.selection"));
    CHECK(CODE(previewSelection(s, "main", cr, ch, {{1}, 0, 2, false, false}), "cand.partial.selection"));
    CHECK(CODE(previewSelection(s, "main", cr, ch, {{999}, 1, 2, false, false}), "cand.partial.selection"));
    CHECK(CODE(previewSelection(s, "main", cr, std::string(64, 'a'), bassBars12), "ws.promote.hash"));
    CHECK(counts(s, store) == before);
    {
        auto unsafe = previewSelection(s, "main", cr, ch, {{10}, 3, 3, false, false}).take();
        CHECK(CODE(acceptSelection(person, unsafe, unsafe.previewHash, "x"), "cand.partial.unsafe"));
        CHECK(CODE(acceptSelection(person, p.value(), std::string(64, 'c'), "x"), "cand.partial.preview"));
        CHECK(counts(s, store) == before);
    }

    // ---- accept exactly the preview ----
    auto acc = acceptSelection(person, p.value(), p->previewHash, "take bass bars 1-2");
    CHECK(acc.ok());
    {
        auto head = s.snapshot("main").value();
        CHECK(head.revision.envelopeHash == p->previewHash);
        CHECK(head.revision.parents.size() == 1);  // the candidate is not a merge parent
        auto meta = s.revisionMetadata(head.revision.id.str()).value();
        CHECK(meta.operation == "approval" && meta.provider && meta.provider->profile == "pp_fake0123456789");
        auto rd = store.read();
        auto ds = rd.value()->decisions(10).value();
        CHECK(!ds.empty() && ds.front().kind == ws::DecisionKind::Approve && ds.front().rationale.find(cr) != std::string::npos &&
              ds.front().rationale.find(ch) != std::string::npos && ds.front().rationale.find("bars 1-2") != std::string::npos);
        auto c = s.snapshotAt(cr).value();  // the candidate is unchanged
        CHECK(c.revision.envelopeHash == ch);
    }
    // The same preview again is now stale (main moved): refused, nothing written.
    {
        const Counts mid = counts(s, store);
        CHECK(CODE(acceptSelection(person, p.value(), p->previewHash, "again"), "ws.service.stale"));
        CHECK(counts(s, store) == mid);
    }
    // The rest of the candidate stays acceptable later (bar 5 with its chord).
    {
        auto later = previewSelection(s, "main", cr, ch, {{1}, 5, 5, true, false});
        CHECK(later.ok() && later->safe());
        CHECK(acceptSelection(person, later.value(), later->previewHash, "bar 5 with chord").ok());
        CHECK(s.snapshot("main")->envelope.score.chords[4].symbol == "Am");
    }
    // Locked material in the target: a candidate prepared before the lock that changes the locked note is a conflict.
    {
        auto b2 = s.snapshot("main").value();
        Composition k = b2.envelope.score;
        noteById(k, 11)->pitch = 74;
        auto s2 = ws::saveCandidate(s, b2, "candidate/lead", ws::envelopeFromScore(k).value(), "lead", "lift", "bar 1",
                                    ws::ProviderRef{"pp_fake0123456789", "qwen-label"});
        CHECK(s2.ok());
        Composition e = person.score();
        noteById(e, 11)->locked = true;  // the person locks Lead bar 1 afterwards
        CHECK(person.edit(e, "lock").ok());
        const Counts mid = counts(s, store);
        auto r = previewSelection(s, "main", s2->revision.str(), s2->hash, {{10}, 1, 1, false, false});
        CHECK(r.ok() && !r->safe() && r->problems.front().kind == DependencyKind::Conflict);
        CHECK(CODE(acceptSelection(person, r.value(), r->previewHash, "x"), "cand.partial.unsafe"));
        CHECK(counts(s, store) == mid);
    }
    return 0;
}
// A new track with one note in each of the first bars.
void addPart(Composition& c, const std::string& name, int bars = 4) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.channel = 5;
    for (int b = 0; b < bars; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 60 + b;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
}

// The only track with this name, or nothing.
const Track* onlyTrack(const Composition& c, const std::string& name) {
    const Track* found = nullptr;
    for (const Track& t : c.tracks)
        if (t.name == name) {
            if (found) return nullptr;
            found = &t;
        }
    return found;
}

// A candidate with a new track of eight bars; the song may have a new track of its own. Takes some bars (0, 0: all).
struct Accepting {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> s;
    std::optional<ws::DocumentBridge> person;
    Composition draft;
    ws::SavedCandidate saved;

    bool start(bool ownTrack) {
        s.emplace(ws::WorkspaceService::create(store, "Parts").take());
        person.emplace(ws::DocumentBridge::attach(*s).take());
        if (!person->edit(song(), "seed").ok()) return false;
        const auto base = s->snapshot("main").value();
        draft = base.envelope.score;
        addPart(draft, "Organ", 8);
        auto first = save(base, "candidate/organ");
        if (!first) return false;
        if (!ownTrack) return true;
        Composition own = person->score();
        addPart(own, "Strings", 8);
        return person->edit(own, "strings").ok();
    }
    bool save(const ws::Snapshot& from, const char* branch) {
        auto r = ws::saveCandidate(*s, from, branch, ws::envelopeFromScore(draft).value(), "arranger", "organ", "all",
                                   ws::ProviderRef{"pp_fake0123456789", "qwen-label"});
        if (r.ok()) saved = r.value();
        return r.ok();
    }
    bool take(int fromBar, int toBar) {
        auto p = previewSelection(*s, "main", saved.revision.str(), saved.hash, {{draft.tracks[2].id}, fromBar, toBar, false, false});
        return p.ok() && p->safe() && acceptSelection(*person, p.value(), p->previewHash, "part").ok();
    }
    // The number of organ notes; -1 when the organ is there twice or not at all, or when the own track is not as it was.
    int organNotes(bool ownTrack) const {
        const Composition now = person->score();
        const Track* organ = onlyTrack(now, "Organ");
        const Track* own = onlyTrack(now, "Strings");
        if (!organ || (own != nullptr) != ownTrack || (own && own->notes.size() != 8)) return -1;
        for (std::size_t i = 0; i < organ->notes.size(); ++i)
            if (organ->notes[i].start != static_cast<Tick>(i) * kBar) return -1;
        return static_cast<int>(organ->notes.size());
    }
};

int checkCandidateInParts() {
    for (const bool ownTrack : {false, true}) {
        Accepting parts;
        CHECK(parts.start(ownTrack));
        CHECK(parts.take(1, 4) && parts.organNotes(ownTrack) == 4);
        CHECK(parts.take(5, 8) && parts.organNotes(ownTrack) == 8);
        Accepting whole;
        CHECK(whole.start(ownTrack));
        CHECK(whole.take(1, 4) && whole.take(0, 0) && whole.organNotes(ownTrack) == 8);
        // Taking it once more finds nothing new.
        auto again = previewSelection(*whole.s, "main", whole.saved.revision.str(), whole.saved.hash, {{}, 0, 0, false, false});
        CHECK(again.ok() && !again->safe());
        // A note that the person changed is a question, and not one more note.
        Accepting edited;
        CHECK(edited.start(ownTrack) && edited.take(1, 4));
        Composition now = edited.person->score();
        now.tracks.back().notes[1].pitch = 40;
        CHECK(edited.person->edit(now, "my note").ok());
        auto asked = previewSelection(*edited.s, "main", edited.saved.revision.str(), edited.saved.hash, {{}, 0, 0, false, false});
        CHECK(asked.ok() && asked->staged.merge.conflicts.size() == 1 && edited.take(5, 8) && edited.organNotes(ownTrack) == 8);
        CHECK(onlyTrack(edited.person->score(), "Organ")->notes[1].pitch == 40);
    }
    return 0;
}

int checkNewerCandidateAfterAPart() {
    for (const bool ownTrack : {false, true}) {
        Accepting a;
        CHECK(a.start(ownTrack) && a.take(1, 4));
        // The assistant goes on from its version: one changed note and one new one.
        const auto first = a.s->snapshotAt(a.saved.revision.str()).value();
        a.draft.tracks[2].notes[6].pitch = 50;
        Note late;
        late.id = a.draft.allocateId();
        late.start = 8 * kBar;
        late.duration = 480;
        late.pitch = 51;
        a.draft.tracks[2].notes.push_back(late);
        CHECK(a.save(first, "candidate/organ-2"));
        // The song goes into the line of the candidate: the organ is there once, with all bars.
        auto back = ws::stageMerge(*a.s, a.saved.branch, "main", {});  // the branch is "<stem>-<base sequence>", as saveCandidate named it
        CHECK(back.ok() && back->clean() && onlyTrack(back->proposed.score, "Organ"));
        CHECK(onlyTrack(back->proposed.score, "Organ")->notes.size() == 9);
        CHECK((onlyTrack(back->proposed.score, "Strings") != nullptr) == ownTrack);
        // And the newer version into the song.
        CHECK(a.take(0, 0) && a.organNotes(ownTrack) == 9);
        CHECK(onlyTrack(a.person->score(), "Organ")->notes[6].pitch == 50);
    }
    return 0;
}

// MG-3559: an earlier draft brought a track that has another number in the song. A later draft moves one of its notes out of the
// selected bars; this is found although the note has two numbers.
int checkSelectionAfterAnEarlierMerge() {
    ws::MemoryWorkspaceStore store;
    auto s = ws::WorkspaceService::create(store, "Twice").take();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(song(), "seed").ok());
    const auto base = s.snapshot("main").value();
    Composition draft = base.envelope.score, own = base.envelope.score;
    addPart(draft, "Pad");
    addPart(own, "Strings");
    const ws::ProviderRef provider{"pp_fake0123456789", "qwen-label"};
    auto first = ws::saveCandidate(s, base, "candidate/one", ws::envelopeFromScore(draft).value(), "arranger", "pad", "all", provider);
    CHECK(first.ok() && person.edit(own, "strings").ok());
    auto staged = ws::stagePromotion(s, "main", first->revision.str(), first->hash, {});
    CHECK(staged.ok() && staged->merge.clean() && ws::commitPromotion(person, staged.value(), "pad").ok());

    const StableId pad = draft.tracks[2].id;
    draft.tracks[2].notes[1].start = 6 * kBar;  // from bar 2 to bar 7
    draft.tracks[2].sortEvents();
    auto second = ws::saveCandidate(s, s.snapshotAt(first->revision.str()).value(), "candidate/two", ws::envelopeFromScore(draft).value(),
                                    "arranger", "pad moved", "bar 2", provider);
    CHECK(second.ok());
    auto narrow = previewSelection(s, "main", second->revision.str(), second->hash, {{pad}, 2, 2, false, false});
    CHECK(narrow.ok() && !narrow->safe());
    CHECK(std::any_of(narrow->problems.begin(), narrow->problems.end(), [](const auto& p) { return p.kind == DependencyKind::MovedOutside; }));
    auto wide = previewSelection(s, "main", second->revision.str(), second->hash, {{pad}, 2, 7, false, false});
    CHECK(wide.ok() && wide->safe() && acceptSelection(person, wide.value(), wide->previewHash, "pad moved").ok());
    const Composition now = person.score();
    CHECK(now.tracks.size() == 4 && now.tracks[2] == own.tracks[2] && now.tracks[3].notes.back().start == 6 * kBar);
    return 0;
}
}  // namespace

MG_TEST_MAIN(selective_acceptance_core_check) {
    const int rc = run() != 0 || checkSelectionAfterAnEarlierMerge() != 0 || checkCandidateInParts() != 0 || checkNewerCandidateAfterAPart() != 0 ? 1 : 0;
    if (rc == 0) std::printf("selective_acceptance_check: OK\n");
    return rc;
}
