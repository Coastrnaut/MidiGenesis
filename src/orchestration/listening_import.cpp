// Listening-sheet import (MG-632). See include/midigenesis/orchestration/listening_import.h. (red-phase stub)
#include "midigenesis/orchestration/listening_import.h"

namespace mg::orch {
std::string listeningReason(const std::string&, int) { return {}; }
Result<ListeningImport> importListeningSheet(ws::WorkspaceService&, ws::IdGenerator&, const pref::LoopPackage&, const pref::ListeningSheet&,
                                             const TaskActor&, ws::UtcTime) {
    return Error{"orch.listening.not_implemented", "not implemented"};
}
}  // namespace mg::orch
