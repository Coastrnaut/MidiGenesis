# Implementation Plan: Build slots as a CMake script

**Branch**: `feat/mg-842-build-slots-cmake` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/842-mg-842-build-slots-as-a-cmake-script/spec.md`

## Summary

`cmake/agent_slot.cmake` is a `cmake -P` port of `scripts/agent_slot.ps1`: the four actions prepare, release, check
and list run git and the Release configure preset through `execute_process`, with the same refusal rules (dirty
slot, failed pre-merge check, slot outside 1..8, prepare without a branch, check on a missing slot), the same
messages and the same resulting git state. The pre-merge command comes from the cache variable `PREMERGE_COMMAND`
(default: the current `premerge_check.py` call), so the C++ ledger tool can take over after the cutover. Two CTest
drivers under `tests/r6/agent_slot/` exercise the script on scratch repositories under the build tree. A throwaway
parity harness drives both scripts through one scenario list on two identical scratch repositories; its result goes
to `.autonomy/evidence/MG-842/parity.md` (also referenced as slot-parity in the R6-266 prompt). `agent_slot.ps1` stays
byte-identical (lead override); the wrapper and doc edits are written to `.autonomy/evidence/MG-842/switch.md`.

## Technical Context

**Language/Version**: CMake script language (CMake >= 3.25; `cmake_language(EXIT)` for the check's own exit code when
CMake >= 3.29, otherwise a fatal error with exit 1, as in gate.cmake); CTest. No C++ product code changes.

**Primary Dependencies**: CMake, Git (already required). Python only as the default pre-merge command (the existing
`scripts/premerge_check.py`, as today) and in the default-command test case.

**Storage**: none; git worktrees and branches in the repository the script runs in.

**Testing**: CTest `governance.r6_agent_slot_cmake` and `governance.r6_agent_slot_refusals` (`cmake -P` drivers with
PASS/FAIL lines and a final `<name>: OK`, `PASS_REGULAR_EXPRESSION` and `FAIL_REGULAR_EXPRESSION "FAIL "`).

**Target Platform**: Windows x64 today; the script itself is portable (no Win32, `cmd`, PowerShell).

**Project Type**: build tooling (CMake script).

**Performance Goals**: each test under 120 s (scratch repositories, one tiny configure).

**Constraints**: offline, no download, no product source change, Qt-free core untouched, B6 (no core preset), never
touch the real `.claude/worktrees` slots, agent_slot.ps1 unchanged.

**Scale/Scope**: about 200 lines of CMake script, 2 tests (about 300 lines), evidence files.

## Constitution Check

- I Native Windows toolchain: the slot still configures the MSVC `windows-msvc` preset. PASS.
- II Offline, deterministic core: no network, no download, no core change. PASS.
- V Test-first, evidence: both named tests are written first and fail before agent_slot.cmake exists; evidence logs
  carry command, exit code, sha256 and revision. PASS.
- VII Provenance and license: no third-party code. PASS.
- Workflow: scoped commits, no push, no tag. PASS.

Post-design re-check: unchanged, PASS.

## Design

### cmake/agent_slot.cmake (interface: contracts/agent-slot-cli.md)

- Inputs: `ACTION` (prepare default, release, check, list), `SLOT`, `BRANCH`, `BASE` (default `main`),
  `NO_CONFIGURE`, `CORE`, `PREMERGE_COMMAND`, `CONFIGURE_PRESET` (default `windows-msvc`; the tests point it at a
  tiny preset of the scratch project; it is not a core preset).
- Root: `git rev-parse --show-toplevel` in the current directory (as the ps1); slots dir `<root>/.claude/worktrees`.
- Clean test: `git -C <slot> status --porcelain --untracked-files=normal` empty (a mid-merge slot is not clean).
- list: `file(GLOB ... LIST_DIRECTORIES true)` for `slot-*` directories, sorted, one `cmake -E echo` line each on
  standard output: `slot-N  <abbrev-ref HEAD>  clean|DIRTY  built|cold` (built = `build/windows-msvc/CMakeCache.txt`).
  `list` runs before the slot-number check, as in the ps1.
- CORE=ON: prints the ps1's B6 deprecation warning (`message(WARNING)`) and configures no core preset.
- Slot outside 1..8 (or not a number): `agent_slot: -Slot must be 1..8` (fatal, exit 1).
- Pre-merge: command = `PREMERGE_COMMAND` (list) or the default `<python>;-I;<slot>/scripts/premerge_check.py`, with
  `<python>` = `$ENV{MG_PYTHON}` or `find_program(python)`; the script appends `check --repo <slot> --branch HEAD
  --base <BASE>` and `--feature MG-NNN` when the slot's branch matches `^feat/mg-([0-9][0-9][0-9]+)-`. Output passes
  through (`execute_process` without capture), exit code returned.
- check: missing slot -> fatal `agent_slot: slot-N does not exist`; otherwise exit with the pre-merge code.
- release: missing slot -> echo `agent_slot: slot-N does not exist`, exit 0; dirty -> fatal `agent_slot: slot-N has
  uncommitted changes; refusing to release it`; pre-merge non-zero -> fatal `agent_slot: pre-merge check failed for
  slot-N (exit <rc>); the slot stays on its branch`; else `git -C <slot> checkout --detach <BASE>` and echo
  `agent_slot: slot-N released (detached at <BASE>); its build trees are kept`.
- prepare: no BRANCH -> fatal `agent_slot: -Branch is required to prepare a slot`; missing slot -> `git worktree add
  --detach <path> <BASE>` and echo `agent_slot: created slot-N at <path> (first build in this slot is cold)`; dirty
  -> fatal `agent_slot: slot-N has uncommitted changes; finish or commit that work first`; then `git -C <slot>
  checkout -B <BRANCH> <BASE>`, echo `agent_slot: slot-N on branch <BRANCH> from <BASE> (<short sha>)`; unless
  NO_CONFIGURE: `cmake --preset <CONFIGURE_PRESET>` in the slot (output quiet; failure -> fatal `agent_slot: configure
  failed in slot-N`), echo `agent_slot: configured; build with: cmake --build --preset windows-msvc-release -j 16`.
- Any failing git call -> fatal with git's error text (the ps1 stops on the same failures).
- Message texts keep the ps1 wording, including `-Slot`/`-Branch`, so output compares one to one; switch.md maps
  them to the `-D` names.

### Tests (tests/r6/agent_slot/)

- `slot_cmake_test.cmake` (governance.r6_agent_slot_cmake): scratch repo (copy of cmake/agent_slot.cmake, a tiny
  CMakeLists.txt with `project(slotprobe NONE)` and a CMakePresets.json with a configure preset `slotprobe` whose
  binaryDir is `${sourceDir}/build/windows-msvc`, .gitignore for `.claude/` and `build/`), then: list empty; prepare
  new slot (worktree registered, branch at main sha, clean, messages); list `built`; prepare with NO_CONFIGURE for a
  second slot -> `cold`; prepare reuse with a new branch and reset of an existing branch name; check passes with an
  echo pre-merge (argument list incl. `--feature MG-701`) and with `cmake;-E;true`; release detaches at main and
  keeps the build tree; release missing slot exits 0; CORE=ON warns and creates no core tree; list after release
  (`HEAD clean`).
- `slot_refusals_test.cmake` (governance.r6_agent_slot_refusals): dirty (modified and untracked) prepare and release
  refused, state unchanged; failing pre-merge override (`cmake;-E;false`) refuses release, slot stays on branch;
  default pre-merge (real premerge_check.py copied into the scratch repo, `{"features": []}` ledger on main, branch
  `feat/mg-701-x` committing a checklist with `- [ ]`) -> check exits 1 with `UNTICKED`, release refused. Without a configured Python
  the test runs every other case and then exits with the CTest skip code 77 (`SKIP_RETURN_CODE 77`), so CTest reports
  it as skipped, never as passed (constitution V); this checkout always has Python; mid-merge slot refused; unknown action, slot 0 and 9, prepare without
  branch, check on missing slot refused with exit non-zero and no state change.
- Registration in tests/governance/CMakeLists.txt next to the MG-841 tests: `-DROOT`, `-DWORK=<binary dir>/<name>`,
  `MG_PYTHON` from `Python3_EXECUTABLE` in ENVIRONMENT when defined, TIMEOUT 300, `SKIP_RETURN_CODE 77` on the
  refusals test.

### Parity harness (throwaway; evidence only)

`.autonomy/evidence/MG-842/parity-harness.sh` (Git Bash, outside the build and CTest, so the portable rule for new
code and CMake is not touched): builds two identical scratch repositories (fixed author/committer dates so commit
ids are equal), runs the scenario list of spec US3-1 with `powershell -File scripts/agent_slot.ps1` on one and
`cmake -P cmake/agent_slot.cmake` on the other, and records per step: exit class, normalised output (repository path
replaced by `<R>`, CMake's `CMake Error at ...` framing and PowerShell's exception framing stripped to the
`agent_slot: ...` text) and state (`git worktree list --porcelain` without paths, branch, HEAD, porcelain status).
`diff` of the two records must be empty except the CORE line. Output: parity.md, parity-ps1.txt, parity-cmake.txt.

### switch.md

Wrapper text for agent_slot.ps1 (parameters mapped to `-D` options, exit code passed through), CLAUDE.md /
process-rules.md / brief edits, the check to run first (parity harness re-run on the current main plus `list` on the
real slots compared with `agent_slot.ps1 -List`), the note that `test_premerge_freshness.SlotRelease` reads the ps1
text and needs updating with the wrapper, and rollback (revert the wrapper commit).

## Project Structure

### Documentation (this feature)

```text
specs/842-mg-842-build-slots-as-a-cmake-script/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/agent-slot-cli.md
└── checklists/
```

### Source Code (repository root)

```text
cmake/agent_slot.cmake                       (new)
tests/r6/agent_slot/slot_cmake_test.cmake    (new)
tests/r6/agent_slot/slot_refusals_test.cmake (new)
tests/governance/CMakeLists.txt              (2 add_test)
scripts/agent_slot.ps1                       (unchanged)
.autonomy/evidence/MG-842/                   (parity.md, switch.md, logs, README.md)
```

**Structure Decision**: tooling only; no src/ or include/ change.

## Assumptions

- A1: Slots are found under the top level of the checkout the script runs in (ps1 behaviour kept).
- A2: `CONFIGURE_PRESET` exists only so the tests can use a tiny preset; the lead never sets it.
- A3: `PREMERGE_COMMAND` holds the program and its leading arguments; the script always appends the standard
  `check ...` arguments, which mg_ledger premerge is expected to accept unchanged (to be confirmed at its cutover).
- A4: Output parity is compared on the `agent_slot: ...` text; CMake and PowerShell frame fatal errors differently
  and both exit 1 on a refusal (`throw` under `-File` exits 1).
- A5: The only intended behaviour difference is CORE (B6).
- A6: The parity harness uses PowerShell, so it lives in the evidence folder and is never registered with CTest.
- A7: The ps1 stays byte-identical; the lead applies switch.md after a check (reversible).

## Known issues

- Analyze D1 (MEDIUM, documented): the constitution names Debug and Release builds per gate; the owner's 2026-12-04
  decisions moved Debug to CI only and B6 keeps core builds out of slots; the lead's gate covers the core.
- Analyze U2 (LOW): without a configured Python the default pre-merge case cannot run; the refusals test then reports
  skipped (code 77), never passed.
- Analyze P1 (LOW): parity is proven by a throwaway harness (PowerShell) outside CTest; CTest proves the CMake
  behaviour against fixed expectations only.
