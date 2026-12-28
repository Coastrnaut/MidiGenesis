# Quickstart: A take is kept on the track it was played for

By test: `ctest --preset agent-ninja-release -R "^backlog\.mg5279\."`

By hand, with a MIDI keyboard:

1. Transport > Record arm active track, Ctrl+Shift+R, play three notes.
2. Transport > Record arm active track again: recording ends, the review window opens.
3. Keep recording: the three notes are in the track. Undo takes them back as one step.
4. Record again, arm another track, press Keep recording: the notes are in the first track.
5. Record again, delete the track, press Keep recording: the window says that the track is gone and the recording waits. Undo, Keep recording: the notes are there.
6. Add a track, record into it, Undo the adding, add another track, press Keep recording: refused. Arm any track, press Use the armed track, then Keep recording: the notes are in that track.
