# Research: Note release velocity is kept

## Where it is lost today

`smfToComposition` (src/midi/smf.cpp) pairs note-offs with note-ons and counts a note-off whose value is neither 0 nor 64 (`ImportReport::releaseVelocities`, MG-1604); `openSong` reports it as `import.release_velocity`. The writer (`compositionToSmf`) writes 64 on every note-off. Production export, album export and the workspace export all go through that writer.

## Who reads MIDI files

openSong callers: the studio's MIDI import (mainwindow), the workspace legacy import (`midigenesis_ws import`, readLegacy), `midigenesis` main (inspection), suggest (reference file), chart identity (denominators), midi re-import (a self check). `smfToComposition` also serves the MGL decompiler.

- **Decision**: keep the value only on the studio import and `midigenesis_ws import`, through an option that is off by default.
- **Rationale**: those are the person's songs, where the loss is named; the lead's guard rail forbids any change to chart exports, scores or delivered bytes, and the other readers feed charts, analysis or checks.
- **Alternatives considered**: always keep it (would let a chart or decompile path carry values into a written song from an outside file).

## Stored form

- **Decision**: a ninth element on the compact note array, written only when non-zero.
- **Rationale**: songs without one keep their exact JSON, so envelope and content hashes stay; older readers ignore extra elements (they read `a.size() > 7`).

## 64 and 0

- **Decision**: not kept; they are the usual end. A kept value is 1..127 except 64.
