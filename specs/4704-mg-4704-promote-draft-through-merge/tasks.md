# Tasks: Promote draft through the one merge commit; author on reopen (MG-4704)

**Input**: `specs/4704-mg-4704-promote-draft-through-merge/` (spec.md, plan.md, research.md, data-model.md,
contracts/promote-and-record.md, quickstart.md)

**Tests**: requested by the spec (every FR has a planted-fault test).

## Phase 1: Setup

- [X] T001 Merge the current integration tip into the feature branch; confirm `core.collaborative_mode`, `core.autonomous_mode`, `core.mg4207_session_record_standalone` and `backlog.mg_4147.*` pass before any change (baseline)

## Phase 2: Foundational

- [X] T002 Add `std::optional<std::string> promoteRationale` (≤ 2000 bytes) to `MergeCommitOptions` in include/midigenesis/workspace/selective_merge.h:221-225, and an optional decision override to `DocumentBridge::merge` and `partialMerge` (src/workspace/document_bridge.cpp:210-240, header include/midigenesis/workspace/document_bridge.h) recording `DecisionInput{DecisionKind::Promote, std::nullopt, rationale}`; `commitMerge` (src/workspace/selective_merge.cpp:2151-2176) passes it on; no caller sets it yet (behaviour unchanged)

## Phase 3: User Story 1 - Promote draft never hides what it did not take (P1) MVP

**Independent test**: `ctest -R "^core\.collaborative_mode$"`.

- [ ] T003 [US1] In tests/core_standalone/collaborative_mode_check.cpp add: (a) partial case: main moved, draft changes a note locked on main → promote stores one version with one parent, note unchanged, `PromotionSummary::leftOut` names it (FR-001, FR-002); (b) re-merge case: unlock, merge the draft again through `ws::runMergeAction` → only the left-out change offered (FR-005); (c) fast-forward case: content hash equals the draft, two parents (FR-004); (d) decision-kind case: the stored decision is Promote with the rationale (FR-004); run red first where the fault applies
- [X] T004 [US1] In `promoteDraft` (src/orchestration/collaborative_mode.cpp:214-270) replace the own request and `song.commit` (:239-249) with `ws::commitMerge(mainPerson, merge, "promote draft " + name, {false, rationale})`; keep the conflict refusal (:228-238) and the decision record (:256-266) reading the commit result; add `leftOut` to `PromotionSummary` (its header) filled from `merge.leftOut` and `merge.droppedNotes`
- [X] T005 [US1] If `stageMerge` with base == current does not give exactly the draft content, pass the draft envelope as the staged `proposed` for the fast-forward case in src/orchestration/collaborative_mode.cpp, so T003(c) holds
- [X] T006 [US1] Studio line in src/gui/studio_shell.cpp:1486-1491: append the left-out list per contracts/promote-and-record.md (owner wording; list it in the commit message); extend tests/gui/test_journey_followups.cpp's promote step to read the line (offscreen)
- [X] T007 [P] [US1] Run `core.autonomous_mode` (tests/core_standalone/autonomous_mode_check.cpp) and add one partial-promotion case there, since autonomy shares `promoteDraft`

## Phase 4: User Story 2 - Promote draft holds on semantic findings (P1)

- [ ] T007a [US1] Add `std::optional<RevisionId> promotedFrom` to `ChangeRequest` (include/midigenesis/workspace/service.h:123); in src/workspace/service.cpp next to `:681-684` run `refuseRejectedCandidate(rd, *promotedFrom)` when the decision is Promote (non-Promote with it set → `ws.service.merge`); `commitMerge` sets it from the draft head when `promoteRationale` is set. Planted test in tests/core_standalone/collaborative_mode_check.cpp: main moved, a note locked on main, the draft's candidate rejected → promote refused `ws.promote.rejected`, main head unchanged; a reinstated candidate promotes as a partial merge (FR-008); run red first
- [X] T008 [US2] In tests/core_standalone/collaborative_mode_check.cpp add the semantic case: a draft whose merge yields one semantic finding (as in the `ws.merge.semantic` cases of the merge-action tests) → promote refused `ws.merge.semantic`, main head unchanged (FR-003)
- Replaced by T025 (FR-011: Promote draft asks instead of the hint), was T009 [US2]: Where the studio shows a promote refusal (src/gui/studio_shell.cpp:1484), add for `ws.merge.semantic` the hint to review in Edit > Merge from branch (owner wording)

## Phase 5: User Story 3 - A reopened session names who made each change (P2)

**Independent test**: `ctest -R "^(core\.mg4207_session_record_standalone|backlog\.mg_4147\.)"`.

- [X] T010 [US3] Add `struct SessionAuthor { std::string kind, provider, model; bool mock = false; }` and `std::optional<SessionAuthor> author` to `SessionProposalRecord` (include/midigenesis/workspace/session_record.h:36-45); write `author` only when present and read it when present in src/workspace/session_record.cpp:54-64 and :104-120, kind ≤ 64 bytes and one of offline_engine|provider|person, provider and model ≤ 128 bytes, mock boolean; malformed → `ws.session.field` (FR-006, FR-007)
- [X] T011 [US3] In tests/core_standalone/mg4207_session_record_check.cpp add: round trip with an author; an old record without it loads; a malformed author refuses (FR-007)
- [X] T012 [US3] Fill `pr.author` from the coordinator proposal's `p.author` when the record is built (src/gui/composer_session.cpp:1090-1110), mapping `orch::ProposalAuthorKind` to the kind text and applying the live announcement's fallback (empty provider/model → the exchange author's profile/model, :878-882) so the reopened label equals the live one
- [X] T013 [US3] In `approveRestored` (src/gui/composer_session.cpp:930-937) announce `shell::aiChangeAuthorLabel(kind == "offline_engine", provider, model, mock)` when the author is saved, else today's label
- [X] T014 [US3] In tests/gui/test_mg4147_approval_draft.cpp add a reopen case: a provider session whose staged proposal came from the offline engines is saved, reopened and approved → the announcement names "offline engines"; a provider proposal names provider and model (FR-006)

## Phase 6: Planted faults and polish

- [ ] T015 Planted faults, one at a time, each restored: old two-parent request (T003a red); summary without leftOut (T003a/T006 red); promote passes acceptSemantic (T008 red); Merge decision (T003d red); skip rememberMerge (T003b red); announce from provider mode (T014 red); author required on read (T011 red); refusal only on merge parents (T007a red); record outcomes in the commit message
- [x] T016 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861; core.collaborative_mode, core.autonomous_mode, core.mode_transition_matrix (the "mode_matrix" below), core.next_action, core.approval_inbox, core.session_controls, core.run_policy, the workspace merge tests, the studio suites, backlog.mg_4147.* and the product guards green in gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d) Targeted tests per cycle-time rule 2: `ctest -R "^core\.(collaborative_mode|autonomous_mode|mode_matrix|next_action|approval_inbox|session_controls|run_policy)"`, the workspace merge tests (`-R "merge"` under tests/workspace), the studio suites (src/gui changed), `backlog.mg_4147.*`, and `ctest --preset agent-ninja-product` because tests/ changed — Lead 2026-12-25: the agent skips `agent-ninja-product`; the joiner's check and the batch gate run the product guards. The box stays open until the gate log exists.
- [x] T017 (`closeout/box-verdicts-g14.md`, second batch, outside reader at b8af58b861: split over test_journey_followups.cpp:437-471 and test_mg4147_approval_draft.cpp:735; both green in gate 14, MG-1807 run 20261228T230637Z) Part user-path test: the studio offscreen, a collaborative session with a draft, a note locked on main, Run controls > Promote draft, read the line naming the left-out note; then save, reopen and approve a saved offline-engine proposal and read its announcement

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T007a; T008 → T009 after T004; T010 → T011 → T012 → T013 → T014 (independent of
US1/US2 files except composer_session.cpp); T015 → T016 → T017 last.

## Parallel opportunities

US3 (T010-T014) touches the session record and composer_session.cpp only and can run beside US1/US2 [P] after T001.
T007 runs beside T006.

## Implementation strategy

MVP is US1 + US2 (one merge path). US3 is a separate provenance repair in the same area and joins in the same part.

## Phase 7: Convergence

- [X] T018 Hold a fast-forward promotion with semantic findings too (ws.merge.semantic, nothing stored) or record the owner decision to exempt it, with a case in tests/core_standalone/collaborative_mode_check.cpp, per FR-003 (partial)
- [X] T019 Fill the saved proposal author with the live announcement's fallback (the exchange author's profile and model) in src/gui/composer_session.cpp buildRecord, so the reopened label equals the live one, per FR-006 (partial)
- [X] T020 Commit the fast-forward promotion through ws::commitMerge with the draft envelope, or record the deviation, per plan T004/T005 (partial)
- [ ] T021 FR-009: the version and the promotion record in one step (collaborative_mode.cpp promoteDraft, alsoInTransaction); core case checkPromotionRecordedWithTheVersion; plant C:/GIT/MidiGenesis-tmp/spec-handover/mg-4704/plant-ac1.md
- [ ] T022 FR-010: author cut when written (src/workspace/session_record.cpp); case in mg4207_session_record_check with a 130-byte model name; plant: write the full name -> red
- [ ] T023 US3 scenario 2 and FR-007 without touching the record: save, reopen and approve one offline and one provider proposal in tests/gui/test_mg4147_approval_draft.cpp; plant: not filling the author turns it red

- [X] T024 Judge 2026-12-26: save, reopen and approve an offline proposal without touching the record (tests/gui/test_mg4147_approval_draft.cpp reopenOfflineAuthorUntouched); the provider-proposal case still needs a mock that proposes (to write); T012, T014 and T019 stay open

## Where the ticks come from (2026-12-28)

Logs in C:/GIT/MidiGenesis-tmp/slot4-next: `lw-named15-test.log` (853f22313b, 84 of 84) and `lw-areas12-test.log` (2a54df7c13, 614 of 615; the one red is
`ux.inventory_drift`). T001: gate 12's run of c7e3200f22 (.autonomy/evidence/MG-1807/20261228T161514Z). T002 to T008, T018, T020, T026: `core.collaborative_mode`,
`core.autonomous_mode`, `test_journey_followups`. T010 to T014, T019, T024: `core.mg4207_session_record_standalone`, `backlog.mg_4147.ac01` to `ac03`,
`test_mg4147_approval_draft` (`reopenOfflineAuthorUntouched`, `reopenProviderAuthorUntouched`, so the case that T024 calls missing is there).
T025: `promoteAsksAboutMusicalFindings`, `core.r6_auto_loop_draft_only`, `core.r6_auto_never_promotes`, `test_collaborative_mode`.
Open: T003 and T007a (no log shows their red runs; they come with the plants of T015), T015, T021, T022, T023 (plants), T016 (gate), and T017: its window
test uses an autonomous session, the task asks for a collaborative one.

## How to go on (2026-12-27)

See "How to go on" in the tasks of MG-4707: these ids are one part.
- [X] T025 FR-011: Promote draft names the musical findings and asks (src/orchestration/collaborative_mode.cpp promoteDraft `AcceptedFindings`, src/gui/session_controls_bar.cpp askFindings, src/gui/studio_shell.cpp promoter); this replaces the hint of T009. Cases: checkSemanticHolds in tests/core_standalone/collaborative_mode_check.cpp, promoteAsksAboutMusicalFindings in tests/gui/test_journey_followups.cpp; the older tests core.r6_auto_loop_draft_only, core.r6_auto_never_promotes and test_collaborative_mode accept the findings as the person does
- [X] T026 Outside reading of 2026-12-28: left-out notes by track and bar (src/orchestration/collaborative_mode.cpp promoteDraft with ws::changesText); cases in tests/core_standalone/collaborative_mode_check.cpp (the name; checkSameAsMergeFromBranch for SC-002) and promoteNamesWhatIsLeftOut in tests/gui/test_journey_followups.cpp
