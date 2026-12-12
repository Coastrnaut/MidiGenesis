# Feature Specification: MG-1113 Reader migration and resource moves (F43-B)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1113 (F43-B) Reader migration and resource moves. Source: round8-plan.md #### MG-1113 and count-record.md section 12 id B. Scope: 1,350 non-prose resources and the 170 code-read prose files: readers repointed, machine-read files moved to resource paths, human prose queued for the manual; likely split by area (public docs/cli, docs/mgl, docs/mcp; docs/lab/reference and catalogs; engineering register and rounds data) under cycle-time rule 7. Predecessors MG-1099, MG-1018, MG-1053, MG-1086, MG-1087. Start after the experiments end. Acceptance: git grep finds no reader of any moved path; the recount shows the rows gone from docs/; targeted tests and the batch gate green; Windows outputs byte-identical; spec names the tests for each."

## Context

- Count record 1 (MG-1099, commit 597bcf918) projection steps 2 and 3: 1,350 non-prose machine resources (R16 other 1,320, R17b other 24, R18 data 5, R17a 1) and 170 code- or test-read prose files (R16 prose 171 less `docs/lab/songwriter-guide.md`, which research keeps as paper file 11) live under `docs/` only because a program reads them there.
- Owner answer 4 (2026-12-10 09:26 EST, PM session, verbatim): "Count after fixing (Recommended)": readers move first; machine-read text becomes a resource outside `docs/`; human prose merges into the manual; then count.
- The largest area is the engineering research register (`docs/lab/engineering/research/**`, about 1,134 rows); others are engineering rounds data (about 138), lab reference guides and architecture, song MIDI sets, cycles bands, tool data, and the public `docs/cli`, `docs/mgl`, `docs/mcp` references.
- Predecessors: MG-1099 (rows), MG-1018 (read trace), MG-1053 (documentation count check), MG-1086 (feature lifecycle, specs folder rules), MG-1087 (obsolete checks retired). Start: after the experiments end.

## Clarifications

### Session 2026-12-10

Autonomous run (CLAUDE.md "never stop a run to ask"): each question was answered with the recommended option as a reversible agent decision, reported to the lead in the hand-back.

- Q: What happens to a row classed "machine-read" in count record 1 whose reader no longer exists on the implementation base (for example retired by MG-1087)? → A: It is not moved; it is listed with reason `no-reader` and handed to MG-1125 (retire and merge waves) for a per-path owner decision.
- Q: In what order do the area waves run? → A: Largest first (cycle-time rule 7): the engineering research register (split into sub-waves of at most 3 h each), then engineering rounds data, then lab reference and catalogs, then songs, cycles and tool data, then the public `docs/cli`, `docs/mgl`, `docs/mcp` references.
- Q: How is a move recorded so history follows the file? → A: One `git mv` per file with its readers repointed in the same commit; no copy-then-delete, no content change in the move commit.
- Q: Are public reference pages under `docs/cli`, `docs/mgl`, `docs/mcp` that a test reads moved out of `docs/` as resources? → A: The machine-read part moves to a resource (treatment (b) of FR-003 when the page is also for people), and the page's full text is queued for the MG-1100 reference volume; a public page is never just deleted here.
- Q: Who is told when a research-owned script (`scripts/experiments/`) is repointed? → A: The change notes it in its hand-back to the lead, who relays it to research; the repoint is path-only and needs no research approval.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Machine resources leave docs/ (Priority: P1)

The owner wants files that only programs read (JSON registers, schemas, songs, data tables) to live with the programs that read them, so that `docs/` holds documents for people and the count reflects that.

**Why this priority**: 1,350 rows, the largest single step to the 39 cap (1,384 after it).

**Independent Test**: for one area, move its resources, repoint its readers, and show that a search for each old path finds no reader and that the area's tests pass.

**Acceptance Scenarios**:

1. **Given** an area's move table, **When** the tree is searched for every old path, **Then** no reader (source, test, tool, CMake, script, CI) of an old path remains.
2. **Given** the change's commit, **When** the documentation count runs, **Then** the moved rows are gone from `docs/` and the count fell by exactly the number of moved rows of that wave.
3. **Given** each moved file, **When** its bytes are compared with the base commit's bytes at the old path, **Then** they are identical (a move is never an edit).

---

### User Story 2 - Code-read prose is split into resource or manual text (Priority: P1)

An engineer needs each of the 170 prose files that a program reads to be handled one way: the part a program needs becomes a resource next to its reader, the human-facing text is queued for the manual (MG-1100), and nothing is lost.

**Why this priority**: these files block their own merge or retirement until the reader moves.

**Independent Test**: for each such file, the move table names its reader, what the reader actually reads (whole file or named sections), the new resource path, and the manual target for the remaining prose.

**Acceptance Scenarios**:

1. **Given** a prose file read whole by a test, **When** it is moved, **Then** it moves byte-unchanged to the reader's resource folder and the manual queue row says "none".
2. **Given** a prose file of which a reader uses only a table or section, **When** it is migrated, **Then** the reader reads a resource holding exactly that content (byte-identical extract) and the file's full text is queued for the manual with its source path and commit.
3. **Given** the manual queue, **When** MG-1100 consumes it, **Then** every queued file is listed once with path and commit.

---

### User Story 3 - One area per wave, byte-identical outputs (Priority: P2)

The lead needs the work cut into area waves (public references; lab reference and catalogs; engineering research register; engineering rounds data; songs, cycles and tool data), each landing through a batch gate with Windows outputs byte-identical.

**Independent Test**: each wave's commit passes its targeted tests and the batch gate; product outputs (CLI text, MIDI, MGL, JSON reports) are byte-identical to the base on the gate's goldens.

**Acceptance Scenarios**:

1. **Given** a wave, **When** its batch gate runs, **Then** it is green and no golden changed.
2. **Given** a wave estimated over 3 h, **When** it is scheduled, **Then** it is split (cycle-time rule 7) before work starts.

### Edge Cases

- A resource read by a product binary at run time (for example a catalog shipped next to the program): its install or lookup path changes with it, and the product output stays byte-identical.
- A path built at run time (string concatenation) that a text search cannot find: the MG-1018 read trace is the second source; a dynamic-only read is listed and repointed.
- A file that is both protected (ledger-cited, pinned, frozen, registration, paper) and read by code: not moved here; it stays and counts until MG-1123 (fold) or MG-1121 (paper); its reader may already read it from git objects.
- A file with a reader in research-owned scripts (`scripts/experiments/`): repointed in the same wave; research is told in the hand-back.
- A link from a document to a moved file: links are not readers; they are updated where the document is engineering-owned and listed otherwise.
- A resource whose old path is written into a frozen record or a recorded manifest: the record stays byte-unchanged and resolves through git objects at its commit.
- `out/` and the sealed holdout: never read, listed or moved.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every row of count record 1's 1,350 non-prose machine resources that is not protected MUST move to a resource path outside `docs/` next to (or named by) its reader, byte-unchanged, with the old path removed in the same commit.
- **FR-001a**: A machine-read row with no reader left on the implementation base MUST NOT be moved; it is listed with reason `no-reader` for MG-1125.
- **FR-002**: Every reader of a moved path (source, include, test, tool, CMake, script, CI, and dynamic reads found by the MG-1018 read trace) MUST be repointed in the same commit as the move.
- **FR-003**: Each of the 170 code-read prose files MUST get one recorded treatment: (a) whole-file resource move, or (b) reader switched to a byte-identical extract resource plus the full text queued for the manual (MG-1100) with path and commit. No prose text is deleted by this feature. A byte-identical extract is a contiguous byte range of the base file (named by its heading or line range in the wave table) copied unchanged, so its sha256 can be recomputed from `git show <base>:<old>`.
- **FR-011**: A wave whose batch gate fails twice MUST be reverted as one unit (one revert commit restoring the old paths and readers), and is re-cut or fixed before it lands again; a wave is never left half-applied on the integration branch.
- **FR-004**: The work MUST be cut into area waves, each with its own move table and batch gate; any wave estimated over 3 h MUST be split before work starts.
- **FR-005**: Product outputs on Windows (CLI text, MIDI, MGL, reports covered by goldens) MUST be byte-identical before and after each wave.
- **FR-006**: Protected rows (registration, frozen record, paper, ledger-cited, pinned run input, legal) MUST NOT be moved by this feature.
- **FR-007**: After each wave, a search over source, include, tools, tests, cmake, scripts and .github for every old path of that wave MUST find no reader; links inside documents are listed separately and are not readers.
- **FR-008**: Each wave MUST record a recount (new count entry, never an edit of count record 1) showing the wave's rows gone from `docs/` and the total reduced by exactly that number.
- **FR-009**: Nothing under `out/`, the sealed holdout, the frozen bin-root or the freeze worktree MAY be read, moved or run.
- **FR-010**: The spec and tasks MUST name the test for each acceptance item (test map below).

### Test map

| Acceptance item | Test |
|---|---|
| No reader of any moved path (SC-001) | new CTest `governance.r8_moved_paths_unread` (reads every wave's move table; searches src, include, tools, tests, cmake, scripts, .github; also checks the MG-1018 read-trace dynamic reads) |
| Rows gone from `docs/` (SC-002) | `governance.r8_docs_count_selftest` plus the recorded recount with `mg_repo_check docs-count` on the wave's commit |
| Bytes unchanged by the move (SC-003) | `governance.r8_moved_paths_unread` compares `git show <base>:<old>` with the new file's sha256 for every row |
| Targeted tests and batch gate (SC-004) | the tests registered from each touched `tests/` folder, `^(governance|docs)\.`, and the batch gate |
| Windows outputs byte-identical (SC-005) | the gate's golden tests (`regression.*`, CLI and studio golden suites) unchanged |

### Key Entities

- **Area wave**: name, rows, readers, estimate, batch gate id.
- **Move row**: old path, new path, kind (resource / extract / manual-queue), readers, base sha256, new sha256.
- **Manual queue row**: source path, commit, target MG-1100 volume.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 readers of any moved old path after each wave.
- **SC-002**: The recount after the last wave shows the moved rows (up to 1,350 resources plus the moved prose) gone from `docs/`; each wave's drop equals its row count.
- **SC-003**: 100% of moved files byte-identical to their base bytes.
- **SC-004**: every wave's targeted tests and batch gate green.
- **SC-005**: 0 golden changes in product outputs on Windows.

## Assumptions

- The area list follows count record 1 (research register, rounds data, lab reference and catalogs, public references, songs/cycles/tool data); the plan fixes the wave order.
- Resource paths default to the reading tool's data folder (`tools/<tool>/data/`), `tests/fixtures/` or `tests/resources/` for test-only readers, and `resources/` for product run-time data; a plan choice, not a scope change.
- MG-1100 receives the manual queue; this feature writes no manual page.
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
- Implementation starts only after the experiments end.
