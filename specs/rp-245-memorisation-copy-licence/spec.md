# Feature Specification: RP-245 memorisation, copy screening and licence analysis (children RP-372..RP-375)

**Feature Branch**: `research/rp-245`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "RP-245 analysis, scoped to its four ledger children on main (RP-372 offline memorisation
screen and copy-screen miss rate; RP-373 Q9 copy-screen rule fixtures and boundary cases; RP-374 licence register and
source verification; RP-375 reference-set audit and album baseline). Doc-only research analysis: give each child
finding an outcome, write the outcomes file, a rules file and status.md with a proposed status per child."

Parent RP-245 is `superseded` on main. Its findings now live in four children (field `parent` = RP-245 in
`docs/lab/paper/ledger.json` on main). Each child has a question, an action (`study`) and one acceptance line. This
feature analyses the child findings only. It never edits the ledger: it proposes a status per child, and the
coordinator records it.

## Clarifications

### Session 2026-12-12

Run autonomously: each answer is the recommended default, recorded as a reversible research decision.

- Q: What status is proposed for a child whose acceptance line is only partly met? → A: `pending`, with the unmet
  part and its blocker named; `done` only when every part of the acceptance line is met.
- Q: What is the row key of an outcome line? → A: `<child id>:<idea ids as in the ledger finding>`, for example
  `RP-374:i7575`; one line per child finding (16 lines).
- Q: May the regenerated X8 plans stand in for the lost 137 sequences? → A: Not by this feature; the substitution
  changes the sample, so it is an owner question.
- Q: How are recorded E04 flags counted? → A: A read-only count of the recorded cases file; cases with no screen
  result (refused plantings) are counted separately and never as misses.
- Q: Is the rules file still written although the findings stay off main? → A: Yes; the rules file is the short
  instruction set main receives (brief v2), and the outcomes file stays in docs/lab/paper/findings/.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Memorisation screen and copy-screen miss rate (RP-372) (Priority: P1)

The research lead wants to know whether model-written THEME and MOTIF sequences have been screened against
public-domain tunes, and what the existing copy screen misses on planted altered copies. The analyst reads the paper
text, the recorded E04 run and the X8 record, and gives each RP-372 finding an outcome with evidence.

**Why this priority**: it is the core question of the parent, and the recorded E04 run bears directly on the paper's
claims about the screen.

**Independent Test**: every RP-372 finding has one outcome line whose evidence is a file:line or a recorded result
that a reader can open; the E04 recount can be repeated from the recorded cases file with the stated counting rule.

**Acceptance Scenarios**:

1. **Given** the RP-372 acceptance line (a screen of the 137 X8 sequences, a miss rate on planted copies, an operating
   point), **When** the analysis ends, **Then** status.md says for each part whether it is met, not met, or blocked,
   and why.
2. **Given** the recorded E04 cases, **When** the screen's planted-copy flags are counted per transform and level,
   **Then** the counts and the reason they do or do not measure a miss rate are recorded.

---

### User Story 2 - Q9 copy-screen rule fixtures (RP-373) (Priority: P2)

The research lead wants each Codex check on the Q9 rule (16 vs 17 step loops, the p = L-1 periodic clause, a varied
8-event arch, realistic similar-rhythm negatives, boundary alerts) checked against the rule text, with an expected
result derived independently of any run.

**Why this priority**: the Q9 rule is a research-owned instrument for a later study; a defect found now is cheap.

**Independent Test**: each RP-373 finding has an outcome; any confirmed defect cites the rule's line numbers and a
hand-worked case.

**Acceptance Scenarios**:

1. **Given** the p = L-1 finding, **When** the rule text is read, **Then** the analysis states whether a varied
   one-bar phrase ending on its start pitch is filtered as periodic, with a worked example.
2. **Given** the RP-373 acceptance line (fixtures added to the research-owned set), **When** the analysis ends,
   **Then** status.md states whether the fixtures exist and, if not, what blocks adding them.

---

### User Story 3 - Licence register and source verification (RP-374) (Priority: P2)

The research lead wants the current count of empty licence cells, the state of the approved corpus fetch, and the
state of the GM1 percussion table check.

**Why this priority**: nothing is redistributed today, so licence gaps have no package effect yet, but they block any
later redistribution.

**Independent Test**: the empty-cell count can be recomputed from `docs/lab/paper/sources.csv`; each owner question
is exact.

**Acceptance Scenarios**:

1. **Given** sources.csv, **When** the licence column is counted, **Then** the empty and `other-oa` counts are recorded
   with the date and file revision.
2. **Given** the GM1 and corpus-fetch findings, **When** they need a download, **Then** they end as owner questions,
   never as a fetch by this feature.

---

### User Story 4 - Reference-set audit and album baseline (RP-375) (Priority: P3)

The research lead wants to know whether any reference set is used to calibrate bands and whether the album palette
check has a baseline.

**Why this priority**: literature-derived, lower urgency.

**Independent Test**: each RP-375 finding has an outcome citing the code or paper line that shows where reference
sets and the album palette check are used.

**Acceptance Scenarios**:

1. **Given** the reference-set finding, **When** the paper and code are searched, **Then** the analysis names each
   reference set used for bands, or records that none is calibrated today.

### Edge Cases

- A finding needs a download or a product binary run: it becomes an owner question or a proposed ask, never a run
  here.
- A finding's source is a Codex wave row: only the named source path is read, never the codex-wave file.
- A recorded result contradicts the paper text: the outcome is `reopened` and the contradiction is quoted (under 15
  words).
- Original X8 sequences are lost: the analysis states the loss and what sample could stand in.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001 (RP-372, RP-373, RP-374, RP-375)**: Every finding of the four children MUST get exactly one outcome:
  `closed`, `proposed`, `reopened` or `owner`, keyed `<child id>:<idea ids>`.
- **FR-001a (all)**: A child's proposed status MUST be `done` only when every part of its acceptance line is met;
  otherwise `pending` with the unmet part and blocker named.
- **FR-002 (all)**: Each `closed` outcome MUST cite the file:line or recorded result that settles it.
- **FR-003 (all)**: Each `proposed` outcome MUST name a file:line, the change and an acceptance test.
- **FR-004 (all)**: Each `owner` outcome MUST give the exact question; this feature never answers it.
- **FR-005 (RP-372)**: The analysis MUST recount the recorded E04 screen flags per transform and level and on the
  unrelated negatives, from the recorded cases file, and state what they can and cannot show. Cases with no screen
  result are counted separately, never as misses.
- **FR-006 (RP-372)**: The analysis MUST state whether the 137 X8 THEME/MOTIF sequences can still be screened; a
  substitute sample is an owner question.
- **FR-007 (RP-373)**: The analysis MUST check the p = L-1 clause against the Q9 rule text with a hand-worked case.
- **FR-008 (RP-374)**: The analysis MUST recount empty licence cells in sources.csv.
- **FR-009 (all)**: Outcomes MUST be written to `docs/lab/paper/findings/RP-245-outcomes.tsv` with columns
  `row_key outcome evidence note`.
- **FR-010 (all)**: A rules file `docs/lab/paper/rules/RP-245-memorisation-copy-licence.md` MUST hold 5-25 numbered
  rules, each with `Why:` and `From:`, plus `Checklist items` and, if relevant, `Prompt guidance`, under 8 KB.
- **FR-011 (all)**: status.md MUST give the outcome counts, the proposed asks, the owner questions, the rules file and
  its rule count, a proposed ledger status for each child against its acceptance line, and the last commit.
- **FR-012 (all)**: The analysis MUST NOT build, run product binaries, call a paid provider, download, edit the ledger
  or touch any holdout path.

### Key Entities

- **Child item**: a ledger entry RP-372..RP-375 with question, action, acceptance and findings (idea ids, sources,
  summary).
- **Outcome line**: one finding's row key, outcome, evidence and note.
- **Rule**: one imperative line with Why and From.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 16 of 16 child findings (RP-372: 5, RP-373: 4, RP-374: 5, RP-375: 2) have exactly one outcome.
- **SC-002**: 100% of `closed`, `proposed` and `reopened` outcomes cite a source a reader can open.
- **SC-003**: Each of the 4 children has a proposed status and a sentence against its acceptance line.
- **SC-004**: The rules file has 5-25 rules and is under 8 KB.
- **SC-005**: 0 builds, 0 binary runs, 0 paid calls, 0 downloads, 0 ledger edits and 0 holdout accesses.

## Assumptions

- The children's findings on main (rev f91f77541 sources) are the scope; the 39-row parent table is background only.
- Short source ids in the ledger (for example `s126:36`) map to the parent table's source paths at the same lines.
- Reading recorded results in `C:/GIT/MidiGenesis-out/rc1/offline` with a short read-only count is analysis, not a
  product run.
- The owner's corpus approval of 2026-12-09 (OpenEWLD, Mutopia; docs/lab/research-review-audit/r14-corpus-licences.md,
  section "Owner decision") covers the 400 USD study's brief copy check only; any other use is an owner question.
