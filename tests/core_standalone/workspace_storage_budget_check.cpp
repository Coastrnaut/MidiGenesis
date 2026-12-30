// Qt-free history storage budget check (MG-389): links only mg_core and runs in every preset including core-only.
// Report: referenced, stored and shared bytes and growth per version against an independent oracle that re-reads every
// version's component blobs (a restore adds 0 bytes; growth sums to the stored version bytes); nothing written. Budget:
// exact ok / approaching / over thresholds, classification removes nothing, the person's budget survives a re-open,
// invalid budgets and assistants refused. Cleanup: every kind of reference makes a candidate ineligible with its reason
// (base of other work, merge parent, branch head elsewhere, decision, named, content kept elsewhere, not alone); recorded
// rejections are marked (reject decision and guided-mode patch rejection); a confirmed cleanup removes exactly the
// previewed branches, versions and content and frees exactly the previewed bytes, every other branch, name and version
// is unchanged and still verifies, and the cleanup is recorded; empty, ineligible, stale-code, read-only and assistant
// requests remove nothing.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/selective_merge.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition song() {
    mg::Composition c;
    c.title = "Budget";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int i = 0; i < 16; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 200;
        n.pitch = 36 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Result<CommitResult> edit(WorkspaceService& s, const std::string& branch, const std::function<void(mg::Composition&)>& f) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    mg::Composition c = snap->envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = snap->token.str();
    r.proposed = envelopeFromScore(c, snap->envelope.constraints).value();
    r.reason = "edit";
    return s.commit(r, Actor::user());
}

mg::Result<SavedCandidate> candidate(WorkspaceService& s, int note, int delta) {
    auto head = s.snapshot("main");
    if (!head.ok()) return head.error();
    mg::Composition c = head->envelope.score;
    c.tracks[0].notes[static_cast<std::size_t>(note)].pitch += delta;
    return saveCandidate(s, head.value(), "candidate/bass", envelopeFromScore(c).value(), "bass", "idea", "", ProviderRef{"local-qwen", "qwen3"});
}

mg::Status insertEvent(MemoryWorkspaceStore& store, const std::string& kind, const std::string& subject, const std::string& payload) {
    auto tx = store.write();
    if (!tx.ok()) return tx.error();
    if (auto s = tx.value()->appendEvent(EventRecord{processIdGenerator().next<IdKind::Event>().value(), kind, subject, payload, utcNow()}); !s.ok()) return s;
    return tx.value()->commit();
}

std::uint64_t blobSize(StoreReader& rd, const std::string& hash) {
    const BlobKind kinds[] = {BlobKind::Envelope, BlobKind::Score, BlobKind::Plan, BlobKind::Constraints, BlobKind::Locks};
    for (auto k : kinds)
        if (auto b = rd.blobs().get(hash, k); b.ok()) return b.value().size();
    return 0;
}

struct World {
    std::map<std::string, std::string> heads;
    std::map<std::string, std::vector<std::string>> history;
    std::vector<std::string> names;
    bool operator==(const World&) const = default;
};
World capture(WorkspaceService& s) {
    World w;
    for (const auto& b : s.branches().value()) {
        w.heads[b.name] = s.snapshot(b.name)->token.str();
        for (const auto& h : s.history(b.name, 1000).value()) w.history[b.name].push_back(h.record.id.str());
    }
    for (const auto& n : s.namedVersions().value()) w.names.push_back(n.name + "=" + n.revision.str());
    return w;
}

const CleanupCandidate* find(const std::vector<CleanupCandidate>& list, const RevisionId& r) {
    for (const auto& c : list)
        if (c.revision == r) return &c;
    return nullptr;
}
bool hasReason(const CleanupCandidate* c, const std::string& reason) {
    return c && std::find(c->reasons.begin(), c->reasons.end(), reason) != c->reasons.end();
}

int run() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Budget");
    CHECK(svc.ok());
    auto& s = svc.value();
    CHECK(edit(s, "main", [](mg::Composition& c) { c = song(); }).ok());
    auto v2 = edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[0].pitch += 1; });
    CHECK(v2.ok());
    CHECK(edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[1].pitch += 1; }).ok());
    // v4 restores v2: no new content.
    auto v4 = s.restore("main", s.snapshot("main")->token.str(), v2->revision.str(), ChangeKind::Restore, "back", Actor::user());
    CHECK(v4.ok());

    // ---- report against an independent oracle ----
    {
        auto rd = store.read();
        CHECK(rd.ok());
        auto report = measureStorage(*rd.value());
        CHECK(report.ok());
        auto graph = RevisionGraph::load(*rd.value());
        CHECK(graph.ok());
        std::uint64_t referenced = 0;
        std::set<std::string> unique;
        for (const auto& r : graph.value().records()) {
            std::vector<std::string> hashes{r.envelopeHash, r.scoreHash, r.constraintHash, r.lockHash};
            if (r.planHash) hashes.push_back(*r.planHash);
            for (const auto& h : hashes) {
                referenced += blobSize(*rd.value(), h);
                unique.insert(h);
            }
        }
        std::uint64_t stored = 0;
        for (const auto& h : unique) stored += blobSize(*rd.value(), h);
        CHECK(report->versions == graph.value().size());
        CHECK(report->referencedBytes == referenced && report->storedVersionBytes == stored && report->sharedBytes == referenced - stored);
        std::uint64_t growthSum = 0;
        for (const auto& g : report->growth) growthSum += g.addedBytes;
        CHECK(growthSum == stored);
        CHECK(report->growth.back().revision == v4->revision && report->growth.back().addedBytes == 0);  // restore adds nothing
        CHECK(report->totalBytes == rd.value()->blobs().stats().bytes && report->totalBlobs == rd.value()->blobs().stats().blobs);
        CHECK(report->sharedBytes > 0);
    }

    // ---- budget ----
    {
        StorageReport r;
        StorageBudget b{1000, 80, "", {}};
        r.totalBytes = 799;
        CHECK(budgetLevel(r, b) == BudgetLevel::Ok);
        r.totalBytes = 800;
        CHECK(budgetLevel(r, b) == BudgetLevel::Approaching);
        r.totalBytes = 1000;
        CHECK(budgetLevel(r, b) == BudgetLevel::Approaching);
        r.totalBytes = 1001;
        CHECK(budgetLevel(r, b) == BudgetLevel::Over);
        auto rd = store.read();
        auto def = currentBudget(*rd.value(), s.info().id);
        CHECK(def.ok() && def->limitBytes == kDefaultBudgetBytes && def->warnPercent == 80 && def->setBy.empty());
    }
    CHECK(CODE(setStorageBudget(s, 10, 80, Actor::user()), "ws.storage.quota"));
    CHECK(CODE(setStorageBudget(s, kMinBudgetBytes, 100, Actor::user()), "ws.storage.quota"));
    CHECK(CODE(setStorageBudget(s, kMinBudgetBytes, 80, Actor::agent("bass")), "ws.service.not_permitted"));
    auto setB = setStorageBudget(s, kMinBudgetBytes, 50, Actor::user());
    CHECK(setB.ok());
    {
        const auto before = store.read().value()->blobs().stats();
        auto reopened = WorkspaceService::open(store);
        CHECK(reopened.ok());
        auto rd = store.read();
        auto b = currentBudget(*rd.value(), reopened->info().id);
        CHECK(b.ok() && b->limitBytes == kMinBudgetBytes && b->warnPercent == 50 && b->setBy == "user");
        auto report = measureStorage(*rd.value());
        CHECK(report.ok());
        (void)budgetLevel(report.value(), b.value());
        const auto after = store.read().value()->blobs().stats();
        CHECK(after.blobs == before.blobs && after.bytes == before.bytes);  // classification never removes anything
    }

    // ---- candidates with every kind of reference ----
    auto cA = candidate(s, 2, 5);   // rejected by a decision row that names it: marked, kept (the row references it)
    auto cB = candidate(s, 3, 5);   // eligible
    auto cG = candidate(s, 4, 5);   // rejected through a guided-mode patch decision, eligible
    auto cBase = candidate(s, 5, 5);  // base of other work
    auto cMerge = candidate(s, 6, 5);  // merged into main
    auto cProm = candidate(s, 7, 5);  // promoted to an alternative
    auto cName = candidate(s, 8, 5);  // named
    auto cKept = candidate(s, 9, 5);  // content accepted on main
    auto cMore = candidate(s, 10, 5);  // its branch has a second version
    for (const auto* c : {&cA, &cB, &cG, &cBase, &cMerge, &cProm, &cName, &cKept, &cMore}) CHECK(c->ok());
    {
        auto tx = store.write();
        CHECK(tx.ok());
        DecisionRecord d;
        d.id = processIdGenerator().next<IdKind::Decision>().value();
        d.kind = DecisionKind::Reject;
        d.baseRevision = cA->revision;
        d.actor = "user";
        d.rationale = "no";
        d.createdAt = utcNow();
        CHECK(tx.value()->insertDecision(d).ok());
        mg::Json rec = mg::Json::object();
        rec["candidateRevision"] = mg::Json(cG->revision.str());
        rec["candidateHash"] = mg::Json(cG->hash);
        auto put = tx.value()->writeBlobs().put(BlobKind::Candidate, rec.dump());
        CHECK(put.ok() && tx.value()->commit().ok());
        mg::Json ev = mg::Json::object();
        ev["schema"] = mg::Json("mg.mode.decision/1");  // as every program wrote it; a record without it is damaged (MG-2900)
        ev["subject"] = mg::Json("patch");
        ev["choice"] = mg::Json("reject");
        ev["candidate"] = mg::Json(put->ref.hash);
        CHECK(insertEvent(store, "mode.decision", "ses_" + std::string(36, '0'), ev.dump()).ok());
    }
    CHECK(s.createBranch("from-candidate", BranchKind::Draft, cBase->revision.str(), Actor::user()).ok());
    CHECK(edit(s, "from-candidate", [](mg::Composition& c) { c.tracks[0].notes[11].pitch += 1; }).ok());
    {
        auto staged = stagePromotion(s, "main", cMerge->revision.str(), cMerge->hash);
        CHECK(staged.ok());
        auto person = DocumentBridge::attach(s, "main");
        CHECK(person.ok() && commitPromotion(person.value(), staged.value(), "take").ok());
    }
    CHECK(s.promoteCandidate(PromotionRequest{cProm->revision.str(), cProm->hash, "Kept idea", "", "", std::nullopt}, Actor::user()).ok());
    CHECK(s.nameVersion(cName->revision.str(), "Candidate name", Actor::user()).ok());
    {
        auto person = DocumentBridge::attach(s, "main");
        CHECK(person.ok());
        // Make the main content equal to the candidate's content (acceptance of exactly that content).
        auto content = s.snapshotAt(cKept->revision.str()).value().envelope;
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = s.snapshot("main")->token.str();
        r.proposed = content;
        r.kind = ChangeKind::Approval;
        r.reason = "accept";
        CHECK(s.commit(r, Actor::user()).ok());
    }
    {
        // A second version on cMore's branch (by the assistant).
        auto snap = s.snapshot(cMore->branch).value();
        mg::Composition c = snap.envelope.score;
        c.tracks[0].notes[12].pitch += 1;
        ChangeRequest r;
        r.branch = cMore->branch;
        r.baseToken = snap.token.str();
        r.proposed = envelopeFromScore(c).value();
        r.kind = ChangeKind::AgentPatch;
        r.reason = "more";
        CHECK(s.commit(r, Actor::agent("bass")).ok());
    }
    std::vector<CleanupCandidate> list;
    {
        auto rd = store.read();
        auto l = cleanupCandidates(*rd.value());
        CHECK(l.ok());
        list = l.value();
    }
    const auto* a = find(list, cA->revision);
    const auto* b = find(list, cB->revision);
    const auto* g = find(list, cG->revision);
    CHECK(a && !a->eligible && a->rejected && a->role == "bass" && hasReason(a, "decision"));
    CHECK(b && b->eligible && !b->rejected);
    CHECK(g && g->eligible && g->rejected);
    CHECK(hasReason(find(list, cBase->revision), "base_of_other_work"));
    CHECK(hasReason(find(list, cMerge->revision), "merge_parent"));
    CHECK(hasReason(find(list, cProm->revision), "branch_head_elsewhere") && hasReason(find(list, cProm->revision), "decision"));
    CHECK(hasReason(find(list, cName->revision), "named"));
    CHECK(hasReason(find(list, cKept->revision), "content_kept_elsewhere"));
    CHECK(find(list, cMore->revision) == nullptr || hasReason(find(list, cMore->revision), "not_alone"));
    for (const auto* r : {&cBase, &cMerge, &cProm, &cName, &cKept}) CHECK(!find(list, (*r)->revision)->eligible);

    // ---- refusals remove nothing ----
    const auto statsBefore = store.read().value()->blobs().stats();
    const World worldBefore = capture(s);
    CHECK(CODE(previewCleanup(*store.read().value(), {}), "ws.cleanup.empty"));
    CHECK(CODE(previewCleanup(*store.read().value(), {cName->revision}), "ws.cleanup.ineligible"));
    auto plan = previewCleanup(*store.read().value(), {cG->revision, cB->revision});
    CHECK(plan.ok() && plan->revisions.size() == 2 && plan->branches.size() == 2 && !plan->blobs.empty() && plan->freedBytes > 0);
    CHECK(CODE(s.cleanupCandidates({cG->revision, cB->revision}, std::string(64, '0'), Actor::user()), "ws.cleanup.changed"));
    CHECK(CODE(s.cleanupCandidates({cG->revision, cB->revision}, plan->code, Actor::agent("bass")), "ws.service.not_permitted"));
    CHECK(CODE(s.cleanupCandidates({cKept->revision}, plan->code, Actor::user()), "ws.cleanup.ineligible"));
    CHECK(CODE(s.cleanupCandidates({}, plan->code, Actor::user()), "ws.cleanup.empty"));
    store.setReadOnly(true);
    CHECK(CODE(s.cleanupCandidates({cG->revision, cB->revision}, plan->code, Actor::user()), "ws.service.read_only"));
    store.setReadOnly(false);
    CHECK(store.read().value()->blobs().stats().blobs == statsBefore.blobs && capture(s) == worldBefore);

    // ---- confirmed cleanup ----
    auto done = s.cleanupCandidates({cB->revision, cG->revision}, plan->code, Actor::user());
    if (!done.ok()) std::fprintf(stderr, "%s\n", done.error().message.c_str());
    CHECK(done.ok() && done->code == plan->code);
    const auto statsAfter = store.read().value()->blobs().stats();
    CHECK(statsBefore.blobs - statsAfter.blobs == plan->blobs.size());
    CHECK(statsBefore.bytes - statsAfter.bytes == plan->freedBytes);
    World expect = worldBefore;
    for (const auto& n : plan->branchNames) {
        expect.heads.erase(n);
        expect.history.erase(n);
    }
    CHECK(capture(s) == expect);
    CHECK(!s.snapshotAt(cG->revision.str()).ok() && !s.snapshotAt(cB->revision.str()).ok() && s.snapshotAt(cA->revision.str()).ok());
    {
        auto graph = s.graph();
        CHECK(graph.ok());
        for (const auto& r : graph.value().records()) CHECK(s.snapshotAt(r.id.str()).ok());  // every kept version verifies
        CHECK(s.verifyGraph(true).value().ok());
        auto rd = store.read();
        int records = 0;
        for (const auto& e : rd.value()->eventsFor(s.info().id.str()).value())
            if (e.kind == kHistoryCleanupEvent) {
                ++records;
                auto p = mg::Json::parse(e.payload);
                CHECK(p.ok() && p.value()["code"].asString() == plan->code && p.value()["freed_bytes"].asInt() == static_cast<std::int64_t>(plan->freedBytes));
            }
        CHECK(records == 1);
        auto l = cleanupCandidates(*rd.value());
        CHECK(l.ok() && find(l.value(), cG->revision) == nullptr && find(l.value(), cB->revision) == nullptr && find(l.value(), cA->revision) && find(l.value(), cA->revision)->rejected);
    }
    // The newest version keeps the sequence counter: a candidate saved last is not removable until something follows it.
    {
        auto cNew = candidate(s, 13, 3);
        CHECK(cNew.ok());
        auto rd = store.read();
        auto l = cleanupCandidates(*rd.value());
        CHECK(l.ok() && hasReason(find(l.value(), cNew->revision), "newest_version"));
    }
    std::printf("storage: report equals the oracle, thresholds exact, budget persists, 7 ineligibility reasons, cleanup freed %llu bytes "
                "exactly as previewed, refusals remove nothing\n",
                static_cast<unsigned long long>(plan->freedBytes));
    return 0;
}

// MG-4263 (FR-013, SC-008): an assistant draft that a merge limited to bars took in part keeps the rest. The merge is
// recorded with one parent and names the rest; the cleanup never offers the draft, and its only reason is
// rest_not_merged [planted: a cleanup that ignores the rest offers it; the same draft before the merge is eligible]; a
// whole merge afterwards takes the rest (not ws.merge.nothing).
int checkPartialMergeKeepsDraft() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Rest");
    CHECK(svc.ok());
    auto& s = svc.value();
    CHECK(edit(s, "main", [](mg::Composition& c) { c = song(); }).ok());
    auto head = s.snapshot("main");
    CHECK(head.ok());
    mg::Composition idea = head->envelope.score;
    idea.tracks[0].notes[0].pitch += 2;   // tick 0: inside bar 1
    idea.tracks[0].notes[15].pitch += 2;  // tick 3600: outside bar 1
    const mg::StableId restNote = idea.tracks[0].notes[15].id;
    auto draft = saveCandidate(s, head.value(), "candidate/rest", envelopeFromScore(idea).value(), "bass", "idea", "", ProviderRef{"local-qwen", "qwen3"});
    CHECK(draft.ok());
    const auto eligibleNow = [&](bool& eligible, std::vector<std::string>& reasons) {
        auto rd = store.read();
        if (!rd.ok()) return false;
        auto l = cleanupCandidates(*rd.value());
        if (!l.ok()) return false;
        const auto* c = find(l.value(), draft->revision);
        if (!c) return false;
        eligible = c->eligible;
        reasons = c->reasons;
        return true;
    };
    bool eligible = false;
    std::vector<std::string> reasons;
    // The merge commit below becomes the newest version; before it, the draft is the newest (that reason is not the guard).
    CHECK(edit(s, "main", [](mg::Composition& c) { c.title = "Rest 2"; }).ok());
    CHECK(eligibleNow(eligible, reasons) && eligible);  // planted: without the guard the draft is removable
    MergeScope bar1;
    bar1.begin = 0;
    bar1.end = 480;
    auto staged = stageMerge(s, "main", draft->revision.str(), bar1);
    CHECK(staged.ok() && staged->clean() && staged->partial());
    const std::string restKey = "note:" + std::to_string(restNote);
    CHECK(std::find(staged->rest.begin(), staged->rest.end(), restKey) != staged->rest.end());
    CHECK(std::find(staged->leftOut.begin(), staged->leftOut.end(), MergeLeftOut{restKey, "outside_scope"}) != staged->leftOut.end());
    {
        auto person = DocumentBridge::attach(s, "main");
        CHECK(person.ok() && commitMerge(person.value(), staged.value(), "take bar 1").ok());
    }
    auto mainHead = s.snapshot("main");
    CHECK(mainHead.ok() && mainHead->revision.parents.size() == 1);
    CHECK(eligibleNow(eligible, reasons) && !eligible);
    CHECK(reasons == std::vector<std::string>{"rest_not_merged"});
    auto again = stageMerge(s, "main", draft->revision.str(), MergeScope{});
    CHECK(again.ok() && !again->partial());
    CHECK(std::find(again->applied.begin(), again->applied.end(), restKey) != again->applied.end());
    return 0;
}

// MG-4263 way 1 (FR-013): two limited merges of one draft, the second undone, and the third change made on main by hand. The song does
// not have the note of the undone merge, so the draft is the only copy of it and is never offered.
// [planted: the undone merge still counts: nothing is left over and the draft is offered as safe to remove]
int checkUndoneMergeKeepsDraft() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Undone");
    CHECK(svc.ok());
    auto& s = svc.value();
    CHECK(edit(s, "main", [](mg::Composition& c) { c = song(); }).ok());
    auto head = s.snapshot("main");
    CHECK(head.ok());
    mg::Composition idea = head->envelope.score;
    for (const std::size_t k : {std::size_t{0}, std::size_t{8}, std::size_t{15}}) idea.tracks[0].notes[k].pitch += 2;  // ticks 0, 1920 and 3600
    const std::string undoneKey = "note:" + std::to_string(idea.tracks[0].notes[15].id);
    auto draft = saveCandidate(s, head.value(), "candidate/undone", envelopeFromScore(idea).value(), "bass", "idea", "", ProviderRef{"local-qwen", "qwen3"});
    CHECK(draft.ok());
    for (const mg::Tick from : {mg::Tick(0), mg::Tick(3360)}) {
        MergeScope part;
        part.begin = from;
        part.end = from + 480;
        const auto staged = stageMerge(s, "main", draft->revision.str(), part);
        CHECK(staged.ok() && staged->clean() && staged->partial());
        auto person = DocumentBridge::attach(s, "main");
        CHECK(person.ok() && commitMerge(person.value(), staged.value(), "a part").ok());
    }
    {
        auto person = DocumentBridge::attach(s, "main");
        CHECK(person.ok() && person->undo().ok());
    }
    CHECK(edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[8].pitch += 2; }).ok());
    auto rd = store.read();
    CHECK(rd.ok());
    const auto list = cleanupCandidates(*rd.value());
    CHECK(list.ok());
    const auto* c = find(list.value(), draft->revision);
    CHECK(c && !c->eligible && c->reasons == std::vector<std::string>{"rest_not_merged"});
    CHECK(c->leftOver && c->leftOver->rest.items == std::vector<std::string>{undoneKey});
    return 0;
}

// MG-4263 T038 (FR-013): drafts of an older workspace. The older program recorded a merge limited to bars as complete (the
// draft as a merge parent), and the acceptance of selected bars (MG-508) with one parent and no trace the cleanup looked at.
// Both drafts still hold a note that main does not have. [planted: without the comparison the older merge names only
// merge_parent, and the accepted draft is offered for removal: its bar 8 note is lost for good]
struct OldDraft {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    std::optional<SavedCandidate> draft;
    std::string restKey;
    // `accepted`: the acceptance of bar 1; otherwise the older program's merge of bar 1.
    explicit OldDraft(bool accepted) {
        auto s = WorkspaceService::create(store, "old");
        if (!s.ok()) return;
        svc.emplace(std::move(s).take());
        if (!edit(*svc, "main", [](mg::Composition& c) { c = song(); }).ok()) return;
        const auto head = svc->snapshot("main");
        if (!head.ok()) return;
        mg::Composition idea = head->envelope.score;
        idea.tracks[0].notes[0].pitch += 2;   // taken
        idea.tracks[0].notes[15].pitch += 2;  // left out
        restKey = "note:" + std::to_string(idea.tracks[0].notes[15].id);
        auto saved = saveCandidate(*svc, head.value(), "candidate/old", envelopeFromScore(idea).value(), "bass", "idea", "",
                                   ProviderRef{"local-qwen", "qwen3"});
        if (!saved.ok()) return;
        MergeScope first;
        first.begin = 0;
        first.end = 240;
        const auto staged = stageMerge(*svc, "main", saved->revision.str(), first);
        if (!staged.ok()) return;
        auto person = DocumentBridge::attach(*svc, "main");
        if (!person.ok()) return;
        const auto done = accepted ? person->acceptPartial(staged->proposed, staged->currentToken, saved->revision, saved->hash, "bars 1-1", "take bar 1",
                                                           staged->target.id, std::nullopt)
                                   : person->merge(staged->proposed, staged->currentToken, {saved->revision}, "old program: bar 1", staged->target.id);
        if (!done.ok()) return;
        draft = saved.value();
    }
    std::optional<CleanupCandidate> listed() {
        auto rd = store.read();
        if (!rd.ok()) return std::nullopt;
        const auto l = cleanupCandidates(*rd.value());
        if (!l.ok()) return std::nullopt;
        const auto* c = find(l.value(), draft->revision);
        return c ? std::optional<CleanupCandidate>(*c) : std::nullopt;
    }
};
int checkOlderDraftKept() {
    for (const bool accepted : {false, true}) {
        OldDraft f(accepted);
        CHECK(f.draft);
        const auto c = f.listed();
        CHECK(c && !c->eligible && hasReason(&*c, kReasonRestNotMerged));
        CHECK(hasReason(&*c, "merge_parent") == !accepted);
        CHECK(c->onlyLeftOver == accepted);
        CHECK(c->leftOver && c->leftOver->into == "main" && c->leftOver->rest.items == std::vector<std::string>{f.restKey});
        CHECK(c->leftOver->rest.parts.size() == 1 && c->leftOver->rest.parts[0].changes == 1);
        CHECK(CODE(previewCleanup(*f.store.read().value(), {f.draft->revision}), accepted ? "ws.cleanup.left_over" : "ws.cleanup.ineligible"));
    }
    return 0;
}
// MG-4263 T040 (FR-013): removing such a draft on purpose names what would be lost and needs its own yes, beside the code of
// the plan. [planted: the plan's code alone is enough: the draft and its note are gone]
int checkRemovalNeedsItsOwnYes() {
    OldDraft f(true);
    CHECK(f.draft);
    const std::vector<RevisionId> one{f.draft->revision};
    const auto refused = previewCleanup(*f.store.read().value(), one);
    CHECK(!refused.ok() && refused.error().code == "ws.cleanup.left_over");
    CHECK(refused.error().message.find("not in main: track ") != std::string::npos && refused.error().message.find("(Bass) bar 2, 1 change;") != std::string::npos);
    const auto plan = previewCleanup(*f.store.read().value(), one, true);
    CHECK(plan.ok() && plan->losses.size() == 1 && plan->losses[0].revision == f.draft->revision);
    CHECK(plan->losses[0].leftOver.rest.items == std::vector<std::string>{f.restKey});
    CHECK(cleanupPlanJson(plan.value()).find(f.restKey) != std::string::npos);
    CHECK(CODE(f.svc->cleanupCandidates(one, plan->code, Actor::user()), "ws.cleanup.left_over"));
    CHECK(f.svc->snapshotAt(f.draft->revision.str()).ok());
    CHECK(CODE(f.svc->cleanupCandidates(one, plan->code, Actor::agent("bass"), true), "ws.service.not_permitted"));
    CHECK(CODE(f.svc->cleanupCandidates(one, std::string(64, '0'), Actor::user(), true), "ws.cleanup.changed"));
    CHECK(f.svc->cleanupCandidates(one, plan->code, Actor::user(), true).ok());
    CHECK(!f.svc->snapshotAt(f.draft->revision.str()).ok());
    // The song goes on without that draft: the record names a version that is gone, and nothing fails over it.
    CHECK(f.svc->createBranch("next", BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(edit(*f.svc, "next", [](mg::Composition& c) { c.tracks[0].notes[4].pitch += 1; }).ok());
    CHECK(stageMerge(*f.svc, "main", "next", MergeScope{}).ok());
    // An older merge has the draft as a parent: the history needs it, so no yes removes it.
    OldDraft g(false);
    CHECK(g.draft);
    CHECK(CODE(previewCleanup(*g.store.read().value(), {g.draft->revision}, true), "ws.cleanup.ineligible"));
    return 0;
}
// MG-4263 T039 (FR-013): rest_not_merged ends once nothing is left over: after a merge of the whole draft (which names the
// draft as a merge parent), and after the person made the same change on main by hand (the draft can be removed then).
// [planted: a reason read from the record alone stays for ever]
int checkRestCleared() {
    for (const bool byHand : {false, true}) {
        OldDraft f(true);
        CHECK(f.draft);
        const auto before = f.listed();
        CHECK(before && hasReason(&*before, kReasonRestNotMerged));
        if (byHand) {
            // With another title, so that no version of main has exactly the draft's content (that is a reason of its own).
            CHECK(edit(*f.svc, "main", [](mg::Composition& c) { c.tracks[0].notes[15].pitch += 2; c.title = "Later"; }).ok());
        } else {
            const auto rest = stageMerge(*f.svc, "main", f.draft->revision.str(), MergeScope{});
            CHECK(rest.ok() && rest->clean() && rest->applied == std::vector<std::string>{f.restKey});
            auto person = DocumentBridge::attach(*f.svc, "main");
            CHECK(person.ok() && commitMerge(person.value(), rest.value(), "the rest").ok());
        }
        const auto after = f.listed();
        CHECK(after && !after->leftOver && !hasReason(&*after, kReasonRestNotMerged));
        CHECK(after->eligible == byHand && hasReason(&*after, "merge_parent") == !byHand);
    }
    return 0;
}
// A version that cannot be read: what the draft holds cannot be compared; that is never "nothing left over".
int checkUnreadableKept() {
    OldDraft f(true);
    CHECK(f.draft);
    auto rd = f.store.read();
    CHECK(rd.ok());
    const auto graph = RevisionGraph::load(*rd.value());
    const auto gone = processIdGenerator().next<IdKind::Revision>();
    CHECK(graph.ok() && gone.ok());
    const auto main = f.svc->snapshot("main");
    CHECK(main.ok());
    CHECK(draftRest(*rd.value(), graph.value(), gone.value(), f.draft->revision).unknown == "ws.service.revision");
    CHECK(draftRest(*rd.value(), graph.value(), main->revision.id, gone.value()).unknown == "ws.service.revision");
    CHECK(!draftRest(*rd.value(), graph.value(), main->revision.id, gone.value()).empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_storage_budget_core_check) {
    if (run() != 0) return 1;
    if (checkPartialMergeKeepsDraft() != 0) return 1;
    if (checkUndoneMergeKeepsDraft() != 0) return 1;
    if (checkOlderDraftKept() != 0) return 1;
    if (checkRestCleared() != 0) return 1;
    if (checkRemovalNeedsItsOwnYes() != 0) return 1;
    if (checkUnreadableKept() != 0) return 1;
    std::printf("workspace_storage_budget_check: OK\n");
    return 0;
}
