# Quickstart: MG-4274

After a build (a new configure is needed, two tests are new):

```text
ctest --test-dir build/windows-msvc-ninja -C Release -j 8 --timeout 900 -R "engine_that_played|auto_engine_swaps"
```

By hand: write a plan with `TRACK BASS { ENGINE bass_walking; ROLE bass; REGISTER C2..G2 }`, make a song of it with the tool
workspace.create_song, and read `engine_swaps` in the answer: asked `bass_walking`, played `tresillo_bass`, and `engine_swap_count` is the number of
sections. With `REGISTER C2..C4` the number is 0 and the list is absent.
The form of the field is in [contracts/engine-swaps.md](contracts/engine-swaps.md).
