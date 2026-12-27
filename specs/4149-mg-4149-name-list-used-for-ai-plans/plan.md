# Implementation Plan: MG-4149 The person's list of artist and song names is used for every AI plan

**Branch**: `fix/name-list` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

A small reader finds and reads the name list file. The studio window and `studio song create` call it just before they ask an AI and hand
the names to the planner, which already carries a list to every check (MG-1977). The repair field uses the same options as the planner.
A file that cannot be read stops the question.

## Technical Context

**Language/Version**: C++20, Qt 6 for the window | **Dependencies**: the plan check of MG-1977, the planner of MG-593, the refused plan of
MG-624 | **Storage**: one plain text file of the person, read only; no stored format changes | **Testing**: `ai.name_list` (Qt-free),
`cli.studio_song_name_list`, a case in the refused plan window test | **Target Platform**: Windows x64 of record, Linux and macOS |
**Constraints**: no MGL grammar or schema revision; no name in any stored record beyond the plan's own words; without a file every request
and record stays byte for byte | **Scale**: at most 256 KiB of names against at most 64 KiB of plan

## Constitution Check

- Qt-free core: the reader and the scan are in mg_core. PASS.
- Offline default: a file is read; nothing is sent that was not sent before, and less when the list cannot be read. PASS.
- No artist imitation: this feature carries out the rule. PASS.
- Privacy: the list is read into memory and is never written; tests search every stored record for it. PASS.
- Fixture preservation: no hash, request or stored format changes without a list. PASS.

Checked again after the design below: unchanged.

## Project Structure

```text
include/midigenesis/workspace/name_list.h, src/workspace/name_list.cpp    where the list is and how it is read
include/midigenesis/workspace/consent_store.h, consent_store.cpp          the settings folder as a function of its own, used by both
src/orchestration/plan_artist_scan.cpp                                    letters with an accent at the edge of a match
include/midigenesis/orchestration/llm_song_plan.h, llm_song_plan.cpp      one function makes the options of a local repair check
include/midigenesis/orchestration/long_plan.h, long_plan.cpp              the list for a plan made in several steps
src/gui/ai_song_flow.h, ai_song_flow.cpp, studio_shell.cpp                the window
src/cli/studio/studio_song.cpp                                            studio song create
tests/mgl/name_list_check.cpp, tests/mgl/plan_artist_scan_check.cpp       ai.name_list, ai.plan_artist_scan
tests/cli/studio/song/name_list_check.cpp                                 cli.studio_song_name_list
tests/mgl/long_plan_outline_check.cpp                                     a plan made in several steps
tests/CMakeLists.txt                                                      no test uses the list of the computer it runs on
tests/gui/test_refused_plan_view.cpp                                      the window: refused, repaired, unreadable
docs/cli/README.md, docs/guides/ai-composer.md                          where the list goes
```

Not changed on purpose: the offline planner, the recorded experiments (`plan_rule_arms.cpp`), the plan editor.

## Complexity Tracking

None.
