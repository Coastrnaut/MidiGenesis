# Feature Specification: Product target split and moves of analysis, midi, export and ai (MG-1029)

**Feature Branch**: `round8/mg-1028-1030-split` (group G7; spec folder
`specs/1029-mg-1029-product-target-split-moves-analysis`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1029 (Round 8 F09-b, group G7, wave 2). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F09-AC01 (mechanical move), AC03 (file cohesion) and
AC06 (external compatibility) in round8-master-plan.md section 6. Files: `src/CMakeLists.txt` targets,
`src/{analysis,midi,export,ai}`, the header lists of `include/midigenesis/`. Shared file S6 (`src/CMakeLists.txt`
targets: MG-1013 first, then MG-1029/MG-1030, then MG-1081). Predecessors: MG-1009 (repeatable baseline), MG-1013
(build option split), both on the base, and MG-1028. Planning note F09-capability-layout.md (round8/plan-g2-f02)
sections 2-3, 6-7.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended option, recorded as a reversible lead-agent default.

- Q: Which build and which programs are compared byte for byte? → A: The agent Release build (Ninja, the project's
  default flags, which already make outputs reproducible) before and after, same slot and configuration; compared are
  all product executables of that build folder (every program from `src/`, not tools or tests), plus the core library
  member list (names normalised, order kept).
- Q: What counts as a "frozen or pinned record" that blocks a move? → A: A tracked file that names the source path
  together with a hash, a freeze or deviation entry, a pin or seal (freeze records and deviation logs under
  `docs/lab`, `frozen.json` files, pins manifests, sealed parity records) or a ledger registration path; the blockers
  are found by a search of the tracked tree and listed with the naming record in the evidence.
- Q: Which files does the stale-path check scan and which references count? → A: Active files under `cmake/`,
  `tools/`, `tests/`, `scripts/`, `.github/` and every `CMakeLists.txt`, comments included; a reference is a literal
  `src/<analysis|ai|midi|export>/...` path to a `.cpp` or `.h` file; `docs/` and `specs/` are history and not scanned.
- Q: At what level are dependency edges recorded and checked? → A: Subsystem to subsystem for every product
  subsystem folder (not only the four), from direct `midigenesis/<subsystem>/` includes in that subsystem's sources
  and public headers; the recorded table is a reviewed file under `tests/governance/r8/`.
- Q: Does the brief adherence split change its public header? → A: No. The public header and every function
  signature stay; only the implementation is divided into three source files (the private helpers each unit needs
  move with it; a helper used by two units goes to a small private header).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each subsystem is its own build unit, product unchanged (R8F09-AC01) (Priority: P1)

A developer working on analysis code wants to see and build the analysis subsystem as one named unit, and to know
which other subsystems it depends on. Today all 16 product subsystems compile into one undivided core library, so no
unit boundary is visible. After this feature analysis, midi, export and ai each are their own named build unit; the
core library is still built from exactly the same compiled code in the same order, so every program and its outputs
are unchanged.

**Why this priority**: the target split is the base for MG-1030 and later layout work; it is only acceptable if the
product does not change.

**Independent Test**: build before and after; the compile commands differ only in the unit's output folder; the
product programs are byte-equal (repro manifest compare); the repeatable baseline songs are byte-equal; the existing
golden tests pass.

**Acceptance Scenarios**:

1. **Given** the build before and after the split with the same configuration, **When** the product programs are
   compared byte for byte, **Then** they are equal (or every difference is listed with its cause and none is a code
   difference).
2. **Given** the repeatable baseline development cases (MG-1009), **When** they are generated with the build before
   and after, **Then** every case's song bytes are equal.
3. **Given** a source that includes a header of a subsystem it is not recorded as depending on (planted), **When** the
   dependency direction check runs, **Then** it fails and names the source and the new edge.
4. **Given** a moved source whose include of a private header was not updated (planted), **When** it is built,
   **Then** the build fails (missing include caught).

---

### User Story 2 - Large subsystems organised by capability (R8F09-AC01, AC06) (Priority: P1)

A maintainer looking for the statistics code of analysis should find it in one folder instead of among 78 files.
Analysis (78 sources) and ai (24 sources) get capability folders; midi (5) and export (14) stay as they are. Public
header paths stay where they are, so no code that includes them changes. Every active test, tool, CMake file and CI
file that names a moved source path is updated in the same change; a source named by a frozen or pinned record does
not move.

**Why this priority**: capability folders are the visible part of F09; external compatibility (AC06) decides what may
move.

**Independent Test**: the stale-path check finds no reference to a missing source path in active tests, tools, CMake
or CI; the frozen-record checks pass unchanged; the legacy project, MGL, CLI and MCP compatibility tests pass.

**Acceptance Scenarios**:

1. **Given** the moved tree, **When** the stale-path check scans active tests, tools, CMake and CI, **Then** every
   named product source path exists (allowed planted paths excepted by a reviewed list).
2. **Given** a planted reference to a moved-away path, **When** the stale-path check runs, **Then** it fails and names
   the reference.
3. **Given** the files named by frozen records (seam contract code map, construct-level frozen check, corpus
   single-reader list, generator-independence pin, ledger registration paths), **When** the moves are done, **Then**
   none of them has moved and their checks pass unchanged.
4. **Given** the legacy-format and public-interface compatibility tests (project import, MGL compile, CLI exit codes
   and help, MCP tool list), **When** they run after the moves, **Then** they pass unchanged.

---

### User Story 3 - A large file split by responsibility (R8F09-AC03) (Priority: P2)

A reviewer reading the brief adherence code (1,238 lines) must today scroll through brief parsing, the adherence
instrument and attribute verdicts in one file. After the split, each responsibility is its own file with a short
header comment, the include graph shows no new cycle, and the results are unchanged.

**Why this priority**: AC03 asks for one real cohesion split with graph and timing evidence; it is smaller than the
moves.

**Independent Test**: the three units compile; the include graph before and after shows no new cycle and no unit
including another unit's private parts; the adherence tests and evidence entries that use these functions pass
unchanged; the timing row is recorded after the paid window.

**Acceptance Scenarios**:

1. **Given** the split, **When** the include graph is compared before and after, **Then** no new cycle exists and each
   unit includes only the public header plus what its own code uses.
2. **Given** the existing adherence tests, **When** they run, **Then** they pass with the same outputs.
3. **Given** the paid window has closed and a quiet window is open, **When** the build time of the affected units is
   measured before and after on the same host, **Then** the numbers are recorded; until then the evidence states
   "timing pending (paid window)".

### Edge Cases

- A source moved into a subfolder includes a private header by a relative name: the include is updated in the same
  commit; the build is the check.
- A test that reads a source file by path to scan its text: it is a path consumer and is updated, unless it is a
  frozen record (then the file does not move).
- A path that appears only in a planted negative case (for example a fake `src/analysis/x.cpp` in a self-test): it is
  not a real consumer and goes on the reviewed allow list of the stale-path check.
- Historical documents and old specs that cite old paths are not edited; the move map in the evidence links them.
- Another open branch edits a moved file: moves are pure-move commits so rename detection carries the edits.
- An object with only static-initialised data could be dropped by a linker when split into separate libraries: the
  split keeps one core library with the same members, so the link is unchanged; the byte-equal program check proves
  it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: analysis, midi, export and ai MUST each be a named build unit whose compiled objects form part of the
  core library, in the same member order as before; the core library's name, alias, link closure and Qt-free checks
  MUST stay unchanged.
- **FR-002**: Compile options, include folders and definitions of every moved object MUST equal those it had in the
  core library (compile commands equal after normalising the unit output folder and the moved source path).
- **FR-003**: Product programs (every executable built from `src/`) built before and after the target split and the moves (and before the
  cohesion split of FR-009, which moves code between objects) with the same configuration MUST be byte-equal; any difference
  MUST be listed with its cause in the evidence and MUST NOT come from compiled code.
- **FR-004**: The current subsystem dependency edges of every product subsystem (which subsystem's sources and public
  headers directly include which other subsystem's headers) MUST be recorded in a reviewed table; a check MUST fail on any edge not recorded, proven by a planted include.
  Existing cycles are recorded as they are and named in the evidence as later work.
- **FR-005**: The analysis and ai source clusters named in the move map (data-model.md) MUST be moved into their
  capability folders, except files found to be blocked (FR-006), which stay in place; midi and export
  sources stay flat; public headers under `include/midigenesis/` MUST NOT move.
- **FR-006**: A source named by a frozen or pinned record MUST NOT move; the list of such sources and the record
  naming each MUST be in the evidence. A pinned record includes a checked reference guide whose source paths a
  guide-facts CTest verifies (research-owned, not edited by this feature); its follow-up (update the guide paths, then
  move the files) is named in the evidence. Follow-up applied 2026-12-10 (research rulings section 21, a7 item 4):
  research permits engineering a path-only edit of exactly the ruled guide cells in the same commit as the move, so
  `budget.cpp` joined `ai/keys`, `online_offer.cpp` and `response_isolation.cpp` `ai/provider`, `privacy.cpp`
  `ai/consent`; no other guide text changed.
- **FR-007**: Every active test, tool, CMake and CI reference to a moved source path (literal path, glob or folder
  scan; folder scans reviewed one by one and listed in the evidence) MUST be updated in the same change; historical documents and specs MUST NOT be edited.
- **FR-008**: A stale-path check MUST fail when an active file (under `cmake/`, `tools/`, `tests/`, `scripts/`,
  `.github/`, or any `CMakeLists.txt`, comments included) names a product source path under the four subsystems that
  does not exist, or a glob over those folders that matches no file, with a reviewed allow list for planted paths, proven by a planted
  stale reference.
- **FR-009**: The brief adherence implementation MUST be split into three units (brief parsing, adherence instrument,
  attribute verdicts) with its public header and signatures unchanged, unchanged behaviour and no new include cycle.
- **FR-010**: The repeatable baseline (MG-1009) MUST give equal song bytes for every development case before and
  after.
- **FR-011**: Existing compatibility tests of legacy projects, MGL, CLI and MCP public identifiers MUST pass
  unchanged, and their CTest names MUST be listed in the evidence; no public identifier is renamed.
- **FR-012**: The build-timing comparison for the split and the moves MUST be taken only in a quiet window after the
  paid window closes; until then the evidence records it as pending.
- **FR-013**: The configure-time embed inputs of MG-1018 (design tokens, icons, information-architecture catalogue) in
  `src/CMakeLists.txt` MUST stay untouched.
- **FR-014**: The change MUST NOT touch generators, orchestration, cli and mcp sources (MG-1030), tests layout
  (MG-1033), or the contents of `src/ai/privacy.cpp`, `src/midi/smf.cpp`, `src/export/production_midi.cpp` and
  `src/export/package.cpp` (MG-1031, S12, S16, S17); moving `privacy.cpp` is allowed only as a pure move.

### Key Entities

- **Build unit**: name, subsystem, source list, position in the core library member order.
- **Dependency edge**: from subsystem, to subsystem, count of including files; status recorded or new.
- **Move map row**: old path, new path, capability folder, frozen-record blocker (if any).
- **Path reference**: file, line, referenced path, kind (consumer, planted, history).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 subsystems are named build units; the core library has the same member count as before.
- **SC-002**: 100% of product programs are byte-equal before and after (or every difference explained with a non-code
  cause).
- **SC-003**: 100% of the repeatable baseline cases give equal song bytes before and after.
- **SC-004**: 0 stale source paths in active tests, tools, CMake and CI; the planted stale reference and the planted
  new dependency edge are both detected (2 of 2).
- **SC-005**: 0 sources named by frozen records moved; their checks pass.
- **SC-006**: The brief adherence file is replaced by 3 units with 0 new include cycles; its tests pass unchanged.
- **SC-007**: All existing compatibility and golden tests of the touched subsystems pass unchanged.

## Assumptions

- MG-1028 is implemented first on this branch (pipelined rule); MG-1029 implementation follows it.
- MG-1009's implementation (the repeatable baseline driver) is not on the base 074ab6e70 nor in the G6 merge; the
  lead merges it before MG-1029 implementation. Until then the baseline comparison of FR-010 cannot run and
  implementation does not start.
- The capability folder assignment is a plan decision; it can be revised before implementation without changing these
  requirements.
- Timing is not measured before Sat Dec 12 23:59 EST (paid window); a later quiet window gives the numbers.
- Builds and tests run only through the build and test tokens at below-normal priority.
