# Data model: MG-3552

**Mark of a track**: metadata entry `preview.sound.<track id>` = the program that the app chose, counted from 0. It exists only for tracks whose file names no program.

| Event | Mark | Program in exported files |
|-------|------|---------------------------|
| A song text or MIDI file without a program for the track is opened | set | none |
| Somebody chooses a sound, also the same one or the piano | removed | the chosen one |
| "none" is chosen | set, with the present sound | none |
| A song is made from this song, a lane export | goes with the track | none |
| A new part is added to a song with marks | set | none |
| The track is removed | removed | - |
| Two versions are merged | follows the version that changed it (amendment 001) | as in that version |
