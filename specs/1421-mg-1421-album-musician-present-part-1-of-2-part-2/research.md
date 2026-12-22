# Research: MG-1421 part 1

## Sites beside the score
- Decision: one new function that applies the same comparisons as orderFailures, riseScore and archScore and records a site for every failure counted; a test asserts site count == score for every order of the test album under every profile.
- Rationale: the score functions stay byte-identical (MG-702 goldens), and the equality guards drift.
- Alternative: rewrite the score functions on top of sites (rejected: touches gated code paths).

## Next best order
- Decision: the first compared order (walk order of arcBaseline) with the lowest score above the chosen score.
- Rationale: deterministic and matches how MG-2673 picks the best order.

## Deciding site
- Decision: multiset difference over (rule, from id, to id); first site of the next best order with a higher count there than in the chosen order.
- Rationale: names a join that exists in the next order and not (as often) in the chosen order; always exists when the scores differ, because the score is the site count.

## Test album
- Decision: three songs with planned section ENERGY 0.2, 0.5 and 0.9 in album order low, high, middle under rise-v1, so the album order has one fall and the best order (rising) none.
