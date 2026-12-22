# Research: MG-2481

- Decision: the delta is MG-383's `diffEnvelopes(base, candidate).notes` (stable note ids; a start or track change is one move). Rationale: the product's one note comparison. Alternative: a new diff - duplicate logic.
- Decision: "already promoted" = any event of kind `candidate.promoted` with subject = the candidate version id; the alternative is read from its payload "branch". Rationale: MG-388 writes exactly that record. Alternative: scanning branches' forkedFrom - also matches branches made from the version by hand.
- Decision: name taken uses ASCII case-insensitive comparison over all branches, as promoteCandidate does. Rationale: same refusal the promotion would give.
- Decision: lineage later edits walk the alternative's head along first parents to the candidate; per note the newest version whose diff with its parent touches the note is credited. Rationale: clarification 2.
- Decision: the planted faults live in the check program (hash-only preview; all-candidate lineage), the product has no switch.
