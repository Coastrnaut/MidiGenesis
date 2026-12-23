# The two scripts that turn the X3 and X4 records into result tables

Written 2026-12-23 (EST), group R117; brought up to date at 13:15 after ruling 264. No song of X3 or X4 had been sent.

**Answer: both scripts exist and did what they should on made-up records. The four points that were open are settled by ruling 264 and built in. From the run folders to the tables of the analysis, no step is missing.**

| Script in `C:/GIT/MidiGenesis-tmp/research-r/xplans/` | sha256 (for the addendum) |
|---|---|
| `x34_checks.py`: starts the check and the export, writes `CHECKS.tsv` and `EXPORTS.tsv` | `d3c288b7ef0139880156428f276ebb549f5f5c260032aa992369f7bcdfde053f` |
| `x34_tables.py`: applies part 3 of the start sheet, writes the tables | `bb411b6978e8bc8d8d3aa3346ff61cca6aa20f2ae0a5a34697d339833808d424` |
| `x34_analysis.py`: unchanged | `8117388b8dbf82fcd0a7dbb80ed9f9c3ded31ecf1caea29f986397af25a087fe` |

The first version of `x34_tables.py` (2196e974…) is replaced. Trials, expected results and logs: `C:/GIT/MidiGenesis-tmp/research-r/runs117/`.

## How they are used
```bash
P=C:/GIT/MidiGenesis-tmp/f-programme; CELLS=$P/X3-plan-5a4c65af3e/x3-cells.tsv; OLD=$P/parity400b/parity-400.songs
X3="$R3/runs/legacy-exact-funk $R3/runs/legacy-exact-industrial"; X4="$R4/runs/sheet-chart2 $R4/runs/sheet-chart3"
python -I x34_checks.py x3 CHECK3 $CELLS $OLD $X3;  python -I x34_tables.py x3 OUT3 CHECK3/CHECKS.tsv $CELLS $X3
python -I x34_checks.py x4 CHECK4 $X4;              python -I x34_tables.py x4 OUT4 CHECK4/CHECKS.tsv CHECK4/EXPORTS.tsv $X4
python -I x34_analysis.py x3 OUT3/main.tsv          # then the same for each reading-*.tsv, and x4 with OUT4
```
- CHECK3, OUT3 and so on are new folders. A part that ended early is closed with `factory stop` first; otherwise its songs don't count as "not sent".
- **The check script** starts only `midigenesis_ws.exe studio chart check` (5564728a…) and `midigenesis.exe midi-export` (210ecea6…) from the read-only drop, at most three at a time. With another hash it starts nothing. It checks every whole reply, late and repeated ones too, and for X3 the 36 archived replies. Only accepted X4 replies are exported. If an answer is not one it knows, it names the song and writes nothing. It never prints how many were accepted.
- **The table script** writes `main.tsv`, one table per second reading and `songs.tsv` (every song with status and reason). At the end it names every song that ran with another model, version, effort, login or a loaded thing, whatever its status. Each of these stops the batch.
- Every row carries the hash of the text that was checked, so a check of the wrong text is noticed. The plan must be the one in `consent.json`.

## What was tried
- **Table script:** 112 made-up songs in three sets, the third one for ruling 264. The expected statuses, the numbers of all 17 tables and the songs to be named at the end were written down before each run (12:27 and 13:00). All came out as expected.
- **21 cases that must stop it**, such as a missing song, a second attempt, a changed file or an ending nobody has named. All do. Eight earlier cases of this kind now have a status by ruling 264.
- **34 planted faults** in copies of the table script, 17 of them for ruling 264: all caught. In the first part of the work the trial missed one, a cut pair of X4 that stayed in the list; it was sharpened then.
- **Check script:** each of the 36 archived replies got one row, and a second run gave the same bytes. **How many were accepted was not looked at**, and the files were deleted. Of the made-up replies the good charts were accepted and all planted broken ones refused. A chart without notes was not built. Wrong or missing answers, a changed archived reply and another program all stopped it. The drop was unchanged.
- **Older real records:** 10 songs of six older lanes. The field names fit; one song was refused rightly, because its lane allowed a continued reply. The counter finds the three known repeats of the 200-song run (songs 38, 60, 76).

## What is settled now
- **Ruling 264:** another version is judged and named; another effort, a hook, an API key, a skill, a command or no start event is `invalid`; an unsaved file, a turn or dollar limit, a broken line, a cancelled reply and an overloaded server are `uncertain`; an ended login and a busy server stay `refusal`.
- **The check command in the first start sheet did not run:** `midigenesis.exe` has no `studio` command. The sheet now names `midigenesis_ws.exe`. No reply had been checked with the wrong command.

## Good to know when reading the results
- **`record.json` alone is not enough.** "Not sent" is read from `status.tsv` and `STOP`, repeats from `stream.jsonl`, and `accepted` from the check. For a server error only the code `cli.error_result` is kept, not which error it was.
- **The export error comes from `midi-export`, not from `factory post`** (ruling 263 names both). `factory post` keeps no export message with the severity "error". A refusal by `midi-export` (exit code 4) is written as `factory.build.failed`, a chart without notes (exit code 5) as `factory.build.nothing_written`. Both count as an export error.
- **"Accepted" is checked against the count of errors.** If the program's field and its own count disagree, the script stops.
- **A song whose stream could not be saved** is named at the end, because nobody can tell whether a skill or command was loaded.

## Not checked
No real record with effort "high" from this build exists. The made-up ones follow the code of 5a4c65af3e and one real record. Late replies, unsaved files and most safety endings did not occur in the older records read here. The rest of the drop is not hashed by the check script; step 1 of the start sheet does that.

## Second reading (research lead, 2026-12-23)

- I read both scripts. The status lines follow the start sheet, part 3, and ruling 264, in that order.
- **Export error:** confirmed as written here (ruling 264, point 5). I read both commands at 5a4c65af3e: same build function, and `midi-export` is the stricter one.
- I did not run the trials again. The hashes above are those of the files on disk.
