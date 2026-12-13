# Quickstart: MG-3552

`ctest --preset windows-msvc-release -R "core.opened_song|midi.song_text"` in the final test run. By hand: File > Import MIDI with a file of the album, play it, export production MIDI and look for
program changes in the DAW: there are none.

By hand: In the track manager choose the sound that the track has already and press Set program: the exported file now names it; "none in MIDI files" takes it out again.
