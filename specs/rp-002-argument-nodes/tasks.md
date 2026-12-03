# Tasks: Argument nodes and combined thesis (RP-WP2)

**Input**: specs/rp-002-argument-nodes/ (spec.md, plan.md, research.md, data-model.md, contracts/argument-node.md)
**Ledger mapping**: RP-118..RP-137 = C01..C20. A node task is checked only when its RP ID is `done` in
`docs/lab/paper/ledger.json`. Paths are relative to `docs/lab/paper/` unless they start with `specs/`.
Each node task: precondition = the claim's four WP1 tasks closed (RP-(38+4(c-1))..+3); write the block per
contracts/argument-node.md (six fields, <= 275 words, target 250, every sentence traced, no music-quality claim).

## Phase 1: Setup
- [X] T001 Combined-thesis skeleton with pillars P1-P5, provisional dependencies and 20 pending node rows in argument-map.md (commit 168771da)
- [X] T002 Add the node block template (contracts/argument-node.md) and a `## Round 2 adversarial checks` section header to argument-map.md and adversarial-review.md — done (deviation): adversarial-review.md has the section as "Round 2 (node checks)" (2026-12-03); argument-map.md gets no inline template because nodes live in argument-nodes/C##.md (T044) and contracts/argument-node.md is the template

## Phase 2: Foundational
- [X] T003 Build a per-claim source pack index (matrix rows, counterargument entry, WP1 argument notes, bearing X results) in specs/rp-002-argument-nodes/source-packs.md — done: specs/rp-002-argument-nodes/source-packs.md (index generated 2026-12-03 from matrix 4edc693b, counterarguments.md, lit/C##.json, redteam files, node Experiments lines)

## Phase 3: User Story 1 - One argument node per claim (P1)
Goal: 20 complete nodes. Independent test: a closed claim's block has all six fields and passes the trace audit.
Order: pillar roots C01, C07, C13 first; then the rest as their evidence closes. Drafting may run in parallel in
scratch files; writes to argument-map.md are serialized (no [P]). Candidate experiments are provisional: confirm
against experiments.md.

- [X] T004 [US1] C01 node (RP-118): "Structured planning and deterministic compilation can improve constraint adherence"; candidate experiments X1, X2; block in argument-map.md (done: RP-118 done in ledger.json; node in docs/lab/paper/argument-nodes/C01.md, first commit 8ce325d7, linked from the argument-map status table instead of an inline block)
- [X] T005 [US1] C07 node (RP-124): "Revision-aware edit contracts can preserve accepted state under conflicting proposals"; candidate experiments X4; block in argument-map.md (done: RP-124 done in ledger.json; node in docs/lab/paper/argument-nodes/C07.md, first commit d5641b9d, linked from the argument-map status table instead of an inline block)
- [ ] T006 [US1] C13 node (RP-130): "Symbolic metrics are diagnostics, not universal quality measures"; candidate experiments X6; block in argument-map.md (open: node written, RP-130 is implemented_awaiting_review in ledger.json) — still open 2026-12-03: RP-130 implemented_awaiting_review, waiting on red-team reconcile RP-150 (OpenAlex search rerun)
- [X] T007 [US1] C02 node (RP-119): "Hierarchical plans can improve explicit long-form structural control"; candidate experiments X2; block in argument-map.md (done: RP-119 done in ledger.json; node in docs/lab/paper/argument-nodes/C02.md, first commit 5849d180, linked from the argument-map status table instead of an inline block)
- [X] T008 [US1] C03 node (RP-120): "Procedural generators complement general-purpose LLMs without model training"; candidate experiments X2, X3; block in argument-map.md (done: RP-120 done in ledger.json; node in docs/lab/paper/argument-nodes/C03.md; checked by lit/review-round8-C03.json)
- [X] T009 [US1] C04 node (RP-121): "Specialized agents may improve multitrack coordination under matched budgets"; candidate experiments none expected; confirm; block in argument-map.md (done: RP-121 done in ledger.json; node in docs/lab/paper/argument-nodes/C04.md; checked by lit/review-round6-C04.json)
- [X] T010 [US1] C05 node (RP-122): "Executable musical tools can reduce unsupported revision diagnoses"; candidate experiments none expected; confirm; block in argument-map.md (done: RP-122 done in ledger.json; node in docs/lab/paper/argument-nodes/C05.md, first commit 04f2b022, linked from the argument-map status table instead of an inline block)
- [X] T011 [US1] C06 node (RP-123): "Bounded critique and revision can improve specified constraints, not necessarily aesthetics"; candidate experiments none expected; confirm; block in argument-map.md (done: RP-123 done in ledger.json; node in docs/lab/paper/argument-nodes/C06.md, first commit ff1bac17, linked from the argument-map status table instead of an inline block)
- [X] T012 [US1] C08 node (RP-125): "Editable symbolic outputs support roundtrip and cross-tool inspection"; candidate experiments X5; block in argument-map.md (done: RP-125 done in ledger.json; node in docs/lab/paper/argument-nodes/C08.md, first commit 9bf8c347, linked from the argument-map status table instead of an inline block)
- [X] T013 [US1] C09 node (RP-126): "Versioned persistence can improve recoverability and provenance"; candidate experiments X4; block in argument-map.md (done: RP-126 done in ledger.json; node in docs/lab/paper/argument-nodes/C09.md, first commit c5b891b3, linked from the argument-map status table instead of an inline block)
- [X] T014 [US1] C10 node (RP-127): "Explicit offline/remote boundaries can reduce unnecessary disclosure"; candidate experiments none expected; confirm; block in argument-map.md (done: RP-127 done in ledger.json; node in docs/lab/paper/argument-nodes/C10.md, first commit 3c3ac590, linked from the argument-map status table instead of an inline block)
- [X] T015 [US1] C11 node (RP-128): "A provider-neutral layer enables scoped local-vs-remote comparison"; candidate experiments none expected; confirm; block in argument-map.md (done: RP-128 done in ledger.json; node in docs/lab/paper/argument-nodes/C11.md, first commit 4b4ca3a6, linked from the argument-map status table instead of an inline block)
- [X] T016 [US1] C12 node (RP-129): "Budget reservation and bounded calls improve operational predictability"; candidate experiments none expected; confirm; block in argument-map.md (done: RP-129 done in ledger.json; node in docs/lab/paper/argument-nodes/C12.md, first commit 095eb58f, linked from the argument-map status table instead of an inline block)
- [X] T017 [US1] C14 node (RP-131): "Pareto search retains distinct trade-offs better than an unqualified single score"; candidate experiments X7; block in argument-map.md (done: RP-131 done in ledger.json; node in docs/lab/paper/argument-nodes/C14.md, first commit 5f59fa6a, linked from the argument-map status table instead of an inline block)
- [X] T018 [US1] C15 node (RP-132): "Explicit harmonic context and motifs can improve defined melody-structure measures"; candidate experiments X6; block in argument-map.md (done: RP-132 done in ledger.json; node in docs/lab/paper/argument-nodes/C15.md, first commit 772e26de, linked from the argument-map status table instead of an inline block)
- [X] T019 [US1] C16 node (RP-133): "Explicit rhythmic and expressive parameters improve control of measurable attributes"; candidate experiments X3, X6; block in argument-map.md (done: RP-133 done in ledger.json; node in docs/lab/paper/argument-nodes/C16.md, first commit a36dee8a, linked from the argument-map status table instead of an inline block)
- [X] T020 [US1] C17 node (RP-134): "Section-level plans can improve measurable full-song brief adherence"; candidate experiments X2; block in argument-map.md (done: RP-134 done in ledger.json; node in docs/lab/paper/argument-nodes/C17.md, first commit db848973, linked from the argument-map status table instead of an inline block)
- [X] T021 [US1] C18 node (RP-135): "A shared album plan can coordinate cross-track constraints while retaining diversity"; candidate experiments none expected; confirm; block in argument-map.md (done: RP-135 done in ledger.json; node in docs/lab/paper/argument-nodes/C18.md, first commit 9f55fd73, linked from the argument-map status table instead of an inline block)
- [X] T022 [US1] C19 node (RP-136): "Provenance and similarity screening support auditable overlap-risk assessment"; candidate experiments X5; block in argument-map.md (done: RP-136 done in ledger.json; node in docs/lab/paper/argument-nodes/C19.md, first commit 1672ecd7, linked from the argument-map status table instead of an inline block)
- [X] T023 [US1] C20 node (RP-137): "An openly documented hybrid platform can serve as a reproducible research instrument"; candidate experiments X1, X5; block in argument-map.md (done: RP-137 done in ledger.json; node in docs/lab/paper/argument-nodes/C20.md, first commit 0708592a, linked from the argument-map status table instead of an inline block)

## Phase 4: User Story 3 - Adversarial check and manuscript alignment (P1)
Goal: every node checked and the manuscript aligned. Independent test: per claim, a round-2 record with no open
objection and manuscript sentences no stronger than the node.

- [X] T024 [US3] Independent adversarial check per node by a fresh reviewer given only the node, matrix and counterarguments; one record each (objections, resolution, verdict pass/revise/concede) in adversarial-review.md round 2 (RP-118..RP-137) — done: 20 per-node checks are lit/review-round*-C##.json (node_review + closure), indexed one line per claim with verdict pass/revise in adversarial-review.md "Round 2 (node checks)" (T047); C13's verdict is revise
- [ ] T025 [US3] Revise nodes with verdict revise/concede and re-check in argument-map.md — open: the 13 revise nodes other than C13 were closed in ledger.json after their fixes; C13 re-check waits on RP-130/RP-150
- [X] T026 [US3] Align manuscript sentences for each checked claim to its node (lead only, cite node) in manuscript.md — done: 2026-12-03 (delegated by the lead): 52 manuscript locations compared claim by claim with C01-C20 (16 ok, 20 narrowed, 16 added concession or qualifier); every aligned sentence or paragraph carries `<!-- node: C## -->`, C13 sentences `<!-- node: C13 (open) -->` (re-check when RP-130 closes); per-claim record in status.md "Manuscript alignment (T026)"; abstract and thesis wording left to T029

## Phase 5: User Story 2 - Combined thesis final (P1)
Goal: confirmed thesis and dependency structure. Independent test: every edge appears in both endpoint nodes; no
music-quality claim.

- [X] T027 [US2] Confirm, revise or drop each provisional dependency (P1→P2, P1+P4→reproducibility, P3 needs P4, P3 needs P5, P5 qualifies) with reasons in argument-map.md (done in Phase 9, T040: argument-map.md "Dependency structure" rewritten from the reconciled node Edges lines)
- [X] T028 [US2] Edge-symmetry and circularity check across the 20 nodes in argument-map.md (done in Phase 9, T037-T041: symmetry script over all 20 Edges fields; no mutual-support pair; one residual one-sided link, C02 "relates to C01", listed for C02's owner)
- [ ] T029 [US2] Final combined-thesis wording plus abstract/introduction alignment in argument-map.md and manuscript.md — open: lead only; needs all 20 nodes passed (C13 open) and manuscript.md

## Phase 6: Closure

- [X] T030 Trace audit of at least 5 nodes (SC-002) recorded in specs/rp-002-argument-nodes/status.md — done: 5 nodes (C02, C15, C04, C08, C10; one per pillar) audited 2026-12-03, 0 untraced; specs/rp-002-argument-nodes/status.md "Trace audit"
- [ ] T031 Close RP-118..RP-137 in ledger.json with evidence paths and set the status table rows to closed in argument-map.md — open: ledger.json is the lead's and RP-130 is open; the status column already names each node's review file and state (T047)

## Dependencies
WP1 (specs/rp-001-evidence-round2) per claim → node task → adversarial check → manuscript alignment. Thesis tasks
after all 20 nodes are checked. Nodes for different claims are parallel only in drafting; argument-map.md edits are
serialized by the lead.

## Parallel example
Draft C01, C07 and C13 nodes in parallel in scratch files, then the lead merges them into argument-map.md.

## Strategy
MVP = C01 node end to end (draft, check, manuscript) as the pattern; then pillar roots; then the rest.

## Phase 7: Convergence
- [X] T032 Correct the "Known weak points" counts in argument-map.md (states 37 thin and 29 no-direct reasons; ledger baselines give 36 and 35) from the reconciled WP1 figures per FR-003 (contradicts) (done in commit 708d9805: argument-map.md now states 36 thin and 35 without direct evidence)
- [X] T033 Have a reviewer other than the spec author evaluate specs/rp-002-argument-nodes/checklists/argumentation.md (CHK001-CHK018) and fold failing items into spec.md per FR-007 (missing) — done: independent review 2026-12-03, 0 -> 18 of 18 ticked (6 met as written, 12 met after a dated Clarification "Checklist review 2026-12-03" in spec.md; plan.md storage updated to argument-nodes/C##.md); delivery gaps found go to Phase 11

## Phase 8: Round 5 gate status refresh (2026-12-03, origin/main a3408665)
- [X] T034 Verify MG-612..643 states in `.autonomy/ledger.json` at origin/main a3408665 (28 of 32 pass; MG-629/630 pass; MG-638, MG-639, MG-642, MG-643 not) and replace every "not yet gated" statement about MG-629/630 in manuscript.md (sec. 3.9, capability table, RQ18 row), experiments.md, handoff.md and novelty-matrix.md with "pass at the batch gate on main a3408665, 2026-12-03", keeping "not evaluated"
- [X] T035 Add a dated update note (no rewrite of history) to baseline.md after the RQ18 update and append a dated note to deviations.md item 17; confirm argument-map.md has no stale gate-status statement
- [X] T036 Run `python -I scripts/quality_gate.py scan` (clean) and grep the paper files for "not yet gated", "merged, not gated" and "4 of 32" (0 hits outside dated historical notes)

## Phase 9: Edge reconciliation across the 20 nodes (2026-12-03)
Goal: every inferential edge stated by both endpoint nodes with an allowed label (supports, depends on, qualifies;
"supported by"/"qualified by" as inverses); one-sided edges reciprocated or dropped from their content; map tables
match the nodes. Scope: Edges fields of C01, C04-C07, C09, C13-C16 (plus C01's items below), argument-map.md
Dependency structure and Edges sections. Word rule: six field bodies <= 275 (target 250); whole-file count stated.
- [X] T037 List one-sided edges from argument-map.md "Not reciprocated" plus a symmetry script over all Edges fields (scratch only)
- [X] T038 C01: allowed labels only; "enables C15-C18" split into one "supports" entry per claim with a reason; C06 and C02 links dropped as non-inferential (reason in C01 Open items); Experiments names the claim each of X3-X7 tests; field bodies 266 -> 262
- [X] T039 Reciprocate or drop per node: C04 (qualified by C10), C05 (supports C04, C06; qualified by C10, C12), C06 (supported by C07; qualified by C10, C12, C14), C07 (supports C04, C05; old "R4 from C01" removed), C09 (supports C12; qualified by C10), C13 (qualifies C02-C06, C08, C15-C17), C14 (relates to C20 via X7), C15 ("proposed" removed; Experiments names X1-X5 claims), C16 (relates to C17; C15 sibling dropped; Experiments names X2, X4-X7 as not bearing)
- [X] T040 Rewrite argument-map.md "Dependency structure" and "Edges" (reciprocated, non-inferential, not reciprocated, dropped, label repairs left to their nodes)
- [X] T041 Re-run the symmetry script (remaining: C02 -> C01 one-sided; C08/C11/C20 negatives, displaced reasons and P4 pillar notes are not edges) and the word count; `python -I scripts/quality_gate.py scan` clean
- [ ] T042 Owners of C02, C10, C18, C20 (not edited here): C02 drop "relates to C01"; C10 label its C09 edge "qualifies C09" and unflag C04-C06; C18 and C20 drop "proposed"/"flagged" on edges now stated by both — partly met 2026-12-03 (working tree): C02 has no C01 edge; C10 labels C09 "qualifies" and C04-C06 "reciprocated"; C20 has no proposed/flagged; open: C18 Edges still says "related to C19 (proposed)" (node owner)

## Phase 10: Convergence
- [X] T043 Repair the remaining non-allowed edge labels pair by pair (C13 "bears on C14", C05 "depends on C13" against C13 "qualifies C05", relates-to links C02-C03, C14-C20, C16-C17, C18-C19, C19-C20): relabel to supports/depends on/qualifies in both nodes or record each as non-inferential in argument-map.md per SC-004 (partial)
- [X] T044 Record in specs/rp-002-argument-nodes/status.md that node blocks live in docs/lab/paper/argument-nodes/C##.md (linked from the argument-map status table) rather than inline in argument-map.md per plan: storage decision (partial)
- [X] T045 Refresh specs/rp-002-argument-nodes/status.md task rows from ledger.json and tasks.md (17 node tasks done, RP-120/121/130 awaiting review, Phase 9 done) per FR-009 (partial)

## Phase 11: Convergence
- [X] T046 Add the joining clause the warrant needs (how R1-R4 together reach the claim, or why no reason alone suffices) to the 18 nodes whose Warrant only lists the reasons (all but C02 and C10; C12's "so" covers R3 only), keeping six field lines <= 275 tokens, each by its node owner per FR-002 (partial) — done (verified 2026-12-03, working tree): all 20 Warrant fields carry a joining clause ("Jointly"/"jointly": which reason covers which part of the claim), added by the node owners; six field lines within 275 (T056)
- [X] T047 Decide and record where the FR-007 per-node check lives: adversarial-review.md has no round-2 section while per-claim independent reviews sit in lit/review-round*-C##.json (node_review, closure_verdict); either index those as the round-2 record with a pass/revise/concede verdict per node or write the section, then update the argument-map status column per FR-007 (partial) — done: decision recorded in spec.md "Lead decisions 2026-12-03"; adversarial-review.md "Round 2 (node checks)" (20 lines); argument-map.md status column names the review file and state for the 9 pending rows
- [X] T048 Tick T008 and T009 (RP-120 and RP-121 are done in ledger.json) and refresh their status.md rows per FR-009 (partial) — done: T008 and T009 ticked; status.md rows refreshed 2026-12-03
- [X] T049 Update the heading clarification of the child specs RP-120, RP-124, RP-125 and RP-131 (they state `## C##`; nodes now use `### C## (RP-1xx) - <short title>`, 2026-12-03) and the contract's "<= ~250 words" to the 275 hard limit and counting rule per plan: storage decision (contradicts) — done: child specs RP-120, RP-124, RP-125, RP-131 already state the `### C##` heading ("RP-002 T049" notes); contracts/argument-node.md word rule now 275 hard limit with the counting rule

## Phase 12: Last one-sided edges (2026-12-03)
Edits only the Edges fields of C01, C10, C20 and the argument-map Edges tables (C03, C07, C08, C14, C15 untouched).
- [X] T050 C10 -> C09 (qualifies; opt-in transcripts limit what versioned storage keeps): real; C09 already states "qualified by C10 (opt-in transcripts)", so C10's stale "flagged" became "reciprocated"
- [X] T051 C20 -> C01 (depends on; repeatability, X1): real, C01's deterministic realisation is part of C20's re-executable offline path; C01 Edges now states "supports ... C20 (repeatability, X1)" (supports list merged under one verb, one entry per target; six fields 276 -> 275 tokens), C20 drops "flagged: C01"
- [X] T052 C17 -> C13 and C17 -> C16: verified already stated on both sides (C13 "qualifies C02-C06, C08, C15-C17"; C16 "relates to C17", non-inferential); no edit. argument-map.md: C01 -> C20 added to reciprocated, C10 -> C09 row updated, "Not reciprocated" table emptied
- [X] T053 Re-run the symmetry script over all 20 Edges fields: no one-sided inferential edge left; remaining one-name mentions are negatives or notes (C08 "No C05 edge", "P4 with C09"; C11 "C04, C13 edges dropped"; C05/C06 name C12 while C12's parenthetical calls them unreciprocated) and `python -I scripts/quality_gate.py scan` clean
- [X] T054 Owners of C12 and C17 (not edited here): C12 drop the stale "(C05, C06 unreciprocated)" and "(records; unreciprocated)" notes (C05, C06 and C09 state the edges); C17 drop "(proposed)" and correct its Open items note that C13 and C16 name no C17 edge — done (verified 2026-12-03): C12 Edges carry no unreciprocated notes; C17 Edges have no "(proposed)" and its Open items say C13 and C16 reciprocate

## Phase 13: Convergence
- [X] T055 Drop the "(proposed)" marker from the Edges labels of C17 and C20 (every edge they state is now stated by the other endpoint; C17's Open items note on C13 and C16 is stale), by each node's owner, per SC-004 (partial) — done (verified 2026-12-03): no "(proposed)" in the Edges of C17 and C20
- [X] T056 Recount the six field bodies of every node by the round-6 method (bold labels and bullet markers counted) and trim those over 275: on 2026-12-03 a scratch count gave C03 279, C05 276, C06 284, C07 277, C08 280, C10 277, C14 280, C15 278, C16 288, C17 276, C19 278 (C03, C07, C08, C14, C15 were mid-edit by another agent; recount after it lands) per plan: word rule (partial) — done 2026-12-03 by the spec.md counting rule (bullet markers excluded; spec.md Lead decisions): max 275 (C01, C03, C05-C07, C11, C13-C17, C19, C20 at 275; C02 263); counting the 6 markers adds 6 (max 281), which is not the rule; recount if a node changes

## Phase 14: Convergence
- [ ] T057 Replace the stale "pending (lead ...)" Check lines of argument-nodes C01, C04, C09, C10, C11, C16, C18, C19 with the review file and verdict recorded in adversarial-review.md "Round 2 (node checks)", by each node's owner, per FR-007 (partial) — open: node files are owned by the node agents (outside this agent's edit scope); C13's line waits on RP-130
- [X] T058 Update data-model.md ("block in argument-map.md") and quickstart.md step 1 to the storage decision (nodes in docs/lab/paper/argument-nodes/C##.md; checks indexed in adversarial-review.md Round 2) per plan: storage decision (contradicts) — done 2026-12-03: data-model.md and quickstart.md steps 1 and 4 updated

## Phase 15: Manuscript alignment audit (2026-12-03)
- [X] T059 Sentence-level FR-008/SC-005 audit of manuscript.md against the 20 nodes (Claim, Warrant, Qualifiers, Counterargument/Response, Experiments): 52 locations, 0 sentences left exceeding their node; §3 file:line facts unchanged except one added pin-verified fact (section locks, `src/orchestration/state.cpp:363-368`) and the C06 reviser lines (`revision_specialist.cpp:192-214`, `localization.cpp:136-147`); `python -I scripts/quality_gate.py scan` clean
- [ ] T060 Follow-ups from the T026 audit, by their owners: (a) argument-map.md combined thesis is comparative ("more controllable ... safe to edit"), stronger than every node: replace in T029; (b) C01 Claim "the compiler is untested" reads against manuscript Table 2 (MGL compile tested-repo, X1, X5): C01 owner to say "the compiler's adherence advantage is untested"; (c) §5.8 cites Jaques et al. 2017 for proxy over-optimisation while C13's Qualifiers cite KL-anchored gains: re-check when C13 closes; (d) two added concessions are uncited because their counted links are not in bibliography.bib (C05 8B tool-calling drop; C04 matched-budget parity or loss): lead to add or keep uncited; (e) C06 "studio one pass, multi-round loop test-only" is origin/main code alignment, not re-verified at the pin — done (2026-12-03, lead-delegated): (a) argument-map.md `## Combined thesis` replaced by the manuscript-node-audit.md draft paragraph, checked against all 20 Claim (final) fields (no comparative claim; deterministic offline path; "can"; LLM outputs recorded, not reproducible; C13 open; no better music), marked "Draft until C13 closes (T029)"; (b) C01 Claim "the compiler is untested" -> "the compiler's advantage is untested" (lit/C01.json meaning), offset by dropping "the" before "lossy prose-to-targets translation" in the Warrant, node 275, rp-118 tasks.md Phase 19; (d) cause: Tran and Kiela (arxiv:2604.02460; only an uncounted C11-R2 link), OneFlow (arxiv:2601.12307) and the 8B result (Barkley and van der Merwe 2024, arxiv:2410.19385) are lit/C04.json / lit/C05.json R1 contrary entries, not counted links, so integrate.py (bib = works of counted links) correctly omits them: no bug; CooperBench is a counted C04-R4 link, so §2.2 now cites (Khatua et al. 2026) with a bibkey comment Khatua2026cooperbench; the other two and the §5.9 8B sentence stay uncited with HTML comments naming lit/C04.json and lit/C05.json; (e) verified at pin 6e97dd06: coordinator.cpp:629-646 calls proposeRevisions once; DurableCritiqueLoop::run only from full_song_workflow.cpp:431, runFullSongWorkflow only from tests (incl. tests/tools/real_validation.cpp:1446); revision_specialist.cpp and localization.cpp identical to origin/main; §5.8 sentence holds at the pin (verification comment added). Open: (c) waits for C13 (RP-130) and T061; audit item 6 (Table 2/§3.9 product name "Originality screening") kept as a component name, §9 carries C19's limits

## Phase 16: Convergence
- [ ] T061 Re-check the seven manuscript.md locations marked `<!-- node: C13 (open) -->` (§1 Contributions 4, §2.4, §3.7, §5.6, §5.8, §7.1, §9) against the final C13 node once RP-130 closes, then drop "(open)" from the markers and record the result in status.md "Manuscript alignment (T026)"; FR-008 requires alignment after the node passes, and C13 has not passed per FR-008, SC-005 (partial)
