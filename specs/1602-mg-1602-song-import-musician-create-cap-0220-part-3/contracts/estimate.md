# Contract: the estimate

- Core: `analysis::estimateImportedForm(song)` fills empty sections and empty chords and returns how many of each it made. `openSong(bytes, path, {.estimate = true})` calls it.
- `midigenesis_ws import FILE.mid --into DIR --estimate`; for another source: refused, exit 2.
- Studio: check box "Estimate sections and chords" (`developEstimate`) after the import button of "Develop an idea", off at the start.
- A reader that shows a chord shows "estimated" with it; data for the assistant has `"estimated": true` on such chords and no key on others.
- Not changed: the tool `score.harmony` for outside assistants has a fixed output schema without the mark.
