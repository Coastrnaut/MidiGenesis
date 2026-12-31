# Implementation Plan: Writing a bar again keeps the early first note of the next bar

**Branch**: `feat/mg-5403-5404-early-note` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

**Input**: `specs/5404-mg-5404-rewritten-bar-early-note/spec.md`, readings in [research.md](research.md)

## Summary

A small header beside the rule of MG-5403 answers "does this note belong to these bars" and fits new notes beside the kept ones. Every
way in uses it for removing, writing and checking. A phrase change of a plan patch carries the number of its rule, so stored rounds are
made again as they were. The evolution comes as a second step with its own rule number in the settings of a run. MG-5403 and this feature
join together, never MG-5403 alone.

## Technical Context

**Language/Version**: C++20 (MSVC; GCC and Clang in CI)

**Primary Dependencies**: `mg_core` only (no Qt, no network)

**Storage**: one new optional field in the patch text (`early_notes`); one in the settings of an evolution run. No song format changes

**Testing**: CTest, new core program `owned_bars_check`, one user path with the real program

**Target Platform**: Windows x64 (record), Linux and macOS (CI)

**Project Type**: core library and the programs on it

**Performance Goals**: one comparison more for each note; no new pass over a song

**Constraints**: request texts and tools for a provider stay byte-identical; only the patch help of four MCP tools changes (FR-010)

**Scale/Scope**: 1 new header, about 12 changed files, 2 new tests

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ only, core without Qt | pass |
| II Local-first, deterministic core | a pure function of ticks and the bar map | pass |
| III Safe optional integrations | no send, no new request text (FR-010) | pass |
| IV Verified MIDI correctness | no lost note, no overlap on one pitch (FR-005), locks win (FR-006) | pass |
| V Proportionate verification | one planted fault for each acceptance line, not run before the owner's yes | pass |
| VI Honest quality | changed sound and golden values are named; the owner is asked first | pass |
| VII Provenance and privacy | the rule of a change is stored with it (FR-007) | pass |

Checked again after the design: unchanged.

## Design

| FR | Place | Change |
|---|---|---|
| FR-001, FR-002, FR-004 | `include/midigenesis/core/owned_bars.h` (new) | `OwnedBars`, `ownedBars(song, begin, end)`, `contains(note)` |
| FR-005 | same | `fitBesideKept(fresh, kept, range)` |
| FR-002, FR-006 | `src/generators/edit.cpp` | removal, `checkScopedResult`, `inScopeDifference`. `crossingKept` leaves out what is removed |
| FR-003 | `src/generators/scoped_write.cpp` | selection edits; an edge between bar lines goes by the start tick |
| FR-003, FR-005 | `src/generators/motif_develop.cpp`, `src/generators/pipeline.cpp` | removal; new notes fitted |
| FR-003, FR-005 | `src/workspace/take_comp.cpp` | the same bars are taken from the take and removed from the comp |
| FR-003 | `src/pianoroll/clipboard.cpp`, `src/workspace/stale_proposal.cpp` | replaced, moved and placed notes |
| FR-003, FR-005 | `src/ai/ai.cpp`, `src/ai/verb_reply.cpp`, `src/ai/verbs.cpp` | a model's phrase, a verb answer and its check |
| FR-001, FR-005, FR-007 | `src/mgl/transaction.cpp`, `transaction.h` | rule 1 in `replaceRegion` (phrase and motif changes); field `early_notes`; two readers |
| FR-007 | `src/orchestration/durable_critique.cpp`, `critique_loop_review.cpp` | read a stored patch with `loadRecordedTransactionJson` |
| FR-003, FR-011 | `src/evolution/*` | second step, see research.md R5 |
| FR-003, FR-013 | `generators/edit.*`, `candidate_record.*`, `candidate_flow.cpp`, `workspace/stale_proposal.*`, `stale_edit.cpp`, `scope_check.*`, `scoped_accept.cpp`, `ai/verb_reply.cpp` | a proposal, a kept candidate and the check at acceptance carry `earlyNotes` |
| FR-014 | `evolution/campaign.*`, `staged_campaign.cpp` | an unread `campaign.json` refuses with `campaign.config_invalid` |

**Two readers of a patch.** `loadTransactionJson` is for a new request: no name means rule 1. `loadRecordedTransactionJson` is for a stored
change: no name means the old rule. A `TxOp` made in the program has rule 1 by default, so no maker can forget it.

**New notes of a region edit.** The engines write from the first line on and never early, so nothing changes there. The function
`resolveFreshNotes` already shortens a new note before a kept one of the same pitch.

## Project Structure

```text
include/midigenesis/core/owned_bars.h                 new
include/midigenesis/mgl/transaction.h                TxOp::earlyNotes, loadRecordedTransactionJson
src/...                                              the files of the table
tests/core_standalone/owned_bars_check.cpp            new; registered in tests/workspace/CMakeLists.txt
tests/cli/patch_keeps_next_bar.cmake                 new; registered in tests/cli/CMakeLists.txt
```

## Complexity Tracking

None.
