# Feature Specification: RP-239 Role agents versus a budget-matched single agent (scope: RP-331 and RP-332)

**Scope note (2026-12-12, research lead)**: RP-239 is superseded on main by its children. RP-331 (roles versus a
budget-matched single agent, RQ04; 34 rows) asks for a registered matched run comparing role agents, a single agent
with the same partition, tools and budget, and uncoordinated roles, measuring cross-part coordination. RP-332 (role
gatekeeping and per-role budget allocation; 7 rows) asks for a gatekeeping rate per role profile and fixed shares
compared with an adaptive allocator under one cap. One row (R-IDEA-31215, related-work wording) was dropped by the
split as information only. This folder keeps its name; each FR names the child it serves.

**Feature Branch**: `research/rp-239`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "RP-239: analyse the 42 rows of docs/lab/paper/findings/RP-239.tsv on the question: do separate role agents (and fixed per-role budgets, gatekeeping roles, personas) beat one budget-matched agent following the same role split? Each row ends closed, proposed, reopened or owner in docs/lab/paper/findings/RP-239-outcomes.tsv with evidence; the rows are distilled into docs/lab/paper/rules/RP-239-roles-vs-single-agent.md; status.md gives counts, asks, owner questions and the rules file. Read-only analysis: no builds, no paid calls, holdout never touched."

## Clarifications

### Session 2026-12-12

- Q: Where do the outcomes and rules go? → A: Brief v2 (owner 2026-12-12): docs/lab/paper/findings/RP-239-outcomes.tsv (off main) and docs/lab/paper/rules/RP-239-roles-vs-single-agent.md (to main); specs/ keeps spec, plan, tasks and status.
- Q: Do duplicate rows each get their own outcome line, or one shared line? → A: Own line each (recommended), same outcome and question as their duplicate.
- Q: Is a local Qwen arm (0 USD) research-runnable or an owner question? → A: Owner question (recommended): it needs product binaries and LM Studio time, which this brief forbids.
- Q: How are rows answered that ask for a product arm the matched run cannot run without? → A: Proposed (recommended), with an offline acceptance test; the paid run itself stays an owner question.
- Q: How is the split into RP-331 and RP-332 handled? → A: Keep this folder and the 42-line outcomes file; tag each line with its child id; the dropped row is closed as "dropped".
- Q: How are Codex rows answered that only ask whether the finding is a product ask? → A: Research answers "no" with file:line evidence and closes them, unless the row also carries a run design, which goes to the owner question.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every findings row has one outcome (Priority: P1)

The research lead opens `docs/lab/paper/findings/RP-239-outcomes.tsv` (the outcomes file) and finds each of the 42 findings rows once, under the same row_key, with one
outcome (closed, proposed, reopened or owner), the evidence that settles it and a short note.

**Why this priority**: This is the record's acceptance text in the research ledger.

**Independent Test**: Compare the row_key column of the outcomes file with the findings table: same 42 keys, no extra
keys, every outcome one of the four words, every evidence cell non-empty.

**Acceptance Scenarios**:

1. **Given** the findings table with 42 rows, **When** the outcomes file is written, **Then** it has 42 data lines whose
   row_keys match the table one to one.
2. **Given** a row marked closed, **When** a reader follows its evidence, **Then** the file:line or recorded result
   named there settles the row as information only.
3. **Given** a row marked owner, **When** a reader reads its note, **Then** the note gives the exact owner question
   (Q1 or Q2 in status.md), and research does not resolve it.

---

### User Story 2 - Engineering gets clear asks (Priority: P2)

Engineering reads the proposed rows and status.md and finds, for each ask, the file:line it starts from, the change,
and an acceptance test that runs offline.

**Why this priority**: A matched-budget run cannot be run without a matched arm in the product; the asks make the
owner's paid decision actionable.

**Independent Test**: Each proposed row names a file:line, a change and an acceptance test.

**Acceptance Scenarios**:

1. **Given** a proposed row, **When** engineering reads it, **Then** it names a source file:line, the change and an
   offline acceptance test, with no paid call needed to test it.

---

### User Story 3 - The owner sees the paid questions (Priority: P3)

The owner reads status.md and sees the few questions that need a ruling or a paid run, each answerable yes or no with
the arms and limits named.

**Why this priority**: Owner rows are never resolved by research.

**Independent Test**: status.md lists each owner question once, and every owner row points to one of them.

**Acceptance Scenarios**:

1. **Given** status.md, **When** the owner reads the owner questions, **Then** each names the arms, the budget it
   needs (USD or local machine time) and the rows it settles.

### Edge Cases

- Duplicate rows (the same idea from several readers or files) each still get their own outcome line; duplicates
  share the same outcome and question.
- A row whose source cannot be read (for example a blob that no longer exists) is marked owner only if a ruling is
  needed; otherwise closed with the reason recorded.
- A row whose reopen_if names an event that cannot happen in the product (for example a reviewer role that never
  uses a model) is closed with the file:line that shows it.
- Rows from Codex that ask only "is this a product ask?" are answered here; a "no" closes the row.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (RP-331, RP-332): The outcomes file docs/lab/paper/findings/RP-239-outcomes.tsv MUST have the header `row_key outcome evidence note` (tab-separated) and one line per
  findings row, with the same row_key.
- **FR-002** (RP-331, RP-332): Each outcome MUST be one of closed, proposed, reopened or owner.
- **FR-003** (RP-331, RP-332): A closed row MUST name the file:line or recorded result that settles it.
- **FR-004** (RP-331, RP-332): A proposed row MUST name a file:line, the change and an acceptance test.
- **FR-005** (RP-331, RP-332): A reopened row MUST name the recorded result and the text or claim it contradicts.
- **FR-006** (RP-331, RP-332): An owner row MUST give the exact owner question in its note; research never resolves it.
- **FR-007** (RP-331): The analysis MUST include the three parts the ledger entry names: a matched-budget comparison design on
  recorded or offline material, a check of the contrary literature, and the owner question for any paid arm. "Budget-matched" means the arms share
  the briefs, model, seed list, tool set and session limits on provider calls, output tokens and tool turns.
- **FR-008** (RP-331, RP-332): status.md MUST give the outcome counts, one line per proposed ask, the owner questions, the rules file
  path with its rule count, and the last commit.
- **FR-012** (RP-332): The analysis MUST report, per role profile, whether and how it can withhold proposals (by
  judgement, by rule or by budget), and how the product splits the provider budget between roles, from the code; any
  measured per-role rate needs a run and is stated as such.
- **FR-013** (RP-331, RP-332): The note of every outcome line MUST start with the child id it serves (RP-331, RP-332, or
  "dropped" for the row the split removed), and status.md MUST give a proposed ledger status for each child with its
  reason against the child's acceptance line. Research does not edit ledger.json.
- **FR-011** (RP-331, RP-332): The rows MUST be distilled into docs/lab/paper/rules/RP-239-roles-vs-single-agent.md: a title, one line
  on what it applies to, 5-25 numbered imperative rules each with `Why:` and `From:` (at most 3 row_keys or RP ids, or
  a count), a `Checklist items` section, a `Prompt guidance` section if any rule applies to prompts or briefs, no row
  tables, no copied source text over 15 words, under 8 KB.
- **FR-009** (RP-331, RP-332): The work MUST NOT open or search the holdout paths, run builds, tests or product binaries, make paid or
  network calls, or edit anything outside specs/rp-239-roles-vs-single-agent/, the outcomes file and the rules file.
- **FR-010** (RP-331, RP-332): Work MUST be committed after every Spec Kit step and after every 25 outcome rows or fewer, with no AI or co-author attribution in commits or files.

### Key Entities

- **Findings row**: one line of docs/lab/paper/findings/RP-239.tsv (row_key, reader, source, lines, summary, subtype,
  rationale, reopen_if).
- **Outcome line**: one line of the outcomes file (row_key, outcome, evidence, note).
- **Owner question**: a yes/no question for the owner, with the arms, budget and rows it settles.
- **Rule**: one imperative line in the rules file with Why: and From:.
- **Proposed ask**: a new MG ask to engineering with file:line, change and acceptance test.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 42 of 42 findings rows have exactly one outcome line (0 missing, 0 extra).
- **SC-002**: 100% of outcome lines have a non-empty evidence cell; 100% of owner lines point to a named question.
- **SC-003**: status.md counts add up to 42.
- **SC-004**: 0 files changed outside specs/rp-239-roles-vs-single-agent/, the outcomes file and the rules file in the
  record's commits.
- **SC-006**: status.md gives one proposed status for RP-331 and one for RP-332, each checked against the acceptance
  line.
- **SC-005**: The rules file has 5-25 rules, each with Why: and From:, and is under 8 KB.

## Assumptions

- Recorded results are read in the repository and in C:/GIT/MidiGenesis-out (rc1, rc1-supp, runs), read-only. No
  recorded run compares role agents with a single agent; the preregistration lists RQ04 as a blocked arm.
- Product code under src/ and include/ may be read (not edited) to settle how roles, budgets and the reviewer work.
- Literature is read from the evidence files already in the repository (C04.json and the source register); no new
  downloads.
- A local Qwen run costs no money but uses the owner's machine time and LM Studio, so it is an owner question too.
