# Implementation Plan: Documentation links exist (MG-1720)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-only residual. A CMake script runs `mg_repo_check docs-check --root <ROOT> --midigenesis <EXE> --only links` on
the source tree (0 defects expected) and on a planted root written into the test's build folder (README.md linking to
a moved file and to a missing anchor of an existing page; both defects expected, exit 1).

## Technical Context

**Language/Version**: CMake script (cmake_minimum_required 3.25)
**Primary Dependencies**: mg_repo_check (tools/repo_check, docs-check links section), midigenesis (required argument only)
**Testing**: `backlog.cap_0263.ac01_doc_links_exist` in tests/mgl/CMakeLists.txt, PASS_REGULAR_EXPRESSION "backlog.cap_0263.ac01: OK"
**Constraints**: offline; writes only under the build folder; no product change; post-design Constitution re-check: PASS (unchanged)
**Scale/Scope**: one script, one registration

## Constitution Check

- C++/CMake tooling only, no new Python. PASS.
- Offline default: external links are never fetched. PASS.
- Spec Kit: this folder. PASS.

## Project Structure

```text
tests/cli/mgl_doc_links_mg1720.cmake (new)
tests/mgl/CMakeLists.txt (registration, inside `if(TARGET mg_repo_check AND TARGET midigenesis)`)
```

## Complexity Tracking

None.
