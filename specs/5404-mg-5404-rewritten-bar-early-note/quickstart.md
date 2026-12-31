# Quickstart: MG-5404

```text
ctest --preset agent-ninja-release -R "^(core\.owned_bars\.|core\.early_note\.|cli\.patch_keeps_next_bar|core\.engine_that_played|core\.durable_critique)"
```

By hand: make a song from the plan in `tests/cli/patch_keeps_next_bar.cmake`, apply its patch with `midigenesis mgl patch`, and read bar 2.
Expected: the early first note of bar 2 is unchanged. With `"early_notes": 0` in the patch it is gone, as before the change.
