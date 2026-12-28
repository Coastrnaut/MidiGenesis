# Quickstart

```bash
ctest --test-dir build/t-core -C Release -R 'mg5271|mgl_patch_flow|mg4160|engine_swaps_commands' --output-on-failure
```

Expected: all green. On the unchanged program with only the tests that need no new module added, `cli.mg5271_failed_save` and
`core.mg5271_killed_command` are red.
