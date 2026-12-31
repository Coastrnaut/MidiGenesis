// Qt-free workspace health check (MG-335): links only mg_core and runs in every preset including core-only.
// Health report from facts (integrity, free space, read-only cause, sticky failure) with an action per issue; write
// guard over a memory store: integrity problems, unknown integrity and low space refuse before anything is written;
// a commit failing with a store error (disk full simulated by the store's injected failure) leaves history identical
// and makes later writes fail until a recheck passes; reads pass through.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/workspace/health.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition score(int pitch) {
    mg::Composition c;
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Lead";
    mg::Note n;
    n.id = c.allocateId();
    n.duration = 480;
    n.pitch = pitch;
    t.notes.push_back(n);
    c.tracks.push_back(t);
    return c;
}

ChangeRequest editOf(WorkspaceService& s, int pitch) {
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = s.snapshot("main")->token.str();
    r.proposed = envelopeFromScore(score(pitch)).value();
    r.reason = "edit";
    return r;
}

// History fingerprint: version ids along main plus the head token.
std::string fingerprint(WorkspaceService& s) {
    std::string f;
    auto h = s.history("main", kMaxHistoryLimit);
    if (!h.ok()) return "error";
    for (const auto& r : h.value()) f += r.record.id.str() + ";";
    return f + s.snapshot("main")->token.str();
}

bool hasIssue(const HealthReport& r, const std::string& code) {
    for (const auto& i : r.issues)
        if (i.code == code) return !i.action.empty() && !i.message.empty();
    return false;
}

int checkReport() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Healthy");
    CHECK(svc.ok());
    CHECK(svc->commit(editOf(svc.value(), 60), Actor::user()).ok());

    HealthFacts ok;
    ok.integrity = IntegrityState::Ok;
    ok.freeBytes = 10 * kDefaultMinFreeBytes;
    HealthReport r = assessHealth(&svc.value(), ok);
    CHECK(r.writesAllowed && r.issues.empty());
    CHECK(r.lastCommit && r.lastCommit->sequence == 2 && r.lastCommit->author == "user" && r.lastCommit->branch == "main");

    HealthFacts older = ok;  // MG-4909: not a fault; saving stays allowed and the report says what happens next
    older.olderSchema = 1;
    r = assessHealth(nullptr, older);
    CHECK(r.writesAllowed && r.issues.size() == 1 && hasIssue(r, "ws.health.older_format"));
    CHECK(healthToJson(r)["olderFormat"]["schema"].asInt() == 1);
    older.integrity = IntegrityState::Problems;  // damaged: a restore, or an export that reads a temporary copy (MG-4961)
    older.problems = {"record_check: malformed branches.created_at in 1 row(s)"};
    r = assessHealth(nullptr, older);
    CHECK(!r.writesAllowed && hasIssue(r, "ws.health.corrupt") && !healthToJson(r).contains("olderFormat"));
    CHECK(r.issues.front().action.find("restore") != std::string::npos && r.issues.front().action.find("midigenesis_ws export") != std::string::npos);
    older.problems.push_back("upgrade steps: the recorded steps do not match format 1");  // the copy cannot be upgraded: no export
    r = assessHealth(nullptr, older);
    CHECK(r.issues.front().action.find("restore") != std::string::npos && r.issues.front().action.find("export") == std::string::npos);

    HealthFacts bad = ok;
    bad.integrity = IntegrityState::Problems;
    bad.problems = {"page 3: btree corrupt"};
    r = assessHealth(&svc.value(), bad);
    CHECK(!r.writesAllowed && hasIssue(r, "ws.health.corrupt") && r.problems.size() == 1);

    HealthFacts unknown = ok;
    unknown.integrity = IntegrityState::Unknown;
    r = assessHealth(&svc.value(), unknown);
    CHECK(!r.writesAllowed && hasIssue(r, "ws.health.integrity_unknown"));

    HealthFacts low = ok;
    low.freeBytes = 1024 * 1024;
    r = assessHealth(&svc.value(), low);
    CHECK(!r.writesAllowed && hasIssue(r, "ws.health.low_space"));

    HealthFacts noSpace = ok;
    noSpace.freeBytes.reset();
    r = assessHealth(&svc.value(), noSpace);
    CHECK(r.writesAllowed && hasIssue(r, "ws.health.space_unknown"));  // a note, not a refusal

    HealthFacts held = ok;
    held.readOnly = ReadOnlyCause::HeldByOtherSession;
    held.readOnlyDetail = "MidiGenesis 1.0, started 2026-11-30T10:00:00.000Z";
    r = assessHealth(&svc.value(), held);
    CHECK(!r.writesAllowed && hasIssue(r, "ws.health.read_only"));
    CHECK(r.issues[0].message.find("MidiGenesis 1.0") != std::string::npos);

    HealthFacts failed = ok;
    failed.lastSaveFailure = mg::Error{"ws.store.disk_full", "database or disk is full"};
    r = assessHealth(&svc.value(), failed);
    CHECK(!r.writesAllowed && hasIssue(r, "ws.health.save_failed"));

    r = assessHealth(nullptr, bad);
    CHECK(!r.lastCommit && !r.writesAllowed);

    const mg::Json j = healthToJson(assessHealth(&svc.value(), held));
    CHECK(j["readOnly"].asString() == "held_by_other_session" && !j["writesAllowed"].asBool());
    CHECK(j["integrity"].asString() == "ok" && j["lastCommit"]["sequence"].asInt() == 2);
    CHECK(j["issues"].asArray()[0]["action"].asString().size() > 10);

    CHECK(isStickyStoreError("ws.store.disk_full") && isStickyStoreError("ws.store.io") && isStickyStoreError("ws.store.corrupt") &&
          isStickyStoreError("ws.store.permission"));
    CHECK(!isStickyStoreError("ws.store.busy") && !isStickyStoreError("ws.service.stale"));
    static_assert(kDefaultMinFreeBytes == 64ull * 1024ull * 1024ull, "documented default margin");
    return 0;
}

int checkGuard() {
    MemoryWorkspaceStore inner;
    std::optional<std::uint64_t> free = 10 * kDefaultMinFreeBytes;
    HealthGuardedStore guard(inner, [&] { return free; });
    auto svc = WorkspaceService::create(guard, "Guarded");
    CHECK(svc.ok());
    CHECK(svc->commit(editOf(svc.value(), 60), Actor::user()).ok());
    const std::string before = fingerprint(svc.value());

    // Integrity problems and unknown integrity: refused before any write; history identical.
    guard.setIntegrity(IntegrityState::Problems, {"damaged page"});
    CHECK(CODE(svc->commit(editOf(svc.value(), 61), Actor::user()), "ws.health.corrupt"));
    guard.setIntegrity(IntegrityState::Unknown);
    CHECK(CODE(svc->commit(editOf(svc.value(), 61), Actor::user()), "ws.health.integrity_unknown"));
    CHECK(fingerprint(svc.value()) == before);
    guard.setIntegrity(IntegrityState::Ok);

    // Low space (size-limited drive): refused; history identical.
    free = 1024;
    CHECK(CODE(svc->commit(editOf(svc.value(), 62), Actor::user()), "ws.health.low_space"));
    CHECK(CODE(svc->checkpoint("main", CheckpointReason::Manual, std::nullopt, Actor::user()), "ws.health.low_space"));
    CHECK(fingerprint(svc.value()) == before);
    free.reset();  // unknown free space never refuses on its own

    // A commit that fails in the store (disk full simulated by the injected failure): nothing committed, sticky.
    inner.failNextCommitForTest();
    auto failed = guard.watch(svc->commit(editOf(svc.value(), 63), Actor::user()));
    CHECK(!failed.ok() && failed.error().code == "ws.store.io");
    CHECK(fingerprint(svc.value()) == before);
    CHECK(guard.stickyFailure().has_value());
    CHECK(CODE(svc->commit(editOf(svc.value(), 63), Actor::user()), "ws.health.save_failed"));
    CHECK(fingerprint(svc.value()) == before);
    // Reads still work.
    CHECK(svc->snapshot("main").ok());

    // Recheck refuses while space is short, then clears the failure once space is back.
    free = 1024;
    CHECK(CODE(guard.recheck(IntegrityState::Ok), "ws.health.low_space"));
    CHECK(guard.stickyFailure().has_value());
    free = 10 * kDefaultMinFreeBytes;
    CHECK(CODE(guard.recheck(IntegrityState::Problems), "ws.health.corrupt"));
    CHECK(guard.recheck(IntegrityState::Ok).ok());
    CHECK(!guard.stickyFailure().has_value());
    CHECK(svc->commit(editOf(svc.value(), 64), Actor::user()).ok());
    CHECK(fingerprint(svc.value()) != before);
    return 0;
}
}  // namespace

MG_TEST_MAIN(workspace_health_core_check) {
    int rc = 0;
    for (auto f : {checkReport, checkGuard})
        if (f() != 0) rc = 1;
    if (rc == 0) std::printf("workspace_health_check: OK\n");
    return rc;
}
