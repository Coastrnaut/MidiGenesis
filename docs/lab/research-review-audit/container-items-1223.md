# Thirteen open items that say nothing about where they stand (R94, 2026-12-23)

Branch research-runs94, from origin/research/paper at fd673bdcdd.

## Plan (written about 07:43 EST, before any finding was sorted; the first version said 07:50 by mistake)

What the ledger says before the work starts (read): RP-246 to RP-249 and RP-251 to RP-258 are not pending. Their status is
`superseded`, with the note "its findings are now in RP-259..RP-777 (field parent); dropped information-only rows per owner
2026-12-12". Only RP-290 is pending, and it has half an outcome. So the question changes from "what do these items hold?" to
"did every finding arrive somewhere, and is the place it arrived at still open or honestly closed?"

1. **Complete?** Join each row of the twelve tables in `docs/lab/paper/findings/` to the row map of the split
   (`docs/lab/idea-inventory/rp-split/full/rp-split-map.tsv`) and then to the ledger item of today. Count the rows with no line in
   the map, rows whose item no longer exists, and findings that were in the item at the split and are gone now.
2. **Dropped rows.** Information-only rows were dropped by the owner. Read those that hold a word of doubt or of a task (list of
   words fixed in the script before it runs) and a random sample of 30 of the rest per item (seed 1223). A dropped row that holds
   a real task is a loss.
3. **Closed items.** For every child item that is done or superseded, read its findings beside its outcome. A finding is
   *answered* only if the outcome or the page it names deals with it. Else it is open work, or held by another open item (named).
4. **Open items.** A finding in a pending child is held; a sample is read to see that the claim fits the row it came from.
5. **Papers.** While reading, note each finding with a number or a statement that a sentence of the papers contradicts. Quote both.
6. **Check of the method.** Ten findings called answered, chosen with seed 1223: look for the opposite.
7. **RP-290.** Look at where the twelve pages are today.

A row is "ran" when a script counted it, "read" when its text was read, "inferred" otherwise. At most 12 new rows are proposed.

---

# Results (2026-12-23, 07:43 to 08:00 EST)

## Answer

- **The task sheet was wrong about the state.** Twelve of the thirteen items are not open. They were split on 2026-12-12 and are
  `superseded`; only the outcome line is empty. The one open item, RP-290, is finished on main.
- **Nothing was lost in the move (ran).** 4,765 rows: every one is in the split map, every target item still exists, and no finding has
  disappeared from an item since.
- **But the split dropped real research tasks (read).** 181 rows were dropped as "not a feature: study, record, owner decision or
  process rule" (141 of RP-249, 40 of RP-257). The test was "does the product need it", not "is it research". Nearly all of these tasks
  exist elsewhere under another number. Four have no home (rows 1, 2, 9 and 10 below).
- **Items were closed "as recommended" while the recommended work was not found (read).** The owner's packet said "research records", "research
  re-reads", "research opens two items". For RP-380, 381, 382, 488, 645, 651 and 701 I found no such record (rows 3 to 8).
- **Ten points in the papers are contradicted by a finding or by the papers themselves** (16 pairs, `container-items-1223/pairs.md`). The clearest: both papers say that no
  experiment here tests crash recovery, while E08, in the same papers, stopped 595 processes.

## Counts per item (ran)

A row is one line of the item's findings table. "Closed" and "open" are the state of the item that holds the row today.

| Item | Rows | In closed items | In open items | In merged items | Dropped 12-12 | Where |
|---|---|---|---|---|---|---|
| RP-246 | 144 | 99 | 32 | 0 | 13 | RP-376 to 382 |
| RP-247 | 313 | 169 | 109 | 0 | 35 | RP-383 to 402 |
| RP-248 | 86 | 11 | 48 | 0 | 27 | RP-355, 403 to 412, 777 |
| RP-249 | 361 | 55 | 133 | 0 | 173 | RP-413 to 431, 777 |
| RP-251 | 46 | 14 | 0 | 0 | 32 | RP-495 to 500 |
| RP-252 | 1,702 | 261 | 1,080 | 88 | 273 | RP-501 to 662, 776, 777 |
| RP-253 | 290 | 69 | 8 | 0 | 213 | RP-663 to 669, 776, 777 |
| RP-254 | 302 | 78 | 15 | 0 | 209 | RP-670 to 677, 777 |
| RP-255 | 365 | 72 | 34 | 0 | 259 | RP-678 to 688, 777 |
| RP-256 | 205 | 99 | 70 | 0 | 36 | RP-689 to 705, 777 |
| RP-257 | 758 | 172 | 434 | 4 | 148 | RP-648, 649, 660, 661, 706 to 767, 777 |
| RP-258 | 193 | 50 | 24 | 0 | 119 | RP-768 to 775, 777 |
| Together | 4,765 | 1,149 | 1,987 | 92 | 1,537 | |

"In closed items" is not the same as "answered": an item can be closed by the owner without an answer to each finding. "Dropped" means
information only, by the owner's rule of 2026-12-12. One line per row: `container-items-1223/rows.tsv`.

## New rows, the most useful first

Checked against all 777 research items by several words each (ran), and against main's engineering ledger where a product change is asked.

| No. | Title | Question | Done when | Who |
|---|---|---|---|---|
| 1 | A real model and orders hidden in a song | Does Claude follow an instruction that stands in a track name, marker or lyric? E34 used a scripted attacker. RP-596 only asks to mark such text as data | At least 20 planted texts and 20 harmless twins, each sent once; followed or not, and what the checks stopped, with intervals; papers say "real model" only for this | research; needs the owner's yes for the calls |
| 2 | Do our scores only tell genres apart? | How much of a difference in a score is explained by the genre alone? | Recorded songs only: per metric and for the composite score, the share explained by genre, and one comparison with and without genre held fixed; a planted genre-only metric is caught | research, offline |
| 3 | A verdict for each of 31 listening and workflow questions | Which questions of RP-380, 381 and 382 can a script answer, and which are blocked because no participants are allowed? | One table, 31 lines: proxy with its command, or "blocked" with the reason | research, documents only |
| 4 | The ten adopted asks of RP-701 | Where will the ten asks that the owner adopted on 12-12 be found when the 400 USD study restarts? | Each stands in the version 7.1 text or in an engineering id (MG-3451 holds the chord labeller); RP-190 names the list | research |
| 5 | Eight features read into the reviews | Which of the eight in RP-651 did a reviewer really ask for? | Each: quoted ask with an id, already covered by an id, or no ask | research, documents only |
| 6 | Leftovers of RP-645 | Are the seven gaps ruled? | Each has a ruling. Found: roles arm is RP-331, plan sensitivity was RP-355, tempo sources are RP-538. CS-3 already gives both arms one repair. Not found: MusiChat in Table 1 or a reason against it, sources for section seams in the register, how CS-3 fixes representation and decoding in advance | research |
| 7 | Two studies that never got a number | Do "effect in real runs" and "provider comparison by argument node" (RP-488) become items or not? | Two items, or two reasons. The third, completion beside protection, is in RP-406 | research |
| 8 | Six screening rows still say "for the lead" | Are the six `defer` rows of `screening.csv` true today? | TOMI and the skeleton paper were reviewed later, but their rows still say "not read"; each row gets its verdict; the two repeat-safety works are read or listed as unread (RP-390, RP-542) | research |
| 9 | Second look at "no network" | Does the offline command-line program link any network library at all? | A test lists the libraries that the program imports and fails if a planted one is added. RP-525 and 549 ask for traffic capture, which is another check | engineering |
| 10 | Does hiding unsupported features save requests? | Are fewer requests refused when the program first checks what a model can do? | Count over recorded calls, with and without the check; if the records do not allow it: "not measurable" | research |

Checked and not proposed, because they have a home: scan for local paths (RP-410), link directness (RP-388), closing-note seam metrics (already "by
construction" in `seam-metrics.md`), prompt comparisons (RP-343), lessons and labels in the manuscript (RP-486, RP-292).

**Old marks.** Eleven rejected ideas in `findings-backlog.md` still say "open", but their item RP-777 is closed. All have a place or a ruling:
FluidSynth rights MG-1449 and MG-1738; Qwen pairs RP-346; six contradictions, the overlap fallback and one key per study RP-190 (the last two are my inference); two later papers,
authors and venue: the owner's ruling on RP-487; key profile RP-452; pair counts MG-1102 and RP-415; cloud models from the command
line: still refused on main. The column can be brought up to date.

## Outcome lines and closing

The twelve are closed already. The line only fills the empty field. Text for each, with the numbers of the table above:

> split on 2026-12-12: of N rows, D were dropped as information only and the rest are in RP-…; checked on 2026-12-23, none lost
> (container-items-1223.md)

| Item | Safe without another step? |
|---|---|
| RP-248, 251, 253, 254, 255, 258 | Yes. In the dropped rows that I read, no task without a home |
| RP-246 | After row 3 |
| RP-247 | After row 8 |
| RP-249 | After rows 1, 9 and 10 |
| RP-252 | After rows 5 and 6 |
| RP-256 | After row 4 |
| RP-257 | After row 2 |

Row 7 came from the sister item RP-250 and holds none of the twelve back.

**RP-290 can be closed.** Proposed: "done: the reference pages were folded into the product docs on main (46f605e1c1, 2026-12-14, owner
decision 97); `docs/lab/reference` no longer exists there, and `mcp_check.cpp` now reads `docs/mcp/README.md`. The page with the build
command for the samples left together with the samples. The two owner pages were not looked at; they are not reference pages." (Ran: file list of main at c5a5429958. Not
checked: whether every sentence that the table wanted to keep is in the new pages.)

## Sentences that the papers contradict

Full pairs: `container-items-1223/pairs.md`. Tried on copies (ran): 16 of 16 old texts occur once, line counts 2,480 and 3,150 unchanged,
table check 0 problems. None is a sentence fixed before the runs. MS = `manuscript.md`, TR = `technical-report.md`.

| Pair | The paper says | Against it |
|---|---|---|
| 1 to 4 | MS: recovery is covered by tests, "not by experiments here". TR: "No experiment here tests recovery, restoration"; "Persistence (C09) is designed, not measured" | MS, E08: "0 of 1,000 … 0 of 595 killed". RP-545: 377 of 377 stored versions read back, also from a backup |
| 5 to 7 | TR: "The screen was not tested here"; "at an error rate we did not measure" | TR, Table T11: "missed 20 of 160 planted copies … flagged 9 of 100 pairs that were not copies" |
| 8 | TR, Table T2: MusicXML "reports what it cannot write" | TR, Section 10: church-mode key signatures and late notes "are lost without a notice" |
| 9 | TR, Table T2: "Still open: MODULATE key changes and a MIDI overlap report" | TR, three rows below: "MODULATE writes song key changes; MIDI export reports every same-pitch overlap" |
| 10 | TR, Table T2: engines "realise … harmony CADENCE" | RP-606: "CADENCE AUTHENTIC changes no engine-part note in 11 of 28 songs", in 8 without a warning |
| 11 | TR: a lock fix was planned, "their status is not reported here" | MS, limitation 11 reports it |
| 12, 13 | Both: 11 of 20 roles "are untested in any experiment here" | E36 checked the rights of the 17 roles that have tools (with mocks) |
| 14 | MS, E07: "Known losses are same-key overlaps and velocity clamping" | RP-400: 17 of 37 kinds of content change, one is named |
| 16 | MS: apart from 19 made-up pairs, "every metric check so far used the system's own outputs" | RP-401, RP-640 and RP-641 used songs written by hand |
| 15 | MS: CS-10 (workspace under crashes and merges) is only a "Candidate" | E08, RP-543 and RP-545 answer parts |

Pairs 1 to 4, 5 to 7, 12 and 13 come from scope: the sentences date from the first revision and mean X1 to X8, but say "here".
Left alone: "No Pareto-vs-scalar experiment exists" (TR, merged baseline page). X7 is that experiment, but this part is a dated copy.

Measured results that neither paper names (searched by item number, page name and main figure): RP-397 (0 of 695 edits changed anything outside their place; automatic revision lost
a hand edit in 28 of 28 songs), RP-401, RP-568, RP-640, RP-641, RP-760. Apart from pair 16 no sentence speaks against them.

## Check of the method: ten answered findings, looked at for the opposite

Drawn with seed 1223 from the 411 findings of closed items that the owner did not close by a ruling (ran). The opposite was looked for by reading.

| Finding | Opposite found? |
|---|---|
| RP-767, 52 of 474 pages are copies | No: counted again, 22 groups |
| RP-706, two processes on one spend ledger | No: `core.budget_journal_faults` does this. The general case stays open (MG-2093, MG-2147) |
| **RP-653, scores carry spelling, voices and key** | **Yes, in part:** a church mode gets the wrong key signature without a word (RP-318) |
| RP-683, both arms in one place are refused | No |
| RP-689, P010 compiles with one warning | No. The studio does not name what an import dropped (MG-1607, open) |
| RP-668, D minor plan with a raised third | No: recorded as fixed. No denominator is known |
| **RP-516, one part at a time works** | **Yes, in part:** a version cannot be accepted while the plan is attached (MG-4112, open), and a bass bar gave one version instead of five (RP-760) |
| **RP-601, show when a ranking changes with more samples** | **Yes, in part:** we measured it, but the program does not show it (MG-1918, open) |
| RP-762, inventory rows | No |
| RP-694, 70 of 73 cut replies | No: counted again |

Three of ten closed findings are only partly true today. Each missing part has an engineering id or, for RP-653, a known fault with no id
(`rp318-rp490-musicxml-and-schemas.md`, "none found"). So "closed" here means "has a place", not "all of it works".

## What was read, and what was not

- **Read:** 752 of the 1,537 dropped rows: all 433 with a word of doubt or a task, and 319 of the others (30 per item, or all where there
  were fewer; seed 1223). Text cut at about 300 characters. All 688 findings of the 129 closed or merged items beside their outcome; outcomes cut at 600 characters.
- **Not read:** the other 785 dropped rows. The 1,208 findings in open items were not sorted one by one: they are held. I read 12 of them by lot and
  80 that speak of a paper, a fault or a contradiction; each fitted its item.
- Whether an open item asks *all* of a finding was judged by its words, not by a test. One reader.
- "Not found" means: not in the ledgers and the filtered page list of `docs/lab`, by words. The private repositories were not searched.
- Some findings point to closed folders. Only their summary lines in the tables were read, never the files.
- No product program, build, test or model was run. Nothing is closed and no ledger or paper is changed here.

## Second reading by the research lead (2026-12-23, 07:59 EST)

- **Applied:** all 16 pairs. I read the source lines behind pairs 3, 8, 10, 14 and the E36 row: 377 of 377 versions in 25 folders, church modes and late notes, 11 of 28 songs with 8 silent, 17 of 37 parts, 17
  roles with tools. They agree. I did not repeat the join of the 4,765 rows, and I did not read the dropped rows myself.
- **"Closed as recommended" is no loss of the owner's.** The owner closed the items on our recommendation; the follow-up work that we named there was ours, and we did not enter it. Rows 1 to 8 and 10 are now
  RP-784 to RP-789. Row 9 went to engineering.
- **RP-290** is closed with the proposed line. The twelve split items get their outcome line; the open rows they pointed to now have a number.
