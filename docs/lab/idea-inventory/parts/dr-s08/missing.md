# dr-s08 missing and partly-done ideas (reread-C03..C08, pin f91f77541)

## Constraint reporting during generation
- R-IDEA-40804 (missing): label each engine rule hard or soft and count soft-rule violations per render. Only hard-constraint checking is planned (MG-1148); the hard/soft report sits in OPP-01, never scheduled.
- R-IDEA-40805 (missing): report brief adherence by the number of simultaneous constraints k, so arms are compared at equal k. Merged into OPP-16 and never scheduled.
- R-IDEA-40806 (partly done): MG-667 measures seed variance, but compare reports do not mark differences inside the seed spread as inconclusive (OPP-25).

## Role and critic trust
- R-IDEA-40811 (partly done): re-check gates exist (MG-674, MG-678), but nothing yet accepts a critique-driven revision only when the analyzer confirms the issue (OPP-04).
- R-IDEA-40815 (partly done): role 'done' or diagnostic claims are not tied to a measurement in the same turn, and unmeasured claims are not logged (OPP-04).
- R-IDEA-40816 (partly done): structured fixes (MG-750) and located repair (MG-682) exist, but diagnostics do not always give observed versus expected values at a location, and there are no minimal conflict sets (OPP-01).
- R-IDEA-40803 (missing): no budget-matched single-agent arm that follows the same role partition (RQ04), so the benefit of roles cannot be measured.

## Export fidelity
- R-IDEA-40832 (missing): roundtrip diffs do not split identical, changed and desynchronised notes or re-anchor at each bar. Merged into OPP-18 and never scheduled.

## Paper citation tooling and evidence
- R-IDEA-40801 (missing): reread_audit.py matches any surname near a year, so co-authors in other reference entries and tool names show up as false matches in every audited claim.
- R-IDEA-40819 (missing): the same matcher cannot find mentions by name only (for example 'StruSpec'), so about a dozen C06 sentences had to be found by hand.
- R-IDEA-40828 (missing): SeraEdit's numbers were checked only against the author's R1 manuscript. The manuscript still lists the version-of-record check as future work, and no RP id covers it.
