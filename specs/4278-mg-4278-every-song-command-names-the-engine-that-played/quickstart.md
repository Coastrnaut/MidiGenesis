# Quickstart: MG-4278

The list of callers needs no build:

```text
cmake -DROOT=<repository> -P tests/mgl/engine_callers.cmake
```

After a build (a new configure is needed, the tests are new; window tests run offscreen):

```text
ctest --test-dir build/windows-msvc-ninja -C Release -j 8 --timeout 900 -R "engine_callers|engine_swaps_window|engine_swaps_commands"
```

By hand: write a plan with `TRACK BASS { ENGINE bass_walking; ROLE bass; REGISTER C2..G2 }`.

1. In the studio, open the plan panel, preview and apply it: the message ends with the sentence that names `bass_walking` and `tresillo_bass`.
2. `midigenesis_ws studio plan diff --mgl plan.mgl --input <song folder> --json`: `engine_swap_count` is the number of sections.
3. Write `REGISTER C2..C4` and do both again: the message is the one of before, the number is 0 and there is no list.

The form of every answer is in [contracts/engine-callers.md](contracts/engine-callers.md).
