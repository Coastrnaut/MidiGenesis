# Implementation Plan: smf diff --target out-of-scope change count (MG-3437)

**Branch**: `feat/mg-3437-3462-cli-messages` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

In `cmdSmfDiff` (src/cli/studio/studio_music_inputs.cpp) read an optional `target` param; parse it with
`midi::doc::parseBarScope`, locate the cell in each file with `locateCell`, split each file's `notes()` multiset into
inside/outside, and add `target`, `out_of_scope_changes`, `in_scope_changes`. Add the option to the catalogue row; regenerate
the generated help/catalogue files. Test: a CMake script builds fixtures with `studio smf write` and checks 0, >0, >0 and
three refusals.

## Technical Context

**Language/Version**: C++20, Qt-free studio core commands
**Primary Dependencies**: midigenesis/midi/smf_doc.h (MG-3436 BarScope, locateCell)
**Testing**: new CTest `cli.mg_3437.smf_diff_target` (CMake script on midigenesis_ws); existing `cli.r7_smf*` unchanged
**Constraints**: without `--target` output byte-identical; no absolute paths in output
**Scale/Scope**: ~40 lines product code, one test script

## Constitution Check

- II Deterministic core: pure counting, Qt-free. PASS
- IV MIDI correctness: reuses MG-3436's tested cell rule. PASS
- V Verification: scoped fixture 0, two planted >0, three refusals. PASS
- VI No metric change: new research fields only. PASS

## Project Structure

```text
src/cli/studio/studio_music_inputs.cpp        # cmdSmfDiff + catalogue row
tests/cli/studio/smf/smf_diff_target.cmake    # new test script
tests/cli/CMakeLists.txt                      # registration
generated help/catalogue files (cmake/regen_generated.cmake)
```

## Complexity Tracking

None.
