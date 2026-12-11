# w4-s10 missing and partly done ideas (C12.json, pin f91f77541)

## Spend and output caps
- R-IDEA-21001 (missing): per-role output caps are fixed defaults, not derived from measured reply lengths; a cap set below the natural length cuts off charged work, one set far above over-reserves.
- R-IDEA-21003 (partly done): the preflight is now labelled an estimate and checked against recorded usage, but the input bound is still the (chars+1)/2 heuristic, which can misjudge billed tokens by script.

## Per-role shares
- R-IDEA-21004 (partly done): the whole-plan precheck exists in the budget library with a test, but no coordinator or GUI path calls it, so roles are still checked call by call and can run out mid-plan.
- R-IDEA-21005 (missing): fixed shares are not compared with adaptive or work-conserving allocation under one global cap; the literature suggests fixed splits waste budget a busy role could use.

## Uncertain dispatch
- R-IDEA-21009 (missing): keyed automatic resend would be safe where a provider offers idempotency keys; today no-resend is the only policy (correct while the provider documents no key).

## Completeness of musical output
- R-IDEA-21010 (partly done): the requested-form check (missing sections, bars, tempo, roles) exists in the analysis library and the studio CLI, but the shipped plan-approval path still relies on structural MGL checks and the person's approval.

## Research process
- R-IDEA-21013 (partly done): the project's own screening file logs selected works only; only the red-team trail records screened counts, so the base rate is not auditable from the scout screening.
- R-IDEA-21014 (missing): deferred leads (Demers 1989, Sun 2026, IdempotencyBench, alert-fatigue works) are unread.
