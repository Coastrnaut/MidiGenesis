# Quickstart: MG-2182

From the slot root, after building the four programs (Release, agent preset, through the build token):

```text
cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^backlog\.cap_0544\."
```

Expected: four tests pass, each printing `<program>: OK`:

1. `backlog.cap_0544.ac01_invalidate_confirmation_on_selection_change`: confirmation of Lead bars 5-8 refused after the
   selection becomes Lead+Bass and after bars 5-7 (`cand.partial.selection_changed`, versions unchanged); the
   re-confirmed preview commits; an unchanged selection commits.
2. `backlog.cap_0544.ac02_timing_lock_allows_velocity`: velocity, articulation and a controller value accepted; move
   and resize refused naming the time lock (also through a song-folder commit).
3. `backlog.cap_0544.ac03_recheck_whole_song_after_merge`: each side clean against the base; the merge lists one
   parallel-fifths finding naming both new parts; refused without approval, stored with it.
4. `backlog.cap_0544.ac04_refuse_similarity_metric_as_objective`: revision objective `originality.max_overlap` refused
   with `orch.revision.screen_objective`; `form.self_similarity_mean` accepted; the loop refuses a located kind
   `screen.near_literal`.

Then the regressions named in plan.md (Testing). No network is used; no provider is configured.
