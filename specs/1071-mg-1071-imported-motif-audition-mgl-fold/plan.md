# Implementation Plan: Imported motif, constraint conflict, audition pair, MGL fold diagnostic and melody relation

**Branch**: `round8/mg-1059-1071-regen` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1071-mg-1071-imported-motif-audition-mgl-fold/spec.md`

## Summary

Extend MG-1070's motif_develop with an explicit voice choice and the `motif.selection_ambiguous` refusal, a hard
landing conflict check (`motif.conflict`) that runs before any change, and an audition pair builder; add an export
writer for the pair (listen/ and key/ folders); add an opt-in MGL compile option that counts octave folds in THEME
DEVELOPMENT (`developStatement` overload with a fold counter, one warning `mgl.compile.development_fold` per statement,
registered in the MGL diagnostic registry and resources); and add the `relation` object to the `melody.vary` MCP tool
output. Defaults leave every existing output byte-identical.

## Technical Context

**Language/Version**: C++20, Qt-free mg_core and the mg_mcp library
**Primary Dependencies**: MG-1070 (figureFromNotes, answer, alternateEnding, placeDevelopment), MG-1060
(studyEligibility), MG-1059 (extraProtected in makeScopedProposal), mgl directives/compiler/diagnostic registry,
`resources/mgl/diagnostics.json`, mcp melody tools (`src/mcp/tools/melody_tools.cpp` after MG-1030), export file
writing (MG-1025 durable writer), midi writer
**Storage**: audition pair files under a caller folder; tests under the build tree
**Testing**: `core.motif_import_standalone` (new, AC04/AC05/AC06 product side + oracle driver for the imported hook),
`core.mgl_fold_standalone` (new), `unit.mcp_melody` (extended), MGL compile fixtures and diagnostic registry/census
tests rerun, `tests/fixtures/mcp/interop/tools.catalog.txt` updated for the new output property
**Target Platform**: Windows x64 of record
**Project Type**: core + MCP library changes
**Constraints**: default outputs byte-identical (FR-006, FR-007); no new module edge (mgl -> generators, mcp ->
generators, export -> generators recorded); no CLI change (S20 belongs to another group); implement after MG-1070
**Scale/Scope**: about 300 lines product, about 450 lines test

## Constitution Check

| Principle | Status |
|-----------|--------|
| II Offline deterministic core | Pass: no provider; audition order from a recorded seed. |
| IV Verified MIDI correctness | Pass: imported hook compared through the independent oracle. |
| V Test-first | Pass: expected relation objects and fold counts written before code. |
| VI Honest quality / no fabricated listening | Pass: AC06 stays `manual`; no rating produced. |
| VII Privacy | Pass: imported songs study-ineligible; reports carry ids/positions/counts only. |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/generators/motif_develop.h  # VoiceChoice, checkLandingConflict, AuditionPair, makeAuditionPair
src/generators/motif_develop.cpp
include/midigenesis/export/audition_pair.h      # writeAuditionPair (new)
src/export/audition_pair.cpp                    # (new) listen/ A.mid, B.mid; key/ key.json (order, seed); form.txt
include/midigenesis/mgl/directives.h            # developStatement overload with fold count
src/mgl/directives.cpp                          # fold counting (foldMidi changes counted)
include/midigenesis/mgl/compiler.h              # CompileOptions::developmentFoldDiagnostics (default false)
src/mgl/compiler.cpp                            # emit mgl.compile.development_fold at the developStatement call site
src/mgl/diagnostic_registry.cpp                 # register the code ('w', 'a')
resources/mgl/diagnostics.json                  # code text
src/mcp/tools/melody_tools.cpp                  # vary: relation object + schema property
tests/fixtures/mcp/interop/tools.catalog.txt    # updated output schema line (if the catalog lists output schemas)
tests/core_standalone/motif_import_check.cpp    # (new)
tests/core_standalone/motif_import/MotifImportOracle.cmake  # (new) oracle compare of the selected hook
tests/core_standalone/mgl_fold_check.cpp        # (new)
tests/unit/test_mcp_melody.cpp                  # relation cases
tests/regen_scope.cmake                         # registrations
```

## Design

1. **Voice choice**: `SourceSelection.voice` in {`unset`, `highest`, `lowest`, `range`}; with `unset`, if any onset holds
   more than one note → `motif.selection_ambiguous` with voices listed (per distinct pitch band: the highest-per-onset
   line and the lowest-per-onset line, each with pitch range and count); MG-1070's default becomes `unset` for imported
   songs (`source` = `smf-import`) and `highest` otherwise (MG-1070 behaviour unchanged for generated songs).
2. **Hook protection**: development around an imported hook passes the hook note ids as `extraProtected` to
   `placeDevelopment`/`makeScopedProposal`; bass/drums accompaniment uses MG-1059 regeneration with the hook track
   unselected (and the same extraProtected post-check).
3. **Conflict**: `checkLandingConflict(song, track, EndingSpec|AnswerSpec, landingTick)` → `motif.conflict` when the
   chord sounding at the landing onset is locked (chord lock or region lock with the chords kind) and the landing pc is
   not in its pitch classes; runs before any note is computed. Register conflicts reuse MG-1070 `motif.range`: a hard register is an `AnswerSpec` with the requested low/high and
   `allowOctave = false`.
   Cancel = dropping the proposal (nothing committed); test compares head hashes (memory store).
4. **Audition pair**: `makeAuditionPair(source figure, variation notes, seed)` → two Compositions of equal length
   (repetition = source repeated; variation = source then variation, each laid over two equal spans; a variation that
   does not fit the span was already refused by MG-1070), program 0, source velocities; order = seed's
   first bit (RandomStream); `writeAuditionPair(pair, outDir)` writes `listen/A.mid`, `listen/B.mid`, `listen/form.txt`
   (choices A, B, tie, neither; "covers only the actual listeners"), `key/key.json` (order, seed). Evidence state
   `manual` recorded in the feature's evidence notes.
5. **Fold diagnostic**: `developStatement(items, dev, statement, key, int* folded)`; the existing 4-argument function
   calls it with nullptr (byte-identical). compiler.cpp: when `developmentFoldDiagnostics` and folded > 0, push warning
   (theme, statement, development, count, theme location).
6. **melody.vary relation**: computed after `gen::vary` from `in` and `out` (onset map); added as `relation` key in
   the result; schema via `melodyOutput({{"relation", relationSchema}})` for vary only; `tool_version` unchanged
   (additive output, research R3).

## Tests

| Scenario | Check |
|---|---|
| US1, SC-001 | test writes a 2-voice Lead + Bass SMF, imports, selects highest voice bars 1-4, generates bass/drums + answer; oracle driver compares hook tuples; ambiguous selection refused; studyEligibility false |
| US2, SC-002 | locked G7 at landing, landing degree 1 hard → `motif.conflict`; register → `motif.range`; cancel; head hash equal 3 of 3 |
| US3, SC-003 | writeAuditionPair: two files equal length, key outside listen/, form has 4 choices |
| US4, SC-004 | 3 fixtures with hand-computed relation objects; existing vary fixtures byte-equal except `relation` |
| US5, SC-005 | THEME with DEVELOPMENT sequential at pitch 126: option off → bytes equal; on → one warning, count 2; no-fold theme → none |
