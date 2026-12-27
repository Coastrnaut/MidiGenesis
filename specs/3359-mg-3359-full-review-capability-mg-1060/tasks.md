# Tasks: Accept parts of two candidates together (MG-3359)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/combined-acceptance.md

**Test regex**: `^backlog\.mg_3359\.` (new) plus the rerun `^core\.selective_acceptance`

**Split**: MG-3359-gui (studio window slot): choosing parts from two compared candidates in src/gui compare_dock.cpp / candidate_decisions_panel and calling previewCombined/acceptCombined. Not done here.

## Phase 1: Setup

- [X] T001 (the code written from it builds, g7-build7.log) Read include/midigenesis/orchestration/selective_acceptance.h, src/orchestration/selective_acceptance.cpp (~128-220), include/midigenesis/workspace/document_bridge.h (~90), src/workspace/document_bridge.cpp (~227-262), include/midigenesis/workspace/selective_merge.h (~33-41, ~129) and tests/core_standalone/selective_acceptance_check.cpp (fixture)

## Phase 2: Foundational

- [X] T002 (built, g7-build7.log; one Approve decision checked in backlog.mg_3359.ac01, g7-final-2.log) Add `struct PartRecord { RevisionId candidate; std::string candidateHash; std::string selection; };` and `acceptCombined(RevisionEnvelope proposed, std::string_view baseToken, const std::vector<PartRecord>& parts, std::string label, const std::optional<BranchId>& origin = std::nullopt)` to include/midigenesis/workspace/document_bridge.h; implement in src/workspace/document_bridge.cpp beside acceptPartial: requireOrigin, token check, ChangeKind::Approval, scope bounded to kMaxScopeBytes, one Approve decision "combined partial: <cand> <hash> (<selection>); ...: <label>"; "rationale at most 2000 bytes" else refuse `cand.combined.too_long` before submitRequest
- [X] T003 (built, g7-build7.log) Add to include/midigenesis/orchestration/selective_acceptance.h: `DependencyKind::Overlap` appended last (name "overlap" in dependencyKindName), `AcceptancePart`, `kMaxCombinedParts = 8`, `CombinedPreview` (safe() = no problems and every part safe; summary()), `previewCombined`, `acceptCombined`

## Phase 3: User Story 1 - Verse of A and chorus of B together (P1)

- [X] T004 [US1] (backlog.mg_3359.ac01 passed, g7-final-2.log) Implement `previewCombined` in src/orchestration/selective_acceptance.cpp: `cand.combined.parts` for "1..8 parts" violated; preview each part with previewSelection; differing `staged.merge.currentToken` → `ws.service.stale`; pairwise overlap (shared bar and shared track, empty track set = all; or both chords / both sections in a shared bar) → Overlap problem naming both part indexes, bars and tracks; fold with `ws::mergeEnvelopes(&head, result, part.staged.merge.proposed, ws::MergeScope{})`, conflicts → Conflict problems with the part index; one part → that part's proposed envelope unchanged; previewHash and diff from head
- [X] T005 [US1] (backlog.mg_3359.ac01 passed, g7-final-2.log) Implement `acceptCombined`: `cand.partial.unsafe` unless safe(); `cand.partial.preview` unless confirmedHash and the recomputed hash equal previewHash; then `person.acceptCombined(proposed, currentToken, parts as PartRecord with selectionText, label + "; preview " + previewHash, targetId)`
- [X] T006 [US1] (backlog.mg_3359.ac01 passed, g7-final-2.log) Create tests/core_standalone/combined_acceptance_check.cpp (MemoryWorkspaceStore; 16-bar head with sections verse 1-8 and chorus 9-16; candidates A and B forked from the head, both rewriting verse and chorus): A bars 1-8 + B bars 9-16 → result has A's verse notes, B's chorus notes, no other change; accept writes exactly 1 revision (graph records +1) and 1 Approve decision naming A, B, their hashes, both selections and the preview hash; A and B unchanged; revision has one parent; undo restores the exact previous envelope hash (FR-001..FR-004, FR-007)
- [X] T007 [US1] (backlog.mg_3359.ac01 passed, g7-final-2.log) Same test: overlapping parts (A bars 1-9 + B bars 9-16) → Overlap problem, accept refused cand.partial.unsafe, 0 writes; head moved after preview → ws.service.stale; a note of the target's chorus locked before B's part is previewed → previewCombined gives exactly the outcome previewSelection gives for B's part alone (the same error code, or the same problem list), 0 writes; wrong confirmed hash → cand.partial.preview; 9 parts → cand.combined.parts; one part → previewHash equals previewSelection's (FR-005, FR-006); print "combined_acceptance_check: OK"
- [X] T008 [US1] (registered; ctest ran it, g7-final-2.log) Register in tests/candidate_decisions.cmake after core.selective_acceptance_standalone: mg_test_program(mg_core_tests combined_acceptance_check core_standalone/combined_acceptance_check.cpp), link mg_core, add_test `backlog.mg_3359.ac01_verse_and_chorus_together` with PASS_REGULAR_EXPRESSION "combined_acceptance_check: OK"

## Phase 4: Polish

- [X] T009 (built, g7-build7.log; backlog.mg_3359.ac01 passed, g7-final-2.log; core.selective_acceptance_standalone passed unchanged, g7-regress.log; both plants turned the feature test red, g7-plants.tsv) Re-configure; build through the build token; run `^backlog\.mg_3359\.` and `^core\.selective_acceptance`; confirm no existing decision text or preview hash changed

## Dependencies

T001 → T002, T003 → T004 → T005 → T006 → T007 → T008 → T009. T002 and T003 are in different files and can be done in parallel.

## Phase 5: Convergence

- [ ] T010 Reach orch::previewCombined and orch::acceptCombined from a product entry point (the window part chooser of MG-3359-gui, or a studio command) with a registered tier_gate test through that entry point, per FR-001..FR-005, FR-007, SC-001..SC-003 (missing)

## Gate 4c review (2026-12-25)

- T010 stays open: orch::previewCombined/acceptCombined have no product entry point and no tier_gate test through one.
