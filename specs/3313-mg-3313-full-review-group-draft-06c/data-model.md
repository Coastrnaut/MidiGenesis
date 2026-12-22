# Data model: MG-3313

- **RequestRecord**: window, requestId, textSha256, stopReason, failureCode, success, fromCheckpoint, wallMs,
  **usageReported** (new, default false), inputTokens, outputTokens (meaningful only when usageReported).
- **Wire row** (`wire.jsonl`): request_id, window, window_key, success, response_sha256, stop_reason,
  usage {reported, input_tokens, output_tokens}, wall_ms, source, failure_code.
  Rule: reported false ⇔ input_tokens null and output_tokens null; reported true ⇒ both whole numbers ≥ 0.
