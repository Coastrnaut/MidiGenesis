# Feature Specification: Remove rounds 4: research's CLAUDE.md section (RP-236)

**Feature Directory**: `specs/rp-236-remove-rounds-4-research`
**Created**: 2026-12-10
**Status**: Draft (proposed wording only; CLAUDE.md is not edited by this feature's agent)
**Input**: Research allocation row RP-236: "Reword the research section of CLAUDE.md to backlog/feature terms in its
own commit (CLAUDE.md alone, research section only). Owner basis O-18:14 and O-18:15 (verbatim §0)."

## Owner basis (verbatim)

- O-18:14 (2026-12-10 18:14 EST, PM relay): "its needs to remove all mentions of rounds and things from tests and
  source code and documentation. we dont work in rounds anymore, its just current engineering work and the feature
  backlog, that is a big part of the refactor and simplification"
- O-18:15 (2026-12-10 18:15 EST, scope choice): "All live files; frozen kept (Rec.)"
- Plain-English basis (2026-12-10 18:11 EST, PM relay): "the repo needs to be easier to read and understand, it
  shouldnt expect an understanding of regex to understand, it should only require english and basic programming skills"

## Terms

- **Research section**: the part of CLAUDE.md from the heading "Research lead" up to the next top-level heading
  ("Resume"). It is owned by the research session; every other section is engineering's.
- **Live planning use of "round"**: the word round (or Round N, R6, R7, R8) used to tell a reader where work belongs or
  when it starts now (for example "the next round", "a new Round 6 MG id", "Round 6 items", "Round 7 draft").
- **Historical name**: a word that names a fixed file path or a past dated decision; it is not live planning.
- **Named command**: a command a reader runs by name, with no pattern to type (for example a test preset or label made
  by engineering's MG-1164).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a reversible research-agent default, to be confirmed by the research lead.

- Q: Where does the exact governance and docs test command live once the research section stops showing a pattern? → A: The research section points to the engineering rule in the same file that already shows it ("After each merge run ..." in the Gates rule), and names MG-1164's named command as its replacement when it exists. No new file holds the command.
- Q: What replaces "until the owner starts the next round" and similar live planning phrases? → A: The owner's own terms from O-18:14: "the feature backlog" and "current engineering work".
- Q: Does the RP-236 file also reword engineering's sections of CLAUDE.md? → A: No. Engineering sections are B30 (engineering, no MG id yet); RP-236 lists any round words it sees there only as a note for engineering.

## User Scenarios & Testing

### User Story 1 - Proposed wording file (Priority: P1)

The research lead gets one new file with the full proposed text of the research section, ready to paste in its own
commit, plus a line-by-line change table.

**Why this priority**: it is the only part safe now; the edit itself belongs to the research lead.

**Independent Test**: a reader compares the proposed text with the current section and finds every bullet kept in
meaning, every live planning "round" gone and each change listed in the table.

**Acceptance Scenarios**:

1. **Given** the current section, **When** the proposed text is read, **Then** it contains no live planning use of
   round, Round N, R6, R7 or R8.
2. **Given** the change table, **When** each row is checked against both texts, **Then** every changed line has a row
   with the old wording's place, the new wording and the reason.
3. **Given** the section's dated owner quotes, **When** compared, **Then** each quote is kept word for word.

### User Story 2 - No typed patterns (Priority: P2)

The proposed section asks no reader to type a pattern; the governance and docs test step is described by name.

**Independent Test**: the proposed text has no test-selection pattern; the step names the tests in words and says
which named command replaces the typed one once it exists.

**Acceptance Scenarios**:

1. **Given** the proposed text, **When** read, **Then** the test step says in words which tests run and how (through
   the build token, below-normal priority), with no pattern.
2. **Given** that MG-1164's named command does not exist yet, **When** read, **Then** the text points to the engineering
   Gates rule in the same file that already shows the exact command, and names MG-1164's command as its replacement.

### User Story 3 - Commit and confirmation notes (Priority: P3)

The file says how the research lead applies it: one commit touching CLAUDE.md alone, the research section only, the
owner's 18:14 and 18:15 words quoted in the commit message, and confirmation in the lead session.

**Independent Test**: the file has a draft commit message with both quotes verbatim, and a short check list for the
commit.

### Edge Cases

- A dated owner quote contains a round word: it stays verbatim (history, not instruction).
- A path such as `docs/lab/round6/paper-code-mismatches.md` contains a round word: the path stays until RP-234 renames
  it; the text around it stops using round as planning.
- The research section also names a sibling rule ("the next round") that the owner replaced with "the feature backlog":
  the new wording uses the owner's term.
- The CLAUDE.md research section changes again before the research lead applies this file: the file records the
  commit it was drafted against, and the lead redrafts if the section's text differs.

## Requirements

### Functional Requirements

- **FR-001**: The feature MUST write one new file under `docs/lab/research-review-audit/rp-236/` with the full
  proposed research section text.
- **FR-002**: The proposed text MUST have zero live planning uses of round, Round N, R6, R7 or R8; historical names
  (paths, dated quotes) are allowed and each is listed with its reason.
- **FR-003**: Every existing rule in the section MUST survive in meaning; no rule is added or dropped beyond the wording
  changes listed.
- **FR-004**: Dated owner quotes MUST be kept verbatim.
- **FR-005**: The proposed text MUST contain no pattern for the reader to type.
- **FR-006**: The file MUST include a change table, a draft commit message quoting O-18:14 and O-18:15 verbatim, and the
  commit it was drafted against.
- **FR-007**: The agent MUST NOT edit CLAUDE.md or commit; the edit, the commit and the lead-session confirmation stay
  open, with their blockers named: the research lead applies and commits (this run's no-edit and no-commit rule), the
  lead session confirms the CLAUDE.md change, and RP-233 is recorded done first (its allow-list decides which names stay).

### Key Entities

- **Proposed section**: the full replacement text.
- **Change row**: bullet, old wording (place), new wording, reason.

## Success Criteria

- **SC-001**: 0 live planning uses of a round word in the proposed text (counted by reading each match).
- **SC-002**: 100% of current bullets map to a proposed bullet (same count or each merge explained).
- **SC-003**: 100% of dated owner quotes kept word for word.
- **SC-004**: 0 typed patterns in the proposed text.

## Assumptions

- CLAUDE.md text read at research/paper's checked-out commit; the section-ownership rule in CLAUDE.md lets research
  edit only this section, in a commit touching CLAUDE.md alone.
- MG-1164 (named test commands) is engineering work not done yet.
- RP-233's inventory exists as an untracked draft; it is not yet recorded done.
- No build, token, ctest or money is used.
