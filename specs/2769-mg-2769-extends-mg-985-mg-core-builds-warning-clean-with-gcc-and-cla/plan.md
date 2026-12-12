# Implementation Plan: Warning-clean core on GCC and Clang, order guard and note-identity receipts

**Branch**: `specs/checkers-3444-2769` (ledger MG-2769) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2769-mg-2769-extends-mg-985-mg-core-builds-warning-clean-with-gcc-and-cla/spec.md`

## Summary

Three small additions to what MG-984 and MG-985 left in place. (1) One compiler-flag change and 8 source fixes make the
core library warning-clean with GCC; a new option, ON in the Linux presets, makes its warnings fatal. (2) The existing
portable-source scan (`tests/core_standalone/r7_portable_source.h`) gets one more rule, `unspecified-order`, with a
reviewed site list. (3) The existing note-identity test writes a receipt; a CMake script compares receipts.

## Technical Context

**Language/Version**: C++20 and CMake script; no Python
**Primary Dependencies**: none new
**Storage**: one tracked list `tests/core_standalone/order_sites.tsv`; receipts in the build tree and as CI artifacts
**Testing**: CTest `core.unspecified_order`, `core.note_identity_receipts`, `core.r7_note_identity` (extended),
`build.core_warnings_fatal`, `governance.r7_linux_presets` (expectation extended)
**Target Platform**: Windows x64 of record; Linux GCC and macOS AppleClang through CI
**Project Type**: core library, tests and build files
**Performance Goals**: the order scan ends within 30 s
**Constraints**: Windows outputs byte-identical; no pin or golden edited; diagnostics flags only, no code-generation flag
**Scale/Scope**: 8 warning sites, 194 ordering uses, 4 unordered-container files

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: CMake presets only, Windows unchanged |
| II Local-first, offline, deterministic | Pass: strengthens determinism; receipts are local files |
| III Modular engines, safe integrations | Pass: mg_core stays Qt-free |
| IV MIDI correctness | Pass: 40 note pins and all goldens unchanged |
| V Test-first, evidence-backed | Pass: each new test runs its planted case first |
| VI Honest quality claims | Pass: the list is a review record, not a proof; Linux Clang stated as unverified |
| VII Provenance, privacy, licence | Pass: receipts hold platform, compiler, commit and hashes only |

Post-design re-check: unchanged (pass).

## Design

1. **Flags** (`cmake/MidiGenesisCompilerFlags.cmake`): `-Wno-missing-field-initializers` for GCC as well as Clang, with
   the comment updated. New function `mg_core_warnings_fatal(<target>)` adds `-Werror` on GCC/Clang when
   `MIDIGENESIS_CORE_WARNINGS_AS_ERRORS` is ON (default OFF). `src/CMakeLists.txt` calls it for mg_core and
   mg_platform; the units inherit mg_core's options. The `linux-base` preset sets it ON. MSVC keeps `/WX`.
2. **Fixes**: wider buffers or a checked range at `src/analysis/listening/listening_draw.cpp` (2 sites),
   `src/export/package.cpp`, `src/export/production_midi.cpp` (2 sites), `src/workspace/utc_time.cpp`; the
   write-past-end report at `src/generators/rhythm_grammar.cpp` line 131 gets a size guard that is never taken for
   the grids in use; `src/orchestration/contextual_actions.cpp` gets an initialised value. Line numbers are of db4cb7b6b; the build log is the authority.
3. **Order rule**: a new mode `order` of `r7_linux_build_check` scans the part 1 and part 2 folders with the existing
   comment and literal stripping. Site key: file plus trimmed original line. It reads `order_sites.tsv`.
4. **Site review**: classify all sites once; a real tie follows the clarification (order-keeping sort only with equal
   pins and goldens, else `open-tie`).
5. **Receipts**: optional second argument of `r7_note_identity_check` names the receipt; CTest passes
   `<build>/note_identity/receipt.tsv`. The file is written before the verdict. Platform and compiler come from the
   build provenance. `tests/core_standalone/note_identity_receipts.cmake` compares files.
6. **CI**: each workflow adds the receipt path to an artifact: Linux to the existing identity artifact, Windows and
   macOS as a small `note-identity-receipt-<platform>` artifact uploaded also on success.

## Project Structure

```text
specs/2769-mg-2769-extends-mg-985-mg-core-builds-warning-clean-with-gcc-and-cla/
  spec.md  plan.md  research.md  data-model.md  quickstart.md  contracts/order-and-receipts.md  tasks.md
CMakeLists.txt, CMakePresets.json, cmake/MidiGenesisCompilerFlags.cmake, src/CMakeLists.txt
src/analysis/listening/listening_draw.cpp, src/export/{package,production_midi}.cpp,
src/workspace/utc_time.cpp, src/generators/rhythm_grammar.cpp, src/orchestration/contextual_actions.cpp
tests/core_standalone/{r7_portable_source.h,r7_linux_build_check.cpp,r7_note_identity_check.cpp}
tests/core_standalone/{order_sites.tsv,note_identity_receipts.cmake}      # new
tests/cmake/core_warnings_fatal_test.cmake                               # new, tests/build.cmake registers it
tests/core/CMakeLists.txt, tests/governance/portability/linux_presets_test.cmake
tests/governance/dispositions.json, tests/test-audit.tsv
.github/workflows/{linux,windows,macos}-ci.yml
```

**Structure Decision**: extend the MG-984/985 programs in place; three new files.

## Complexity Tracking

None. If the site review takes longer than 3 hours the lead can split US2 into its own id (the stories are independent).
