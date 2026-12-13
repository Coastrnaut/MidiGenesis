# Implementation Plan: Research register check reads the feature ids from the ledger

**Branch**: `feat/b1000-cleanup-b` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`mg_repo_check research-register` gets its allowed ids from `.autonomy/ledger.json` in place of a fixed number plus the
amendment spans of the Round 6 id map. The messages say "not in the ledger". The self-test gains cases for MG-1140, the
id after the last one, an id in a gap and a missing ledger.

## Technical Context

**Language**: C++20, Qt-free tool `mg_repo_check`. **Input**: the ledger (about 10 MB of JSON, 3,531 features), read once per
run and once in the self-test. **Testing**: the check's own self-test, CTest `governance.research_register`, plus the
committed register. **Constraints**: the output of the committed register stays the same line for line.

## Constitution Check

| Principle | Result |
|---|---|
| I Toolchains | PASS: CMake and C++ only; no platform difference |
| II Offline core | PASS: no product code, no network |
| V Test first, evidence | PASS: planted cases are written with the change and compiled; they run later |
| VI Honest claims | PASS: nothing is called passed; the tests run in the one full run |
| VII Provenance | PASS: no outside material |

Checked again after the design: no change.

## Project Structure

### Documentation (this feature)

spec.md, plan.md, research.md, data-model.md, contracts/output.md, quickstart.md, checklists/, tasks.md, analyze.md.

### Source Code (repository root)

```text
tools/repo_check/checks/research_register.cpp   ledger reader, scope, messages, self-test cases
```
