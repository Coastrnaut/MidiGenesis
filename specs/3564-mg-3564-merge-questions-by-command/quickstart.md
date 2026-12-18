# Quickstart: check MG-3564

Build through the build token, then:

```text
ctest --preset agent-ninja-release -R "r6_studio_branch"
```

Expected: `core.r6_studio_branch` and `cli.r6_studio_branch` pass, including the window-question cases:

1. `--track <Lead>` on the clean fixture takes the Lead changes (scope as the window's active track).
2. `--bars 2-2` takes only the bar-2 change; `--bars 3-3` takes none.
3. `--track` with `--bars`: usage error, nothing written.
4. Conflict fixture, `--answers note:<id>=take_incoming`: stored, the note has the branch's value, `answered` lists it.
5. `--answers *=keep_current`: stored with the current value.
6. `--answers note:999=take_incoming`: `ws.merge.resolution`, nothing written.
7. `midigenesis_ws merge ... --answers ... --apply` stores the same song as `studio branch merge` with the same answers.
