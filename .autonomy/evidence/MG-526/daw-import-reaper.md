# MG-526 DAW-import part: REAPER 7.86 (observed 2026-12-01)

The full record is in `.autonomy/evidence/MG-104/reaper-20261201T2020Z/`. The owner approved it in chat on
2026-12-01: "install REAPER".

This covers only the DAW-import item from MG-526's owner-pending list.
- REAPER 7.86/x64 imported, through Insert Media, the MIDI written by the same SMF writer the guided export uses:
  - a tempo/meter song: 100 BPM, 90 BPM from bar 9, 3/4 from bar 13;
  - its per-track bundle files and production stems.
- REAPER's tempo map matched the independent reader: 90 BPM marker at 32 QN = 19.2 s, 3/4 at 48 QN = 29.866672 s.
  First note positions in seconds also agreed on every track.
- Not covered:
  - the studio's guided export folder itself (that is a GUI path) and the MG-526 gate song file;
  - speaker listening;
  - hardware MIDI or audio device loss.

  These stay owner-pending.
- The ReaSynth render in the run (SHA-256 recorded) shows that REAPER plays the file offline. It is not listening
  evidence.

Update (2026-12-01): REAPER re-import of SMF export version 2: `.autonomy/evidence/MG-104/reaper-20261201T2140Z/`.
All 41 files agree, including the tempo/meter song.
