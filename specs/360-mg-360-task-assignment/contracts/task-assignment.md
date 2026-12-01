# Contract: task assignment (MG-360)

The assignment API lives in the header `midigenesis/orchestration/task_assignment.h`. It belongs to mg_core and does not use Qt.

```cpp
struct TaskScope { TaskRegion region; std::vector<std::string> tracks; };          // <= 64 tracks, 1..64 bytes each
struct TaskAssignment { std::string role; std::string providerProfile = "offline"; TaskScope scope;
                        ws::RevisionId baseRevision; std::vector<IntentConstraint> constraints; std::int64_t seed = 0; };
struct AssignmentRecord { ws::TaskId task; std::uint32_t version; TaskAssignment assignment; std::string actor, reason; ws::UtcTime at; };
bool isValidProviderProfileId(std::string_view id);        // "offline" | "pp_" + 16 lowercase hex
Status validateAssignment(const TaskAssignment& a);        // role, profile, offline-only, scope, constraints
Json assignmentToJson(const TaskAssignment& a); Result<TaskAssignment> assignmentFromJson(const Json& j);
class AssignmentService {
  AssignmentService(ws::WorkspaceStore&, ws::IdGenerator& = ws::processIdGenerator(), Clock = {});
  Result<AssignmentRecord> current(const ws::TaskId&);
  Result<std::vector<AssignmentRecord>> history(const ws::TaskId&);   // version order
  Result<AssignmentRecord> reassign(const ws::TaskId&, std::uint32_t expectedVersion, TaskAssignment next,
                                    const TaskActor& actor, std::string reason);  // unchanged -> current record, nothing stored
};
```

## Errors

These errors are raised under the `orch.assign.*` prefix:

| Code | Raised when |
|---|---|
| `role` | The role is not a known role. |
| `profile` | The provider profile id is not valid. |
| `role_offline_only` | The role may only run offline, but a provider profile was given. |
| `scope` | The scope is not valid. |
| `constraints` | The constraints are not valid. |
| `base` | The base revision is not valid. |
| `state` | The task's state does not allow reassignment. |
| `stale` | The expected version does not match the current version. |
| `actor` | The actor may not reassign. |
| `json` | An assignment's JSON is malformed. |

These errors come from other components:

- `orch.session.not_found` and `orch.session.closed`, from the session.
- `orch.task.reason`, when the reason is invalid.
- `ws.store.*`, from the store.

## Event

Kind `task.assignment`, subject = task id, payload `{"version":n,"actor","reason","assignment":{...}}` (≤ 16 KiB).
