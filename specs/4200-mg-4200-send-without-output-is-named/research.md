# Research: MG-4200

## R1: who decides that nothing came?

- **Decision**: the runner, in the loop that reads the program's output. It writes an entry to `events.log`; the status reads it.
- **Rationale**: the runner sees the bytes themselves.
- **Alternatives considered**: the status looks at the size of `stream.jsonl`. That file also stays empty when the disk refuses it (the case of
  MG-3930), and then the status would report silence while the song is being written.

- **When the two disagree** (reader's finding CHK014, 2026-12-22): the message needs both, the entry `no_output` and a stored answer without a
  byte. If only the entry `first_output` cannot be written, the stored answer already shows the song. If only `stream.jsonl` cannot be written,
  the entry shows it. If neither can be written, the runner writes the entry at the next heartbeat (30 s) that can write; while no heartbeat can be written,
  the send stops counting as live after 2 minutes and the message goes away. So a wrong message can stand for at most about 2 minutes, and only when
  the disk refuses both files.

## R2: which time limit?

- **Decision**: 5 minutes, fixed.
- **Rationale**: the ledger row's number. In research's trial every other start wrote its first line, but how long the real program takes under
  load was not measured, so a shorter limit would be a guess.
- **Alternatives considered**: an option (nobody asked for it, and a forgotten value would hide the message).

## R3: message only

- **Decision**: no stop and no resend.
- **Rationale**: it is not known whether the request went out. A second send could pay twice, and the project forbids resending an uncertain
  request.
- **Alternatives considered**: end the program after 10 silent minutes. That would turn an unknown state into a lost song without knowing the
  cause.

## R4: the clock in tests

- **Decision**: the limit is a value of the route's settings that only tests set, in milliseconds. The product always uses 5 minutes.
- **Rationale**: the stand-in can then be silent for a second, and no test waits for minutes.

## R5: the stall alarm

`factory watch` reports a stall when no attempt started or ended for 10 minutes. It cannot tell a silent program from a long song, so it stays as
it is. The new entries must not count as progress for it.
