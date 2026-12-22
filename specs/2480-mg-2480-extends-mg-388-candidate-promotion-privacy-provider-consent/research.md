# Research: MG-2480

- Decision: derive rows from the request content, not from the policy. Rationale: the policy says what may be shared;
  the request is what is shared (a private region and an empty selection both change it). Alternative: rows from
  PrivacyPolicy (MG-591 does that for the summary statement; it cannot show counts).
- Decision: two readers, one per request format. Rationale: the summary is plain text and the scoped context JSON; both
  are product formats and stay unchanged. Alternative: change the summary to JSON (would move goldens).
- Decision: AC-2 is proved on the existing report and decision. Rationale: MG-690 keeps conflicts with reasons in the
  staged report and the refusal writes nothing; MG-388 records the lineage. Storing answered conflicts' reasons in the
  decision is an open point (no acceptance asks for it).
