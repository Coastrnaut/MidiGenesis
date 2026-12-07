# Feature Specification: `mg_evidence registry`, `selfcheck` and `transcript verify`

**Feature Branch**: `feat/mg-906-909-evidence-core` (spec directory `908-mg-908-mg-evidence-registry`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-908, Round 7 group G1, amendment `round7pre1206`. Predecessor MG-906. Ports of
scripts/experiments/evidence.py `check`, `registry --write`, the dependency `order` and the reuse keys (MG-786), the
pipeline self-check `selfcheck` (MG-790: preflight entry_hashes, fixture_manifest, evidence_build, outbound_probe;
postflight results_complete, attempt_logs, deviations_listed, outputs_declared) and the operator transcript `op verify`
of scripts/experiments/studio.py (MG-737: hash chain, canonical text, record schema, head file; version 0 structure
check) plus its secret-like argument rule. Acceptance rows of docs/lab/paper/v2/equivalence-checklist.md section 5:
O1 (registry order and reuse keys), O4 (transcript verify, tampered copies, secret-argument refusal), O6 (selfcheck),
on mock or dry-run development and synthetic inputs only (5.1), with condition 9 (real-shaped inputs). The Python
stays the oracle until R (MG-962..965) removes it; this feature adds no caller switch.

## Clarifications

### Session 2026-12-07

Autonomous run: each question resolved with the documented default (lead rule "never ask"); nothing asked.

- Q: How do the tests run the Python oracle? → A: A short oracle script beside the tests
  (tests/evidence/registry/oracle.py, `python -I`) imports evidence.py and studio.py and prints their results as
  canonical JSON; the CMake test compares those bytes with mg_evidence's `--json` results. The oracle is removed with
  the Python in R (MG-962..965) (FR-011).
- Q: What exactly does `transcript verify` return? → A: The same object as `studio.py op verify`: `{outcome:
  verified, step: null, records, head}` (version 0: without head), `{outcome: chain_broken, step, reason}` or
  `{outcome: schema_invalid, step, reason, field}`; canonical records are checked in the compact-ascii form (Python
  `json.dumps(sort_keys=True, separators=(",", ":"))`) (FR-007).
- Q: What happens when the outbound observer (mg_repo_check) cannot be found or fails? → A: outbound_probe fails with
  `observer error: <text>` in place of Python's `poller error: <text>`; it is never a silent pass (FR-006).
- Q: Where does the secret-like rule look? → A: At every command-line word after the program name, before command
  dispatch and option parsing (so `--help` and unknown commands are covered too); the message names the 1-based word
  position only (FR-008).
- Q: Which selfcheck modes do the tests use? → A: Development mode (`--dev-bin`) only, on planted run folders;
  registered mode (`--bin-root`) is ported for completeness and reached only through a planted evidence-build record
  and a planted binary folder, never real registered binaries (FR-012, Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Registry check, write, order and reuse keys (Priority: P1)

The pipeline (later `mg_evidence run-all`, OA) and research check that the evidence registry lists every
preregistered entry exactly once with the entry's current hash, regenerate it, read the dependency order and the
reuse key per entry, with results equal to evidence.py.

**Independent Test**: On the repository and on planted registry edits, run `mg_evidence registry check|write|order|
reuse-key` and the Python functions; compare canonical JSON.

**Acceptance Scenarios**:

1. **Given** the repository, **When** `registry check` runs, **Then** its result equals `evidence.py check` (outcome,
   entries, preregistered, problems, entry_hash_mismatch).
2. **Given** a copy of the repository files, **When** `registry write` runs, **Then** the written
   evidence_registry.json is byte-identical to the committed one (and to `evidence.py registry --write` on the copy).
3. **Given** the repository, **When** `registry order` runs, **Then** the 42-entry order equals evidence.py `order`.
4. **Given** a planted root with and without an evidence-build record, **When** `registry reuse-key` runs, **Then**
   the key per entry (or null with the reason) and its decision for a committed result equal evidence.py
   `current_key` and `reuse_check`.
5. **Given** planted edits (a missing entry, a duplicate, an unknown entry, an arm, a changed cost, a stale hash, a
   dependency cycle, an unknown dependency, a malformed schema), **When** check runs, **Then** each gives the same
   problem text, outcome or refusal (exit 5) as evidence.py.

### User Story 2 - Self-check (Priority: P1)

Before and after a pipeline run, the self-check proves the entry hashes, the fixture manifest, the build's version
fields, zero outbound connections during a probe run, complete results, attempt logs, listed deviations and declared
outputs.

**Independent Test**: On planted run folders (the MG-790 planted root and its eight defects), compare
`mg_evidence selfcheck` with `evidence.py selfcheck` check by check.

**Acceptance Scenarios**:

1. **Given** a clean dev run folder, **When** `selfcheck RUN --phase all --dev-bin DIR` runs, **Then** every check
   passes, outcome `pass`, as in Python, and selfcheck.json is written.
2. **Given** each planted defect (changed entry, changed fixture manifest, swapped binary, result without MDE, missing
   outcome, unlisted exclusion, stray output file, outbound attempt in the probe), **When** selfcheck runs, **Then**
   exactly the same check fails as in Python with outcome `selfcheck_failed` and exit 0.
3. **Given** `--phase pre|all` without a binary folder, **When** it runs, **Then** usage error exit 2 as in Python.

### User Story 3 - Transcript verify and secret-like arguments (Priority: P1)

Research verifies an operator session transcript's hash chain and record schema, and any mg_evidence command refuses a
secret-like argument before it runs anything.

**Independent Test**: Real dev sessions recorded by `studio.py op` and their planted tamper copies; compare
`mg_evidence transcript verify` with `studio.py op verify`.

**Acceptance Scenarios**:

1. **Given** a recorded dev session, **When** `transcript verify --session S --sessions DIR` runs, **Then** outcome
   `verified`, the record count and the head hash equal `op verify`.
2. **Given** each tamper copy (first, middle and last record deleted, two records swapped, a field edited with and
   without rehash, the last record edited and rehashed, an edited or missing head file, a forged appended record,
   non-canonical spacing, an unchained version 0 transcript under --chain, an empty transcript, a schema violation),
   **When** verify runs, **Then** the outcome, step and reason code equal Python's.
3. **Given** an argument that looks like a credential (sk-ant-, sk- with 20+ characters, bearer, AKIA..., a value
   after an option named key, token, password or secret, a 40+ character mixed-case run that is not a hex digest),
   **When** any mg_evidence command receives it, **Then** it exits 5 with `evidence.validation.secret_like` naming only
   the argument position, and runs and records nothing.

### Edge Cases

- A registry that is not JSON or not readable: exit 5 or 3 with the Python message text.
- An entry text missing from the experiments file: listed in entry_hash_mismatch (stale) as in Python.
- Reuse key when the evidence-build record lacks `source_commit`: null with the Python reason.
- Selfcheck on a run folder that does not exist: exit 3.
- `registry write` on a root whose experiments file is unreadable: exit 3 with the evidence.py message; nothing written.
- A secret-like value given to `--help` or an unknown command is refused too (exit 5) before the help text.
- A transcript line that is not JSON: `op.chain.not_json` at its line.
- The outbound probe observer is unavailable (not Windows, or the tables cannot be read): outbound_probe fails with the
  observer error, as Python's poller error does.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence registry check [--root DIR] [--registry FILE]` MUST return the evidence.py `check` result
  (`schema midigenesis.r6.evidence_check.v1`, outcome complete | selfcheck_failed | entry_hash_mismatch, entries,
  preregistered, problems, entry_hash_mismatch) with identical problem strings and order; a malformed registry exits 5
  and an unreadable one exits 3 with evidence.py's message.
- **FR-002**: `mg_evidence registry write [--root DIR] [--registry FILE]` MUST write the registry generated from the
  experiments Index, the id map and the prompts exactly as `evidence.py registry --write` (pretty form, Python bytes).
- **FR-003**: `mg_evidence registry order [--root DIR] [--registry FILE]` MUST return `{order}` by Kahn's algorithm
  with the ready set sorted by entry number, refusing a cycle (exit 5, Python message).
- **FR-004**: `mg_evidence registry reuse-key [--root DIR] [--registry FILE] [--entry Exx]` MUST return per entry the
  reuse key of evidence.py `current_key` (or null and the reason) and the `reuse_check` decision and detail for the
  committed result folder.
- **FR-005**: `mg_evidence selfcheck RUN [--phase pre|post|all] [--dev-bin DIR | --bin-root DIR] [--root DIR]
  [--registry FILE] [--probe-cmd JSON] [--observer EXE]` MUST run the eight checks of evidence.py with the same
  names, status, detail text and observed values (except the outbound probe record itself, FR-006), write
  RUN/selfcheck.json (pretty form, atomic) and selfcheck-probe.json, and return the same outcome; the same usage
  errors (exit 2) and io errors (exit 3).
- **FR-006**: The outbound probe MUST run the probe command (default `<binary folder>/midigenesis_studio_core
  --version --json`) under the repository's own observer `mg_repo_check offline-probe watch --allow-loopback`
  started as a separate program (default: beside mg_evidence), so mg_evidence links no network library; the check
  fails when the observer reports a violation (a non-loopback remote peer, a listener or UDP socket on a non-loopback
  address), with the Python detail form `non-loopback endpoint(s): local->remote`, or when the observer is missing or
  reports an error (`observer error: <text>`, never a silent pass).
- **FR-007**: `mg_evidence transcript verify --session NAME [--sessions DIR] [--root DIR] [--chain] [--schema]` MUST
  return the `op verify` result (outcome verified | chain_broken | schema_invalid, step, reason, field, records,
  head) for version 1 and version 0 transcripts, using the transcript schema file
  docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json and the same schema subset.
- **FR-008**: Every mg_evidence command MUST refuse a secret-like argument (the studio.py `secret_like` rule) before
  dispatch, parsing, running or writing anything: exit 5, code `evidence.validation.secret_like`, message naming the
  1-based word position, never its value.
- **FR-009**: Results MUST be byte-identical on repeat; paths in results are relative to the root or run folder.
- **FR-010**: Equivalence fixtures MUST include real-shaped inputs (condition 9): the repository's own registry and
  experiments file, the real E35 dev dry-run folders (MG-907 tests/evidence/equiv/real) and run folders produced by
  the planted pipeline with the slot binaries, real `--version --json` output of the slot binaries, and sessions
  recorded by `studio.py op studio` against the real studio host; a key-presence check
  (tests/evidence/registry/keys.txt) fails when a field the port reads (result `outcome`, `reason`, `exclusions`;
  attempts `seq`, `kind`; version fields `sourceCommit`, `buildType`, `fpMode`, `qt`, `compiler`; transcript `seq`,
  `kind`, `sha256`, `prev_sha256`; observer record `endpoints`, `observer_error`) is absent from every real fixture.
  `primary.interval` and `primary.mde`, which no dev run emits before the freeze, are checked in the producer source
  (the runner's result check) instead.
- **FR-011**: CTest MUST register `evidence.r7_registry`, `evidence.r7_selfcheck` and `evidence.r7_transcript`, each
  comparing the port with the Python oracle (tests/evidence/registry/oracle.py) on the cases above, with pass lines
  `<name without prefix>: OK`; the CTest logs are the evidence of rows O1, O4 and O6.
- **FR-013**: Schemas for the results (registry check/order/reuse-key, selfcheck, transcript verdict) MUST be files under
  docs/cli/schema/, naming the Python schema ids they reproduce.
- **FR-012**: Inputs MUST be D, S, P or recorded dev sessions only. `--bin-root` appears in tests only on planted
  roots with a planted evidence-build record and a planted copy of the slot binaries (as the MG-790 tests do), never on
  real registered binaries or results. No holdout, no backup, no sealed brief.

### Key Entities

- **Registry check result**, **registry**, **order**, **reuse key** (fields of evidence.py REUSE_KEY).
- **Selfcheck document** (`midigenesis.r6.selfcheck.v1`): phase, mode, checks [{phase, check, status, detail,
  observed}], outcome.
- **Transcript verdict**: outcome, step, reason, field, records, head.

## Success Criteria *(mandatory)*

- **SC-001**: registry check, order and reuse keys equal evidence.py on the repository and on every planted edit
  (100% of cases); `registry write` on an unchanged copy is byte-identical.
- **SC-002**: selfcheck gives the same failing check as evidence.py for the clean run and all 8 planted defects.
- **SC-003**: transcript verify gives the same outcome, step and reason as `op verify` on the dev sessions and every
  tamper case (at least 14).
- **SC-004**: every secret-like planted argument is refused before any file is written.
- **SC-005**: `ctest --preset windows-msvc-release -R "^(evidence\.r7_registry|evidence\.r7_selfcheck|evidence\.r7_transcript)$"`
  passes (3 of 3).

## Assumptions

- The outbound observer differs from Python's poller (5 ms owner-pid table sampling of the process tree, without the
  once-a-second bound-only sweep); the verdict on the planted outbound case is the same, and the probe record file is
  part of the bundle's environment part, so its content is not compared (rule 5.3 lists it).
- Registered mode (`--bin-root`) is ported for completeness but is exercised only on a planted evidence-build record.
