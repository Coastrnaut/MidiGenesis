# Implementation Plan: The same plan gives the same song on every system

**Branch**: `feat/g-build-prov` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3786-mg-3786-generator-portable-math/spec.md`

## Summary

Add `exp`, `exp2` and `pow` to the portable math helper, use them in the eleven places that still call the system's library,
widen the source check to those functions and folders, and pin the notes of every generator in one table shared by all systems. The
table is written by the build before the change.

## Technical Context

**Language/Version**: C++20 (mg_core, mg_repo_check), CMake 3.25+ (tests)

**Primary Dependencies**: none new

**Storage**: one committed text table

**Testing**: CTest `backlog.cap_0504.ac02_generator_output_identical_across_libm`, `core.portable_math`,
`governance.portable_math_calls` and its self-test

**Target Platform**: Windows x64 here; Linux x64 and macOS arm64 in CI

**Project Type**: library change

**Performance Goals**: the table test ends within 5 minutes

**Constraints**: Qt-free, offline; no kept song changes without a note; touch only the helper and the calls that need it (other agents
work in the generators)

**Scale/Scope**: about 11 calls, one helper, one check, one test program

## Constitution Check

- Deterministic, Qt-free, offline core: this feature strengthens it. Pass.
- Honest evidence: this computer runs one system; the report names the CI runs as the evidence for the others. Pass.
- Pins are versioned, never overwritten with other values: `note_table_v1.tsv`, next `v2`. Pass.
- Full Spec Kit folder; the passed features MG-1246 and MG-2121 stay as they are. Pass.

Checked again after the design: no violation.

## Project Structure

```text
include/midigenesis/core/portable_math.h, src/core/portable_math.cpp     exp, exp2, pow
src/generators/{catalog,melodic_expectation,performance_curves,performance_edit}.cpp
src/generators/engines/{math_engines,spectral_mappings}.cpp
src/evolution/{local_refinement,melody_guards}.cpp, src/midi/smf_doc.cpp the calls
tools/repo_check/checks/portable_math_calls.cpp                          more functions, more folders
tests/core_standalone/portable_math_check.cpp                            reference values, special values, pins
tests/core_standalone/note_table_check.cpp                               the table (check and write)
tests/fixtures/portable_math/{reference_exp.txt,note_table_v1.tsv}
```

**Structure Decision**: one helper, no new module; the table test runs in the program itself, so it needs no per-song process.

## Complexity Tracking

None.
