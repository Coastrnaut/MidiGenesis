# Feature Specification: Import an archive with a locked transcript

**Feature Branch**: `feat/g002-privacy` (group branch; spec folder `1308-mg-1308-privacy-provider-song-workspace-musician-create`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-1308 Privacy/provider: song workspace, musician: create. AC-1: import archive locked
transcript: music plays; wrong passphrase keeps transcript sealed. Test
backlog.cap_0022.ac01_import_archive_locked_transcript [fail: planted: portable-archive where the import archive locked
transcript step is skipped, so 'music plays; wrong passphrase keeps transcript sealed' does not hold]."

## Context

A musician may export a song as a portable archive with the option "keep transcripts protected" (MG-355): the AI
request and response transcripts travel only as protected (encrypted) bytes. On another machine or account the musician
imports the archive to create a new song workspace. The music must be fully usable at once, without any secret, while
the transcript stays sealed: an attempt with the wrong secret is refused and changes nothing, and the right secret
still opens it.

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: documented defaults, no owner questions).

- Q: What counts as "unchanged" after a refused attempt? → A: The stored protected bytes of the transcript, the
  transcript list (sequence, audit link, created and expiry times) and the MIDI bytes of the current version are equal
  before and after the attempts.
- Q: Where is the plain text searched for? → A: In the archive file, the imported song's database file (and any side
  files in its folder) as raw bytes, and in each refusal message.
- Q: What does the plant change? → A: A planted import runs the normal import and then leaves the transcript out of
  the new song (the locked-transcript step skipped); the check must report that the archive's transcript is missing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The imported song plays; the transcript stays sealed (Priority: P1)

The musician imports a protected archive into a new folder, opens the song and plays it (exports it as MIDI) without
being asked for any secret. They then try to open the transcript with the wrong secret: it is refused, and afterwards
the transcript is exactly as sealed as before and the music still plays.

**Why this priority**: the archive is the musician's way to move songs; private AI text must never be exposed by it.

**Independent Test**: a song with 8 versions and one protected transcript (a test-only keyed cipher stands in for the
account-bound protection) is exported with the protected option and imported as a new song workspace on real files.

**Acceptance Scenarios**:

1. **Given** the imported song, **When** it is opened without any secret, **Then** every version reads and the current
   version exports to a MIDI file holding all of its notes ("music plays").
2. **Given** the imported song, **When** the transcript is opened with the wrong secret (three attempts), **Then** each
   attempt is refused with the transcript-decrypt error, the error never holds the transcript text, and the stored
   protected bytes, the transcript list and the song's file contain no transcript plain text and are unchanged.
3. **Given** the refused attempts, **When** the music is played again and the transcript is opened with the right
   secret, **Then** the music exports identically and the transcript opens with its original text.
4. **Given** a planted import that skips the locked-transcript step (the transcript is left out of the new song),
   **Then** the check fails: the transcript the archive carries is not in the imported song.

### Edge Cases

- An archive exported without the protected option imports without any transcript (MG-355 default; unchanged).
- A wrong secret never deletes, rewrites or re-dates the transcript.
- The song itself never depends on the transcript: music plays before, between and after the refused attempts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Importing a protected archive MUST create a song workspace whose music opens and plays without any
  secret.
- **FR-002**: The imported song MUST carry the archive's transcript in protected form, byte for byte.
- **FR-003**: Opening the transcript with a wrong secret MUST be refused (transcript-decrypt error) and MUST change
  nothing: protected bytes, transcript list and music are identical before and after.
- **FR-004**: No plain transcript text MUST appear in the archive, in the imported song's file or in any refusal
  message.
- **FR-005**: The right secret MUST still open the transcript after any number of refused attempts.

### Key Entities

- **Protected archive**: portable song archive whose manifest says transcripts are kept protected.
- **Locked transcript**: a stored transcript whose text is readable only with the original secret.

## Success Criteria *(mandatory)*

- **SC-001**: The imported song exports to MIDI with 100% of the current version's notes, before and after the refused
  attempts, with identical bytes.
- **SC-002**: 3 of 3 wrong-secret attempts are refused; 0 changes to the protected bytes; 0 occurrences of the plain
  text in the archive, the imported file or messages.
- **SC-003**: The planted import without the transcript step is detected.

## Assumptions

- "Passphrase" in the acceptance text is the transcript's protection secret. The product protects transcripts with the
  person's account (Windows data protection), not a typed passphrase; the check uses a test-only keyed cipher in which
  "wrong passphrase" is a different key. No passphrase prompt is added by this item.
- "Music plays" means the current version exports to a valid MIDI file containing all its notes; audio rendering is
  not required.
- This item adds the acceptance check only; the import, protection and refusal behaviour come from MG-355 and MG-492.
