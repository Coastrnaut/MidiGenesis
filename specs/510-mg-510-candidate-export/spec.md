# Feature Specification: MG-510 Candidate export

**Feature Branch**: `worktree-agent-ac3a196cae6b5c601` (spec directory `510-mg-510-candidate-export`)

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-510 Candidate export: Export selected alternative MIDI/WAV/bundle without changing current song. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Manifest ties export to exact revision/candidate; no overwrites. Preserve existing functionality and approved Round 3 decisions."

**Design basis**: autocreator.md section 5 (MIDI, JSON and WAV exports are derivatives of the project database, never second
masters; no keys, account e-mail or personal paths in exports) and constitution IV (saves and exports are atomic; original
files are never overwritten). Builds on MG-507 (alternative origin), the Standard MIDI File writer, the built-in original
offline renderer (instrument set `midigenesis-osc-v1`) and the MG-353 stored ZIP container.

## Clarifications

### Session 2026-12-01

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: Which files does an export write? → A: `<base>.mid` (MIDI chosen), `<base>.wav` (WAV chosen), `<base>.bundle.zip`
  (bundle chosen; always holds `<base>.mid`, `<base>.wav` and `manifest.json` of those two entries) and always
  `<base>.manifest.json` listing every other written file; the manifest is written last.
- Q: How is "no overwrite" guaranteed rather than just checked? → A: All names are checked before writing; each file is
  written fully to a hidden temporary name in the same folder and published with a hard link, which fails when the final
  name exists; where hard links are unavailable a checked rename is used (a small race window, documented). A failure
  deletes only files this export published.
- Q: How is "manifest ties export to exact revision/candidate" demonstrated? → A: The test parses the manifest and compares
  the version id, sequence, content hash and score hash with the exported version, the candidate/record fields with the
  MG-363 record, the origin fields with the MG-507 origin, and recomputes every SHA-256; altering one byte of a file makes
  verification report it.
- Q: Is overwrite with explicit consent offered? → A: No (non-goal); a free base name (`<base>-2`, ...) is suggested.
  The task brief permits consent-based overwriting but does not require it; refusing is the safer reversible default.
- Q: How is "workspace unchanged" shown? → A: Max sequence, branch records, event count, decision count and blob count and
  bytes are identical before and after every export and refusal.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Export a candidate or alternative to listen elsewhere (Priority: P1)

The musician wants to take a candidate (or an alternative kept from one) into another tool or share a rough render. They
export it as MIDI and/or WAV, or as one bundle, to a folder. The song in the workspace does not change.

**Why this priority**: Comparison continues outside the studio (DAW, phone); the export must be the exact version chosen.

**Independent Test**: Export a candidate as MIDI, WAV and bundle into an empty folder; the files exist, the MIDI parses to
the candidate's music, the WAV is a valid render, and the workspace (versions, branches, records, stored content) is
identical before and after.

**Acceptance Scenarios**:

1. **Given** a selected candidate, **When** the person exports MIDI and WAV, **Then** both files and a manifest are written
   and the workspace is unchanged.
2. **Given** an alternative kept from a candidate, **When** it is exported, **Then** the manifest names the alternative's
   version and also the candidate it was kept from.

---

### User Story 2 - The manifest ties files to the exact version (Priority: P1)

Later, the musician (or anyone with the files) can tell exactly which version of which song the files came from, and
whether the files are intact.

**Acceptance Scenarios**:

1. **Given** an export, **Then** the manifest names the workspace, version id and sequence, branch, content and score
   identities, author/assistant role and provider label, the candidate record when known, main's version at export time,
   the export time and every file's name, size and digest.
2. **Given** an export, **When** one file is altered or removed, **Then** verification reports that file.
3. **Given** a bundle, **Then** it contains the MIDI file, the WAV and its own manifest of those entries.

---

### User Story 3 - Never overwrite (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a folder that already contains any file the export would write, **When** exporting, **Then** nothing is
   written and the existing files are byte-identical; a free name is suggested.
2. **Given** a failure part-way through, **Then** only files this export created are removed; existing files are untouched.

### Edge Cases

- The content the person saw differs from the stored version (expected identity mismatch): refused, nothing written.
- Folder missing or not a folder; empty or unsafe base name (path separators, reserved names, traversal): refused or
  sanitized to a safe file name.
- Exporting main, a person's alternative or a named version: allowed (the manifest then has no candidate fields).
- Very long songs: the renderer's own bound applies; failure writes nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to export a selected version (candidate, alternative, branch head or named version),
  verified against the content identity they saw, as any combination of Standard MIDI File, WAV and a single bundle.
- **FR-002**: Exporting MUST NOT change the workspace in any way.
- **FR-003**: Every export MUST write a manifest that ties the files to the exact version (FR fields per US2/AC1) and lists
  every written file with size and SHA-256 digest; manifests name files only, never folders or personal paths.
- **FR-004**: The system MUST verify an export by recomputing the size and digest of every file the manifest lists.
- **FR-005**: An export MUST never overwrite an existing file: all target names are checked first, each file is written
  completely under a temporary name and published under its final name without a replace path; a failure removes only
  files this export created.
- **FR-006**: The system MUST suggest a free base name when the chosen one is taken.
- **FR-007**: The studio MUST offer Export (Alt+X) for the selected candidate with MIDI/WAV/bundle choices, a folder and a
  base name, keyboard accessible, and report what was written.

### Non-functional Requirements

- **NFR-001**: Core logic Qt-free and network-free; no schema migration; offline renderer only (no SoundFont download).
- **NFR-002**: No credentials, prompts, transcripts, e-mail or personal paths in any exported file.
- **NFR-003**: Evidence under `.autonomy/evidence/MG-510/`.

### Error states

| Situation | Code | Written |
|---|---|---|
| No format, empty base name, no expected identity | `cand.export.request` | nothing |
| Folder missing / not a folder | `cand.export.folder` | nothing |
| A target name exists | `cand.export.exists` | nothing |
| I/O failure part-way | `cand.export.io` | only this export's files removed |
| Content differs from what was seen | `ws.promote.hash` | nothing |
| Version unresolvable | `ws.service.revision`, `ws.version.*`, `ws.merge.unknown` | nothing |
| Render bound exceeded | `audio.*` | nothing |

### Key Entities

- **Export request**: version reference, expected identity, folder, base name, formats.
- **Export manifest**: provenance fields plus the file list (name, kind, bytes, SHA-256); bundle entries for a bundle.
- **Verification result**: ok, problems, version and content identity read from the manifest.

### Non-goals

- Overwrite with consent (not offered; a free name is suggested instead).
- SoundFont or external synthesizer renders; stems; MusicXML (existing exporters remain available elsewhere).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of tested exports the workspace is byte-identical before and after.
- **SC-002**: In 100% of tested exports the manifest's version and content identity equal the exported version, and every
  listed digest verifies; any altered file is reported.
- **SC-003**: 0 existing files are modified in every tested collision and failure case.
- **SC-004**: An export takes at most three primary actions (choose formats, folder/name, export).

## Assumptions

- WAV renders use the built-in original oscillator synthesizer (instrument set recorded in the manifest); they are
  previews, not production renders.
- The bundle is a stored ZIP container (MG-353 format) readable by any ZIP tool.
