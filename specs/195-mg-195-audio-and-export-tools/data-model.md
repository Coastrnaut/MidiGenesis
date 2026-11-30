# Data Model: MG-195 Audio and export tools

## Side-effect class `export`

Annotations: readOnlyHint true, destructiveHint false, idempotentHint true, openWorldHint false. Must declare `export.render`; no
other class may declare it; export tools may not declare `candidate.write` or `project.mutate`.

## Export content (export.midi / export.musicxml)

| Field | Rule |
|---|---|
| format | `smf` or `musicxml` |
| mime_type | `audio/midi` or `application/vnd.recordare.musicxml+xml` |
| bytes | 0..180000 (before encoding) |
| sha256 | 64 lowercase hex of the raw bytes |
| base64 / xml | content |
| tracks, notes, ppq (MIDI); version, parts, measures, unsupported[], structure_issues[] (MusicXML) | from the library |
| provenance | {revision, source project or candidate, written_to_disk false} |

## Preview metadata (export.audio_preview)

renderer (`midigenesis-osc-v1`), sample_rate 16000, channels 1, frames, seconds, peak_dbfs, rms_dbfs, clipped_samples, onsets,
notes_rendered, optional wav {mime_type audio/wav, bytes, sha256, base64}, provenance. Inputs: seconds 1..30 (default 8),
include_wav (default false; seconds <= 3).

## Refusal codes

`mcp.export.not_confirmed`, `mcp.export.too_large`, plus target codes (`mcp.workspace.*`, `mcp.inspect.not_open`,
`mcp.inspect.candidate_mismatch`) and library codes (`audio.*`).
