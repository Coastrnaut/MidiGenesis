# Implementation Plan: MG-1117 Style-band sources (F43-D3)

**Branch**: `round8/specs-wave5` (design); implementation on a Round 8 branch after the experiments end and MG-1116 | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

1. Base output: on the base commit run `mg_repo_check style-band-sources` and save stdout plus exit code to
   `tests/repo_check/fixtures/style-band-sources/base-output.txt`.
2. Fixture copies: copy `docs/lab/paper/evidence/literature/C13.json`, `C15.json`, `C16.json` byte-unchanged to
   `tests/fixtures/style-bands/literature/`; write `pins.json` (`schema mg.style_band_lit_pins.v1`, per file
   `{commit, path, sha256}`).
3. Check: `loadLit` in `tools/repo_check/checks/style_band_sources.cpp` reads the fixture directory, verifies each
   sha256 against `pins.json` (mismatch or missing -> `InputError`, exit 2), header comment updated.
4. Tests: `governance.r6_style_band_sources` gains a compare with base-output.txt; new `governance.r8_style_band_pinned`
   runs the check on a temporary root copy without `docs/lab/paper/evidence/literature/` and a planted mismatched copy.

## Technical Context

**Language/Version**: C++20 (`mg_repo_check`), CMake 3.25 | **Testing**: `governance.r6_style_band_sources`, new
`governance.r8_style_band_pinned` | **Target Platform**: Windows x64 record; Linux, macOS CI | **Constraints**: offline;
no git at run time; band file, registry and `metric_style.cpp` unchanged | **Scale/Scope**: about 1.5 h

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | PASS |
| II Offline | PASS |
| V Evidence (base output, planted mismatch) | PASS |
| VII Provenance (commit + sha256 per file) | PASS |

Post-design: PASS.

## Project Structure

```text
tools/repo_check/checks/style_band_sources.cpp
tests/fixtures/style-bands/literature/{C13,C15,C16}.json, pins.json
tests/repo_check/fixtures/style-band-sources/base-output.txt
tests/repo_check/batches/mg-866-claims.cmake (compare step, new test)
```

## Complexity Tracking

None.
