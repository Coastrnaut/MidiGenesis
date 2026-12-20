# Implementation Plan: Musical, DAW and cost baselines

**Branch**: `round8/mg-1005-1010-census` | **Date**: 2026-12-09 (updated 2026-12-20 for the AC04 residuals) | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1010-mg-1010-musical-daw-cost-baselines/spec.md`

## Summary

Round 8 F06-b, staged. Now (R8F06-AC04): a musical baseline on development input.

1. `mg_repo_check musical-baseline --cases cases.tsv --dumps DIR --identity FILE --out DIR` reads the committed case
   table and, per case, the event dump `DIR/<case>.json` written by the independent SMF oracle (`mg_oracle_smf --dump`,
   MG-861). It measures the first tempo (meta 0x51 at tick 0), tempo change count, pitched and drum note-on counts,
   in-scale fraction against the requested key and out-of-scale pitch classes, and writes
   `musical_baseline.tsv` (`mg.musical_baseline/1`). It never reads the project file, plan, key-signature (0x59) or
   text events.
2. `tests/governance/r8/musical_baseline.cmake` generates the five cases offline (`midigenesis generate --preset P
   --seed 2026 --tempo T --key K --out`), dumps each with the oracle, writes the build identity (`--version --json`
   and binary SHA-256, as MG-1009) and calls the check; MODE=test also reruns for byte identity and verifies the
   committed `status.tsv` (AC04 measured, AC05/AC06 `not evaluated` with reasons).
3. Update 2026-12-20 (spec Clarifications, session 2026-12-20; full review RR15-0001, CX012-0159): the case table
   becomes `mg.musical_cases/2` with `meter` and `form` columns (`/1` still read), a sixth case `odd_meter` (pop, 104,
   C:major, 7/8, `intro:4,verse:8,chorus:8,outro:4`) is added, and the driver passes `--meter`/`--form` when a column
   is not `-`. The record becomes `mg.musical_baseline/2` with requested/measured meter, meter changes, measured bars,
   requested/measured sections (`label:bars:pitched-notes`), sections_match and roles before `status`. Bar positions
   come from ticks and time-signature events (meta 0x58); markers (0x06) and track names (0x03) are read only as labels.
   status.tsv gains `R8F06-AC04-modulation not evaluated (generate has no modulation request: one --key)`.
4. AC05 (DAW, owner session after the paid window) and AC06 (cost, after X06) get no tooling here: their record fields
   are named in the spec and the status file says `not evaluated`.

## Technical Context

**Language/Version**: C++20; CMake 3.25+ scripts.
**Primary Dependencies**: mg_repo_check helpers (`readJson`/`mg::Json`, `Reporter`, `TempTree`, `runCaptured`);
`midigenesis` and `mg_oracle_smf` for the driver.
**Storage**: committed `tests/governance/r8/musical_baseline/{cases.tsv,status.tsv}`; outputs in the build tree.
**Testing**: `governance.r8_musical_baseline_selftest` (planted dumps built in C++),
`governance.r8_musical_baseline` (six real cases, offline).
**Target Platform**: Windows x64 primary; portable.
**Project Type**: repository tooling.
**Performance Goals**: six offline generations, well under a minute; no timing recorded.
**Constraints**: offline; no provider call, no DAW host, no real_validation, no RC1 or holdout read; no quality
score; no Python; Qt-free.
**Scale/Scope**: six cases of a few thousand notes.

## Constitution Check

| Principle | Status |
|-----------|--------|
| Qt-free core | Pass: only mg_repo_check (Qt-free) and a CMake script change. |
| Offline default | Pass: generation offline; no network code. |
| C++/CMake tooling, no new Python | Pass. |
| No fabricated listening or human evidence | Pass: listener scope `not auditioned`; AC05 not simulated. |
| Spend and holdout rules | Pass: AC06 deferred; no RC1 spend, attempts or holdout read. |
| Tests with negatives | Pass: planted off-scale, drums, no tempo, no pitched notes, bad mode, unreadable dump, duplicate case; 2026-12-20: 3/4 markers matching and not matching, no time signature or markers, meter change, bad meter, bad form, v1 table. |

Post-design re-check: unchanged (Pass).

## Project Structure

### Documentation (this feature)

```text
specs/1010-mg-1010-musical-daw-cost-baselines/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/musical-baseline-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/musical_baseline.cpp                 # musical-baseline command and self-test
tests/governance/repo_structure/musical_baseline.cmake       # generate, dump, measure, status check
tests/governance/repo_structure/musical_baseline/cases.tsv   # six cases (mg.musical_cases/2)
tests/governance/repo_structure/musical_baseline/status.tsv  # AC04 measured, modulation/AC05/AC06 not evaluated
# (the tests/governance/r8/ paths of the first plan were moved to tests/governance/repo_structure/ by a later cleanup)
tests/repo_check/batches/r8-g2.cmake               # append registrations (S1 append-only)
tests/repo_check/parity/r8-g2.json                 # append parity entry
```

**Structure Decision**: the measurement is a C++ check (testable with planted dumps); the CMake driver only runs the
binaries, so the measurement never depends on the generator's own reporting.

## Complexity Tracking

None.
