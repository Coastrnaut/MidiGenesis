# Research: MG-705

## R1 Power by simulation calling the package test
- Decision: the Wilcoxon critical W+ comes from the package test by bisection; replicates compare W+ (package ranking)
  with it; tied/zero replicates call the test directly.
- Rationale: the package test is exact up to 300 pairs and costs O(n x n^2) per call; 10,000 calls per power figure
  would take minutes. Without ties p depends on (n, W+) only, so the critical value from the package is equivalent.
- Alternatives: call the test per replicate (too slow); a second exact distribution in the power code (forbidden).

## R2 Sign test
- Decision: the exact McNemar test on positive vs negative counts is the sign test (Dixon and Mood 1946); reuse it.

## R3 Effect metric
- Decision: standardised paired shift d with Phi(d) as the probability of a positive difference (clarification Q2).

## R4 Design analysis
- Decision: Gelman and Carlin (2014) power, type S and type M for a two-sided z test, closed form via truncated-normal
  means; reference by Simpson integration.

## R5 References
- Decision: a separate generator script with independent code paths; Newcombe 1998 Table I as the published case.
- Rationale: "never typed in by hand" (R6-002 rule); regeneration is byte-checked.

## R6 Freeze gate scope
- Decision: only entries being frozen for the first time; designs the calculator cannot read are `not_sized` and not
  refused.
- Rationale: freezing is add-only; refusing unreadable designs would block census and binomial entries the calculator
  does not cover. Limitation recorded.
