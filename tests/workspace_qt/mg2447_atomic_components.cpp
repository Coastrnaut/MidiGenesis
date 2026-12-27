// MG-2447 (extends MG-338): atomic revision commit on real SQLite files, read back through the product.
// Usage: mg2447_atomic_components ac01|ac02|ac03
// The fixture is MG-338's fault-matrix set-up (tests/tools/workspace_fault_fixture.cpp, unchanged): deterministic ids
// and clock, one manual edit, a session, task, candidate and pending proposal, then ONE approval commit with an
// attached MGL plan. Statement k of the approval fails through the adapter's test-only statement hook, before or after
// it executed, on a fresh identical file each time.
//   ac01  lost save acknowledgement: after the final COMMIT failed "after" (stored, caller told ws.store.io) the save
//         status resolves to saved with the stored head token, confirmed by read-back, on the live and on a reopened
//         workspace; a fault before COMMIT resolves to not persisted (status failed, billable work paused, nothing
//         written); another writer after the lost acknowledgement gives diverged. Planted: with MG-338 behaviour only
//         (no resolution) the status stays failed.
//   ac02  for every statement and both timings, the reopened (read-only) file keeps the linked components on one head:
//         the head exists; an approve decision exists iff the head moved and then names the base, the result (= head)
//         and the proposal; the proposal is approved iff that decision exists; every revision's score, plan,
//         constraint, lock and envelope hashes equal the components of its decoded envelope; every non-root revision
//         has exactly one revision.committed event and no such event names a missing revision.
//   ac03  for every statement and both timings, a component digest read through the product (snapshot summary:
//         identity, schema, branch heads, revision ids, blob digest, row counts; each revision's record without times;
//         decisions; proposals with status; events without durability.verified and times) equals the pre-approval
//         digest for every run reported failed with nothing committed and the post-approval digest of a clean run for
//         the after-COMMIT run; baseline and clean differ.
// Prints "mg2447_atomic_components <case>: OK ..." or FAIL lines. Offline; test-time only.
#include "mg_test_main.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include <algorithm>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/backup.h"
#include "midigenesis/workspace/save_resolution.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

using namespace mg::ws;

namespace {

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_OK(r) do { if (!(r).ok()) { std::fprintf(stderr, "CHECK failed: %s.ok(): %s %s (%s:%d)\n", #r, (r).error().code.c_str(), (r).error().message.c_str(), __FILE__, __LINE__); return 1; } } while (0)

const char* kPlan = "MGL 1\nCOMPOSITION \"Fault matrix\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\n"
                    "SECTION A 2 BARS\nHARMONY { C | G | F | C }\nTHEME T { MOTIF C5 E5 G5 R; RHYTHM 1/4 1/4 1/4 1/4 }\n"
                    "TRACK MEL { ROLE lead; THEME T }\nTRACK BASS { ENGINE bass_octave; ROLE bass }\n";

constexpr std::int64_t kEpochMs = 1764460800000;  // as MG-338's fixture: every run is identical

struct Deterministic {
    std::int64_t clockMs = kEpochMs;
    std::uint64_t lcg = 0x9E3779B97F4A7C15ull;
    IdGenerator ids{[this] { return clockMs += 1; },
                    [this](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            lcg = lcg * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(lcg >> 56);
                        }
                        return true;
                    }};
    static WorkspaceService::Clock clock() {
        return [] { return UtcTime{kEpochMs + 1000000}; };
    }
};

mg::Composition editScore(int offset) {
    mg::Composition c;
    c.title = "Fault matrix";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 96;
        n.duration = 96;
        n.pitch = 64 + i + offset;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

struct Prepared {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> service;
    ProposalId proposal;
    Snapshot base;  // head before the approval
};

mg::Result<Prepared> prepare(const std::string& path, Deterministic& det) {
    auto st = SqliteWorkspaceStore::open(path);
    if (!st.ok()) return st.error();
    Prepared p;
    p.store = std::move(st).take();
    auto svc = WorkspaceService::create(*p.store, "Fault matrix", det.ids, Deterministic::clock());
    if (!svc.ok()) return svc.error();
    p.service.emplace(std::move(svc).take());
    auto head = p.service->snapshot("main");
    if (!head.ok()) return head.error();
    ChangeRequest edit;
    edit.branch = "main";
    edit.baseToken = head->token.str();
    edit.proposed = envelopeFromScore(editScore(0)).value();
    edit.reason = "edit";
    auto e = p.service->commit(edit, Actor::user());
    if (!e.ok()) return e.error();
    {  // the writer is released before the service reads again (one open transaction per store)
    auto tx = p.store->write();
    if (!tx.ok()) return tx.error();
    auto& w = *tx.value();
    const UtcTime t{kEpochMs + 2000000};
    const WorkspaceSessionRecord s{det.ids.next<IdKind::Session>().value(), head->branch.id, SessionMode::Guided, std::nullopt, "{}",
                                   SessionStatus::Active, t, t};
    const TaskRecord task{det.ids.next<IdKind::Task>().value(), s.id, "composer", "whole song", e->revision, "[]", "[\"score\"]", "native",
                          3, 1, TaskStatus::WaitingReview, "", t, t};
    auto blob = w.writeBlobs().put(BlobKind::Candidate, "{\"plan\":\"fault matrix\"}");
    if (!blob.ok()) return blob.error();
    const CandidateRecord c{det.ids.next<IdKind::Candidate>().value(), task.id, std::nullopt, e->revision, blob->ref.hash, std::nullopt,
                            CandidateValidation::Valid, "{}", "{\"provider\":\"native\"}", t};
    const ProposalRecord prop{det.ids.next<IdKind::Proposal>().value(), c.id, ProposalStatus::Pending, t, t};
    for (const auto& r : {w.insertSession(s), w.insertTask(task), w.insertCandidate(c), w.insertProposal(prop)})
        if (!r.ok()) return r.error();
    if (auto r = w.commit(); !r.ok()) return r.error();
    p.proposal = prop.id;
    }
    auto b = p.service->snapshot("main");
    if (!b.ok()) return b.error();
    p.base = std::move(b).take();
    return p;
}

mg::Result<ChangeRequest> approval(const Prepared& p) {
    auto loaded = mg::orch::wb::loadPlan(kPlan, 3);
    if (!loaded.ok()) return mg::Error{"fixture.plan", "the fixture plan does not compile"};
    auto ps = mg::orch::wb::planState(*loaded.composition);
    auto env = envelopeFromProject(*ps.project);
    if (!env.ok()) return env.error();
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = p.base.token.str();
    r.proposed = std::move(env).take();
    r.kind = ChangeKind::Approval;
    r.reason = "approve composer proposal";
    r.decision = DecisionInput{DecisionKind::Approve, p.proposal, "approved after audition"};
    return r;
}

std::string freshPath(const QString& root, const QString& name) {
    QDir d(root);
    d.mkpath(name);
    const QString path = d.filePath(name + QStringLiteral("/workspace.sqlite"));
    for (const char* suffix : {"", "-wal", "-shm", "-journal"}) QFile::remove(path + QString::fromLatin1(suffix));
    return path.toUtf8().toStdString();
}

struct Run {
    int k = 0;  // 0 = no fault
    StatementPhase phase = StatementPhase::Before;
    std::string path;
    bool ok = false;
    std::string error;
    std::string baseToken;
};

// One run: prepare, approve with statement k failing at `phase` (k = 0: observe only), close the store.
mg::Result<Run> runOnce(const std::string& path, int k, StatementPhase phase, std::vector<std::string>* sql = nullptr) {
    Deterministic det;
    auto p = prepare(path, det);
    if (!p.ok()) return p.error();
    auto req = approval(p.value());
    if (!req.ok()) return req.error();
    p->store->setStatementHookForTest([k, phase, sql](const StatementInfo& s) -> std::optional<mg::Error> {
        if (sql && s.phase == StatementPhase::Before) sql->push_back(s.sql);
        if (s.index == k && s.phase == phase) return mg::Error{"ws.store.io", "simulated I/O fault (MG-2447)"};
        return std::nullopt;
    });
    auto r = p->service->commit(req.value(), Actor::user());
    p->store->setStatementHookForTest({});
    Run run{k, phase, path, r.ok(), r.ok() ? std::string() : r.error().code, p->base.token.str()};
    return run;
}

// ---------------- reading a file back through the product ----------------

struct Reopened {
    std::unique_ptr<SqliteWorkspaceStore> store;
    std::optional<WorkspaceService> service;
};

mg::Result<Reopened> reopen(const std::string& path) {
    SqliteOptions o;
    o.readOnly = true;
    auto st = SqliteWorkspaceStore::open(path, o);
    if (!st.ok()) return st.error();
    Reopened r;
    r.store = std::move(st).take();
    auto svc = WorkspaceService::open(*r.store);
    if (!svc.ok()) return svc.error();
    r.service.emplace(std::move(svc).take());
    return r;
}

std::string opt(const std::optional<std::string>& s) { return s ? *s : std::string("-"); }

// Reader-side records of a reopened file, read in one read transaction and released before any service read (the
// store allows one open transaction at a time).
struct ReaderView {
    SnapshotSummary summary;
    std::vector<DecisionRecord> decisions;
    std::vector<ProposalRecord> proposals;
    std::vector<EventRecord> events;
};

mg::Result<ReaderView> readerView(Reopened& w) {
    auto rd = w.store->read();
    if (!rd.ok()) return rd.error();
    ReaderView v;
    auto sum = summarizeSnapshot(*rd.value());
    if (!sum.ok()) return sum.error();
    v.summary = std::move(sum).take();
    auto ds = rd.value()->decisions(1000);
    if (!ds.ok()) return ds.error();
    v.decisions = std::move(ds).take();
    auto ps = rd.value()->proposals(std::nullopt, 1000);
    if (!ps.ok()) return ps.error();
    v.proposals = std::move(ps).take();
    auto evs = rd.value()->events(100000);
    if (!evs.ok()) return evs.error();
    v.events = std::move(evs).take();
    return v;
}

// Component digest without times (AC-3). Returned as sorted text lines so a difference can be named.
mg::Result<std::vector<std::string>> components(Reopened& w) {
    auto v = readerView(w);
    if (!v.ok()) return v.error();
    const auto& sum = v->summary;
    std::vector<std::string> out;
    out.push_back("workspace " + sum.workspaceId + " schema " + std::to_string(sum.schemaVersion));
    for (const auto& b : sum.branches) out.push_back("branch " + b.name + " " + b.id + " head " + b.head);
    out.push_back("blobs " + std::to_string(sum.blobCount) + " " + sum.blobDigest);
    out.push_back("counts events " + std::to_string(sum.events) + " candidates " + std::to_string(sum.candidates) + " proposals " +
                  std::to_string(sum.proposals) + " decisions " + std::to_string(sum.decisions) + " sessions " +
                  std::to_string(sum.sessions) + " tasks " + std::to_string(sum.tasks));
    for (const auto& id : sum.revisions) {
        auto s = w.service->snapshotAt(id);
        if (!s.ok()) return s.error();
        const auto& r = s->revision;
        std::string line = "revision " + r.id.str() + " seq " + std::to_string(r.sequence) + " branch " + r.branch.str() + " env " +
                           r.envelopeHash + " score " + r.scoreHash + " plan " + std::string(planStateName(r.planState)) + " " +
                           opt(r.planHash) + " constraints " + r.constraintHash + " locks " + r.lockHash + " author " + r.author +
                           " reason " + r.reason + " scope " + r.scope + " parents";
        for (const auto& par : r.parents) line += " " + par.str();
        out.push_back(line);
    }
    for (const auto& d : v->decisions)
        out.push_back("decision " + d.id.str() + " " + std::string(decisionKindName(d.kind)) + " proposal " +
                      (d.proposal ? d.proposal->str() : std::string("-")) + " base " + d.baseRevision.str() + " result " +
                      (d.resultRevision ? d.resultRevision->str() : std::string("-")) + " actor " + d.actor + " rationale " + d.rationale);
    for (const auto& p : v->proposals)
        out.push_back("proposal " + p.id.str() + " candidate " + p.candidate.str() + " " + std::string(proposalStatusName(p.status)));
    for (const auto& e : v->events) {
        if (e.kind == kDurabilityEventKind) continue;
        out.push_back("event " + e.id.str() + " " + e.kind + " " + opt(e.subject) + " " + e.payload);
    }
    std::sort(out.begin(), out.end());
    return out;
}

// Linked-component invariants (AC-2). Returns the first violation, or "" when all hold.
std::string invariants(Reopened& w, const std::string& baseToken, const ProposalId& proposal, bool& headMoved) {
    auto v = readerView(w);
    if (!v.ok()) return "reader: " + v.error().code;
    auto head = w.service->snapshot("main");
    if (!head.ok()) return "head unreadable: " + head.error().code;  // the head must name an existing, verified revision
    headMoved = head->token.str() != baseToken;
    std::vector<DecisionRecord> approvals;
    for (const auto& d : v->decisions)
        if (d.kind == DecisionKind::Approve && d.proposal && *d.proposal == proposal) approvals.push_back(d);
    if (approvals.size() > 1) return "more than one approve decision";
    if (headMoved != (approvals.size() == 1))
        return "approve decision count " + std::to_string(approvals.size()) + " with head moved " + (headMoved ? "yes" : "no");
    const ProposalRecord* prop = nullptr;
    for (const auto& p : v->proposals)
        if (p.id == proposal) prop = &p;
    if (!prop) return "proposal missing";
    if (headMoved && prop->status != ProposalStatus::Approved) return "head moved, proposal " + std::string(proposalStatusName(prop->status));
    if (!headMoved && prop->status != ProposalStatus::Pending) return "rolled back, proposal " + std::string(proposalStatusName(prop->status));
    if (headMoved) {
        const auto& d = approvals.front();
        if (!d.resultRevision || !(*d.resultRevision == head->revision.id)) return "decision result is not the head";
        if (head->revision.parents.empty() || !(d.baseRevision == head->revision.parents.front()))
            return "decision base is not the head's first parent";
        auto parent = w.service->snapshotAt(d.baseRevision.str());
        if (!parent.ok() || parent->token.str() != baseToken) return "decision base is not the approval's base";
    }
    const auto& revs = v->summary.revisions;
    for (const auto& id : revs) {
        auto s = w.service->snapshotAt(id);
        if (!s.ok()) return "revision " + id + " unreadable: " + s.error().code;
        auto enc = encodeEnvelope(s->envelope);
        if (!enc.ok()) return "revision " + id + " envelope does not encode";
        const auto& r = s->revision;
        const std::optional<std::string> planHash = enc->plan ? std::optional<std::string>(enc->plan->hash) : std::nullopt;
        if (r.envelopeHash != enc->envelope.hash || r.scoreHash != enc->score.hash || r.constraintHash != enc->constraints.hash ||
            r.lockHash != enc->locks.hash || r.planState != s->envelope.planState || r.planHash != planHash)
            return "revision " + id + " hashes differ from its envelope";
        const auto n = std::count_if(v->events.begin(), v->events.end(), [&](const EventRecord& e) {
            return e.kind == "revision.committed" && e.subject && *e.subject == id;
        });
        if (n != (r.parents.empty() ? 0 : 1)) return "revision " + id + " has " + std::to_string(n) + " revision.committed events";
    }
    for (const auto& e : v->events)
        if (e.kind == "revision.committed" && (!e.subject || std::find(revs.begin(), revs.end(), *e.subject) == revs.end()))
            return "revision.committed event names a missing revision";
    return {};
}

// ---------------- cases ----------------

int caseAc01(const QString& root) {
    // 1. Lost acknowledgement: COMMIT executed, then the caller is told it failed.
    {
        Deterministic det;
        auto p = prepare(freshPath(root, QStringLiteral("lost")), det);
        CHECK_OK(p);
        auto req = approval(p.value());
        CHECK(req.ok());
        const std::string intended = envelopeHash(req->proposed);
        SaveTracker tracker;
        tracker.markPending();
        tracker.beginSave();
        p->store->setStatementHookForTest([](const StatementInfo& s) -> std::optional<mg::Error> {
            if (s.phase == StatementPhase::After && s.sql.rfind("COMMIT", 0) == 0) return mg::Error{"ws.store.io", "acknowledgement lost"};
            return std::nullopt;
        });
        tracker.finish(p->service->commit(req.value(), Actor::user()));
        p->store->setStatementHookForTest({});
        CHECK(tracker.view().state == SaveState::Failed && !tracker.criticalPersistenceAvailable());
        // Planted MG-338 behaviour: nothing else moves the status; it stays failed although the file holds the version.
        CHECK(tracker.view().state == SaveState::Failed && !tracker.view().confirmedByReadBack);
        const LostSaveQuery q{"main", p->base.token, intended};
        auto res = resolveLostSave(*p->service, q, tracker);
        CHECK(res.ok() && res->outcome == LostSaveOutcome::Persisted);
        const auto head = p->service->snapshot("main").value();
        const auto v = tracker.view();
        CHECK(v.state == SaveState::Saved && v.confirmedByReadBack && v.token && *v.token == head.token);
        CHECK(tracker.criticalPersistenceAvailable());
    }
    // The same on a reopened file with a fresh status (the studio restarted after the lost acknowledgement).
    {
        Deterministic det;
        const std::string path = freshPath(root, QStringLiteral("lost-reopen"));
        std::string base, intended;
        {
            auto p = prepare(path, det);
            CHECK_OK(p);
            auto req = approval(p.value());
            CHECK(req.ok());
            intended = envelopeHash(req->proposed);
            base = p->base.token.str();
            p->store->setStatementHookForTest([](const StatementInfo& s) -> std::optional<mg::Error> {
                if (s.phase == StatementPhase::After && s.sql.rfind("COMMIT", 0) == 0) return mg::Error{"ws.store.io", "acknowledgement lost"};
                return std::nullopt;
            });
            CHECK(!p->service->commit(req.value(), Actor::user()).ok());
        }
        auto w = reopen(path);
        CHECK_OK(w);
        SaveTracker tracker;
        tracker.failed(mg::Error{"ws.store.io", "acknowledgement lost"});
        auto res = resolveLostSave(*w->service, LostSaveQuery{"main", RevisionToken::parse(base).value(), intended}, tracker);
        CHECK(res.ok() && res->outcome == LostSaveOutcome::Persisted && tracker.view().confirmedByReadBack);
        CHECK(*tracker.view().token == w->service->snapshot("main").value().token);
    }
    // 2. A fault before COMMIT: not persisted, still failed, nothing written by the resolution.
    {
        Deterministic det;
        auto p = prepare(freshPath(root, QStringLiteral("before")), det);
        CHECK_OK(p);
        auto req = approval(p.value());
        CHECK(req.ok());
        SaveTracker tracker;
        p->store->setStatementHookForTest([](const StatementInfo& s) -> std::optional<mg::Error> {
            if (s.phase == StatementPhase::Before && s.sql.rfind("COMMIT", 0) == 0) return mg::Error{"ws.store.io", "failed before commit"};
            return std::nullopt;
        });
        tracker.finish(p->service->commit(req.value(), Actor::user()));
        p->store->setStatementHookForTest({});
        auto res = resolveLostSave(*p->service, LostSaveQuery{"main", p->base.token, envelopeHash(req->proposed)}, tracker);
        CHECK(res.ok() && res->outcome == LostSaveOutcome::NotPersisted && !res->statusChanged);
        CHECK(tracker.view().state == SaveState::Failed && !tracker.criticalPersistenceAvailable());
        CHECK(p->service->snapshot("main").value().token == p->base.token);
    }
    // 3. Another writer after the lost acknowledgement: diverged.
    {
        Deterministic det;
        auto p = prepare(freshPath(root, QStringLiteral("diverged")), det);
        CHECK_OK(p);
        auto req = approval(p.value());
        CHECK(req.ok());
        SaveTracker tracker;
        p->store->setStatementHookForTest([](const StatementInfo& s) -> std::optional<mg::Error> {
            if (s.phase == StatementPhase::After && s.sql.rfind("COMMIT", 0) == 0) return mg::Error{"ws.store.io", "acknowledgement lost"};
            return std::nullopt;
        });
        tracker.finish(p->service->commit(req.value(), Actor::user()));
        p->store->setStatementHookForTest({});
        ChangeRequest other;
        other.branch = "main";
        other.baseToken = p->service->snapshot("main").value().token.str();
        other.proposed = envelopeFromScore(editScore(7)).value();
        other.reason = "another writer";
        CHECK(p->service->commit(other, Actor::user()).ok());
        auto res = resolveLostSave(*p->service, LostSaveQuery{"main", p->base.token, envelopeHash(req->proposed)}, tracker);
        CHECK(res.ok() && res->outcome == LostSaveOutcome::Diverged);
        CHECK(tracker.view().state == SaveState::Failed);
    }
    std::printf("mg2447_atomic_components ac01: OK persisted (live and reopened), not_persisted, diverged, planted MG-338 path stays failed\n");
    return 0;
}

struct Matrix {
    std::vector<std::string> sql;
    Run clean;
    std::vector<Run> runs;
};

mg::Result<Matrix> matrix(const QString& root) {
    Matrix m;
    // One run that is not counted: the process then knows the private marks of these scores and reads them only once (MG-4303), so
    // every following run has the same statements and COMMIT is the last one.
    if (auto first = runOnce(freshPath(root, QStringLiteral("first")), 0, StatementPhase::Before); !first.ok()) return first.error();
    auto clean = runOnce(freshPath(root, QStringLiteral("clean")), 0, StatementPhase::Before, &m.sql);
    if (!clean.ok()) return clean.error();
    m.clean = clean.value();
    for (int k = 1; k <= static_cast<int>(m.sql.size()); ++k)
        for (StatementPhase phase : {StatementPhase::Before, StatementPhase::After}) {
            const bool before = phase == StatementPhase::Before;
            auto r = runOnce(freshPath(root, QStringLiteral("k%1-%2").arg(k).arg(before ? QStringLiteral("before") : QStringLiteral("after"))), k, phase);
            if (!r.ok()) return r.error();
            m.runs.push_back(r.value());
        }
    return m;
}

ProposalId proposalOf(const std::string& path) {
    auto w = reopen(path);
    auto ps = w.value().store->read().value()->proposals(std::nullopt, 10).value();
    return ps.front().id;
}

int caseAc02(const QString& root) {
    auto m = matrix(root);
    CHECK_OK(m);
    CHECK(m->clean.ok && m->sql.size() >= 5);
    const ProposalId proposal = proposalOf(m->clean.path);
    int moved = 0, rolledBack = 0;
    std::vector<Run> all = m->runs;
    all.push_back(m->clean);
    for (const auto& r : all) {
        auto w = reopen(r.path);
        CHECK_OK(w);
        bool headMoved = false;
        const std::string v = invariants(w.value(), r.baseToken, proposal, headMoved);
        if (!v.empty()) {
            std::fprintf(stderr, "FAIL k=%d %s: %s\n", r.k, r.phase == StatementPhase::Before ? "before" : "after", v.c_str());
            return 1;
        }
        CHECK(w->store->integrityProblems().value().empty());
        if (!r.ok && !(r.k == static_cast<int>(m->sql.size()) && r.phase == StatementPhase::After)) CHECK(!headMoved);
        CHECK(!r.ok || headMoved);
        (headMoved ? moved : rolledBack) += 1;
    }
    CHECK(moved >= 2 && rolledBack >= 2);  // the clean run and the after-COMMIT run moved; the others rolled back
    std::printf("mg2447_atomic_components ac02: OK %zu statements, %zu faulted runs, %d on the new head, %d rolled back\n",
                m->sql.size(), m->runs.size(), moved, rolledBack);
    return 0;
}

int caseAc03(const QString& root) {
    std::vector<std::string> before;
    {
        Deterministic det;
        const std::string path = freshPath(root, QStringLiteral("baseline"));
        {
            auto p = prepare(path, det);
            CHECK_OK(p);
        }
        auto w = reopen(path);
        CHECK_OK(w);
        auto c = components(w.value());
        CHECK(c.ok());
        before = c.value();
    }
    auto m = matrix(root);
    CHECK_OK(m);
    std::vector<std::string> after;
    {
        auto w = reopen(m->clean.path);
        CHECK_OK(w);
        auto c = components(w.value());
        CHECK(c.ok());
        after = c.value();
    }
    CHECK(before != after);
    int equalBefore = 0, equalAfter = 0;
    const int last = static_cast<int>(m->sql.size());
    for (const auto& r : m->runs) {
        auto w = reopen(r.path);
        CHECK_OK(w);
        auto c = components(w.value());
        CHECK(c.ok());
        const bool commitAfter = r.k == last && r.phase == StatementPhase::After;
        CHECK(!r.ok);  // every faulted run is reported failed (MG-338)
        const auto& expected = commitAfter ? after : before;
        if (c.value() != expected) {
            for (std::size_t i = 0; i < std::max(expected.size(), c->size()); ++i) {
                const std::string a = i < expected.size() ? expected[i] : "<none>", b = i < c->size() ? c.value()[i] : "<none>";
                if (a != b) {
                    std::fprintf(stderr, "FAIL k=%d %s: expected '%s' got '%s'\n", r.k, r.phase == StatementPhase::Before ? "before" : "after",
                                 a.c_str(), b.c_str());
                    break;
                }
            }
            return 1;
        }
        (commitAfter ? equalAfter : equalBefore) += 1;
    }
    CHECK(equalAfter == 1 && equalBefore == static_cast<int>(m->runs.size()) - 1);
    std::printf("mg2447_atomic_components ac03: OK %zu components, %d runs equal the pre-approval state, %d equals the post-approval state\n",
                before.size(), equalBefore, equalAfter);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2447_atomic_components, int argc, char** argv) {
    QCoreApplication app(argc, argv);
    if (argc != 2) {
        std::fprintf(stderr, "usage: mg2447_atomic_components ac01|ac02|ac03\n");
        return 2;
    }
    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const std::string c = argv[1];
    try {
        if (c == "ac01") return caseAc01(dir.path());
        if (c == "ac02") return caseAc02(dir.path());
        if (c == "ac03") return caseAc03(dir.path());
    } catch (const std::exception& e) {
        std::fprintf(stderr, "mg2447_atomic_components: exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "mg2447_atomic_components: unknown case %s\n", c.c_str());
    return 2;
}
