# Implementation Plan: Documentation count and link checks

**Branch**: `round8/mg-1054-1058-findings` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1053-mg-1053-documentation-count-link-checks/spec.md`

## Summary

Add the `mg_repo_check docs-count` subcommand: classify every repository file (document, exempt by rule, unknown,
other), count documents against a limit (default 39) over the whole tree, check counted Markdown links offline
(local file and anchor through the existing `brokenLinks` helper, plus source-commit ids in GitHub blob/tree/commit
links), require spec absence and well-formed citations, and refuse product reads of counted documents from an MG-1006
reads file. Proven by a self-test on planted TempTree roots and one disposable-git-repository CMake test for citation
reachability. Not registered on the live tree (F43 wires that).

## Technical Context

**Language/Version**: C++20 (mg_repo_check, Qt-free, standard library + mg_core JSON helpers)

**Primary Dependencies**: tools/repo_check helpers (listFiles, readText, markdownLinks, brokenLinks, TempTree,
runCaptured, Reporter); MG-1006 `read-trace` reads.tsv format (`reader\tpath\tstatus\tdynamic_only`)

**Storage**: none; optional `--out DIR/counted.txt`

**Testing**: `governance.r8_docs_count_selftest` (mg_add_repo_check ... --self-test), `governance.r8_docs_spec_absence_fixture`
(cmake -P script with git in a disposable repository under the build tree); both registered in
`tests/repo_check/batches/r8-g12.cmake` (globbed, so no shared registration list is edited)

**Target Platform**: Windows x64, Linux, macOS (portable C++ and CMake; no cmd/powershell)

**Project Type**: repository tooling

**Performance Goals**: a tree of 20,000 files classified in under 5 s (one pass, reads only candidate prose files)

**Constraints**: offline, no process start in the check, read-only except `--out`; never reads out/, build/, .git/,
.claude/ build trees or r6-holdout* (listFiles pruning plus an explicit r6-holdout skip)

**Scale/Scope**: one new check source, one batch file, one CMake script

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| C++/CMake tooling (no new Python) | check in C++, test driver in CMake | PASS |
| Offline default | no network; external links listed as not checked | PASS |
| Holdout never touched | walk prunes r6-holdout*; planted roots only | PASS |
| Evidence honesty | live-tree count not claimed; planted proofs only | PASS |
| Qt-free tooling | repo_check links no Qt | PASS |

## Project Structure

```text
tools/repo_check/checks/docs_count.cpp          # new subcommand + self-test
tests/repo_check/batches/r8-g12.cmake           # registrations (new batch, globbed)
tests/repo_check/parity/r8-g12.json             # batch parity record (governance.r6_repo_check_batch_parity)
tests/governance/r8/docs_spec_absence.cmake     # disposable git repository: citation reachability
```

**Structure Decision**: one check file plus one batch and one script; disjoint from MG-1054..1058 and from the other
G2/G12 files.

## Complexity Tracking

None.
