# Research: MG-370 Pause and resume

Note: `docs/round3/research/mg-370-pause-and-resume.md`. Sources S684 (new), S680 (MG-367).

## Decision 1: tasks are the atomic units; resume continues forward

- **Decision**: a session is a sequence of individually committed task steps. Pause waits for running steps to reach
  their next committed move; resume continues from the committed state and never re-runs a completed step.
- **Rationale**: S684 (Garcia-Molina and Salem, Sagas, SIGMOD 1987, sections 1-2) treats a long-lived transaction as a
  sequence of sub-transactions that each commit on their own, and guarantees that a partial execution is either
  completed or amended - never silently repeated. MidiGenesis tasks commit their results (candidates, versions,
  decisions) individually, so the safe continuation is forward from the durable state; nothing is compensated
  automatically (the person decides).
- **Alternatives**: abort running steps on pause (rejected: loses work and may leave an in-flight request whose charge
  is unknown).

## Decision 2: pause is a direct, immediate control

- **Decision**: the request takes effect at once for new work (no starts, pending jobs cancelled).
- **Rationale**: S680 factor 6 (efficient direct invocation and termination of automated services).

## Decision 3: unknown requests are never resent by resume

- **Decision**: resume leaves every unknown/incomplete request to the MG-341 decision.
- **Rationale**: autocreator.md section 6 (explicit retry authorization, no hidden duplicate charges).
