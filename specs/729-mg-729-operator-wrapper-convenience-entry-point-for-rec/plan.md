# Implementation Plan: Operator wrapper: convenience entry point for recorded runs

**Branch**: `feat/mg-683-729-journeys-fingerprints` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/729-mg-729-operator-wrapper-convenience-entry-point-for-rec/spec.md` (MG-729, R6-182)

## Summary

A brief, readable, stdlib-only `op` section in a new scripts/experiments/studio.py (MG-752 later adds the typed client
to the same file), run as `python -I scripts/experiments/studio.py op <verb>`. One verb table (`plan`, `run`, `status`,
`replay`, `verify`, `report`, `studio`), one argv template table (`catalog`, `version`, `studio`, `runner-dry-run`,
`runner`), one exit-code table (the R6-061 codes 0, 1, 2, 3, 5, 7), one child starter (argv list, no shell,
CREATE_NO_WINDOW | BELOW_NORMAL_PRIORITY_CLASS, Qt bin prepended to PATH, session scratch as cwd, one child at a time)
and one transcript writer (out/r6-operator/<session>/transcript.jsonl, `mg.r6.operator.transcript/0`). Requests to
`op studio` are validated against the session's cached catalog (`studio --help --json`, fetched once through template
`catalog`) before any process starts. Documentation in docs/lab/engineering/rounds/round6/operator/op-cli.md; the
operator guide's table marks the delivered verbs and file `exists`. Four CMake-script tests. No src/ change.

## Technical Context

**Language/Version**: Python 3 standard library (`python -I`), CMake 3.28+ scripts for the tests

**Primary Dependencies**: scripts/experiments/run_experiment.py (runner, unchanged), the built `midigenesis_ws` / `midigenesis_studio_core` (studio CLI and catalog)

**Storage**: out/r6-operator/<session>/ (gitignored): transcript.jsonl, plan.json, catalog.json, build.json, scratch/

**Testing**: CTest `governance.r6_operator_wrapper_table`, `governance.r6_operator_wrapper_schema`, `governance.r6_operator_exit_codes`, `cli.r6_operator_wrapper_smoke` (CMake scripts under tests/r6/operator/wrapper/); plus the existing `docs.r6_operator_guide_commands` (guide table) and `governance.r6_no_python_tooling` (studio.py lives in the allowed scripts/experiments/)

**Target Platform**: Windows x64 (Release build tree); POSIX-safe code paths (no Windows flags off Windows)

**Project Type**: experiment tooling script plus docs and tests

**Performance Goals**: smoke test under 120 s

**Constraints**: offline; no shell; no retries; no wall-clock values in the transcript; no home-directory paths in the transcript (anchors `{root}`, `{scratch}`, `{bin}`, `{sessions}`); only R6-061 exit codes

**Scale/Scope**: about 350 lines of Python in one file; 4 CMake test scripts; one doc page

## Constitution Check

- I Native Windows toolchain: no new build tooling; Python only in the experiments folder (owner's experiments exception), tests in CMake. PASS.
- II Offline deterministic core: no src/ change; the wrapper opens no network connection and records no consent or budget. PASS.
- III Modular engines: drives the product only through the studio CLI and the runner. PASS.
- IV MIDI correctness and locks: unchanged (studio commands keep their own lock checks). PASS.
- V Test-first: four named tests registered first, each with planted negative cases. PASS.
- VI Honest claims: a convenience entry point, not a capability gate; operator evidence only for recorded calls. PASS.
- VII Provenance, privacy: no credentials or home paths recorded; MIT unchanged. PASS.

Post-design re-check: PASS.

## Design

### Command line

`python -I scripts/experiments/studio.py op <verb> [--session NAME] [--sessions DIR] [--root DIR] [verb options]`

| Verb | Options | Children (templates) | Result |
|---|---|---|---|
| plan | `<entry> --session S [--dev-bin DIR]` | version, runner-dry-run | plan document; header plan_sha256 |
| run | `--session S [--bin-root DIR]` | runner | outcome completed / step_unexpected_exit |
| studio | `<words...> --session S --bin DIR [--program P] [--expect N]... [--<param> V]... [--input/--project/--score F] [--clock T] [--seed N]` | catalog (once), version (once), studio | child exit, envelope; outcome completed / step_unexpected_exit |
| status | `--session S` | none | records, children, last outcome |
| verify | `--session S` | none | verified / chain_broken |
| replay | `--session S [--bin DIR] [--cross-build]` | version, the recorded children | replayed / replay_mismatch; exit 7 on another build |
| report | `--session S` | none | recorded hashes and outcomes |

### Exit-code table (one dict `EXIT`)

ok 0, internal 1, usage 2, io 3, validation 5, refused 7 (R6-061). `OpError(key, message)` carries the key; `main()`
maps it through `EXIT`; an unexpected Python exception is `internal` (1). No literal exit numbers elsewhere.

### Templates (one dict `TEMPLATES`)

- `catalog`: `{bin}/<program> studio --help --json`
- `version`: `{bin}/<program> --version --json`
- `studio`: `{bin}/<program> studio <words> <options> --json`
- `runner-dry-run`: `<python> -I {root}/scripts/experiments/run_experiment.py <entry> --dry-run --dev-bin {bin} --out {scratch}/plan --root {root}`
- `runner`: same runner, `--dry-run --dev-bin` from the plan or `--bin-root DIR`, `--out {scratch}/run`

### Validation (FR-003)

Words: longest catalog `words` prefix of the positional words; none -> usage (2). Parameters: `--name value` pairs not in
the host options set (`--input`, `--project`, `--score`, `--clock`, `--seed`, `--base-revision`) form the params object;
`--flag` with no value is `true`. Check `additionalProperties: false`, `type` (string, integer, boolean, array, object;
boolean accepts true/false), `enum`, `pattern`, `minLength`/`maxLength`, `required`; first failure -> validation (5)
`field <name>: <issue>`. Positional extra words go to `args` when the schema has `args`.

### Transcript (FR-004) `mg.r6.operator.transcript/0`

- header: `{kind, schema, seq:1, session, wrapper_version, entry, plan_sha256, build}`
- child: `{kind, seq, verb, template, argv, cwd, exit, stdout_sha256, stdout_bytes, stderr_sha256, stderr_bytes}`
- verdict: `{kind, seq, verb, outcome, step}`
Header is written once (by `plan`, or by the first `studio` call with plan_sha256 null; the build identity is the
sha256 of the binary's `--version --json` output, recorded as a `version` child plus header field `build`).

### Plan (FR-005)

Runs `runner-dry-run`, reads `{scratch}/plan/attempts.jsonl` (`kind: call` lines): step i = `{step, program, config,
argv: [program, "studio", ...args], expected_exit: [exit]}`; plan doc = `{schema: mg.r6.operator.plan/0, entry,
runner_exit, steps, binaries: {program: {source_commit, version_sha256}}}`; plan_sha256 = sha256 of its canonical JSON
(sorted keys, compact). Written to plan.json and printed.

### Run (FR-006)

Runs `runner` once (argv from the plan unless `--bin-root`); runner exit != 0 -> outcome step_unexpected_exit step
`runner`; else compare `{scratch}/run/attempts.jsonl` calls with the plan steps by index: exit outside the step's
expected set or a call beyond the plan -> step_unexpected_exit naming the step index. Reports the runner's result.json
outcome. No retry.

### Verify / replay / report / status (FR-007)

verify: header first, seq 1..n contiguous, kinds and template ids known, required fields present -> verified, else
chain_broken with the seq (MG-737 adds `--chain`). replay: current build identity (version child) vs header build; differ
and no `--cross-build` -> refused (7); then re-run each recorded `studio` child (anchors substituted, fresh scratch copy of
the session's scratch inputs) and compare exit and stdout sha256, runner children by exit -> replayed / replay_mismatch
seq. report/status: read-only summaries.

### Tests (tests/r6/operator/wrapper/, registered in tests/governance/CMakeLists.txt and tests/cli/CMakeLists.txt)

- wrapper_table.cmake: parses `VERBS` and `TEMPLATES` names from studio.py and the backticked names in op-cli.md's two tables; both sets equal; planted extra template in a copy is rejected.
- wrapper_schema.cmake: with built midigenesis_studio_core: unknown command -> 2; unknown param -> 5 `field nope`; bad pattern `--n abc` -> 5 `field n`; missing required -> 5 `field spec`; transcript child count unchanged after each; unknown op flag -> 2.
- exit_codes.cmake: `EXIT` dict equals the R6-061 rows of the catalog's exit_codes (by key and number); no `return <int>`/`exit(<int>)` literal in studio.py; planted copies with `"extra": 11` and `return 4` rejected.
- wrapper_smoke.cmake: planted runner root (tests/r6/runner/plant.py `--write-root`), `op plan E93` / `op run` (completed), `op studio info` (child exit 0, template studio), failing step (missing input -> exit 0 step_unexpected_exit, one child), status/verify/report/replay exit 0 with outcomes, tampered build -> replay 7, `--cross-build` ok, tampered stdout hash -> replay_mismatch, deleted record -> chain_broken, unknown session -> 3; every child counted in the transcript.

## Project Structure

```text
scripts/experiments/studio.py                                 (new: op)
scripts/experiments/README.md                                 (row for studio.py)
docs/lab/engineering/rounds/round6/operator/op-cli.md         (new)
docs/lab/engineering/rounds/round6/operator/operator-contract.md  (table: delivered rows exists)
tests/r6/runner/plant.py                                      (`--write-root DIR` entry point)
tests/r6/operator/wrapper/*.cmake                             (new)
tests/governance/CMakeLists.txt, tests/cli/CMakeLists.txt     (registration)
```

## Complexity Tracking

None.
