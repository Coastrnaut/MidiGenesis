# Feature Specification: DAW qualification evidence, generated support table and claim check

**Feature Branch**: `specs/r8-next` (spec folder `specs/1091-mg-1091-daw-qualification-support-claims`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1091 (Round 8, handle F22-4, acceptance R8F22-AC05 and AC06; start WIN, needs the DAW host after the paid
window). Allocation row: "qualification evidence and support claims; generated guide table; Ableton manual checklist;
export version 3 gate; checklist text". Predecessors MG-1090 (scripted edit and host roundtrip) and MG-1072. Owned
files: the DAW import checklist text in `src/export/production_midi.cpp` (text only), `tools/daw/ableton/**`, the
DAW guide table, tracked comparison summaries. Shared-file order S10 (`tools/daw/**`, `cmake/owner/*_import.cmake`:
MG-1020 -> MG-1088 -> MG-1090 -> MG-1091) and S16 (`src/export/production_midi.cpp`: MG-1039 -> MG-1040 -> MG-1091
text -> MG-1077 dialog). Planning note `docs/lab/engineering/rounds/round8/planning/F22-producer-pack-daw-qualification.md`
§3.3, §6, §8 item 4, §9.

Measured on `2aff5be49` (read-only): the DAW guide `docs/lab/reference/guides/daw-compatibility.md` records REAPER
7.86 runs on 2026-12-01 with SMF export version 2 only; version 3 is current and not qualified; the Ableton Live
12.4.16 attempt was not completed; FL Studio and Cubase pending; Logic macOS only. The host evidence lives in
`.autonomy/evidence/MG-104/`, which is gitignored, so `governance.daw_reaper_reports` has no data on a clean clone.
The product writes `daw_import_checklist.md` (production_midi.cpp around line 602) saying "pending human validation".

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where are the tracked comparison summaries kept? → A: `tests/daw/evidence/<host>-<yyyymmdd>-v<export version>.json`
  (schema `mg.daw.summary/1`, a few KB each); the raw host reports stay in `.autonomy/evidence/MG-1091/` on the
  measurement host, backed up by the owner's evidence backup rule, and are named in the summary by sha256.
- Q: How does the claim check recognise a support claim without pattern knowledge? → A: The generated table sits
  between the plain marker lines `<!-- mg:daw-table begin -->` and `<!-- mg:daw-table end -->`. Outside it, a line that
  names a host (REAPER, Ableton, Live, FL Studio, Cubase, Logic) together with one of the words "supported",
  "supports", "works", "qualified", "compatible" or "tested" is a claim; it passes only when that host's current-version
  row is `passed`, or when the same line also says "not run", "pending" or "failed". Plain word matching, case
  ignored, no patterns.
- Q: Which tool and tests carry the checks? → A: `mg_repo_check daw-support` with `--generate` (prints the table) and
  `--check` (table equality, claims, version gate, summary hashes); CTest `governance.daw_support` and its planted
  self-test `governance.daw_support_selftest`; the existing `governance.daw_reaper_reports` reads `tests/daw/evidence/`.
- Q: How does the product's pack checklist know which hosts are qualified, given that no product code reads docs? →
  A: A small compiled-in list of qualified hosts per export version beside the checklist text; `governance.daw_support`
  checks that list equals the generated table's `passed` rows for the current export version.
- Q: What is the standard handoff the checklist describes (R8F22-AC05)? → A: The export folder written by the export
  dialog, opened with the system file browser ("Open folder"); no drag-and-drop and no Open in REAPER claim.

## User Scenarios & Testing *(mandatory)*

The users are people who export a song and open it in a DAW, the owner or operator who runs the host checks, and
reviewers who must see that every support claim has evidence.

### User Story 1 - Support claims come only from recorded runs (Priority: P1)

A reader of the DAW guide sees one table per host and export version saying passed, failed or not run, generated from
tracked comparison summaries; no other wording in the guide claims support the table does not show.

**Why this priority**: R8F22-AC06; an untested claim misleads users.

**Independent Test**: regenerate the table from the summaries and compare it with the guide; plant a sentence that
claims support for a host marked not run and see the claim check fail.

**Acceptance Scenarios**:

1. **Given** the tracked summaries, **When** the table is generated, **Then** the guide's table equals it byte for
   byte.
2. **Given** a guide sentence claiming support for a host or version whose row is not `passed`, **When** the claim
   check runs, **Then** it fails and names the sentence.
3. **Given** no summary for a host, **When** the table is generated, **Then** that host's row says "not run".

---

### User Story 2 - Export version 3 qualified before it is claimed (Priority: P1)

The newest REAPER summary must be for the current SMF export version (3) with no findings before the guide may claim
REAPER support for current exports; older version 2 runs stay as history with their version shown.

**Why this priority**: the version gate stops a stale run from vouching for a newer format.

**Independent Test**: with only a version 2 summary the gate fails for version 3 claims; with a clean version 3
summary it passes.

**Acceptance Scenarios**:

1. **Given** the newest REAPER summary is version 2, **When** the gate runs, **Then** REAPER's current-version row
   is "not run" and any current-version claim fails.
2. **Given** a version 3 summary with 0 findings, including the scripted edit roundtrip of MG-1090, **When** the gate
   runs, **Then** the row is "passed" with host version and date.
3. **Given** a version 3 summary with findings, **When** the gate runs, **Then** the row is "failed" and names the
   finding count.

---

### User Story 3 - Ableton manual checklist and the product checklist text (Priority: P2)

An operator follows a short Ableton checklist (import, edit one note, export, reimport) and records files and
observed notes; Live's unreadable fields are listed as unreadable. The checklist a user gets in the export pack says
which hosts are qualified for this export version and points to the standard export folder handoff.

**Why this priority**: Ableton automation is not qualified (manual for Round 8); users need honest pack text.

**Independent Test**: the Ableton checklist file exists with its fields; a recorded Ableton run produces a summary
with "manual" as its method; the pack checklist text lists only `passed` hosts as qualified.

**Acceptance Scenarios**:

1. **Given** an operator Ableton run, **When** its record is added, **Then** a summary with method `manual`, files,
   hashes and the list of unreadable fields is tracked, and its row shows "passed (manual)", "failed (manual)" or
   "not run".
2. **Given** an export, **When** the pack checklist is written, **Then** it names the export version, lists the
   qualified hosts from the generated table, says "not run" for the rest, and describes the standard export/open
   folder handoff (R8F22-AC05); it never claims drag-and-drop support.

### Edge Cases

- REAPER not installed on the host: the run is "not run", never pass.
- A summary whose hashes do not match its listed inputs: rejected by the check, the row stays at its previous state.
- A guide line that mentions a host only to say "not run", "pending" or "failed": not a claim.
- Live cannot read programs, controllers or the tempo map: these are listed as unreadable, not as passed.
- Raw host reports stay local (large, may hold profile paths); only small redacted summaries are tracked.
- Open in REAPER (deferred, owner approval): not part of this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each qualification run MUST produce a small comparison summary tracked under `tests/daw/evidence/`
  (schema `mg.daw.summary/1`) with host,
  host version, method (`scripted` or `manual`), SMF export version, run date, input file hashes, finding count,
  edit-roundtrip result, unreadable fields, and the sha256 of the local raw report bundle; profile paths are redacted.
- **FR-002**: A generator MUST build the guide's support table (host x export version: `passed`, `failed`, `not run`,
  with method, host version and date) from the tracked summaries only, using the newest summary per host and export
  version; a row is `passed` only with 0 findings and, for a scripted run at the current export version, an edit
  roundtrip that agrees; the guide's table MUST equal the generated one.
- **FR-003**: A claim check MUST fail on any line outside the generated table, in the guide or the pack checklist
  text, that names a host together with a claim word ("supported", "supports", "works", "qualified", "compatible",
  "tested") while that host's current-version row is not `passed`, unless the same line says "not run", "pending" or
  "failed"; it names the file and line.
- **FR-004**: The version gate MUST require the newest scripted REAPER summary to match the current SMF export
  version with 0 findings and a passing edit roundtrip before any current-version REAPER claim; older-version rows stay
  with their version shown.
- **FR-005**: An Ableton manual checklist MUST list the steps (import, edit one note, export, reimport), the files to
  keep, the fields to observe and the fields Live cannot read; a manual run's summary uses method `manual`.
- **FR-006**: The pack's DAW import checklist text MUST name the export version, the qualified hosts (from a compiled-in
  list that `governance.daw_support` checks against the generated table) and the standard export/open folder handoff, say "not run" for unqualified hosts, and never claim drag-and-drop or Open in REAPER.
- **FR-007**: The governance REAPER report check MUST read the tracked summaries so it has data on a clean clone, and
  MUST report "not run" (not pass) when no summary exists.
- **FR-008**: Planted negatives MUST exist for FR-002 (table drift), FR-003 (unsupported claim), FR-004 (stale version,
  findings, failed edit), FR-006 (compiled-in host list differing from the table) and FR-001 (hash mismatch).
- **FR-009**: No host run, purchase, install or download is done by an agent; host runs are owner/operator steps on
  the measurement host after the paid window; an agent never starts REAPER or Live during a quiet window.
- **FR-010**: Existing exported bytes MUST NOT change; only the checklist text changes in the pack, and the change is
  covered by the export tests.

### Key Entities

- **Comparison summary**: host, host version, method, export version, date, input hashes, findings, edit result,
  unreadable fields, raw bundle sha256.
- **Support row**: host, export version, state, method, host version, date.
- **Claim finding**: file, line, sentence, host, version.

## Success Criteria *(mandatory)*

- **SC-001**: The guide table equals the generated table (0 differing bytes).
- **SC-002**: 0 support claims for rows that are not `passed`; 100% of planted negatives fail.
- **SC-003**: The REAPER check has data on a clean clone and reports `not run` with no summary.
- **SC-004**: The pack checklist lists exactly the `passed` hosts for its export version.
- **SC-005**: 0 changes to exported MIDI bytes.

## Assumptions

- MG-1088 (report schema 2 and exact comparator), MG-1089 (pack placement check) and MG-1090 (scripted edit and host
  roundtrip) have passed; MG-1020 moved the host scripts to `tools/daw/`.
- REAPER is the declared scripted host; Ableton stays manual for Round 8 (F22 note §9 items 4-5).
- Host runs happen after the paid window on the measurement host, outside quiet windows.
