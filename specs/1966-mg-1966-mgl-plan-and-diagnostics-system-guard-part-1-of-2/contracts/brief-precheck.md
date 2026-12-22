# Contract: plan against brief (MG-1966 AC-4)

## `midigenesis mgl validate PLAN --brief BRIEF`
| Code | Severity | When |
|---|---|---|
| mgl.sem.brief_key_mismatch | error | brief and plan state keys that differ (tonic pc or mode family) |
| mgl.sem.brief_tempo_mismatch | error | first TEMPO differs from the brief tempo by more than 0.5 BPM |
| mgl.sem.brief_metre_mismatch | error | first METER differs from the brief meter |
| mgl.sem.brief_no_key / _no_tempo / _no_metre | note | the plan states the value, the brief does not |
Errors join the validation diagnostics and exit 5 (as MG-1959). MG-1959 genre/style codes unchanged.
All codes are in the diagnostic code registry (src/mgl/diagnostic_registry.cpp, group kBrief).

## AI song flow review
- New divergence field `key`, text "The plan proposes key C major; your brief's D minor is kept (choose the plan's value to use it)."
- `--accept-plan-value key` adopts it; the adoption event records the decision.
- A key nobody stated: the plan decides (MG-1280 amendment 001).
- No send, no resend, no consent change.
- Test: `ai.plan_brief_precheck` (planted reply, loopback mock only).
