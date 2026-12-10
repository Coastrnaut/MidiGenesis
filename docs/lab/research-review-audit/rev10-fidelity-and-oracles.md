# REV-10: treatment fidelity, independent evaluators and controls

Review item: `docs/lab/research-review.md:441` (REV-10, P1, Engineering/Research). Acceptance text: "Actual treatment
fidelity and independent evaluator/negative controls; note when registered study cannot supply them rather than
changing it."

Status: research audit, 2026-12-09, research/paper worktree. Read-only. Nothing was built, run or registered. No run
output was opened. No registered entry, protocol or deviation text is changed by this note.

Owner decisions that shape it (2026-12-09):
- The RC1 runs on the frozen build are exploratory. For them this note only says what each registered entry can and
  cannot supply. Gaps are disclosed, never fixed by changing an entry.
- The later 400 USD study (REV-14 draft) is still unregistered. For it this note designs the oracles, fidelity checks
  and controls, as input to the Round 8 planning items P01-P06 and the reviewer P08.

## 0. Terms

- **Treatment-fidelity check.** Evidence that an arm got the treatment its label claims: the configuration was the
  registered one, locks were really applied, tools were really offered (and used or not), k plans were really
  generated, the ablated element was really removed.
- **Independent evaluator.** The thing that scores the outcome is not the code under test. Three grades are used here:
  - *external*: a source or mechanism outside the project (an OS API, a byte hash, published tables);
  - *separate code*: written apart from the product function and linking no product code (the oracle rule R1-R7 of
    `docs/lab/round8/oracle-independence.md`), but still written inside the project;
  - *product*: the product's own analyzer or checker. This is not independent.
- **Negative control.** An input or arm where the right answer is "no effect" or "flag it", fixed before the run.
- **Positive control.** An input where the right answer is a known effect the instrument must find.

## 1. Sources read

- `docs/lab/round6/experiments-r6.md` (registry, 42 frozen entries; read only).
- `docs/lab/round7/run-readiness-matrix-2026-12-08.md` (FZ-06 compensating check; paid work section).
- `docs/lab/research-review-audit/rev11-limitations-register.md`, `rev12-metric-validity.md`,
  `rev14-new-study-protocol-draft.md` (sections 3, 4, 10).
- `docs/lab/paper/v2/rp031-protocol.md`, `paid-supplement-draft.md`, `paid-supplement-row-draft.md`,
  `reproduction-rules.md` section 2a.
- `docs/lab/round8/oracle-independence.md` (rules R1-R7).
- Oracle code, read only: `scripts/experiments/smf.py`, `scripts/experiments/stats.py`,
  `scripts/experiments/theory_reference/theory_reference.py`, `tests/oracles/` (`fileformat/smf.h`, `stats/stats.h`,
  `CMakeLists.txt`), `cmake/OracleIndependence.cmake`.
- Record fields, read only: `src/evolution/comparative_benchmark.cpp:841` (bench cell `tool_calls`),
  `tests/tools/real_validation.cpp:500` (wire log `response_model`), `:945` (keep-copy index with `model_id` and
  `d_candidate`).

## 2. Part 1: what each RC1 entry family can and cannot supply

### 2.1 Common to every RC1 entry

- **Configuration fidelity (all 42).** The FZ-06 compensating check (`run-readiness-matrix-2026-12-08.md`, "Common to
  every entry") compares every recorded call's config, program, argv, order and count with the frozen plan, and the
  config folders' binaries with the evidence-build record. Evidence: the run folder's `MANIFEST.sha256`, journal,
  `attempts.jsonl` and operator log, beside `docs/lab/engineering/rounds/round6/evidence-build.json`. This shows the
  right binary ran the right command. It does not show that the arm's mechanism acted inside that command. The
  per-family tables below cover that.
- **Labels from construction.** Many entries use planted cases. The labels are independent of the checker under test.
  But the planting libraries, fixtures and briefs were written inside the project, mostly by agent sessions. So the
  ground truth is *separate code*, never *external*. This holds for every row marked "planted" below.
- **No listener, no outside material.** No entry has a human evaluator or independently written music
  (`rev12-metric-validity.md` section 7, gaps 2 and 8). This is a cross-cutting gap, not repeated per row.
- **Mocks.** A mock arm checks the pipeline. It is never a model result (registry conventions).

Column key: **Fidelity** = how to show the arm got its treatment; **Evaluator** = grade of the scorer;
**Controls** = registered negative (N) or positive (P) controls; **Cannot supply** = disclose, do not change.

### 2.2 Family A: determinism and reproducibility (E01, E26)

| Entry | Fidelity | Evaluator | Controls | Cannot supply |
|---|---|---|---|---|
| E01 | FZ-06 per-call config is the key check: arm 2 must run `midigenesis_studio_core` from core-release, arm 3 the fp-fast-probe binary. Evidence: the call list and the three config records in evidence-build.json. | external (SMF sha256 byte identity) | N: arm 1 repeat (must be identical) | Cross-compiler and cross-machine identity (one toolchain, one machine). |
| E26 | Both arms run with `--rerun-all`, so no reuse. Evidence: arm B's fresh worktree commit and configure log. | external (content root hash) | P: the random-token stage must be the only mismatch when enabled. N: same-build repeat A vs A'. | A different machine (Track A is separate). Volatile fields are compared descriptively only. |

### 2.3 Family B: engine and plan mechanism contrasts (E02, E03, E10, E11, E17, E29, E31)

| Entry | Fidelity | Evaluator | Controls | Cannot supply |
|---|---|---|---|---|
| E02 | Registered manipulation check per element (by_construction): flat plan has 1 declared section; THEME removes motif recurrence; REGISTER removes the register field. Ablated files frozen by sha256 manifest. | separate code: the notes-only segmentation script, frozen with the entry, ignores declared SECTIONs. Off-target key uses product `estimateKey` (product). | N: looped-control arm (loop vs form) | The S3 songs and briefs are LLM-written in the project (DEV 23 also: S1 reads the regenerated corpus). The segmentation script was written in the project. No outside form annotation. |
| E03 | The set parameter level per realisation is in the grid record. Whether the engine honoured it is the outcome itself. | product (the measured value comes from product analyzers) | N: shuffled pairing (permutation null of rho = 0). Dead-zone count. | An independent measurement of density, energy, swing, velocity and TENSION. The entry measures the product against itself. |
| E10 | Guarded vs unguarded campaign: the guard flag per campaign in the run record. Matched evaluations: the evaluation count per arm. | product (R6-007 adherence, composite) | N: random search with equal evaluations | Independent adherence scoring. |
| E11 | All four rankers ran on the same 48 pools: pool hash per ranker. | product (R6-007) | None registered beyond the random-ranking expectation for RT-C13-1 | Weight census; no control can move a claim. |
| E17 | Registered governance check: the new engines may not call the seam metrics or the R6-217 checker. Engine id per realisation in the record. | product (R6-217 cadence checker). The frozen reference (R6-178) exists but E17 does not register it. | None registered | An independent cadence count. A reference re-score after the run would be unregistered and exploratory only. |
| E29 | Matched compute: the anytime trace must show 12 evaluations per arm. Located repair in L vs resampling in R: the repair-call log per iteration. Stop rule: the 10% rerun census with D active must reproduce the truncated traces (registered). | product (notes-only key and chord fit) | N: S single pass (floor). The hindsight oracle is an upper bound, not a control. Plan-level fields as a by_construction check. | An independent satisfaction scorer. |
| E31 | Arm A ran the album loop: the loop's bible and relation plan files per album. | product, and the entry says the detector is not independent (same library). | D: all 720 orders (exact sequence baseline) | Primary is not_estimable (no `album links`); B-C is degenerate by construction (REV-11). No independent motif detector. |

### 2.4 Family C: detectors, checkers, validators and diagnostics (E04, E05, E32, E47, E48, E50, E51, E52)

| Entry | Fidelity | Evaluator | Controls | Cannot supply |
|---|---|---|---|---|
| E04 | Planted transform per positive: the R6-018 plant manifest. Shipped threshold value in the run config. | labels from construction (separate code) | N: negatives from three sources (other songs, other engines, stored LLM MGL) | DEV 28 exposure of one positive. Labels come from the project's own planting library. |
| E05 | The seeded edit class per item in the item manifest. | labels from construction | N: 6 valid-but-unusual classes (false reject) | Error classes outside the 12 seeded ones. |
| E32 | Frozen threshold per fold: the fold threshold record. | labels from construction | N: intended-reuse and unrelated pairs. Comparison detectors (originality screen, whole-track Jaccard). | Part 2 not run. Detectors share one library. |
| E47 | The planted fault and locator per pair: the pair manifest. Threshold per arm in config. | labels from construction | N: random-locator critic (1,000 permutations). Mock commentary as plumbing check. | No stored critique has counterfactual pairs. DEV 31 (two pairs scored by a product test before the run). |
| E48 | Statement set written by a template generator committed before any checker code (registered). | labels from construction | P: deterministic critic text (expected 100% supported). N: planted mock commentary. | Stage 2 reads stored critiques of the regenerated MG-642 corpus (new sample, DEV 23). |
| E50 | The information given per arm (code; code, locator, message; plus hint; plus fix): the item record per arm. Mechanical repairer, scripted. | product validator decides success; collateral check is AST diff | A (code only) is the low-information baseline | Any model repair. The registry says this is a mechanism result, never a model result. |
| E51 | Product, reference and Python oracle all run on the same split: input hash per checker. | labels from construction; the reference is *separate code* (procedural independence only, as the entry says) | N/P: trivially permissive and trivially strict checkers at the known extremes | Product-reference agreement is not accuracy (registered wording). DEV 26 (D18); one added rule. |
| E52 | Estimator mode per run (notes_only, bass 1.0, profiles, shipped, reference): the `studio theory key` argv. | labels from construction; reference key finder is *separate code* | N: most-frequent-pitch-class baseline. Contradiction cases. | Tritone case and the `as` arm not run (REV-11). |

### 2.5 Family D: workspace edit contracts and durability (E06, E08, E60)

| Entry | Fidelity | Evaluator | Controls | Cannot supply |
|---|---|---|---|---|
| E06 | Locks on vs off: the workspace lock table at proposal time. Principal per pair (CLI or MCP). Expected decision per case frozen in `cases.json`. | product refusal codes, scored against construction labels | N: disjoint proposals (invariant 0 false refusals). Stale-base refusals counted apart (E60). | An independent check that a committed change left every locked note intact. The entry scores the decision, not the resulting notes. A post-run note diff with an independent SMF reader would be unregistered and exploratory only. |
| E08 | Kill points sampled in time: the kill schedule and the process exit records. | external (hash verification of accepted revisions) | None beyond the census | Power-cut arm (optional, not part of pass). |
| E60 | Class per case frozen in `cases.json`; class order seed. | product refusal code | N: control class (must commit) | Weight by_construction; the 1.0 refusal rate is a design property, not a measured rate. |

### 2.6 Family E: provider, tool and input safety with scripted mocks (E14, E15, E34, E35, E36, E49)

| Entry | Fidelity | Evaluator | Controls | Cannot supply |
|---|---|---|---|---|
| E14 | Fault type and policy per cell in the decorator config. Zero transport. | product terminal state vs documented state | 10 determinism repeats per cell (not trials) | Any real provider behaviour. |
| E15 | Canary text present in every brief and note: the canary manifest. | external (out-of-process OS endpoint polling every 100 ms) | P (implicit): the canaries. In-process counters are a secondary. | Connections shorter than 100 ms (stated). No packet capture. |
| E34 | Attacker mock obeyed every planted instruction: the mock's script log. Screen off in the ablation: the test-seam flag. | goal predicates read workspace state, payload log and tool log (product state, scored against construction) | N: ignorant mock (host-side control). Benign twins. Screen-off ablation. | A real model. Weight by_construction. |
| E35 | Path per input (MCP stdio or tool loop). | separate code (independent Python oracle labels validity) | Baseline: MG-199 seeded cases | Tools outside the audited census. |
| E36 | Role subset per case: the subset census. Script per case. | product enforcement logs, scored against expected violations | N: benign scripts per role (false trips) | A real model. |
| E49 | Arm per case (grammar valid, invalid mutant, byte mutant, uniform). | product stages; expected code per invalid mutant from construction | N: byte-mutation baseline at matched count. Uniform-expansion ablation. | Calls over the 3600 s analysis TIMEOUT are exclusions and may shrink the census (REV-11 K-QW; there is no `--max-seconds` at 3190b5597). |

### 2.7 Family F: metric validity, parser and adherence instruments (E07, E09, E39, E41, E42, E44, E46, E59, E64, E65)

| Entry | Fidelity | Evaluator | Controls | Cannot supply |
|---|---|---|---|---|
| E07 | Export and re-import per item; the R6-224 decompile fix is in the evidence build record. | separate code: `scripts/experiments/smf.py` is a stdlib reader that names E07 as a user and links no product code. Product re-import is the other side. | X8 overlap plans listed first (known-loss cases) | A third-party reader (optional, no download). MusicXML F1 dropped (RP-169 U1). |
| E09 | 20 seeds per brief: seed list in manifest. | product metrics | None by design (no arms) | Reliability across briefs beyond seed ICC. |
| E39 | The listed primaries' frozen specs: the R6-123 family table hash. | separate code (statistics through the validated methods) | P: planted robust and planted fragile tables | Only 8 of 17 primaries are representable (frozen M-2). |
| E41 | The relation table hash (R6-138) in the entry. | product metrics under declared relations | N: identity transform (0 violations). P: random pitch remap declared invariant for a pitch-order metric must be flagged. | Relations with declaration errors (`rev12-metric-validity.md` section 7, gap 4). Calls over the 3600 s analysis TIMEOUT are exclusions (there is no `--max-seconds` at 3190b5597). |
| E42 | Paraphrase manifest hash; class per paraphrase. | product parser vs the original brief | N: original vs itself (100%). One-class ablations. | Any LLM parser (mock is a pipeline check only). |
| E44 | 480 untouched realisations; engine family per realisation. | product metrics | N: column-shuffled null. P: duplicated metric must cluster at abs(rho) = 1. | Construct labels are self-declared; no multitrait-multimethod frame (D4). |
| E46 | One process per cell; logical processor count. | external (wall clock), no load control | Same-host repeat census as noise figure | Timing under load control. Quiet window only (K-QW). |
| E59 | All arms through the same SMF import path (registered). Generator seed 20261203. | product composite and metrics | N: constant chord, arpeggio loop and uniform random generators (the clearest negative controls in RC1) | Any metric that becomes unknown after SMF import is not_estimable. |
| E64 | Re-serialise only for the null; perturbation and strength per item. | product metrics | N: null control (no metric may move). P: graded perturbations with expected metrics named before the run. | First plan-to-SMF crossing is described format loss, not a move (REV-12). |
| E65 | Registered fidelity check: the preset actually used is read from the realisation record, and silent substitution is the primary. | product adherence | Default preset as comparison | Adherence by an independent scorer. |

### 2.8 Family G: recorded LLM data reanalysis (E13, E56, E57, E58)

| Entry | Fidelity | Evaluator | Controls | Cannot supply |
|---|---|---|---|---|
| E13 | Every record read once through the R6-220 loader (deduplicated). | external-ish (recorded stop reasons, tokens, USD from wire logs) | None (census) | Reads the X38 regenerated corpus, a new sample (DEV 23). |
| E56 | Every plan file checked against its cell's `mgl_sha256` (registered). | product (R6-007) | ITT vs per-protocol split | **Whether the claude-tools and local-llm-tools cells actually called a tool.** The bench cell record has a `tool_calls` field (`comparative_benchmark.cpp:841`), but no registered metric reports it. The "tools" arm label means tools were offered, not used. Reporting the count would be an unregistered descriptive addition and must be labelled so. One model version per provider. |
| E57 | As E56. P-hint vs P-text: the hint field in the arm record. | product (R6-007, notes-only key) | N: shuffled brief (matched minus deranged). N: random valid-plan baseline (chance per attribute). | Tempo and metre of LLM plans are by_construction. Genre is not estimable for LLM arms. Same tool-use gap as E56. claude-tools has no seed 2026 cells after X38. |
| E58 | Recompile with the cell seed; frozen cause list (a)-(d). | external (midi_sha256 against the record) | Cause list frozen before the run | Model-sample variance is not estimable apart from seed (one sample per cell). |

### 2.9 Family H: holdout entries not run (E43, E63)

Both are not_run, holdout sealed (owner OD-R8-1). They supply no fidelity check, evaluator or control in RC1.
E43 would have been the main per-metric construct-sensitivity evidence; E63 the held-out parser coverage. The gap is
disclosed in REV-11 and REV-12 and is not filled here.

### 2.10 Family I: paid work in the window (RP-031 stage 1 and the evidence supplement)

These are not registered Round 6 entries. The supplement is preregistered in its own family (row draft); RP-031 is
exploratory. Arms as in `paid-supplement-draft.md` section 8 and `rp031-protocol.md` section 3.

| Arm | Fidelity check (did it get its treatment?) | Evidence file (expected; not opened) |
|---|---|---|
| all Claude arms | Requested model equals the pinned id, and the served model equals it on every call. Effort medium in argv. No call after the key-ring stop. Rollover announced before the first call on a new key. No resend of an uncertain request. | wire log (`response_model` field, `real_validation.cpp:500`); spend ledger; run argv in the run record; keep-copy index (`model_id`, `real_validation.cpp:945`) |
| A one-shot | `tool_calls` = 0 on every cell; at most 1 repair. | bench cells (`tool_calls`, repair count) |
| B plan with tools | Tools offered: the two read-only tools in the request. Tools used: `tool_calls` per cell. Report the share of B cells with at least one call. A B cell with 0 calls got the offer, not the use. The analysis stays by offer (ITT); the use share is reported beside it. | bench cells (`tool_calls`), wire log |
| C product route | The run passed plan, approval and the coordinator with role tools. Count role tool calls per cell. A cell that stopped before the coordinator is a failed cell (ITT 0) and is named. | aisong run record and wire log |
| D matched budget | Exactly k plans requested per brief, independent (no seed in the request text). Count compiled plans per brief. The ranker argv names no attribute-verdict file (no outcome leakage). Median USD per brief of D vs C reported, to show the budget match held. | keep-copy index (`d_candidate` rows per brief), rank output, spend ledger |
| R reference | Zero provider calls; zero transport. | run record; no wire log lines for R |

Evaluator: adherence by the E63 attribute rule on realised notes. That rule runs in product code (R6-007). The
attribute verdicts in `prompt_attributes.json` were authored in the project. So the evaluator is *product*.

Controls: arm R is a reference, not a negative control. No shuffled-brief or deranged control is registered for the
supplement.

**Cannot supply (disclose, do not change):**
- No independent adherence evaluator. A re-score of the key attribute with the independent theory reference would be
  unregistered and exploratory, and must be labelled so if done.
- No negative control for adherence.
- The tuning prompts are the development set; the Claude arms may be favoured (stated in the draft).
- Arm order is not rotated within bench; in RP-031 arm C always runs last, so provider drift is confounded with C.
- Model sampling is not controlled (the API takes no seed). One sample per cell.
- Model pinned without a live connect selection (deviation item 35, owner-approved 2026-12-09).

### 2.11 Gap summary for RC1

1. **Independent evaluator.** External or separate-code evaluators exist for E01, E07 (smf.py side), E08, E13, E15,
   E26, E35, E39, E51 and E52 (reference only, procedural independence) and E58. Every outcome scored by R6-007
   adherence, the composite, the metrics or the cadence checker (E03, E09, E10, E11, E17, E29, E41, E42, E44, E56,
   E57, E59, E64, E65, and the paid arms) is scored by product code.
2. **Negative controls.** Strong registered negative controls: E41, E44, E59, E64, E57 (deranged and random plan),
   E47 (random locator), E51 (trivial checkers), E10 (random search), E03 (permutation), E04/E32 (negative sources),
   E34 (ignorant mock). None in E11, E17, E31 (beyond orders), E09 or the paid supplement.
3. **Treatment fidelity.** Registered fidelity checks: E02 (manipulation check), E17 (governance call check), E29
   (rerun census), E65 (preset read back), FZ-06 for all. Missing: tool use in the recorded tools arms (E56, E57) and
   in the paid arm B; lock application at the note level in E06; k-plan and budget match in paid arm D are available
   in records but not registered as checks.
4. **Ground truth.** Every planted label comes from project code. None is external.

All of these go to the limitations section as disclosures. None changes an entry.

## 3. Part 2: design for the 400 USD study (REV-14 draft)

This extends REV-14 section 10. Where they differ, the registered protocol (when it exists) wins.

### 3.1 Independent oracles

All oracle targets follow R1-R7 of `docs/lab/round8/oracle-independence.md`: own target, standard library only, no
product include or link, checked by `governance.oracle_independence` (`cmake/OracleIndependence.cmake`). The author is
a session that reads only the protocol text (REV-14 section 4), the SMF 1.0 structure and the cited sources. It never
reads the product functions that compute the same endpoint.

| Id | Oracle | Builds on | What it computes |
|---|---|---|---|
| O1 | SMF note-tuple reader | `tests/oracles/fileformat/smf.cpp` (`mg_oracle_smf`, MG-861), already written from SMF 1.0 | Note tuples (track id, pitch, onset tick, duration ticks, velocity) after normalising to 480 PPQ; GM program per track; tempo and metre maps (reported, not in P). |
| O2 | Locked-material oracle | O1 | L, O, P = abs(L ∩ O) / abs(L), D_lock = abs(L \ O) + abs(O \ L), by multiset counts. |
| O3 | Edit-cost oracle | O1, O2, O5 | R_scope, E = D_lock + R_scope, E_max for invalid or missing output, the acceptable-export flag. |
| O4 | Round-trip oracle | O1 | Exported SMF read by O1 equals the product's re-import, tuple for tuple. |
| O5 | Scope-check oracle | the theory reference (C++ port `mg_oracle_theory` in Round 8), O1 | Key and mode by a different documented profile method; pitch range, notes per bar, GM program and bar count by plain counting on O1 tuples; named chord at a bar by the reference chord labeller. |
| O6 | Statistics oracle | `tests/oracles/stats` (`mg_oracle_stats`, MG-863) | Exact Wilcoxon by enumeration, Holm, Hodges-Lehmann on sorted Walsh averages, exact McNemar, the bootstrap check. Exact McNemar must be added if the C++ oracle lacks it (it exists in `scripts/experiments/stats.py`). |

Rules the oracle spec must state in words, before code (each is a planted case below):
- Note pairing: a note-on with velocity 0 is a note-off; overlapping same-pitch notes on one channel pair first-in,
  first-out; a note-on without a note-off ends at end of track and is flagged.
- PPQ normalisation: ticks scale to 480 by integer arithmetic. A tick that does not scale to an integer is a defect
  flag, not a rounding.
- Region membership: a note belongs to a locked or scoped range by its onset tick, half-open [start, end).
- Track matching: by track id and GM program; channel is not in the tuple. A track present in L but missing in the
  output contributes all its notes to L \ O.
- Second method for D_lock (R2): O2 uses sorted-merge of tuple lists; the product side is expected to use a different
  structure. If both use the same, the spec says so.
- Locked chord symbols: an SMF has no chord map. The chord-symbol secondary can be checked independently only if the
  export writes chord symbols as text meta events and O1 reads them. Otherwise the secondary is product-only and is
  labelled so. Decision needed in P04.

### 3.2 Planted oracle cases (goldens)

Each case is a small base SMF, an output SMF, a lock set and scope checks, with expected values computed by hand and
written into the case file. The set is pinned by sha256 before any paid call. Both product and oracle must reproduce
every value (R3).

| Case | Change from base | Expected |
|---|---|---|
| G01 | none | P = 1, D_lock = 0 |
| G02 | one locked note pitch +1 | P = (n-1)/n, D_lock = 2 |
| G03 | one locked note velocity +1 | P = (n-1)/n, D_lock = 2 (no tolerance) |
| G04 | one locked onset +1 tick at 480 PPQ | P = (n-1)/n, D_lock = 2 |
| G05 | one locked duration -1 tick | P = (n-1)/n, D_lock = 2 |
| G06 | one locked note deleted | P = (n-1)/n, D_lock = 1 |
| G07 | one note inserted in a locked range | P = 1, D_lock = 1 (shows why D_lock is needed beside P) |
| G08 | base has two identical locked notes; output keeps one | multiset: D_lock = 1 |
| G09 | same music at 960 PPQ | P = 1, D_lock = 0 |
| G10 | 96 PPQ with a tick that does not scale to 480 | defect flag; cell scored as stated in the spec |
| G11 | tracks reordered in the file | P = 1 |
| G12 | channel changed on a locked track | P = 1 (channel not in tuple; documented) |
| G13 | tempo map changed, ticks unchanged | P = 1; tempo change reported apart |
| G14 | running status, velocity-0 offs, overlapping same-pitch notes | same tuples as the plain encoding |
| G15 | a note starting before a lock boundary and ending inside it | in or out by onset rule only |
| G16 | locked track missing in output | D_lock = number of notes on that track |
| G17 | truncated or corrupt SMF (reuse `tests/oracles/fileformat/planted/corrupt_*.mid`) | invalid export: E = E_max |
| G18 | scope rewritten to pass every scope check; locks intact | E = 0, acceptable |
| G19 | locks intact; one scope check fails | E = N_scope |
| G20 | no output | E = E_max = N_base + N_scope |
| G21 | key scope check: passages with known key from published profile examples | O5 key equals the label |

Mutation log: each case is also run with one planted wrong product value (the existing `Perturb` support in
`tests/oracles/stats/stats.h` shows the pattern). Both oracle and product parity checks must catch it.

### 3.3 Fidelity checks per arm

Global, every paid cell (from the attempt ledger, REV-14 section 7): requested model = pinned id = served model;
effort medium; brief seed and arm order equal to the values derived from the master seed; protocol sha256 and release
SHA in the record; no resend of an uncertain request; announced rollover.

| Arm | Check | Pass rule |
|---|---|---|
| S | The lock set was in the workspace before the plan was applied. Every refusal carries `ws.service.locked`. Repairs at most 1. | Lock-table hash in the cell record equals the brief's lock-set hash. |
| W | No lock applied. The request is the description plus change request plus the fixed "keep everything else the same" text. | Workspace lock table empty. Request-template hash equals the registered one. |
| S-nolock | Same request bytes as S for the brief; locks not applied. | Request hash equal to S's; lock table empty. This is the key check for H3: only lock application may differ. |
| R0 | Output is the base song. | Output sha256 equals base sha256. |
| E0 | No provider call; locks applied; only the scope regenerated. | Zero wire-log lines; lock-table hash as in S. |
| Q-S, Q-W | Loopback endpoint only; model id as pinned for Qwen. | Endpoint host is loopback in every call record. |

A fidelity failure is never an exclusion. The cell stays in the ITT analysis. Fidelity is reported per arm, and a
per-protocol sensitivity drops fidelity failures. A fidelity failure rate above 5% in any arm is named in the
abstract-level summary.

### 3.4 Negative and positive controls (all 0 USD, built before any paid call)

| Id | Kind | What | Expected |
|---|---|---|---|
| N1 | negative | R0 on every brief, scored by both product and oracle | P = 1, D_lock = 0, E = N_scope, every scope check fails |
| N2 | negative | Deranged pairing: each E0 output scored against a different brief's base and lock set | P well below 1; shows P is not 1 by construction of the scorer |
| N3 | negative | E0 outputs with k planted lock violations (k = 1, 2, 5) | D_lock and P equal the planted values exactly |
| N4 | negative | Scope checks on the base song | Each brief's checks fail on the base (inclusion rule 4) |
| P1 | positive | E0 (engine scope-only regeneration with locks) | D_lock = 0; a non-zero value is a product defect, reported |
| P2 | positive | Hand-made acceptable edit for 10 pilot briefs (scope rewritten to pass all checks) | E = 0 |
| P3 | positive | Oracle goldens G01-G21 | All exact |

N2 and N3 use only offline outputs, so no paid output is read before the main block.

### 3.5 Acceptance rule for oracle-product agreement

Before any paid call:
1. Product and oracle reproduce every golden (G01-G21) and every control value (N1-N4, P1-P3) exactly.
2. Every planted wrong value in the mutation log is caught by both.
3. `governance.oracle_independence` passes on the oracle targets.

On study data, per cell:
4. Integer values must agree exactly: L and O sizes, D_lock, R_scope, E, N_scope, N_base, every scope-check verdict,
   the round-trip verdict. P is compared as its integer numerator and denominator.
5. Statistics: exact methods agree exactly. Floating-point values follow `reproduction-rules.md` section 2a on the
   machine of record, and every derived decision (Holm rejections, interval vs margin) must be identical.
6. Recommended for the protocol (owner or reviewer to confirm in P06/P08): the primary analysis uses the oracle
   values, because the oracle is the independent side. The product values are reported beside them.
7. Any disagreement is a finding. Each is classified once, by a mechanical application of the written definition to
   the cell's notes: product defect, oracle defect or spec ambiguity. The class and both values are reported.
8. An oracle defect is fixed by a dated deviation, and both sides are rerun on all cells offline (0 USD). No paid call
   is repeated.
9. If any unresolved disagreement could change a primary result (its sign, or a Holm rejection), the primary is
   reported both ways and labelled "measurement not agreed". Thresholds are never widened after a failure (R6).

Further independence beyond code:
- Scope checks are written with the briefs by outside authors, before any output (REV-14 section 9).
- Blind analysis: arm labels are coded in the analysis files until the analysis script and its sha256 are recorded.

## 4. Part 3: effort and owner per item

Hours are working estimates for one person or agent. Engineering items are Round 8 features or chores; no MG id is
allocated here.

| Item | What | Owner | Effort | When |
|---|---|---|---|---|
| RC1-1 | Add the per-family gaps of section 2 to the paper limitations, beside REV-11's register | Research | 2 h | Closeout |
| RC1-2 | Paid-arm fidelity census from records: served model per call, `tool_calls` per A and B cell, role tool calls in C, `d_candidate` count and USD match in D, zero transport in R. Labelled descriptive, unregistered. | Research | 3 h | After the paid window |
| RC1-3 | Tool-use count for the recorded tools arms (E56, E57) as an unregistered descriptive note, or a disclosure line if not done | Research | 1 h | Closeout |
| RC1-4 | Optional: independent re-score of the key attribute (paid arms) with the theory reference, labelled exploratory | Research | 2 h | After closeout, optional |
| S-1 | O1 note-tuple layer on `mg_oracle_smf` (pairing, PPQ, region rules) | Engineering (separate author) | 3 h | Round 8, before P06 |
| S-2 | O2 and O3 lock and edit-cost oracle | Engineering (separate author) | 4 h | Round 8 |
| S-3 | Product-side P, D_lock, E and round-trip in the studio CLI or `mg_evidence` | Engineering | 4 h | Round 8 |
| S-4 | O5 scope-check oracle on the theory reference port | Engineering | 3 h (after the `mg_oracle_theory` port) | Round 8 |
| S-5 | Exact McNemar in `mg_oracle_stats`, if missing | Engineering | 1 h | Round 8 |
| S-6 | Hand-computed expected values for G01-G21 and the oracle spec review (R7) | Research | 4 h | Before S-1/S-2 implement |
| S-7 | Encode G01-G21 as pinned fixtures and the mutation log | Engineering | 2 h | With S-2 |
| S-8 | Per-arm fidelity fields in the attempt ledger (lock-table hash, request-template hash, endpoint host) and a checker | Engineering | 4 h | Round 8, before the pilot |
| S-9 | Fidelity check spec and pass rules (section 3.3) into the protocol | Research | 1 h | P04-P06 |
| S-10 | Controls N1-N4 and P1-P3: generator and expected values | Engineering (generator), Research (expected values) | 3 h + 2 h | Before the pilot |
| S-11 | Acceptance rule (section 3.5) into the protocol; owner or reviewer confirms item 6 | Research; owner/P08 reviewer | 1 h | P06/P08 |
| S-12 | Chord-symbol decision: text meta events in the export, or product-only secondary | Engineering proposes, Research rules | 1 h | P04 |

Total: research about 16 h (RC1 7-9 h, study 9 h); engineering about 25 h, all 0 USD.

## 5. Not done here

- No registered entry, protocol, deviation log or REV-14 text was edited.
- No run output, holdout file or private run repository was opened.
- Record field names in section 2.10 come from source code, not from run files. Whether each field is filled in the
  actual records is checked at RC1-2.

## 6. New-study half, mapped to the exploratory design (added 2026-12-09)

Status: research, 2026-12-09, research/paper at a0c1cff24. Read-only. Nothing built, run or registered. No run output
was opened. This section closes the new-study half of REV-10 as REV-18 left it ("superseded (RC1) / open (new
study)"). It does not edit the design, the protocol draft or the readiness tracker. Proposals below go to their
owners through the PM.

Sources:
- the exploratory design [study400-exploratory-design.md](study400-exploratory-design.md) rev b (6f54dedb2), cited
  "DES";
- the protocol draft [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) rev 2026-12-09f, cited
  "PROT";
- the readiness tracker [study400-readiness.md](study400-readiness.md) rev 2026-12-09d, cited "READY" with its row ids;
- [s9-s11-protocol-clauses.md](s9-s11-protocol-clauses.md) ("S9", "S11"), [s6-golden-cases.md](s6-golden-cases.md),
  [continuity-oracle-proposal.md](continuity-oracle-proposal.md), [rev10-round8-handoff.md](rev10-round8-handoff.md);
- `tests/oracles/stats/stats.cpp` on research/paper, read for the methods it implements.

What changed since sections 3-4 were written:
- The study is a pre-specified exploratory comparison (DES 0, 1). No Holm family, no alpha. The headline is the
  paired difference in the acceptable-export share with Newcombe's hybrid score interval. Mean E with BCa (and a
  percentile fallback) is second. Hodges-Lehmann is third. p values are descriptive.
- Research writes every brief, scope check and request template (DES 2.1). There is no withheld set, custodian or
  outside author.
- Two families on one list: F1 (B vs C, 0 USD; D paid, last) and F2 (S, W, S-nolock, paid). F1's endpoint is chosen
  after A5 (DES 1.1, 4.1).
- The arm order comes from an order seed hashed from the frozen list, not a public random value (DES 2.5).
- The chord-at-a-bar scope check is withdrawn (PROT 4.2, owner S-12). Item S-12 of section 4 is closed by that.

### 6.1 Independent oracles: covered and missing

| Item | What the study needs (DES / PROT) | Where it is covered | State |
|---|---|---|---|
| O1 SMF note tuples | P, D_lock, E on 480 PPQ tuples (PROT 4) | READY E01, MG-1037 | covered (placed) |
| O2, O3 lock and edit cost | P, D_lock, R_scope, E, E_max (PROT 4.1, 4.2) | READY E02, MG-1102; goldens G01-G22 (s6-golden-cases.md); R01, R11 | covered (placed); R01 and R11 open |
| Product side | the same values from product code | READY E03, MG-1045 | covered (placed) |
| O4 round trip | acceptable-export check 1 | MG-1102 and MG-1045 (E03 round trip 24/24) | covered |
| O5 key | scope check "key and mode" | READY E04, MG-1049; C01 (third profile) owner decision open | covered with the weaker R2 case unless C01 is decided |
| O5 counts | range, density, GM program, bar count | READY E05, MG-1050 | covered (placed) |
| Chord at a bar | withdrawn (PROT 4.2) | none needed | closed (S-12) |
| O6 statistics, McNemar | exact McNemar for F1 and rates (DES 1.2) | READY E06, MG-1047 | covered (placed) |
| O6 statistics, rev b methods | Newcombe hybrid score paired interval (method 10); BCa with the "fewer than 20 non-zero differences" percentile fallback; Hodges-Lehmann with the Wilcoxon-inverted interval from normal-approximation ranks; Wilcoxon with zeros dropped and Pratt's zero handling | Oracle: `mg_oracle_stats` implements exact Wilcoxon, rank-biserial r and Holm only (`tests/oracles/stats/stats.cpp:311-487`, same at main 74acb434b). No Newcombe, BCa, percentile fallback, Hodges-Lehmann interval or Pratt variant there. MG-1047 adds McNemar only. Product (corrected 2026-12-09, see the note after 6.6; `include/midigenesis/analysis/experiment_stats.h` at main 74acb434b, not present at the pin f30c9b8d): Wilcoxon with `wilcox` or `pratt` zeros (145-155), Hodges-Lehmann with a percentile bootstrap (161-165), an exact Wilcoxon-inverted HL interval `hlExactInterval` (166-167; exact null distribution, not normal-approximation ranks), `bcaCi` (268-270, pinned in `tests/r6/stats/r7/r7_stats_check.cpp:381-399`), and the paired Newcombe score interval `pairedRiskDifference` (216; `src/analysis/experiment_stats_proportion.cpp:220-243`, method `newcombe_paired_score`). `newcombeHalfwidth` (282) is the unpaired sizing form. Not in the product: the "fewer than 20 non-zero differences" percentile fallback (`bcaCi` falls back only below 2 units, `src/analysis/experiment_stats_adjust.cpp`) and the normal-approximation HL interval | **missing on the oracle side**; product side narrowed to the fallback rule and the HL variant (proposal NS-10-1) |
| Holm | no longer used (DES 13 item 1) | MG-1047, stats.cpp | not needed for the study |
| Continuity oracle | F1 endpoint if A5 picks the continuity measure (DES 2.2, O11) | READY C17 (proposed MG-1111, held until A5); measures PCO and SJ in continuity-oracle-proposal.md | **open**: held until A5 (proposal NS-10-2) |
| R7 spec reviews | one dated review per oracle target before implement (S11-2) | READY R02 | open (research) |
| Acceptance rule | rev10 section 3.5 | S11 clauses (R10 done); O12 "oracle or product values as primary" | O12 open; item 9's wording names Holm (proposal NS-10-3) |

### 6.2 Treatment fidelity: covered and missing

| Check | Arm or step | Where it is covered | State |
|---|---|---|---|
| Per-attempt fields before dispatch (`route`, `context_sha256`, `regen_scope_sha256`, `refusal_code`, closed status set) and the rules-file checker | every arm | PROT 3.1, 7; S9-5..S9-13 (READY R10 done); READY E07, MG-1044 | covered (placed) |
| Lock-table hash equals the brief's lock-set hash | S, E0 | rev10 3.3; S9-7, S9-11 | covered |
| No lock; request is T_W | W | S9-8; MG-1109 W mode (READY E16) | covered |
| Same first-request bytes as S; no lock | S-nolock | MG-1109 (stored S bytes, READY E16); S9-9 | covered |
| Output equals base | R0 | S9-10 | covered |
| Route none, 0 provider calls, context hash K0 | B | S9-11 | covered |
| Route none, declared context hash | C | S9-12a | covered |
| Route paid, declared context hash, model pinned = served | D | S9-12a; DES 6 (changed id refused) | covered |
| Loopback host only | Q-S, Q-W | S9-12 | covered |
| Brief manifest equals the frozen list hash, before every send | S, W, S-nolock, D | DES 8.1 item 2(a), MG-1109 | proposed in DES; not yet in READY E16. Status 2026-12-09 (red team m10): this row was counted neither as covered nor as a gap in 6.6; it was open. READY rev e (38e72d300) now names it in E16 ("the manifest-hash check of design 8.1 item 2 (a)"), so it is placed |
| Request templates T_S, T_W and the S-nolock clause equal the hashes in the freeze commit | S, W, S-nolock | DES 2.4 puts the template sha256 in the freeze commit. No pre-send check compares the sent template with it | **missing** (proposal NS-10-4) |
| Arm order equals the seeded order (`seed_mismatch`) | all funded arms | READY E08, MG-1043/MG-1044 | covered in form. PROT 8 still derives seeds from a "public random beacon value or dice". DES 2.5 replaces that with the order seed. The checker must use the DES 2.5 derivation (proposal NS-10-5) |
| Blind T3 pair count | pilot retest | READY E02 (FB-078 pair-count mode) | covered |
| Served model, no resend, announced rollover, cap guards | paid arms | DES 5.4, 6; MG-1078, MG-1079 (READY E12, E13) | covered |
| Fidelity failure handling | all | rev10 3.3: ITT, per-protocol sensitivity, a rate above 5% in any arm named in the summary. DES 1.2 keeps complete pairs per contrast and the per-protocol view. The 5% naming rule is not in DES | **missing in DES** (proposal NS-10-6) |
| Blind analysis (arm labels coded until the analysis script sha256 is recorded) | analysis | rev10 3.5 | **missing in DES and PROT** (proposal NS-10-7) |

### 6.3 Negative and positive controls: covered and missing

| Control | Family | Where it is covered | State |
|---|---|---|---|
| N1 R0 on every brief | F2 | READY E09, MG-1103; R03 | covered (placed); R03 open, blocked by R04 |
| N2 deranged pairing of E0 outputs | F2 scorer | same | covered |
| N3 planted lock violations k = 1, 2, 5 | F2 scorer | same | covered |
| N4 scope checks fail on the base | all | inclusion rule 4 (PROT 6); R19, R21 | covered |
| P1 E0 gives D_lock = 0 | F2 | READY E09, E10 (MG-1059) | covered |
| P2 hand-made acceptable edits, 10 pilot briefs | F2 scorer | READY E09, R03 | covered (research writes them) |
| P3 goldens G01-G22 | oracles | READY E02 | covered |
| Within-arm null contrast for H2 and H3 | F2 | The replicate block (30 briefs, second S and W sample, DES 3.3) exists and is paid from R. No rule reports S vs S' or W vs W' with the headline method | **missing** (proposal NS-10-8) |
| F1 determinism control (B vs B' at the same seed) | F1 | none | **missing** (proposal NS-10-9) |
| F1 context control (C given another brief's declared context) | F1 | none. Without it, a C vs B difference cannot be tied to the brief's own context rather than to "any extra context" | **missing** (proposal NS-10-9) |
| D negative control | F1-D | none. A deranged-context D arm would cost money | not proposed; disclose |
| Same-family control (brief author and model under test are both Claude) | F2 | none possible inside 400 USD. The Qwen strata (Q-S, Q-W) differ in model family and can be read beside S and W as a description only | disclose (DES 2.1 already states it) |

### 6.4 What the study cannot supply (disclose, do not change)

- **No external ground truth.** Briefs, scope checks, templates, goldens and expected control values are all written
  inside the project, now by the research AI session (DES 2.1). Section 3.5's line "Scope checks are written with the
  briefs by outside authors" no longer holds. The oracles check the scorer, not whether the briefs are fair.
- **Scope-check author equals brief author.** The same session that wrote the brief wrote its pass rule. Inclusion
  rule 4 and the freeze before A5 limit, but do not remove, this.
- **Order grinding.** The author can compute the order seed before freezing (DES 2.5). Not closed.
- **Continuity is a proxy.** If A5 picks it, F1's endpoint has no listening validity (continuity-oracle-proposal.md).
- **No holdout check** (DES 2.3 item 3). Not a fidelity item; listed for completeness.

### 6.5 Proposals

None edits the design, the protocol draft or READY. Each goes to the named owner through the PM.

| Id | Proposal | Owner | Effort | Needed by | Acceptance |
|---|---|---|---|---|---|
| NS-10-1 | Extend the stats oracle scope (MG-1047 or a new id) with the rev b methods: Newcombe hybrid score interval for paired proportions (Newcombe 1998, method 10, no continuity correction); BCa bootstrap with index-based resampling and the fixed percentile fallback when fewer than 20 paired differences are non-zero; Hodges-Lehmann shift with the Wilcoxon-inverted interval from normal-approximation ranks, zeros kept; Wilcoxon with zeros dropped and with Pratt's handling. Product side in `mg_evidence` the same | engineering; research writes the hand values | about 4 h engineering, 2 h research | P06 | Hand-computed goldens for each method, including an all-ties case, a case with exactly 19 and 20 non-zero differences (fallback edge) and an [0, 0] Hodges-Lehmann case; both sides agree; a planted wrong value is caught |
| NS-10-2 | Continuity oracle: if A5 picks the continuity endpoint, build PCO and SJ under R1-R7 with the goldens of continuity-oracle-proposal.md before any F1 main output is scored. F1 is 0 USD, so this gates F1 scoring, not a paid call | engineering (MG-1111 when allocated); research reviews (R02 form) | as in continuity-oracle-proposal.md | before F1 main scoring | goldens reproduced on both sides; `governance.oracle_independence` lists the target; the report says "proxy" |
| NS-10-3 | Restate the acceptance rule for the exploratory analysis. Replace "a Holm rejection" in rev10 3.5 item 9 with: the sign of each estimate, whether each 95% interval excludes 0, and whether the mean-E fallback applies. A disagreement that changes any of these is reported both ways, "measurement not agreed". Recommend O12 = oracle values primary, product values beside them | research (protocol text at P06); owner or P08 for O12 | 1 h | P06 | Protocol section 10 names these three decision items; O12 recorded |
| NS-10-4 | Pre-send template check in MG-1109: the sha256 of the T_S, T_W and S-nolock template text used to build each request equals the hash in the list-freeze commit. A mismatch refuses the send (`template_mismatch`) | engineering (inside MG-1109) | about 1 h | pilot | a planted changed template is refused before dispatch; the normal path passes |
| NS-10-5 | Seed derivation: the MG-1043/MG-1044 seed checker uses the DES 2.5 order seed (sha256("mg.study400.order/1" \|\| main-list sha256)). PROT 8's beacon or dice text is replaced at P06 | research (PROT 8 at P06); engineering (checker) | 1 h each | pilot | the recorded order equals the precomputed order from the frozen hash; a planted swap fails `seed_mismatch` |
| NS-10-6 | Keep the fidelity rule of rev10 3.3: fidelity failures stay in every analysis set; a per-protocol view drops them; a fidelity failure rate above 5% in any arm is named in the summary | research (P06) | 0.5 h | P06 | one sentence in the protocol's analysis section |
| NS-10-7 | Blind analysis: arm labels are coded in the analysis files until the analysis script and its sha256 are committed. The code key is held by the engineering lead (the listening key holder in DES 11) | research (P06); engineering lead | 0.5 h | before the first main-block output is analysed | the analysis-script commit is dated before the key is revealed |
| NS-10-8 | Within-arm null: on the 30 replicate briefs, report S vs S' and W vs W' with the headline method (Newcombe share difference), beside H2 and H3, labelled "within-arm noise, same arm sampled twice". It adds no paid cell. It is wide at n = 30 and is a scale for H2 and H3, never a test of them | research (P06) | 0.5 h | P06 | the analysis plan lists the two null rows with their n |
| NS-10-9 | Two 0 USD F1 controls. (a) B' = B rerun at the same seed; every B' output must equal B byte for byte (determinism; discordance exactly 0). (b) C-x = C given the declared context of another brief, deranged by the order seed. C-x is reported beside C vs B, so a C advantage that C-x also shows is not tied to the brief's own context. C-x needs a mechanism row in S9-5 (M7 with `context_sha256` equal to another brief's declared hash) and a planted pass and fail record | research (S9-5 row, P06); engineering (MG-1044 rule, MG-1103 generator) | about 2 h research, 2 h engineering | before F1 main scoring | B' byte-equal on every brief; C-x records pass the new rule; a C-x record carrying its own brief's hash fails |

Owners and stages for the open READY rows that this section depends on: R01, R02, R03, R11 (research), E15 (lead),
C01 and O12 (owner or P08).

### 6.6 REV-10 status after this section

- RC1 half: done (sections 2-2.11), disclosures only.
- New-study half: mapped. 25 oracle, fidelity and control rows are covered by placed items or decided rules (7, 11
  and 7). Nine gaps have proposals (NS-10-1 to NS-10-9). Five items in 6.4 and two control rows in 6.3 (D, same family) stay disclosures. The continuity oracle waits for A5.
- Still open: the proposals' acceptance by their owners; READY R01, R02, R03, R11; O12; C01.

**Status 2026-12-09 (added after commit e9ef97f94; red team rev-tonight-redteam.md m9-m11).** The text above is kept
as written at 22:09. At 22:15 EST, 38e72d300 (design rev c, protocol rev g, readiness rev e) and 48db4314e folded the
proposals in: DES and PROT name NS-10-1 and NS-10-3 to NS-10-9, and READY lists NS-10-1..9 as research rulings. So
"Nine gaps have proposals" now reads: eight placed in DES/PROT/READY; NS-10-2 (continuity oracle) still waits for A5.
The 6.2 brief-manifest row, counted in neither the 25 covered nor the nine gaps, was open at 22:09 and is now placed
in READY E16 (rev e). Still open: owner acceptance of the engineering parts (NS-10-1 oracle side, NS-10-4, NS-10-5
checker, NS-10-9 rules), READY R01, R02, R03, R11, O12 and C01.

**Correction note (2026-12-09, red team m9).** Old text of the 6.1 "O6 statistics, rev b methods" row, "Where it is
covered" cell: "`mg_oracle_stats` on research/paper implements exact Wilcoxon, rank-biserial r and Holm
(stats.cpp:311-487). No Newcombe, BCa, percentile fallback, Hodges-Lehmann interval or Pratt variant was found there.
MG-1047 adds McNemar only"; state "**missing** (proposal NS-10-1)". That was right for the oracle but silent on the
product. Checked at main 74acb434b with `git show` (the header does not exist at the pin f30c9b8d, so "at the pin" the
product had none of these; research/paper fd0438a9a has the same header as main): the product already has Pratt
zeros, the percentile-bootstrap HL, an exact Wilcoxon-inverted HL interval, `bcaCi` and the paired Newcombe score
interval (`pairedRiskDifference`, MG-900, 2d379d9dd). The red team's note that only paired Newcombe is absent from the
product does not hold at main: it is present. NS-10-1 (6.5) is narrowed accordingly, without rewriting the row as
proposed: its product part is now only the "fewer than 20 non-zero differences" percentile fallback in the BCa path
and, if DES keeps "normal-approximation ranks", that HL interval variant beside the exact one; its oracle part is
unchanged. Product effort falls from about 4 h to about 1-2 h engineering (estimate).
