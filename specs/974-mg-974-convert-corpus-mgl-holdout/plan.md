# Implementation Plan: Convert the corpus, MGL taxonomy, holdout and e13 harnesses to C++/CTest

**Branch**: `feat/mg-974-corpus-harnesses` (group HC; MG-975 moved to its own slot) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

MG-974 converts nine Python CTests (228 assertion sites) to Qt-free C++ test programs on the `mg_core_tests` runner,
each registered through the HA helper `mg_r7_converted_test()` (MG-966, contract
`specs/966-mg-966-harness-conversion-base/contracts/registration.md` on `feat/mg-966-969-harness-base`) and checked
against its old harness with the HA assertion map, mutation driver and property comparison. Subjects are run as
subprocesses through the HA `mgh::run` helper: `midigenesis_studio_core studio corpus ...` (MG-913), `python -I
scripts/experiments/corpus.py holdout unseal` (retained, T4), and the migrated E13 entry through the repository runner
(MG-947). The work comes in three waves, each converting only after its subject migrated:

1. **Wave G6** (after MG-913 on main): corpus loader, census, critique stored, the two taxonomy tests and the two
   holdout tests (7 CTests, 198 sites).
2. **Wave M7** (after MG-947 on main): research.r6_e13 and research.r6_e13_loader_parity (2 CTests, 30 sites).
3. Each wave lands as one commit per converted file family: replacement + evidence (map, mutation log, property
   snapshots) + deletion of the old harness + honesty-reasons.json + no-python-tooling list edits (FR-013).

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang where the Linux presets build tests); CMake >= 3.25
**Primary Dependencies**: HA `mg_test_harness` (subprocess, planted folders, test-only sha256 and JSON, `mgh::Report`);
no product library is linked (the subjects are executables run as subprocesses)
**Storage**: scratch folders under the build tree (`r6_holdout_standin/`, per-test work folders); evidence files under
`specs/974-mg-974-convert-corpus-mgl-holdout/evidence/`
**Testing**: the nine converted CTests, `governance.r7_test_oracle_allowlist`, `governance.r7_tests_no_holdout_names`,
the HA mutation driver (`-DMODE=run|map-lint|props-snapshot|props-compare`)
**Target Platform**: Windows x64 (record); the programs use only the HA helpers for processes and files
**Project Type**: test conversion
**Performance Goals**: each converted CTest within its existing TIMEOUT (300 s today) under a loaded parallel suite
**Constraints**: T1 (no include or link of `studio corpus`, E13 or mg_evidence code), T2 (properties equal to main after
the last `git merge main`; chore C31), T3 exact holdout rows, T4 subprocess rule, OK-line rule, no holdout access,
D/S/P inputs only, no provider calls, no product source change
**Scale/Scope**: 9 test sources plus 5 small test-only helpers (holdout stand-in, corpus fixture tree, stored-subset
builder, taxonomy fixture, E13 corpus fixture),
~2,000 lines of C++; deletes ~1,800 lines of Python

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain, CMake presets, no MinGW | pass |
| II Offline, deterministic core; mg_core Qt-free (untouched; tests link no product library) | pass |
| III Optional integrations (no provider; subprocesses are local binaries and git only) | pass |
| V Test-first, evidence-backed (assertion maps, mutation logs, property snapshots per file) | pass |
| VI Honest quality (OK line only on zero failures; skips stay skips) | pass |
| VII Provenance and privacy (stand-in holdout only; no holdout names; no user paths committed) | pass |
| Tooling is C++ and CMake (Python remains only for the retained unseal and the old side of the mutation run) | pass |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/974-mg-974-convert-corpus-mgl-holdout/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/ (converted-tests.md, subjects.md)
├── checklists/
└── evidence/ (written at implement: <stem>.assertion-map.md, <stem>.mutation-cases.txt, mutation logs,
    properties-main.txt, properties-branch.txt)
```

### Source Code (repository root)

```text
tests/r6/corpus/
├── corpus_fixture_tree.h/.cpp        # test-only MG-286-shaped fixture tree (port of make_tree), planted defects
├── corpus_loader_check.cpp           # governance.r6_corpus_loader
├── corpus_census_check.cpp           # governance.r6_corpus_census
└── critique_stored/stored_builder.h/.cpp, critique_stored_check.cpp   # governance.r6_critique_stored_corpus
tests/r6/mgl/taxonomy/
├── taxonomy_fixture.h/.cpp           # port of fixture.py (planted root, canary placement)
├── mine_diagnostics_check.cpp        # governance.r6_mgl_mine_diagnostics (+ --write mode)
└── mine_diagnostics_redaction_check.cpp
tests/r6/holdout/
├── holdout_standin.h/.cpp            # test-only port of standin.py (standin.py stays for e43/e63)
├── holdout_unsealed_check.cpp        # 25 exact rows
└── holdout_after_freeze_check.cpp    # 15 exact rows
tests/r6/e13/
├── e13_corpus_fixture.h/.cpp         # port of e13_fixture.py (synthetic corpus, EXPECTED constants)
├── e13_check.cpp                     # research.r6_e13
└── e13_loader_parity_check.cpp       # research.r6_e13_loader_parity
tests/r6/experiments.cmake, tests/governance/CMakeLists.txt   # registrations swap the command only
tests/r6/end_user_paths/honesty-reasons.json                   # python-checks keys removed with each file
tools/repo_check/checks/no_python_tooling.cpp                  # entries follow the deleted files (allowed folders stay
                                                               # while helpers remain)
```

**Structure Decision**: registrations stay in the files that hold them on main (tests/governance/CMakeLists.txt for
corpus and taxonomy, tests/r6/experiments.cmake for holdout and e13), so the T2 property text stays reviewable line by
line; only the COMMAND changes and an `mg_r7_converted_test()` call is added beside each `add_test`. The programs live
beside the old harnesses they replace. No new registration file is added.

## Drift against main (2026-12-08, re-check before implement)

- MG-913 (G6), MG-947 (M7) and MG-966 (HA) are on main: all four families are unblocked; the waves collapse into one
  implement pass on this branch (one replacement commit per family still holds).
- Helpers that stay (another importer on main): `stored_subset.py` (imported by scripts/experiments/e48/analysis.py),
  `e13_fixture.py` and `tests/r6/runner/entry_plant.py` (imported by MG-947's tests/r6/e13/test_e13_entry.py),
  `standin.py` (e43/e63), `tmpclean.py`. Only the nine old test files and the taxonomy `fixture.py` (no other importer)
  are deleted. The C++ stored-subset builder is still written (FR-008d); the Python one stays for E48.
- The recorded corpus (MG-286, MG-375, MG-642 sources) is absent on every checkout since 2026-12-07 (owner: regenerate):
  `governance.r6_corpus_census` and `governance.r6_critique_stored_corpus` skip on both sides today. Their baseline
  case is the skip on both sides; their bodies are compared on mirrored planted roots (synthetic sources), where old
  and new both fail on the recorded constants; a body that cannot reach the old side is logged with its reason.
- The E13 old side: M7 (B2) points research.r6_e13 and research.r6_e13_loader_parity at the pre-migration analysis in
  the oracle export (fixture `r7_oracle_wave7`, ENVIRONMENT MG_R7_ORACLE, tests/evidence/entries/m7/CMakeLists.txt).
  Those properties stay attached to the same names (T2); the converted programs run the migrated entry (step script
  plus `mg_evidence entry analyze --entry E13`) through the runner and ignore MG_R7_ORACLE.
- No HB planted-root helper (MG-970) exists on main: the E13 planted root is a test-local planter
  (tests/r6/e13/e13_root.h/.cpp) that writes the real entry and Index row and freezes it with
  `python -I scripts/experiments/freeze.py` as a subprocess (retained Python, T4).
- `governance.r7_corpus_single_reader` (tests/governance/r7/corpus_single_reader_test.cmake) allow-lists the files
  that name the source list: the new C++ sources that apply the skip rule or plant the E13 sources list are added to
  it in the same commit (and the deleted Python files removed), or the check fails.
- The single-reader assertions of the loader and critique tests run that cmake -P script as a subprocess on the
  repository and on the planted root (its `FAIL <file>` lines are the violation list).

## Dependencies and ordering

| Family | Waits on | Why |
|---|---|---|
| corpus loader, census, critique stored | MG-913 (G6) on main | subject is `studio corpus census/read/attributes` |
| taxonomy (2) | MG-913 (G6) on main | subject is `studio corpus taxonomy`; not M3 (E44) |
| holdout (2) | MG-913 (G6) on main | verify is `studio corpus holdout-verify`; unseal stays corpus.py |
| e13 (2) | MG-947 (M7) on main | subject is the migrated E13; old side is M7's re-pointed tests (B2) |
| all | MG-966 (HA) on branch | registration helper, harness helpers, driver, checks |
| e13 planted root | MG-970 (HB) helper if it covers an entry root | otherwise a test-local planter (research R4) |

Specify..analyze and the C++ sources can be written now on dev fixtures (schedule rule 2); a family's replacement,
evidence and deletion commit waits for its row above.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Test-only ports of standin.py, fixture.py, e13_fixture.py, make_tree, stored_subset.py | C++ tests need the same planted inputs; T1 forbids building them through the subject | Calling the Python helpers would leave the conversion Python-dependent and keep in-process imports |
| Subprocess subjects instead of linking `studio corpus` code | T1: a test linking the code it checks is a round trip | Linking mg_core corpus code would be faster but breaks oracle independence |
