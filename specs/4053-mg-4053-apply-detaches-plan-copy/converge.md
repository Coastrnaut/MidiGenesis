# Converge: MG-4053 (speckit-converge, 2026-12-23, slot 7, after the combined targeted run of this slot)

Outcome: converged; tasks.md unchanged (no Convergence phase). Checked 8 FR, 4 SC, 6 acceptance scenarios (US1 AC1-3,
US2 AC1, US3 AC1-2), 5 edge cases, the plan's touch-points and constitution I-VII. Judged by reading the code of
combo/slot7-r2 (fix/recheck-studio-2 for these files); no script. Evidence: the combined run of 2026-12-23 in slot 7
(backlog.mg4053.ac01_apply_detaches_plan, ac01_same_music_stays_attached, ac02_undo_brings_plan_back and
ac03_apply_rule_core pass; log C:/GIT/MidiGenesis-tmp/slot7-t1.log); the planted fault MG_PLANT_MG4053, one plant build of 2026-12-23 in slot 7 (patch C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-all.patch, results and logs in C:/GIT/MidiGenesis-tmp/spec-handover/slot7-plants-r7-run/plants.txt and plants-<switch>.log; the sources were restored afterwards and `git grep MG_PLANT_ -- src include` finds nothing): ac01_apply_detaches_plan, ac02_undo_brings_plan_back and ac03_apply_rule_core fail (3 of 4). The independent reader (round 2, D)
accepted it.

| Item | Met by (code / test) | Evidence | Gap |
|------|----------------------|----------|-----|
| FR-001 | every way goes through `applyManualEdit` (src/workspace/envelope.cpp:247-253) or `envelopeWithScore`: the kept candidate (src/orchestration/candidates/candidate_flow.cpp:426), the re-imported candidate (reimport_candidate.cpp:178), the MIDI re-import (src/workspace/midi_reimport.cpp:89), the proposed score (src/workspace/commands.cpp:89-90) | ac03 core: each way gives detached with no plan text; ac01 studio | none |
| FR-002 | src/workspace/document_bridge.cpp:54-75 `envelopeWithScore` (attached + changed: detached, reason, plan text removed; attached + same music: attached; detached: text removed; no plan: nothing added) | ac03 core cases 1-4; `sameMusicStaysAttached` | none |
| FR-003 | src/gui/composer_workbench.cpp:287-292 (says detached with the reason, no proposals) | `applyDetachesPlan`: status "The plan is detached" with "candidate <id> applied", `generateProposals()` false, `workbench.plan_detached` | none |
| FR-004 | only the workbench's explicit load attaches (`loadPlanText`) | `applyDetachesPlan`: a second apply and a hand edit stay detached with the first reason; `loadPlanText` attaches again and proposals work | none |
| FR-005 | the studio's version undo (whole version before) | `undoBringsPlanBack`: from the kept candidates list and the studio's Undo, attached again; Redo detached | none |
| FR-006 | no migration; stored versions decode unchanged | ac03 case 3: an old detached version with plan text reads back with the same hash and score; its next version loses the text | none (replay and reproduce read the stored versions unchanged, by reading) |
| FR-007 | envelope.cpp:248-250 (`ws.envelope.locked`); the base check of change.commit (`ws.service.stale`) | ac03 cases 5 and 6 | none |
| FR-008 | tests/gui/test_mg4053_apply_detaches_plan.cpp: the composer workbench and the kept candidates panel of the studio, offscreen | the three studio slots | none |
| SC-001 | as FR-003 | `applyDetachesPlan` | none |
| SC-002 | as FR-005 | `undoBringsPlanBack` | none |
| SC-003 | as FR-001 | ac03 covers two of the four ways by test (the kept candidate and the proposed score); the re-imported candidate (src/orchestration/candidates/reimport_candidate.cpp:178) and the MIDI re-import (src/workspace/midi_reimport.cpp:89) go through the same apply path (ws::applyManualEdit), checked by reading (corrected after reader K, round 3) | two ways by reading only |
| SC-004 | as FR-006 | ac03 case 3 | none |
| US1 AC1-3, US2 AC1, US3 AC1-2 | as FR-003/004, FR-005, FR-001/006 | the slots named there | none |
| Edge: same music | document_bridge.cpp:61 (only changed music detaches) | `sameMusicStaysAttached` (a kept candidate of the same music is refused `candidate.unchanged`; the lock edit keeps the plan attached with its text) | none |
| Edge: no plan; already detached; imported plan text | document_bridge.cpp:66-75 | ac03 cases 2 and 4 | none |
| Edge: locks, stale base | as FR-007 | ac03 | none |
| Constitution I (Qt-free core), III (locks, stale refusal), VI (no migration of stored records) | the rule lives in src/workspace and src/orchestration; ac03 links only mg_core | ac03 | none |
