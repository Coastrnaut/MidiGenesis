# Feature Specification: Bundle manifest names the renderer, SoundFont and versions (MG-3483)

**Feature Branch**: `feat/r7-g090-export` (spec folder `specs/3483-mg-3483-bundle-renderer-identity`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger row MG-3483: scope "src/export/package.cpp writes the identity text; only the preview in the window is
tested". AC-1: "The bundle's preview entry lists the renderer, the SoundFont with its hash, and both versions." AC-2: "A
bundle made with another SoundFont has a different entry; a planted bundle without the entry fails bundle_safety_check".
Predecessor MG-1041 (bundle staging and repeat-export byte identity, passed). Started under owner decisions 311 and 323,
group R7-G090.

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is a reversible lead decision with the conservative option.

- Q: Does the bundle check also compare the renderer name in the entry with the renderer name in the SoundFont record? → A: Yes. Name, SoundFont name and SoundFont hash must all equal the record's; any difference fails with `bundle.changed` naming both values (FR-006).
- Q: Should an older bundle that has a SoundFont record but no renderer entry still pass the check? → A: No. AC-2 says a bundle without the entry fails; the message says the renderer entry is missing so the person can re-export (Assumptions).
- Q: Does this item add a new command or change the record file beside the sound? → A: No. The existing check (used by the CLI before bundle commands, MG-2609) gains the rule; the MG-3522 record stays as it is (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The bundle says which renderer and SoundFont made its preview (Priority: P1)

A person exports a production bundle with sound, using the user-installed FluidSynth and an approved SoundFont. The
bundle's list of contents (its manifest) has a preview entry that names the renderer, the renderer's version, the
SoundFont's file name, its SHA-256 hash and the SoundFont file's own version. Months later, the person (or anyone they
share the bundle with) can tell exactly which renderer and which SoundFont made `preview.wav`, without the setup that
made it.

**Why this priority**: it is AC-1, the whole value of the item: today the manifest only carries a short instrument-set
name, and a sound depends on both the renderer and the SoundFont.

**Independent Test**: export a bundle with a test sound backend that reports a SoundFont (a planted SoundFont header,
no real FluidSynth); the manifest's preview entry holds the renderer name, the renderer version, the SoundFont name, its
hash and its version.

**Acceptance Scenarios**:

1. **Given** a sound backend that reports renderer version "2.3.4" and plays the SoundFont `planted.sf2` with a known
   SHA-256 and file version 2.01, **When** a bundle is exported with sound, **Then** manifest.json's preview entry lists
   the renderer name, renderer version "2.3.4", the SoundFont name `planted.sf2`, its SHA-256 and the version "2.01".
2. **Given** a SoundFont whose version cannot be read (no readable version field in its header), **When** a bundle is
   exported with it, **Then** the entry's SoundFont version reads `unknown` and the export still succeeds.
3. **Given** a backend that does not report its version, **When** a bundle is exported with a SoundFont, **Then** the
   renderer version reads `unknown`.

---

### User Story 2 - Another SoundFont gives another entry, and a missing entry is found (Priority: P1)

A bundle whose preview was made with one SoundFont must not look like one made with another, and a bundle whose preview
has a SoundFont record (MG-3522) but no renderer entry in its manifest, or an entry naming another SoundFont, must fail
the bundle check, so a hand-edited or older bundle cannot pass as fully described.

**Why this priority**: AC-2; without the check the entry is only informational and a removed or swapped entry goes
unnoticed.

**Independent Test**: export the same song with two SoundFonts that differ only in their bytes; the two preview entries
differ. Plant a bundle without the entry and one with the entry naming another SoundFont; the bundle check refuses both
with a named reason.

**Acceptance Scenarios**:

1. **Given** two exports of the same song, one with SoundFont A and one with SoundFont B, **When** their manifests are
   compared, **Then** the preview entries differ (the SoundFont hash at least).
2. **Given** an exported bundle with a SoundFont whose manifest has the preview entry removed and its file list left
   consistent, **When** the bundle check runs, **Then** it fails with code `bundle.changed` and a message naming the
   missing renderer entry.
3. **Given** an exported bundle whose preview entry names a SoundFont hash other than the one in
   `preview.wav.soundfont.json`, **When** the bundle check runs, **Then** it fails and names both hashes.
4. **Given** an unchanged exported bundle with a SoundFont, **When** the bundle check runs, **Then** it passes.

---

### User Story 3 - Bundles without a SoundFont stay exactly as they were (Priority: P1)

A person exporting with the built-in oscillator sound (no SoundFont), or without sound, gets byte-for-byte the same
bundle as before this feature.

**Why this priority**: the owner's export rule: existing projects keep their export bytes and every golden stays
byte-identical.

**Independent Test**: export a bundle with the oscillator and one without sound; every file's bytes equal those
produced before the change (existing golden and byte-identity tests unchanged and green).

**Acceptance Scenarios**:

1. **Given** a bundle exported with the oscillator sound, **When** its manifest is read, **Then** it has no renderer
   entry and its bytes are unchanged.
2. **Given** an oscillator bundle, **When** the bundle check runs, **Then** it passes as before (the entry is required
   only when a SoundFont record is present).

### Edge Cases

- The SoundFont file is shorter than its version field, or its first chunk is not the information list: version
  `unknown`, never a failure of the export.
- The SoundFont record file (`preview.wav.soundfont.json`) cannot be parsed during the check: the check fails with a
  named reason (the record is listed in the manifest, so its hash is checked first).
- A bundle of another kind, or a folder without a manifest: the check behaves as before (passes).
- Repeat export with the same backend and SoundFont: the entry has the same bytes (MG-1041 byte identity holds).
- The renderer version string holds a path or a very long text: it is recorded as given by the renderer, cut to 64
  bytes, never a folder path from the person's machine.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the bundle's preview sound is made by a backend that plays a SoundFont, the manifest's preview entry
  (`audio`) MUST hold a `renderer` object with: `name` (the name recorded with the render, as in the MG-3522 record),
  `version` (the renderer's version text cut at 64 bytes without splitting a character, or `unknown`), and `soundfont` with `name` (file name only), `sha256`
  (lower-case hex) and `version` (the SoundFont file's format version "major.minor" with two-digit minor, or `unknown`).
- **FR-002**: The SoundFont version MUST be read from the SoundFont file's header (its information list's version
  field) without loading the sound data and without any new dependency; any unreadable or missing field gives `unknown`.
- **FR-003**: When no SoundFont is played (oscillator or no sound), the manifest MUST NOT gain any field; its bytes stay
  identical to those before this feature.
- **FR-004**: The renderer entry MUST be deterministic: the same backend, SoundFont and song give the same manifest
  bytes; no time stamp, no folder path.
- **FR-005**: The bundle check MUST fail with code `bundle.changed` when the bundle's manifest lists
  `preview.wav.soundfont.json` but its preview entry has no renderer entry, or the entry lacks any of the fields of
  FR-001.
- **FR-006**: The bundle check MUST fail with code `bundle.changed` when the renderer entry's renderer name, SoundFont
  name or SoundFont hash differs from the SoundFont record's; the message names both values.
- **FR-007**: The bundle check MUST keep passing for oscillator bundles, bundles without sound, folders without a
  manifest and manifests of another kind, as before.
- **FR-008**: The MG-3522 SoundFont record schema and bytes, the MIDI export bytes and every existing golden MUST stay
  unchanged.
- **FR-009**: The feature MUST stay in the Qt-free core and be tested without a real FluidSynth or SoundFont: a test
  backend reporting a SoundFont and a planted SoundFont header.

### Key Entities

- **Renderer entry**: part of the bundle manifest's preview entry; renderer name, renderer version, SoundFont name,
  SoundFont SHA-256 and SoundFont version.
- **SoundFont record** (MG-3522, unchanged): `preview.wav.soundfont.json`, the SoundFont name, hash and licence beside
  the sound file; the reference the check compares with.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of bundles exported with a SoundFont carry all five renderer entry values (AC-1), shown by the test.
- **SC-002**: Two exports of one song with two different SoundFonts give two different entries; a repeat export with
  the same SoundFont gives the same bytes (AC-2, MG-1041).
- **SC-003**: Both planted bundles (entry removed; entry naming another SoundFont) are refused by the bundle check, and
  the unchanged bundle passes: 2 of 2 planted faults caught, 0 false refusals.
- **SC-004**: 0 existing goldens or oscillator bundle bytes change.

## Assumptions

- "Both versions" means the renderer's version and the SoundFont file's version (the format version in its header);
  the product's own version is already in generation_settings.json and is build-dependent, so it is not put in the
  byte-identical manifest.
- The renderer name and SoundFont name/hash come from the same source as the MG-3522 record, so the two always agree
  for a fresh export.
- Older bundles exported with a SoundFont before this feature have the record but no entry, so they now fail the bundle
  check; this is the intended reading of AC-2 (a bundle without the entry fails) and is stated in the check's message.
- The window preview mentioned in the ledger scope is already tested; this item adds the manifest test only.
