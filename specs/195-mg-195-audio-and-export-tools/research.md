# Research: MG-195 Audio and export tools

## R1 Delivery of export content

- Decision: return export content in the tool result: base64 (RFC 4648 section 4 alphabet, padded) for binary SMF/WAV, plain text
  for MusicXML, each with byte size and SHA-256. The MCP tools page (docs/mcp/protocol.md P6/P8, accessed 2026-11-30) defines tool
  results as content blocks plus `structuredContent`; binary data in MCP is always base64-encoded.
- Rationale: no file write and no destination argument means no path can ever be abused; the client decides what to keep.
- Alternatives: writing to a workspace export folder (rejected: a write surface for model-chosen names; the studio export dialog
  already handles safe naming and atomic writes); `resource_link` results (rejected for now: needs resources, MG-197).

## R2 Confirmation model

- Decision: export is off by default; the user enables it with a launch option in the host configuration
  (`--grant export.render`); the embedding studio can set the server option. The check runs before any rendering.
- Rationale: the MCP model is user-controlled configuration of servers; a model cannot change command-line options. Per-call
  elicitation would require the server to send requests to the client, which this server never does (MG-184).
- Alternatives: a `confirm: true` argument (rejected: the model could set it itself).

## R3 Size bounds

- Decision: 180000 bytes before encoding (base64 ~ 240000 characters), under the 256 KiB result guard; preview WAV at 16000 Hz
  mono 16-bit for at most 3 s (96044 bytes); preview metadata for up to 30 s.
- Rationale: Claude Code warns above 10,000 output tokens (P9); larger exports belong in the studio.

## R4 Renderer

- Decision: the MG-100 original oscillator synthesizer (`midigenesis-osc-v1`) only; no SoundFont/FluidSynth path (MG-098 stays
  gated in the studio), no playback device.

## R5 MusicXML validity

- Decision: the MCP tool returns exactly `exporter::toMusicXml` output; a CTest writes that returned text into the build tree via a
  test helper and validates it with the vendored MusicXML 4.0 XSD (`scripts/validate_musicxml.ps1`, MSXML 6, offline), with a
  negative control, mirroring `export.musicxml_xsd`.
