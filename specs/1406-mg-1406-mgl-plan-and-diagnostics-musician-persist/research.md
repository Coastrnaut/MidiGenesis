# Research: MG-1406

## R1 - What an "attempt" is
- Decision: one realisation of the reviewed plan at one seed. The plan request stays one request.
- Rationale: several provider requests would cost money and meet the no-resend rules; the seed is the variable the ledger's tie rule names.
- Alternatives: N provider plan requests (spend, consent per request, uncertain-delivery rules).

## R2 - Which compile
- Decision: `orch::wb::loadPlan(text, seed, &draftScore)`, the loader `ws::compilePlan` uses, so the scored song is the committed song (SC-003).
- Alternatives: `mgl::compile` without the base (may differ in kept locks or project data).

## R3 - Which score
- Decision: `analysis::compositeScore(analysis::computeMetrics(score), profile)` with the profile from `chooseCompositeProfile(score, nullopt)` and `weightProfileFor`, as `studio analyze --composite` does (MG-895).
- Alternatives: the loop order of `studio auto --arm best-of-n` (not a composite; the ledger names the composite).

## R4 - Where the rule lives
- Decision: `studio::bestAttempt(const std::vector<Attempt>&)` in a small CLI source file; the command and the test call it.
- Rationale: the tie and failure rules can be tested with planted values, independent of what scores real songs get.
