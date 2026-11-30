# Implementation Plan: MG-156 Canonical formatter

**Branch**: `worktree-agent-adefbcd3f17585aff` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/mgl/format.h` + `src/mgl/format.cpp`: `formatText(Document)` prints canonical MGL
text for every v1 construct (including MG-152..155 additions) or refuses unrepresentable values;
`formatSource(text-or-JSON, target)` parses (migrating old JSON), formats as text or canonical JSON and reports
dropped comments; `detectVersion` / `migrateJson` with an injectable step registry whose built-in step
migrates the round-1 song-plan JSON (version 0) to MGL 1. The lexer reports a comment count; the JSON loader
normalizes `clear` without `target` to `all`; the harmony parser accepts a keyword-named harmony.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only — `mgl/ast.h`, `mgl/parser.h`, `mgl/lexer.h`, `core/json.h` (`Json::dump`), `theory` (`spellPitchClass`, `keyPrefersFlats`) for tonic spelling in migration; `<charconv>` shortest fixed formatting

**Storage**: N/A

**Testing**: `tests/unit/test_mgl_format.cpp` (QtTest, out-of-line slots): all fixture folders round-trip, hand-written golden canonical text `tests/fixtures/mgl/format/reference_plan.canonical.mgl` from a loose input `reference_plan.loose.mgl`, seeded generator of 1,000 random ASTs, idempotence, text↔JSON byte stability, unrepresentable refusals, comment policy, migration oracle fixtures `legacy_*.json` + `*.expected.json`, refusal manifest `migrate_cases.json`, injected multi-step registry; Qt-free smoke

**Target Platform**: Windows x64 (Debug, Release, core-only)

**Project Type**: library module (`src/mgl`)

**Performance Goals**: 1,000 random plans format+parse < 5 s Debug

**Constraints**: no Qt/I/O/network; historical fixtures byte-identical; additive lexer field only

**Scale/Scope**: 1 header/source pair; small edits to lexer/parser/ast_json

## Constitution Check

Qt-free, offline (PASS); deterministic canonical output (PASS, principle II); migrations explicit and reported, refusals typed — no silent reinterpretation (PASS, VI honesty); test-first (PASS); fixtures preserved (PASS). Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/format.h     # NEW: FormatResult, formatText, formatSource, MigrationStep/Registry/Result, detectVersion, migrateJson
src/mgl/format.cpp                   # NEW
include/midigenesis/mgl/lexer.h      # LexResult += comments
src/mgl/lexer.cpp                    # count comments
src/mgl/parser.cpp                   # HARMONY <keyword-name> { ... }
src/mgl/ast_json.cpp                 # clear op without target loads as "all"
tests/unit/test_mgl_format.cpp       # NEW
tests/fixtures/mgl/format/           # golden, loose, legacy plans + oracles, migrate_cases.json
tests/core_standalone/mgl_check.cpp  # + MG-156 smoke
specs/147-.../contracts/mgl-ast-v1.md # §9.5 formatter + versioning
```

## Design Notes

- Text layout per spec clarification; numbers via `std::to_chars(chars_format::fixed)` shortest; refuse > 18 digits on either side of the point (lexer limit) with `mgl.fmt.unrepresentable`.
- Names in identifier-only positions (ENGINE, PARAM names, FOLLOW HARMONY target, harmony name when not followed by `{`… handled by parser fix, override ENGINE) that are keywords → `mgl.fmt.unrepresentable`.
- Strings: escape `"`, `\`, `\n`, `\t`, `\r`, other controls as `\u{X}`; other UTF-8 bytes raw.
- `formatSource(source, OutputForm::Text|Json)`: JSON input → `Json::parse` → `migrateJson` → `fromJson`; text input → `parseText`; diagnostics from each stage; note `mgl.fmt.comments_dropped` with count when the lexer saw comments; migration notes forwarded.
- Migration: `detectVersion` (int version, 0 for legacy signature, error otherwise); `migrateJson` applies registry steps from detected to `kMglVersion`, refusing gaps (`mgl.migrate.no_path`), newer (`mgl.migrate.newer_version`), unsupported (`mgl.migrate.unsupported_version`), invalid version field (`mgl.migrate.bad_version`), unknown document (`mgl.migrate.unknown_format`); built-in step `round1_song_plan_to_mgl1`.
- Codes: `mgl.fmt.unrepresentable`, `mgl.fmt.comments_dropped` (note), `mgl.migrate.*`, `mgl.migrate.dropped_field` (note), `mgl.migrate.invalid_legacy`.

## Complexity Tracking

No violations.
