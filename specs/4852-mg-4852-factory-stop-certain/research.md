# Research: MG-4852

Read at 5403759da5; not reproduced.

## R1. Where a request is lost today

- **Decision**: keep the request in memory and in the run folder.
- **Rationale**: the runner knows Stop only as a file (`factory_run.cpp` gate, `held(run / "STOP")`). The batch window throws the
  result of `setFlag` away, and both destructors do the same and then wait for the runner. A file alone can't be certain.
- **Alternatives considered**: retry the write (still a file, still silent for the time of the retries); end the process of the song in
  flight (that song is already paid for and its answer would be lost).

## R2. When the runner looks

- **Decision**: at the start of the checks, once more after them under the start lock, and for Stop a last time in the Claude Code
  route right before the program starts. The route first asks the program for its version and help, which can take up to 20 seconds each.
- **Rationale**: the gate looks at STOP first and then reads the usage, which starts Claude Code and can take seconds. A Stop in that
  time is seen only before the song after the next one.
- **Alternatives considered**: only a later look (then a stopped batch would still start a usage reading); no look
  inside the route (a judge found that up to 8 songs, or 16 on the Run page, could still start). Its cost: such a song is marked refused
  and only a rerun makes it, as with Offline. For Pause this cost isn't worth it, so Pause has no last look.
- **Where**: `stopNow` in `src/ai/factory/factory_run.cpp` (line 1173, handed over at line 1399), asked in `src/qt/factory_cli_route.cpp`
  (line 70). Test: the last part of `cli.factory_cli_route` in `tests/cli/factory/test_factory_cli_route.cpp`.

## R2b. A Stop belongs to its folder

- **Finding**: an older revision (c23e3dd224) forgot a Stop when another folder was used. Now `FactoryRunHold::askedFor` (`src/gui/factory_run_hold.cpp`
  line 34) keeps one request per tidied folder path for the life of the studio, and `useFolder` (line 43) only switches between them.
- **Tests**: stopSurvivesAnotherFolder, rerunAfterStopIsHeld and runPageStopsItsOwnRun in `tests/gui/test_mg4852_stop_is_certain.cpp`.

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
