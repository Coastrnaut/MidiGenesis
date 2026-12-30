// Qt-free revision metadata check (MG-378): links only mg_core and runs in every preset including core-only.
// An all-operations fixture (create, manual edit, lock change, constraints, MGL compile, restore, undo, redo, agent
// proposal with provider details on a draft, approval with the provider as source, merge) is compared with a
// hand-written oracle table; every node of the revision graph is attributable; invalid provider details are refused
// before anything is stored; no stored event carries a transcript-like sentinel, key-like or e-mail-like text; a
// conflicting second commit record and a failed save are handled; payloads without the marker read as derived.
// MG-2887: an approval may name the draft it came from; an edited and an unchanged approval are attributed to the draft
// (version and content hash), the provider and the person, with "edited before approval" yes and no; refusals, damaged
// records and the unchanged older rows (no draft field in any other record) are checked.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/workspace/document_bridge.h"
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

// MG-2887 FR-004: the only fields a version's record may have. This list is the test's own: a new field for a prompt, a
// transcript or an answer has to be added here, where it is seen, and not only in the program.
bool onlyKnownFields(const std::string& payload) {
    const std::set<std::string> known = {"actor", "branch", "kind", "revision", "sequence", "meta", "author_type", "role", "base_revision",
                                         "base_hash", "result_hash", "merge_parents", "target", "provider", "history", "build", "draft_source",
                                         "decision", "plan_origin", "recall"};
    const auto only = [](const mg::Json& object, const std::set<std::string>& fields) {
        if (!object.isObject()) return false;
        for (const auto& [name, value] : object.asObject())
            if (!fields.count(name)) {
                std::fprintf(stderr, "unexpected field: %s\n", name.c_str());
                return false;
            }
        return true;
    };
    auto record = mg::Json::parse(payload);
    if (!record.ok() || !only(record.value(), known)) return false;
    const mg::Json& r = record.value();
    // "meta" is the number of the record's form and holds nothing else; the undo record has its three fields.
    if (r.contains("meta") && !(r["meta"].isNumber() && r["meta"].asInt() == 1)) {
        std::fprintf(stderr, "meta is not the number 1\n");
        return false;
    }
    if (r["history"].isObject() && !only(r["history"], {"undo", "redo", "push"})) return false;
    return (!r["provider"].isObject() || only(r["provider"], {"profile", "model"})) &&
           (!r.contains("draft_source") || only(r["draft_source"], {"revision", "hash"})) &&
           (!r.contains("decision") || r["decision"].isString()) &&  // the decision's id, not its words
           (!r.contains("plan_origin") || only(r["plan_origin"], {"model", "audit_id"})) &&
           (!r.contains("recall") || only(r["recall"], {"input", "source", "event_digest"}));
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
        CHECK(!md->draftSource && !md->editedBeforeApproval);  // MG-2887: no approval here names a draft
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
        CHECK(e.payload.find("draft_source") == std::string::npos);  // MG-2887: older-shape records unchanged
        if (e.kind == "revision.committed") CHECK(onlyKnownFields(e.payload));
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

// MG-2887: the person approves an AI draft, once unchanged and once after editing it, naming the draft each time.
std::size_t eventCount(MemoryWorkspaceStore& store) {
    auto rd = store.read();
    return rd.ok() ? rd.value()->events(10000)->size() : 0;
}

int checkDraftApproval() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Draft");
    CHECK(svc.ok());
    auto& s = svc.value();
    CHECK(s.createBranch("ideas", BranchKind::Draft, "main", Actor::user()).ok());
    const ProviderRef qwen{"prof_local_qwen", "qwen/qwen3.8-27b"};
    const std::string prompt = std::string("Write a calmer bridge. ") + kSentinel;  // stays in the (unsent) request only
    (void)prompt;
    auto propose = [&](int offset) {
        auto env = envelopeFromScore(scoreWith(offset)).value();
        env.constraints = s.snapshot("ideas")->envelope.constraints;
        auto req = change(s.snapshot("ideas").value(), env, ChangeKind::AgentPatch, "calmer bridge");
        req.provider = qwen;
        return s.commit(req, Actor::agent("harmony"));
    };
    auto approve = [&](RevisionEnvelope env, std::optional<RevisionId> draft) {
        auto req = change(s.snapshot("main").value(), std::move(env), ChangeKind::Approval, "approve the bridge");
        req.provider = qwen;
        req.draftSource = draft;
        return s.commit(req, Actor::user());
    };
    // Unchanged approval naming the draft: edited = no.
    auto d1 = propose(2);
    CHECK(d1.ok());
    const std::string d1Hash = s.snapshotAt(d1->revision.str())->revision.envelopeHash;
    auto a1 = approve(s.snapshot("ideas")->envelope, d1->revision);
    CHECK(a1.ok());
    auto m1 = s.revisionMetadata(a1->revision.str());
    CHECK(m1.ok() && m1->recorded && m1->operation == "approval" && m1->authorType == ActorKind::User);
    CHECK(m1->provider && *m1->provider == qwen);
    CHECK(m1->draftSource && m1->draftSource->revision == d1->revision && m1->draftSource->hash == d1Hash);
    CHECK(!m1->editedBeforeApproval && m1->resultHash == d1Hash);
    // Edited approval: the person moves a note of the second draft before approving it; edited = yes.
    auto d2 = propose(4);
    CHECK(d2.ok());
    const std::string d2Hash = s.snapshotAt(d2->revision.str())->revision.envelopeHash;
    auto edited = s.snapshot("ideas")->envelope;
    edited.score.tracks[0].notes[1].pitch += 3;
    auto a2 = approve(edited, d2->revision);
    CHECK(a2.ok());
    auto m2 = s.revisionMetadata(a2->revision.str());
    CHECK(m2.ok() && m2->operation == "approval" && m2->authorType == ActorKind::User && m2->role.empty());
    CHECK(m2->author == s.snapshotAt(a2->revision.str())->revision.author);
    CHECK(m2->provider && *m2->provider == qwen);
    CHECK(m2->draftSource && m2->draftSource->revision == d2->revision && m2->draftSource->hash == d2Hash);
    CHECK(m2->editedBeforeApproval && m2->resultHash != d2Hash);
    CHECK(m2->baseRevision == a1->revision);  // the graph is unchanged: the draft is not a parent
    // An approval naming no draft carries none.
    auto plain = s.snapshot("main")->envelope;
    plain.score.tracks[0].notes[0].pitch += 2;
    auto a3 = approve(plain, std::nullopt);
    CHECK(a3.ok());
    auto m3 = s.revisionMetadata(a3->revision.str());
    CHECK(m3.ok() && !m3->draftSource && !m3->editedBeforeApproval);
    // The drafts themselves name no draft source.
    CHECK(!s.revisionMetadata(d2->revision.str())->draftSource);

    // Refusals: another kind, an agent patch, a missing version; on stage and commit; nothing stored.
    const std::size_t before = eventCount(store);
    {
        auto env = s.snapshot("main")->envelope;
        env.score.tracks[0].notes[0].pitch += 1;
        auto req = change(s.snapshot("main").value(), env, ChangeKind::ManualEdit, "edit");
        req.draftSource = d2->revision;
        CHECK(CODE(s.stage(req, Actor::user()), "ws.service.draft_source"));
        CHECK(CODE(s.commit(req, Actor::user()), "ws.service.draft_source"));
    }
    {
        auto env = envelopeFromScore(scoreWith(6)).value();
        env.constraints = s.snapshot("ideas")->envelope.constraints;
        auto req = change(s.snapshot("ideas").value(), env, ChangeKind::AgentPatch, "again");
        req.provider = qwen;
        req.draftSource = d2->revision;
        CHECK(CODE(s.commit(req, Actor::agent("harmony")), "ws.service.draft_source"));
    }
    {
        auto env = s.snapshot("main")->envelope;
        env.score.tracks[0].notes[2].pitch += 1;
        const auto missing = processIdGenerator().next<IdKind::Revision>().value();
        auto req = change(s.snapshot("main").value(), env, ChangeKind::Approval, "approve");
        req.draftSource = missing;
        CHECK(CODE(s.stage(req, Actor::user()), "ws.service.draft_source"));
        CHECK(CODE(s.commit(req, Actor::user()), "ws.service.draft_source"));
    }
    CHECK(eventCount(store) == before);

    // Privacy: no stored record carries the prompt; only the two named approvals carry the draft field.
    {
        auto rd = store.read();
        CHECK(rd.ok());
        int withDraft = 0;
        for (const auto& e : rd.value()->events(10000).value()) {
            CHECK(e.payload.find(kSentinel) == std::string::npos);
            if (e.kind == "revision.committed") CHECK(onlyKnownFields(e.payload));
            if (e.payload.find("draft_source") != std::string::npos) {
                ++withDraft;
                CHECK(e.subject == a1->revision.str() || e.subject == a2->revision.str());
            }
        }
        CHECK(withDraft == 2);
    }
    // MG-4319: the same music with a lock added isn't edited, although the content differs.
    // An approval can't set a lock itself: the person locks the first note, and the approval then brings the draft's second note.
    auto locked = s.snapshotAt(d2->revision.str())->envelope;
    locked.score.tracks[0].notes[1].pitch += 1;
    CHECK(s.commit(change(s.snapshot("main").value(), locked, ChangeKind::ManualEdit, "another second note"), Actor::user()).ok());
    locked.score.tracks[0].notes[0].locked = true;
    auto lockNote = envelopeWithScore(s.snapshot("main")->envelope, locked.score, "lock the first note");
    CHECK(lockNote.ok() && s.commit(change(s.snapshot("main").value(), lockNote.value(), ChangeKind::LockChange, "lock"), Actor::user()).ok());
    locked.score.tracks[0].notes[1].pitch -= 1;
    auto lockedEnv = envelopeWithScore(s.snapshot("main")->envelope, locked.score, "approved with a lock");
    CHECK(lockedEnv.ok());
    auto a4 = approve(lockedEnv.value(), d2->revision);
    CHECK(a4.ok());
    auto m4 = s.revisionMetadata(a4->revision.str());
    CHECK(m4.ok() && m4->draftSource && m4->resultHash != d2Hash);
    CHECK(m4->editedKnown && !m4->editedBeforeApproval);
    return 0;
}

// MG-2887 FR-004: the three fields that only some versions carry (a decision, the origin of a plan, the compiled plan) hold
// ids, a hash and labels. The words of the decision and the plan's text stay out of the version's record.
int checkRareFields() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Rare");
    CHECK(svc.ok());
    auto& s = svc.value();
    auto compile = change(s.snapshot("main").value(), envelopeFromScore(scoreWith(1)).value(), ChangeKind::MglCompile, "compile the plan");
    compile.planOrigin = PlanOrigin{"claude-opus-4", 3};
    compile.recall = CompileRecall{std::string("MGL 1\n# ") + kSentinel + "\n", "plan.mgl"};
    auto compiled = s.commit(compile, Actor::user());
    CHECK(compiled.ok());
    auto approve = change(s.snapshot("main").value(), envelopeFromScore(scoreWith(2)).value(), ChangeKind::Approval, "approve");
    approve.decision = DecisionInput{DecisionKind::Approve, std::nullopt, std::string("because ") + kSentinel};
    auto approved = s.commit(approve, Actor::user());
    CHECK(approved.ok() && approved->decision);
    auto md = s.revisionMetadata(compiled->revision.str());
    CHECK(md.ok() && md->planOrigin && md->planOrigin->auditId == 3 && md->recall && md->recall->input == compile.recall->input);
    CHECK(s.revisionMetadata(approved->revision.str()).ok());
    auto rd = store.read();
    CHECK(rd.ok());
    int seen = 0;
    for (const auto& e : rd.value()->events(10000).value()) {
        if (e.kind != "revision.committed") continue;
        CHECK(onlyKnownFields(e.payload));
        CHECK(e.payload.find(kSentinel) == std::string::npos);
        for (const char* field : {"\"decision\":", "\"plan_origin\":", "\"recall\":"}) seen += e.payload.find(field) != std::string::npos ? 1 : 0;
    }
    CHECK(seen == 3);
    // A text in one of these fields, or a field beside them, is seen.
    const std::string mark = R"({"actor":"user","kind":"mgl_compile",)";
    CHECK(onlyKnownFields(mark + R"("plan_origin":{"audit_id":3,"model":"m"}})"));
    CHECK(!onlyKnownFields(mark + R"("plan_origin":{"audit_id":3,"model":"m","prompt":"x"}})"));
    CHECK(!onlyKnownFields(mark + R"("recall":{"input":"h","source":"s","event_digest":"d","text":"x"}})"));
    CHECK(!onlyKnownFields(mark + R"("decision":{"rationale":"x"}})"));
    return 0;
}

// MG-2887: damaged draft fields in a stored record are reported as damaged, never half-read.
int checkDamagedDraftSource() {
    auto runCase = [](const std::string& kind, const std::string& draftJson, bool damaged) -> int {
        MemoryWorkspaceStore store;
        auto svc = WorkspaceService::create(store, "Damaged");
        CHECK(svc.ok());
        auto& s = svc.value();
        auto snap = s.snapshot("main").value();
        auto enc = encodeEnvelope(envelopeFromScore(scoreWith(7)).value()).value();
        auto tx = store.write();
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
        rec.reason = "approve";
        rec.createdAt = utcNow();
        rec.parents = {snap.revision.id};
        CHECK(w.insertRevision(rec).ok() && w.setBranchHead(snap.branch.id, rec.id).ok());
        std::string draft = draftJson;
        for (std::string::size_type at; (at = draft.find("@ROOT")) != std::string::npos;) draft.replace(at, 5, snap.revision.id.str());
        for (std::string::size_type at; (at = draft.find("@HASH")) != std::string::npos;) draft.replace(at, 5, snap.revision.envelopeHash);
        const std::string payload = R"({"actor":"user","branch":")" + snap.branch.id.str() + R"(","kind":")" + kind +
                                    R"(","revision":")" + rec.id.str() + R"(","sequence":2,"meta":1,"author_type":"user","role":"",)" +
                                    R"("base_revision":")" + snap.revision.id.str() + R"(","base_hash":")" + snap.revision.envelopeHash +
                                    R"(","result_hash":")" + enc.envelope.hash + R"(","merge_parents":[],"target":null,"provider":null,)" +
                                    R"("draft_source":)" + draft + "}";
        EventRecord e{processIdGenerator().next<IdKind::Event>().value(), "revision.committed", rec.id.str(), payload, utcNow()};
        CHECK(w.appendEvent(e).ok() && w.commit().ok());
        auto md = s.revisionMetadata(rec.id.str());
        if (damaged) {
            CHECK(CODE(md, "ws.service.metadata"));
        } else {
            CHECK(md.ok() && md->draftSource && md->draftSource->revision == snap.revision.id && md->editedBeforeApproval);
        }
        return 0;
    };
    if (runCase("approval", R"({"hash":"@HASH","revision":"@ROOT"})", false)) return 1;       // well formed
    if (runCase("approval", R"("@ROOT")", true)) return 1;                                     // not an object
    if (runCase("approval", R"({"hash":"@HASH"})", true)) return 1;                            // missing revision
    if (runCase("approval", R"({"hash":"@HASH","revision":"not-an-id"})", true)) return 1;     // malformed id
    if (runCase("approval", R"({"hash":"deadbeef","revision":"@ROOT"})", true)) return 1;      // hash differs from the draft
    if (runCase("approval", R"({"hash":"@HASH","revision":"@ROOT","x":1})", true)) return 1;   // extra field
    if (runCase("manual_edit", R"({"hash":"@HASH","revision":"@ROOT"})", true)) return 1;     // not an approval
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_revision_metadata_core_check) {
    if (checkAllOperations()) return 1;
    if (checkProviderValidation()) return 1;
    if (checkDriftAndFailures()) return 1;
    if (checkDraftApproval()) return 1;
    if (checkRareFields()) return 1;
    if (checkDamagedDraftSource()) return 1;
    std::printf("workspace_revision_metadata_check: OK\n");
    return 0;
}
