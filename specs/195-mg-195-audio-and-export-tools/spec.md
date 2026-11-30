# Feature Specification: MG-195 Audio and export tools

**Feature Branch**: `worktree-agent-a6be11ea8ebfa5468` (spec directory `195-mg-195-audio-and-export-tools`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-195 Audio and export tools: Expose approved local rendering, preview metadata and bounded export
into workspace. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No arbitrary file
write; explicit confirmation for external export. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What are the tools, class and capability? -> A: `export.midi`, `export.musicxml`, `export.audio_preview`; new side-effect class
  `export` (annotations: read-only, idempotent, not destructive, closed world) and new capability `export.render` added to the closed
  capability set; each tool declares `export.render` + `score.read`. The registry refuses `export.render` on any other class and the
  export class without it.
- Q: How does the user give the explicit confirmation? -> A: A launch option of the server, `--grant export.render`, which the user
  writes into the host's server configuration; the embedding studio may set it programmatically. Default off. The tool context
  carries the decision; every export tool checks it first (`mcp.export.not_confirmed`). MG-196 generalizes this to per-capability
  grants enforced by the server before dispatch.
- Q: What does "bounded export into workspace" mean when nothing is written? -> A: The export stays inside the session's response:
  content (base64 for binary, text for MusicXML) of at most 180000 bytes before encoding, with SHA-256, size and provenance
  (`written_to_disk: false`). Writing a file is out of scope for MCP; the studio's export dialog is the place for it.
- Q: What exactly is rendered for the audio preview? -> A: The first `seconds` (1..30, default 8) of the score (notes starting
  before the window end, cut at it), rendered by the built-in oscillator synthesizer at 16000 Hz, mixed to mono; metadata from the
  library descriptors; optional `include_wav` returns a 16-bit WAV when `seconds` <= 3 (`mcp.export.too_large` otherwise).
- Q: How is "no arbitrary file write" demonstrated? -> A: Tests snapshot every file (name, size, time) under the workspace root and
  the process temp folder used by the fixture before and after all export calls and require equality; every export input schema is
  closed (extra `path`/`destination` arguments refused); tool names and capabilities contain no file or path tokens; a source scan
  test requires that no `src/mcp` file uses a file-writing API (ofstream, fopen, writeFileAtomic, renderWav, exportBundle, filesystem
  create/rename/remove).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export a project or candidate as content, never as a file (Priority: P1)

An assistant connected to MidiGenesis asks for the Standard MIDI File or the MusicXML of an opened project, or of a temporary
candidate, and receives the exported content inside the response (bounded in size, with a checksum). The server never writes a
file, never accepts a destination, folder or file name, and never sends anything anywhere: saving the content is a separate user
action (in the studio, or by the user's assistant host).

**Why this priority**: "No arbitrary file write" is the first half of the acceptance.

**Independent Test**: Export MIDI and MusicXML; decode the returned content and compare it with the library's export of the same
score; list the workspace folder before and after and require it unchanged; check that no export tool accepts any destination
argument; check that the returned MusicXML validates against the official MusicXML 4.0 schema.

**Acceptance Scenarios**:

1. **Given** an opened project, **When** MIDI export is requested, **Then** the returned bytes equal the library's file for the
   same score and the workspace folder is unchanged.
2. **Given** a candidate, **When** MusicXML export is requested, **Then** the returned document is schema-valid MusicXML 4.0 and
   names what could not be exported (percussion parts).
3. **Given** any export request with an extra argument such as a path or destination, **Then** it is refused before anything runs.
4. **Given** content larger than the bound, **Then** a typed refusal and nothing partial.

---

### User Story 2 - Explicit confirmation before anything leaves the server (Priority: P1)

Export content is the user's music leaving the local tool server. Export is therefore off unless the user explicitly enabled it
when starting the server. Without that confirmation every export and audio tool refuses with a typed reason that tells the user how
to enable it, and nothing is rendered.

**Why this priority**: "Explicit confirmation for external export" is the second half of the acceptance.

**Independent Test**: Call each export tool on a server started without the confirmation and check the typed refusal and that
nothing was rendered; repeat with the confirmation and check success.

**Acceptance Scenarios**:

1. **Given** a server without export confirmation, **When** any export or audio tool is called, **Then** it is refused with
   `mcp.export.not_confirmed` and no content is returned.
2. **Given** a server started with the user's confirmation, **Then** the same calls succeed.

---

### User Story 3 - Local audio preview metadata (Priority: P2)

The assistant asks how the first seconds of a project or candidate sound in measurable terms: rendered locally with the built-in
original synthesizer only (no samples, sound fonts, external players or devices), it receives duration, sample rate, peak and
average level, clipped samples and onset count, and optionally a very short WAV clip as content.

**Independent Test**: Request a preview; compare its figures with the library's render and descriptors of the same excerpt; check
the WAV clip decodes to the reported frames; check limits (seconds 1..30, WAV at most 3 s).

**Acceptance Scenarios**:

1. **Given** a project, **When** an 8 s preview is requested, **Then** duration, levels and onsets equal the library's figures.
2. **Given** a WAV request above 3 s, **Then** a typed refusal.

### Edge Cases

- Project with only percussion parts: MusicXML lists them as unsupported and still returns a valid document.
- Silent excerpt (no notes in the window): preview reports silence (-120 dBFS) and zero onsets.
- Unknown or closed session, project not opened, candidate of another project: typed refusals (shared target rules).
- Output over the content bound (180000 bytes for MIDI or MusicXML): `mcp.export.too_large`, nothing returned.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST return the Standard MIDI File of an opened project or candidate as bounded base64 content with size
  and SHA-256, equal to the library's export.
- **FR-002**: The server MUST return MusicXML 4.0 of an opened project or candidate as bounded text with size, SHA-256, parts,
  measures and unsupported material; the document MUST validate against the official MusicXML 4.0 schema.
- **FR-003**: The server MUST render a local audio preview of the first 1..30 seconds with the built-in original synthesizer only and
  return metadata, plus an optional WAV clip of at most 3 seconds.
- **FR-004**: No export or audio tool may accept a path, folder, file name or destination, write any file, play audio or open a
  connection; every result states it was not written to disk.
- **FR-005**: Every export and audio tool MUST refuse (`mcp.export.not_confirmed`) unless the user enabled export when starting the
  server; refusal happens before any rendering.
- **FR-006**: Export tools form their own class (export) with their own capability, distinct from read-only, candidate-write and
  project-mutation tools; they never change a session.

### Key Entities

- **Export content**: format, MIME type, bytes, SHA-256, content (base64 or text), provenance (revision, project or candidate,
  written_to_disk false).
- **Preview metadata**: renderer id, sample rate, channels, frames, seconds, peak and RMS dBFS, clipped samples, onsets, notes
  rendered, optional WAV clip.
- **Export confirmation**: a server setting chosen by the user at launch; off by default.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of export calls leave the workspace folder byte-identical (no file created, changed or removed).
- **SC-002**: 100% of export calls without the user's confirmation are refused and return no content.
- **SC-003**: Exported MIDI equals the library's export in 100% of checked cases; exported MusicXML validates against the MusicXML 4.0
  schema in 100% of checked cases (with a negative control rejected).
- **SC-004**: Preview metadata equals the library's render figures in 100% of checked cases; existing tests stay green in Debug,
  Release and core-only builds.

## Non-goals

- No saving to disk, no user-chosen destinations, no playback, no SoundFont or external synthesizer, no compressed MusicXML, no
  full-length audio export through MCP (the studio's export remains the place for that).

## Assumptions

- MG-015 MIDI writer, MG-100 offline renderer and descriptors, MG-102 MusicXML exporter and its XSD validation script are reused
  unchanged; MG-185 workspace sessions and the MG-194 tools are unchanged.
- The user's confirmation is given on the server command line (part of the host's server configuration that the user edits).
  MG-196 generalizes this to per-capability grants.
