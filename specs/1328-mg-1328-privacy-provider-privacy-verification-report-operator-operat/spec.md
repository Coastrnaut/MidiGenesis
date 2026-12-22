# Feature Specification: Operator payload report of surplus personal data in cloud requests (MG-1328)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `1328-mg-1328-privacy-provider-privacy-verification-report-operator-operat`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-1328 (CAP-0042, unit R-IDEA-22726), actor operator, artifact "privacy verification report (operator)",
action measure; started under owner decisions 311 and 323. AC-1: "measure unneeded personal data cloud payload:
operator payload report measures surplus personal fields in the cloud payload (operator verification artifact, not the
send-preview screen)". Test `backlog.cap_0042.ac01_measure_unneeded_personal_data_cloud`; failing plant: a payload with
one surplus personal field reported as minimal.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How does the operator run the report? → A: Through one new read-only studio command, `studio privacy
  payload-report`, given the song (`--input`) and a session audit file (`--audit`); it prints the report as JSON
  (`--json`) or as plain lines. There is no studio window part.
- Q: Does a report that is not minimal end with an error exit code? → A: No; like `budget check`, the verdict is in
  `result.outcome` (`minimal`, `not_minimal`, `minimal_for_measured`) and the command exits 0; usage and file errors keep
  the existing codes.
- Q: How does the operator give an account e-mail or user name without putting it in the shell history? → A: In an
  optional context file (`--context-file`, JSON with `account_email` and `user_name`, each at most 320 bytes, and
  `personal_terms`, at most 64 strings of at most 320 bytes); values
  are used in memory only and never echoed, stored or logged.
- Q: Which sharing does the report assume for the recorded requests? → A: "Nothing shared" by default (MG-179 default);
  the operator may pass `--shared title`, `--shared track_names` or both for the whole file, and the report states it.
- Q: Which letter-case rule is used beyond ASCII? → A: Unicode simple case folding (one code point to one code point)
  for the Latin, Greek, Cyrillic and Armenian blocks (U+0000..U+058F), no normalization; other scripts compare exactly.
  The same folding rule is shared with MG-1298's history search.

## Who runs what

- **Operator-run, never done by an agent**: running the report on the audit files of real (paid or live) provider
  sessions and judging the result. Those sessions are made only by consented operator or owner runs; no agent makes a
  provider call to produce one.
- **Agent-built (this feature)**: the measuring rule, a read-only report command over an existing session audit file
  and the song, and a check that uses planted songs, planted audit files and mock records only.

## Background

Every cloud request already passes the MG-179 privacy step: the song title and track names are withheld unless the
person shares them, metadata is never sent, and paths, e-mail addresses, secrets and listed personal terms are replaced.
The send-preview screen shows one request before it goes. What is missing is an after-the-fact verification an operator
can run over many recorded requests to show, field by field, whether any personal value that the request did not need
reached the provider anyway (for example because a caller built text outside the privacy step, or a policy setting was
wider than needed).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Measure surplus personal fields in recorded cloud requests (Priority: P1)

The operator points the report at a song and at a session audit file whose records kept their (redacted) request text.
For every cloud record the report lists each personal field of the song and the operator's own context (song title,
each track name, each metadata value, listed personal terms, the account e-mail and user name the operator supplies)
that appears in the request, says whether that request needed it (the person shared it), and counts surplus fields: the
ones present but not needed. A record is "minimal" only when its surplus count is 0; the report as a whole is minimal
only when every measured record is.

**Why this priority**: it is AC-1 itself.

**Independent Test**: a planted song with a private title, three track names and two metadata values, and a planted
audit file with one clean request and one request that carries one withheld track name; the report says the first is
minimal and the second has exactly one surplus field (kind "track_name", track 2), and the whole report is not minimal.

**Acceptance Scenarios**:

1. **Given** a recorded request that contains none of the song's withheld values, **When** the report runs, **Then** that
   record is minimal with 0 surplus fields.
2. **Given** a recorded request that contains one withheld track name (any letter case), **When** the report runs,
   **Then** the record shows exactly 1 surplus field naming its kind and position, and is not minimal.
3. **Given** a request made with the title shared by the person, **When** the title appears in it, **Then** the title is
   listed as present and needed, not surplus.
4. **Given** a metadata value or an operator-supplied e-mail in a request, **When** the report runs, **Then** it is
   always surplus (never needed by a cloud request).
5. **Given** the report output, **When** it is read, **Then** it names fields by kind and position only and never
   contains a personal value itself.

---

### User Story 2 - A report that hides a surplus field is caught (Priority: P1)

**Why this priority**: the plant of AC-1; a report that always says "minimal" would pass a naive check.

**Independent Test**: the check runs a planted measuring rule that ignores track names; on the request with one
surplus track name it says "minimal", and the check must detect the mismatch and fail that plant.

**Acceptance Scenarios**:

1. **Given** a planted report that calls the one-surplus-field request minimal, **When** the check compares it with
   the planted ground truth, **Then** the plant is detected (the check passes only because the plant fails).

### Edge Cases

- An empty track name is not a personal field. A value shorter than 3 characters (for example a track named "Bs") is not measured (it would match ordinary text);
  the report lists it under "not measured" with its kind and position.
- A track name that equals its role alias or a role name ("Bass", "Drums 1") is not personal and is not measured,
  following the MG-179 alias rule.
- Matching is whole-word and ignores letter case by Unicode simple case folding (U+0000..U+058F, no normalization),
  so "Ångström" matches "ÅNGSTRÖM"; a precomposed and a decomposed spelling of the same letter do not match.
- A context file that is missing, not JSON, or has a value over 320 bytes is refused before anything is read; nothing
  is printed from it.
- Replacement markers already in the text ("[personal]", "[email]", "[path]", "[secret]", "<role> <n>" aliases) are
  never counted as surplus.
- Records are classed by the audit record's provider class: "cloud" records (the Claude API, the Claude Code CLI and
  approved remote compatible endpoints) are measured; "local" (loopback) and "offline" records are listed as "not
  cloud"; "mock" and "replay" records are listed as "mock" and never counted as a real provider's payload.
- A record without kept request text (transcripts were off) is listed as "not measurable"; the report is then "minimal
  for the measured records" with the count of records it could not measure, never plain "minimal".
- An audit with no cloud record at all reports `minimal_for_measured` with 0 measured records, never plain
  `minimal`.
- An encrypted audit file is refused with the existing audit reader's code; nothing is decrypted.
- An older audit file (format 1) is read by the existing reader; records without the fields this report uses take the
  "not measurable" route.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST build the song's personal-field inventory: title, each track name, each metadata value,
  each personal term the operator lists, and any account e-mail or user name the operator passes, each with its kind
  and position.
- **FR-002**: For each personal field the report MUST decide "needed" from the sharing the request was made under
  (title only when the title was shared; track names only when track names were shared; metadata, personal terms,
  e-mail and user name never).
- **FR-003**: For every cloud record with kept request text the report MUST list each measured field present in it
  (whole word, letter case ignored including non-ASCII letters), mark it needed or surplus, and count surplus fields.
- **FR-004**: A record MUST be reported minimal only when its surplus count is 0; the whole report MUST be minimal only
  when every cloud record was measured and all are minimal.
- **FR-005**: Records that are not cloud, mock or replay, or have no kept request text MUST be listed with that status
  and never counted as minimal cloud records.
- **FR-006**: The report MUST never contain a personal value, the request text, a key or a path; fields are named by
  kind and position only.
- **FR-007**: The report MUST be read-only: it contacts no provider, writes nothing to the song or the audit file and
  decrypts nothing.
- **FR-008**: The sharing assumed for each request MUST default to "nothing shared" (the MG-179 default) and MAY be set
  by the operator for the whole file (`--shared title`, `--shared track_names`); the report states the sharing it assumed.
- **FR-010**: The report MUST be available as the read-only command `studio privacy payload-report` (`--input`,
  `--audit`, optional `--shared`, `--context-file`, `--json`); its verdict is in `result.outcome` (`minimal`,
  `not_minimal`, `minimal_for_measured`) with exit code 0, and operator context values are never echoed or stored.
- **FR-009**: The check MUST include the planted measuring rule that misses one surplus field and MUST fail if that
  plant is not detected.

### Key Entities

- **Personal field**: kind (title, track_name, metadata, personal_term, account_email, user_name), position (track
  index, metadata key order, term index), whether measured (length and alias rules).
- **Record measurement**: record sequence, route status (cloud, not cloud, mock, not measurable), fields present,
  needed, surplus count, minimal flag.
- **Payload report**: the sharing assumed, per-record measurements, totals (records, measured, minimal, surplus fields),
  overall verdict (minimal, not minimal, minimal for the measured records).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted audit file, the report finds 100% of the planted surplus fields (exactly 1 in the
  one-surplus request, 0 in the clean request) with no false surplus for shared or replaced values.
- **SC-002**: The planted measuring rule that misses one surplus field is detected in 100% of runs.
- **SC-003**: The report output contains 0 personal values from the planted inventory (searched for every value).
- **SC-004**: The report runs with 0 outbound connections and leaves the song and the audit file byte-identical.
- **SC-005**: An audit of 10,000 cloud records with 20 personal fields is reported in under 5 seconds.

## Traceability

- AC-1 → User Story 1, FR-001..FR-008, FR-010, SC-001, SC-003, SC-004, SC-005. Plant → User Story 2, FR-009, SC-002.

## Assumptions

- "Cloud payload" means the request text kept in a session audit record (MG-180 transcript fields, already redacted by
  MG-179) of a remote provider; the report measures what the provider received as far as the audit kept it.
- "Unneeded personal data" means a personal field of the song or operator context that the person did not share for
  that request; musical content (notes, chords, sections, role aliases) is never personal.
- This is not the send-preview screen: it reads recorded sessions after the fact and has no studio window part.
- No carried rows are merged into this item.
