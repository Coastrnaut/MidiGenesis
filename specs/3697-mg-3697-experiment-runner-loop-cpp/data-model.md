# Data model: MG-3697 runner engine

## Session (C++, one per run)

A `Runner` holds the old loop's locals and is driven as a C++20 coroutine: the control flow of `run()` is kept as
written, and it suspends wherever the old loop read the clock, the CPU or the cancel file, waited for workers, or needed
a helper's answer. runner.begin starts it, each runner.step resumes it with one event, and runner.end destroys it.

| Field | Meaning |
|-------|---------|
| begin | the runner.begin request (plan, max_wait, stops, guards, none) |
| clock | start, deadline, stop_at, last save and checkpoint times, all from `now` readings |
| rows | ordered ids, plus a mirror of each row's values (used for decisions only) |
| cache | key -> first id with that key (aliasing) |
| todo, active | ids waiting and ids dispatched in the current round |
| stop | the stop reason chosen, or none |
| checked | key -> verification entry (shared by aliases) |

Phases: prologue, rounds 1..3, final, verification, done. Any stop goes from any phase straight to done through a final
save. The fixed timing ceiling goes from the prologue to done.

## Event (Python -> C++, one per runner.step)

- {"answer":X}: the reading or helper answer that was asked for (`now`, `unknown`, `cancelled`, a call's return value)
- {"raises":{"types":[class names of the exception's MRO],"text":str(e)}}: the helper asked for raised
- {"done":[{"id","ok":[details,baseline,bound]} | {"id","raises":{"types","text"}}]}: the workers finished during a poll

## Action (C++ -> Python, ordered list)

PATH is a list of keys and indexes whose head is a name in the driver's variables (`report`, `rows`, `plan`, a name
bound by `as` or `let`, ...).

| Action | Effect |
|--------|--------|
| {"set":PATH,"to":{k:SPEC,...}} | assigns the keys in order |
| {"update":PATH,"from":PATH} | dict.update |
| {"setdefault":PATH,"from":PATH,"skip":[k]} | setdefault of every key of the source not in skip |
| {"append":PATH,"value":SPEC} | list.append |
| {"let":NAME,"value":SPEC} | binds a driver variable |
| {"lock":true} | takes the workspace lock for the rest of the run |
| {"pool":N or null} | opens the thread pool (null: none) |
| {"dispatch":ID,"args":[SPEC]} | submits compare with these arguments |
| {"read":"now"/"unknown"/"cancelled"} | reads monotonic time, the unknown-pressure answer or the cancel file; waits |
| {"poll":SECONDS} | waits on the active futures, then sends `done`; waits |
| {"call":NAME,"args":[SPEC],"kw":{k:SPEC},"as":NAME,"wait":true,"keys":true} | calls a helper; with `as` binds the result; with `wait` sends it back (`keys`: only its keys) |
| {"return":PATH} | run() returns this object |
| {"raise":{"type","message"}} / {"reraise":true} | run() raises |

A call NAME starting with `@` is a method of the first argument; any other name is looked up in the driver's variables,
then on the module (so test doubles installed there take effect), then in builtins. Dotted names resolve attribute by
attribute.

## Spec (a value built by Python from the driver's variables)

| Spec | Value |
|------|-------|
| {"$":PATH} | the object at PATH, by reference |
| {"/":[A,B]} | A / B as paths |
| {"**":[A,B]} | dict(A, **B) |
| {"()":[NAME,ARG...]} | an inline call |
| {".":[A,NAME]} | an attribute |
| {"set":[...]} | a set |
| {"-":[A,B]} | {k: A[k] - B.get(k, 0)} |
| any other JSON | itself |
