# Implementation Plan: A part made for one section is not placed under another without a word (MG-4967)

**Branch**: `feat/mg-4967-4968-moved-section` | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

## Summary

One pure rule says which of some bars have another section, or other music, than before. The shared comparison of a proposal's context, the
rule for candidates of the approval inbox, and the notice of a promotion all use it.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: `contextFindings` and `checkStaleCandidate` (MG-1238, MG-2169), `conflictsBetween`
(MG-365), `changedSinceDraft` (MG-4737) | **Storage**: unchanged; an inbox outcome is stored as before with one more kind of reason |
**Testing**: CTest: a core check of the rule, the studio and MCP commands on a stored song, the real approval inbox panel |
**Target Platform**: Windows x64 first; no platform code | **Project Type**: library, command line, studio | **Performance Goals**: linear in
the notes per compared bar; songs without sections compare each bar with every bar once | **Constraints**: no new answer without a moved
section | **Scale/Scope**: one new file, three users

## Constitution Check

- I Platforms: no platform code. PASS.
- II Qt-free core: the rule is in the Qt-free library; the window shows its text. PASS.
- III Offline and consent: no connection, nothing is sent. PASS.
- V Honest verification: synthetic songs, a planted fault for each user of the rule. PASS.
- Workspace: refusals store nothing; the candidate stays. PASS.
- Re-check after design: no violation.

## Project Structure

```text
include/midigenesis/workspace/moved_section.h, src/workspace/moved_section.cpp   # the rule and its words
include/midigenesis/workspace/stale_proposal.h, src/workspace/stale_proposal.cpp # the form finding carries the move
src/workspace/stale_edit.cpp                                                     # its words for a person
src/orchestration/conflict_resolution.cpp                                        # inbox and task routes
src/workspace/changed_since_draft.cpp, src/gui/promotion_notice.cpp              # promotions
```

**Structure Decision**: one rule for all routes, so that they cannot disagree.
