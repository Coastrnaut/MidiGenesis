// MG-5220: the two ways in which an autonomous session stores a result on its draft branch, for the core and the window tests.
// No provider: scripted role results and the built-in engines.
#pragma once
#include <string>

#include "midigenesis/orchestration/autonomous_mode.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "session_mode_fixture.h"

namespace mgtest {

inline std::string smallPlan(const std::string& title) {
    return "MGL 1\nCOMPOSITION \"" + title + "\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS { TYPE VERSE; ENERGY 0.5 }\n"
           "HARMONY main { C | G | Am | F }\nTRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\n";
}

// A role's result is staged.
inline bool stageOneResult(mg::ws::WorkspaceService& song, mg::orch::SessionService& sessions, mg::orch::AutonomousMode& autonomy,
                           const mg::ws::SessionId& sid, const std::string& branch) {
    using namespace mg;
    using orch::TaskState;
    const Mover gated = [&](const ws::TaskId& t, TaskState from, std::uint32_t n, TaskState to, const orch::TaskActor& a) -> Status {
        auto r = autonomy.transition(t, from, n, to, a, "check");
        return r.ok() ? okStatus() : Status(r.error());
    };
    const auto move = [&](const char* k, TaskState to) { return moveTask(sessions, sid, k, to, orch::TaskActor::systemActor(), gated).ok(); };
    for (const char* k : {"form@song", "harmony@song", "motif@song"})
        if (!move(k, TaskState::Ready) || !move(k, TaskState::Running) || !move(k, TaskState::Succeeded)) return false;
    if (!move("bass@s01", TaskState::Ready) || !move("bass@s01", TaskState::Running)) return false;
    const auto candidate = produceCandidate(song, sessions, sid, "bass@s01", branch);
    if (!candidate.ok()) return false;
    const auto staged = autonomy.stage(sid, candidate.value().recordHash);
    return staged.ok() && staged.value().outcome == orch::StagingOutcome::Staged;
}

// The album loop stores its steps.
inline bool runAlbumLoop(mg::ws::WorkspaceService& song, mg::orch::SessionService& sessions, mg::orch::AutonomousMode& autonomy,
                         const mg::ws::SessionId& sid, int steps) {
    mg::orch::LoopOptions o;
    o.planText = smallPlan("Loop");
    o.maxIterations = steps;
    return mg::orch::AutonomyLoop(song, sessions, autonomy).run(sid, o).ok();
}

}  // namespace mgtest
