// Qt-free workspace service check (MG-322): links only mg_core and runs in every preset including core-only.
// Create/open, verified snapshots, compare-and-commit with stale refusal, lock checks, caller permissions, staging,
// no-op refusal, branches, history, restore, merge parents, checkpoints with drafts, read-only storage, atomic
// rollback on a failed commit, corrupt stored content, concurrent conflicting commits, and the shared JSON command
// contract executed through the cli, gui and mcp host bindings.
#include "mg_test_main.h"
#include <atomic>
#include <exception>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/schema.h"
#include "midigenesis/workspace/service.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
// Evaluates `r` exactly once.
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition scoreWith(int pitchOffset, bool lockSecond = false) {
    mg::Composition c;
    c.title = "Service";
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
        n.locked = lockSecond && i == 1;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

ChangeRequest change(const Snapshot& base, mg::Composition score, ChangeKind kind = ChangeKind::ManualEdit,
                     const std::string& reason = "edit") {
    ChangeRequest r;
    r.branch = base.branch.name;
    r.baseToken = base.token.str();
    r.proposed = envelopeFromScore(std::move(score)).value();
    r.kind = kind;
    r.reason = reason;
    return r;
}

int checkCreateOpenSnapshot() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "My song");
    CHECK(svc.ok());
    CHECK(svc->info().title == "My song" && !svc->info().id.isNull());
    auto snap = svc->snapshot("main");
    CHECK(snap.ok() && snap->revision.sequence == 1 && snap->branch.kind == BranchKind::Main);
    CHECK(snap->token.sequence == 1 && snap->token.contentHash == snap->revision.envelopeHash);
    CHECK(snap->envelope.score.tracks.empty() && snap->revision.parents.empty());
    CHECK(svc->snapshot(snap->branch.id.str()).ok());  // by id too
    CHECK(CODE(svc->snapshot("nope"), "ws.service.branch"));
    CHECK(CODE(WorkspaceService::create(store, "again"), "ws.service.exists"));
    auto reopened = WorkspaceService::open(store);
    CHECK(reopened.ok() && reopened->info().id == svc->info().id);
    MemoryWorkspaceStore empty;
    CHECK(CODE(WorkspaceService::open(empty), "ws.service.no_workspace"));
    CHECK(CODE(WorkspaceService::create(empty, ""), "ws.identity.title"));
    // A workspace written by a newer schema is refused on open.
    MemoryWorkspaceStore newer;
    {
        auto tx = newer.write();
        CHECK(tx.ok());
        WorkspaceRecord w{processIdGenerator().next<IdKind::Workspace>().value(), "future", utcNow(), mg::ws::kSchemaVersion + 1, "9.9.9"};
        CHECK(tx.value()->insertWorkspace(w).ok() && tx.value()->commit().ok());
    }
    CHECK(CODE(WorkspaceService::open(newer), "ws.schema.newer"));
    return 0;
}

int checkCommitStaleAndHistory() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "s").value();
    auto base = svc.snapshot("main").value();
    auto c1 = svc.commit(change(base, scoreWith(0)), Actor::user());
    CHECK(c1.ok() && c1->sequence == 2);
    // Second change prepared against the same base: refused as stale, nothing stored.
    auto c2 = svc.commit(change(base, scoreWith(5)), Actor::user());
    CHECK(CODE(c2, "ws.service.stale"));
    CHECK(c2.error().message.find(c1->token.str()) != std::string::npos);
    auto head = svc.snapshot("main").value();
    CHECK(head.revision.id == c1->revision && head.revision.parents.size() == 1 && head.revision.parents[0] == base.revision.id);
    CHECK(mg::toJson(head.envelope.score).dump() == mg::toJson(scoreWith(0)).dump());
    CHECK(head.revision.author == "user" && head.revision.reason == "edit");
    // Research mismatch item 8 (C19-R1): every revision records the engine version that produced it, the root too.
    CHECK(head.revision.engineVersion && *head.revision.engineVersion == mg::ws::kEngineVersion);
    CHECK(base.revision.engineVersion && *base.revision.engineVersion == mg::ws::kEngineVersion);
    CHECK(mg::ws::kEngineVersion.size() <= mg::ws::kMaxEngineVersionBytes);
    {  // A revision stored without one (written before schema 9) reads back as unknown, and an oversized one is refused.
        MemoryWorkspaceStore old;
        auto o = WorkspaceService::create(old, "old").value();
        auto snap = o.snapshot("main").value();
        auto tx = old.write();
        CHECK(tx.ok());
        RevisionRecord legacy = snap.revision;
        legacy.id = processIdGenerator().next<IdKind::Revision>().value();
        legacy.sequence = 2;
        legacy.parents = {snap.revision.id};
        legacy.engineVersion.reset();
        RevisionRecord oversized = legacy;
        oversized.id = processIdGenerator().next<IdKind::Revision>().value();
        oversized.sequence = 3;
        oversized.engineVersion = std::string(mg::ws::kMaxEngineVersionBytes + 1, 'e');
        CHECK(!tx.value()->insertRevision(oversized).ok());
        CHECK(tx.value()->insertRevision(legacy).ok() && tx.value()->commit().ok());
        auto rd = old.read();
        auto got = rd.value()->revision(legacy.id);
        CHECK(got.ok() && got.value() && !got.value()->engineVersion.has_value());
    }
    // Malformed token.
    auto bad = change(head, scoreWith(1));
    bad.baseToken = "garbage";
    CHECK(CODE(svc.commit(bad, Actor::user()), "ws.service.stale") || CODE(svc.commit(bad, Actor::user()), "ws.envelope.token"));
    // No-op refused; equal content committed again via restore is allowed (sequence prevents ABA).
    CHECK(CODE(svc.commit(change(head, scoreWith(0)), Actor::user()), "ws.service.noop"));
    auto c3 = svc.commit(change(head, scoreWith(1)), Actor::user()).value();
    auto h3 = svc.snapshot("main").value();
    auto r = svc.restore("main", h3.token.str(), c1->revision.str(), ChangeKind::Undo, "undo", Actor::user());
    CHECK(r.ok() && r->sequence == 4);
    CHECK(r->token.contentHash == c1->token.contentHash && !(r->token == c1->token));  // same content, new token
    auto hist = svc.history("main", 10).value();
    CHECK(hist.size() == 4 && hist[0].record.sequence == 4 && hist[3].record.sequence == 1);
    for (std::size_t i = 0; i + 1 < hist.size(); ++i) CHECK(hist[i].record.parents[0] == hist[i + 1].record.id);
    CHECK(svc.history("main", 2).value().size() == 2);
    CHECK(CODE(svc.history("main", 0), "ws.service.limit") && CODE(svc.history("main", 1001), "ws.service.limit"));
    CHECK(CODE(svc.restore("main", r->token.str(), "rev_bad", ChangeKind::Restore, "x", Actor::user()), "ws.id.prefix") ||
          CODE(svc.restore("main", r->token.str(), "rev_bad", ChangeKind::Restore, "x", Actor::user()), "ws.id.length"));
    CHECK(CODE(svc.restore("main", r->token.str(), c3.revision.str(), ChangeKind::ManualEdit, "x", Actor::user()), "ws.service.kind"));
    // Text bounds.
    auto big = change(svc.snapshot("main").value(), scoreWith(9));
    big.reason = std::string(2001, 'r');
    CHECK(CODE(svc.commit(big, Actor::user()), "ws.service.text"));
    big.reason = "ok";
    big.scope = std::string(2001, 's');
    CHECK(CODE(svc.commit(big, Actor::user()), "ws.service.text"));
    // Events record the kind and carry no personal data.
    auto rd = store.read();
    auto ev = rd.value()->events(20).value();
    CHECK(!ev.empty() && ev[0].kind == "revision.committed" && ev[0].payload.find("\"kind\":\"undo\"") != std::string::npos);
    // FR-018: payloads carry only ids, kinds, sequences, hashes and caller labels (MG-378 added the attribution keys and MG-379 the undo/redo history:
    // author type, role, base revision and hash, result hash, merge parents, restored target and provider labels; MG-2609 the
    // build that saved the version, research decision 1: an optional object `build` in the revision.committed record).
    auto payload = mg::Json::parse(ev[0].payload);
    CHECK(payload.ok() && payload->isObject());
    std::vector<std::string> keys;
    for (const auto& [k, v] : payload->asObject()) keys.push_back(k);
    CHECK((keys == std::vector<std::string>{"actor", "author_type", "base_hash", "base_revision", "branch", "build", "history", "kind", "merge_parents",
                                            "meta", "provider", "result_hash", "revision", "role", "sequence", "target"}));
    CHECK(payload.value()["provider"].isNull() && payload.value()["target"].isString());
    CHECK(payload.value()["actor"].asString() == "user");
    return 0;
}

int checkLocksAndPermissions() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "locks").value();
    auto base = svc.snapshot("main").value();
    // Locking needs kind lock_change by a person.
    CHECK(CODE(svc.commit(change(base, scoreWith(0, true)), Actor::user()), "ws.service.locked"));
    CHECK(svc.commit(change(base, scoreWith(0, true), ChangeKind::LockChange, "lock note 2"), Actor::user()).ok());
    auto locked = svc.snapshot("main").value();
    CHECK(locked.envelope.locks.notes.size() == 1);
    // Ordinary edit of the locked note refused; edit of an unlocked note allowed.
    auto touch = scoreWith(0, true);
    touch.tracks[0].notes[1].pitch += 3;
    CHECK(CODE(svc.commit(change(locked, touch), Actor::user()), "ws.service.locked"));
    auto ok = scoreWith(0, true);
    ok.tracks[0].notes[0].velocity = 70;
    CHECK(svc.commit(change(locked, ok), Actor::user()).ok());
    auto head = svc.snapshot("main").value();
    // Agents: never main, never locks, never approve; only agent_patch on a draft branch.
    const Actor agent = Actor::agent("arranger");
    auto agentEdit = ok;
    agentEdit.tracks[0].notes[2].pitch += 1;
    CHECK(CODE(svc.commit(change(head, agentEdit, ChangeKind::AgentPatch), agent), "ws.service.not_permitted"));
    CHECK(CODE(svc.createBranch("main2", BranchKind::Main, "main", Actor::user()), "ws.service.kind"));
    auto draft = svc.createBranch("draft-1", BranchKind::Draft, "main", agent);
    CHECK(draft.ok() && draft->head && *draft->head == head.revision.id && draft->forkedFrom && *draft->forkedFrom == head.revision.id);
    auto dsnap = svc.snapshot("draft-1").value();
    CHECK(CODE(svc.commit(change(dsnap, agentEdit, ChangeKind::ManualEdit), agent), "ws.service.not_permitted"));
    auto ac = svc.commit(change(dsnap, agentEdit, ChangeKind::AgentPatch), agent);
    CHECK(ac.ok());
    CHECK(svc.snapshot("main").value().revision.id == head.revision.id);  // main unaffected
    auto unlock = agentEdit;
    unlock.tracks[0].notes[1].locked = false;
    CHECK(CODE(svc.commit(change(svc.snapshot("draft-1").value(), unlock, ChangeKind::AgentPatch), agent), "ws.service.not_permitted"));
    CHECK(CODE(svc.commit(change(svc.snapshot("draft-1").value(), unlock, ChangeKind::Approval), agent), "ws.service.not_permitted"));
    CHECK(CODE(svc.commit(change(head, agentEdit, ChangeKind::AgentPatch), Actor::user()), "ws.service.not_permitted"));
    CHECK(CODE(svc.commit(change(head, agentEdit, ChangeKind::Approval), Actor::system()), "ws.service.not_permitted"));
    CHECK(CODE(svc.checkpoint("draft-1", CheckpointReason::Timer, std::nullopt, agent), "ws.service.not_permitted"));
    // The person approves the agent's result into main.
    auto approve = change(head, agentEdit, ChangeKind::Approval, "approved arranger draft");
    CHECK(svc.commit(approve, Actor::user()).ok());
    // A person may unlock (lock_change); the unlocked note may then be edited.
    auto main2 = svc.snapshot("main").value();
    CHECK(svc.commit(change(main2, unlock, ChangeKind::LockChange, "unlock"), Actor::user()).ok());
    CHECK(svc.snapshot("main").value().envelope.locks.notes.empty());
    // Duplicate and invalid branch names.
    CHECK(CODE(svc.createBranch("draft-1", BranchKind::Draft, "main", Actor::user()), "ws.service.name"));
    CHECK(CODE(svc.createBranch("", BranchKind::Draft, "main", Actor::user()), "ws.service.name"));
    CHECK(CODE(svc.createBranch(std::string(129, 'b'), BranchKind::Draft, "main", Actor::user()), "ws.service.name"));
    CHECK(CODE(svc.createBranch("x\ny", BranchKind::Draft, "main", Actor::user()), "ws.service.name"));
    CHECK(CODE(svc.createBranch("alt", BranchKind::Alternative, "nowhere", Actor::user()), "ws.service.branch"));
    auto alt = svc.createBranch("alt", BranchKind::Alternative, base.revision.id.str(), Actor::user());
    CHECK(alt.ok() && *alt->head == base.revision.id);
    CHECK(svc.branches().value().size() == 3);
    // Agent role label bounds.
    CHECK(CODE(svc.createBranch("d2", BranchKind::Draft, "main", Actor::agent("")), "ws.service.text"));
    return 0;
}

int checkStageMergeCheckpoint() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "stage").value();
    auto base = svc.snapshot("main").value();
    auto st = svc.stage(change(base, scoreWith(0)), Actor::user());
    CHECK(st.ok() && !st->noop && st->baseRevision == base.revision.id && st->projectedHash == envelopeHash(envelopeFromScore(scoreWith(0)).value()));
    CHECK(svc.history("main", 10).value().size() == 1);  // nothing stored
    auto same = svc.stage(change(base, mg::Composition{}), Actor::user());
    CHECK(same.ok() && same->noop);
    CHECK(svc.commit(change(base, scoreWith(0)), Actor::user()).ok());
    CHECK(CODE(svc.stage(change(base, scoreWith(1)), Actor::user()), "ws.service.stale"));  // same error as commit
    // Merge: extra parents must exist, be distinct and only with kind merge.
    auto head = svc.snapshot("main").value();
    auto br = svc.createBranch("idea", BranchKind::Alternative, base.revision.id.str(), Actor::user()).value();
    auto ideaHead = svc.snapshot("idea").value();
    auto ic = svc.commit(change(ideaHead, scoreWith(7)), Actor::user()).value();
    auto merge = change(head, scoreWith(7), ChangeKind::Merge, "take idea");
    merge.mergeParents = {ic.revision};
    auto plain = merge;
    plain.kind = ChangeKind::ManualEdit;
    CHECK(CODE(svc.commit(plain, Actor::user()), "ws.service.merge"));
    auto dup = merge;
    dup.mergeParents = {ic.revision, ic.revision};
    CHECK(CODE(svc.commit(dup, Actor::user()), "ws.service.merge"));
    auto missing = merge;
    missing.mergeParents = {processIdGenerator().next<IdKind::Revision>().value()};
    CHECK(CODE(svc.commit(missing, Actor::user()), "ws.service.merge"));
    auto mc = svc.commit(merge, Actor::user());
    CHECK(mc.ok());
    auto mhead = svc.snapshot("main").value();
    CHECK(mhead.revision.parents.size() == 2 && mhead.revision.parents[1] == ic.revision);
    // Checkpoints keep the unsaved draft separate from the accepted plan.
    CHECK(!svc.latestCheckpoint("main").value().has_value());
    auto cp = svc.checkpoint("main", CheckpointReason::Timer, std::string("MGL 1\n// unsaved"), Actor::user());
    CHECK(cp.ok() && cp->revision == mhead.revision.id && cp->draftHash.has_value());
    auto cp2 = svc.checkpoint("main", CheckpointReason::Close, std::nullopt, Actor::system());
    CHECK(cp2.ok() && !cp2->draftHash);
    auto latest = svc.latestCheckpoint("main").value();
    CHECK(latest && latest->record.id == cp2->id && latest->record.reason == CheckpointReason::Close && !latest->draft);
    CHECK(svc.snapshot("main").value().envelope.planState == PlanState::None);  // draft never became the plan
    (void)br;
    return 0;
}

int checkReadOnlyRollbackCorruption() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "ro").value();
    auto base = svc.snapshot("main").value();
    // Failed commit: nothing visible.
    store.failNextCommitForTest();
    CHECK(CODE(svc.commit(change(base, scoreWith(0)), Actor::user()), "ws.store.io"));
    CHECK(svc.history("main", 10).value().size() == 1);
    auto c = svc.commit(change(base, scoreWith(0)), Actor::user());
    CHECK(c.ok() && c->sequence == 2);  // the failed attempt consumed nothing
    // Read-only: every mutation refused, reads keep working.
    store.setReadOnly(true);
    auto head = svc.snapshot("main").value();
    CHECK(CODE(svc.commit(change(head, scoreWith(3)), Actor::user()), "ws.service.read_only"));
    CHECK(CODE(svc.createBranch("b", BranchKind::Draft, "main", Actor::user()), "ws.service.read_only"));
    CHECK(CODE(svc.checkpoint("main", CheckpointReason::Manual, std::nullopt, Actor::user()), "ws.service.read_only"));
    CHECK(CODE(svc.restore("main", head.token.str(), base.revision.id.str(), ChangeKind::Restore, "r", Actor::user()), "ws.service.read_only"));
    CHECK(svc.history("main", 5).ok() && svc.snapshot("main").ok());
    store.setReadOnly(false);
    // Corrupt stored score: the snapshot reports corruption instead of altered music.
    CHECK(store.corruptBlobForTest(head.revision.scoreHash, "{\"tampered\":true}"));
    auto bad = svc.snapshot("main");
    CHECK(CODE(bad, "ws.blob.corrupt") || CODE(bad, "ws.envelope.corrupt"));
    return 0;
}

int checkConcurrentConflicts() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "race").value();
    auto base = svc.snapshot("main").value();
    std::atomic<int> wins{0}, stale{0}, other{0};
    std::vector<std::thread> threads;
    for (int i = 0; i < 8; ++i)
        threads.emplace_back([&, i] {
            auto r = svc.commit(change(base, scoreWith(i + 1)), Actor::user());
            if (r.ok()) ++wins;
            else if (r.error().code == "ws.service.stale") ++stale;
            else ++other;
        });
    for (auto& t : threads) t.join();
    CHECK(wins == 1 && stale == 7 && other == 0);
    CHECK(svc.history("main", 10).value().size() == 2);
    return 0;
}

int checkCommandContract() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "cmd").value();
    CHECK(commandNames().size() == 10);
    // The same command through the three hosts.
    for (Host h : {Host::Cli, Host::Gui, Host::Mcp}) {
        auto r = executeCommand(svc, makeCommand("snapshot.read", mg::Json(mg::JsonObject{{"branch", "main"}})), hostActor(h));
        CHECK(r["ok"].asBool() && r["schema"].asString() == kCommandSchema && r["result"]["sequence"].asInt() == 1);
    }
    auto info = executeCommand(svc, makeCommand("workspace.info"), hostActor(Host::Cli));
    CHECK(info["ok"].asBool() && info["result"]["title"].asString() == "cmd" && !info["result"]["readOnly"].asBool());
    auto snap = executeCommand(svc, makeCommand("snapshot.read", mg::Json(mg::JsonObject{{"branch", "main"}})), hostActor(Host::Gui));
    const std::string base = snap["result"]["token"].asString();
    mg::JsonObject p{{"branch", "main"}, {"base", base}, {"kind", "manual_edit"}, {"reason", "from gui"},
                     {"score", mg::toJson(scoreWith(0))}};
    auto staged = executeCommand(svc, makeCommand("change.stage", mg::Json(p)), hostActor(Host::Gui));
    CHECK(staged["ok"].asBool() && !staged["result"]["noop"].asBool());
    // MCP (agent) cannot commit to main even when the payload claims to be the person.
    mg::JsonObject spoof = p;
    spoof["actor"] = "user";
    spoof["caller"] = "user";
    mg::Json spoofReq = makeCommand("change.commit", mg::Json(spoof));
    spoofReq["caller"] = "user";
    auto refused = executeCommand(svc, spoofReq, hostActor(Host::Mcp));
    CHECK(!refused["ok"].asBool() && refused["error"]["code"].asString() == "ws.service.not_permitted");
    auto committed = executeCommand(svc, makeCommand("change.commit", mg::Json(p)), hostActor(Host::Gui));
    CHECK(committed["ok"].asBool() && committed["result"]["sequence"].asInt() == 2);
    // The CLI then sees the GUI's version and a stale CLI commit is refused.
    auto stale = executeCommand(svc, makeCommand("change.commit", mg::Json(p)), hostActor(Host::Cli));
    CHECK(!stale["ok"].asBool() && stale["error"]["code"].asString() == "ws.service.stale");
    // Branch, history, restore, checkpoints.
    auto bc = executeCommand(svc, makeCommand("branch.create", mg::Json(mg::JsonObject{{"name", "agent-draft"}, {"kind", "draft"}, {"from", "main"}})),
                             hostActor(Host::Mcp));
    CHECK(bc["ok"].asBool() && bc["result"]["kind"].asString() == "draft");
    auto bl = executeCommand(svc, makeCommand("branch.list"), hostActor(Host::Cli));
    CHECK(bl["ok"].asBool() && bl["result"]["branches"].size() == 2);
    auto dsnap = executeCommand(svc, makeCommand("snapshot.read", mg::Json(mg::JsonObject{{"branch", "agent-draft"}})), hostActor(Host::Mcp));
    mg::JsonObject ap{{"branch", "agent-draft"}, {"base", dsnap["result"]["token"].asString()}, {"kind", "agent_patch"},
                      {"reason", "arranger idea"}, {"score", mg::toJson(scoreWith(4))}};
    auto agentCommit = executeCommand(svc, makeCommand("change.commit", mg::Json(ap)), hostActor(Host::Mcp));
    CHECK(agentCommit["ok"].asBool());
    auto hist = executeCommand(svc, makeCommand("history.list", mg::Json(mg::JsonObject{{"branch", "main"}, {"limit", 5}})), hostActor(Host::Cli));
    CHECK(hist["ok"].asBool() && hist["result"]["revisions"].size() == 2);
    const std::string first = hist["result"]["revisions"].asArray()[1]["id"].asString();
    const std::string headTok = hist["result"]["revisions"].asArray()[0]["token"].asString();
    auto rs = executeCommand(svc, makeCommand("revision.restore", mg::Json(mg::JsonObject{{"branch", "main"}, {"base", headTok}, {"target", first},
                                                                                       {"kind", "undo"}, {"reason", "undo"}})),
                             hostActor(Host::Cli));
    CHECK(rs["ok"].asBool() && rs["result"]["sequence"].asInt() == 4);
    auto cc = executeCommand(svc, makeCommand("checkpoint.create", mg::Json(mg::JsonObject{{"branch", "main"}, {"reason", "timer"}, {"draft", "MGL 1\n"}})),
                             hostActor(Host::Gui));
    CHECK(cc["ok"].asBool());
    auto cl = executeCommand(svc, makeCommand("checkpoint.latest", mg::Json(mg::JsonObject{{"branch", "main"}})), hostActor(Host::Gui));
    CHECK(cl["ok"].asBool() && cl["result"]["draft"].asString() == "MGL 1\n");
    // MG-5023: a draft with an access key is refused, the last one stays.
    for (const std::string& draft : {std::string("MGL 1\n# sk-ant-fake0123456789\n"), std::string(R"({"schema":"mg.studio.drafts/1","drafts":{"mgl.source":"sk-ant-fake0123456789"}})")}) {
        auto keyed = executeCommand(svc, makeCommand("checkpoint.create", mg::Json(mg::JsonObject{{"branch", "main"}, {"reason", "timer"}, {"draft", draft}})),
                                    hostActor(Host::Cli));
        CHECK(!keyed["ok"].asBool() && keyed["error"]["code"].asString() == "ws.draft.key_text" && keyed.dump().find("fake0123456789") == std::string::npos);
    }
    CHECK(svc.latestCheckpoint("main").value()->draft == std::string("MGL 1\n"));
    // Malformed requests.
    auto noSchema = executeCommand(svc, mg::Json(mg::JsonObject{{"command", "workspace.info"}}), hostActor(Host::Cli));
    CHECK(noSchema["error"]["code"].asString() == "ws.command.schema");
    auto unknown = executeCommand(svc, makeCommand("db.exec"), hostActor(Host::Cli));
    CHECK(unknown["error"]["code"].asString() == "ws.command.unknown");
    auto missing = executeCommand(svc, makeCommand("snapshot.read"), hostActor(Host::Cli));
    CHECK(missing["error"]["code"].asString() == "ws.command.param");
    auto badKind = executeCommand(svc, makeCommand("change.stage", mg::Json(mg::JsonObject{{"branch", "main"}, {"base", base}, {"kind", "teleport"}, {"reason", "x"}})),
                                  hostActor(Host::Cli));
    CHECK(badKind["error"]["code"].asString() == "ws.command.param");
    auto notObject = executeCommand(svc, mg::Json("text"), hostActor(Host::Cli));
    CHECK(notObject["error"]["code"].asString() == "ws.command.schema");
    return 0;
}

// RP-179 C07-R3: a non-interactive command line clears a lock only with --allow-lock-override (Actor::cli(true)), which
// is recorded as the version's author. RP-179 C07 #6: a lock_change changes lock metadata only.
int checkCliLockOverrideAndLockChangeContent() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "cli-locks").value();
    auto first = svc.snapshot("main").value();
    // Adding a lock clears nothing: the command line needs no flag.
    CHECK(svc.commit(change(first, scoreWith(0, true), ChangeKind::LockChange, "lock note 2"), Actor::cli()).ok());
    auto locked = svc.snapshot("main").value();
    CHECK(locked.envelope.locks.notes.size() == 1 && locked.revision.author == "user");
    auto versions = [&] { return svc.history("main", 100).value().size(); };
    const std::size_t before = versions();

    // C07 #6: a lock_change that unlocks note 2 and also edits it is refused for every caller; nothing is stored.
    auto unlockEdit = scoreWith(0);
    unlockEdit.tracks[0].notes[1].pitch += 5;
    CHECK(CODE(svc.commit(change(locked, unlockEdit, ChangeKind::LockChange, "unlock and edit"), Actor::user()), "ws.service.lock_change_content"));
    CHECK(CODE(svc.commit(change(locked, unlockEdit, ChangeKind::LockChange, "unlock and edit"), Actor::cli(true)), "ws.service.lock_change_content"));
    CHECK(CODE(svc.stage(change(locked, unlockEdit, ChangeKind::LockChange), Actor::user()), "ws.service.lock_change_content"));
    // ... also when the unlocked note is removed.
    auto unlockRemove = scoreWith(0);
    unlockRemove.tracks[0].notes.erase(unlockRemove.tracks[0].notes.begin() + 1);
    CHECK(CODE(svc.commit(change(locked, unlockRemove, ChangeKind::LockChange), Actor::user()), "ws.service.lock_change_content"));
    CHECK(versions() == before);

    // C07-R3: the command line (cli host) clearing the lock without the flag is refused; nothing is stored.
    const mg::JsonObject unlock{{"branch", "main"}, {"base", locked.token.str()}, {"kind", "lock_change"}, {"reason", "unlock note 2"},
                                {"score", mg::toJson(scoreWith(0))}};
    auto noFlag = executeCommand(svc, makeCommand("change.commit", mg::Json(unlock)), hostActor(Host::Cli));
    CHECK(!noFlag["ok"].asBool() && noFlag["error"]["code"].asString() == "ws.service.lock_override_required");
    CHECK(noFlag["error"]["message"].asString().find("note:") != std::string::npos);
    auto noFlagStage = executeCommand(svc, makeCommand("change.stage", mg::Json(unlock)), hostActor(Host::Cli));
    CHECK(!noFlagStage["ok"].asBool() && noFlagStage["error"]["code"].asString() == "ws.service.lock_override_required");
    // A restore to the unlocked first version clears the lock too: refused the same way.
    CHECK(CODE(svc.restore("main", locked.token.str(), first.revision.id.str(), ChangeKind::Restore, "restore", Actor::cli()),
               "ws.service.lock_override_required"));
    CHECK(versions() == before && svc.snapshot("main").value().revision.id == locked.revision.id);

    // With the flag: allowed, and the version records the override as its author (also in the attribution metadata).
    auto withFlag = executeCommand(svc, makeCommand("change.commit", mg::Json(unlock)), Actor::cli(true, CliDriver::Person));  // MG-1226: a person at a terminal
    CHECK(withFlag["ok"].asBool());
    auto unlocked = svc.snapshot("main").value();
    CHECK(unlocked.envelope.locks.notes.empty() && versions() == before + 1);
    CHECK(unlocked.revision.author == kLockOverrideAuthor);
    auto meta = svc.revisionMetadata(unlocked.revision.id.str());
    CHECK(meta.ok() && meta->author == kLockOverrideAuthor && meta->authorType == ActorKind::User && meta->operation == "lock_change");

    // The flag is recorded only where a lock was cleared: an ordinary edit with the flag stays "user".
    auto edit = scoreWith(0);
    edit.tracks[0].notes[1].pitch += 5;
    CHECK(svc.commit(change(unlocked, edit, ChangeKind::ManualEdit, "edit after unlock"), Actor::cli(true)).ok());
    CHECK(svc.snapshot("main").value().revision.author == "user");

    // The person in the studio (interactive) needs no flag; a pure lock_change is allowed.
    auto head = svc.snapshot("main").value();
    auto relock = edit;
    relock.tracks[0].notes[1].locked = true;
    CHECK(svc.commit(change(head, relock, ChangeKind::LockChange, "relock"), Actor::user()).ok());
    head = svc.snapshot("main").value();
    CHECK(svc.commit(change(head, edit, ChangeKind::LockChange, "unlock in the studio"), Actor::user()).ok());
    CHECK(svc.snapshot("main").value().revision.author == "user");
    return 0;
}
}  // namespace

int runAll() {
    std::fprintf(stderr, "running %s\n", "checkCreateOpenSnapshot");
    if (checkCreateOpenSnapshot()) return 1;
    std::fprintf(stderr, "running %s\n", "checkCommitStaleAndHistory");
    if (checkCommitStaleAndHistory()) return 1;
    std::fprintf(stderr, "running %s\n", "checkLocksAndPermissions");
    if (checkLocksAndPermissions()) return 1;
    std::fprintf(stderr, "running %s\n", "checkStageMergeCheckpoint");
    if (checkStageMergeCheckpoint()) return 1;
    std::fprintf(stderr, "running %s\n", "checkReadOnlyRollbackCorruption");
    if (checkReadOnlyRollbackCorruption()) return 1;
    std::fprintf(stderr, "running %s\n", "checkConcurrentConflicts");
    if (checkConcurrentConflicts()) return 1;
    std::fprintf(stderr, "running %s\n", "checkCommandContract");
    if (checkCommandContract()) return 1;
    std::fprintf(stderr, "running %s\n", "checkCliLockOverrideAndLockChangeContent");
    if (checkCliLockOverrideAndLockChangeContent()) return 1;
    return 0;
}

MG_TEST_MAIN(workspace_service_core_check) {
    try {
        if (runAll()) return 1;
    } catch (const std::exception& e) {
        std::fprintf(stderr, "unexpected exception: %s\n", e.what());
        return 1;
    }
    std::printf("workspace_service_check: OK\n");
    return 0;
}
