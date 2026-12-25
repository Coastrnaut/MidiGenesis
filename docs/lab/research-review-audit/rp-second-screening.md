# Second screening of the red-team tables, claims C04 to C20 (RP-648, RP-649)

A blind second look at a seeded sample of the red-team screening tables: 10% of the rows per table, 1,815 rows in all.
**The second screener is the same kind of model as the first. This is a consistency check, not independent human screening.**

## Method

1. `rp-second-screening-sample.py` drew the rows (seed 648649) and wrote the sheet and a separate key.
2. Every decision and its reason was committed before the key was opened (sample ea9ac32542, last decisions 069d830380).
3. `rp-second-screening-agree.py` compares the two. `rp-second-screening-disagreements.tsv` lists all 489 differing rows with a
   view on each. That list was made after the key was opened.

Codes: I include, R on topic but exclude, X off topic, C cannot decide.

## Limits of the blinding and the judging

- Decisions were made from titles and general knowledge. The sheet has no abstracts and none were fetched.
- Many off-topic rows share one default reason.
- The ledger findings showed where some includes sit in the tables (C09, C10, C16 to C20) and that almost all rows are
  excluded. The red team's own statements, which name some included works, were also seen before judging.
- One title gave its decision away (C15-054). It is left out of the figures.
- Only about 2% of rows are includes, so percent agreement looks high whatever happens and kappa is unstable per claim.

## Agreement

Counts are: both yes / first only / second only / both no. Undecided rows are left out. C16 joins its two tables.

| Claim | Sample | Undecided | Include | Agree | Kappa | On topic | Agree | Kappa |
|---|---|---|---|---|---|---|---|---|
| C04 | 68 | 1 | 4/0/4/59 | 94.0% | 0.64 | 21/1/13/32 | 79.1% | 0.58 |
| C05 | 64 | 1 | 4/0/10/49 | 84.1% | 0.38 | 21/0/25/17 | 60.3% | 0.31 |
| C06 | 102 | 0 | 1/0/9/92 | 91.2% | 0.17 | 13/2/31/56 | 67.6% | 0.28 |
| C07 | 78 | 2 | 1/0/10/65 | 86.8% | 0.15 | 21/7/17/31 | 68.4% | 0.37 |
| C08 | 162 | 1 | 1/0/2/158 | 98.8% | 0.50 | 10/0/27/124 | 83.2% | 0.36 |
| C09 | 85 | 4 | 0/0/9/72 | 88.9% | 0.00 | 34/2/7/38 | 88.9% | 0.78 |
| C10 | 174 | 0 | 2/0/5/167 | 97.1% | 0.43 | 51/16/28/79 | 74.7% | 0.48 |
| C11 | 92 | 1 | 2/0/6/83 | 93.4% | 0.38 | 17/0/23/51 | 74.7% | 0.45 |
| C12 | 69 | 0 | 3/1/4/61 | 92.8% | 0.51 | 20/4/17/28 | 69.6% | 0.40 |
| C13 | 170 | 0 | 0/0/8/162 | 95.3% | 0.00 | 15/0/34/121 | 80.0% | 0.39 |
| C14 | 137 | 0 | 2/0/3/132 | 97.8% | 0.56 | 28/3/33/73 | 73.7% | 0.44 |
| C15 | 96 | 2 | 0/0/3/90 | 96.8% | 0.00 | 10/0/9/74 | 90.3% | 0.64 |
| C16 | 138 | 4 | 3/0/2/129 | 98.5% | 0.74 | 14/1/18/101 | 85.8% | 0.52 |
| C17 | 72 | 1 | 1/2/2/66 | 94.4% | 0.30 | 13/0/7/51 | 90.1% | 0.73 |
| C18 | 140 | 4 | 0/1/8/127 | 93.4% | -0.01 | 13/1/43/79 | 67.6% | 0.25 |
| C19 | 73 | 0 | 2/0/5/66 | 93.2% | 0.42 | 23/0/13/37 | 82.2% | 0.64 |
| C20 | 95 | 2 | 3/0/10/80 | 89.2% | 0.34 | 24/0/15/54 | 83.9% | 0.65 |
| all | 1815 | 23 | 29/4/100/1658 | 94.2% | 0.34 | 348/37/360/1046 | 77.8% | 0.50 |

Include decisions agree on 94.2% of rows, but kappa is only 0.34. The gap is almost all in one direction: the second
screener marked 100 works for inclusion that the first left out.

## Disagreements on inclusion (104)

- **4 included by the first only** (C12-045, C17-016, C17-072, C18-127). The first is right on all four: the full text bears on
  the reason and the title does not show it.
- **88 where both say on topic.** In 39 the recorded reason (duplicate, indirect or weaker) is enough and the first is right.
  In 49 it stays open: the work was not read in full, or the recorded reason lists several alternatives without saying which
  applies.
- **12 that the first called irrelevant.** These are the real disputes:

| Row | Work | View |
|---|---|---|
| C05-002 | Failure as a Process (CLI agent trajectories) | second right on relevance to R4; not in the evidence |
| C06-008 | LLMs have Intrinsic Self-Correction Ability | recorded reason is wrong; bears on the claim, not on R2; not in the evidence |
| C06-079 | Test-in-the-loop repair with a regression test | second right on relevance to R4; not in the evidence |
| C08-009 | Lossless conversion of MIDI to RDF and back | open; needs the full text |
| C15-039 | Masking effects in instrumentation (1941) | second right on relevance to R4; not in the evidence |
| C18-115 | Song sequencing: regularities in albums | second right on relevance to R3; not in the evidence |
| C05-051, C05-064 | Reasoning-trace faithfulness (two works) | second right on relevance; same point as Turpin, already included |
| C08-096, C13-078, C13-122, C18-114 | already counted under another reason of the same claim | no change to the evidence |

The first six could change a claim's evidence. None was read here, so no verdict changes until they are.

## Disagreements on topic only (385)

In 37 rows the second screener missed a link that the first saw; the first is right. In 348 the second said "same subject" and
the first "irrelevant". These follow from a looser meaning of "on topic" and were not judged one by one.

## Re-reading the recorded includes

- All 292 evidence links (243 files) in the red-team files of these claims have a local copy, and every file hash matches.
- Every finding was compared with its quote and the text around it, not with the whole paper. No finding contradicts its source.
- All quotes were found; seven needed a hand check (text split by columns, lost letters, or a Word file).
- 23 findings had a number that a text search missed. Reading the text or tables explains them (rounding, sums, table layout)
  except one. **Open:** C19-R2, Barron-Cedeno et al. 2013, recall "0.66 on artificial cases"; 0.48 is in the text. Closed 2026-12-22: 0.66 is in footnote 25, p. 939.
- 18 works counted or noted outside those links were checked too (C06 one, C10 six, C12 eight, C20 three): all quotes are in the copies.
  Their other numbers were not all checked.
- Three includes have a copy but no finding in the red-team file: Understanding Agent Scaling and Should we be going MAD (C04) and
  From Words to Music (C13). Their abstracts fit the recorded stance or topic; a finding should be written or the row changed.

## Lookup misses and table errors

- C16 lines 980 to 982: the search was for Dannenberg's paper on interpreting MIDI velocity and returned three unrelated works.
  There is no local copy. **Open**, and it bears on C16-R3.
- C16 line 986: arXiv 1803.06253 is a land-cover paper. The log holds only the number, so the intended work is unknown. **Open.**
- C16 lines 988 and 989: the search was for Pachet and Cazaly's taxonomy of musical genres and returned another Pachet paper.
  **Open**, and it bears on C16-R4.
- 83 rows across the tables have no title and are all marked irrelevant. They were not really screened. Most are supplements,
  grant records or videos by their identifiers.
- C18: five evidence links are marked irrelevant and excluded in the table for the same reason they are counted under
  (consensus of pattern discovery algorithms, symbolic similarity measures, RecSys approaches, inter-rater agreement,
  copies too much). The evidence holds; the table is wrong.
  The table shows 8 includes, and 11 evidence works have no include row.
- C19: the construct validity of creativity paper has the same contradiction under R4.

## Not checked

The other 90% of the tables, the abstracts of the sampled rows, the six works above in full text, and whether any
manuscript sentence depends on them. The review files, ledger and manuscripts were not changed.

## Screening tables corrected, 2026-12-24 (EST)

A wider form of the irrelevant-evidence check (it also reads the -R2, -R3 and -R3R4 tables, matches keys with or without "doi:", and matches by title) found 7 rows that the committed check misses because the key differs: C03 row 710 (FMD, C03-R4); C18 rows 569 and 570 (a figshare record carrying the playlist-coherence article title, C18-R3), 810 (Mandel 2005, R1), 998 (Janssen 2015, R2) and 1124 (Bittner 2017, R3); C19 row 639 (the published twin of the construct-validity paper, R4, the contradiction listed above). Each now reads "supports" with the decision kept as exclude and a dated note; every linked register entry has the verdict "supports". The figshare pair matches only by title and may be the data record rather than the article, so it stays open. check_tables.py also found C18 row 618 with an unquoted comma (8 cells); the field is now quoted. After the fixes: the wider check 0, check_tables.py 0, integrate.py 0 and 0. Not done: integrate.py itself still misses key variants and the suffixed tables; the C16 lookup misses and the dismissed works to read in full stay open.

2026-12-24 (EST), RP-649 leftovers (R194). The C18 figshare pair (rows 569 and 570) is neither the article nor a dataset: DataCite lists doi:10.6084/m9.figshare.c.7728373 as a figshare Collection (version 1 is identical to it), and the figshare record names doi:10.1140/epjds/s13688-025-00531-3 as its resource and holds one item, "Additional file 1" of that article. It is the publisher's supplementary-file collection, a duplicate of row 468, which carries the article; the evidence should stay on the article DOI and the two rows should read as duplicate records (exclude). Resolved. The C16 lookup misses were retried through Crossref, OpenAlex (no key) and the arXiv API with titles and identifiers only. Lines 980-982: Crossref still has no record; OpenAlex has Dannenberg, The Interpretation of MIDI Velocity, 2006 (W2395696594, no DOI); not on arXiv. Lines 988-989: Crossref has no record; OpenAlex has Pachet and Cazaly, A Taxonomy of Musical Genre(s), 2000 (W7235812467, HAL, no DOI); not on arXiv. Both identities are resolved and agree with rp-missed-works.md; whether to count them stays with the proposals in review-round21-missed.json. Line 986: arXiv and OpenAlex confirm 1803.06253 is the land-cover paper; none of the 39 existing one-digit or swapped-digit neighbours is music work, and the March 2018 sound listing gave no candidate, so the intended work stays open as not recoverable. Work table: C:/GIT/MidiGenesis-tmp/research-r/R194/resolved.tsv. No downloads were made and the worktree was not edited.

2026-12-24 (EST), RP-649 rest (R211). **Tool.** The wider check is already in `../paper/tools/integrate.py` (commits 0b58967e93 and 33eb494559): `irrelevant_evidence` reads every opposing-case table, -R2, -R3 and -R3R4 included, matches keys with or without "doi:" or a doi.org address, arXiv DOIs and versions, and titles, and both the validation report and `--check-papers` use it; `test_integrate_irrelevant.py` plants the variants. The sentence above that says integrate.py still misses them is out of date. A planted row (key without "doi:" in a -R3R4 table) is missed by the old `screening_contradictions` and its loader and found by the new check; `python -I tools/integrate.py --check-papers` and `python -I tools/check_tables.py` both end at 0 (0 rows found, 0 table problems in 59 files). **C16.** Proposal: do not count Dannenberg 2006 (C16-R3) or Pachet and Cazaly 2000 (C16-R4) yet. In `review-round21-missed.json` both are proposed links, not links in `C16.json`, and the same reader wrote and checked each finding, so the counting rule would refuse them; C16-R3 (4 counted) and C16-R4 (6 counted) pass the two-link gate without them, so counting changes no gate. Count them once they are entered in `C16.json` and confirmed by a separate reviewer, Dannenberg as direct and Pachet and Cazaly as indirect (it compares genre lists, not labels on songs). **Rows left open in C11-C20.** The second screening left 29 dismissed rows open there: 28 marked open in `rp-second-screening-disagreements.tsv` and C15-039, read only as an abstract. Three were read from local copies (C20-049, C20-053, C20-073). Seven had an open copy that was found and read: C12-036, C12-039, C16-022, C18-057, C18-136, C20-018 and C20-065. For C20-065 the open file is probably the authors' later full paper, not the 2020 two-page version. Of these ten, eight support their reason as it now reads, and two change nothing: C12-039 is an overview without data, and C18-136 is the journal version of a paper already cited. None asks for new wording. 19 have no copy. OpenAlex lists no open copy for 16 of them: C11-032, C12-023, C14-090, C14-119, C15-039, C15-082, C16-067, C17-003, C18-119, C19-043, C19-056, C19-061, C20-006, C20-012, C20-046 and C20-095. For C11-084 and C12-004 the only copy is on SSRN, which refused the request. For C20-009 the repository copy needs a login. These 19 stay open. Reading depth, copy hashes and findings per row: C:/GIT/MidiGenesis-tmp/research-r/R211/R211-result.tsv. No claim file, register, count or manuscript was changed.
