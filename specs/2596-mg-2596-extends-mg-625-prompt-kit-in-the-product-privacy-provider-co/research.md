# Research: MG-2596

- **Decision**: verdict rules: off -> honoured when the breakdown is reported with 0 reasoning tokens, ignored when above 0;
  low/medium/high -> honoured when reported above 0; every other case unknown. **Rationale**: the only runtime signal the
  local server gives without another request (MG-1293 reasoningReported, reasoningTokens). An effort level cannot be shown
  ignored from token counts. **Alternatives**: probing the server (an extra request, refused by the offline/no-extra-call
  rules); reading reasoning_content (the reasoning text is never parsed, MG-178).
- **Decision**: optional field, not a required one. **Rationale**: keeps every record without a setting byte-identical and
  format 2 unchanged. **Alternatives**: a required field with null (changes every record, rejected).
- **Decision**: session audit only, not the audit export. **Rationale**: keeps the CLI catalogue and export schema unchanged.
