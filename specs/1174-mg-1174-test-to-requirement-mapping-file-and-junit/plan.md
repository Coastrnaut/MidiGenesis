# Implementation Plan: Test-to-requirement mapping file and JUnit adapter

**Branch**: `specs/r8-1171-1182` (spec folder `specs/1174-mg-1174-test-to-requirement-mapping-file-and-junit`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1174-mg-1174-test-to-requirement-mapping-file-and-junit/spec.md`

**Parked**: starts only after rc.2 and the owner's unpark, after MG-1171 and MG-1173, and (for the pilot only) after
research fixes RP-228's criteria.

## Summary

Add `manual/trace/test-map.tsv` (versioned explicit map from stable test keys to requirement ids) and
`manual/trace/run.txt` (the one run id to read). Add two docs-command steps: `fetch-results` (docs CI only: downloads
that run's JUnit and manifest artifacts from this repository's CI into `build/docs-inputs/run-<id>/`) and `trace`
(read-only: copies the kept files into `build/docs-inputs/derived/`, refuses unsafe or oversized files, joins results
to the map and writes coverage statuses for the manual). Planted fixtures cover every refusal and status. A separate
pilot judges Sphinx-Test-Reports against RP-228. No CTest, CMake or test source change.

## Technical Context

**Language/Version**: Python (MG-1172 pinned minor) in the docs exception; standard-library XML and JSON reading only

**Primary Dependencies**: MG-1171 (requirement id form), MG-1172 (docs command and lock), MG-1173 (docs job and input
allowlist); the product workflows' existing per-shard JUnit artifacts and manifest summaries; RP-228 (pilot criteria)

**Storage**: `manual/trace/{test-map.tsv, run.txt}`; `manual/_env/fixtures/trace/`; `build/docs-inputs/run-<id>/`,
`build/docs-inputs/derived/`; coverage output under `build/manual/`

**Testing**: planted fixtures run by `docs.py trace --results <fixture>` in the docs job; never CTest

**Target Platform**: the docs CI runner (MG-1173); authors' machines with `--results DIR`

**Project Type**: read-only documentation adapter

**Performance Goals**: trace step under 30 s for one full run's results (about 2,000 tests across shards)

**Constraints**: FR-002 (no test registration, label, property, CMake or test source change); FR-004 (originals
byte-identical); FR-006 (unavailable and stale never shown as pass); FR-007 (50 MiB limit, no document type or entity
declarations); FR-010 (no ledger or product writes)

**Scale/Scope**: a few hundred mapping lines in the first pilot subsystem; 7 planted fixtures

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS (named exception) | docs Python adapter only; product test tooling unchanged |
| II Offline default | PASS | only the explicit `fetch-results` step in docs CI downloads, from this repository's own CI |
| V Test-first evidence | PASS | 7 planted fixtures |
| VI Honest measurement | PASS | missing and stale results never shown as pass |
| VII Provenance and privacy | PASS | originals unchanged; paths and captured output stripped |

## Project Structure

```text
specs/1174-mg-1174-test-to-requirement-mapping-file-and-junit/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/trace.md
└── tasks.md

manual/trace/test-map.tsv
manual/trace/run.txt
manual/_env/docs.py                (adds fetch-results and trace steps)
manual/_env/fixtures/trace/{unknown-key/, unmapped-test/, unknown-id/, duplicate-line/, missing-result/, stale-result/, mismatch/}
.github/workflows/docs-ci.yml      (adds the fetch-results step before build)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/trace.md](contracts/trace.md),
[quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
