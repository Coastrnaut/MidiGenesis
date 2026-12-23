// MG-4384: see write_check.h. The same steps as midigenesis_ws before a write (ws_cli.cpp guardIntegrity, then recheck).
#include "midigenesis/workspace_qt/write_check.h"

namespace mg::ws {

Status recheckBeforeWrite(HealthGuardedStore& guard, SqliteWorkspaceStore& store) {
    auto problems = store.integrityProblems();
    IntegrityState state = IntegrityState::Unknown;
    if (problems.ok()) state = problems->empty() ? IntegrityState::Ok : IntegrityState::Problems;
    return guard.recheck(state);
}

}  // namespace mg::ws
