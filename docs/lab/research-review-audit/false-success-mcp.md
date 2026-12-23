# Does an MCP tool say "done" when something is missing? (group R52, 2026-12-23)

Status: paused from 00:49 to 02:13 EST. This plan was committed at 02:18 EST, after the good inputs and before the broken ones,
with the two exceptions named under "Seen before this plan". Exploratory.

## Question

Which MCP tools that change, make, import, propose or export music return a result that is not an error, although a part was not
made, was replaced or was left out, and no field or text names it? An AI sees only the reply.

## Program

- A copy of `MidiGenesis-tmp/check-1996e5c352/bin` in `research-r/runs-52/bin`; the four programs match the source by sha256.
  First 16 characters: `midigenesis_mcp.exe` e1adb67e87630d57, `midigenesis_ws_mcp.exe` 98a729e87bf8082a,
  `midigenesis.exe` f0e8f64ac7bd71d8, `midigenesis_ws.exe` 8a4e9bad073e98ba.
- `midigenesis_mcp` lists 102 tools with both grants (`candidate.write`, `export.render`). This list is all that was asked of it.
  `docs/mcp/README.md` says 83 on this branch; origin/main was not compared.
- `midigenesis_ws_mcp` (`song.*` tools) was only asked for its help text.
- Scripts: `srv52.py` b8f88e01cc642bc0 (JSON-RPC over stdin/stdout), `tools.py` 74112e2f098e6225 (writes `tools.json`, `tools.txt`).
- Own workspace root, own consent file, no provider, no network, one server at a time.

## Rule

The rule and classes of `false-success.md` (group R51), unchanged. FALSE SUCCESS here = the result is not marked as an error, something
is missing, and no field or text names it. The song is read back through the server's read tools and by an export, never judged by the reply.

How it is read here:

- REFUSED = the result is marked as an error. WHOLE = nothing is missing. NAMED = one field holds the part and a word of loss.
- A tool that writes a song or a candidate is judged by `score.notes`, `score.harmony` or `song.read` and, for notes, by the MIDI file of `export.midi`. The
  two must give the same count for each part, or the trial stops. A preview tool (`generator.run` and others) writes nothing; it is judged by the notes in its reply.
- Where a broken input asks for something that cannot exist, `lost` is set to true by hand. So a person reads every reply that is not an error.

## Trials: 49 tools, 49 good inputs, 74 broken ones

More than the 50 to 70 asked for, because a trial takes under a second. The exact requests are in `plan52.py`.
Songs are made up: `full.mgl` has LEAD, BASS, DRUMS and TUNE (a theme, only in section A), 8 bars; in `narrow.mgl` BASS has
`REGISTER C#2..C#2`, which its engine cannot fill; `empty.mgl` has a PAD without an engine.

| Tools | Broken inputs |
|---|---|
| `workspace.open_project`, `workspace.create_song`, `mgl.compile_candidate` (session and song), `mgl.validate`, `plan.replay` | the narrow song; exact notes for bar 20 of 8 |
| `workspace.revise_song`, `candidate.create`, `edit.apply`, `edit.preview` | a section in which the part does not play; transposed out of range; one unknown part among good ones; bars 90-95 and 7-12 of 8; an engine that cannot write |
| `arrangement.apply`, `arrangement.transition` | unknown part among good ones; out of range; the same part twice; a window longer than the music before it; a register of one key |
| `generator.apply`, `generator.run`, `.bass`, `.chords`, `.melody`, `.arpeggio`, `.drums` | the narrow song, with and without context; a section in which the part does not play; bars 7-12; an unknown chord; more chords than bars; a register of one key; no drum keys |
| `rhythm.apply`, `.drums`, `.fill`, `.accent`, `.groove`, `.polyrhythm` | a fill before a section that is not there; a part that is no drum part; groups that do not fill the bar; window longer than the music; a note outside the bars; two settings that exclude each other; one key for three layers; cycle longer than the music |
| `harmony.apply`, `.progression`, `.substitute`, `.voicing` | bar 40 among good ones; a harmony that no section uses; do the notes follow a new chord; no room for the cadence; a lock past the end; two voices for a big chord |
| `melody.apply_motif`, `.constrained`, `.counterpoint`, `.motif`, `.vary`, `.harmonize` | a theme that no part plays; a section without the part; an anchor or note outside; an end note outside the register; a register of one key; 16 notes in one bar; a part without notes; a part that plays half the song |
| `evolve.mutate`, `.recombine`, `.refine_keep`, `.search` | bar 90; track 200; a song with itself; a search in which one part cannot be written; an unknown strategy among good ones |
| `export.midi`, `.lanes`, `.musicxml`, `.audio_preview` | the narrow song; an unknown part |
| `chart.import_midi`, `.export_midi`, `.write` | a header that counts too few tracks; a pattern that is not there; a note past the end |
| `song.propose`, `.compose_draft`, `.merge` | a part left out, emptied, nothing changed; an unknown section word, a section of 0 bars; merge of a draft with a part left out |

Checks of the reader: 5 made-up replies are sorted as expected (`self52.py`). All 49 good inputs come out WHOLE, after eight of them were corrected
(wrong metric, layout, key and version names; the reading of the score; a merge of songs with a plan, which stops at the plan).
The narrow part must be seen as missing in the read-back in every trial with `narrow.mgl`.
Then everything runs twice (A and B) in new servers; class and note counts must be equal.

Seen before this plan: `workspace.open_project` was called once on the narrow song while the scripts were built, and the good trial of
`harmony.apply` showed that the notes stay when a chord changes. So `open-narrow` and `happly-notes-stay` are not blind.

Scripts (sha256, first 16): `lib52.py` f7bbfe4b01ef9d41, `plan52.py` aacc8a7106b1d39d, `run52.py` 9a9207e266538009, `srv52.py` b8f88e01cc642bc0,
`mk52.py` 49081f39255343b0, `self52.py` 40741b4cdbc22f5f, and `lib51.py` of group R51.

## Second set, planned at 02:21 EST after runs A and B of the first set, before its own first run

Runs A and B were equal in all 123 trials. They raise questions that need 21 more trials (20 broken, 1 good; `plan52.py` now 01d73c76869b55ee, only lines added at the end):

- A part that no engine can write: are notes lost that were there before; is it named when another change in the same request succeeds
  (`edit.apply`, `candidate.create`, `edit.preview`, `workspace.revise_song`); and in a search with only this part?
- `generator.apply` with `context`: the narrow BASS got 32 notes. Do they keep to the part's REGISTER? The same for LEAD.
- A new chord by `workspace.revise_song` and `edit.apply`: do the notes stay there too?
- Drum patterns on LEAD and a melody engine on DRUMS. Three voices for a chord of four tones. A muted part in `export.midi` and `export.lanes`.
- `song.propose` with most notes of a part gone; a MIDI file with doubled notes in `chart.import_midi`; `chart.morph` with one note number that is not there.

## Third set, planned at 02:26 EST after the first two and before its own first run (not blind)

`plan.replay` names a second loss: when an engine cannot use a part's register, the program writes the part with ANOTHER engine ("section written by
fallback engine tresillo_bass"). 11 trials (10 broken, 1 good; `plan52.py` now bc0dcbea4b8faeb3) ask for `bass_walking` on a bass with REGISTER C2..G2 (under an octave), or
`phrase_sentence` on a lead with C5..F5, through `generator.apply`, `edit.apply`, `candidate.create`, `workspace.open_project`, `workspace.create_song`,
`mgl.compile_candidate`, `mgl.validate`, `score.summary` and `evolve.search`. Lost = the notes are exactly those of the other engine, asked for by its own name with the same seed.
