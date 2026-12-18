# Contract: `mg_evidence review-serve` runner ops (MG-3697)

One request per line, one reply per line, on the same process as the sha256, canon and rows ops. The shapes of
events and actions are in [data-model.md](../data-model.md).

| Request | Reply |
|---------|-------|
| {"op":"runner.begin","plan":P,"workers":W,"seconds":S,"max_wait":M,"remote":bool} | {"session":ID,"actions":[...]} |
| {"op":"runner.step","session":ID,"events":[...]} | {"actions":[...]} |
| {"op":"runner.end","session":ID} | {"ok":true} |

Rules:
- Actions are applied in order. Python stops applying them at the first `call`, `read`, `poll` or `return`, and
  answers with the matching events in the next step.
- The reply text keeps insertion order. Values in `set` are scalars, or values the engine built itself (lists of ids,
  rows.* answers given as text). A Python-produced sub-object is never sent back; `copy` refers to it instead.
- An engine `require` failure comes back as the action {"raise":{"type":"ValueError","message":M}}. A malformed
  request or an unknown session is a protocol error, {"error":REASON,"kind":"value"}.
- The engine reads no clock, starts no process and touches no file.
