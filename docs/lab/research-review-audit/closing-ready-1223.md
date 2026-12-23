# Ready to close: the files for the owner's questions 4 and 5 (2026-12-23)

Group R118. Nothing is closed here, and neither the ledger nor another page is changed. One reader, by reading. Ledger as of
10fd6f8049 (12:15 EST); engineering's ledger as of main c5a5429958. Work folder: `C:/GIT/MidiGenesis-tmp/research-r/runs118/`.

## Answer

| Question | Items in it | Ready | Condition |
|---|---:|---:|---|
| 4 | 48 (31 repeats, 17 not worth it) | **48**, or 47 without a yes to question 1 | RP-634 closes only after that yes |
| 5 | 10 | **10**, or 9 if the lead reads one rule strictly | RP-543, see contradiction 2 |

- **No item came off and none was added.** All 58 are open, and the acceptance of each is word for word the text that was judged in
  the morning. Only RP-405 got a new note (on E06), which changes nothing.
- **Every item that takes something over exists and is open.** I read both acceptance texts of each pair.
- **Two items lost something that the morning page had missed**, and one line was too short. All three are repaired by a line to
  copy: RP-732 (into RP-319), RP-511 (into RP-337), RP-506 (longer line in RP-331).
- **The closing tool alone is not safe for this.** Use `run-ready.py`, which checks first and then calls the tool.

## Contradictions between the rules and the lists

1. **RP-394 with RP-646.** One rule says they close together, another says that RP-394 stays open. RP-646 is on the list, RP-394 is not.
   Prepared: RP-646 closes and names RP-394 as the item that stays. Nothing is lost that way, because the two are the same list.
2. **RP-518 before RP-543.** RP-518 must stay open, so taken strictly RP-543 can never close. The rule was made because RP-518 pointed
   to RP-543. RP-518 asks for the rate of wrongly refused edits itself. Prepared: RP-543 closes, and RP-518 gets a note that it is no
   repeat any more. **The lead decides**; `--without RP-543` leaves it out.
3. **RP-363** is missing from the list of items that must stay open. It was answered and closed later today. So nine items of the
   first lists stay open, not ten as question 4 says.
4. **"I copy one line for 20 of those"** in question 4: it is now 21 items. They need 18 lines, because some share one.
5. **"Only new model runs could answer"** is not right for three of the ten: RP-346 asks for a rule, which is written; RP-511 and
   RP-564 repeat open items.
6. **RP-614** stays open but points to RP-511. It gets a note that names RP-337.
7. **The research rules** (`RP-723-rules.md`, section 4) say that "superseded" needs the field `superseded_by`. The tool does not write
   it, and 16 earlier closings lack it. `run-ready.py` writes it for these 58.

## What changed against the morning page

15 of the 58 closing texts differ from it. The ones that matter:

| Item | Change | Why |
|---|---|---|
| RP-732 | Now needs a line: "Failures are counted apart: cut-off, syntax and musical." | Only the draft study of RP-319 says so, not its acceptance |
| RP-511 | Now needs a line: "Repair success is reported per revising model." | RP-337 does not ask per model |
| RP-506 | Line now also asks that critics are compared with the fixed checks | RP-331 did not ask it |
| RP-570 | Line reworded so that it can be checked in the report | An acceptance line must test something (rule W4) |
| RP-404 | No longer says "no old entry will be reused" | `manuscript.md`, Section 10.2, items 2 and 6, still names old entries |
| RP-405 | Says that the rerun of X1 on a second machine was made | 132 of 132 outputs were equal (RP-541, today) |
| RP-634 | Names MG-4303 beside MG-3992 | The work moves there; MG-4303 is not in main's ledger yet |
| RP-564 | Adds that automatic revision lost a hand edit in 28 of 28 songs | "0 of 695 changed anything outside" alone sounds too good |
| RP-237 | Says that the folder asked for on 10 December is not made | **The owner asked for it.** Decision 97 came later. Tell the owner |

**The order "local model first, then cloud"** is asked by RP-347, RP-351 and RP-737, and all three close. MG-2532 names the route, but
nobody would measure it any more. The closing texts say so.

**New holders for items closed earlier:** RP-483 to RP-333 and RP-337; RP-455 and RP-561 to RP-337; RP-630 to RP-518 and RP-616;
RP-330 has none, because RP-237 is given up. RP-528 and RP-554 need nothing: RP-343 stays open.

**Sentences in the papers:** pairs 1 and 2 must not be applied (RP-343 stays open). Pairs 3 and 4 are in the papers already; a second
time would double pair 3. Only pair 5 (RP-543, `technical-report.md`) is left, and `run-ready.py` adds it.

The reason against closing, for each of the 58, with my answer, is in `opposite-view.tsv`.

## Commands for the day of the yes

In a clean worktree on the newest `research/paper`, with that day's date. Without `--write` a command only tries.

```bash
T=C:/GIT/MidiGenesis-tmp/research-r/runs118/run-ready.py
python -I $T . q4 --date 2026-12-24 --question1-yes --write   # leave out --question1-yes if question 1 is not a yes
python -I $T . q5 --date 2026-12-24 --write                   # add --without RP-543 for the strict reading
git diff --stat
git commit -m "Research ledger: items of questions 4 and 5 closed" -- docs/lab/paper/ledger.json docs/lab/paper/technical-report.md
```

- The two questions do not depend on each other; either can come first or alone.
- If question 1 gets its yes later: `python -I $T . q4 --date ... --only RP-634 --question1-yes --write`.
- The first command copies the lines before it closes anything. OLD and NEW of each line: `copy-lines-q4.json`, `copy-lines-q5.json`.
- Keep open as long as these closings count on them: all items named in `holders.json`.

## Tried on copies of the ledger

| Test | Result |
|---|---|
| Question 4, then 5 | 48 and 10 closed; 717 and 769 of 786 items untouched; every other change is a planned line or note |
| Question 5, then 4 | same ledger, except the order of two notes in RP-483 |
| Second run | refused, same bytes |
| Seven planted faults: wrong id, item already done, acceptance changed, RP-337 closed, RP-518 closed, target changed, sentence missing | each refused, ledger unchanged |
| Newest ledger (6135662d3c) | same counts |
| **Tool alone**, second run | writes all 48 texts a second time |
| **Tool alone**, wrong id | ignores it and prints "updated 1" |
| **Tool alone**, date | always writes 2026-12-23 |

## Not checked

- Whether question 1 has been answered.
- Whether the open MG items will be built. Several closings count on them, and all were still open on main.
- The findings below each acceptance were read, but not each compared with a holder.
- The papers were searched by words and by the cited line numbers (all still right), not read through. `check_tables.py` was not run.

## Second reading (research lead, 2026-12-23)

- **Contradiction 2:** RP-543 closes. RP-518 asks for the rate of wrongly refused edits itself and stays open, so nothing is lost. The order "RP-518 before RP-543" was only made because RP-518 pointed to RP-543; the note prepared for RP-518 replaces it.
- **Contradiction 1:** as prepared, only RP-646 closes.
- The owner's questions 4 and 5 now say 21 copied lines, nine items that stay, three of ten that need no model run, and that RP-237's folder is given up.
- **The closing tool is repaired:** it takes the date, and it stops at an unknown id or at a text that is already there. `run-ready.py` hands the date on. I tried both questions again on a copy: same results, a second run is refused.
- The 16 earlier closings without `superseded_by` have it now, taken from their own outcome text.
