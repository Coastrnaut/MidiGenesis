# Does an MCP tool say "done" when something is missing? (group R52, 2026-12-23)

Status: paused from 00:49 to 02:13 EST; plan committed 02:18, results written 02:29 EST. Exploratory.

**Answer.** 49 tools, 155 trials, each run twice with equal results. Three new faults matter: the program writes a part with another
engine and the reply names the engine that was asked for (1); a new chord moves no note, and `harmony.apply` does not say so (2);
`generator.apply` with `context` leaves the part's REGISTER (3). `song.propose` stores a song with a part missing without naming it (4).
The silent part of group R51 (its fault 2) is shared by 11 tools here. Most bad names, bar numbers and ranges are refused with a clear text.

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

## Second set, planned at 02:20 EST after runs A and B of the first set, before its own first run

Runs A and B were equal in all 123 trials. They raise questions that need 21 more trials (20 broken, 1 good; `plan52.py` now 01d73c76869b55ee, only lines added at the end):

- A part that no engine can write: are notes lost that were there before; is it named when another change in the same request succeeds
  (`edit.apply`, `candidate.create`, `edit.preview`, `workspace.revise_song`); and in a search with only this part?
- `generator.apply` with `context`: the narrow BASS got 32 notes. Do they keep to the part's REGISTER? The same for LEAD.
- A new chord by `workspace.revise_song` and `edit.apply`: do the notes stay there too?
- Drum patterns on LEAD and a melody engine on DRUMS. Three voices for a chord of four tones. A muted part in `export.midi` and `export.lanes`.
- `song.propose` with most notes of a part gone; a MIDI file with doubled notes in `chart.import_midi`; `chart.morph` with one note number that is not there.

## Third set, planned at 02:25 EST after the first two and before its own first run (not blind)

`plan.replay` names a second loss: when an engine cannot use a part's register, the program writes the part with ANOTHER engine ("section written by
fallback engine tresillo_bass"). 11 trials (10 broken, 1 good; `plan52.py` now bc0dcbea4b8faeb3) ask for `bass_walking` on a bass with REGISTER C2..G2 (under an octave), or
`phrase_sentence` on a lead with C5..F5, through `generator.apply`, `edit.apply`, `candidate.create`, `workspace.open_project`, `workspace.create_song`,
`mgl.compile_candidate`, `mgl.validate`, `score.summary` and `evolve.search`. Lost = the notes are exactly those of the other engine, asked for by its own name with the same seed.

## Results

Runs A and B: 155 trials each (51 good, 104 broken), class and note counts equal in all. All 51 good inputs came out WHOLE.

| Broken input (104) | By the script | After reading each reply |
|---|---|---|
| REFUSED | 44 | 44 |
| NAMED | 8 | 8 (four moved in, four moved out) |
| WHOLE | 7 | 8 |
| not a fault (a song combined with itself) | | 1 |
| FALSE SUCCESS | 45 | 43: 32 in faults 1 to 5, 11 in the smaller ones and in what R51 already has |

Moved to NAMED: `create-narrow` (the summary holds `"BASS", "notes": 0`), `mmotif-no-room` (`dropped: 11`), `harm-half-a-song` (bars 1 to 4 are
given), `c-validate` (it says the engine failed). Moved out: matches on a wrong line in the two searches and in `export.musicxml`.

### 1. The part is written by another engine, and the reply names the engine asked for (9 trials)

    generator.apply {track: "BASS", section: "A", strategy: "bass_walking", seed: 3, ...}     BASS has REGISTER C2..G2

- Reply: no error, `notes_added: 12`, `"strategy": "bass_walking"`. The 12 notes are exactly those of `tresillo_bass` with the same seed.
  A lead with REGISTER C5..F5 and `phrase_sentence` gets the notes of `contour_arch`. Afterwards `score.summary` still says `engine: bass_walking`.
- The other engine does not keep the register either: BASS reaches C4 (60), above G2 (43).
- The same in `edit.apply`, `candidate.create`, `workspace.open_project`, `workspace.create_song`, `evolve.search`. `mgl.compile_candidate`
  gives only a number (`warnings: 2`). `plan.replay` names it in full; `mgl.validate` calls the same plan an error.
- An AI would believe that it hears a walking bass, and would judge, keep or compare the wrong engine. A search ranks engines that never ran.
- Source: the compiler writes the warning (`src/mgl/compiler.cpp:803-806`); `src/mgl/transaction.cpp:85-93` keeps only errors;
  `src/mcp/tools/generator_tools.cpp` (reply of `apply`) repeats the request; `src/mcp/workspace.cpp:197-209` and `:427-428` drop the warnings;
  `src/mcp/tools/authoring_tools.cpp:62-66, 165` count them.
- Covered: no. Neighbours: MG-3501 (the studio's variants), MG-2027 (short sections).
- Test: the request above; the reply names `tresillo_bass` and the reason, and so do the other tools. Planted fault: the warning dropped.

### 2. A new chord moves no note (3 trials)

    harmony.apply {harmony: "main", revisions: [{bar: 2, chords: ["vi"]}], ...}

- Reply: no error, `chords_changed: 2`. `score.harmony` shows the new chord; the notes of BASS are the same as before. In a second song neither
  the chords nor the bass moved: bar 2 is called Gm and still sounds the old chord. Neither the reply nor the tool's description says so.
- `edit.apply` shows it only as `notes_modified: 0`. In `workspace.revise_song` the diff has no field for chords: all its numbers are 0, so
  an AI may even believe that nothing changed.
- What helps: `generator.apply` on the new candidate for those bars; then the notes follow (tried once).
- Source: `src/mgl/transaction.cpp:219-257` writes plan and chord list only; `src/mcp/tools/harmony_tools.cpp:337`;
  `src/mcp/tools/workspace_tools.cpp:265-270`. It may be meant so; the silence is the fault. Covered: no.
- Test: the request above; the reply names the parts whose notes stay in the changed bars. Planted fault: today's reply.

### 3. `generator.apply` with `context: true` does not keep the REGISTER (2 trials)

- BASS with REGISTER C#2..C#2: 32 notes between 36 and 67. By hand: a bass with D1..D3 (26 to 50) reaches 52, keys with C3..C5 (48 to 72)
  reach 73, a lead with A3..A3 gets notes from 36 to 96. Without `context` the first two stay inside. The reply names no register.
- An AI would believe that the part keeps its place in the mix. For normal registers the overstep was small (1 or 2 half tones).
- Source: `src/generators/edit.cpp:547-556, 649-655` takes the range from the role and the old notes; `generator_tools.cpp:389-406` does not pass the
  plan's register. Covered: no.
- Test: the three parts above; every new note inside REGISTER, or the reply gives the range used. Planted fault: today's code.

### 4. `song.propose` and `song.merge` do not name a part that is gone (4 trials)

- `song.propose` takes the whole score. With BASS left out, emptied, or cut from 16 to 3 notes the reply is the same as for a good
  score: stored as a candidate. After `song.merge` main has no Bass; the reply lists `"track:34"` and eight note ids under `taken`, not as removed.
- An AI that copies a long score and loses a part on the way would believe that only its own change is in it. The person still sees the
  candidate in the studio before it counts (the studio was not tried). A score without any change is refused.
- Source: `src/mcp/tools/song_workspace_tools.cpp:120-152`. Covered: no (MG-3953 would make sending the whole score unneeded).
- Test: a score without BASS; the reply gives parts and notes added, removed and changed by name. Planted fault: today's reply.

### 5. A part that no engine can write: R51 fault 2, shared by these tools (14 trials)

- Without a word: `workspace.open_project`, `edit.apply`, `edit.preview` (`ok: true`), `candidate.create`, `workspace.revise_song`, `generator.apply`,
  `evolve.search` (8 evaluations, 0 rejected, a candidate stored), `export.midi`, `export.musicxml` (the part is not in the file), `export.audio_preview`.
  `mgl.compile_candidate` gives only `warnings: 2`. Named by `export.lanes`, `plan.replay`, `mgl.validate`, and as 0 notes by `workspace.create_song`.
- For a single request the only sign is `notes_added: 0`. Next to a good change even that is lost: `notes_modified: 46`, nothing about BASS.
- Same source lines and the same repair as fault 1.

### Smaller ones

- **Only a zero tells it** (2): `melody.apply_motif` on a theme that no part plays, `harmony.apply` on a harmony that no section uses. A candidate is
  stored that sounds the same. `evolve.refine_keep` and `song.propose` refuse such a case.
- **A setting is taken and not used** (2): `generator.drums` with `low` 100 and `high` 110 writes keys from 36 up, and repeats 100 and 110 in its reply;
  `generator.run` with six chords for four bars lists all six.
- **Drum patterns on a lead, a melody on the drums** (4): `rhythm.apply` says it is for drum tracks and accepts LEAD; `generator.apply` accepts both.
- **`harmony.voicing`** (2): Cmaj7 for three voices comes without the B, G13 for two voices as G and B. The notes are listed, the loss is not named.
- **`chart.import_midi`** (1) shares R51 fault 3 (a header that counts too few tracks).

## How sure

- Trials `c-open`, `c-create` and `c-compile` set the loss by hand; `hand3.py` then showed that the opened song holds exactly the notes of `tresillo_bass`.
- Every result was seen in runs A and B. Faults 1, 2, 3 and 5 were repeated with another made-up song (`hand52.py`, `hand2.py`): `comp_block` in
  C4..G4 gave the notes of `arp_up`, also in a stored search result. Fault 4 was tried with two songs, one for each tool.
- Program: build 1996e5c352. Line numbers: origin/main 5a4c65af3e, by reading. There `transaction.cpp` differs only in one error text;
  `edit.cpp` and `compiler.cpp` differ in other places too, and the new program was not run.
- "Covered: no" rests on a word search in name, scope and acceptance of all items in the ledger of that commit that are not passed.
- How often an AI meets these cases was not measured. Fault 1 needs a register under an octave. Nothing was listened to.

## Not tried

- `chart.patch`, `chart.from_score`, `melody.phrase`, `harmony.cadence`, `harmony.modulation`, `arrangement.orchestrate`, `evolve.rank`, `evolve.refine`,
  `song.promote`, `song.export`, locked parts, `context_section`, more than one broken input for many tools, and any provider.
- The role tools inside the program use the same functions by reading; that was not run.
- A word search in `manuscript.md` was only a quick look; `technical-report.md` was not searched. No contradicted sentence is claimed or excluded.

## Second reading by the research lead (2026-12-23, 02:30 EST)

Faults 1, 2 and 3 were tried again on the same build with a song of my own (G major, 8 bars, BASS with REGISTER D2..A2, seed 11); fault 4 was read in the code. All four are confirmed.
- **1:** `bass_walking` gave exactly the 24 notes of `tresillo_bass`, from 40 to 62, although the register ends at 45. No word of a replacement. With REGISTER E1..E3 the walking bass was real.
- **2:** bar 1 changed to iii: `chords_changed: 1`, and every note of the bass stayed.
- **3:** with `context` the notes went from 43 to 64, against a register of 38 to 45.
- **4:** `propose` builds its reply from ids only and never compares the parts (`song_workspace_tools.cpp:120-152`).
