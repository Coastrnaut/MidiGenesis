# Data model

Nothing new is stored. `checkpoint.json` and `campaign_report.json` have had the stop reason "cancelled" since MG-129.

| Name | Values |
|---|---|
| Stop reason of a job (`EvolutionReport::stopReason`) | "cancelled" now also when the first set wasn't complete, and when the stop came inside a generation |
| Stop reason of a campaign | unchanged: "complete", "max_jobs", "budget", "cancelled" |
| `PlanJson` (memory only) | the JSON value, or none, and the diagnostics |
