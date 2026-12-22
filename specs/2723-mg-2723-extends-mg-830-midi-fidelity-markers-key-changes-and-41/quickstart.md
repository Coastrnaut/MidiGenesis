# Quickstart: MG-2723

Build mg_core_tests and midigenesis through the build token, then run
`ctest --preset agent-ninja-release -R "^backlog\.r8_450\."`. Expected: ac01..ac05 pass.

- ac01: plan round trip with plan marks and song marks; without plan marks energy and tension are 0.5.
- ac02: MIDI and MusicXML of a marked song read back to the same six fields; unmarked reads nothing.
- ac03: the AI-involvement mark is in the exported MIDI of a marked song (full_composition.mid and every per-track file of the bundle; the production route takes no mark).
- ac04: it is a text meta event (0x01) and the licence the copyright event (0x02) at tick 0 of the first track.
- ac05: the reader's JSON is the machine-readable form; damaged plan marks give import.plan_mark_ignored.
