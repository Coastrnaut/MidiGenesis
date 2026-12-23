# Data model: MG-2357

RunSetup (JSON `run_setup`, optional, audit level):
- prompt_format {name, version} | null (undeclared); system_hash; brief_hash; tools [names]; tool_schema_hash; output_schema_hash | null
- budget {max_requests, max_input_tokens, max_output_tokens, max_total_tokens, max_cost, max_duration_ms} | null
- model_requested; effort | null; temperature | null; max_output_tokens; provider_class; mock (bool)
- contract_fingerprint: sha256 of canonical JSON of {prompt_format, system_hash, brief_hash, tool_schema_hash, output_schema_hash, budget}
- contract_changed (bool)
- Reading checks the fingerprint against the fields; a mismatch is `audit.format`.

AuditComparison: {comparable: bool, reasons: [field names | "setup_unknown" | "contract_changed"], runs: [per-run facts
of FR-005; empty when not comparable], mock: bool}. No text fields.
