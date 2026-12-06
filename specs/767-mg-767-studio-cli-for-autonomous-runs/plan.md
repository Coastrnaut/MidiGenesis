# Implementation Plan: Studio CLI for autonomous runs

**Branch**: `feat/mg-763-768-auto-cli-mglfix` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/767-mg-767-studio-cli-for-autonomous-runs/spec.md`

## Summary

A thin handler file src/cli/studio_auto.cpp (mg_studio_cli, Qt-free, collected by src/cli/studio_sources.cmake)
registers the `auto` group in the R6-061 studio table. `auto run` parses the JSON inputs, opens an autonomous session
on a new draft branch of the project, records the person's start with the budget as limits (cost 0), builds
`LoopOptions` (MG-758) with the MG-761 `RuleStopPolicy`, the MG-762 `DecisionLog`, the MG-763 `TaxonomyLocator` and
the MG-764 archive selector (greedy arm: `GreedySelector`), runs `AutonomyLoop::run` and serialises the `LoopRun`.
`best-of-n` and `single` are composed in the handler from the loop's public pieces (realise and evaluate per seed, stage
the best) so mg_core needs no CLI type. Inspection commands read the decision log (MG-762) of the run's session; the
anytime curve and fault counts are stored in the run's decision records (`run_end` record), so they are reproducible
from the log alone. `auto stop` calls the session's stop. Error codes join the studio error-code table.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_studio_cli (studio_core.h registration, envelope, exitCodeFor, studioErrorCodes,
ProjectAccess); mg_core orchestration (AutonomyLoop, LoopOptions, LoopRun, AutonomousMode, SessionService,
DecisionLog, RuleStopPolicy, TaxonomyLocator, ArchiveSelector, GreedySelector), analysis (brief targets), ai mock
provider (scripted, label mock)

**Storage**: the project's workspace store (midigenesis_ws persistent store); draft branch per run; decision records

**Testing**: `cli.r6_auto_run`, `cli.r6_auto_exit_codes`, `cli.r6_auto_batch`, `cli.r6_auto_no_promote`
(CMake scripts driving midigenesis_ws, under tests/r6/autonomy/cli/), `governance.r6_auto_dependency_direction`
(include scan over every mg_core module); the connection poll uses `mg_repo_check offline-probe` (MG-857)

**Target Platform**: Windows x64 | **Project Type**: CLI handler + tests

**Performance Goals**: each run on an R6-004 song under 60 s in Release; the 10-run batch under 10 min

**Constraints**: Qt-free; offline; deterministic envelopes; no promotion; R6-061 exit table only; no new exit code

**Scale/Scope**: 6 commands, 5 arms, 6 group error codes

## Constitution Check

I toolchain PASS; II offline default (offline and mock only, provider refused otherwise, connection poll) PASS; III
CLI is an adapter over mg_core, no engine change PASS; IV no MIDI change PASS; V test-first (five named tests first)
PASS; VI honest outputs (mock labelled, cost 0, verdict in outcome) PASS; VII no credentials or transcripts in results
or records PASS. Post-design: PASS.

## Project Structure

```text
src/cli/studio_auto.cpp                     (new: group auto, six handlers, arms)
src/cli/studio_sources.cmake                (add the file)
src/cli/studio_core.cpp                     (error-code rows: orch.auto.provider_refused 7, orch.auto.budget_cap 9, orch.auto.run_unknown 5, orch.auto.limit 7, orch.auto.loop/log/session codes)
docs/lab/engineering/rounds/round6/contracts/auto-cli.md (deliverable contract)
docs/cli/README.md                          (new error codes)
docs/lab/reference/cli/command-catalog.md   (regenerated)
tests/cli/studio/audit/...                  (action audit regenerated)
tests/r6/autonomy/cli/auto_cli.cmake        (cli.r6_auto_run, _exit_codes, _batch, _no_promote)
tests/r6/autonomy/cli/batch-10.jsonl        (studio run --script input, JSON lines)
tests/r6/autonomy/cli/dependency_direction_check.cpp (governance.r6_auto_dependency_direction)
tests/r6/end_user_paths/honesty-reasons.json (entry if a new pass-pattern program is added)
```

## Design

Contract: [contracts/auto-cli.md](contracts/auto-cli.md). Data model: [data-model.md](data-model.md).

1. Registration: one row per command with parameter schema (additionalProperties false), side effect (run: write
   draft; stop: write session; others: read), needs persistent project yes, outcomes, exit codes.
2. `auto run`: validate flags (exactly one of plan and mock-script; arm; n 1..64; seed) -> parse JSON files (parse
   errors exit 4) -> provider check (exit 7) -> budget cap check (exit 9: cost_micros > 0, requests > 10,000, seconds
   outside 1..604,800, evaluations < 1) -> open session (autonomous, draft branch `auto/run-<n>`), start with limits
   -> run arm -> write a `run_end` decision record holding outcome, anytime points, fault counts -> envelope.
3. Arms: loop (ArchiveSelector), greedy (GreedySelector), resample (LoopArm::Resample), single (maxIterations 0:
   realise, check, stage), best-of-n (N realisations of the plan with seeds seed+i, evaluate each, stage the best by
   betterLexicographic; each a decision record; outcome `satisfied` if the best satisfies all hard checks else
   `max_iterations`).
4. Inspection: `status` = run_end record + head of the draft; `log` = records of the run + verifyDecisionChain;
   `curve` = anytime points of run_end; `faults` = counts of run_end; `stop` = AutonomousMode stop on the session.
5. Determinism: the session clock is the store's injected clock seeded from the run seed (no wall clock in results);
   ids from the deterministic id generator of the host for `--deterministic` runs (default in tests).
6. Governance scan: every file under the mg_core module folders (src/core, midi, theory, generators, analysis,
   evolution, export, orchestration, composer, mgl, workspace, ai...) as listed by MG_CORE_MODULES must not include
   `src/cli`, `cli/` studio headers or `studio_core.h`.

## Assumptions

- Implementation waits for MG-763 (taxonomy) in this group; MG-761/762/764 are on main.
- Runs execute synchronously inside the CLI process; `auto stop` from another process is observed by the running loop
  between iterations through the session's stop record (the loop's cancel check reads the session status).
- The 10-run batch uses `studio run --script` (MG-662) with workspace copies made by the test.

## Known issues

- Analyze round 1 (2026-12-06): 0 critical, 0 high; coverage 10/10 FR, 6/6 SC.
- MEDIUM (risk, checked at implement): if the MG-762 log refuses an unknown step kind, the `run_end` record is
  written by the loop in mg_core (orchestration) as its last step instead of by the handler; the dependency still
  points CLI -> core only.
- MEDIUM (risk, checked at implement): byte-identical envelopes need the host's session clock and id generator to be
  deterministic for a run; if midigenesis_ws injects the wall clock, the handler passes a seeded clock and ids to the
  session it opens (results never print wall time).
- LOW: `--budget` and `--stop` take inline JSON while `--brief`, `--plan` and `--mock-script` take files (as in the
  ledger scope); both are documented in the contract.
- Implement 2026-12-06: SC-006 line (cli.r6_auto_run, cli.r6_auto_exit_codes, cli.r6_auto_batch, cli.r6_auto_no_promote,
  governance.r6_auto_dependency_direction) passes 5/5 on the slot Ninja Release build after merging main; pins update
  reports no new entry for batch-10.jsonl (only a reorder of an existing entry, reverted), so no pins-manifest change.

## Complexity Tracking

None.
