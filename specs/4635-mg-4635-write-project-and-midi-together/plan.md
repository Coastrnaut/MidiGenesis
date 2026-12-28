# Implementation Plan: Commands write the project and its MIDI together, the project first

**Branch**: `feat/mg-4479-4635-lock-ref-write-order` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

Each of the six commands hands its whole output set, in the order of FR-002, to MG-4870's `writeFilesTogether` (all files
written in full beside their targets, then renamed in list order; a failed rename puts the earlier ones back). The checks of
FR-003 run before any write, and in song create before the first request. A test-only setting ends the program after N
renames so the tests can stop a command between two renames.

## Technical Context

**Language/Version**: C++20; src/cli (Qt-free) and src/core (Qt-free)
**Primary Dependencies**: MG-4870's `writeFilesTogether`, `FileToWrite{path, bytes, keepBackup}`, `outputClash`/
`refuseClash`, `writePair` (src/core/output_files.cpp, src/cli/mgl_cli.cpp on feat/mg-4868-4870-files-true). This branch
merges MG-4870's branch (or main once it has joined) before T001.
**Testing**: CTest cmake scripts through `midigenesis` (pattern tests/cli/mgl_pair_together.cmake, MG-4759)
**Constraints**: bytes and printed lines unchanged (AC-3); no new message text; no build until the lead names a slot

## Constitution Check

- Transactional changes: strengthened (no lost plan, a whole pair or a recoverable one). PASS
- Offline default and spend: song create checks its outputs before the first request; no new send, no resend. PASS
- Qt-free core: the stop setting lives in src/core with the C++ library only. PASS
- Tests with plants: one per acceptance point. PASS

## Design

1. src/core/output_files.cpp: after each successful rename, if `MG_TEST_STOP_AFTER_RENAMES` is set to N and N renames are
   done, `std::_Exit(86)` (no clean-up, like a kill). Unset or not a whole number: nothing.
2. Output sets (rename order):
   - generate (src/cli/main.cpp): project, then MIDI.
   - mgl compile (src/cli/mgl_cli.cpp): project, then MIDI.
   - mgl patch, mgl fill (mgl_cli.cpp, MG-4870's `writePair`): project with keepBackup (as `saveProject` today), then the plan
     with keepBackup = true when it replaces a file. `refusePairNames` also asks `outputClash` for the plan's backup name.
   - studio song create --out-dir (src/cli/studio/studio_song.cpp): song.mgl, then song.mid; the existence, folder, input
     and inside-the-project checks of both run before the first request (the `keepInputs` check at :401 already covers the
     input; "exists without --overwrite" and "inside the project" are added there).
   - export --routing (main.cpp): the MIDI files, then the routing file.
3. Messages: each refusal keeps its existing text and names the file; MG-4870's "no file was changed" endings stay.
4. tests/cli/mgl_pair_together.cmake:118 expected list gains song.mgl.bak, with a comment naming MG-4635 FR-002.
5. Coordination: MG-4818 (feat/mg-4818-song-data-kept) changes saveWithPlan in cmdPatch and cmdFill and adds a note in
   cmdCompile that checks whether --project is --base before the first write; that note stays before the first write.
   Whoever joins second resolves. MG-4144 (on feat/mg-4868-4870-files-true, 5e45c95d3e) moved the commands into the
   table `cliCommands()` and the mgl usage into `writeMglUsage` (src/cli/command_usage.h); this feature adds no command and
   no option, so neither changes. MG-5008 will give each mgl verb its own option set; whoever joins second resolves.

## Testing

tests/cli/write_order.cmake (`cli.write_order_mg4635`), for each command with existing outputs:
- stop 0 (`MG_TEST_STOP_AFTER_RENAMES=0`): all old files unchanged; no temporary file in the folder.
- stop 1: generate, compile, song create → new project beside old MIDI; a second run makes both new. patch, fill → new
  project beside old plan, project backup present; stop 2 → song.mgl.bak holds the old plan. export → routing file still old
  until the last rename.
- second path unwritable (a folder in its place): refused naming it; no new file.
- song create with D/song.mgl present, no --overwrite, a provider set: refused before the request (the run's log shows no
  request line and no spend is booked; nothing is sent).
- success: bytes and stdout equal to a recorded run of the base (AC-3).
Plants (C:/GIT/MidiGenesis-tmp/spec-handover/mg-4635-plant-0N-*.patch): 01 today's order (MIDI first); 02 the first file
renamed before the second is written; 03 only the first target checked; 04 the plan without a backup; 05 song create's check
after the request; 06 routing first.

## Project Structure

```text
src/core/output_files.cpp     the stop setting
src/cli/main.cpp              generate, export --routing
src/cli/mgl_cli.cpp           compile, patch, fill, refusePairNames
src/cli/studio/studio_song.cpp song create
tests/cli/write_order.cmake, tests/cli/mgl_pair_together.cmake (:118)
```
