# Implementation Plan: names from files are plain names for the AI

**Branch**: `feat/b1000-import-2` | **Date**: 2026-12-13 | **Spec**: [spec.md](spec.md)

## Summary

Part 1 (done): one function makes the name for the AI (one line, private words and secrets replaced, then cut); the overview, the chosen part of a song
and the critic's summary use it.

Part 2: the requests that are really sent. One small class, made from a song, knows for each track the name a request uses and finds the track again
from an answer. A plain name is sent as it is, so requests for ordinary songs do not change. Keys, roman numerals and chord names go through one
function. The default instruction of a right-click action is built from fixed words, bars and roles.

## Technical Context

**Language/Version**: C++20, standard library only
**Primary Dependencies**: none
**Storage**: nothing saved changes its format; stored findings hold the sent name, stored notes the track of the song
**Testing**: `backlog.mg_3551.ac01_names_are_plain_for_ai` (overviews) and `backlog.mg_3551.ac02_sent_requests_are_plain` (core, the exact text of each
request); `backlog.mg_3551.ac03_mcp_names_are_plain` (tools for outside assistants)
**Target Platform**: Windows x64, Linux, macOS
**Project Type**: core library and the tool server
**Performance Goals**: the names of a song are worked out once per request, not per note
**Constraints**: requests for plain names stay letter for letter; no registered prompt text and no tool description changes
**Scale/Scope**: four request builders, the check of role answers, the track argument of six tools

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free core, no network: kept. Privacy: redaction stays and comes before the cut; a withheld name stays withheld (FR-010). Notes are not taken from
  the AI. Locks and scope: an answer is turned into the song's track first and then goes through the same checks as before.

No violation to justify.

## Project Structure

```text
include/midigenesis/core/text.h                          readableText, oneLine, cutBetweenLetters (part 1)
include/midigenesis/ai/privacy.h, src/ai/consent/*.cpp   nameForProvider (part 1); withheld names also in their cleaned form
include/midigenesis/ai/sent_names.h                      SentTrackNames, plainValue
src/ai/consent/sent_names.cpp
src/ai/ai.cpp                                            critic's summary; keys and roman numerals on one line
src/orchestration/contextual_actions.cpp                 default instruction
src/orchestration/region_instructions.cpp                request for a region
src/orchestration/roles/role_context.cpp                 task of a role
src/orchestration/context_compression.cpp                summary of the song in it
src/orchestration/song_tools.cpp                         musical tools inside the program
src/orchestration/result_ingestion.cpp                   the track an answer names
src/mcp/resources.cpp, src/mcp/tools/*.cpp               musical tools for outside assistants
tests/core_standalone/plain_names_check.cpp, tests/core_standalone/sent_names_check.cpp, tests/mcp/
```

**Structure Decision**: one class for all requests, so that a new place cannot clean differently and an answer is always read the same way.

## Complexity Tracking

None.
