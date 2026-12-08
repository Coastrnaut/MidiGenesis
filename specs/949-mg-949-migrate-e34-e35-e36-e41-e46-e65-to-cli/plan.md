# Implementation Plan: Migrate E34, E35, E36, E41, E46 and E65 to the CLI with equivalence proofs

**Branch**: `feat/mg-949-migration-wave8` | **Date**: 2026-12-08 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/949-mg-949-migrate-e34-e35-e36-e41-e46-e65-to-cli/spec.md`

## Summary

Six near-target entries (E34 156 lines, E35 173, E36 204, E41 154, E46 157, E65 128) become Python step lists over
the old studio calls (no call added or removed); each writes steps.json (shared design D2) and calls
`mg_evidence entry analyze --entry Enn`. The C++ analyses (tools/evidence/entries/e34.cpp, e35.cpp, e36.cpp, e41.cpp,
e46.cpp, e65.cpp) rebuild the result and every run file byte for byte from the recorded replies, with small shared
helpers in m8common.h/.cpp (a new file beside m4common, so groups edit disjoint files). E35 and E41 use the mg_core
Wilson and rule-of-three functions (MG-900), E46 the mg_core median. E65's loop (probe, then preset x brief cells,
adherence only after a realisation) stays in the step list, which also writes the re-targeted brief files the calls
read. Equivalence per entry on P (the old test's simulated studio, through tests/r6/runner/entry_sim.py) and one bounded
S or D real dry run; records equivalence/e34.md ... e65.md. Work and commits go entry by entry in the order E34, E35,
E36, E41, E65, E46 so the group can be split at any entry boundary.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 step lists and harnesses

**Primary Dependencies**: M1 entry common code (entry.h, recorded.h, pyjson.h), m4common.h (Call, Reader, pyStr),
mg_core experiment_stats (wilson, ruleOfThree, median, pyRepr), MG-909 recording step, MG-907 `mg_evidence equiv`

**Storage**: run-folder files (steps.json, recorded/, the entry's run files)

**Testing**: CTest `research.r7_equiv_eNN` and `research.r7_equiv_eNN_failing_verdict` per entry
(tests/r6/eNN/test_eNN_entry.py, shared helpers in tests/r6/runner/entry_m8.py), `research.r6_eNN` (old tests on the
oracle export, load path only), oracle fixture `evidence.r7_oracle_m8`

**Target Platform**: Windows x64 runs of record; portable C++

**Project Type**: CLI tooling plus experiment scripts

**Performance Goals**: each equivalence test within its 1800 s CTest timeout under gate load

**Constraints**: byte-identical files; mg_evidence links Qt-free mg_core only; offline (mock arms only for E34, E36);
no registered statistic; no registered seed; never the holdout or its backup (searches prune out/r6-holdout first); the
E46 real check only on the smoke grid; no attribution lines or home paths committed; no edit of registration files

**Scale/Scope**: six step lists of 50-120 lines; six C++ analyses of about 250-450 lines; six harnesses

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains (Windows of record) | pass: Windows runs; portable C++, if constexpr for platform constants |
| II Local-first, offline, deterministic core | pass: no network, mock arms only, no randomness in these analyses |
| III Modular engines, safe integrations | pass: mg_evidence links Qt-free mg_core only |
| IV Verified MIDI correctness | pass: no MIDI logic moves (E65 only passes files to the studio) |
| V Test-first, evidence-backed | pass: P and S/D equivalence, failure paths, refusals, overrides, describe census, failing-verdict guards |
| VI Honest quality | pass: S estimates never written into reports; timings of real runs never compared as values |
| VII Provenance, privacy, licence | pass: counterexample paths shortened as before; no user paths |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/949-mg-949-migrate-e34-e35-e36-e41-e46-e65-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entries-m8.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/m8common.h, m8common.cpp      # new shared helpers of this group
tools/evidence/entries/e34.cpp e35.cpp e36.cpp e41.cpp e46.cpp e65.cpp   # new
tools/evidence/entries/entry.h, entry.cpp            # one declaration and one registration line each
tools/evidence/CMakeLists.txt                        # adds the sources
scripts/experiments/e34|e35|e36|e41|e46|e65/analysis.py   # step lists
tests/evidence/entries/m8/CMakeLists.txt             # oracle export and test registration (included from entries/)
tests/r6/runner/entry_m8.py                          # shared harness helpers (allow-listed folder)
tests/r6/eNN/test_eNN_entry.py                       # one harness per entry (allow-listed folders)
tests/r6/eNN/test_eNN.py                             # load path only (B2)
tests/r6/end_user_paths/honesty-reasons.json         # one entry for the six harnesses
docs/lab/engineering/rounds/round7/equivalence/e34.md ... e65.md
```

**Structure Decision**: the M1-M4 layout; no new Python allow-list place (tests/r6/eNN/ and tests/r6/runner/ are
already listed in tools/repo_check/checks/no_python_tooling.cpp).

## Complexity Tracking

No constitution violation.
