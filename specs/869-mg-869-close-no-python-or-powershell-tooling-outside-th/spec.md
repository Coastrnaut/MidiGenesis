# Feature Specification: Close: no Python or PowerShell tooling outside the allowed places, docs switched, wrappers removed

**Feature Branch**: `feat/mg-869-close-python-tooling`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-869 (R6-293) Close: no Python or PowerShell tooling outside the allowed places, docs
switched, wrappers removed. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no
claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: the
repository's tooling is C++ and CMake, and a test keeps it so. Acceptance: a planted scripts/new_check.py and a planted
tests/foo/bar.ps1 fail the guard; the current tree passes; CLAUDE.md, CONTRIBUTING.md and the guides name no deleted
script (docs checks pass); tests named here pass. Failure that must be detectable: a new Python or PowerShell tool
lands outside the allowed places unnoticed."

## Context

Round 6 features MG-836..MG-868 moved the repository's Python and PowerShell tooling into the portable C++ programs
`mg_ledger` and `mg_repo_check` and into CMake scripts (`cmake --workflow --preset gate`, `cmake -P cmake/gate.cmake`,
`cmake -P cmake/agent_slot.cmake`). This feature closes that work: it adds a guard that keeps new Python and
PowerShell tooling out of the repository, removes the old wrappers whose successors exist, and switches the
documentation to the successor commands.

**Divergence 1 (owner decision 2026-12-05, "Yes, do it now")**: MG-869 is pulled forward ahead of its plan
predecessor MG-866, which still waits on 12 product features. The guard therefore carries temporary entries, each with
the reason "pending MG-866", for the folders MG-866 will port: `tests/r6/claims_docs/`, `tests/r6/hardening/`,
`tests/r6/holdout_sealed/`, `tests/r6/fixture_manifest/`, `tests/r6/style_bands/`, `tests/r6/critique/stored/` and
`tests/cli/studio/core/studio_cli_check.py`. MG-866 deletes those entries when it lands.

**Divergence 2 (lead split under cycle-time rule 7, 2026-12-05)**: the full close was estimated at 8-9 hours. It is
split into this feature (reduced MG-869) and two lead-proposed follow-ups that get MG ids in the daily amendment
window (no ledger entry is created here):

- **MG-869 (this feature)**: the guard and its self-test; deletion of `scripts/run-gates.ps1`, `scripts/preflight.ps1`,
  `scripts/check-repro.ps1`, `scripts/agent_slot.ps1`, `scripts/workspace_adr_check.py` (ported to `mg_repo_check
  workspace-adr` under its two test names with a parity record), `scripts/source_register.py`,
  `scripts/register_layout_measure.py` and `scripts/repo_files.py` (from `scripts/`); retirement of
  `governance.run_gates_worktree` with its last verdict recorded; the pre-merge default of `cmake -P
  cmake/agent_slot.cmake` switched to `mg_ledger premerge`; `scripts/README.md`; documentation switched.
- **MG-869b (follow-up)**: `scripts/ledger.py`, `scripts/feature_evidence.py`, `scripts/speckit_feature.py`,
  `scripts/round6_bootstrap.py`, `scripts/baseline_check.py`, `scripts/premerge_check.py` and the differential tests
  and Python harnesses that run them.
- **MG-869c (follow-up)**: port the remaining Python test harnesses under `tests/scripts/` and `tests/r6/process/` to
  C++ and CMake (the owner's C++-first rule: port, not allowlist).

The files left to the follow-ups carry temporary guard entries "pending MG-869b" or "pending MG-869c (port)".

**Divergence 3 (owner request 2026-12-05, scope addition)**: the owner asked to "move the daw and hyperv scripts from
the scripts folder into the lab folder". `scripts/daw/ableton/MidiGenesisCheck/__init__.py`,
`scripts/daw/reaper_import_check.lua` and `scripts/owner/hyperv-clean-vm.ps1` move with `git mv` to
`docs/lab/engineering/owner-tools/` (engineering-owned; `daw/ableton/MidiGenesisCheck/`, `daw/reaper_import_check.lua`,
`hyperv-clean-vm.ps1`), so `scripts/daw/` and `scripts/owner/` disappear. Every live caller is switched (the owner
CMake scripts, the `owner-scripts`, `release-docs`, `tooling-portable` and `daw-reports` checks and their self-tests,
the packaging table, the owner validation guide); frozen records (final reconciliation, generated reports, ledger
notes, parity "was" lines, earlier evidence) keep the old paths.

**Allowed places** (permanent, each with its reason): `docs/lab/**` (research and experiments), `.specify/**`
(vendored Spec Kit), `.autonomy/evidence/**` (frozen evidence measurements), `scripts/r6/**` and the `tests/r6`
folders that test it (`tests/r6/runner/`, `tests/r6/corpus/`, `tests/r6/paper/`; the Round 6 experiment and
paper-evidence pipeline, owner's experiments exception), `docs/lab/engineering/owner-tools/daw/ableton/**` (Ableton Live runs
it; named before `docs/lab/**` so it keeps its reason), `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1` (Hyper-V has no portable
interface), and `specs/rp-*/**` (research-owned Spec Kit
features, never run by the build or CTest).

A **Python or PowerShell file** is a tracked file whose name ends, in any letter case, in `.py`, `.pyw`, `.ps1`,
`.psm1` or `.psd1`.

The **deleted scripts** of this feature are the eight `scripts/` files listed for MG-869 above. The **guarded docs**
are `CLAUDE.md`, `CONTRIBUTING.md`, `README.md` and the Markdown files under `docs/guides/`, `docs/process/` and
`docs/architecture/`.

## Clarifications

### Session 2026-12-05

- Q: Is Round 6 experiment code affected? → A: No: scripts/r6/** stays Python under the owner's experiments exception.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new Python or PowerShell tool outside the allowed places fails the guard (Priority: P1)

A developer or agent adds a new Python check under `scripts/` or a PowerShell file under `tests/`. The batch gate runs
`governance.r6_no_python_tooling`, which fails and names the file.

**Why this priority**: this is the failure the feature exists to detect.

**Independent Test**: planted cases of `governance.r6_no_python_tooling_selftest` on temporary trees.

**Acceptance Scenarios**:

1. **Given** a tree with a planted `scripts/new_check.py`, **When** the guard runs, **Then** it exits 1 with a
   `DEFECT scripts/new_check.py:1 [not-allowed]` line.
2. **Given** a tree with a planted `tests/foo/bar.ps1`, **When** the guard runs, **Then** it exits 1 with a
   `DEFECT tests/foo/bar.ps1:1 [not-allowed]` line.
3. **Given** a planted `tools/x/Run.PS1` or `tests/x/helper.psm1` (other letter case or PowerShell extension), **When**
   the guard runs, **Then** it exits 1.
4. **Given** a planted new file next to a temporary file entry (for example `scripts/ledger2.py` while
   `scripts/ledger.py` is "pending MG-869b"), **When** the guard runs, **Then** it exits 1: file entries never cover
   their neighbours.

---

### User Story 2 - The current tree and the allowed places pass (Priority: P1)

The gate runs the guard on the current repository; it passes and lists every allowed and pending place with its
reason, so the remaining Python is visible.

**Why this priority**: a guard that fails on the current tree would be switched off.

**Independent Test**: `governance.r6_no_python_tooling` on the repository; planted allowed cases of the self-test.

**Acceptance Scenarios**:

1. **Given** the current repository tree, **When** `governance.r6_no_python_tooling` runs, **Then** it exits 0 and
   prints `no python tooling: OK` with the number of Python and PowerShell files, how many are allowed permanently and
   how many are pending a follow-up.
2. **Given** planted files in each permanent allowed place (for example `docs/lab/x/tool.py`, `scripts/r6/x.py`,
   `.specify/scripts/python/x.py`, `docs/lab/engineering/owner-tools/daw/ableton/x/__init__.py`, `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1`), **When**
   the guard runs, **Then** it exits 0 and prints one `ALLOWED` line per place with its reason.
3. **Given** a planted file inside a temporary entry (for example `tests/r6/hardening/x.py`), **When** the guard runs,
   **Then** it exits 0 and prints a `PENDING MG-866` line for that entry.
4. **Given** a temporary entry with no remaining file, **When** the guard runs, **Then** it exits 0 and prints a
   `RESOLVED` line for it (the successor then deletes the entry).
5. **Given** the permanent file entry `docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1` whose file is gone, **When** the guard runs,
   **Then** it exits 1 with `stale allowlist entry` (permanent entries stay as small as the tree needs).

---

### User Story 3 - The documentation names the successors, not the deleted scripts (Priority: P1)

A person or agent reading `CLAUDE.md`, `CONTRIBUTING.md`, `README.md` or a guide finds `cmake --workflow --preset gate`
(or `cmake -P cmake/gate.cmake`), `cmake -P cmake/agent_slot.cmake` and `mg_ledger`, never a deleted script.
`scripts/README.md` says what is left in `scripts/` and why.

**Why this priority**: a guide that names a deleted script sends the reader to a command that no longer exists.

**Independent Test**: the docs rule of the guard on the repository and on planted guarded docs.

**Acceptance Scenarios**:

1. **Given** the current tree, **When** the guard runs, **Then** no guarded doc names a deleted script and it passes.
2. **Given** a planted `docs/guides/x.md` (or `CLAUDE.md`) line naming `scripts/run-gates.ps1` or `agent_slot.ps1`,
   **When** the guard runs, **Then** it exits 1 with `DEFECT docs/guides/x.md:<line> [deleted-script-in-docs]`.
3. **Given** a planted `scripts/README.md` that is missing, **When** the guard runs, **Then** it exits 1 with
   `scripts/README.md missing`; **Given** a `scripts/README.md` that does not name a Python or PowerShell file left in
   `scripts/`, **Then** it exits 1 naming that file.

---

### User Story 4 - The workspace ADR check keeps its names and verdicts in C++ (Priority: P2)

The Round 3 workspace ADR check runs as `mg_repo_check workspace-adr` under the unchanged CTest names
`governance.workspace_adr` and `governance.workspace_adr_negative`, with the same output lines and exit codes as the
Python script it replaces.

**Why this priority**: the old script is one of the deleted wrappers with a live CTest; its names and verdicts must
survive.

**Independent Test**: the two CTest names, the subcommand's self-test and the parity record.

**Acceptance Scenarios**:

1. **Given** the committed ADR, **When** `governance.workspace_adr` runs, **Then** it exits 0 with the same
   `workspace_adr_check: OK (...)` line the Python script printed.
2. **Given** the negative fixture `tests/fixtures/workspace/adr_negative.md`, **When** `governance.workspace_adr_negative`
   runs, **Then** the check exits 1 with the same `ERROR ...` lines and `FAIL: <n> violation(s)` line as the Python
   script, and the test passes (WILL_FAIL).
3. **Given** a missing ADR file, **When** the check runs, **Then** it exits 2 with `ERROR cannot read input`.
4. **Given** the parity record, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every recorded case
   has equal old and new verdicts and the replaced script no longer exists.

---

### User Story 5 - Slots and gates run without the old wrappers (Priority: P2)

The lead prepares, checks and releases slots with `cmake -P cmake/agent_slot.cmake`, whose default pre-merge check is
`mg_ledger premerge`, and runs gates with `cmake --workflow --preset gate` or `cmake -P cmake/gate.cmake`; no Python is
needed for either.

**Why this priority**: the wrappers can only be deleted once their callers run without them.

**Independent Test**: `governance.r6_agent_slot_refusals` (default pre-merge case) and `governance.r6_premerge_freshness`.

**Acceptance Scenarios**:

1. **Given** a scratch slot with an unticked checklist item and no `PREMERGE_COMMAND`, **When** `ACTION=check` runs,
   **Then** the default `mg_ledger premerge` check exits 1 with `UNTICKED` and release is refused; once ticked, check
   and release pass.
2. **Given** no `mg_ledger` can be found and no `PREMERGE_COMMAND` is given, **When** a check or release runs, **Then**
   agent_slot stops with a message naming `mg_ledger` and how to build it or set `MG_LEDGER`, and the slot is unchanged.
3. **Given** the retired `governance.run_gates_worktree`, **When** the record is read, **Then** it names the test, its
   script, last verdict, exit code, output sha256, stored output, commit and script blob.

### Edge Cases

- The file list comes from the CTest driver (git file list); without it the tree is walked with the usual pruning.
- A Python file directly under an allowed folder's look-alike (for example `docs/labx/a.py` or `scripts/r6x.py`) is not
  allowed: folder entries match whole path components.
- `.pyc`, `.pyi`, `.txt` and `.md` files are not Python or PowerShell files.
- The docs rule matches script file names as whole words (`agent_slot.ps1` is a hit; `cmake/agent_slot.cmake` is not).
- The `## Research lead` section of `CLAUDE.md` is research-owned; it is scanned like the rest (a hit there is reported
  to research as a message, not edited by engineering).
- An unreadable guarded doc or an unreadable file list is an input error (exit 2), never silently skipped.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository check `no-python-tooling` (CTest `governance.r6_no_python_tooling`) MUST list every Python
  or PowerShell file of the tree and exit 1 with one `DEFECT <file>:1 [not-allowed] <text>` line per file that matches
  no allowlist entry; exit 0 otherwise. The existing mg_repo_check exit codes apply (0 OK, 1 defects, 2 input error); no
  new code is introduced.
- **FR-002**: The allowlist MUST be explicit in the check's source. Each entry is a folder (matching whole path
  components) or a single file, has a kind (permanent or temporary) and a reason; a temporary entry names its successor
  (`MG-866`, `MG-869b` or `MG-869c (port)`). Temporary entries for MG-869b and MG-869c are single files; the MG-866
  entries are the folders named in Context.
- **FR-003**: On success the check MUST print one `ALLOWED <entry> (<n> files): <reason>` line per permanent entry
  with files, one `PENDING <successor> <entry> (<n> files): <reason>` line per temporary entry with files, one
  `RESOLVED <entry>` line per temporary entry without files, then `no python tooling: OK (<total> files, <a> allowed,
  <p> pending)`.
- **FR-004**: A permanent single-file entry whose file does not exist MUST be a defect (`stale allowlist entry`).
- **FR-005**: The check MUST report a defect `[deleted-script-in-docs]` for every line of a guarded doc that names a
  deleted script of this feature by file name as a whole word, and a defect when `scripts/README.md` is missing or does
  not name, by its path, every Python or PowerShell file left directly in `scripts/` and every subfolder of `scripts/`
  that still holds one (for example `scripts/r6/`).
- **FR-006**: The self-test (CTest `governance.r6_no_python_tooling_selftest`) MUST plant the cases of User Stories 1-3
  and pass only when every case gives its expected verdict.
- **FR-007**: The subcommand `workspace-adr` MUST reproduce `scripts/workspace_adr_check.py` (options `--adr` and
  `--sources`, same output lines, exit codes 0/1/2) under the unchanged CTest names `governance.workspace_adr` and
  `governance.workspace_adr_negative`; its parity record MUST show equal verdicts on the current tree, the negative
  fixture and planted cases, and the Python script MUST be deleted in the same change.
- **FR-008**: `scripts/run-gates.ps1`, `scripts/preflight.ps1`, `scripts/check-repro.ps1`, `scripts/agent_slot.ps1`,
  `scripts/source_register.py`, `scripts/register_layout_measure.py` and `scripts/repo_files.py` MUST be removed from
  `scripts/`, with every caller outside `docs/lab/**` and `.autonomy/evidence/**` switched first (the one importer of
  `repo_files`, a harness pending MG-866, keeps a private copy in its own folder).
- **FR-009**: The default pre-merge command of `cmake -P cmake/agent_slot.cmake` MUST be `mg_ledger premerge`
  (found from the `MG_LEDGER` variable or environment variable, the Release build of the repository, or the PATH); it
  MUST stop with a message naming `mg_ledger` when none is found. `governance.r6_agent_slot_refusals` MUST run its
  default pre-merge case with `mg_ledger` (no Python).
- **FR-010**: `governance.run_gates_worktree` MUST be retired: run once on the feature's base before deletion; its
  name, script, verdict, exit code, output sha256, stored output path (under `.autonomy/evidence/MG-869/retired/`),
  commit and script blob recorded in `docs/lab/engineering/rounds/round6/retired-checks-mg869.md`; its registration and
  harness removed; and its name removed from the pre-split test-name snapshot as a deliberate removal.
- **FR-011**: `scripts/README.md` MUST say what is left in `scripts/` and why (each remaining file or folder, its
  allowlist reason or pending successor). `CLAUDE.md` (engineering sections only), `CONTRIBUTING.md` and the guides and
  process docs MUST name the successor commands; `CLAUDE.md` throughput rule 1 MUST say MG-869 was pulled forward by
  the owner on 2026-12-05 while MG-866 still waits on its product predecessors.
- **FR-012**: The checks MUST be standard C++20 inside `mg_repo_check` (Qt-free, offline with zero outbound
  connections, no provider contact, 0 USD, no process start, no writes to the repository, under 5 seconds on the repository), and the CMake changes MUST
  follow the portable rule (no `cmd`, `powershell`, Windows-only CMake commands).
- **FR-013**: The evidence `.autonomy/evidence/MG-869/allowlist.md` MUST record the guard's output on the merged tree,
  the allowlist with reasons, every file that is neither ported nor in a permanent place with its pending successor,
  and every `docs/lab` reference to a deleted script (for research); `.autonomy/evidence/MG-869/parity.md` MUST record
  the workspace ADR parity cases. Every evidence file names the command, its exit code, the sha256 of its log and the
  revision it ran on. Evidence carries no credentials and no user home paths.
- **FR-014** (Divergence 3, owner request 2026-12-05): the DAW and Hyper-V owner tools MUST live under
  `docs/lab/engineering/owner-tools/` (moved with history), `scripts/daw/` and `scripts/owner/` MUST be gone, a Python or
  PowerShell file planted in either former folder MUST fail the guard, and `cmake/owner/*.cmake`, the `owner-scripts`,
  `release-docs` and `tooling-portable` checks, the packaging table and the owner validation guide MUST name the new
  paths (their CTest checks and self-tests pass).

### Key Entities

- **Allowlist entry**: path (folder or file), kind (permanent or temporary), successor (temporary only), reason.
- **Deleted script**: a `scripts/` file removed by this feature, with its successor command.
- **Retired check record**: CTest name, script, verdict, exit code, output sha256, output path, commit, script blob.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the planted not-allowed cases (at least 4) fail the guard and 100% of the planted allowed cases
  pass, in the self-test.
- **SC-002**: The guard passes on the current tree, and every Python or PowerShell file outside a permanent place is
  listed under a named pending successor (0 unexplained files).
- **SC-003**: `scripts/` holds none of the eight files deleted by this feature, and the guarded docs name none of them
  (0 docs hits).
- **SC-004**: The workspace ADR parity record shows equal verdicts in 100% of its cases (at least 4 cases).
- **SC-005**: Both named tests (`governance.r6_no_python_tooling`, `governance.r6_no_python_tooling_selftest`) are
  listed by the test-count check (2 of 2) and pass, and the full Release suite passes after the final merge of main.
- **SC-006**: `scripts/` holds only `scripts/r6/`, `scripts/README.md` and the six MG-869b files; `git ls-files
  scripts/daw scripts/owner` lists nothing, and `governance.owner_scripts(_selftest)`, `governance.release_docs(_selftest)`
  and `governance.r6_tooling_portable(_selftest)` pass.

## Assumptions

- Lead decision (reversible): `scripts/premerge_check.py` moves to MG-869b although the lead's list put it here,
  because `scripts/ledger.py lint` (MG-869b) imports it for the frozen-part findings and the lint differentials
  (`governance.r6_ledger_cpp_lint_diff`, `governance.r6_ledger_lint`) run that path. Every other caller (agent_slot
  default, slot refusals, premerge freshness) is switched to `mg_ledger premerge` here; the differential
  `tests/r6/process/planted.cmake` becomes verdict-only in MG-869b together with the script.
- Lead decision (reversible): `scripts/repo_files.py` is moved, not deleted: its one importer
  (`tests/r6/holdout_sealed/check_holdout_sealed.py`, pending MG-866) gets a private copy in its own folder, covered by
  the MG-866 entry; MG-866 removes both.
- Lead decision (reversible): `scripts/register_layout_measure.py` has no callers and is deleted; git history keeps it
  (research did not ask to keep it in docs/lab).
- Lead decision (reversible): the retired-test record goes to a new page `retired-checks-mg869.md` because the MG-867
  record page and its check (`governance.r6_retired_checks_recorded`) are pinned to MG-867's 17 names.
- `specs/rp-*/` (research Spec Kit features) is a permanent allowed place: it is research-owned like docs/lab, and its
  one Python file (`specs/rp-158-round6-inventory/contracts/check_inventory.py`) runs in no build or CTest.
- Documentation under `docs/lab/**` outside `docs/lab/engineering/` is research-owned and not edited; its references to
  deleted scripts are listed in the evidence and the final report for research.
- `docs/lab/engineering/process/regression-and-ci.md` is engineering-owned and is switched with the guides.
