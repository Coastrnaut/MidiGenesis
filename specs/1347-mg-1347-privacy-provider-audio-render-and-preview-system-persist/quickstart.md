# Quickstart: MG-1347

Prerequisites: a Release build of `mg_qt_tests` and `fake_fluidsynth` (agent-ninja-release preset).

```text
ctest --preset agent-ninja-release -R "backlog\.cap_0061\.|^test_fluidsynth_loader$"
```

Expected: both pass. The new slot runs 50 swap/resolve repetitions; each swapped file resolves as
`soundfont.unapproved`, each restored file as `fluidsynth.ok`, and a settled unchanged file adds no read.

Planted failure: making `fingerprint()` return the remembered entry without the stat and window checks fails the slot on
the first swap.
