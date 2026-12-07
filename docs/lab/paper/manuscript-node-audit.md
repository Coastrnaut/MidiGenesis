# Manuscript-node audit (RP-002 T026, FR-008 / SC-005), 2026-12-03

Scope: docs/lab/paper/manuscript.md (research/paper worktree) against docs/lab/paper/argument-nodes/C01-C20.md
(Claim (final), Warrant, Qualifiers, Strongest counterargument/Response, Experiments). Test per spec.md Clarifications
(CHK007/CHK011): every assertion maps to a node field, keeps the bounding qualifiers, does not widen scope, does not turn
"can"/design rationale into a measured result, adds no quality claim. Each aligned sentence or paragraph carries
`<!-- node: C## -->`; C13 sentences carry `<!-- node: C13 (open) -->`. §3 file:line facts were not changed.

Counts (52 locations): ok 16, narrowed 20, added 16. SC-005 after the edit: 0 sentences exceeding their node (by this
audit). Abstract and §1 thesis wording are left to T029.

| # | Claim | Manuscript location | Verdict | Old -> new |
|---|---|---|---|---|
| 1 | C01, C07, C20 | §1 p1 | narrowed | "These choices affect validity, control, reproducibility and safety" -> "can affect" |
| 2 | C01, C02, C07 | §1 p2 | narrowed | revision checks "detecting edits invalidated by intervening commits" -> "..., at the granularity checked" |
| 3 | C01, C20 | §1 Contributions 4, bullet 1 | ok | design difference; X1 one machine, research-authored plans |
| 4 | C07 | §1 Contributions 4, bullet 2 | ok | design only; X4 one principal, lock flag |
| 5 | C13 (open) | §1 Contributions 4, bullet 3 | narrowed | "used as quality diagnostics" -> "diagnostics of selected constructs" |
| 6 | C01 | §2.1 Text2Score | narrowed + added | "matched comparison ... in its favour" kept, plus ComposerX valid for half the prompts but matched key and time signature on every valid output (key significantly above the plan route); mechanism not isolated; general statement limited to "trained executors and mainly validity and bar bookkeeping" |
| 7 | C03 | §2.1 M6(GPT)3 | added | complementarity unmeasured: only comparison is M6(GPT)3's listening test (hand-picked pieces, 23 listeners, no significance test) |
| 8 | C04 | §2.2 roles | narrowed + added | "role prompts partition a task into subproblems that a single prompt handles less completely" -> "a partition that one agent can also follow"; added: separate agents gained only conditionally, parity or loss at matched budgets/workloads; music comparisons mixed and unmatched |
| 9 | C06 (C04-R3) | §2.2 critic sentence | ok | "exposes errors mainly when it brings information ..." with Huang but-see |
| 10 | C13 (open) | §2.4 | ok | metrics capture selected constructs |
| 11 | C01 | §3.2 attributes | narrowed + added | "the one comparison with direct LLM note writing is a preprint on 21 prompts" -> "two preprints whose mechanisms are not isolated (Lu et al. 21 unmatched prompts; Text2Score)"; added the C01 claim boundary: advantage mainly validity and bar-duration/bar-count bookkeeping; plan-free LLM reads key/time signature as well; checking or verifier training raises adherence without a plan; brief-to-plan fidelity lossy and unmeasured; compiler advantage untested |
| 12 | C01 | §3.2 typed checks | narrowed | "constraining output to a typed language removes whole classes of such errors" -> "typed output exposes such errors to a validator" (MGL validates, it does not constrain decoding) |
| 13 | C02 | §3.2 hierarchy | narrowed | "Hierarchical ... generation ... is associated with better whole-song structure" -> "In trained symbolic generators, ..."; added few, unreplicated, unvalidated measures, no test of LLM-written form plans |
| 14 | C02, C15 | §3.2 themes | narrowed | "make their recurrence controllable and measurable" -> "countable by construction; recurrence is not development" |
| 15 | C02 | §3.2 boundaries | narrowed | "In real songs" -> "In real pop songs" |
| 16 | C17 | §3.2 end | added | section plans state targets checkable outside the generator; LLM-authored plans' effect on adherence or music untested |
| 17 | C03 | §3.3 engines | narrowed + added | "explicit parameters ... have been followed with measured correspondence" -> "In small studies, some explicit parameters ... shifted output as intended; parameters interact; checks certify compliance, not quality"; added: written constraints hold by construction at hand-encoding cost; measured gains mostly need training; checked/verifier-trained LLM never compared |
| 18 | C10 | §3.4 reasons | narrowed + added | default-deny "block exfiltration paths" -> "..., provided the allowed hosts do not relay or redirect"; added: can reduce unnecessary disclosure; minimization does not bound inference; after consent the provider receives what is sent under its retention |
| 19 | C12 | §3.4 reasons | narrowed + added | "refusing automatic resend prevents silent duplicate, billable execution" -> "avoids silent duplicate execution"; added: caps/shares/at-most-once bound spend by construction, cost completion and throughput, miss normally ended incomplete runs, no predictability gain measured |
| 20 | C11 | §3.4 reasons | added | contract, capability checks, per-call records can make comparisons of stated configurations more interpretable, not local vs hosted; untested |
| 21 | C07 | §3.6 commit-time validation | added | "... only at the granularity of what is checked" + "and it misses write skew (Berenson et al. 1995)" |
| 22 | C07 | §3.6 refusal leaves state unchanged | added | only at checked granularity; costs refused valid proposals (unmeasured); section locks guard only section metadata at commit, edits to a locked section's notes pass (verified at the pin: src/orchestration/state.cpp:363-368) |
| 23 | C09 | §3.6 recovery/history | narrowed | "Logged transactions with crash recovery return storage to the last ... state" -> "are designed to return ..., provided device, file system, fsync handling and transaction scope behave as assumed"; "revision history supports reconstruction of earlier states" -> "keeps earlier stored states addressable; records changes, not causes; restoring is not regenerating"; no experiment tests recovery, restoration, branching or transfer |
| 24 | C13 (open) | §3.7 metrics | added | each needs a matched reference, can be exploited under strong optimisation; system-level agreement with listeners does not license judging the individual candidates MidiGenesis ranks |
| 25 | C14 | §3.7 ranking | ok | score-first within a front, 64 evaluations (code facts unchanged) |
| 26 | C08 | §3.8 export | added | neither deterministic nor lossless roundtrip claimed |
| 27 | C20 | §5.1 X1 | added | LLM results recorded, not reproducible; repetition on one machine is not replication, robustness or correctness |
| 28 | C01, C17 | §5.2 X2 | ok | ceiling, no LLM; genre 24/24 vs 6/24 post hoc |
| 29 | C03, C16 | §5.3 X3 | added | in a deterministic engine parameters make attributes settable and measurable by construction; targets are hand-set style- and tempo-relative ranges |
| 30 | C07 | §5.4 X4 | ok | scope paragraph already matches the node's Experiments field |
| 31 | C08 | §5.5 X5 | narrowed | "Such counts only moderately track human-judged severity" -> "differ between diff tools and between metrics and only moderately track ...; our counts hold for one canonical comparison (note events) only" |
| 32 | C13 (open), C15 | §5.6 X6 | ok | construct checks only |
| 33 | C14 | §5.7 X7 | added | Pareto retention only when a few objectives genuinely conflict and the pool populates the front; X7 missed the condition (near-unrelated objectives, pools of 10, weights never varied), shows nothing a few weightings would miss |
| 34 | C06 | §5.8 MG-286 | added | no experiment tests revision; literature supports bounded revision only with a sound, reviser-invisible check, model-dependent gains, resampling competitive; product reviser reseeds a window against distance from the song's own median (revision_specialist.cpp:192-214, localization.cpp:136-147, both verified at the pin), studio runs one pass, multi-round loop test-only (node code alignment at origin/main, not re-verified at the pin) |
| 35 | C13 (open) | §5.8 MG-287 | added | product's evolutionary search iterates selection, so exploitation remains a live risk |
| 36 | C05 | §5.9 tools | narrowed + added | "classified by inspection" -> "classified coarsely by inspection"; added: musical diagnoses untested, a small model calling tools itself gave more wrong answers, validators err both ways |
| 37 | C04 | §6 Table 7 RQ04 | narrowed | "budget-matched single-agent ... baselines" -> "a budget-matched single agent following the same role partition, and ..." |
| 38 | C11 | §6 Table 7 RQ11 | added | results compare stated configurations, not local vs hosted (needs the same open weights both ways) |
| 39 | C18 | §6 Table 7 RQ18 | added | arms could check album-level constraints, not perceived coherence, heard links or diversity |
| 40 | C19 | §6 Table 7 RQ19 | added | even then the screen sees only user-chosen references |
| 41 | C15, C13 (open) | §7.1 circularity | added | checks are guards needing human-referenced bands; MidiGenesis bands self-calibrated, show consistency with the engine's output, not human practice |
| 42 | C04, C07, C09, C10, C11 | §8 item 7 | narrowed + added | "the only in-domain comparison found is contrary (Xing et al.)" -> "the in-domain comparisons found are mixed and unmatched, and the one single-agent comparison favours the single agent on an automatic aesthetics predictor"; added C10 design rationale, C09 designed not measured |
| 43 | C01 | §9 plan bullet | ok | |
| 44 | C04 | §9 roles bullet | ok | |
| 45 | C05 | §9 tools bullet | ok | |
| 46 | C13 (open), C14 | §9 metrics bullet | ok | |
| 47 | C20 | §9 determinism bullet | ok | |
| 48 | C10 | §9 privacy bullet | ok | |
| 49 | C07 | §9 edit-safety bullet | ok | |
| 50 | C19 | §9 originality bullet | narrowed + added | "Similarity measures can flag possible overlap" -> "near-literal overlap with stated references, at an error rate we did not measure"; added: neither provenance nor screen traces material an LLM imports from training data; labels are user declarations checked for form |
| 51 | C20 | §10 conclusion | narrowed + added | "recorded derivation trails let reviewers inspect how results were produced" -> "make it possible ..., which does not mean that they do"; added LLM results recorded, not reproducible |
| 52 | all | Abstract | ok (unchanged) | left to T029; no sentence exceeds a node (no quality claim; X1-X7 numbers match node Experiments fields) |

## Contradictions and open points not resolved here

1. argument-map.md `## Combined thesis` says the system is "more controllable, checkable, re-executable ... and safe
   to edit" (comparative). No node supports a comparative gain (C01 "should", C07/C09/C10/C11 design rationale,
   C20 one machine). T029 should replace it (draft below).
2. C01 Claim says "the compiler is untested"; manuscript §3.2/Table 2 say MGL compile is tested-repo, tested-X1,
   tested-X5. evidence/literature/C01.json shows the intended meaning is "compiler advantage untested"; the manuscript uses that
   reading. Suggest the C01 owner reword to "the compiler's adherence advantage is untested".
3. §5.8 cites Jaques et al. 2017 for "a proxy can rise while the target falls"; C13 R3 lists Gao et al. and Wu et al.
   2026, and C13's Qualifiers say KL-anchored pressure (Jaques's method family) reported listener gains. Not edited
   (citation rule: counted links only; C13 open). Re-check when C13 closes.
4. Two added concessions are uncited because their sources are not in bibliography.bib: C05 "a small model calling
   tools itself gave more wrong answers" (Llama-3.1-8B GSM8K) and C04 "parity or loss at matched budgets"
   (CooperBench, Tran and Kiela, OneFlow). Lead: add the counted links to the bibliography or keep them uncited.
5. C06 code facts: "studio runs one pass, multi-round loop test-only" is the node's origin/main code alignment
   (coordinator.cpp:39, 122-127, 641-657), not re-verified at the pin f30c9b8d; the reseed and self-median lines were
   verified at the pin.
6. Table 2 and §3.9 keep the product component name "Originality screening"; C19's title says the screen is not an
   overlap-risk assessment. Wording kept because it names a component; the §9 bullet now carries C19's limits.

## Draft combined-thesis paragraph for T029 (not applied; C13 open)

MidiGenesis places a typed, deterministic, transactional substrate between a general-purpose language-model planner
and the notes. On its deterministic offline path this substrate can make explicit musical targets checkable outside
the generator (plan fields; section, motif and harmony targets; timing, density and velocity parameters), can refuse
edits that are stale or touch locked units at the granularity it checks, can re-execute a realisation from a recorded
plan and seed on one machine and build, and can make cost and network boundaries explicit by design. Each property
rests on literature by analogy or on design rationale, plus seven offline tests that include no language model.
Whether LLM-written plans beat direct note writing, whether roles or tools help, and how models compare remain
untested; LLM outputs are recorded, not reproducible. Symbolic metrics serve as diagnostics of selected constructs
(C13, open), so the thesis claims no better music, quality or listening benefit.
<!-- node: C01, C02, C03, C07, C10, C11, C12, C13 (open), C15, C16, C17, C20 -->
