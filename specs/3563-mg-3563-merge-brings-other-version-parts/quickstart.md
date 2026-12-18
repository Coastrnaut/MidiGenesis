# Quickstart: check MG-3563

Build through the build token, then:

```text
ctest --preset agent-ninja-release -R "^ws\.merge_song_parts|merge|promot"
```

Expected: `merge_song_parts_check: OK` and the existing merge tests pass.

Planted cases (see [the contract](contracts/merge-song-parts.md)): the other version changes the tempo, the key with a key change, adds one motif and changes another, changes the metre, adds a region lock; the merged song has the tempo, key and motifs, and `left_out` names `metre` and `region_lock:rl1`. Then: tempo changed on both sides (`both_changed`); a track-only merge (`outside_scope` for tempo and key); a locked section in the current version and a key change (`locked`); a merge with none of these changes (empty list); the report and the plain text of `midigenesis_ws merge` show the list.
