# Feature Specification: Fewer engineering pages: repeated source notes, measurement pages and record schemas

**Feature Branch**: `feat/b1000-docs-a` (ledger id MG-3459)

**Created**: 2026-12-12

**Status**: Draft

**Input**: Lead brief, 2026-12-12 19:58 EST: "docs step a, MG-3459 ... Goal from the owner: fewer files that help nobody, docs
under 40 files in the end." The ledger entry names the planning pages of documentation wave 2; the lead's step list calls
step a "machine-read files to tests/ and tools/, packed where they're small records".

## Background

The folder `docs/` holds 1,234 files. Three groups of them help nobody in their present form:

- **Source notes.** 275 pages under the research folders of rounds 3, 4 and 5. While a feature was planned, its
  sources were written down three times: in the research register (claim, limits, hypothesis, alternatives, test, decision),
  in the feature's own spec folder (`research.md`) and in a note of its own. Most of the notes are
  named only by spec texts and an old inventory.
- **Measurement pages.** Eight of these notes hold recorded measurements that exist nowhere else. They belong together.
- **Record schemas.** 31 small files describe the records that the evidence tool writes. No program checks a record
  against them; one test reads their names. That is why one of them could hold a text that no reader accepts.

The 85 pages that programs, tests or the count record name were decided earlier and are on the integration branch (table
`specs/1113-mg-1113-reader-migration-resource-moves/w2-pages.tsv`: 7 merged, 3 retired, 75 kept). This feature does not decide them again.

## Clarifications

### Session 2026-12-12

Autonomous run: each question was answered with the recommended option, as a reversible agent decision.

- Q: MG-3459 names 85 pages that are already decided; the lead's order says "step a". What does this feature do? → A: The
  next pages of the same kind plus the record schemas of step a. The decided table is cited, not repeated.
- Q: Does a note that links only from other pages count as read? → A: No. The link is changed in the same commit.
- Q: Who proves that nothing is lost, when 239 pages can't all be compared by eye? → A: A comparison of every figure, code
  name and source number, then a reading of each sentence that is weakly covered. The table records the result.
- Q: May the 31 schemas be deleted, since no program checks a record against them? → A: No. They document the records and one test
  guards their list. They are packed.
- Q: Are the four studio schemas packed too? → A: No. The product's help text names their path, and product output must
  not change here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The repeated source notes are gone (Priority: P1)

A person who looks for the reason behind a feature finds it in one of two places, the research register or the feature's
spec folder, and no longer meets a third copy.

**Why this priority**: it removes the most files and loses no fact.

**Independent Test**: compare the page table with the tree; search for a reader of each retired path.

**Acceptance Scenarios**:

1. **Given** a source note whose sources are all in the register and whose feature has a research page, **When** no
   program, test, register entry, ledger entry or research record names the note, **Then** it is retired and the table says where its
   content is.
2. **Given** a note that holds an observed result found nowhere else, **When** the note is retired, **Then** that passage
   stands word for word in the results page first.
3. **Given** a page that stays and links to a retired note, **When** the note goes, **Then** the same commit changes the
   link to the feature's research page.

### User Story 2 - One page of recorded measurements (Priority: P2)

A person who asks "how fast was it, and on which computer?" opens one page with all recorded results of round 3.

**Why this priority**: the results are evidence and must stay, but eight pages are seven too many.

**Independent Test**: each line of the eight pages is found in the results page, apart from heading levels and link paths.

**Acceptance Scenarios**:

1. **Given** the eight measurement pages, **When** they are merged, **Then** every line is in the results page under the
   name of its feature.
2. **Given** the results page, **When** a link in it is followed, **Then** it leads to an existing file.

### User Story 3 - The record schemas in one file beside their tool (Priority: P2)

A person who maintains the evidence tool finds the descriptions of all its records in one file beside the tool.

**Why this priority**: 31 files leave the documentation at the cost of one, and one test changes.

**Independent Test**: each old file rebuilt from the one file has the old content.

**Acceptance Scenarios**:

1. **Given** the one file, **When** any of the 31 schemas is taken out of it, **Then** it equals the old file's data,
   field order included.
2. **Given** a new record schema that the list of free-text fields does not name, **When** the text-boundary test
   runs, **Then** it fails and names the schema, as before.

### User Story 4 - A retired page cannot come back unnoticed (Priority: P2)

A maintainer who names a retired page in a program, or whose merge brings one back, is told by the moved-paths check.

**Why this priority**: several branches are open that started before this change.

**Independent Test**: planted cases: a retired page present, a program that names one, a clean tree.

**Acceptance Scenarios**:

1. **Given** a retired page that is back in the tree, **When** the check runs, **Then** it fails and names the page and the table line.
2. **Given** a program file that names a retired page, **When** the check runs, **Then** it fails and names the file and line.
3. **Given** neither, **When** the check runs, **Then** it passes and prints the number of retired pages.

### Edge Cases

- A note that the register or a research record names stays, even when its content is repeated: those records belong to others.
- A spec text that names a retired note keeps its text. Spec folders are records; the page stays readable through
  version control, and the table names the commit.
- A pinned record, or a recorded report that the ledger names, lists an old schema path as text: it keeps its text.
- A branch that started earlier changes a retired note: the merge reports a conflict, and the change goes to the register
  or the feature's research page.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A table in this feature's folder MUST hold one row for each of the 275 source notes and 31 schemas, with the
  action (retire, merge, pack, keep), where the content is, the reason for each page that stays, and the content hash of
  each removed file. The counts MUST add up.
- **FR-002**: A note MUST be retired only when all of these hold: every source number it names is in the register; its
  feature has a research page; no program, test, build file, ledger entry, register entry or research record names it;
  it is on neither the hold list, the registration list nor the pin list.
- **FR-003**: Every passage that a note marks as an observed result, and every sentence with a figure and unit that is found in neither the
  register nor the feature's folder, MUST stand word for word in the results page before the note goes.
- **FR-004**: The eight measurement pages MUST become one page without a lost line; only heading levels, line ends and link
  paths may change.
- **FR-005**: The 31 schemas MUST become one file outside `docs/`, sorted by name, data and field order unchanged.
  Two exceptions. The titles lose the words ", Round 7" or ", Round 8" after the feature id, because active files outside `docs/` name no round.
  And `evidence-transcript.schema.json` was never readable as JSON (a single backslash in a pattern); the packed schema has the
  backslash doubled, which gives the pattern that was meant.
- **FR-006**: The four schemas of the studio commands MUST stay where they are, because the product's own help text names their path.
- **FR-007**: The text-boundary test MUST read the record schemas from the one file and stay as strict: an unlisted
  schema and a stale list row both fail, a missing or empty file fails, and a record
  schema that returns to the old folder fails.
- **FR-008**: The moved-paths check MUST know retired pages: it fails when one is in the tree or when a file of its search
  area names one. The existing rules MUST NOT change.
- **FR-009**: Links in pages that stay MUST lead to existing files after each commit.
- **FR-010**: No spec folder is retired, and no file on the hold list, no registration file, no pinned file and no ledger file is changed.
- **FR-011**: No output of the product changes.
- **FR-012**: Each removal group MUST be one commit together with its readers, so that one revert brings it back.

### Key Entities

- **Page table**: one row per file considered: path, action, feature, where the content is or why it stays, content hash.
- **Retired list**: the retired pages in the form that the moved-paths check reads.
- **Results page**: the recorded measurements of round 3.
- **Record schema file**: the 31 schemas by name.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `docs/` holds 277 fewer files than before (1,234 to 957).
- **SC-002**: The table has 306 rows, and no row is without a place or a reason.
- **SC-003**: 0 readers of a removed path remain outside spec folders, the old inventories, recorded reports and pinned records.
- **SC-004**: 0 lines of the eight measurement pages and 0 of the observed results are missing from the results page.
- **SC-005**: All 31 schemas rebuilt from the one file equal the old ones, the round words in the titles and the corrected pattern of one of them apart.
- **SC-006**: 0 changed paths are on the hold list, the registration list or the pin list.

## Assumptions

- The ledger text speaks of 84 pages of wave 2; the table made on 2026-12-12 has 85 rows and stands.
- The register and the spec folders stay. If a later step retires a spec folder, it must first move that folder's
  research page, as its own rules demand.
- Tests are written and compiled now and run at the one full test run.
- Pages of round 5 stay: programs or register entries name three, and the fourth is the only full reasoning for its metrics.
