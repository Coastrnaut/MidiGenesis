# Research: MG-639 Build cache and project count

Sources come from the register already assigned to MG-639 (S1123 sccache README, S1124 CMake `<LANG>_COMPILER_LAUNCHER`,
S1125 CMake `CMAKE_MSVC_DEBUG_INFORMATION_FORMAT`; see docs/round5/research/song-craft-register.md). No new sources.

## R1 - Where the project count comes from

- Decision: remove Qt code-generation helper projects from test programs that do not need them.
- Rationale: inspection of the configured full tree at df3281c4 (`build/windows-msvc/MidiGenesis.slnx`) found 2305
  projects: 771 compiled or utility targets and 766 `<target>_autogen` plus 766 `<target>_autogen_timestamp_deps`
  helper projects. `qt_standard_project_setup()` turns AUTOMOC/AUTOUIC on globally, so every target, including the
  250 Qt-free programs of `mg_core_tests`, gets two helpers. In the built tree only `mg_gui`, `mg_qtsupport` and the
  QtTest programs declared through `mg_add_qtest` (which set `AUTOMOC ON` themselves) produced any moc output; every
  other program's `mocs_compilation_Release.cpp` was empty and its `include_Release` directory empty. The repository has
  no `.ui` or `.qrc` files.
- Alternatives considered: (a) group programs into shared object libraries with per-source properties: rejected,
  each program name must stay a target that accepts PRIVATE definitions/links, and every non-INTERFACE target is a
  project, so the count would not drop without changing the helpers' contract; (b) override `target_*` commands:
  rejected as fragile; (c) only Qt-free programs off: kept as a subset of the chosen rule, the chosen rule removes
  more without changing outcomes.

## R2 - Safety of turning generation off

- Decision: default off per program plus a configure-time guard scanning sources and same-name headers.
- Rationale: a program needing moc without generation would otherwise fail late with an unresolved
  `staticMetaObject`; the guard names the program and the fix. Explicit `AUTOMOC ON` set after `mg_test_program`
  still wins because the default is applied first.
- Alternatives: no guard (late link error), scanning every target in the tree (outside the feature's scope).

## R3 - Compiler cache with the project's generators

- Decision: launcher only for Ninja and Makefile generators (S1124); Visual Studio generator reports
  `unsupported-generator`.
- Rationale: the launcher property is documented for Makefile and Ninja generators only (S1124, also verified in the
  local CMake 4.4 help). The presets and CI use Visual Studio generators. Substituting the MSBuild compiler tool path
  is an undocumented recipe that cannot be verified on this host (sccache not installed), so it is not attempted.
- Alternatives: download or vendor sccache (forbidden: no download); switch the presets to Ninja (changes the gate and
  CI, out of scope).

## R4 - Debug information with a cache

- Decision: when active with MSVC, Debug and RelWithDebInfo use embedded (/Z7) debug information unless the developer
  chose a format (S1125; S1123 states MSVC caching needs /Z7). Release has no debug information, so Release objects
  are unaffected.
- Rationale: /Zi writes one shared PDB from many compiler processes, which a cache cannot reproduce.

## R5 - Measuring on a shared host

- Decision: fresh build directory per label, same preset, -j 8 at below-normal priority (lead policy 2026-12-03; the first -j 16 run is kept for reference only), fixed step order; CPU load and cl/link/MSBuild process
  counts sampled every 10 s per step; JSON and raw logs in the evidence directory.
- Rationale: about six agent builds share the host; timings are only comparable as recorded pairs, and the
  idle-machine comparison with the 500 s baseline is left to the lead.
