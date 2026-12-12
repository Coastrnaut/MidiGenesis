# Count, figure and literature link recheck (RP-686, RP-688, RP-764)

Research, 2026-12-12 (EST). One internal, AI-assisted reader; not peer review. Input: `research/paper` at 155788c32.
No manuscript, register or ledger file was changed. The rows are in
[rp686-counts.tsv](rp686-counts.tsv), [rp688-figures.tsv](rp688-figures.tsv) and [rp764-sample.tsv](rp764-sample.tsv).

| Item | Rows | Result |
|---|---|---|
| RP-686 counts | 26 | 23 equal, 3 different, 0 unverifiable |
| RP-688 figures | 7 | 6 equal, 1 different |
| RP-764 links | 152 | 147 support as cited, 5 support a narrower claim, 0 do not support, 0 source missing |

**No mismatch is printed in `manuscript.md` or `technical-report.md`.** They are in the ledger findings, the split log,
the assertion outline and the evidence register.

## RP-686: how it was checked

Each count was recomputed from the committed file version its log names. The moved-line counts were rebuilt by looking up every
non-blank, non-heading source line in the report. 1,408 lines were checked and 166 were not verbatim, as logged.

| Count | Printed | Recomputed | Suggested wording |
|---|---|---|---|
| Split cross-references | 55 on 53 lines | 55 rows on 54 lines | "55, on 54 pre-split lines" (`rev16-split-log.md`, section 5 heading) |
| Lines naming a run, manuscript | 204 | 205 | None. The search pattern was not recorded; no verdict uses it. |
| Assembly inputs not placed | 12 | 6 named, plus "others" | In the RP-686 ledger finding: "item 12 lists inputs not placed (six named)". 12 is the list number. |

Two limits apply:

- The RP-188 result (32 of 32 places supported) was counted from its log. 18 of the 32 were also re-read against their
  source here, and all 18 hold.
- "0 outcome sentences" was rechecked with a word screen and a reading of 12 candidate lines, not a full re-read.

## RP-688: the one mismatch

The ledger finding says Pinckard's whole-file check "refused 30 of 144 disjoint edits". Table 3 (PDF p.8) gives 108
refusals of 144 for whole-file observation and 78 of 144 for byte observation. The 144 are all interval pairs, not
disjoint edits. Suggested wording for the finding and for `assertionoutline.md:391`:

> whole-file checking refused 108 of 144 schedules, 30 more than byte-level checking

Optional precision in the manuscript, not an error. Text2Score measured valid files, not ABC text alone.
`manuscript.md:1161` could read "but gave a valid score file for only half of the prompts" in place of "but wrote valid
ABC for only half the prompts".

Two figures need their basis stated wherever they are used:

- Temperley's 41% is our subtraction from his 59% (118 of 200 songs, one analyst).
- SeraEdit's 34 of 110 comes from the author's R1 manuscript. The published version is not in the archive.

## RP-764: how it was checked

**Sample.** Python `random.Random(20261212)` drew 2 links for each of the 76 claim reasons of C02-C20, from the 373
links the register counts as support. The links were sorted by work key within each reason. The register blob is
1df6229a0. The list was committed before any passage was read (3c73aa7f8, completed in the next commit). The first
write stopped at C07-R3 because of a key spelling. The second run used the same seed and gave the same rows up to there.

**Reading.** For each link the cited passage was read in the archived file and compared with the register's finding and
entailment. All 152 archive files match the register's sha256. A script picked the two or three best matching passages on
the cited pages. Where the locator gives only a section, it searched the whole file. Every number in the
findings was also searched for in the source. A statement outside the passages shown could be missed.

Links the register does not count (partial verdicts) were outside the sample.

| Link | What the source supports | Suggested register wording |
|---|---|---|
| C10-R1, popets-2026-0015 | 35% of API parameters, not of GPTs (Sec 4.1: 15,392 of 44,102) | "about 35% of the API parameters that third-party GPTs declare enable sharing sensitive or identifying data" |
| C04-R4, Brun et al. 2013 | A third of all conflicts, not a third of clean merges. The source contradicts itself on this (Sec 4.2, p.1362). | "in three projects, a third of all conflicts were build or test conflicts that a textual merge does not show" |
| C14-R4, Sterne et al. 2009 | Bias in estimates from complete cases | Add: "by analogy; the source does not study ranking or selection" |
| C15-R3, Dai et al. 2020 | Repetition coverage in one pop corpus, not variation | "in one mostly Chinese pop corpus, repeated phrases cover much of most songs; variation is not measured" |
| C07-R3, Greenberg and Marwood 1994 | Lock unit size matters in groupware | Add: "by analogy; track against note locks are not in the source" |

The first two change what the sentence says. The C04-R4 wording is also in `assertionoutline.md:218`. The other three
only need their limit stated.

**Side finding.** 17 link work keys differ from the works list only in upper or lower case, so an exact join drops them.
All resolve when case is ignored.
