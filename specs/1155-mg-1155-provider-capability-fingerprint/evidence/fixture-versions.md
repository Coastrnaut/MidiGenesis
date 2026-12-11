# MG-1155 historical fixture versions (FR-010)

No historical audit fixture changed. `capability_fingerprint` is written by RecordingProvider on new records; the audit
reader accepts records without it (default `unknown`), and the golden comparisons that read existing fixtures
(docs.audit_fields, core.provider_ops and the ai/cli/mcp suites in the targeted run of 2026-12-11) pass unchanged, so
no fixture bytes and no sha256 were replaced. tests/ai/audit/export.golden.jsonl is unchanged.
