# Feature Specification: Plan-then-compile versus direct notes and plan format (RP-240)

**Feature Directory**: `specs/rp-240-plan-vs-direct-notes`
**Created**: 2026-12-12
**Status**: Draft
**Input**: Research ledger RP-240 (P3, kind research). Question: does the typed plan route (an MGL plan compiled by
engines, bounded edits, hierarchical plans) do better than an LLM writing notes directly, free-format drafts, or whole
rewrites at matched budget? Further analysis named by the ledger: a matched comparison design using recorded plans
offline, a re-read against run evidence, and an owner ruling on any provider arm. Findings table:
`docs/lab/paper/findings/RP-240.tsv` (38 rows). Brief: `docs/lab/idea-inventory/rp-analysis-brief.md` (v2, owner
2026-12-12: outcomes and rules files move under docs/lab/paper/).
Acceptance (ledger): every row has a rationale and a reopen_if; the named analysis is done or an owner ruling is
recorded; every row ends closed, proposed or reopened (owner rows wait for the owner).

## Scope: the three child items (ledger on main, 2026-12-12)

RP-240 is `superseded` on main; its findings are split into three children (field `parent` "RP-240"). This folder
serves them:

| Child | Question (short) | Acceptance (ledger) | Findings rows (RP-240.tsv line) |
|---|---|---|---|
| RP-333 | Does plan-then-compile add anything over direct notes with the same checks? | Matched study (same briefs, models, budget, checks incl. rerank/repair, k = 8 and 32) reports per-field validity, metre, length, chords and key per arm | 1, 2, 6, 7, 8, 9, 10, 13, 14, 16, 19, 21, 23, 26-30, 33-35, 37 |
| RP-334 | Which plan format and staging give better plans; how accurate is brief extraction? | Draft-then-encode, flat vs hierarchical and staged-brief arms on matched briefs; extraction accuracy on briefs with known answers | 3, 4, 5, 11, 12, 17, 18, 20, 25, 36 |
| RP-335 | Do unit-bounded edits beat note-index edits and whole rewrites? | Matched-budget scoped edits vs whole rewrites with a preservation diff, counting visible mistargets and non-target bars changed | 15, 22, 24 |

Rows 31, 32 and 38 were not carried into a child (dropped as information-only, owner 2026-12-12). They still get an
outcome line; row 32's E02 evidence is reported under RP-334 and row 38's ask is reported as outside the children.
This record proposes a status for each child to the coordinator; it never edits ledger.json.

## Context

The paper's claim C01 says a typed plan realised by engines should meet explicit musical targets better than direct
note writing. C02 says hierarchical plans help long-form structure. C07 says bounded edits keep non-target material.
Many findings rows ask for the comparison that would test these claims: a direct-notes arm, a draft-then-encode arm,
flat versus hierarchical plans, and bounded edits versus whole rewrites. This record reads each row against what has
been recorded since (the runs of record under `C:/GIT/MidiGenesis-out/rc1`, the X8 analysis, the paper nodes) and
ends each row with one outcome. It spends nothing, runs nothing and builds nothing.

## Clarifications

### Session 2026-12-12

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Does a local-model arm (Qwen on loopback, 0 USD) still need an owner ruling? → A: Yes. The ledger names "owner
  ruling on any provider arm", so every LLM arm, paid or local, is an owner row; research only designs it.
- Q: Does an E02 flat-plan ablation count as "flat versus hierarchical plans" for the reopen triggers? → A: Yes, for
  the plan-structure rows: E02 holds the brief, seed and engines fixed and strips the section layer (full minus flat).
  It does not count for direct-notes rows, because the flat arm is still a plan compiled by engines.
- Q: When a row asks for something no released arm can do (a direct-notes arm), is it proposed or owner? → A: The
  missing arm is a `proposed` ask only on rows that ask engineering for the capability (engineering and Codex research
  asks); rows that ask for the comparison itself are `owner`, citing the ask as a precondition.
- Q: Which comparisons involve people listening or correcting? → A: None are planned. There is no participant study
  (owner rule); rows that need a human corrector or listener close with that rule as evidence, keeping the
  machine-measurable part elsewhere.
- Q: Where do the outputs go? → A: Brief v2 (owner 2026-12-12): outcomes in
  `docs/lab/paper/findings/RP-240-outcomes.tsv` (stays off main), rules in
  `docs/lab/paper/rules/RP-240-plan-vs-direct-notes.md` (goes to main), status in this folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every findings row ends with one outcome and evidence (Priority: P1)

The research lead reads one outcomes file and sees, for each of the 38 findings rows, whether it is closed, proposed
to engineering, reopened against the paper text, or waiting for the owner, and why.

**Why this priority**: this is the ledger acceptance.

**Independent Test**: `docs/lab/paper/findings/RP-240-outcomes.tsv` has 38 data lines, the same row_keys as the
findings table, one allowed outcome each, and a non-empty evidence cell.

**Acceptance Scenarios**:

1. **Given** the findings table, **When** the outcomes file is written, **Then** every row_key appears exactly once
   and no other row_key appears.
2. **Given** a row ended `closed`, **Then** its evidence names the file:line or recorded result that settles it.
3. **Given** a row ended `proposed`, **Then** its evidence names a file:line, the change and an acceptance test.
4. **Given** a row ended `reopened`, **Then** its evidence names the recorded result and the text it contradicts.
5. **Given** a row ended `owner`, **Then** its note gives the exact question, and research does not resolve it.

### User Story 2 - A matched comparison design exists offline (Priority: P2)

The owner can rule on provider arms with a concrete design: arms, units, budget match, measures and an estimated cost.

**Why this priority**: the ledger names the design as the further analysis; owner rows depend on it.

**Independent Test**: `research.md` in this folder names the arms, the unit, the matched budget, the primary and
secondary measures, the planned prompt set (development prompts only) and a cost estimate from a recorded per-cell
price.

**Acceptance Scenarios**:

1. **Given** the design, **Then** every arm uses the same briefs, seeds, call budget, checks and repair allowance.
2. **Given** the design, **Then** it states what can run at 0 USD (local model, offline binaries) and what needs an
   owner-approved cap.

### User Story 3 - Reusable rules for later features (Priority: P2)

A later feature or experiment author reads one short rules file and knows what a fair plan-versus-notes or
edit-format comparison must state.

**Why this priority**: owner 2026-12-12: main gets a short instruction set, not raw tables.

**Independent Test**: `docs/lab/paper/rules/RP-240-plan-vs-direct-notes.md` has 5-25 numbered rules, each with `Why:`
and `From:` (at most 3 row_keys or a count), a `Checklist items` section, a `Prompt guidance` section, and is under
8 KB.

**Acceptance Scenarios**:

1. **Given** the rules file, **Then** no rule copies more than 15 words of source text and no row table appears.

### User Story 4 - Status summary (Priority: P3)

**Independent Test**: `status.md` gives the outcome counts, one line per proposed ask, the owner questions, the rules
file path and rule count, and the last commit.

### Edge Cases

- A row with an empty source path (two engineering rows): it is judged on its summary and reopen_if alone.
- A row whose reopen_if names a different question from its summary (for example a repair-versus-resample row tagged
  with a draft-then-encode trigger): it is judged on its summary, and the mismatch is noted.
- Duplicate rows (the same ask from several readers): each keeps its own line, and the same proposed ask may serve
  several rows.
- A recorded result that is `not_estimable` settles nothing; it is cited as the state, not as evidence for or against.
- RC1 runs are exploratory (owner 2026-12-09); a recorded RC1 result can still contradict "never tested" text.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (RP-333, RP-334, RP-335): The outcomes file MUST hold one line per findings row (38), columns `row_key outcome evidence note`,
  with outcome one of `closed`, `proposed`, `reopened`, `owner`.
- **FR-002** (RP-333 ask A, RP-335 ask C): Every `proposed` line MUST name a file:line, the change and an acceptance test; the same ask is listed
  once in status.md.
- **FR-003** (RP-333 Q-A, RP-334 Q-B, RP-335 Q-C): Every `owner` line MUST give one exact question; provider arms (paid or local model) are always owner
  questions. Rows needing a human listener or corrector are closed under the no-participant-study rule.
- **FR-004** (RP-334): Every `reopened` line MUST cite the recorded result (path and figures) and the contradicted text
  (file:line).
- **FR-005** (RP-333, RP-334, RP-335): The matched comparison design MUST be written in `research.md`, matched on briefs, seeds, call budget,
  checks and repair allowance, on development prompts only.
- **FR-006** (all three children): The rules file MUST follow the v2 brief format and stay under 8 KB.
- **FR-007** (all): The analysis MUST NOT open the holdout paths, steer.md, codex wave or exchange tables, docs/lab/owner or
  `.specify/feature.json`; MUST NOT build, test, run product binaries, call a provider or download.
- **FR-008** (all): Edits MUST stay inside this spec folder, the outcomes file and the rules file; ledger.json is never
  edited.
- **FR-009** (RP-333, RP-334, RP-335): status.md and the converge report MUST state each child's outcome against its
  acceptance line and the status proposed for it.

### Key Entities

- **Findings row**: one line of `RP-240.tsv` (row_key, reader, source, summary, reopen_if).
- **Outcome line**: row_key, outcome, evidence, note.
- **Proposed ask**: a new MG item for engineering (change, file:line, acceptance test).
- **Owner question**: a yes/no or choice question for the owner, with the cost when money is involved.
- **Rule**: an imperative line with Why and From.

## Success Criteria *(mandatory)*

- **SC-001**: 38 of 38 rows have an outcome and non-empty evidence.
- **SC-002**: 100% of proposed asks have a file:line, a change and an acceptance test.
- **SC-003**: Every owner question can be answered yes or no (or by choosing one listed option).
- **SC-004**: The rules file has 5-25 rules and is under 8 KB.
- **SC-006**: Each of the three children has a stated outcome against its acceptance line and a proposed status.
- **SC-005**: Zero files outside the allowed paths change in this record's commits.

## Assumptions

- "Matched budget" means the same number of provider calls per brief and seed, the same repair turns and the same
  checks; tokens are reported, not matched.
- Recorded results are read where they are stored: `C:/GIT/MidiGenesis-out/rc1/offline/<entry>-r2/` and the repo.
- The X8 analysis (`docs/lab/paper/exp/x8-results.md`) and the paper argument nodes are the current paper text.
- Engineering may already hold an item that covers an ask; then the row is closed with that id instead of proposed.
