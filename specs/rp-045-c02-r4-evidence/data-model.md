# Data model: Evidence C02-R4

Base: `docs/lab/paper/evidence/literature/WORKER-BRIEF.md` and `specs/rp-001-evidence-round2/data-model.md`.

- **Reason C02-R4** (`reasons[3]` in `lit/C02.json`): links[], contrary[], argument_note (4 sentences or fewer),
  **no_direct_search** {queries: [{date, source, query, returned, outcome, log_ref}], conclusion, closest_work}.
- **Merged link**: all scout fields, plus `revision: 3`, `merged_from: "scout-llm"`, a `verification` block,
  `directness: "indirect"` (scout value overridden, noted), and an `entailment` naming the half or halves supported and
  which critics were rule-based.
- **Screening row / search-log line**: as in the worker brief; claim_reason C02-R4; new queries are appended to the
  search log with `notes: "RP-045 no-direct search"`.

States: candidate → verified → merged (awaiting re-review) | dropped (logged). Reason: no direct link, so it is closed
with a search trail.
