# Quickstart: MG-3937

Build the targets `midigenesis` and `mg_core_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "locks_before_saving|shape|harmonize|restyle"
```

Expected: all pass. By hand: put a region lock on bars 5 to 8 of one track, then shape another track with `--tempo-map`. The command
ends with exit code 5 and names the lock and the tempo.

Planted faults, taken back afterwards:

1. The old comparison put back in `shape`: the cases for tempo, pedal and expression fail.
2. In `cmdHarmonize` and in `cmdRestyle`, before the check, another key, and then a pedal in bar 1: each run on a song with a region lock on later
   bars is refused; with the old comparison it is written.

The results go to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3937-results.md`.
