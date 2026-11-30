# Implementation Plan: MG-153 Motif language

**Branch**: `worktree-agent-adefbcd3f17585aff` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Extend MGL v1 themes with interval motifs (`INTERVALS`) and ordered transforms (`TRANSFORM`), add a
`PHRASE` statement of motif/phrase references and rests, and add a resolver (`resolveMotifs`) that
produces exact notes (MIDI pitch or rest, `mg::Rational` lengths), a versioned content identity
(`mot1-` FNV-1a 64), lineage and recurrence lists, refusing cycles, unknown references, out-of-range
results and over-limit expansions with `mgl.motif.*` diagnostics.

## Technical Context

**Language/Version**: C++20 / MSVC x64, /W4 /WX

**Primary Dependencies**: `mg_core` only — `mgl/ast.h`, `mgl/semantic.h` (`pitchToMidi`, `nearestName`), `core/time.h` (`Rational`)

**Storage**: N/A

**Testing**: `tests/unit/test_mgl_motif.cpp` (QtTest, out-of-line slots): golden identities recomputed by an independent FNV-1a in the test, hand-computed transform/phrase oracle, seeded algebraic-law checks (1,000 motifs), cycle fixtures, negative manifest, text/JSON equivalence, canonical roundtrip, seeded parser fuzz; Qt-free smoke in `tests/core_standalone/mgl_check.cpp`

**Target Platform**: Windows x64 (Debug, Release, core-only)

**Project Type**: library module (`src/mgl`)

**Performance Goals**: resolving a 64-level reference chain and a 10,000-item phrase < 1 s Debug

**Constraints**: no Qt/I/O/network; exact integer/rational arithmetic; historical fixtures byte-identical; limits: depth 64, 10,000 resolved items per phrase/motif, factors 1/64..64

**Scale/Scope**: 1 new header/source pair; edits to ast/json/lexer/parser/semantic; ~10 codes

## Constitution Check

Core Qt-free and offline (PASS); deterministic identity with a versioned tag (PASS, principle II); test-first with red log (PASS); no copied melodies — fixtures are original abstract motifs (PASS, VII); historical fixtures preserved (PASS). Post-design: PASS.

## Project Structure

```text
include/midigenesis/mgl/ast.h        # MotifTransform, IntervalMotif, PhraseItem, PhraseStmt; ThemeStmt += intervals, transforms; Document += phrases
include/midigenesis/mgl/motif.h      # NEW: MotifNote, ResolvedMotif, Recurrence, ResolvedPhrase, MotifResolution, MotifOptions,
                                     #      motifIdentity, applyTransform, resolveMotifs
src/mgl/ast_json.cpp                 # schema + canonical JSON
src/mgl/lexer.cpp                    # keywords INTERVALS, PHRASE, REST, TRANSFORM
src/mgl/parser.cpp                   # theme items INTERVALS/TRANSFORM; PHRASE statement
src/mgl/semantic.cpp                 # SymbolTable.phrases; calls resolveMotifs(reportThemeGraph=false)
src/mgl/motif.cpp                    # NEW
tests/unit/test_mgl_motif.cpp        # NEW
tests/fixtures/mgl/motif/            # motifs.mgl, oracle.json, golden.json, cases.json
tests/core_standalone/mgl_check.cpp  # + MG-153 smoke
specs/147-.../contracts/mgl-ast-v1.md # §9.2
```

## Design Notes

- Interval motif: notes = [start]; each step: integer → previous sounding pitch + step; `r` → rest.
- Content: own MOTIF/INTERVALS (both → `mgl.motif.contradiction`), else resolved FROM source; own RHYTHM replaces lengths (count mismatch → `mgl.motif.contradiction` for intervals; MOTIF mismatch stays MG-150's `mgl.sem.contradiction`); own content without rhythm → 1/4 each.
- Transforms (in order): transpose(semitones, −127..127), invert(axis: p → 2·axis − p), retrograde, augment(factor: len·f), diminish(factor: len/f), fragment(from..to, 1-based inclusive). Rests unchanged by pitch ops. Pitch outside 0..127 → `mgl.motif.range`; bad/missing/extra argument → `mgl.motif.argument`; factor outside 1/64..64 → `mgl.motif.factor`; fragment outside 1..n → `mgl.motif.fragment_range`.
- Identity: `mot1-` + hex(FNV-1a-64(`mot1|` + join(items, `;`))), item `<midi>:<n>/<d>` or `r:<n>/<d>`.
- Resolution: memoized DFS with an explicit on-path set (bounded depth 64 → `mgl.motif.too_deep`); a back edge reports `mgl.motif.cycle` once per cycle with the rotated path `A -> B -> A` at the smallest-index member; unresolved items are skipped without cascades. Theme cycles and unknown FROM are reported only when `MotifOptions::reportThemeGraph` (semantic pass passes false — MG-150 already reports them).
- Phrases: items resolved in order; recurrences: one per reference item (ref, source identity = identity of the referenced motif/phrase, identity after item transforms, offset, depth 0) plus nested phrase recurrences flattened with offset added and depth+1. Size > 10,000 → `mgl.motif.too_long`.
- Names: themes and phrases share a namespace (`mgl.motif.duplicate_name`); duplicate phrase names → `mgl.sem.duplicate_name`; unknown ref → `mgl.sem.unknown_reference` with nearest-name hint.

## Complexity Tracking

No violations.
