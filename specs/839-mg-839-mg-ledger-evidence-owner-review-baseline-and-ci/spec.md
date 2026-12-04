# Feature Specification: mg_ledger evidence, owner-review, baseline and CI evidence (MG-839, R6-263)

**Feature Branch**: `feat/mg-839-ledger-cpp-part3`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-839 (R6-263) mg_ledger evidence, owner-review, baseline and CI evidence. Why: theme T34 (Portable C++ tooling); informs paper reasons C20-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: Behaviour: the generated reports come from C++ and do not change. Acceptance scenarios: feature-evidence.md and owner-review.md written by mg_ledger are byte-identical to the Python output on the real ledger; the baseline and CI-evidence tests keep their names and verdicts; tests named here pass. Failure that must be detectable: A generated report differs by a byte, or a baseline test changes verdict. Any of these means not done."

## Background

After every ledger update the lead regenerates two pages from `.autonomy/ledger.json`: the feature evidence index
(docs/lab/engineering/reports/feature-evidence.md, today `python -I scripts/feature_evidence.py`) and the cumulative
owner review (docs/lab/engineering/rounds/round2/owner-review.md, today `python scripts/ledger.py owner-review
--write`). Two further governance checks read the ledger: the round-1 baseline integrity check and its reconciliation
report (today `scripts/baseline_check.py`, CTest `governance.baseline_integrity`, `governance.baseline_report`,
`governance.baseline_negative`), and the hosted CI run evidence recorder (today `scripts/ci_evidence.py`, CTest
`governance.ci_evidence`). The owner's scripts consolidation plan moves this tooling into the portable C++ program
`mg_ledger` (started by MG-837 with `validate`). This feature adds the report, baseline and CI evidence commands,
proves byte equality with the Python output with the MG-837 differential approach, moves the four CTest checks onto
`mg_ledger` under their existing names, and replaces the two Python test harnesses with CMake drivers and fixtures.
The Python report generators stay as the live, documented commands until the cutover feature R6-264 switches
CLAUDE.md and the callers.

## Clarifications

### Session 2026-12-04

- Q: Does ci-evidence call GitHub? → A: No: the owner's `gh` export is its input file; the tool is offline (FR-007, FR-010).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The evidence index and owner review come from C++ unchanged (Priority: P1)

The lead runs `mg_ledger evidence` and `mg_ledger owner-review --write` after a ledger update instead of the Python
commands. The pages they write are byte-identical to what the Python generators write for the same ledger, and their
`--check` modes give the same verdict (up to date or stale) with the same exit code.

**Why this priority**: these two pages are regenerated after every ledger update and checked by CTest and the
premerge tooling; a single differing byte would make every slot see a stale page.

**Independent Test**: `governance.r6_ledger_cpp_evidence_diff` (differential) and `governance.owner_review`
(check mode on the real repository).

**Acceptance Scenarios**:

1. **Given** a scratch copy of the real ledger, **When** the Python generators and `mg_ledger evidence` /
   `mg_ledger owner-review --write` each write their page for that copy into separate scratch files, **Then** the
   feature-evidence pages are byte-identical (equal SHA-256) and the owner-review pages are byte-identical.
2. **Given** each planted ledger variant (blocked and failed features with and without blockers, real-validation
   sub-gates pending and blocked with evidence given as objects and as strings, cited evidence files that are
   missing, notes with `|` characters, long notes that are truncated, divergence notes, decision notes that match
   only through letter case, Round 6 proposal notes, checks without a test pattern and with prefix patterns, a
   missing spec path, non-ASCII text, and a ledger without the `round4` block), **When** both tools write both pages,
   **Then** every pair of pages is byte-identical.
3. **Given** the real repository, **When** `mg_ledger owner-review --check` runs (CTest `governance.owner_review`),
   **Then** it prints `owner review up to date` and exits 0 exactly when `ledger.py owner-review --check` does; **Given**
   an owner-review page with one byte edited, **When** both check modes run against it, **Then** both exit 1 and print
   the same `STALE ...` line.
4. **Given** the real repository, **When** `mg_ledger evidence --check` and `feature_evidence.py --check` run, **Then**
   they return the same exit code and the same message.

### User Story 2 - Baseline integrity and report keep their verdicts (Priority: P1)

The gate runs `governance.baseline_integrity` and `governance.baseline_report` as before, now through `mg_ledger
baseline check` and `mg_ledger baseline report --check-stale`. Every planted change to the round-1 history that the
old harness detected is still detected, and the reconciliation report the C++ tool writes is byte-identical to the
Python one.

**Why this priority**: the round-1 history must stay immutable; a check that silently stops detecting a change would
hide tampering.

**Independent Test**: `governance.baseline_integrity`, `governance.baseline_report`, and the folded harness
`governance.baseline_negative`.

**Acceptance Scenarios**:

1. **Given** the real repository, **When** `mg_ledger baseline check` runs, **Then** it exits 0 and reports
   `136/136 historical records unchanged` with 0 missing and 0 mismatched evidence files, as the Python check does.
2. **Given** a scratch copy holding the ledger, the digest and every evidence file of MG-001..MG-136, with one planted
   change per case (changed state, changed check exit code, removed record, inserted duplicate record, one evidence
   byte altered, evidence truncated, evidence deleted, digest snapshot changed, digest value tampered), **When**
   `mg_ledger baseline check --no-git` runs, **Then** it exits 1 and prints the expected defect line (`HISTORY <id>`,
   `EVIDENCE-HASH`, `EVIDENCE-MISSING`, `DIGEST snapshot`), and the unmodified copy exits 0.
3. **Given** a scratch root, **When** `mg_ledger baseline report` writes the report and then `--check-stale` runs,
   **Then** the check exits 0; **Given** the report then edited, **When** `--check-stale` runs, **Then** it exits 1
   and prints `STALE ...`.
4. **Given** an existing digest, **When** `mg_ledger baseline freeze` runs without `--force`, **Then** it exits 2,
   prints `refusing to overwrite ...` and leaves the digest byte-identical.
5. **Given** a scratch copy of the real ledger and each planted variant, **When** both tools write the reconciliation
   report and its JSON summary, **Then** both files are byte-identical between the tools.

### User Story 3 - CI run evidence is recorded offline from the owner's export (Priority: P2)

The owner exports a hosted CI run with `gh run view <id> --json ...` into a file; `mg_ledger ci-evidence record
--run <id> --commit <sha> --from-json <file>` records it. Unfinished, unsuccessful or mismatched runs are refused with
the same `REFUSED` reasons and exit codes as before; malformed input exits 2. Without an input file the tool explains
how to export one and makes no network call.

**Why this priority**: used rarely (real CI validation), but the recorder must never fabricate evidence.

**Independent Test**: `governance.ci_evidence`.

**Acceptance Scenarios**:

1. **Given** a successful completed run export for the gated commit, **When** recorded, **Then** exit 0 and
   `ci-run-<id>.json` holds schema `midigenesis.ci-run-evidence`, the run id, head commit, conclusion `success`, one
   entry per job step and a 64-hex `raw_sha256`.
2. **Given** a run with status `in_progress`, **When** recorded, **Then** exit 1 and `REFUSED in_progress`.
3. **Given** a completed run with conclusion `failure` or `cancelled`, **When** recorded, **Then** exit 1 and
   `REFUSED not_success`.
4. **Given** a run whose head commit differs from `--commit`, **When** recorded, **Then** exit 1, `REFUSED
   commit_mismatch`, and no evidence file is written.
5. **Given** an input that is not valid JSON, or no `--from-json` at all, **When** recorded, **Then** exit 2 with an
   `ERROR` line and no network call.

### Edge Cases

- Report pages read back with CRLF line endings (a checkout with conversion) still count as up to date, as in Python.
- Text the console code page cannot show: print modes fail the same way as Python (exit 1, nothing printed).
- Non-ASCII and `|` characters in names, blockers, notes and scopes; notes longer than the truncation limit.
- Ledger fields of unexpected types: where Python would stop with an exception the C++ tool exits 1 with nothing on
  stdout and a reason on stderr.
- The baseline check's timing suffix (`0.22s`) differs between runs; verdict comparison ignores it.
- Duplicate ids in the historical range: the baseline check reports them (`HISTORY <id> duplicated`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_ledger evidence [--check|--stdout] [--out FILE]` MUST render the feature evidence index from the
  ledger exactly as `scripts/feature_evidence.py` renders it, write it to
  docs/lab/engineering/reports/feature-evidence.md (or FILE) with UTF-8 and LF line endings, and in `--check` mode
  exit 1 with the same message when the page differs.
- **FR-002**: `mg_ledger owner-review [--write|--check] [--out FILE]` MUST render the owner review exactly as
  `ledger.py owner-review` does, print it by default, write it to docs/lab/engineering/rounds/round2/owner-review.md
  (or FILE) with UTF-8 and LF line endings with `--write`, and in `--check` mode print `owner review up to date` (exit 0) or the same `STALE` line
  (exit 1).
- **FR-003**: `mg_ledger baseline check [--root DIR] [--no-git]` MUST apply every rule of `baseline_check.py check`
  (digest schema and record set, digest snapshot versus the plan baseline, historical order and duplicates, record
  digests with the changed field names when the snapshot is readable, evidence existence and SHA-256) and print the
  same defect lines and summary line, exit 0 when clean, 1 on any problem and 2 when the ledger or digest cannot be
  read.
- **FR-004**: `mg_ledger baseline report [--root DIR] [--check-stale]` MUST write the reconciliation report and its
  JSON summary byte-identical to `baseline_check.py report`, and `--check-stale` MUST give the same verdict and
  message.
- **FR-005**: `mg_ledger baseline freeze [--snapshot REV] [--force] [--root DIR]` MUST refuse to overwrite an existing
  digest without `--force` (exit 2) and otherwise write the digest as `baseline_check.py freeze` does.
- **FR-006**: `mg_ledger ci-evidence record --run ID --commit SHA --from-json FILE [--out DIR]` MUST apply the same
  refusal rules, messages and exit codes as `ci_evidence.py record` and write the same evidence fields; the field
  `recorded_by` names `mg_ledger ci-evidence`.
- **FR-007**: `mg_ledger` MUST NOT start `gh` or any network client; without `--from-json`, `ci-evidence record` MUST
  exit 2 with an `ERROR` line that tells the owner how to export the run.
- **FR-008**: CTest `governance.owner_review`, `governance.baseline_integrity`, `governance.baseline_report`,
  `governance.ci_evidence` and `governance.baseline_negative` MUST keep their names and run `mg_ledger` (directly or
  through a CMake script driver with fixture files); no Python harness remains for them. A new test
  `governance.r6_ledger_cpp_evidence_diff` MUST compare both report pages and the baseline report between the Python
  generators and `mg_ledger` on the real ledger and the planted variants. The list of CTest names MUST be unchanged
  apart from that added test (diff recorded).
- **FR-009**: Before a Python file is deleted, its replacement MUST be run beside it on the current tree and on every
  planted negative fixture, with both verdicts (exit code and defect lines) recorded in
  `.autonomy/evidence/MG-839/parity.md`; the file is deleted in the same commit that switches its CTest registration.
  Python files that other live tools still call stay until the cutover feature.
- **FR-010**: The feature MUST be offline (zero outbound connections, no download, 0 USD), keep `mg_core` Qt-free,
  change no product source under src/, write neither the live ledger nor the real generated pages in its tests, and
  use standard C++20, CMake and CTest only (no `windows.h`, COM, .NET, Win32 calls, `cmd` or `powershell`).
- **FR-011**: The differential evidence MUST be written to `.autonomy/evidence/MG-839/ledger-diff.md` and hold only
  case names, exit codes, verdicts and SHA-256 hashes (no credentials, no ledger content).

### Key Entities

- **Feature evidence index**: Markdown page generated from the ledger: summary counts, per-round table, one row per
  feature.
- **Owner review**: Markdown page of blocked features, open real-validation sub-gates and recorded decisions.
- **Baseline digest and reconciliation report**: frozen SHA-256 of each round-1 record; Markdown and JSON report of
  the historical state.
- **CI run export / CI run evidence**: the owner's `gh` JSON export and the evidence record derived from it.
- **Planted variant**: a fixture that applies one change to a scratch copy of the ledger or evidence tree.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the real ledger and every planted variant (at least 10), 100% of generated page pairs
  (feature evidence, owner review, baseline report, baseline JSON) are byte-identical between Python and C++.
- **SC-002**: 100% of the baseline and CI evidence negative cases (at least 13 baseline, 6 CI) give the same exit code
  and defect line with the C++ tool as with the Python tool, recorded in parity.md.
- **SC-003**: The five existing test names keep passing; the CTest name list differs only by the one added test.
- **SC-004**: 0 outbound connections, 0 Windows-only headers or calls and 0 `cmd`/`powershell` invocations in the new
  code and CMake.

## Assumptions

- The Python generators are the reference; where their output depends on the platform (backslashes in printed paths,
  the console code page, CRLF translation of files written in text mode) the C++ tool follows the same platform rule.
- `feature_evidence.py`, `ledger.py` and `baseline_check.py` stay in the tree: CLAUDE.md, tests and live tools
  (`generated_files.py`, `round3_migration_check.py`, `final_reconcile.py`) still call them until R6-264.
  `ci_evidence.py` has no other caller and is deleted after parity.
- Python 3 is available to CTest for the differential test; the switched checks themselves no longer need Python.
- MG-838 edits tools/ledger in parallel; this feature keeps its code in separate source files.
