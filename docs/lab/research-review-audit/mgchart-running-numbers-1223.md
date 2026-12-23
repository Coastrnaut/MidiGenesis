# Numbers in the running text of the MGChart paper (R120 and R123, 2026-12-23)

**Answer.** Every number in the paper has now been looked at, from the title to Appendix B. One number is wrong: line 578 says
0.90 where the scale of the score needs 90. For 21 numbers no open file holds the source; they are listed below. The known
difference "17 of 50" (seven places) has an explanation: our check leaves out one id that the paper counts (below).

**Applied by the lead, 23 December, 18:00 EST:** lines 578 and 533 corrected as proposed, and the seven rows for "17 of 50" now count the empty
take too, as section 5.5 of the paper says (sixteen without any definition, one defined only in an engineering specification).

## By section

R120 left 602 numbers without a row (321 in digits, 281 as words). R123 went through them section by section.

| Section | Looked at | New rows | Words checked apart | States no result | Without a source, or wrong |
|---|---|---|---|---|---|
| Title block | all | 2 | 1 | 5 | 1 |
| Abstract | all | 2 | 3 | 7 | 1 |
| 1 Introduction | all | 4 | 3 | 16 | 1 |
| 2 The system | all | 8 | 4 | 24 | 0 |
| 3 The historical 400 | all | 93 | 14 | 49 | 7 |
| 4 Metric audit | all | 77 | 37 | 90 | 4 |
| 5 Translation fidelity | all | 11 | 7 | 23 | 1 |
| 6 Study R2 | all | 17 | 1 | 12 | 4 |
| 7 Threats to validity | all | 5 | 3 | 6 | 1 |
| 8 Related work | all | 10 | 3 | 11 | 0 |
| 9 Limitations | all | 1 | 2 | 3 | 1 |
| Appendices A and B | all | 16 | 2 | 17 | 1 |
| Total | | 246 | 80 | 263 | 22 |

The new rows include nine song ids that state a result (lines 379 and 582). Four older rows without a source have one now:
991 (lines 77 and 700), 27 lanes (143) and the seed 2701 (255). For 991 we count the steps registered by 15:11 EST, the time
the paper names. The paper's check ends with "closed 49, match 836, mismatch 7, failures 0".

## Wrong

| Line | Paper | Source | Proposed sentence |
|---|---|---|---|
| 578 | 0.90 | 90 (`velterm.tsv`, CHART minus margin; the score runs from 0 to 100) | "... because a strict pass needs a value above 90." |

## Right, but the words could be clearer

- **Line 533, "The report lists six deviations".** Section 6 of the R7 report is called "Deviations and notes". It has seven items:
  the last is "Notes" and the third is "Interpretations fixed before the run". Proposed: "The report lists six numbered
  deviations and interpretations."
- **"17 of 50" (lines 45, 979, 992, 1002, 1102, 1189, 1272).** `sources.md` marks 16 ids as undefined and one more, the empty take, as
  defined only in an engineering specification. Together they are 17, as lines 979 and 980 say. The seven rows count only the 16.
  The oracle's log also speaks of 16, for the development set, so the lead should decide.
  Proposed for their column `how`; it gives 17:
  `sum(c[1].startswith('U / U') or '(SPEC)' in c[1] for c in cells('id | old'))`. The rows were not changed.

## Without a source that we may open (21)

The paper needs no change for these unless the lead finds another value. "Closed" means a folder this work may not read.

| Lines | Number | Why it is open |
|---|---|---|
| 20, 32, 75, 499, 895, 1105, 1220 | one model | only the archived reply records name the model of each song |
| 257 | one agent wrote briefs 015-200 | closed assessment |
| 261, 262, 264 | one guide, template, system text and example; thirteen songs | the record of what was sent is in a closed folder |
| 412 | 2 h 24 min (two numbers) | no file holds it; worked out by hand from 21:21:32 to 23:45:31 EST, equal |
| 436 | one chart cut off at the output limit | only the run record shows it; not opened |
| 787 | 16 terms of the second candidate | the list of its terms is in a closed page |
| 821 | six titles of the pilot | no result file found outside closed pages |
| 1042, 1043, 1045 | 1,229; 525; 1,020; 650 (costs of R2) | closed assessment |
| 1266 | 200 O files compared with V2 | closed assessment; "none of 200 equals the factory MIDI" was computed again and holds |

## How far the check goes

- 117 of the 326 new checks read a report, a protocol, a program or a printed output, not data. They show that the paper
  copied it correctly, not that it is right.
- 22 of the 326 only test that a sentence or a pattern stands in the source, because the source writes the number as a word.
- Numbers quoted from other papers (Section 8) were compared with our cached copies.
- The "no result" group is our reading: words such as "one of", song and seed numbers, parts of definitions. The list with a reason for
  each is `123-no-result.tsv`.
- The 604 numbers that R120 left out by form (dates, section numbers, versions, hashes) were scanned, not checked one by one.
- Values that the paper withholds ("after parity") were not looked at.

## The 80 number words

`number_lineage.py` knows five number words, so rows for "none", "one", "two" and the like cannot go into the table yet. They are in
`123-words.tsv` and pass the same check with a longer word list ("match 80, failures 0"). The table also passes with that list.
Proposed: add the words from `123-words-check.py` to `WORDS`, then append the 80 rows. The tool was not changed here.
With its short list the tool stops with an error, instead of naming the line, when a word it does not know stands where a row expects a number.

## Trial of planted faults

- R123: every new or changed row got a wrong number in a copy of the paper (six copies, about 42 faults each). The check reported
  250 of 250. The words: 80 of 80.
- R120, by the research lead (13:26 EST): 11 of 11.

**Files:** `C:/GIT/MidiGenesis-tmp/research-r/runs123/`: `123-dec-a.py` to `123-dec-c.py` (one decision per number), `123-engine.py`
(turns them into rows), `123-differs.tsv` (the 22), `123-words.tsv`, `123-plant.py` and `123-count.py`. The list of all 1,850 numbers is
`123-list0.tsv`. R120's files are in `runs120/` beside it.
