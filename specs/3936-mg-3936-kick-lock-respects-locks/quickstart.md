# Quickstart: MG-3936

Build the targets `midigenesis` and `mg_core_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "locks_before_saving|kick_lock|kick-lock"
```

Expected: all pass. By hand: lock the bass in a project whose bass notes lie a little beside the kick, then
`midigenesis kick-lock song.mgproj --bass Bass --drums Drums --out out.mgproj`. It ends with exit code 5, names the track, and there is no
`out.mgproj`.

Planted faults, taken back afterwards: (1) the call of `refuseLocked` removed from `cmdKickLock`: the kick-lock cases and the list
fail; (2) the line of `cmdKickLock` taken out of `tests/cli/song_writers.tsv`: `cli.locks_before_saving_writers` fails and names it.

The results go to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3936-results.md`.
