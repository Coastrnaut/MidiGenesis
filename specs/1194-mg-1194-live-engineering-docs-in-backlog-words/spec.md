# Feature Specification: Live engineering docs in backlog words

**Feature Branch**: `specs/r8-1187-1196` (spec folder `specs/1194-mg-1194-live-engineering-docs-in-backlog-words`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1194 (allocated from the engineering allocation draft, section F3 "remove rounds"; batch R1). Owner, PM
session 2026-12-10 18:14/18:15 EST: remove round wording from all live files, frozen kept; steer.md §4 "There are no
more rounds. Work is one living backlog of features." Scope as drafted: "Public docs, README files and living
engineering docs (steer.md, backlog, release, security, runbooks) reworded to 'current work' and 'feature backlog';
dated records untouched. CLAUDE.md wording is table E2." Acceptance as drafted: "`governance.no_round_wording` = 0 in
these files; links still resolve (MG-1053 check)." Predecessor: MG-1185 (the check and its ratchet).

Measured on `c034e1d7c` (read-only, plain case-blind word search; the inventory gives exact rows). Files with a round
word outside the dated engineering folders (`rounds`, `reports`, `research`, `benchmarks`, `metrics-studies`,
`licenses-review`, `runs`, `protocol`, `gates`):

| Group | Files (lines with a round word) |
|---|---|
| Public docs | `README.md` (2), `docs/cli/README.md` (9), `docs/mgl/grammar/versioning.md` (8), `docs/guides/engines.md` (3), `docs/mgl/README.md` (1) |
| Generated public page | `docs/mcp/tool-catalog.md` (1), written by `midigenesis_mcp --print-catalog`, checked by `mcp.tool_catalog_current` |
| Living engineering docs | `docs/lab/engineering/README.md` (50), `backlog.md` (266, many verbatim owner quotes), `backlog/plan.md` (28), `backlog/backlog.md` (13), `backlog/claude-md-proposal.md` (10), `steer.md` (9), `process/regression-and-ci.md` (6), `security/security.md` (2) |
| Release runbooks | `release/packaging.md` (5), `release/release-readiness.md` (4), `release/release-readiness-gate.md` (3), `release/offline-regression.md` (3) |
| Dated or generated records | `autocreator.md` (981, dated plan), `release/final-reconciliation.{json,md}` (71/62), `release/final-reconciliation-scope.md` (8), `release/release-readiness.json` (14), `release/quality-gate.json` (7) |
| Data | `backlog/coverage-index.tsv` (16), `docs/metrics/metric-registry.json` (85), `docs/cli/schema/*.json` |

"CLAUDE.md wording is table E2" means CLAUDE.md is not edited here; its wording change is the owner-approved proposal
`docs/lab/engineering/backlog/claude-md-proposal.md`.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Are the dated decision entries inside living docs (for example "Owner direction, PM session 2026-12-09 ...")
  reworded? → A: No. An entry that records a dated decision or quotes the owner keeps its text (reasons `quoted` or
  `dated-entry`); only the surrounding living prose is reworded.
- Q: Are the MG allocation entries in `docs/lab/engineering/backlog/plan.md` reworded? → A: No. The ledger reads those
  entries; they keep their bytes (reason `allocation-record`) so `mg_ledger validate` output stays the same. Only the
  page's own introduction is reworded.
- Q: Which files count as "runbooks"? → A: `docs/lab/engineering/process/*.md`, `docs/lab/engineering/security/*.md`
  and the four release runbooks named in the Input table; other release files are dated or generated records.
- Q: When the right replacement for a round name is unclear, which wins? → A: The plain date or MG id that keeps the
  sentence true; "current work" only for the present, "feature backlog" only for planned work.

## User Scenarios & Testing *(mandatory)*

The users are newcomers reading the public docs, engineers and agents reading the living engineering docs, and the
link and wording checks.

### User Story 1 - Living docs speak of current work and the feature backlog (Priority: P1)

A reader of a public or living engineering doc sees "current work", "feature backlog" or a plain date instead of round
names, and every link still resolves.

**Why this priority**: these are the docs people read first; rounds no longer exist (steer.md §4).

**Independent Test**: inventory live lines in the listed files equal the kept-lines rows; the link check passes.

**Acceptance Scenarios**:

1. **Given** the living and public files of the Input table, **When** the inventory runs after the change, **Then**
   their live lines equal the kept-lines rows not marked `other-meaning`.
2. **Given** the change, **When** the MG-1053 link check runs, **Then** it passes with 0 broken links.

---

### User Story 2 - Dated records, quotes and data untouched (Priority: P1)

Dated and generated records, verbatim owner quotes and data files keep their bytes.

**Why this priority**: they are evidence; rewording them would falsify history.

**Independent Test**: blob hashes of the dated, generated and data files are unchanged; every verbatim quote is
unchanged.

**Acceptance Scenarios**:

1. **Given** the dated, generated and data files of the Input table, **When** the change lands, **Then** their blob
   hashes are unchanged.
2. **Given** a verbatim owner quote in a living doc, **When** the change lands, **Then** the quote text is unchanged.

### Edge Cases

- A verbatim owner quote (text in quotation marks with an owner attribution or time) that says "round": kept,
  reason `quoted`.
- A dated entry (a line or list item that starts with a date or records a dated owner decision): kept, reason
  `dated-entry`.
- `backlog/claude-md-proposal.md` quotes proposed CLAUDE.md text: the quoted text is kept (`quoted`); only its own
  explanation is reworded.
- A link to a dated record path (`docs/lab/engineering/rounds/...`): kept, reason `dated-path`, owner MG-1195.
- A branch name such as `round8/integ`, a ledger key, a test name or a command name: kept with reasons
  `branch-name`, `ledger-key`, `test-name` (MG-1165) and `command-name` (MG-1191).
- A plan id such as `R6-211` beside an MG id: dropped; alone: kept as `plan-id`.
- The generated `docs/mcp/tool-catalog.md`: never hand-edited; if its round line comes from tool text, it is kept here
  and listed with its source.
- A sentence that dates something ("in Round 6") is reworded with the date or feature id instead.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The area MUST be exactly the 17 files of the Input table's groups "Public docs" (5), "Living engineering
  docs" (8) and "Release runbooks" (4). A further file the inventory finds is listed in evidence as a note for a later
  feature, never added silently.
- **FR-002**: Round names in the area MUST be replaced by "current work", "feature backlog", a plain date or an MG id,
  whichever keeps the sentence true.
- **FR-003**: Dated records, generated records and data files of the Input table MUST keep their bytes.
- **FR-004**: Verbatim owner quotes, dated decision entries and the MG allocation entries of
  `backlog/plan.md` MUST keep their text; `mg_ledger validate` output MUST be unchanged.
- **FR-005**: Every link in the area MUST still resolve (MG-1053 link check passes).
- **FR-006**: CLAUDE.md MUST NOT be edited by this feature.
- **FR-007**: Kept lines MUST be listed with path, line, reason (`quoted`, `dated-entry`, `allocation-record`, `dated-path`, `branch-name`, `ledger-key`,
  `test-name`, `command-name`, `plan-id`, `generated`, `other-meaning`) and owner.
- **FR-008**: After the change the live lines of the area MUST equal the kept-lines rows not marked `other-meaning`,
  and the area's ratchet rows MUST be lowered with `--lower-ratchet`.
- **FR-009**: Evidence MUST be written to the spec folder's `evidence/`: `kept-lines.tsv`, `area.tsv`,
  `untouched.tsv`, and the before and after `mg_ledger validate` outputs.

### Key Entities

- **Kept line**: path, line, reason, owner.
- **Area file**: path, group (public, living, runbook), before and after live-line counts.

## Success Criteria *(mandatory)*

- **SC-001**: Area live lines reported by `mg_repo_check round-wording --summary` equal the rows of
  `evidence/kept-lines.tsv` not marked `other-meaning` (0 unexplained round words).
- **SC-002**: 0 broken links (`docs.links` passes).
- **SC-003**: 0 dated, generated or data files changed (`evidence/untouched.tsv` rows equal), 0 quotes changed, and
  `mg_ledger validate` output identical.

## Assumptions

- MG-1184's inventory, MG-1185's check and ratchet and MG-1053's link check exist.
- `autocreator.md` is the dated active-plan record named by CLAUDE.md and stays untouched until MG-1195 places it.
