# Contract: cache marks and batch route decision (MG-1330)

Claude body with `cachePrefix`: `"system":[{"type":"text","text":S,"cache_control":{"type":"ephemeral"}}]`; last tool
object gains `"cache_control":{"type":"ephemeral"}`. Without it: unchanged.

Batch decision order: opt-in -> consent -> cap check. Codes: batch.not_opted_in, batch.consent_missing, batch.over_cap
(message names the dimension: requests | input_tokens | output_tokens | total_tokens | cost), batch.cap_unchecked.
