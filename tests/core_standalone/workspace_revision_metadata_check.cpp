// Qt-free revision metadata check (MG-378): links only mg_core and runs in every preset including core-only.
// An all-operations fixture (create, manual edit, lock change, constraints, MGL compile, restore, undo, redo, agent
// proposal with provider details on a draft, approval with the provider as source, merge) is compared with a
// hand-written oracle table; every node of the revision graph is attributable; invalid provider details are refused
// before anything is stored; no stored event carries a transcript-like sentinel, key-like or e-mail-like text; a
// conflicting second commit record and a failed save are handled; payloads without the marker read as derived.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/workspace/revision_graph.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

const char* kSentinel = "SENTINEL-PROMPT-TEXT-never-stored";

mg::Composition scoreWith(int pitchOffset, bool lockFirst = false) {
    mg::Composition c;
    c.title = "Meta";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    t.role = mg::TrackRole::Lead;
    for (int i = 0; i < 3; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 60 + i + pitchOffset;
        n.locked = lockFirst && i == 0;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

ChangeRequest change(const Snapshot& base, RevisionEnvelope env, ChangeKind kind, std::string reason, std::string scope = {}) {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = std::move(env);
    r.kind = kind;
    r.reason = std::move(reason);
    r.scope = std::move(scope);
    return r;
}

struct Expect {
    RevisionId id;
    ActorKind type;
    std::string role, operation;
    bool provider;
    std::optional<RevisionId> target;
};

int checkAllOperations() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Meta");
    CHECK(svc.ok());
    auto& s = svc.value();
    std::vector<Expect> want;
    const RevisionId root = s.snapshot("main")->revision.id;
    want.push_back({root, ActorKind::System, "", "create", false, std::nullopt});
    auto commit = [&](const std::string& branch, RevisionEnvelope env, ChangeKind kind, const Actor& who,
                      std::optional<ProviderRef> provider) -> mg::Result<CommitResult> {
        auto req = change(s.snapshot(branch).value(), std::move(env), kind, "why " + std::string(changeKindName(kind)), "bars 1-4");
        req.provider = std::move(provider);
        return s.commit(req, who);
    };
    auto r = commit("main", envelopeFromScore(scoreWith(0)).value(), ChangeKind::ManualEdit, Actor::user(), std::nullopt);
    CHECK(r.ok());
    want.push_back({r->revision, ActorKind::User, "", "manual_edit", false, std::nullopt});
    const RevisionId edit1 = r->revision;
    r = commit("main", envelopeFromScore(scoreWith(0, true)).value(), ChangeKind::LockChange, Actor::user(), std::nullopt);
    CHECK(r.ok());
    want.push_back({r->revision, ActorKind::User, "", "lock_change", false, std::nullopt});
    {
        mg::orch::IntentConstraint c;
        c.id = "calm";
        c.value = "keep the dynamics calm";
        auto env = withConstraints(s.snapshot("main")->envelope, {c});
        CHECK(env.ok());
        r = commit("main", env.value(), ChangeKind::Constraints, Actor::user(), std::nullopt);
        CHECK(r.ok());
        want.push_back({r->revision, ActorKind::User, "", "constraints", false, std::nullopt});
    }
    {
        auto env = s.snapshot("main")->envelope;
        env.score.tracks[0].notes[2].pitch += 5;
        env.locks = mg::orch::lockSummaryOf(env.score);
        r = commit("main", env, ChangeKind::MglCompile, Actor::user(), std::nullopt);
        CHECK(r.ok());
        want.push_back({r->revision, ActorKind::User, "", "mgl_compile", false, std::nullopt});
    }
    const RevisionId beforeRestore = r->revision;
    auto rs = s.restore("main", s.snapshot("main")->token.str(), edit1.str(), ChangeKind::Restore, "back to the first take", Actor::user());
    CHECK(rs.ok());
    want.push_back({rs->revision, ActorKind::User, "", "restore", false, edit1});
    auto un = s.restore("main", s.snapshot("main")->token.str(), beforeRestore.str(), ChangeKind::Undo, "undo", Actor::user());
    CHECK(un.ok());
    want.push_back({un->revision, ActorKind::User, "", "undo", false, beforeRestore});
    auto re = s.restore("main", s.snapshot("main")->token.str(), rs->revision.str(), ChangeKind::Redo, "redo", Actor::user());
    CHECK(re.ok());
    want.push_back({re->revision, ActorKind::User, "", "redo", false, rs->revision});
    // An agent role proposes on a draft branch through a local provider profile; the prompt text is never stored.
    CHECK(s.createBranch("ideas", BranchKind::Draft, "main", Actor::user()).ok());
    const ProviderRef qwen{"prof_local_qwen", "qwen/qwen3.8-27b"};
    const std::string prompt = std::string("Write a calmer bridge. ") + kSentinel;  // stays in the (unsent) request only
    (void)prompt;
    auto proposalEnv = envelopeFromScore(scoreWith(2)).value();
    proposalEnv.constraints = s.snapshot("ideas")->envelope.constraints;
    auto ap = commit("ideas", proposalEnv, ChangeKind::AgentPatch, Actor::agent("harmony"), qwen);
    CHECK(ap.ok());
    want.push_back({ap->revision, ActorKind::Agent, "harmony", "agent_patch", true, std::nullopt});
    // The person approves the proposal on main; the provider is recorded as the source of the approved content.
    auto approved = s.snapshot("ideas")->envelope;
    auto apv = commit("main", approved, ChangeKind::Approval, Actor::user(), qwen);
    CHECK(apv.ok());
    want.push_back({apv->revision, ActorKind::User, "", "approval", true, std::nullopt});
    // Merge the draft head as an additional parent.
    {
        auto env = s.snapshot("main")->envelope;
        env.score.tracks[0].notes[1].pitch += 1;
        auto req = change(s.snapshot("main").value(), env, ChangeKind::Merge, "merge ideas");
        req.mergeParents = {ap->revision};
        auto m = s.commit(req, Actor::user());
        CHECK(m.ok());
        want.push_back({m->revision, ActorKind::User, "", "merge", false, std::nullopt});
        auto md = s.revisionMetadata(m->revision.str());
        CHECK(md.ok() && md->mergeParents.size() == 1 && md->mergeParents[0] == ap->revision);
    }

    // Oracle table.
    for (const auto& w : want) {
        auto md = s.revisionMetadata(w.id.str());
        if (!md.ok()) std::fprintf(stderr, "metadata error %s: %s\n", md.error().code.c_str(), md.error().message.c_str());
        CHECK(md.ok());
        auto snap = s.snapshotAt(w.id.str());
        CHECK(snap.ok());
        CHECK(md->revision == w.id && md->sequence == snap->revision.sequence && md->branch == snap->revision.branch);
        CHECK(md->authorType == w.type && md->role == w.role && md->operation == w.operation);
        CHECK(md->author == snap->revision.author);
        CHECK(md->resultHash == snap->revision.envelopeHash);
        CHECK(md->provider.has_value() == w.provider);
        if (w.provider) CHECK(*md->provider == qwen);
        CHECK(md->target == w.target);
        if (w.operation == "create") {
            CHECK(!md->baseRevision && !md->baseHash && !md->recorded);
        } else {
            CHECK(md->recorded);
            CHECK(md->baseRevision == snap->revision.parents.front());
            CHECK(md->baseHash == s.snapshotAt(snap->revision.parents.front().str())->revision.envelopeHash);
            CHECK(md->rationale == snap->revision.reason && !md->rationale.empty());
            CHECK(md->scope == snap->revision.scope);
        }
    }
    CHECK(s.revisionMetadata(want[1].id.str())->scope == "bars 1-4");
    // Every node of the graph is attributable.
    auto g = s.graph();
    CHECK(g.ok() && g->size() == want.size());
    for (const auto& rec : g->records()) {
        auto md = s.revisionMetadata(rec.id.str());
        CHECK(md.ok() && !md->operation.empty() && !md->author.empty());
    }
    // No stored event carries the sentinel, key-like or e-mail-like text.
    auto rd = store.read();
    CHECK(rd.ok());
    auto events = rd.value()->events(10000);
    CHECK(events.ok() && !events->empty());
    for (const auto& e : events.value()) {
        CHECK(e.payload.find(kSentinel) == std::string::npos);
        CHECK(e.payload.find("sk-") == std::string::npos);
        CHECK(e.payload.find('@') == std::string::npos);
    }
    // Unknown and malformed ids.
    CHECK(CODE(s.revisionMetadata(processIdGenerator().next<IdKind::Revision>()->str()), "ws.service.revision"));
    CHECK(!s.revisionMetadata("not-an-id").ok());
    return 0;
}

int checkProviderValidation() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Meta");
    auto& s = svc.value();
    CHECK(s.commit(change(s.snapshot("main").value(), envelopeFromScore(scoreWith(0)).value(), ChangeKind::ManualEdit, "seed"), Actor::user()).ok());
    CHECK(s.createBranch("d", BranchKind::Draft, "main", Actor::user()).ok());
    CHECK(validateProviderRef({"prof_local_qwen", "qwen/qwen3.8-27b"}).ok());
    CHECK(validateProviderRef({"claude.api:default", "claude-opus-4"}).ok());
    const std::vector<ProviderRef> bad = {
        {"", "m"}, {"p", ""}, {std::string(65, 'a'), "m"}, {"p", std::string(129, 'm')}, {"p q", "m"}, {"p", "a model"},
        {"p", "user@example.invalid"}, {"p", "sk-ant-fake-key"}, {"SK-fake", "m"}, {"p", "line\nbreak"}, {"p", "back\\slash"},
        {"p/x", "m"}, {"p", "caf\xc3\xa9"}};
    for (const auto& p : bad) CHECK(CODE(validateProviderRef(p), "ws.service.provider"));
    const auto mainBefore = s.snapshot("main")->token;
    const auto draftBefore = s.snapshot("d")->token;
    // A provider on a person's manual edit is refused (stage and commit agree).
    auto req = change(s.snapshot("main").value(), envelopeFromScore(scoreWith(1)).value(), ChangeKind::ManualEdit, "edit");
    req.provider = ProviderRef{"prof_local_qwen", "qwen/qwen3.8-27b"};
    CHECK(CODE(s.stage(req, Actor::user()), "ws.service.provider"));
    CHECK(CODE(s.commit(req, Actor::user()), "ws.service.provider"));
    // Invalid values on an agent proposal are refused.
    for (const auto& p : bad) {
        auto a = change(s.snapshot("d").value(), envelopeFromScore(scoreWith(3)).value(), ChangeKind::AgentPatch, "proposal");
        a.provider = p;
        CHECK(CODE(s.commit(a, Actor::agent("melody")), "ws.service.provider"));
    }
    CHECK(s.snapshot("main")->token == mainBefore && s.snapshot("d")->token == draftBefore);
    // A restore target on a non-restore kind, or one whose content differs from the proposal, is refused.
    auto t = change(s.snapshot("main").value(), envelopeFromScore(scoreWith(4)).value(), ChangeKind::ManualEdit, "edit");
    t.restoreTarget = s.snapshot("main")->revision.id;
    CHECK(CODE(s.commit(t, Actor::user()), "ws.service.restore"));
    t.kind = ChangeKind::Restore;
    CHECK(CODE(s.commit(t, Actor::user()), "ws.service.restore"));
    CHECK(s.snapshot("main")->token == mainBefore);
    return 0;
}

int checkDriftAndFailures() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Meta");
    auto& s = svc.value();
    auto r = s.commit(change(s.snapshot("main").value(), envelopeFromScore(scoreWith(0)).value(), ChangeKind::ManualEdit, "seed"), Actor::user());
    CHECK(r.ok());
    // A failed save stores neither the version nor its metadata.
    const auto before = s.snapshot("main")->token;
    std::size_t eventsBefore = 0;
    {
        auto rd = store.read();
        eventsBefore = rd.value()->events(10000)->size();
    }
    store.failNextCommitForTest();
    CHECK(!s.commit(change(s.snapshot("main").value(), envelopeFromScore(scoreWith(1)).value(), ChangeKind::ManualEdit, "lost"), Actor::user()).ok());
    CHECK(s.snapshot("main")->token == before);
    {
        auto rd = store.read();
        CHECK(rd.value()->events(10000)->size() == eventsBefore);
    }
    // A version whose commit record is duplicated with different content is reported, never guessed.
    auto ok = s.revisionMetadata(r->revision.str());
    CHECK(ok.ok() && ok->recorded);
    {
        auto tx = store.write();
        CHECK(tx.ok());
        EventRecord e{processIdGenerator().next<IdKind::Event>().value(), "revision.committed", r->revision.str(),
                      R"({"actor":"agent:intruder","kind":"agent_patch","meta":1})", utcNow()};
        CHECK(tx.value()->appendEvent(e).ok() && tx.value()->commit().ok());
    }
    CHECK(CODE(s.revisionMetadata(r->revision.str()), "ws.service.metadata"));
    // A payload written before MG-378 (no marker) reads as derived, attributable metadata.
    auto r2 = s.commit(change(s.snapshot("main").value(), envelopeFromScore(scoreWith(2)).value(), ChangeKind::ManualEdit, "later"), Actor::user());
    CHECK(r2.ok());
    {
        MemoryWorkspaceStore legacy;
        auto lsvc = WorkspaceService::create(legacy, "Legacy");
        auto& ls = lsvc.value();
        auto snap = ls.snapshot("main").value();
        // Reconstruct a pre-MG-378 version: insert the record and an old-shape event through a raw transaction.
        auto enc = encodeEnvelope(envelopeFromScore(scoreWith(7)).value()).value();
        auto tx = legacy.write();
        CHECK(tx.ok());
        auto& w = *tx.value();
        for (const auto& b : enc.all()) CHECK(w.writeBlobs().put(b.kind, b.bytes).ok());
        RevisionRecord rec;
        rec.id = processIdGenerator().next<IdKind::Revision>().value();
        rec.sequence = 2;
        rec.branch = snap.branch.id;
        rec.envelopeHash = enc.envelope.hash;
        rec.scoreHash = enc.score.hash;
        rec.constraintHash = enc.constraints.hash;
        rec.lockHash = enc.locks.hash;
        rec.author = "user";
        rec.reason = "old edit";
        rec.createdAt = utcNow();
        rec.parents = {snap.revision.id};
        CHECK(w.insertRevision(rec).ok() && w.setBranchHead(snap.branch.id, rec.id).ok());
        EventRecord e{processIdGenerator().next<IdKind::Event>().value(), "revision.committed", rec.id.str(),
                      R"({"actor":"user","branch":")" + snap.branch.id.str() + R"(","kind":"manual_edit","revision":")" + rec.id.str() +
                          R"(","sequence":2})",
                      utcNow()};
        CHECK(w.appendEvent(e).ok() && w.commit().ok());
        auto md = ls.revisionMetadata(rec.id.str());
        CHECK(md.ok() && !md->recorded && md->operation == "manual_edit" && md->authorType == ActorKind::User);
        CHECK(md->baseRevision == snap.revision.id && md->baseHash == snap.revision.envelopeHash && !md->provider);
        CHECK(md->resultHash == enc.envelope.hash && md->rationale == "old edit");
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_revision_metadata_core_check) {
    if (checkAllOperations()) return 1;
    if (checkProviderValidation()) return 1;
    if (checkDriftAndFailures()) return 1;
    std::printf("workspace_revision_metadata_check: OK\n");
    return 0;
}
