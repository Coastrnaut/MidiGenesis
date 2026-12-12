# Implementation Plan: Motif identity - hook answer, rhythmic variation and phrase ending

**Branch**: `round8/mg-1059-1071-regen` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1070-mg-1070-motif-identity-hook-answer-rhythmic/spec.md`

## Summary

A new Qt-free unit `generators/motif_develop` builds a `NoteFigure` from actual notes (`figureFromNotes`: exact
pitches, scale degrees in the sounding key, relative onsets, the selected range as span) and offers three developments
with a per-pair relation report: `answer` (real or diatonic, range refusal or allowed octave alternative),
`varyRhythm` (displacement, dotted pairing, rational augmentation/diminution, rotation; reusing the MG-223 time
transforms through an index-as-degree figure so pitches never round) and `alternateEnding` (deterministic seedless
final-beat rewrite with an MG-1054 `motif.landing` finding). Results are placed into the song only through MG-1059's
`makeScopedProposal` with a tick-range scope. `motif_transforms.*` gains only `dottedPairs` (new function, not in the
catalog) so MG-223 outputs stay byte-identical.

## Technical Context

**Language/Version**: C++20, Qt-free mg_core
**Primary Dependencies**: motif_transforms (MG-223: validate, displace, augmentRational, diminishRational,
rotateRhythm), core TimeMap/KeySignature/theory scales, MG-1054 `analysis::Finding`, `locateNotes`, `locationText`
(edge generators -> analysis already recorded), MG-1059 `makeScopedProposal`, `RegenScope`
**Storage**: none
**Testing**: `core.motif_develop_standalone` (new): hand note-pair table (AC01), worked tick tables (AC02), ending
boundary records and landing findings (AC03); `unit.motif_transforms` and catalog fixtures rerun unchanged
**Target Platform**: Windows x64 of record
**Project Type**: core library addition
**Constraints**: MG-223 catalog/test bytes unchanged (FR-007); no new module edge; implement after MG-1059 (API) and
MG-1054
**Scale/Scope**: about 350 lines product, about 400 lines test

## Constitution Check

| Principle | Status |
|-----------|--------|
| II Deterministic core | Pass: no seed needed; all operations deterministic. |
| IV Verified MIDI correctness | Pass: relations measured on note pairs, not labels. |
| V Test-first | Pass: hand tables written before code. |
| VI Honest quality | Pass: landing finding from notes; advisory for open endings. |
| VII No artist imitation | Pass: synthetic hooks written in the test. |

Post-design re-check: Pass.

## Project Structure

```text
include/midigenesis/generators/motif_develop.h   # SourceSelection, NoteFigure, AnswerSpec, RhythmRelation,
                                                 # EndingSpec, RelationPair, RelationReport, functions (new)
src/generators/motif_develop.cpp                 # (new; added to the generators unit sources)
include/midigenesis/generators/motif_transforms.h  # + Result<Figure> dottedPairs(const Figure&)
src/generators/motif_transforms.cpp              # + dottedPairs (no catalog entry)
tests/core_standalone/motif_develop_check.cpp    # (new)
tests/core_standalone/motif_develop/*.txt        # hand tables (pairs, ticks, endings)
tests/regen_scope.cmake                          # registration line
```

## Design

1. **figureFromNotes(song, selection)**: selection = track, [begin, end), optional pitch range, voice choice (MG-1071
   adds the ambiguity refusal; here: highest note per onset when several notes share an onset). Notes with onset in
   range; `NoteFigure{figure (MG-223 Figure, degree = note index), pitches, scaleDegrees, chromatic flags, begin}`;
   span = end - begin; refuses `motif.invalid` for no notes.
2. **answer(nf, AnswerSpec{targetBegin, real semitones | diatonic steps, allowOctave, low, high})**: per note pitch' =
   pitch + semitones, or degreePitch(deg + steps) + chromatic offset (degree below for chromatic notes, key at onset);
   onset' = targetBegin + rel. Range check over all notes; if out and allowOctave: shift all by the smallest k*12 that
   fits (k minimal |k|, toward the range), else `motif.range` naming the first offending note. Report pairs.
3. **varyRhythm(nf, RhythmRelation)**: kinds displacement(offset), dotted, augment(p, q), diminish(p, q),
   rotate(k). Implemented on `nf.figure` with MG-223 functions (`displace`, `dottedPairs`, `augmentRational`,
   `diminishRational`, `rotateRhythm`); pitches restored by index; post-check: last note end <= span else
   `motif.overrun`, duration < 30 or <= 0 `motif.invalid`, locked note changed `motif.locked` (MG-223 errors pass
   through). Pitch sequence: pitches are restored by note index, so the sequence is kept by construction (cyclically rotated for
   displacement, FR-003); the test compares it with the hand table.
4. **alternateEnding(nf, EndingSpec{beats = 2, landingDegree | open})**: boundary = span - beats*beat; notes before
   kept; final notes keep onsets/durations; pitches step by scale steps from the last kept note toward the landing
   degree (nearest octave), last = landing degree nearest previous; `open` = each final note +1 scale step.
   Landing evaluation `landingFinding(song, track, lastNote, spec)` → `analysis::Finding{code "motif.landing",
   severity hard|advisory, status met|violated, requested "degree N" | "open", actual "degree M" from the notes,
   location via locateNotes}`.
5. **Placement**: `placeDevelopment(base, token, track, notes, scope)` → copy base, remove unlocked notes of the track
   starting in scope, insert developed notes (new ids), then `makeScopedProposal(base, token, result, scope)` so
   locks and outside notes are post-checked (MG-1059).

## Tests

| Scenario | Check |
|---|---|
| US1-1/2, SC-001 | 4-bar hook (C major, 480 PPQ) locked; real +5 at bar 5 and diatonic +3: pairs equal `pairs_*.txt`; hook unchanged in the proposal result |
| US1-3 | answer +24 leaving the Lead range: `motif.range`; with allowOctave: shift reported |
| US2, SC-002 | one-bar phrase: displacement 240, dotted, augment 3/2 (refused overrun on a full bar), diminish 1/2, rotate 1 - each equals `ticks_*.txt`; duration+rest sum = 1920 |
| US2-2/3 | locked note under displacement: `motif.locked`; overrun: `motif.overrun`; zero duration: `motif.invalid` |
| US3, SC-003 | repeated 2-bar motif, ending landing 1: met; planted last note degree 2: violated; open: advisory |
| SC-004 | `unit.motif_transforms` + catalog fixtures unchanged |
