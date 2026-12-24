# Feature Specification: history verify --title never leaves out a broken newest revision

**Feature Branch**: `fix/mg-4168-history-verify-title` (local; the spec folder is the id's home)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-4168 (ledger scope and acceptance AC-1..AC-3), from a random re-check of MG-2082 on 2026-12-22. The title
filter of `history verify --title` keeps a stored revision only when the title written inside its own record matches.
So the title's newest revision drops out of the check when it cannot be read or names another title: the run says
verified, and `history prov --title` exports a shortened history.

## Clarifications

### Session 2026-12-22

- Q: Where do the rows a title's files add go in the output? → A: Into the same id-sorted list as the title's own
  records (one sorted set), so an intact title adds no row and the output keeps today's bytes (FR-007).
- Q: How does a row say that a title file names it? → A: Only a broken row says so: it keeps its own record problems and
  gets one extra problem `anchor` whose detail is "named by pointers/T.json revision" (or prior, or trusted/T.json
  revision); an intact named row is unchanged.
- Q: Does the count of revisions include the added rows? → A: Yes: `counts.revisions`, `intact` and `broken` count
  every row shown, as today.
- Q: Does a pointer marked unavailable change the check? → A: No: only the revision ids the files name matter; an empty
  field names nothing.
- Q: What is a safe title? → A: Non-empty, at most 200 bytes, without `/`, `\`, `:`, a NUL byte, and not `.` or
  `..`; anything else is a usage error (exit 2, `evidence.usage.argument`) before any title file is read.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A broken newest revision fails the title's check (Priority: P1)

A person (or a script) checks one title's revision history with `history verify --store DIR --title T` before trusting
or exporting it. The title's selection pointer names the newest revision. When that revision cannot be read, is
missing, or holds another title, the check fails and names that revision, instead of quietly checking the rest.

**Why this priority**: today the check reports "verified" for a history whose newest step is broken: the one outcome a
check must never give.

**Independent Test**: a planted store with a good title history whose pointer names (a) an unreadable record,
(b) a record of another title, (c) a revision with no record: each run fails with exit 5 and a broken row naming the
revision. Planted: the present filter (record title only) reports verified for all three.

**Acceptance Scenarios**:

1. **Given** a title whose pointer names a revision file that is not a readable record, **When** the person runs
   `history verify --title T`, **Then** the outcome is failed (exit 5) and a broken row names that revision, with the
   pointer file named in the problem's detail (AC-1).
2. **Given** a title whose pointer names a revision whose record holds another title, **When** the person runs the
   check, **Then** it fails and the row names that revision and the title it holds (AC-1).
3. **Given** a title whose pointer, or the pointer's prior, or the title's trusted original names a revision that is
   not stored, **When** the person runs the check, **Then** it fails and names that revision (AC-1).
4. **Given** a title whose pointer file is not a JSON object, **When** the person runs the check, **Then** it fails and a row names
   that file (FR-005).
5. **Given** a title such as `../001`, **When** the person runs verify or prov, **Then** it ends with exit 2 and
   `evidence.usage.argument`, and the store is unchanged (FR-008, FR-009).

---

### User Story 2 - The export refuses the same cases (Priority: P1)

A person exports one title's history as PROV-JSON with `history prov --store DIR --title T [--out FILE]`. In every case
of User Story 1 the export refuses with exit 5 and writes no file.

**Why this priority**: the export is what other tools read; a shortened export hides the broken step.

**Independent Test**: the same planted stores: `history prov --title T --out FILE` exits 5 and FILE does not exist.

**Acceptance Scenarios**:

1. **Given** any store of User Story 1, **When** the person runs `history prov --title T --out FILE`, **Then** it exits
   5 with `evidence.validation.history` and FILE is not written (AC-2).

---

### User Story 3 - Whole histories are checked as before (Priority: P2)

A store whose title files name only intact revisions of that title gives exactly today's output, with and without
`--title`; a run without `--title` gives today's output for every store.

**Why this priority**: existing scripts and recorded outputs keep working.

**Independent Test**: the MG-2082 test stores (tamper and prov) give the same verify and prov output as before,
byte for byte (AC-3).

**Acceptance Scenarios**:

1. **Given** an intact title history, **When** the person runs verify and prov with `--title`, **Then** the outputs are
   byte-identical to the output of the build before this change (AC-3).
2. **Given** any store, **When** the person runs verify without `--title`, **Then** the output is unchanged.

### Edge Cases

- The pointer or the trusted file of the title exists but is not a valid JSON object: the check fails with a broken row
  for that file (the run can no longer say which revision is newest).
- The pointer has an empty revision (a pointer marked unavailable after a failed recovery) or an empty prior: an empty
  field names nothing; the records of the title are checked as today. A field that is missing or is not text counts as empty.
- The title has no pointer and no trusted file (a store written before selections existed): checked as today.
- The named revision is intact and of the title: it is already one of the rows; nothing is added or doubled.
- The same revision is named twice (pointer and trusted): one row, the first problem found.
- A title name that is not a safe file name (path separators or `..`): the title files are not looked up and the check
  is refused as a usage error (exit 2), nothing read outside the store.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With `--title T`, the rows MUST be the stored records whose own title is T plus every revision named by the
  title's own files: `pointers/T.json` (`revision`, `prior`) and `trusted/T.json` (`revision`).
- **FR-002**: A named revision with no stored record MUST give a broken row for that id (file `<id>.json`; title, kind,
  parent and status null; intact false) with problem `anchor_missing`, whose detail is "named by <file> <field>" (for
  example "named by pointers/T.json revision").
- **FR-003**: A named revision of this title, or one that cannot be read, whose record is broken (cannot be read, or fails its own MG-2082 checks) MUST give a
  broken row with its existing record problems plus one problem `anchor` whose detail names the file and field
  ("named by pointers/T.json revision"). An intact named row gets no extra problem.
- **FR-004**: A named revision whose record holds another title MUST give a broken row with problem `title_mismatch`
  whose detail is "holds title <X>; named by <file> <field>", after the record's own problems, if it has any.
- **FR-005**: A title file that exists but is not a valid JSON object MUST give a broken row for that file (id = the
  file's store-relative path, problem `anchor_unreadable`), and the outcome is failed.
- **FR-006**: `history prov --title T` MUST refuse with exit 5 (`evidence.validation.history`) in every case of
  FR-002..FR-005 and write no output file.
- **FR-007**: For a title whose files name only intact revisions of that title, and for every run without `--title`,
  the verify and prov output MUST stay byte-identical to the output before this change.
- **FR-008**: A title that is not a safe file name (empty, over 200 bytes, containing `/`, `\`, `:` or a NUL byte, or
  `.` or `..`) MUST be refused as a usage error (exit 2, `evidence.usage.argument`) before any title file is read.
- **FR-010**: The rows MUST stay one list sorted by id; `counts` count every row shown.
- **FR-009**: The check stays read-only: nothing in the store is written, no network, no provider.

### Key Entities

- **Title anchors**: the revision ids a title's own files name: the pointer's revision and prior, the trusted
  original's revision. Each anchor carries the file and field it comes from.
- **Verify row**: one revision's result (id, file, title, kind, parent, status, intact, problems), as in MG-2082.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the five planted cases (unreadable newest record, newest record of another title, newest id with no
  record, prior with no record, pointer file not JSON), verify fails 5 of 5 and names the revision (or file) each time;
  the present filter would report verified in 5 of 5 (planted).
- **SC-002**: prov refuses 5 of 5 of the same cases and writes 0 files.
- **SC-003**: The MG-2082 tamper and prov tests pass unchanged, and an intact title's verify and prov output is
  byte-identical to the output of the old row rule (records whose own title is T), which the test reproduces as its
  reference.

## Assumptions

- The pointer and trusted file layout is MG-3632's (include/midigenesis/workspace/revision_store.h): `pointers/<title>.json`
  and `trusted/<title>.json`, each with a `revision` field; the pointer also has `prior`.
- The journal (`journal/<title>.jsonl`) is not read: it lists past steps, and a torn or old line is not a statement of
  what is newest. Proposed as a later id if wanted.
- Exit codes are mg_evidence's: 0 verified, 5 failed (validation), 2 usage.
- No stored project, song or MIDI file is touched; the tool only reads the store.
