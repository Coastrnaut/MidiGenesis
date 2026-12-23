# Implementation Plan: Holdout-pruned repository search helper

**Branch**: `specs/checkers-3444-2769` (ledger MG-3448) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3448-mg-3448-safe-search/spec.md`

## Summary

A new `mg_repo_check search` subcommand asks git for its list of tracked files, drops every path the two name rules
refuse, and searches the rest. It gives git no path pattern, so the empty-result trap cannot occur. Its self-test runs on
planted temporary trees with a recorder of every opened file.

## Technical Context

**Language/Version**: C++20, standard library; git is started through `mgledger::runGit`, as round-wording does
**Primary Dependencies**: `tools/repo_check/repo_check.h` (registry, TempTree, Cases)
**Storage**: none (read-only)
**Testing**: CTest `governance.repo_search_selftest`
**Target Platform**: Windows x64; Linux and macOS CI
**Project Type**: repository tool, not installed
**Performance Goals**: whole-repository text search under 60 s
**Constraints**: read-only; no holdout path listed, opened or printed; plain text only
**Scale/Scope**: one source file of about 400 lines, half of it planted cases, one test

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

1. Two pure functions decide by path: the holdout rule (each folder or file name without its signs, in small letters,
   contains the word; three exact paths are the exceptions) and the key-file rule (the names of `.gitignore`).
2. Before git is asked: the root is resolved, and the root and the start folder are checked with the holdout rule.
3. Git then answers three questions: is the root the top folder of a checkout, is the repository's first commit in its
   history, and which files are tracked. If any answer fails, nothing is searched.
4. The start folder only selects paths of that list. It is never looked up on disk, so a link or a short Windows name
   cannot lead elsewhere. A tracked path that is a link on disk, or lies behind one, is skipped.
5. Files: the first 8 KiB decide whether it is binary (a zero byte); text files are searched line by line.
6. The checkout test, the list and the opening of files are small functions that the self-test can replace, to record
   every call. One planted case uses a real temporary git repository with the real functions.

## Project Structure

```text
specs/3448-mg-3448-safe-search/  (spec, plan, research, quickstart, contracts/search.md, tasks)
tools/repo_check/checks/repo_search.cpp                      # new
tools/repo_check/checks/holdout_seal.h, holdout_sealed.cpp   # the shared holdout folder name has one definition
cmake/utf8_arguments.manifest (moved by MG-3462), tools/repo_check/CMakeLists.txt # Windows: search text outside ASCII arrives unchanged
tests/repo_check/batches/repo-search.cmake                   # new, registers the self-test
tests/repo_check/parity/repo-search.json                     # new, required by batch-parity
tests/governance/repo_structure/repo_check_subcommands.txt   # + search
tests/governance/dispositions.json, tests/test-audit.tsv     # + the new test
```

**Structure Decision**: one check file, as the tool's header describes. No data-model.md: there is no stored data.

## Complexity Tracking

None.
