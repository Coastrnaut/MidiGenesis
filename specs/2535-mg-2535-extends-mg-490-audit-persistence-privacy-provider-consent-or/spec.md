# Feature Specification: Opening an archive says what music is lost apart from which transcripts are unavailable (MG-2535 part 1)

**Feature Branch**: `feat/r7-g002-privacy`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2535 (R8-262), a rule-8 addition to the passed MG-490 (audit persistence). AC-1: separate lost music
from an unavailable transcript in the archive-open report (backlog.r8_262.ac01). AC-3: content-free request/attempt/revision
linkage without private text, verified from the actual accepted revision. AC-4: an explicit "no candidate / no approval
followed" statement for exchanges with no candidate or approval. AC-5: the documented recorded-field list is checked by
`mg_repo_check audit-fields`. AC-6: encrypted workspace transcripts and Tools > Transcripts controls (MG-491/MG-492). Part 1
leaves AC-2 (a separate reasoning token count in the usage record, which needs a new store migration) to a split.

## Clarifications

### Session 2026-12-21

Autonomous run: each answer is the recommended, reversible default under the owner's standing rule.

- Q: When the archive left transcripts out, how is an exchange without a transcript classified, given the archive cannot
  tell which exchanges ever had one? → A: Under "excluded by the archive"; "never recorded" is used only when the archive or
  backup carried transcripts (policy protected or included) and the exchange has none.
- Q: What exact text does the restore command print? → A: Two lines after the existing ones: `music lost: none` (or
  `music lost: N exchange(s) (sequence numbers ...)`) and `transcripts unavailable: none` (or `transcripts unavailable: N
  (excluded by the archive: a, protected, cannot be opened here: b, never recorded: c)`, listing only non-zero reasons),
  then `no candidate or approval followed: none` (or `N exchange(s) (sequence numbers ...)`).
- Q: How many sequence numbers are listed? → A: At most 20 per statement, followed by "and N more"; the counts are always
  complete.
- Q: Does the studio window show the report in part 1? → A: No; part 1 provides the library report and the CLI lines. A
  studio view is not required by AC-1 and is left out.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After opening an archive, the musician knows the music is all there (Priority: P1)

A musician opens a portable archive (or a backup) of a song as a new song folder. The archive left the AI conversation
transcripts out, as it does by default. The report shown after opening says, on its own line, how much of the music the AI
produced is missing from the opened song (normally none, said explicitly), and on a separate line how many AI exchanges have
no readable transcript here and why. The musician is never led to think the music was lost when only the transcripts are
missing.

**Why this priority**: The acceptance criterion AC-1; mixing the two makes a normal, private archive look damaged.

**Independent Test**: Build a planted song with audited mock exchanges linked to stored results and one transcript, export it
as an archive without transcripts, open it as a new song and read the report: the music line says none is lost, the
transcript line counts the unavailable transcripts with the reason "excluded by the archive".

**Acceptance Scenarios**:

1. **Given** an archive made without transcripts from a song with linked audited exchanges, **When** it is opened as a new
   song, **Then** the report says "music lost: none" on one line and "transcripts unavailable: N (excluded by the archive)"
   on another, and the JSON form carries both as separate fields.
2. **Given** an opened song in which a linked result is not stored (planted), **When** the report is built, **Then** the
   music line counts that exchange as lost music and the transcript line is unchanged.
3. **Given** an archive that kept transcripts protected, **When** it is opened on a computer that cannot open them, **Then**
   those transcripts are counted unavailable with the reason "protected, cannot be opened here", never as lost music.
4. **Given** exchanges for which no transcript was ever recorded, **When** the report is built, **Then** they are counted
   unavailable with the reason "never recorded".

---

### User Story 2 - Exchanges that produced nothing are said to have produced nothing (Priority: P2)

The same report states, for every audited exchange that has no linked candidate and no accepted version, that no candidate
and no approval followed it, rather than leaving the row blank.

**Why this priority**: AC-4; a blank is read as "unknown" or "lost".

**Independent Test**: In the planted song, one exchange is refused and never linked; the report lists it with the explicit
"no candidate / no approval followed" statement and counts it.

**Acceptance Scenarios**:

1. **Given** an audited exchange with no link, **When** the report is built, **Then** it counts it under "no candidate or
   approval followed" and names its sequence number.
2. **Given** an exchange linked to a result and an accepted version, **When** the report is built, **Then** it is not in
   that list.

---

### User Story 3 - The audit trail leads to the accepted version without any private text (Priority: P2)

An auditor follows an audited exchange to the version the musician accepted: the exchange names its request fingerprint, its
budget attempt and the accepted version, and the accepted version's stored score is the exact result the exchange recorded.
None of the request or answer text, keys or paths appear anywhere in the audit row or the report.

**Why this priority**: AC-3; the linkage is the provenance, the absence of text is the privacy rule.

**Independent Test**: Planted secret-like values in the mock request and answer; after linking to the committed version,
the row's revision equals the version that was actually accepted, its score hash equals the row's result hash, and no
planted value appears in the row or the report.

**Acceptance Scenarios**:

1. **Given** a linked exchange, **When** the accepted version is read back, **Then** its score hash equals the row's result
   hash and the row names that version and the attempt.
2. **Given** planted private text, a planted key and a planted absolute path in the exchange, **When** the row and the
   report are inspected, **Then** none of the planted values appears.

---

### User Story 4 - Existing proofs are named (Priority: P3)

The recorded-field list of the privacy guide is checked against the code (AC-5), and encrypted transcripts and the Tools >
Transcripts controls are covered (AC-6), by named existing tests listed in this feature's proof table.

**Acceptance Scenarios**:

1. **Given** the existing checks `docs.audit_fields`, `docs.audit_fields_selftest`, `core.transcript_vault_standalone`,
   `test_transcript_dpapi` (MG-491) and `test_transcript_controls` (MG-492), **When** they run, **Then** they pass and are named in the proof table.

### Edge Cases

- A song with no audited exchanges: both lines are still printed ("music lost: none", "transcripts unavailable: none").
- A backup folder (not an archive) opened as a new song: the same report; the transcript reason follows the backup's own
  exclusion list.
- An exchange linked to a result that is stored but whose version was never accepted: not lost music, and not in the "no
  candidate or approval" list when a candidate is linked.
- A stored transcript whose audit row is present and that opens: it is available and not counted.
- The report never contains an absolute path, a key, or prompt or answer text, also in the JSON form.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Opening an archive or a backup as a new song MUST produce a report that states lost music and unavailable
  transcripts as two separate statements, each always present, each with a count ("none" when zero).
- **FR-002**: Lost music MUST mean audited exchanges whose linked musical result is not stored in the opened song; nothing
  else counts as lost music.
- **FR-003**: Unavailable transcripts MUST mean audited exchanges with no transcript that can be read here, each counted
  under exactly one reason: excluded by the archive's transcript policy, protected and not openable here, or never recorded.
  When the archive or backup excluded transcripts, every exchange without a readable transcript counts as excluded; "never
  recorded" applies only when transcripts were carried.
- **FR-003a**: Each statement lists at most 20 sequence numbers followed by "and N more"; counts are always complete.
- **FR-004**: The report MUST list audited exchanges with no linked candidate and no accepted version under an explicit "no
  candidate or approval followed" statement, by sequence number.
- **FR-005**: The `midigenesis_ws restore` command MUST print the three statements on separate lines and, with `--json`, as
  separate fields; existing output lines stay as they are, the new lines come after them, in the order music lost,
  transcripts unavailable, no candidate or approval followed (texts as in Clarifications). Part 1 adds no studio window
  view. If the report cannot be built after a successful restore, the command still succeeds and prints
  `archive-open report: not available (<error code>)`; the exit code is unchanged.
- **FR-006**: The report MUST NOT contain prompt or answer text, keys, credentials or absolute paths; only counts, reasons,
  sequence numbers and the archive's policy name.
- **FR-007**: A named test MUST verify from the actually accepted version that an audit row's result hash, attempt and
  version link agree, and that no planted private value is stored.
- **FR-008**: The feature MUST NOT change the store schema, existing goldens or the archive format; building the report only
  reads the opened song.
- **FR-009**: AC-5 and AC-6 MUST be proved by named existing tests recorded in the proof table.

### Key Entities

- **Archive-open report**: per opened song, the lost-music count and sequence numbers, the unavailable-transcript count per
  reason, the no-candidate-or-approval list, and the archive's transcript policy name.
- **Audited exchange**: an MG-490 audit row (provider, model, fingerprints, attempt, outcome, optional link).
- **Transcript**: an MG-491 encrypted transcript tied to one audit row.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted archive without transcripts, the report says 0 exchanges lost music and counts every audited
  exchange with no readable transcript, in 2 separate statements, in text and JSON.
- **SC-002**: A planted missing result is counted as lost music in 1 of 1 cases and never as an unavailable transcript.
- **SC-003**: Reverting the report to one combined statement (the planted MG-490 behaviour) makes the AC-1 test fail.
- **SC-004**: 0 planted private values (text, key, absolute path) appear in the audit rows or the report.
- **SC-005**: Every acceptance item AC-1, AC-3..AC-6 names at least one passing test; AC-2 is recorded as a split.

## Assumptions

- "Archive-open report" is the report of opening a portable archive or backup as a new song (`midigenesis_ws restore`); a
  library function builds it so the studio can show the same text later.
- An approval is an accepted version: an audit row linked to a version counts as approved; a row linked to a candidate only
  is "candidate, no approval"; a row with neither is "no candidate or approval followed".
- Whether a protected transcript can be opened is decided by trying the cipher the caller supplies; with no cipher, protected
  transcripts are reported as not openable here.
- AC-2 (reasoning token count) needs a new store migration and is out of part 1.
- Mock providers only; no network.
