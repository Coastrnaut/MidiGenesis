# Implementation Plan: Stale-reference scan of engineering docs and code comments

**Branch**: `chore/lane-d-cleanup` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3455-mg-3455-engineering-stale-reference-scan/spec.md`

## Summary

Scan the scope, class every hit, fix the live pointers and instructions whose new place is known, and commit the table.

## Technical Context

**Language/Version**: Markdown, JSON text, and comment lines in C++, CMake and Python

**Primary Dependencies**: none new

**Testing**: second scan after the fixes; a check that every changed code line is a comment line; a count of round words per area before and after. CTest names for the lead are listed in evidence/README.md.

**Target Platform**: repository content; all platforms

**Constraints**: comment text only in code; no record, spec, frozen or registration file; no file of the documentation-move branch

**Scale/Scope**: about 11,000 hits, about 20 lines fixed

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: no build or platform change |
| II Local-first, offline | Pass: no network use |
| III Modular engines, Qt-free core | Pass: comments only, no code token changes |
| V Test-first, evidence | Pass: the scan is repeated after the fixes and its counts must match the table |
| VI Honest claims | Pass: history is not rewritten; old commands in records stay as they were run |
| VII Provenance, privacy | Pass: no personal data; sealed test-set paths are never opened |

No violation to justify; re-checked after the design below: unchanged.

## Project Structure

```text
specs/3455-mg-3455-engineering-stale-reference-scan/   spec, plan, research, quickstart, tasks, checklists, analysis, evidence/
docs/lab/engineering/...     living pages with a stale pointer
src/, tests/                 comment lines with a stale pointer
```

## Design

- **Scan**: lines come from `git grep` on the base revision, with every path holding the sealed test-set name left out.
  A reference is a text that starts with a top-level repository folder and a slash, or a backticked run of 7 to 40
  hexadecimal characters with a letter and a digit. Brace lists are expanded and `*` is matched. In code files only
  comment text (and Python doc strings) counts.
- **Classes**: [data-model.md](data-model.md).
- **Fix rule**: the new place must be a tracked file that clearly continues the old one (same name, or named as its
  successor in the code).
- **Pins**: before an edit, the file's sha256 (both line endings) and blob id are searched in the repository; a file
  pinned by a live check is not edited.
