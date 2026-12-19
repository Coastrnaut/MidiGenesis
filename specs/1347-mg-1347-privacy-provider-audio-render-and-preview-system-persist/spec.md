# Feature Specification: A SoundFont approval follows the file's content

**Feature Branch**: `feat/g003-privacy` (group branch; spec folder `1347-mg-1347-privacy-provider-audio-render-and-preview-system-persist`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-1347 Privacy/provider: audio render and preview, system: persist. AC-1: revoke soundfont
approval on content change: swap gives soundfont.unapproved; test stable over 50 runs. Test
backlog.cap_0061.ac01_revoke_soundfont_approval_content_ch [fail: planted: the revoke-on-content-change step is skipped,
so the swapped file stays approved]."

## Context

A SoundFont is used for previews and renders only after the person reviewed its licence and recorded an approval
(MG-294). The approval names the file's content fingerprint (SHA-256), not its path. To avoid re-reading a large file on
every preview, the studio remembers each file's fingerprint keyed on its path, size and modification time. A file whose
content is replaced by another of the same size within one timestamp tick, or by a copy that keeps the old timestamp,
looks unchanged to that memory, so the old approval is reused for content nobody reviewed. The existing check works
around this by writing content of a different length.

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: Does "stable over 50 runs" mean 50 repetitions inside one check run, or 50 separate runs of the check? → A: 50
  swap/resolve repetitions inside one run of the check, all of which must hold (a separate repeat run is not needed).
- Q: How does the check observe that an unchanged file is not re-read (SC-003)? → A: through a count of full SoundFont
  reads that the loader exposes for checks (read-only figure, no behaviour attached).
- Q: Does the person see anything new when an approval stops matching? → A: no new screen: the existing
  `soundfont.unapproved` fallback banner and reason (with the new fingerprint) are shown, as for any unapproved file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Swapped content is no longer approved (Priority: P1)

A person approved a SoundFont. Later the file at the same path is replaced by different content (same size, and the
same modification time). The next preview or render does not use FluidSynth with it: it reports `soundfont.unapproved`
and plays with the built-in oscillator instruments, announced as a fallback.

**Why this priority**: it is the acceptance item; an approval that survives a content swap defeats the licence review.

**Independent Test**: approve a file, resolve the backend (approved), swap the content keeping size and timestamp,
resolve again: `soundfont.unapproved`. Repeated 50 times in one run, every repetition must give the same result.

**Acceptance Scenarios**:

1. **Given** an approved SoundFont that was just resolved as approved, **When** within the 2-second safety window its
   content is replaced by different
   bytes of the same size and its modification time is set back to the old value, **Then** the next resolution reports
   `soundfont.unapproved`, does not use FluidSynth and names the new fingerprint.
2. **Given** the same swap repeated 50 times in one run (alternating approved and unapproved content), **Then** every
   resolution matches the content present at that moment (50 of 50).
3. **Given** the original approved content is put back, **Then** the resolution is approved again (the approval itself
   is not deleted; it simply no longer matches the swapped content).

### User Story 2 - Unchanged files are not re-read needlessly (Priority: P2)

**Acceptance Scenarios**:

1. **Given** an approved SoundFont whose content and timestamps have not changed since a fingerprint older than the
   timestamp-granularity window was taken, **When** it is resolved again, **Then** the remembered fingerprint is reused
   (no full re-read).

### Edge Cases

- The file is replaced while being read: the fingerprint read is of the content at that moment; a later change is caught
  by the next resolution.
- The file disappears: the existing `soundfont.missing`/read error path applies; no stale approval is used.
- A swap made within the timestamp-granularity window of the previous fingerprint is always caught (the remembered
  fingerprint is not trusted for files changed that recently).

## Requirements *(mandatory)*

- **FR-001**: The approval decision MUST use the fingerprint of the file's current content; a remembered fingerprint MAY
  be reused only when the file's path, size, modification time, creation time and metadata-change time all match and the remembered
  fingerprint was taken after the modification time plus a safety window (2 seconds, covering coarse file-system
  timestamps).
- **FR-002**: When the remembered fingerprint is not trusted, the file MUST be read and fingerprinted again before the
  approval is looked up.
- **FR-003**: A content swap MUST give `soundfont.unapproved`, fall back to the oscillator instruments (announced, never
  silent) and never load the swapped file into FluidSynth.
- **FR-004**: The approval manifest MUST NOT be changed by the revocation (nothing written implicitly).
- **FR-005**: The check MUST be deterministic: 50 consecutive swap/resolve repetitions in one run all give the expected
  result; it sends nothing over the network.
- **FR-006**: A planted variant that reuses the remembered fingerprint without the content check MUST be detectable by
  the check (it fails on the first swap).

### Key Entities

- **Remembered fingerprint**: path, size, modification time, creation time, metadata-change time, fingerprint, time it was taken.
- **SoundFont approval**: fingerprint, licence, approver, date (unchanged, MG-294).

## Success Criteria *(mandatory)*

- **SC-001**: 50 of 50 same-size, same-timestamp content swaps resolve as `soundfont.unapproved`; 50 of 50 restores of
  the approved content resolve as approved.
- **SC-002**: The planted skip of the content check fails the check.
- **SC-003**: A repeated resolution of an unchanged file that is older than the safety window reads the file 0 extra
  times.

## Assumptions

- The person, not an attacker with control of the file system, is the threat model: the guard keeps a licence review
  honest against accidental swaps and timestamp-preserving copies.
- A file whose timestamps and size are all preserved by a swap made long after its fingerprint was taken is detected
  through the creation time (a copied or renamed-in file has its own) or the metadata-change time where the file system
  records one; an in-place rewrite that restores every timestamp long after the last fingerprint is the documented
  residual limit.
- The check uses the existing fake FluidSynth library and small synthetic SoundFont files only.
