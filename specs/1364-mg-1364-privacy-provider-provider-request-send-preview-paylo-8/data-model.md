# Data Model: MG-1364

- calls.jsonl open line: + `resend_key` (32 lower-case hex, optional; absent on old lines = not resendable).
- calls.jsonl `resend` line: `{schema, event:"resend", call, of:<original call>, resend_key, at}`; one per key.
- New call's open line: + `resend_of` (original call number).
- `PayloadField` enum: system | turns | tools | output_schema | max_tokens | reasoning | grammar.
- `PayloadDeclaration { std::set<PayloadField> fields; }`; `PayloadAudit { std::vector<PayloadField> undeclared; bool ok() }`.
- `RedactionReport.intentConflicts` (int, default 0, excluded from `total()`).
