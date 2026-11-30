# Research: MG-281 Critic-guided evolution

## Existing scope

- MG-277 mutation catalog (`applyMutation`, families motif/rhythm/harmony/arrangement/expression, locks honoured, transactional).
- MG-272 metric localization (`localizeMetric`: bar/track/phrase slices, flagged slices with confidence).
- MG-280 local refinement (hill climbing over a region); MG-281 reuses the acceptance rule but draws targets from a critique.
- Orchestration roles (MG-203..) produce critiques with provenance; the AI layer performs provider calls. Neither is changed; this feature takes critique as JSON data.

## Decisions

- **Critique as data, not a call.** Decision: parse a versioned JSON critique. Rationale: keeps mg_core offline; a real Claude critique enters through the owner-enabled provider path and is labelled `model`. Alternative: call the provider from evolution — rejected (network-free core, consent boundary).
- **Budget unit = proposals.** Rationale: both arms then have identical cost regardless of refusals. Alternative: count fitness evaluations only — rejected because a refusing arm would get extra draws.
- **Acceptance = strict improvement (hill climbing).** Rationale: same rule in both arms isolates the effect of target choice. Alternative: annealing — reserved for MG-280 users.
- **Offline critic from metric localization.** Rationale: deterministic, explainable, no taste claim.
- **No significance test** in the synthetic ablation; MG-145 preregistered statistics apply to owner-run studies only.

## Sources (register)

- S049 Biles, GenJam — interactive/critic-driven evolution of musical material (informs MG-281).
- S050 Miranda & Biles (eds.), Evolutionary Computer Music — fitness design in musical evolution.
- S063 Sturm et al., research that matters for music creation — caution against equating metric gains with musical value.
- S062 narrative tension composition (localized tension-driven targets; informs MG-281).

No new sources were added. Implementation is original.
