# MG-485 Provider budget ledger: research notes

Round 3 research note. Sources are registered in docs/lab/engineering/research/sources.json and source-register.md (S376, S530,
S531). Each was read live on 2026-11-30 as a read-only page fetch. Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S531 | Anthropic, Rate limits | "About rate limits", "Spend limits", "Rate limits", "Response headers" | Limits are per organization: monthly spend caps plus per-minute requests, input tokens and output tokens. Exceeding them returns 429, and the spend cap returns 429 without a retry-after. Output limits count actual tokens, not max_tokens. | The provider meters requests, input and output tokens only after the fact, per organization. A local worst-case reservation in the same dimensions (plus user-priced cost) makes the musician's session and role limits binding even when calls race. | Provider limits only (rejected: organization-wide and monthly). Reserving expected output (rejected: admits overspend under races). | `core.provider_budget_standalone` concurrency and dimension checks. |
| S376 | SQLite, BEGIN TRANSACTION | "Read transactions versus write transactions", "DEFERRED, IMMEDIATE, and EXCLUSIVE transactions" | IMMEDIATE starts a write transaction at BEGIN; other writers wait or get SQLITE_BUSY. | Admission (read charges, compare, insert) inside one exclusive write transaction cannot interleave with another writer: one writer-queue job in process, BEGIN IMMEDIATE across store handles. | Check-then-insert in two steps (rejected: race). Counters in memory (rejected: lost on restart). | `test_provider_budget_sqlite` twoHandlesCannotOverspend, writerQueuePortOnSqlite. |
| S530 | SQLite, Partial Indexes | 2.1 "Unique Partial Indexes" | A UNIQUE index with a WHERE clause enforces uniqueness only over matching rows. | One session budget per label and one role budget per role, enforced by the engine. | Application-only uniqueness (kept as well). | `governance.workspace_schema_oracle` test_provider_budget_constraints. |

Limitations: S531 covers the Claude API only. Local OpenAI-compatible servers have their own limits, or none. The
ledger's cost figures are estimates from user-entered prices (MG-176), never provider invoices. Exactly-once remote
delivery cannot be guaranteed, so an attempt left open by a crash is recorded as uncertain and stays charged. All tests
use mock providers. No real provider was contacted.
