# Quickstart: MG-4946

Build `mg_qt_tests` and `mg_core_tests` (Release), then:

```text
ctest --preset agent-ninja-release -R "mg_4946|library"
```

Expected: `backlog.mg_4946.ac01_library_finds_older_song` passes and the library's other tests stay green.

Plants (patch files outside the repository, in `C:/GIT/MidiGenesis-tmp/w-4856/plants/`; apply, build, run, revert):

| Plant | Red test |
|---|---|
| `4946-p1-remembered-place-unreadable` | ac01_library_finds_older_song |
| `4946-p2-older-not-listed` | ac01_library_finds_older_song |

The contract is in [contracts/library-answers.md](contracts/library-answers.md).
