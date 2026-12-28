# Research: MG-4688

## R1. MG-391 versus MG-1226 FR-007

- **Decision**: interactive person refused; command line with the override keeps MG-1226.
- **Rationale**: MG-391's clarification (lock bypass = anything but the person's explicit lock change) is the product
  rule the gate claims; the studio has no explicit step that says "and unlock". The override flag is such a step and
  is recorded as the author (MG-1226 FR-003).
- **Alternatives**: (a) refuse every caller, override too: breaks MG-1226 FR-008's meaning; left as an owner decision.
  (b) keep MG-1226 for everyone and amend MG-391's wording: leaves the reported lost work.

## R2. Which comparison?

- **Decision**: the lock change's own content test, `lockViolations(before, withLockMarksOf(after, before))`
  (`lock_rule.cpp:136-140`), with listening aids allowed for the person's own step (MG-3938).
- **Rationale**: it already treats lock marks as free and content as fixed, which is exactly "may change locks, not the
  locked music".

## R3. Heard as before

- **Decision**: stays skipped when going back (MG-3561's choice, `lock_rule.cpp:142-144`). Open owner decision.

## R4. Studio texts

- The studio prints the service reason after "Nothing was undone:" / "Nothing was redone:" (`src/gui/document.cpp:784-787`);
  history restore shows the refusal through the same `fail()` path. Only the service message is new (owner wording).

## Code facts at 3fc1a5524d (moved from the spec, 2026-12-28)

- MG-391's clarification says a lock bypass is "any change to locked material ... by anything but the person's
  explicit lock change", including "restores of unlocked content over locked material", which "are all refused or
  surface as conflicts" (`specs/391-mg-391-history-integration/spec.md:30-32`, scenario `:74-75`).
- The service treats restore, undo and redo as "going back" (`src/workspace/service.cpp:627-630`). Going back may change
  the lock summary (`:643`; `src/workspace/lock_rule.cpp:117`). Every lock the target version does not have is then
  exempt from the locked-material check (`lock_rule.cpp:123`, `LockDelta::exempt` at `:95-100`), and the "heard as
  before" check is skipped (`lock_rule.cpp:144`).
- Result: when the version gone back to does not lock a note, track, chord or section that is locked now, going back
  removes the lock and changes or deletes that material in one step. Example (restore): r1 note N = A unlocked; r2 N = B;
  r3 lock N. Restoring r1 sets N = A and unlocks it. Example (stale undo): r1 N = B unlocked; r2 the person restores r0
  where N = A is locked. Undo of r2 goes back to r1 and silently changes the locked N from A to B.
- MG-1226 FR-007 (`specs/1226-mg-1226-lock-override-records-the-real-actor/spec.md:119-121`) accepts such a combined
  "clear and change" from "a person in the studio, or a command line with the override", and its test asserts that the
  studio person's restore changes the locked pitch (`tests/core_standalone/workspace_lock_override_actor_check.cpp:168-173`).
  This conflicts with MG-391; see Clarifications.
- The history-integration gate run checks only the one note on main and only while it exists
  (`tests/core_standalone/workspace_history_integration_check.cpp:443-445`). Its random restore may reach the empty first
  version (`:361`), which deletes the locked note without failing the run.
- The studio shows an undo or redo refusal as "Nothing was undone: <reason>." / "Nothing was redone: <reason>."
  (`src/gui/document.cpp:784-787`).
