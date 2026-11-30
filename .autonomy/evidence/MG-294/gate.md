# MG-294 Instrument preview: native gate evidence (2026-11-30)

Base revision `2b960d1189850606764afad3294904b91c24f230` plus the MG-294 change set (this commit).

| Step | Result | Log |
|---|---|---|
| Red phase (tests before implementation) | build failed: `midigenesis/export/fluidsynth.h` missing | `red-phase-build.log` |
| Debug build `-j 16`, /W4 /WX | 0 warnings, 0 errors | `build-summary.log` |
| Release build `-j 16`, /W4 /WX | 0 warnings, 0 errors | `build-summary.log` |
| `ctest --preset windows-msvc-release` (default configuration, `real-fluidsynth` not registered) | 329/329 passed | `ctest-release-full.log` |
| Core-only `windows-msvc-core-debug` build + ctest | 0 warnings; 162/162 passed (incl. `core.fluidsynth_standalone`) | `build-summary.log`, `ctest-core-debug-full.log` |
| MG-294 targeted Debug tests | QtTest totals (incl. init/cleanup) `test_fluidsynth_backend` 15, `test_fluidsynth_loader` 9, `test_instrument_preview` 6, `core.fluidsynth_standalone`, `fluidsynth.tool_selftest`: all passed (Debug and Release) | `ctest-release-full.log` |
| Opt-in `real_fluidsynth.render` (label `real-fluidsynth`, FluidSynth 2.6.3 + FluidR3_GM) | passed, 2/2 pieces non-silent | `real-fluidsynth-ctest-release.log` |
| Governance: arch, threat, research, scope, SBOM | clean; SBOM 0 unresolved | `governance.log` |

Acceptance mapping:

- **License review:** `docs/licenses/review-register.md` rows 14-15 and the MG-294 section; `dependencies.json`;
  `THIRD_PARTY_NOTICES.md` (optional, user-installed, not distributed); verified downloads in
  `.autonomy/evidence/MG-098/real-fluidsynth/downloads.json`.
- **Same-instrument listening render:** preview identity equals full-render identity for every track, under
  the oscillator, the mock table and the substitute library (tests), and for the 6 real previews
  (`.autonomy/evidence/MG-098/real-fluidsynth/20261130T191900Z/report.json`, 0 mismatches). The renders are real
  FluidSynth output; listening to them is a human step.
- **Local speaker check separate:** pending human validation (`human-validation-pending.md`).

Fallback causes (SC-002): 9 distinct codes exercised in `test_fluidsynth_loader::everyFallbackCauseHasItsOwnReason`.
Loader hardening: PE image validation (MZ, PE signature, AMD64) before `LoadLibraryExW`, Windows error dialogs
suppressed with `SetThreadErrorMode`; non-DLL, MZ-only, x86 and truncated images return `fluidsynth.load_failed`
without blocking (test `loadRefusals`).
