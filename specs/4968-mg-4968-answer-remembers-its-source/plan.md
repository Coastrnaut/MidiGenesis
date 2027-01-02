# Implementation Plan: A motif answer remembers the bars it was made from (MG-4968)

**Branch**: `feat/mg-4967-4968-moved-section` | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

## Summary

One small file writes and reads the source bars in the text of the stored version and compares them. The acceptance on the command line, the list of proposals, the
promotions and the window ask it.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `contextFindings` (MG-1238), `prepareReapplication` (MG-1633), `checkProposal` (MG-3050), `changedSinceDraft`
(MG-4737) | **Storage**: unchanged; the existing scope text of the version | **Testing**: CTest: the real studio commands on songs in memory, the real window
offscreen | **Target Platform**: Windows x64 first; no platform code | **Project Type**: library, command line, window | **Performance Goals**: at most two more
version reads per stored answer on a newer song | **Constraints**: no stored record is rewritten | **Scale/Scope**: one new file, four callers

## Constitution Check

- I Platforms: no platform code. PASS.
- II Qt-free core: the rule is in the Qt-free library; the panel only passes its source bars. PASS.
- III Offline and consent: nothing is sent. PASS.
- V Honest verification: planted faults per story. PASS.
- Workspace: refusals change nothing in the song. PASS.
- Re-check after design: no violation.

## Project Structure

```text
include/midigenesis/workspace/answer_source.h, src/workspace/answer_source.cpp   # the text, reading it back, the comparison
src/cli/studio/studio_motif.cpp                                                  # writes the text
src/cli/studio/studio_proposals.cpp                                              # refuses on acceptance
src/workspace/stale_parts.cpp                                                    # state in the list of proposals
src/workspace/changed_since_draft.cpp                                            # the sentence of promotions
include/midigenesis/workspace/stale_edit.h, src/workspace/stale_edit.cpp         # preparing a part again
src/gui/develop_idea_panel.h, src/gui/develop_idea_panel.cpp                     # the window
```

**Structure Decision**: a file of its own, because five places use the rule.
