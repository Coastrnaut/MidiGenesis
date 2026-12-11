# Implementation Plan: Entry retirements, kit-operation migration and the recovery invariant

**Branch**: `specs/r8-next` (spec folder `specs/1085-mg-1085-entry-retirements-kit-migration`) | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1085-mg-1085-entry-retirements-kit-migration/spec.md`

## Summary

Read MG-1015's crosswalk; for each id the retirement query allows, remove its live non-registration files and
registrations, and write `retired.tsv` with removed paths, sha256 and the historical commit, checked at that commit
(R1, R2). Register the six kit-operation entries as kit operations through MG-1043's registry with hand-copied parity
values (R3), then retire their entry form. Add a real kill-and-recover test for the E08 no-resend invariant on
`mg_evidence kit run` (R4).

## Technical Context

**Language/Version**: C++20 (`tools/evidence`), CMake 3.28 tests

**Primary Dependencies**: MG-1015 crosswalk and retirement query; MG-1016 invariant tests; MG-1043 operation registry; MG-1044 journal pause hooks and `kit recover`; MG-1046 promotion; MG-1082 census; MG-1195 path map (for moved equivalence records)

**Storage**: `tests/evidence/entries/crosswalk/retired.tsv`; operation fixtures under `tests/evidence/kit/ops/`

**Testing**: `evidence.r8_retired_history`, `evidence.r8_retired_history_selftest`, `evidence.r8_kitop_<op>` parity and negatives, `evidence.r8_recovery_no_resend`; `evidence.r8_crosswalk` still passes; `mg_ledger registration-unchanged`

**Target Platform**: Windows x64 of record; Linux and macOS CI (kill uses the platform process seam)

**Project Type**: evidence-tool cleanup and kit migration

**Performance Goals**: recovery test under 60 s

**Constraints**: offline; loopback stand-in only; no registered run, provider call or `out/` read; frozen records, registration paths, holdout, `.autonomy/`, gated specs untouched; S8 last writer

**Scale/Scope**: up to 15 retirements (as approved), 6 operations, 1 recovery test

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| II Offline, deterministic | PASS | offline tests, loopback stand-in, no provider |
| III Safe integrations | PASS | no-resend rule tested with a real kill |
| V Test-first evidence | PASS | parity, negatives and mutation run before removal |
| VII Provenance | PASS | removed bytes verified at the frozen commit; frozen records untouched |

## Project Structure

```text
specs/1085-mg-1085-entry-retirements-kit-migration/ (plan, research, data-model, quickstart, contracts/retirement.md, tasks)
tests/evidence/entries/crosswalk/retired.tsv            (new)
tools/evidence/retired_history.cpp                      (new check)
tools/evidence/experiments.cpp                          (registry readers join retired.tsv)
tools/evidence/kit/ops/{e03,e07,e26,e32,e59,e65}*.cpp   (operations)
tests/evidence/kit/ops/, tests/evidence/recovery/       (tests)
scripts/experiments/eNN/, tools/evidence/entries/eNN.cpp, tests/r6/eNN/  (removed for retired ids, non-registration files only)
```

**Structure Decision**: retirement data beside the crosswalk; operations in the kit tree.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/retirement.md](contracts/retirement.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
