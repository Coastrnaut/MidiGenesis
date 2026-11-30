# Implementation Plan: MG-305 Usability heuristics

**Branch**: `worktree-agent-a942cfb8dfc64f914` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Single-evaluator heuristic inspection of the current studio (src/gui at the reviewed revision) against Nielsen's ten
heuristics (S313), their complex-application reading (S314) and the eight complex-application guidelines (S315), with
NN/g severity ratings (S316) and method disclosure (S317). Deliver `docs/round3/research/usability-heuristics.md`
(scope, method, coverage table H1-H10/C1-C8, severity-sorted findings with verified evidence and numbered reproduction
steps, positive observations, limitations, evidence status). Extend the shared checker with an MG-305 profile that
verifies evidence against the repository (file exists, line in range, identifiers present) and add self-test cases.

## Technical Context

**Language/Version**: Python 3.10+ standard library (checker); Markdown.
**Primary Dependencies**: existing `scripts/round3_research_check.py` (MG-304).
**Storage**: `docs/research/sources.json` (+S313..S317), note under `docs/round3/research/`.
**Testing**: CTest `research.round3_mg305`; `research.round3_negative` gains MG-305 cases.
**Target Platform**: Windows x64; checker offline.
**Project Type**: research documentation + governance tooling; no product code change.
**Performance Goals**: checker < 10 s.
**Constraints**: evidence verified in source; no screenshots claimed; no observed-user wording; sources S313..S317 only.
**Scale/Scope**: about 15 findings, 18 coverage rows.

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: CTest registration only. |
| II Offline | Pass: checker offline; sources read-only fetched earlier. |
| III Modular | Pass: no product code change. |
| V Test-first | Pass: MG-305 self-test cases added and run red before the note exists. |
| VI Honest claims | Pass: single-evaluator inspection disclosed; findings are probable issues; no screenshots or user claims. |
| VII Provenance | Pass: paraphrased NN/g content. |

Re-check after design: pass.

## Project Structure

```text
docs/round3/research/usability-heuristics.md    # deliverable
docs/research/sources.json, source-register.md  # + S313..S317
scripts/round3_research_check.py                # + MG-305 profile
tests/scripts/test_round3_research_check.py     # + MG-305 cases
tests/CMakeLists.txt                            # + research.round3_mg305
.autonomy/evidence/MG-305/
```

## Complexity Tracking

None.
