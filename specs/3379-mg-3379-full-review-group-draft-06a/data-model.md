# Data Model: MG-3379

- **MetricDetail**: id; value (number, or null when unknown); status (`measured` or `unknown`); reason (code or null);
  explanation; eligible (integer, or null with reason `not_counted`); legacy_value (the four MG-3527 metrics, when unknown);
  definition (registry formula); source (registry source); melody_source (melody metrics: {kind: lead, theme, fallback or none;
  tracks}).
- **KeyEvidence**: status (`defined` or `undefined`); key (tonic and mode, or null); score; margin; reason (`empty`,
  `flat_distribution` or null); evidence `notes_only`.
- **SongDetail (`detail` object)**: metrics (registry order), key_evidence, defaulted (a sorted subset of `key` and `tempo`).
- **Overlap block (screen)**: status (`measured` or `unknown`), reason (`no_reference` or null), eligible_sources (integer).

Rules: eligible 0 means unknown. A known value of 0 with eligible above 0 is measured. Reason codes are lowercase, with words
joined by underscores.
