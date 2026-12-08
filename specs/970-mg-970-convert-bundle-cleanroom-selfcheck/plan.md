# Implementation Plan: Convert the bundle, clean-room, self-check and reproduce harnesses to C++/CTest

**Branch**: `feat/mg-970-973-evidence-harnesses` (group HB) | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)

## Summary

MG-970 converts the nine Python harness files of tests/r6/pipeline/{bundle,cleanroom,selfcheck,reproduce} (twelve
CTests, 100 assertion sites) to C++ test programs on the `mg_core_tests` runner that run `mg_evidence` as a subprocess,
and builds the HB shared test code that MG-971..MG-973 reuse.

1. **HB shared test code** `tests/r6/hb/` (product-free, links only `mg_test_harness` from MG-966):
   `hb_pipeline_root.{h,cpp}` builds a planted pipeline root the way pipeline_plant.py and runner/plant.py do (entries
   subset of fixtures/entries.md, the fixture analyses, the slot binaries copied under bin/release with their planted
   evidence-build record, the registry, a scratch git), freezing it with the `mg_evidence freeze write` subprocess as
   setup; `hb_evidence.{h,cpp}` runs `mg_evidence <args> --root <root>` and parses its JSON stdout with the HA test-only
   JSON reader; `hb_zip.{h,cpp}` is a test-only reader of stored zip entries (names, dates, method, external attributes,
   UTF-8 flag, bytes) for the canonical-bundle assertions. Contract: [contracts/hb-common.md](contracts/hb-common.md).
2. **Converted programs** (one per old file; [contracts/converted-tests.md](contracts/converted-tests.md)):
   `tests/r6/pipeline/bundle/{bundle_canonical,bundle_verify,bundle_volatile_split}.cpp`,
   `tests/r6/pipeline/cleanroom/{cleanroom_compare,cleanroom_planted_diff}.cpp`,
   `tests/r6/pipeline/selfcheck/{selfcheck_planted,selfcheck_postflight,selfcheck_preflight}.cpp`,
   `tests/r6/pipeline/reproduce/reproduce.cpp` (mode argument rebuilds|planted_difference|timing_tolerated|wrong_build).
3. **Registrations** stay in tests/r6/experiments.cmake at the same place and inside the same `Python3_FOUND` block:
   `mg_r7_converted_test(...)` per program (subject `mg_evidence` subcommand, `ALLOW_INCLUDES` = tests/harness and
   tests/r6/hb headers, `ALLOW_LINKS` = `hb_test_support`, the product-free HB static library; nothing else beyond `mg_test_harness`), then the unchanged `add_test` name and
   `set_tests_properties` text with the command switched to `$<TARGET_FILE:mg_core_tests> <program> --mg-evidence
   $<TARGET_FILE:mg_evidence> --midigenesis ... --studio-core ... [--python ${Python3_EXECUTABLE}]`.
4. **Proof per file** in `specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/`: assertion map
   (`map-<file>.md`), mutation case file and log (`mutation-<area>.cases` / `.log`), property snapshots
   (`props-main.txt`, `props-branch.txt`), fixture sha256 list (`fixtures-sha256.txt`, before and after).
5. **Removal**: each old `test_*.py` is deleted in the commit that adds its program and proof; `cleanroom_common.py` is
   deleted with the last clean-room file; `selfcheck_common.py` stays (tests/evidence/registry/oracle.py imports it);
   `pipeline_plant.py`, `tmpclean.py` stay for MG-971/MG-972 and the entry tests; `test_reproduce.py` stays until
   MG-971 converts test_release.py (its last importer). honesty-reasons.json gains the new program names and loses the
   deleted file names.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang Linux presets); CMake >= 3.25 for registration
**Primary Dependencies**: MG-966 `mg_test_harness` (subprocess, planted folders, sha256, test-only JSON, report);
the `mg_evidence` executable as the subject (subprocess only); Python 3 only for the fixture analyses e81-e87, the
preflight probe child and the old side of the mutation run
**Storage**: scratch folders under the test's work directory (the build tree), removed at the end
**Testing**: the twelve CTests themselves; HA mutation driver, map lint and property comparison for the proof
**Target Platform**: Windows x64 of record; sources compile on Linux (tree kill and paths via the HA helpers)
**Project Type**: test conversion
**Performance Goals**: each converted test within its existing TIMEOUT (900 s) with the same margin as the Python one;
no new RUN_SERIAL
**Constraints**: T1 (no `tools/evidence` header, no `mg_evidence_lib` link), T2 (properties equal to main after the last
`git merge main`), T4, OK-line rule, inputs D/S/P only, no network, mg_core untouched, pinned fixtures byte-unchanged
**Scale/Scope**: 9 programs (~1,300 lines), shared code (~600 lines), 12 registrations, 9 maps, 4 mutation case files

## Constitution Check

| Principle | Result |
|---|---|
| I Native Windows toolchain, CMake presets, no MinGW | pass |
| II Offline, deterministic core; mg_core Qt-free (untouched) | pass |
| III Modular engines, safe optional integrations (no provider, no network) | pass |
| V Test-first, evidence-backed (maps, mutation logs, snapshots committed before the gate) | pass |
| VI Honest quality (OK line only after the expected verdict; planted failing case per test) | pass |
| VII Provenance and privacy (no holdout; no user paths in committed files) | pass |
| Tooling is C++ and CMake (Python only for retained fixtures and the old side) | pass |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/970-mg-970-convert-bundle-cleanroom-selfcheck/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/ (hb-common.md, converted-tests.md)
├── evidence/ (maps, mutation cases and logs, property snapshots, fixture hashes; written at implement)
└── checklists/
```

### Source Code (repository root)

```text
tests/r6/hb/                      # HB shared, product-free test code (new; MG-971..973 add to it)
├── hb_pipeline_root.h / .cpp
├── hb_evidence.h / .cpp
└── hb_zip.h / .cpp
tests/r6/pipeline/bundle/        bundle_canonical.cpp, bundle_verify.cpp, bundle_volatile_split.cpp
tests/r6/pipeline/cleanroom/     cleanroom_compare.cpp, cleanroom_planted_diff.cpp
tests/r6/pipeline/selfcheck/     selfcheck_planted.cpp, selfcheck_postflight.cpp, selfcheck_preflight.cpp
tests/r6/pipeline/reproduce/     reproduce.cpp
tests/r6/experiments.cmake       registrations switched in place
tests/r6/end_user_paths/honesty-reasons.json
```

**Structure Decision**: converted sources sit next to the files they replace (tests/ convention, as
tests/r6/runner/stats_parity.cpp); shared HB code in one new folder owned by group HB.

## Dependencies and ordering

- Work dependency: MG-966 (registration helper, `mg_test_harness`, mutation driver, governance checks) on the branch.
- Gating predecessors: MG-908 (selfcheck), MG-910 (bundle write/verify/compare), MG-953 (cleanroom, via MG-954) and
  MG-954 (reproduce). Bundle and self-check files can be implemented as soon as MG-908 and MG-910 are on main; the
  clean-room and reproduce files wait for MG-953 and MG-954.
- Chore C31: property snapshot retaken from main after the last `git merge main`; the registrations copy main's values.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Test-only zip reader (hb_zip) | The canonical-bundle assertions inspect entry dates, method, mode and flags | Using the product's zip writer or reader would be a round trip through the code under test |
| Planted root frozen through `mg_evidence freeze write` | Planted roots need entry hashes the runner accepts | Re-implementing the freeze parser in tests would duplicate subject logic; freeze is setup here, never an expected value |
