# Quickstart: MG-4044

Build `mg_qt_tests` and `mg_studio_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "session_locks|orch_state|orch_coordination|composer_session|composer_resume"
```

The AI is a scripted stand-in; nothing is sent.

Planted faults, taken back afterwards:

1. The coordinator never looks at the open song (the locks from the start stay): `followsTheLocksOfTheOpenSong`, `lockDuringTheWorkRefusesItsChange` and,
   in the studio, `locksDuringTheRunReachTheNextRole` fail.
2. Locks are taken over before a role but not before the review: `lockDuringTheWorkRefusesItsChange` fails for the last role.
3. `withLocksOf` only adds locks: `takesOverLocks` and `lockSetDuringTheSession` fail.
4. Another song does not end the following: `anotherSongIsNotFollowed` fails.
5. Proposals from before a lock are not moved to the new version: `lockDuringTheWorkRefusesItsChange` fails, because the other change is lost.

The results go to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4044-results.md`.
