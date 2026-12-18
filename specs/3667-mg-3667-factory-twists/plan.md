# Implementation Plan: Song factory twists as named, hashed prompt variants (MG-3667)

**Branch**: `feat/mg-3653-factory-core` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Extend the MG-3654 prompt sheet with an optional variant table and assignment rule, a `<<TWIST>>` template slot, and a `variant` record in the prompt manifest. Sheets without variants keep their bytes, hashes and manifests.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core only (core/json, core/project sha256Hex); Qt-free
**Storage**: none (sheet files are read by the existing `factory prompt` path)
**Testing**: CTest `core.factory_twists` (mg_core_tests factory_twists_check), `cli.factory_twists` (CMake script)
**Target Platform**: Windows x64 (record platform), Linux and macOS dev
**Project Type**: library + CLI
**Performance Goals**: assembly stays well under 1 ms per prompt
**Constraints**: byte-stable output; no change to built-in sheets or their pinned hashes; no prompt edit path
**Scale/Scope**: up to 64 variants per sheet, divisor up to 64

## Constitution Check

- Qt-free core: the code lives in src/orchestration (mg_core). PASS.
- Offline default and no provider calls: assembly sends nothing. PASS.
- Determinism and provenance: the variant is chosen by a documented rule and recorded with its text hash. PASS.
- No copied content: twist texts are operator-written; tests use synthetic texts. PASS.

## Project Structure

```text
include/midigenesis/orchestration/factory_prompt.h   # Variant, VariantRule, PromptSheet fields, chooseVariant
src/orchestration/factory_prompt.cpp                 # JSON in/out, validation, assembly, manifest variant
src/cli/factory_cli.cpp                              # unchanged: prints and writes the manifest, which names the variant
tests/core/test_factory_twists.cpp                   # core.factory_twists (golden, seeded, refusals)
tests/cli/factory_twists.cmake                       # cli.factory_twists
docs/cli/README.md                                   # twist paragraph in the factory section
```

**Structure Decision**: extend the MG-3654 module; no new library.

## Design

- `PromptSheet` gains `std::vector<Variant> variants` and `VariantRule assign` {rule "" | "mod" | "seeded", divisor, map, noneWeight}.
- `sheetToJson` writes `variants` and `assign` only when variants exist, so sheets without them serialise as before (FR-005, SC-003).
- `validateSheet` adds the FR-001..003 rules under `factory.sheet_variant`; a slot marker inside a variant text is `factory.sheet_slot`.
- `chooseVariant(sheet, brief)` returns the id ("none" or a variant id) or `factory.sheet_variant` (mod rule with number 0).
  - mod: `map[number % divisor]`.
  - seeded: splitmix64 seeded with `brief.seed ^ parse_hex(sheetHash[0..16])`; draw `below(count + noneWeight)`; an index below count is that variant, else "none".
- `assemblePrompt` fills `<<TWIST>>` and adds `variant` {id, sha256 of filled text, rule} to the manifest before its own hash.
- `sheetSlots()` stays the MG-3654 list; TWIST is allowed only when the sheet has variants.

## Complexity Tracking

None.
