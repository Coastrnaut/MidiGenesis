# Contract: defaultProductionOptions

`ProductionOptions defaultProductionOptions(const std::string& name, int ppq)`
- name = `name`; articulation = builtin "none" map for `ppq`; excludeMuted = false; programChanges = true; songMarks = false;
  lanes, clips, laneReport empty; createFolders = false; test hooks empty.
- Used by `studio export --format production` (before applying its flags) and by the studio window (split b).
- Guarantee: for every song, `exportProductionMidi(song, dir, defaultProductionOptions("song", ppq))` writes the same bytes as
  `studio export --format production` without flags for the revision holding that song.
