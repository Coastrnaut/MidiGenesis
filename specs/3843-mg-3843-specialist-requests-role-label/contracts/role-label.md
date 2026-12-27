# Contract: generation specialist request label (MG-3843)

For each role R in {form_specialist, melody_specialist, bass_specialist, rhythm_specialist, orchestrator} run by
`runSpecialist(R, ...)` with a provider:
1. Every `ai::StructuredRequest` reaching the provider has `role == R`.
2. Every provider-ledger attempt made for it has `role == R`.
3. The bytes sent (system, turns, schema, limits) are unchanged; the request hash is unchanged.
4. With no provider, nothing is sent and the output equals the pre-change output.
The check `core.mg3843_specialist_role_label` prints `mg3843_specialist_role_label_check: OK` when all hold, and fails
when a planted empty label is in the recorded requests.
