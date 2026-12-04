# MG-484 Role routing: research notes

Round 3 research note. Sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S400, S406). Each
was read live on 2026-11-30 as a read-only page fetch. Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S406 | Anthropic, Choosing the right model | "Establish key criteria", "Combine models" | Choosing a model balances capabilities, speed and cost (plus effort on supporting models). Multi-model setups pair lower-cost models doing bulk work with a stronger model for harder decisions, for example an orchestrator delegating to cheaper workers. | Different composer roles have different needs (planning and critique versus bulk track generation). Per-role routing, with a per-task override, lets the musician put each role on Claude, a local Qwen model or native algorithms. Every dispatch records the exact profile and model, so the comparison stays honest. | One provider for the whole session (rejected: the owner approved per-agent provider choice); automatic routing by the app (rejected: hidden choices, and possible spend). | `test_role_routing` precedence and dispatch-record tests. |
| S400 | Anthropic, Claude API errors | "HTTP errors" | Rate limits, spend limits and overload are account-level conditions, not request defects. | An unavailable or limited provider must not cause an automatic switch to another remote profile: that would move data and spending to a destination the user did not pick for that role. The dispatch fails, the reason is recorded, and the user decides. | Automatic failover to another configured remote profile (rejected: silent remote fallback, against the approved Round 3 rules). | Unavailable-profile dispatch sends 0 requests even when another remote profile is available. |

Limitations: S406 is a living vendor guide about Claude models. It neither covers local models nor evaluates musical
tasks. No routing quality claim is made, and real-model comparisons are out of scope (MG-181 and owner-run checks).
