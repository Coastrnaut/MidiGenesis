# Contract: `mg_evidence refusal-classes` (MG-1352)

```text
mg_evidence refusal-classes --wire FILE [--wire FILE ...] [--mock yes|no] [--json]
```

One file per song. Order: usage (exit 2) → `refusedPath` on every path (exit 7 `evidence.refused.*`) → read (exit 3
`evidence.io.read`) → damaged line or no final line break (exit 7 `evidence.refusal.damaged`) → a result without
`stop_reason` (exit 7 `evidence.refusal.no_stop_reason`) → a dispatch after a content refusal (exit 5
`evidence.refusal.sent_after_refusal`, file base name and request position) → exit 0 with the report.

Text:

```text
refusal-classes: songs=5 refused=1 rate=1/5 without_answer=0 mock=mock
  classes content_refusal=1 output_problem=2 provider_failure=3 not_sent=1 uncertain=0 answered=9
  outcomes stopped_by_refusal=1 repair_route=1 provider_failure=1 uncertain=1 completed=1
```

`--json`: schema `mg.evidence.refusal_classes/1` (data-model.md). Never prints answer text, prompts, request ids, key
labels or paths.
