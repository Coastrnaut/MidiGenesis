# Contract: `mg_evidence review-serve` runner ops (MG-3697)

One request per line, one reply per line, on the same process as the sha256, canon and rows ops. The shapes of
events, actions and specs are in [data-model.md](../data-model.md).

| Request | Reply |
|---------|-------|
| {"op":"runner.begin","plan":P,"max_wait":M,"stops":{reason:label},"guards":G,"none":N} | {"session":ID,"text":ACTIONS} |
| {"op":"runner.step","session":ID,"event":E} | {"text":ACTIONS} |
| {"op":"runner.end","session":ID} | {"ok":true} |

Rules:
- ACTIONS is the JSON text of an ordered list of actions, sent as text so that it keeps the engine's key order.
  Python parses it and applies the actions in order.
- A step carries exactly one event. It answers the last action that waits: a `read`, a `poll`, or a `call` with
  `"wait":true`. Python applies the actions up to that one, then sends the event.
- `stops` maps a stop reason to its report label (experiment.STOPS). `guards` is GUARDS_NOT_RUN and `none` is
  review_evidence.CATEGORY_NONE. They are passed in so that the engine keeps no second copy of those Python constants.
- A Python exception that the old loop raised comes back as {"raise":{"type","message"}} or, for a helper whose
  exception it did not catch, {"reraise":true}; Python raises it.
- A request that is malformed, names an unknown session or op, or steps a session that has ended is a protocol error:
  {"error":REASON,"kind":"value"}. runner.end frees the session at any point, including before the run ends.
- The engine reads no clock, starts no process and touches no file.
