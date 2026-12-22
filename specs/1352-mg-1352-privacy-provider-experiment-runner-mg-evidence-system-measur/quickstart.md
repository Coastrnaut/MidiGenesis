# Quickstart: MG-1352

Build `--target mg_evidence` (agent slot, build token). Test:

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0066\.ac01_classify_content_refusal_api_stop_re$"
```

Expected `refusal classes: OK`. The script plants: one log with a request of each kind (refusal and content_filter stop
reasons, HTTP 500/529/429/401 failures, a timeout, a truncated answer, a malformed answer, a `refused` line, end_turn
and tool_use answers, an unknown stop reason) and checks each class (none of the failures is a content refusal: the
AC-1 planted fault); five song logs, one per outcome (rate 1/5); a log with a dispatch after a refusal (exit 5); a log
without stop reasons, a damaged log and a holdout-named path (exit 7).

Operator use (owner or operator only): run it on a lane's song wire logs after the lane ends; the counts go into the
study's refusal table.
