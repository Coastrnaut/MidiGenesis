# Implementation Plan: Reproduction labels

**Branch**: `round8/specs` (spec folder `specs/1162-mg-1162-reproduction-labels`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1162-mg-1162-reproduction-labels/spec.md`

## Summary

Add a leg-labelling step to `mg_evidence reproduce` (MG-954): `mg_evidence reproduce label` reads one leg input (host
record, build record, inputs, log) and, when the leg ran, the MG-954 track document
(`midigenesis.r7.reproduce_track.v1`, per-entry labels), and writes one leg record (`mg.reproduce_leg/1`) with exactly
one origin label, exactly one outcome label and every RP-222 field (FR-008, FR-011..FR-015). Origin and outcome are
derived by fixed rules; a patched build is detected from the build record against `git rev-parse <source_sha>^{tree}`
and always gives `patched`/`unavailable`. An optional `--claim-origin` refuses a claim the rules do not give (story 2).
`label_conflict` compares the emitted origin with research's protocol leg map (a data file passed with `--protocol`,
never hard-coded). New CTest `evidence.reproduce_labels` runs planted legs only.

## Technical Context

**Language/Version**: C++20 in `mg_evidence` (Qt-free; mg_core JSON)

**Primary Dependencies**: `tools/evidence/reproduce_track.{h,cpp}` (per-entry labels), `runGit` (as in `build_record.cpp`), canonical JSON writer (`canonjson.h`), sha256 helpers

**Storage**: reads leg input JSON, track JSON, protocol TSV; writes one leg record JSON to `--out` (refuses to overwrite an existing file)

**Testing**: CTest `evidence.reproduce_labels` (`cmake -P tests/evidence/reproduce_labels.cmake`) over planted legs under `tests/evidence/reproduce_labels/`, label `evidence`

**Target Platform**: Windows x64 of record; Linux and macOS (the legs run there)

**Project Type**: evidence command-line tool

**Performance Goals**: under 1 s per leg

**Constraints**: never writes over a run of record or the holdout, never reads `out/r6-holdout`, never touches the frozen bin-root, no network; the MG-1094 matrix is not an input; the MG-954 report and track doc are not changed

**Scale/Scope**: one new subcommand file, one schema file, one test with about 16 planted legs

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20 in `mg_evidence`; portable on all three platforms (legs run there) |
| II Deterministic | PASS | labels are pure functions of the inputs; canonical JSON output |
| III Safe integrations | PASS | no provider, no network |
| IV MIDI correctness | N/A | per-entry MIDI comparisons stay MG-954's |
| V Test-first evidence | PASS | planted patched/forced-same-commit and tolerance-never-exact cases must fail without the rules |
| VI Honest claims | PASS | the purpose: labels cannot overstate independence or sameness |
| VII Provenance | PASS | SHA, manifest hash, OS, toolchain, log hash on every record |

## Project Structure

### Documentation (this feature)

```text
specs/1162-mg-1162-reproduction-labels/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/reproduce-label.md
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/reproduce_label.{h,cpp}   # rules, leg record writer, `reproduce label` subcommand
tools/evidence/reproduce.cpp             # dispatch of the `label` subcommand
docs/cli/schema/evidence-reproduce-leg.schema.json
tests/evidence/reproduce_labels.cmake, tests/evidence/reproduce_labels/ (planted legs, protocol.tsv, expected records)
tests/evidence/CMakeLists.txt            # registers evidence.reproduce_labels
```

**Structure Decision**: a subcommand beside `reproduce --track`, reading its track document, so the per-entry verdicts
have one source (MG-954) and the leg layer only labels.

## Phase 0 and Phase 1 outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/reproduce-label.md](contracts/reproduce-label.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
