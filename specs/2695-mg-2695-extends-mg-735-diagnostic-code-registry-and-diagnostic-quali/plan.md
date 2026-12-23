# Implementation Plan: Diagnostic messages name the offending text (MG-2695)

**Branch**: `feat/r7-g047-mgl` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Change the message text (only) of thirteen MGL error codes so each names its offending token or value, which lifts
their MG-735 census Q3 to 1.000, and prove the already-emitted `mgl.compile.no_effect` with a named test. Codes,
severities, stages, locators and hints stay as they are. The two generated goldens (census table, diagnostic registry
plus its manifest digest) are regenerated with their documented commands.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core only (src/mgl lexer, parser, semantic, harmony, timeline, arrangement, schema,
transaction, fixits)
**Storage**: N/A
**Testing**: CTest; one new core check program `mgl_diag_messages_mg2695_check` (tests/mgl/core_standalone) registered as
`backlog.r8_422.ac01`, `backlog.r8_422.ac02`, `backlog.r8_422.ac03` (one subcommand each, each with a planted fault);
existing `core.r6_mgl_diag_quality`, `governance.r6_mgl_diag_registry_fresh`, `core.r6_mgl_diag_registry` and the
fix-it and MGL suites re-run
**Target Platform**: Windows x64 (Linux/macOS dev platforms build the same core)
**Project Type**: library + CLI
**Performance Goals**: string building on error paths only
**Constraints**: Qt-free core, offline, deterministic; no code renamed or reused; MGL corpus and formatter output
byte-identical; census seeds unchanged
**Scale/Scope**: about 13 message edits in 8 files, one test program

## Constitution Check

- Principle I (Windows primary, platform seams): no platform code. PASS
- Qt-free core: all changes in src/mgl (mg_core). PASS
- Offline default, no provider: none used. PASS
- Diagnostic codes never renamed or reused: only message text changes. PASS
- Fixture hashes and goldens preserved or named: two generated goldens change and are named (census table, registry
  and its manifest digest); MGL corpus untouched. PASS
- Spec Kit workflow: this folder. PASS

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2695-mg-2695-extends-mg-735-diagnostic-code-registry-and-diagnostic-quali/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/messages.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/mgl/semantic.cpp      unknown_scale (KEY, SCALE)
src/mgl/harmony.cpp       unknown_scale (MODULATE), cadence_mismatch
src/mgl/parser.cpp        bad_enum (token as written)
src/mgl/lexer.cpp         invalid_escape, non_ascii, unterminated_string, word_too_long
src/mgl/schema.cpp        jsonschema const, enum, pattern
src/mgl/timeline.cpp      ppq_indivisible
src/mgl/transaction.cpp   tx.schema.version
src/mgl/arrangement.cpp   too_many_tracks
src/mgl/fixits.cpp        unknown_scale message contract documented (first quote = stored scale)
tests/mgl/core_standalone/mgl_diag_messages_mg2695_check.cpp, tests/mgl/CMakeLists.txt
tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md (regenerated)
resources/mgl/diagnostics.json, resources/MANIFEST.json (regenerated digest)
```

**Structure Decision**: edit each emitter in place; no new module, header or public type.

## Complexity Tracking

None.
