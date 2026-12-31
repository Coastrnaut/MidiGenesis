# Feature Specification: The audit check reports a cleared chain and a removed row

**Feature Branch**: `fix/closeout-4536-4643`
**Feature id**: MG-4643 (extends the audit check of MG-1718 with the build records of MG-2609)
**Created**: 2026-12-25
**Status**: Draft
**Input**: "The provider audit chain shows intact when every chain value is empty, and deleting the last row goes
undetected, so token counts can be edited unseen." Acceptance as changed by research on 2026-12-25.

## Clarifications

### Session 2026-12-25

- Q: Is a build record that names a row but can't be read as a whole still a witness for that row? → A: No. It stays the
  problem `audit_build_damaged`; a record that fails its own check can't be trusted for its row number either.
- Q: Which fault is reported when a row is missing in the middle? → A: The missing row itself (`row_missing`), not the next
  row, whose chain value no longer matches. The lowest number is reported.

- Q: What does the check say when the build records can't be read? → A: Not "intact": the status `incomplete`, exit 5 (lead,
  2026-12-25: unreadable must never read as "intact").

## User Scenarios & Testing *(mandatory)*

A song keeps one audit row for each exchange with an AI provider: which model, how many tokens, what came of it. Each row
carries a chain value that depends on the row before it, and since MG-2609 a separate build record that names the row.
`midigenesis_ws validate DIR` checks the rows and changes nothing.

### User Story 1 - A cleared chain is reported (Priority: P1)

Somebody changes the token count of a row with an outside tool and empties the chain values of all rows. The person who
checks the song is told which row is wrong, instead of "intact".

**Why this priority**: the audit rows are the song's record of what was spent; today this edit passes as intact.

**Independent Test**: a song with three rows; row 2 is edited and every chain value emptied; the song is checked.

**Acceptance Scenarios**:

1. **Given** a song with three audit rows, each with its build record, **When** row 2's output tokens are changed and the
   chain values of all rows are emptied, **Then** the check ends with the validation exit code (5) and reports the chain
   broken at row 1 with the reason `chain_missing`.
2. **Given** the same song, **When** the check has run, **Then** the song's file has the same bytes as before.

---

### User Story 2 - A removed row is reported (Priority: P1)

Somebody removes the last audit row. The person who checks the song is told that the row is missing.

**Why this priority**: the rows before the last one still match, so today nothing shows the loss.

**Independent Test**: a song with three rows; row 3 is removed; the song is checked, then a new exchange is stored and the
song is checked again.

**Acceptance Scenarios**:

1. **Given** a song with three audit rows, **When** row 3 is removed, **Then** the check exits 5 and reports the chain
   broken at row 3 with the reason `row_missing`.
2. **Given** that song, **When** a new exchange is stored and takes the number 3 again, **Then** the check still reports
   row 3 as `row_missing`, because two build records name it.
3. **Given** a song with three audit rows, **When** all of them are removed but their build records are not, **Then** the
   check reports row 1 as `row_missing`, not an empty audit.
4. **Given** a song with three audit rows, **When** row 2 is removed, **Then** row 2 is reported as `row_missing`.

---

### User Story 3 - Honest songs stay without a problem (Priority: P1)

A song from an older version, a song whose exchange records the person deleted, and a copy made without them are checked
and no problem is found.

**Why this priority**: a check that accuses honest songs is worse than one that misses an edit.

**Independent Test**: one song of each kind is checked.

**Acceptance Scenarios**:

1. **Given** a song whose rows have neither a chain value nor a build record, **When** it is checked, **Then** the exit
   code is 0 and the text says `audit chain: unchecked, 3 rows from an older version`; it doesn't say "intact".
2. **Given** that song, **When** a new exchange is stored, **Then** the check exits 0 and says intact with 1 chained row
   and 3 unchained rows.
3. **Given** a song whose exchange records the person deleted, **When** it is checked, and again after a new exchange was
   stored, **Then** no problem is found and the new row is intact, although its number is not 1.
4. **Given** a backup copy made without the exchange records, **When** it is checked, **Then** no problem is found.

### Edge Cases

- Row numbers need not start at 1 and may have gaps: a missing number is a problem only when a build record names it.
- A row with a chain value but no build record (written before MG-2609) is checked by its chain value alone.
- A build record that can't be read is no witness: it stays the problem `audit_build_damaged`.
- When build records can't be read, one or all of them, that is a problem of its own (exit 5). The rows are still checked by
  their chain values; a fault found there is named, else the status is `incomplete`. It is never intact, unchecked or empty.
- Several faults: the lowest row number is reported.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A row that has a build record and no chain value MUST be reported as broken at that row, reason
  `chain_missing`.
- **FR-002**: A build record whose row is not there, or two build records for one row number, MUST be reported as broken at
  that number, reason `row_missing`.
- **FR-003**: Rows with neither a chain value nor a build record MUST stay no problem. When a song has rows and none has a
  chain value, and nothing is broken, the status MUST be `unchecked` and the text line
  `audit chain: unchecked, N rows from an older version` (one row: `1 row`).
- **FR-004**: After the person deleted the exchange records, and in a copy made without them, the check MUST find no
  problem; a row that is stored afterwards MUST be intact.
- **FR-005**: The lowest broken row number MUST be the one reported, with the problem line `audit_chain_broken: provider
  audit row N: <reason>` and exit code 5, as for the other reasons.
- **FR-006**: The check MUST NOT write to the song, and the stored format MUST NOT change.
- **FR-008**: When a build record can't be read, the check MUST exit 5 and MUST NOT report the chain as intact, unchecked or
  empty; without another fault the status MUST be `incomplete` and the text line `audit chain: not fully checked, because the
  build records of AI exchanges can't all be read`.
- **FR-007**: The contract MUST state that the chain has no secret key: it shows careless edits, not a forger who
  recomputes every value and edits the build records as well.

### Key Entities

- **Audit row**: one exchange with a provider; has a number, the token counts and a chain value.
- **Build record**: written with the row in one step; names the row's number and the program version. It is the witness
  that the row was there and had a chain value.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 planted edits (all chain values emptied, last row removed, number used again, all rows removed, middle
  row removed) are reported at the right row with the right reason.
- **SC-002**: 4 of 4 honest songs (old rows, old rows with a new one, deleted records with and without a new row, copy
  without the records) are checked with no problem.
- **SC-003**: The song's file has the same bytes before and after each check.
- **SC-005**: 8 of 8 songs with unreadable build records (one or all; nothing else changed, last row removed, chain emptied, all
  rows removed) are reported as incomplete, never as intact.
- **SC-004**: With the witness taken out again (the behaviour of today), the checks of SC-001 fail.

## Assumptions

- Decided without a question (reversible): `row_missing` also covers a number that is named twice, as research worded it.
  Until now a second record for one number counted as a damaged build record.
- A song written between MG-1718 and MG-2609 has chain values and no build records. If all its chain values are emptied it
  reads as `unchecked`; it can't be told from an older song.
- Nothing is sent and no provider is called. The studio window does not run this check; only `midigenesis_ws validate` does.
- The finished features MG-1718 and MG-2609 keep their folders unchanged; this feature's contract names what it adds.
