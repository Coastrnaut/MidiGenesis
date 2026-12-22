# Research: MG-1285

## R1 Where to hand over

- **Decision**: directly after the worktree is pinned, before step names, waiver and resume checks.
- **Rationale**: a step known only to the candidate must not be refused by the caller; the default list must be the candidate's.
- **Alternatives considered**: `include()` of the pinned script in the same process (function and variable names of two
  versions mix); after the caller's checks (repeats the fault for new steps).

## R2 The guard

- **Decision**: a command-line option, `GATE_SCRIPT_PINNED=ON`.
- **Rationale**: an environment variable would be inherited by the tests the gate runs, and their planted gates would then
  not hand over. A script that does not know the option refuses it, so an old script can never loop.
- **Alternatives considered**: environment variable; comparing script paths (a link or another spelling breaks it).

## R3 Old candidates

- **Decision**: the caller looks for the text `GATE_SCRIPT_PINNED` in the pinned script and refuses when it is absent.
- **Rationale**: the refusal comes in seconds with a clear remedy instead of the generic "unknown option".

## R4 Passing the options

- **Decision**: forward the original arguments word for word and append the repository, the run id and the guard.
- **Rationale**: a new option needs no second list; the last definition of a variable wins in script mode.

## R5 The hash

- **Decision**: SHA-256 of the text with CRLF read as LF.
- **Rationale**: it equals the hash of the committed file on every platform. The pins digest uses the same rule.
