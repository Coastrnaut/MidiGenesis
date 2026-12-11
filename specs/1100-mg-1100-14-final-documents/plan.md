# Implementation Plan: The final documents (manual volumes)

**Branch**: `specs/r8-next2` (spec folder `specs/1100-mg-1100-14-final-documents`) | **Date**: 2026-12-11 |
**Spec**: [spec.md](spec.md)

## Summary

Parked work: implemented only after the next release candidate and the X06 closeout. Write 8 plain-Markdown volumes
under `docs/` (plus 1 reserve slot) from MG-1099's merge dispositions, edit README.md for the first song, fold the test
READMEs into `docs/testing.md`, and prove every command block with one documentation command check
`cmake/docs_commands.cmake` that is run by hand or by the separate docs CI job, never as a CMake target, CTest, test
preset or gate step (CLAUDE.md documentation rule). The check extracts `sh`/`powershell` blocks, runs them under the
offline probe against the qualified candidate's Release binaries on a clean temporary profile, validates `mgl` blocks
with the MGL validator, looks up MCP tool names in the registry, and recomputes composer MIDI digests. Count and links
come from MG-1053; native independence from MG-1052's disposable-candidate read trace.

## Technical Context

**Language/Version**: Markdown; CMake script mode for the command check (no Python, no Sphinx)

**Primary Dependencies**: MG-1099 disposition list and count record; MG-1053 count/link check; MG-1052 disposable
candidate (docs-absent build and read trace); `mg_repo_check offline-probe watch`; the CLI's MGL validate command; the
MCP tool registry schema under resources

**Storage**: Markdown files under `docs/`; check output in the build tree (never committed)

**Testing**: the command check (manual or docs CI), MG-1053 count/link checks, MG-1052 trace; planted negatives
(stale command, invented MCP tool, unbacked quality label, publication claim) kept as check self-test inputs in the
docs CI job

**Target Platform**: Windows of record for the command run; the check is portable CMake

**Project Type**: documentation

**Performance Goals**: n/a

**Constraints**: at most 9 new files; total at most 39 (MG-1099); start after the next RC and X06; no product read of
volumes; research text untouched; parked plan and this folder never deleted (MG-1099 amendment 002)

**Scale/Scope**: 8 volumes, README edits, about 48 test/script READMEs folded (MG-1099 count record step 4)

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains: CMake script, no Python, no generator | pass |
| II Offline: command blocks run under the offline probe, no key | pass |
| VI No unsupported claims: quality labels need a MG-1097 row; every command proven on the candidate | pass |
| VII Licence and provenance: THIRD_PARTY_NOTICES unchanged; sources section per volume | pass |
| Documentation rule (CLAUDE.md 2026-12-09/10): not a CMake target, build, test-preset or gate step; parked until after the next RC | pass |

Post-design re-check: pass.

## Project Structure

```text
docs/user-guide.md  docs/composer-guide.md  docs/reference.md  docs/engineering.md
docs/testing.md     docs/history.md         docs/samples.md    docs/research-guide.md
README.md                                   (first-song section edited)
cmake/docs_commands.cmake                   command check (manual / docs CI only)
.github/workflows/docs-ci.yml               existing or MG-1053 docs job gains one step (not a product CI step)
```

**Structure Decision**: flat `docs/` volumes as clarified; the command check sits in `cmake/` beside other scripts
but is never included by CMakeLists.txt.

## Complexity Tracking

None.
