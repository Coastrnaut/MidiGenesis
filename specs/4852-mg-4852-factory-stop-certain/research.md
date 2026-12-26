# Research: MG-4852

Read at 5403759da5; not reproduced.

## R1. Where a request is lost today

- **Decision**: keep the request in memory and in the run folder.
- **Rationale**: the runner knows Stop only as a file (`factory_run.cpp` gate, `held(run / "STOP")`). The batch window throws the
  result of `setFlag` away, and both destructors do the same and then wait for the runner. A file alone can't be certain.
- **Alternatives considered**: retry the write (still a file, still silent for the time of the retries); end the process of the song in
  flight (that song is already paid for and its answer would be lost).

## R2. When the runner looks

- **Decision**: at the start of the checks and once more after them, under the start lock.
- **Rationale**: the gate looks at STOP first and then reads the usage, which starts Claude Code and can take seconds. A Stop in that
  time is seen only before the song after the next one.
- **Alternatives considered**: only a later look (then a stopped batch would still start a usage reading); a look inside the route
  after the attempt is recorded (it would leave an attempt marked refused for a song that was never sent, which only a rerun repeats).

## R3. How many songs are in flight

- **Finding**: the batch window runs `kDefaultJobs` = 8 songs at once and the Run page 1 to 16. The end of a window therefore waits for
  the songs already started, not for one.

## R4. Removing a mark

- **Finding**: `setFlag(..., false)` calls `remove` and returns ok whatever happens. The marks that stay keep the batch held (safe), but
  Resume says nothing in the batch window, and Continue on the Run page says that the marks are cleared.
- **Decision**: a failed removal is an error that names the full path; a mark that is not there is no error.

## R5. The resumed batch window

- **Finding**: the window's state stays `paused` while a resumed step runs, so its button still reads Resume and does nothing; the
  resumed batch can't be paused again.
- **Decision**: the state is `running` during a step (FR-009).
