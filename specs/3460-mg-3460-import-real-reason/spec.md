# Feature Specification: Import messages give the real reason (MG-3460)

**Feature Branch**: `feat/mg-3437-3462-cli-messages`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Ledger row MG-3460: "src/gui/mainwindow.cpp says 'is not a standard MIDI file' for every refusal of the MIDI
reader or the importer and drops the reader's own error." AC-1: a file refused by the reader or the importer shows the
code and text of that error, for example a track that ends too early; the song is unchanged [fail: every refusal says "is
not a standard MIDI file"]. AC-2: a file that is not MIDI at all still says "is not a standard MIDI file".

## Clarifications

### Session 2026-12-18

- Q: Should a refused MIDI file keep the old refusal code so existing callers see no change? → A: No; it gets `import.refused`, and only a file that is not MIDI keeps `import.not_midi`, so callers and tests can tell the two apart (autonomous default).
- Q: Should the reader's error be shown in the status bar or in a dialog? → A: The status bar, as every other import refusal does; no new dialog (autonomous default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A refused MIDI file says why (Priority: P1)

A person imports a file that is a MIDI file but that the studio cannot open even in its lenient mode (for example a
format the studio does not support, or a time division it does not support). Today the status bar says the file "is not
a standard MIDI file", which is wrong and hides the reason. Instead the status bar names the file, gives the reader's
error code and its text, and says the song is unchanged.

**Why this priority**: the ledger row's core; the person cannot act on a wrong reason.

**Independent Test**: import a file with a MIDI header that declares an unsupported time division; read the status bar
and the returned error.

**Acceptance Scenarios**:

1. **Given** a MIDI file whose header declares a time division the reader refuses, **When** it is imported, **Then**
   the status bar says it was refused by the MIDI reader and shows the reader's code and text, the returned refusal code
   is `import.refused`, and the song's content is unchanged.
2. **Given** a MIDI file of a format the reader refuses (format 2), **When** it is imported, **Then** the same holds with
   that error's code and text.

---

### User Story 2 - A file that is not MIDI still says so (Priority: P1)

**Independent Test**: import a text file.

**Acceptance Scenarios**:

1. **Given** a file that does not start with the MIDI file signature, **When** it is imported, **Then** the status bar
   says it "is not a standard MIDI file", the refusal code stays `import.not_midi`, and the song is unchanged.

### Edge Cases

- A damaged file that the lenient reader can open keeps today's question dialog (MG-1604) and today's "no note can be
  read" refusal; neither changes. The ledger's example (a track that ends too early) opens this way when lenient mode
  can read it; when lenient mode also refuses, FR-001 applies and the reader's own code and text are shown.
- A file over a reader limit keeps today's over-limit message (MG-1601).
- A file that cannot be read from disk keeps "could not be read".
- The reader's text never holds the file's folder; the message names only the file (as today).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When both the strict and the lenient open refuse a file that starts with the MIDI file signature, the
  status bar MUST show the file name, the reader's error code and the reader's error text, and say the song is unchanged.
- **FR-002**: That refusal MUST return the code `import.refused` with the reader's code and text in its message.
- **FR-003**: A file that does not start with the MIDI file signature MUST still say "is not a standard MIDI file" and
  return `import.not_midi`.
- **FR-004**: The song, its revision and its unsaved state MUST be unchanged by any refusal.
- **FR-005**: Every other import path (damaged-file question, no notes, over limit, unreadable file, song text) is
  unchanged.

### Key Entities

- **Reader error**: a code (for example `midi.smpte_division`) and a plain text, given by the MIDI reader.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 refused-MIDI fixtures (unsupported division, format 2) show their own reader code in the status bar.
- **SC-002**: 1 of 1 non-MIDI fixture still shows "is not a standard MIDI file".
- **SC-003**: 0 refusals change the song (canonical content hash equal before and after).

## Assumptions

- "Not MIDI at all" means the file does not begin with the four signature bytes of a standard MIDI file.
- The lenient open's error is the one shown, because it is the final reason the file could not be opened.
- The new code `import.refused` is a product-facing diagnostic code; callers that only test for failure are unaffected.
- No score, metric or chart number changes.
