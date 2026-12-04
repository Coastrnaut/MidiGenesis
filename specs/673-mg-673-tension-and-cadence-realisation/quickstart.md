# Quickstart: TENSION and CADENCE realisation (MG-673)

1. Configure and build Release in the slot: `cmake --preset windows-msvc`, then
   `cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'`.
2. Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_tension_realised|core\.r6_cadence_realised)"`
   prints `Total Tests: 2`.
3. Run: `ctest --preset windows-msvc-release -R "^(core\.r6_tension_realised|core\.r6_cadence_realised)"`; both print
   `...: OK` with per-song rho values (tension) and cadence point counts (cadence).
4. Manual check: compile a plan with `SECTION A 8 BARS { TENSION 0.9 }` with `midigenesis mgl compile`; a theme-only
   section with TENSION shows a `mgl.compile.no_effect` warning saying it is declared but not realised.
