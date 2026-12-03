# Status: RP-WP2 argument nodes (speckit-implement record), 2026-12-03

This maps tasks.md to ledger RP IDs; ledger.json is authoritative. Refreshed 2026-12-03 (T045): 17 node tasks done;
RP-120, RP-121 and RP-130 implemented_awaiting_review. Refreshed again 2026-12-03 (T048): 19 node tasks done
(RP-120, RP-121 closed); RP-130 (C13) implemented_awaiting_review, waiting on the RP-150 OpenAlex search rerun.

Storage deviation (T044): node blocks live in `docs/lab/paper/argument-nodes/C##.md`, one file per claim, linked
from the argument-map.md status table, not inline in argument-map.md as plan.md and tasks T004-T023 say. Reason:
per-claim agents edit their own node files in parallel without conflicting on one shared file. argument-map.md keeps
the thesis, pillars, dependency structure, Edges tables and status table.

| Task | RP ID | Ledger | Status | Evidence |
|---|---|---|---|---|
| T001 Combined-thesis skeleton with pillars P1-P5, provisional dep | all | - | done | argument-map.md skeleton (168771da) |
| T002 Add the node block template (contracts/argument-node.md) and | all | - | done (deviation) | adversarial-review.md "Round 2 (node checks)" section; node template = contracts/argument-node.md, nodes in argument-nodes/C##.md (T044), so argument-map.md carries no inline template |
| T003 Build a per-claim source pack index (matrix rows, counterarg | all | - | done | specs/rp-002-argument-nodes/source-packs.md (index, 2026-12-03) |
| T004 [US1] C01 node (RP-118): "Structured planning and determinis | RP-118 | done | done | see tasks.md note |
| T005 [US1] C07 node (RP-124): "Revision-aware edit contracts can  | RP-124 | done | done | see tasks.md note |
| T006 [US1] C13 node (RP-130): "Symbolic metrics are diagnostics,  | RP-130 | implemented_awaiting_review | open | RP-130 implemented_awaiting_review: waits on red-team reconcile RP-150 (OpenAlex search rerun) |
| T007 [US1] C02 node (RP-119): "Hierarchical plans can improve exp | RP-119 | done | done | see tasks.md note |
| T008 [US1] C03 node (RP-120): "Procedural generators complement g | RP-120 | done | done | RP-120 done in ledger.json; argument-nodes/C03.md; review-round8-C03.json |
| T009 [US1] C04 node (RP-121): "Specialized agents may improve mul | RP-121 | done | done | RP-121 done in ledger.json; argument-nodes/C04.md; review-round6-C04.json |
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
| T024 [US3] Independent adversarial check per node by a fresh revi | RP-118..RP-137 | 19 done, RP-130 open | done | 20 per-node records indexed in adversarial-review.md "Round 2 (node checks)" (lit/review-round*-C##.json) |
| T025 [US3] Revise nodes with verdict revise/concede and re-check  | all | - | open | 13 nodes with verdict revise closed in ledger after their fixes; C13 (revise) re-check waits on RP-130/RP-150 |
| T026 [US3] Align manuscript sentences for each checked claim to i | all | - | done | 2026-12-03, delegated by the lead: 52 locations, 16 ok, 20 narrowed, 16 added; node comments in manuscript.md; C13 marked (open); see "Manuscript alignment (T026)" |
| T027 [US2] Confirm, revise or drop each provisional dependency (P | all | - | done | see tasks.md note |
| T028 [US2] Edge-symmetry and circularity check across the 20 node | all | - | done | see tasks.md note |
| T029 [US2] Final combined-thesis wording plus abstract/introducti | all | - | open | lead only; needs all 20 nodes passed (C13 open) and manuscript.md |
| T030 Trace audit of at least 5 nodes (SC-002) recorded in specs/r | all | - | done | trace audit below: 5 nodes, 0 untraced |
| T031 Close RP-118..RP-137 in ledger.json with evidence paths and  | RP-118..RP-137 | 19 done, RP-130 open | open | ledger.json is the lead's; RP-130 open |
| T032, T034-T036 | see tasks.md | - | done | 708d9805 (T032); Phase 8 (T034-T036) |
| T033 independent review of checklists/argumentation.md | - | - | done | 18 of 18 ticked 2026-12-03; spec.md Clarifications "Checklist review 2026-12-03"; plan.md storage update |
| T037-T041 Phase 9 edge reconciliation | all | - | done | argument-nodes C01, C04-C07, C09, C13-C16; argument-map.md Dependency structure and Edges |
| T042 owners of C02, C10, C18, C20 | - | - | open | C02, C10, C20 met (2026-12-03 working tree); C18 Edges still says "related to C19 (proposed)" |
| T046 warrant joining clause (18 nodes) | - | - | done | 20 of 20 Warrant fields have a "Jointly" clause (verified 2026-12-03) |
| T047 FR-007 record location | RP-118..RP-137 | - | done | adversarial-review.md Round 2 (node checks); argument-map.md status column; spec.md Lead decisions 2026-12-03 |
| T048 tick T008, T009 | RP-120, RP-121 | done | done | this table |
| T049 heading and word rule | - | - | done | child specs RP-120/124/125/131 already updated; contracts/argument-node.md word rule |
| T057 node Check lines | - | - | open | node owners: C01, C04, C09, C10, C11, C16, C18, C19 still say pending |
| T058 data-model and quickstart | - | - | done | storage decision applied 2026-12-03 |
| T054, T055 stale edge notes C12, C17, C20 | - | - | done | verified in argument-nodes C12, C17, C20 (2026-12-03 working tree) |
| T056 word recount | all | - | done | spec rule: max 275 (C02 263); with bullet markers counted 281 max (not the rule) |
| T043-T045 Phase 10 convergence | all | - | done | C05/C13 labels; status.md |
| T062-T067 Phase 17 edge label reconciliation | all | - | done | inverse labels in both nodes; "relates to" only for non-inferential links; map tables match nodes (mechanical parse); C01 250; max 275 |
| T060 T026 audit follow-ups | all | - | partly done | (a), (b), (d), (e) done 2026-12-03; (c) waits for C13 (T061); see "Manuscript alignment (T026)" |

## Trace audit (T030, SC-002), 2026-12-03

Auditor: research agent that wrote none of the nodes. Sample: one node per pillar, chosen by the auditor: P1 C02, P2
C15, P3 C04, P4 C08, P5 C10 (C15 read from the working tree while another agent had uncommitted edits in it; the
others at the committed version). Method: every named work in the six fields checked against counted rows of
claim-evidence-matrix.csv (4edc693b) for that claim, or against counterarguments.md `## C##`, lit/C##.json contrary
entries or lit/redteam-C##.json; every number checked by string match in lit/C##.json or counterarguments.md; every X
number checked against experiments.md.

| Node | Literature statements | X statements | Repository (code) facts | Untraced |
|---|---|---|---|---|
| C02 | R1 Wang (Whole-Song), MELONS, Compose & Embellish; R2 Theme Transformer, MorpheuS, Yin-Yang; R3 Dai 2020, Naruse, van Kranenburg; R4 Valmeekam, Gundawar, Ding (matrix); SIMMER, Stechly, Zhou et al., Schön & Tompits, Museformer extension (counterarguments.md, lit/C02.json contrary) | X6 24/24 and 19/24, X1 60/60, X2 24/24 vs 6/24 (experiments.md X1, X2, X6) | none | 0 |
| C15 | Yeh, Choi, Dai, MPB (Almada), NCT (Takahashi); Theme Transformer, MeloForm; Jazz Transformer, Richards; DeepBach, Fischer, McAdams (matrix); DeepChoir r = 0.9, Ji, Yin (counterarguments.md) | X6 24/24, 19/24, invariances; X7 chord-tone ratio among five objectives (experiments.md) | exact-form recurrence and self-calibrated bands (lit/C15.json review records) | 0 |
| C04 | ComposerX, ChatDev, Self-collaboration, SPP, Self-Planning, MapCoder, AECP (+10.6%, 46% tokens), Stechly, Olausson, NP-Bench, CooperBench (matrix); Tran and Kiela, OneFlow, Kim et al. (+80.8%, -39% to -70%), CoComposer, CooperBench about 30% (counterarguments.md, lit/C04.json) | X4 80 stale and 80 locked refused (experiments.md table, lines 159-160); RQ04 blocked | none | 0 |
| C08 | Raffel and Ellis, MusPy, Partitura, music21, Beyer and Dai (3-5%, 13.63%), Foscarin, Hajič jr., Mayer, Nápoles (matrix); diff-tool spread 2-4x and 2.3x, RP-145 (lit/C08.json, redteam-C08.json) | X5 21/44, 19/20, 2/24, 2,521 dropped; X1 72/72, 60/60 (experiments.md) | MusicXML export drops tempo/key changes etc. (lit/C08.json code record; review-round5-C08.json) | 0 |
| C10 | Kleppmann, PAPILLON, LLM-Redactor, Ngong, CaMeL, Progent, Silent Egress, Tran et al. (matrix); Kollnig, Ganesh, Xin 45-74%, EchoLeak, Weichselbaum 75.81%, POMACS, Brandimarte (counterarguments.md, lit/C10.json) | none measures disclosure; RQ10 deferred; X1-X7 offline (experiments.md Setup) | MG-292 in-process counters (counterarguments.md) | 0 |

Result: 0 untraced statements in 5 audited nodes, so SC-002 is met for the sample. Finding: repository facts are a
fourth trace class that FR-003 did not name; spec.md "Lead decisions 2026-12-03" now states when they trace. The
audit checked that each source says what the node attributes to it only where the review files already did; it did not
re-read full texts.

## Manuscript alignment (T026, FR-008, SC-005), 2026-12-03

Sentences checked per claim (manuscript.md section: verdict; rewrite). SC-005 = 0 after the edit (by this audit).
- C01: §1 p1-p2, §1 Contrib. 4, §2.1 Text2Score, §3.2, §5.2, §9: narrowed (Text2Score result limited to trained
  executors, validity and bar bookkeeping, with ComposerX key/time-signature concession; "the one comparison" -> two
  preprints, mechanisms not isolated; "removes whole classes" -> "exposes"; claim boundary and concessions added).
- C02: §1 p2, §3.2: narrowed (trained generators; few, unreplicated, unvalidated measures; no LLM-written form plan
  tested; themes countable by construction; boundaries in pop songs).
- C03: §2.1 M6(GPT)3, §3.3, §5.3: narrowed ("followed with measured correspondence" -> small studies, some
  parameters; parameters interact) and added (complementarity unmeasured; checked LLM never compared).
- C04: §2.2, Table 7 RQ04, §8 item 7, §9: narrowed (one agent can follow the partition; music comparisons mixed and
  unmatched, not "only ... contrary"); RQ04 test = budget-matched single agent with the same partition.
- C05: §5.9, §9: narrowed (coarse classification) and added (musical diagnosis untested; 8B tool-calling drop;
  validators err both ways).
- C06: §2.2, §5.8: added (no revision test; sound-check condition; reviser reseeds against self-median, one pass).
- C07: §1, §3.6, §5.4, §9: added (granularity, write skew, over-refusal unmeasured, section locks guard metadata only).
- C08: §3.8, §5.5: added/narrowed (no lossless roundtrip claimed; counts tool- and metric-specific).
- C09: §3.6, §8 item 7: narrowed to designed, conditional recovery and addressable states; no experiment.
- C10: §3.4, §8 item 7, §9: narrowed (allowlist proviso) and added (minimization does not bound inference;
  provider retention after consent).
- C11: §3.4, Table 7 RQ11, §8 item 7: added (configurations, not locality; untested).
- C12: §3.4: narrowed ("billable" dropped) and added (completion/throughput cost; no predictability gain measured).
- C13 (open): §1 Contrib. 4, §2.4, §3.7, §5.6, §5.8, §7.1, §9: narrowed ("quality diagnostics" -> diagnostics of
  selected constructs) and added (matched reference; per-candidate judging not licensed; exploitation live risk).
  Marked `C13 (open)`; re-check when RP-130 closes.
- C14: §3.7, §5.7, §9: added (conflict and pool-size condition; X7 missed it).
- C15: §3.2, §5.6, §7.1: narrowed (recurrence is not development) and added (self-calibrated bands).
- C16: §5.3: added (settable and measurable by construction; hand-set relative targets).
- C17: §3.2, §5.2: added (checkable targets; LLM-authored plans untested).
- C18: §3.9, Table 7 RQ18: added (constraints checkable; no perceived coherence).
- C19: Table 7 RQ19, §9: narrowed (near-literal overlap with stated references, unmeasured error) and added (no
  tracing of LLM-imported material; labels checked for form only).
- C20: §1 Contrib. 4, §5.1, §9, §10: narrowed (inspection possible, not practised) and added (LLM results recorded,
  not reproducible; repetition is not replication).
Follow-ups (tasks.md T060), 2026-12-03: (a) combined thesis in argument-map.md replaced by the audited draft, marked draft until C13 closes (T029); (b) C01 Claim reads "the compiler's advantage is untested" (node 275); (d) CooperBench cited in §2.2 (Khatua2026cooperbench, counted C04-R4 link); Tran and Kiela, OneFlow and the 8B tool-calling result are R1 contrary entries, not counted links, so uncited with source comments (integrate.py behaves as designed); (e) C06 one-pass and test-only loop verified at pin 6e97dd06. Open: (c) §5.8 Jaques citation waits for C13 (T061); product name "Originality screening" kept.
