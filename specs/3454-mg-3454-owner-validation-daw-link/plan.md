# Implementation Plan: Owner validation guide points to the moved DAW page

**Branch**: `chore/lane-d-cleanup` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3454-mg-3454-owner-validation-daw-link/spec.md`

## Summary

Replace the old page path on line 111 of the owner validation guide with the path of the page on main. One line.

## Technical Context

**Language/Version**: Markdown

**Primary Dependencies**: none new

**Testing**: `git diff --numstat` on the guide; `git ls-files` on the named page; the lead runs the owner and documentation checks in the batch gate (`governance.owner_scripts`, `governance.owner_walkthrough`, `docs.`).

**Target Platform**: repository content; all platforms

**Constraints**: no other line changes; the ledger is not edited

**Scale/Scope**: 1 line in 1 file

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains | Pass: no build or platform change |
| II Local-first, offline | Pass: no network use |
| III Modular engines, Qt-free core | Pass: no code |
| V Test-first, evidence | Pass: the check (old path absent, new path tracked, one line changed) is recorded before and after |
| VI Honest claims | Pass: no validation result is stated or changed |
| VII Provenance, privacy | Pass: no personal data; sealed test-set paths are never opened |

No violation to justify; re-checked after the design below: unchanged.

## Project Structure

```text
specs/3454-mg-3454-owner-validation-daw-link/   spec, plan, research, quickstart, tasks, checklists, analysis, evidence/
docs/lab/owner/owner-validation.md   line 111
```
