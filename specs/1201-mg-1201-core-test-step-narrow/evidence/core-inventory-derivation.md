# MG-1201 evidence: how the dropped list was derived

Base revision 3176487dc (origin/records/g-r8-7). Agents never configure the core presets (B6), so the core inventory
was derived from the full build in this slot and validated against a real core gate log.

1. `cmake --preset windows-msvc-ninja` (configure only) in the slot, then
   `ctest --test-dir build/windows-msvc-ninja -C Release --show-only=json-v1`: 2384 tests, each with its backtrace
   (registration file and line, then each include or function call above it).
2. At every backtrace frame the enclosing `if()` conditions were collected (multi-line conditions joined). A test is
   Qt-only when one names MIDIGENESIS_BUILD_QT (not negated) or `TARGET` of a Qt-only target (midigenesis_ws,
   mg_ws_cli, mg_qtsupport, fake_fluidsynth, midigenesis_studio, midigenesis_visualhost, mg_qt_tests,
   mg_studio_tests, Qt6), or it is registered under src/qt, src/workspace_qt, src/cli_ws, src/gui or src/visualhost.
   The only `return()` reached before a registration is `if(NOT Python3_EXECUTABLE)` in
   tests/evidence/entries/m7/CMakeLists.txt, the same in both builds.
3. Core inventory = not Qt-only, name not `governance.`/`docs.`, not labelled `tier_extended` (the core test preset's
   exclusions): 1078 tests. Filter `^(core|unit|regression|policy|perf)\.` keeps 632; 446 are dropped.
4. Validation: the MG-769 gate run 20261210T001944Z (.autonomy/evidence, a run record, not a build tree) lists 2007
   tests in test-release and 921 in core-test-release. For all 2007 the rule's verdict equals that gate's real core
   membership: 0 tests predicted core but absent, 0 predicted Qt-only but present. No test of that core run is gone.
5. 266 non-governance tests are newer than that gate; 177 do not match the filter; the rule puts 29 of them in the
   Qt-only set (tests/qt, studio script kill census 2-4, cli.r8_* and listen.cli_* that need midigenesis_ws,
   cli.r6_consent_single_store, evidence.reproduce_labels, evidence.r8_invariant_map, listen.g7_render_paths) and
   148 in the core inventory.
6. Every one of the 446 is in the full build's Release suite (full inventory less the 173 tier_extended tests).

The first gate on the Qt-free build confirms the list: core.gate_core_step_dropped_list compares that build's own
inventory with it and names any difference.

Correction (amendment 003): steps 3 and 6 took the extended set from `ctest -N -L ^tier_extended$`, which also lists
fixture-setup tests required by extended tests; the 30 `evidence.r7_oracle_*` fixture tests are labelled tier_gate and
belong to the core inventory. The list is now derived from the gate's Qt-free build tree itself (amendments/003.md).
