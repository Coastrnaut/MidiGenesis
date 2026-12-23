#pragma once
// The mode transition matrix (MG-2468, AC-4). Contract:
// specs/2468-mg-2468-extends-mg-367-guided-mode/contracts/mode-transition-matrix.md.
// One written-down table of what each session mode (guided, collaborative, autonomous) adds to every MG-357 task move
// (taskTransitionTable()): the move is allowed (only MG-357's actor rules apply), or gated (refused with the code until
// the person's approval or start). No mode refuses a table move outright; a pair outside the table stays refused by
// MG-357 (orch.task.transition) in every mode. core.mode_transition_matrix tries every cell against the real controllers,
// so the table and the code cannot drift apart. Part of mg_core: no Qt, no network.
#include <string_view>
#include <vector>

#include "midigenesis/orchestration/task_lifecycle.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

enum class MatrixOutcome { Allowed, Gated };
std::string_view matrixOutcomeName(MatrixOutcome o);  // allowed | gated

struct ModeMatrixCell {
    ws::SessionMode mode = ws::SessionMode::Guided;
    TaskState from = TaskState::Queued;
    TaskState to = TaskState::Queued;
    MatrixOutcome outcome = MatrixOutcome::Allowed;
    std::string_view code;  // gated only: the refusal before the approval or start
};

// Three modes times the 23 table moves, in mode order (guided, collaborative, autonomous) and table order.
// Guided (MG-367): queued -> ready and ready -> running gated orch.guided.plan_pending; running -> succeeded gated
// orch.guided.approval_required when the task stored a candidate. Collaborative (MG-368): the two starts gated
// orch.collab.plan_pending (then the milestones). Autonomous (MG-369): the two starts gated orch.auto.not_started (then
// the limits). Every other cell is allowed.
const std::vector<ModeMatrixCell>& modeTransitionMatrix();

}  // namespace mg::orch
