# Research: MG-2357

## R1 Fields available at send time (StructuredRequest, include/midigenesis/ai/provider.h:76)
model, system, turns, tools, outputSchema, maxTokens, reasoning (effort), grammar. There is no temperature field in the
request, but the local adapter sends one from its own configuration: the pipeline declares it on the audit
(`declaredTemperature`); other routes send none and record null. Decision: system_hash =
sha256(system); brief_hash = sha256 of the first user turn text (after the MG-179 redaction the wrapper already applies);
tool_schema_hash = sha256 over each tool's name, description and input schema (`requestSchemaHash` mixes the output schema
in and leaves the descriptions out, so one changed field would be reported as two or as none); output schema hash =
sha256 of the canonical outputSchema JSON, or null.

## R2 Prompt format
Decision: host declaration `{name, version}` on SessionAudit (`PromptFormatDeclaration`), stamped into run_setup;
undeclared -> "unknown". Rationale: the prompt template is a host concept, not a request field.

## R3 Budget caps
Decision: copy `BudgetLimits` caps (maxRequests, maxInputTokens, maxOutputTokens, maxTotalTokens, maxCost, maxDurationMs)
declared by `ProviderFactory::build` on the audit (the limits its budget layer enforces); undeclared -> null (contract field "budget" unknown -> not comparable).

## R4 Contract change within a run
Later sends whose system, first user turn, tool or output schema hash differs from the first set
`contract_changed = true`. Follow-up turns keep the first user turn, so they change nothing.

## R5 Compatibility
`auditFromJson` reads `run_setup` when present; absent = setup unknown. Format version stays 2.

## R6 Planted faults
- S1 the setup is not written (MG-180 reverted) -> ac01 fails (setup missing).
- S2 compareAudits ignores budget -> runs differing only in caps compare as comparable -> ac01 fails.
- S3 contract_changed not set on a later differing system prompt -> ac01 fails.
- S4 brief text copied into the setup -> ac01's no-text assertion fails (planted brief marker string).
- S5 the guide's Recorded fields list misses a run_setup field -> docs.audit_fields fails.
