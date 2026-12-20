# Implementation Plan: Registered run start from a freeze record outside the root (MG-1743)

**Branch**: `feat/g-build-release` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)

## Summary

Add `--evidence-record FILE` to `mg_evidence run-preflight` and `mg_evidence run`. With it, the registered preflight
reads the evidence-build record from FILE (outside the root, refused inside), takes the binaries folder from the
record's `bin_root` when `--bin-root` is absent (relative values against FILE's folder), requires HEAD to equal the
record's `source_commit`, and writes nothing under the root. Without it nothing changes. The planted cases join the
existing run-preflight self-test; the acceptance test runs only those cases.

## Technical Context

**Language/Version**: C++20 (tools/evidence, the mg_evidence tool), CMake script tests
**Primary Dependencies**: none new
**Storage**: the existing evidence-build record JSON (schema unchanged)
**Testing**: CTest `evidence.run_preflight_selftest` (all cases) and `backlog.cap_0272.ac03_run_from_freeze_record`
(same script with `-DCASES=freeze_record`), planted roots, stand-in CLI, no provider
**Target Platform**: Windows, Linux, macOS (portable std::filesystem; no `_WIN32`)
**Project Type**: operator tooling (Qt-free, not mg_core)
**Constraints**: no live or paid run; MG-769 records and the in-root form unchanged
**Scale/Scope**: one option, six refusal paths, ~8 planted cases

## Constitution Check

- Offline default / no silent paid run: tests use the stand-in CLI and planted roots only. PASS
- Reproducibility of runs of record: the in-root form and the 3190b5597 records are untouched. PASS
- Tooling in C++/CMake, no new Python. PASS
- New cmake -P content stays in the existing script (its first line is already `cmake_minimum_required(VERSION 3.25)`). PASS
Post-design: PASS.

## Project Structure

```text
tools/evidence/runner_checks.h        # PreflightOptions.evidenceRecord
tools/evidence/runner_checks.cpp      # registered branch reads the outside record; bin_root against its folder
tools/evidence/run_preflight.cpp      # evidenceRecord() reads it; freeze-head check (not_freeze_head)
tools/evidence/runner_commands.cpp    # run-preflight: --evidence-record, usage/inside-root refusals, bin_root resolution
tools/evidence/run.cpp                # run: the same option and resolution
tests/evidence/run_preflight/run_preflight.cmake   # -DCASES=freeze_record selection + planted cases
tests/evidence/CMakeLists.txt         # registers backlog.cap_0272.ac03_run_from_freeze_record
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # sorted row (tests/evidence is in the core inventory)
tests/governance/interface_index/...  # regenerated (new option in two usages)
```

**Structure Decision**: a shared helper (one function in runner_checks) resolves and validates the record for both
commands so the two cannot drift.
