# Quickstart: MG-2177

Build (slot root, through the build token): target `mg_core_tests`.

Run:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0541\.|core\.inspector_findings$|core\.findings_repair)"
```

Expected: `backlog.cap_0541.ac01_import_map_names_source_track` prints `inspector_findings_check: OK`. It builds a planted
format 1 file in memory (track 1 conductor, track 2 "bass" with a note at tick 0 that runs to its end, track 3 "keys" with
a note-on at tick 0 and no note-off), imports it, and checks: the report map; the finding names source track 3 "keys" and
the note of the keys part; a save/load round trip keeps `source_track`; a song without import saves without the key.
