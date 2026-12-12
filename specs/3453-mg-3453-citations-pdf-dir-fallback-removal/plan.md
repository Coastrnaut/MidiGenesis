# Implementation Plan: Citation check drops the old docs/pdf fallback

**Branch**: `chore/lane-d-cleanup` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3453-mg-3453-citations-pdf-dir-fallback-removal/spec.md`

## Summary

Remove the second entry of the default cache-folder list in `scripts/experiments/citations.py`, with a test of the default in the cache group, and prove the report is otherwise byte-identical on planted inputs.

## Technical Context

**Language/Version**: Python 3 (named experiment exception), standard library only

**Primary Dependencies**: none new

**Testing**: `python -I tests/r6/paper/citations/test_citations.py recount|cache|keys|pins`; a before/after comparison of both report files in a planted temporary tree. CTest names for the lead: `governance.r6_citations_*`, `evidence.*sources*`.

**Target Platform**: repository content; all platforms

**Constraints**: no registered input, no real cache, no regenerated record

**Scale/Scope**: 1 code line, 1 test case

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: no build or platform change |
| II Local-first, offline | Pass: no network use |
| III Modular engines, Qt-free core | Pass: no product code |
| V Test-first, evidence | Pass: the new case fails on the old default first (red), then passes |
| VI Honest claims | Pass: the recorded release report stays as it was run |
| VII Provenance, privacy | Pass: no personal data; sealed test-set paths are never opened |

No violation to justify; re-checked after the design below: unchanged.

## Project Structure

```text
specs/3453-mg-3453-citations-pdf-dir-fallback-removal/   spec, plan, research, quickstart, tasks, checklists, analysis, evidence/
scripts/experiments/citations.py                    default cache folder
tests/r6/paper/citations/test_citations.py          one case in the cache group
```
