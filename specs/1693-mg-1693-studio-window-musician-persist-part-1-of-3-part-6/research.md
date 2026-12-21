# Research: MG-1693

- Decision: a required runtime field under schema 2. Rationale: AC-7 forbids omitting a field; an optional field in
  schema 1 would allow it. Alternatives: optional field in schema 1 (rejected), a separate log (rejected: two records per
  call).
- Decision: schema 1 lines still read, with the field unavailable ("not recorded by schema 1"). Rationale: MG-1228 logs
  written before this change stay readable; nothing is guessed. Alternative: refuse schema 1 (rejected: loses history).
- Decision: the local route records the context length from its connection settings (`LlmEndpointConfig::contextTokens`,
  filled by LM Studio detection from the loaded model or typed by the person) with source `settings`; 0 gives unavailable
  "the runtime did not report a context length". Rationale: it is the value the route used at send time; the source keeps
  it from being read as a per-call server report. Alternative: query the server per call (rejected: an extra request per
  call, and no live calls in tests).
- Decision: Claude API and Claude Code CLI routes record unavailable with the cloud reason, as for the other runtime
  fields.
- MG-1228's own spec folder is not edited; this feature's contract records the schema 2 form.
