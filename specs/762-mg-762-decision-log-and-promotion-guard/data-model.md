# Data model: MG-762

| Entity | Fields | Rules |
|---|---|---|
| DecisionRecord | run (>= 1), seq (>= 0, contiguous per session), step (LoopStep JSON; checks reduced to id, family, satisfied, distance), provider (offline, mock, replay), budget {evaluations, provider_requests, cost_micros}, workspace_revision (stage records), prev (64 hex), hash (64 hex) | payload <= 16 KiB; no reply text, prompt or credential |
| Decision log | the session's records, oldest first | append-only; chain over all runs of the session |
| ChainCheck | intact, firstBad (-1 when intact), checked | firstBad is the first seq whose prev or hash is wrong or out of order |
