# MG-362 Structured result ingestion: research notes

Round 3 research note. New sources S630 and S631 are registered in docs/lab/engineering/research/sources.json and
source-register.md; S068, S069, S439, S440, S442 and S444 were registered earlier (MG-173, MG-174, MG-489) and are
reused here. Every new source was read live on 2026-11-30 as a read-only page fetch; claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S630 | OWASP, Input Validation Cheat Sheet | Input Validation Strategies; Parse Safely, Then Validate; Common Pitfalls | Validate syntax and semantics, prefer allowlists, bound size and depth before parsing, validate at every trust boundary. | Isolation, then a closed schema, then musical semantics in code keep invalid or out-of-scope music out of candidates. | Denylist screening only; checks only at approval time. | `test_result_ingestion` invalidOutputIsQuarantined (30 fixtures). |
| S631 | Anthropic, Handle tool calls | Handling results from client tools; Handling errors with is_error | Each tool_use has id, name and schema-conforming input; every call gets one tool_result; tool results may carry untrusted content (indirect injection). | Re-check every recorded call and result at ingestion; any defect quarantines the run. | Trust the loop's in-flight checks alone. | `test_result_ingestion` toolRunStagesOnlyValidCandidates; `test_mcp_role_ingestion`. |
| S068 | Anthropic, Structured outputs | Schema limitations | Constrained decoding does not enforce numeric or length bounds. | The published role-result schema carries types and closed objects only; ranges and lengths are checked in code. | Rely on provider constraints. | schemaIsProviderSafe. |
| S440 | OWASP, LLM05:2025 Improper Output Handling | Prevention and Mitigation | Treat model output like untrusted user input. | Ingestion is the single boundary between model output and the song. | Validate per consumer. | all ingestion tests. |
| S439 | OWASP, LLM01:2025 Prompt Injection | Prevention and Mitigation | Least privilege and human approval for risky actions. | Tool-produced changes stay staged proposals; only the person approves. | Auto-apply valid proposals. | toolRunStagesOnlyValidCandidates (main unchanged). |

Limitations: the checks are deterministic structural and symbolic rules; they say nothing about musical quality.
Injection screening is a marker list (MG-489) and is not a complete defence; least privilege (offered tools only,
locks, draft branches, person approval) remains the main control. All fixtures are scripted mocks; no real provider
was contacted and no model behaviour is claimed.
