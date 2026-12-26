# Quickstart: check MG-4698 part 1

Windows only, after a build of the targets named in tasks.md (in a build slot the lead names). The fake program only;
never Claude Code, never a live provider.

1. Runner: `ctest --preset agent-ninja-release -R "^test_claude_cli_job_object$"`. Expected: the planted job failure
   gives `cli.job_object`, not started, no record file from the fake (nothing written), the program ended; the fake in
   `exit_now:7` with the failure after its exit keeps exit code 7; a call whose job is made is unchanged.
2. Factory: `ctest --preset agent-ninja-release -R "^cli\.factory\.job_object_pause$"`. Expected: 10 songs, failure on
   song 3; songs 1-2 replied, song 3 refused `job_object` with "nothing was sent", the run paused, songs 4-10 without an
   attempt; running the runner again sends nothing (the fake's count file unchanged); `factory rerun` of song 3 without
   the seam sends once.
3. Plants: each patch in `C:/GIT/MidiGenesis-tmp/spec-handover/planted-MG-4698-*.patch` turns at least one of the two
   tests red (tasks.md names each patch and the test it must turn red).
4. Unchanged areas: `ctest --preset agent-ninja-release -R "^(test_claude_cli_|cli\.factory|test_factory_cli_route)"`
   all pass.
