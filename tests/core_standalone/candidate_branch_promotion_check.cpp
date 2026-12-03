// Qt-free candidate branch promotion check (MG-507): links only mg_core and runs in every preset including core-only.
// Two MG-363 candidates of one task (role bass_specialist, labelled provider, mock flag) are stored from main v2; the
// person then edits main. Keeping the selected candidate (by record, then by version) as a named alternative creates one
// branch whose head and fork point are the very candidate version; main's token, history and undo state and every other
// branch record are identical before and after (receipt and independent world oracle); the suggested name never
// collides; the origin names the candidate, its content hash, role, provider, task and base version and verifies, also
// after reopening the service on the same store; branches not kept from a candidate have no origin; refusals store
// nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/storage_budget.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::orch;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    c.title = "Keep";
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        n.locked = b == 0;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct World {
    std::vector<std::string> branches;  // id|name|kind|head|fork|archived
    std::vector<std::string> mainHistory;
    std::string mainToken, mainUndo;
    std::size_t blobs = 0, events = 0, decisions = 0;
    bool operator==(const World&) const = default;
};

std::string branchText(const ws::BranchRecord& b) {
    return b.id.str() + "|" + b.name + "|" + std::string(ws::branchKindName(b.kind)) + "|" + (b.head ? b.head->str() : "") + "|" +
           (b.forkedFrom ? b.forkedFrom->str() : "") + "|" + (b.archived ? "1" : "0");
}

World capture(ws::WorkspaceService& s, ws::MemoryWorkspaceStore& store) {
    World w;
    for (const auto& b : s.branches().value()) w.branches.push_back(branchText(b));
    for (const auto& h : s.history("main", 1000).value()) w.mainHistory.push_back(h.record.id.str());
    w.mainToken = s.snapshot("main")->token.str();
    auto u = s.undoState("main").value();
    w.mainUndo = u.undoTarget ? u.undoTarget->str() : "";
    auto rd = store.read();
    w.blobs = rd.value()->blobs().stats().blobs;
    w.events = rd.value()->events(1000000).value().size();
    w.decisions = rd.value()->decisions(100000).value().size();
    return w;
}

Result<StoredCandidate> storeOne(ws::WorkspaceService& s, const ws::TaskId& task, int pitch, ws::UtcTime at) {
    const auto base = s.snapshot("main").value();
    NotePatch p;
    p.add = {NoteAdd{"Bass", pitch, 2 * kBar + 960, 240, 90}};
    const auto r = checkNotePatch(base.envelope.score, IngestScope::bars("bass_specialist", 3, 6, {"Bass"}), p);
    if (r.outcome != IngestOutcome::Accepted) return Result<StoredCandidate>::fail("test.ingest", "not accepted");
    return storeIngestedCandidate(s, ws::processIdGenerator(), task, CandidateProvenance{"bass_specialist", "pp_fake0123456789", "qwen-label", true},
                                  base, r, at);
}

int run() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Keep");
    CHECK(created.ok());
    auto& s = created.value();
    auto person = ws::DocumentBridge::attach(s).take();
    CHECK(person.edit(song(), "seed").ok());
    const auto task = ws::processIdGenerator().next<ws::IdKind::Task>().take();
    auto c1 = storeOne(s, task, 43, ws::UtcTime{1700000000000});
    auto c2 = storeOne(s, task, 47, ws::UtcTime{1700000001000});
    CHECK(c1.ok() && c2.ok() && c1->record.candidateRevision != c2->record.candidateRevision);
    // The person moves on after the candidates were prepared.
    {
        Composition edited = person.score();
        edited.tracks[0].notes[3].pitch = 45;
        CHECK(person.edit(edited, "later").ok());
    }

    // ---- selection resolution ----
    auto byRecord = resolveSelection(s, {c1->recordHash, c1->record.candidateHash});
    CHECK(byRecord.ok());
    CHECK(byRecord->revision == c1->record.candidateRevision && byRecord->hash == c1->record.candidateHash);
    CHECK(byRecord->role == "bass_specialist" && byRecord->author == "agent:bass_specialist");
    CHECK(byRecord->record && byRecord->record->task == task && byRecord->recordHash == c1->recordHash);
    auto byVersion = resolveSelection(s, {c2->record.candidateRevision.str(), c2->record.candidateHash});
    CHECK(byVersion.ok() && byVersion->record && byVersion->recordHash == c2->recordHash);  // record attached automatically

    // ---- refusals store nothing ----
    const World before = capture(s, store);
    CHECK(CODE(resolveSelection(s, {"", c1->record.candidateHash}), "cand.select"));
    CHECK(CODE(resolveSelection(s, {"bogus", c1->record.candidateHash}), "cand.select"));
    CHECK(CODE(resolveSelection(s, {c1->recordHash, ""}), "cand.select"));
    CHECK(CODE(keepAsAlternative(s, {c1->recordHash, c2->record.candidateHash}, "X", "", "", ws::Actor::user()), "cand.integrity"));
    CHECK(CODE(keepAsAlternative(s, {c1->record.candidateRevision.str(), std::string(64, 'a')}, "X", "", "", ws::Actor::user()), "ws.promote.hash"));
    const auto mainHead = s.snapshot("main").value();
    CHECK(CODE(keepAsAlternative(s, {mainHead.revision.id.str(), mainHead.revision.envelopeHash}, "X", "", "", ws::Actor::user()),
               "ws.promote.candidate"));
    CHECK(CODE(keepAsAlternative(s, {ws::processIdGenerator().next<ws::IdKind::Revision>().take().str(), c1->record.candidateHash}, "X", "", "", ws::Actor::user()),
               "ws.service.revision"));
    CHECK(CODE(keepAsAlternative(s, {std::string(64, 'b'), c1->record.candidateHash}, "X", "", "", ws::Actor::user()), "cand.record"));
    CHECK(CODE(keepAsAlternative(s, {c1->recordHash, c1->record.candidateHash}, "MAIN", "", "", ws::Actor::user()), "ws.service.name"));
    CHECK(CODE(keepAsAlternative(s, {c1->recordHash, c1->record.candidateHash}, "X", "", "", ws::Actor::agent("bass_specialist")),
               "ws.service.not_permitted"));
    store.setReadOnly(true);
    CHECK(CODE(keepAsAlternative(s, {c1->recordHash, c1->record.candidateHash}, "X", "", "", ws::Actor::user()), "ws.service.read_only"));
    store.setReadOnly(false);
    CHECK(capture(s, store) == before);

    // ---- keep as alternative (by record) ----
    auto name = suggestAlternativeName(s, byRecord.value());
    CHECK(name.ok() && name.value() == "bass_specialist alternative");
    auto kept = keepAsAlternative(s, {c1->recordHash, c1->record.candidateHash}, name.value(), "Bass lift", "keep exploring", ws::Actor::user());
    CHECK(kept.ok());
    CHECK(kept->mainUnchanged() && kept->mainTokenBefore == before.mainToken && kept->changedBranches.empty());
    CHECK(kept->unchangedBranches.size() == before.branches.size() && kept->earlierAlternatives.empty());
    CHECK(kept->promotion.branch.head == c1->record.candidateRevision && kept->promotion.branch.forkedFrom == c1->record.candidateRevision);
    CHECK(kept->promotion.candidateHash == c1->record.candidateHash);
    {
        const World after = capture(s, store);
        CHECK(after.mainToken == before.mainToken && after.mainHistory == before.mainHistory && after.mainUndo == before.mainUndo);
        CHECK(after.blobs == before.blobs && after.decisions == before.decisions + 1);
        std::vector<std::string> old = after.branches;
        std::erase(old, branchText(kept->promotion.branch));
        CHECK(old == before.branches);  // every pre-existing branch record identical
        auto head = s.snapshot(kept->promotion.branch.name).value();
        CHECK(head.revision.envelopeHash == c1->record.candidateHash);
    }

    // ---- suggestion avoids collisions (case-insensitive) ----
    auto again = suggestAlternativeName(s, byRecord.value());
    CHECK(again.ok() && again.value() == "bass_specialist alternative 2");
    CHECK(s.createBranch("BASS_SPECIALIST ALTERNATIVE 2", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    again = suggestAlternativeName(s, byRecord.value());
    CHECK(again.ok() && again.value() == "bass_specialist alternative 3");

    // ---- keep the same candidate again (by version): allowed, earlier alternative reported ----
    auto twice = keepAsAlternative(s, {c1->record.candidateRevision.str(), c1->record.candidateHash}, again.value(), "", "", ws::Actor::user());
    CHECK(twice.ok() && twice->mainUnchanged());
    CHECK(twice->earlierAlternatives.size() == 1 && twice->earlierAlternatives.front() == "bass_specialist alternative");

    // ---- origin ----
    auto checkOrigin = [&](ws::WorkspaceService& svc) -> int {
        auto o = alternativeOrigin(svc, "bass_specialist alternative");
        CHECK(o.ok() && o->has_value());
        const AlternativeOrigin& g = o.value().value();
        CHECK(g.candidate == c1->record.candidateRevision && g.candidateHash == c1->record.candidateHash);
        CHECK(g.role == "bass_specialist" && g.author == "agent:bass_specialist" && g.actor == "user");
        CHECK(g.record && g.record->task == task && g.record->baseRevision == c1->record.baseRevision && g.recordHash == c1->recordHash);
        CHECK(g.record->provenance.providerProfile == "pp_fake0123456789" && g.record->provenance.mock);
        CHECK(g.versionName == "Bass lift" && g.decision == kept->promotion.decision.str() && g.verified && g.verifyError.empty());
        auto none = alternativeOrigin(svc, "main");
        CHECK(none.ok() && !none->has_value());
        auto personal = alternativeOrigin(svc, "BASS_SPECIALIST ALTERNATIVE 2");
        CHECK(personal.ok() && !personal->has_value());
        CHECK(CODE(alternativeOrigin(svc, "no such branch"), "ws.service.branch"));
        auto all = alternativesOfCandidate(svc, c1->record.candidateRevision);
        CHECK(all.ok() && all->size() == 2 && all->at(0).branchName == "bass_specialist alternative" &&
              all->at(1).branchName == "bass_specialist alternative 3");
        auto other = alternativesOfCandidate(svc, c2->record.candidateRevision);
        CHECK(other.ok() && other->empty());
        return 0;
    };
    CHECK(checkOrigin(s) == 0);
    // Reopen the service on the same store: the origin is durable and still verifies.
    auto reopened = ws::WorkspaceService::open(store);
    CHECK(reopened.ok());
    CHECK(checkOrigin(reopened.value()) == 0);
    store.setReadOnly(true);  // reading an origin works read-only
    CHECK(checkOrigin(reopened.value()) == 0);
    store.setReadOnly(false);

    // A candidate removed by the person's explicit MG-389 cleanup can no longer be kept (nothing stored).
    {
        auto rd = store.read();
        auto plan = ws::previewCleanup(*rd.value(), {c2->record.candidateRevision});
        CHECK(plan.ok());
        rd.value().reset();
        CHECK(s.cleanupCandidates({c2->record.candidateRevision}, plan->code, ws::Actor::user()).ok());
        const World gone = capture(s, store);
        CHECK(!keepAsAlternative(s, {c2->recordHash, c2->record.candidateHash}, "Gone", "", "", ws::Actor::user()).ok());
        CHECK(!keepAsAlternative(s, {c2->record.candidateRevision.str(), c2->record.candidateHash}, "Gone", "", "", ws::Actor::user()).ok());
        CHECK(capture(s, store) == gone);
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN(candidate_branch_promotion_core_check) {
    const int rc = run();
    if (rc == 0) std::printf("candidate_branch_promotion_check: OK\n");
    return rc;
}
