# Contract: reading the sound rules mark

`mgl::soundRulesOfSong(song metadata) -> 1 | 2 | 3`, in `midigenesis/mgl/replay.h`. The table is in [data-model.md](../data-model.md).
It never fails.

Users: `mgl::storedCompile` (so `studio song replay` and `midigenesis_ws check-archive`) and `studio reproduce` for a song's own
plan. Nothing else may read the mark to choose the rules of a replay.

The reports `mg.studio.song_replay/1` and the archive check keep their fields and texts.
