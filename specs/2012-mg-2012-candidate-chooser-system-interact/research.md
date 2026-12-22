# Research

- Decision: fingerprint similarity (MG-687, Jaccard of note-line units, 4 steps, top voices). Rationale: the measure the
  batch near-duplicate report already uses, with its 0.8 default. Alternatives: note-patch distance (depends on the base).
- Decision: greedy in the given order. Rationale: deterministic and explains every left-out candidate by one kept member.
  Alternatives: maximum diverse subset (NP-hard; no explanation per candidate).
- Decision: "opens as draft" is checked by opening the candidate's branch: kind draft, head revision = the candidate
  revision, content hash = the record's.
