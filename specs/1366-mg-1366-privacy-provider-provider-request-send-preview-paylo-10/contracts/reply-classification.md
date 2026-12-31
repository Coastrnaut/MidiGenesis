# Contract: reply classification (normalizeResponse)

| ok | stop | non-blank text | tool calls | result |
|----|------|----------------|------------|--------|
| yes | none / end_turn / stop_sequence | no | no | failure `response.empty`; unchanged when the request offered tools |
| yes | max_tokens | no | no | failure `response.truncated` (existing) |
| yes | max_tokens | yes | no | unchanged; the caller refuses it (`structured.truncated`, `tool.truncated`, `route.api.reply_cut_off`) or continues it once (plan) |
| yes | max_tokens | any | yes | unchanged (tool loop rule MG-1954) |
| yes | refusal | any | any | unchanged |
| yes | context_window_exceeded | any | any | failure `context.exhausted` (existing) |

Test names: `backlog.cap_0080.ac01_classify_empty_success_reply_failure`, `backlog.cap_0080.ac02_scan_request_injected_reference_mate`,
`backlog.cap_0080.ac03_empty_or_truncated_success_replies_c`.
