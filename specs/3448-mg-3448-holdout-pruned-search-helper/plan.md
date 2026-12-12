# Implementation Plan: Holdout-pruned repository search helper

**Branch**: `specs/checkers-3444-2769` (ledger MG-3448) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3448-mg-3448-holdout-pruned-search-helper/spec.md`

## Summary

A new `mg_repo_check search` subcommand walks the folders itself and decides by each folder's name before listing it.
It uses no git pathspec, so the empty-result trap cannot occur. Its self-test runs on planted temporary trees with a
recorder of every listed folder and opened file.

## Technical Context

**Language/Version**: C++20, standard library only (no process start, as every mg_repo_check subcommand)
**Primary Dependencies**: `tools/repo_check/repo_check.h` (registry, TempTree, Cases)
**Storage**: none (read-only)
**Testing**: CTest `governance.repo_search_selftest`
**Target Platform**: Windows x64; Linux and macOS CI
**Project Type**: repository tool, not installed
**Performance Goals**: whole-repository text search under 60 s
**Constraints**: read-only; no holdout path listed, opened or printed; plain text only
**Scale/Scope**: one source file of about 200 lines, one test

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ in an existing tool |
| II Local-first, offline, deterministic | Pass: local, read-only, sorted output |
| III, IV | n/a |
| V Test-first, evidence-backed | Pass: planted trees first |
| VI Honest quality claims | Pass: an empty result states what was searched |
| VII Provenance, privacy, licence | Pass: protects the sealed files; left-out paths only counted |

Post-design re-check: unchanged (pass).

## Design

1. One pure function says whether a folder or file name is left out, given whether the walk is below top-level `out`.
2. The walk goes from the repository root down to the start folder one name at a time: it lists the parent, finds the
   entry with that name (ignoring letter case) and applies the rule before entering. Short Windows names and `..`
   therefore never reach a folder: they are not entries, and the start is refused.
3. Below the start folder it lists folder by folder, applies the rule, does not follow links, and leaves out the
   top-level folders `build`, `out`, `.claude` and `.git` unless the start folder is inside them. `.git`, `node_modules`
   and `__pycache__` are left out at every level, as in the tool's existing file list.
4. Files: the first 8 KiB decide whether it is binary (a zero byte); text files are searched line by line.
5. Listing and opening go through two small functions that the self-test can replace, to record every call and to
   play a file that cannot be opened.

## Project Structure

```text
specs/3448-mg-3448-holdout-pruned-search-helper/  (spec, plan, research, quickstart, contracts/search.md, tasks)
tools/repo_check/checks/repo_search.cpp                      # new
tools/repo_check/checks/holdout_seal.h, holdout_sealed.cpp   # the shared holdout folder name has one definition
tools/repo_check/utf8_arguments.manifest, CMakeLists.txt     # Windows: search text outside ASCII arrives unchanged
tests/repo_check/batches/repo-search.cmake                   # new, registers the self-test
tests/repo_check/parity/repo-search.json                     # new, required by batch-parity
tests/governance/repo_structure/repo_check_subcommands.txt   # + search
tests/governance/dispositions.json, tests/test-audit.tsv     # + the new test
```

**Structure Decision**: one check file, as the tool's header describes. No data-model.md: there is no stored data.

## Complexity Tracking

None.
