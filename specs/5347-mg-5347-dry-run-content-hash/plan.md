# Implementation Plan: A dry run names the content hash that the real run stores

**Branch**: `feat/g18-audit-faults-3` (MG-5347) | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

The dry run of lyric fit no longer returns early: it commits into the scratch copy and gives the two hashes. The repeat test compares hashes for four
more commands.

## Technical Context

C++20, Qt-free core. No new dependency, no new stored data, no network. Testing: core.mg4123.cli and cli.r6_studio_repeat_identity.

## Constitution Check

Principles I to V: pass (offline; core without Qt; the person's song is untouched by a dry run; tests first). Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 to FR-005 | `src/cli/studio/studio_lyric.cpp` (cmdLyricFit) | the early return goes; `revision`, `token` and `sequence` are set only for a real run |
| FR-001 | the same, the output's description | says which fields are absent on a dry run; `tests/resources/generated/reference/cli/command-catalog.md` repeats it |
| FR-006 | `tests/cli/studio/parity/parity_check.cpp` | a dry-run case has a hash always and a report as an extra |
| FR-007 | none | no change in `studio_private.cpp` |

## Project Structure

`specs/5347-mg-5347-dry-run-content-hash/` (spec, plan, research, contracts/dry-run-answer.md, quickstart, tasks, checklists);
`src/cli/studio/studio_lyric.cpp`; `tests/cli/studio/lyric/mg4123_lyric_fit_cli_check.cpp`; `tests/cli/studio/parity/parity_check.cpp`. No
data-model.md: nothing is stored.
