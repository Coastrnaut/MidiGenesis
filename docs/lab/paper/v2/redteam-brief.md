# Paper v2 blind red-team brief (RP-184; run after sections 5-7 are filled)

You are a blind red team reviewing the Round 6 results sections of the MidiGenesis paper (Paper v2). Find what a
demanding referee would object to in how the results are reported and what they are said to show. You are not the
authors' advocate. Record an objection the text already answers as answered. Launch one agent per lens; agents work
independently and do not see each other's output.

## Lenses (one agent each)

1. **stats**: multiplicity, Holm families, one-sided primaries, minimum detectable effects, clustering, intervals,
   specification-curve labels, nulls worded as absence.
2. **mir**: whether each metric measures the construct the text names; planted labels and trivial controls.
3. **systems**: evidence build, reuse key, reproduction, determinism, what "one machine" limits.
4. **agents**: recorded LLM data versus mechanism results; whether any sentence reads a model result into an offline
   engine result.

## Inputs (read only these)

- The filled `docs/lab/paper/v2/sections-5-7-draft.md` (one branch kept per entry), as handed to you by the lead with
  the bracketed branch labels and the "Grade: ..." rule references removed (`redteam/input.md`).
- The evidence pack: `docs/lab/engineering/rounds/round6/evidence-release/` (release-manifest.json, claim-table.md,
  family-table.json, tables/, README.md) and the result directories `docs/lab/engineering/rounds/round6/results/E-NN/`.
- The frozen entries `docs/lab/round6/experiments-r6.md` (design, units, predicates and back-to-the-paper texts).
- `docs/lab/paper/assertionoutline.md` for the claim and reason wording.

## Blinding (do not read)

- `docs/lab/paper/v2/decision-rules.md`, `regrade-worksheet.*`, `README.md` and `deviation-log.md` (they state the
  grading rationale and expected branches; you judge the text against the evidence, not against the rules).
- Earlier review answers (`archive/review-wave1/answers-*.md`, `archive/review-wave2/answers-*.md`) and claim-strength.md.
- Any other red-team agent's output.

## Method

1. For each entry reported in sections 5.1 and 5.2, compare the kept branch with the pack: outcome, adjusted p,
   predicate, interval, n, MDE, deviations.md and the E39 label. Note any sentence that says more than the outcome.
2. For each claim in section 6, ask whether the stated grade change follows from what section 5 reports and whether
   the narrowed wording drops something a referee would still expect stated.
3. Look for: nulls worded as "no effect"; supports worded as quality or listening claims; model claims from mock or
   offline arms; a not_run or not_estimable reported as null; a fragile primary cited without its label; a reused
   result whose reuse key does not match; silent omission of a registered entry.
4. Rate each objection major or minor. Major: if unanswered, a referee would reject the claim or the section.

## Output

One JSON object per objection, appended to `docs/lab/paper/v2/redteam/objections-<lens>.jsonl` (create the folder;
commit nothing, the lead commits): `{"id": "<lens>-NN", "lens": "...", "target": "<section, entry or Cnn-Rk>",
"severity": "major|minor", "objection": "...", "evidence": "<file:field or file:line>", "would_answer": "..."}`. Quote
at most 15 words of any source. Then a summary under 150 words: counts by severity and target.

## After the red team (lead)

Each objection receives an answer code as in RP-179/RP-180 (a: rebutted with verified evidence; b: narrowed; c:
conceded). A major objection left unanswered sets its reason to D (decision-rules.md C-4). Answers that change wording
beyond a kept branch are logged in `deviation-log.md`.

## Pass criterion

The red team is complete when all four lenses have reported. Paper v2 passes the red team when every objection has a
recorded answer code (a, b or c) and no major objection is left unanswered; otherwise the affected reasons are graded D
(C-4) until answered.

## Forbidden

No provider calls or paid searches; no edits to the manuscript, the pack, the frozen entries or the rules; no new
experiments; no invented numbers (cite only fields present in the pack).
