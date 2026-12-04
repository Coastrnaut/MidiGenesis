# MG-493 Provider failover policy: research notes

Round 3 research note. Reused sources registered in docs/lab/engineering/research/sources.json and source-register.md (S400, S531).
S531 was read live on 2026-11-30 as a read-only page fetch. S400 was read for MG-482 on the same day. Claims are
paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S531 | Anthropic, Rate limits | "Spend limits" (reaching the cap, own limit), "Rate limits", "Response headers" | Rate and spend limits are set per organization. The spend cap answers 429 with no retry-after, and retries fail until access resumes. A user-set limit answers 400. A rate limit answers 429, often with retry-after. | These are account-level conditions. Retrying automatically or using another account only spends more or evades a limit, so the work pauses for the musician's choice. A retry is a new, reserved attempt that the musician authorizes. | Automatic retries (MG-176 opt-in; disabled when the policy layer is present). Switching to another key-file account on a limit (rejected: evading limits). Falling back to another provider (rejected: silent data sharing and spend). | `failoverPolicyPausesLimits` 429/402 rows; `core.failover_policy_standalone`. |
| S400 | Anthropic, Claude API errors | "HTTP errors" | 401 is an authentication error, 403 a permission error, 429 a rate limit and 529 a temporary overload. | Only a rejected key (401/403) moves to the next key-file account, as before. 529 pauses like a rate limit. | Treating 529 as retryable in the background (rejected: hidden requests). | `failoverPolicyPausesLimits` 529 and 401 rows. |

Limitations: the policy is modelled with mock adapters. No real provider was contacted. Local OpenAI-compatible
servers map their HTTP statuses through the same failure kinds, and their own limits may differ. The studio dialog for
choosing is later shell work. This feature provides the decision, the stored pause, authorization and accounting.
