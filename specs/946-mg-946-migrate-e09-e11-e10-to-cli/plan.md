# Implementation Plan: Migrate E09, E11 and E10 to the CLI with equivalence proofs

**Branch**: `feat/mg-945-946-migration-wave6` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/946-mg-946-migrate-e09-e11-e10-to-cli/spec.md`

## Summary

E09 (141 lines), E11 (182) and E10 (242) become Python step lists over the old calls; each writes steps.json (shared
design D2) and calls `mg_evidence entry analyze --entry E09|E11|E10`. The C++ entries (e09.cpp, e11.cpp, e10.cpp in
tools/evidence/entries) own the constants, E11's pool list, E10's campaign configurations (`entry step --entry E10
--step campaigns`) and every tally and statistic (mg_core icc1, kendallTauB, wilcoxonSignedRank, hodgesLehmann,
mcnemarExact, the C13 raw table). E11 is ported only on a revision that contains chores C28 (pool form of `studio lab
rank`) and C29 (missing objectives key is a runner failure). Equivalence on S (E09, E11), D (E10) and P planted roots;
reports equivalence/e09.md, e11.md and e10.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 step lists
**Primary Dependencies**: M1 entry common code (tools/evidence/entries/entry.*, recorded.*, pyjson.*), mg_core
experiment_stats (icc1, kendallTauB, wilcoxonSignedRank, hodgesLehmann, mcnemarExact; raw-table rows per D4), MG-909
recording step, MG-907 `mg_evidence equiv`, chores C28 and C29 (E11 only)
**Storage**: run-folder files
**Testing**: CTest `research.r7_equiv_e09|e11|e10` and their `_failing_verdict` guards (shared M6 test program with
MG-945); `research.r6_e09|e11|e10` (old tests, load path only)
**Target Platform**: Windows x64 runs of record; portable C++ (no `_WIN32` outside seams)
**Project Type**: CLI tooling plus experiment scripts
**Performance Goals**: each bounded equivalence run within 900 s (ctest `--timeout 900`)
**Constraints**: byte-identical files; Qt-free; offline, no provider or paid call; no registered inputs; never the
holdout or its backup (searches prune out/r6-holdout first); E11 never opens prompt_attributes.json; no attribution
lines or home paths in committed files
**Scale/Scope**: three step lists of about 60-110 lines; e09.cpp ~250, e11.cpp ~300, e10.cpp ~350 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass: MSVC/CMake presets, no MinGW |
| II Offline, deterministic core | pass: seeded bootstrap generators, no network, no provider |
| III Modular, safe integrations | pass: mg_evidence links mg_core only; mg_core stays Qt-free (no core change planned) |
| IV Verified MIDI correctness | pass: no SMF logic moves; E10 best.mid files stay legacy-written |
| V Test-first, evidence-backed | pass: pinned, refusal, override, key-presence, raise-class, failing-verdict and equivalence tests |
| VI Honest quality | pass: S/D estimates never reported; composite labelled a guard, not quality |
| VII Provenance/licence | pass: no copied music; MIT kept |

Post-design re-check: pass (no new dependency).

## Project Structure

### Documentation (this feature)

```text
specs/946-mg-946-migrate-e09-e11-e10-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entries-e09-e11-e10.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/e09.cpp, e11.cpp, e10.cpp     # new
tools/evidence/entries/entry.cpp                     # one registration line each
tools/evidence/CMakeLists.txt                        # adds the sources
scripts/experiments/e09/analysis.py, e11/analysis.py, e10/analysis.py   # step lists
tests/evidence/entries/m6/                           # shared with MG-945 (program sections, fixtures, shims, equiv.cmake)
tests/r6/e09, e11, e10 test files                    # load path only
docs/lab/engineering/rounds/round7/equivalence/e09.md, e11.md, e10.md
```

**Structure Decision**: the M6 test folder from MG-945 research Y8 (one program `test_m6_entries.cpp`, one
`equiv.cmake`, shims/ and fixtures/ per entry); E09, E11 and E10 add their own sections and fixture folders.

## Complexity Tracking

No constitution violation.
