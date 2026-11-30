# Contract: MG-195 audio and export tools

Class `export` (readOnlyHint true, idempotentHint true, destructiveHint false, openWorldHint false); capabilities `export.render`,
`score.read`. Input: `session_id`, `project_id`, optional `candidate_id` (closed schema; no path, folder, file name or destination).

| Tool | Extra input | Output |
|---|---|---|
| `export.midi` | - | format smf, mime_type, bytes (<= 180000), sha256, base64, tracks, notes, ppq, provenance |
| `export.musicxml` | - | format musicxml, version 4.0, mime_type, bytes (<= 180000), sha256, xml, parts, measures, unsupported, structure_issues, provenance |
| `export.audio_preview` | seconds 1..30 (8), include_wav | renderer, sample_rate 16000, channels 1, frames, seconds, peak_dbfs, rms_dbfs, clipped_samples, onsets, notes_rendered, wav?, provenance |

Rules:

1. Confirmation first: unless the server was started with the user's export grant, every tool returns `isError` with
   `mcp.export.not_confirmed` before resolving the target or rendering.
2. Nothing is written, played or sent; `provenance.written_to_disk` is always false.
3. Content above 180000 bytes, or `include_wav` with `seconds` > 3, is refused with `mcp.export.too_large`.
4. The MIDI bytes equal `midi::writeSmf(midi::compositionToSmf(score))`; the MusicXML text equals `exporter::toMusicXml(score).xml`.
5. Preview: notes starting before `seconds` (cut at it), sections dropped, oscillator render at 16 kHz with 0.25 s tail, averaged to
   mono, trimmed to `seconds`; metadata from `audio::describe`.
