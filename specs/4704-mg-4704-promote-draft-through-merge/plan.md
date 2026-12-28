# Implementation Plan: Promote draft through the one merge commit; author on reopen

**Branch**: `spec/high-4670-4688` (MG-4704) | **Date**: 2026-12-24 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4704-mg-4704-promote-draft-through-merge/spec.md`.

## Summary

Part A: `promoteDraft` stops building its own commit. It commits the staged merge through `ws::commitMerge` with a new
optional promotion in `MergeCommitOptions` (rationale → decision kind Promote, the person as actor). `commitMerge` then
gives promotion the semantic hold, the remembered merge and the partial (one-parent) commit when parts are left out. The
promotion summary gains the left-out list, and the studio success line names it. Part B: `ws::SessionProposalRecord`
gains an optional author (labels only); the composer session fills it when it saves and `approveRestored` announces it.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_core (Qt-free): `src/workspace/selective_merge.cpp`, `include/midigenesis/workspace/selective_merge.h`,
`src/workspace/document_bridge.cpp`, `src/workspace/session_record.cpp`, `include/midigenesis/workspace/session_record.h`,
`src/orchestration/collaborative_mode.cpp`; Qt studio: `src/gui/studio_shell.cpp`, `src/gui/composer_session.cpp`

**Storage**: the composer session record JSON inside the song workspace (one optional field per proposal); the merge
record the song keeps (`rememberMerge`), unchanged format.

**Testing**: CTest. `core.collaborative_mode` and `core.autonomous_mode` (`tests/core_standalone/*_mode_check.cpp`,
`tests/orchestration/CMakeLists.txt:47-58`), `core.mg4207_session_record_standalone` (`tests/workspace/CMakeLists.txt:200-203`),
studio `mg_studio_tests test_mg4147_approval_draft` (offscreen, `tests/qt/CMakeLists.txt:658, 1000`), and the Run controls
promote text through the studio test that drives `studio_shell` (named in tasks).

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio plus Qt-free core library

**Performance Goals**: unchanged (the merge is already staged once; commitMerge adds the semantic scan it does elsewhere).

**Constraints**: mg_core Qt-free; saved records stay readable both ways (optional field); new texts owner wording;
fast-forward promotions byte-identical in content to today.

**Scale/Scope**: about 8 source files, 4 test files.

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ only | pass |
| II Deterministic Qt-free core | merge and record changes in mg_core | pass |
| IV Verified MIDI correctness | no draft part dropped unseen; locked notes kept | pass |
| V Proportionate verification | one plant per FR with a named red test | pass |
| VI Honest quality | the promotion names what it left out; the maker is named correctly | pass |
| VII Provenance and privacy | author stored as labels only; no prompt or reply text | pass |
| Studio 2.0 (one merge path, transactional changes, user approvals) | promotion joins the one merge commit; semantic findings need the person's explicit accept | pass |

Post-design re-check: unchanged, pass.

## Design by FR

- **FR-001, FR-003, FR-005**: `MergeCommitOptions` (`selective_merge.h:221-223`) gains
  `std::optional<std::string> promoteRationale`. In `promoteDraft` (`collaborative_mode.cpp:214-270`), replace `:239-249`
  with `ws::commitMerge(mainPerson, merge, "promote draft " + name, {.acceptSemantic = false, .promoteRationale = rationale})`.
  The fast-forward case passes the staged merge too; `stageMerge` with base == current yields the draft content
  (assert this in T-tests; if it does not, commitMerge gets the draft envelope as `proposed` for that case).
- **FR-004**: `DocumentBridge::merge` and `partialMerge` (`document_bridge.cpp:210-240`) take an optional decision
  override; with a promotion they record `DecisionInput{Promote, nullopt, rationale}` instead of Merge. The service
  already accepts a provider-less Promote merge (`service.cpp:583-585`). The partial path keeps kind Approval (one
  parent) with decision Promote; check the service allows Promote on Approval (`service.cpp:563-566` permits only Approve
  with a proposal; Promote without a proposal is allowed for the person).
- **FR-002**: `PromotionSummary` (collaborative_mode) gains `leftOut` (from `StagedMerge::leftOut` and `droppedNotes`);
  `studio_shell.cpp:1488-1491` appends "; left out: <items>" (owner wording). The semantic refusal hint
  ("review them in Edit > Merge from branch") is added where the error is shown (owner wording).
- **FR-006, FR-007**: `SessionProposalRecord` gains `std::optional<SessionAuthor> author` (`kind`, `provider`, `model`,
  `mock`); `sessionRecordToJson`/`FromJson` write and read `author` only when present, with the field bounds from the
  clarifications; `composer_session.cpp:1090-1110` fills it from `p.author` with the live path's fallback (empty provider/model → the
  exchange author's profile/model, `:878-882`), so both labels match; `approveRestored` (`:930-937`) uses
  `aiChangeAuthorLabel(kind == offline_engine, provider, model, mock)` when present, else today's label.

- **FR-008** (lead decision 2026-12-25): `ChangeRequest` (`include/midigenesis/workspace/service.h:123`) gains
  `std::optional<RevisionId> promotedFrom` (Promote decision only; the draft head). In the service commit, next to the
  per-parent check (`service.cpp:681-684`), when the decision is Promote and `promotedFrom` is set, run
  `refuseRejectedCandidate(rd, *promotedFrom)` in the same read, before any write. `commitMerge` sets it from the staged
  merge's draft head whenever `promoteRationale` is set (partial or not; for a two-parent promotion the parent check
  covers the same id, a second read is harmless). A `promotedFrom` with a non-Promote decision is refused
  `ws.service.merge`.

## Planted faults

| FR | Plant | Red test |
|---|---|---|
| FR-001 | commit with the draft as second parent (old request) | `core.collaborative_mode` partial-merge case |
| FR-002 | summary without left-out list | same check, summary case |
| FR-003 | promote passes acceptSemantic | `core.collaborative_mode` semantic case |
| FR-004 | Merge decision recorded | new decision-kind case in `core.collaborative_mode` |
| FR-005 | skip rememberMerge for promotions | re-merge case offers every item again |
| FR-006 | announce from provider mode | new reopen case in `test_mg4147_approval_draft` |
| FR-007 | author field required on read | `core.mg4207_session_record_standalone` old-record case |
| FR-008 | refusal only on merge parents (ignore `promotedFrom`) | `core.collaborative_mode` partial-rejected case |

## Project Structure

```text
include/midigenesis/workspace/selective_merge.h, session_record.h, document_bridge.h, service.h
src/workspace/selective_merge.cpp, document_bridge.cpp, session_record.cpp, service.cpp
src/orchestration/collaborative_mode.cpp (+ header for PromotionSummary)
src/gui/studio_shell.cpp, src/gui/composer_session.cpp
tests/core_standalone/collaborative_mode_check.cpp, autonomous_mode_check.cpp, mg4207_session_record_check.cpp
tests/gui/test_mg4147_approval_draft.cpp
```

**Structure Decision**: one merge commit for every door; the record change stays in the Qt-free workspace layer.

## Complexity Tracking

None.
