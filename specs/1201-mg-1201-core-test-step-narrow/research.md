# Research: MG-1201

## R1 Where the narrowing lives
- Decision: in cmake/gate.cmake (the core-test-release step command), not in the core test preset.
- Rationale: plan row 5b changes the gate step only; the preset is shared with people, the macOS core CI job's list and
  other tools. CI's Windows core job only builds.
- Alternatives: a new `<family>-core-gate-release` test preset per family (more presets in five families, same effect);
  editing the core preset (changes CI and manual runs; rejected).

## R2 Deriving the core inventory without a core build
- Decision: from the full build in this slot (`ctest --show-only=json-v1`): each test's backtrace (registration file,
  line and the include chain) and the enclosing `if()` conditions at each frame (multi-line conditions joined). A test
  is Qt-only when a condition names MIDIGENESIS_BUILD_QT (not negated) or `TARGET` of a Qt-only target (midigenesis_ws,
  mg_ws_cli, mg_qtsupport, fake_fluidsynth, midigenesis_studio, midigenesis_visualhost, mg_qt_tests, mg_studio_tests,
  Qt6), or the test is registered under src/qt, src/workspace_qt, src/cli_ws, src/gui or src/visualhost. Core inventory =
  not Qt-only, not `governance.`/`docs.`, not labelled tier_extended. No `return()` before a registration depends on Qt
  (one site, `if(NOT Python3_EXECUTABLE)`, same in both builds).
- Validation: applied to the 2007 tests of the MG-769 gate (run 20261210T001944Z), it reproduces that gate's real core
  inventory (921 tests) with 0 false inclusions and 0 false exclusions. 266 tests are newer than that gate; 177 of them
  do not match the filter and were classified by the same rule (29 Qt-only, 148 core).
- Result at base 3176487dc: core inventory 1078, filter keeps 632, dropped 446.
- Confirmation: core.gate_core_step_dropped_list compares the real Qt-free build with the list on the first gate.
- Alternatives: configuring the core preset in the slot (forbidden for agents, B6); reading gate build trees (forbidden).

## R3 One include pattern per step
- Decision: GATE_TEST_REGEX, when set, replaces the core filter in the core step (ctest takes one `-R`).
- Rationale: an explicit pattern is the operator's narrowed run; combining patterns would change its meaning.

## R4 Release cross-check in the gate
- Decision: the gate lists `ctest --preset <family>-release -N` and fails the core step when a dropped test is absent;
  an empty listing (no full tree) logs "not run" and continues.
- Rationale: acceptance "each excluded test is present in test-release's inventory" on every gate run, cheap (listing).

## R5 Waiver interplay (CR-01)
- Decision: the waiver inventory for core-test-release applies the core filter, so its count and the "out of N" check
  match what the step runs; the inventory file is the same file FR-003 writes.
