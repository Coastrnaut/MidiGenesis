# Research: MG-1445

- Decision: add a separate `asks` part rather than new items inside `prompt`/`structure`.
  Rationale: the existing items feed the MG-084/MG-271 scores (weights 2/1); adding unmeasured items there would change
  scores and existing readers. Alternatives: a `status` field on existing items (still leaves unmeasured asks with no
  home); rejected.
- Decision: free-text asks come from a new optional brief field `asks`.
  Rationale: a prompt word no rule reads cannot be found reliably; the mood words the prompt compiler already knows
  (ai.cpp list, e.g. "dreamy") are reported from the compiled prompt. Alternatives: tokenising the prompt for unknown
  words; rejected as unreliable and noisy.
- Decision: a key item whose verdict was not run ("not run: ..." actual) is `unmeasured` in the asks list.
  Rationale: it is not a measured miss (MG-3519 wording); FR-005.
- Decision: MGL labels not measured: GENRE, SCALE, later TEMPO and METER statements (the brief reads only the first).
  Rationale: these are the declarations the MGL brief loader reads past; an MGL brief that states only such labels
  keeps today's empty-brief refusal (unchanged error behaviour).
- Decision: MCP declared output schema unchanged. Rationale: the `adherence` object has no additionalProperties:false;
  the tool catalog pins a schema hash, so not editing the schema avoids an unrelated pin change.
