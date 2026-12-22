# Which open research items can close because the work they waited for is done? (2026-12-22)

Group R28. No product program was run. Everything about the code is by reading.

## Question

In the research ledger 367 items are pending. The outcome of 189 of them begins with "covered" (113), "duplicate" (58) or
"not-worth-it" (18). Which of these can close now, and which must stay open?

## Inputs

| Input | Revision | sha256 |
|---|---|---|
| Research ledger, `docs/lab/paper/ledger.json` | 0568c08b85 | fd1f279c3ad1bd943e9cd484ea8e1a7ff06f6ca4ae74480386054eabb8d516fd |
| Engineering ledger, `.autonomy/ledger.json` on main | e3683f3b42 | 0392c24bd23af3545e6c6efd5717249ae4872357c668c5d7933b0697946a4ed7 |
| Item tables, `rp-loop-a.tsv` to `rp-loop-y.tsv` beside this page | 0568c08b85 | in Git |

The engineering ledger has 4,160 features: 1,909 pass, 2,240 pending, 8 blocked, 3 in progress.

## Rules, written before the answers were given (2026-12-22 18:31 EST)

The items and their tables were read before this page was written. No answer had been given.

1. **Covered.** Each part of the item's own acceptance is compared with the acceptance text of the id that should cover it.
   - *Close*: every part has a finished id whose text asks for that part, or a finished research page that answers it, and no
     note on that id names a fault or an unmet promise on the same point.
   - *Keep*: at least one part has no finished work. The first missing part is named.
   - *Wrong*: a named id does not ask for the part it was named for. The item stays open and the better id is given if one exists.
   - An item that the owner has parked stays open. Parked is not done.
2. **Duplicate.** The item's parts are compared with the text of the item it repeats.
   - *Close*: the other item is done and its result answers every part.
   - *Keep, can be merged*: the other item is open and its text already asks for every part. Closing it as "superseded" loses
     nothing. This is a choice of the lead and is listed apart.
   - *Keep, a part would be lost*: the other item does not ask for a part. The part is named.
3. **Not worth it.** The work was not done, so the acceptance is not met. Such an item never closes as "done". It can only be
   given up, as "superseded", by the lead or the owner. Each gets one line: is something still useful in it, and where is that kept?
4. A pass of an id is never enough alone. Where a close rests on code or a test, the file is opened again on main at e3683f3b42.
5. **Planted cases for the script that joins ids and states:** an item that names one pending id, an item that names an id that
   does not exist, and an item whose passed id has a fault note. None may come out as "all ids pass".

## Results (2026-12-22 18:55 EST)

The answer for each of the 189 items is in [covered-items-1222.tsv](covered-items-1222.tsv), with the open ids and the missing part.

| Group | n | Close | Wrong id | Stays open | Other |
|---|---:|---:|---:|---:|---|
| Covered | 113 | 1 | 6 | 106 (19 of them parked by the owner) | |
| Duplicate | 58 | 0 | | 40: a part would be lost | 16 can be merged; 2 meet their own acceptance |
| Not worth it | 18 | 0 | | | 18: give up or keep, the lead or the owner decides |

**Almost nothing can close.** "Covered" in the ledger means that somebody has the task, not that the task is done. In 106 of the
113 covered items the table row names at least one id that is not finished or that passed with a fault or narrowing note. In 5
no id is named. In 2 every named id passed (RP-202 and RP-298), and both are parked by the owner.

### Close: RP-694

Its text asks that every request is matched to an id or a backlog row, or is listed open with a reason, and that "70 of 73" is
checked from its source.

- **70 of 73, counted again from the raw files** (`rp031/stage2`, 24 song folders, 524 replies): 73 replies ended at the output
  limit, and 70 `response.tool_input` failures were recorded. The table had left this open.
- **Matched to ids:** the ids of the table row, read for state only, plus MG-2164 (history of a note, pending) and MG-1067 (odd
  metre in a long form). "No key given" is backlog row R8F13-AC05 (`docs/lab/engineering/backlog.md:1507`). A sparse section is in
  the song table there (line 1781).
- **Listed open:** silence at the start of an imported hook; limits on each construct; a finished plan told apart from an applied
  plan and a useful edit. Reason for all three: a text search of main's ledger finds no id, and no fault has been shown, so no task
  is proposed.

### Own acceptance met, but rule 2 does not close them: RP-195 and RP-328

They repeat RP-235, which is open. Rule 2 asks for a finished target, so they are not in the close list. Their own texts are met. This
look at their own texts was not planned.

- RP-195: a search of 47 pages found 316 lines with a numbered cycle, folder names included. I read the 206 that are not only a
  folder name or that also hold a planning word. None names present or future plans that way outside dated or fixed records. The 22
  "First raised in" lines and all 53 entries of the findings backlog are still there. The last planning line changed today in 5e09cc21e2.
- RP-328: four waves with four records; in all four commits every edited page has as many lines as before.

### Wrong or inexact ids (6 items, all stay open)

| Item | Named id | What is wrong | Better |
|---|---|---|---|
| RP-469 | MG-3516 | The final answer without tools is tested, with limits 1 and 4 in the test and limit 2 in a mock command, but `--tool-iterations` belongs to the comparison command. There the option is off (`src/evolution/comparative_benchmark.cpp:588`; specs/1101, Assumptions). MG-3516 asks for a real provider call | none; needs a line in MG-3516 or a new id |
| RP-504 | MG-1405 | It passed with one clause about tempo words | MG-4022 (two readings), MG-2642 (status of each field), both pending |
| RP-573 | MG-2711 | It asks for snapped onsets, not for a stated tolerance | none |
| RP-635 | MG-2229 | It is about a metric that cuts a long song, not about a request that a provider cuts | none; the other five ids fit |
| RP-721 | MG-2148 | It ranks strategies against the bands of their style; it does not ask for a style tag | none |
| RP-726 | MG-3242 | It is about one counting tool, not about scripts outside the repository. In MG-1759, AC-1 forbids the command that AC-2 asks for | MG-1759 after that conflict is solved |

Older facts in the tables that changed: MG-3055 (RP-507) and MG-1873 (RP-465) have passed. The seams of regenerated bars
(RP-657, RP-622) are now MG-3972, pending.

### Nearest to closing

- **RP-657**: one line from the lead is missing. The design "the local model writes freely, then encodes" has no id and no
  rejection. MG-1254 does not ask for it.
- **RP-710**: one counting command with a pattern is left, `lanes/exploratory-closeouts.md:27`. Proposed text in place of lines 23
  to 28: "Placeholder count: in each section that starts with `## `, count the `{` characters with the editor's search. An open
  section gives the number in b134, a filled section gives 0. The brace in this instruction does not count."
- **RP-724**: the ruling exists, but the text allows only "merged with tests" or "retired". MG-1588 is a third way and is pending.
- **RP-398 and RP-400**: nobody has run the fixtures of the item as one recorded test. No engineering id will close them.
- **RP-312**: 24 of 96 planned cells were run and the run has ended. The text cannot be met; a change is for the owner.

### Duplicates

**16 can be merged** as "superseded": RP-330, 455, 483, 528, 532, 546, 550, 554, 560, 561, 584, 586, 630, 643, 707 and 738. RP-528 and
RP-554 point to RP-343, which is itself "not worth it": keep RP-343 if they are merged.

**40 ask for something that the other item does not.** Copy that part into the other item first; then they can be merged as well.
The part is in the table. Five point to an item that is already done, so nobody holds the missing part now: RP-363 (RP-215),
RP-555 (RP-530), RP-565 (RP-313), RP-578 (RP-505) and RP-614 (RP-629).

Two of those done items closed although a part of their own text was not answered:

- RP-530 asks for the measured cost of incomplete work. No page gives it.
- RP-313 asks for the metrics that were never checked, 119 of them. The page behind it ran 19 cases.

### Not worth it

None of the 18 meets its acceptance, so none is "done". Two hold a useful part, and both are kept elsewhere: RP-405 (in RP-541) and
RP-465 (in MG-1873, passed). RP-394 and RP-646 are the same list; keep one. RP-237 needs the owner's yes.

## Checks

- Planted cases for the script (`build.py`): one pending id, an id that does not exist, a passed id with a fault note, ids in
  short form ("MG-1, MG-9000-9002"), and one clean case. All five came out as they should. The first script, `join.py`, had no
  look at fault notes and missed short forms, so its counts were replaced.
- The table and the lists were built twice with the same bytes. The counts were made a second time with a separate command.
- sha256: `build.py` f4fa7b9a…, `hand.tsv` 60aa721f…, `recount.py` 8ea4ed28…, `rounds.py` d5154ff8…

## Not checked

- One reader made the comparisons, by reading. For most open covered items one missing part was enough to stop, so the table does not
  list every missing part, and the missing part is often the sentence of the ledger.
- No product test was run. A pass in main's ledger was taken as it stands, together with its notes.
- "No id exists" means that a text search of main's ledger found none.
- No sentence of the manuscript or the technical report was found wrong here. The papers were not searched for this question.
- The ledgers were read at one moment. A pass or a new id after e3683f3b42 is not in the table.

## Files

`C:/GIT/MidiGenesis-tmp/research-r/runs-28/`: `close.json` (1), `close-own-acceptance.json` (2) and `merge.json` (16) are in the
form that `rp-ledger-close.py` reads. No ledger was edited.
