# Research: stage progress of a compose

## Which command

- Decision: `midigenesis_ws compose`.
- Rationale: it runs named stages over many parts, takes a time limit, and already lists what a stop left. It printed
  nothing until its end.
- Alternatives considered: `studio auto run` (iterations with a log and status command, MG-767); `song.compose_draft` (one
  answer at the end, no time limit).

## Where the time comes from

- Decision: the workflow's clock seam if one is set, else the steady clock; it is read only when an observer is set.
- Rationale: tests with a counting clock must not see extra readings when nobody asked for progress.

## Deferred, not failed

- Decision: count the parts whose outcome is "budget exhausted by time" as deferred; conflicts, quarantined and failed parts
  as not accepted.
- Rationale: the list of remaining parts (MG-1631) uses the same outcome, so the two always agree.
