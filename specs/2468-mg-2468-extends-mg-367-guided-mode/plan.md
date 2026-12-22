# Implementation Plan: MG-2468 Extends MG-367 Guided mode

**Branch**: `feat/spec-ahead-6` (spec-ahead) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2468-mg-2468-extends-mg-367-guided-mode/spec.md`

## Summary

Four residuals on top of the passed MG-367 guided mode: (1) the person edits a waiting candidate and approves the edit
(core: an edited candidate record with an optional `edited_from` member, a decision event with an optional `edited_from`
member; GUI: Edit candidate Alt+I / Discard edit Alt+Y in the approval inbox); (2) the approval inbox shows each guided
candidate's offline analysis on every refresh without a click (reads the stored MG-363 evaluation plus the existing lock
check; in memory only); (3) tests for approve-then-revise, a same-title revised plan and re-approval (behaviour already
follows from `planChoiceFor` per digest; tests prove it); (4) a main-token guard over guided ingestion, analysis and edit,
and one mode-by-move transition matrix walked cell by cell, plus the policy-version-kept check.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt 6 Widgets for the studio parts only
**Primary Dependencies**: mg_core orchestration (guided_mode, candidate_store, approval_inbox, task_lifecycle, run_policy, lock_check), Qt Widgets (approval_inbox_panel, review_hub)
**Storage**: existing workspace store (memory and SQLite): revisions, blobs, events; no migration
**Testing**: CTest; Qt-free check programs in `mg_core_tests` (tests/core_standalone), Qt tests in `mg_studio_tests` (tests/gui, registered in tests/qt/CMakeLists.txt) run with QT_QPA_PLATFORM=offscreen
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: analysis of one candidate on refresh reads stored records only (no regeneration); no measurable cost target beyond the existing inbox refresh
**Constraints**: mg_core stays Qt-free; zero provider calls; stored records keep exact bytes (optional members written only when set)
**Scale/Scope**: one session at a time in tests; the inbox already lists every session

## Constitution Check

- I Native toolchains: C++/CMake only; no new scripting. PASS
- II Local-first, offline, deterministic core: edit, analysis and matrix are offline; the core parts stay in mg_core without Qt. PASS
- III Modular engines and safe integrations: no provider path touched; analysis never sends. PASS
- IV Verified MIDI correctness: edited content goes through the same validation and lock check as a role result. PASS
- V Proportionate verification: one core check program extended plus one Qt test file extended; planted faults named. PASS
- VI Honest quality: the analysis shows stored symbolic measures labelled as measures, not quality; no new metric rows (decision 325). PASS
- VII Provenance: the edited candidate keeps the original role's provenance and names the original; the decision names both. PASS
- Studio 2.0 (durable, human control): only the person edits and decides; target branch changes only on approval. PASS

Post-design re-check: PASS (no new schema version, no migration, no Qt in core).

## Project Structure

### Documentation (this feature)

```text
specs/2468-mg-2468-extends-mg-367-guided-mode/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/edited-candidate.md
├── contracts/mode-transition-matrix.md
├── contracts/inbox-edit-analysis.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/candidate_store.h   # CandidateRecord.editedFrom (optional); storeEditedCandidate()
src/orchestration/candidates/candidate_store.cpp      # JSON member "edited_from" written only when set; validation + locks
include/midigenesis/orchestration/guided_mode.h       # ModeDecision.editedFrom (optional); GuidedMode::editCandidate()
src/orchestration/guided_mode.cpp                     # modeDecisionTo/FromJson "edited_from"; decideCandidate accepts an edited record
include/midigenesis/orchestration/approval_inbox.h    # InboxItem.analysis (in memory), InboxItem.editedFrom
src/orchestration/approval_inbox.cpp                  # buildApprovalInbox fills analysis for guided patch items
include/midigenesis/orchestration/mode_matrix.h (new) # modeTransitionMatrix(): mode x move -> allowed | refused(code) | gated
src/orchestration/mode_matrix.cpp (new)
src/gui/approval_inbox_panel.{h,cpp}                  # Edit candidate (Alt+I), Discard edit (Alt+Y), analysis line per row
tools/repo_check/data/ux/keyboard.md                  # Approval inbox rows for Alt+I and Alt+Y
tests/core_standalone/guided_mode_check.cpp           # AC-3 and AC-4 cases (extend)
tests/core_standalone/guided_edit_check.cpp (new)     # AC-1 core: edited candidate, decision fields, replay of old records
tests/orchestration/CMakeLists.txt                    # core.guided_edit, core.mode_transition_matrix, backlog.r8_195.ac03/ac04
tests/gui/test_approval_inbox_panel.cpp               # editCandidate, autoAnalysis slots (extend)
tests/qt/CMakeLists.txt                               # backlog.r8_195.ac01, backlog.r8_195.ac02
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows for new tests the core filter drops (if any)
```

**Structure Decision**: core logic in mg_core orchestration next to MG-363/MG-367; the studio part only in the approval
inbox panel (reached from the review hub's Approvals section). The candidate edit uses a small edit dialog hosting the
existing layered roll editor on an in-memory copy of the candidate composition; saving calls the core
`storeEditedCandidate`, so the studio's open document and main are never changed.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|------|------------|--------------------------------------|
| New `mode_matrix` unit | AC-4 asks for the matrix to be verified cell by cell; the moves are spread over three mode controllers | Hard-coding expectations only in the test leaves the documented table and the code free to drift |

## Estimate and splits

About 4-5 h in total, so the spec's split is adopted as the proposal: **MG-2468a** (core: edited candidate, decision
field, AC-3 tests, AC-4 guard and matrix; ~2.5 h) and **MG-2468b** (studio: Alt+I/Alt+Y edit flow, automatic analysis
line, keyboard.md; ~2 h, depends on 2468a). The lead allocates the ids.
