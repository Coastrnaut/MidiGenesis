# Implementation Plan: MG-163 MGL schema tooling

**Branch**: `worktree-agent-aa9a42e42997b4240` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add Qt-free core modules that (1) build a JSON Schema (draft 2020-12) for MGL 1 JSON plans from one field table mirroring the
closed loader, serialize it canonically and pin its revision and SHA-256; (2) validate JSON values against that schema with a
small subset validator (`mgl.jsonschema.*` diagnostics); (3) hold at least 8 original canonical model-facing examples and
generate a concise model reference (rules, examples, schema pin) with its own pinned hash. The CLI exports both
(`midigenesis mgl schema|examples [--out FILE]`); checked-in copies under docs/mgl/ are drift-checked by CTest.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: mg_core only (`core/json.h`, `core/hash.h` SHA-256, MGL parser/format/preview/compiler, `<regex>` for
`pattern`)

**Storage**: checked-in generated files docs/mgl/mgl-1.schema.json, docs/mgl/model-reference.md

**Testing**: QtTest `tests/unit/test_mgl_schema.cpp` (pins, validator cases, soundness over fixtures, rejection of invalid
fixtures, pattern agreement corpus, maximal plan, examples compile/reproduce/format/schema); CTest `cli.mgl_schema_drift`,
`cli.mgl_examples_drift`, `cli.mgl_schema_usage`; MG-163 step in `tests/core_standalone/mgl_check.cpp`.

**Target Platform**: Windows x64 Debug/Release/core-only

**Project Type**: library + CLI

**Performance Goals**: schema generation and validation of a 1 MiB plan < 1 s Debug

**Constraints**: no network (no remote `$schema` resolution: the `$schema` URI is an identifier only), no Qt in core, existing
fixtures/contracts unchanged (contract gains §9.12 only)

**Scale/Scope**: 2 core headers/sources, CLI additions, 2 docs, 1 unit test, CTest entries

## Constitution Check

I native toolchain PASS; II offline deterministic (canonical dump, pinned hashes) PASS; III no new dependency (std::regex) PASS;
IV MIDI correctness unaffected (examples compiled and validated) PASS; V test-first PASS (planned red phase); VI no claims beyond
tests — schema documented as necessary-not-sufficient PASS; VII original examples, provenance noted PASS. Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/schema.h     # NEW: kMglSchemaId, kMglSchemaRevision, kMglSchemaSha256; mglJsonSchema(), mglSchemaText(),
                                     #      validateJsonSchema(schema, value) -> diagnostics
src/mgl/schema.cpp                   # NEW
include/midigenesis/mgl/examples.h   # NEW: ModelExample{id, purpose, text}; modelExamples(); modelReference(); kModelReferenceSha256
src/mgl/examples.cpp                 # NEW
src/cli/mgl_cli.cpp                  # + `mgl schema [--out FILE]`, `mgl examples [--out FILE]`
docs/mgl/mgl-1.schema.json           # NEW (generated, drift-checked)
docs/mgl/model-reference.md          # NEW (generated, drift-checked)
tests/unit/test_mgl_schema.cpp       # NEW
tests/CMakeLists.txt                 # + cli.mgl_schema_drift, cli.mgl_examples_drift (cmake -E compare_files --ignore-eol)
tests/core_standalone/mgl_check.cpp  # + MG-163 step
specs/147-.../contracts/mgl-ast-v1.md # + §9.12
```

**Structure Decision**: schema and examples in core so the CLI, studio and later assistant/MCP layers serve identical bytes.

## Complexity Tracking

No violations.
