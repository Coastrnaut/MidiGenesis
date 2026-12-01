# MG-369 Autonomous mode: research notes

Round 3 research note for autonomous mode. One new source (S683) and one registered source (S681) inform MG-369.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S683 | Anthropic (E. Schluntz, B. Zhang), Building effective agents (2024) | "Agents" | Autonomous agents commonly run with stopping conditions such as a maximum number of iterations, can pause at checkpoints for human feedback, cost more and can compound errors, and should be tested in sandboxed settings with guardrails. | Explicit request, time and cost limits checked before every request, a saved draft as the sandbox, and promotion only by the person keep an autonomous run bounded and reviewable. | A single token budget (rejected: requests, time and money are separate risks). | `test_autonomous_mode` limit tests; `core.autonomous_mode` |
| S681 | Parasuraman, Sheridan and Wickens (2000), bibliographic record only | Model overview | Decision selection and action implementation can be automated separately. | Autonomous mode automates generation and draft implementation; the canonical selection (promotion) stays with the person. | Promote automatically when the run ends (rejected). | `test_autonomous_mode` promotion refusals |

Decisions without an external source:

- Counters derive from durable request-journal rows (MG-340), so a restart never resets them; unknown costs count by
  their conservative reservation.
- A stop is recorded once per (start version, reason); a new start with higher limits continues the same draft.

Limitations:

- Scripted fixtures only; no real provider is called. Wall-clock time is the injected clock in tests.
