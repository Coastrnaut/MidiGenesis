# Research: MG-2040

## R1 Which notes-only rule

- Decision: `keyVerdictNotesOnly` (MG-1054), pass only on status "met".
- Rationale: it is the shared rule of the adherence instrument and findings; one rule everywhere. It already refuses
  ties, third-poor estimates and undefined estimates.
- Alternatives: comparing the raw `estimateKey` tonic and family (the old shown estimate) was rejected because it would
  pass tied or third-poor estimates and differ from the instrument.

## R2 Actual text

- Decision: `<estimated> (estimated from the notes; declared <declared>, not used)`; when the song declares no key the
  declared part is left out. Ambiguous: `<realisedText> (estimated from the notes: <reason>; ...)`. Not estimable:
  `not run: the key cannot be estimated (...)`, with the declared key appended as not used.
- Rationale: estimated key first (FR-003); declared key visible but clearly unused (FR-002).

## R3 Callers

- Decision: callers are `briefAdherenceJson` (MCP `evaluate.adherence`, `studio adherence`), the adherence instrument
  (only tempo and meter items, no key), `hybrid_run_lib` (test tooling score only). No CHART or registry path reads it.
- Rationale: checked with a repository search for `promptAdherence`.
