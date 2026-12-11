# Feature Specification: RP-191 floor and funding-trigger record

**Feature Branch**: research/paper (no new branch; research ledger feature RP-191)

**Created**: 2026-12-10 (EST)

**Status**: Draft

**Input**: User description: "RP-191 floor-funding-trigger-record: One dated record that fixes the owner's funding
floor and the H1 literals against the sealed trigger rule. Sources: owner floor 2026-12-10 14:58 EST (n_G >= 100, 120
preferred, no waiver after pricing), owner answers to packet b132 recorded verbatim in b136 (17:50 EST, X exposure
restated 18:03 EST, 17:50 line kept as superseded, L2/L3/L6 18:19 EST), the sealed trigger rule T1-T6 and amendments
001-004. In scope: cite each literal verbatim with its EST time, mark trigger amendment 003 as owner-approved, rejected
or superseded by decision 1, and confirm the sealed files' blob hashes are unchanged. Out of scope: any new owner
literal, pricing, and the F0b-4 receipt itself. Success criteria: the record quotes every literal with time; amendment
003 has one disposition with source; the blob hash of each sealed file equals its recorded hash; the record's commit
time is before any F0b-4 price receipt. Predecessors: none (owner words exist)." Steer: `docs/lab/engineering/steer.md`
at 844e3741f §5 decision 1 and §8 B1 item 5. Allocation row: alloc-research.md RP-191.

Common constraints (b147): outcome-blind (no RC1 or lane result, cells file, MidiGenesis-out folder or the outcome
sections of rulings-2026-12-10.md read); any search under out/ or the repository root prunes the holdout folder and
never opens it; research never implements product changes; no money is spent and no provider is called; frozen and
registration-listed paths are read only; no AI attribution.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended default, recorded as a reversible research decision.

- Q: Which single disposition does amendment 003 get? → A: Owner-approved: the sealed 003 (d85fcbb1f) carries the
  owner's words "Add the guard (Recommended)" (2026-12-09, PM relay), corrected within that approval by research
  amendment 004 (1bda1bbfc). "Superseded by decision 1" is not used as 003's disposition, because no owner literal
  says so; the record separately states research's reading that the whole sealed T1-T6 set (with 001-004) belongs to
  the legacy S/W/S-nolock/D design, is kept unactivated and unedited as a documented alternative (steer.md 93335f23b
  lines 735 and 2647), and does not decide funding for the GEN vs P+ study, where decision 1 (the floor) and the B1
  closure govern.
- Q: Which commit of b136 does the record quote? → A: The last commit that touched b136 at writing (6ea69dd64,
  18:23 EST), which contains every literal including the 18:23 L6 confirmation; earlier b136 commits are listed as the
  commits where each line first appeared.
- Q: How is "dated before any F0b-4 price receipt" checked when this agent does not commit? → A: The record states
  the search made at writing (no commit message or file names an F0b-4 price receipt) and the committer repeats the
  same search just before committing; the result goes in status.md. If a receipt exists by then, the record says so
  and SC-004 is reported as not met (no back-dating).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Close B1 item 5 with one owner floor record (Priority: P1)

The statistics reviewer (ST) closing B1 (steer §8, item 5 "the owner's floor record (decision 1)") opens one file and
finds the owner's floor decision quoted word for word with its date and EST time, the source commit, and the fact that
it was fixed before any price receipt.

**Why this priority**: B1 cannot close without item 5, and B1 blocks pricing (F0b-4) and the study pilot.

**Independent Test**: Open the record; check that the floor text equals steer.md at 844e3741f §5 item 1 and the b136
floor line, each with its EST time and commit.

**Acceptance Scenarios**:

1. **Given** steer.md at 844e3741f, **When** the reviewer compares the record's floor quote with §5 item 1, **Then**
   the words, the time 14:58 EST and the owner label "all recommended" match.
2. **Given** no F0b-4 price receipt exists in the repository history at the time of writing, **When** the record is
   read, **Then** it states the search made and its result (no receipt), and names the check the committer repeats.

---

### User Story 2 - Every H1 literal in one place, verbatim, with its time (Priority: P1)

The H1 lock (RP-190, design §23) needs the owner literals as inputs. A reader sees each literal of b136 quoted
verbatim with its EST time and commit, the superseded 17:50 X exposure line marked as superseded, and L2, L3, L6 of
18:19 EST plus the 18:23 EST L6 confirmation.

**Why this priority**: The H1 text cannot carry blank owner cells; a single verbatim list stops paraphrase drift.

**Independent Test**: Compare each quoted line in the record byte for byte with b136 at 6ea69dd64 (the last commit
that touched b136 at writing; the superseded line with 69413b63d); every b136 literal line appears once.

**Acceptance Scenarios**:

1. **Given** b136 has 12 literal lines in its first block and 3 in its 18:19 block, **When** the record is checked,
   **Then** all 15 appear verbatim, each with its EST time, and the superseded 17:50 X exposure line appears once,
   labelled superseded by the 18:03 restatement.
2. **Given** the 18:23 EST "Keep medium" confirmation in b136's history, **When** the record is read, **Then** it is
   quoted with its time and tied to L6.

---

### User Story 3 - The sealed trigger rule stands untouched, amendment 003 has one disposition (Priority: P2)

A reviewer sees the sealed rule T1-T6 and amendments 001-004 (and the 003 draft) listed with sealing commit, blob id
at sealing, blob id now and sha256, all unchanged; and amendment 003 has exactly one disposition with its source.

**Why this priority**: The study's record must show no sealed file was edited after its seal and that the trigger
rule's status against decision 1 is stated, not implied.

**Independent Test**: Re-run the blob comparison (sealing commit blob vs current blob) for the six files; all equal.

**Acceptance Scenarios**:

1. **Given** the six trigger files, **When** the blob id at each sealing commit is compared with the blob id now,
   **Then** all six are equal and each file has exactly one commit in its history.
2. **Given** amendment 003 (sealed d85fcbb1f with the owner's words "Add the guard (Recommended)"), **When** the record
   is read, **Then** it carries one disposition from {owner-approved, rejected, superseded by decision 1}, its source,
   and how the sealed rule relates to decision 1 for the GEN vs P+ study.

### Edge Cases

- A literal in b136 changes after the record is written: the record names the b136 commit it quotes; a later change
  is a new line in the record's change log, never an edit of a quoted line.
- An F0b-4 price receipt lands before the record is committed: the record cannot meet SC-004; it must say so and the
  research lead records the order honestly (no back-dating).
- A sealed file's blob differs: the record reports the difference as a finding for the research lead and does not
  edit or restore any file.
- The 12-09 ledger audit still calls amendment 003 "a draft, not in force": the record notes the audit row is stale
  (sealed 003 exists at d85fcbb1f) and does not edit the audit.
- The steer floor arithmetic (100 pairs at U <= 1,500,000; 120 at <= 1,250,000) differs from b136's (100 at U <=
  1,293,103 and 120 at <= 1,102,941 with X 60 and r 2): both are quoted with their conditions; the record does not
  choose between them (RP-190 owns the arithmetic).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The record MUST quote the owner floor decision (steer.md 844e3741f §5 item 1, owner label "all
  recommended", 14:58 EST) word for word, with commit and section.
- **FR-002**: The record MUST quote every literal line of b136 (first block, the 18:03 restatement, the 18:19 block)
  word for word with its EST time and the b136 commit, and mark the 17:50 X exposure line as superseded.
- **FR-003**: The record MUST quote the 18:23 EST L6 confirmation ("Keep medium") from b136 with its time.
- **FR-004**: The record MUST list the sealed rule and amendments 001, 002, 003, 004 and the 003 draft, each with
  owner words (where any), sealing commit, blob id at sealing, blob id now, sha256 now and the number of commits that
  touched the file.
- **FR-005**: The record MUST give amendment 003 exactly one disposition from {owner-approved, rejected, superseded by
  decision 1} and cite its source (commit and owner words). Per the clarification, the disposition is owner-approved
  (d85fcbb1f, "Add the guard (Recommended)"), read with amendment 004.
- **FR-006**: The record MUST state how the sealed T1-T6 rule relates to decision 1 for the GEN vs P+ study, citing
  the steering text it relies on, labelled as research's reading (not an owner literal), without creating any new
  owner literal.
- **FR-007**: The record MUST state that no F0b-4 price receipt exists at writing time, the search used, and the check
  the committer repeats before committing.
- **FR-008**: The record MUST NOT edit any sealed, frozen or registration-listed file, and MUST NOT add an owner
  literal; L2, L3, L6 are quoted as the owner gave them.
- **FR-009**: The record MUST be outcome-blind: it reads no run output, cells file, MidiGenesis-out folder or
  rulings-2026-12-10.md, and says so.
- **FR-010**: Anything that needs owner words or engineering output not yet in the repository MUST be listed as open,
  not filled in.
- **FR-011**: The results of every check (literal comparison, blob comparison, receipt search at writing and the
  committer's repeat) MUST be logged in the feature's `status.md` evidence log.

### Key Entities

- **Owner literal**: verbatim owner text, EST time, relay route (PM session), commit holding it, status (in force or
  superseded).
- **Sealed trigger file**: path, sealing commit, owner words, blob id at sealing, blob id now, sha256 now.
- **Disposition**: the single status of amendment 003, with source.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of owner literals in b136 and the steer §5 floor appear verbatim with an EST time (16 floor and H1
  lines plus the 18:23 confirmation; the superseded 17:50 line once, labelled).
- **SC-002**: Amendment 003 has exactly 1 disposition with a commit and the owner's words as source.
- **SC-003**: 6 of 6 trigger files have blob at sealing equal to blob now; 0 sealed files edited.
- **SC-004**: At writing, 0 F0b-4 price receipts exist in the repository history; the record's commit time is
  before any such receipt (checked by the committer).
- **SC-005**: 0 new owner literals and 0 blank owner cells in the record.

## Assumptions

- "Decision 1" is steer.md 844e3741f §5 item 1 (the study floor), as steer §8 B1 item 5 names it.
- The owner's 14:58 EST words are the 13.9 selection "all recommended" recorded in steer.md 844e3741f §5; the
  floor's content is the §5 item 1 text it confirmed.
- The record lives at `docs/lab/research-review-audit/study400-floor-trigger-record.md` (beside the trigger files).
- "Sealed files' blob hashes unchanged" means the git blob id at the sealing commit equals the blob id now, with the
  sha256 of the current blob shown beside it.
- The commit is made by the research lead, not by this feature's agent.
