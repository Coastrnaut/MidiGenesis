# Research: MG-1274

## R1 pass^k estimator
- Decision: per task C(c,k)/C(n,k) (the unbiased estimator of "k independent repeats all succeed" from n >= k
  repeats with c successes), averaged over tasks; pass@k = 1 - C(n-c,k)/C(n,k).
- Rationale: uses all repeats; equals the all-pass indicator when n = k; the standard pass^k definition for repeated
  agent trials and the standard unbiased pass@k estimator.
- Alternative: first k repeats only (discards data, depends on repeat order).

## R2 Where
- Decision: mg_evidence (C++), not Python (owner tooling rule; experiments' heavy logic lives in C++ commands).

## R3 Number format
- Decision: values rounded to 6 decimals (halves away from zero) and written with canonjson Form::Pretty; integers
  stay integers.

## R4 Binomials
- Decision: computed as products of ratios in double (n is small); C(a,k) = 0 when a < k.
