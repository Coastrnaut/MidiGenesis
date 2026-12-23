# Research: MG-4054

## R1 Where to decide

- Decision: in cmdImport, at the journal read, by the error code `ws.import.journal` and the presence of a primary source.
- Rationale: readLegacy reports exactly this case with that code (legacy_import.cpp:274); an unreadable file has another
  code (readFail) and must still refuse (FR-004). importLegacy already handles an empty journal.
- Alternatives: change readLegacy to return an empty read (would change its library contract and MG-333's core check);
  change importLegacy (the read has already failed by then).

## R2 How to build a torn journal in the test

- Decision: write a file whose only content is the start of a record (the first bytes of a valid journal written by
  mg::RecoveryJournal, cut before its end), and an empty 0-byte file as a second case.
- Rationale: it is the real torn-record shape; the existing slot importProjectAndJournal already writes journals with
  mg::RecoveryJournal.
- Alternatives: random bytes (may be refused for another reason).

## R3 Warning text and place in the report

- Decision: "<file name>: the journal holds no complete snapshot; only the project was imported", appended after the
  project's warnings (text: "warning: ..."; JSON: `warnings[]`).
- Rationale: re-check fix wording; the file name follows the report's `fileName` convention.
