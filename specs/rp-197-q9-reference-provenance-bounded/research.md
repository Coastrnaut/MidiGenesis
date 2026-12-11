# Research: RP-197 Q9 rule decisions

## D1. Base rule

- **Decision**: b98 part 4 §1 is the normative base (event representation, sliding mismatch rule, filter, thresholds,
  9a/9b/9c/9d); design v6.5 §5/§8 adds the GEN-free R and the bounded domain; b108 §Q9 adds the receipts.
- **Rationale**: b98 is the newest complete text; v6.5 is the design of record for H1.
- **Alternatives**: b85r6 §5.1 (older: monophonic top-pitch view and fixed 12-blocks; superseded by b98 §1.2-§1.3).

## D2. Departures from b98 listed in the rule

- **Decision**: (1) R excludes any reference produced by a frozen note-producing tool of either arm (v6.5 §8 M2;
  b98 §1.1 listed "the MG-060 reference as produced by the pinned build", which is engine output). (2) 9d covers the full
  finite parameter space or a declared bounded domain plus collision controls (v6.5 §5 M2), replacing b98's "seeded
  reproducible grid sample". (3) Threshold moves only upward (clarification).
- **Rationale**: closes b101 M2 / b103 §4.1 gap that 9c could fail only GEN.

## D3. Bounded domain

- **Decision**: per tool parameter: enum or boolean = every value; integer range with width <= 128 = every value;
  wider integer or real = the tool's own discretisation if it has one, else min, max, default and a declared grid of at
  least 16 evenly spaced points plus 16 seeded random points; seeds = a declared seed range of 32 seeds plus collision
  controls (an independent second seed range of 32 on which the collision count must also be 0). The cross product is
  enumerated where it is at most 100,000 combinations; otherwise a covering design (every pair of parameter values at
  least once) with the stated size. Q9R accepts the bound in writing.
- **Rationale**: finite where possible; a bound argued from the tool's own discretisation; no exhaustiveness claim.
- **Alternatives**: seeded grid sample only (b98, rejected as arm-unfair); exhaustive over seeds (impossible).

## D4. Case enumeration

- **Decision**: b108 says "b85r6's 13 cases + R7's 10". b85r6 §5.1 lists 7 planted positives, 3 near-misses and a
  common-pattern negative list (12 patterns); the case file enumerates each and records the totals it reaches, plus
  R7's 10 (b98 §1.8), r19-07's 3 Q9 cases and b108's 4 planted negatives, plus branch cases added to give every branch
  a pass and a fail.
- **Rationale**: per-case expected values need per-case rows.

## D5. Fallback

- **Decision**: two branches only, primary (Q9R PASS on Q9-1..Q9-3) or uniform fallback (owner's dated words); no
  default; registration blocked without one (clarification).

## D6. Hashing

- **Decision**: sha256 of the committed LF bytes of each file; recorded in status.md and the handoff note.
