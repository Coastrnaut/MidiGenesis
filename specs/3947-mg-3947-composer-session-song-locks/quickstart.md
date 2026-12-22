# Quickstart: MG-3947

Build in the worktree with a build token, targets `mg_core_tests mg_qt_tests mg_studio_tests` (preset `agent-ninja-release`).

```text
ctest --preset agent-ninja-release -R "^(test_session_locks|test_orch_coordination|test_composer_session)$"
```

Expected: all pass. The providers in these tests are practice providers, not real models.

By hand, offline, in the studio:

1. Apply a plan with two tracks, lock one track, start a session from the plan: it runs, and a change to the other track can be
   approved.
2. Start a session from a brief over the same song: it does not start, and the text names the track and two ways on.

Planted faults (each must make a test fail, then is taken back):

1. The session compiles its plan without the song (AC-1).
2. The refusal is dropped and the session starts from the plan alone (AC-2: requests are counted).
3. Approval without taking over the locks (AC-3).
4. The lock text is also added for a song without locks (AC-4).

Texts: [contracts/session-locks.md](contracts/session-locks.md).
