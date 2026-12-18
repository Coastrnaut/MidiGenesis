# Data model: MG-3697 runner engine

## Session (C++, one per run)

| Field | Meaning |
|-------|---------|
| id | session id returned by runner.begin |
| phase | prologue, round 1..3, final, verify, done |
| budget | workers, seconds, reserve, limit, top, minimum_gain, max_wait |
| clock | start, deadline, stop_at, last_save, checkpoint (all from `now` events) |
| cpu | cpu_start, cpu_scope, own_start |
| rows | ordered ids, plus a mirror of each row's values (used for decisions only) |
| cache | key -> first id with that key (aliasing) |
| todo, active | ids waiting and ids dispatched in the current round |
| stop | the stop reason chosen, or none |
| checked | key -> verification entry (shared by aliases) |
| pending_call | the helper call whose answer the engine waits for |

State transitions: prologue → round 1 → round 2 → round 3 → final → verify → done. Any stop goes from any state
straight to done through a final save. The fixed timing ceiling goes from the prologue to done.

## Event (Python → C++)

{"session", "events":[...]}. Each event is one of:
- {"now":T}
- {"cpu":[seconds, scope], "own":S}
- {"cancelled":bool}
- {"capacity":[why|null, waited]}
- {"done":[{"id", "ok":details} | {"id", "raises":{"type","text"}}]}
- {"answer":value} or {"raises":{"type","text"}}, answering the pending call

## Action (C++ → Python, ordered list in one reply)

- {"edit":PATH, "set":{k:v,...} in order} / {"edit":PATH,"setdefault_from":PATH2,"skip":[...]} /
  {"edit":PATH,"copy":{k:PATH2}} / {"edit":PATH,"append":V}
- {"write":NAME, "of":PATH}: atomic write of a Python object, for example result.json of the report
- {"dispatch":[{"id","cap"}]}: submit compare for these ids with these caps
- {"poll":0.2}: wait on active futures with this timeout, then send `done`
- {"read":["now"|"cpu"|"cancelled"|"capacity"]}: read these, in this order, and send them
- {"call":NAME, "args":[...]}: call a Python helper and send its answer
- {"return":PATH}: run() returns this object
- {"raise":{"type","message"}}

PATH is a list starting at "report", "rows", "row:<id>" or "answer". Validation: an unknown op, a bad PATH or an
unknown session is a protocol error.
