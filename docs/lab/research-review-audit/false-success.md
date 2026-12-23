# Does a command say "done" when something is missing? (group R51, 2026-12-23)

Status: plan written 00:25 EST, before the first run on broken input. Results follow below when they exist.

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

## Second set, planned at 00:33 EST after runs A and B and before its first run

Runs A and B were equal in all 150 trials. They pointed at three things that neighbour commands may share, so 31 broken inputs are
added: a part that falls silent because no engine can write it (`mgl compile` warns) in eight commands that take a song text; a merge
limited to a track or bars that do not exist, and the full merge after it; empty or doubled parts in each export format; and inputs
that the first set had listed but not reached (a backup with a file missing, a campaign whose guard refuses everything, three parts for one
lane, lane and articulation files, `chart-replace`, `chart-morph`). The rule is the same.
