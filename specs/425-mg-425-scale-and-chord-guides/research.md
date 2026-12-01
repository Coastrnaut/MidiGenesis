# Research: MG-425 Scale and chord guides

Sources S618, S619 (docs/research/sources.json; notes in docs/round3/research/scale-and-chord-guides.md).

## Scale highlighting

- Decision: Mark scale rows behind the notes with a dotted pattern and outline tonic rows; toggle with K; follow key changes by bar.
- Rationale: S618 describes highlighting the key tracks of the selected scale in the note editor with a stronger root highlight, toggled with K, and folding to the scale (not adopted).
- Alternatives: Fold to scale (hides rows; out of scope); colour tint only (fails S619).

## Chord tones

- Decision: Mark chord-tone rows over each chord's span with a diagonal pattern, root outlined, symbol label; toggle with J.
- Rationale: S618 has no chord highlighting; the song model already stores chords, so the chord guide is a project decision extending the scale highlight.

## Colour independence

- Decision: Every guide mark has a pattern or outline, and each region a text label; no state is colour-only.
- Rationale: S619 (WCAG 2.2 SC 1.4.1) requires a non-colour signal such as text or patterns alongside colour.
