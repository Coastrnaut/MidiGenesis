# Implementation Plan: Specialist roles in the AI song flow

**Branch**: `614-mg-614-specialist-roles-in-the-ai-song-flow` (work on `feat/mg-614-specialist-roles`) | **Date**: 2026-12-02 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/614-mg-614-specialist-roles-in-the-ai-song-flow/spec.md`

## Summary

Make `form_specialist`, `melody_specialist`, `bass_specialist`, `rhythm_specialist` and `orchestrator` runnable by the
MG-218 coordinator in the proposal stage (between `music_theorist` and `transition_specialist`) without changing the
default session. A new Qt-free module `orchestration/specialist_stage` assigns each specialist one (track, section)
window by track role, measures the window's guard facts, consults the provider through the existing MG-203 commentary
request (which runs the MG-611 tool loop when the coordinator attached tools) with the assignment and guard facts in the
brief, and builds the role's native candidate as a lock-checked change request (falling back to a deterministic
`regenerate_phrase` of the same window). The coordinator records staged counts per role. The AI song flow asks the
composer session for `aiSongSessionRoles()` (default roles + the five specialists) within the unchanged 32-call budget;
the composer session passes the role list to the coordinator and keeps it in the durable resume record.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX)
**Primary Dependencies**: mg_core (orch, ai, mgl, analysis), Qt 6 Widgets (GUI flow and composer session only)
**Storage**: existing composer-session save and resume record (JSON in the song workspace); one optional field added
**Testing**: Qt-free core check `core.specialist_roles` (mg_core_tests, runs in the core-only preset), QtTest updates
(`test_orch_coordination`, `test_ai_song_flow`), existing `core.role_tool_use`, journeys and usability smoke
**Target Platform**: Windows x64 native
**Project Type**: desktop application + core library
**Performance Goals**: assignment + guard facts < 10 ms on a 160-bar, 8-track song (linear in notes)
**Constraints**: core Qt/network-free; ≤ 32 provider calls per generation; ≤ 16 role steps; nothing applied without approval
**Scale/Scope**: 5 roles added to one session kind; ~350 lines of core code, ~40 lines GUI

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake/Qt 6 only |
| II Local-first, offline, deterministic core | Pass: specialists run offline without a provider; assignment and facts deterministic; core adds no Qt/network |
| III Safe optional integrations | Pass: tools only via the MG-611 policy (read/analyze/propose), existing consent/budget chain, fair share |
| IV Verified MIDI correctness | Pass: proposals via MGL dry run, lock check and review merge; never applied without approval |
| V Test-first evidence | Pass: red-phase log before implementation; mock providers only |
| VI Honest quality claims | Pass: guard facts labelled as guards; no benefit claimed; mocks labelled |
| VII Provenance and privacy | Pass: provenance per role unchanged; brief holds only symbolic numbers and names (prompt minimization applies) |
| Studio 2.0 durable control | Pass: staged proposals only; role list persisted in the resume record; no auto-resend |

No violations; complexity tracking not needed.

Evidence (spec SC-007): `.autonomy/evidence/MG-614/` holds `red-phase.log` (before implementation),
`ctest-release-targeted.log`, `ctest-core-release.log`, `ctest-governance-docs.log`, `mock-run-summary.txt` (scripted
mock, labelled as not a real model) and `README.md` with the source revision and limitations.

## Project Structure

### Documentation (this feature)

```text
specs/614-mg-614-specialist-roles-in-the-ai-song-flow/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/specialist-stage.md
└── checklists/requirements.md, checklists/review.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/specialist_stage.h   # new: assignment, guard facts, aiSongSessionRoles, runSpecialist
src/orchestration/specialist_stage.cpp                 # new
src/orchestration/coordinator.cpp                      # runnable list, defaultSessionRoles filter, runRole dispatch, staged counts
include/midigenesis/orchestration/coordinator.h        # stagedByRole()
src/gui/composer_session.{h,cpp}                       # StartParams::roles, cfg.roles, resume record field
src/gui/ai_song_flow.cpp                               # p.roles = aiSongSessionRoles(); staged counts in the final status
tests/core_standalone/specialist_roles_check.cpp       # new core check
tests/CMakeLists.txt                                   # register core.specialist_roles
tests/unit/test_orch_coordination.cpp                  # melody_specialist now runnable (assert counterpoint instead)
tests/gui/test_ai_song_flow.cpp                        # flow asks for the specialist roles; status names counts
```

## Design

1. **Runnable list** (`coordinator.cpp`): insert the five roles with `SessionStage::Proposal` after `music_theorist`.
   `defaultSessionRoles()` skips ids in `specialistRoles()` so default sessions are unchanged. `coordinatorRoles()` grows
   to 14 ids; `role_catalog_view` then reports the five as runnable (correct).
2. **Assignment** (`assignSpecialists(const Snapshot&)`): deterministic by track role and order; windows disjoint.
   Section = the first plan section the track plays in; form: the last section of the next remaining pitched track that plays in two or more sections (else the melody track's last section).
3. **Guard facts** (`specialistGuardFacts(snapshot, assignment)` → Json): counted over the track's notes in the song;
   label `"guards, not quality judgements"`.
4. **Run** (`runSpecialist(role, snapshot, ctx)` → `SpecialistOutput{findings-free notes, proposals, provenance}`):
   (a) brief = role, track, section, guard facts, plan bars; `detail::providerCommentary(ctx, title, brief, prov)`
   (tool loop when `ctx.tools`); (b) native candidate with `offline(ctx)` through the specialist API (bass:
   `proposeBassLines`; rhythm: `proposeRhythms`; orchestrator: `proposeOrchestration`; melody: `reviseTheme`/
   `generatePhraseArcs` + `melodyProposal` when the track plays a THEME, else phrase regeneration; form: `proposeForm`
   development of the section against the first section) → first candidate; (c) when (b) yields nothing, a
   `regenerate_phrase` transaction of the window with seed = session seed + role index, authored by the role.
5. **Coordinator dispatch**: `runRole` calls `runSpecialist` for the five ids and logs `guard facts: ...`; tool proposals
   are appended as today. Fair share already counts every provider role from `next_`.
6. **Staged counts**: `Coordinator::stagedByRole()` (role → staged/restaged count, every role of the order listed);
   `toJson()["staged_by_role"]`; one log line `staged per role: ...` at the end when the order holds a specialist.
7. **GUI**: `StartParams::roles` (std::vector<std::string>, empty = default); `start()` sets `cfg.roles`; resume JSON
   `roles` array (absent = empty); AI song flow sets `p.roles = orch::aiSongSessionRoles()` and appends the counts to the
   step-5 status.

Thread/transaction boundaries: unchanged. The coordinator runs on the composer session's worker thread; specialists read
the immutable snapshot only; proposals reach the state via `review()` → `state_.stage()`; approval stays on the GUI thread.

Data migration: none. The resume record gains an optional `roles` array; older records read as empty (default roles).

## Complexity Tracking

None.
