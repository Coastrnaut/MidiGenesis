# Implementation Plan: Review checks generator-171 provenance from the edit trace

**Branch**: `feat/mg-3691-gen171-provenance` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

accept.py reads the step's MG-3649 edit traces, pinned in the contract (or given with `--trace`). From them it
decides the decision-171 label: `gen171`, `gen171+post-edit`, `none` or `refused`. It applies the attack-count rule
against the parent unless the label allows count changes. The decision logic lives in one new review_evidence
function, `gen171_provenance`, hashed as rule `gen171_3691`. Because verdict() changes, the 128-142 hash moves; the
reprover's version table gains the row "MG-3691".

## Technical Context

**Language/Version**: Python 3.12 (`python -I`) for the review scripts; C++20 for one header row.
**Primary Dependencies**: none new. Existing review_evidence helpers, and the mg.edit.trace/1 traces written by
midigenesis chart-morph, chart-write and chart-replace.
**Storage**: none. Traces are read from files named in the contract.
**Testing**: `cli.chart_accept` (scripts/experiments/review/tests/accept_test.py on the funk-002 dev fixture),
`core.factory_reprove`; also `cli.chart_score_batch` (same verdict code).
**Target Platform**: Windows x64 (record); the scripts are platform-neutral.
**Project Type**: CLI review script plus a C++ table row.
**Performance Goals**: trace reading is linear in occurrences; no new process start.
**Constraints**: offline; Qt-free core untouched; rules stamp unchanged; old verdicts keep their versions.
**Scale/Scope**: one step at a time; a trace has at most a few thousand occurrences.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | No build change; one header row | pass |
| II Offline deterministic core | mg_core not touched; script offline, deterministic output (sorted lists) | pass |
| III Safe integrations | No provider, network or download | pass |
| IV Verified MIDI correctness | Attack counts read with the existing reader (`lanes`) | pass |
| V Proportionate verification | Planted dev-fixture tests; targeted tests only | pass |
| VI Honest claims | Label says exactly what the trace proves; the known limit (written generator output reads `none`) is stated | pass |
| VII Provenance and privacy | Dev fixtures only; private runs keep hashes only | pass |

Python stays within the experiments/review exception (CLAUDE.md: the experiment pipeline in scripts/experiments).

## Project Structure

```text
scripts/experiments/review/review_evidence.py   gen171_provenance, GEN171_RULE, trace reading/joining
scripts/experiments/review/accept.py            contract traces, --post-edit-policy, attack-count rule, gen171 section,
                                                rule_table/rule_modes entry gen171_3691
scripts/experiments/review/tests/accept_test.py planted cases (cli.chart_accept)
include/midigenesis/orchestration/factory_reprove.h  kRuleVersions row "MG-3691"
tests/core_standalone/factory_reprove_check.cpp      the row is named
docs/cli/README.md                              rule version list
```

## Phase 0 / 1 outputs

research.md, data-model.md, contracts/accept-gen171.md, quickstart.md.

## Post-design Constitution Check

No change: all pass.
