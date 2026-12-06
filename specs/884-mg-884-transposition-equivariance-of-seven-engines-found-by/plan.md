# Implementation Plan: Transposition equivariance of seven engines (MG-884)

**Branch**: `feat/mg-882-809-theory-fixes-exp` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

The MG-715 engine suite keeps its honest exact verdict (`transpose_equivariant` = `fails` for seven engines) and gains
a fixed, reviewed exemption table in `tests/r6/metamorphic/engines/engines_check.cpp`. Each entry names the engine, the
reason (with the source line that makes the output depend on absolute pitch) and a checked bound of one of four kinds
(`velocity`, `pitch_class`, `grid_range`, `voicing`). The suite checks the bound on every applied shifted case, records
the exemption on the seven rows of `verdicts.json` only, and fails on an unexplained failure, a stale exemption or a
bound violation, each proven by a planted self-test. No engine source changes.

## Technical Context

**Language/Version**: C++20 (MSVC), existing mg_core test program `mg_core_tests` (`r6_mt_engines_check`)
**Primary Dependencies**: mg_core generators (GeneratorRegistry), `tests/r6/metamorphic/mt_verdicts.h`
**Storage**: recorded `tests/r6/metamorphic/engines/verdicts.json` (regenerated with `--write`)
**Testing**: CTest `core.r6_mt_engines`, `core.r6_mt_analyzers`, `core.r6_mt_export`
**Target Platform**: Windows x64, Qt-free core tests
**Project Type**: test-suite change (no product code)
**Performance Goals**: suite runtime unchanged within noise (bound checks are linear in the notes)
**Constraints**: Qt-free; offline; other suites' records byte-identical; engine goldens unchanged
**Scale/Scope**: 292 engines, 7 exemptions, 2 shifts each

## Constitution Check

- Qt-free core: the change is in mg_core tests only. PASS
- Offline default, no providers: no network. PASS
- Tooling is C++ and CMake: no scripts added. PASS
- Preserve fixture hashes or version changes explicitly: `verdicts.json` changes on seven rows (an added
  `exemption` object); stated as a golden change in the commit and in tasks. Engine goldens unchanged. PASS
- Honesty: no verdict is softened; the exact `fails` stays recorded with its counterexample. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/884-mg-884-transposition-equivariance-of-seven-engines-found-by/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/exemptions.md
└── tasks.md
```

### Source Code (repository root)

```text
tests/r6/metamorphic/mt_verdicts.h          # Verdict gains an optional `exemption` Json, emitted only when set
tests/r6/metamorphic/engines/engines_check.cpp  # exemption table, bound checks, audit, planted self-tests
tests/r6/metamorphic/engines/verdicts.json  # seven rows gain `exemption`
```

**Structure Decision**: the table lives beside the suite (clarification Q2); `mt_verdicts.h` gets a generic optional
field so the analyzer and export suites print and record byte-identical output.

## Complexity Tracking

None.
