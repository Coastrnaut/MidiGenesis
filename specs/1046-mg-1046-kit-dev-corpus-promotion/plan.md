# Implementation Plan: Kit dev corpus, regression check and promotion record (MG-1046)

**Branch**: `round8/mg-1042-1110-expkit` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

KIT-06 in `mg_evidence`: the versioned dev corpus `kit-dev` v1 (12 synthetic briefs, 8 dev and 4 withheld), corpus
loading and diff, `kit regress` with two independent event diagnostics, `kit promote` writing write-once
`mg.kit.promotion/1` records with evidence-level rules, and `kit report` grouped by corpus version. Pipelined:
implement after MG-1045.

## Technical Context

**Language/Version**: C++20, standard library only.

**Primary Dependencies**: MG-1042 definition loader (corpus reference, `purpose`), MG-1043 `kit plan`/`kit run` and
the operation table (test-only `planted_boundary/1`), MG-1044 records (attempt ids, sha256), MG-1045 `kit check`
and packet key; mg_core `readSmf` for the diagnostics.

**Storage**: `resources/kit/corpus/kit-dev-v1.json`, `resources/kit/corpus-exclusions.json`; records where named.

**Testing**: `tests/evidence/kit/promote.cmake`; planted v2 corpus and planted records under
`tests/evidence/kit/promote/`.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: CLI tool commands plus data files.

**Performance Goals**: a 12-brief baseline run under 60 s in Release on the dev machine.

**Constraints**: offline, deterministic; `planted_boundary/1` compiled only into the test operation table; no score
field anywhere.

**Scale/Scope**: about 900 lines of C++ in 4 files; 2 data files; about 25 fixtures.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | standard C++ | pass |
| II Offline, deterministic | spy transport, fixed seeds, sha256 corpus | pass |
| III Modular, safe | F19 lifecycle stays in MG-1069; records write-once | pass |
| IV MIDI correctness | diagnostics from note tuples | pass |
| V Test-first evidence | planted defects and corpora | pass |
| VI Honest quality | no universal score; evidence level limits claims | pass |
| VII Privacy, no imitation | synthetic briefs; exclusion list | pass |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/kit/promote/corpus.cpp     load, validate, diff (mg.kit.corpus/1, mg.kit.corpus_change/1)
tools/evidence/kit/promote/regress.cpp    kit regress (diagnostics, comparability)
tools/evidence/kit/promote/promote.cpp    kit promote (record rules, write-once, base check)
tools/evidence/kit/promote/report.cpp     kit report (group by corpus version)
resources/kit/corpus/kit-dev-v1.json      12 synthetic briefs, splits
resources/kit/corpus-exclusions.json      exclusion names
tests/evidence/kit/promote.cmake          modes corpus, determinism, regress, promote, drift
tests/evidence/kit/promote/               v2 corpus, planted records, expected.json
```

**Structure Decision**: `tools/evidence/kit/promote` and the dev corpus under `resources`, as the plan entry names.

## Test plan

| Test | Covers |
|---|---|
| `evidence.r8_kit_prom_corpus` | FR-001, FR-002, edge cases |
| `evidence.r8_kit_prom_determinism` | FR-003, SC-001 |
| `evidence.r8_kit_prom_regress` | FR-004, FR-005, FR-013, SC-002 |
| `evidence.r8_kit_prom_record` | FR-006, FR-007, FR-011, SC-003 |
| `evidence.r8_kit_prom_drift` | FR-008, FR-009, FR-010, SC-004 |

All pass on exit status only.

## Complexity Tracking

None.

## Implementation notes and divergences (implement step)

- **MG-1069 seam (T018).** A promotion record's id is the sha256 of its written bytes; `kit promote` writes
  `<sha256>.json` once (temporary name, then rename; the same bytes again is a no-op, other bytes under the name are
  `record_exists`). This feature makes no lifecycle write: no status, no index and no promotion state outside the record
  files. F19/MG-1069 reads records by id and owns every lifecycle change; `supersedes` only names an earlier record id.
- **Corpus in `kit plan`.** `definition/1` is a closed schema with no corpus or purpose field (MG-1042), so a corpus
  enters through `kit plan --corpus FILE [--split dev|withheld] [--purpose development|tuning|evaluation]
  [--exclusions FILE]`, the alternative to `--briefs`. The definition's `brief_set {id, version}` must be the corpus id
  and version (else `corpus_unknown`, exit 7, checked before catalog validation); the brief-set catalog row's sha256 is
  the corpus sha256; only the chosen split is planned and the plan records `corpus {id, version, sha256, split,
  purpose}`. "A tuning definition naming withheld" is therefore `--split withheld` with a purpose other than evaluation
  (`withheld_tuning`, exit 7).
- **Baseline operation.** The dev corpus needs a native operation that reads a brief's section plan, so the shipped
  registry gains `section_sketch/1` (route none): a deterministic melody and drums sketch, every melody note inside its
  bar and every drum hit on a beat. `planted_boundary/1` wraps it with the two research R4 defects. It is registered
  only by the test executable `mg_evidence_kit_planted` (`registerTestOperation` before `runCli`) instead of a compile
  flag, so the shipped `mg_evidence` binary and its catalog never contain it (checked in the regress mode).
- **Two arms.** `definition/1` requires 2-16 arms, so the test definitions run two identical arms (`a`, `b`). The
  determinism mode has 24 units (8 dev briefs x 3 seeds) and 48 attempts; regress counts are per arm and per attempt (72 per
  diagnostic and arm = 24 sections x 3 seeds, over 24 attempts per arm, all affected; arms never pooled, research
  rulings 2026-12-10 section 21); `kit report` counts planned units by pair_key (24 for v1, 30 for v2)
  and also lists planned attempts.
- **Extra refusals.** `corpus_split` (a brief in no split, two splits, or an unknown id in a split), `corpus_schema`,
  `corpus_other_id` (diff of two corpora) and `brief_params` (a sketch brief with missing or out-of-range params) are
  additions beyond the spec's list; all exit 7 except `brief_params`, which fails its attempt.
- **Hashing.** The corpus sha256 is over mg_evidence's compact canonical JSON (sorted keys, no white space, UTF-8);
  the committed v1 and v2 values were cross-checked with an independent `json.dumps(sort_keys=True,
  separators=(",", ":"))` computation during implement.
