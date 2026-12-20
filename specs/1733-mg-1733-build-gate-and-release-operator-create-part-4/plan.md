# Implementation Plan: Cross-platform MIDI hashes (MG-1733)

**Branch**: `feat/g-build-release` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Extend the existing cross-platform note identity check (MG-985, receipts MG-2769) with a third hash kind, `smf`: the
SHA-256 of the Standard MIDI File bytes that the project's SMF writer produces for each of the 20 genre fixture cells.
The 20 new pins come from this revision's Windows x64 MSVC Release build. The planted one-note change must change the
`smf` hash too. The receipt comparator learns the `smf` kind. A second test name,
`backlog.cap_0270.ac04_same_midi_hashes_three_platforms`, runs the same check without a receipt and is added to the
Linux CI identity step; Windows CI and the macOS core job already run every core test.

## Technical Context

**Language/Version**: C++20 (test program), CMake 3.29 script (receipt comparator), GitHub Actions YAML
**Primary Dependencies**: mg_core only (`midi::compositionToSmf`, `midi::writeSmf`, `sha256Hex`); no new dependency
**Storage**: pins in the test source between `PINS-BEGIN`/`PINS-END`; receipt TSV in the build tree
**Testing**: CTest (`core.r7_note_identity`, the new backlog test, `core.note_identity_receipts`)
**Target Platform**: Windows x64 (pins), Linux x64 and macOS arm64 (CI comparison)
**Project Type**: native desktop app + Qt-free core; this change is test-only
**Performance Goals**: the check's run time grows by 20 SMF writes (well under one second)
**Constraints**: no product source change; existing 40 note pins and the 2 MGL SMF pins unchanged; mg_core stays Qt-free
**Scale/Scope**: 20 cells, 60 pins

## Constitution Check

- I Native toolchains / Windows of record: pins from the Windows Release build; Linux/macOS compare. PASS
- II Deterministic core: strengthens the determinism proof; core untouched. PASS
- IV Verified MIDI correctness: pins the written MIDI bytes. PASS
- V Proportionate verification: one added kind in an existing check, one test name, one CI regex. PASS
- VII Provenance: pins name the build and revision they come from. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1733-mg-1733-build-gate-and-release-operator-create-part-4/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md
├── contracts/receipt-and-output.md
├── checklists/  tasks.md
```

### Source Code (repository root)

```text
tests/core_standalone/r7_note_identity_check.cpp     # smf kind, pins, planted smf check, pass line
tests/core_standalone/note_identity_receipts.cmake   # accept smf rows; planted smf DIFF in the self-test
tests/core/CMakeLists.txt                            # backlog.cap_0270.ac04_same_midi_hashes_three_platforms
.github/workflows/linux-ci.yml                       # identity step regex includes the new test
```

**Structure Decision**: extend the existing check rather than add a program, so one compile of each cell yields all
three hashes and the receipt stays one file per platform.

## Complexity Tracking

None.
