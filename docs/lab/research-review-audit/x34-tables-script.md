# The script that turns the X3 and X4 records into result tables

Written 2026-12-23 (EST), group R117, before any song of X3 or X4 was sent. Nothing was sent, built or judged.

**Answer: the script exists and does what part 3 of `x3-x4-start-sheet.md` says, on made-up records. Before the first song research should still decide points 1 to 4 below; the script stops at those cases instead of guessing.**

- Script: `C:/GIT/MidiGenesis-tmp/research-r/xplans/x34_tables.py`, sha256 `2196e97493b42a6834febddca554129461f11b194ae7ce5e307df0dbb0672638`. This hash belongs in the addendum (ruling 263, point 6). Any change to the script changes it.
- Trial, expected results and logs: `C:/GIT/MidiGenesis-tmp/research-r/runs117/`.

## How it is used
```bash
python -I x34_tables.py x3 OUT CHECKS.tsv X3-plan-5a4c65af3e/x3-cells.tsv $R3/runs/legacy-exact-funk $R3/runs/legacy-exact-industrial
python -I x34_tables.py x4 OUT CHECKS.tsv EXPORTS.tsv $R4/runs/sheet-chart2 $R4/runs/sheet-chart3
python -I x34_analysis.py x3 OUT/main.tsv        # then the same for each OUT/reading-*.tsv
```
- It writes `main.tsv`, one table per second reading and `songs.tsv` (every song with status and reason). The readings are: without cut-off songs, repeats judged, late replies judged, one-piece replies only, and for X3 only the songs sent.
- `CHECKS.tsv` and `EXPORTS.tsv` have one row per song; the columns are at the top of the script. Each row names the hash of the text that was checked, so a check of the wrong text is noticed. **No script makes these two files yet.**
- Songs count as "not sent" only when the run says so: `waiting` in `status.tsv` and a `STOP` file. So type `factory stop` for every part that ends early.
- The plan must be the one in `consent.json`. The songs of the archive are found by the hash of the request, not by position.

## What was tried
- **76 made-up songs** (36 for X3, 40 for X4) with 38 kinds of ending, at least one for every line of part 3. The expected statuses and the expected numbers of all 11 tables were written down first (12:27, `r117-expected.when`). All statuses were right in the first run, and `x34_analysis.py` gave the expected numbers for all 11 tables. One comparison in the trial itself was too strict (it wanted a check result for a song that no reading judges) and was corrected; the script was not.
- **28 cases that must stop the script**, such as a missing song, a second attempt, a changed file or a check of the wrong text. All stopped, 27 of them with the song's name; the last one, a changed plan, concerns the whole run.
- **17 planted faults** in copies of the script (`r117-faults.log`): all 17 are caught. The first attempt missed one: the partner of a cut-off X4 song stayed in the table. The figures were the same, because the analysis leaves out half pairs anyway, but the list of incomplete pairs was wrong. The trial now compares that list too. Another planted fault was itself written wrongly and was replaced.
- **Older real records:** 10 songs of six older lanes were read. The field names fit. Nine could be placed; one was refused rightly, because its lane allowed a continued reply. The counter finds the three known repeats of the 200-song run (songs 38, 60, 76) and none in three songs beside them. No result of these songs is reported.

## What part 3 needs and the record does not hold
| Line of part 3 | What is missing in `record.json` | Where the script looks |
|---|---|---|
| never sent | there is no record at all | `status.tsv` and `STOP` |
| repeats by Claude Code | no field | `stream.jsonl`, events `api_retry` |
| server or network error | only the code `cli.error_result`; which error it was is not kept | that code counts as "uncertain" (ruling 262) |
| accepted | no field | `CHECKS.tsv` |
| export error (X4) | `post.json` keeps the two build codes, but no export message with the severity "error" | `EXPORTS.tsv`; the messages appear only on the error output of `midigenesis midi-export FILE.mgchart` |

If a record names another model or a loaded plugin, it no longer shows whether a server error or a limit came with it. The main result is "no" either way.

## Where sheet, ruling and program do not fit
**To decide before the first song (the script stops at each):**
1. **Another version or another effort.** The sheet stops the batch for them, but part 3 has no line for the song itself.
2. **The setting was not the planned one in another way:** a hook ran, an API key was used, no start event came, a skill or command was loaded. Ruling 263 names only model, plugin and tool. Proposal: `invalid`, like a plugin.
3. **The reply came, but a file could not be saved** (`factory.reply_unsaved`). Proposal: `uncertain`.
4. **A result line, but no line of part 3:** a turn or dollar limit, a line of the stream that is not JSON, or a send cancelled after the whole reply had come. Proposal: `uncertain`.

**Settled in the script by the words of the sheet; research should know:**
5. **"Usage limit" is wider in the program.** The classes `spend` and `rate_limit` also hold an ended login (`cli.login`), an overloaded server (`cli.overload`) and a busy one (`cli.rate_limited`). By the first line that fits they are `refusal`, not `uncertain`. The figures are the same. Whether such a case ends the batch is open.
6. **`safety_stop` can be there with the value null**: in 30 of 865 older records, none of them a stop. "Any value" in the addendum must mean "any value except null". The script reads it so.
7. **"No result line" and "empty reply" have the same class** (`malformed`, state `failed`). Only the code tells them apart: `cli.uncertain` is uncertain, `factory.empty_reply` is invalid.
8. **A reply that starts again from the beginning.** The program takes the last piece alone and writes no `joined` field. It is neither "joined" nor "one piece". The main result judges it; in the reading "one-piece replies only" it does not count.
9. **The first line hides a stop.** A song with a repeat and another model is `uncertain`, though the model must stop the batch. The check after each portion sees this; the table does not.
10. **Two checks of one reply.** `factory post` runs its own check beside `studio chart check`. If they disagree, the script stops.

## Not checked
The made-up records follow the code of 5a4c65af3e and one real record; no real record with effort "high" from this build exists. Late replies, unsaved files and most safety endings were never seen in the older records read here. The archived replies have no recorded hash in the plan that the script could compare.
