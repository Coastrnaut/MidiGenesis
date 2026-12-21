# Research: MG-3438

- A Python emulation of the checker found 129 keyword problems in the schema (minimum 37, maximum 37, minLength 25,
  maxLength 25, oneOf 3, additionalProperties 2) and 90 optional parameters (limit 24); the C++ checker walks $ref at each
  use, so its counts are pinned from the real run.
- Decision: no checker change (it encodes the provider subset). No schema change (public contract, MGL validation and the
  cli.mgl_schema_drift golden). Proposed follow-up for the owner or research: a provider projection of the MGL schema
  (bounds moved into descriptions, oneOf to anyOf, the document split per statement so each call stays under 24 optional
  parameters), with validation after decoding by the full schema.
