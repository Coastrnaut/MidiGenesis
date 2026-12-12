# Rules: plan-then-compile versus direct notes, plan format and edit format (RP-240)

Applies to any experiment, feature or claim that compares the typed plan route (MGL plan compiled by engines) with an
LLM writing notes directly, with other plan formats, or with other ways of revising a song.

1. Compare the plan route with a direct-notes arm before claiming the plan layer helps.
   Why: no recorded run has a direct-notes arm; the plan advantage is untested here.
   From: RP-333 (14 rows)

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

9. Update paper text that says "untested" as soon as a recorded run tests it, and keep its limits.
   Why: the full-versus-flat plan contrast was recorded and the paper still calls it untested.
   From: rows 11, 12, 32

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

15. Get an owner ruling before any LLM arm runs, local or paid, and state its cost first.
    Why: provider arms need an approved cap; local arms still need the owner's ruling for this record.
    From: RP-333, RP-334, RP-335

16. Do not plan a human listener or corrector; measure the machine-checkable part instead.
    Why: there is no participant study in this project.
    From: rows 20, 21

17. Use development prompts only; never holdout or study briefs.
    Why: the holdout must stay sealed until its own runs.
    From: RP-333 design

18. Test that editing one plan cell leaves other cells' notes unchanged before claiming plan-level locality.
    Why: cell locality follows from per-cell random streams but is untested; renaming changes notes.
    From: row 38

## Checklist items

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

## Prompt guidance

- In a direct-notes arm, ask the model for note statements only and refuse engine statements; say so in the prompt.
- Give every arm the same brief text and the same diagnostics on repair turns; do not add hints to one arm.
- In revision prompts, name the target track and bars, and ask the model to change nothing outside them.
- In draft-then-encode arms, keep the free draft and the encoding as two separate calls, both counted in the budget.
