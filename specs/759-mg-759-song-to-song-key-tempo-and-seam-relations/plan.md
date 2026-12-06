# Implementation Plan: Song-to-song key, tempo and seam relations

**Branch**: `feat/mg-739-760-diag-boundary` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/759-mg-759-song-to-song-key-tempo-and-seam-relations/spec.md`

## Summary

An album relation plan record (`mg.album.relations/1`) with validation, stored beside the album bible; pure analysis
functions that measure each adjacent pair (realised key from notes only, realised tempo at the seam) and each seam
(4-bar windows joined into a two-section composition and scored with the MG-756 section-seam metrics, plus key
distance and tempo ratio); and the studio command `midigenesis_ws studio album relations --json [--plan FILE]`.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake

**Primary Dependencies**: `analysis::estimateKey(c, KeyEvidence::NotesOnly)` (include/midigenesis/analysis/analysis.h), MG-756 `analysis::seamReport` (include/midigenesis/analysis/seam_metrics.h), composer `Album`/`Bible` (include/midigenesis/composer/album.h), MG-695 album checks (album_metrics.h), studio album commands (src/cli/studio_album_export.cpp)

**Storage**: the relation plan is an optional `relations` object in the album JSON (workspace album store), validated by `validateAlbum`

**Testing**: `core.r6_album_relations`, `core.r6_album_seams` (mg_core_tests programs under tests/r6/autonomy/album_relations/), `cli.r6_album_relations` (cmake -P script driving midigenesis_studio_core on a scratch workspace)

**Target Platform**: Windows x64

**Project Type**: desktop app with Qt-free core and CLI

**Performance Goals**: an album of 16 tracks measured in under 2 s

**Constraints**: Qt-free core; deterministic JSON; existing studio exit classes; no new exit codes

**Scale/Scope**: 2-16 tracks, 1-15 pairs

## Constitution Check

- I toolchain C++/CMake PASS. II offline deterministic core: pure functions over Composition and Album PASS. III
  engines untouched PASS. IV MIDI correctness: read only PASS. V test-first: three named tests before code PASS. VI
  honest claims: metrics are guards recorded `unchecked`, `not_measured` never counted as pass PASS. VII no copied
  music (R6-004 songs are project-written) PASS. Qt-free core: analysis and composer are mg_core modules; cli is
  Qt-free and links mg_core only. Post-design: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/759-mg-759-song-to-song-key-tempo-and-seam-relations/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/album-relations.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/album_relations.h   # measurePair, measureSeam, keyRelationOf, relationsReportToJson
src/analysis/album_relations.cpp
include/midigenesis/composer/autonomous_album_plan.h  # RelationPlan, parse/validate/toJson, defaultPlan
src/composer/autonomous_album_plan.cpp
src/composer/album.cpp                            # optional `relations` field in the album JSON (validated)
src/cli/studio_album_relations.cpp                # studio album relations
src/cli/studio_sources.cmake                      # add the new handler
src/analysis/album_relations.cpp (album-scope R6-006 cards) # album seam metric ids recorded `unchecked`
tests/r6/autonomy/album_relations/                # relations_check.cpp, seams_check.cpp, cli_relations.cmake, albums/
```

**Structure Decision**: measurement in analysis (below composer), the plan record in composer (where the album
lives), the command beside the other album commands.

## Design

1. **Relation plan** `mg.album.relations/1`: `{"schema", "pairs": [{"key": REL, "tempo": {"relation":
   "band"|"half_double"|"free", "min", "max"}, "seams": {"<metric id>": [min, max]}}]}` with one entry per adjacent
   pair. REL in `same|relative|dominant|subdominant|step|free`. Validation errors (album diagnostics):
   `ws.album.relations.schema`, `ws.album.relations.pairs` (count != tracks - 1), `ws.album.relations.relation`
   (unknown name), `ws.album.relations.band` (min > max, non-finite, ratio <= 0, unknown seam metric id). Default plan
   = every pair all `free`, no bands.
2. **Key relation measured** from `estimateKey(song, NotesOnly)` of both songs: tonic interval d = (t2 - t1) mod 12.
   `same`: same tonic and mode. `relative`: one major and one minor with the minor tonic 9 semitones above the major
   tonic. `dominant`: d = 7. `subdominant`: d = 5. `step`: d in {1, 2, 10, 11}. Other modes compare by tonic only.
   Measured fields: estimated keys, circle-of-fifths distance (0..6, relative majors), profile distance 1 - r of the
   Krumhansl-Kessler profiles (rotated to the two keys).
3. **Tempo** realised = tempo in effect at the last tick of song i and at tick 0 of song i+1 (tempo map);
   ratio = t2 / t1. `band`: min <= ratio <= max. `half_double`: ratio within [0.5 * 0.97, 0.5 * 1.03] or
   [2 * 0.97, 2 * 1.03].
4. **Seam** windows: last 4 bars of song i (whole song when shorter, flagged `window_short`) and first 4 bars of song
   i+1, cut on the bar grid of each song's own time map. Seam metric field names are the frozen MG-756 ids without the `seam.` prefix
   (`pitch_jump`, `density_step`, `harmonic_continuity`, `cadence_at_boundary`, `closing_long_note`, `closing_tonic`);
   the "register jump" of the ledger scope is `pitch_jump` (no new definition). A joined two-section composition (A = window i, B = window
   i+1, B shifted to start where A ends, song i+1's tempo from B's start, chords and key per window) is passed to
   `seamReport`; its single boundary's six values are the album seam values (SC-003 holds by construction and is
   tested). Plus `key_distance_fifths`, `key_profile_distance`, `tempo_ratio`. Undefined values come from the seam
   report's `unknown` map as `not_measured` with its reason. Seam bands give `pass`/`fail` per metric.
5. **Outcome**: per field `pass|fail|measured|not_measured`; album outcome `fail` if any fail, else `pass` if any
   pass, else `measured`; `not_applicable` with fewer than 2 produced tracks. Pairs with a track without music are
   `not_measured` (`no_music`).
6. **CLI** `studio album relations [--plan FILE] --json`: plan = FILE, else the stored album `relations`, else the
   default plan (`plan_source`: file|album|default). Invalid plan: validation exit class (5) naming the diagnostic.
   Catalog, audit and count markers regenerated.
7. **Registry** (R6-006): ids `album_seam.<six seam ids>`, `album_seam.key_distance_fifths`,
   `album_seam.key_profile_distance`, `album_seam.tempo_ratio` recorded as `unchecked` diagnostics with R6-006 cards
   (family `album_seam`) in an album-scope list (`albumSeamMetricSpecs`) beside the per-song `metricRegistry()`; they
   are not added to the per-song registry because they measure a pair of songs, and adding them would move the
   per-song registry counts and goldens. Reversible lead decision (implement, 2026-12-06).
8. **Keys**: the notes-only key of each song is `estimateKeyWith(song, KeyMode::NotesOnly)` (the D7 estimator), not the
   legacy `estimateKey`; reversible lead decision (implement, 2026-12-06).

## Fixtures and seeds (fixed before implementation)

- Albums from R6-004 songs (`tests/fixtures/r6/main/songs/main-NN.mgl`, compiled with seed 1): `ok3` (three songs and a
  plan that holds), `wrong_key` (pair 2-3 declared `dominant`, realised tritone), `tempo_jump` (pair 1-2 band [0.9,
  1.1], realised ratio outside), `register_leap` (seam 3-4 `pitch_jump` band violated by a planted octave shift of the
  first bars), `declared_mismatch` (a song whose KEY field differs from its notes), `free_all` (default plan).
- Golden JSON of `ok3` under tests/r6/autonomy/album_relations/golden/.

## Traceability

| Scenario | Test | Evidence |
|---|---|---|
| US1 1-7 | core.r6_album_relations | .autonomy/evidence/MG-759/<run>/test-relations.log |
| US2 1-5 | core.r6_album_seams | .autonomy/evidence/MG-759/<run>/test-seams.log |
| US3 1-3 | cli.r6_album_relations | .autonomy/evidence/MG-759/<run>/test-cli.log |

## Assumptions

- MG-756 (seam metrics) and MG-695 (album checks) are on main before implement; until then the plan relies on their
  frozen contracts (specs/756-.../contracts/seam-api.md, specs/695-.../contracts/album-checks.md on their branches).
- The 3% tolerance for half/double time is a reversible default.
- The joined window uses song i+1's key for the B half and song i's for A (each window keeps its own chord map).

## Known issues

- The relation plan is stored inside the album JSON, so the existing 12 KiB `kMaxAlbumBytes` cap applies; an over-cap album is refused by `validateAlbum` as before (analyze U1).
- The 16-track < 2 s performance goal is a non-gating target, not a test (analyze C1).
