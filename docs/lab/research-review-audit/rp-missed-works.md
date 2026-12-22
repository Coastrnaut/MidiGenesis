# Works the first screening missed

Follow-up to `rp-second-screening.md` (2026-12-22). The records, with source addresses and file hashes, are in
`../paper/evidence/literature/review-round21-missed.json`. They are **proposed and not counted**. No claim file, ledger,
manuscript or old table was changed. The reader is the same kind of model as the first screener, not a human expert.

## Result

Two of the six works that could bear on a claim ask for narrower wording. None overturns a claim.

| Row | Work | Read | Effect |
|---|---|---|---|
| C05-002 | Failure is a Process, 2026 preprint, 1,184 failed terminal-agent runs | full text except the end of an appendix | **Mixed, narrows C05-R4.** People can find the decisive step after the run (kappa 0.73, 60 runs). They agree less on the type of cause (0.44), and 28% of failed runs showed no failure signal |
| C06-008 | Intrinsic Self-Correction, 2024 preprint, four main models, six question and maths sets | full text except the last prompt examples | **Narrows C06-R1 and C06-R2.** A neutral prompt raised average accuracy by 0.6 to 1.1 points. A prompt to find problems lowered it for three of four models |
| C06-079 | Test-in-the-loop repair, 2024, 40 small programs | full text to the conclusion | **None on C06-R4.** No language model was run, and the regression check never had a regression to catch |
| C08-009 | MIDI to RDF and back, 2016 demo paper | full text | **None on C08-R2.** The authors state an identical rebuild but report no test and no number of files |
| C15-039 | Masking in orchestration, 1941 | **abstract only** | No conclusion drawn |
| C18-115 | Song sequencing in albums | main text | **None.** Already counted under C18-R3; the second-screening page is wrong to call it missing |

The other six change nothing. C05-051 and C05-064 (main text read) support a clause that C05-R4 already has. C08-096,
C13-078, C13-122 and C18-114 are already in the evidence under another reason (C08-R4, C13-R3, C13-R2 and C18-R2).

## Proposed wording

- **C05-R4**, add: "in one preprint on terminal coding agents, two authors agreed on the decisive step (kappa 0.73, 60 failed
  runs) but only moderately on the type of cause (0.44), and 28% of 1,184 failed runs showed no visible failure signal".
  In the C05 claim: "let people classify **many** failures coarsely".
- **C06-R1**, for "self-generated feedback is unreliable": "self-generated feedback is unreliable and depends on the prompt (in one
  preprint a neutral prompt raised average accuracy by about 1 point for four models, and a prompt to find problems
  lowered it for three of them)".
- **C06-R2**, for "often changes content that was already correct": "can change content that was already correct; how often
  depends on the prompt (149 against 11 correct answers lost by one model on one benchmark)".

Two manuscript passages follow from this:

- `technical-report.md:1450`, "let failures like these be classified coarsely by inspection", is too strong. Replace by: "let people
  sort many failures like these coarsely by inspection, but not all: in one preprint on terminal coding agents, 28% of 1,184
  failed runs showed no visible failure signal, and two authors agreed only moderately on the type of cause (kappa 0.44, 60
  runs; Zhao et al. 2026)."
- `manuscript.md:1775`, "six of which could bear on a claim", is out of date. After "a claim" add: "(read later: two ask for narrower
  wording in C05 and C06, two have no effect, one was already counted, and one was available only as an abstract)".

## C16 lookup misses

- **Lines 980-982, solved.** The work is Dannenberg, The Interpretation of MIDI Velocity (ICMC 2006); the author's copy is open. Across
  seven synthesizers the level range from velocity 1 to 127 was 11 to 89 dB. It supports the C16-R3 clause that velocity has no
  standard mapping. It measured peak level, not perceived loudness.
- **Lines 988-989, solved.** The work is Pachet and Cazaly, A Taxonomy of Musical Genres (RIAO 2000); the author's copy is open. Only 70
  genre names were common to three lists of 430 to 719. It supports the C16-R4 clause that labels can be noisy, without an error rate.
- **Line 986, open.** arXiv confirms that 1803.06253 is the land-cover paper. Nothing records which work was meant. A search of
  the sound-computing papers of March 2018 gave no clear candidate.

## Three includes without a finding

- **Understanding Agent Scaling** (C04-R1, mixed). At 16 agents with voting, role prompts alone gave 72.7 against 71.2, mixed models 73.7 and
  both 78.3. With debate, role prompts alone gave no gain. Agrees with C04-R1, which claims no accuracy benefit.
- **Should we be going MAD?** (C04-R3, opposes). Debate did not reliably beat self-consistency; after tuning, one method did on one set.
- **From Words to Music** (C13-R2, supports). Real-music values of the same metric differ between corpora (structure 0.45, 0.23, 0.50).

The last two already have a finding in `C04.json` and `C13.json`; only the red-team files lack one.

## Table corrections

The old tables are dated records and stay as they are. Line numbers count the header as line 1.

| Table | Line | Work | Recorded | Should read |
|---|---|---|---|---|
| C18 | 952 | Consensus among pattern discovery algorithms | irrelevant, R2 | evidence, C18-R2 (contrary) |
| C18 | 998 | Symbolic similarity measures | irrelevant, R2 | evidence, C18-R2 (second row at 1344, R4) |
| C18 | 1002 | Inter-rater agreement in music similarity | irrelevant, R2 | no error under R2; evidence for C18-R4, which has no row |
| C18 | 1111 | RecSys Challenge 2018 approaches | irrelevant, R3 | evidence, C18-R3 (contrary) |
| C18 | 1251 | Copies Too Much (Originality Report) | irrelevant, R4 | evidence, C18-R4 |
| C18 | 790, 810 | Artist classification (2019); song-level features (2005) | irrelevant, R1 | evidence, C18-R1 |
| C18 | 1115, 1117, 1124 | An album is a story; song sequencing; playlist sequencing | irrelevant, R3 | evidence, C18-R3 |
| C18 | 1235, 1244 | SSIMuse; data replication on raw audio | irrelevant, R4 | evidence, C18-R4 |
| C18 | 569, 570 | Playlist coherence (data copies of line 468) | irrelevant, R3 | duplicates; line 468 has the right stance |
| C19 | 639 | Construct validity of creativity | irrelevant, R4 | duplicate of the include at line 636 |

Lines 790, 810, 1115, 1117, 1124, 1235 and 1244 were not in the second-screening page. Those works sit in `C18.json`, not in the red-team
file. The C18 tables searched for the opposing case, so "exclude" can be right there, but "irrelevant" is not.

Eleven C18 red-team evidence works have no include row. Five are in the table as irrelevant (952, 998, 1002, 1111, 1251). Six have no
row at all: Album Effect in Artist Identification; Album and Artist Effects at the Scale of the Web; Perception of Leitmotives in Wagner;
Order, Context and Popularity Bias; Inter- and Intra-Rater Agreement; Evaluating the Evaluation of Diversity. Every C19 red-team work has
an include row.

## Targeted title search

**Targeted, not a sample: it gives no rate of missed works.** Title patterns on the six subjects were run over the rows outside the 10%
sample (4,975 rows). They matched 291 titles, 25 of them already included or in the evidence. From the other 266, 33 look worth
reading. They were picked by title and none was read. Numbers are table lines.

- **C05, 15.** Agent failures: 192, 422, 480, 482, 496, 522, 527, 530, 536, 538. Reasoning text: 510, 518, 595, 598, 600. First: 482 (audit of
  attribution on natural failures), 536 (error location in research agents), 527 (failure types).
- **C06, 10.** Self-correction: 97, 137, 141, 177, 385, 386. Repair and regression: 263, 270, 725, 812. First: 141 (intrinsic
  self-correction), 385 (confidence against critique), 725 (risks of model-written regression tests).
- **C08, 3.** 597 (MusicXML to Braille), 675 (CMME to MEI), 1378 (score comparison). No measured MIDI roundtrip was seen.
- **C15, 0.** Only the 1941 paper itself is on masking in orchestration.
- **C18, 5.** 467, 476 (no open copy recorded), 853 (thesis; the recorded download was empty), 1116, 1136.

## Not checked

- The 33 titles above, the full text of the 1941 paper, and the appendices of C05-051 and C05-064.
- Titles that use other words for the six subjects, and the tables of the other claims.
- Whether counting the new works changes any total.
