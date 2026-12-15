# Implementation Plan: the chart repair loop, completed (design v2 F2)

**Branch**: `feat/mg-3597-f2-loop` | **Date**: 2026-12-15 | **Spec**: [spec.md](spec.md)

**Input**: `specs/3597-mg-3597-chart-repair-loop/spec.md` (MG-3597).

## Summary

The F3 loop (`orch::chartpatch::repairChart`, `src/orchestration/chart_repair.cpp`) gains four things, all in mg_core:
1. Run events on the song's branch: `chart.repair.sent` (written and committed before the transport is called),
   `chart.repair.outcome` and `chart.repair.ended`, schema `mg.chart.repair.event/1`, hashes, sizes, codes and ids only.
   A run refuses to start while the branch has a sent event without its outcome; `closeOpenSend` records
   `uncertain_closed` and an end, and never sends.
2. A byte budget per run (request and reply maximums), reserved before each send, actual recorded after.
3. A revision mode: instruction plus 1..4 named blocks; reply blocks spliced and staged through the chart_patch checks;
   a refusal for new F1 errors only gets one located repair turn (the F3 code path with the revised working text).
4. F3 note L: pass membership of a trace-matched note also needs its start in the pass ticks widened by its own lane's
   looseness plus 60.

`studio chart repair` gains the options of FR-011. MCP is unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC, Clang)
**Primary Dependencies**: mg_core only: MG-3596 chart_patch internals (`detail::buildText`, `compareScores`,
`errorKeys`, `stagePatch`), F1 `checkChart`, MG-3595 traces, MG-3590 `CandidateFlow`, the workspace store
(`WorkspaceStore::write`, `StoreTransaction::appendEvent`, `events`).
**Storage**: workspace events (append-only) and the kept candidates; no new table, no migration.
**Testing**: `tests/mgl/chart_patch_check.cpp`, new case `loop` (CTest `core.chart_repair_loop`), new cases in `cli`
(`cli.studio.chart_patch`) and `core` (L).
**Target Platform**: Windows x64 (record), Linux, macOS.
**Project Type**: library + CLI.
**Performance Goals**: the open-send scan reads at most `kMaxCandidateEventsScanned` newest events.
**Constraints**: Qt-free core, no network, no provider, no file access in the core; captured replies only in tests.
**Scale/Scope**: about 400 lines of C++ and 200 lines of tests.

## Constitution Check

- Qt-free core and offline default (Principle I/II): the loop takes an injected transport and only writes workspace
  events and kept candidates. PASS.
- No silent fallback, no resend (Round 3 rules): FR-003 makes the no-resend rule survive a crash. PASS.
- Save before send (Round 3 rules): the sent event is committed before the transport call. Prompt text is not stored
  (transcripts are opt-in); its hash is. PASS.
- Locks and person-only Apply (MG-3590, MG-3596 FR-009): unchanged. PASS.
- C++ and CMake only. PASS.

## Decisions

1. **Events, not a table.** `chart.repair.*` events on the branch, appended in their own write transaction. The run id
   is `rpr_` plus the first 16 hex characters of SHA-256 over branch, base revision, the request kind and the time, so
   two runs never share one.
2. **Open-send scan.** Read the newest events (bounded), keep `chart.repair.*` of this branch, and pair sent and outcome
   by (run, attempt). An unpaired sent is open.
3. **Budget.** Defaults 400000 request bytes and 2 x the reply limit. Reserved = request bytes + reply limit per
   attempt; the check is "reserved total of the run so far + this reservation <= maximum" for each of the two sums.
4. **Revision scope.** All lanes over the whole song, all fields permitted: the splice itself confines the change to the
   named blocks' text, and their build may move later lanes' humanising (MG-3596 research item 7). New errors and
   no-ops are refused by the chart_patch checks. The candidate records `revision.instruction_sha256` (not the text) and
   the block names.
5. **Rewrite detection.** Before staging, the reply is cut into blocks with `blocksOf`; any `SONG` line, `END OF SONG`,
   a block not named, or a named block twice is `chart.repair.rewrite`.
6. **Repair after a revision.** The revised text becomes the working text; the F3 located repair runs as attempt 2 with
   its errors (keys new against the base). Its outcome on success is `revised`.
7. **L.** `Scope` gains a per-track allowance map (track id -> lane looseness + 60) built from the dialect's lane table
   by track name; `noteIn` requires the trace match and the start in the widened pass ticks.

## Project Structure

```text
include/midigenesis/orchestration/chart_patch.h   RepairOptions (budget, revision), closeOpenSend, event kinds
src/orchestration/chart_repair.cpp                 events, budget, revision mode
src/orchestration/chart_patch.cpp                  note L (pass allowance)
src/orchestration/chart_patch_internal.h           Scope allowance
src/cli/studio/studio_chart.cpp                    chart repair options
tests/mgl/chart_patch_check.cpp, tests/mgl/CMakeLists.txt
```

## Complexity Tracking

None.
