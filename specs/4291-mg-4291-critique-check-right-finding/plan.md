# Implementation Plan: The critique check compares a sentence with the right finding (MG-4291)

**Branch**: `fix/mg-4291-critique-check` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4291-mg-4291-critique-check-right-finding/spec.md`

## Summary

A finding becomes a fact with its first bar, last bar and track. The matcher chooses the fact by its place first and compares the value afterwards. The step that put one
fact in front of the others before the matcher ran is removed, because the matcher now chooses itself. Every caller goes through the same function, so no caller changes its
labels. A sentence with a track and no place is compared with nothing. Every answer with labels names the version of the checker. The bars of a sentence are read by one
function for the place, the value and the cut between two sentences, in every usual spelling of a range (FR-017).

## Technical Context

**Language/Version**: C++20 (MSVC, presets windows-msvc-ninja)

**Primary Dependencies**: mg_core only; no new library

**Storage**: none. Stored critiques keep their labels and are never judged again

**Testing**: one new test program with planted facts, a made-up song, the MCP tool and the studio command; cases added to the tests of the local critic and of the executable

**Target Platform**: Windows x64 is of record; Linux and macOS build the same code

**Project Type**: core library with a command and an MCP tool

**Performance Goals**: 600 statements in under 1 second, as the existing test asks; the fact set is no longer copied for every sentence

**Constraints**: frozen set of 600 statements with unchanged labels; Qt-free core; output members are only added

**Scale/Scope**: 7 source files, 2 headers, 1 MCP tool, 5 test files, 1 golden answer, 3 lists that follow the MCP schema, 1 page

## Constitution Check

*GATE: checked before Phase 0 and again after Phase 1.*

- I and II, native, offline, deterministic core: plain C++ in mg_core, same input gives the same bytes. PASS
- III, optional integrations: no connection is added; the tests use stand-ins. PASS
- V, honest verification: each acceptance point has a test and a planted fault; nothing is called passed before a log shows it. PASS
- VI, no unsupported claims: the check still says "support by measured facts", not quality. PASS
- VII, privacy: no new data leaves the program. PASS

## Project Structure

### Documentation (this feature)

```text
specs/4291-mg-4291-critique-check-right-finding/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/located-facts.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/critique_check_match.h    first bar, last bar and track of a fact
src/orchestration/critique_check_match.cpp                  choice by place, then value; reading bars and track from JSON
include/midigenesis/orchestration/critique_check_guard.h    the description of the choice
src/orchestration/critique_check.cpp                        the spellings of a range of bars
src/orchestration/critique_check_guard.cpp                  findings keep bars and track; printed facts carry them; the reordering is removed
src/orchestration/critique_evidence.cpp                     the source names the finding's own bars; the error rates name the version
src/orchestration/independent_critic.cpp                    a report with checked text names the version
src/cli/studio/studio_critique_check.cpp, studio_critique_consistency.cpp   the version in the answers and their descriptions
src/mcp/tools/critique_check_tools.cpp                      the input accepts bars and track of a fact; the output names the version
docs/cli/README.md                                          "Evidence behind a critique": how a place is compared
tests/r6/critique/check/right_finding_check.cpp             new: facts, song, MCP tool, studio command
tests/cli/studio/critique/critique_check.cpp, critique.cmake   the marks on a local model's comment; registration
tests/r6/critique/check/critique_sources.cmake              facts with bars and the version through the executable
tests/r6/critique/check/golden-check.json, tests/r6/critique/consistency/r6_critique_consistency.cmake   the version
tests/fixtures/mcp/interop/tools.catalog.txt, tests/cli/studio/toolsafety/census.golden.json, tests/ai/boundary/free-text-fields.tsv
tests/resources/generated/reference/cli/command-catalog.md  written by the program: the new member of three answers
```

**Structure Decision**: the rule lives in the matcher alone. A caller that hands over facts cannot forget it. What a sentence says is read in the splitter alone.

## Complexity Tracking

None.
