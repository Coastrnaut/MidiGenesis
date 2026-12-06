# Implementation Plan: Recurrence ceilings and guards on campaigns

**Branch**: group branch `feat/mg-669-originality-screen` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

## Summary

One Qt-free campaign guard in mg_core evolution: exact recurrence of the melody line (4-note windows, exact pitch,
duration and onset gap) against an optional plan ceiling (`theme.recurrenceCeiling` on the campaign or job), plus the
hard song-scope bands of the MG-622 melody guards. The plain campaign (MG-129) and the staged campaign (MG-282) wrap
their score function with it, so a flagged candidate scores below every valid one and is never selected; every flagged
evaluation is recorded. A job's best result is checked again explicitly: a plain job fails, a staged job ends
`guard_rejected`. The legacy CLI gains `--guard on|off` (default on); `off` is stored in the campaign configuration.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets. **Primary Dependencies**: mg_core analysis (melodyNotes,
computeMetrics), evolution (evolve, critiqueGuidedSearch, melody_guards). **Storage**: campaign JSON files (config,
result.json, checkpoint). **Testing**: CTest `core.r6_recurrence_ceiling`, `core.r6_campaign_guards` (mg_core_tests
standalone programs), `cli.r6_campaign_guard_flag` (cmake -P driver around `midigenesis campaign`).
**Target Platform**: Windows x64. **Project Type**: library + CLI.
**Performance Goals**: the guard reuses the metrics the score already computes; the extra cost per candidate is one
pass over the melody line (O(n log n)). **Constraints**: deterministic, offline, mg_core Qt-free, existing campaign
configuration hashes unchanged when the new fields are absent.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | MSVC + CMake; sources globbed per module. PASS |
| II Offline / Qt-free core | evolution code only; no network; no Qt include. PASS |
| III Transactional, locks | campaigns write their own output dirs only; no workspace mutation. PASS |
| V Test-first | three named tests written before the implementation (tasks). PASS |
| VI Honest claims | guard bands are heuristic; JSON says guard version and that the score is not a quality judgement. PASS |
| VII Determinism | flagged list in evaluation order; evolve evaluates sequentially. PASS |

## Project Structure

```text
include/midigenesis/evolution/campaign_guards.h   new: exact recurrence, ceiling, verdict, CampaignGuard recorder
src/evolution/campaign_guards.cpp                 new
include/midigenesis/evolution/campaign.h          CampaignConfig.guard, recurrenceCeiling; CampaignJob.recurrenceCeiling; JobResult.guard/flagged
src/evolution/campaign.cpp                        parse/print theme+guard (only when set), wrapped score, guard block, job failure
include/midigenesis/evolution/staged_campaign.h   same fields on StagedCampaignConfig/StagedJob
src/evolution/staged_campaign.cpp                 evolve/refine wrapped score, guard records, finalize check -> guard_rejected
src/evolution/melody_guards.cpp                   unchanged (its song-scope bands are reused through checkSongGuards)
src/cli/main.cpp                                  --guard on|off on `campaign`
tests/r6_campaign_guards.cmake                    core.r6_recurrence_ceiling, core.r6_campaign_guards
tests/core_standalone/r6_recurrence_ceiling_check.cpp, r6_campaign_guards_check.cpp
tests/cli/r6_campaign_guard_flag.cmake + fixtures/r6_campaign_guard.json   cli.r6_campaign_guard_flag
docs/cli/README.md, docs/lab/reference/guides/campaigns.md, tests/scripts/cli_option_check.py (option list if needed)
```

## Traceability

| Spec item | Test / check |
|---|---|
| FR-001, FR-002, edge (unknown, bad ceiling) | core.r6_recurrence_ceiling |
| FR-003, FR-005, FR-006, US1 AC1-5, SC-001 | core.r6_campaign_guards (plain + staged, ceiling between observed values; all-flagged job fails) |
| FR-004, US2 AC1, SC-003 | core.r6_campaign_guards (guard off) + cli.r6_campaign_guard_flag |
| FR-007, US2 AC2-4, SC-002 | cli.r6_campaign_guard_flag |
| FR-008 | core.r6_recurrence_ceiling (config hash unchanged without new fields; round trip with them) |
| FR-009 | Qt-free link (governance.qt_free_core); existing unit.campaign / staged tests (resume equality) |

## Assumptions

- A1 The campaign configuration is the plan (see spec Assumptions); `theme` holds the ceiling. Reversible.
- A2 Flagged candidates get score -1 inside the search (composite scores are 0..1), which is a rejection, not a repair:
  the candidate's music is unchanged and it is recorded. Reversible.
- A3 Guard objectives of MG-622 are not added to campaign scores (spec Assumptions).
- A4 Staged campaign guard state lives only in the JSON config (no staged CLI exists).

## Known issues

- Found in implementation: a literal tick comparison gave 0 exact recurrence in every generated song (the humanizer
  moves onsets by up to 20 ticks and scales durations by 0.6..1.2); the measure snaps onsets to a sixteenth-note grid
  and leaves durations out (spec FR-002 and research updated).
- A ceiling of 0 does not flag songs with zero recurrence, so the all-flagged test uses preset experimental (seed
  population 0.22..0.79, checked as a precondition) with mutation, crossover and refinement off.
