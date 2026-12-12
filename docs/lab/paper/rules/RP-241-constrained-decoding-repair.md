# Rules: constrained decoding, validation feedback and repair loops (RP-241)

These rules apply to any feature, experiment or prompt that compares how plans are made valid: constrained decoding,
validation after generation, repair turns, resampling, self-critique, critic text or guided search.

## Rules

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

13. Do not infer a comparative advantage from one arm's rate (for example 11 of 30).
    Why: a single-arm rate is descriptive; it has no comparison and no interval.
    From: RP-337; 2 rows

14. Test critic-guided search against random mutation with a paired significance test on real material.
    Why: on the synthetic fixture guided search lost on 5 of 8 seeds and no test was run.
    From: RP-338; 2 rows

15. Use objectives with a measured negative correlation in selection studies, and print the expected front size.
    Why: with five independent objectives about 8 of 10 candidates are non-dominated by chance.
    From: RP-338; row i41101

16. Match the evaluation budget across search methods and keep the scoring measure held out from the objective.
    Why: a search can raise its proxy while the held-out signal stays flat.
    From: RP-338; 2 rows

17. Report a not-estimable result as not estimable, with the reason, and imply no effect.
    Why: E29, E56 to E58 ran but had no data for the primary; a silent gap reads as a null.
    From: RP-337, RP-338; recorded RC1 results

18. Cite every MGL tally with its denominator and its source location.
    Why: counts without a denominator (for example "no unregistered codes") cannot be checked.
    From: RP-339; 3 rows

19. Only a sound check may accept a result or drive a loop: whatever it accepts really has the checked property. Name
    the check, say why it is sound, and keep its code and answers out of the reviser's reach. The reviser sees only the
    diagnostics.
    Why: retrying against an incomplete check keeps the wrong outputs that slip through it.
    From: RP-513; rows i20615, i20608, i21728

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

23. The reference-overlap screen, like any similarity screen, is never a revision target or a loop objective. It only
    flags a song for a person to look at.
    Why: it is not a sound check: a low score does not show that nothing was copied, and optimising it hides copying.
    From: RP-513; row i20605

## Checklist items

- Is every check that accepts a result named, sound, and out of the reviser's reach?
- Is the judge something other than the model that wrote or revised the plan?
- Does each guard state its coverage and its false-positive rate, or "not measured"?
- Is quality reported on a measure the loop did not optimise, and is no similarity screen used as a target?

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

## Prompt guidance

- In a repair turn, send the located diagnostic (code, place, hint) and the rejected excerpt; do not rely on a bare
  "rejected" verdict.
- Do not ask the model to critique its own plan in place of the validator; if self-critique is studied, give it the
  same call budget as a resample.
- Tell the model which engines, instruments and parameter names exist; unknown names caused 3 of the 7 failed cells
  that a grammar could have prevented.
