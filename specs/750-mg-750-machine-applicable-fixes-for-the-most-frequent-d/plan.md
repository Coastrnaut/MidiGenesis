# Implementation Plan: Machine-applicable fixes for the most frequent MGL diagnostics

**Branch**: `feat/mg-759-751-relations-fixes` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/750-mg-750-machine-applicable-fixes-for-the-most-frequent-d/spec.md`

## Summary

`mgl::Diagnostic` gains an optional `fixes` list. One core module (`fixits`) computes, after validation, at most one
fix per diagnostic of 14 covered codes from the diagnostic itself (code, message, hint, location, JSON path) and the
exact input text; it never changes the document. `mgl::checkPlan` attaches the fixes, so the three validation surfaces
(legacy `midigenesis mgl validate --json`, MCP `mgl_validate`, studio plan commands) receive them and serialise them
with one shared function `mgl::fixesToJson`. A shared `applyFix` applies a fix to text (or a JSON document) and
refuses overlapping or out-of-range edits.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake

**Primary Dependencies**: `mgl::checkPlan` (include/midigenesis/mgl/editor.h), `mgl::nearestName`
(include/midigenesis/mgl/semantic.h), `roleFromName`/`roleName` (core/score.h), the MG-735 seed table
(`diagnosticSeeds`, `seedInstance`, include/midigenesis/mgl/diagnostic_registry.h)

**Storage**: none (fixes are computed per validation); the coverage report is a committed fixture
`tests/r6/mgl/fixits/results.json`

**Testing**: `core.r6_mgl_fixits` and `core.r6_mgl_fixits_no_new_errors` (mg_core_tests programs under
tests/r6/mgl/fixits/), `cli.r6_mgl_validate_fix_json` (cmake -P over `midigenesis mgl validate --json`, the
studio plan command and the MCP `mgl_validate` result through `midigenesis_ws studio` / the MCP host test hook)

**Target Platform**: Windows x64

**Project Type**: desktop app with a Qt-free core and CLIs

**Performance Goals**: fix computation adds less than 5% to `checkPlan` time on the R6-004 songs (non-gating)

**Constraints**: Qt-free core; existing diagnostics byte-identical when no fix applies; additive JSON only

**Scale/Scope**: 14 codes, at least 20 seeded plans each

## Constitution Check

- I toolchain C++/CMake PASS. II offline deterministic core: pure functions over text PASS. III engines untouched PASS.
  IV MIDI correctness: not touched PASS. V test-first: three named tests written before the fixers PASS. VI honest
  claims: coverage measured on seeded plans only, reported per code; no claim about real-model repair rates PASS.
  VII no copied music PASS. Qt-free core: fixits lives in src/mgl (mg_core). Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/750-mg-750-machine-applicable-fixes-for-the-most-frequent-d/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/mgl-fixits.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/diagnostic.h   # Fix, FixEdit; Diagnostic::fixes (default empty)
include/midigenesis/mgl/fixits.h       # fixedCodes, computeFix, attachFixes, applyFix, fixesToJson
src/mgl/fixits.cpp
src/mgl/editor.cpp                     # checkPlan attaches fixes after boundDiagnostics
src/cli/mgl_cli.cpp                    # validate --json: "fixes" from fixesToJson (only when non-empty)
src/mcp/mgl_tools.cpp                  # mgl_validate: same; schema gains optional "fixes"
src/cli/studio_plan.cpp                # plan diagnostics: same
tests/r6/mgl/fixits/                   # fixits_check.cpp, fixits_no_new_errors_check.cpp, fixit_seeds.h,
                                       # validate_fix_json.cmake, results.json, golden/
docs/lab/engineering/rounds/round6/contracts/mgl-fixits.md   # contract copy (evidence_expected)
```

**Structure Decision**: fixes are derived after validation from the diagnostic and the text, so no emitter in the
parser, semantic or arrangement stages changes (existing text and codes stay byte-identical by construction).

## Design

1. **Data**: `FixEdit {start, end, replacement}` (text, UTF-8 byte offsets into the exact input, half-open) or
   `{pointer, value}` (JSON input). `Fix {rationale, edits}`. `Diagnostic::fixes` (vector, default empty).
2. **Covered codes and strategies** (ranking in research.md):
   - nearest name (replace the offending word found at or after the diagnostic's byte offset, whole word, case
     style of the source kept): `mgl.sem.unknown_engine`, `mgl.sem.unknown_reference`, `mgl.sem.unknown_scale`,
     `mgl.arr.unknown_instrument` (suggestion = the diagnostic's own "did you mean X?" hint, so the fix and the hint
     never disagree), `mgl.sem.unknown_role` (nearestName over the role names), `mgl.sem.unknown_param`
     (nearestName over the hint's "allowed: a, b" list), `mgl.parse.bad_enum` (nearestName over the allowed values
     the hint lists, when it lists them);
   - `mgl.sem.duplicate_name`: rename the later declaration's name to `<name>_2` (first unused suffix);
   - `mgl.parse.unclosed_block`: insert `}` at the end of the text, or before the statement keyword the message
     names ("not closed before X": before the first line after the brace that starts with X);
   - `mgl.parse.missing_header`: insert `MGL 1\n` at the start (after a BOM);
   - `mgl.parse.duplicate_statement`: delete the repeated statement's line;
   - `mgl.sem.param_range`, `mgl.sem.range`: replace the out-of-range number after the diagnostic's offset with the
     nearest bound ("outside a..b" in the message, or "allowed: a..b" in the hint);
   - `mgl.arr.channel_conflict`: replace the second track's `CHANNEL n` value with the lowest channel 1..16 (not 10)
     that no CHANNEL statement uses.
   A strategy that cannot find its span or a candidate offers no fix.
3. **JSON input**: the nearest-name codes whose diagnostic path ends at the offending value get a pointer edit
   (pointer = the diagnostic path, value = the suggestion); others get no fix.
4. **Attach**: `checkPlan` calls `attachFixes(diagnostics, text)` after `boundDiagnostics`; diagnostics after a
   `mgl.too_many_diagnostics` entry get none.
5. **Apply**: `applyFix(text, fix)` sorts edits, refuses overlaps or offsets beyond the text (`fix.overlap`,
   `fix.range`; library errors only, never emitted as diagnostics), returns the new text; `applyFixJson` for
   pointer edits.
6. **Serialise**: `fixesToJson(d)` = `[{"rationale", "edits": [{"start","end","replacement"} | {"pointer","value"}]}]`;
   each surface writes `fixes` only when non-empty (FR-005).
7. **Seeds**: tests/r6/mgl/fixits/fixit_seeds.h builds at least 20 plans per code: structural codes from the MG-735
   seeds (`seedInstance` variants 0..24); nearest-name codes from deterministic misspellings (drop, swap, double one
   letter at fixed positions) of real candidate names (engines, roles, instruments, scales, declared names, params).

## Fixtures and seeds (fixed before implementation)

- Misspelling positions: for a candidate of length n, variants k = 0..: drop letter k % n, swap letters k % (n-1) and
  k % (n-1) + 1, double letter k % n; a variant equal to a valid name is skipped.
- results.json: per code `{seeded, offered, applied_clean, new_errors}`, regenerated by the core test with
  `--write` and compared byte for byte otherwise.

## Traceability

| Scenario | Test | Evidence |
|---|---|---|
| US1 1-5 | core.r6_mgl_fixits | .autonomy/evidence/MG-750/<run>/test-fixits.log |
| US2 1-3 | core.r6_mgl_fixits_no_new_errors | .autonomy/evidence/MG-750/<run>/test-no-new-errors.log |
| US3 1-4 | cli.r6_mgl_validate_fix_json | .autonomy/evidence/MG-750/<run>/test-cli.log |

## Assumptions

- The nearest-name rule is the existing `nearestName` (case-insensitive edit distance at most max(2, length / 3),
  ties by lexical order), the rule the hints already use; the clarification's distance wording is aligned to it in
  the spec (plan-time correction, FR-007).

## Known issues

- `lint.range.role_gate` (taxonomy) is a lint finding, not a validation diagnostic: follow-up.
- `mgl.parse.unexpected_token`, `mgl.compile.engine_failed`, `mgl.patch.overlap` (taxonomy) have no single mechanical
  edit: no fixer.

## Implementation decisions (reversible, lead, 2026-12-06)

- Plain `midigenesis mgl validate PLAN --json` (without `--lint`) now prints `{ok, diagnostics}` on stdout (the MCP
  `mgl.validate` shape with the CLI's diagnostic fields and the offered `fixes`); the stderr text and the exit code are
  unchanged. Before MG-750 `--json` was accepted and ignored there, so no earlier consumer read JSON from it.
- `checkPlan` attaches fixes to its bounded list and to the preview report's own copy (the `--lint --json` path prints
  the preview's diagnostics).
- The studio plan diagnostic schema documents the optional `fixes` array (no required field added; FR-005).
- Byte-compared goldens are LF in the repository (`.gitattributes`), and the tests compare with CR removed.
