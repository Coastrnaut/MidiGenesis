# MG-398 Context inspector: research notes

Round 3 research note (one file per feature). New source S722 is registered in docs/lab/engineering/research/sources.json and
docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetch). Claims are paraphrased. Nothing was
downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S722 | Apple, Logic Pro 10.2.1 Help: Inspector | Inspector overview | The inspector shows and edits parameters of the selected region, track and other items; what it shows depends on the selection and on the focused working area. | One inspector that follows the shared selection (notes, range, active track) is a familiar convention and avoids one property panel per object type. | Separate panels per object type; properties only in the track manager. | `core.shell_inspector`, `test_context_inspector` |

## Design summary

`mg::shell::inspect` (Qt-free) reads a copy of the window's single shared selection (MG-434/435/419: tracks with an
active track, one range, note IDs) and the published song, and reports the most specific kind: selected notes that
still exist, else the range, else the active track, else nothing. It lists properties (counts, pitch and velocity
ranges, positions as bar.beat.tick, track name, role, channel, instrument, mute, solo, lock) and lock lines as text
(locked notes, locked tracks, region locks with their reason, locked sections and chords in a range). Selected notes
that no longer exist are counted, never edited.

`mg::shell::applyInspectorEdit` is the pure operation of one inspector edit (velocity, transpose, lock/unlock notes,
rename, instrument, lock/unlock track). It works on a copy, refuses locked notes, locked tracks and region-locked
material with a reason, and leaves the song unchanged on every refusal. The studio applies each edit through
`StudioDocument::apply`, so in a song workspace it is one compare-and-commit version (manual edit, or lock change when
a lock flag changes) and the workspace service checks locks and the base revision again.

## Limits

Automated evidence only (randomized oracle and a real temporary workspace). No usability claim; no owner walkthrough.
