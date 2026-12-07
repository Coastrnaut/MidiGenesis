# Implementation Plan: Migrate E42 and E47 to the CLI with equivalence proofs

**Branch**: `feat/mg-940-941-migration-wave4` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/941-mg-941-migrate-e42-e47-to-cli/spec.md`

## Summary

E42 (189 lines) and E47 (210) become Python step lists over the old studio calls (no call added); each writes
steps.json (shared design D2) and calls `mg_evidence entry analyze --entry Exx`. The C++ analyses (e42.cpp, e47.cpp in
tools/evidence/entries) rebuild every run file byte for byte: E42 reads the listed plan files and runs the mg_core
plan-fields core (MG-928) and the cluster bootstrap; E47 reads the recorded counterfactual results and runs the mg_core
Wilcoxon, sign test, Hodges-Lehmann, Wilson and exact binomial functions and writes raw.json. Equivalence on E42 class I
(parse records) plus P (planted replies) and E47 D plus P planted roots; reports equivalence/e42.md, e47.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 step lists
**Primary Dependencies**: M1 entry common code, mg_core experiment_stats (clusterBootstrapCi, mean, wilcoxonSignedRank,
signTest, hodgesLehmann, wilson, binomialExact), mg_core analysis plan_fields (planFields, compare), the C13 raw table
writer (ported in entry.cpp if MG-904 has not ported it), MG-909 recording step, MG-907 `mg_evidence equiv`
**Storage**: run-folder files
**Testing**: CTest `research.r7_equiv_e42|e47` and their `_failing_verdict` guards (shared M4 test program, MG-940
W8); `research.r6_e42|e47` (old tests, load path only)
**Target Platform**: Windows x64 runs of record; portable C++
**Project Type**: CLI tooling plus experiment scripts
**Performance Goals**: each bounded equivalence run within 900 s
**Constraints**: byte-identical files; Qt-free; offline (E42 uses only the mock provider); no registered statistic;
never the holdout or its backup (searches prune out/r6-holdout first); no attribution lines or home paths committed
**Scale/Scope**: two step lists of about 80-115 lines; e42.cpp ~300, e47.cpp ~300 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic core | pass: seeded bootstrap, mock provider only, no network |
| III Modular, safe integrations | pass: mg_evidence links Qt-free mg_core |
| IV Verified MIDI correctness | pass: no MIDI logic moves |
| V Test-first, evidence-backed | pass: pinned, refusal, override, key-presence, raise-class, failing-verdict, equivalence tests |
| VI Honest quality | pass: class I compares parse records only; mock rows never a model result |
| VII Provenance/licence | pass |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/941-mg-941-migrate-e42-e47-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entries-e42-e47.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e42.cpp, e47.cpp   # new
tools/evidence/entries/entry.cpp          # one registration line each (raw-table writer here if not on main)
tools/evidence/CMakeLists.txt             # adds the sources
scripts/experiments/e42/analysis.py, e47/analysis.py   # step lists
tests/evidence/entries/m4/                # shared with MG-940
tests/r6/e42, e47 test files              # load path only
docs/lab/engineering/rounds/round7/equivalence/e42.md, e47.md
```

**Structure Decision**: as MG-940 research W8.

## Complexity Tracking

No constitution violation.
