# Analysis: Which build made this, and where does a replay first differ

## Before implementation (speckit-analyze, 2026-12-21)

| ID | Category | Severity | Finding | Resolution |
| --- | --- | --- | --- | --- |
| C1 | Coverage | LOW | SC-005 has no task of its own | The existing archive, history and version tests of T018 cover it |
| F1 | Inconsistency | LOW | "same step" (spec) and "transaction" (research) | Same meaning; the spec keeps the plain word |

Requirements 12, tasks 18, coverage 100%, constitution conflicts 0, unmapped tasks 0.

## Results (Windows x64, Release, 2026-12-21)

- `backlog.mg_2609.*`: 7 of 7 pass.
- Existing tests of archives, history, provenance, provider audit, workspace, export, bundles, kit, catalog and documents: 430 of
  441 pass in the first run. Five defects of this feature were found and corrected: the output schema of `first_difference`, the
  command index of the guide, the parity report, the approved fields of a kit result, and the archive format test (MG-2645). Their
  second run is recorded with MG-3786, which shares the build. The other failures are named there.

## Planted faults

| Story | Fault | Caught by |
| --- | --- | --- |
| US1 | two events are the same when only their length is the same | `ac01_first_difference_named`: both events are shown |
| US2 | an unknown version is not listed as missing | `ac02_toolchain`, `ac07_two_builds` |
| US3 | a changed file of an export is accepted | `ac06_changed_file_refused`, for every listed file |
| US4 | the build of an audit row is not written | `ac09_audit_build` |

## Existing songs

`first_difference` compares the notes that a version keeps with those of its kept plan. A version saved before this feature has no
build data; the report says so and does not guess.

Convergence (speckit-converge): one gap found, T019 (the states failed, edited and no_plan had no test); done, `ac01_history_replayed` covers them.
