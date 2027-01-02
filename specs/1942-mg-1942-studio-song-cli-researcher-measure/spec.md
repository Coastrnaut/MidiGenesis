# Feature Specification: One song, one score fingerprint, as MusicXML and as MIDI (MG-1942)

**Feature Branch**: `feat/small-4-0102` (ledger id MG-1942; the behaviour was already on main, this feature adds the missing test)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-1942, AC-1: "The same song exported as MusicXML and as MIDI gets the same score fingerprint, and the output makes no claim of editable interchange." Fail: "Equivalent forms get different fingerprints."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two files known to be of one song (Priority: P1)

A researcher exports a song once as a score and once as MIDI. The answers of both exports carry a fingerprint of the music, so
that the two files can be matched later. Nothing promises that one file can be edited in place of the other.

**Why this priority**: it is the whole request.

**Independent Test**: export one song in both forms and a second song in one, and compare the fingerprints.

**Acceptance Scenarios**:

1. **Given** one song, **When** it is exported as MusicXML and as MIDI, **Then** both answers and both lists of files carry the same fingerprint.
2. **Given** another song, **When** it is exported, **Then** its fingerprint is another one.
3. **Given** the answers, lists and the score file, **When** they are read, **Then** none says "editable" or "interchange".

### Edge Cases

- The two files differ as files; each has its own checksum beside the common fingerprint.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Exports of one version of a song MUST carry the same score fingerprint, whatever the form of the file.
- **FR-002**: The fingerprint MUST differ for another song.
- **FR-003**: The output MUST NOT claim that a file is an editable or interchangeable form of the song.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1 fingerprint for two forms of one song, 2 for two songs.
- **SC-002**: A planted sentence with such a claim is found.

## Assumptions

- The fingerprint is the `score_hash` of the song's version. It is made from the song, not read back from the exported files: a MIDI file holds less than a score.
- The claim is looked for by the two words of the request; other wordings are for the reader.
