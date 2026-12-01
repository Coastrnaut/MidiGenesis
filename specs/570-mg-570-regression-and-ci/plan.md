# Implementation Plan: MG-570 Regression and CI

**Branch**: `570-mg-570-regression-and-ci` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/570-mg-570-regression-and-ci/spec.md`

## Summary

A read-only evidence checker `scripts/gate_evidence_check.py` with subcommands `manifests` (offline: recorded gate
manifests and logs), `ctest-list` (registered test names per preset at an exact commit, from `git archive` +
configure only) and `verify` (manifest + same-commit test list + hosted CI run via `gh run list/view --json`, JSON
report), plus `--self-test` on synthetic fixtures. CTest: `governance.gate_evidence` (offline manifests check of the
latest recorded gate) and `governance.gate_evidence_negative` (self-test). A guide section documents the lead's
regression procedure (run-gates steps, then verify). Live evidence: the verification of the latest recorded gate and
the CI state, whatever the verdict.

## Technical Context

**Language/Version**: Python 3.10+ standard library; git and GitHub CLI (`gh`) as external read-only tools
**Primary Dependencies**: none new
**Storage**: reads `.autonomy/ledger.json` and `.autonomy/evidence/<ID>/<run>/manifest.json` (never writes them)
**Testing**: CTest governance tests; self-test fixtures in a temporary folder
**Target Platform**: Windows x64 (lead's machine); CTest also runs in hosted CI (offline parts only)
**Project Type**: governance tooling
**Performance Goals**: offline check under a few seconds; `ctest-list` a few minutes (one configure per configure preset)
**Constraints**: read-only on repo and ledger; no network in CTest; `gh` read-only; no pass without a same-commit list and CI
**Scale/Scope**: about 840 Release and 390 core tests per gate

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | pass: uses the existing presets; Windows only |
| II Offline core | pass: no core change; CTest parts are offline |
| III Optional integrations | pass: `gh` is used read-only by the lead, never in CTest |
| V Evidence-backed delivery | pass: implements "raw command, exit code, log hash, source revision" verification and "skipped tests MUST NOT count as passes" |
| VI Honest claims | pass: the live verdict is recorded as found (CI currently failing is reported, not hidden) |
| VII Privacy | pass: reports contain commit hashes, test names and public run URLs only |

Post-design re-check: no violations.

## Design

- Manifest rules (FR-002..FR-005): 40-hex `source_revision` and `git cat-file -e <rev>^{commit}`; `worktree_dirty`
  false; per step exit 0, log exists, SHA-256 equal; required step groups with expected command substrings; test logs
  parsed with the ctest result-line pattern `N/T Test #k: name .... Passed x sec`, summary `P% tests passed[, F tests
  failed] out of T`, and bad-line pattern (`***Not Run`, `***Skipped`, `***Failed`, `***Timeout`, `Not Run`,
  `Disabled`, `(Failed)`).
- Latest manifest (FR-001): from ledger features with state `pass`, checks whose `run_id` matches `YYYYMMDDTHHMMSSZ` and
  whose manifest exists; newest run ID.
- Registered list (FR-006/007): `ctest-list --revision SHA --out FILE`: `git archive` of the commit into a fresh temp
  folder (extracted with the tarfile data filter), `cmake --preset windows-msvc` and `windows-msvc-core`, `ctest
  --preset <p> -N` for `windows-msvc-release`, `windows-msvc-core-debug`, `windows-msvc-core-release`; file format
  `revision: SHA` then `[preset]` sections; temp folder removed.
- CI (FR-008): `gh run list --workflow windows-ci --commit SHA --json ...`, newest completed run, `gh run view ID --json
  ...jobs`; rules in the spec. `--ci-json FILE` for saved data; `--ci-log FILE` optionally checks the CI test log too.
- Report (FR-009): JSON with schema `midigenesis.gate-evidence` v1.
- Exit codes: 0 verified/OK, 1 refused, 2 input/tool failure.

## Project Structure

```text
scripts/gate_evidence_check.py                    checker (manifests, ctest-list, verify, --self-test)
tests/CMakeLists.txt                              governance.gate_evidence, governance.gate_evidence_negative
docs/guides/regression-and-ci.md                  lead procedure: gate steps, verify, CI reading, what counts
docs/round3/research/mg-570-regression-and-ci.md  research note (S940..S942)
docs/research/sources.json, source-register.md    S940 CTest manual, S941 SKIP_RETURN_CODE, S942 gh run view
.autonomy/evidence/MG-570/                        red phase, self-test, live verify reports, ctest-list files
```

## Complexity Tracking

None.
