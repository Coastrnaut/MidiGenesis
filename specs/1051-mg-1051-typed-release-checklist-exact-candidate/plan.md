# Implementation Plan: Typed release checklist and exact-candidate binding (MG-1051)

**Branch**: `round8/mg-1036-1052-select-release` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1051-mg-1051-typed-release-checklist-exact-candidate/spec.md`

## Summary

A typed checklist (`tools/release/checklist.json`: schema, version, evidence-kind vocabulary with allowed recorders,
fifteen §8 areas with required kinds), a Qt-free `mg_repo_check release-checklist` subcommand (`--validate`,
`evaluate`) that binds every evidence record to one candidate commit and tree state, applies the stale, rerun and
recorder rules, derives the verdict and the owner-authorization decision (merge, release, tag; RR4 for tags read from
the git directory files), and a CMake driver (`cmake/release_candidate.cmake`, modes bind and evaluate) that supplies
HEAD, cleanliness and the git directory, and writes evidence records with copied files and digests. The MG-571 tool is
untouched.

## Technical Context

**Language/Version**: C++20 (mg_repo_check, mg_core JSON reader, the oracle SHA-256 already linked); CMake 3.25+ script
**Primary Dependencies**: git (rev-parse, status --porcelain), CMake `file(SHA256)`, `string(JSON)`
**Storage**: checklist data tracked under tools/release/; evidence records in a caller-named folder (default
`.autonomy/evidence/release/<candidate>/`, local and gitignored)
**Testing**: `governance.r8_release_checklist_selftest` (planted cases), `governance.r8_release_checklist_data`
(validate the real file), `governance.r8_release_candidate` (planted git repository, driver end to end)
**Target Platform**: Windows x64 of record; portable C++/CMake
**Project Type**: release governance tooling
**Performance Goals**: none (no timing)
**Constraints**: no process start in mg_repo_check; no git change (refs, index, work tree); no docs read; MG-571 tool,
report and tests unchanged; no tag, push, merge or release
**Scale/Scope**: 15 areas, about 15 evidence kinds, tens of records per candidate

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS
- II Local-first, offline: no network; records local. PASS
- III Modular engines: tooling only. PASS
- IV MIDI correctness: not affected. PASS
- V Test-first: three checks registered first, failing before the subcommand, data and driver exist. PASS
- VI Honest quality: not_run, unavailable, stale, passed_on_rerun and blocker are never a pass; recorders declared,
  not authenticated, stated in every report. PASS
- VII Provenance and privacy: records hold commit ids, digests and the owner's quoted decision; no credentials. PASS
- Release authority (OD-4, owner 2026-12-08 tag decision): the engine only reports; HOLD without a recorded owner
  authorization. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/1051-mg-1051-typed-release-checklist-exact-candidate/  plan, research, data-model, quickstart, contracts/release-checklist.md, tasks
tools/release/checklist.json                       # new: typed checklist v1 (15 areas)
tools/repo_check/checks/release_checklist.cpp      # new: release-checklist subcommand
cmake/release_candidate.cmake                      # new: bind / evaluate driver
tests/repo_check/batches/r8-g11.cmake              # adds the three tests (group batch file)
tests/governance/r8/release_candidate.cmake        # new: planted end-to-end check
```

**Structure Decision**: a new check file instead of editing release_readiness.cpp keeps the MG-571 port byte-stable;
the batch file is the group's own (S1 rule).

## Complexity Tracking

No constitution violations.
