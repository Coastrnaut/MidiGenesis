# Contract: chord note lengths in written MIDI files

For every note of a chord, the written file holds a note-off (or note-on with velocity 0) of the same channel and key at
`start + length` of that note. Files checked: plain song file, production `<name>.mid` and `stems/01-<track>.mid`, bundle
`full_composition.mid`. Re-import of the plain file gives each note its written length.
