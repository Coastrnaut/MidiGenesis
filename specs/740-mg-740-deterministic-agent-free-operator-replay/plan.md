# Implementation Plan: Deterministic agent-free operator replay

**Branch**: `feat/mg-716-740-robust-replay` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: specs/740-mg-740-deterministic-agent-free-operator-replay/spec.md; prompts docs/lab/round6/prompts.md#r6-185
(MG-740). Built on MG-737 (branch feat/mg-701-amend1206; contracts read from that branch: transcript version 1,
`op verify --chain`, rejected records, provenance fields).

## Summary

Extend the MG-729/MG-737 operator wrapper `scripts/experiments/studio.py` (the `op.py` of the prompts) so that
`op replay` (and the alias `python -I scripts/experiments/studio.py replay <transcript.jsonl> --fresh <dir>`) is a
deterministic, agent-free re-execution with a per-step identity report:

1. Verify the chain (MG-737 `op verify --chain` logic, in-process); refuse version 0 or a broken chain before anything
   runs (exit 7, `op.replay.unverified`, naming the verify outcome, step and reason).
2. Build identity: run the `version` template for every recorded program and compare `source_commit`, `preset`,
   `compiler` (and `build_type`) with the header's `build`; a difference refuses with exit 7 and
   `op.replay.build_mismatch` unless `--cross-build`. `binary_sha256_info` is never compared.
3. Fresh scratch: `--fresh DIR` (default `<session>/replay-scratch`); DIR must be new or empty unless it is the
   default, which is recreated. Operator-placed inputs (files of the session scratch that no recorded child produced)
   are copied in and listed with their sha256 (`inputs`).
4. Re-execute every recorded `child` record (except `version` children and earlier replay children) in order, from its
   anchored argv, through `run_child` (same templates, same anchors, `{scratch}` = the fresh scratch), never retried.
   A record whose template id is not in TEMPLATES or whose argv does not start with its template's fixed prefix is
   refused (`op.replay.template`). Provider census before each step: a `--provider` value other than `offline`,
   `mock:...` or `replay:...` refuses the step (`op.replay.provider_refused`, reported as that step's mismatch; the step
   is not run).
5. Compare per step, in this order, the first difference being the step's `field`: `exit`, `stdout_sha256`,
   `envelope_revision`, `envelope_content_hash`, `files` (per path: missing, extra or sha256), `runner_result_sha256`.
   A raw sha256 difference of stdout or an output file is re-checked on content when both the recorded bytes
   (stdout blob or the original scratch file whose sha256 equals the record) and the replayed bytes are JSON: volatile
   keys of studio_volatile.json are removed and absolute paths are anchored before comparing; equal content makes the
   step `identical` with `volatile_only: [fields]`.
6. Studio script steps (`studio run ... --transcript T`): after the step, `studio replay --transcript <recorded T>` is
   run as an extra check child against the fresh scratch's state; its exit and outcome are part of that step
   (`script_replay` field).
7. Rejected records: the wrapper now also writes the anchored argv of a non-secret rejected request to
   `<session>/rejected.jsonl` keyed by the record's sha256 (sidecar, not part of the chain; record shape unchanged).
   Replay re-validates each rejected request in-process (the same parse and catalog/schema validation the verb runs
   before starting anything, never starting a child) and compares the diagnostic code; a secret-like rejection has no
   stored argv and is reported `withheld` (counted, never a mismatch).
8. Stdout blobs: `run_child` keeps each child's stdout bytes in `<session>/blobs/<sha256>` (content-addressed; enables
   the content check of point 5). Sessions recorded before MG-740 have no blobs: raw comparison only.
9. Report `mg.r6.operator.replay/1` written to `<fresh>/replay-report.json` and returned as the result; the wrapper
   appends its replay children and a `verdict` record (`replayed` | `replay_mismatch`, step = first mismatching seq) to
   the session chain, as MG-729 did. `identity_evidence` = outcome `replayed` and not cross-build.

## Technical Context

**Language/Version**: Python 3 standard library, `python -I`; CMake script tests (`cmake -P`).
**Primary Dependencies**: MG-737 studio.py (chain, templates, run_child, verify), the built `midigenesis_ws` and
`midigenesis_studio_core` as child processes, `studio run` / `studio replay` (MG-697).
**Storage**: session folders under out/r6-operator or a test work dir; `scripts/experiments/studio_volatile.json`
committed (frozen, `mg.r6.volatile/1`).
**Testing**: `governance.r6_operator_replay_identity`, `governance.r6_operator_replay_detects` (cmake -P drivers on
scratch sessions recorded with the real studio hosts), `cli.r6_operator_replay` (end-to-end alias form with a mock
provider step and a studio script step; its report is the evidence).
**Target Platform**: Windows x64; portable Python.
**Project Type**: experiment pipeline tooling.
**Performance Goals**: a replay costs about the recorded steps' run time plus well under 1 s of hashing per step.
**Constraints**: offline, 0 USD, no src/ change, no new Python file, children one at a time at below-normal priority.
**Scale/Scope**: sessions of tens to a few hundred records.

## Volatile list (scripts/experiments/studio_volatile.json, frozen)

`{"schema": "mg.r6.volatile/1", "version": 1, "record_fields": [...], "json_keys": [...], "path_anchors": [...]}`:

- `record_fields` (never compared): `seq`, `prev_sha256`, `sha256`, `verb`, `cwd`, `env_sha256`, `stderr_sha256`,
  `stderr_bytes`, `stdout_bytes` (follows stdout; compared through `stdout_sha256` and the content check).
- `json_keys` (removed at any depth before a content comparison): `started_utc`, `ended_utc`, `start_utc`, `end_utc`,
  `utc`, `timestamp`, `duration_ms`, `duration_s`, `elapsed_ms`, `elapsed_s`, `wall_ms`, `host`, `hostname`, `pid`,
  `process_id`, `binary_sha256`, `binary_sha256_info`, `exe_sha256`.
- `path_anchors`: absolute paths under the session scratch, the fresh scratch, the sessions folder, the bin folder, the
  root and the home folder are replaced by their anchors before a content comparison.

Anything else that differs is a mismatch (Clarifications Q1). The evidence bundle (MG-741/752 and later) reuses this file.

## Constitution Check

- Native Windows toolchain, Qt-free core: no product or build change. PASS
- Offline default, no silent provider switch: replay runs only recorded `offline`, `mock:` and `replay:` arms; any other
  provider is refused before the step runs. PASS
- No automatic resend: a step is executed once in the fresh scratch; nothing is retried. PASS
- Test-first: the three named tests are written before the wrapper changes. PASS
- Privacy: no credentials recorded; secret-like rejections keep no argv; reports use anchors, never home paths. PASS
- Python only in scripts/experiments, added to the existing studio.py (owner 2026-12-05). PASS

## Project Structure

### Documentation (this feature)

```text
specs/740-mg-740-deterministic-agent-free-operator-replay/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/replay.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
scripts/experiments/studio.py                          # replay engine, alias, blobs, rejected sidecar, volatile check
scripts/experiments/studio_volatile.json               # frozen volatile list
docs/lab/engineering/rounds/round6/operator/replay.md  # deliverable: how replay works, report, outcomes
docs/lab/engineering/rounds/round6/operator/op-cli.md  # replay row updated
tests/r6/operator/replay/replay.cmake                  # registration (included from tests/governance and tests/cli)
tests/r6/operator/replay/replay_common.cmake           # recorded fixture sessions (driver)
tests/r6/operator/replay/replay_identity.cmake
tests/r6/operator/replay/replay_detects.cmake
tests/r6/operator/replay/replay_cli.cmake
tests/r6/end_user_paths/honesty-reasons.json           # the three new cmake scripts
tests/fixtures/pins-manifest.json                      # pins
```

## Assumptions

- MG-737 merges before implement (lead rule); implement starts from its studio.py. If MG-737 changes its contracts
  before then, this plan is re-read against them.
- The planted nondeterministic step is a studio step recorded without `--clock`: the host stamps new revision ids from
  the wall clock, so a replay differs in `envelope_revision` / `stdout_sha256` (lead decision: no stub binary; a real
  host step that reads the time is the stronger plant). If such a step turns out deterministic, the test uses a step
  without `--seed` as well and records which.
- Rejected requests' argv sidecar is local session data (out/, gitignored), anchored, never holding a secret-like value.
- Evidence: the three test logs and the cli.r6_operator_replay report under `.autonomy/evidence/MG-740/` (command, exit
  code, log sha256, revision).
- Studio script steps exist only when a session ran `studio run`; `studio replay` is called with the recorded script
  transcript path anchored like any argv.

## Known issues

- Prompt code `replay.build_mismatch` is emitted as `op.replay.build_mismatch` (schema code pattern of MG-737).
- Sessions recorded before MG-740 have no stdout blobs and no rejected-argv sidecar: their stdout is compared raw and
  their rejections are reported `withheld`.

- Analyze I1: Clarifications Q4 names a session driver in tests/r6/operator/driver/; that folder is MG-752's scripted
  session driver (scaffold, freeze, run). This feature's tests record their sessions with
  tests/r6/operator/replay/replay_common.cmake and do not create tests/r6/operator/driver/.
- Analyze U1: the recorded `--provider claude` step relies on the studio refusing an unknown or unavailable provider
  before any connection (MG-685: only offline, mock: and replay: are built); if the host accepted it, the test uses a
  constructed copy of the step instead.
- Analyze C1: zero outbound connections is enforced by the provider census (only recorded offline, mock: and replay:
  arms run); no socket probe is added.

## Complexity Tracking

None.
