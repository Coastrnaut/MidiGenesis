# Implementation Plan: MG-3004 Motif details

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Extend the motif report of `studio melody motifs` (MG-1648) with occurrence details: bar ranges usable by `render --loop-bars`, section labels, labelled relatives (transposed, rhythm-changed), a static flag, and an optional chosen start (`start`, `start_notes` with `track`) whose figure is read even when it does not repeat, with pickup handling. Discovery itself (which figures are motifs and ostinatos) is unchanged; all new fields are additive.

## Technical Context

**Language/Version**: C++20
**Primary Dependencies**: mg_core analysis (motif discovery), the studio command layer (`midigenesis_studio_core`)
**Storage**: none
**Testing**: core standalone program cases in `tests/analysis/` plus the existing `backlog.cap_0234.ac01_untagged_motif_found_ostinato_not` and `cli.studio_melody_motifs_shared`, which must keep passing unchanged
**Target Platform**: Windows x64 of record; Linux and macOS development
**Project Type**: Qt-free core library plus CLI/studio command
**Performance Goals**: relatives search O(n x places) per motif on one part's melody line; capped at 32 listed
**Constraints**: offline; existing JSON fields byte-for-byte equal for songs without a chosen start; no metric/registry change
**Scale/Scope**: edits in 3 source files, 1 new test file, CMake registration, interface index regeneration

## Constitution Check

- I toolchains: C++20 only. PASS
- II offline deterministic core: read-only analysis; no I/O in mg_core. PASS
- III modular, Qt-free: changes in `src/analysis` and the studio command layer only. PASS
- IV MIDI correctness: bars from `TimeMap::tickToBar`, positions via `positionAt`/`formatPosition`, bar lines via `barToTick`; metre changes honoured. PASS
- V proportionate verification: planted melodies with exact expectations, 5 planted wrong reports, existing motif tests unchanged. PASS
- VI honest claims: a description of the notes, no judgement (the existing contract sentence stays). PASS
- VII provenance: made-up melodies only. PASS

Post-design: PASS.

## Project Structure

### Documentation

```text
specs/3004-mg-3004-cap-evaluation-metrics-motif-details-eng/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/motif-details.md
└── tasks.md
```

### Source Code

```text
include/midigenesis/analysis/motif_discovery.h   EDIT add Occurrence fields to MotifPlace (bars, pickup, downbeat bar),
                                                      MotifRelative, DiscoveredMotif::relatives/relativesTruncated/staticPitch,
                                                      DiscoveredOstinato::staticPitch, ChosenStart, MotifDiscovery::chosen,
                                                      discoverMotifs(c, track, std::optional<ChosenStart>)
src/analysis/motif_discovery.cpp                 EDIT relatives search after discovery (discoverInTrack keeps its order and
                                                      results), occurrence annotation, static flag, chosen motif, JSON fields
src/cli/studio/studio_song_measure.cpp           EDIT motifsCatalog params `start`, `start_notes`; output descriptions;
                                                      cmdMelodyMotifs parses them (refusals studio.usage.params / studio.usage.start)
tests/analysis/motif_details_check.cpp           NEW  planted melodies, cases relatives, chosen, occurrences, planted
tests/analysis/CMakeLists.txt                    EDIT register program and 4 entries
tests/r6/end_user_paths/honesty-reasons.json     EDIT reviewed entry
tests/resources/generated/reference/interfaces/interface-index.json  REGENERATED (params schema change)
```

Code read for this plan:
- `src/analysis/motif_discovery.cpp:15-46`: `Key` = (pitch, onset offset, duration) per note; `figureAt`, `placeAt` (start, end, note ids, tagged), `pitchesAt`; `:47` `searchable` (no drums/percussion/channel 10, notes present); `:51` `discoverInTrack` on `melodyLine(t)` (highest note per start), ostinatos first, then motifs longest first with `covered`; `:117-136` `discoverMotifs` with `melodyTrack(c, track)` validation and sorting; `:138-180` `motifDiscoveryJson` writes `start`, `position` (`formatPosition(c.timeMap.positionAt(p.start))`), `end`, `note_ids`, `tagged`.
- `src/cli/studio/studio_song_measure.cpp:40-46` `trackParam` (string digits, error studio.usage.track); `:81-95` `cmdMelodyMotifs` (shared list only without `track`); `:96-118` `motifsCatalog` (params `branch`, `track`, additionalProperties false; output schema `mg.studio.melody_motifs/1`).
- `src/cli/main.cpp:1164-1180` `render --loop-bars A-B`: two 1-based bar numbers joined by '-'; the report's `loop_bars` uses exactly this form.
- `tests/analysis/CMakeLists.txt:158-166` `song_measure_check motifs` (`backlog.cap_0234.ac01...`) and `tests/cli/studio_melody_motifs_shared.cmake` (`cli.studio_melody_motifs_shared`): existing expectations stay as they are (SC-003).
- `include/midigenesis/core/time.h:55,99`: `formatPosition`, `positionAt`.

**Structure Decision**: extend the existing module and command rather than a new report, because the asks are about this report's details; keep every existing field and add new keys only.

**Split (proposed in spec Notes)**: MG-3004a = tasks of US1 and US3 (relatives, bars, annotations, static); MG-3004b = US2 tasks (chosen start, pickup). The tasks are ordered so MG-3004a builds alone.

## Complexity Tracking

None.
