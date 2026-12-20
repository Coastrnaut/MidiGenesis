# Research: Factory status live send (MG-3772)

## R1: What "live" means
- Decision: reuse `runnerAlive` (MG-3669): same host, holder process with matching start time and a fresh heartbeat;
  another host, a fresh heartbeat (120 s); an unreadable lock counts as held.
- Rationale: the same rule refuses a second runner, so status and rerun agree.
- Alternatives: looking for a Claude Code child process (rejected: platform-specific and not what owns the send).

## R2: Where the change lives
- Decision: an input to `cellStates`, default false; only the readers that show state to a person pass true.
- Rationale: the runner's open-cell count, interleave and the envelope keep reading `sending` as uncertain (FR-006).

## R3: Rerun on a live run
- Decision: no new check; `takeRunnerLock` refuses with `factory.runner_busy` before any send. A test pins it.
