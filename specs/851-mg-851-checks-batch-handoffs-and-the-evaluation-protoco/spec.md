# Feature Specification: Checks batch: handoffs and the evaluation protocol

**Feature Branch**: `feat/mg-851-checks-handoffs-eval`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-851 (R6-275) Checks batch: handoffs and the evaluation protocol. Why: theme T34
(Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using
the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: unchanged verdicts in C++. Acceptance: every
listed CTest name still exists and passes on main, each negative test still fails on its planted defect, the parity
record shows identical verdicts for all 3 ported scripts, `git ls-files` no longer lists them or their harnesses, and
governance.r6_repo_check_batch_parity passes. Failure that must be detectable: a verdict differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands. This
batch moves three round-record checks into it:

| Old check | New subcommand | CTest names (unchanged) |
|---|---|---|
| Round 3 and Round 4 handoff against the live ledger (MG-581, MG-610, MG-612) | `handoff` | `governance.handoff`, `governance.handoff_negative` |
| Round 5 handoff against the live ledger (MG-643) | `round5-handoff` | `docs.round5_handoff`, `docs.round5_handoff_negative` |
| Round 3 evaluation protocol and its filled records (MG-315) | `evaluation-protocol` | `governance.evaluation_protocol`, `governance.evaluation_protocol_negative` |

The Python negative harness of the evaluation protocol (the planted protocol and record defects) is folded into the
subcommand's planted self-test; the two handoff checks carry their planted self-tests inside, and those cases move
with them. Three Python tests outside the batch use the handoff checks (the Round 4 and Round 5 ledger-extend suites
call the Round 3 handoff check with a synthetic ledger; the reconcile side-effect test runs the Round 5 handoff check);
they keep their names and verdicts and call the subcommands instead.

## Clarifications

### Session 2026-12-05

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The three checks run in C++ with unchanged verdicts (Priority: P1)

A developer or agent runs the Release test suite and the handoff, Round 5 handoff and evaluation protocol checks run
as `mg_repo_check` subcommands under their old CTest names, with the same exit codes, defect lines, information lines
and pass lines as before.

**Why this priority**: it is the purpose of the feature: the checks move without losing a test or changing a verdict.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(governance\.handoff|docs\.round5_handoff|governance\.evaluation_protocol)$"`
passes, and the parity record shows equal verdicts for old and new on the current tree.

**Acceptance Scenarios**:

1. **Given** the current tree and ledger, **When** `governance.handoff` runs, **Then** it passes, prints the same
   `info:` lines (later-round records, items passed since) as before and ends with `handoff: OK (... N item(s) passed
   since)` with the same N.
2. **Given** the current tree and ledger, **When** `docs.round5_handoff` runs, **Then** it passes and prints
   `round5 handoff: OK (IDs: 32; pass: 32)` (the same counts as before).
3. **Given** the current tree, **When** `governance.evaluation_protocol` runs, **Then** it passes and prints
   `evaluation protocol: OK (W walkthroughs, R records, A accessibility checks)` with the same numbers as before.
4. **Given** a synthetic ledger file passed with `--ledger`, **When** the `handoff` or `round5-handoff` subcommand runs,
   **Then** it judges the handoff against that ledger instead of the repository ledger, as the old checks did.
5. **Given** a tree without the Round 3 handoff or without a readable ledger, **When** `handoff` runs, **Then** it exits 2
   with `handoff: missing input <path>`; **Given** an unreadable ledger, **When** `round5-handoff` runs, **Then** it
   exits 2 with `round5 handoff: missing input ...`; **Given** a ledger without the `round5` block, **When**
   `round5-handoff` runs, **Then** it exits 0 with `round5 handoff: OK (not checked: the ledger does not declare Round
   5)`; **Given** an unreadable protocol or register, **When** `evaluation-protocol` runs, **Then** it exits 2 with
   `ERROR cannot read inputs: ...`.

---

### User Story 2 - Negative tests still catch every planted defect (Priority: P1)

A developer who breaks a handoff or the evaluation protocol sees the matching negative test catch it exactly as before.

**Why this priority**: a port that silently stops detecting defects is worse than no port.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(governance\.handoff_negative|docs\.round5_handoff_negative|governance\.evaluation_protocol_negative)$"`
passes.

**Acceptance Scenarios**:

1. **Given** copies of the live Round 3 and Round 4 handoffs, ledger, checkpoints and cited evidence with one defect
   each (open item dropped, ledger gains a pending feature, hold not marked, owner action dropped, status without
   preview or HOLD, resume command missing, prompt with attribution or without the ledger, limitation path or topic
   missing, backlog too short, stale checkpoint, checkpoint not linking the handoff, e-mail, profile path, section
   missing, and the nine Round 4 cases), **When** `governance.handoff_negative` runs, **Then** each is reported with
   exit 1 and an `ERROR H<n>` line of the expected rule, a feature passed since the handoff is an `info:` line only,
   a missing handoff is a missing input (exit 2), and it prints `handoff selftest: all N defects detected`.
2. **Given** a synthetic 32-ID Round 5 repository with one defect each (section missing, status without HOLD, ID
   dropped, duplicated or foreign, ledger lacking an ID, status outside the allowed set, pass ahead of the ledger,
   merged without a spec directory, blocked record hidden, owner hold or cap amount or owner check key dropped, resume
   command dropped, prompt attribution, missing cited path, e-mail, profile path), **When**
   `docs.round5_handoff_negative` runs, **Then** each is reported with an `ERROR R5H<n>` line of the expected rule, the
   clean fixture passes, stale rows are `info:` lines only, a ledger without the `round5` block is not checked, and it
   prints `round5 handoff selftest: all N defects detected`.
3. **Given** copies of the protocol and the research register with one defect each (the 25 cases of the former
   harness: missing section or marker, walkthrough field, too few walkthroughs, filled status, wrong evidence class,
   filled or unsourced accessibility result, forbidden claim, walkthrough or automation presented as research,
   participant count, unknown source, record form field, empty owner decision table, and record defects: date,
   revision, performer, consent, owner class with a participant, e-mail, profile path, forbidden claim, not performed
   without a reason), **When** `governance.evaluation_protocol_negative` runs, **Then** each exits 1 with its
   expected message, the clean copy and a valid owner record pass, and it prints
   `evaluation protocol selftest: all N defects detected`.

---

### User Story 3 - Parity is proven before the Python files go (Priority: P1)

The lead merging the batch can see, for each of the three checks, that old and new gave identical verdicts on the
current tree and on every planted negative fixture, that the old files and the harness are gone, and that no CTest
name was lost.

**Why this priority**: the parity record is the evidence that allows deletion.

**Independent Test**: `governance.r6_repo_check_batch_parity` passes; `git ls-files` lists none of the three scripts or
the harness; the before/after `ctest -N` name lists are identical.

**Acceptance Scenarios**:

1. **Given** the batch parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   registration of this batch has a record whose old and new verdicts (exit code, defect count, defect digest) are
   equal, every replaced file is absent, and the test passes.
2. **Given** the old and new name lists of `ctest --preset windows-msvc-release -N`, **When** they are compared,
   **Then** the diff is empty and is recorded in `.autonomy/evidence/MG-851/ctest-names.diff` (lists in
   `ctest-names-before.txt` and `ctest-names-after.txt`).
3. **Given** a ported script, **When** its replacement lands, **Then** the script (and its harness) is deleted in the
   same commit that switches the CTest registration.
4. **Given** the Python tests outside this batch that used the handoff checks, **When** the batch lands, **Then**
   `governance.ledger_extend_negative`, `governance.ledger_extend_round5_negative` and
   `governance.reconcile_no_side_effects` keep their names and pass, judging the handoffs through the subcommands.

### Edge Cases

- A missing ledger or handoff (Round 3), or an unreadable ledger: exit 2 with `handoff: missing input ...` or
  `round5 handoff: missing input ...`, as before; an unreadable protocol or register: exit 2.
- A ledger without the `round5` block: the Round 5 handoff check passes with "not checked", as before.
- Later-round records (beyond each handoff's scope) are information lines, never errors.

### Traceability

| Scenario | CTest | Evidence |
|---|---|---|
| US1-1, US1-4 | governance.handoff | parity.md (handoff current-tree, ledger cases) |
| US1-2, US1-4 | docs.round5_handoff | parity.md (round5-handoff current-tree) |
| US1-3 | governance.evaluation_protocol | parity.md (evaluation-protocol current-tree) |
| US1-5 | governance.handoff_negative, docs.round5_handoff_negative, governance.evaluation_protocol_negative | parity.md (missing-input and no-round5 planted cases) |
| US2-1 | governance.handoff_negative | parity.md (handoff planted cases) |
| US2-2 | docs.round5_handoff_negative | parity.md (round5-handoff planted cases) |
| US2-3 | governance.evaluation_protocol_negative | parity.md (evaluation-protocol planted cases) |
| US3-1 | governance.r6_repo_check_batch_parity | tests/repo_check/parity/r6-275.json |
| US3-2, US3-3 | (ctest -N) | ctest-names.diff, git log of the switch commit |
| US3-4 | governance.ledger_extend_negative, governance.ledger_extend_round5_negative, governance.reconcile_no_side_effects | full-release-ctest.log |

All evidence files live under `.autonomy/evidence/MG-851/`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check` MUST provide the subcommands `handoff`, `round5-handoff` and `evaluation-protocol`,
  accepting the options the old checks accepted where tests pass them (`--root`, `--self-test`, and `--ledger PATH`
  for the two handoff checks).
- **FR-002**: Each subcommand MUST print the same defect, information and summary lines, with the same exit codes (0
  pass, 1 defects, 2 missing or unreadable input), as the script it replaces.
- **FR-003**: The CTest registrations MUST keep the six names listed in the Context table and their pass expressions;
  `ctest -N` MUST list the same names before and after.
- **FR-004**: The negative cases of the evaluation protocol harness MUST become planted self-test cases of the
  subcommand; the self-tests inside the two handoff checks MUST keep every case; each still fails on its planted
  defect.
- **FR-005**: A parity record (tests/repo_check/parity/r6-275.json, plus the full defect lines in the evidence
  `parity.md`) MUST show equal old and new verdicts on the current tree and on every planted negative fixture before
  the old files are deleted.
- **FR-006**: The three scripts and the harness MUST be deleted in the same commit that switches their registrations;
  the tests outside the batch that used them (US3-4) MUST keep their names and verdicts.
- **FR-007**: The new code MUST be standard C++20 with CMake and CTest only: no Windows-only headers or calls, no `cmd`
  or `powershell`, Qt-free, offline (zero outbound connections, 0 USD), no download; evidence files carry no user home
  paths, credentials or e-mail addresses. The feature changes no product code (no src/ file) and edits no research-owned
  document under docs/lab outside docs/lab/engineering.

### Key Entities

- **Planted case**: a temporary tree with one defect, used both by the self-test and by the parity run.
- **Parity record**: per check, the old and new exit code, defect count and defect digest per case.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 named tests (`governance.handoff`, `governance.handoff_negative`, `docs.round5_handoff`,
  `docs.round5_handoff_negative`, `governance.evaluation_protocol`, `governance.r6_repo_check_batch_parity`) pass in
  the Release suite, and the seventh batch test `governance.evaluation_protocol_negative` passes too.
- **SC-002**: 100% of parity cases (current tree plus every planted fixture) show identical exit codes and defect lines
  for old and new.
- **SC-003**: 0 names differ between the before and after `ctest -N` lists; 0 of the 4 replaced files remain in
  `git ls-files`.

## Assumptions

- The constants the old checks imported from other scripts (the real-validation sub-gate IDs of the ledger tool, the
  attribution patterns of the quality gate, the Round 4 and Round 5 owner check keys of the final reconciliation) get
  a verbatim copy in the subcommands, the same rule earlier batches used for shared data of not-yet-ported scripts.
- The engineering handoff documents keep naming the old `python -I scripts/...` resume commands: those commands are
  required text of the checks (verdicts must not change) and the documents are historical round records.
- Research-owned documents under docs/lab (outside docs/lab/engineering) that mention the old scripts are not edited;
  the references are reported to the lead.
