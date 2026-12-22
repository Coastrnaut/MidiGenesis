# Implementation Plan: Whole exit-code table of the provider, consent and budget commands (MG-3304)

**Branch**: `feat/r7-g005-privacy` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One new Qt-free in-process check, `studio_provider_exit_table_check` (mg_core_tests), with three modes:
`contract` (every code of the MG-685 contract maps to its documented exit through the studio exit mapping, and the
same oracle reports a planted mapping), `runs` (eight scripted runs of provider/consent/budget commands on in-memory
projects with the MG-685 mock fixtures reach exits 0, 2, 3, 4, 7, 8, 9, 10; each run's exit equals the mapping of its
error code and is declared by its command row; none exits 5 or 6) and `census` (every `studio.consent.`,
`studio.budget.` and `studio.provider.` literal in `src/cli/studio/studio_provider.cpp` is documented in the studio
code table, exactly or by family). No product change is expected.

## Technical Context

**Language/Version**: C++20 (MSVC)
**Primary Dependencies**: mg_studio_cli, mg_core (Qt-free)
**Storage**: in-memory workspace stores only
**Testing**: CTest `core.studio_provider_exit_table_contract`, `core.studio_provider_exit_table_runs`,
`core.studio_provider_exit_table_census`
**Target Platform**: Windows x64 primary, Linux/macOS CI
**Project Type**: CLI library tests
**Performance Goals**: each mode under 30 s
**Constraints**: offline, 0 USD, mock and replay only, no Qt
**Scale/Scope**: 1 test file, 3 registrations in tests/cli/studio/provider/provider.cmake

## Constitution Check

- Qt-free core: the check links mg_studio_cli and mg_core only. PASS
- Offline default, consent, budget: only in-process mock; consent recorded only with `--i-agree`. PASS
- Gated MG-685 folder untouched; its contract is read and its codes copied with a source note. PASS
- Goldens unchanged. PASS

Post-design: unchanged, PASS.

## Project Structure

```text
tests/cli/studio/provider/exit_table_check.cpp     # new: modes contract | runs | census
tests/cli/studio/provider/provider.cmake           # registrations (beside MG-1260's check)
```

## Complexity Tracking

None.

## Results (2026-12-22, slot-2, Release Ninja build)

- core.studio_provider_exit_table_contract (27 rows; planted studio.consent.required 8 -> 7 caught), _runs (exits reached {0,2,3,4,7,8,9,10}, each equal to exitCodeFor and declared by its command), _census: pass; core.r6_studio_provider* pass. No product change: every run agreed with the contract. Goldens unchanged.
