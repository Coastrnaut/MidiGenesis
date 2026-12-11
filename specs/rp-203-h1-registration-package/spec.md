# Feature Specification: RP-203 H1 registration package (draft only)

**Feature Branch**: research/paper (no new branch; research ledger feature RP-203)

**Created**: 2026-12-10 (EST)

**Status**: Draft

**Input**: User description: "RP-203 h1-registration-package: Turn the H1 registration draft into the package text on
the locked design. Starting state: registration v3 `agents-1210b/b151-h1-registration-v3.md` (0f22c0c34; replaces b143
v2 and b141), design v6.6, literals b136 (L2/L3/L6 18:19, L6 confirmed 18:23). In scope: close every b141 §14 gap, cite
the H1 sha256, show predecessors B1, B2, F0 exit, MG-1096 and design review as PASS, owner literals L2, L3, L6 filled
verbatim, only the owner authority line blank until given. Registration itself, the dated 400 cap, keys and publication
wait for separate owner authority (CR-31): blocked, not done. Registration v3 is not edited while the non-writer review
runs; needed changes are recorded as notes in the spec folder. Out of scope: hashing H1, sealing, spending. 0
registration and 0 USD. Predecessors: RP-190, 196-202; eng MG-1096; owner authority."

Sources (folder `A/` = `docs/lab/research-review-audit/agents-1210b/`): registration v3 `A/b151-h1-registration-v3.md`
(0f22c0c34), gap list `A/b141-h1-registration-draft.md` §14 (57c7d1783), design `A/b105/part-1-design-v6.6.md`
(0f22c0c34), owner literals `A/b136-h1-literals.md` (6ea69dd64), RP-190 record
`specs/rp-190-400-usd-study-design/lock-readiness.md` and `design-notes.md`, research ledger `docs/lab/paper/ledger.json`,
engineering pending ledger on `origin/round8/integ` (a6314cbee) for MG-1096. Allocation row: alloc-research.md RP-203.

Common constraints (b147): outcome-blind; holdout pruned and never opened; research never implements product changes;
no money, no provider; frozen and registration-listed paths read only; no AI attribution.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended default, recorded as a reversible research decision.

- Q: Where do the front sheet and notes live? → A: In this spec folder (`package-frontsheet.md`, `registration-notes.md`),
  so no file read by the running non-writer review changes.
- Q: What counts as a predecessor's PASS? → A: Only a committed record (ledger status "done" with evidence, or an
  engineering "pass" record) whose PASS was given by a non-writer where the row needs one; uncommitted or in-progress work
  of other agents counts as NOT PASS and is not read.
- Q: Can RP-203 be marked done in the research ledger after this run? → A: No. Its acceptance needs H1, every predecessor
  PASS and the final package text; this run delivers the front sheet, closure table and notes, and RP-203 stays pending
  with the remaining tasks listed as blocked.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Package front sheet ready for the lock (Priority: P1)

The PM and the owner open one front sheet that, together with the registration text, forms the H1 registration package:
it holds the H1 citation line (empty until H1 exists), a predecessor table (B1, B2, F0 exit, MG-1096, design review, and
RP-190, RP-196..RP-202) with each row's current state and the record that will show its PASS, the owner literals L2, L3,
L6 as they stand in the registration, and one blank owner authority line.

**Why this priority**: registration cannot be authorised without a package that shows what is done and what is not.

**Independent Test**: The front sheet has every row of the ledger acceptance; no row claims PASS without a record; the
authority line is the only owner blank.

**Acceptance Scenarios**:

1. **Given** no H1 hash exists yet, **When** the front sheet is read, **Then** the H1 line holds the §23a log-line
   template with "<AT LOCK>" and the item reads BLOCKED (no invented hash).
2. **Given** a predecessor with no PASS record, **When** the table is read, **Then** that row reads NOT PASS or BLOCKED
   with its source (ledger status, evidence) and actor.

---

### User Story 2 - b141 §14 gap closure in registration v3 (Priority: P1)

A reviewer sees, for each b141 §14 item (5 numbered contradictions and the "not placed" list), where registration v3 or
design v6.6 closes it, or why it is still open.

**Why this priority**: the ledger acceptance requires 0 open b141 §14 gaps.

**Independent Test**: The closure table has one row per gap item with a section cite in v3 or v6.6.

**Acceptance Scenarios**:

1. **Given** b141 §14, **When** the table is built, **Then** every numbered item 1-5 and every "not placed" item has a
   status (closed with cite, or open with reason and owner of the next step).

---

### User Story 3 - Registration notes (Priority: P2)

The registration writer receives, after the non-writer review, a list of changes v3 needs to become the package text
(for example carrying RP-190's DN-1/DN-2 ruling into v3 §6 and §8), without v3 being edited now.

**Why this priority**: v3 is under review and must not change mid-review.

**Independent Test**: `registration-notes.md` lists each needed change with v3 line, reason and proposed text.

**Acceptance Scenarios**:

1. **Given** a v3 line that repeats a design value now under a ruling, **When** the notes are read, **Then** the line,
   the ruling it waits on and the replacement rule are named.

### Edge Cases

- Registration v3 differs from design v6.6: v6.6 governs (v3 header); the difference is a note, not a fix.
- A b141 §14 item is closed by the design but not restated in v3: closed with the design cite, plus a note if v3 should
  point to it.
- The owner authority (CR-31) is given while this feature runs: it is recorded by the research lead, not by this agent;
  the line stays blank in this agent's files.
- A predecessor record exists but was written by a writer of the design: it does not count as the non-writer PASS.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The front sheet MUST contain the H1 citation line in the exact §23a log-line form with the hash slot
  "<AT LOCK>", and state that H1 is not hashed under this feature.
- **FR-002**: The front sheet MUST list the predecessors B1, B2, F0 exit, MG-1096, design review (ST and RP-196), RP-190
  and RP-197..RP-202, each with its current state (PASS, NOT PASS, BLOCKED), the source of that state (ledger entry,
  commit or record) and the record that will hold its PASS.
- **FR-003**: The front sheet MUST check that L2, L3 and L6 appear verbatim in registration v3 (same comparison rule as
  RP-190 SC-004) and report the count of differences.
- **FR-004**: The front sheet MUST hold exactly one blank owner line, the authority line (CR-31: registration, dated 400
  cap, keys, publication), and 0 other blank owner cells.
- **FR-005**: The front sheet MUST state "0 registration and 0 USD under RP-203".
- **FR-006**: A closure table MUST cover every b141 §14 item with status and cite.
- **FR-007**: Needed v3 changes MUST go to `registration-notes.md`; registration v3, design v6.6 and frozen files are
  not edited.
- **FR-008**: Verdicts use MET, NOT MET, BLOCKED as defined in RP-190 FR-009.
- **FR-009**: Every RP-190 design note that touches a value repeated in v3 (DN-1 G2(a), DN-2 G3, DN-3..DN-5 engineering
  prerequisites) MUST appear in `registration-notes.md` with the v3 lines that repeat it, so the package follows the same
  ruling as the design.

### Key Entities

- **Front sheet**: H1 line, predecessor table, literal check, authority line, 0-registration statement.
- **Gap closure table**: b141 §14 item, status, v3 or v6.6 cite.
- **Registration notes**: v3 line, change, reason, what it waits on.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the ledger acceptance items have a verdict on the front sheet.
- **SC-002**: Every b141 §14 item (5 numbered and each "not placed" item) has a status; open items each name the next
  actor.
- **SC-003**: 0 differences in L2, L3, L6 between b136 and v3.
- **SC-004**: Exactly 1 blank owner line (authority); 0 rows claim PASS without a record.
- **SC-005**: 0 edits to registration v3, design v6.6 or frozen files; 0 registrations, 0 USD.

## Assumptions

- The package = registration text (v3 now, its next version after review) + this front sheet; the final text is written
  only after RP-190 locks H1, so this feature delivers the front sheet and the notes now and leaves the final assembly
  as a blocked task.
- "Design review" = the ST PASS (L2 statistics reviewer) and the RP-196 50-line non-writer PASS.
- "F0 exit" = design §21 F0 acceptance (every receipt PASS), tracked by RP-200 (F0 sub-check reviews) and engineering
  receipts.
- MG-1096 status is read from the engineering pending ledger on origin/round8/integ (Round 8 ids live there until the
  merge); this agent does not change it.
