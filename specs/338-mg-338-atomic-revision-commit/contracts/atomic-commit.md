# Contract: atomic revision commit (MG-338)

## Storage port (`include/midigenesis/workspace/store.h`)

```cpp
enum class SessionMode { Guided, Collaborative, Autonomous };
enum class SessionStatus { Active, Paused, Completed, Cancelled, Interrupted };
enum class TaskStatus { Queued, Running, WaitingReview, Approved, Rejected, Failed, Interrupted, Uncertain, Cancelled, Skipped };
enum class CandidateValidation { Valid, Invalid };
enum class ProposalStatus { Pending, Approved, Rejected, Stale, Superseded };
enum class DecisionKind { Approve, Reject, Revise, Promote, Restore, Merge, Lock, DetachPlan };
// name/fromName functions use the schema spellings.
struct WorkspaceSessionRecord; struct TaskRecord; struct CandidateRecord; struct ProposalRecord; struct DecisionRecord;

StoreReader:  session(id), task(id), candidate(id), proposal(id) -> Result<std::optional<...>>;
              decisions(limit) -> newest first
StoreTransaction: insertSession, insertTask, insertCandidate, insertProposal, insertDecision -> Status;
              setProposalStatus(id, expected, next, at) -> Status (ws.store.constraint if missing or not `expected`)
```

Known divergence until MG-340: the memory store has no attempt records yet and refuses a candidate that names an
attempt (ws.store.constraint), while the SQLite adapter accepts it when the attempts row exists. Every MG-338 test uses
attempt-free candidates. Resolved by MG-339: both stores now hold attempt records and check a candidate's attempt
the same way.

## Service (`include/midigenesis/workspace/service.h`)

```cpp
struct DecisionInput { DecisionKind kind = DecisionKind::Approve; std::optional<ProposalId> proposal; std::string rationale; };
struct ChangeRequest { ...; std::optional<DecisionInput> decision; };
struct CommitResult  { ...; std::optional<DecisionId> decision; };
```

Errors: `ws.service.decision` (reject on the commit path; proposal on a decision other than approve or on a kind other
than approval/merge; rationale > 2000 bytes), `ws.service.proposal` (missing or not pending),
`ws.service.not_permitted` (non-person approve/promote/lock decision). All checked inside the write transaction; any
error stores nothing.

## Adapter hook

`enum class StatementPhase { Before, After };` `StatementInfo{ index, sql, phase }`. The hook runs before each
statement (phase Before; an error skips it) and after it executed successfully (phase After; an error is returned
although the statement ran). Index is shared by both calls of one statement.

## Fixture tool and oracle

`workspace_fault_fixture <dir>` prints one JSON line: `statements`, `sql` (list), `baseline`, `clean`,
`runs[{k, phase, path, ok, error}]`. `test_workspace_fault_oracle.py <fixture> <dir>` prints
`workspace_fault_oracle: OK (<N> statements, <2N> faults, ...)`.
