# Rules: citing measured results (X1-X8 and later experiments)

Applies to any paper text, argument node, ledger item or brief that quotes a measured experiment result.

1. Quote every count with its denominator (80 of 80, 21 of 44), never a bare percentage or "all".
   Why: the denominator is what lets a reader judge the strength of the result.
   From: RP-495, RP-496, RP-500.
2. Name what was not tested next to what was (concurrency, crash, false refusals, other machines).
   Why: a clean count over a narrow test reads as a general claim without its limit.
   From: RP-495, RP-500.
3. Say which measure a number belongs to when one experiment reports several (velocity vs notes per bar; shuffle drop vs invariance).
   Why: short summaries attached 0 of 6 and 24 of 24 to the wrong measure.
   From: RP-498, RP-499.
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

## Checklist items

- Does every quoted count give its denominator?
- Does the text name the cases the experiment did not test?
- Is each number labelled with the measure it belongs to?
- Is a random or null reference given beside any selection or ranking result?
- Are the fixed settings (weights, build, seed, levels) stated?
- Is each cited deviation about the same experiment?
- Does each number point to a recorded match against a hashed result file?

## Prompt guidance

- When briefing an agent to summarise a result, ask for "count of denominator, measure name, untested cases" in that order.
- Tell summarising agents not to merge two measures of one experiment into one sentence.
