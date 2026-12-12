# Feature Specification: Research ledger and records hygiene (RP-723, RP-591, RP-388, RP-485, RP-385)

**Feature Branch**: `research/clean-a`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "RP-723 research ledger hygiene. Scope: five research ledger items RP-723 (ledger schema,
home, checks), RP-591 (evidence tooling and ledger hygiene), RP-388 (machine-checkable register and screening
records), RP-485 (record integrity and correction practice), RP-385 (own experiments out of the literature register).
Doc-only outputs: docs/lab/paper/rules/RP-723-ledger-schema.md, register and screening conventions, a correction-practice rule in
docs/lab/paper/rules/, engineering asks for code checks, status.md with proposed statuses. No ledger.json edits."

Owner direction 2026-12-12: cleanup and technical debt come first. This feature is research cleanup lane A.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible research-lead decisions; no questions to the owner in this lane):

- Q: When may status.md propose "done" for an item? → A: Only when every part of the item's ledger acceptance line
  is met by committed files; an item that needs an owner ruling, engineering code or a ledger edit stays "pending",
  with what is left named.
- Q: Where does the dated correction for the reproduction-rules "blob sha256" line go? → A: In a "Dated corrections"
  section at the end of the new correction-practice rules file; the registered file is not touched.
- Q: Which five records are spot checked for RP-485? → A: Five records chosen before the check and named in plan.md:
  three done ledger items and two registered or closeout documents, including at least one record already known to
  break a rule, so the check can be seen to catch a failure.
- Q: Are actions that belong to other people or later times (resume paused reviews, carry deviation items at the next
  merge of main) done in this lane? → A: No. They become standing rules naming who acts and when.
- Q: Does this lane edit the claim record or regenerate the registers to move X7 (RP-385)? → A: No. The claim records
  feed generated registers through the paper tools, which this lane does not run or edit; the convention is written
  and the move is a follow-up (research edit of the claim record, then regeneration).

## Items in scope

| Item | Title | Ledger acceptance (short) |
|---|---|---|
| RP-723 | Research ledger schema, location and checks | Owner ruling on count, home and profile; a read-only check exists and fails on planted bad copies |
| RP-591 | Evidence tooling and research-ledger hygiene | Stale RP titles fixed; register builder flags cross-claim duplicate keys, dropped counted links and verdict_proposed; wording proposals checked; answer codes written down |
| RP-388 | Register and screening records are machine-checkable | Duplicate contrary sources flagged; fixed review_status codes; screening "supersedes" link; directness agreement; validation report explains uncounted links |
| RP-385 | Keep the project's own experiments out of the literature register | X7 moves to an internal-evidence list or carries a distinct type; counts and contrary lists exclude it |
| RP-485 | Research record integrity and correction practice | A written record rule covers each finding; a spot check of five records passes it |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader can check the research ledger against a written schema (Priority: P1) [RP-723, RP-591]

A reviewer, the lead or a future checking tool opens one document and learns what every field of the research
ledger means, which status words are allowed, which fields each record kind must carry, and which checks a valid
ledger passes. The document also states the open owner decision (how many ledgers, where the file lives, which
Spec Kit profile) without deciding it.

**Why this priority**: no tool reads the research ledger today and it has drifted before. A written schema is the
base for every later check and for the owner's ruling.

**Independent Test**: take any five records from the research ledger and check each field against the schema
document by reading only; every field and status word is described.

**Acceptance Scenarios**:

1. **Given** the schema document, **When** a reader picks a record of each record shape in the ledger, **Then** every
   key of that record is defined in the document.
2. **Given** the schema document, **When** a reader looks for the owner decision on ledger count and home, **Then** it
   is listed as open with the options and research's recommendation, and nothing in the document presents it as ruled.
3. **Given** the schema document, **When** engineering reads the check list, **Then** each check names what it reads,
   what failure looks like and a planted bad copy that must fail it.

---

### User Story 2 - Register and screening records follow written conventions (Priority: P2) [RP-388, RP-591, RP-385]

A research agent adding a source, a screening row, a contrary entry or a red-team answer follows one written
convention: one key per work, fixed review_status codes, fixed answer codes a-d, a supersedes link for reversed
screening decisions, one directness value per link, and a separate type for the project's own experiments.

**Why this priority**: the review findings show the same situation coded differently across claims, keys that differ
for one work, and the project's own experiment counted as literature.

**Independent Test**: read the conventions document and check that each RP-388, RP-591 and RP-385 finding about
records maps to one named convention.

**Acceptance Scenarios**:

1. **Given** the conventions, **When** a reader looks up how to answer a red-team finding, **Then** codes a, b, c and d
   are each defined with one example and the two cases coded differently before are resolved.
2. **Given** the conventions, **When** a reader looks up X7, **Then** the document says it is internal evidence, not
   literature, and is excluded from literature counts and contrary lists.

---

### User Story 3 - Corrections never rewrite a record of record (Priority: P2) [RP-485]

When a research record is found wrong after it is registered or closed, the writer adds a dated correction beside it
and leaves the original bytes alone; numbers that came from lost raw files say where they can be re-checked.

**Why this priority**: frozen and registered records must stay verifiable by hash; silent edits break that.

**Independent Test**: spot check five research records against the rule and record pass or fail for each.

**Acceptance Scenarios**:

1. **Given** the correction rule, **When** the reproduction-rules line that calls a file sha256 a "blob sha256" is
   checked, **Then** a dated correction exists outside the registered file and the file is unchanged.
2. **Given** the rule, **When** five records are spot checked, **Then** the result of each check is written with the
   record path and line.

---

### User Story 4 - Code checks reach engineering as asks (Priority: P3) [all five items]

Every check that needs code is written as an engineering ask with what, where and acceptance, and research writes no
code and no MG id.

**Independent Test**: count asks in status.md; each has the three parts and names the item it serves.

**Acceptance Scenarios**:

1. **Given** status.md, **When** a reader looks at any ask, **Then** it names the item, what to build, where it would
   live, and an acceptance test with a planted failing input.

### Edge Cases

- A record found wrong lives in a frozen or registered file: the correction goes in a separate dated note; the file is
  not edited (RP-485).
- A finding asks for a change to the research ledger itself (stale titles, RP-591): the fix is proposed in status.md
  for the coordinator, because this lane does not edit the ledger.
- A finding needs an owner ruling (RP-723 ledger count, home and profile): it is listed as an owner question and the
  item stays pending.
- A finding needs a generated register to change (RP-385 X7, RP-388 duplicates): generated files are not hand-edited;
  the convention is written and the regeneration or tool change is an ask.
- A finding is an action for another person or later time (resume paused reviews, carry deviation items at the next
  merge): it is recorded as a standing rule with its owner, not done here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (RP-723, RP-591)**: A research ledger schema document MUST exist at `docs/lab/paper/rules/RP-723-ledger-schema.md`,
  describing every top-level key and every feature key now present, the allowed status words, the finding triple
  format and its locator legend, and the record shapes in use.
- **FR-002 (RP-723)**: The schema document MUST describe the proposed next version (fixed status words, spec commit,
  closed-by receipt with file sha256, links to MG ids) as a proposal, keeping existing records unchanged.
- **FR-003 (RP-723)**: The schema document MUST list the read-only checks (valid JSON, unique ids, allowed status
  words, existing evidence paths, linked ids exist, closed-by hashes match, `source: RP-NNN` note form on MG entries)
  with a planted bad copy for each.
- **FR-004 (RP-723)**: The owner decision on ledger count, home and Spec Kit profile MUST be stated as open, with
  options and research's recommendation, quoting the decide card.
- **FR-005 (RP-723)**: The nine fixed research checklist items MUST be written down in one place research checklists
  can copy.
- **FR-006 (RP-388, RP-591, RP-385)**: Register and screening conventions MUST be written: one work key per work across
  claims; fixed review_status codes with no truncation; red-team answer codes a-d with definitions; a supersedes link
  for reversed screening decisions; one directness value per link agreeing between claim record and matrix; a
  separate internal-evidence type for the project's own experiments, excluded from literature counts.
- **FR-007 (RP-388, RP-591)**: The conventions MUST say what the register builder and validation report should flag:
  duplicate contrary sources per scope, cross-claim duplicate keys, counted links that stop counting, unhandled
  verdict_proposed, and the reason each uncounted supports link is not counted.
- **FR-008 (RP-485)**: A correction-practice rule MUST exist in `docs/lab/paper/rules/`, covering each RP-485 finding
  (ten findings), in the format of the existing rules files (numbered rules with Why and From, checklist items,
  prompt guidance).
- **FR-009 (RP-485)**: The rule MUST be spot checked against five research records named in plan.md before the
  check (three done ledger items, two registered or closeout documents, at least one known to break a rule), with the
  result per record in status.md.
- **FR-010 (RP-485)**: A dated correction for the reproduction-rules "blob sha256" line MUST be written outside the
  registered file, in the "Dated corrections" section of the correction-practice rules file.
- **FR-011 (RP-591)**: Corrected titles for stale ledger entries (RP-094..097, RP-105, RP-132, RP-135) MUST be proposed
  in status.md for the coordinator.
- **FR-012 (all)**: Each check that needs code MUST be an engineering ask in status.md with item, what, where and
  acceptance.
- **FR-013 (all)**: status.md MUST propose a status for each of the five items: done, or pending with what is left.
- **FR-014 (all)**: The feature MUST NOT edit `docs/lab/paper/ledger.json`, frozen or registered files, deviations.md,
  CLAUDE.md, steer.md, Codex wave or exchange tables, `docs/lab/owner/**`, tools, scripts, source or tests, and MUST NOT
  open, list or search any path containing "holdout".
- **FR-015 (all)**: New text MUST be plain English that needs no pattern-matching knowledge to read.
- **FR-016 (all)**: The work MUST be outcome-blind where it applies: it reads no experiment outcome and states no new
  number, so the outcome-blind rule is not applicable beyond quoting already committed counts with their source. It
  MUST cite only committed repository records by path and line, keep quotes under 15 words, add no listening or human
  evidence, make no paid call, and label any quoted result number as exploratory where the source does.
- **FR-017 (RP-723)**: The schema document MUST point to the existing spec-folder retirement rule (CLAUDE.md Spec Kit
  section: retire only after X06 and an owner amendment, in signed waves, readers first) instead of restating a new one.
- **FR-018 (all)**: status.md MUST name the evidence file for each FR and the branch commit that holds it (the last
  commit, recorded in the final report).

### Key Entities

- **Research ledger record**: one RP item: id, title, kind, priority, status, question, action, acceptance, findings,
  evidence, rev, and older keys (spec, progress, blockers, findings_table).
- **Finding triple**: aliases, locators, claim; decoded by the split source dictionary.
- **Register row**: a source, screening, contrary or red-team entry about one work.
- **Correction note**: dated text beside, never inside, a record of record.
- **Engineering ask**: item, what, where, acceptance.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of top-level and feature keys present in the research ledger are defined in the schema document
  (count of undefined keys is 0).
- **SC-002**: Each of the 32 findings (RP-723 7, RP-591 8, RP-388 6, RP-485 10, RP-385 1) across the five items maps to a named rule, convention, schema section, proposal
  or ask (0 unmapped), shown in status.md.
- **SC-003**: The five-record spot check is recorded with 5 results.
- **SC-004**: 0 changes to the ledger file and to every forbidden path (checked with the change list of the branch).
- **SC-005**: Checklists have 0 unticked items at close.

## Assumptions

- The owner has not ruled on RP-723 (decide card 5 "Owner ruled? No"); this lane keeps the ledger where it is.
- Research may write plain documents in `docs/lab/paper/` and `docs/lab/paper/rules/`; the docs cap question is the
  owner's and the doc cut's, and this feature adds two files (schema and conventions) plus one rules file.
- The register conventions go in one file, `docs/lab/paper/rules/RP-388-register-conventions.md`, beside the schema.
- The paper tools are not edited (they sit under a tools folder on the do-not-edit list); tool changes are asks.
