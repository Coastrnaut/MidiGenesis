# Data Model: MG-3007

- Match (with detail): existing fields plus `shared` (integer, overlap x reference n-grams), `commonness` {status computed|absent, weighted_overlap | reason}, `context` {song: {section, bars [a, b]}, reference: {bars [a, b]}} or {located: false, reason}.
- Report (with detail): `note_source` {kind bundle: file, sha256, screened[], left_out[] | kind project: branch, revision}.
- Passage entry (with clips): `clip` {song: {file, sha256, tracks[], margin_before, margin_after}, reference: {...}}.
- Clip MIDI: one track per listed track (name kept), notes overlapping [start - margin, end + margin] as stored; margin 0..4 bars, default 1, cut at the song edges.
