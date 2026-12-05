# Feature Specification: Release tools: gate evidence and the quality gate

**Feature Branch**: `feat/mg-858-release-tools-gate-quality`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-858 (R6-283) Release tools: gate evidence and the quality gate. Why: theme T34
(Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents
using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: unchanged verdicts in C++. Acceptance:
every listed CTest name still exists and passes on main, each negative test still fails on its planted defect, the
parity record shows identical verdicts for all 2 ported scripts, `git ls-files` no longer lists them or their
harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass. Failure that must be detectable: a
verdict differs."

## Context

The owner asked (2026-12-04) that repository tooling be portable C++ with CMake and CTest; Python stays only for
experiments. MG-836 (R6-260) created the `mg_repo_check` program that hosts repository checks as subcommands and starts
no process itself; CMake script drivers start programs (git, ctest, the probe) and hand their output to it. This batch
moves the two release tools into it:

| Old script | New subcommand | CTest names (unchanged) |
|---|---|---|
| gate evidence checker (MG-570): recorded gate manifests, `ctest -N` lists, hosted CI | `gate-evidence` | `governance.gate_evidence`, `governance.gate_evidence_negative` |
| quality release gate (MG-291): run, check, scan | `quality-gate` | `governance.quality_gate`, `governance.quality_gate_negative` |

The Python negative harness of the quality gate (the unittest module behind `governance.quality_gate_negative`) is
folded in: its tampered-report and planted scan cases become planted cases of the C++ subcommand under the same test
name. The gate evidence checker had no separate harness; its own `--self-test` planted cases move with it.

The parts of the old tools that start programs (git history lookups, the `git archive` plus configure plus `ctest -N`
list export, the hosted CI query through `gh`, the ctest run that records the quality gate's test run, the quality
probe) move into CMake script drivers that call `mg_repo_check` with the captured output, so the commands people type
stay one line each.

## Clarifications

### Session 2026-12-05

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recorded gate evidence gets the same verdict in C++ (Priority: P1)

The lead (or an agent) runs the Release test suite; `governance.gate_evidence` checks the latest recorded batch gate
manifest referenced by a passing ledger record, and `governance.gate_evidence_negative` runs the planted defects, both
through `mg_repo_check gate-evidence`, with the same exit codes, `REFUSED ...`/`FLAKY ...` lines and pass lines as the
Python checker gave.

**Why this priority**: the batch gate records every feature from these manifests; a changed verdict would either block
recording or let an incomplete gate pass.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.gate_evidence"` passes (2 tests) and the
parity record shows equal verdicts on the current tree and every planted defect.

**Acceptance Scenarios**:

1. **Given** the current ledger and its latest recorded gate manifest, **When** `governance.gate_evidence` runs,
   **Then** it passes and prints `gate_evidence_check manifests: OK (1 manifest(s))`, as the Python checker did.
2. **Given** the 26 planted defects of the old self-test (dirty worktree, short or unknown commit, failed step, log
   hash mismatch, missing configure/core/release steps, core build on the wrong preset, missing or extra tests against
   the `ctest -N` list, list of another revision, summary count mismatch, skipped, not run and disabled tests, failed
   summary, failed twice, failed twice with a hidden summary, retry timeout, and the six hosted-CI defects), **When**
   `governance.gate_evidence_negative` runs, **Then** every defect is refused, the clean fixture is verified, a test
   that failed once and passed on the `--repeat until-pass:2` retry is accepted and listed as known-flaky, a
   verification without a list and without CI is refused, and the test prints
   `gate_evidence_check self-test: OK (27 planted defects detected, 1 flaky pass accepted)` (the old line counts the 26
   planted defects plus one, and stays unchanged).
3. **Given** a manifest whose step failed, **When** `gate-evidence manifests --manifest <path>` runs, **Then** it exits
   1 with one `REFUSED <reason>` line per finding, the same lines the Python checker printed for the same manifest.
4. **Given** an unreadable ledger, **When** `gate-evidence manifests` runs, **Then** it exits 2 with an `ERROR ledger
   unreadable` line.

### User Story 2 - The committed quality report gets the same verdict in C++ (Priority: P1)

`governance.quality_gate` validates the committed quality report (every criterion present, owner criteria never
passed, verdicts consistent, each criterion equal to a fresh recomputation from the recorded run plus the current
forbidden-wording and secret scans, the summary page matching the report) through `mg_repo_check quality-gate check`.

**Why this priority**: it is the release-quality gate; it must keep rejecting what it rejected and accepting what it
accepted.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.quality_gate$"` passes.

**Acceptance Scenarios**:

1. **Given** the committed report `docs/lab/engineering/release/quality-gate.json` and its summary page, **When**
   `governance.quality_gate` runs, **Then** it passes and prints `quality gate report: OK (technical ...; release:
   research preview; good-music claim: not permitted)`.
2. **Given** the tracked files and commit messages of the repository, **When** `quality-gate scan` runs, **Then** it
   prints the same hit lines (path:line plus a term number, never the term itself) and the same summary counts as
   the Python scan, and exits 0 on the current tree.

### User Story 3 - Every tampered report and planted scan input is still rejected (Priority: P1)

`governance.quality_gate_negative` runs the cases of the old Python harness as planted cases of the C++ subcommand.

**Why this priority**: the negative suite is what proves the gate can fail.

**Independent Test**: `ctest --preset windows-msvc-release -R "^governance\.quality_gate_negative$"` passes.

**Acceptance Scenarios**:

1. **Given** a copy of the committed report with one tamper each (owner criterion marked pass, automatic criterion
   T07 removed, owner criterion O4 removed, static result T10 edited, technical verdict flipped, release status
   overclaimed, good-music claim overclaimed, a failed test hidden behind a passing T01), **When** each copy is
   checked, **Then** the check exits 1 and prints the same rejection text as before (`H1: owner criterion status must
   be`, `T07: missing`, `O4: missing`, `T10: differs from a fresh recomputation`, `technical_gate: inconsistent`,
   `release_status: must be 'research preview'`, `good_music_claim: must be 'not permitted'`, `T01: status does not
   follow`).
2. **Given** a recorded run with `core.planner_inline_forms` removed and the build tree's registered test list,
   **When** the copy is checked with the build tree, **Then** it exits 1 with `stale: registered test
   core.planner_inline_forms is not in the recorded run`.
3. **Given** a scan folder with a forbidden term in upper case on line 2 of `a.md`, the second term on line 1 of
   `b.txt` and a clean `c.txt`, **When** `quality-gate scan --root <folder>` runs, **Then** it exits 1, names `a.md:2`
   and `b.txt:1`, never names `c.txt` and never prints the term.
4. **Given** a scan folder with a key-shaped string in `config.txt`, the credential-named key file and the same key
   marked as fake in `fixture.txt`, **When** the scan runs, **Then** it exits 1, names `config.txt:1` and the
   credential file name, never names `fixture.txt` and never prints the key.
5. **Given** the unmodified committed report, **When** it is checked as a copy, **Then** the check passes.
6. **Given** the repository's tracked files and commit messages, **When** the negative suite runs its repository scan
   case, **Then** the scan exits 0 (no forbidden wording, no secret).
7. **Given** all 13 cases above (1 committed copy, 8 tampers, 1 stale case, 2 planted scan folders, 1 repository
   scan), **When** `governance.quality_gate_negative` runs, **Then** it passes only if every case behaves as stated;
   without a build tree the stale case is reported as skipped, as the unittest harness did.

### User Story 4 - The scripts are gone and nothing is lost (Priority: P2)

**Why this priority**: the batch is only complete when the old tools are deleted with no lost test name and every
caller switched.

**Independent Test**: `git ls-files scripts/gate_evidence_check.py scripts/quality_gate.py
tests/scripts/test_quality_gate.py` prints nothing; `governance.r6_repo_check_batch_parity` passes.

**Acceptance Scenarios**:

1. **Given** the branch after the switch, **When** `ctest --preset windows-msvc-release -N` runs, **Then** it lists
   exactly the same test names as before the switch (the list diff is empty and recorded).
2. **Given** the parity record `tests/repo_check/parity/r6-283.json`, **When** `governance.r6_repo_check_batch_parity`
   runs, **Then** it passes: every new registration has a record, old and new verdicts are equal in every case, and
   no replaced file exists.
3. **Given** any other repository file that used the old scripts (docs, the reconciliation script that reused the
   forbidden-term fragments), **When** the branch is searched, **Then** no live caller of the deleted files remains
   (historical evidence and research-owned files excepted and listed in the report).

### Edge Cases

- A test log of a gate run with `--repeat until-pass:2`: a test whose counted line failed and whose uncounted retry
  line passed is a known-flaky pass (listed with `FLAKY`, not refused); failing twice, a retry timeout, Not Run or
  Disabled stays refused.
- A manifest whose source commit is not in this repository's history is refused; a short or non-hex commit is
  refused before any lookup.
- The quality scan skips files over 8 MiB and files with a NUL byte in the first 8 KiB; it never opens the
  credential-named key file for wording and never reads credential-named files for secrets.
- A key-shaped string on a line containing `fake` or `not-real` is not a hit; a private-key header counts only with
  key material on the next line.
- A scan root that is not the top of a git work tree is walked instead (build, out, .git, node_modules, __pycache__
  pruned at any depth), as before.
- The quality report check without a build tree skips the stale-test check and says so, as before.
- An unreadable or non-JSON gate manifest is a `REFUSED <path>: unreadable manifest (...)` finding (exit 1); an
  unreadable ledger, `ctest -N` list or CI JSON is an `ERROR ...` line with exit 2. An unreadable quality report or
  JUnit file is an `ERROR cannot read ...` line with exit 2.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check gate-evidence` MUST provide the `manifests` and `verify` modes and `--self-test` of the
  old checker with the same options (`--manifest`, `--latest`, `--root`, `--ctest-list`, `--ci-json`, `--ci-log`,
  `--out`), the same exit codes (0 verified, 1 refused, 2 unreadable input or a missing commit-lookup input; no new
  exit code or verdict category) and the same output lines (`manifest
  ...`, `FLAKY ...`, `REFUSED ...`, `gate_evidence_check manifests: OK (...)`, `gate_evidence_check verify: OK`).
- **FR-002**: The program-starting parts of the old checker MUST remain available as one-line commands through a
  CMake script driver: the commit lookups of `manifests`/`verify`, the `ctest-list` export (`git archive`, configure
  only, `ctest -N` per preset, temporary tree removed) and the read-only hosted CI query (`--ci`).
- **FR-003**: `mg_repo_check quality-gate` MUST provide `run`, `check` and `scan` with the same options (`--build-dir`
  via driver, `--config`, `--junit`, `--probe`/`--probe-program` via driver, `--jobs` via driver, `--file`, `--root`),
  exit codes (0 ok, 1 violations, 2 tool error; no new exit code or verdict category), criteria, report schema and rejection texts as the old gate.
- **FR-004**: The report written by `quality-gate run` and the summary page MUST be byte-identical in layout to the old
  output (JSON with one-space indent and non-ASCII kept, LF line ends); only the two evidence strings and the summary
  header that named the old script name the new command instead. The committed report and summary are updated for
  those three strings only, and `governance.quality_gate` keeps passing on them.
- **FR-005**: The forbidden terms and the key patterns MUST exist in the new sources only as fragments joined at run
  time; scan output MUST never contain a term or a key.
- **FR-006**: `governance.gate_evidence`, `governance.gate_evidence_negative`, `governance.quality_gate` and
  `governance.quality_gate_negative` MUST keep their names, pass expressions and (at least) their timeouts and run the
  new subcommand; every one of them joins the batch parity registrations.
- **FR-007**: Before deletion, old and new MUST be run on the current tree and on every planted case and both
  verdicts (exit code and defect lines) recorded in `.autonomy/evidence/MG-858/parity.md`, with a summary in
  `tests/repo_check/parity/r6-283.json`; the scripts and the harness are deleted in the commit that switches their
  registrations.
- **FR-008**: Every live caller of the deleted files MUST be switched in the same change (engineering docs,
  register entries, the reconciliation script that imported the forbidden-term fragments); research-owned files under
  docs/lab outside docs/lab/engineering are not edited and are listed in the report.
- **FR-009**: The new code and its CMake MUST be standard C++20, CMake and CTest only: no Windows-only headers or
  calls, no `cmd` or `powershell`, no Qt, no network, no download; `mg_repo_check` itself starts no process.
- **FR-010**: The feature MUST contact no provider and change no offline behaviour: every CTest run makes zero
  outbound connections and spends 0 USD. The only networked path of the old tool, the read-only hosted CI query
  through the owner's `gh` CLI, stays opt-in (an explicit `--ci` request of a person) and is never used by a test.

### Key Entities

- **Gate manifest**: the recorded steps of a native gate run (name, command, exit code, log path, log SHA-256),
  source commit and worktree state.
- **ctest -N list**: `revision: <sha>` plus one `[preset]` section of test names per test preset.
- **Quality report**: schema `midigenesis.quality_gate` version 1 with test run, probe counts, automatic and owner
  criteria, scan scope, verdicts, minimum human evidence and limitations.
- **Parity record**: per subcommand the tests, replaced files and the old/new verdict of each case.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of parity cases (current tree plus every planted case of both tools) show equal old and new exit
  codes and equal defect lines.
- **SC-002**: The Release test list has the same 1330 names before and after (empty diff).
- **SC-003**: The five tests `governance.gate_evidence`, `governance.gate_evidence_negative`,
  `governance.quality_gate`, `governance.quality_gate_negative` and `governance.r6_repo_check_batch_parity` pass in
  the Release preset.
- **SC-004**: 0 tracked files remain among the two scripts and the harness; 0 live callers remain.
- **SC-005**: `governance.quality_gate` plus `governance.quality_gate_negative` finish in less time than the Python
  versions did (recorded in parity.md as informational, not a gate).

## Assumptions

- Commit lookups use the local git history only; the hosted CI query stays opt-in and read-only, as before.
- The batch gate pipeline (`scripts/run-gates.ps1`, `cmake/gate.cmake`) never called the two tools; it keeps producing
  the same manifests unchanged.
- The parity record format is the one of earlier batches (exit, defect count, digest of the sorted defect lines).
- Predecessors R6-260 (mg_repo_check), R6-249 and R6-250 are merged on main.
