# MG-374 Critique revision loop: research notes

Round 3 research note. New source S744 (read live on 2026-12-01, read-only page fetch); reused S580 (tool-use pricing:
every tool turn is a request) and the MG-219 research on measured, bounded critique.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S744 | Event Sourcing (Fowler) | How it Works; External Updates; External Queries | Store every change as an event and rebuild state by replay; replay must not resend external messages; record external answers. | Persist each evaluated round (with its exact transaction) and replay kept transactions on resume, so an interrupted loop ends like an uninterrupted one and never repeats provider work. | In-memory loop with a final summary; per-round snapshots only. | `durable_critique_check` checkInterruptedEqualsUninterrupted, checkNoDuplicateAfterCrash. |
| S580 | Tool use with Claude | Pricing | Each tool round trip is a new request with tool definitions as input tokens. | Charge every evaluation-tool turn against the shared budget. | One charge per role. | `durable_critique_check` checkTools (4 charged calls). |

Design notes: the loop runs the MG-219 rules one round at a time (seed = base seed + round). Kept rounds are stored
before their record as candidates on deterministic draft branches (`critique/<loop>/r<n>-<base sequence>`); a resumed
round that finds that branch with the same content hash reuses it. Findings cite the MG-216 measured values and are
re-verified by recomputation; tool citations (evaluate_diagnose slices) are verified against MG-272 localization. The
three evaluation tools mirror the registry's evaluate.metrics/diagnose/compare semantics on the loop's in-memory
versions because the registry versions need an opened file-workspace project (excluded from role tool sets, MG-361).

Limitations: scores are symbolic measurements, not judgements of quality or taste; no listening or human evaluation;
mock providers only; the loop itself is offline.
