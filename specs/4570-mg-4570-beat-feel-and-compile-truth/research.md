# Research: MG-4570

- `src/cli/main.cpp`, `cmdBeatFeel`: the first line prints the report of `gen::applyBeatFeel`, which never sees `--regions`; region lines print `SwingRegionResult::moved`, counted before notes go back out of locked bars.
- `gen::swingRegions` skips notes that the first step moved, and regions that are done don't overlap: a note has one cause at most.
- `src/cli/mgl_cli.cpp`, `cmdCompile`: 20 returns before the write, none names the file. `writeFilesTogether` already writes all files or none and names their state (MG-4759). Decision: leave that message alone.
- The fault with `bass_octave` in `REGISTER C2..E2`: measured on 2027-01-02: the compile replaces the engine, warns (`mgl.compile.engine_fallback`), writes the song and ends with exit 0. Two anchors that no melody joins still end with `mgl.compile.engine_failed` and no file; the test uses them.
- Alternative: count in the generator library. Rejected: putting back is the command's own step.
