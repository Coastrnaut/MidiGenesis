// MG-2547 (backlog.r8_274.ac01): a candidate promoted by merge keeps the model credit. Qt-free, in memory, no provider call
// (the provider label is given by the test). An assistant's candidate saved with a provider label (the stored form of an
// MG-505 revision request or an MG-363 role result) is promoted onto main by merge (MG-388 commitPromotion): the promoted
// version records the same provider label, its author is still the person, its operation is still merge, its parents are
// the old main head then the candidate, and its decision is promote naming the candidate's content hash; the MG-3048 phrase
// lineage step of the promotion names the model; verifyGraph(true) has no finding. A candidate without a label gives a
// promoted version without one (FR-003); an ordinary merge that carries a label is refused and stores nothing (FR-002a).
// Planted (FR-006): the passed promotion route (DocumentBridge::promote with no label) on a fresh copy of the song; the same
// credit check must report the missing model on it.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <optional>
#include <string>

#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/phrase_lineage.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

const ProviderRef kModel{"local.test", "test-model-1"};

mg::Composition song() {
    mg::Composition c;
    c.title = "Credit";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.program = 81;
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 60 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Result<CommitResult> edit(WorkspaceService& s, const std::function<void(mg::Composition&)>& f) {
    auto snap = s.snapshot("main");
    if (!snap.ok()) return snap.error();
    mg::Composition c = snap->envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = snap->token.str();
    r.proposed = envelopeFromScore(c, snap->envelope.constraints).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "edit";
    return s.commit(r, Actor::user());
}

// A song on main plus an assistant's candidate (notes 5 and 6 changed) saved with `provider` on its own branch.
mg::Result<SavedCandidate> setUp(WorkspaceService& s, const std::optional<ProviderRef>& provider, int shift) {
    if (auto e = edit(s, [](mg::Composition& c) { c = song(); }); !e.ok()) return e.error();
    const auto head = s.snapshot("main");
    if (!head.ok()) return head.error();
    mg::Composition cand = head->envelope.score;
    cand.tracks[0].notes[5].pitch += shift;
    cand.tracks[0].notes[6].velocity = 60;
    auto saved = saveCandidate(s, head.value(), "candidate/melody", envelopeFromScore(cand).value(), "melody_specialist", "revision request",
                               "notes 5-6", provider);
    if (!saved.ok()) return saved;
    // The person edits main after the candidate was prepared (note 0 only), so the promotion is a real three-way merge.
    if (auto e = edit(s, [](mg::Composition& c) { c.tracks[0].notes[0].pitch += 2; }); !e.ok()) return e.error();
    return saved;
}

// The credit check (FR-001, FR-002, FR-004): empty when the promoted version keeps `want` and the promotion step names it.
std::string creditProblem(WorkspaceService& s, const RevisionId& promoted, const RevisionId& oldHead, const SavedCandidate& cand,
                          const std::optional<ProviderRef>& want) {
    auto meta = s.revisionMetadata(promoted.str());
    if (!meta.ok()) return "no metadata: " + meta.error().code;
    if (meta->provider != want) return want ? "the promoted version names no model" : "the promoted version names a model";
    if (meta->authorType != ActorKind::User) return "the promoted version's author is not the person";
    if (meta->operation != "merge") return "the promoted version's operation is " + meta->operation;
    auto snap = s.snapshotAt(promoted.str());
    if (!snap.ok()) return "promoted version unreadable";
    if (snap->revision.parents.size() != 2 || snap->revision.parents[0] != oldHead || snap->revision.parents[1] != cand.revision)
        return "parents are not {old head, candidate}";
    const auto& song = snap->envelope.score;
    auto lineage = phraseLineage(s, snap.value(), song.tracks[0].id, 1, song.totalBars());
    if (!lineage.ok()) return "no phrase lineage: " + lineage.error().code;
    for (const auto& step : lineage->steps)
        if (step.revision == promoted.str())
            return step.model == (want ? want->model : std::string()) ? std::string() : "the lineage promotion step names '" + step.model + "'";
    return "the lineage has no promotion step";
}

// The decision (not the version's reason) names the candidate and its content hash, as today (FR-005).
bool decisionIsPromote(MemoryWorkspaceStore& store, const RevisionId& promoted, const std::string& candidateHash) {
    auto rd = store.read();
    if (!rd.ok()) return false;
    auto d = rd.value()->decisions(1);
    return d.ok() && !d->empty() && d->front().kind == DecisionKind::Promote && d->front().resultRevision == promoted &&
           d->front().rationale.find(candidateHash) != std::string::npos;
}

int run() {
    // ---- US1 scenarios 1 and 2: credit kept through merge promotion ----
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Credit");
    CHECK(svc.ok());
    auto& s = svc.value();
    auto cand = setUp(s, kModel, 7);
    CHECK(cand.ok());
    CHECK(s.revisionMetadata(cand->revision.str())->provider == kModel);
    const RevisionId oldHead = s.snapshot("main")->revision.id;
    auto staged = stagePromotion(s, "main", cand->revision.str(), cand->hash);
    CHECK(staged.ok() && staged->merge.clean() && staged->provider == kModel);
    auto person = DocumentBridge::attach(s, "main");
    CHECK(person.ok());
    auto promoted = commitPromotion(person.value(), staged.value(), "take it");
    if (!promoted.ok()) std::fprintf(stderr, "%s: %s\n", promoted.error().code.c_str(), promoted.error().message.c_str());
    CHECK(promoted.ok());
    {
        const std::string p = creditProblem(s, promoted->revision, oldHead, cand.value(), kModel);
        if (!p.empty()) std::fprintf(stderr, "credit: %s\n", p.c_str());
        CHECK(p.empty());
    }
    CHECK(decisionIsPromote(store, promoted->revision, cand->hash));
    {
        auto report = s.verifyGraph(true);
        CHECK(report.ok() && report->ok() && report->findings.empty());
    }

    // ---- scenario 3 (FR-003): a candidate without a label gives a promoted version without one ----
    {
        MemoryWorkspaceStore store2;
        auto svc2 = WorkspaceService::create(store2, "Credit");
        CHECK(svc2.ok());
        auto& s2 = svc2.value();
        auto offline = setUp(s2, std::nullopt, 5);
        CHECK(offline.ok());
        const RevisionId head2 = s2.snapshot("main")->revision.id;
        auto st = stagePromotion(s2, "main", offline->revision.str(), offline->hash);
        CHECK(st.ok() && st->merge.clean() && !st->provider);
        auto b2 = DocumentBridge::attach(s2, "main");
        CHECK(b2.ok());
        auto pr = commitPromotion(b2.value(), st.value(), "take the offline one");
        CHECK(pr.ok());
        CHECK(!s2.revisionMetadata(pr->revision.str())->provider);
        CHECK(creditProblem(s2, pr->revision, head2, offline.value(), std::nullopt).empty());
    }

    // ---- FR-002a: an ordinary merge carrying a label is refused and stores nothing ----
    {
        MemoryWorkspaceStore store3;
        auto svc3 = WorkspaceService::create(store3, "Credit");
        CHECK(svc3.ok());
        auto& s3 = svc3.value();
        auto other = setUp(s3, std::nullopt, 3);
        CHECK(other.ok());
        const auto head3 = s3.snapshot("main").value();
        const auto other3 = s3.snapshotAt(other->revision.str()).value();
        auto countVersions = [&]() { return s3.history("main", 1000).value().size(); };
        const auto before = countVersions();
        ChangeRequest r;
        r.branch = "main";
        r.baseToken = head3.token.str();
        r.proposed = other3.envelope;
        r.kind = ChangeKind::Merge;
        r.mergeParents = {other->revision};
        r.reason = "merge with a label";
        r.decision = DecisionInput{DecisionKind::Merge, std::nullopt, "merge"};
        r.provider = kModel;
        auto refused = s3.commit(r, Actor::user());
        CHECK(!refused.ok() && refused.error().code == "ws.service.provider");
        r.decision.reset();  // no decision at all: still refused
        refused = s3.commit(r, Actor::user());
        CHECK(!refused.ok() && refused.error().code == "ws.service.provider");
        CHECK(countVersions() == before && s3.snapshot("main")->token.str() == head3.token.str());
        // Labels still follow the MG-378 rules on a promotion: key-like text is refused.
        auto b3 = DocumentBridge::attach(s3, "main");
        CHECK(b3.ok());
        auto st = stagePromotion(s3, "main", other->revision.str(), other->hash);
        CHECK(st.ok());
        RevisionEnvelope proposed = st->merge.proposed;
        auto keyLike = b3->promote(std::move(proposed), st->merge.currentToken, st->candidate, st->candidateHash, "key", st->merge.target.id,
                                   ProviderRef{"local.test", "sk-ant-abcdefghijklmnop"});
        CHECK(!keyLike.ok() && keyLike.error().code == "ws.service.provider");
        CHECK(countVersions() == before);
    }

    // ---- planted-passed-promotion (FR-006): the passed route records no credit; the check must catch it ----
    {
        MemoryWorkspaceStore store4;
        auto svc4 = WorkspaceService::create(store4, "Credit");
        CHECK(svc4.ok());
        auto& s4 = svc4.value();
        auto c4 = setUp(s4, kModel, 7);
        CHECK(c4.ok());
        const RevisionId head4 = s4.snapshot("main")->revision.id;
        auto st = stagePromotion(s4, "main", c4->revision.str(), c4->hash);
        CHECK(st.ok() && st->merge.clean() && st->provider == kModel);
        auto b4 = DocumentBridge::attach(s4, "main");
        CHECK(b4.ok());
        RevisionEnvelope proposed = st->merge.proposed;
        rememberMerge(proposed.score, st->merge);
        auto passed = b4->promote(std::move(proposed), st->merge.currentToken, st->candidate, st->candidateHash, "take it (passed route)",
                                  st->merge.target.id);  // no provider: the behaviour before MG-2547
        CHECK(passed.ok());
        const std::string p = creditProblem(s4, passed->revision, head4, c4.value(), kModel);
        CHECK(!p.empty());  // the planted case is caught
        std::printf("planted-passed-promotion caught: %s\n", p.c_str());
    }

    std::printf("promotion_credit_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(promotion_credit_check) { return run(); }
