# Open research items that need only reading or counting (R127, 2026-12-23)

Branch research-runs127 from origin/research/paper at 5752e5fe50; engineering's ledger and code at main dbccf0228a. Work tables and
scripts: `C:/GIT/MidiGenesis-tmp/research-r/R127/`. Nothing is closed here; ledger and papers are not edited. One reader. Times in EST.

**After this page (lead, 19:05 EST):** 10 items closed and RP-558 marked as superseded. RP-423 stays open: three items must still be copied to the second log.
The sentence for RP-292 is in the paper. Five of the seven wrong statements of RP-314 were confirmed with another MIDI reader. The missing backup was reported to the PM.

## In short

- **248 items are pending.** (a) can be done today by reading or counting: **9**. (b) already answered: **6**. (c) wait: **233**.
- **12 can be closed** (6 of a, 6 of b); texts below. Three of (a) were read and stay open.
- **New result, RP-314:** a real model's comments on finished songs were checked against the notes, 17 songs, 146 statements. 62% are right, 5% wrong, 33% cannot be told. The wrong ones mostly name one bar too many.
- **Please act (found under RP-757):** 83 folders with gate evidence, from 12-14 to today, have no copy in the results repository. The ledger on main cites 43 of them, for 1,116 features. The folder is not in Git.
- **For engineering:** the wording of the release table (RP-690) has no id.

(c) waits for: engineering 156; model runs or a yes for them 19; the parked 400 USD study 15; an answer of the owner 13; an offline run or a source that research must
get first 11; reproduction or closing work of the lead 7; the parked documentation system 5; not to be touched by this group 5; the OpenAlex key or free budget 2.
Every item with its group and open ids is in `sorted.tsv`. The groups of (c) come from the ledger text and the state of the ids, not from a new reading.

## Can be closed

| Item | Question | Answer | Evidence |
|---|---|---|---|
| RP-314 | How many statements in stored critiques are unsupported? | 5% wrong (1.9 to 10.0) and 33% not decidable in 17 real comments; 0 of 120 and 120 of 120 in the mock ones | section below; E48 `result.json`, `mock_faithful`, `mock_planted` |
| RP-359 | Does the order hold with more seeds, and what does a bigger pool buy? | The weighted score keeps it always, the Pareto order for 92 to 96% of pairs. Eight times more songs add about 0.01 to the best score | section below |
| RP-292 | Was a core of 4 to 6 claims fixed before the results? | **Yes**: C01, C02, C05, C06, C13, C20. The ledger says no record was found | `paper/v2/narrative-plan.md`, commit a24c76ab08 of 12-06 19:26, unchanged. The registered runs came from 12-09 on. X1 to X8 were known before |
| RP-423 | Do the two deviation logs agree? | **Yes** for items 26 to 66 and 74 (34 word for word; 26 to 33 say "row" for "item"). The others stand only in `deviations.md`. Items 67, 69 and 71 concern entries and were not copied, though the README asks for it | `devlogs.py`; `v2/deviation-log.md:260-266`; `paper/README.md` |
| RP-693 | Are old plan statements labelled, and did the energy and density test run? | **Yes.** E03: 11 levels, 3 seeds, 24 songs | `rp-guides-limits.md`; `manuscript.md:1141`; both guides are corrected on main |
| RP-227 | Does a research page ask people to type a search pattern? | **No** in `docs/lab/paper`. `docs/lab/reference` no longer exists on main | file list of main. The places in the guides belong to RP-441 and MG-1164; one counting pattern in `lanes/exploratory-closeouts.md:27` to RP-710 |
| RP-387 | Is every open literature link reviewed, or listed with a reason? | **Yes**, with the 15 reasons below | section below |
| RP-657 | Has each of the eight designs a home? | **Yes.** Seven in `rp-loop-m.tsv`; writing freely first and encoding later is an arm of RP-334 | `lit-continuation-and-encoding.md:129` |
| RP-787 | Has the last ask of RP-701 an id? | **Yes**, MG-4383, "Closes RP-787 on research's side" | main's ledger; `named-follow-ups.md` |
| RP-452 | How accurate is the key estimate? | Right in 215 of 419 funk songs and 110 of 127 others; the `as` profile stays refused. "Right" means the asked key, not a heard one | `rp452-key-accuracy.md`, `key-estimate-second-method.md`. The independent key check is RP-403, open |
| RP-724 | Is there a ruling on roles without tools? | **Yes**: a product option, MG-1588 (owner decision 297). The acceptance asks for the ruling only | main's ledger, MG-1588 AC-1. Building it stays open there |
| RP-558 | Is a finished run compared with the request? | The same question as RP-514, which stays open | `rp-loop-p.tsv`. Add to RP-514 first: "each run also records cap, cost, stopping rule and selector" |

**Closing texts** (each starts with "2026-12-23:" and ends with "Evidence: reading-items-1223.md.")

- RP-314: "Rate described on 17 comments of claude-opus-5-5: 91 of 146 statements supported, 7 contradicted, 48 not decidable; mock comments 0 of 120 and 120 of 120 flagged. One reader."
- RP-359: "Order stability and pool size counted on 13 stored pools of 200 songs; exploratory, not about which song is better."
- RP-292: "The core of six claims was fixed on 2026-12-06, before every registered run. The earlier note 'no record was found' is wrong."
- RP-423: "Items 26 to 66 and 74 agree in both logs; the earlier note that only item 65 does is wrong. The Mac branch rule is decided (RP-761)."
- RP-693: "All statements are labelled and both guides corrected on main; E03 is the energy and density test."
- RP-227: "No typed pattern is left in `docs/lab/paper`; one counting pattern is RP-710, the guides are RP-441."
- RP-387: "15 links still say 'unreviewed'; each has a reason on the page. None is counted."
- RP-657, RP-787: "Every design (ask) has an id, a result, an arm or a rejection."
- RP-452: "Accuracy measured on 546 songs with an asked or declared key; too low to judge single songs. The `as` profile stays refused. The independent check is RP-403."
- RP-724: "Ruling recorded: product option, MG-1588." RP-558: "Superseded by RP-514."

**For the papers (not edited).** RP-292: `manuscript.md`, Section 7.3 (lines 1658-1661), add "The six claims were chosen on 2026-12-06, before any registered run
(`v2/narrative-plan.md`)." RP-314: no sentence proposed. The comments come from the P1 songs; Section 8.2, item 19, speaks
of other runs (RP-031 and the supplement), and I did not look for another place.

## RP-314: comments of a real model against the notes

- `rp314-critique-support.md` found none because it did not open the private results repository. `midi-production/P1` there holds 909 on 189 songs. The session
  stores hold none (879 read), so the replies are only in the run checkpoints.
- **Sample:** the 17 songs in which nothing was changed after the comment, one comment each, seed 314; plan committed before the draw (223ec08a96). All 17 MIDI files match their hash.
- **Mean share per song (95% interval over songs):** supported 0.62 (0.54 to 0.70), contradicted 0.05 (0.02 to 0.10), cannot be told 0.33 (0.24 to 0.42). Wrong ones are 7 of the 98
  that can be decided, in 6 songs.
- **The seven:** a bar in a list that does not fit (4), a wrong section name (1), a velocity range too narrow (1), "only two parts play" while the drums play too (1).
- **Cannot be told:** mostly values of the product's own measures, which I did not recompute, and counts of findings that are not stored.
- **Checks:** the two planted statements came out as the plan of that page asks. **Limits:** one reader, no blind second look (the plan asked for one); songs without a change are not a random
  choice; one model at one effort. Advice and taste were not judged. No comment text is copied. List: `crit_score.py`.

## RP-359: 7 plans (four objectives) and 6 presets (own terms), 200 seeds each, plan committed before the run (18:34)

Pairs that keep their order when seeds 101 to 200 join the first 100, mean for plans / presets: weighted sum 1.00 / 1.00, Pareto 0.92 / 0.96, front then crowding
0.87 / 0.77, Chebyshev 0.97 / 1.00, 35 weightings 0.95 (plans only). The first pick stays the same in 7, 7, 5, 7 and 5 of the 7 plans.

Pool 25 to 200: best score 0.584 to 0.595 (plans), 0.747 to 0.752 (presets). Only crowding gains variety (distance 3.05 to 4.22), at the score of random picks.
Control: my rankers gave the program's stored order for all 7 plans.

## RP-387: the 15 links

| Links | Reason |
|---|---|
| Agogic (C01), SAFEdit (C04), LLM-42 (C20) | Web text compared today, not a full read: our numbers agree. SAFEdit prints +9.3 for Chinese where its table gives 6.3; our range is not affected |
| 2610.19999 (C04) | Numbers were checked by group R26 and the lead on 12-22; only the status word is old |
| 10.1145/3839592.3839710 (C01), 10.1109/access.2026.3751322 (C06 and C13) | Only the abstract is open to us; searched again today, no open text |
| 8 links under replaced reasons (C01 four, C03 one, C07 three) | They support nothing now |

## Read, and still open

- **RP-690:** the manuscript names all 16 checks; the release pages on main name some and say "pending". New wording is needed, and no id was found for it.
- **RP-756:** the guides are corrected on main; the threat register still says "planned" for T01 and T20 (MG-2338).
- **RP-374:** the collections we used have fingerprints (specs 3704, 3705, 3708); two were never downloaded, so the owner must say whether that part is dropped. The GM1 document stays unread.
- **RP-757 (in group c, the lead's work):** decided: `neto2026.pdf` and the audit scope. Have an id: page headers MG-1852, paper manifest MG-1897. The folder's README tells current from old pages, by hand. The ledger's 80 old counts all belong to closed items. Left: the backup above (last one 12-12 18:23; `ev-missing.txt` lists the folders), whether four generated lists stay in Git, and the old title of RP-105.
- **State of ids:** RP-321 waits for MG-4190, 4191 and 4192, RP-581 for MG-4196; their ledger entries do not say so. RP-518 (rate of wrongly refused edits) and RP-555 (work lost in an outage) have no id.

**Not checked:** the 233 items of (c) one by one; whether named tests pass; the paper sentences beyond those named; the threat register beyond T01 and T20; whether the evidence is copied somewhere else. The comparison was by folder name, not by content.
