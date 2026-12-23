# Implementation Plan: MGL plan and diagnostics, musician guard (part 2: MGL lint)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Three no-effect rules are added to the shared directive pass (MG-637/MG-1401, `directiveNoEffectDiagnostics` in
src/mgl/directives.cpp), next to the existing VARIATION rule. The pass already feeds `mgl validate`
(`lint.directive.no_effect`, src/mgl/lint.cpp) and compile/preview (`mgl.compile.no_effect`, src/mgl/compiler.cpp), so
the three surfaces agree with no other change. Notes are untouched: the pass only reads the plan, its arrangement and
its timeline.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (mgl arrangement, AST, timeline)
**Storage**: N/A
**Testing**: CTest; new core check program `mgl_density_energy_no_effect_mg1403_check` registered as
`mgl.validate.density_drum_energy_no_effect`
**Target Platform**: Windows x64 (Linux/macOS dev platforms build the same core)
**Project Type**: library + CLI
**Performance Goals**: one extra linear scan over tracks, overrides, sections and patches (negligible)
**Constraints**: Qt-free core, offline, deterministic; no new diagnostic code; compiled notes byte-identical
**Scale/Scope**: about 60 lines in one function, one test program

## Constitution Check

- Principle I (Windows primary, platform seams): no platform code. PASS
- Qt-free core: the change is in src/mgl (mg_core). PASS
- Offline default, no provider: none used. PASS
- Diagnostic codes never renamed or reused: existing codes reused with their existing meaning (a directive that cannot
  act). PASS
- Fixture hashes and goldens preserved: rules fire only on dead directives; the targeted run checks existing goldens. PASS
- Spec Kit workflow: this folder. PASS

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1403-mg-1403-mgl-plan-and-diagnostics-musician-guard-part-2/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/no-effect-warnings.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/mgl/directives.cpp                                        # three rules in directiveNoEffectDiagnostics
tests/core_standalone/mgl_density_energy_no_effect_mg1403_check.cpp   # new check
tests/CMakeLists.txt or tests/mgl/CMakeLists.txt              # registration beside the MG-1401 no-effect check
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # row for the new test
```

**Structure Decision**: extend the existing shared pass; no new module, header or public type.

## Complexity Tracking

None.
