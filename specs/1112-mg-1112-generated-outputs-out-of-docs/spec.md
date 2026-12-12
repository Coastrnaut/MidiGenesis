# Feature Specification: MG-1112 Generated outputs out of docs/ (F43-A)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1112 (F43-A) Generated outputs out of docs/. Source: round8-plan.md #### MG-1112 and count-record.md section 12 id A of specs/1099-mg-1099-documentation-consolidation-below-40-docs. Scope: 164 R15 generated files plus feature-evidence.md: every generator (cmake/regen_generated.cmake, cmake/goldens_update.cmake, mg_ledger evidence, mg_ledger owner-review) writes outside docs/; generated goldens become test resources. The 2 ledger views move only with CLAUDE.md amendment (b) of count-record.md section 11 in the owner's words. Predecessors MG-1099, MG-1018. Start: after the experiments end. Acceptance: recount 0 generated-marker files under docs/; regeneration byte-identical at the new paths; governance.owner_review green; no generated prose re-tracked under a data folder without a machine reader (R8F44-AC02 negative); spec names the tests for each."

## Context

- Count record 1 of MG-1099 (commit 597bcf918, rule version 1) classes 164 tracked files under `docs/` as R15 generated (124 of them Round 6 metric cards under `docs/lab/engineering/rounds/round6/metric-cards/`, the rest reference, catalog, release, security, UX and round views). `docs/lab/engineering/reports/feature-evidence.md` is an R08 ledger-cited row but is also a generated ledger view; `docs/lab/engineering/rounds/round2/owner-review.md` is the R15 ledger view.
- Owner answer 3 (2026-12-10 09:26 EST, PM session, verbatim): "Count after fixing (Recommended)": generators write outside `docs/`, then the files are counted.
- CLAUDE.md's header paragraph names the two ledger views' paths under `docs/`; moving them needs amendment (b) of count-record.md section 11 in the owner's own words. That amendment is not given by this feature.
- Start condition: after the experiments end (paid evidence lane closed, research's verdict that its last evidence line has ended). Until then only the Spec Kit design steps run.

## Clarifications

### Session 2026-12-10

Autonomous run (CLAUDE.md "never stop a run to ask"): each question was answered with the recommended option as a reversible agent decision, reported to the lead in the hand-back.

- Q: What makes a file under `docs/` "generated" for the recount? → A: The same rule count record 1 used for R15: the file's header (first 10 lines) carries the generator's marker naming the tool that wrote it. A file with no marker that a generator writes byte for byte is also generated and is listed; the recount reports both kinds.
- Q: Where does an output go when no test or tool reads it? → A: Untracked, into the build tree (written on demand by the generator target); only files a test, tool or CI step reads are tracked, under `tests/` (goldens) or the reading tool's own data folder.
- Q: Are the 124 Round 6 metric cards tracked at a new path or produced on demand? → A: Produced on demand into the build tree unless a check reads them; if a check reads them, they move under that check's `tests/` folder unchanged.
- Q: Does the feature wait for amendment (b) before landing? → A: No. It lands without the 2 ledger views if amendment (b) is not recorded; they stay byte-unchanged at their paths and are reported as the named residual (FR-005).
- Q: Are ledger records or frozen records that name an old path rewritten? → A: No. Records stay byte-unchanged; an old path cited by a record resolves through git objects at the record's commit. Only live readers (code, tests, CMake, scripts, CI) are repointed (FR-006, FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Generated files leave docs/ (Priority: P1)

The owner wants `docs/` to hold only maintained documents, so that the 39-document count is honest and no generated file inflates it. Every generator that writes a file under `docs/` today writes it at a new path outside `docs/`, and the old copy is removed from the tree in the same change.

**Why this priority**: the 164 generated files are step 1 of the count-record projection (2,898 -> 2,734); nothing later can reach 39 without it.

**Independent Test**: on the change's commit, list tracked files under `docs/` whose header carries a generated marker; the list is empty except the ledger views still waiting for amendment (b), which are listed by name.

**Acceptance Scenarios**:

1. **Given** the change's commit, **When** the recount lists tracked files under `docs/` carrying a generated marker, **Then** it finds 0 files (or only the 2 ledger views, by name, while amendment (b) is not given).
2. **Given** each generator, **When** it is run at the change's commit, **Then** it writes its output only at the new path outside `docs/` and writes nothing under `docs/`.
3. **Given** a reader (test, tool, CI step) of a moved generated file, **When** the tree is searched for the old path, **Then** no reader of the old path remains.

---

### User Story 2 - Byte-identical regeneration at the new paths (Priority: P1)

An engineer needs proof that moving the outputs changed nothing but their location.

**Why this priority**: generated goldens are test resources; a content change would hide a behaviour change in a path move.

**Independent Test**: regenerate every moved output at the change's commit and compare each byte for byte with the file the old path held at the base commit.

**Acceptance Scenarios**:

1. **Given** the base commit's file at the old path and the regenerated file at the new path, **When** their sha256 values are compared, **Then** they are equal for every moved file, except that a path written inside the content (for example a self-reference in a header) may differ and each such difference is listed in a move table.
2. **Given** the golden-update and regeneration checks, **When** they run, **Then** they report no drift at the new paths.

---

### User Story 3 - Ledger views move only with the owner's words (Priority: P2)

The owner keeps control of CLAUDE.md's instructions: the two ledger views (`feature-evidence.md`, `owner-review.md`) move only when amendment (b) is recorded in CLAUDE.md in the owner's words.

**Why this priority**: two files of 164; the rest of the feature can land without them.

**Independent Test**: inspect the change: either CLAUDE.md carries amendment (b) verbatim and both views live outside `docs/` with `governance.owner_review` green there, or both views are unchanged at their old paths and the record says the move waits for the amendment.

**Acceptance Scenarios**:

1. **Given** amendment (b) is not recorded, **When** the change lands, **Then** both ledger views stay byte-unchanged at their current paths, `governance.owner_review` stays green, and the record names them as the residual.
2. **Given** amendment (b) is recorded verbatim, **When** the ledger views are regenerated, **Then** they are written at the amended path outside `docs/`, `governance.owner_review` checks them there and is green.

---

### User Story 4 - No disguised generated prose (Priority: P2)

The owner needs a negative proof that the cut is real: a generated prose file must not simply be re-tracked under a data folder where nothing reads it.

**Independent Test**: every moved file is either read by a named machine reader (test, tool, CI step) at its new path, or is not tracked at all (written to the build tree on demand).

**Acceptance Scenarios**:

1. **Given** a moved file that is tracked at its new path, **When** its readers are listed, **Then** at least one machine reader is named for it.
2. **Given** a planted generated prose file under a data folder with no reader, **When** the documentation count runs, **Then** it is counted as a document (R8F44-AC02 negative).

### Edge Cases

- A generated file that is also ledger-cited evidence (R08, for example `feature-evidence.md`): moved only with amendment (b); ledger records that cite the old path keep resolving through git objects at their recorded commit.
- A generator whose output is checked by a CTest golden: the golden moves with it under `tests/`; the check reads the new path.
- A generated file with no generator left in the tree (orphan): listed in the move table; it is either regenerated by a named tool or proposed for retirement under MG-1125, never silently deleted here.
- A generated file whose header names its own path: the self-reference changes with the move; this is the only allowed content difference and it is listed.
- Frozen records, registration files and the paper are never touched.
- A generator run at the frozen bin-root or the freeze worktree: never; regeneration uses the change's own build tree only.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every generator that writes a tracked file under `docs/` at the base commit (at least the regeneration script, the golden-update script, the ledger evidence view and the ledger owner-review view) MUST write its output outside `docs/` after the change.
- **FR-002**: Each of the 164 R15 rows of count record 1, and each file found by the same generated-marker rule on the implementation base that was added after count record 1's commit, MUST end the change either at a new path outside `docs/` with a named machine reader, or untracked (produced on demand into the build tree), and its old path MUST be removed from the tree in the same change.
- **FR-003**: Generated goldens MUST become test resources under `tests/` and their checks MUST read them there.
- **FR-004**: Regeneration at the new path MUST be byte-identical to the base commit's file at the old path, except for listed self-path references; the move table MUST record old path, new path, base sha256, new sha256 and the reason for any difference.
- **FR-005**: The two ledger views MUST move only if CLAUDE.md amendment (b) of count-record.md section 11 is recorded in the owner's words; otherwise they MUST stay byte-unchanged at their current paths and be reported as the residual.
- **FR-006**: No reader of any moved old path MAY remain in source, tests, tools, CMake, scripts or CI after the change.
- **FR-007**: A moved file that is tracked at its new path MUST have at least one named machine reader (a CTest test, a tool under `tools/`, a CMake script or a CI step that opens the file at that path; a link from a document is not a reader); prose with no machine reader MUST NOT be re-tracked under a data folder (R8F44-AC02 negative).
- **FR-008**: The change MUST NOT touch frozen records, registration files, the paper, gated spec folders, `out/` or the sealed holdout, and MUST NOT run any binary from the frozen bin-root or the freeze worktree.
- **FR-009**: The feature MUST record a recount on the change's commit giving the number of generated-marker files left under `docs/` (target 0, or 2 named ledger views while amendment (b) is missing) as a new count record entry, never an edit of count record 1.
- **FR-010**: The spec and tasks MUST name, for each acceptance item, the test that proves it (test map below).
- **FR-011**: Product binaries and their outputs MUST be unchanged on Windows (byte-identical); only generator output paths, test readers and the tracked tree change.

### Test map

| Acceptance item | Test |
|---|---|
| 0 generated-marker files under `docs/` (SC-001) | new CTest `governance.r8_generated_out_of_docs` (recount on the tree; residual list only `amendment-b-pending`) |
| Regeneration byte-identical at the new paths (SC-002) | the `generated-staleness` label set at the new paths, checked by `governance.generated_staleness_labels`, plus the move-table comparison recorded in `move-table.tsv` |
| `governance.owner_review` green (SC-003) | `governance.owner_review` |
| No reader of an old path (SC-004) | `governance.r8_generated_out_of_docs` (searches src, include, tools, tests, cmake, scripts, .github for every old path in the move table) |
| No disguised prose (SC-005, R8F44-AC02 negative) | `governance.r8_docs_count_selftest` with a planted unread generated-prose file under a data folder, counted as a document |
| Metric cards unchanged | the metric-card checks under `tests/r6/metric_cards` and `tests/cli/studio/metric_card` |

### Key Entities

- **Generator**: a script or tool command that writes a tracked file; attributes: name, old output paths, new output paths.
- **Move row**: old path, new path, base sha256, new sha256, reader(s), allowed difference.
- **Residual**: a generated file left under `docs/` with the reason it stays (only the ledger views pending amendment (b)).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The recount on the change's commit finds 0 generated-marker files under `docs/` (2 named ledger views at most while amendment (b) is not recorded).
- **SC-002**: 100% of moved files regenerate byte-identical at their new paths, apart from listed self-path references.
- **SC-003**: `governance.owner_review` passes on the change's commit.
- **SC-004**: 0 readers of any moved old path remain.
- **SC-005**: 100% of tracked moved files have at least one named machine reader; the planted unread-prose negative is counted.

## Assumptions

- The R15 list of count record 1 (164 rows) is the scope; generated files added after 597bcf918 are found by the same generated-marker rule on the change's commit and moved too.
- MG-1018 (reader tracing) and MG-1099 (count record) land first; MG-1018's read trace is used to find readers.
- New locations follow the Clarifications (build tree for unread outputs, `tests/` or the reading tool's data folder for read ones); the exact folder names are a plan decision, not a scope change.
- Ledger binding and status for Round 8 ids live on `round8/integ` (branch-local pending ledger); this spec edits no ledger.
- Implementation starts only after the experiments end; until then the design steps run under the pipelined Spec Kit rule.
