# Implementation Plan: MG-291 Quality release gate

**Branch**: `worktree-agent-a01a3329e4e92e33b` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/quality_gate.py` (Python stdlib, `-I`) with two modes:

- `run --build-dir DIR [--config Release] [--junit FILE]`: runs `ctest --test-dir DIR -C Release -E
  "^governance\.quality_gate" --output-junit FILE -j N` (or reads an existing JUnit file), runs the Qt-free probe
  `quality_probe`, recomputes the static criteria, and writes `docs/release/quality-gate.json` and
  `docs/release/quality-gate.md`.
- `check --build-dir DIR --config C --probe EXE`: validates the committed report (schema, every criterion present,
  owner criteria never "pass", verdict consistency), recomputes the static criteria and compares, and verifies that
  every test currently registered (`ctest -N --show-only=json-v1`) appears in the recorded run.

`tests/tools/quality_probe.cpp` (links `mg_core` only) prints JSON counts: built-in role profiles and registered
metrics. CTests: `governance.quality_gate` (check), `governance.quality_gate_negative` (tamper cases on temp
copies), `core.quality_probe` (Qt-free, every preset).

## Criteria (automatic -> evidence)

| Id | Criterion | Evidence |
|---|---|---|
| T01 | All tests green | recorded Release run: 0 failed, no unexplained not-run |
| T02 | Catalog targets | `catalog.integration` (>= 250 strategies), `core.metric_catalog_target` (>= 100 metrics), probe role profiles >= 20 |
| T03 | Regression library unchanged or versioned | `core.regression_library`, `core.regression_selftest`, `benchmark.round1_baseline`, `core.metric_baseline` |
| T04 | Performance within ceilings | `perf.selftest`, `perf.ceiling` |
| T05 | Research, protocol, threat, ledger checks | `governance.research_register`, `governance.research_backlog`, `governance.protocol`, `governance.threat_model`, `governance.ledger_validator`, `governance.owner_review`, `governance.active_scope`, `governance.architecture` |
| T06 | Benchmark and validity reports reproduce | `benchmark.comparative_report`, `metrics.validity_report` |
| T07 | MusicXML schema validation | `export.musicxml_xsd` |
| T08 | MCP stdio interactivity | `mcp.stdio_interactive`, `mcp.stdio_modern`, `mcp.stdio_legacy` |
| T09 | Offline / Qt-free core | `core.standalone`, `policy.repo_hygiene` |
| T10 | No forbidden wording | static scan: tracked text files and commit messages; pattern from fragments |
| T11 | No tracked secrets | static scan (key-shaped strings, key/credential file names) + `policy.repo_hygiene`, `policy.secret_scan_negative` |

Owner-blocked: H1 blinded listening study, H2 usability sessions, O1 real-model runs, O2 sealed holdout final
evaluation, O3 clean-machine install, O4 DAW imports. Status `blocked` (or `owner review` when an owner evidence
file reports completion); never `pass`.

Verdict: technical gate = pass iff every T criterion passes; release status = `research preview` unless technical
gate passes and every owner criterion has been accepted by the owner (not representable by the tool, so always
`research preview` from automation); good-music claim = `not permitted`.

## Technical Context

**Language/Version**: Python 3.10+ stdlib; C++20 (MSVC /W4 /WX) for the probe

**Primary Dependencies**: ctest (JUnit output, `--show-only=json-v1`), git (ls-files, log), mg_core (`orch::builtinRoleProfiles`, `analysis::metricCount`)

**Storage**: `docs/release/quality-gate.json`, `docs/release/quality-gate.md`

**Testing**: `governance.quality_gate`, `governance.quality_gate_negative`, `core.quality_probe`

**Target Platform**: Windows x64 native

**Project Type**: governance tooling

**Performance Goals**: check < 30 s

**Constraints**: no network; never opens the local key file or the holdout; never writes the forbidden terms in any tracked file; owner criteria never pass

**Scale/Scope**: ~330 tests, ~3000 tracked files

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: probe Qt/network-free; gate makes no network calls |
| III Modular engines | Pass: probe reads public core APIs |
| IV MIDI correctness | Pass: MusicXML/MIDI criteria reuse existing tests |
| V Test-first | Pass: red log `.autonomy/evidence/MG-291/red-phase-build.log` |
| VI Honest quality | Pass: human criteria never automated to pass; limitations listed |
| VII Provenance/privacy | Pass: secret scan; no personal data; sources S033, S041, S042 cited |

Post-design re-check: pass.

## Project Structure

```text
scripts/quality_gate.py                     # new
tests/scripts/test_quality_gate.py          # new negative suite
tests/tools/quality_probe.cpp               # new Qt-free probe
tests/CMakeLists.txt                        # + MG-291 block
docs/release/quality-gate.json              # generated
docs/release/quality-gate.md                # generated
```

## Complexity Tracking

None.
