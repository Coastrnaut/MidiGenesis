# Contract: the refusal

Exit 2, standard error, no file written or changed. PATH is as typed.

| Case | Text |
|---|---|
| ending | `error: --out PATH would be a MIDI file with the ending of a project (.mgproj); nothing was written. Choose a name that ends in .mid` |
| | `... with the ending of a plan (.mgl) ...`, `... with the ending of a chart (.mgchart) ...` |
| content | `error: --out PATH is a MidiGenesis project, and a MIDI file would replace it; nothing was written. Choose another name that ends in .mid` |
| another name of such a file | `error: --out PATH leads to the plan song.mgl, and a MIDI file would replace it; nothing was written. Choose another name that ends in .mid` (`the project`, `the chart`) |
| `generate`, `mgl compile`: added to all | `; --project FILE.mgproj also saves a project` |
| `shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`, `song-from-source`: added to all | `; a name that ends in .mgproj (small letters) saves a project` |
| `export` with several ports | `the file for port N` in place of `--out` |

Commands: `generate` (not with `--read-back`), `preview`, `pipeline`, `export --out`, `midi-export` of a chart, `mgl compile`, `recipes compose`, and the six above when
the name isn't one for which they save a project or a chart.

Order: MG-4755's "--out is the input file ..." comes first.
