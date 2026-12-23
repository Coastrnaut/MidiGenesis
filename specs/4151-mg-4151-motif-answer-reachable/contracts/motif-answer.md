# Contract: MG-4151

## `studio motif answer`
`--track ID --start-bar A --end-bar B --at-bar T (--semitones N | --steps N) [--allow-octave]` with `--base-revision ID`
or `--dry-run`. Output `result`: `proposal {id, candidate_branch, candidate_hash}` (absent on --dry-run), `base_revision`,
`track`, `relation`, `holds`, `notes`, `report` (the relation report text). `warnings`: the left-key warnings.
Refusals: `studio.validation.motif` for bad input and empty source bars, `ws.service.locked` for locks, `motif.range` as
the library gives it; message ends "; nothing was written".

## Develop idea panel
Controls (accessible names): "Answer from bar", "Answer to bar", "Answer at bar", "Answer interval in semitones",
"Answer motif". The panel's track list chooses the part. A pending proposal; the report label (`developAnswerReport`)
shows the report text; a refusal shows "No answer: <reason>" in the status label.
