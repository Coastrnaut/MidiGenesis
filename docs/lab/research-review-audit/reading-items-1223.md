# Open research items that need only reading or counting (R127, 2026-12-23)

Branch research-runs127, from origin/research/paper at 5752e5fe50; engineering's ledger and code as of main dbccf0228a. Work tables:
`C:/GIT/MidiGenesis-tmp/research-r/R127/`. Nothing is closed here; ledger and papers are not edited. One reader. Times in EST.

## Finished: ready to close

| Item | Question | Answer | Evidence |
|---|---|---|---|
| RP-359 | Does the order of candidates hold with more seeds, and what does a bigger pool buy? | Weighted score: always holds. Pareto order: 92 to 96% of pairs hold. A pool 8 times larger adds about 0.01 to the best score and no variety | section "RP-359" below |
| RP-292 | Was a core of 4 to 6 claims fixed before the results? | **Yes.** The ledger says no record was found; there is one: C01, C02, C05, C06, C13, C20 | `v2/narrative-plan.md:1,5,13-20`, commit a24c76ab08 of 12-06 19:26, unchanged since. The frozen build is of 12-09 15:05 (3190b5597), so every registered run came later |
| RP-423 | Do the two deviation logs agree? | **Yes.** Items 26 to 66 and 74 stand in both. 34 are equal word for word; in items 26 to 33 only "item" reads "row". Items 1 to 25, 67 to 73 and 75 stand only in `deviations.md` (24 is there in other words), and the log says so for 67 to 73 | `devlogs.py`; `v2/deviation-log.md:260-266`. Mac branch: decided by the owner (RP-761) |
| RP-693 | Is each old plan statement labelled, and did the energy and density test run? | **Yes.** All nine are labelled. E03 is the run: 11 levels, 3 seeds, 24 songs per control, on the pinned build | `rp-guides-limits.md` ("Old plan text, labelled"); `manuscript.md:1141`; both pages are corrected on main (`autocreator.md:5`, `quality-gate.md:7`) |
| RP-227 | Does a research page still ask people to type a search pattern? | **No** in `docs/lab/paper`. The folder that was left, `docs/lab/reference`, no longer exists on main | `git ls-tree` of main; its texts went into `docs/guides`; eight places there and in README, CONTRIBUTING and CLAUDE.md belong to MG-1164 (RP-441) and RP-236 |
| RP-657 | Has each of the eight designs a home? | **Yes**, the last one too: writing freely first and encoding later is an arm of RP-334, whose acceptance names it | table below |
| RP-787 | Where are the ten asks of RP-701? | The last one without a home is now MG-4383 | `named-follow-ups.md` ("RP-787"); main's ledger: MG-4383 pending, "Closes RP-787 on research's side" |


## RP-314: rate of unsupported statements in stored critiques (plan, 18:50 EST, before the sample was drawn)

The page `rp314-critique-support.md` found no stored critique under `docs/lab` and had not opened the private output repository. There
are some: folder `midi-production/P1` holds 909 comments of a real model on 189 songs (counted by file form; I had read the start of
five comments of one song, which is left out). Sample: the 17 songs in which no proposal was applied, so that every comment is about
the final notes; one comment per song, drawn with seed 314. Rule, verdicts and numbers: section 1 of that page, unchanged, except for
the files that are open. Every number and bar is checked against the notes of the kept MIDI file. No comment text is copied here.
