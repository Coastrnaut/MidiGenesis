# Feature Specification: RP-251 information-only findings (paper and evidence)

**Feature Branch**: `research/rp-251`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "RP-251 Information-only findings: paper/evidence. Do the 46 information-only rows of docs/lab/paper/findings/RP-251.tsv (evidence register, argument nodes, review-cycle records) still hold against recorded evidence and current main, or does any need an MG ask? Research only, no builds, no paid calls, holdout never touched."

## Scope update (2026-12-12, coordinator after the ledger split)

RP-251 is superseded on main's research ledger. Its findings now live in six child items (field parent RP-251).
This folder serves those six; the other 40 rows of the parent table were dropped as information only by the owner
(2026-12-12) and are out of scope.

| Child | Question | Acceptance |
|---|---|---|
| RP-495 | Did the workspace refuse stale and locked edits in X4? | X4 cited with 80/80 per class and its untested cases (over-refusal, concurrency, crash). |
| RP-496 | How often did MGL and plan round trips reproduce the score? | X5 and X8 cited with denominators and overlap-drop counts. |
| RP-497 | Did nondominated selection differ from the composite score in X7? | X7 cited with median 8 of 10, 0.68 vs 0.70 random, fixed weights. |
| RP-498 | Did density and energy move their attributes in X3? | X3 cited with rho over 3 levels and energy 0 of 6. |
| RP-499 | Which metrics were invariant and moved under shuffle in X6? | X6 cited per metric with its n of 24. |
| RP-500 | Were replays byte-identical in X1? | X1 cited with 72/72, 60/60 and the one-machine, fixed-build limit. |

"Cited" means: the paper's experiment record (experiments.md), the manuscript or technical report, and the argument
node that uses the result state the number with its denominator and limit, and the adversarial review records a match
against the hashed result file.

## Clarifications

### Session 2026-12-12

- Q: When a row's feature is only partly present at main, is it proposed or closed? → A: Proposed only when the row's own summary names behaviour that main lacks and no other record or ask already covers it; otherwise closed with the gap in the note (recommended default, autonomous).
- Q: When a paper statement describes the pinned build and main has changed since, is the row reopened? → A: No; closed when the paper-code mismatch table records the change, reopened only if nothing records it (recommended default, autonomous).
- Q: Which revision is "current main" for paper text? → A: research/paper HEAD for docs/lab/paper text (newer than main), local main for code (recommended default, autonomous).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every findings row gets one outcome with evidence (Priority: P1)

The research lead opens the outcomes table and sees, for each of the six child items, one outcome (closed, proposed,
reopened or owner) and the file:line or recorded result that settles it.

**Why this priority**: It is the record's acceptance text; without it the record cannot pass.

**Independent Test**: `docs/lab/paper/findings/RP-251-outcomes.tsv` has one line per child RP-495..RP-500 with a
non-empty outcome and evidence.

**Acceptance Scenarios**:

1. **Given** the six child items, **When** the analysis ends, **Then** the outcomes table has 6 rows, each with
   one of the four outcomes and an evidence cell.
2. **Given** a row whose cited code or text is unchanged at current main, **When** it is re-read, **Then** it is
   `closed` and the evidence names the file:line read.
3. **Given** a row whose cited feature is only partly present, **When** it is re-read, **Then** it is `proposed`
   with a file:line, the change and an acceptance test, or `closed` with the gap named in the note.

---

### User Story 2 - Engineering gets each actionable gap as an ask (Priority: P2)

The engineering lead reads the status file and finds each proposed ask in one line.

**Why this priority**: Gaps found while re-reading must reach engineering, not stay in a table.

**Independent Test**: Every `proposed` row in the outcomes table has one line in status.md.

**Acceptance Scenarios**:

1. **Given** a proposed row, **When** status.md is read, **Then** it lists the ask with its row_key.

---

### User Story 3 - A short reusable rules file (Priority: P3)

A later feature author reads `docs/lab/paper/rules/RP-251-info-paper-evidence.md` and gets 3-10 plain rules for
keeping paper evidence statements checkable, each with `Why:` and `From:`, plus checklist items and prompt guidance.

**Why this priority**: Owner 2026-12-12: main gets a short instruction set, not raw tables.

**Independent Test**: The rules file exists, is under 8 KB, and each rule has `Why:` and `From:` lines.

**Acceptance Scenarios**:

1. **Given** the outcomes, **When** the rules are distilled, **Then** each rule cites at most 3 row_keys or a count.

### Edge Cases

- A cited path moved (for example a file renamed or a line shifted): read the new location; it is not a removal.
- A cited file exists only on an unmerged branch: note it; judge the row on what main holds.
- A paper statement describes the pinned build while main has since changed: closed when the change is recorded in
  the paper-code mismatch table; reopened only when the paper presents it as current and nothing records the change.
- A child's own summary text misstates or mislabels a recorded number while the paper records are right: the child
  still closes on the paper records; the note names the summary error so the coordinator can correct the ledger text.
- A paper wording gap (a number cited without its denominator or limit) is fixed in the paper by research, not sent to
  engineering as an MG ask; it is recorded in the note and the child stays open until the wording is fixed.
- Docs on research/paper are newer than on main: read paper text at research/paper, code at main.
- A row whose reopen condition names a future request (for example "if a spec item asks..."): closed unless such a
  request exists.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST give each child RP-495..RP-500 exactly one outcome (closed, proposed, reopened or owner) and a proposed ledger status for the coordinator to record.
- **FR-002**: Each outcome MUST carry evidence: a file:line, a commit, or a recorded result.
- **FR-003**: A `proposed` row MUST name the file:line, the change and an acceptance test; it is used only when the row summary names behaviour main lacks and no other record covers it.
- **FR-004**: A `reopened` row MUST name the recorded result that contradicts the current text.
- **FR-005**: An `owner` row MUST give the exact question; research never resolves it.
- **FR-006**: Outcomes MUST be written to `docs/lab/paper/findings/RP-251-outcomes.tsv` with columns
  `row_key outcome evidence note` (brief v2), one line per child finding; row_key is `<child id>:<finding key>`.
- **FR-007** (all children): A rules file `docs/lab/paper/rules/RP-251-info-paper-evidence.md` MUST hold 3-10 rules with `Why:` and
  `From:`, a Checklist items section and a Prompt guidance section, under 8 KB, with no row tables.
- **FR-008** (all children): `specs/rp-251-info-paper-evidence/status.md` MUST give outcome counts, proposed asks (one line each),
  owner questions, the rules file path and rule count, and the last commit.
- **FR-009**: The work MUST NOT touch the holdout, run builds, tests, tokens or product binaries, make paid calls,
  edit `docs/lab/paper/ledger.json` (the coordinator records statuses), push anywhere but `research/rp-251`, or edit
  files outside this spec folder, the outcomes table and the rules file.
- **FR-010**: Work in progress MUST be committed after every skill and every 25 rows or fewer.

### Key Entities

- **Findings row**: row_key, source path and lines, summary, rationale, reopen condition.
- **Outcome**: row_key, outcome, evidence, note.
- **Rule**: imperative line, Why, From.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 children have an outcome, evidence and a proposed status (100%).
- **SC-002**: Every proposed row appears once in status.md; every owner row has a question.
- **SC-003**: The rules file has 3-10 rules and is under 8 KB.
- **SC-004**: No commit touches a forbidden path (holdout, src, tests, tools, scripts, CMake, ledger, findings table).

## Assumptions

- "Current main" for code is local `main` at the time of analysis; paper text is read at research/paper HEAD,
  which is newer than main for docs/lab/paper.
- Recorded raw result files that are not on disk are judged through the paper's recorded checks (adversarial
  review, experiments.md, artifact manifest hashes).
- Historical review-cycle blobs are immutable records; they close unless a later record contradicts them.
