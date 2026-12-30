# Quickstart: MG-4856

Build `mg_qt_tests`, `mg_core_tests`, `mg_studio_tests`, `midigenesis_studio`, `midigenesis_studio_core`, `midigenesis_ws` and
`midigenesis_ws_mcp` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg4856|mg4049|recovery_every_door|start_screen|enter_key|mg_4353|mg_4499|api_verb_route|mg4803|mg5309|studio_own_profile|mg5235"
```

Expected: `backlog.mg4856.ac01` to `ac07`, `cli.mg4856_opening_is_safe` and `studio.mg4856_opening_is_safe` pass and the others stay green.

Plants (patch files outside the repository, in `C:/GIT/MidiGenesis-tmp/w-4856/plants/`; apply, build, run, revert):

| Plant | Red tests |
|---|---|
| `4856-p1-open-creates` | ac01, ac02, ac03, ac05, ac07, studio.mg4856_opening_is_safe |
| `4856-p2-mcp-creates` | cli.mg4856_opening_is_safe |
| `4856-p3-unfinished-not-seen` | ac03, studio.mg4856_opening_is_safe, cli.mg4856_opening_is_safe |
| `4856-p4-journal-ignored` | ac06 |
| `4856-p5-new-song-refused` | ac04 |
| `4856-p6-launch-option-lost` | ac02, studio.mg4856_opening_is_safe |

By hand, not part of the gate: open a song in a real OneDrive folder before it has been fetched.

The contract is in [contracts/ways-to-a-song.md](contracts/ways-to-a-song.md).
