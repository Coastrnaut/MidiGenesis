# Implementation Plan: MG-3545

- `include/midigenesis/composer/song_text.h`
- `src/composer/song_text.cpp` the public functions: limits, lines, the finished song
- `src/composer/song_text_parse.{h,cpp}` lines to patterns and sections
- `src/composer/song_text_play.cpp` sections to notes, in the order of `build_song.py`
- `src/workspace/legacy_import.{h,cpp}` format `songtext`; `src/cli/main.cpp` one line in `loadAny`; `src/gui/mainwindow.{h,cpp}` open dialogs and the report box
- `tests/midi/song_text/` two invented texts, their MIDI files, one faulty text, the check

Mistakes in a line are thrown as a private type inside the reader and caught per line; nothing leaves the reader.

**Constitution check**: core free of Qt, no network, offline, files only read, no new Python. Pass.
