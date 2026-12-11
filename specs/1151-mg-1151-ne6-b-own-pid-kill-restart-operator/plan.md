# Implementation Plan: NE6' b, own-PID kill and restart keeping the hold, operator log without Q

**Branch**: `round8/specs` (implementation branch later `feat/mg-1150-1151-ne6`) | **Date**: 2026-12-10 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1151-mg-1151-ne6-b-own-pid-kill-restart-operator/spec.md`

**Window**: zero-send only (steer §9: NE6' stays blocked for any send until B2 closes). Implementation, builds and tests
never start during a quiet window (E06/E13/E29/E41/E46/E49) and never read or write the frozen bin-root, the freeze
worktree, the reserve-build binaries or the MidiGenesis-out run folders.

## Summary

MG-1151 adds three things to the NE6' pair driver that MG-1150 introduces (sealed order, fresh workspace per cell,
block reservation through the MG-1079 journal API):

1. **Own-PID tracking (N3, US1)**: every child the driver starts is started through MG-1027's `runBounded` with a new
   optional `onStarted(pid, startTime)` callback, called while the child is still suspended (Windows: created suspended,
   assigned to the job, callback, then resumed; POSIX: the child waits on a start pipe the parent closes after the
   callback). The callback appends `{pid, start_time, cell_id, role}` to the run's PID file `operator/pids.jsonl`
   (flushed) and to the cell log. Two new platform seam functions: `processStartTime(pid)` (Windows
   `GetProcessTimes` creation time; Linux `/proc/<pid>/stat` field 22; macOS `proc_pidinfo` PROC_PIDTBSDINFO start
   time) and `stopRecordedProcess(pid, startTime)` (stops the process only when the live start time equals the recorded
   one; returns `stopped`, `not_alive` or `pid_reused`). No lookup by name or command line anywhere (FR-002).
2. **Kill and restart keep the hold (N3, US2)**: the driver holds the MG-1079 journal lock as a lock file
   `journal.lock` holding `{pid, start_time}`; a restarted driver logs `lock_holder_dead` only after
   `processStartTime` shows the recorded holder is gone (or reused), then replays the journal from its last flushed
   entry through the MG-1079 API, and only then checks, dispatches or starts a block (FR-004). A failed replay is a
   study-level halt `ne6.halt.journal_replay` with no send. Resume reads the last cell record: a cell with a held
   (dispatched, unsettled) request closes as `stopped: held request` with no send; a cell with nothing held continues
   from its last checkpoint with the same cell id and order position (FR-005). Nothing in the driver releases a
   reservation on a kill; release happens only at block end or settlement through the MG-1079 API (FR-003).
3. **Operator output without Q (N4, US3)**: the driver writes operator-facing output only through one writer
   (`OperatorSink`: console, `operator/operator.log`, `operator/status.json`) whose record type has fields for pooled
   cost, block and cell progress and stop class only; Q values go only to the sealed records (MG-1134). The new command
   `mg_evidence ne6-operator-scan --run <dir> --console <file> --fields <list>` scans every file in the run's operator
   folder plus the captured console for the whole names of the pinned Q field list (`tests/fixtures/ne6/q-fields.txt`,
   sha256 pinned in the test) as JSON keys or `name=value` / `name: value` text; rc 0 with `0 hits`, rc 5 naming
   `file:line:field` for each hit, rc 2 on usage, rc 7 on a missing or unreadable input (MG-1023 table) (FR-006, FR-007).

The CTest `ne6.kill_restart_hold` runs the driver on the mock adapter with the transport spy (0 sends) through a test
kill hook (inert unless given): it kills the child at each of the four crash points and kills the driver while it holds
the journal lock, restarts, and checks journal holds byte-equal before and after, same cell id and order position, spy
0 sends; it then runs the decoy and PID-reuse cases and the operator scan (clean run: 0 hits; planted Q line: rc 5
naming file and line).

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang on Linux and AppleClang on macOS as dev platforms)

**Primary Dependencies**: MG-1150 NE6' driver (sealed order, workspaces, block reservation), MG-1079 journal API
(reserve, dispatch, settle, replay, lock), MG-1027 `runBounded` (mg_platform), MG-1127 mock adapter and transport spy,
MG-1134 sealed cell records; mg_core JSON (`Json::parseStrict`), sha256 helper

**Storage**: run folder files: `operator/pids.jsonl`, `operator/operator.log`, `operator/status.json`, `journal.lock`,
cell logs (MG-1150) and the MG-1079 journal (unchanged format)

**Testing**: CTest `ne6.kill_restart_hold` (one test, cases listed in [contracts/ne6-restart.md](contracts/ne6-restart.md));
platform cases `core.platform_process_start_time` and `core.platform_stop_recorded` in the existing platform test
program; regression: MG-1150's `ne6.reserve_last_2u`, MG-1079's budget tests and MG-1027's `core.util_run_bounded_*`
unchanged (SC-005)

**Target Platform**: Windows x64 (record); Linux x64 and macOS arm64 (dev, same tests)

**Project Type**: developer/evidence tool (mg_evidence) plus a platform seam addition

**Performance Goals**: none measured (no timing claims)

**Constraints**: zero sends (spy = 0), no key file read, no network, Qt-free (mg_evidence and mg_platform), no lookup
by process name or command line, Windows outputs of existing commands byte-identical, quiet windows and frozen paths
respected (FR-008)

**Scale/Scope**: 2 seam functions plus one callback, one lock-file and resume path in the driver, one sink, one scan
command, one CTest with 16 cases; about 4-5 h (one group with MG-1150)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|-----------|-------|--------|
| I Native toolchains, platform seams | OS process calls only in src/platform files; no `_WIN32` outside the seam | PASS |
| II Offline, deterministic core | no network, no Qt in mg_platform/mg_evidence; mock adapter only | PASS |
| III Safe optional integrations | no send while B2 is open; no resend after restart; no silent release; held requests stay held | PASS |
| IV MIDI correctness | not touched | N/A |
| V Test-first, evidence | `ne6.kill_restart_hold` cases written before the driver changes; planted negatives (decoy, reused PID, planted Q line, corrupt journal) | PASS |
| VI Honest claims | mock runs labelled mock; no claim about paid behaviour | PASS |
| VII Privacy, provenance | operator files carry no Q, no key, no credential; PID file holds pids, start times and cell ids only | PASS |
| Scope rules | zero-send, quiet windows, frozen bin-root and run folders untouched | PASS |

Post-design re-check (after research, data model and contracts): unchanged, all PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1151-mg-1151-ne6-b-own-pid-kill-restart-operator/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/ne6-restart.md
├── checklists/
└── tasks.md            (/speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/core/platform.h      processStartTime, stopRecordedProcess, StopOutcome; BoundedOptions::onStarted
src/platform/platform_windows.cpp         Windows implementations (GetProcessTimes, OpenProcess/TerminateProcess)
src/platform/platform_posix.cpp           POSIX implementations (start pipe for onStarted; kill(pid, SIGKILL) after check)
src/platform/host_info_macos.cpp          macOS start time (proc_pidinfo), beside the existing libproc code
tools/evidence/<NE6' driver files of MG-1150> PID file, journal.lock, restart/resume, OperatorSink
tools/evidence/ne6_operator_scan.cpp      NEW: `mg_evidence ne6-operator-scan`
tools/evidence/commands.cpp               register the command
tests/fixtures/ne6/q-fields.txt           NEW: pinned Q field list
tests/fixtures/ne6/planted-q-operator.log NEW: planted Q line
tests/evidence/ne6/kill_restart_hold.cmake NEW: the CTest script (cases of contracts/ne6-restart.md)
tests/core/util/platform_process_check.cpp extend (start time, stop recorded, reused PID)
tests/evidence/CMakeLists.txt, tests/core/CMakeLists.txt append
```

**Structure Decision**: the driver files are the ones MG-1150 creates under tools/evidence (one group branch with
MG-1150, so the names are fixed there; divergence note if MG-1150 names them differently). OS process code goes only in
the platform seam files.

## Complexity Tracking

No constitution violations.
