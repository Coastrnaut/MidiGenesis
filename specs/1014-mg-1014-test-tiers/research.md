# Research: Test tiers (MG-1014)

## R1 When the tier pass runs
- Decision: tests/tiers.cmake defines the entry functions and schedules the labelling with
  `cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL ...)`, so it runs at the end of the top-level directory,
  after every add_test anywhere (tests/, oracles, the MG_EVIDENCE loop in the root file). It walks every directory from
  the top through the SUBDIRECTORIES property and reads each directory's TESTS property.
- Rationale: include order alone would miss tests registered after tests/ is processed.
- Alternatives: labelling at the end of tests/CMakeLists.txt only (misses later registrations); per-test calls in every
  area file (touches test files owned by F24).

## R2 Runner tests (MidiGenesisTestRunners.cmake)
- Decision: untouched. mg_finalize_test_runners registers ordinary CTest tests; the deferred pass labels them.
- Alternatives: a TIER keyword on mg_test_program (not needed until runner tests get non-gate tiers).

## R3 Paid-run refusal
- Decision: the label `paid` is refused at configure (the tier pass reads LABELS). A command argument
  `real_validation` cannot be read back from add_test at configure (no test property exposes COMMAND), so the
  reconciliation script refuses it from `ctest --show-only=json-v1` (the `command` array). Both refusals name the test.
- Spec impact: FR-005 now says configure refuses the label and the reconciliation refuses the command argument.

## R4 Unavailable extended checks
- Decision: `mg_tier_unavailable(<name> REASON <text> FOLLOWUP <id>)` registers
  `add_test(NAME <name> COMMAND ${CMAKE_COMMAND} -E false)` with `DISABLED TRUE` and labels `tier_extended`
  and `tier_unavailable`, and writes `<build>/tiers/unavailable.txt` (name, reason, follow-up). CTest prints disabled
  tests as "Not Run (Disabled)" under "The following tests did not run" and does not count them as passed.

## R5 Rerun-only pass reporting
- Decision: the check runs real ctest with `--repeat until-pass:2` on the planted project, saves the output as
  `test-release.log` in a run folder and evaluates the `_gate_known_flaky` function text read from cmake/gate.cmake
  (cmake_language(EVAL CODE)), then expects the planted flaky test in `known-flaky.txt`. The gate's own parser is used;
  gate.cmake is not changed.
- Alternatives: copying the regex (would not prove the gate rule); a full gate run (too heavy, needs a gate lock).

## R6 Presets
- Decision: hidden-free test presets `<base>-tier-fast|gate|extended|release` inheriting `agent-ninja-release`,
  `windows-msvc-release` and `windows-msvc-ninja-release`, with `filter.include.label` `^tier_<t>$`. The extended and
  release presets set `execution.noTestsAction` to `ignore` so an empty tier is "0 tests", not an error; fast and gate
  use `error`. Windows-host conditions are inherited, so governance.r7_linux_presets stays green.

## R7 Fast set
- Decision: names matching `^(governance|docs|build)\.` get `tier_fast` in addition to `tier_gate`.

## R8 Workflows
- Decision: none changed (spec FR-011); S3 slot for MG-1014 is left unused and noted for MG-1094.

## R9 Membership listing (implementation finding, MG-1014 implement)
- Finding: on the real tree `ctest --show-only=json-v1` is about 7.5 MB (2035 tests); each `string(JSON)` call re-parses
  the whole document (about 50 ms), so per-test reads take minutes.
- Decision: cmake/tier_manifest.cmake lists membership with `ctest -N` (once unfiltered, once per tier with
  `-L ^tier_<t>$ -FA .*`; `-FA .*` keeps ctest from adding the fixture setup tests a tier requires, which would
  otherwise appear in the tier list, 6 in the fast tier) and does the set checks with list(REMOVE_ITEM). The
  real_validation check still reads `--show-only=json-v1` once: a text search for `"real_validation"`, with per-test
  parsing only when it occurs. Same refusals and output as contracts/tiers.md; the contract wording is updated.

