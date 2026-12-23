# Refusals that name the wrong reason (group R83, 2026-12-23)

Status: done. The plan (sections Question and Method) was committed before any trial was run.

## Question

Where does the program refuse an input and give a reason that is not the real one? A person or an assistant that believes the
message then repairs the wrong thing. The known example: `studio theory check --notes FILE` answers "invalid or missing field: meter"
for a list whose metre is there and right; only 4/4 is read.

## Method (fixed before the results)

- **Source.** Read at main c5a5429958. The program is `MidiGenesis-tmp/studio-5a4c65af3e/bin`; `src` and `include` are equal in both commits.
- **Search.** The messages of the theory checkers, the MGL and chart readers, MIDI import, workspace import and the evaluation inputs. Looked for:
  one message with several causes; "invalid or missing", "could not", "unknown", "not found" for something that is there but not supported;
  advice that names an option, a command or a field that does not exist or does not help.
- **Trials.** About 30 inputs written by hand, one refusal each. Each is run twice. Beside each stands a repaired input: what the message asks for (does it help?)
  and what the code asks for (it must pass). Offline, own consent file, no window, a time limit for each call.
- **Three lists.**
  *Wrong reason*: the message states something untrue about the input, or its advice cannot work.
  *Right but no help*: what it says is true, but it does not say what to change, or several causes share the text.
  *Good*: the message is true and following it repairs the input.
- **Check of the method.** The known example must come out as *wrong reason*. A plain mistake (a bar number past the end) must come out as *good*.
- The verdict is a person's reading of the message against the code, not a count by a script.

## Result in short

- 55 refusals were run: **21 give a wrong reason, 22 are right but no help, 12 are good**. Two more runs are not refusals (see the end).
- Both checks of the method came out as planned: the known example is *wrong reason* (T1), the bar number past the end is *good* (C7).
- The program does not accept its own file: `studio theory export-notes` writes a 3/4 song as a note list, and `studio theory check --notes` then
  calls its metre "invalid or missing" (T9). The export does say so itself, under `not_carried`: `meter_not_4_4`.
- All eight refused note lists that are valid JSON end with **exit 0**, and without `--json` the first line is "ok theory check" (tried on T1, T5 and T9).
  Only `outcome: refused` further down shows the refusal (T1-T7, T9).
- One text, "line outside a PAT or SECTION", stands for five different mistakes, and each time the line stands where it belongs.
  Moving the line into a section, as the text suggests, was tried for four of them and never helped.
- One refusal blames the wrong field: a chord of length 0 is reported as a fault of `chords[].tick` (T5).

**How we know.** Every message, exit code and repair below was *run* on the program at 5a4c65af3e, each twice; the refusals were equal both times.
The true reasons and the lines of code were *read* on main c5a5429958. The texts, tests and planted faults are *proposals*; none was built or tried.

## List 1: wrong reason (21)

"Followed" says what happened when the message was obeyed. A dash means that the message gives nothing to follow.
In every row an input repaired for the true reason passed. T9 and W1 have no such repair: 3/4 and MusicXML are not read here.

| Case | Input | Message | Exit | True reason | Followed |
|---|---|---|---|---|---|
| T1 | note list, metre [3,4] | invalid or missing field: meter | 0 | only 4/4 is read | - |
| T9 | the program's own 3/4 note list | the same | 0 | the same | - |
| T2 | note list, ppq 960 | invalid or missing field: ppq | 0 | only 480 is read | - |
| T3 | note list, mode dorian | invalid or missing field: key.mode | 0 | only major and minor are read | - |
| T5 | chord with dur 0 | invalid or missing field: chords[].tick | 0 | the length must be above 0 | refused again, same text |
| C1 | `SWING 60` in an industrial header | line outside a PAT or SECTION | 4 | the word needs `CHART 3` | refused again |
| C2 | `LANE` line in the header | the same | 4 | the word needs `CHART 3` | refused again |
| C3 | `TEMPO`, a tab, `100` | the same | 4 | a tab stands where a space is needed | refused again |
| C4 | `tempo 100` | the same | 4 | words are written in capitals | refused again |
| C11 | chart file that starts with a byte order mark | the same, line 1 | 4 | three unseen bytes before the first word | - |
| C9 | `TAKE` with 4097 good notes | TAKE needs a lane and groups of start duration pitch velocity | 4 | at most 4096 notes on a line | refused again |
| C10 | `CHORDS 1-4 A7` in a section | cannot read the place 'CHORDS' | 4 | the word needs `CHART 2` | - |
| X3 | chart-extract, `TEMPO 450` in line 3 | Check the section, source dialect and END OF SONG | 5 | line 3 is wrong; the three named things are right | - |
| X5 | chart-write, a note that starts after the section | Expected integer section-relative start, duration, pitch and velocity | 5 | the start is past the end of the section | - |
| S1 | suggest `--dialect fonk` | Supply --reference-midi, --dialect, --weights and --lead | 5 | all four are given; `fonk` is unknown | - |
| S4 | suggest `--plan`, lock with section and lane only | Unknown or stale locked event | 5 | the lock has no `index` or `id` | - |
| M3 | a good project named `SONG2.MGPROJ` | missing MThd chunk at offset 0 | 4 | the ending is compared in small letters, so it is read as MIDI | - |
| M8 | batch file with a comma too many | not a midigenesis.batch config | 4 | the JSON cannot be read | - |
| W1 | import of `song.musicxml` | cannot tell the source format; use --format mgproj, midi, mgl or songtext | 2 | import does not read MusicXML | exit 3, missing MThd chunk |
| W3 | `studio theory chek` | unknown studio command 'theory' | 2 | `chek` is wrong, `theory` exists | - |
| A1 | archive packed with LZMA | entry is compressed; only stored entries are imported | 5 | DEFLATE is imported too | passes (stored) |

### What to write instead

Rows are in the order I would do them. W3 is left out: MG-1652 AC-4 (pending) already asks for the full command.
"Case" names the entry in the script, which holds the exact command and input.

| Case | Place | Text to use | Test | Planted fault |
|---|---|---|---|---|
| T1, T9 | `src/theory/checkers_voice.cpp:624-627` | meter is [3,4]; note lists are checked in 4/4 only | a 3/4 list is refused and the text holds "[3,4]" and "4/4 only"; a list without metre still says "missing" | one text for both |
| T2 | same file, 623 | ppq is 960; note lists need 480 | as above with 960 and with no ppq | one text for both |
| T3 | same file, 672 | key.mode is "dorian"; major or minor only | as above with dorian and with no mode | one text for both |
| T5 | same file, 686 | chords[0].dur is 0; it must be above 0 | dur 0 names `dur`, tick -1 names `tick` | the joined condition of today |
| C1, C2 | `src/mgl/chart_reader.cpp:641` | SWING needs CHART 3 as the first line | each header word of CHART 3 without that line gets a text with "CHART 3" | the word is taken from the list |
| C3 | same line | write a space after TEMPO, not a tab | a tab after each header word | the tab test is removed |
| C4 | same line | words are written in capitals: TEMPO | `tempo 100` gets a text with "TEMPO" | the comparison keeps the case |
| C11 | the start of the reader | skip the mark, as the MGL reader does | the same chart with and without the mark gives the same MIDI hash | the skip is removed |
| C9 | same file, 611-612 | TAKE holds at most 4096 notes; this line has 4097 | 4096 passes, 4097 names both numbers | one text for both |
| C10 | same file, 632 and 411 | CHORDS needs CHART 2 as the first line | the line with and without `CHART 2` | the version test falls through as today |
| X3 | `src/mgl/chart_writer.cpp:422-424` | the chart has an error in line 3: tempo out of range | a bad header line is named with its number; section 3 of 2 is still named as a section | the checker's first error is dropped |
| X5 | same file, 1052-1054 | note 1: start 7680 is past the end of the section (last tick 7679) | one test for each field out of range, one for a text in place of a number | the range text is used for a wrong type |
| S1 | `src/cli/suggest.cpp:631-632` | unknown dialect 'fonk'; use funk or industrial | each of the four left out, then each name misspelt | the test for the name joined with the test for "given" |
| S4 | same file, 433 | lock 1 needs index or id: one lock for each note | a lock without both; a lock with an old id still says "stale" | the test for both is removed |
| M3 | `src/analysis/metrics_batch.cpp:67` | none: read the ending in any case, as import does | the same project under both names gives the same hash | the comparison keeps the case |
| M8 | `src/cli/main.cpp:1457` | the batch file is not valid JSON: (the reader's text and offset) | a comma too many, and good JSON with another schema | one text for both |
| W1 | `src/cli_ws/ws_cli.cpp:1076-1079` | import does not read .musicxml; it reads mgproj, midi, mgl and songtext | a `.musicxml` file names its ending and gets no `--format` advice; a MIDI file named `.bin` still gets the advice | one text for both |
| A1 | `src/workspace/archive_import.cpp:128` | entry uses method 14; only stored and DEFLATE are read | an LZMA archive; a DEFLATE archive still passes | the old text |

Notes for the engineer:

- A new text at `chart_reader.cpp:641` needs its own row in `src/mgl/chart_codes.cpp:70`: the code is found by the start of the text.
  `docs/mgl/chart.md` documents today's codes for SWING and LANE before CHART 3, so its Refusals lines change too.
- I found none of these texts in a test on main, except the `voices[].notes` one in a stored capture (entry m4, e51). So no test guards them now.
- Exit 0 for a refused note list is a separate choice. If it stays, the first line should still not say "ok".

## List 2: right but no help (22)

| Case | Input | Message | Exit | What is missing |
|---|---|---|---|---|
| T4 | ranks 1, 2 | invalid or missing field: voices[].rank | 0 | ranks count from 0 in list order |
| T8 | note list with a byte order mark | not valid JSON: invalid value at offset 0 | 4 | the mark |
| C5 | `TEMPO 450` | tempo out of range | 4 | the limits, 20 to 400 |
| C8 | `PAT bassV BASSS` | PAT needs a name and a known lane | 4 | the unknown lane and the list of lanes |
| X1 | chart-extract of a silent lane | Expected 1 to 4096 section notes | 5 | that the lane has no notes there |
| X2 | chart-extract, section 3 of 2 | Check the section, source dialect and END OF SONG | 5 | which of the three; how many sections |
| X4 | chart-write, section 3 of 2 | Check the source, section number and END OF SONG first | 5 | the same |
| X8 | chart-replace, comma too many | chart-replace expects a JSON object | 4 | that the JSON is broken, and where |
| X9 | chart-morph without `--seed` | Use an enabled existing-part performance strategy and a nonnegative seed | 5 | that the seed is missing |
| S2 | suggest, reference MIDI not there | Unreadable or oversized input | 5 | which of the two files; missing or too large |
| S3 | suggest `--lead BAS` | Unknown lead or focus lane | 5 | which of the two; the list of lanes |
| S5 | suggest, bad line in the chart | Chart check failed | 5 | the line |
| M1 | `analyze` on an MGL plan | missing MThd chunk at offset 0 | 4 | that this command reads songs, not plans |
| M2 | `analyze` on a chart | the same | 4 | the same; export it to MIDI first |
| M4 | MIDI inside a RIFF file | missing MThd chunk at offset 0 | 4 | that it is a RIFF file and is not read |
| M9 | `--melody-track Lead`, the part is `lead` | --melody-track must name one sounding pitched track | 5 | the names in the file |
| K1 | `generate --key C:foo` | invalid key | 6 | the scale; MGL says it well (G2) |
| K2 | `analyze` on a folder | cannot open 'bk' | 3 | that it is a folder |
| K3 | campaign file, comma too many | invalid value at offset 58 | 4 | the file and the line |
| L1 | `studio chart analyze --lead-lane BAS` | lead_lane must name a sounding pitched lane in this chart | 3 | the unknown name and the lanes |
| A2 | archive zipped again, with a folder entry | entry 'assets/' is a folder entry | 5 | what to do: use the archive as exported |
| A3 | backup folder with `desktop.ini` | the backup folder holds unexpected files | 5 | the name of the file |

## List 3: good (12)

T6 phrase end off a chord, T7 overlapping notes, C6 `SECTION` without bars, C7 bars 1-6 of 4, X6 unknown note field, X7 MIDI with 960 PPQ,
M5 SMPTE time, M6 MIDI format 2, M7 format 0 with two tracks, G2 `KEY C_MAJ` ("did you mean major?"), G3 `tempo` in MGL
("keywords are uppercase: write TEMPO"), W2 `--format xml`.
The message was followed and the input then passed for T7, C7, X6, G3 and W2. For the others the repair was my own reading of the message.

The MGL reader already has the texts that the chart reader lacks: G3 beside C4 shows the same mistake in both formats.

## In the ledger already?

Searched in the ledger copy, name and acceptance text, with at least two words for each fault of list 1.

| Id | State | What it covers |
|---|---|---|
| MG-1652 AC-4 | pending | W3 |
| MG-4143 | pending | exit codes for an unknown name (2) and an unreadable file (4), and that the name is given. By its wording S1, S3 and L1 may belong to it; its route list was not read |
| MG-4142 | pending | chart-replace names the wrong field; not X8 |
| MG-3745 | pending | chart-extract and the boundary option; not X1-X3 |
| MG-4187 | pending | marks the song instructions teach without CHART 3; not the refusal text (C1, C2) |

I found no id for the other faults of list 1. That is a search by words, so "not found", not "does not exist".

## Not a refusal, seen on the way

- K4: `render m-ok.mid --out s.mp3` ends with exit 0, and the file starts with the bytes of a WAV file. Known: MG-1727 AC-2 (pending).
- G1: an MGL plan with a byte order mark is read. It was the control for C11.

## Not read, not run

- Not read: the MCP tools, the window, the ABC and song text readers, and most `studio` lab commands. Tests were searched for the texts only, not read.
- Not run: any provider, build or test.
- The program is 5a4c65af3e, not a build of main; `src` and `include` are equal in both.
- "Wrong", "no help" and "good" are one person's reading. X1, X8, M1 and M4 are the closest calls: true to the letter, but easy to misread.

## Repeat it

`python -I -X utf8 docs/lab/research-review-audit/refusals-with-wrong-reason/cases83.py WORKDIR BINDIR` (about 30 seconds). It writes every input to
`WORKDIR/t` and the answers to `WORKDIR/result83.json`. It also lists cases whose answers differ between the two runs; those are successful repairs only
(they carry times or new ids).

## Second reading by the research lead (2026-12-23, 06:13 EST)

- C3, C4 and C11 (tab, small letters, byte order mark) were repeated with my own charts on a newer build (751711186f): the same misleading text. T5 was read in the code. The other rows rest on the first reading.
- How often it matters for paid songs: one of 1,624 stored result files of the song batches holds "line outside a PAT or SECTION". So this is a help for people who write charts by hand, not a cause of lost songs.
