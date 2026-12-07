# Feature Specification: Stale script instructions in research-owned docs (RP-181)

**Feature Directory**: `specs/rp-181-stale-script-refs`
**Created**: 2026-12-05
**Status**: Draft
**Input**: Engineering request (2026-12-05), accepted by the owner ("do this task here"): research-owned documents under
`docs/lab` name 204 scripts that the C++/CMake tooling consolidation (MG-836..869) deleted. Historical text stays; only
instructions that tell a reader to run a deleted script need the new command.

## Context

Engineering replaced the repository's Python and PowerShell checks with C++ and CMake tools and deleted the old
scripts. Product code was cleaned on main (88dce8095), and MG-869 (157ad8dca) deleted the last gate and slot scripts
and moved the DAW and Hyper-V owner scripts. Engineering's scan lists 1086 lines in research-owned files (everything
under `docs/lab` except `docs/lab/engineering`) that name a deleted script. Most of these lines record what was run,
what an inventory found or what a plan proposed; they are history and stay as written. A reader who follows a line
that tells them to run a deleted script today gets an error; those lines need the current command.

## Clarifications

### Session 2026-12-05

Autonomous run: each question resolved with the recommended default (reversible lead decision).

- Q: What counts as a run-instruction rather than history? → A: Text written as a step for a future reader (imperative
  "run X", a command in a "how to reproduce", "quickstart", "usage" or "check" block, or a tool's printed usage line);
  past-tense records, inventories, survey tables, plans and specs describing the port, and logs are history.
- Q: How is a run-instruction updated when the successor is a drop-in command? → A: The command is replaced in place
  by the successor, and a dated parenthetical on the same line names the old script once.
- Q: And when the successor is not a drop-in command (retired, folded into a CTest name, or behaviour changed)? → A:
  The line is kept and a short dated note follows it naming the successor or stating that the script was retired.
- Q: Are research-owned tools (`*.py` under `docs/lab`) edited? → A: Only docstrings, comments or printed usage text
  that instruct a reader to run a deleted script; never code behaviour, and never generated data files.
- Q: What happens to lines in files the cleanup must not touch (manuscript, `lit/`, results, fixtures, JSON data,
  engineering-owned files)? → A: They are classified (normally history) and listed; none is edited.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader following a research document runs only commands that exist (Priority: P1)

A reader opens a research note, guide or quickstart under `docs/lab` and follows its instructions. Every command the
document tells them to run exists in the current repository.

**Why this priority**: an instruction naming a deleted script fails at once and costs the reader time to find the
replacement.

**Independent Test**: for every line on the scan list classified as an instruction, the edited document names a command
that exists on main or a dated note naming the replacement or retirement.

**Acceptance Scenarios**:

1. **Given** a line that tells the reader to run a deleted script with a drop-in successor, **When** the cleanup is
   done, **Then** the line names the successor command and the old name once, dated.
2. **Given** a line that tells the reader to run a deleted script without a drop-in successor, **When** the cleanup is
   done, **Then** a dated note after the line names the successor or says the script was retired.

---

### User Story 2 - History stays as recorded (Priority: P1)

The authors want records of what was run, inventories and plans to keep the names they recorded at the time.

**Why this priority**: rewriting a record of what was run would falsify the record.

**Independent Test**: every line classified as history is byte-identical after the cleanup.

**Acceptance Scenarios**:

1. **Given** a past-tense record or an inventory row naming a deleted script, **When** the cleanup is done, **Then**
   the line is unchanged and classified as history in the report.

---

### User Story 3 - The decisions are auditable (Priority: P2)

The authors and engineering want one report listing, per file, how many lines were history, updated or noted, and why.

**Independent Test**: the report's per-file counts sum to the 1086 scanned lines, and every updated or noted line is
listed with its file and line.

**Acceptance Scenarios**:

1. **Given** the report, **When** summed, **Then** history + updated + noted + protected equals the scan's line count.

### Edge Cases

- A line on the scan list no longer names the script (the file changed after the scan): classified "gone", counted.
- A script name appears inside a research tool's code (not a comment or usage text): history; behaviour is not edited.
- One line holds both history and an instruction: treated as an instruction for its instruction part only.
- A successor exists only as a CTest name: the note names the CTest name and the preset command to run it.
- A named script never existed on main (a planned name in a Round 6 plan or prompt): plan text is history; an
  instruction to run it gets the note "(2026-12-05: `x` was planned but never built)".
- A file is protected (manuscript, `lit/`, results, fixtures, JSON data, engineering-owned): classified, never edited.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every one of the scanned lines MUST receive exactly one class: history, updated, noted, protected or gone.
- **FR-002**: A run-instruction for a deleted script with a drop-in successor MUST be changed to name the successor;
  the old name MUST appear once on that line with the date 2026-12-05. A successor is drop-in when one current command
  (a CTest name run through the Release preset, a `mg_repo_check` or `mg_ledger` subcommand, or a `cmake -P` script)
  does the same job for the reader with no other step; otherwise it is not drop-in.
- **FR-003**: A run-instruction without a drop-in successor MUST be followed by a dated note of the form "(2026-12-05:
  `old` was replaced by `new` in MG-NNN)" or "(2026-12-05: `old` was retired in MG-NNN)", naming the tool subcommand,
  CMake script or CTest name.
- **FR-004**: Lines classified as history or protected MUST be byte-identical after the cleanup, compared with the same
  file at research/paper commit 882619313 (the revision at which the scan was taken up); a line that moved only because a
  note was inserted above it counts as unchanged.
- **FR-005**: The cleanup MUST NOT edit the manuscript, `docs/lab/paper/evidence/literature/`, measured result files, fixtures, JSON
  data files, engineering-owned `docs/lab/engineering/`, or code behaviour of research tools.
- **FR-006**: Successors MUST be taken, in this order, from the rename map (`docs/lab/process/cpp-tooling-renames.md`),
  the port parity records (`tests/repo_check/parity/*.json`) and the feature specs named there, as they stand on
  origin/main 19af21125 (fetched 2026-12-05); MG-869 (157ad8dca) for the gate, slot and owner scripts.
- **FR-007**: A report `docs/lab/process/stale-script-refs-rp181.md` MUST give per-file counts per class, list every
  updated and noted line, and state the classification rule.
- **FR-008**: The docs/governance checks that read research documents MUST pass after the edits, or the report MUST
  say they were not run and why.
- **FR-009**: The ledger entry RP-181, the task list and the status file MUST be updated as work lands.

### Key Entities

- **ScanLine**: file, line number, deleted script named (from engineering's scan list).
- **Decision**: ScanLine, class, successor (if any), edit made (if any).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the 1086 scanned lines are classified; the class counts sum to 1086.
- **SC-002**: 0 lines classified as instructions still tell a reader to run a deleted script without naming a successor
  or retirement.
- **SC-003**: 0 history or protected lines changed.
- **SC-004**: The docs and governance checks pass (or their non-run is stated); all feature checklists have 0 unticked
  items.

## Assumptions

- The scan list (copied to `out/rp181/docs-lab-stale-refs-research.txt`) is complete for research-owned files at the
  time of the scan; files changed later are re-read before editing.
- Engineering handles the 651 lines under `docs/lab/engineering` separately.
- No native build is needed; the docs/governance checks run only if a Release build exists in this worktree.
