// MG-3359 (backlog.mg_3359.ac01_verse_and_chorus_together): the verse of one candidate and the chorus of another accepted
// together. Qt-free, in memory, no provider call. A 16-bar song (sections verse 1-8 and chorus 9-16; Bass, Lead and Pad) and
// two assistant candidates A and B forked from its head, each rewriting the verse and the chorus of Bass and Lead. The
// combined preview of A's bars 1-8 and B's bars 9-16 equals an independent oracle (the head with A's verse notes and B's
// chorus notes, nothing else); accepting it writes exactly one version (one parent, content hash = preview hash) and one
// approve decision naming A, B, their content hashes, both parts and the preview hash; A and B are unchanged; undo returns
// the exact previous content (MG-1060). Refused with nothing written: overlapping parts (overlap problem named), a wrong
// confirmed hash, a moved head (stale), a record over 2000 bytes, 0 and 9 parts. One part gives the MG-508 preview hash.
// A locked chorus note gives exactly the outcome MG-508 gives for that part alone.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/orchestration/selective_acceptance.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "Verse and chorus";
    c.sections = {{"verse", "verse", 0, 8, 0.5, 0.5, false}, {"chorus", "chorus", 8, 8, 0.7, 0.6, false}};
    int pitch = 40;
    for (const char* name : {"Bass", "Lead"}) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.channel = static_cast<int>(c.tracks.size());
        for (int b = 0; b < 16; ++b) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar;
            n.duration = 480;
            n.pitch = pitch;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
        pitch += 32;
    }
    Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.channel = 2;
    Note n;
    n.id = c.allocateId();
    n.start = 0;
    n.duration = 480;
    n.pitch = 60;
    pad.notes.push_back(n);
    c.tracks.push_back(pad);
    return c;
}

int barOf(Tick t) { return static_cast<int>(t / kBar) + 1; }

struct Counts {
    std::uint64_t sequence = 0;
    std::size_t events = 0, decisions = 0;
    std::string mainToken;
    bool operator==(const Counts&) const = default;
};
Counts counts(ws::WorkspaceService& s, ws::MemoryWorkspaceStore& store) {
    auto rd = store.read();
    return Counts{rd.value()->maxSequence().value(), rd.value()->events(1000000).value().size(), rd.value()->decisions(100000).value().size(),
                  s.snapshot("main")->token.str()};
}

// A candidate from `head` that shifts every Bass and Lead note by `shift` semitones (verse and chorus).
Result<ws::SavedCandidate> candidate(ws::WorkspaceService& s, const ws::Snapshot& head, int shift, const std::string& role) {
    Composition c = head.envelope.score;
    for (auto& t : c.tracks)
        if (t.name != "Pad")
            for (auto& n : t.notes) n.pitch += shift;
    return ws::saveCandidate(s, head, "candidate/" + role, ws::envelopeFromScore(c).value(), role, "rewrite of verse and chorus");
}

AcceptanceSelection bars(int from, int to) {
    AcceptanceSelection s;
    s.fromBar = from;
    s.toBar = to;
    return s;
}

int run() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Combined");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(song(), "seed").ok());
    const auto head = s.snapshot("main").value();
    auto a = candidate(s, head, 2, "verse_writer");
    auto b = candidate(s, head, 5, "chorus_writer");
    CHECK(a.ok() && b.ok());
    const AcceptancePart verseA{a->revision.str(), a->hash, bars(1, 8)};
    const AcceptancePart chorusB{b->revision.str(), b->hash, bars(9, 16)};
    const Composition aSong = s.snapshotAt(a->revision.str())->envelope.score;
    const Composition bSong = s.snapshotAt(b->revision.str())->envelope.score;

    // ---- FR-006: one part equals the MG-508 preview ----
    {
        auto one = previewCombined(s, "main", {verseA});
        auto single = previewSelection(s, "main", verseA.candidate, verseA.candidateHash, verseA.selection);
        CHECK(one.ok() && single.ok() && one->safe() && single->safe());
        CHECK(one->previewHash == single->previewHash && ws::envelopeHash(one->proposed) == single->previewHash);
    }
    // ---- part count limits ----
    CHECK(CODE(previewCombined(s, "main", {}), "cand.combined.parts"));
    CHECK(CODE(previewCombined(s, "main", std::vector<AcceptancePart>(kMaxCombinedParts + 1, verseA)), "cand.combined.parts"));

    // ---- US1 scenario 3: overlapping parts are listed and refused ----
    {
        auto overlap = previewCombined(s, "main", {AcceptancePart{a->revision.str(), a->hash, bars(1, 9)}, chorusB});
        CHECK(overlap.ok() && !overlap->safe());
        bool named = false;
        for (const auto& p : overlap->problems)
            named = named || (p.kind == DependencyKind::Overlap && p.reason.find("bar 9") != std::string::npos);
        CHECK(named);
        const Counts before = counts(s, store);
        CHECK(CODE(acceptCombined(person, overlap.value(), overlap->previewHash, "overlap"), "cand.partial.unsafe"));
        CHECK(counts(s, store) == before);
    }

    // ---- US1 scenario 1: the combined preview equals the oracle ----
    auto preview = previewCombined(s, "main", {verseA, chorusB});
    if (preview.ok() && !preview->safe()) std::fprintf(stderr, "%s\n", preview->summary().c_str());
    CHECK(preview.ok() && preview->safe() && preview->parts.size() == 2);
    {
        Composition oracle = preview->parts.front().staged.merge.current.score;  // the target head
        for (auto& t : oracle.tracks) {
            if (t.name == "Pad") continue;
            for (auto& n : t.notes) {
                const Composition& src = barOf(n.start) <= 8 ? aSong : bSong;
                for (const auto& st : src.tracks)
                    for (const auto& sn : st.notes)
                        if (sn.id == n.id) n.pitch = sn.pitch;
            }
        }
        const Composition& got = preview->proposed.score;
        CHECK(got.tracks.size() == oracle.tracks.size());
        for (std::size_t i = 0; i < got.tracks.size(); ++i) CHECK(got.tracks[i].notes == oracle.tracks[i].notes);  // A's verse, B's chorus
        CHECK(got.sections == oracle.sections && got.chords == oracle.chords && got.title == oracle.title);  // nothing else
        CHECK(preview->previewHash == ws::envelopeHash(preview->proposed));
        const std::string text = preview->summary();
        CHECK(text.find(a->revision.str()) != std::string::npos && text.find(b->revision.str()) != std::string::npos);
    }
    // ---- refusals with nothing written: wrong hash, too long a record, a moved head ----
    {
        const Counts before = counts(s, store);
        CHECK(CODE(acceptCombined(person, preview.value(), std::string(64, 'f'), "wrong hash"), "cand.partial.preview"));
        CHECK(CODE(acceptCombined(person, preview.value(), preview->previewHash, std::string(1900, 'x')), "cand.combined.too_long"));
        CHECK(counts(s, store) == before);
        auto other = ws::DocumentBridge::attach(s).take();
        Composition e = other.score();
        for (auto& t : e.tracks)
            if (t.name == "Pad") t.notes[0].velocity = 70;
        CHECK(other.edit(e, "someone moves the head").ok());
        CHECK(person.refresh().ok());
        const Counts moved = counts(s, store);
        CHECK(CODE(acceptCombined(person, preview.value(), preview->previewHash, "stale"), "ws.service.stale"));
        CHECK(counts(s, store) == moved);
    }

    // ---- US1 scenario 2: accept writes one version and one decision ----
    preview = previewCombined(s, "main", {verseA, chorusB});
    CHECK(preview.ok() && preview->safe());
    const auto beforeAccept = s.snapshot("main").value();
    const Counts before = counts(s, store);
    auto accepted = acceptCombined(person, preview.value(), preview->previewHash, "verse of A, chorus of B");
    if (!accepted.ok()) std::fprintf(stderr, "%s: %s\n", accepted.error().code.c_str(), accepted.error().message.c_str());
    CHECK(accepted.ok());
    {
        const Counts after = counts(s, store);
        CHECK(after.sequence == before.sequence + 1 && after.decisions == before.decisions + 1);
        auto now = s.snapshot("main").value();
        CHECK(now.revision.id == accepted->revision && now.revision.envelopeHash == preview->previewHash);
        CHECK(now.revision.parents.size() == 1 && now.revision.parents[0] == beforeAccept.revision.id);  // no candidate is a parent
        auto rd = store.read();
        auto d = rd.value()->decisions(1).value().front();
        CHECK(d.kind == ws::DecisionKind::Approve && d.resultRevision == accepted->revision);
        for (const std::string& want : {a->revision.str(), a->hash, b->revision.str(), b->hash, std::string("bars 1-8"), std::string("bars 9-16"),
                                        preview->previewHash})
            CHECK(d.rationale.find(want) != std::string::npos);
        CHECK(s.snapshotAt(a->revision.str())->revision.envelopeHash == a->hash);  // candidates unchanged
        CHECK(s.snapshotAt(b->revision.str())->revision.envelopeHash == b->hash);
    }
    // ---- US1 scenario 4 (FR-007): undo restores the exact previous version ----
    {
        auto undone = person.undo();
        CHECK(undone.ok());
        CHECK(s.snapshot("main")->revision.envelopeHash == beforeAccept.revision.envelopeHash);
    }
    // ---- FR-005: a locked chorus note gives exactly the MG-508 outcome of that part alone; nothing written ----
    {
        Composition e = person.score();
        for (auto& t : e.tracks)
            if (t.name == "Bass") t.notes[9].locked = true;  // bar 10
        CHECK(person.edit(e, "lock a chorus note").ok());
        const Counts lockedBefore = counts(s, store);
        auto alone = previewSelection(s, "main", chorusB.candidate, chorusB.candidateHash, chorusB.selection);
        auto both = previewCombined(s, "main", {verseA, chorusB});
        if (!alone.ok()) {
            CHECK(!both.ok() && both.error().code == alone.error().code);
        } else {
            CHECK(both.ok() && both->parts.size() == 2 && both->parts[1].problems.size() == alone->problems.size());
            for (std::size_t i = 0; i < alone->problems.size(); ++i)
                CHECK(both->parts[1].problems[i].kind == alone->problems[i].kind && both->parts[1].problems[i].identity == alone->problems[i].identity);
            CHECK(both->safe() == alone->safe());
            if (!both->safe()) CHECK(CODE(acceptCombined(person, both.value(), both->previewHash, "locked"), "cand.partial.unsafe"));
        }
        CHECK(counts(s, store) == lockedBefore);
    }
    CHECK(s.verifyGraph(true).value().ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN(combined_acceptance_check) {
    if (run() != 0) return 1;
    std::printf("combined_acceptance_check: OK\n");
    return 0;
}
