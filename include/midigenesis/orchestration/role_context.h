#pragma once
// Role context (MG-361). Contract: specs/361-mg-361-role-context/contracts/role-context.md.
// The bounded, minimized view a role task works from, built only from the durable workspace: the task's base revision
// (MG-360 assignment), the exact notes of the task's scope (tracks and bars, with stable ids and lock flags; MG-220
// note retrieval), the role's compressed song summary with every lock and reference (MG-220 compression, focus window =
// scope bars), the score's motif definitions, the task constraints, and the names of the tools the role may be offered
// (role_tools.h). Deterministic; refused rather than truncated when references and locks do not fit; never contains
// the song title, path-like or secret-like text. Recording a context stores only its hash, size, base revision and
// tool names in a task.context event - never the text. Part of mg_core: no Qt, no network, no provider.
#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/service.h"

namespace mg::orch {

inline constexpr const char* kRoleContextSchema = "mg.role.context/1";
inline constexpr std::size_t kMaxContextMotifs = 16;

struct TaskContextOptions {
    std::size_t maxBytes = 8192;  // 1024..65536
    std::size_t maxNotes = 256;   // 1..1024
};

struct TaskContext {
    Json context;
    std::string text;  // compact canonical JSON of `context`
    std::size_t bytes = 0, estimatedTokens = 0;
    std::string hash;  // SHA-256 hex of `text`
    ws::RevisionId baseRevision;
    std::string baseToken;
    int toolSetVersion = 0;
    std::vector<std::string> tools;  // MCP names offered to the role
};

// Errors: orch.ctx.bad_options, orch.ctx.budget_too_small, orch.ctx.base (snapshot is not the task's base revision),
// orch.ctx.scope (no scope track exists in the score), orch.ctx.minimization.
Result<TaskContext> buildTaskContext(const ws::Snapshot& base, const SessionTaskView& task, const TaskContextOptions& options = {});
// Reads the task's base revision from the workspace, then builds. Errors as above plus ws.service.* / ws.store.*.
Result<TaskContext> buildTaskContextFor(ws::WorkspaceService& workspace, const SessionTaskView& task, const TaskContextOptions& options = {});
// Appends a task.context event {"hash","bytes","estimatedTokens","baseRevision","toolSetVersion","tools"}.
Status recordTaskContext(ws::WorkspaceStore& store, ws::IdGenerator& ids, const ws::TaskId& task, const TaskContext& context, ws::UtcTime at);

}  // namespace mg::orch
