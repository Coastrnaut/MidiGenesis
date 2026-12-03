# Status: RP-WP2 argument nodes (speckit-implement record), 2026-12-03

This maps tasks.md to ledger RP IDs; ledger.json is authoritative. Refreshed 2026-12-03 (T045): 17 node tasks done;
RP-120, RP-121 and RP-130 implemented_awaiting_review.

Storage deviation (T044): node blocks live in `docs/lab/paper/argument-nodes/C##.md`, one file per claim, linked
from the argument-map.md status table, not inline in argument-map.md as plan.md and tasks T004-T023 say. Reason:
per-claim agents edit their own node files in parallel without conflicting on one shared file. argument-map.md keeps
the thesis, pillars, dependency structure, Edges tables and status table.

| Task | RP ID | Ledger | Status | Evidence |
|---|---|---|---|---|
| T001 Combined-thesis skeleton with pillars P1-P5, provisional dep | all | - | done | argument-map.md skeleton (168771da) |
| T002 Add the node block template (contracts/argument-node.md) and | all | - | open | - |
| T003 Build a per-claim source pack index (matrix rows, counterarg | all | - | open | - |
| T004 [US1] C01 node (RP-118): "Structured planning and determinis | RP-118 | done | done | see tasks.md note |
| T005 [US1] C07 node (RP-124): "Revision-aware edit contracts can  | RP-124 | done | done | see tasks.md note |
| T006 [US1] C13 node (RP-130): "Symbolic metrics are diagnostics,  | RP-130 | implemented_awaiting_review | open | - |
| T007 [US1] C02 node (RP-119): "Hierarchical plans can improve exp | RP-119 | done | done | see tasks.md note |
| T008 [US1] C03 node (RP-120): "Procedural generators complement g | RP-120 | implemented_awaiting_review | open | - |
| T009 [US1] C04 node (RP-121): "Specialized agents may improve mul | RP-121 | implemented_awaiting_review | open | - |
| T010 [US1] C05 node (RP-122): "Executable musical tools can reduc | RP-122 | done | done | see tasks.md note |
| T011 [US1] C06 node (RP-123): "Bounded critique and revision can  | RP-123 | done | done | see tasks.md note |
| T012 [US1] C08 node (RP-125): "Editable symbolic outputs support  | RP-125 | done | done | see tasks.md note |
| T013 [US1] C09 node (RP-126): "Versioned persistence can improve  | RP-126 | done | done | see tasks.md note |
| T014 [US1] C10 node (RP-127): "Explicit offline/remote boundaries | RP-127 | done | done | see tasks.md note |
| T015 [US1] C11 node (RP-128): "A provider-neutral layer enables s | RP-128 | done | done | see tasks.md note |
| T016 [US1] C12 node (RP-129): "Budget reservation and bounded cal | RP-129 | done | done | see tasks.md note |
| T017 [US1] C14 node (RP-131): "Pareto search retains distinct tra | RP-131 | done | done | see tasks.md note |
| T018 [US1] C15 node (RP-132): "Explicit harmonic context and moti | RP-132 | done | done | see tasks.md note |
| T019 [US1] C16 node (RP-133): "Explicit rhythmic and expressive p | RP-133 | done | done | see tasks.md note |
| T020 [US1] C17 node (RP-134): "Section-level plans can improve me | RP-134 | done | done | see tasks.md note |
| T021 [US1] C18 node (RP-135): "A shared album plan can coordinate | RP-135 | done | done | see tasks.md note |
| T022 [US1] C19 node (RP-136): "Provenance and similarity screenin | RP-136 | done | done | see tasks.md note |
| T023 [US1] C20 node (RP-137): "An openly documented hybrid platfo | RP-137 | done | done | see tasks.md note |
| T024 [US3] Independent adversarial check per node by a fresh revi | RP-118..RP-137 | pending | open | - |
| T025 [US3] Revise nodes with verdict revise/concede and re-check  | all | - | open | - |
| T026 [US3] Align manuscript sentences for each checked claim to i | all | - | open | - |
| T027 [US2] Confirm, revise or drop each provisional dependency (P | all | - | done | see tasks.md note |
| T028 [US2] Edge-symmetry and circularity check across the 20 node | all | - | done | see tasks.md note |
| T029 [US2] Final combined-thesis wording plus abstract/introducti | all | - | open | - |
| T030 Trace audit of at least 5 nodes (SC-002) recorded in specs/r | all | - | open | - |
| T031 Close RP-118..RP-137 in ledger.json with evidence paths and  | RP-118..RP-137 | pending | open | - |
| T032, T034-T036 | see tasks.md | - | done | 708d9805 (T032); Phase 8 (T034-T036) |
| T033 independent review of checklists/argumentation.md | - | - | done | 18 of 18 ticked 2026-12-03; spec.md Clarifications "Checklist review 2026-12-03"; plan.md storage update |
| T037-T041 Phase 9 edge reconciliation | all | - | done | argument-nodes C01, C04-C07, C09, C13-C16; argument-map.md Dependency structure and Edges |
| T042 owners of C02, C10, C18, C20 | - | - | open | listed in argument-map.md Edges |
| T043-T045 Phase 10 convergence | all | - | done | C05/C13 labels; status.md |
