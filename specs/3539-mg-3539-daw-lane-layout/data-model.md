# Data model: DAW lane layout

| Field | Rule |
|---|---|
| schema, version | `mg.daw_layout`, 1 |
| name | a-z, 0-9 and `-`, 1 to 40 characters |
| title | 1 to 80 characters |
| lanes | 1 to 64, unique numbers, unique names, written in number order |
| lane.number | 1 to 99 |
| lane.name | 1 to 48 characters, no control characters |
| lane.description | up to 120 characters, for the musician |
| lane.roles | track roles of the program, or empty |
| lane.drums | any of kick, snare, hats, cymbals, toms, percussion; each group in at most one lane |
| lane.words | up to 24 phrases of 1 to 48 characters |
| lane.color | `#RRGGBB` or absent |
| lane.range | low and high, 0 to 127, low not above high |
| lane.note_map | from, to and optionally a word of the part's name; each `from` once per word |
| lane.key_switches | key, name, and an articulation or a word |
