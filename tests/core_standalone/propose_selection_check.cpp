// Qt-free check of proposing a track/bar subset of a candidate (MG-2882, additions to MG-508). Links only mg_core.
// Fixture: MG-508's song (Bass id 1, notes 2..9; Lead id 10, notes 11..18; 8 bars of C) with an assistant's candidate
// that changes Bass bars 1-2 and 5, moves a Lead note from bar 3 to bar 7, changes the bar-5 chord and adds a Pad track.
//   propose   the safe Bass bars 1-2 preview is proposed: proposal hash = preview hash, the target is unchanged, exactly
//             one version on a new partial-<n> draft branch whose reason names the candidate, its hash, the selection
//             and the preview hash; the person's approval writes exactly one version on the target whose content hash
//             equals the preview hash and whose notes equal an independent oracle; the candidate is unchanged and the
//             rest of it can still be previewed.
//   refusals  unsafe, changed preview, stale, locked, an assistant's approval and a read-only workspace are refused and
//             write nothing.
//   planted   a proposeSelection that writes on the target, and one that skips the safety check, are both caught.
// Contract: specs/2882-mg-2882-additions-mg-508-pcps/contracts/propose-selection.md.
#include "mg_test_main.h"
#include <cstdio>
#include <memory>
#include <optional>
#include <string>

#include "midigenesis/orchestration/selective_acceptance.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;
const ws::ProviderRef kProvider{"pp_fake0123456789", "qwen-label"};

using ProposeFn = Result<ws::SavedCandidate> (*)(ws::WorkspaceService&, const SelectivePreview&, std::string, std::string,
                                                 std::optional<ws::ProviderRef>);

Result<ws::SavedCandidate> real(ws::WorkspaceService& s, const SelectivePreview& p, std::string role, std::string reason,
                                std::optional<ws::ProviderRef> provider) {
    return proposeSelection(s, p, std::move(role), std::move(reason), std::move(provider));
}
// Planted fault 1: writes the preview straight onto the target branch.
Result<ws::SavedCandidate> writesTarget(ws::WorkspaceService& s, const SelectivePreview& p, std::string, std::string reason,
                                        std::optional<ws::ProviderRef>) {
    ws::ChangeRequest req;
    req.branch = p.target;
    req.baseToken = p.staged.merge.currentToken;
    req.proposed = p.staged.merge.proposed;
    req.reason = reason;
    auto c = s.commit(req, ws::Actor::user());
    if (!c.ok()) return c.error();
    auto head = s.snapshot(p.target);
    if (!head.ok()) return head.error();
    return ws::SavedCandidate{p.target, c->revision, p.previewHash, head->branch.id};
}
// Planted fault 2: stores the preview without the safety check.
Result<ws::SavedCandidate> skipsSafety(ws::WorkspaceService& s, const SelectivePreview& p, std::string role, std::string reason,
                                       std::optional<ws::ProviderRef> provider) {
    auto head = s.snapshot(p.target);
    if (!head.ok()) return head.error();
    return ws::saveCandidate(s, head.value(), "partial", p.staged.merge.proposed, role, reason, "x", provider);
}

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

Note* noteById(Composition& c, StableId id) {
    for (auto& t : c.tracks)
        for (auto& n : t.notes)
            if (n.id == id) return &n;
    return nullptr;
}

struct Fix {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> s;
    std::optional<ws::DocumentBridge> person;
    std::string cr, ch;
};

std::unique_ptr<Fix> make() {
    auto f = std::make_unique<Fix>();
    auto created = ws::WorkspaceService::create(f->store, "Part");
    if (!created.ok()) return nullptr;
    f->s.emplace(std::move(created).take());
    auto& s = *f->s;
    auto bridge = ws::DocumentBridge::attach(s);
    if (!bridge.ok()) return nullptr;
    f->person.emplace(std::move(bridge).take());
    if (!f->person->edit(song(), "seed").ok()) return nullptr;
    const auto base = s.snapshot("main").value();
    Composition cand = base.envelope.score;
    noteById(cand, 2)->pitch = 43;               // Bass bar 1
    noteById(cand, 3)->pitch = 45;               // Bass bar 2
    noteById(cand, 6)->pitch = 47;               // Bass bar 5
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
    auto saved = ws::saveCandidate(s, base, "candidate/arranger", ws::envelopeFromScore(cand).value(), "arranger", "fuller",
                                   "bars 1-8", kProvider);
    if (!saved.ok()) return nullptr;
    f->cr = saved->revision.str();
    f->ch = saved->hash;
    Composition e = f->person->score();  // the person keeps working: Lead bar 4
    noteById(e, 14)->velocity = 70;
    if (!f->person->edit(e, "later").ok()) return nullptr;
    return f;
}

// Everything the store holds: the sequence, the events, the branches and their heads.
std::string state(Fix& f) {
    auto rd = f.store.read();
    std::string t = std::to_string(rd.value()->maxSequence().value()) + "/" + std::to_string(rd.value()->events(1000000).value().size());
    for (const auto& b : f.s->branches().value()) t += " " + b.name + "=" + (b.head ? b.head->str() : std::string("-"));
    return t;
}

const AcceptanceSelection kBassBars12{{1}, 1, 2, false, false};

int checkPropose(ProposeFn fn) {
    auto f = make();
    CHECK(f);
    auto& s = *f->s;
    auto p = previewSelection(s, "main", f->cr, f->ch, kBassBars12);
    CHECK(p.ok() && p->safe());
    const auto head = s.snapshot("main").value();
    auto prop = fn(s, p.value(), "arranger", "take bass bars 1-2", kProvider);
    CHECK(prop.ok());
    CHECK(prop->hash == p->previewHash);                                   // identity 1: proposal = preview
    CHECK(s.snapshot("main")->token.str() == head.token.str());            // target +0
    CHECK(prop->branch.rfind("partial-", 0) == 0 && prop->origin == head.branch.id);
    {
        auto draft = s.snapshot(prop->branch).value();  // exactly one version after the fork at the target head
        CHECK(draft.revision.id == prop->revision);
        CHECK(draft.revision.parents.size() == 1 && draft.revision.parents.front() == head.revision.id);
        CHECK(draft.revision.envelopeHash == p->previewHash);
        auto meta = s.revisionMetadata(prop->revision.str()).value();
        CHECK(meta.authorType == ws::ActorKind::Agent && meta.role == "arranger" && meta.operation == "agent_patch");
        CHECK(meta.provider && meta.provider->profile == kProvider.profile);
        const std::string& why = meta.rationale.empty() ? draft.revision.reason : meta.rationale;
        CHECK(why.find(f->cr) != std::string::npos && why.find(f->ch) != std::string::npos);
        CHECK(why.find("bars 1-2") != std::string::npos && why.find(p->previewHash) != std::string::npos);
    }
    // Independent oracle: the target as it is now plus only the two Bass changes.
    Composition expect = head.envelope.score;
    noteById(expect, 2)->pitch = 43;
    noteById(expect, 3)->pitch = 45;
    auto acc = ws::acceptStoredCandidate(*f->person, prop->revision, prop->hash, head.token.str(), "approve partial", prop->origin);
    CHECK(acc.ok());
    {
        auto after = s.snapshot("main").value();  // target +1: one version whose parent is the old head
        CHECK(after.revision.parents.size() == 1 && after.revision.parents.front() == head.revision.id);
        CHECK(after.revision.envelopeHash == p->previewHash);  // identity 2: approved = preview
        CHECK(after.envelope.score.tracks == expect.tracks);
        CHECK(after.envelope.score.chords == expect.chords);
        CHECK(s.revisionMetadata(after.revision.id.str())->operation == "approval");
        CHECK(s.snapshotAt(f->cr)->revision.envelopeHash == f->ch);  // the candidate is unchanged
    }
    auto rest = previewSelection(s, "main", f->cr, f->ch, {{1}, 5, 5, true, false});  // the rest stays usable
    CHECK(rest.ok() && rest->safe());
    std::printf("propose_selection_check: OK propose (3 identities equal, target +0 then +1, draft +1, oracle notes equal)\n");
    return 0;
}

int checkRefusals(ProposeFn fn) {
    auto f = make();
    CHECK(f);
    auto& s = *f->s;
    // Unsafe: the Lead note of bar 3 moves outside the selection.
    {
        auto u = previewSelection(s, "main", f->cr, f->ch, {{10}, 3, 3, false, false});
        CHECK(u.ok() && !u->safe());
        const std::string before = state(*f);
        CHECK(CODE(fn(s, u.value(), "arranger", "x", kProvider), "cand.partial.unsafe"));
        CHECK(state(*f) == before);
    }
    // Changed preview: the result no longer has the preview hash.
    {
        auto p = previewSelection(s, "main", f->cr, f->ch, kBassBars12).take();
        p.previewHash = std::string(64, 'c');
        const std::string before = state(*f);
        CHECK(CODE(fn(s, p, "arranger", "x", kProvider), "cand.partial.preview"));
        CHECK(state(*f) == before);
    }
    // Stale: the person edits the target after the preview.
    {
        auto p = previewSelection(s, "main", f->cr, f->ch, kBassBars12).take();
        Composition e = f->person->score();
        noteById(e, 15)->velocity = 71;
        CHECK(f->person->edit(e, "meanwhile").ok());
        const std::string before = state(*f);
        CHECK(CODE(fn(s, p, "arranger", "x", kProvider), "ws.service.stale"));
        CHECK(state(*f) == before);
    }
    // Locked: a candidate prepared before the person locked Lead bar 1 is a conflict; forcing it past the preview is
    // refused by the workspace and leaves the target unchanged.
    {
        auto b2 = s.snapshot("main").value();
        Composition k = b2.envelope.score;
        noteById(k, 11)->pitch = 74;
        auto s2 = ws::saveCandidate(s, b2, "candidate/lead", ws::envelopeFromScore(k).value(), "lead", "lift", "bar 1", kProvider);
        CHECK(s2.ok());
        Composition e = f->person->score();
        noteById(e, 11)->locked = true;
        CHECK(f->person->edit(e, "lock").ok());
        auto r = previewSelection(s, "main", s2->revision.str(), s2->hash, {{10}, 1, 1, false, false});
        CHECK(r.ok() && !r->safe() && r->problems.front().kind == DependencyKind::Conflict);
        const std::string before = state(*f);
        CHECK(CODE(fn(s, r.value(), "lead", "x", kProvider), "cand.partial.unsafe"));
        CHECK(state(*f) == before);
        const std::string mainToken = s.snapshot("main")->token.str();
        SelectivePreview forced = r.value();
        forced.problems.clear();
        auto res = fn(s, forced, "lead", "x", kProvider);
        // The forged preview still keeps the head's locked note, so the workspace refuses it (no change, or a lock
        // refusal) and nothing is written: locked material never changes through a proposal (FR-005).
        if (res.ok()) std::fprintf(stderr, "forced locked proposal stored\n");
        CHECK(!res.ok() && (res.error().code == "ws.service.noop" || res.error().code.rfind("ws.service.lock", 0) == 0));
        CHECK(state(*f) == before);
        CHECK(s.snapshot("main")->token.str() == mainToken);
    }
    // An assistant cannot approve a proposal.
    {
        auto p = previewSelection(s, "main", f->cr, f->ch, kBassBars12).take();
        auto prop = fn(s, p, "arranger", "take bass", kProvider);
        CHECK(prop.ok());
        const std::string before = state(*f);
        ws::ChangeRequest req;
        req.branch = "main";
        req.baseToken = s.snapshot("main")->token.str();
        req.proposed = s.snapshotAt(prop->revision.str())->envelope;
        req.kind = ws::ChangeKind::Approval;
        req.reason = "self-approval";
        req.provider = kProvider;
        CHECK(CODE(s.commit(req, ws::Actor::agent("arranger")), "ws.service.not_permitted"));
        CHECK(state(*f) == before);
    }
    // Read-only workspace.
    {
        auto p = previewSelection(s, "main", f->cr, f->ch, kBassBars12).take();
        const std::string before = state(*f);
        f->store.setReadOnly(true);
        auto res = fn(s, p, "arranger", "x", kProvider);
        f->store.setReadOnly(false);
        if (!res.ok() && res.error().code.find("read_only") == std::string::npos)
            std::fprintf(stderr, "read-only code %s\n", res.error().code.c_str());
        CHECK(!res.ok() && res.error().code.find("read_only") != std::string::npos);
        CHECK(state(*f) == before);
    }
    std::printf("propose_selection_check: OK refusals (unsafe, preview, stale, locked, agent approval, read-only: 0 versions written)\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(propose_selection_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "propose") return checkPropose(&real);
    if (mode == "refusals") return checkRefusals(&real);
    if (mode == "planted") {
        std::fprintf(stderr, "planted runs: the CHECK failures below are expected\n");
        const bool caughtTarget = checkPropose(&writesTarget) != 0;
        const bool caughtSafety = checkRefusals(&skipsSafety) != 0;
        CHECK(caughtTarget && caughtSafety);
        std::printf("propose_selection_check: OK planted (2/2 caught)\n");
        return 0;
    }
    std::fprintf(stderr, "usage: propose_selection_check propose|refusals|planted\n");
    return 2;
}
