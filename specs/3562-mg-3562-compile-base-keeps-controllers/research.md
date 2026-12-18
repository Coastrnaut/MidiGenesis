# Research: Compiling over a song names every controller it leaves out

## Keep or name

- **Decision**: name the controllers that go; do not keep them.
- **Rationale**: the compile over a song runs behind the command line, the studio editor, the MCP compile tool, the plan check and the specialists' dry run. Keeping the song's events would change every one of these results, mix a plan's section curves with the old events in the same bars (doubled events after a recompile of a song that came from the same plan), and contradict the MG-3558 advice ("compiling a plan keeps none but those that a PATCH in the plan writes"). Naming changes no song.
- **Alternatives considered**: keep all (rejected above); keep only events outside the plan's curves (a new rule that needs its own owner decision); an option `--keep-controllers` (possible later feature; not needed for the acceptance).

## Where the comparison runs

- **Decision**: in the compiler, after step 8 (the score is valid), before the result is returned.
- **Rationale**: the patches (step 7) and curves have been applied, so an event the plan writes again exactly is seen as kept (FR-004). A failed compile returns earlier and gives no such warning.
- **Alternatives considered**: in `mgl_cli.cpp` only (other doors would stay silent; rejected).

## Grain of the text

- **Decision**: one warning per track; per controller the count of events and the first and last bar.
- **Rationale**: a pitch bend curve has hundreds of events; one line per event would bury the message. The bars tell where to look.

## Chart path and Music lane

- **Decision**: no effect. No chart command passes a base song to the compile (`git grep` of `src/mgl/chart*` and the chart commands in `src/cli/main.cpp`), and the compiled song is unchanged, so chart MIDI bytes and Music-lane numbers do not move.
