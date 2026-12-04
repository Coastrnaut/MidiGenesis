# Feature Specification: Build slots as a CMake script

**Feature Branch**: `feat/mg-842-build-slots-cmake`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-842 (R6-266) Build slots as a CMake script. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: slots are prepared and released by a portable CMake script. Acceptance scenarios: on a scratch clone, prepare/check/release/list produce the same git state and the same refusals as agent_slot.ps1 (dirty slot refused, failed pre-merge refused); tests named here pass. Failure that must be detectable: a dirty slot is released, or a slot state differs from the PowerShell version. Lead overrides: agent_slot.ps1 is in live use; do not delete it or change its behaviour in this feature; parity proven in throwaway temporary repositories; parity recorded in .autonomy/evidence/MG-842/parity.md and switch-over steps in .autonomy/evidence/MG-842/switch.md."

## Clarifications

### Session 2026-12-04

- Q: Does it touch the live slots? → A: Tests use a scratch clone only.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.
- Q: Does agent_slot.ps1 become a wrapper in this feature? → A: No (lead override 2026-12-04): agent_slot.ps1 stays unchanged and in use; the wrapper and the switch-over steps are prepared in .autonomy/evidence/MG-842/switch.md and applied by the lead after a check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Prepare, list and release a warm build slot with one standard CMake command (Priority: P1)

The lead (or a developer) prepares a warm build slot for an agent, lists the slots and releases a slot after its
branch was merged, with `cmake -P cmake/agent_slot.cmake -DSLOT=N -DACTION=prepare|release|check|list
[-DBRANCH=b]` instead of the Windows-only PowerShell script. A slot is a persistent detached git worktree under
`.claude/worktrees/slot-N` whose build trees stay between agents.

**Why this priority**: slots are used for every build-heavy agent; a portable entry point is part of the owner's
direction (standard C++20 plus CMake and CTest only, no PowerShell, a later Linux build possible).

**Independent Test**: on a scratch git repository, prepare a new slot, prepare it again for another branch, list
the slots, release it, and compare the git state after each step with the expected state (and, in the parity
evidence, with the state the PowerShell script produces on an identical repository).

**Acceptance Scenarios**:

1. **Given** a repository without slot N, **When** `prepare` runs with a branch name, **Then** a worktree is created
   at `.claude/worktrees/slot-N`, the branch is created at the base (default `main`) and checked out there, the slot
   is clean, and the output names the slot, the branch, the base and the short commit.
2. **Given** an existing clean slot on another branch, **When** `prepare` runs with a new branch name, **Then** the
   same worktree is reused (no new worktree), the new branch points at the base and is checked out, and an existing
   branch of that name is reset to the base.
3. **Given** a slot prepared without `NO_CONFIGURE`, **When** `prepare` finishes, **Then** the Release configure
   preset (`windows-msvc`) has been run in the slot and the slot is listed as `built`; with `NO_CONFIGURE=ON` no
   configure runs and a new slot is listed as `cold`.
4. **Given** slots in several states, **When** `list` runs, **Then** it prints one line per slot, in name order,
   `slot-N  <branch or HEAD>  clean|DIRTY  built|cold`, and exits 0 (no line when there are no slots).
5. **Given** a clean slot whose pre-merge check passes, **When** `release` runs, **Then** the slot is detached at the
   base, its build trees are kept, the output says so and the command exits 0.
6. **Given** no slot N, **When** `release` runs, **Then** it prints that the slot does not exist and exits 0.

---

### User Story 2 - Refusals: a dirty slot or a failed pre-merge check is never released (Priority: P1)

The slot script never discards work: a slot with uncommitted or untracked changes is refused for prepare and
release, and a release is refused when the pre-merge check (MG-652) fails, leaving the slot on its branch.

**Why this priority**: a released dirty slot, or a slot released past a failed pre-merge check, loses work or makes
gated evidence stale (spec failure line).

**Independent Test**: on a scratch repository, plant a dirty slot and a slot whose pre-merge check fails, run the
script and confirm the refusal, the non-zero exit and an unchanged slot.

**Acceptance Scenarios**:

1. **Given** a slot with an uncommitted or untracked change, **When** `release` runs, **Then** it is refused with a
   message naming the slot and "uncommitted changes", exits non-zero, and the slot keeps its branch, commit and
   change.
2. **Given** a slot with an uncommitted change, **When** `prepare` runs, **Then** it is refused ("finish or commit
   that work first"), exits non-zero, and the slot's branch, commit and change are unchanged.
3. **Given** a clean slot whose pre-merge check fails (for example an unticked checklist item on the branch),
   **When** `check` runs, **Then** it prints the check output and exits with the check's exit code; **When**
   `release` runs, **Then** it is refused ("pre-merge check failed ... the slot stays on its branch") and the slot
   stays on its branch.
4. **Given** an unknown action, a slot number outside 1..8, `prepare` without a branch, or `check` on a missing slot,
   **When** the script runs, **Then** it refuses with a message naming the problem, exits non-zero and changes
   nothing.
5. **Given** a slot in the middle of a merge (merge started, not committed), **When** `prepare` or `release` runs,
   **Then** it is refused as a dirty slot.

---

### User Story 3 - Same results as the PowerShell script, switch prepared (Priority: P2)

The lead can switch from `scripts/agent_slot.ps1` to the CMake script after a check, because the parity evidence
shows the same git state, exit codes and refusals for every action on identical scratch repositories, and the
switch-over steps are written down. The PowerShell script stays unchanged in this feature (it is in live use).

**Why this priority**: the lead uses the PowerShell script for eight live slots; a switch without proof could break
running agents.

**Independent Test**: run the parity harness, which drives both scripts through the same scenario list on two
identical scratch repositories and compares exit codes, normalised output and git state per step.

**Acceptance Scenarios**:

1. **Given** two identical scratch repositories, **When** the same scenario list (prepare new, list, prepare reuse,
   dirty prepare, dirty release, check fail, release refused, check pass, release, release missing, list) runs with
   each script, **Then** every step has the same exit code class (0 or non-zero), the same normalised output and the
   same slot state (branch, commit, clean/dirty, worktree list), and the result is recorded in
   `.autonomy/evidence/MG-842/parity.md`.
2. **Given** the feature is merged, **When** the lead reads `.autonomy/evidence/MG-842/switch.md`, **Then** it gives
   the exact wrapper text for `agent_slot.ps1`, the doc and brief edits and the check to run before switching.

### Edge Cases

- The deprecated core option (`CORE=ON`): the CMake script prints the B6 deprecation warning and does not configure
  the core preset (B6: agents never build the core presets); the PowerShell script still configures it. This is the
  only intended difference and is listed in parity.md.
- A branch name `feat/mg-NNN-...` passes `--feature MG-NNN` to the pre-merge check; other branch names pass none.
- A configure failure in the slot: prepare exits non-zero with "configure failed in slot-N"; the slot stays on the
  new branch.
- The script is run from a slot rather than the main checkout: as in the PowerShell script, slots are found under
  the top level of the checkout it runs in.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The slot script MUST be run as `cmake -P cmake/agent_slot.cmake -DACTION=<a> [-DSLOT=N] [-DBRANCH=b]
  [-DBASE=ref] [-DNO_CONFIGURE=ON] [-DCORE=ON] [-DPREMERGE_COMMAND=...] [-DCONFIGURE_PRESET=...]` (the last one
  only for tests; default `windows-msvc`) with actions `prepare` (default), `release`, `check` and `list`;
  `BASE` defaults to `main`; `SLOT` must be 1..8 for every action except `list`.
- **FR-002**: `prepare` MUST create the slot as a detached worktree at the base when it does not exist, refuse a slot
  with uncommitted or untracked changes, check out the branch reset to the base (`checkout -B`), and run the Release
  configure preset `windows-msvc` in the slot unless `NO_CONFIGURE=ON`.
- **FR-003**: `release` MUST exit 0 with a message when the slot does not exist, refuse a dirty slot, run the
  pre-merge check, refuse when the check fails (slot stays on its branch), and otherwise detach the slot at the base.
- **FR-004**: `check` MUST refuse a missing slot and otherwise exit with the pre-merge check's exit code.
- **FR-005**: The pre-merge check command MUST come from a cache variable (`PREMERGE_COMMAND`) so it can switch to
  the C++ ledger tool after the cutover; its default MUST be the current check: `<python> -I
  <slot>/scripts/premerge_check.py check --repo <slot> --branch HEAD --base <base> [--feature MG-NNN]`, with
  `<python>` from the `MG_PYTHON` environment variable when set, otherwise the Python found on PATH.
- **FR-006**: `list` MUST print `slot-N  <branch>  clean|DIRTY  built|cold` per slot directory in name order, on
  standard output, and exit 0.
- **FR-007**: Messages, refusal conditions, exit codes (0 for success, non-zero for every refusal, the check's own
  code for `check`) and resulting git state MUST match `scripts/agent_slot.ps1` for every action, apart from the
  core option (Edge Cases) and the unknown-ACTION refusal, which has no PowerShell counterpart (the ps1 uses switches).
- **FR-008**: The script MUST use standard CMake only: no PowerShell, `cmd`, Windows API, COM or .NET calls, no
  below-normal priority (job limits come from the presets and `CMAKE_BUILD_PARALLEL_LEVEL`), no download and no
  network access; it is Qt-free and adds no product source change, studio CLI exit code or diagnostic code.
- **FR-009**: `scripts/agent_slot.ps1` MUST stay byte-identical in this feature (lead override 2026-12-04); the
  wrapper and the doc and brief edits are prepared in `.autonomy/evidence/MG-842/switch.md`, not applied.
- **FR-010**: The tests MUST run only on scratch repositories they create under the build tree, never on the real
  `.claude/worktrees` slots, and `ctest -N` MUST list the same test names as before plus the two new ones.
- **FR-011**: Evidence under `.autonomy/evidence/MG-842/` MUST carry no credentials and no private home paths
  (scratch repository paths normalised to `<R>`, the home directory to `%USERPROFILE%`).

### Key Entities

- **Slot**: number 1..8, worktree path `.claude/worktrees/slot-N`, checked-out branch or detached HEAD,
  clean/dirty state, build state (`build/windows-msvc/CMakeCache.txt` present or not).
- **Pre-merge check**: the MG-652 check of a slot's branch against the base; exit 0 passes, non-zero fails.
- **Parity record**: per scenario step, exit code, normalised output and slot state for both scripts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All prepare/list/release/check scenarios of User Story 1 hold in `governance.r6_agent_slot_cmake`.
- **SC-002**: All refusal scenarios of User Story 2 hold in `governance.r6_agent_slot_refusals`: 0 dirty slots
  released, 0 releases after a failed pre-merge check, 0 changes to a refused slot.
- **SC-003**: The parity run shows 0 differences between the two scripts across all scenario steps except the
  documented core option, recorded in `.autonomy/evidence/MG-842/parity.md`.
- **SC-004**: `ctest --preset windows-msvc-release -N` lists the previous test names unchanged plus exactly the 2
  named tests (diff recorded in `.autonomy/evidence/MG-842/ctest-names.diff`); the full Release suite stays green.
- **SC-006**: `.autonomy/evidence/MG-842/README.md` lists every evidence log with its command, exit code, sha256 and
  the tested revision.
- **SC-005**: `.autonomy/evidence/MG-842/switch.md` gives the lead the switch-over steps in full.

## Assumptions

- MG-841 (cmake/gate.cmake) is merged; its conventions (scratch repositories, `cmake -P` drivers, PASS/FAIL lines)
  are reused.
- The existing pre-merge check (`scripts/premerge_check.py`) stays the default until the C++ ledger tool offers it.
- Offline only, 0 USD, no provider contact.
