#pragma once
// Shared Qt-free fixture for the session mode features (MG-367..MG-371): a 20-bar song with a Bass track, a durable
// MG-359 session over the MG-358 song plan (intro 1-4, verse 5-12, chorus 13-20), task moves by plan key and a scripted
// musical result per task stored as an MG-363 candidate. Scripted fixtures only: nothing is sent to any provider.
#include <cstdint>
#include <functional>
#include <string>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"

namespace mgtest {

using namespace mg;

inline constexpr Tick kModeBar = 1920;

inline Composition modeSong() {
    Composition c;
    c.title = "Modes";
    c.sections = {{"intro", "intro", 0, 4, 0.4, 0.4, false}, {"verse", "verse", 4, 8, 0.5, 0.5, false}, {"chorus", "chorus", 12, 8, 0.7, 0.6, false}};
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.role = TrackRole::Bass;
    for (int b = 0; b < 20; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kModeBar;
        n.duration = kModeBar / 2;
        n.pitch = 40 + (b % 5);
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

inline orch::TaskGraph modePlan() { return orch::planSongDag({{"intro", 1, 4}, {"verse", 5, 12}, {"chorus", 13, 20}}).value(); }

// A clock that advances one second per reading (deterministic event times).
struct StepClock {
    std::int64_t ms = 1700000000000;
    ws::UtcTime operator()() {
        ms += 1000;
        return ws::UtcTime{ms};
    }
};

inline Result<ws::SessionId> createModeSession(orch::SessionService& sessions, ws::SessionMode mode, std::string branch,
                                               const orch::TaskGraph& plan = modePlan()) {
    orch::DurableSessionConfig cfg;
    cfg.mode = mode;
    cfg.branch = std::move(branch);
    cfg.brief = "A short pop song in E minor with a driving bass line.";
    cfg.seed = 5;
    auto v = sessions.create(cfg, plan, orch::TaskActor::user());
    if (!v.ok()) return v.error();
    return v.value().record.id;
}

using Mover = std::function<Status(const ws::TaskId&, orch::TaskState from, std::uint32_t count, orch::TaskState to, const orch::TaskActor&)>;

// Moves the task with plan key `key` from its stored state through `mover` (or the session service directly).
inline Status moveTask(orch::SessionService& sessions, const ws::SessionId& sid, const std::string& key, orch::TaskState to,
                       const orch::TaskActor& actor, const Mover& mover = {}) {
    auto v = sessions.load(sid);
    if (!v.ok()) return v.error();
    const auto* t = v.value().task(key);
    if (!t) return Status::fail("test.missing", key);
    if (mover) return mover(t->record.id, t->state, t->transitionCount(), to, actor);
    auto r = sessions.transition(t->record.id, t->state, t->transitionCount(), to, actor, "fixture");
    if (!r.ok()) return r.error();
    return okStatus();
}

inline ws::TaskId taskId(orch::SessionService& sessions, const ws::SessionId& sid, const std::string& key) {
    return sessions.load(sid).value().task(key)->record.id;
}

// A scripted result for task `key`: one added Bass note in the first bar of the task's region, against the head of
// `branch`, stored as an MG-363 candidate (its own candidate draft branch; `branch` is not written).
// MG-3013: provenanceRole overrides the role recorded in the candidate's provenance ("" plants a candidate whose role
// was not recorded); nullptr keeps the task's role.
inline Result<orch::StoredCandidate> produceCandidateAs(ws::WorkspaceService& song, orch::SessionService& sessions, const ws::SessionId& sid,
                                                        const std::string& key, const std::string& branch, int pitch,
                                                        const std::string* provenanceRole) {
    auto v = sessions.load(sid);
    if (!v.ok()) return v.error();
    const auto* t = v.value().task(key);
    if (!t) return Error{"test.missing", key};
    auto base = song.snapshot(branch);
    if (!base.ok()) return base.error();
    const int from = t->region.song ? 1 : t->region.fromBar;
    const int to = t->region.song ? 20 : t->region.toBar;
    orch::NotePatch p;
    p.add = {orch::NoteAdd{"Bass", pitch, (from - 1) * kModeBar + kModeBar / 2, kModeBar / 4, 96}};
    auto r = orch::checkNotePatch(base.value().envelope.score, orch::IngestScope::bars(t->record.role, from, to, {"Bass"}), p);
    if (r.outcome != orch::IngestOutcome::Accepted) return Error{"test.ingest", key};
    return orch::storeIngestedCandidate(song, ws::processIdGenerator(), t->record.id,
                                        orch::CandidateProvenance{provenanceRole ? *provenanceRole : t->record.role, "offline", "scripted-fixture", true},
                                        base.value(), r, ws::UtcTime{1700000000000});
}

inline Result<orch::StoredCandidate> produceCandidate(ws::WorkspaceService& song, orch::SessionService& sessions, const ws::SessionId& sid,
                                                      const std::string& key, const std::string& branch, int pitch = 43) {
    return produceCandidateAs(song, sessions, sid, key, branch, pitch, nullptr);
}

}  // namespace mgtest
