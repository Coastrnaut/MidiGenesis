# Quickstart: MG-4859

Build `mg_core_tests`, `mg_qt_tests`, `mg_studio_tests`, `midigenesis_ws` and `midigenesis_ws_mcp` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg4859|mg_4859|held_file|held_folder|mg_4909|file_io|backup|production|audiovisual|av_alignment"
```

Expected: `core.mg4859_held_exports`, `backlog.mg_4859.ac01` to `ac05` (commands) and `ac06` to `ac09` (studio) pass, and the others stay green.
With the code of the commit before the feature, `ac01` to `ac08` are red, except the reading half of `ac03`. `ac09` guards what MG-5245 already gives, so it may be green there.

By hand, not part of the gate: a song in a real OneDrive folder without internet; an export while a real virus scanner reads the folder.

The contract is in [contracts/held-files.md](contracts/held-files.md).
