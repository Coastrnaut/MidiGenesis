# Implementation Plan: Issue report keeps heard excerpt (MG-1512)

**Branch**: `feat/w1-g004-evidence` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Add `mg_evidence issue-report add|list`: append a person `listen` event to a factory song record with data {text, excerpt {from_s, to_s}, renderer, heard_utc, revision {path, sha256}}, through mg::factory::appendEvent, after checking the range against the MIDI length and the revision against the disk; list them back.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_core (Qt-free: JSON, sha256, factory song record MG-3659, SMF reader and tempo map), mg_evidence_lib

**Storage**: files in the folders the musician names; nothing else

**Testing**: CTest `backlog.cap_0170.ac01_issue_report_keeps_excerpt` (label `evidence`), driven by `mg_evidence_musician_test` in tests/evidence/musician/

**Target Platform**: Windows x64 of record; Linux and macOS dev builds

**Project Type**: CLI command of the `mg_evidence` tool (the experiment runner)

**Performance Goals**: a batch of 200 songs in under 10 s on the dev machine (reads only small record files)

**Constraints**: Qt-free, offline, no provider contact, no child process, portable standard C++ (tooling-portable rule)

**Scale/Scope**: one command, one source file, one test case

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++/CMake only, no new language | Pass |
| II Local-first, offline, deterministic core | no network, no provider, mg_core untouched or Qt-free use only | Pass |
| III Modular engines | a new command in mg_evidence, registered in commands.cpp | Pass |
| IV Verified MIDI correctness | the song length comes from the product's SMF reader and tempo map | Pass |
| V Proportionate verification | one planted CTest proving the acceptance, plus the refusals | Pass |
| VI Honest quality claims | the report states facts from records, never a quality judgement | Pass |
| VII Provenance and privacy | the author is a person name the musician gives; the event passes the record's secret scan | Pass |

Post-design re-check: unchanged, all pass. No complexity to justify.

## Project Structure

### Documentation (this feature)

```text
specs\1512-mg-1512-experiment-runner-mg-evidence-musician-persist/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/evidence/musician/song_folder.h, song_folder.cpp   # shared: song folder list, record scan (MG-1511/1512/1515/1516)
tools/evidence/musician/issue_report.cpp                        # this feature's command
tools/evidence/commands.h, commands.cpp, CMakeLists.txt   # registration
tests/evidence/musician/test_musician.cpp                 # planted song folders, one case per acceptance test
tests/evidence/CMakeLists.txt                             # CTest backlog.cap_0170.ac01_issue_report_keeps_excerpt
```

**Structure Decision**: one group folder `tools/evidence/musician/` for the five musician commands of group G004, one test
program for all five, one CTest per acceptance test name.

## Complexity Tracking

None.
