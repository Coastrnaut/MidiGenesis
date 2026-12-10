# Implementation Plan: Kit attempt lineage, integrity, fidelity checker and replay (MG-1044)

**Branch**: `round8/mg-1042-1110-expkit` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1044-mg-1044-kit-attempt-lineage/spec.md`

## Summary

Add KIT-03 to `mg_evidence` in `tools/evidence/kit/records/`: the attempt record (lineage, closed status, typed
`refusal_code`, S-8/S9 fidelity fields), and the commands `kit lineage`, `kit verify` (run folder or any
`index.csv`, FB-015), `kit sanitize`, `kit recover`, `kit curate`, `kit replay` and `kit fidelity` (rules-file checker
over M1-M8). Two implementation slices (Clarifications): a = US1-US6, b = US7-US8. Pipelined: implement after MG-1043.

## Technical Context

**Language/Version**: C++20, standard library only.

**Primary Dependencies**: mg_evidence_lib (`mg::Json`, canonjson `dumps`/`parseJson`, sha256, durable write and
journal append (journal.h, MG-1025 helpers), `secretLike` (secret.h) for redaction, `run.cpp`'s pause hooks for kill
tests); mg_core SMF reader for the canonical MIDI parse; MG-1043 (`attempts.jsonl`, plan, `mg.kit.order/1`, spy).

**Storage**: the MG-1043 run folder (`attempts.jsonl`, `index.csv`, `artifacts/`); outputs only where named.

**Testing**: CTest `cmake -P` driver `tests/evidence/kit/records.cmake` with planted record families under
`tests/evidence/kit/records/` (each with a hand-written `expected.json`); labels `evidence`.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: CLI tool commands (research tooling).

**Performance Goals**: none.

**Constraints**: Qt-free, network-free; reads inputs only; registered-run checks (runner_checks, freeze,
build_record) unchanged until X06; bench route untouched.

**Scale/Scope**: about 1,600 lines of C++ in 7 files, about 70 planted records.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | standard C++, existing presets | pass |
| II Offline, deterministic | no provider call; replay through the spy; canonical JSON | pass |
| III Modular, safe | rules are data; no second state machine (reuses journal and MG-1043 run) | pass |
| IV MIDI correctness | integrity re-parses MIDI with the core reader | pass |
| V Test-first evidence | expected verdicts hand-written from research tables | pass |
| VI Honest quality | failures never drop cells; `not_checked` never a pass; curated labelled not unbiased | pass |
| VII Privacy | sanitized view by allow-list; redaction; raw path not published | pass |

Post-design re-check: pass.

## Project Structure

```text
specs/1044-mg-1044-kit-attempt-lineage/  plan.md, research.md, data-model.md, quickstart.md, contracts/cli.md, tasks.md

tools/evidence/kit/records/record.h/.cpp      attempt record schema, closed status set, refusal-code rules, reader
tools/evidence/kit/records/lineage.cpp        kit lineage
tools/evidence/kit/records/integrity.cpp      kit verify (run folder, index.csv), kit recover
tools/evidence/kit/records/sanitize.cpp       kit sanitize, kit curate
tools/evidence/kit/records/replay.cpp         kit replay
tools/evidence/kit/records/fidelity.cpp       kit fidelity (rules file, manifest, pins, wire log)
resources/kit/fidelity-rules-dev.json         dev rules file (M1-M8, both designs) with <P06> values as planted hashes
tests/evidence/kit/records.cmake              driver; modes lineage, verify, sanitize, recover, curate, replay,
                                              fidelity_s8, fidelity_s9, fidelity_codes, refusal, request_hash, seed_swap
tests/evidence/kit/records/<family>/          planted records + expected.json per family
```

**Structure Decision**: one folder owned by MG-1044 (`tools/evidence/kit/records`); the existing
`tools/evidence/lineage.*` (bundle provenance) is unrelated and untouched; internal names are prefixed `kitrec`.

## Test plan

| Test | Covers |
|---|---|
| `evidence.r8_kit_rec_lineage` | FR-001, SC-001, US8-7 |
| `evidence.r8_kit_rec_verify` | FR-004, SC-002 |
| `evidence.r8_kit_rec_sanitize` | FR-005, SC-003 |
| `evidence.r8_kit_rec_recover` | FR-006, SC-004 |
| `evidence.r8_kit_rec_curate` | FR-007, SC-005 |
| `evidence.r8_kit_rec_replay` | FR-008, SC-006 |
| `evidence.r8_kit_rec_fidelity_s8` | FR-009, FR-010, FR-014, SC-007 (rev10 ten rows) |
| `evidence.r8_kit_rec_fidelity_s9` | FR-010, FR-011, SC-007 (S9-5 table, S9-13 codes) |
| `evidence.r8_kit_rec_seed_request` | FR-012, FR-013, SC-008 |
| `evidence.r8_kit_rec_refusal` | FR-002, FR-003, SC-009 (nine tests; test 9 runs the existing bench tests by name) |

## Complexity Tracking

None. The size (about 7 h) is handled by the two slices of the Clarifications.
