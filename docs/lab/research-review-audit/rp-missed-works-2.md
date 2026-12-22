# The 33 works from the targeted title search

Follow-up to `rp-missed-works.md` (2026-12-22). The records, with source addresses and file hashes, are in
`../paper/evidence/literature/review-round22-missed.json`. They are **proposed and not counted**. No claim file, ledger,
manuscript or old table was changed. The reader is the same kind of model as the first screener, not a human expert.

## Result

Ten of the 33 could change a reason. Eight of them were read in the main text, and seven of these ask for or back narrower
wording in C05-R4, C06-R1, C06-R2 or C06-R4. None overturns a claim. Nothing changes in C08 or C18, but two C18 works could be
seen only as abstracts.

| Group | Works | Could change a reason | Supports as it stands | Irrelevant |
|---|---|---|---|---|
| C05 | 15 | 4 | 7 | 4 |
| C06 | 10 | 4 | 5 | 1 |
| C08 | 3 | 0 | 2 | 1 |
| C18 | 5 | 2 (abstract only) | 2 | 1 |

## Works read

| Row | Work | Main result | Effect |
|---|---|---|---|
| C05-530 | TRAJDEBUG, 2026 | Kappa between people for the decisive step 0.91 on customer-service runs, 0.67 on long coding runs; for the category of error 0.38 to 0.41. Best general model: 52.5% and 17.4% of steps right | **Changes C05-R4 and the C05 claim** |
| C05-522 | AgentRx, 2026 | A plain model judge found the step in 30% to 52% of runs, and in 80% where runs have a median of 3 steps | **Changes C05-R4** (the range) |
| C05-422 | Where LLM Agents Fail, 2025 preprint | Kappa 0.55 for a five-module error scheme | Backs the category clause; no edit of its own |
| C05-536 | Deep-research error location, 2026 preprint | Four models found the first error in 10% to 16% of runs | None; supports C05-R4 |
| C06-141 | Confidence Matters, 2024 preprint | A confidence-based prompt raised the average of four models by 0.2 to 2.7 points; a prompt to find problems lowered all four | **Changes C06-R1** |
| C06-385 | Confidence v.s. Critique, 2025 | Asked again, 11 models lost 0.1% to 24.3% of their correct answers | **Changes C06-R1 and C06-R2** |
| C06-137 | Self-Correction Bench, 2026 | 14 non-reasoning models fixed the same planted error less often in their own answer; reasoning models hardly differed | **Changes C06-R1** (scope) |
| C06-725 | Risks of model-written tests, 2026 preprint | 8% to 17% of tests written from faulty code asserted the fault, 2% to 5% revealed it | **Changes C06-R4** |

## Proposed wording

- **C05-R4**, after "(Fleiss kappa 0.62 for the category, as low as 0.374 for one category)", add: "; agreement varies with the kind of
  trace and label (in another study Fleiss kappa for the decisive step was 0.91 on customer-service runs and 0.67 on long
  coding runs, the latter after ambiguous runs were left out, and 0.38-0.41 for the category of error)".
- **C05-R4**, for "(best step accuracy of general models 14-41%;": "(best exact-step accuracy of general models 14-53% by data set, 17%
  on coding traces averaging 120 steps, and 80% only on one set whose traces have a median of three steps;".
- **C05 claim**, for "and only moderately consistent between people": "and its consistency between people varies with the kind of trace".
- **C06-R1**, for the bracket after "depends on the prompt": "and the model (in two preprints, neutral or confidence-based prompts raised
  average accuracy by 0.2 to 2.7 points in all eight model tests, and a prompt to find problems lowered it in seven; in a third
  study, asking again raised accuracy for some of 11 models and lowered it for others)". Then add: "; part of this is a failure to
  start correcting in models not trained on error-correcting text (14 non-reasoning models fixed the same planted error much
  less often in their own answer than in a user message, mean relative gap 64.5%, while reasoning models showed little or no
  gap)".
- **C06-R2**, for the bracket "(how often depends on the prompt: ... on one benchmark)": "(how often depends on the model and the prompt: asked
  again, 11 models lost 0.1% to 24.3% of their correct answers on six benchmarks, and for one 8B model a prompt that voiced
  doubt raised the average loss from 9.1% to 32.2% but also repaired more wrong answers)".
- **C06-R4**, after "(an in-loop judge sharing the author's model was reward-hacked)", add: ", and tests that a model writes from the code
  under check are not independent of it (in one preprint with injected faults in three Python projects, 8-17% of such tests
  asserted the fault and 2-5% revealed it)".

The earlier proposal for the C05-R4 reason itself (kappa 0.73 and 0.44, 28% of failed runs without a signal) is still open: the
commit of today changed the C05 claim but not the text of C05-R4.

## All 33, by abstract

Rows are lines of the `screening-redteam-*.csv` tables.

| Row | Sorted as | Why |
|---|---|---|
| C05-192 | supports | 900 traces sorted by hand into four coarse kinds of failure; spot check found no agreement figure |
| C05-422, 522, 530, 536 | could change | measure agreement between people or step accuracy |
| C05-480 | supports | says step attribution by model judges is unreliable; its own method was tested on synthetic cases |
| C05-482 | irrelevant as it stands | archive notice for code and results; states no result, and the paper was not found |
| C05-496 | irrelevant | five failure classes from one team's own system |
| C05-510, 595, 598, 600 | supports | reasoning text need not show the cause; rates run from near zero to 13% in 598, and 595 finds it often does matter |
| C05-518 | supports | rewritten reasoning text misleads model judges |
| C05-527 | irrelevant | proposes a taxonomy method |
| C05-538 | irrelevant | predicts the output of a replay tool, not a label by people |
| C06-97 | supports | small models need a strong outside verifier |
| C06-137, 141, 385, 725 | could change | measure when self-correction or model-written tests fail |
| C06-177 | supports | models overrate their own revisions; accurate outside feedback reduces this |
| C06-263 | irrelevant | cost of running tests on patches |
| C06-270, 812 | supports | patches that pass weak tests can still be wrong |
| C06-386 | supports | small models gain from training to self-correct, as C06-R2 already allows |
| C08-597 | irrelevant | tool description, no measurement |
| C08-675 | supports | a converter that lists what it drops; no counts |
| C08-1378 | supports, already counted | poster of TSM Diff (arXiv 2610.38545), a contrary entry of C08-R4 |
| C18-467 | irrelevant | speech-to-music transitions in radio |
| C18-476 | could change, abstract only | says transition-based choice beat random choice; no open copy |
| C18-853 | could change, abstract only | thesis with a listener study on song order; the repository refused the file |
| C18-1116 | supports | a learned order beat random against real album orders; no listeners |
| C18-1136 | supports | order rules can be set and checked; no listeners |

## Not checked

- C18-853 and C18-476 in full, and the paper behind C05-482.
- Most appendices of the eight works read; each record says what was read.
- The works sorted as "supports" or "irrelevant" were judged on the abstract, a few with a spot check. C08-675, C08-1378 and C18-1116
  are short and were read in the main text.
- Whether counting these works changes any total, and whether manuscript passages would need the same edits.
