# Implementation Plan: Re-proof of prototype factory songs and title steps on the gated build (MG-3680)

**Branch**: `feat/mg-3680-gated-reproof` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

`midigenesis factory reprove --plan FILE --out DIR` re-runs the MG-3657 post-step computation in memory on each archived
reply (songs) and re-builds each title step's MIDI from its chart (steps), compares the results with the archived records
(numbers at 1e-12 relative to size, everything else exactly), records the made, scored and re-proving builds with their
binary hashes, keeps each source's purpose, lists made/scored build splits, and writes one write-once report
`reprove.json` (`mg.factory.reprove/1`). Nothing is sent to a model and no song folder is written.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: mg_core only (chart check and builder MG-3593/MG-3571, factory judge, MG-3659 record, MG-3652
binding check); no Qt, no network
**Storage**: files: the plan JSON, song folders (read only), the report folder (write once)
**Testing**: core standalone check `core.factory_reprove` (mg_core_tests), CLI script test `cli.factory_reprove`
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: CLI and core library
**Performance Goals**: a song re-proof costs about one post-step (well under a second per attempt on dev fixtures)
**Constraints**: Qt-free core; deterministic; no child process; std::stable_sort only in new code
**Scale/Scope**: plans up to 10000 items, 16 MiB

## Constitution Check

- I. Native toolchains: plain C++20 in mg_core, no new `_WIN32`. PASS.
- II. Offline, deterministic core: re-runs pure computations on archived bytes; no provider, network or child process.
  PASS.
- III. Modular: the post computation is extracted into one shared in-memory function used by both `postReply` and the
  re-proof (no copy); the re-proof module sits in src/orchestration beside the post-step; the CLI only parses and prints.
  PASS.
- V. Honest verification: planted fixtures for every quarantine code; dev and synthetic fixtures only. PASS.
- VI. No unsupported claims: the report states reproved or quarantined with differences; it never grants credit or changes
  a purpose. PASS.
- VII. Provenance: build identity is `version@commit` plus executable sha256; no user paths are added beyond the plan's
  relative paths. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3680-mg-3680-gated-reproof/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/reprove-cli.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/factory_post.h     # + computeAttempt (shared in-memory post computation)
src/orchestration/factory_post.cpp                   # postReply split: compute, then write files and events
include/midigenesis/orchestration/factory_reprove.h  # plan, compare, reprove API (new)
src/orchestration/factory_reprove.cpp                # (new)
src/cli/factory_post_cli.cpp                         # `factory reprove` subcommand
src/cli/main.cpp                                     # dispatch `factory reprove` to the post CLI
tests/core_standalone/factory_reprove_check.cpp      # core.factory_reprove (new)
tests/core/CMakeLists.txt                            # registration
tests/cli/factory_reprove.cmake                      # cli.factory_reprove (new)
tests/cli/CMakeLists.txt                             # registration
docs/cli/README.md                                   # section "Factory re-proof (MG-3680)"
```

**Structure Decision**: the shared computation stays in factory_post.cpp (it owns the post record layout); the re-proof
module only orchestrates and compares, so a change to the post record changes both paths at once.

## Complexity Tracking

None.
