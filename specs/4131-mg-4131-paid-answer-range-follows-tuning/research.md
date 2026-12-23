# Research: MG-4131

## R1 Where the range is asked

| Place | Knows the song | What it uses | Decision |
|---|---|---|---|
| `src/orchestration/result_ingestion.cpp:518` | yes | `instrumentForTrack` | wrong: change (FR-001) |
| `src/composer/album_bible_guard.cpp:93` | yes | `instrumentForTrack` | wrong: change (FR-012); it only reports |
| `src/orchestration/orchestrator.cpp:239` | yes, by its plan | asks `tunedRange` first | right |
| `src/mgl/lint.cpp:73`, `src/mgl/register_plan.cpp:339` | the plan | ask `tunedRange` first | right, and part of building a song |
| `src/mgl/transaction.cpp:385` | yes | the name of a program | no range; stays |
| `src/orchestration/song_spec.cpp:226` | no: a spec has no tuning | `instrumentForTrack` | stays |

**Decision**: change the two callers, not the lookup. **Rationale**: the lookup also decides registers when a plan is built;
other notes would come out (research's limit of 2026-12-22). **Alternative**: a tuning argument on the lookup; rejected.

## R2 Never stricter

`instrumentInSong` alone would refuse notes that pass today: a picked bass (34) may go to 23, in drop D its range starts at
26; a bass with an uncatalogued program is not checked today, but `instrumentInSong` gives it the tuned range.
**Decision**: check only programs that are catalogued, as today, and take the wider end of both ranges. **Alternative**: the
song's range alone, as the hard gate has it; rejected, because it would throw away paid answers that pass today.

## R3 Every route comes together

`checkNotePatch` is called by contextual actions, revisions, variants, full-song parts, parallel jobs, corrections, review,
merge and rebase. The one line holds for all of them.

- Vary, Regenerate: `ContextActionService::create`, the studio's seam in `src/gui/ai_connection.cpp`; reachable.
- Revision: `RevisionRequestPanel`; `setSender` has no caller in the product, so no provider today.
- Full song: `runFullSongWorkflow` with a provider is called only by `tests/tools/real_validation.cpp`. `midigenesis_ws compose`
  and the MCP tool run it offline. Its reference song comes from the composer, which sets no tuning. The range rule of a part is
  `checkWindowDraft`, the default of `FullSongOptions::draftValidator`; the repair turn is asked when it refuses.
- What a window of the workflow answers is already kept: `WindowReport` holds text, code and reason lines of every attempt.

## R4 Where a refused answer is kept

MG-4048's store (`storeIngestedCandidate`) takes only accepted answers with a complete song. Putting a refused one there
would offer it for approval. **Decision**: MG-4048's *place in time* (the judge step, before the next send), an event of its
own. **Alternatives**: the action's result record (written only at the end: a stop loses it); the transcripts (off by default,
encrypted, about words); a table (needs a migration, no gain).

## R5 What the person reads

Existing texts already name instrument, pitch and range (`ingest.instrument_range`). They lack the place. `issuePosition` is
made for a model (counts from 0, sent names). **Decision**: a sentence for a person: "Guitar, bar 5, beat 3: pitch 35 (B1) is
outside drop c guitar C2..E6 (36..88)". The doubled note's text gets bar and beat beside its tick.

## R6 The proof that building is unchanged

`core.r6_mgl_version_corpus` builds the 26 committed plans of `tests/r6/mgl/versions-v3` and compares each MIDI file's SHA-256;
`mgl.tuning_table.no_table_same_bytes` reads the same manifest. (The lead's message says 28 plans; the manifest has 26.)
