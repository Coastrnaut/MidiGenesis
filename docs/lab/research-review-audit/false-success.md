# Does a command say "done" when something is missing? (group R51, 2026-12-23)

Status: plan written at 00:25 EST, before the first run on broken input; results written at 00:40 EST. Exploratory.

**Answer.** 57 commands, 201 trials, each run twice with equal results. Four faults are clear: a merge limited to a track or to bars
(1), `add-track` and the automatic runs with a part that no engine can write (2), a track of a faulty MIDI file (3), and
`song-from-source` (4). Three smaller ones follow. Most commands refuse broken input or name what is missing.

## Question

Which offline commands that make, change, join, read or write music report success although a part was not made, was
replaced by something else, or was left out, and say nothing about it?
Known before this test, and not reported again: `studio auto album` keeps the project's starting song when a song text does
not compile (reserved as MG-4262). It is used here as the check of the reader.

## Program and inputs

- Program: a copy of `MidiGenesis-tmp/check-1996e5c352/bin` in `research-r/runs-51/bin` (its own sourceCommit wrongly says 6322d454fc).
  `midigenesis.exe` f0e8f64ac7bd71d8, `midigenesis_ws.exe` 8a4e9bad073e98ba (first 16 characters of the sha256).
- All songs, charts and scores are made up by `mk51.py`: two or three short parts, 8 bars. No song of ours is used.
- Scripts in `research-r/runs-51` (sha256, first 16): `lib51.py` a18184e589c48b9d, `plan51.py` 459c2732c5ab83b9,
  `run51.py` bc154d7a3da1a42b, `mk51.py` f9f7ef7010cba0f8, `self51.py` 9ebd458a74fde7e3.
- Offline, one program at a time, 120 s limit, own project folders, own consent file, no provider, no audio.

## Trials: 46 good inputs, 104 broken ones

More than the 60 to 90 asked for, because one trial takes about a second. At most four broken inputs for one command.

| Commands | Broken inputs |
|---|---|
| `generate` | instrument, strategy role, constraint or prompt instrument that does not exist; a section of 0 bars |
| `mgl compile`, `mgl import`, `mgl patch`, `mgl fill` | part without notes, too narrow register, unknown engine; odd signs, empty voice, second tune; missing track or section; fill before the first section |
| `batch`, `campaign`, `pipeline`, `song-from-source` | one bad item, two items of one name; output that does not exist, layer never used; unknown role, no role |
| `restyle`, `harmonize`, `beat-feel`, `kick-lock`, `shape`, `seam-preview` | bars past the end, part without notes, drums as melody, no kick, seam that is not there |
| `midigenesis_ws import` and `reimport`, scores (`export` of a .musicxml) | cut file, wrong track count, empty track, doubled notes, notes of no length, pattern not defined, no end line; part not listed or absent, grace note |
| `studio export` (mid, musicxml, production, package), `midi-export`, `lanes export`, `lanes album` | empty part, doubled notes, unknown clip, clip past the end, unknown part or lane, one cut song |
| `midi-export` and `chart-import` of a chart | pattern, drum or lane that does not exist, no end line, pattern never used; part with an unknown name, empty part |
| `studio edit apply`, `plan apply`, `part add`, `part alternatives`, `lock add`, `edit hook` | unknown note, section, engine; pitch or bars out of range; a note put on another; plan with one part less |
| `studio branch merge`, `restore`, `studio revision restore` | unknown track, bars past the end, one track only, cut archive, unknown version |
| `compose`, `studio song create`, `studio auto run`, `studio auto album` | instrument that does not exist, song text that does not compile, part without notes, song text missing or too many |
| `album create`, `add-track`, `export`, `export-lanes`, `cue-sheet`, `transition`, `sequence`, `order`, `album export` | too few titles, unknown key, song text that does not compile, empty part, a planned song that was never made |
| `studio run`, `studio smf write` | one failing line, a note for a track that is not there |

## Rule

- REFUSED: the exit code is not 0.
- WHOLE: exit 0 and nothing is missing. This is read from the written files, never from the reply.
- NAMED: exit 0, something is missing, and one line of the reply, the warnings or stderr holds both its name and a word of loss
  ("not", "skipped", "left out" and so on). This is not a fault.
- ONLY IN A FILE: named in a log or a second command only.
- FALSE SUCCESS: exit 0, something is missing, and no such line.
- Where the broken input asks for something that cannot exist (section "Nope"), `lost` is set by hand to true. So every result with
  exit 0 on broken input is also read by a person, and the reading decides; each change against the script is listed.
- An empty result the user asked for is not a fault.

## Checks of the reader

- 7 made-up replies are sorted as expected (`self51.py`), one of them a loss of another part than the one looked for.
- Every good input must come out WHOLE. In the trial of the scripts all 46 do, after five inputs were corrected
  (a length the preset refuses, a wrong cadence, a merge of songs with plans, and the check of `mgl fill`).
- The known case `aa-nokey` must come out as FALSE SUCCESS or ONLY IN A FILE, with nothing in the reply itself.
- Trial `fill-plan` was added after a good input showed that the plan file of `mgl fill` holds no fill. It is not a blind trial.

Everything is run twice (A and B) in new folders; exit code, class and note counts must be equal.

## Second set, planned at 00:32 EST after runs A and B and before its first run

Runs A and B were equal in all 150 trials. They pointed at three things that neighbour commands may share, so broken inputs are
added (30 were run; the first count here said 31): a part that falls silent because no engine can write it (`mgl compile` warns) in eight commands that take a song text; a merge
limited to a track or bars that do not exist, and the full merge after it; empty or doubled parts in each export format; and inputs
that the first set had listed but not reached (a backup with a file missing, a campaign whose guard refuses everything, three parts for one
lane, lane and articulation files, `chart-replace`, `chart-morph`). The rule is the same.

A third set (15 trials) and a fourth (6) were written the same way, each after reading the set before it and before its own first run,
but without a commit in between. They are follow-ups, not blind trials. Final `plan51.py` 68d9f9e7adf7e74f, `run51.py`
6105546e678b26ad (one placeholder added), `mk51.py` 5068a9dd4356993c. The rule (`lib51.py`) never changed.

## Results

Runs A and B: 201 trials each, exit code, class and note counts equal in all. All 47 good inputs came out WHOLE.

| Broken input (154) | By the script | After reading each reply |
|---|---|---|
| REFUSED | 64 | 64 |
| WHOLE | 12 | 13 |
| NAMED | 19 | 30 (one of them, `song completeness`, names the gap of another command) |
| not a fault: an empty part or an unused layer that the input itself asks for | | 19 |
| FALSE SUCCESS | 59 | 28: 1 known case and 27 trials of the seven faults below |

The known case `aa-nokey` came out as FALSE SUCCESS, as it must. One more trial, `song-tuba`, counts as WHOLE only because its check accepted brass for tuba; `song-violin` repeats it with a right check.
The script was too strict where a reply names the loss in
two fields (`"left_out_tracks": ["Bass"]`, `"part": "instrument violin", "result": "dropped"`, `outcome: plan_malformed`); 11 trials were
moved to NAMED for that. In three NAMED trials it matched the wrong line, but the right line is there too.

### 1. A merge limited to one track or some bars: the rest of the draft is lost to later merges, without a word (6 trials)

    midigenesis_ws studio branch merge --project P --from idea --branch main --track 1 --base-revision HEAD --json

- The draft changes Lead (notes 3, 4) and Bass (note 35). Reply: exit 0, `"applied": true`, `"taken": ["note:3","note:4"]`, `"left_out": []`.
  Note 35 is not named. `--bars 1-1` does the same.
- After it the full merge is refused: `ws.merge.nothing: the chosen version is already part of branch 'main'` (exit 7).
- If the draft then gets one more change, the full merge exits 0, takes only that change and leaves `left_out` empty. The Bass change
  never arrives. This is the worst case, because a full merge looks complete. The draft itself still holds the change.
- `--track 99` or `--bars 90-95` (not in the song) does it too: exit 0, `applied: true`, nothing taken, and the whole draft counts as merged.
  The preview (`midigenesis_ws merge` without `--apply`) says `ok` for track 99 as well.
- Source: `src/workspace/selective_merge.cpp:634, 665` skip what is outside the scope and record nothing; `:729-736` names only
  song-wide parts; `:982` stores the draft as a full parent. `src/workspace/merge_action.cpp:140-150` does not check that the track or bars exist.
- Who meets it: anyone who uses the two scope options, which are documented. By reading only, the studio's merge window uses the same
  stage and commit functions; it was not tried.
- Covered: MG-4159 AC-4 covers the merge that takes nothing. Its text is about chords, energies and settings, not notes outside the
  scope, and not the blocked second merge. Those two are open.
- Test: draft with one change on track 1 and one on track 2; merge `--track 1`; the reply names track 2 in `left_out`; then a full merge brings
  the change of track 2, or says that it was left out before. Planted fault: today's code. An unknown track or bar is refused.

### 2. A part that no engine can write is silent, and only some commands say so (9 trials)

    midigenesis_ws studio album add-track --project P --mgl SONG.mgl --id t2 --json

- `SONG.mgl` has `TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C#2..C#2 }`, a register too narrow for the engine. BASS has 0 notes.
- `mgl compile`, `import` and `studio export --input` warn (`mgl.compile.engine_fallback ... left silent`); `studio plan apply` refuses.
- `studio album add-track` (with `--mgl` and with `--song`), `midigenesis_ws album add-track`, `studio auto run` and `studio auto album` say
  nothing: exit 0, `"warnings": []`, the automatic runs even `outcome: satisfied`. `auto log`, `auto faults`, `album check` and `album export`
  do not name it either. `studio song completeness` does (state `gap`), if someone asks.
- Source: `src/cli/studio/studio_album_export.cpp:950-985` and `src/cli_ws/ws_cli.cpp:1719-1745` read the warnings and drop them;
  `src/orchestration/autonomy/autonomy_loop.cpp:92-98` keeps only errors.
- Who meets it: a person or an AI that writes a too narrow register. The program expects this case, since it has its own warning; how
  often it happens in real song texts was not counted.
- Covered: no. MG-4183 is the neighbour (a setting such as DENSITY 0, in `mgl compile` and `validate`); MG-4154 changes `add-track` for other fields.
- Test: the text above through all five commands; each reply names BASS and the sections. Planted fault: the warnings dropped.

### 3. A track is left out of a MIDI file whose header counts too few tracks (2 trials)

    midigenesis chart-import short_header.mid --out x.mgchart --dialect funk

- The header says 3 chunks, the file has 4. Drums (32 notes) are missing. Exit 0, `"losses": []`, nothing on stderr.
  `studio album add-track --song` does the same. Seven other trials (`import`, `reimport`, `export`, `studio export --input`, `restyle`, `lanes export`, `lanes album`) say "the file has 1 more track than its header names".
- Source: `src/mgl/chart_import.cpp:77` uses the plain reader and never asks for `tracksLeftOut`; for `add-track` it is the place of fault 2.
- Who meets it: only people with a file that another program wrote wrongly. Rare. Covered: no.
- Test: this file through both commands; the reply says that one track was not read. Planted fault: the count ignored.

### 4. `song-from-source` accepts a role that it cannot fill (4 trials)

    midigenesis song-from-source s.mgproj --plan p.json --out x.mid

- A section asks for `"roles": ["drums","bass","strings"]`; neither the source nor the profile `pop` has strings. Exit 0,
  `wrote x.mid bars=16 tracks=5 notes=268`, no strings. The same for `brass` and `other`. A word that is no role (`kazoo`) is refused.
- With `"carries_source": false` and roles that the source has (drums, bass, lead), the whole section is silent, also without a word.
- Source: `src/arrange/song_from_source.cpp:326` and `:339-340`. The file has a check `arrangement.role_missing` (`:496`), and the report already
  holds the roles that sound in each section (`:427`), but `src/cli/main.cpp:2378` prints only the notes about fills.
- Who meets it: a person who writes a section plan by hand. Covered: no.
- Test: a plan with strings and one with a section that does not carry the source; each silent role is named with its section.

### 5. `studio song create` does not say which words of the request it did not use (2 trials)

- Request text: "A funk song ... with tuba, violin and drums, no bass." The song has drums, bass, guitar and brass. The reply names neither
  tuba nor violin. `generate` and `compose` list both as unused words. With an `instruments` list in the request file the reply says `dropped`.
- Covered: yes, MG-3857 (read-back in `studio song create`), if its test includes unused words.

### 6. The plan file of `mgl fill --out-plan` holds no fill (1 trial, not blind)

- The reply says `notesAdded: 16`. They are in the project only. The plan file is the old plan; compiled again, the song has its old 62 notes.
  It follows from the design (`src/mgl/fill.cpp:67-81` sets the engine back), so it may be meant, but neither the reply nor the help says it.
- Covered: no (MG-4160 is about other faults of `fill`). Smallest change: one sentence in the reply.

### 7. A score that lists a part it does not hold (3 trials)

- A `.musicxml` whose part list names Bass but has no such part: `export`, `validate` and `score-check` (`not_read=0`) do not mention it.
  Such a file breaks the format's own rules, so it is rare. Source: `src/export/musicxml_import.cpp:327`. Covered: no. Low.

## Second check by the research lead (2026-12-23, 00:43 EST)

Faults 1 to 4 were repeated with other songs and another script (`MidiGenesis-tmp/research-r/u51`, `m3.py g`), same program. All four hold.
Three corrections:

- **Fault 1 needs a song without a plan**, such as an imported MIDI file. A song made from a plan stops at the question about the plan
  (`plan_not_merged`, exit 7), and nothing is written.
- The commands above show `HEAD` for short. The program wants the real revision id and refuses the word `HEAD`.
- In my trial of fault 2, `studio auto run` ended with `max_iterations`, not `satisfied`. BASS had 0 notes and `warnings` was empty.

Batch Q (read at 8aff65a9b8, not run) already refuses a merge that takes nothing (`ws.merge.nothing_taken`), so `--track 99` is caught. Its text then
says "none (it has no change for this target)", which is not true here. The rest of fault 1 stays: notes and tracks outside the scope are
skipped without a name, and the draft is still stored as a full parent (`src/workspace/selective_merge.cpp:1093`). Faults 2 to 4 are unchanged there.

## How sure

- Every result was seen in runs A and B. Faults 1 (track 99, then the full merge) and 2 (`studio album add-track`) were also repeated by hand,
  without `--json`: the text reply says no more.
- The program is build 1996e5c352. The line numbers are those of origin/main 86b04d6225, by reading. There the lines behind faults 1 to 4
  are the same; the files `main.cpp`, `ws_cli.cpp` and `autonomy_loop.cpp` differ in other places.
- "Covered: no" rests on a word search in the scope and acceptance text of all open items in the ledger of that commit.

## Not tried

- The studio window, MCP tools, `chart-write`, `additive-compare`, `preview`, `av`, `listen`, `factory`, `lifecycle`, `memory`, `library`, `album set`,
  `album sequence --apply`, `song replay`, `auto revise`, `branch promote`, `proposals accept`, `render` (no audio).
- `generate`, `compose` and `song create` with a provider, locked parts, and song folders with a long history.
- A backup with a missing file was refused as "neither a backup folder nor an archive"; which file was missing decides that, so other losses in a backup are open. The campaign
  whose guard should refuse everything did not refuse anything, so that case is open too.
- `edit apply` can put a note on another note of the same pitch and time and says so only as "Move 1 note". Both stay in the file.
- How often the four faults occur in real work was not measured. A word search in
  `manuscript.md` and `technical-report.md` (left out, silently, merge) found no sentence that these results contradict.
