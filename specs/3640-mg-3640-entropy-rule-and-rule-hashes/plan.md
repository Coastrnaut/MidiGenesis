# Implementation Plan: MG-3640 lead interval entropy rule (E1) and rule hashes

**Branch**: `feat/mg-3640-e1-rule-hashes` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Add the E1 rule (lead interval entropy against O, blocking for steps registered after 2026-12-17T17:00:00Z,
grandfathered otherwise) and a rule-hash block to the acceptance verdict. Measurement lives in the evidence library
(`review_evidence.py`), the decision (registration, blocking, stamp, rule hashes) in `accept.py`.

## Technical Context

**Language/Version**: Python 3 (stdlib only), run as `python -I -B`, the experiment-pipeline exception of CLAUDE.md
**Primary Dependencies**: `mg_evidence review-serve` (hashing and canonical JSON, MG-3618), `midigenesis.exe` (scorer)
**Storage**: files only (contract, MIDI, step.json, grandfathered list)
**Testing**: `scripts/experiments/review/tests/accept_test.py` (CTest `cli.chart_accept`, already registered) and a
new test `entropy_rule_test.py` (runs standalone with `--bin-dir`); no CMake change: accept_test runs it as a
subprocess, so the registered `cli.chart_accept` covers it in CI
**Target Platform**: Windows x64 of record; Linux/macOS unchanged (pure Python)
**Project Type**: experiment tooling (CLI script)
**Performance Goals**: E1 adds one pass over two MIDI files; rule hashes add about 12 review-serve requests
**Constraints**: offline, no new Python file outside scripts/experiments, hashing only through review-serve
(`governance.r7_thin_wrappers`), Qt-free core untouched, no C++ change
**Scale/Scope**: two source files and tests, about 150 lines

## Constitution Check

- I Native toolchains: no build change. PASS
- II Offline, deterministic: pure local computation, deterministic ordering. PASS
- V Proportionate verification: fixture tests for pass/fail/grandfathering/stamp/hashes; no gate change. PASS
- VI Honest claims: E1 is a guard, not a quality claim; the 8-step measurement is report only. PASS
- VII Provenance and privacy: private MIDI stays in MidiGenesis-tmp; only paths and hashes are cited. PASS
- CLAUDE.md Python rule: changes stay in scripts/experiments/review; hashing via review-serve. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/3640-mg-3640-entropy-rule-and-rule-hashes/  spec, plan, research, data-model, contracts/verdict.md, quickstart, tasks
scripts/experiments/review/review_evidence.py      E1_RULE, lead_intervals, interval_entropy, entropy_check
scripts/experiments/review/accept.py               E1_SINCE, GRANDFATHERED, registration, rule_hashes, CLI switches
scripts/experiments/review/tests/accept_test.py    stamp, rule-hash, E1 end-to-end assertions
scripts/experiments/review/tests/entropy_rule_test.py  E1 math, fail/pass fixtures, grandfathering order
```

**Structure Decision**: extend the two existing files (CLAUDE.md: add to an existing file unless a new one is needed);
one new small test file keeps the synthetic-MIDI fixtures apart from the scorer-driven accept_test.

## Complexity Tracking

None.
