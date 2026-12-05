# Feature Specification: Checks batch: round 3-5 research and the round 3 guides

**Feature Branch**: `feat/mg-850-checks-round3-5-research`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-850 (R6-274) Checks batch: round 3-5 research and the round 3 guides. Why: theme T34
(Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents
using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: unchanged verdicts in C++. Acceptance:
every listed CTest name still exists and passes on main, each negative test still fails on its planted defect, the
parity record shows identical verdicts for all 5 ported scripts, `git ls-files` no longer lists them or their
harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass. Failure that must be detectable:
a verdict differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands. This
batch moves the Round 3, 4 and 5 research note checks and the Round 3/4 user guide check into it:

| Old script | New subcommand | CTest names (unchanged) |
|---|---|---|
| Round 3 human-factors research note check (MG-304..MG-308) | `round3-research` | `research.round3_mg304` .. `research.round3_mg308`, `research.round3_negative` |
| Round 4 research note check (MG-583) | `round4-research` | `docs.round4_research_mg583`, `docs.round4_research_negative` |
| Round 5 song craft research register check (MG-613) | `round5-research` | `docs.round5_research_mg613`, `docs.round5_research_negative` |
| Round 3 user guides and Round 4 AI-first quickstart check (MG-572..MG-574, MG-604) | `round3-guides` | `docs.round3_guide_mg572`, `docs.round3_guide_mg573`, `docs.round3_guide_mg574`, `docs.round4_guide_mg604`, `docs.round3_guides_negative` |
| research source register reader library imported by the three research checks | reader in the program's shared helper layer | (no test of its own; used by the subcommands above) |

Three of the checks have Python harnesses under `tests/scripts/` (the Round 3 research, Round 4 research and Round 3
guides negative tests); their planted cases move into the subcommands' self-tests. The Round 5 check already carried
its own self-test. The guide check's need for the registered CTest names (it used to start `ctest` itself) moves into
a CMake script driver that hands the name list to the program.

## Clarifications

### Session 2026-12-04

- Q: Are all generated test names kept? → A: Yes: every name from the foreach loops (research.round3_mg3NN,
  docs.round3_guide_mgNNN) is in the before/after -N list.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The checks run in C++ with unchanged verdicts (Priority: P1)

A developer or agent runs the Release test suite and the research note and guide checks run as `mg_repo_check`
subcommands under their old CTest names, with the same exit codes, defect lines and summary lines as the Python
scripts gave.

**Why this priority**: it is the purpose of the feature: the checks move without losing a test or changing a verdict.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(research\.round3_mg30[4-8]|docs\.round4_research_mg583|docs\.round5_research_mg613|docs\.round3_guide_mg57[234]|docs\.round4_guide_mg604)$"`
passes, and the parity record shows equal verdicts for old and new on the current tree.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** `research.round3_mg304` .. `research.round3_mg308` run, **Then** each passes
   and prints the same `round3 research MG-30N: OK (...)` line the Python check printed (for MG-304
   `18/18 guidelines traced`).
2. **Given** the current tree, **When** `docs.round4_research_mg583` runs, **Then** it passes and prints the same
   `round4 research MG-583: D decisions, N new sources cited, C sources cited, 7/7 topics, 5/5 owner decisions,
   0 defects` line as the Python check.
3. **Given** the current tree, **When** `docs.round5_research_mg613` runs, **Then** it passes and prints the same
   `round5 research MG-613: 32/32 features, ...` line as the Python check.
4. **Given** a Release build whose test list is known to CTest, **When** `docs.round3_guide_mg572`,
   `docs.round3_guide_mg573`, `docs.round3_guide_mg574` and `docs.round4_guide_mg604` run, **Then** each passes and
   prints the same `round3 guide MG-XXX: OK (...)` line (with the cited-test source `ctest`) as the Python check.

---

### User Story 2 - Negative tests still catch every planted defect (Priority: P1)

A developer who breaks a research note, the source register or a guide sees the matching negative test fail its
planted defect exactly as before.

**Why this priority**: a port that silently stops detecting defects is worse than no port.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(research\.round3_negative|docs\.round4_research_negative|docs\.round5_research_negative|docs\.round3_guides_negative)$"` passes.

**Acceptance Scenarios**:

1. **Given** copies of the Round 3 notes and register with one defect each (the 35 seeded defects of the former
   harness: missing marker, observed-evidence wording, unknown source, source not informing the feature, missing
   Round 3 field, missing section, the MG-304, MG-305, MG-306, MG-307 and MG-308 profile defects), **When**
   `round3-research` runs on each, **Then** it exits 1 with the named error; a missing note exits 2; the unmodified
   copy and the live tree exit 0; and `research.round3_negative` prints
   `round3 research selftest: all N defects detected` (N = 35 seeded defects plus the missing-note case) and passes.
2. **Given** a copy of the Round 4 note and register with one defect each (20 note and 3 register mutations of the
   former harness), **When** `round4-research` runs on each, **Then** it exits 1 with the named `ERROR <rule>:` line,
   a missing note exits 2, and `docs.round4_research_negative` prints
   `round4 research negative: 24/24 mutations rejected, 0 failures`.
3. **Given** the Round 5 note and register with one defect each (20 mutations), **When** the self-test runs, **Then**
   every mutation yields its named `ERROR <rule>:` line and `docs.round5_research_negative` prints
   `round5 research negative: 20/20 mutations rejected, 0 failures`.
4. **Given** a copy of each guide and its inputs with one defect each (12 MG-572, 10 MG-573, 8 MG-574 and 18 MG-604
   defects of the former harness), **When** `round3-guides` runs on each, **Then** it exits 1 with a defect line of the
   expected class (MENU, SHORTCUT, TEST, LINK, SCHEMA, OBSOLETE, SHOT, TRACE, FLOW, CONSENT), the clean copy exits 0,
   and `docs.round3_guides_negative` prints `round3 guides selftest: all 48 defects detected`.

---

### User Story 3 - Parity is proven before the Python files go (Priority: P1)

The lead merging the batch can see, for each ported script, that old and new gave identical verdicts on the current
tree and on every planted negative fixture, that the old files are gone, and that no CTest name was lost.

**Why this priority**: the parity record is the evidence that allows deletion.

**Independent Test**: `governance.r6_repo_check_batch_parity` passes; `git ls-files` lists none of the four check
scripts nor their three harnesses; the before/after `ctest -N` name lists are identical.

**Acceptance Scenarios**:

1. **Given** the batch parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   registration of this batch has a record whose old and new verdicts (exit code, defect count, defect digest) are
   equal, every replaced file is absent, and the test passes.
2. **Given** the old and new name lists of `ctest --preset windows-msvc-release -N`, **When** they are compared,
   **Then** the diff is empty and is recorded in `.autonomy/evidence/MG-850/ctest-names.diff`.
3. **Given** a ported script, **When** its replacement lands, **Then** the script and its harness are deleted in the
   same commit that switches its CTest registration.
4. **Given** the source register reader, **When** its C++ counterpart reads the committed register and a legacy
   single-file register, **Then** it yields the same data (identical canonical JSON) as the Python reader; the parity
   record shows it. The Python reader stays only while Python checks outside this batch import it (see Assumptions).

### Edge Cases

- A note or the register cannot be read: exit 2 with the old `ERROR ...` message shape.
- An unknown `--feature` value: exit 2 as before.
- The guide check without a test list (`--tests-file` or a CTest list): it falls back to the static scan of the CMake
  files and test sources, labelled `static`, as before.
- The CTest listing fails inside the guide driver: the test fails with a `cannot list tests` message (exit 2).
- The core-only presets: the research tests register wherever they did before; the `docs.*` tests stay in the
  Release suite only.

### Traceability

| Scenario | CTest | Evidence |
|---|---|---|
| US1-1 | research.round3_mg304 .. research.round3_mg308 | parity.md (round3-research current-tree) |
| US1-2 | docs.round4_research_mg583 | parity.md (round4-research current-tree) |
| US1-3 | docs.round5_research_mg613 | parity.md (round5-research current-tree) |
| US1-4 | docs.round3_guide_mg572/573/574, docs.round4_guide_mg604 | parity.md (round3-guides current-tree) |
| US2-1 | research.round3_negative | parity.md (round3-research planted cases) |
| US2-2 | docs.round4_research_negative | parity.md (round4-research planted cases) |
| US2-3 | docs.round5_research_negative | parity.md (round5-research planted cases) |
| US2-4 | docs.round3_guides_negative | parity.md (round3-guides planted cases) |
| US3-1 | governance.r6_repo_check_batch_parity | tests/repo_check/parity/r6-274.json |
| US3-2, US3-3 | (ctest -N) | ctest-names.diff, git log of the switch commit |
| US3-4 | (register reader parity) | parity.md (source-register) |

All evidence files live under `.autonomy/evidence/MG-850/`: `parity.md`, `ctest-names-before.txt`,
`ctest-names-after.txt`, `ctest-names.diff`, `named-tests.log` and `full-release-ctest.log`, each with command, exit
code, log sha256 and revision in `summary.md`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check` MUST provide the subcommands `round3-research` (`--feature MG-304..MG-308|all`),
  `round4-research` (`--feature MG-583`, `--register`), `round5-research` (`--note`, `--register`, `--self-test`) and
  `round3-guides` (`--feature MG-572|MG-573|MG-574|MG-604`, `--tests-file`, a CTest JSON name list), each also with
  `--root` and a `--self-test` for the planted cases.
- **FR-002**: Each subcommand MUST print the same defect and summary lines, with the same exit codes (0 pass, 1
  defects, 2 unreadable input or usage error), as the script it replaces; no new exit code is introduced.
- **FR-003**: The research register MUST be read through one shared reader that accepts the research folder, the
  register folder or a legacy single-file register, with the same precedence and the same resulting data as the
  Python reader.
- **FR-004**: Listing the registered CTest names for the guide check MUST be done by a CMake script driver; the C++
  program starts no process.
- **FR-005**: The CTest registrations MUST keep the 15 names `research.round3_mg304` .. `research.round3_mg308`,
  `research.round3_negative`, `docs.round4_research_mg583`, `docs.round4_research_negative`,
  `docs.round5_research_mg613`, `docs.round5_research_negative`, `docs.round3_guide_mg572`,
  `docs.round3_guide_mg573`, `docs.round3_guide_mg574`, `docs.round4_guide_mg604` and `docs.round3_guides_negative`,
  and their pass expressions; `ctest -N` MUST list the same names before and after.
- **FR-006**: The planted defects of the three harnesses and of the Round 5 self-test MUST become planted self-test
  cases of the subcommands, each still failing on its planted defect; no harness stays in Python.
- **FR-007**: A parity record (tests/repo_check/parity/r6-274.json, plus the full lines in the evidence `parity.md`)
  MUST show equal old and new verdicts on the current tree and on every planted negative fixture before the old files
  are deleted.
- **FR-008**: The four check scripts and the three harnesses MUST be deleted in the same commit that switches their
  registrations.
- **FR-009**: The new code MUST be standard C++20 with CMake and CTest only: no Windows-only headers or calls, no `cmd`
  or `powershell`, Qt-free, offline (zero outbound connections, 0 USD), no download; no product source (src/, mg_core)
  changes (checks and registrations only).
- **FR-010**: The user-profile path and key-shaped string defects MUST stay detected; no committed file of this feature
  (evidence logs included) may contain a user home path or a credential; parity runs happen under the slot's out
  folder, or their paths are redacted before commit.

### Key Entities

- **Planted case**: a temporary tree or input with one defect, used both by the self-test and by the parity run.
- **Parity record**: per check, the old and new exit code, defect count and defect digest per case.
- **Source register**: the research source list with its feature map and excluded candidates, stored one file per
  entry (or as a legacy single file in planted trees).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 named tests (`research.round3_mg304`, `docs.round4_research_mg583`, `docs.round5_research_mg613`,
  `docs.round5_research_negative`, `docs.round4_guide_mg604`, `governance.r6_repo_check_batch_parity`) pass in the
  Release suite, and the other 9 preserved names of the batch pass too.
- **SC-002**: 100% of parity cases (current tree plus every planted defect of the four checks) show identical exit
  codes and defect lines for old and new.
- **SC-003**: 0 names differ between the before and after `ctest -N` lists; 0 of the 4 replaced check scripts and 0 of
  the 3 harnesses remain in `git ls-files`.
- **SC-004**: 0 outbound connections and 0 processes started by the C++ program in any test of this feature.

## Assumptions

- The notes, guides and register are UTF-8; the regular expressions of the old scripts are matched with the same
  semantics on that input (ASCII classes as in the old scripts; Python's Unicode-aware lower-casing, stripping and word
  classes are reproduced where the input can contain non-ASCII text, verified by parity on the current tree).
- The Python source register reader is imported by nine Python scripts and six harnesses outside this batch (research
  register, evaluation protocol, provider privacy, research backlog, research review, workspace ADR and source register
  checks, ported by later batches such as MG-854). Deleting it now would break them or force private copies, so it
  stays until its last importer is ported; its C++ counterpart lands here and its parity is recorded. This is a
  documented reversible lead decision (the same pattern as MG-840 keeping files with live callers).
- The prompt's file list names tests/round3_research.cmake and tests/round3_guides.cmake; those files register other
  checks (the research review gate and the guide facts check, other batches). The registrations of this batch live in
  tests/governance/CMakeLists.txt, tests/round4_research.cmake and tests/round5_research.cmake and move to
  tests/repo_check/batches/r6-274.cmake.
