# MG-489 Provider response isolation: research notes

Round 3 research note. Sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S439..S444).
Each was read live on 2026-11-30 as a read-only page fetch, and its claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S439 | OWASP, LLM01:2025 Prompt Injection | Prevention and Mitigation 1-7 | Constrain behaviour, validate output formats with deterministic code, filter input and output, apply least privilege, require human approval for risky actions, segregate untrusted content, test adversarially. No method is foolproof. | A deterministic validator in the shared chain plus an offered-tools allowlist, behind locks and user approval, keeps a manipulated model from acting beyond proposing music. | A model-based classifier (rejected: cost and nondeterminism). | `test_response_isolation` injectionDenied, unexpectedToolDenied. |
| S440 | OWASP, LLM05:2025 Improper Output Handling | Prevention and Mitigation | Treat model output like input from any user: validate and sanitize it before backend use, and monitor it. | One outermost validation layer for every provider path. Denials are typed and keep usage for honest accounting. | Validation in each consumer (rejected: a forgotten path). | `test_response_isolation_chain` denialDropsContentKeepsUsage. |
| S441 | Anthropic, Mitigate jailbreaks and prompt injections | Direct and indirect prompt injection | Treat third-party and tool content as untrusted, JSON-encode it, limit access to sensitive data and actions, screen outputs, red-team. | Model output is data, never instructions; the screen is deterministic. MG-488 also uses JSON-encoded context. | Extra screening call (rejected: cost). | `test_response_isolation`, `test_context_minimization`. |
| S442 | Anthropic, Define tools | Specifying client tools; model responses with tools | Tools are declared in the request with a JSON Schema. Responses carry tool_use blocks with id, name and input, and assistant text is ordinary generated text. | The offered tool list is the allowlist, and inputs must validate against the offered schema. | Accept any registered tool (rejected: wider privilege). | toolSchemaViolationDenied. |
| S443 | IETF RFC 8259 | Sections 4, 8.1, 9 | Parsers may limit size, depth, numbers and strings. Duplicate names are unpredictable. Exchanged JSON is UTF-8. | Explicit bounds and strict UTF-8 on every response. | Unbounded parsing (rejected). | oversizedDenied, encodingAndControlCharactersDenied. |
| S444 | JSON Schema Validation 2020-12 | Sections 6.1-6.5 | Bounding keywords (maxLength, maxItems, maxProperties, maximum) together with enum and required. | Schema bounds plus global isolation bounds make every accepted value finite and of the expected shape. | Trusting provider strict mode (rejected: local models may not enforce schemas). | toolSchemaViolationDenied. |

Limitations: the marker list is a conservative screen, not a defence against every phrasing. Least privilege (no
unrestricted tools, locks, user approval, a draft branch for autonomous work) remains the main control. No claim is
made about real-model behaviour. Every fixture is a scripted mock.
