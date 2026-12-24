# MGL versioning contract

MG-727 (R6-171). This page says when an MGL change is compatible, how a stored plan stays re-executable across versions,
and which checks hold the rules. Basis: Raemaekers, van Deursen and Visser (2017), "Semantic versioning and impact of
breaking changes in the Maven repository", doi:10.1016/j.jss.2016.04.008. That study found that breaking changes
often ship in releases whose version number promises compatibility. A stated policy is only true if it is checked.

Current major version: 1 (the header `MGL 1`, JSON `"mgl_version": 1`)

Current schema revision: 11 (`midigenesis mgl schema`, `x-mgl-schema-revision`)

Current grammar revision: 9 (`revision` in [mgl-1.grammar.json](mgl-1.grammar.json))

## Rules

1. **Major version.** The integer in the header is the major version. A change that refuses or reinterprets a
   document that was valid before is a major change. It needs a new major version and a migration step in the
   migration registry (`MigrationRegistry::builtin()`, src/mgl/format.cpp). A newer major is refused, never guessed:
   text gives `mgl.parse.unsupported_version` and JSON gives `mgl.migrate.newer_version`.
2. **Minor revisions.** The schema revision and the grammar revision are minor. They grow only by additions: a new
   production, alternative, enumerated value, field, punctuation, terminal or start symbol, or an alternative extended
   only by optional or repeated parts. Every document that was valid stays valid with the same meaning.
3. **Editorial changes.** Notes, example sentences, contexts, diagnostic code lists, follow lists, AST names and
   examples may change without a revision bump.
4. **No silent migration.** Converting an older document always reports the step names it applied (in order) and any
   `mgl.migrate.*` notes, such as `mgl.migrate.dropped_field`. A conversion that cannot run is refused with a code.

## Grammar change classes

`mg_repo_check mgl-grammar-diff --old A --new B` prints every change with its class:

| Change | Class |
|---|---|
| production, alternative, enumerated value, punctuation, terminal or start symbol removed | breaking |
| optional or repeated part dropped from an alternative | breaking |
| terminal pattern changed; production kind changed | breaking |
| limit added or changed (it can refuse documents that were valid) | breaking |
| keyword added (it reserves a word that was an Identifier) | breaking |
| production, alternative, enumerated value, punctuation, terminal or start symbol added | additive |
| alternative extended only by `[ ... ]` or `{ ... }` parts; limit removed | additive |
| note, sentences, context, codes, follow, ast, examples and other descriptive fields | editorial |

The overall class is the strongest one present: breaking, then additive, then editorial.

## Migration registry

| Step | From version | To version | Notes it can report |
|---|---|---|---|
| `round1_song_plan_to_mgl1` | 0 (round-1 song plan JSON) | 1 | `mgl.migrate.dropped_field` |

## Corpus

The frozen corpus is in [tests/r6/mgl/versions](../../../tests/r6/mgl/versions/README.md). Its documents are byte-exact
copies taken from the repository history:

- revision 1 at e45221709
- revision 2 at d18cb523e (MG-617, override `THEME`)
- revision 3 at 0d10e3065 (MG-620, `FOLLOW HARMONY` modes)
- revision 4 (`GENRE`, `PRESSURE` and the THEME item `METER`; MG-1396, MG-1393, MG-1400)
- revision 5 (`CHANNELS REPEAT`; MG-3546)
- revision 6 (`SCALE`, `TRANSFORM DIATONIC`, the THEME item `PICKUP`, the SECTION items `VELOCITY`, `BAR` and `BARS`, the TRACK items
  `DRUM_MAP` and `MAX_LEAP`, and `CC` in an IN block; MG-1409, MG-1478, MG-1519, MG-1465, MG-1404)
- revision 7 (`ARRANGE ENERGY`, the SECTION item `ENDING` and the TRACK item `KEY_CHANGE`; MG-3756, MG-3759, MG-3760;
  grammar revision 5)
- revision 8 (`STYLE`; MG-1959; grammar revision 6)
- revision 9 (`TUNING`; MG-1424; grammar revision 7)
- revision 10 (`ANCHOR` in an IN block; MG-3812; grammar revision 8)
- revision 11 (`CUE n SECONDS`, MG-2339; follow mode `relative` / `RELATIVE`, MG-2592; grammar revision 9)
- the R6-004 songs, as they are now
- round-1 legacy JSON plans
- two refused future-version documents

For revisions 2 to 11, the new construct existed only as a documentation example at its commit. Each of these
revisions therefore has one or two short plans built around that example. For every document,
[manifest.json](../../../tests/r6/mgl/versions-v3/manifest.json) records the expected outcome on the current build:

- accepted: compiles at seed 1 to the recorded SHA-256 of the MIDI file (export version 3).
- migrated: the applied step names and notes, then the accepted fields.
- refused: the error codes.

MIDI identity is required within the same build. Identity across builds is the question of experiment E01.

Checks:

- `core.r6_mgl_version_corpus` replays every document and checks its recorded outcome, the file fingerprints and
  the revision coverage. A document of revision 1 through the current one that is now refused fails unless it is
  listed under Known breaks.
- `core.r6_mgl_migration_registry` checks that the registry is one chain from version 0 to the current major, that
  every step is named in the table above, and that every migrated corpus document records its steps.
- `governance.r6_mgl_grammar_diff` compares the committed grammar with the frozen copy of its revision. It fails on
  any structural change without a revision bump, and checks the class recorded for each revision.

## Recorded behaviour changes

Changes that keep every document valid but change the compiled notes of some documents. Each is recorded here and in
its feature notes; corpus outcomes that change are recorded in a new corpus version.

| Feature | Change | Corpus |
|---|---|---|
| MG-3763 | `GENRE` fills the engine and instrument of tracks that state none (note `mgl.compile.genre_default`) | version 3: `r4-example-genre-theme-meter` |
| MG-1401 | `FOLLOW TRACK`, `FOLLOW HARMONY` on an engine track that names another harmony than its sections play or a mode, a `THEME` beside an `ENGINE` (track or `IN` block) and a `PHRASE` no track plays warn `mgl.compile.no_effect` on compile, validate and lint (before: `mgl.compile.unrealized` notes from compile only; a matching `FOLLOW HARMONY` on an engine track is realised and reports nothing). Diagnostics only: no note changes | no corpus document changed (outcomes, codes of refused documents and MIDI hashes as recorded) |
| MG-1723 | Output text only, no note changes: `mgl validate --lint` lists each problem once and ends with one `lint FILE errors= warnings= notes=` line (no `ok` line); `mgl decompile` writes the shortest tempo with at most 3 decimals that gives the same microseconds (`TEMPO 112`, was `112.00005973336519`); the lint names a theme note as the plan writes it (`Bb4`) | no corpus document changed (the corpus replays compile outcomes, which are unchanged) |
| MG-1963 | Decompile only: a bar whose chords cover it unequally (C for 3 beats, G for 1) is written on the finest equal grid of at most 16 parts (`C C C G`) instead of dropping the harmony with `mgl.decompile.chord`; equal splits, gaps and finer splits are unchanged | no corpus document changed (the corpus replays compile outcomes; decompile is not replayed) |
| MG-1959 | `STYLE` is new (recorded as `mgl.style`, changes no note); `mgl validate --brief` compares `GENRE` and `STYLE` with the brief genre | version 3 gains the revision-8 document `r8-example-style` (accepted); no recorded outcome changed |
| MG-1424 | `TUNING` is new: it changes no note of the score; the exported MIDI file realises it with a pitch bend for each note on separate channels. A plan without it exports the same bytes as before | version 3 gains the revision-9 document `r9-example-tuning` (accepted); no recorded outcome changed |
| MG-3812 | `ANCHOR` is new in an IN block: the melody of that section keeps the stated notes. It is not a reserved word; a plan without it compiles to the same notes as before | version 3 gains the revision-10 document `r10-example-anchor` (accepted); no recorded outcome changed |
| MG-2035 | `VOICING DROP3` on three voices puts the second and the third voice from the top an octave down; before, it gave the `DROP2` notes | no corpus document changed |
| MG-2339, MG-2592, MG-2370 | `CUE`, `FOLLOW HARMONY x RELATIVE` and transform words after the `THEME` of an IN block are new. A plan without them compiles to the same notes as before | version 3 gains the revision-11 documents `r11-example-cue`, `r11-example-follow-relative` and `r11-example-theme-transforms` (accepted); no recorded outcome changed |

## Known breaks

Corpus documents that the current build refuses without a migration. Each one needs a reason and an owner decision.

| Corpus id | Since | Reason |
|---|---|---|

None.

## Update procedure

- **Grammar change.** Run `mg_repo_check mgl-grammar-diff --old tests/r6/mgl/versions/grammar/mgl-1.r<N>.grammar.json
  --new docs/mgl/grammar/mgl-1.grammar.json`.
  - Editorial only: nothing to do.
  - Additive: bump the grammar revision, freeze the new grammar as `mgl-1.r<N+1>.grammar.json`, and add a
    `grammar` record (classification `additive`) to the manifest.
  - Breaking: needs a new major version, a migration step and an owner decision.
- **Schema revision bump.** Add corpus documents for the new revision, with their source commit, and set
  `schema_revision` in the manifest.
- **An intended outcome change** (for example, a generator fix that changes MIDI bytes):
  1. Run `mg_core_tests r6_mgl_versions record tests/r6/mgl/versions`.
  2. Review every changed `expect` block.
  3. Commit the change with its reason.
  4. Regenerate the pins (`cmake/goldens_update.cmake`).

  A change from accepted or migrated to refused is never recorded this way: it is a break.
