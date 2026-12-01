# Research: MG-558 Crash before dispatch

Feature notes and sources: [docs/round3/research/mg-558-crash-before-dispatch.md](../../docs/round3/research/mg-558-crash-before-dispatch.md).

## R1 How to crash at an exact point

- **Decision**: A helper process runs the request preparation and either (a) prints `READY <point> <json>` after the
  point's write returned and blocks, so the parent kills it (QProcess::kill = TerminateProcess), or (b) terminates itself
  with TerminateProcess from inside the scripted adapter (K3), after printing the acknowledged state.
- **Rationale**: TerminateProcess runs no destructors, atexit handlers or DLL detach code (S554, S911), so nothing after
  the point can write. The MG-339/351/356 suites already use both forms.
- **Alternatives**: in-process simulated restart (does not exercise process death); debugger break (not reproducible).

## R2 What sends a request in the test

- **Decision**: The MG-482 provider factory builds a Claude-like chain whose adapter is a scripted mock installed through
  the adapter seam; the mock appends one line per call to `<song>/transport.log` (opened, written, closed) before it
  answers. Consent is granted in a consent ini inside the temporary folder. The chain uses the MG-494 durable retry owner
  and the MG-485 persistent budget, audit and failover bindings exactly like the MG-496 gate.
- **Rationale**: every layer that could send or retry is the production one; only the bottom transport is a stand-in.

## R3 Reopen path

- **Decision**: The parent reopens with `StudioDocument::attachWorkspace` (scan, default Recover, checkpoint scheduler,
  journal maintenance, backups) - the studio's real startup - and then reads with the core APIs (resume overview,
  pending decisions, accounted budget, fingerprint). Process transport counters (MG-292) are compared around the reopen.
- **Alternatives**: core-only `recoverSession` (kept as the inner assertion; misses the studio wiring).

## R4 Budget figure

- **Decision**: `RequestJournal::accountedMicros(session, label)` (one charge per attempt across journal and ledger).
  Open ledger reservations are charged conservatively at their reservation (MG-485), so a crash never lowers the figure.

## R5 Sensitivity

- **Decision**: oracle functions return a list of violations; the sensitivity tests apply real defects to the reopened
  song (dispatch the never-sent intent from a "faulty startup", resolve the request away, commit an extra version, unlock
  the locked track) and require the oracle to report each.

## R6 Limits

- Process kill is not a power cut: drive caches and file-system ordering are not exercised (S552, S912); MG-351's
  hardware step stays owner-pending.
