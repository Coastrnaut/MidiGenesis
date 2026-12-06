# Implementation Plan: E06 X4b edit-contract experiment

**Branch**: `feat/mg-775-891-exp-analyze-route` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

Run E06 through the R6-002 runner (`python -I scripts/experiments/run_experiment.py E06`): a new registered analysis
scripts/experiments/e06/analysis.py runs the 990 frozen pairs of cases.json (made by `make_cases()`, seed 20261203).
Each pair imports one R6-004 song into a fresh workspace (`ctx.workspace_import`, as E60), lets the person lock a
two-bar region of one track (`studio lock add`; locks off: added, then removed), applies a disjoint concurrent change by the other principal,
then the case's proposal by its principal: the CLI principal through `studio edit apply --base-revision`, the MCP
principal through `midigenesis_ws_mcp` (`song.read` -> `song.propose` -> one batch [`song.promote` preview, `song.promote` apply]) via a new
runner method `Context.mcp`. The final snapshot is read back to check every accepted change and the locked material.
The analysis reports the adjacent false-refusal rate (primary: one-sided exact binomial against 0.10, Wilson interval,
MDE), the secondaries, and the outcome by the entry's falsifier. Pre-built before MG-769: the test drives the analysis
on a simulated studio CLI and MCP host and dry-runs the real entry on a planted root with a bounded case set on the
slot's binaries.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (scripts/experiments only)
**Primary Dependencies**: run_experiment.py Context (`studio`, `workspace_import`, new `mcp`); stats.py
(`binomial_exact`, `wilson`, `binomial_mde`: the R6-127 ids exact_binomial and wilson_ci); studio CLI (`info`,
`snapshot`, `lock add`, `edit apply`); stdio MCP host `midigenesis_ws_mcp` (`song.read`, `song.propose`, `song.promote`)
**Storage**: results/E-06/ (result.md, cases.json, cases-result.json) on the run of record; out/r6-dry for dry runs
**Testing**: `research.r6_e06` (tests/r6/e06/test_e06.py, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: experiment analysis
**Performance Goals**: run of record 990 pairs, about 10 process starts each (about 1 h on the evidence build); test
within 600 s
**Constraints**: no src/ change; offline; the analysis imports no process or socket module (the runner owns process
starts); at most one process at a time
**Scale/Scope**: about 300 lines of analysis, about 40 lines of runner, about 250 lines of test

## Constitution Check

- Qt-free core: PASS (no product change). Offline, 0 USD, no provider: PASS. Python only in scripts/experiments and its
  tests: PASS (the runner gains one method; no new file outside e06/).
- No fabricated evidence: PASS (dry runs never of record; the run of record stays an open task).
- Locks, transactional changes and approvals are measured, not changed: PASS. The MCP host is started with the
  person's launch grants (`--grant-propose --grant-merge main`), recorded per call in attempts.jsonl.
- Preserve fixture hashes: PASS (songs read, never changed).

## Registered analysis (from E06, entry sha256 `9b8c123b…6eee6dd`)

Weight contrast, family C07-R3 (one member), moves C07-R3. Arms: CLI and MCP principals; disjoint, adjacent and
overlapping proposals; locks on and off; semantic merge check on. Primary: false-refusal rate of adjacent proposals,
locks on, principals pooled, n = 300 (150 per principal); one-sided exact binomial test against 0.1 (H1 below), raw p
recorded, Holm once in R6-090; Wilson intervals. Secondaries (raw p, Holm within the entry in R6-090): locks off and
each principal separately; disjoint false refusals (check, invariant 0); lost accepted changes (census, expected 0);
semantic flags per merge; stale-base refusals counted apart; RT-C07-2 commit share. Support predicate
`holm_p < 0.05 and adjacent_false_refusal_rate < 0.1`; falsifier any lost change, any disjoint false refusal, or
adjacent upper bound above 0.1. Fallback (logged deviation only): Wilson upper bound below 0.1. Exclusions: crashes
and timeouts only, counted and listed. Methods exact_binomial, wilson_ci. Build: every arm release.

## Project Structure

```text
scripts/experiments/e06/analysis.py
scripts/experiments/e06/cases.json       (frozen case set, make_cases())
scripts/experiments/run_experiment.py    (Context.mcp)
scripts/experiments/README.md            (E06 row)
tests/r6/e06/test_e06.py
tests/r6/experiments.cmake               (research.r6_e06)
tests/r6/end_user_paths/honesty-reasons.json (test_e06.py)
tools/repo_check/checks/no_python_tooling.cpp (allow tests/r6/e06)
specs/775-mg-775-e06-x4b-edit-contract-experiment/contracts/e06-experiment.md
```

## Design

1. `make_cases()`: per condition and principal the frozen counts (spec FR-004); songs cycle over main-01..24 in a
   seeded order; edit kind drawn from the condition's kinds; `rank` a seeded integer that picks the lock window and the
   edited note at run time. cases.json must equal `make_cases()`, else `not_estimable`.
2. Per pair: import; read head (`studio info`) and snapshot; choose the lock window (track = rank-chosen track with a
   note before and after a two-bar window starting at bar >= 1; frozen fallback: next window, then next track); the
   person always runs `studio lock add --kind region --start-bar A --end-bar A+2 --tracks T --reason "E06 <case>"`
   (this also detaches the imported song's plan); with locks off the person then removes it again
   (`studio lock remove --kind region --lock rlN --allow-lock-override`, spec Clarifications).
3. Concurrent change: velocity edit of a note on another track at least two bars from the window, by the other
   principal (RT-C07-2: the +2 transposition of the harmony track in the window).
4. Case proposal by its principal against the current head: adjacent kinds `before_velocity`, `after_velocity`,
   `before_touch` (neighbour's duration set so it ends exactly at the window start), `after_pitch` (+1 semitone);
   disjoint: velocity of a third note far from window and concurrent note; overlapping: velocity of a locked note;
   RT-C07-2: a lead note in the window set to an old-chord pitch class. MCP principal: `song.read` (include_score),
   `song.propose` (base revision, score, reason), then one host batch of `song.promote` with apply false (the preview,
   whose conflict list gives the reasons a merge conflict omits from its error text) and apply true.
5. Read back the final snapshot: concurrent note values present; own change present when committed; locked notes
   unchanged (locks on).
6. Classify refusals by the frozen code sets; compute primary and secondaries; outcome per spec FR-009.
7. `Context.mcp(config, workspace, calls, grants)`: one host process per call batch (initialize, initialized, tools/call
   lines), returns the tool results (structuredContent or error text) and appends one attempt line per tools/call
   (kind `mcp`, tool name, grants, exit, ok, error code, `answer_sha256`).

## Complexity Tracking

- Runner change (Context.mcp): the entry's MCP principal cannot be reached through `studio`; the method keeps every
  process start in the runner, like `workspace_import` (E60).
