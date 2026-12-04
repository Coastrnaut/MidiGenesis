# MG-463 Cost and token view: research notes

Round 3 research note. New source S831, read live on 2026-12-01 as a read-only page fetch (register:
`docs/lab/engineering/research/sources.json`, `docs/lab/engineering/research/source-register.md`). Reused without new entries: S065 (Messages API
`usage` object), S074 (Claude pricing), S396 (NN/g error-message guidelines).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S831 | Anthropic, Token counting | How to count message tokens (estimate note); billing and migration note | Pre-send counts are estimates; usage and billing follow the model's tokenizer. | Tokens are "reported" only from provider usage; otherwise the reservation is shown as an estimate; local costs are estimates. | Treat estimates as spent; hide unreported attempts. | `cost_token_view_check.cpp` sources vs oracle; panel labels. |
| S065 | Anthropic, Messages API (reused) | Response `usage` | The response reports input and output token usage. | Reported usage is the only "reported" source. | Count characters locally. | Oracle uses stored reported values. |
| S074 | Anthropic, Pricing (reused) | Model pricing tables | Prices are per model and can change. | Costs come from the person's configured prices and are labelled estimates; no price means "unknown". | Built-in price table shown as the bill. | Unknown cost never zero. |
| S396 | NN/g, Error-Message Guidelines (reused) | Explicit, human-readable | Say plainly what is known and not known. | Totals with unknown costs say "lower bound" and how many are unknown. | Show 0 for unknown. | `totalsText` checks. |

Design notes: the view is a read model over the MG-485 ledger rows (one read snapshot) and reuses the ledger's own
charge rule, so spending shown equals spending admitted; budget periods are keyed by session label, so a restart or a
provider switch cannot reset them; only an explicit MG-494 renewal opens a new period and the old one stays listed.

Limitations: scripted ledger rows only; no real provider bill was compared. Local OpenAI-compatible endpoints may not
report usage, in which case only reservations (estimates) are shown.
