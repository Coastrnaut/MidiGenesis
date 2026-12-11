# Feature Specification: RP-190 400 USD study design to an H1-lockable text

**Feature Branch**: research/paper (no new branch; research ledger feature RP-190)

**Created**: 2026-12-10 (EST)

**Status**: Draft

**Input**: User description: "RP-190 study-design-v65-lock: Bring the 400 USD study design (GEN vs P+, F16) to a text
that can be hashed at H1. Current text: design v6.6 (`agents-1210b/b105/part-1-design-v6.6.md`, 0f22c0c34) built from
v6.5 and its dispositions (b140 F1-F20, b141 gaps 1-5), the v6.6 change list (b145 F2/F7/P4/A1-A15, b149 effort notes)
and the owner literals of b136, including L2/L3/L6 of 18:19 EST (L6 confirmed 18:23). Verify and record: dispositions
coverage of every b140 F-id and b141 gap; an independent `python -I` arithmetic re-run (rho, W, U, n_G >= 100 at the
stated U edge, g_max) at N = 3 (144 dispatches) with N = 4 (192) stated in Appendix Z; G2 pilot rules and G3 estimand
rules match steer §8 value by value; L2/L3/L6 verbatim, 0 blank owner cells; the 6 pilot-blocking findings-backlog
entries placed; the §23a byte-range rule passes a dry hash; ST PASS by a non-writer. Design v6.6 and registration v3 are
not edited while the non-writer review runs: needed changes are recorded as notes in the spec folder. Out of scope: the
H1 hash itself, registration, pricing, any send."

Sources (folder `A/` = `docs/lab/research-review-audit/agents-1210b/`): design `A/b105/part-1-design-v6.6.md`
(0f22c0c34), change list `A/b105/part-1-v6.6-changes.md` (0f22c0c34), dispositions `A/b105/part-1-v6.5-dispositions.md`
(f8ed5578f), red team `A/b140-v6.4-redteam.md`, registration gaps `A/b141-h1-registration-draft.md` §14, closure check
`A/b145-v6.5-closure-check.md`, owner literals `A/b136-h1-literals.md` (6ea69dd64), steer `docs/lab/engineering/steer.md`
at 844e3741f §8, findings backlog `docs/lab/paper/findings-backlog.md` §11 (the 6 "Yes" entries), audit `A/b73-rev-status.md`
§4. Allocation row: `C:/GIT/MidiGenesis-tmp/alloc-research.md` RP-190.

Common constraints (b147): outcome-blind (no RC1 or lane result, cells file, MidiGenesis-out folder or rulings-2026-12-10.md
read); any search under out/ or the repository root prunes the holdout folder and never opens it; research never
implements product changes; no money is spent and no provider is called; frozen and registration-listed paths are read
only; no AI attribution.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended default, recorded as a reversible research decision.

- Q: Where does the lock-readiness record live? → A: In the spec folder as `lock-readiness.md` (with `design-notes.md`
  beside it), not in `agents-1210b/`, so no file another agent or the running non-writer review reads is touched.
- Q: How is W checked when its value depends on the proven per-request input bound (MG-1127), which does not exist yet?
  → A: The program checks W's formula and its stated relation to U (disclosure only, never reserved); its value is
  reported BLOCKED on MG-1127, not invented. The F4 output term (16 x 3N x 3000) is computed.
- Q: Where is each findings-backlog placement recorded so that it has a commit? → A: A short dated section appended to
  `docs/lab/paper/findings-backlog.md` (a research living doc, not frozen) lists the 6 placements; the lead's commit of
  that file is the placement commit, and existing placements cite the commit where they were first recorded.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One lock-readiness record for the design (Priority: P1)

The statistics reviewer (ST, the L2 reviewer) and the PM open one record in the spec folder and see, for the current
design text, whether each RP-190 acceptance item holds: disposition coverage, arithmetic, the steer §8 values, the owner
literals, the findings-backlog placements and the byte-rule dry hash, each with its evidence (file, line, commit or
command output).

**Why this priority**: H1 cannot lock until every item holds, and RP-196, RP-201 and RP-203 wait on RP-190.

**Independent Test**: Open the record; every acceptance item of the ledger row has one section with a verdict (MET, NOT
MET or BLOCKED) and its evidence.

**Acceptance Scenarios**:

1. **Given** design v6.6 at 0f22c0c34, **When** the reviewer reads the record, **Then** each of the seven acceptance
   items has a verdict and evidence, and no verdict claims a review that has not happened.
2. **Given** an item that needs a non-writer or owner act, **When** the record is read, **Then** that item reads BLOCKED
   with the act and actor named.

---

### User Story 2 - Independent arithmetic re-run (Priority: P1)

ST or any reader re-runs the money arithmetic from the formulas alone (no number copied from the design) and compares
the results with the design's stated values.

**Why this priority**: the floor (n_G >= 100) and the funding edge decide go or no-go at pricing.

**Independent Test**: Run the recorded `python -I` program; its printed values equal the design's stated values.

**Acceptance Scenarios**:

1. **Given** X = 60,000,000, r = 2, s = 8, N = 3, **When** the program runs, **Then** it prints the floor edge U_dev
   1,293,103 (n_G 100) and n_G 90 at 1,293,104, rho 144, the 120-pair edge 1,102,941, D and E_avail at the edge, the
   pilot bound U <= 2,187,500, the idle pilot remainder at the edge, and g_max at the edge, each compared with the design.
2. **Given** N = 4, **When** the program runs, **Then** it prints rho 192 and F4 output 576,000, matching Appendix Z.

---

### User Story 3 - Steer §8 value table for ST (Priority: P1)

ST ticks a value-by-value table: each steer §8 value (>= 2 of 8; 2..14 of 16; 16U <= 40,000,000; 20%; 10 points;
0.10/0.90) next to the design line that carries it, with the same value and condition.

**Why this priority**: G2 and G3 must match the steering text before H1.

**Independent Test**: Each table row cites a design line; the reviewer column is empty until ST fills it.

**Acceptance Scenarios**:

1. **Given** steer §8 at 844e3741f, **When** the table is built, **Then** it has one row per value, with the design
   section and line, the condition, research's match note, and an empty ST column.

---

### User Story 4 - Pilot-blocking findings placed (Priority: P2)

The PM sees where each of the 6 findings-backlog entries that block the 400 USD study (findings-backlog §11: FB-071,
FB-072, FB-073, FB-075, FB-076, FB-078) stands for the GEN vs P+ design: placed (row and commit), or not applicable with
a reason.

**Why this priority**: b73 §4 left them without a row; the allocation folded them into RP-190.

**Independent Test**: The placement table has 6 rows, each with a placement or a not-applicable reason and a commit.

**Acceptance Scenarios**:

1. **Given** the 6 entries, **When** the table is read, **Then** each row names the design section it maps to (or none),
   the MG row or amendment that holds it, and the commit where that placement is recorded.

### Edge Cases

- The ledger row names v6.5, but the text has moved to v6.6: the record checks v6.6 and maps every v6.5 disposition to
  its v6.6 section.
- A check finds a defect in v6.6: the design is not edited; the defect goes to `design-notes.md` in the spec folder with
  the proposed text, and the item reads NOT MET.
- A finding entry was raised against the legacy S/W/S-nolock design: it is marked not applicable with the reason, not
  forced into the GEN vs P+ text.
- The dry hash range rule is ambiguous on the file: the record states the ambiguity and the hash of each reading.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The record MUST list every b140 finding id F1-F20 and every b141 gap 1-5 with its disposition, its v6.5
  section and its v6.6 section, and count rows with no section (target 0).
- **FR-002**: The record MUST contain an arithmetic program written from the formulas of design §13, §14 and §23a F6, run
  with `python -I` and exact integers, its full output, and a comparison table of computed vs stated values for rho, W
  (formula and its disclosure-only role; value BLOCKED on MG-1127), U, n_G at the edge and one step above, D, E_avail, the pilot bound, the idle remainder and
  g_max (both stated cases), at N = 3, plus the N = 4 values of Appendix Z.
- **FR-003**: The record MUST contain a steer §8 table with one row per value (>= 2 of 8; 2..14 of 16; 16U <= 40,000,000;
  20%; 10 points; 0.10/0.90; plus "no automatic second pilot" and "estimand at-cap"), each with the design line, the
  condition, research's match note and an empty ST tick column.
- **FR-004**: The record MUST compare the L2, L3 and L6 cells of design §23 and §23a with the b136 "Added 18:19" block
  character by character and report the count of differences and the count of blank owner cells (target 0 and 0).
- **FR-005**: The record MUST place each of the 6 pilot-blocking findings (FB-071, 072, 073, 075, 076, 078) with a
  design section or a not-applicable reason, the holding MG row or amendment, and a commit; the placements are also
  appended as one dated section to `docs/lab/paper/findings-backlog.md` (no other line of that file changes).
- **FR-006**: The record MUST apply the §23a byte rule to the v6.6 blob at 0f22c0c34 as a dry run (the lock fields still
  unfilled, so this is not H1) and report the blob checks (CR count, Appendix Z heading count, byte range end) and the
  resulting sha256, labelled "dry, not H1".
- **FR-007**: Any change v6.6 needs MUST be written to `design-notes.md` in the spec folder (finding, line, proposed
  text); the design and registration files are not edited by this feature.
- **FR-008**: The ST PASS and the RP-196 50-line PASS MUST be shown as BLOCKED until a non-writer gives them; research
  never fills the ST column.

- **FR-009**: Verdicts MUST use three values: MET (the check ran and its target holds, with evidence), NOT MET (the check
  ran and its target fails; a design note names the fix), BLOCKED (the check needs an act by someone other than this
  agent, named with the actor, or an input that does not exist yet).

### Key Entities

- **Lock-readiness record**: one file with seven acceptance sections and a verdict per section.
- **Arithmetic program**: a short program recorded verbatim inside the record, with its output.
- **Design notes**: needed v6.6 changes for the writer after the non-writer review.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 25 of 25 disposition ids (F1-F20, gaps 1-5) have a v6.6 section; 0 without.
- **SC-002**: Every recomputed value equals the stated design value (0 mismatches), or each mismatch is a design note.
- **SC-003**: The steer §8 table has a row for each of the 6 numeric values and the 2 rule values, each with a design line.
- **SC-004**: For each of L2, L3, L6, the b136 line text after "Lk = " occurs in the design as one contiguous string
  after joining wrapped lines (line breaks plus indentation read as one space, Markdown table pipes and bold markers
  removed); 0 literals missing, and 0 blank owner cells in §23 and §23a.
- **SC-005**: 6 of 6 findings entries placed or marked not applicable with a reason and a commit.
- **SC-006**: The dry hash runs on the stated byte range and the blob checks report 0 CR bytes and exactly 1 Appendix Z
  heading.
- **SC-007**: 0 edits to design v6.6, registration v3 or any frozen file under this feature; the only file changed
  outside the spec folder is `docs/lab/paper/findings-backlog.md`, by one appended section.

## Assumptions

- The H1-lockable text is v6.6 (it supersedes v6.5 per its own header); "v6.5" in the ledger title is read as "the
  current design draft" (reversible research decision).
- The "6 findings-backlog entries that block the study pilot" are the six "Yes" entries of findings-backlog §11
  (FB-071, 072, 073, 075, 076, 078), the section committed at cb8aa9804 that b73 §4 cites.
- ST is the L2 statistics reviewer (design §22): a fresh session that wrote none of the design; this agent is a writer of
  this record and cannot give ST PASS.
- Commits are made by the research lead; "commit" cells name existing commits; the record's own commit is added by the
  committer.
