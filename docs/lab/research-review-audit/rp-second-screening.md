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

2026-12-24 (EST), RP-648 rest (R214). **Three includes without a finding.** Written from the archived copies with pages (hashes match the records): Understanding Agent Scaling (C04-R1, mixed; Fig. 4 p. 7: with 16 agents and voting 71.2 without personas, 72.7 with personas only, 73.7 with mixed models, 78.3 with both; personas alone did not help debate, but on mixed models they added about 5 points in debate too, which corrects the 12-22 note "nothing with debate"); Should we be going MAD? (C04-R3, opposes as recorded; Table 2 p. 5, agreement tuning p. 6, no transfer to Mixtral); From Words to Music (C13-R2, supports; Tables 2-4 p. 5: SI-long 0.4543, 0.2343, 0.4972 and SI-short 0.4637, 0.3228, 0.5069 by corpus; C13.json quotes the SI-short values, which are right). They belong as new evidence entries in `redteam-C04.json` (C04-R1, C04-R3) and `redteam-C13.json` (C13-R2), table lines C04 161 and 412 and C13 470; they are proposed, not counted, and no file was changed. None bears against a claim. **C08-009** (MIDI to RDF and back) was read again in full, same file hash as on 12-22: the authors state a lossless round trip but report no test or file count, so the exclusion stands; only the recorded reason ("does not bear on MIDI timing") is wrong, and the dispute is closed. **The 45 dismissed rows.** 26 are now read: 14 in C04-C10 and 4 in C11-C20 on 12-23 (`dismissed-works-read-1223.md`), 8 more in C11-C20 by R211. 19 are not: 5 in C04-C10 retried today (C04-026 now has an identity, an IEEE 2026 paper, but no open copy; C09-028 refused again by IDEALS; C09-059 closed with only slides open; C10-003 abstract only; C10-163 closed) and 14 in C11-C20 as R211 left them. The R211 paragraph above counts C14-119, C18-119, C19-061 and C20-009 as without a copy; they were read on 12-23, so its rows read are 14, not 10. Of the 26 read, four spoke against a wording and were applied on 12-23 (C04-022, C04-067, C06-101, C20-053); none of the rest does. The 19 unread rows stay a stated limit; a person with library access could open C09-028, C11-032, C11-084 and C12-004. Work table: C:/GIT/MidiGenesis-tmp/research-r/R214/ (findings.md, rows.tsv). No downloads went into the repository and the worktree was not edited.

**Correction to the R211 paragraph above (2026-12-24, R214).** C14-119, C18-119, C19-061 and C20-009 were read from authors' copies on 12-23 (dismissed-works-read-1223.md, R121/R122). Of R211's 29 rows, 14 are read and 15 have no lawful copy, not 10 and 19.

**R214 findings for the three includes without one (proposed, not counted; recorded here for the record files named in each):**

### 1. Understanding Agent Scaling in LLM-Based Multi-Agent Systems via Diversity (Yang et al. 2026, arXiv 2602.03794v1)

- Belongs to: `docs/lab/paper/evidence/literature/redteam-C04.json`, `reasons[C04-R1].evidence` (new entry);
  table row `screening-redteam-C04.csv` line 161 (W7127609277, C04-R1, mixed, include).
- Copy: `docs/lab/pdf/arxiv-2602.03794.pdf`, sha256 2a222cfca30d406f37dc8d287089a747a69717a9d900bd41ce7865f1995a5351 (matches).
- Read: pp. 5-9 (theory summary, setup, findings 1-3), p. 21 (Tables 7-8).
- Method (p. 7): Qwen-2.5-7B, Llama-3.1-8B, Mistral-7B; seven question sets; Vote (one round) and Debate (four rounds); N = 2 to 16;
  "compute budgets are matched by fixing the total number of agent calls". L1 one model, no persona; L2 one model, a different persona
  prompt per agent; L3 mixed models, no persona; L4 both. L1 and L2 are averages of three single-model runs.
- Finding (Fig. 4, p. 7, average panel, N = 16): Vote L1 71.2, L2 72.7, L3 73.7, L4 78.3; Debate L1 66.3, L2 65.9, L3 70.8, L4 76.2.
  Persona prompts alone helped voting a little at every N (64.4 to 67.5 at N = 2, 71.2 to 72.7 at N = 16) and did not help debate
  (below L1 at N = 2, 4, 8 and 16). On a mixed-model pool, personas added about 5 points (L3 to L4: +4.6 Vote, +5.4 Debate at N = 16;
  Table 1, p. 6, gives the per-set values). The authors call both persona and model diversity "non-trivial gains" (p. 8).
  Table 2 (p. 7): L4 with 2 agents matched L1 with 16.
- Bearing: mixed, indirect. It does not oppose C04-R1, which claims no accuracy benefit. It weakens the red-team negation
  "Persona/role prompts alone do not improve objective accuracy" for voting, and shows that role prompts can matter when the models differ.
- Correction to the 12-22 entry: "nothing with debate" holds for personas on one model only; on a mixed pool personas added about 5 points in debate too.
- Limits: preprint; 7-8B open models; matched by agent calls, not tokens; question answering, no task split, no music; no spread or test reported.

### 2. Should we be going MAD? A Look at Multi-Agent Debate Strategies for LLMs (Smit et al., ICML 2024, arXiv 2311.17371v3)

- Belongs to: `redteam-C04.json`, `reasons[C04-R3].evidence` (new entry); table row `screening-redteam-C04.csv` line 412
  (W4389217455, C04-R3, opposes, include). C04.json already names it as contrary to C04-R3; counterarguments.md:145 has a summary.
- Copy: `docs/lab/pdf/arxiv-2311.17371.pdf`, sha256 cf31ec80f408df56d7e6010fb28fc04094638830d6d94ed9dd8f0965577c57f2 (matches).
- Read: pp. 3-9 (setup, results, agreement study, other models, conclusions, limitations).
- Method (pp. 3-4): GPT-3.5-turbo; seven sets (MedQA, PubMedQA, MMLU, CosmosQA, CIAR, GPQA, chess); many configurations per system.
- Finding: in Table 2 (p. 5, best configuration per system) no system leads on every set; on MedQA Medprompt 0.65, Society of Mind 0.64,
  self-consistency and a single agent 0.60, Multi-Persona 0.58. Debate systems did not beat the others on the reasoning sets (p. 4).
  Prompting for more or less agreement raised Multi-Persona by about 15% and Society of Mind by about 5% on a 376-question USMLE subset
  (p. 6), making Multi-Persona the best system there (conclusions). The setting carried over to GPT-4 but not to Mixtral 8x7B (Fig. 9 text).
- Bearing: opposes C04-R3 as recorded (debate and critique gains are fragile and depend on tuning), indirect. No wording change.
- Limits: question answering, not composition; best-of-many configurations; tuning on a 376-question subset; one main model.

### 3. From Words to Music: A Study of Subword Tokenization Techniques in Symbolic Music Generation (Kumar and Sarmento 2023, arXiv 2304.08953v2)

- Belongs to: `docs/lab/paper/evidence/literature/redteam-C13.json`, `reasons[C13-R2].evidence` (new entry);
  table row `screening-redteam-C13.csv` line 470 (doi:10.48550/arxiv.2304.08953, R2, supports, include). C13.json already counts it.
- Copy: `docs/lab/pdf/arxiv-2304.08953.pdf` (same bytes as `2304.08953.pdf`), sha256 7ed46d941ac0a58d7a7cde597f92404a0fdaee9fd55d70006fd16662da0ebd31 (matches).
- Read: pp. 4-6 (metrics, setup, Tables 2-4, discussion).
- Finding: the real-music values of the same metrics differ by corpus (Tables 2-4, p. 5): SI-short 0.4637 folk, 0.3228 MAESTRO,
  0.5069 DadaGP; SI-long 0.4543, 0.2343, 0.4972; pitch-class entropy 2.6011, 3.0555, 2.5842. The authors score a model by how close it
  comes to the real value of its own corpus, not by a high value (Section 4.1, p. 4).
- Bearing: supports C13-R2, direct for "values need a matched corpus reference". The corpora differ in texture and format as well as genre
  (monophonic folk MIDI, solo piano, multi-instrument GuitarPro; p. 4), so this is not a pure genre effect, as the C13 note already says.
- Check of the record: C13.json's note gives "0.46 folk, 0.32 MAESTRO, 0.51 DadaGP"; these are the SI-short values and are right.
  The 12-22 entry used SI-long. Both are in the paper; a finding should name which SI it uses.
- Limits: 20 generated songs per setting (Section 5.1, p. 5); no spread or test; no listening.

### C08-009, the dispute left open on the page (read again)

- Work: Meroño-Peñuela and Hoekstra 2016, *The Song Remains the Same: Lossless Conversion and Streaming of MIDI to RDF and Back*,
  ESWC 2016 demo (doi:10.1007/978-3-319-47602-5_38). Open copy from the ESWC 2016 site, fetched 2026-12-24 20:15 EST into `dl/c08-009.pdf`,
  sha256 3b98e01300d73bbe88c97a030ca8544ab7a33e26a5385964282a256c1c7be6f3, the same file the 12-22 reader recorded. Read whole, 5 pages.
- Belongs to: `screening-redteam-C08.csv` line 1297 (C08-R2, irrelevant, exclude, "RDF linked-data conversion; does not bear on MIDI timing").
- Finding: the authors state that midi2rdf/rdf2midi rebuild "a MIDI file identical to the original" (abstract, p. 1; p. 3) and that each
  event carries a tick offset (p. 3). No test, file count or comparison method is reported: the round trip is left for demo visitors to
  check "in a variety of MIDI files" (p. 5). They call keeping the order of MIDI events "challenging" (p. 5) and leave less common
  event types for later (p. 5). The paper also calls velocity the note's "duration" (p. 3), which is wrong.
- Verdict: the exclusion stands; the recorded reason does not. It is on topic for C08-R2 (event order and a lossless round trip) but is a
  tool statement without a measurement, so it adds no evidence and opposes nothing. Proposed reason for line 1297: "on topic (MIDI
  round trip); authors' statement, no test reported; exclude". Agrees with rp-missed-works.md (12-22). The dispute is closed.

### The other three "read it" disputes (not re-read)

C05-002, C06-008 and C06-079 were read in full on 12-22 (rp-missed-works.md); C05-002 and C06-008 led to narrower wording of C05-R4,
C06-R1 and C06-R2, already in C05.json and C06.json. C18-115 was read and is already counted. Nothing is left open there.

### A disagreement between two earlier records (not settled here)

R211 (rp-second-screening.md, 2026-12-24) lists C14-119, C18-119, C19-061 and C20-009 among the rows with no copy. R121/R122
(dismissed-works-read-1223.md) read all four from authors' copies on 12-23 and give pages and findings. rows.tsv takes the 12-23 reading.
The R211 paragraph on the page should be corrected: 14 of its 29 rows have been read (10 by R211, 4 more on 12-23), and 15 have no copy, not 19.
