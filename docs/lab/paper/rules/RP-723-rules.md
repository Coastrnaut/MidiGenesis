# Research rules (merged)

<a id="preamble"></a>
## 0. Preamble

Owner: research. This file joins the eleven files that were in `docs/lab/paper/rules/` (read at `research/paper` 26c44cd20). Every line of those files is kept; their headings are one or two levels lower. A rule is cited by its origin file and number, for example `RP-241.19` (rule 19 of the RP-241 section), `RP-723.W1` or `RP-723.s10.6` (section 10, item 6), so existing cross-references stay readable.

Branch note, stated once: files named here that are missing from a branch (working notes, findings, finished specs) are on branch `research/paper`. Four of the source files repeat it; each copy is kept and marked.

Merge markers: a line `*[Merge marker Dn ...]*` sits before a rule that belongs to duplicate group Dn. The first rule of each group is the rule of record; the others are marked "same as" it and keep their own wording, Why and From. Merge notes K1 to K3 reconcile three conflicts between rules; the research lead ruled all three on 2026-12-16 (K3: owner decision 97 governs current work, the old text is kept and marked superseded). The index of checklists is section 5.

File name and old paths (2026-12-16): this file is `docs/lab/paper/rules/RP-723-rules.md`; the rules check needs a file named after a research item. The eleven old files were deleted when it was added. An old path `docs/lab/paper/rules/<name>` that a record still cites is found here: `RP-239-roles-vs-single-agent.md` is [#rp-239](#rp-239) (section 2.1), `RP-240-plan-vs-direct-notes.md` is [#rp-240](#rp-240) (section 2.2), `RP-241-constrained-decoding-repair.md` is [#rp-241](#rp-241) (section 2.3), `RP-242-tool-grounding.md` is [#rp-242](#rp-242) (section 2.4), `RP-245-memorisation-copy-licence.md` is [#rp-245](#rp-245) (section 2.5), `RP-251-info-paper-evidence.md` is [#rp-251](#rp-251) (section 3.1), `RP-388-register-conventions.md` is [#rp-388](#rp-388) (section 4.2), `RP-413-power-and-null-results.md` is [#rp-413](#rp-413) (section 1), `RP-485-record-correction.md` is [#rp-485](#rp-485) (section 4.1), `RP-492-claim-and-coverage-wording.md` is [#rp-492](#rp-492) (section 3.2), `RP-723-ledger-schema.md` is [#rp-723](#rp-723) (section 4.3).

## 1. Study design (general)

Rules for every comparison study. The topic sections in section 2 repeat some of these; see the merge markers.

<a id="rp-413"></a>

### Rules: study size, missing data, intervals and null results (RP-413; also RP-346, RP-369, RP-426)

Applies to every later study that compares two or more arms or tests a metric. Rules 1 to 7 are met before the study is
sealed, that is, before any result can be seen.

1. Name one main outcome, its unit and the smallest number of units the method supports. Check that the planned number
   reaches it.
   Why: one entry had too few clusters, and only the guard inside the run caught it. From: i42819, c477.
2. State the smallest effect the study can detect at the planned size, with the power and the error rate used.
   Why: without it, a reader cannot tell "no effect" from "too small to see". From: i41107.
3. Commit the script that computes the power and any planned interval width. Give its path, commit and sha256 beside the
   number. A number with no script is removed.
   Why: one set of projected widths had no calculation that could be found. From: i10848, i42413.

> Merge note K1 (research lead ruling 2026-12-16): RP-413.3 says "A number with no script is removed"; RP-485.1 says a registered, frozen or closed record is never edited. Ruling: in new or unregistered text a number with no script is removed; in a registered, frozen or closed record it is not removed and gets a dated correction instead (RP-485).

4. Fix how missing units count. Report the main result, then the two extremes: all missing units as failures, and all as
   successes. Keep observed, missing, refused and not-yet-run units apart.
   Why: the choice can change the result, so it may not be made after seeing it. From: i7235, CX016-0303.
5. If "no difference" may be claimed, fix the margin below which a difference does not matter, with its reason.
   From: i21529.
6. Run every arm once from start to end on practice inputs, and check that the arms really differ on the build used.
   Why: two arms of one registered study were the same by construction. From: i7347.
*[Merge marker D4: related to RP-239.12 (owner ruling and cap before a model arm); a separate rule, kept as written.]*
7. For a paid comparison, also:
   - run all arms of one brief close together, in mixed order, not one arm after another. Why: a change at the provider or
     an early stop would fall on one arm. From: RP-346, i43622.
   - use briefs that were not used to tune the prompts, and include the local model as its own group. From: i43623.
   - count a refusal only when the provider reports one; never tell the model how much time or money is left; a request
     still open at the deadline is a deadline stop. From: RP-426, i42611, i42612.
   - wait for the rate limit before sending; a rate-limit answer to a sent request stops that song, with no second send
     and no change of key. From: i42615.
   - check that no reference song is in the prompts or the starting state. From: i42705.
   - give each safeguard a planted bad case that it must catch before the first paid request. From: RP-426.
8. Give every comparison an interval. For a statement about new pieces, give a prediction interval as well.
   From: i21529.
9. Word the result by this table. From: c382, i21529.

   | Interval | Words to use |
   |---|---|
   | leaves out zero | "differs", with the size and the interval |
   | includes zero, and no margin was fixed | "inconclusive"; never "no effect" or "the same" |
   | lies fully inside the fixed margin | "no difference larger than the margin" |
   | includes zero and passes the margin | "inconclusive" |

> Merge note K2 (research lead ruling 2026-12-16): RP-241.14 asks for "a paired significance test"; RP-413.8 and 413.9 ask for an interval on every comparison and word the result by the interval. Ruling: every comparison reports the paired interval and is worded by it (RP-413.9); a paired test p value may be added.


10. Report every negative result with its settings, its number of runs and the size of effect it rules out.
    From: i21908.
11. A main outcome, margin or minimum changed after a result was seen makes the analysis exploratory. Say so beside the
    number. From: RP-369, c468.
*[Merge marker D5: same as RP-240.16 (no human listening evidence). Its own wording, and its Why and From where it has them, are kept below.]*
12. One personal listening session is not evidence about what listeners hear. From: CX016-0303.

#### Checklist items

- Are the main outcome, unit, planned size, smallest supported size and smallest detectable effect stated?
- Is the power script committed, with its sha256 beside the number?
- Are the missing-data rule and both extremes written down?
- Is a margin fixed, or is "no difference" ruled out as a conclusion?
- Did every arm run once on practice inputs, and do the arms differ?
- Paid study: mixed order, new briefs, local model group, planted cases for each safeguard?
- In the report: an interval for every comparison, and the words of rule 9?

## 2. Comparison studies by topic

Each topic keeps its own rules, checklist and prompt guidance. 2.1 RP-239, 2.2 RP-240, 2.3 RP-241, 2.4 RP-242, 2.5 RP-245.

<a id="rp-239"></a>

### Rules: role agents versus a budget-matched single agent

Applies to any experiment, feature or claim that says separate role agents (specialists, reviewers, per-role budgets,
personas) help MidiGenesis compose, and to briefs for agents that run such comparisons. Children: RP-331, RP-332.

*[Merge marker D1 (matched budget between arms): kept in full here as the rule of record. Same rule also at RP-240.2, RP-241.1, RP-241.16, RP-242.3, RP-239.4.]*
1. Compare role agents only against one agent that follows the same role split, with the same briefs, model, seeds,
   tools and session limits on provider calls, output tokens and tool turns.
   Why: published role gains were mostly not budget-matched; at matched budgets one agent often matched or beat teams.
   From: RP-331 (16 rows), R-IDEA-4131, R-IDEA-21918
2. Add an uncoordinated-roles arm (plan dropped, roles on independent seeds or briefs) and run it offline first.
   Why: it separates what the shared plan adds from what the role split adds, at 0 USD.
   From: R-IDEA-31678, R-IDEA-6543
*[Merge marker D13: same as RP-251.4 (null or chance reference beside a result). Its own wording, and its Why and From where it has them, are kept below.]*
3. Score coordination between parts against a shuffled-pairing baseline (onset alignment, pitch-range overlap).
   Why: two parts can look aligned by chance; the baseline shows the share due to coordination.
   From: R-IDEA-7355, R-IDEA-7421, RP-257
*[Merge marker D1: same as RP-239.1 (matched budget between arms). Its own wording, and its Why and From where it has them, are kept below.]*
4. Declare the full resource vector per arm before running: thinking and total tokens, cost, latency, samples, tool calls.
   Why: matching one dimension (calls) while another (tokens) differs hides the real cost of roles.
   From: R-IDEA-41023, R-IDEA-7836
5. Predict role benefit only for decomposable steps (per-track drafting), not for coupled ones (melody-harmony fit),
   and register that prediction.
   Why: in the matched literature, gains appeared only on decomposable tasks; sequential planning lost.
   From: R-IDEA-20408, R-IDEA-21515, CX007-0079
6. Score only what the arms really differ in: plan and provider-authored proposals, not offline engine output both arms share.
   Why: most MidiGenesis roles are offline engines; the model mainly adds the plan, melody hooks and commentary.
   From: RP-331 (persona and arm rows, 3)
7. Do not rely on role personas or role titles in prompts to change outcomes; treat any persona effect as unproven.
   Why: persona text alone showed no gain in the literature, and the product's role prompts are mostly a title.
   From: R-IDEA-42252, R-IDEA-22808
*[Merge marker D12 (mock providers are not real models): kept in full here as the rule of record. Same rule also at RP-242.11.]*
8. Never count a mock provider as a real model in any arm, and keep each arm's name in its run log.
   Why: the comparison is only valid on real model output, and readers must tell arms apart from the log alone.
   From: RP-331 (ask A)
9. Read gatekeeping from the run log: per role, proposals made, kept, conflict, invalid and over budget.
   Why: the reviewer withholds only by fixed rules, so any judgement-based withholding can only come from model-backed roles.
   From: R-IDEA-30525, R-IDEA-7422, R-IDEA-21962
10. Before proposing an adaptive per-role allocator, show from a run log that roles hit the per-role cap while session budget is left.
    Why: the product already passes unused calls to later roles; only the per-role cap is fixed.
    From: R-IDEA-30559, R-IDEA-22517, R-IDEA-23312
11. Treat "is this a product ask?" for role comparisons as no unless a musician-facing behaviour with acceptance follows.
    Why: shipped specialist roles carry no benefit evidence; the comparison is research measurement.
    From: CS-0244, CS-0298, CS-0453
*[Merge marker D4 (owner ruling and cap before a model arm): kept in full here as the rule of record. Same rule also at RP-240.15, RP-723.s10.6. Related: RP-413.7.]*
12. Keep the paid arm an owner decision with a stated cap; a local Qwen copy also needs the owner's machine time.
    Why: no recorded run compares roles with one agent, and research may not spend or use the machine unasked.
    From: RP-331 (owner rows, 26)
13. State the C04 claim as conditional (parity or loss at matched budgets) until a registered matched run says otherwise.
    Why: the only music comparisons are mixed and unmatched.
    From: R-IDEA-22316, R-IDEA-7152

#### Checklist items

- Does the spec state the budget-matched single-agent baseline and what is held equal (briefs, model, seeds, tools, calls, tokens, turns)?
- Does the spec include an uncoordinated-roles arm, and is it run offline first?
- Are cross-part measures reported against a shuffled-pairing baseline?
- Is the resource vector per arm declared before the run?
- Is the decomposable-versus-coupled prediction registered?
- Does scoring exclude offline engine output that every arm shares?
- Does the spec avoid relying on persona text to change outcomes?
- Are mock providers excluded from real-model counts, and is the arm named in each run log?
- Is the gatekeeping measure defined per role from logged decisions?
- Is any adaptive-allocator proposal backed by a log showing the per-role cap binding?
- Is the paid or local-model arm tied to an owner-approved cap or machine time?
- Does the claim wording stay conditional until a registered matched run exists?

#### Prompt guidance

- In briefs for role comparisons, name the matched limits and the arms, and tell the agent not to read benefit from
  role titles or personas.
- In single-agent arm prompts, give the same role split as ordered steps in one loop, with the same tools; do not add
  extra instructions the role arm lacks.

<a id="rp-240"></a>

### Rules: plan-then-compile versus direct notes, plan format and edit format (RP-240)

Applies to any experiment, feature or claim that compares the typed plan route (MGL plan compiled by engines) with an
LLM writing notes directly, with other plan formats, or with other ways of revising a song.

1. Compare the plan route with a direct-notes arm before claiming the plan layer helps.
   Why: no recorded run has a direct-notes arm; the plan advantage is untested here.
   From: RP-333 (14 rows)

*[Merge marker D1: same as RP-239.1 (matched budget between arms). Its own wording, and its Why and From where it has them, are kept below.]*
2. Give every arm the same briefs, seeds, model, call count, checks and repair turns.
   Why: a checked or reranked LLM-only route can catch up with a plan route at enough samples.
   From: RP-333; RP-240.tsv rows 2, 19

3. Report best-of-k at more than one k (at least 8 and 32), not one sample.
   Why: verifier reranking gains grow with samples; one k hides the crossover.
   From: RP-333 acceptance

4. Score each field apart: validity, metre and bar-duration bookkeeping, bar count, bar chords, key, tempo.
   Why: general LLMs fail mostly on structure and length, not on reading the key.
   From: RP-333; rows 6, 16

5. Keep brief-to-target extraction errors apart from compile and realisation errors.
   Why: a wrong target and a wrong realisation look the same in the final notes.
   From: RP-334 row 25; rows 29, 35

6. Score realised notes, not the plan's own statements (use notes-only measures).
   Why: plan tags and section names leak the answer into structure scores.
   From: rows 11, 12 (E02 design)

7. Report off-target fields by equivalence when one plan element is changed.
   Why: an element can raise one score while moving fields it should not touch.
   From: rows 30, 33

8. State that an ablation of a plan (for example flat versus full) is not a direct-notes contrast.
   Why: the flat arm is still a plan compiled by engines.
   From: rows 26, 32

*[Merge marker D7 (update paper text when a run lands): kept in full here as the rule of record. Same rule also at RP-245.4.]*
9. Update paper text that says "untested" as soon as a recorded run tests it, and keep its limits.
   Why: the full-versus-flat plan contrast was recorded and the paper still calls it untested.
   From: rows 11, 12, 32

*[Merge marker D2 (not-estimable is a state, not a null): kept in full here as the rule of record. Same rule also at RP-241.17. Related: RP-492.4.]*
10. Treat a not_estimable result as the state, never as support or contrary evidence.
    Why: several recorded-plan analyses ended not_estimable because their sources were absent.
    From: rows 2, 9, 37

11. Name the input source list a recorded-plan analysis reads, and check it exists before the run.
    Why: the recorded-plan strata ended not_estimable when the source list named lost folders.
    From: rows 9, 30

12. Add draft-then-encode and staged-brief arms when testing whether strict MGL hurts plan quality.
    Why: strict output formats can lower model reasoning; drafting first can help.
    From: RP-334 rows 4, 17, 18

13. Compare scoped, target-naming edits with whole rewrites at matched budget, with a preservation diff.
    Why: whole rewrites can change bars outside the target without any error.
    From: RP-335 rows 15, 22, 24

14. Count visible mistargets and non-target bars changed as separate outcomes.
    Why: a failed edit that shows itself is safer than a silent change.
    From: RP-335 row 22

*[Merge marker D4: same as RP-239.12 (owner ruling and cap before a model arm). Its own wording, and its Why and From where it has them, are kept below.]*
15. Get an owner ruling before any LLM arm runs, local or paid, and state its cost first.
    Why: provider arms need an approved cap; local arms still need the owner's ruling for this record.
    From: RP-333, RP-334, RP-335

*[Merge marker D5 (no human listening evidence): kept in full here as the rule of record. Same rule also at RP-413.12, RP-723.s10.5.]*
16. Do not plan a human listener or corrector; measure the machine-checkable part instead.
    Why: there is no participant study in this project.
    From: rows 20, 21

*[Merge marker D6 (holdout sealed; development prompts only): kept in full here as the rule of record. Same rule also at RP-723.s10.3.]*
17. Use development prompts only; never holdout or study briefs.
    Why: the holdout must stay sealed until its own runs.
    From: RP-333 design

18. Test that editing one plan cell leaves other cells' notes unchanged before claiming plan-level locality.
    Why: cell locality follows from per-cell random streams but is untested; renaming changes notes.
    From: row 38

#### Checklist items

- Does the spec include a direct-notes arm, or state why the plan claim is not tested?
- Are briefs, seeds, model, call count, checks and repair turns the same for every arm?
- Are results reported at k = 8 and k = 32 (or at stated k values)?
- Are validity, metre, bar count, chords, key and tempo scored separately?
- Are extraction errors kept apart from compile and realisation errors?
- Are structure scores taken from realised notes, not plan tags?
- Are off-target fields reported by equivalence?
- Does the spec say whether its contrast is an ablation or a direct-notes contrast?
- Does the spec name the paper text to update when the result lands?
- Is a not_estimable outcome defined as state only?
- Does the spec name and check the input source list for recorded plans?
- If strict format quality is in question, are draft-then-encode and staged arms included?
- For revision studies, is there a preservation diff and are mistargets and non-target changes counted apart?
- Is an owner ruling and a cost stated before any LLM arm?
- Is any human listening or correction step excluded?
- Are only development prompts used?
- Is plan-cell locality tested before it is claimed?

#### Prompt guidance

- In a direct-notes arm, ask the model for note statements only and refuse engine statements; say so in the prompt.
- Give every arm the same brief text and the same diagnostics on repair turns; do not add hints to one arm.
- In revision prompts, name the target track and bars, and ask the model to change nothing outside them.
- In draft-then-encode arms, keep the free draft and the encoding as two separate calls, both counted in the budget.

<a id="rp-241"></a>

### Rules: constrained decoding, validation feedback and repair loops (RP-241)

These rules apply to any feature, experiment or prompt that compares how plans are made valid: constrained decoding,
validation after generation, repair turns, resampling, self-critique, critic text or guided search.

#### Rules

*[Merge marker D1: same as RP-239.1 (matched budget between arms). Its own wording, and its Why and From where it has them, are kept below.]*
1. Compare repair, resampling and critique only at an equal budget: the same calls or tokens and the same checks.
   Why: the gain from a loop can come from extra tries against a sound check, not from the feedback.
   From: RP-337; rows i41110, i22619

2. Screen briefs for seed sensitivity before a repair-vs-resample study, and freeze the screen before evaluation.
   Why: the registered E29 found 0 seed-sensitive briefs, so its primary could not be estimated.
   From: RP-337; row i6546; E29-r2

3. Exclude failures that no repair can fix (by-construction cases) from repair comparisons, and report their count.
   Why: all 48 E29 repair-vs-resample cases were by construction, so neither arm restored any.
   From: RP-337; E29-r2

4. Before proposing constrained decoding, classify the failed cells and state how many it could prevent.
   Why: grammar constraints could have prevented at most 4 (7 with names) of 46 failed cells.
   From: RP-336, RP-339; 3 rows

5. Run the product's provider schema-subset check on any schema before planning a schema-constrained arm.
   Why: MGL's JSON schema uses features and an optional-field count that the product's check refuses.
   From: RP-336; 5 rows

6. Report validate-after-generation cost per accepted plan: rejected plans, repair turns and retries.
   Why: acceptance after repair says nothing about cost unless the turns per accepted plan are given.
   From: RP-336; row i21514

7. Record the diagnostics sent in every repair turn, not only token counts.
   Why: the X8 repair-turn diagnostics were not recorded, so first-attempt failure classes are unknown.
   From: RP-336, RP-339; manuscript failed-cell paragraph

*[Merge marker D9 (keep raw inputs and records): kept in full here as the rule of record. Same rule also at RP-245.6, RP-485.3.]*
8. Keep raw run records backed up before any reanalysis depends on them.
   Why: E56, E57 and E58 were not estimable because the MG-286/375/642 records were lost.
   From: RP-336, RP-337; E58-r2

9. Test feedback content separately from verification: verdict-only, located codes, hints and fixes as arms.
   Why: hints helped a mechanical repairer only slightly (E50), and literature finds the verifier signal matters most.
   From: RP-337; rows i21517, i21602; E50-r2

10. Count regressions per revision cycle under the keep-best rule, beside the accepted outcome.
    Why: a loop can raise acceptance while breaking things that passed before.
    From: RP-337; row i21517

11. Judge a repair by the musical clauses it realises, not by fixed syntax.
    Why: a syntax-only fix can pass validation while the requested change is missing.
    From: RP-337; 2 rows

12. Keep the stages apart: admitted plan, tool command, merged edit, changed notes and audible change.
    Why: a success at one stage is often read as a success at a later one.
    From: RP-337; 2 rows

*[Merge marker D3: related to RP-251.1 (count with its denominator); a separate rule, kept as written.]*
13. Do not infer a comparative advantage from one arm's rate (for example 11 of 30).
    Why: a single-arm rate is descriptive; it has no comparison and no interval.
    From: RP-337; 2 rows

14. Test critic-guided search against random mutation with a paired significance test on real material.
    Why: on the synthetic fixture guided search lost on 5 of 8 seeds and no test was run.
    From: RP-338; 2 rows

> Merge note K2 (research lead ruling 2026-12-16): RP-241.14 asks for "a paired significance test"; RP-413.8 and 413.9 ask for an interval on every comparison and word the result by the interval. Ruling: every comparison reports the paired interval and is worded by it (RP-413.9); a paired test p value may be added.


15. Use objectives with a measured negative correlation in selection studies, and print the expected front size.
    Why: with five independent objectives about 8 of 10 candidates are non-dominated by chance.
    From: RP-338; row i41101

*[Merge marker D1: same as RP-239.1 (matched budget between arms). Its own wording, and its Why and From where it has them, are kept below.]*
16. Match the evaluation budget across search methods and keep the scoring measure held out from the objective.
    Why: a search can raise its proxy while the held-out signal stays flat.
    From: RP-338; 2 rows

*[Merge marker D2: same as RP-240.10 (not-estimable is a state, not a null). Its own wording, and its Why and From where it has them, are kept below.]*
17. Report a not-estimable result as not estimable, with the reason, and imply no effect.
    Why: E29, E56 to E58 ran but had no data for the primary; a silent gap reads as a null.
    From: RP-337, RP-338; recorded RC1 results

*[Merge marker D3: same as RP-251.1 (count with its denominator). Its own wording, and its Why and From where it has them, are kept below.]*
18. Cite every MGL tally with its denominator and its source location.
    Why: counts without a denominator (for example "no unregistered codes") cannot be checked.
    From: RP-339; 3 rows

19. Only a sound check may accept a result or drive a loop: whatever it accepts really has the checked property. Name
    the check, say why it is sound, and keep its code and answers out of the reviser's reach. The reviser sees only the
    diagnostics.
    Why: retrying against an incomplete check keeps the wrong outputs that slip through it.
    From: RP-513; rows i20615, i20608, i21728

*[Merge marker D14 (judge kept apart from the scored side): kept in full here as the rule of record. Same rule also at RP-242.7.]*
20. Never let the model that writes or revises a plan judge it, and do not use another session of the same model as the
    judge.
    Why: in a published study an LLM verifier accepted 38 of 45 invalid plans. The same group's larger
    follow-up did not repeat that rate (`docs/lab/paper/evidence/literature/C06.json`), so cite it as one result.
    From: RP-513; rows i20615, i21729

21. For every guard, report its coverage (what it checks and what it cannot see) and its false-positive rate on cases
    with a known answer. If a rate was not measured, write "not measured".
    Why: a guard with unknown errors makes the loop's success rate unreadable.
    From: RP-513; rows i20608, i21728

22. Report quality on at least one measure that the loop did not optimise and did not show to the reviser.
    Why: a loop's own score can rise while judged quality stays flat or falls.
    From: RP-513; row i21730

*[Merge marker D15 (similarity screens only flag, never targets): kept in full here as the rule of record. Related: RP-245.2, RP-245.3.]*
23. The reference-overlap screen, like any similarity screen, is never a revision target or a loop objective. It only
    flags a song for a person to look at.
    Why: it is not a sound check: a low score does not show that nothing was copied, and optimising it hides copying.
    From: RP-513; row i20605

#### Checklist items

- Does the spec state the budget-matched baseline (calls, tokens, checks) for every compared arm?
- Does the spec require a seed-sensitivity screen of briefs, frozen before evaluation?
- Does the spec say how by-construction failures are counted and excluded?
- Does the spec give the failure classification and the share a constrained arm could prevent?
- Has the schema been run through the provider schema-subset check, with the result named?
- Are cost per accepted plan and regressions per cycle listed as outputs?
- Are repair-turn diagnostics recorded, and are raw records backed up?
- Are feedback-content arms (verdict-only, located, hint, fix) separated from the verification itself?
- Does the success measure count realised musical change, stage by stage, not syntax fixes?
- Does any comparative claim have two arms and an interval?
- Is guided search tested against random with a paired significance test on real material?
- Do selection studies use negatively correlated objectives and print the expected front size?
- Are not-estimable results reported with their reason?
- Does every MGL tally carry its denominator and locator?
- Is every check that accepts a result named, sound, and out of the reviser's reach?
- Is the judge something other than the model that wrote or revised the plan?
- Does each guard state its coverage and its false-positive rate, or "not measured"?
- Is quality reported on a measure the loop did not optimise, and is no similarity screen used as a target?

#### Prompt guidance

- In a repair turn, send the located diagnostic (code, place, hint) and the rejected excerpt; do not rely on a bare
  "rejected" verdict.
- Do not ask the model to critique its own plan in place of the validator; if self-critique is studied, give it the
  same call budget as a resample.
- Tell the model which engines, instruments and parameter names exist; unknown names caused 3 of the 7 failed cells
  that a grammar could have prevented.

<a id="rp-242"></a>

### Rules: tool grounding and tools-on versus tools-off work (RP-242; RP-340, RP-341, RP-342)

*[Merge marker: same as the branch note in section 0; the line is kept as written.]*
Files named here that are missing from this branch (working notes, findings, finished specs) are on branch `research/paper`.

Applies to any study, report, feature claim or agent brief where a model is offered musical tools, injected facts or a
tool loop.

1. Report, beside every tools-arm result, the share of cells that called at least one tool and the calls per cell.
   Why: tools offered is not tools used; Claude made 0 calls at low effort and called in every medium-effort cell.
   From: RP-242 rows 1, 4, 38
2. Analyse by the arm a cell was offered, never only the cells that called a tool.
   Why: selecting on tool use mixes the arm with the model's choice to use it.
   From: RP-242 row 12; RP-340
*[Merge marker D1: same as RP-239.1 (matched budget between arms). Its own wording, and its Why and From where it has them, are kept below.]*
3. Change only tool access between arms: same briefs, model, effort, repair budget and request budget.
   Why: in the recorded bench the arms also differed in iteration and repair budget, so contrasts stay descriptive.
   From: RP-242 rows 12, 21, 30
4. State the tool-loop limit in every run record and report how many cells stopped at it.
   Why: at a limit of 2, 1 of 227 Claude tools cells finished; the limit, not tool use, set the result.
   From: RP-242 rows 2, 34; RP-340
5. Change a tool-loop default only through a frozen paired rule (stops, acceptance lower bound, cost per accepted).
   Why: limits 6 and 12 gave different stop counts, and a default chosen after seeing results is not outcome-blind.
   From: RP-242 row 2
6. Report effort level and model with every tool-use figure, and compare identical briefs across effort first.
   Why: tool calls ranged from 0 to 520 with effort and settings alone.
   From: RP-242 rows 21, 30
*[Merge marker D14: same as RP-241.20 (judge kept apart from the scored side). Its own wording, and its Why and From where it has them, are kept below.]*
7. Keep evaluators and judges out of the tools a model is offered in the arm they score.
   Why: a tools arm that holds the judge measures the judge, not tool grounding.
   From: RP-242 row 3
8. Prefer a song-level or share primary over an all-windows conjunction.
   Why: a conjunction sits at its floor or ceiling and hides differences (merged windows hit 140/140).
   From: RP-242 rows 3, 6, 9
9. Include wrong-fact cells and vary how much the answer must be derived from tool output.
   Why: models follow a music-analysis tool's stated conclusion even when it is wrong.
   From: RP-242 row 14; RP-341
10. Score diagnosis studies against a planted-fault answer key, counting unsupported diagnoses.
    Why: without a key, "the tool helped" cannot be told apart from a confident wrong answer.
    From: RP-242 rows 7, 10, 11
*[Merge marker D12: same as RP-239.8 (mock providers are not real models). Its own wording, and its Why and From where it has them, are kept below.]*
11. Before citing a full-song gain, compare real-run tool choice, validated operations and changed output with mock
    coverage.
    Why: mock exchanges test the protocol, not tool-selection quality.
    From: RP-242 rows 20, 29
12. When two studies are compared, align role, offered tool set, realised windows, accepted edit and outcome.
    Why: studies that differ in these fields cannot be read as one contrast.
    From: RP-242 row 31
*[Merge marker D8: same as RP-245.9 (describe a check as recorded; a passed check is only that check). Its own wording, and its Why and From where it has them, are kept below.]*
13. Call plan acceptance a process outcome, never music quality.
    Why: "ok" means the plan compiled; no recorded tools line measured quality or listening.
    From: RP-242 rows 6, 19
14. Say why a cheaper tools arm is cheaper before calling tools cheap.
    Why: a loop-limit failure ends the cell early, so its cost is the cost of failing.
    From: RP-242 row 34
15. Keep a role's tool set fixed for the whole loop and refuse tools that were not offered.
    Why: a tool result must not widen what the model may call; the loop already enforces this.
    From: RP-242 rows 24, 35, 37
16. Code failures from tool traces by stage, role and cause with two labellers, report agreement, and name the replay
    step.
    Why: automated step attribution is weak, and no published study of musical tool traces was found.
    Our own record: 334 failed tool-loop cells are coded in `../findings/RP-242-trace-labels.tsv`. The codes agree with the
    recorded error in all 303 cells where that could be checked; 30 cells are uncodable. A second, independent coder
    labelled a sample of 24 cells: the cause agreed in 22 of 22 codable cells and the causing step in 16 of 22. All 6
    differences are one case that the code book leaves open: the only check was made on the last allowed request (settled on
    2026-12-22: the step is that request). All 304 cells with saved answers were replayed; correcting the coded step
    cured 28 of 222 limit failures (`../../research-review-audit/rp342-replay-from-cause.md`).
    From: RP-242 rows 8, 15, 16; RP-342
17. Do not state a tool benefit in code comments, guides or reports beyond what the record says.
    Why: a code comment and a guide overstate or omit MG-375's "measured only" result.
    From: RP-242 rows 6, 9; MG-2220
18. Make no claim about a client (for example Claude Desktop) until a session with it is observed and recorded.
    Why: a documented recipe is not evidence.
    From: RP-242 row 23

#### Checklist items

- Does the spec require the share of cells calling at least one tool beside every tools-arm result?
- Is the analysis defined by offered arm (intent to treat)?
- Does the spec state that tool access is the only change between arms, with budgets matched?
- Are the tool-loop limit, effort and model stated, with a count of cells stopped at the limit?
- Is any default change tied to a frozen paired rule?
- Are judges and evaluators kept out of the scored arm's tools?
- Is the primary a share or song-level outcome rather than an all-windows conjunction?
- Are wrong-fact cells and derivation depth part of the design?
- Is a planted-fault answer key named for diagnosis outcomes?
- Is real tool choice compared with mock coverage before any full-song claim?
- Is plan acceptance labelled a process outcome, not quality?
- Are failure codes, two labellers, agreement and a replay step defined for trace studies?

#### Prompt guidance

- In an agent brief for a tools study, name the arms, the loop limit, the effort and the budget, and ask the agent to
  report tool-call share per arm.
- Ask agents writing results to use "offered tools", never "used tools", unless the call counts are given.

<a id="rp-245"></a>

### Rules: memorisation, copy screening and licences (from RP-245)

Apply to any experiment, feature or paper text that screens music for copying, uses a reference set or corpus, or
relies on a cached source or a licence.

1. Never let a copy-screen experiment compare a planted song with its own unchanged source song.
   Why: the whole source is still inside the planted song, so every case scores 1.0 and recall says nothing.
   From: RP-372:i41684 (E04-r2 cases.json, 670/670 at 1.0).
*[Merge marker D15: related to RP-241.23 (similarity screens only flag, never targets); a separate rule, kept as written.]*
2. Report a screen's miss rate per transform and level, and its false-positive rate on unrelated music, separately.
   Why: one pooled recall hides which alterations escape, and a false-positive rate alone is not an error rate.
   From: RP-372:i41684, RP-372:i41354.r3.
*[Merge marker D15: related to RP-241.23 (similarity screens only flag, never targets); a separate rule, kept as written.]*
3. Name the threshold, its calibration status and the operating point whenever a screen result is reported.
   Why: a flag or a clean result means nothing without the cut-off that produced it.
   From: RP-372:i41354.r3.
*[Merge marker D7: same as RP-240.9 (update paper text when a run lands). Its own wording, and its Why and From where it has them, are kept below.]*
4. Keep paper wording in step with recorded runs: when a run measures part of an error rate, say which part.
   Why: "unmeasured" stayed in the text after a false-positive rate was recorded.
   From: RP-372:i41354.r3.
5. Treat model-written motifs as a possible channel for memorised melodies, and report any screen of them only as a
   lower bound.
   Why: the models' training data are unknown, so no corpus can cover them.
   From: RP-372 memorisation finding (8 ideas).
*[Merge marker D9: same as RP-241.8 (keep raw inputs and records). Its own wording, and its Why and From where it has them, are kept below.]*
6. Keep the exact inputs of any screen you may want to run later (motif text, not only hashes).
   Why: the original 137 model-written sequences were lost and only their hashes remain.
   From: RP-372 memorisation finding.
7. Do not swap in a new sample for a lost one without an owner ruling, and label it as a new sample.
   Why: a different sample changes what the result can claim.
   From: RP-372 memorisation finding.
8. Use an approved corpus only for the purpose named in its approval; ask before any other use.
   Why: the corpus approval covers one study's brief check, with private storage and no redistribution.
   From: RP-374:c80, RP-372 memorisation finding.
*[Merge marker D8 (describe a check as recorded; a passed check is only that check): kept in full here as the rule of record. Same rule also at RP-492.1, RP-242.13.]*
9. Describe a check in methods text exactly as it was recorded (for example "spot-checked per batch").
   Why: the methods said "imitation-checked" where the record shows a per-batch spot-check.
   From: RP-372:i7252.
10. Test a periodicity or triviality filter with a varied phrase that returns to its start pitch within one bar.
    Why: a rule that needs only one comparison can filter a copied hook as a loop.
    From: RP-373:c295, RP-373:c296.
11. Build negative cases from realistic unrelated parts with a similar rhythm, not only from clearly different
    material.
    Why: easy negatives make a screen look better than it is.
    From: RP-373:c294.
12. Add boundary fixtures at exactly the rule's limits (for example 16 and 17 grid steps, a changed pickup), with
    expected results written before any run.
    Why: limits are where rules disagree, and expected values copied from a run prove nothing.
    From: RP-373:c293, RP-373:c296.
13. Give each empty licence cell a reason, even if the reason is the default "all rights reserved".
    Why: an empty cell cannot be told apart from an unchecked one before redistribution.
    From: RP-374:i7575, RP-374:c119.
14. Mark a table taken from a document nobody read as "not document-verified" until the document is checked.
    Why: the GM percussion table is cited without the GM1 document being read.
    From: RP-374:i40407.
15. Record which provider terms version applied to each paid key.
    Why: licence and privacy reviews need it, and it cannot be rebuilt later.
    From: RP-374:i7604.
16. Before calibrating a band or typicality measure on a reference set, audit the set for repeats, mislabels and
    artist overlap, and state the measure's assumptions.
    Why: faults in a popular genre dataset inflated evaluations.
    From: RP-375:i23606.
*[Merge marker D13: same as RP-251.4 (null or chance reference beside a result). Its own wording, and its Why and From where it has them, are kept below.]*
17. Give any album consistency measure a same-album or same-artist baseline, or call it a declared-constraint check.
    Why: a consistency number with no baseline cannot be read.
    From: RP-375:i23704.

#### Checklist items

- Does the spec stop a planted case from being screened against its own unchanged source? (rule 1)
- Are miss rate per transform and level and false-positive rate on unrelated music specified separately? (rule 2)
- Does the spec name the threshold, its calibration status and the operating point? (rule 3)
- Does the paper wording say which part of an error rate a recorded run measured? (rule 4)
- Are screens of model-written material framed as lower bounds? (rule 5)
- Are screen inputs kept in readable form, not only as hashes? (rule 6)
- Is any substitute sample labelled as new and approved by the owner? (rule 7)
- Is each corpus used only for the purpose its approval names? (rule 8)
- Does methods text describe each check as recorded? (rule 9)
- Do filter fixtures include a varied one-bar phrase ending on its start pitch? (rule 10)
- Are negatives realistic and rhythm-matched? (rule 11)
- Are boundary fixtures at the exact limits, with expected results written before any run? (rule 12)
- Does every empty licence cell carry a reason? (rule 13)
- Are unread primary documents marked as not verified? (rule 14)
- Is the provider terms version recorded per paid key? (rule 15)
- Is every reference set audited before it calibrates a band? (rule 16)
- Does each album consistency measure have a baseline, or is it called a constraint check? (rule 17)

#### Prompt guidance

- Briefs for brief writers: name no artist, band or "in the style of" cue; quote no lyric, title or melody; the
  imitation check of every brief is recorded, not only a sample.
- Briefs for analysis agents: hand them the planted-case design and the reference used, so they can see a screen that
  compares a song with its own source.

## 3. Reporting and wording

3.1 RP-251, 3.2 RP-492.

<a id="rp-251"></a>

### Rules: citing measured results (X1-X8 and later experiments)

Applies to any paper text, argument node, ledger item or brief that quotes a measured experiment result.

*[Merge marker D3 (count with its denominator): kept in full here as the rule of record. Same rule also at RP-241.18. Related: RP-241.13.]*
1. Quote every count with its denominator (80 of 80, 21 of 44), never a bare percentage or "all".
   Why: the denominator is what lets a reader judge the strength of the result.
   From: RP-495, RP-496, RP-500.
2. Name what was not tested next to what was (concurrency, crash, false refusals, other machines).
   Why: a clean count over a narrow test reads as a general claim without its limit.
   From: RP-495, RP-500.
3. Say which measure a number belongs to when one experiment reports several (velocity vs notes per bar; shuffle drop vs invariance).
   Why: short summaries attached 0 of 6 and 24 of 24 to the wrong measure.
   From: RP-498, RP-499.
*[Merge marker D13 (null or chance reference beside a result): kept in full here as the rule of record. Same rule also at RP-239.3, RP-245.17.]*
4. Give the random or null reference beside any selection result (0.68 against 0.70 random, P 0.15).
   Why: without the null a near-random result looks like an effect.
   From: RP-497.
5. State fixed settings the result depends on (fixed weights, fixed build, one seed, sampled levels after truncation).
   Why: a result under one fixed setting does not show behaviour across settings.
   From: RP-497, RP-498, RP-500.
6. Attach a deviation number only to the experiment it is about.
   Why: deviations 8 and 9 were cited against X1, but they concern X4 and X6/X7.
   From: RP-500.
7. Tie each quoted number to a recorded match against the hashed result file (adversarial review row).
   Why: the raw result files are not always on disk; the recorded match is the check of record.
   From: 6 children.

#### Checklist items

- Does every quoted count give its denominator?
- Does the text name the cases the experiment did not test?
- Is each number labelled with the measure it belongs to?
- Is a random or null reference given beside any selection or ranking result?
- Are the fixed settings (weights, build, seed, levels) stated?
- Is each cited deviation about the same experiment?
- Does each number point to a recorded match against a hashed result file?

#### Prompt guidance

- When briefing an agent to summarise a result, ask for "count of denominator, measure name, untested cases" in that order.
- Tell summarising agents not to merge two measures of one experiment into one sentence.

<a id="rp-492"></a>

### Rules: how a claim, a check and a test count are worded

Applies to every sentence in the papers, the README, the guides and a release note that reports a check, a test count or a
result. From RP-492, RP-698 and RP-709.

*[Merge marker D8: same as RP-245.9 (describe a check as recorded; a passed check is only that check). Its own wording, and its Why and From where it has them, are kept below.]*
1. A passed check is reported as that check only. It is not evidence that the music is better.
   Why: integrity, replay and lock results were read as musical results. From: RP-492 c308, c404.
2. A claim names the raw result or committed record behind it, the build and the settings.
   Why: one version number can hide different engines or settings. From: RP-492 c399.
3. For a source, say which of these holds: copy held, edition checked, stated by the author, read by us.
   Why: a complete reference list does not show support. From: RP-492 c395.
*[Merge marker D2: related to RP-240.10 (not-estimable is a state, not a null); a separate rule, kept as written.]*
4. A row without a result names its later run, or says there is none.
   Why: an empty row was read as a null result. From: RP-492 c398.
5. Before a finding is applied to a result, name the metric that the finding is about and the metric that the result
   reports, and check that they are the same.
   Why: a true finding about a secondary detector was applied to a registered primary with the same score, and a valid
   result was called empty for an afternoon. From: rulings §176, withdrawn by §184 (2026-12-12).
6. Every test count says which kind it is: registered (exists in the build), observed (passed in a named gate at a named
   commit) or conditional (skipped without a device, a person or a provider).
   Why: registered counts were read as passes. From: RP-698 CX016-0161.
7. Test counts and their growth are not evidence of new behaviour. Say what the test checks.
   Why: helper targets raise the count. From: RP-698 CX016-0159, CX016-0160.
8. Round each shown number once, from the full-precision value. Never round a number that was already rounded.
   Example: 0.207473 is shown as 0.207. Rounding first to 0.2075 and then to 0.208 is wrong.
   Why: rounding twice changed a printed interval limit in the first T1 report. From: RP-709 i43612, i44205.
9. One rounding rule: a value exactly halfway goes to the even last digit (half-even), as Python's `format` and C++
   fixed formatting do it. Example: 0.125 to two decimals is 0.12. The lane closeouts use half away from zero, as
   their own fixed rule says (`exploratory-closeouts-deviation-001.md`); they keep it, and a number taken from them is
   rounded again from the unrounded source, not from the closeout.
   Why: two report rules disagreed, and half-even is what the table writers already do. Research decision of
   2026-12-12, reversible. From: RP-709 i44245.
10. A verdict uses the unrounded value. If the shown value equals its decision threshold after rounding, print more
    decimals beside it and say on which side it lies. Example: 0.050004 at three decimals is "0.050 (at the
    threshold; 0.050004, above 0.05)". If a p value is within 1e-12 (relative) of its threshold, or a BCa endpoint's
    position is within 1e-9 of a whole number, call it threshold-adjacent and print a higher-precision value beside it.
    Why: a reader cannot tell which side a rounded value is on. From: RP-709 i7202; `v2/deviation-log.md` line 56.

## 4. Records

4.1 RP-485 (its "Dated corrections" and "Spot check" sections are records and stay unchanged), 4.2 RP-388, 4.3 RP-723.

<a id="rp-485"></a>

### Rules: keeping research records correct and checkable

*[Merge marker: same as the branch note in section 0; the line is kept as written.]*
Files named here that are missing from this branch (working notes, findings, finished specs) are on branch `research/paper`.

Applies to every research record: ledger items, registered and frozen files, closeout records, deviation entries,
review reports and any number quoted in the paper from a run.

1. Never edit a registered, frozen or closed record to fix it. Add a dated correction beside it: in the "Dated
   corrections" section below, or in the record's closeout note, naming the file, line, what is wrong and what is
   right.
   Why: registered bytes are pinned by hash; an edit breaks the pin and hides what was first written.
   From: RP-485 finding i44250.

> Merge note K1 (research lead ruling 2026-12-16): RP-413.3 says "A number with no script is removed"; RP-485.1 says a registered, frozen or closed record is never edited. Ruling: in new or unregistered text a number with no script is removed; in a registered, frozen or closed record it is not removed and gets a dated correction instead (RP-485).

*[Merge marker D10 (done items read as done): kept in full here as the rule of record. Same rule also at RP-723.W1.]*
2. A done ledger item reads as done: no open progress text, counts that match the closing review, a full title.
   Why: done items with open text or placeholder titles were read as unfinished or as stating old claims.
   From: RP-485 finding i41760; see `docs/lab/paper/rules/RP-723-ledger-schema.md` rules W1-W4.
*[Merge marker D9: same as RP-241.8 (keep raw inputs and records). Its own wording, and its Why and From where it has them, are kept below.]*
3. A count quoted from a raw run goes into a committed generated file before it is quoted. If the raw file is lost,
   label the count by how it can be checked (committed record, derived, from Git, or raw only and not re-checkable),
   as `docs/lab/research-review-audit/rev04-x8-disclosure.md` does. If a lost raw file returns, compare it with the
   committed hashes first, then re-check the counts.
   Why: after the 2026-12-07 loss some numbers could no longer be recomputed.
   From: RP-485 findings i42343, i42350.
4. When a count comes from a ledger entry because the logs behind it are not committed, say so beside the count.
   Why: evidence-build test counts were quoted as if read from logs that are not in the repository.
   From: RP-485 finding i10429.
5. Deviation entries get their number when they are written, not when reserved. Each study has one place for its
   amendments. Use the fixed phrases "RC1 exploratory" (the runs on the frozen RC1 build) and "post-RC1 exploratory
   study" (later work). Keep rulings short: decision, reason, date, who.
   Why: reserved numbers left gaps, amendments sat in several files and the two exploratory labels were mixed.
   From: RP-485 finding i10609.
6. Before deleting a file that a frozen record names, add a row to the history locator table: the deleted path, its
   last commit and where its content now lives. Frozen records are not edited.
   Why: frozen records must still resolve every path they name.
   From: RP-485 finding i11204 (doc-cut decision 5, option A).
*[Merge marker D11 (verification reports and evidence are committed, not in a scratchpad): kept in full here as the rule of record. Same rule also at RP-723.W5.]*
7. Independent verification reports are committed beside the record they verify, never kept only in a scratchpad.
   Why: a claim of byte-for-byte reproduction was unverifiable because its report lived outside the repository.
   From: RP-485 finding i41336.
8. New ledger items follow the ledger schema; the proposed close record (spec commit, closed-by file sha256, links to
   MG ids, a read-only check) waits for the owner's ruling on RP-723.
   Why: a self-declared done cannot be checked by a reader.
   From: RP-485 finding i42854; `docs/lab/paper/rules/RP-723-ledger-schema.md` sections 7-9.
9. At each merge of main into `research/paper`, the research lead checks for deviation entries after the last one
   carried into the manuscript and carries them.
   Why: a review left "check for deviation items after 35" open for the next merge of main.
   From: RP-485 finding i7609.
10. Paused reviews resume in order when the owner lifts the pause: REV-03, REV-12, REV-15, REV-16, then the post-run
    REV items after REV-17. The research lead tracks them; nothing here restarts them.
    Why: the pause is recorded only in the research lead's notes and could be forgotten.
    From: RP-485 finding i6514.
11. A batch report states the planned range and the planned number of rows. The reader counts the rows first, before
    reading any result.
    Why: a batch was reported complete when only the block range that had been launched was done.
    From: RP-717 findings i43739, i42376.
12. A quoted owner approval carries the time read from a clock, with its zone. The time is never later than the commit
    that holds it. In Git Bash use `TZ=EST5EDT` or plain `date`, never `TZ=America/New_York`, which falls back to GMT.
    Why: one protocol quoted an approval later than its own commit, and one approval was stamped in UTC.
    From: RP-717 findings i44035, i44032.
13. Every paid batch names its commit, any patch on top of it, and the sha256 of its binary in a committed file.
    Why: the P1 build was named only in rulings. See the dated P1 note in
    `docs/lab/research-review-audit/lanes/exploratory-closeouts.md`.
    From: RP-717 findings i7244, i7245.
14. A ledger entry that rests on a gate names that gate run, and a report that others rely on has a recorded sha256.
    From: RP-717 finding i44114.
    Recorded (2026-12-24, RP-717): `docs/lab/engineering/rounds/round7/equivalence-report.md` has sha256
    e3ad11fc31474b889a66ba9b4d0a3b735ef2f081b11bd626beff416fdbb3ad1a at its last change aa4893a8e and at the freeze
    commit 3190b5597 (git show, blob bytes), the same value as the C1 check in `experiments.md` part 2.3. The gate that
    vouches for it is MG-963/20261209T200610Z; the MG-963 ledger entry still cites 20261209T185826Z.
15. After every listening session, each excerpt rated garbage or weak becomes one entry in
    `docs/lab/paper/findings-backlog.md`, as a process defect, never as a quality estimate. The entry gives: lane, build,
    brief, seed, source path, sha256 of the file heard, the rating, the flags (silent, no notes, pad seconds) and the
    listener's reason in a few words. Garbage excerpts are copied from `process_defects` of the sheet result. Weak ones
    are read from the sheet's results CSV (rows `B,...` with rating `weak`) and the draw key, until MG-3980 lists them.
    Brief and seed come from the lane's song index by sha256; where no index names them, write "not recorded".
    An excerpt with a mechanical cause (silence, no notes, padding, a cut-off end, a wrong program or channel) also gets an
    engineering task with a planted SMF case that shows the defect. One session by one listener is reported as one
    listener (rule 12 of section 1); the entry says what was heard, not how good the song is.
    Why: weak excerpts were counted but not listed, so they could not be traced to a song and fixed.
    From: RP-753 findings i42853, i10839, i10433.

#### Checklist items

- Is every fix to a registered, frozen or closed record a dated note beside it, with the record's bytes unchanged?
- Do done items have empty or closed progress text, matching counts and full titles?
- Does every count from a run point to a committed generated file, or carry its check label?
- Is a count taken from a ledger entry marked as such?
- Is a new deviation entry numbered at writing time, in its study's one amendment place, with the fixed phrase?
- Does every deleted path named by a frozen record have a locator row?
- Is every verification report committed beside its record?
- At a merge of main, were deviation entries after the last carried one checked?
- Does each batch report give its planned range and row count, and were the rows counted first?
- Is every quoted approval time in EST and not later than the commit that holds it?
- Does every paid batch name its commit, patch and binary sha256 in a committed file?
- Does every entry that rests on a gate name the gate run?
- Does every garbage or weak excerpt of the last listening session have a findings-backlog entry with lane, build, brief,
  seed, path, sha256 and flags, and does each mechanical cause have an engineering task with a planted SMF case?

#### Prompt guidance

- When briefing an agent to fix a record, say "add a dated correction beside it; do not edit the file" and name the
  section to write in.
- When an agent quotes a run count, ask for the committed file and line it came from, or the check label.

#### Dated corrections

- 2026-12-12, `docs/lab/paper/v2/reproduction-rules.md` line 75 (registered; not edited). The line calls `f3557d99...`
  a "blob sha256" of `docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`. It is the sha256 of the
  file's committed bytes (line endings LF). The file's Git blob id is a different value, `874881e3...` (SHA-1).
  Rechecked at 130dbf97c: the committed bytes hash to `f3557d99db5e5a4b...` and the blob id is
  `874881e3380e6cb2...`. Read "blob sha256" on that line as "file sha256".

#### Spot check of five records, 2026-12-12 (RP-485)

| Record | Rule | Result |
|---|---|---|
| `docs/lab/paper/v2/reproduction-rules.md`, line 75 | 1 | Pass. The registered file is unchanged since 01c45bfe0 and the correction stands above. The committed manifest bytes were hashed again: `f3557d99...`, blob id `874881e3...`. A Windows checkout with CRLF line endings hashes differently, so hash the committed bytes, not the working copy. |
| `docs/lab/research-review-audit/rev04-x8-disclosure.md` | 3 | Pass. Each X8 count carries a label that says how it can be checked, and the counts that came from the lost files are marked as not re-checkable. |
| `docs/lab/paper/ledger.json`, done items RP-094, RP-105 and RP-132 | 2 | Fail until the prepared text fixes are applied: RP-094 is still titled "same", RP-105 quotes replaced wording and RP-132 keeps a denied claim. The fixes are in `docs/lab/idea-inventory/ledger-updates/apply.py`. |
| `docs/lab/paper/deviations.md`, items 64 and 65 | 5 | Pass. Each item has its own number and date, and later corrections are appended as dated addenda. Items 66 to 72 were written on main and reach this branch at the next merge (rule 9). |
| `docs/lab/research-review-audit/agents-1210b/b26-method10-text-fixes.md` with `t1-report.md` | 1 and 7 | Pass. The wrong T1 interval is corrected by a dated note that keeps the old value readable, and the recalculation is committed beside it. |

<a id="rp-388"></a>

### Register and screening conventions

*[Merge marker: same as the branch note in section 0; the line is kept as written.]*
Files named here that are missing from this branch (working notes, findings, finished specs) are on branch `research/paper`.

Owner of this file: research (RP-388, RP-591, RP-385; written 2026-12-12 under `specs/rp-723-ledger-hygiene`).
It says how to write the literature records so that a tool can read them: the claim records
(`docs/lab/paper/evidence/literature/C*.json`), the per-claim screening files, and the review files. The registers
built from them (`sources.csv`, `sources.json`, `SOURCES.md`, `screening.csv`, `claim-evidence-matrix.csv`,
`redteam-register.json` and `.md`, `validation-report.md`) are generated: never edit them by hand; fix the claim
record or the review file and rebuild. Changes to the builder are engineering asks (listed in
`specs/rp-723-ledger-hygiene/status.md`).

These conventions apply from 2026-12-12 to new and edited rows. Old rows stay as written until a dated clean-up
item edits them, and the builder only warns about old rows.

#### 1. One key per work

- Each work has exactly one `work_key` across all claims. Use the first form on this list that exists: DOI
  (`doi:...`, lower case), then arXiv id (`arxiv:NNNN.NNNNN`, no version), then ACL Anthology id (`acl:...`).
- An arXiv paper that also has an arXiv DOI (`doi:10.48550/arxiv...`) uses the `arxiv:` key, never the DOI.
- Before adding a work to a claim, look it up in `sources.csv` by title; if it is there, reuse that key.
- Examples found by review (RP-591 finding i22313): Atil 2024 appears as `arxiv:2408.04667` and
  `doi:10.48550/arxiv.2408.04667`; ChatMusician as `acl:2024.findings-acl.373` and its DOI. Each should have one key.

#### 2. One contrary entry per work per scope

- A work is listed at most once as contrary in one scope (a claim, or one reason). If it argues against two points,
  give one entry with both points in its text.
- Examples found by review (RP-388 finding i41802): groupware twice in C07-R3, Transaction Concept twice in C07,
  Pop Music Transformer in C16-R1, MuseGAN in C16-R2, Expressive Performance three times in C16-R3.

#### 3. review_status codes

`review_status` on a contrary or red-team entry is one of four codes, written exactly:

| Code | Meaning |
|---|---|
| `reviewed` | An independent reviewer read the work and the entry was kept as written. |
| `accepted-as-contrary` | The reviewer agreed it argues against the claim; the claim's answer is recorded. |
| `awaiting-re-review` | The entry changed after its review; it needs another read. |
| `unreviewed` | No reviewer has read it yet. |

Any explanation goes in a separate `review_note` field, never in the code. Reports show the code and the note in
full; they do not cut text at 80 characters (RP-388 finding i7658).

On 2026-12-12 the older long texts were moved into `review_note` word for word (one link in C05 already had a note, so its
older text is in `review_history`). The code was taken from the opening words of the old text. An old text such as
"reviewed: contrary, accurate" therefore became `reviewed`, not `accepted-as-contrary`; read the note for the difference.
Whether a link counts is in `counted` and the review files, never in this code.

#### 4. Answer codes for red-team findings

Every red-team finding gets one answer code. The code describes the change the finding caused, whenever that change
was made.

| Code | Meaning | Example |
|---|---|---|
| `a` | Answered with no change to the claim: a rebuttal backed by checked evidence, or a reasoned refusal (for example, a suggested work was not merged because it could not be verified). | "The cited study measures X, not Y; see locator." |
| `b` | The claim was narrowed or reworded. | "Holds for MIDI only" added. |
| `c` | The point was conceded: stated as a limitation, or the suggested evidence was checked and merged. | A missed supporting study merged as a counted link. |
| `d` | The reason or claim was dropped or replaced. | Reason R3 replaced. |

Two cases that were coded differently before (RP-591 finding i22341, from the C10 review of the fourth review pass):

- "Already fixed in an earlier pass": use the code of that earlier fix (usually `b`) and name its commit. Not `a`.
- "Unverified lead not merged": `a` (a reasoned refusal). It is not a concession (`c`) and not a narrowing (`b`).

#### 5. Screening reversals: the `supersedes` link

- A screening decision is never edited in place. A reversal (deferred then read, wrong arXiv key, an exclusion
  undone) is a new row whose `supersedes` field names the earlier row by `work_key`, `stage` and its earlier
  `decision`, and whose `reason` starts with what changed (RP-388 finding i41903).
- Text form (2026-12-12): `<work key> <stage> <decision>`, with one space between the parts. It is read from the right: the last
  word is the decision, the word before it the stage, and everything before that the work key, because a key may hold
  spaces (one row in `screening.csv` does). The named row must be earlier in the file, for the same work key and the same
  `claim_reason`, and its decision must differ from the new one.
- The builder keeps both rows in the history and counts only the newest row of each chain.

#### 6. Directness

- Each counted link has one directness value, `direct` or `indirect`, written in the claim record. The matrix is built
  from the claim record and must agree with it. A disagreement means the matrix is stale: rebuild it, do not edit it
  (RP-388 finding i41904: Theme Transformer is direct in `C02.json` and indirect in the matrix).

#### 7. The project's own experiments are internal evidence, not literature

- MidiGenesis experiments (X1 to X8, later experiment entries, engineering measurements) are never entered as
  literature works. They go in a separate `internal_evidence` list in the claim record, keyed `midigenesis:<entry>`
  (for example `midigenesis:x7`), with the manuscript section and the committed result file.
- Internal evidence is excluded from literature counts, from `sources.csv`, `sources.json` and `SOURCES.md`, from the
  bibliography, from contrary lists and from red-team contrary tallies. The paper cites it as the project's own
  result, with its exploratory status.
- Case of record (RP-385): "paper x7 (repository experiment, not literature)" was a contrary work for C14-R1. On
  2026-12-22 it moved to `internal_evidence` in `C14.json` and the registers were rebuilt. The builder and the
  integrator do not read that list, so the entry is in no register and no count. A check that refuses such an entry
  in a contrary list is still an engineering ask (MG-3446).

#### 8. What the builder and the validation report must show

The builder warns, and the validation report lists, each of these. Writing the checks is engineering work.

1. A work key used in more than one form across claims (section 1).
2. A work listed more than once as contrary in one scope (section 2).
3. A `review_status` outside the four codes (section 3), and a red-team finding with no answer code or a code outside
   a to d (section 4).
4. A screening reversal without a `supersedes` link, or a link to a row that does not exist (section 5).
5. A directness value that differs between claim record and matrix (section 6).
6. Internal evidence entered as a literature work (section 7).
7. A link that counted at the previous build and does not count now, with the reason (RP-591 finding i22323: seven
   links moved to a new revision without `source_url` and silently stopped counting).
8. Each `supports` link that is not counted, with the reason (RP-388 finding i42412: matrix row C01-R2,
   `arxiv:2609.23742`, has an empty bibkey).
9. A `verdict_proposed` that was not applied: the report lists it as "proposed, not applied" until the integrator acts
   on it (RP-591 finding i22513: a proposed downgrade of Tam to partial had no effect until restated).
10. The count of links without any review, which should be 0 (rev09 proposal). At 130dbf97c the report shows 10.

#### 9. Wording proposals from reviewers

A reviewer's proposed edit is applied only after two checks (RP-591 finding i22503):

1. The text to be replaced exists, word for word, in the target file.
2. Every count in the new wording is recounted from the source table, and the recount is written beside the proposal.

Example: a reviewer proposed "five of six listed pairs"; the source table had six differing pairs of seven, and the
wrong count spread to eight places before it was caught.

#### 10. Two fields on every link record (RP-279)

- `music_domain` is `true` or `false`, never empty and never text. `true` means the work studies music. Checked on
  2026-12-12: all 501 link records have it. Of the 535 contrary entries 141 lack it; they are older entries, get it when
  edited, and no count uses it.
- `text_method` says how the text was read when the archived copy is not a PDF: `xml_text`, `markdown_text`,
  `html_text` or `docx_text`. A record without the field was read from a PDF. The full re-read of 2026-12-04
  recorded the method for each of its 373 links (`../archive/reread-audit/reread-C*.json`), but the claim records do
  not carry it yet. The values to add, from that re-read:

| Reason | Work | Archived copy | `text_method` |
|---|---|---|---|
| C03-R2 | doi:10.3389/fpsyg.2023.1158172 (Agres et al.) | .xml | `xml_text` |
| C07-R1, C07-R2, C07-R4 | doi:10.1016/j.softx.2026.103158 | .md | `markdown_text` |
| C10-R3 | doi:10.1109/proc.1975.9939 | .html | `html_text` |
| C13-R4, C14-R4 | doi:10.1136/bmj.b2393 | .xml | `xml_text` |
| C19-R4 | doi:10.31234/osf.io/wtd8n | .docx | `docx_text` |
| C20-R1 | doi:10.1007/s10664-021-09961-9 | .xml | `xml_text` |
| C20-R3 | doi:10.1073/pnas.2304862120 (not in that re-read; from the file type of its archived copy) | .xml | `xml_text` |

<a id="rp-723"></a>

### Research ledger: schema, writing rules and checks

*[Merge marker: same as the branch note in section 0; the line is kept as written.]*
Files named here that are missing from this branch (working notes, findings, finished specs) are on branch `research/paper`.

Owner of this file: research (RP-723, RP-591; written 2026-12-12 under `specs/rp-723-ledger-hygiene`).
It describes `docs/lab/paper/ledger.json` as it is, the rules for writing it, a proposed next version and the checks
a tool should run. It changes no ledger record. Counts below were read at commit 130dbf97c.

#### 1. What the file is

The research ledger lists every research item (`RP-NNN`): its question, what counts as done, its status and its
evidence. It is separate from the engineering ledger (`.autonomy/ledger.json`, `MG-NNN`, written with `mg_ledger`).
Research never writes MG ids or engineering status. No tool or test reads the research ledger today (b16 section
1.1), so the rules below are kept by the writer and by the checklist until the check in section 5 exists.

#### 2. Top-level keys

| Key | Meaning |
|---|---|
| `schema` | Always `midigenesis.paper.ledger.v1` for this version. |
| `scope` | One line: computational only, no participant research. |
| `baseline` | The full commit the paper's baseline was pinned at. |
| `baseline_note` | Why that commit was chosen and what changed before it. |
| `current` | The item being worked on, or null. |
| `next_action` | One paragraph: the next step of the open work. |
| `features` | The list of items (771 at 130dbf97c). |
| `history` | Dated events, oldest first. Each is `{date, event}` or `{date, event, feature}`; one early entry is a plain dated string and is kept as written. |
| `split` | `note` (how the 2026-12-12 split was made) and `src` (the dictionary that decodes finding locators; key `@a` is the legend). |

#### 3. Item keys

Every item has `id`, `title`, `acceptance`, `status` and `evidence`. The other keys depend on when the item was made.

| Key | Present on | Meaning |
|---|---|---|
| `id` | all | `RP-` and a number. Unique; never reused. |
| `title` | all | Full title in words, never "same" or a cut-off sentence (rule W2). |
| `acceptance` | all | What must be true, in files, for the item to be done. |
| `status` | all | One of the status words in section 4. |
| `evidence` | all | List of committed file paths (with line numbers where useful) that show the acceptance is met. Empty while pending. |
| `outcome` | items decided since 2026-12-12 | One line: what the work found, or why the item is still open or blocked. |
| `kind` | most | What sort of work: research, evidence, research-result, argument, redteam, engineering-support, analysis, audit, review, cleanup, experiment, writing, paper. |
| `priority` | most | P0 to P3 (one older item says "high"; read it as P1). |
| `parent` | split items | The older item whose findings this item took over. |
| `question` | split items | The question the item answers. |
| `action` | split items | `rule` (write a rule), `study` (measure something), `mg` (hand to engineering), `decide` (needs an owner ruling). |
| `rev` | split items | The commit at which the finding locators were read. |
| `findings` | split items | List of finding triples (section 6). |
| `spec` | older items | The item's `specs/rp-*` folder. |
| `progress` | older items | Free-text progress. Must be cleared or closed when the item is done (rule W1). |
| `blockers` | older items | What stops the item; kept as history after it closes. |
| `blockers_history` | one item | Earlier blockers kept for the record. |
| `baseline` | evidence items | Link counts before the work: `{verified, direct}`. |
| `description` | some older items | Longer statement of the item. |
| `findings_table`, `findings_rows` | 80 items | Path of a findings table on `research/paper` and its row count. |
| `superseded_by` | superseded items | Where the work went. |
| `note` | one item | Free note. |

A new key needs a line in this table in the same commit.

#### 4. Status words

Only these words are used: `pending`, `in_progress`, `done`, `superseded`. ("blocked" appears in old history text;
it is no longer a status. A blocked item stays `pending` and names its blocker.)

- `done` means every part of the acceptance line is met by committed files named in `evidence`. An item that waits on
  an owner ruling, engineering code or a ledger edit is not done.
- `superseded` needs `superseded_by`.

#### 5. Writing rules

*[Merge marker D10: same as RP-485.2 (done items read as done). Its own wording, and its Why and From where it has them, are kept below.]*
- **W1** A done item reads as done: no open progress text, counts that match its closing review, full title (RP-485
  finding i41760).
- **W2** Titles are full sentences or phrases about the item, not "same" and not a cut-off claim text (RP-591 findings
  i22263, i22279).
- **W3** When a claim is reworded or denied, the titles and acceptance lines that quote it are updated in the same
  commit, or a dated note says the old wording is historical (RP-591 findings i22274, i22279).
- **W4** An acceptance line must test something: a count, a file, a named check. "Raise to 3 links (target 3) when it
  is already 3" tests nothing (RP-591 finding i22263).
*[Merge marker D11: same as RP-485.7 (verification reports and evidence are committed, not in a scratchpad). Its own wording, and its Why and From where it has them, are kept below.]*
- **W5** Evidence paths are committed files. Never a scratchpad (RP-485 finding i41336).
- **W6** Corrections follow `docs/lab/paper/rules/RP-485-record-correction.md`.
- **W7** One writer at a time; changes from other branches arrive as listed line edits and are applied by the
  coordinator (as the 2026-12-12 ledger updates were).

#### 6. Finding triples

Each finding is `[aliases, locators, claim]`. Aliases and locators are lists joined with `|` and paired by position
(the first alias goes with the first locator). A locator is `<src key>:<lines>`; the src key is looked up in
`split.src` to get the file, read at the item's `rev`. The full legend is `split.src["@a"]`. Findings are never
rewritten after the split; a finding found wrong gets a dated correction (rule W6).

#### 7. Proposed next version (v2; not in force)

This is research's proposal (b16 option C). It applies only after the owner rules (section 9) and only to new items;
v1 items stay as written.

- `schema`: `midigenesis.paper.ledger.v2`.
- `status`: the four words above, checked.
- `spec_commit`: the commit at which the item's spec folder can be read (folders may live only on a branch).
- `closed_by`: `{commit, files: [{path, sha256}]}`, written when the item is done; the sha256 is of the file bytes as
  committed (not the Git blob id).
- `links`: list of `{mg: "MG-NNNN", relation: "handed-off" | "depends-on" | "verifies"}`.
- On the engineering side, an MG entry that came from research carries one note line of the form `source: RP-NNN`.

#### 8. Checks a tool should run (read-only)

Each check reads the ledger and the repository and changes nothing. Each must fail on the planted bad copy named.
Writing the tool is engineering work (asks in `specs/rp-723-ledger-hygiene/status.md`).

| Check | Fails when | Planted bad copy |
|---|---|---|
| C1 File reads as JSON with the top-level keys of section 2 | parse error or missing key | file cut short by one brace |
| C2 Ids unique and of the form RP plus a number | a repeated or malformed id | RP-385 copied twice |
| C3 Status is one of the four words | any other word | one item with `blocked` |
| C4 Every key is listed in section 3 | an unknown key | one item with `stauts` |
| C5 Done items have evidence, no open progress and a full title | empty evidence, "same" title | RP-094 as it is today |
| C6 Evidence paths exist at the ledger's commit | missing path or scratchpad | RP-164 as it is today |
| C7 Superseded items name `superseded_by`; parents named in `parent` exist | dangling name | parent RP-9999 |
| C8 Finding locators decode with `split.src` | unknown src key | locator `s99999:1` |
| C9 (v2) `closed_by` files match their sha256; `spec_commit` exists; linked MG ids exist | any mismatch | one byte changed in a closed file |
| C10 (engineering ledger) `source: RP-NNN` notes are well formed and name an existing RP id | malformed or unknown id | `source RP-12` |

#### 9. Open owner decision (RP-723)

Not ruled. Decide card 5 (`docs/lab/idea-inventory/owner-packet/decide.md`) asks: should research keep its own
ledger, where should it live, and what checks it?

- A (research's recommendation): separate RP ledger, all eight Spec Kit skills for RP items, the file moves to
  `.autonomy/research-ledger.json` after the cycle-8 engineering work merges, one read-only check (section 8) plus the
  `source: RP-NNN` lint.

> Merge note K3 (research lead ruling 2026-12-16): the words "all eight Spec Kit skills for RP items" in option A are superseded in part by owner decision 97 (2026-12-14, CLAUDE.md at origin/main f17955914 lines 6-7 and 394-397): a short Spec Kit spec only for substantial or risky changes, "without eight mandatory skills" for routine work. The rest of option A and the open ruling are kept as written.

- B: one shared ledger with two id spaces.
- C: keep it as it is, with no check.

Until the owner rules, the file stays at `docs/lab/paper/ledger.json` and v1 applies. A lighter Spec Kit profile for
doc-only work would need its own owner amendment (RP-723 finding i43955). Retiring spec folders already has an owner
rule (CLAUDE.md, Spec Kit section: only after X06 and an explicit amendment, readers first, in signed waves); this
file adds nothing to it.

> Merge note K3 (research lead ruling 2026-12-16): the sentence on retiring spec folders above is superseded for current work by owner decision 97 (2026-12-14), recorded in CLAUDE.md at origin/main f17955914 lines 394-397 (Spec Kit section, added in commit 26e10115a): retire passed and explicitly superseded spec folders after X06 in two or three ordinary commits grouped by reader, with no 100-folder limit, separate signatures, extra gates or tags. The old text is kept as the earlier rule.


#### 10. Fixed items for every research Spec Kit checklist

Copy these nine items into each research checklist and tick them before analyze (RP-723 finding i10519, from b16
section 3.3):

1. The frozen and registered files the task could touch are listed, with sha256, and the plan says they stay unchanged.
2. Outcome-blind: rules fixed and hashed before outcomes are read, or "not applicable" with a reason.
*[Merge marker D6: same as RP-240.17 (holdout sealed; development prompts only). Its own wording, and its Why and From where it has them, are kept below.]*
3. Holdout: no holdout path is read, and every search under `out/` or the repository root leaves it out first.
4. Sources are primary; each has source, claim and limitation; quotes stay short.
*[Merge marker D5: same as RP-240.16 (no human listening evidence). Its own wording, and its Why and From where it has them, are kept below.]*
5. No made-up listening or human evidence; one listener is reported as one listener.
*[Merge marker D4: same as RP-239.12 (owner ruling and cap before a model arm). Its own wording, and its Why and From where it has them, are kept below.]*
6. No paid call, or the owner's cap and key are named.
7. Every number says whether it is exploratory or confirmatory.
8. The evidence file for each requirement is named, with the commit that will hold it.
9. Hand-offs to engineering name the proposed change and its acceptance test; research writes no MG id itself.

<a id="checklists"></a>
## 5. Checklist index

The checklists stay in their sections. Use the one for the kind of work, plus section 1 for any comparison study.

- 1 Study design: [RP-413](#rp-413)
- 2.1 Roles versus one agent: [RP-239](#rp-239)
- 2.2 Plan versus direct notes: [RP-240](#rp-240)
- 2.3 Repair and sound checks: [RP-241](#rp-241)
- 2.4 Tool grounding: [RP-242](#rp-242)
- 2.5 Copy screening and licences: [RP-245](#rp-245)
- 3.1 Citing measured results: [RP-251](#rp-251)
- 3.2 Claim and test-count wording (no checklist; rules only): [RP-492](#rp-492)
- 4.1 Record correction: [RP-485](#rp-485)
- 4.2 Register conventions (section 8 lists the builder checks): [RP-388](#rp-388)
- 4.3 Ledger schema (section 10: the nine fixed items for every research checklist): [RP-723](#rp-723)
