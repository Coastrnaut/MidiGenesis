# Contract: muted parts in every export's output (MG-4292)

Song used below: track 2 "Pad" muted with 1 note; no other muted track.

| Path | Where | Exact text |
|---|---|---|
| Window bundle / production / planned | status bar message, after the existing remarks | `; track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there` |
| Window bundle with leave-out (BundleOptions); Guided export with "Leave out muted tracks" (its status text, one line each) | status bar message | `; track 2 'Pad' is muted in the song and is left out of the MIDI files (1 note)` |
| Candidate panel | result text, one line each | `track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there` |
| `studio export --format mid|package|production` | `result.muted_parts[0]` | `... so it plays there (--exclude-muted leaves it out)`; with the option `... is left out of the MIDI files (1 note)` |
| `studio export --format musicxml` | `result.muted_parts[0]` | `... is in the score with its 1 note, so it plays there (--exclude-muted leaves it out)`; with the option `... is left out of the score (1 note)` |
| `studio snapshot --out X.mid` | `result.muted_parts[0]` | `... so it plays there` |
| `studio album export` | `result.muted_parts[0]` | `<track id>: track 2 'Pad' ... so it plays there` |
| `midigenesis_ws export` (text) | standard output, before `exported version` | `muted_part: track 2 'Pad' ... so it plays there` |
| `midigenesis_ws export --json` | `muted_parts[0]` | `track 2 'Pad' ... so it plays there` |
| MCP `export.midi`, `song.export` | `structuredContent.muted_parts[0]` | `track 2 'Pad' ... MIDI files ..., so it plays there` |
| MCP `export.musicxml` | `structuredContent.muted_parts[0]` | `track 2 'Pad' is muted in the song but is in the score with its 1 note, so it plays there` |
| `mgl compile --base B --out X.mid` | standard output, before `wrote` | `muted_part: track N 'Pad' ... so it plays there` |
| `midigenesis_ws album export` (text) | standard output, before `exported N track(s)` | `muted_part: <track id>: track 2 'Pad' ... so it plays there` |
| `midigenesis_ws album export --json` | `muted_parts[0]` | `<track id>: track 2 'Pad' ... so it plays there` |
| `shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`, `pipeline`, `song-from-source` with `--out X.mid`; `av` | standard output, just before the summary line (`song-from-source`: before its first `note:` line) | `muted_part: track 2 'Pad' ... so it plays there` |
| `kick-lock --json --out X.mid` | `muted_parts[0]` | `track 2 'Pad' ... so it plays there` |

Rules: no `muted_parts` field and no line when no part is muted; every other field and line unchanged; written and
returned file bytes unchanged; the field is not part of any written manifest.
