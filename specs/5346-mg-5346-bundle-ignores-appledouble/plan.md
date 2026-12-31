# Implementation Plan: A bundle export isn't stopped by a Mac's hidden files beside its own files

**Branch**: `feat/g18-small-faults-2` (MG-5346) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

The one function that lists foreign entries of a bundle learns one more kind of system file.

## Technical Context

C++20, Qt-free core. No new dependency, nothing stored, no network. Testing: the bundle safety check with its table of expected lines.

## Constitution Check

Principles I to V: pass (offline; core without Qt; no protection of the person's files is weakened; tests first). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-002 | `src/export/bundle_recovery.cpp` (otherFiles) | the bundle's files are kept apart from its folders; an entry `._NAME` is passed over when `NAME` is such a file, the entry is a regular file and its first four bytes are the mark |
| FR-003 | the same | all places call this function (`exportBundle` three times, `otherFilesInBundle` for the studio and `studio export`) |
| FR-004 | none | no change |

## Project Structure

`specs/5346-mg-5346-bundle-ignores-appledouble/` (spec, plan, research, contracts/system-files.md, quickstart, tasks, checklists);
`src/export/bundle_recovery.{h,cpp}`; `tests/export/bundle_safety/bundle_interrupted_cases.cpp` and `expected.txt`. No data-model.md: nothing is
stored.
