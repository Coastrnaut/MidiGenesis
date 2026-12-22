# Implementation Plan: MGL operator interaction (MG-1717)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

One CLI helper in src/cli/mgl_cli.cpp refuses a text PLAN whose parse has an `mgl.lex.*` error: it prints the
diagnostics as the other commands do and returns 4. `fix-preview` calls it after reading the plan, `spec --plan` after
reading the PLAN, `fuzz` for every seed before any case. AC-2 is existing behaviour (MG-3743) and gets a test; AC-3 is
a test of the compiler.

## Technical Context

**Language/Version**: C++20, CMake scripts
**Primary Dependencies**: mg_core (mgl::parseText, mgl::compile), midigenesis CLI
**Testing**: backlog.cap_0261.ac01_lex_failure_exits_4, backlog.cap_0261.ac02_genre_used_or_named_fallback (CMake
scripts, tests/cli/mgl_lex_exit_mg1717.cmake with CASE), backlog.cap_0261.ac03_section_parameter_local
(mg_core_tests mgl_section_param_mg1717_check)
**Constraints**: plans that lex are unaffected (FR-005); no new diagnostic code; mg_core unchanged
**Scale/Scope**: about 20 lines of product code

## Constitution Check

- Qt-free core: mg_core untouched; the test links mg_core only. PASS. Offline: generate runs offline. PASS.
- Codes never renamed or reused: no code added. PASS. Post-design re-check: PASS.

## Project Structure

```text
src/cli/mgl_cli.cpp                                   (helper + three call sites)
tests/cli/mgl_lex_exit_mg1717.cmake                   (new; CASE ac01|ac02)
tests/core_standalone/mgl_section_param_mg1717_check.cpp (new)
tests/mgl/CMakeLists.txt                              (registration)
```

## Complexity Tracking

None.
