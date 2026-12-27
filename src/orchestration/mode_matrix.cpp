// The mode transition matrix (MG-2468). See include/midigenesis/orchestration/mode_matrix.h.
#include "midigenesis/orchestration/mode_matrix.h"

namespace mg::orch {

std::string_view matrixOutcomeName(MatrixOutcome o) { return o == MatrixOutcome::Gated ? "gated" : "allowed"; }

const std::vector<ModeMatrixCell>& modeTransitionMatrix() {
    static const std::vector<ModeMatrixCell> cells = [] {
        std::vector<ModeMatrixCell> out;
        for (ws::SessionMode mode : {ws::SessionMode::Guided, ws::SessionMode::Collaborative, ws::SessionMode::Autonomous}) {
            for (const AllowedTransition& t : taskTransitionTable()) {
                ModeMatrixCell c{mode, t.from, t.to, MatrixOutcome::Allowed, {}};
                const bool starts = (t.from == TaskState::Queued && t.to == TaskState::Ready) ||
                                    (t.from == TaskState::Ready && t.to == TaskState::Running);
                if (starts) {
                    c.outcome = MatrixOutcome::Gated;
                    c.code = mode == ws::SessionMode::Guided          ? "orch.guided.plan_pending"
                             : mode == ws::SessionMode::Collaborative ? "orch.collab.plan_pending"
                                                                      : "orch.auto.not_started";
                } else if (mode == ws::SessionMode::Guided && t.from == TaskState::Running && t.to == TaskState::Succeeded) {
                    c.outcome = MatrixOutcome::Gated;
                    c.code = "orch.guided.approval_required";
                }
                out.push_back(c);
            }
        }
        return out;
    }();
    return cells;
}

}  // namespace mg::orch
