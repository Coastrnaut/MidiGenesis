# Quickstart: MG-4278

The list of callers needs no build:

```text
cmake -DROOT=<repository> -P tests/mgl/engine_callers.cmake
```

After a build (a new configure is needed, the tests are new; window tests run offscreen):

```text
ctest --test-dir build/windows-msvc-ninja -C Release -j 8 --timeout 900 -R "engine_callers|engine_swaps|engine_that_played|composer_resume_run|mg2321|untrusted_text_boundary"
```

By hand, with two plans of eight bars in two sections: one with `TRACK BASS { ENGINE bass_walking; ROLE bass; REGISTER C2..G2 }`, one with
`TRACK LEAD { ENGINE expect_phrase_arch; ROLE lead; REGISTER C4..D5 }`.

1. In the studio, load the bass plan in the composer workbench: the message ends with the sentences that name `bass_walking` and `tresillo_bass`.
2. Preview and apply the lead plan in the plan panel with seed 3: the message names `expect_phrase_arch` and `contour_arch` for section B.
3. `midigenesis_ws studio plan diff --mgl lead.mgl --project <song folder> --seed 3 --json`: `engine_swap_count` is 1. With seed 1 it is 0, there is no
   list, and the message in the window is the one of before.

The form of every answer is in [contracts/engine-callers.md](contracts/engine-callers.md).
