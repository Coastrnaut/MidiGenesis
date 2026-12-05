# Feature Specification: Checks batch: UX glossary, trust language, task analysis, journeys and task success

**Feature Branch**: `feat/mg-846-checks-ux-glossary`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-846 (R6-270) Checks batch: UX glossary, trust language, task analysis, journeys and
task success. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim
reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: unchanged
verdicts in C++. Failure that must be detectable: a verdict differs."

## Context

The owner asked (2026-12-04) that repository checks move from Python to the portable C++ check program
`mg_repo_check` (MG-836), one subcommand per check, under unchanged CTest names. This batch ports five Round 3 UX and
usability checks and the Python harnesses that drive them:

| Python check (deleted) | Subcommand | CTest names (unchanged) | Python harness folded in |
|---|---|---|---|
| `scripts/ux_glossary_check.py` | `ux-glossary` | `ux.glossary`, `ux.glossary_negative` | `tests/scripts/test_ux_glossary_check.py` |
| `scripts/ux_trust_check.py` (`check`, `render`) | `ux-trust` (`check`, `render`) | `ux.trust_language`, `ux.trust_language_negative` | `tests/scripts/test_ux_trust_check.py` |
| `scripts/task_analysis_check.py` | `task-analysis` | `ux.task_analysis`, `ux.task_analysis_negative` | `tests/scripts/test_task_analysis_check.py` |
| `scripts/keyboard_journey_check.py` (and its `--self-test`) | `keyboard-journey` | `governance.keyboard_journey`, `governance.keyboard_journey_negative` | none (self-test inside the script) |
| `scripts/task_success_check.py` (and its `--selftest DIR`) | `task-success` | `usability.task_success_checker`, `usability.task_success_record`, `usability.new_user_record`, `usability.professional_record`, `usability.guided_record`, `usability.collaborative_record`, `usability.autonomous_record`, `usability.round4_journeys_record`; checker step of the `usability.task_success_smoke` driver | none |

The named tests of this feature are `ux.glossary`, `ux.trust_language`, `ux.task_analysis`,
`governance.keyboard_journey`, `governance.keyboard_journey_negative`, `usability.autonomous_record`,
`usability.collaborative_record` and `governance.r6_repo_check_batch_parity`; every other name in the table above must
also keep existing and passing.

## Clarifications

### Session 2026-12-04

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The ported checks give the same verdicts under the same names (Priority: P1)

A developer, agent or experiment runner runs the Release test suite and the five UX and usability checks run as
`mg_repo_check` subcommands under their old CTest names, passing on the current tree exactly as the Python checks did.

**Why this priority**: it is the purpose of the batch: the checks move to portable C++ without losing a test name or
changing a verdict.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(ux\.glossary|ux\.trust_language|ux\.task_analysis|governance\.keyboard_journey|usability\.autonomous_record|usability\.collaborative_record)$"`
passes and the parity record shows equal verdicts.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** `ux.glossary` runs, **Then** it exits 0 and prints
   `glossary: 17/17 terms, <n> workflows, <n> files scanned, 0 defects`, the same summary line as the Python check.
2. **Given** the current tree, **When** `ux.trust_language` runs, **Then** it exits 0 and prints
   `trust language: <n> labels, <n> messages, 0 defects`; **Given** `mg_repo_check ux-trust render`, **Then** the
   generated section of trust-language.md is rewritten byte-identically to what the Python `render` wrote.
3. **Given** the current tree, **When** `ux.task_analysis` runs, **Then** it exits 0 and prints
   `OK: 6 journeys, <n> steps, <n> failure points, all references resolve to the MG-302 inventory`.
4. **Given** the current tree, **When** `governance.keyboard_journey` runs, **Then** it exits 0 and prints
   `keyboard_journey_check: OK (<n> steps, <n> register rows, <n> owner checks)`.
5. **Given** the recorded MG-557 and MG-556 reports, **When** `usability.autonomous_record` and
   `usability.collaborative_record` run, **Then** each prints `task_success_check: OK journeys=1 runs=3` and exits 0;
   the other six `usability.*_record`/checker tests pass with their previous pass expressions.
6. **Given** any input the Python check refused, **When** the subcommand runs on it, **Then** it exits with the same
   code (0 clean, 1 defects, 2 unreadable input; `task-success` reports unreadable or failing reports as 1 like the
   Python check) and prints the same defect lines.

---

### User Story 2 - Every planted defect is still detected (Priority: P1)

A maintainer relies on the negative tests: each planted defect class of the former Python harnesses and self-tests is
still planted and still refused, now inside the C++ self-test of the subcommand.

**Why this priority**: a port that passes the clean tree but misses defects would silently weaken the guard.

**Independent Test**: `ctest --preset windows-msvc-release -R "^(ux\.glossary_negative|ux\.trust_language_negative|ux\.task_analysis_negative|governance\.keyboard_journey_negative|usability\.task_success_checker)$"`.

**Acceptance Scenarios**:

1. **Given** a temporary copy of the Round 3 UX documents with one planted defect (a missing term, a missing field, a
   too-long definition, an avoided word in a definition, label table, quoted label, discovery path or workflow, an
   unknown related term, a mapping row without a glossary label, a relationship section missing terms, an unknown
   bold term, fewer than six workflows), **When** `ux.glossary_negative` runs, **Then** each plant is refused with
   exit 1 and its named `ERROR` line; the unmodified copy and the exempt `Today:` line and code span pass; a missing
   glossary exits 2.
2. **Given** a temporary copy with one planted message defect (missing part, zero or four actions, an action without
   a verb, a saved, done, listening, cost, free, deletion, local-privacy or offline-contact claim the declared state
   does not justify, blame, an automatic-resend promise, an avoided glossary word, a missing required message or
   label, key-shaped text or an e-mail address, a user-profile path, a stale rendered section), **When**
   `ux.trust_language_negative` runs, **Then** each plant is refused with exit 1 and its named `ERROR` line; a
   negated "not saved" and a "will not retry automatically" pass.
3. **Given** a mutated task-analysis document (unknown reference, step without reference, non-consecutive step ids,
   a diagram missing a node or with an extra node, a summary mismatch, an invalid who or method value, an out-of-range
   "addressed by" feature, a missing journey, an inconsistent verdict, no novice-affecting failure), **When**
   `ux.task_analysis_negative` runs, **Then** each mutation exits 1 with its named error and the committed document
   passes.
4. **Given** the 16 planted keyboard-journey defects of the former self-test, **When**
   `governance.keyboard_journey_negative` runs, **Then** every plant is detected, the unmodified document passes and
   the output contains `self-test: OK`.
5. **Given** the committed task-success fixtures, **When** `usability.task_success_checker` runs, **Then** the valid
   report is accepted twice (with required journeys and as a record), each of the 12 defective fixtures is refused,
   and the output is `task_success_check: selftest OK cases=14`.

---

### User Story 3 - Parity is recorded and the Python files are gone (Priority: P2)

The lead merging the batch can verify from committed records that nothing changed except the language.

**Why this priority**: it turns the porting promise into evidence and a standing check.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.r6_repo_check_batch_parity$"` and
`git ls-files` on the five scripts and three harnesses.

**Acceptance Scenarios**:

1. **Given** the parity record of this batch, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   test registered for the five subcommands has a record entry with equal old and new verdicts on the current tree
   and on every planted case, and it prints `batch parity: OK`.
2. **Given** the switch commit, **When** `git ls-files` lists `scripts/` and `tests/scripts/`, **Then** none of the five
   Python checks or the three Python harnesses is listed, and no remaining CTest registration, CMake driver or
   generated-section note invokes them.
3. **Given** the test list before and after the switch, **When** `ctest --preset windows-msvc-release -N` is compared,
   **Then** the list of test names is identical (the diff is recorded and empty).
4. **Given** a verdict that differs between the old and the new check on any case, **When** the parity record is
   written, **Then** the case shows unequal verdicts and `governance.r6_repo_check_batch_parity` fails (the feature is
   not done).

### Edge Cases

- A Python check was imported by another script (`scripts/ux_baseline.py` imports `task_analysis_check.py`): the file
  can only be deleted once no live caller remains (the MG-845 batch removes `ux_baseline.py`).
- Input documents that cannot be read: exit 2 (glossary, trust language, task analysis, keyboard journey) or a
  `task_success_check: FAIL ...` line with exit 1 (task success), as before.
- Generated-section text naming the old command (trust-language.md, keyboard-journey.md, glossary.md and
  task-analysis.md prose): updated to name the C++ subcommand; for trust-language.md the rendered section is
  regenerated by the new `render` and the check compares against it. Parity on the current tree is taken before the
  note changes (both checks render the Python note); after the switch the current-tree run of the new check is
  recorded again in parity.md.
- Non-ASCII text: the inputs are ASCII today; word-boundary rules for non-ASCII letters may differ from Python's
  Unicode rules and are listed as a known limitation.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check` MUST offer the subcommands `ux-glossary`, `ux-trust` (`check` and `render`),
  `task-analysis` (`--doc PATH`, `--inventory PATH`), `keyboard-journey` and `task-success`
  (`REPORT [--require ids] [--record] [--require-acceptance spec]` and `--selftest DIR`), with the same options the
  tests pass.
- **FR-002**: Each subcommand MUST print the same defect lines, the same summary line and exit with the same code as the
  Python check it replaces, for the current tree and for every planted case.
- **FR-003**: The CTest names in the Context table MUST keep existing with the same pass expressions; registrations run
  the subcommand through `mg_add_repo_check` (the smoke driver calls the subcommand in place of the Python checker).
- **FR-004**: Each former Python harness or self-test MUST be folded into the `--self-test` of its subcommand (or the
  `--selftest DIR` fixture mode for task success), planting the same defects on temporary copies; no harness stays in
  Python.
- **FR-005**: Before deletion, each replacement MUST be run beside the Python original on the current tree and on every
  planted negative case, and both verdicts (exit code and defect lines) MUST be recorded in
  `.autonomy/evidence/MG-846/parity.md` and summarised in `tests/repo_check/parity/r6-270.json`.
- **FR-006**: Each Python file MUST be deleted in the same commit that switches its CTest registration; `ctest -N`
  names before and after MUST be identical and the diff recorded in `.autonomy/evidence/MG-846/`.
  `scripts/task_analysis_check.py` is imported by `scripts/ux_baseline.py` until the MG-845 batch removes that
  importer, so its switch and its deletion happen together in one commit made after main contains MG-845.
- **FR-007**: The new code and its CMake MUST be portable standard C++20 plus CMake/CTest only: no Windows-only headers
  or calls, no `cmd` or `powershell`, no process start, Qt-free, offline, no download.
- **FR-008**: Committed evidence MUST contain no user home paths, credentials or e-mail addresses.
- **FR-009**: The evidence MUST include `.autonomy/evidence/MG-846/parity.md`, `ctest-names-before.txt`,
  `ctest-names-after.txt`, `ctest-names.diff`, `ls-files.txt` (the `git ls-files` check of the eight deleted files) and
  the named-test and full-suite logs, each with command, exit code, log sha256 and revision in `summary.md`.

### Key Entities

- **Parity record**: per subcommand, the replaced files, the tests and one case per run (current tree and each planted
  case) with old and new exit code, defect count and a digest of the sorted defect lines.
- **Planted case**: a temporary copy of the checked documents with exactly one defect introduced.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 8 of 8 named tests pass in the Release suite, and all 17 tests in the Context table pass.
- **SC-002**: 100% of parity cases (current tree plus every planted case of the five checks) show identical exit codes
  and defect lines; 0 differing verdicts.
- **SC-003**: 0 of the 5 Python checks and 0 of the 3 Python harnesses remain tracked.
- **SC-004**: The `ctest -N` name list diff before/after is empty (0 names added or lost).
- **SC-005**: The full Release suite passes after the final merge of main.

## Assumptions

- The MG-836 framework (subcommand registration, `mg_add_repo_check`, batch parity) is merged and is the only place
  checks are added.
- `scripts/task_analysis_check.py` is deleted only after the MG-845 batch (which removes its importer
  `scripts/ux_baseline.py`) is on main; until then it would stay as a library (reversible lead decision).
- Python verdicts are taken on the current tree with `python -I`; planted cases are generated in a folder under the
  slot (`out/`), never in a user home folder.
