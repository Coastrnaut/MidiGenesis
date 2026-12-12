# MidiGenesis — adversarial research review and full-text evidence audit plan

**Date:** 2026-12-07 (US Eastern)  
**Status:** substantial preliminary referee report with independent cross-reference follow-up (section 10A); full-text archive audit outstanding. Not a completed systematic review, not external human peer review, not a new experiment registration.  
**Recommendation:** major revision / revise and reassess after the evidence pack and independent source audit.  
**Scope:** the paper, argument structure, twenty claims, eighty reasons, recorded results, frozen future evidence, source traceability, and the feasibility of a rigorous computational-only publication.  
**Review snapshots:** [research/paper 3009ae88e17b9bd027243dc193a40a6eaec2d6c1](https://github.com/Coastrnaut/MidiGenesis/tree/3009ae88e17b9bd027243dc193a40a6eaec2d6c1/docs/lab/paper); [engineering ca241376717282a34451963857f7840ee6fa715e](https://github.com/Coastrnaut/MidiGenesis/commit/ca241376717282a34451963857f7840ee6fa715e); [private archive MG-doc 78819abaa293f4807db526fa6268f1850f7fb7b9](https://github.com/Coastrnaut/MG-doc/tree/78819abaa293f4807db526fa6268f1850f7fb7b9). Commit parent for this report: ca241376717282a34451963857f7840ee6fa715e. Snapshots are not evidence that a local gate is running or passed.

## 0. Review coverage, limitations and how to finish

This review inventories the entire paper directory on the research branch (547 files, including 355 files under lit, 44 under audit, 25 under peer-review and 31 under review2). It directly retrieved the complete integrated assertion outline (521,437 characters), all 20 argument-node files, the manuscript (249,146 characters), the argument map, claim matrix, evidence and source registers, paper ledger, validation report, claim-strength table, novelty matrix, research questions, literature protocol/search design, final audit, manuscript-node audit, v2 README, narrative, limitations, decision and reproduction rules, equivalence checklist and selected second-wave objections. Large machine-readable files were aggregated programmatically; relevant prose was inspected in selected passages. The full inventory is not equivalent to line-by-line inspection of all 547 documents. All 80 reasons were examined at the level of their stated rationale, with selected longer passages inspected in context. The reviewer did not compile the project, access the protected holdout, inspect private experiment outputs, reproduce results, or certify a local gate.

MG-doc access was confirmed. All four non-PDF files (.gitattributes, README.md, LICENSE and index.csv) were retrieved, the entire CSV parsed, and the full repository tree inventoried. One small PDF was fetched as base64 to test access; no assertion is made that its scientific content was read. The connector does not expose a practical local corpus extraction facility for the 1.74 GB of PDFs. Four relevant public PDF editions were independently spot-checked at the passages listed in section 4. They were not matched byte-for-byte to the private archive editions. The other archive PDFs have NOT been independently read in this pass. The user's request to read the complete relevant literature remains open; section 10 provides the required local workflow, coverage criteria and one-shot prompt. Prior agent-produced summaries are useful leads, not substitutes for direct verification. No finding in this report asserts a source was read in full merely because its PDF exists, a locator exists, or another agent reported that it was read.

This report deliberately lives outside the frozen paper protocols. It is advisory and does not change the assertion outline, grades, registries, ledger, experimental scripts, holdout, budget, or existing approvals. It must not be used to choose outcomes after observing them. The newer owner direction recorded in the migration checklist is to land Round 7 engineering before the freeze; respect it rather than the earlier steering schedule. Round 7 scientific experiments and additional paid research are not authorized by that engineering decision.

## 1. Referee summary

### 1.1 What is credible and worth publishing

The strongest aspect of the work is not that it proposes multiple LLM agents or algorithmic music generation. These are established ideas. It is the potential to provide an inspectable, reproducible research substrate in which natural-language planning, symbolic representation, deterministic realization, rule checking, scoped edits, and evidence production can be separated and experimentally interrogated. The manuscript is unusually frank about unfavorable findings: ceilings, parameter truncation, an energy dead zone, unsupported genre fallbacks, serialization losses, uninformative Pareto endpoints, the mismatch between research and product repair allowances, and the limits of same-host repeatability.

The research team has made substantial progress narrowing claims rather than hiding contradictions. The claim-strength rubric went from 4 A / 11 B / 5 C at the initial panel baseline, to 3 A / 12 B / 5 C after the first panel, to 0 A / 15 B / 5 C after round 2. That is evidence of editorial scrutiny, not a decline in scientific integrity. The existing no-human-participant constraint is defensible for a systems-and-computational-evaluation paper. It is not compatible with claims of superior aesthetics, listener preference, perceived coherence, or usability.

The current paper's principal demonstrated contribution is narrower than the project's ambition: the offline deterministic realization and audit of accepted plans, plus a carefully described set of limited engineering mechanism tests. A new comparative study is necessary to establish that the hybrid architecture provides an advantage over competent alternative architectures. The planned evidence pack can strengthen specific mechanism claims but, by design, cannot answer the complete matched-budget research question. This distinction should be the backbone of the paper.

### 1.2 Why major revision rather than acceptance today

1. The primary research question asks for comparative advantages under matched task/resource constraints; the manuscript is chiefly a non-comparative offline audit. The outcome is a valid different contribution, not an answer to the original primary question. Rewrite the framing of the present paper to separate answered and deferred questions.
2. Architecture novelty is an integration claim. M6(GPT)3 is a particularly close plan-to-non-neural MIDI generator; ComposerX, MuseCoco, StruSpec, Decomposer, and scoped-edit systems independently cover substantial parts. The paper must identify the specific missing capability or comparative engineering benefit, not a conjunction of individually familiar components as self-proving novelty.
3. The 183 recorded-plan replay is conditioned on prior acceptance. It does not estimate general LLM feasibility, performance, or product behavior. The first/one-/two-repair denominators need a prominent flow diagram or table.
4. A substantial fraction of the claims are justified by evidence from adjacent domains, design tautologies, or studies with incompatible endpoints. Source counts do not measure independent scientific support.
5. Several tests can pass even if the intended causal proposition is false, because the treatment or metric is defined by the same machinery. The most important next step is independent notes-level evaluation, stronger baselines and verified treatment manipulation.
6. The full-text audit and archive identity reconciliation remain unfinished. The existing citation review is an AI-assisted internal process, not independent peer review.
7. The code migration before freeze is a significant scientific risk: a numerically plausible equivalent can change ties, missing-data behavior, exact-test semantics or outcome classification. Require the already approved equivalence evidence, not verbal assurance.
8. The artifact is not yet independently reproduced or externally evaluated. Report private-source limitations and release only lawful data and reproducible derived artifacts.

### 1.3 Editorial stance

Do not reject the project because it lacks human studies or because some experiments are negative. Do not attempt to repair the publication by adding citations until grades turn green. Require accurate, testable claims, independently valid measurements, traceable sources, and careful interpretation. A negative but well-designed comparative result is a more valuable contribution than a positive by-construction check. A paper can report a practical infrastructure contribution without proving the architecture superior; that paper's central claim, title, venue and evaluation must be consistent.

## 2. Quantitative evidence inventory and structural concerns

### 2.1 Source reconciliation

The following are calculations on the pinned index and paper registers, not fresh verification of the PDF contents.

| Item | Count / value | Interpretation |
|---|---:|---|
| Archive PDF filenames | 868 | Complete tree and index inventory |
| Sum of recorded bytes | 1,743,044,692 | About 1.74 GB; not the Git repository compressed size |
| Distinct recorded SHA-256 values | 807 | 61 redundant filename rows beyond one per hash, not necessarily 61 distinct duplicate pairs |
| Rows with a work key | 658 | 599 distinct case-normalized keys |
| Unassociated rows | 210 | Older cache material, not automatically irrelevant |
| License empty or unknown | 484 | Treat as restricted unless verified; private backup is not a redistribution license |
| Source register works | 697 | 620 labeled full text; 639 PDF URLs; 229 classified preprint |
| Evidence-matrix proposed links | 493 | 392 counted; 101 not counted |
| Unique counted work keys | 317 | 392 links are not 392 independent studies |
| Counted indirect links | 179 (45.7%) | Remaining 213 direct under existing classifications, not independently certified by this review |
| Counted unique keys directly in archive index | 290/317 | Exact normalized work-key matching |
| Counted unique keys matched using source register key, DOI or recorded hash | 297/317 | Metadata candidate matches, not a new hash verification |
| Counted work keys unmatched by these rules | 20 | Could be alternative key/version, missing file or metadata issue; investigate individually |
| Existing source register hash-verified works | 9/697 | Source summary reports 621 hash-not-found and 67 not-cached; only one counted link hash-verified |
| Counted links with PDF URL | 374/392 | URL is not proof of current access, version or entailment |
| Research ledger | 180 done / 181 total | RP-031 blocked; not a certificate of completed peer review |

The register's nine verified caches and the private repository's extensive index can both be true because local cache roots, naming, chronology or hashes differ. Do not label this a proven data-loss problem. Reconcile the pinned archive, restore the local cache under the established flat-folder rule, run downloads.py --verify from the actual branch, and regenerate the source report through the research-owned workflow. Keep an archived before/after report. A metadata match is a candidate edge, never evidence of matching PDF bytes.

Check the stated protocol versus actual workflow: the search design says indirect links are reported separately and that standards never fill scholarly slots; the current matrix counts 179 indirect links. This may reflect an intentional later decision, but the manuscript should document the operative rule, why it changed, and separately state directness counts. The validation report's 392 counted links exceed its own stated target/bounds (target 240, bounds 120–300); that is a reporting/rule-reconciliation question, not a reason to delete relevant literature. Verify whether the bounds are planning targets or formal acceptance constraints. Two unreviewed links need explicit status; do not assume they are counted. Identify why the final audit's older counts are retained and regenerate current citation/reference checks from the pinned manuscript.

### 2.2 Claim-level evidence distribution

Counts below are from counted matrix rows; directness is the project's label, not this review's independent reclassification. A direct study may support a narrow sub-proposition while failing to test MidiGenesis.

| Claim | Counted | Direct | Indirect | Main concern |
|---|---:|---:|---:|---|
| C01 | 19 | 12 | 7 | Comparator mismatch and brief-to-plan loss |
| C02 | 20 | 18 | 2 | Learned hierarchy evidence is not LLM plan evidence |
| C03 | 21 | 6 | 15 | Engine/prior contribution unmeasured |
| C04 | 22 | 8 | 14 | No budget-matched music agent contrast |
| C05 | 16 | 11 | 5 | Fact grounding is not task success |
| C06 | 22 | 18 | 4 | Soundness and independent evaluator assumptions |
| C07 | 16 | 4 | 12 | Whole-head refusal, actor identity, semantic conflicts |
| C08 | 15 | 7 | 8 | Format support is not interoperability |
| C09 | 15 | 5 | 10 | Stored state != reproducible computation |
| C10 | 24 | 13 | 11 | Tool payload disclosure, real network coverage |
| C11 | 19 | 12 | 7 | Provider neutrality != causal locality comparison |
| C12 | 29 | 16 | 13 | Monetary bound estimated, dispatch layer only |
| C13 | 29 | 11 | 18 | Construct validity and proxy exploitation |
| C14 | 15 | 4 | 11 | Many-objective front saturation |
| C15 | 17 | 14 | 3 | Consonance/recurrence not musical development |
| C16 | 18 | 11 | 7 | Parameter declaration != effective control |
| C17 | 18 | 13 | 5 | Form labels != structural coherence |
| C18 | 17 | 9 | 8 | Album hypothesis, not established finding |
| C19 | 17 | 8 | 9 | Provenance and similarity not rights assurance |
| C20 | 23 | 13 | 10 | Repeatability vs reproduction and auditability |

Cross-reason reuse (MuseCoco, MorpheuS, Gray, SeraEdit, MusPy, external critic papers and reproducibility studies) is legitimate where different findings are cited, but the conjunction of reasons does not become independent corroboration. Track shared datasets, authors, baselines, code, metrics and exact findings, not just DOI uniqueness. A new preprint and its final paper are one study; two papers using the same data may be partially dependent.

### 2.3 Argument structure: why the five pillars do not prove the thesis

The argument map says the thesis is the conjunction of five pillars (plan/realize, musical controls, grounded collaboration, safe recorded state, bounded evaluation). This is useful architecture organization but an invalid evidential shortcut if presented as logical proof. An implementation dependency is not a warrant for an empirical claim. Reciprocated node edges show consistency of documentation, not truth of either node.

The key circular risk is the C01/C03/C20 dependency cycle: the engine is called a deterministic realizer because it repeats; reproducibility depends on the compiler being deterministic; the plan's benefit is inferred from the realizer. Break this into separately testable statements: (a) semantics of plan, (b) deterministic execution under exact environment, (c) translation accuracy against the brief, (d) output-level fidelity, (e) relative performance against alternatives. Only (a)/(b) have the current strong engineering demonstration. C04/C05/C06 share many external-check arguments, and C07's lock mechanism is a precondition for scoped revision but cannot establish that a reviser actually succeeds. C13 qualifies most musical claims; a metric failing its construct test blocks interpretation, not necessarily the existence of a feature. C19 provenance qualifies inspectability, not legality.

For each reason use a Toulmin-style record: precise proposition, empirical evidence, inference/warrant, backing assumptions, counterexample, scope qualifier, falsifier, and disposition. Classify each as design fact, external empirical motivation, within-system observed result, comparative causal result, or untested hypothesis. A reason can be true but irrelevant to its parent. Four reasons are a documentation target, not a reason to preserve a non-contributing inference. Keep the owner's twenty-claim archive and original hypotheses, but label non-inferential background rather than manufacturing a fourth independent reason.

## 3. Detailed peer review of every claim and reason

Each ID below corresponds to the pinned integrated outline and argument node. This is a reviewer assessment of the stated reason, not a second frozen grading system. The recommendations are manuscript scope or future work, not changes to registered experiments. “Read” identifies a prioritized primary-source check for the local audit, not a claim that this reviewer has already read the private PDF.

### C01 — Plan-and-compile

**Disposition:** major; essential focus claim. Strong design rationale, weak direct causal evidence for the proposed architecture. The word “should” still implies a comparative expectation that the paper does not establish. Distinguish general-purpose LLMs not additionally trained for music from models whose pretraining content is unknown. Avoid “training-free system” when the planner is pretrained.

- **R1 — Checkable attributes.** MuseCoco's reported advantage is between trained two-stage generation and different GPT-4/BART routes. This supports a mechanism hypothesis, not isolation of MGL or deterministic execution. MusicConstraintBench's monophonic constraints and the verifier-trained baseline define important alternative explanations. Audit the exact denominator, constraint aggregation, valid/invalid outputs and training differences. Test plan-first versus direct notation, including a direct grammar-constrained and verified baseline with the same brief and budget.
- **R2 — Malformation detection.** Syntax checks detect syntax failures, not semantics, and post-hoc rejection differs from constrained decoding. The large range of invalidity percentages across generation/edit tasks is not a pooled estimate. In X8, only four failures were syntax after earlier truncation; improving grammar may not address the dominant budget/protocol failures. Require error taxonomy by all attempts, not selected accepted cells; test parse, name, range and compile-time preconditions separately.
- **R3 — Inspectable but lossy translation.** Inspectability is valuable, but evidence of human correction in nl2spec is not proof of autonomous correction. Separate target extraction accuracy from compiler adherence using a gold structured brief independently generated before the plan. Record ambiguous instructions and intentionally underspecified targets; do not count a planner's self-declared target as ground truth. Read MuseCoco's synthetic vs human-authored prompts and Text2Score's field definitions.
- **R4 — Deterministic field realization.** Header copies (key, metre, tempo) are not note-level key, cadence, rhythmic grouping or length adherence. A compiler that writes an incorrect field perfectly has not solved translation. Evaluate bar-duration and length with independent event arithmetic, then report header-level and inferred properties separately. Do not equate deterministic generation with guaranteed musical constraints unless formally enforced.

**Defensible wording:** MidiGenesis exposes plan targets, validates a specified subset of errors and repeatably realizes accepted inputs under the recorded environment. Whether that design improves brief adherence over matched direct generation remains a testable question. E52/E63 do not substitute for the matched architecture contrast.

### C02 — Hierarchical plans and structure

**Disposition:** major; narrow external evidence to trained systems and testable structural constructs. Do not imply structure labels confer musical hierarchy.

- **R1 — Upper layer.** The claimed association uses heterogeneous trained model studies with few baselines and selected samples; inspect whole-song lead-sheet, MELONS, Compose & Embellish, Lattner and segment-factorized papers for conditioning, learned template leakage, independent unit and uncertainty. E02's flat ablation may have a floor and does not remove FOLLOW HARMONY. Compare a competent flat baseline with equal information, compute and note budget; explain what information is actually removed.
- **R2 — Motif recurrence.** A supplied motif can recur by construction, but development requires controlled transformation, not verbatim copy. Theme Transformer and MorpheuS establish approaches, not a universal recurrence-quality relationship. Test exact, transposed, rhythmically altered, inversion and distractor motifs with independent match labels and false positives; do not ask for listeners.
- **R3 — Boundaries.** Correlation of long notes or cadences with annotated human phrase boundaries does not mean a plan creates convincing boundaries. Distinguish phrase/section scale, cadence eligibility, voice separation, denominator of defined boundaries and genre. Inspect POP909 study reuse; report the scope of E17 and avoid generalizing to all harmony or all songs.
- **R4 — Validators.** Planner-repair results from non-music tasks may transfer only to mechanically decidable properties. A verifier tests its rules, not latent musical intention. Compare specific feedback against equal-budget resampling, generic feedback and a hidden independent oracle; measure false refusals and unchanged valid properties.

**Defensible wording:** Section and motif representations expose explicit targets and certain transformations; independent notes-level measurements are needed to assess their effects. Treat nulls, floors and absence of independent validation as results, not errors to conceal.

### C03 — Procedural realisers

**Disposition:** major. This is the bridge between plan claims and actual notes, and the least measured part of the proposed causal mechanism. The project reports 79 of 183 replayed plans contain constructs that do not affect notes, five of seven lead engines ignore chord context in a lab sweep, and parser fallback for 18/23 non-default genres.

- **R1 — Hard versus soft constraints.** A rule only holds by construction if all execution paths enforce it; weighted preferences, fallback and patches may violate it. Inventory effective hard constraints per engine, including failure/exception paths; test them with an external oracle. Record hand-coded genre and scale assumptions; do not universalize 12-TET Western tonal practices.
- **R2 — Parameter effect.** Parameter studies use particular settings and listener/measurement endpoints in other engines. Demonstrate monotone, non-monotone, discrete and inert regions of the actual parameter response surface, interactions and fallback. Report reachable distinct outputs, not just correlation; density truncation and ENERGY dead zones show why.
- **R3 — Mechanically decidable properties.** Surface validity, length and note range can be decided without comparing to a generator's own labels. Tonal interpretation and phrase boundaries are more uncertain. A valid metric on monophonic ABC is not automatically valid on dense multitrack MIDI. Split exact constraints, estimator-based targets and unobservable subjective properties. Benchmark independent analyzers on generated ground truth plus allowed corpus data.
- **R4 — Repeatability.** Evidence about trained-model seed variance motivates documentation, not proof of deterministic C++ execution. Require same-plan/different-seed versus different-plan/same-seed comparisons, including inactive constructs and seed-independent engine strata. Quantify plan contribution relative to engine and genre prior using event-level and independent structural measures; avoid treating seeds as independent songs.

**Suggested study:** paired factorial plan x seed x engine family on new independent briefs, compare target changes and off-target invariance. Report compiler fallbacks and duplicate realizations as part of the denominator.

### C04 — Role specialization

**Disposition:** major; hypothesis only. The strongest alternative is one agent following the same role partition, with equal resources and available tools.

- **R1 — Partitioning.** Role prompts organize a task; they do not demonstrate improved accuracy. ComposerX's role system is close prior art. Human decomposition studies show human workflow outcomes, not agent efficacy. Control role prompts separately from process topology, number of context windows and total tokens.
- **R2 — Shared plans.** Correct upstream plans may help downstream tasks; incorrect ones propagate systematic errors. A workload-matched coordination study with more tokens is not fully compute-matched. Compare single-agent serial partition, independent role drafts and coordinated roles with identical information; independently test cross-track rhythmic/harmonic commitments.
- **R3 — External critics.** A deterministic checker that finds a planted location is not an LLM critic and cannot prove multi-agent advantage. E47 should be explicitly framed as fault-localization mechanism evidence. A future comparison must control access to the oracle and measure actual repaired output, not critique fluency.
- **R4 — Scopes.** Spatial conflicts and semantic conflicts differ. Disjoint notes may clash harmonically, and branch promotion may introduce cross-track dependency conflicts. Report false refusals, conflict resolution, valid disjoint edits and semantic fault escape rates. A source-code merge study is indirect motivation.

**Editorial issue:** Frozen rules allow C04 to reach A via E47, but that grade cannot change the empirical fact that agent efficacy was not compared. Apply the rule unchanged and explicitly report the mismatch between grade and tested construct. The narrative plan correctly anticipates this distinction.

### C05 — Tool grounding and verification

**Disposition:** major focus. The scientific contribution should be measurable reduction in specified factual errors or fault localization, not “tools make better music.”

- **R1 — Observable facts.** ReAct's factual grounding trade-offs in HotpotQA and calculator/code tools are not direct evidence of musical diagnoses. Distinguish correct returned fact, correct selection of a relevant tool, correct interpretation, and correct subsequent edit. Use known-answer planted faults and irrelevant-tool distractors, compare no tools, supplied facts, interactive tools.
- **R2 — Bounded edits.** SWE-agent and interface studies concern software tasks and may confound training/instructions. A rejected malformed edit may lower completion while improving safety. Measure valid edit success, false acceptance, false refusal, unchanged region, diagnosis and repair costs separately.
- **R3 — Validation.** Soundness is conditional on the formal property and implementation. StruSpec is directly relevant, but version, exact fault model and comparison must be verified. Test validator against independent planted violations and valid twins, including latent compile failures. E50's mechanical repairer demonstrates a mechanism, not a model's use of diagnostics.
- **R4 — Trace classification.** Annotator agreement in MAST is not an automated causal attribution guarantee. Review refinement-vs-held-out agreement and definitions of failing node. Without new human data, use synthetic traces with planted causal faults and independently check logs; limit inference to those known faults.

**Acceptance:** exact trace provenance, explicit failure taxonomy, independent ground truth, full false-pass/false-refusal matrix, no leap from “tool fact” to “quality.”

### C06 — Bounded revision

**Disposition:** major focus. The premise requires a sound, independent, reviser-inaccessible checker and a comparable resampling alternative. Multiple rounds can worsen correct content or optimize a proxy.

- **R1 — Specific feedback.** Report success under exact feedback separately by model and constraint class. The effect of a localized repair instruction versus an equal-budget generic instruction is the estimand; E29 seed-independent ties can make the registered contrast uninformative. No significance hunt. Future seed-sensitive fixtures selected before evaluation.
- **R2 — Protected correct content.** Rechecking all previously satisfied constraints protects those checks by design; unmeasured properties can regress. Separate exact note preservation, semantic preservation and proxy-based acceptance. A typicality filter can discard useful novelty, so show trade-off rather than claim sound musical preservation.
- **R3 — Iteration limit.** Literature's optimal round counts depend on task, model and feedback. One product repair versus two benchmark repairs is material. Compare anytime success and marginal cost at fixed budgets; log early termination, normal-but-incomplete runs, timeout and infrastructure failure. Do not infer the best universal round limit.
- **R4 — Independent checker.** An oracle seen by the reviser can be optimized around; even hidden tests cover only specified properties. Separate generator-facing diagnostic signals from hidden evaluation. Validate against adversarial counterexamples and false positives, compare deterministic and model judges without treating LLM agreement as truth.

**Defensible result:** a bounded checker-guided mechanism can improve particular checked constraints on particular fixtures, if the registered comparison supports it. It does not establish broader autonomous musical improvement.

### C07 — Transactional edit contracts

**Disposition:** design with limited empirical engineering evidence; useful secondary contribution. Strong closest-work comparator SeraEdit and standard database concurrency. No security or authenticated multi-user guarantee.

- **R1 — Stale revision.** Whole-head version checking rejects both truly conflicting and harmless disjoint proposals. X4's stale edits also revert intervening changes; it cannot distinguish a whole-score validation baseline. Need stale/nonstale x conflicting/disjoint matrix, branch promotion, alternate actor routes and acceptance controls.
- **R2 — Atomicity.** In-memory all-or-none semantics and SQLite transaction intent do not prove crash durability. Separate exception, process-kill, disk-full, failed flush, power loss and recovery claims; only test faults that are authorized. Audit transaction scope and outside-store effects.
- **R3 — Locks.** Actor identity at the pin is host-derived, not authenticated. A section record lock is not a note-range lock. Test lock geometry, all principals, lock-change authority, legal edits on unlocked regions and bypasses through command routes. Distinguish engineering policy from a security boundary.
- **R4 — Locality.** Plan-level scoped operations differ from workspace replacement. A local edit may change RNG stream keys, time positions or harmony dependencies. Define note identity, acceptable intended transformations and protected material; report local and semantic effects separately.

**Acceptance:** scope the paper to tested refusal paths/granularity, not general safe co-editing.

### C08 — Symbolic interchange

**Disposition:** major if marketed as interoperability, otherwise narrow descriptive contribution. Current roundtrips test internal serialization, not plan recovery.

- **R1 — MIDI exchange.** Support for MIDI in MusPy/Partitura does not demonstrate that this exporter works across those tools. Use independent parser readback and named application/version for an automated import check, with no human study. Retain malformed and unsupported events in the report.
- **R2 — Timing.** Tempo and tick ordering are not unambiguous notated meter or duration; same-pitch overlap, sustain and quantization are representation-dependent. Verify actual MIDI rules and distinguish writer policy from what another reader can represent. Compare tick-domain and time-domain events, tempo maps, meter changes and control events.
- **R3 — MusicXML.** Expressive capability of the standard is not preservation in the implemented writer. Check multiple tempos/keys, unequal chord durations, duplicate pitches, voices, repeats and articulation. Report unsupported fields separately from silent losses. No claim about musician continuation in a DAW without testing.
- **R4 — Canonical diff.** Normalization decisions can hide errors. Compare canonical events and raw serialization, publish matching tolerances and ambiguous pairing policy. Decompile to exact-note PATCH is a loss accounting mechanism, not inverse compiler semantics.

**Key manuscript correction:** “MIDI cannot represent” same-pitch overlaps is too broad unless qualified by channel/note event ambiguity and the implementation's chosen serialization semantics. State exactly what is lost in the writer/decompiler path and the observed count.

### C09 — Persistence and versioning

**Disposition:** design rationale plus existing engineering tests, not paper-level proof. Avoid implying stored revisions reproduce all causes.

- **R1 — Crash recovery.** WAL design rests on device, fsync and transaction boundaries. Distinguish tested process kill/simulated write failures from power-cut durability. Literature on storage failures justifies negative controls, not robustness of this implementation.
- **R2 — Restoring states.** A stored canonical score can be restored independently of re-executing its generating plan. Record per-revision application/engine version and dependency provenance if needed; test history corruption and missing artifacts. Do not assert recoverability of unavailable provider outputs.
- **R3 — Alternative branches.** Isolation until promotion is weaker than conflict-free merge. Test independent branch creation, parent identity and conflict detection with musical dependencies, not only textual overlap. Provide conflict outcomes rather than assume merging succeeds.
- **R4 — Archives.** Data-only transfer is not dependency/environment reproduction. Test second-host import, schema compatibility and unsupported version refusal. MIDI/MusicXML do not carry all workspace history. Specify what “self-contained” excludes.

### C10 — Privacy boundaries

**Disposition:** major scope limitation; privacy-by-design rationale, not empirical privacy assurance. At the pin song.notes exposes actual work in progress in tool output.

- **R1 — Offline.** No provider call is not proof no network connection. In-process mocks and short idle do not capture system DNS, third-party libraries or delayed traffic. E15's poll-based observation may miss short connections. Report observation coverage, interface, duration and limitations; use controlled network fixtures only under approved policy.
- **R2 — Minimization.** Compare actual received payload fields, not intended declared categories. Song notes, names, prompts and inferred attributes are distinct disclosure risks. Minimized data may still identify sensitive content. No inference privacy or rights guarantee.
- **R3 — Destination controls.** An allowlist cannot prevent allowed-provider forwarding, relays or tool-mediated leakage. Threat-model allowed hosts, redirects and user-controlled loopback explicitly. Test benign/malicious planted requests and false denial under defined scope; do not generalize web-script bypass rates to this app.
- **R4 — Retention.** Default-off local transcripts reduce one local persistence path but do not constrain providers, OS logs, telemetry or backups. Verify actual disk lifecycle and deletion semantics. Consent records agreement to send, not ownership or permission to send third-party music.

### C11 — Provider abstraction

**Disposition:** design, no causal local-versus-remote performance claim.

- **R1 — Common client contract.** Identical prompts and evaluation may expose differences, not remove server-side runtime, quantization, tool protocol and model confounds. Define the experimental unit as a model-plus-deployment configuration, not locality alone.
- **R2 — Capabilities.** Distinguish reported, documented, assumed and empirically probed capabilities. Pin exact model version, runtime, quantization, sampling and schema behavior; capability flags are not proof. Failure-to-support is an informative result, not a reason for silent fallback.
- **R3 — Cost/latency.** Compare total input/output/tool and repair cost per attempted and valid output, including local computation. Network cache/load and hardware confound latency; record distribution, not just means. No price claim without dated source.
- **R4 — Failure categories.** Infrastructure and task failure are both useful, but excluding infrastructure failures can bias real-world success. Present intention-to-treat, conditional and infrastructure rates; keep format failures in overall model/configuration performance.

### C12 — Budget and dispatch controls

**Disposition:** narrowly demonstrable application properties; do not call estimate a hard monetary bound. The previously authorized RP-031 research cap is a separate operational decision.

- **R1 — Reservations.** A character-based input estimate may undercount provider billing categories. Distinguish request-count bound, max-output-token bound, estimated reservation and actual billed usage. Test overrun and uncertain response handling with mocks; no extra real calls.
- **R2 — Role shares.** Static allocations can starve necessary roles or waste unused resources. A per-role cap is by construction a resource partition; its effect on success/efficiency is empirical. Compare equal global cap policies prospectively.
- **R3 — At-most-once.** Application-layer dispatch does not prove exactly-once provider execution or absence of transport retries. Record crash-before-send, send-without-response and response-without-record states; never auto-resend uncertain calls. Scope guarantee to application path.
- **R4 — Stop reasons.** Explicit cap/timeout/errors improve observability but normal completion can still omit work. Verify completeness against an independent task manifest, log partial outputs, report unfinished goals and all attempts.

### C13 — Construct-specific metrics

**Disposition:** major, central methodological contribution if strengthened. The strongest defensible result is which metrics fail, respond, remain invariant or are not estimable for stated constructs.

- **R1 — Construct validity.** Metric intended meaning is not evidence of criterion validity. A pitch shuffle is a broad perturbation and can affect many constructs simultaneously. X6 misassigned interval entropy and rhythm accent alignment and lacked an identity serialization control. Use targeted single-factor perturbations, planted ground truth, independent parser/oracle and valid negative controls. E43 and E59 test different constructs; discrimination of trivial controls does not validate overall quality.
- **R2 — Reference matching.** Genre/corpus differences and embedding encodings make cross-domain comparison fragile. Record corpus selection, license, deduplication, style labels, uncertainty, representation and out-of-distribution strata. “Only interpretable” may be too categorical for absolute mathematical constraints; distinguish intrinsic checks from reference-relative scores.
- **R3 — Proxy exploitation.** Optimization against the evaluation metric invites Goodhart effects and can select typicality over novelty. Hide independent endpoints from the optimizer and compare with equal-budget random/search baselines, including strong adversarial examples. Report trade-off and failure cases, not just optimization gain.
- **R4 — Uncertainty.** Seed repeats are nested within songs; distribution metrics depend on sample size and geometry. Do not treat every note, seed, attempt or metric as an independent observation. Report CIs, ties, achieved n, effect size and meaningful margin. Validate numerical behavior with known synthetic distributions and cross-library cases.

**Key distinction:** sensitivity, specificity, calibration, invariance and predictive validity are different properties. A passing metric cannot establish artistic merit. Survey by Lerch et al. reinforces this separation (section 4).

### C14 — Multiobjective selection

**Disposition:** major if positioned as algorithmic advantage; current X7 is a useful negative result.

- **R1 — Conflict.** Objectives need to demonstrably conflict on the actual feasible set; literature examples are not evidence that the selected five metrics conflict here. Report pairwise correlations, dominated pairs, trade-off geometry and meaningful constraints before claiming diversity.
- **R2 — Pareto coverage.** A single fixed scalar picks one point and a non-convex front can have unsupported points; that is mathematical motivation, not comparison with all scalarizations. Include weight sweep, Chebyshev or epsilon-constraint and random baseline at matched evaluations; report attainable points.
- **R3 — Diversity maintenance.** Distinct metric bins do not imply perceptually distinct music. Use independent note-level diversity measures, duplicates, feature scaling and sensitivity to archive resolution. Avoid counting near-identical arrangements as diverse solely because of noise.
- **R4 — Missing values.** Unknown metrics may reflect representation loss or unsupported input, not random missingness. Define eligibility, missing reason, worst/best bounds and sensitivity prospectively. Never silently replace unknown with zero or drop only failing candidates.

X7's observed 0.68 non-dominated outside top 3 versus random expectation 0.70 and approximately 8.13/10 non-dominated under independent continuous objectives is not a success for Pareto selection; the endpoint cannot distinguish it from the null. Retain this result prominently.

### C15 — Harmonic and motif controls

**Disposition:** narrow property-level support. Do not make aesthetic inference from chord fit or repetition.

- **R1 — Chord-relative pitch.** Score labels may be the generator's own and circular as a criterion. Compare externally specified chord ground truth, independent inferred harmony and actual output. Test intentional non-chord tones, suspensions and genre-specific expectations; high chord-tone ratio is not monotone in merit.
- **R2 — Themes.** Known-plan recurrence is easier than discovery. Separate exact/transform-aware recurrence, thematic development, false matches and fragments. Verify plan transformations are actually implemented and count off-target changes.
- **R3 — Repetition/variation.** Human-corpus prevalence is descriptive, not causal evidence that more recurrence improves a generated piece. Use matched corpus distributions and bounded recurrence targets; report genre limitations and alternative systems without human judgments.
- **R4 — Range separation.** Pitch range enforcement and crossing are exact score constructs, but overlap can be musically desirable and timbre matters for perception. Define collision precisely (simultaneous pitch, range overlap, crossing, or channel collision); validate on controlled multitrack fixtures.

### C16 — Timing, density and expression

**Disposition:** major; advertised control surface must be separated from measured reachable outputs.

- **R1 — Meter representation.** Beat-grid tokens can guide models, but explicit metre metadata does not establish perceived meter. Check onset/bar arithmetic, pickup, meter changes, swing and quantization independently. Separate representation and generation effects.
- **R2 — Inter-track alignment.** Reference alignment and shared conditioning measure different constructs; a shared metronomic grid can improve alignment while suppressing legitimate syncopation. Use controlled shifted/unshifted pairs, known intended offsets and multiple styles; avoid “coordination” without definition.
- **R3 — Velocity and timing.** MIDI velocity is a 7-bit control, not calibrated loudness; articulation and pitch bend do not become tested just because events export. Test effective parameter range, monotonicity and dead zones. Report section ENERGY behavior and distinct realized levels at the actual evidence commit.
- **R4 — Style ranges.** Hardcoded genre thresholds are design choices, not validated style norms. Verify provenance, sample size and classification of genre reference data; show out-of-range and unknown cases. Do not redefine legitimate genres to fit defaults.

### C17 — Full-song plans

**Disposition:** secondary but strategically important. Separate schematic form, arrangement, note-level structural response and perceived narrative.

- **R1 — Long-range dependence.** Older locally predictive models motivate explicit coordination but modern learned form/anchored approaches offer other mechanisms. Compare competent current baselines rather than only old models; avoid claiming unique hierarchical architecture.
- **R2 — Recurrence.** Repeated phrases are common in particular pop corpora, not a universal compositional prescription. Genre-specific targets must be independently fixed; test recurrence without treating duplication as success.
- **R3 — Boundaries/seams.** E17's planned boundary metric scope and cadence eligibility depend on polyphonic voice separation and analysis-only routes. No-peek audit and exact scope are essential. Original 24 plans lacked transition tracks, so exploratory variants are a different study and cannot establish primary transition benefits. Read the shared POP909 sources as potentially dependent evidence.
- **R4 — Tension and duration.** A target contour and fixed length can be represented separately but may not be realized independently. Test whether changes to contour change actual notes and do not accidentally alter length or rhythm; identify stored-only intent fields. Tension metrics are operational proxies and style-relative.

### C18 — Albums

**Disposition:** secondary design proposal. No evidence of generated-album quality; E31 arms B and C are identical by construction under the current note, hence not estimable.

- **R1 — Palette.** Commercial album audio MFCC similarity is not directly equivalent to MIDI program reuse. Operationalize instrumentation/program palette, report renderer and instrument mapping confounds; never infer coherent sound from a program number alone.
- **R2 — Cross-piece motif.** Within-known-tune-family detection overstates open-set search performance. Use planted transformed motifs and independently generated distractors at album level, with false positives and negative controls. Separate cross-track recurrence from mere self-copying.
- **R3 — Ordering.** Playlist order and album dramaturgy are distinct. Small position effects in real corpora do not show a generated sequence advantage. Define measurable target arcs and compare shuffled/independent ordering; album is the unit, songs nested.
- **R4 — Duplication.** Similarity screening is reference-, representation- and threshold-dependent, especially under transposition/ornamentation. Test exact, near, transformed and common-pattern controls. Report false negatives, false positives and corpus limits; no copyright clearance or originality guarantee.

### C19 — Provenance, rights and originality

**Disposition:** major wording risk, ancillary research scope. This is not a legal compliance study.

- **R1 — Inspectability.** Recorded plan, seed and revision are useful only for steps actually captured. Workspace-level version is not per-revision provenance; a non-tamper-evident log cannot prove authorship. Verify manifest completeness, missing outputs and import paths; distinguish trustworthy assumptions from guarantees.
- **R2 — Similarity.** A screen against a finite reference set flags some overlap; threshold fitted on the same cases is not out-of-sample validation. Require an independent benchmark, lawful references and operating point. Do not interpret similarity/no similarity as infringement/no infringement.
- **R3 — Licensing declarations.** Form-checked user metadata is not a rights audit. Preserve source/terms where permitted and label unknowns; ensure private PDF archive contents are not copied to a public artifact. No AI-involvement or legal disclosure conclusion without verified applicable requirements and venue policy.
- **R4 — Novelty vs merit.** Novelty relative to a reference set is not aesthetic value and clean similarity scores cannot establish original authorship. Keep that conceptual boundary; do not add a weak numerical creativity proxy just to fill a reason.

### C20 — Re-execution and reproducibility

**Disposition:** essential focus, strong bounded evidence for same-machine repeatability; independent reproduction remains a future/ongoing objective.

- **R1 — Pinned dependencies.** Source SHA, binaries, compiler/runtime, flags, libraries, dataset, prompts and scripts are separate dependencies. A source pin alone is insufficient. Reproduce on independent host with permitted artifacts; math functions and FP order can alter values or notes.
- **R2 — Fixed interface.** Common interface holds certain implementation choices constant but may interact differently with components. Claim conditional estimand only. Validate interface and exact semantics; an independently implemented evaluator reduces shared error risk.
- **R3 — Negative findings.** A negative result delimits only what its design had sensitivity to detect. Report effective n, confidence interval, MDE and predeclared equivalence margin; no “no effect” from nonsignificance, no equivalence without a margin, and no inference from not-estimable runs.
- **R4 — Auditability.** Availability of an artifact is necessary for inspection, not proof outsiders can reconstruct results. Require a clean-room recipe, manifest, legal artifact access, rerun commands, expected outputs and external failure report. Distinguish team rerun from independent external reproduction.

**Recommendation:** consistently use same-build repeatability for the current observed result; reserve cross-host reproduction and portability for actual tracks A/B results. No claim of reproducible live LLM output.

## 4. Independently spot-checked literature (public PDF editions, not the private bytes)

These four checks supplement the project's own source summaries. They are **targeted passages**, not an exhaustive full-text reading. For all other works named in this report, references to findings derive from the pinned outline/novelty matrix and remain candidates for direct local verification.

| Source and inspected locator | What can legitimately be inferred | What cannot be inferred |
|---|---|---|
| Lu et al., MuseCoco, arXiv:2306.00110v1, [PDF](https://arxiv.org/pdf/2306.00110), p. 8 §4.2/Table 4 | On 21 text descriptions, the reported average sample-wise attribute accuracies are 77.59% for MuseCoco, 57.64% GPT-4, 31.98% BART; authors use an attribute bridge and trained components. This is direct evidence of their reported comparison. | Isolated effect of an intermediate representation, deterministic execution, generalization to current generalist LLMs, or the superiority of MidiGenesis. Different systems, training and notation conversion are confounds. |
| Poćwiardowski et al., M6(GPT)3, arXiv:2409.12638v3, [PDF](https://arxiv.org/pdf/2409.12638), pp. 1 and 7, §7.2/Table 5; IEEE citation DOI [10.1109/ICMEW68306.2025.11152218](https://doi.org/10.1109/ICMEW68306.2025.11152218) | GPT maps text to JSON composition parameters; genetic/probabilistic generators create multiple MIDI tracks. The reported comparative listening experiment uses 23 participants, five selected pieces per system, with average ratings 3.29, 3.20 and 2.97 for their system, MMT and ComposerX respectively. Close architectural prior art. | A random-sample superiority result, causal isolation of planning or seed determinism; these were selected pieces and a different endpoint. No transfer of listener preference to MidiGenesis. |
| Deng et al., ComposerX, arXiv:2404.18081v2, [PDF](https://arxiv.org/pdf/2404.18081), p.1 and §§2.2–2.3 (pp.2–4); ISMIR published version [DOI](https://doi.org/10.5281/zenodo.14877425) | The described role chain separates planning, melody, harmony, instruments, review and arrangement; single-agent prompting variants exist. Multi-role symbolic generation is established prior art. The arXiv intro reports approximately 26k tokens/song. | Budget-matched role-effect superiority. The camera-ready Zenodo PDF was unavailable through the retrieval tool; do not substitute its page numbering or certify its exact tables using the preprint. |
| Lerch et al., Survey on the Evaluation of Generative Models in Music, arXiv:2506.05104v4, [PDF](https://arxiv.org/pdf/2506.05104), §3.2 (PDF pp.10–11), §3.2.2 (p.15), §5.2; publication [DOI](https://doi.org/10.1145/3769106) | Objective music evaluation is useful for specific properties and distribution comparisons; metrics can be style-specific, higher-level structure difficult to operationalize. Supports the narrow construct-diagnostic framing and caution. | Proof that any particular MidiGenesis metric has been validated or captures subjective quality. A survey should lead to primary evidence rather than fill every empirical slot. |

### 4.1 Next highest-priority full-text queue

The local review must inspect all counted and contrary sources, but the highest expected impact on the argument is: MusicConstraintBench, MusicRLVR, Text2Score, Figaro, MuseBarControl, PAL, Logic-LM, LLM-Modulo, grammar-constrained decoding/PICARD, WholeSong, MELONS, Compose & Embellish, MorpheuS, Theme Transformer, Lattner, Jazz Transformer, StruSpec, Decomposer, SeraEdit (correct author manuscript vs version of record), RevGuard, CoComposer, OneFlow, CooperBench, matched-budget agent studies, ReAct, SWE-agent, CRITIC, self-correction and exact-feedback studies, MusPy, Partitura, Yang/Lerch and symbolic metric validity papers, Pareto/quality-diversity and missingness work, motif/cadence and POP909 studies, provenance/similarity calibration and reproducibility studies.

Do not assume a title or version from this list. Resolve against the archive index and the exact current work key and locator. Several are recent preprints; verify their status, dates, author identities and claims using lawful official sources. For each check, inspect methods, results, limitations, relevant supplementary materials and contrary results. Where published versions differ, audit the version actually cited; record material differences.

## 5. Manuscript and experiment review

### 5.1 Title, abstract and introduction

The present title (“A Deterministic Symbolic-Composition System and an Offline Audit, with a Replay of 183 Recorded LLM-Written Plans”) is accurate in scope but long. A concise alternative, conditional on the final evidence pack, is “MidiGenesis: An Auditable Plan-to-MIDI Architecture and Computational Evaluation of Its Realisation Mechanisms.” Keep the original if the current replay remains the core. The abstract should lead with the research problem, exact methods, bounded findings and most consequential limitation; it should not enumerate all feature defects without a coherent take-home result.

The primary research question should be split: **answered question** — what deterministic realization, validation and measured mechanisms do under recorded inputs; **open question** — comparative advantage over matched direct generation/other architectures. The word “reproducible” has field-specific meanings; use “repeatable on one machine/build” in the abstract and reserve independent reproduction for completed work. State that the planner is pretrained, and the procedural realizer does not require music-specific training. Do not imply the LLM never writes notes if exact-note PATCH constructs or recorded sequences contain note-level material; distinguish high-level planning route and explicit-note escape hatches.

### 5.2 Related work and novelty

The 16-system novelty matrix is a useful, explicitly bounded comparison. Prior art refutes broad novelty assertions. Add a concise main-text matrix along axes: LLM output granularity; executor class; seed and environment pinning; explicit constraint semantics; validation vs repair; persistent scoped state; independent evaluation; full-song/album scope; artifact availability. “Not found among these 16” is not evidence of absence everywhere. Distinguish “not reported” from “not implemented,” verified code from paper description, and license absence from proof of prohibition. Search old algorithmic composition, constraint programming, domain-specific languages, music live coding, program synthesis and transactional editors, not solely recent LLM literature.

The strongest contribution may be an evidence-centered architecture and careful fault characterization rather than the new combination alone. An integration paper still needs a problem that integration solves and a reproducible comparative or case-based demonstration. Avoid claiming no system has the complete combination merely because papers omit implementation details.

### 5.3 Method: data, units, timing and reproducibility

Maintain a single diagram of brief -> extracted target -> validated plan -> compile -> notes -> serialization -> analysis -> revision -> final state. At each boundary specify accepted input, output schema, error semantics and whether the result is by construction, measured or a hypothesis. Every statistic names its independent unit. Do not count multiple seeds, repair turns or notes as independent samples.

The paper transparently notes analysis scripts or harnesses sometimes committed after runs and the X8 pre-plan look. Retain chronology: preregistration of question, code/analysis implementation, any pre-run exposure, run and subsequent post hoc analyses are different. A committed prose plan does not automatically establish immutable analysis code. The current experiments may still be valid descriptive results; label confirmation accordingly. For the final pack provide source SHA, executable/environment/configuration records, fixture hashes, driving tree, analysis module version, input/output manifest, script commands and deviation history. Avoid reporting an internal run-log checksum as independent reproduction.

### 5.4 X1–X8 and the provider observations

| Experiment | Referee judgment | Required reporting / follow-up |
|---|---|---|
| X1 | 72/72 generation and 60/60 MGL repeat pairs are informative bounded checks but a deterministic generator is expected to repeat. | Specify binary/runtime, independent process, input classes and no environment perturbation. Independent host and FP-mode sensitivity separate. |
| X2 | Ceiling on requested metadata; post-hoc genre fallback much more informative. | Retain 18/23 non-default misses and separate declared vs inferred key. State that prose parser is not live LLM. Future diverse unseen formulations and independent notes-level targets. |
| X3 | Sampled three discrete density levels after truncation, and ENERGY largely inert. | Disclose level mapping, interaction and dead zone; don't call “fine-grained control.” Report original and versioned corrected sets separately. |
| X4 | 240/240 refusals and 80/80 valid controls on one CLI principal are checks of narrow paths. | Controls ran before locks; no false-refusal or actor-crossing guarantee. Strong simpler baseline, valid disjoint edits, lock geometry and promotion scope. |
| X5 | 2/24 generated projects exact; 2,505/57,529 generated note events in overlapping class; 19/20 fixtures exact. | Important negative engineering result; disclose exact normalization and overlapping-note writer/decompiler semantics. No MIDI/MusicXML readback or recovery of original plan. |
| X6 | Five of five testable pitch metrics passed designated sensitivity checks, but two misassigned metrics and one missing metric, no identity control. | Show full denominator and all metrics, distinguish serializer confound, repeat on allowed independent fixtures/controls. No equivalence from tolerance screen. |
| X7 | Floor and saturated Pareto set; observed metric near random expectation. | Treat as uninformative for superiority, keep null baseline and actual conflict structure. New independent objectives/stronger baseline only in a new registration. |
| X8 | 183 of 229 recorded cells accepted in earlier harness, 183 remained valid and repeatable; 8 overlaps lost in decompile, 181/183 exact. | Condition on selection, distinguish earlier build/missing compiler metadata and format change. 176 scored metadata copies, 10 explicit metre prompts. Do not imply brief or music quality validation. |

X8 denominator reconstruction from manuscript §5.8: 48 no repair, 77 one repair, 58 two repairs, 46 without accepted plan. This is 183/229 = 79.9% after up to two turns, 125/229 = 54.6% observed accepted by one repair in that harness, and 48/229 = 21.0% without repair. These arithmetic descriptions are **not** product success probabilities: the product repair payload differs (codes/locations rather than full diagnostics with hints), and tool interactions occurred within some no-repair cells. The earlier harness's product mismatch is material. Present all failures: 37 output-budget/tool-protocol, four syntax, three names, two other checks. Do not collapse these into “invalid syntax” or drop infrastructure/model-format failures. The models and arms were not matched for budget or sampling, and the 30 tuning prompts are not independent test prompts. The 176 metadata-scored plans are a selected subset; report why the seven excluded plans remain in other measures. If comparing parser coverage, use all intended prompts, not only valid outputs; still cannot infer model superiority.

The earlier-to-pinned identity is expected given limited changed code in the relevant realization path. It is reassuring regression evidence, not broad cross-version stability or cross-machine reproducibility. The manuscript correctly notes unknown earlier compiler/machine identity; preserve it. A same-team second agent's rerun does not count as independent external reproduction.

### 5.5 Discussion, limitations and conclusion

Put the principal negative result and the causal gap beside the principal positive finding, not solely in appendices. Avoid stacking caveats in a sentence that still says “improves” or “ensures.” Distinguish expected properties, observed counts, comparative effects, robustness and threats. Keep the computational-only design; do not introduce human ratings or listener studies to resolve limitations. A non-human paper can evaluate exact symbolic constraints, measurable structural response, fault localization, data preservation, artifact portability and cost. It cannot settle perceived music quality.

The approved six-claim narrative C01/C02/C05/C06/C13/C20 is sensible if fixed before outcomes. C04 remains open; C07, C17 and C18 secondary. Include the complete claim-evidence trace in appendices, but do not force a reader through 80 reasons to understand the thesis. The manuscript's large appendix and reference body should be separated from a concise venue-specific main text, while preserving the complete technical report. Do not select a publication venue by expected favorable reviews; choose a venue whose systems/artifact/computational aims fit the demonstrated contribution. No submission until the evidence and artifact requirements are met.

## 6. Review of the frozen Round 6 / Round 7 engineering migration

The research branch's v2/equivalence-checklist.md and reproduction-rules.md explicitly record the newer owner direction to execute Round 7 engineering before MG-769; the review respects it. Do not infer that Round 7 comparative live-model research is funded or executed. The migration from Python analyses to C++/CLI and simplified routes is a threat to measurement identity. The approved protocol defines development (D), synthetic (S), planted (P) and intermediate-only (I) classes; intermediate registered data may be compared only at authorized intermediate artifacts, never final outcomes. The protected holdout is never opened by research.

### 6.1 Critical gate questions

- Are all 42 registrations, multiplicity registry, claim rules and decision rules unchanged under the approved freeze verifier? Are deviations explicit, dated and linked to exact source?
- Does every migrated analysis field have a real-shaped D/S fixture from actual CLI output? The recent E17 mismatch (planted voice_separation vs actual cadence_voice_separation) shows why artificial fixtures alone are insufficient. Required missing keys must fail as a technical error; optional defaults must be justified by emitter paths and preserve behavior.
- Is each old/new method verified at input ties, zero differences, tiny n, missingness, extreme values, exact-test boundary and bootstrap RNG? Check units, signs, categories, raw p, Holm input, failure reason, content/hash and stored songs. Test real-shaped and planted adverse cases.
- Are declared code/path renames truly equivalent, or do they change an estimand, inclusion rule, target, fallback or numerical conclusion? Follow current M-4 and equivalence governance. No undocumented waiver because a migration is convenient.
- Are same-host Track A, same-commit Linux Track B and pre-freeze equivalence Track C reported separately? Tolerances are prospective, no patching or post-result relaxation to force equality.
- Does the evidence record pin the actual source and all required builds/configurations with the runner's version fields? New code passing tests does not itself imply frozen experiment identity.

### 6.2 Specific threats to interpretation

| Entry / issue | Scientific review recommendation |
|---|---|
| E02 | Flat arm floor and partial ablation constrain causal interpretation. Preserve registered contrast; disclose effective sensitivity and what is not ablated. |
| E03 | Prior development ENERGY defect and probe tracks matter. Verify independent allowed fixtures, versioned sets, and distinguish probe adherence from original song effect. |
| E04/E32 | Planted reference labels must be independent of detector; disclose excluded refused plantings and sensitivity under existing rules; avoid threshold leakage between folds. |
| E05/E06/E08 | Refusal and recovery tests are engineering contrasts with specific fault models; report benign controls, false refusals and exact actor/failure scope, not general safety. |
| E10 | Equal evaluation budget and evaluator independence are crucial; optimization vs random search on the same proxy is not aesthetic improvement. |
| E15 | Network poll may miss short connections; verify actual payload categories from mock receive path and required keys; no absolute privacy guarantee. |
| E17 | Approved sep/1 scope, exact-count analysis guard, note hashes, no-peek, monophonic unchanged and defined cadence boundary counts. Separate exploratory transition variants. |
| E29 | Effective discordant/untied independent units, not planned seeds. Report not_estimable if rules dictate. New seed-sensitive follow-up only on independently selected data. |
| E31 | Identical arms by construction give not_estimable, not a null or equivalence. |
| E39 | Eight of 17 primaries covered; nine default mixed, which is absence of a label, not observed fragility. Specification-curve robustness is not independent reproduction. |
| E43 | Primary H n=12, pre-run cited power .67 at family and .28 at round level for d=.8; stratum M level_set_mismatch after MG-894. No inferential equivalence from a null. Never inspect sealed material outside the authorized runner. |
| E44 | 480 realizations are 24 song clusters; report fallback/duplicate counts and declared-engine sensitivity rather than pseudo-replication. |
| E47/E50 | Deterministic located checker and mechanical repairer, not live LLM role effectiveness. |
| E51/E52 | Development defects, exposed-reference vs independent results, absent AS profile. Name exclusions exactly as registered. |
| E59 | Composite parity, fixed 10 additional headline metrics, cluster by actual prompts. Trivial-generator discrimination is limited construct evidence, not general musicality. |
| E63 | Parser-only noninferiority is bounded by predeclared margin and comparator; no inference about hybrid vs direct LLM. |
| E64 | Predeclare format-loss list from metric-card inputs; no silent reclassification; project and SMF identity controls. |
| E26 and artifact pack | Repeat checks underpin M-3; missing results are not evidence of equality. Preserve all outcomes and immutable inputs. |

The frozen v2 rules deliberately limit strengthening: 16 distinct family reasons, 49 other mapped reasons and 15 unmapped; 17 confirmatory primaries. Maintain the 17-primary round-level Holm family, p=1 for registered missing outcomes where required, family adjustment once, and actual achieved power. A six-reason threshold is not a publication gate. Underpowered tests and not-estimable arms must remain visible. Do not add a new comparison to a completed family, replace fixtures or rerun until favorable. The RP-031 pilot remains exploratory, outside the 17-primary family, existing hard research cap $40, no spend before freeze and successful approved dry-run. No new paid authorization arises from this report.

## 7. Scientific priorities after the registered evidence

The current owner-approved steering is directionally good. The following order maximizes scientific yield; implement only after normal authorization, with new protocols and independent data.

1. **Hybrid causal contrast (C01/C03):** compare plan+procedural, direct symbolic notation with equivalent validation, procedural-only and where feasible a strong trained symbolic comparator. Match task, model, output schema capability, tokens/cost policy, retries and tool context. Primary endpoint: fraction of attempted briefs meeting independent explicit constraints. Secondary: valid compilation, per-field accuracy, resource use, failure class. Do not reward self-declared metadata.
2. **Plan versus engine contribution:** factorial plan x seed x engine/preset; actual note changes, target-response and off-target invariance. Test semantically meaningful changes vs inert declarations. Determine whether the plan is doing substantive composition work or mostly selecting engine priors.
3. **Matched role comparison (C04):** identical role decomposition executed by one agent vs multiple agents, controlled communication and equal resource policy, independent cross-track adherence. Include cost and failure; this is the missing key comparison.
4. **Grounding/repair (C05/C06):** no tools, facts provided, interactive tools; generic vs localized repair vs resampling. Hidden oracle, planted fault truth, valid twins, checked regression and output completeness.
5. **Metric validity (C13/C15/C16/C17):** independent oracle, known-answer perturbations, multiple genres/representations, null controls, adversarial metric optimization and separate typicality/novelty proxies. Not a listening-quality test.
6. **Artifact and interoperability (C07–C12/C20):** independently reproduce and read exports with named tools, validate persistence and actor contracts under defined faults, separate estimated and actual resource accounting.
7. **Album work (C18):** album-level independent units, shared plan vs independent song plans and strong shuffled/duplicate controls; report computational properties, not perceived coherence.

Each proposal specifies estimand, experimental unit, treatment and strong baseline, meaningful effect or precision, multiplicity family, missingness and failure treatment, control and manipulation checks, source/protocol freeze, prospective sample size and resource scenario. Use allowed development-only pilots and conservative assumptions; do not use the sealed Round 6 holdout or registered results to tune it. Do not claim power or sample size until calculated from a stated model and assumptions.

## 8. Referee action register

Severity P0 = evidence/publication integrity issue; P1 = major scientific revision; P2 = useful improvement. This is a proposed research review backlog, not MG/RP ledger changes. Engineering and PM retain actual gate ownership.

| Review ID | Severity | Owner | Acceptance evidence |
|---|---|---|---|
| REV-01 | P0 | Research | Pin both repositories; restore and hash-verify archive; report exact candidate matches, version mismatches, unavailable works and duplicate hashes; full-text read ledger. |
| REV-02 | P0 | Research | Review each counted link and contrary finding at cited source, independent entailment and directness review; no abstract-only/full-text mislabel; resolve two unreviewed links. |
| REV-03 | P0 | Research/PM | Freeze and migration check complete under current owner-approved equivalence conditions; no-peek and protected inputs unchanged; actual candidate SHA. |
| REV-04 | P0 | Research | X8 denominator flow, product vs harness repair differences and accepted-only selection; verify all reported numbers from authorized artifacts. |
| REV-05 | P0 | Research | Every final claim mapped to observed evidence type; no comparative, quality, privacy, originality or portability overclaim. |
| REV-06 | P1 | Research | Clarify primary question vs actual paper contribution; concise core narrative and complete 20-claim appendix. |
| REV-07 | P1 | Research | Closest-work novelty matrix updated with actual source editions and limits; explicit M6(GPT)3/ComposerX/MuseCoco/DSL/edit prior art; no unsupported “first.” |
| REV-08 | P1 | Research | Warrant/assumption/falsifier and evidence dependence audit for all 80 reasons; no artificial filler reasons. |
| REV-09 | P1 | Research | Separate source counts, directness, version, transfer, study design, uncertainty and disconfirming evidence; explain protocol deviations/count targets. |
| REV-10 | P1 | Engineering/Research | Actual treatment fidelity and independent evaluator/negative controls; note when registered study cannot supply them rather than changing it. |
| REV-11 | P1 | Research | Report E02/E29/E31/E39/E43 and all other prespecified limitations with actual outcome and effective sample size. |
| REV-12 | P1 | Research | Document what each metric measures; sensitivity, invariance, specificity, unknowns, format loss, no aesthetic inference. |
| REV-13 | P1 | Research/Engineering | Independent reproduction track A, supported same-commit track B if feasible, separate Track C; fail transparently and preserve original record. |
| REV-14 | P1 | Research | Prepare distinct matched-budget scientific protocols for plan/seed/engine/roles/tools after current evidence. |
| REV-15 | P1 | Research/PM | Legal artifact manifest with source licenses, permitted sharing, private archive exclusions; no source-PDF redistribution. |
| REV-16 | P2 | Research | Main paper/technical report split, architecture figure, acceptance flow table, explicit claims not made. |
| REV-17 | P2 | Research | Re-run citation/locator/number check after final text changes; retain original objection and actual disposition, not merely “closed.” |
| REV-18 | P2 | PM | Reconcile this advisory review with existing owner decisions, no duplicate agents or active ledger mutations; report blockers separately from limitations. |

Before publication the acceptance standard is not a number of A grades. It is a coherent scientific question with defensible evidence, honest limitations, fully traceable citations and a reproducible artifact appropriate to the venue. A result that contradicts an aspiration is not a reason to erase the aspiration; label it as an open/rejected hypothesis and state the observed scope.

## 9. Overall verdict

The project has a plausible paper even without any human research. It is not yet a demonstrated superior music composition architecture. The most publishable near-term path is a transparent systems paper on an auditable hybrid symbolic pipeline, including failure characterization and registered mechanism tests. The most valuable subsequent scientific path is isolating the plan, executor, critic and collaboration mechanisms under equal resources and independently valid measurements. Prioritize argument validity over citation quantity.

The complete literature review is still necessary. This report is not a substitute for direct source-by-source reading. Its findings and local workflow should be handed to the research lead without interrupting the existing code migration, engineering gate or registered runs. Do not apply advisory recommendations retrospectively to experiment rules. Keep earlier owner-approved grading and freeze policies unchanged.

## 10. Required local full-text audit workflow (answer to the owner's follow-up)

### 10.1 What is required

A local research session with authenticated read access to both repositories, a filesystem and command execution is sufficient. No special model training, database server or upload of the entire archive to a model is required. The archive is about 1.74 GB before extraction; allow extra disk for Git checkout, text/page caches and indexes. Use the existing Windows workstation, Claude Desktop research session and the project's existing download verification tool. Git credentials must be handled through the normal authenticated Git client, never pasted into a prompt or stored in a review artifact.

The crucial capability is not a larger context window; it is indexed retrieval plus persistent, page-aware evidence records. A context window cannot hold 868 documents, and repeating full PDFs for every cited reason wastes context. Read each unique PDF once into a structured source dossier, then reopen the exact page and surrounding method/results whenever it becomes relevant to a claim. A cached summary can route retrieval but never replace the cited passage. When a work is reused by multiple reasons, evaluate each distinct inference independently.

The private repo has copyright notices and 484 index rows with empty/unknown license. Preserve access control; use local extraction/indexing, avoid unapproved third-party upload of entire PDFs, share only lawful derived facts/brief attributed paraphrases and permitted artifacts. Verify provider terms and obtain any needed approval before sending passages to a hosted model. For material that cannot lawfully be processed remotely, use authorized local analysis or manual review; record limits. Do not redistribute the PDFs. The protected experiment holdout is unrelated to this literature audit and remains sealed.

### 10.2 Setup and inventory (PowerShell examples)

Run in an already authorized local research environment. These are examples, not commands executed by this reviewer. Do not clone over an existing directory. Do not switch/rebase the active research worktree or merge during a gate.

```powershell
# If not already cloned, authenticate through existing Git/GitHub workflow:
git clone https://github.com/Coastrnaut/MG-doc.git C:\GIT\MG-doc
git -C C:\GIT\MG-doc rev-parse HEAD
git -C C:\GIT\MG-doc status --short
git -C C:\GIT\MidiGenesis fetch origin
git -C C:\GIT\MidiGenesis rev-parse origin/research/paper

# Check the archive independently against index.csv; no experiment data read:
$archive = 'C:\GIT\MG-doc'
$rows = Import-Csv (Join-Path $archive 'index.csv')
$problems = foreach ($r in $rows) {
    $file = Join-Path (Join-Path $archive 'pdf') $r.file
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) {
        [pscustomobject]@{ file=$r.file; issue='missing' }
        continue
    }
    $item = Get-Item -LiteralPath $file
    $sha = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
    if ($item.Length -ne [long]$r.bytes -or $sha -ne $r.sha256.ToLowerInvariant()) {
        [pscustomobject]@{ file=$r.file; issue='size_or_hash_mismatch' }
    }
}
$problems | Format-Table
$rows.Count
$rows | Group-Object sha256 | Where-Object Count -gt 1
```

Use actual local paths, current branch heads and permissions. Record index hash, archive commit, paper commit, hash verification status and tools/versions. Restore PDFs to the existing gitignored docs/lab/pdf cache only if the current research lead's rules allow it; never overwrite a different existing file silently. Compare hashes and preserve versions first. Run the existing `python -I docs/lab/paper/tools/downloads.py --verify` from the appropriate research checkout as README instructs. Reconcile exact work keys, DOI, arXiv version, normalized title/author/year and hash. Record exact match, alternate version, ambiguous, duplicate bytes, orphan and missing; do not assume an unassociated file is irrelevant.

### 10.3 Page-preserving extraction and indexing

Use an installed PDF parser such as Poppler pdftotext or PyMuPDF, with page number and original PDF identity preserved; check available versions and licensing first. A local parser is enough for the majority of born-digital papers. Example:

```powershell
# Check an available parser, do not install into the product build environment.
Get-Command pdftotext -ErrorAction SilentlyContinue
python -c "import pymupdf; print(pymupdf.__doc__)"
# Extract one relevant PDF; use an ignored local research cache.
# Preserve page separators (do not use -nopgbrk).
pdftotext -layout -enc UTF-8 "C:\GIT\MG-doc\pdf\1410.0846.pdf" "C:\GIT\MG-review-cache\example.txt"
```

Create the cache directory first if needed. Prefer existing project research tools over creating a second source-of-truth register. A Python batch processor can use the index to hash each file, process each unique hash once, split by PDF page, and save a local SQLite FTS5 index or page JSONL. Key every page by PDF SHA-256, physical page index and printed page label when available. Store extraction engine/version, page count, extraction coverage, errors and source path. Index headings and page text; optional local semantic embeddings help find synonyms but never replace exact citation matching. Use controlled, moderate concurrency so the literature work does not consume engineering build tokens or distort timed experiments.

For equations, figures, tables, multi-column layouts and ambiguous extraction, render the original relevant page (and adjacent pages) and inspect visually. Compare extracted values to the figure/table headers, sample sizes and footnotes. Do not OCR a usable text layer; OCR only scanned pages with unavailable text and verify the image. A corrupt/encrypted/scanned file without reliable text remains unresolved until lawful access or image review. Never convert an extraction success into a semantic reading success.

### 10.4 Evidence-driven reading cycle

1. Snapshot the paper and archive; enumerate 547 paper files and 868 archive PDF filenames, expanding counts if heads advance. Read all current paper files in role-relevant batches and log coverage by path/blob SHA; parse large JSON/CSV structurally. Keep historical drafts distinct from current sources of truth.
2. Build a queue from the evidence matrix's 493 proposed links, 392 counted links, 317 counted unique works, all contrary entries, closest-work matrix and manuscript citations. Add unmatched archive works and current research questions. Prioritize headline claims, direct support, contradictory findings, recent/preprint sources, missing locators and high reuse.
3. For a relevant work resolve the exact PDF version. Read the abstract, introduction, methods, results, limitations and the exact cited page/figure/table including context; for full-text status read the entire substantive article and pertinent supplementary sections, not just abstract or search hit. Record unread appendices separately.
4. For each citation record the proposition, primary endpoint, unit, sample size, intervention/comparator, model/setting, estimate/uncertainty, authors' limitation, observed finding, actual PDF page/printed locator and whether the cited inference follows. Do not conflate author claims with data. Recalculate simple arithmetic if needed, clearly label reviewer calculation.
5. Independently review the exact same source and reason with a second verifier who does not see the first verdict before assigning one. Resolve disagreements from the actual PDF. “Independent” here means a separately assigned review pass, not independent human refereeing or independent scientific replication.
6. Map evidence to the reason narrowly: supports / partial / contrary / unrelated / unresolved, direct / indirect with explicit transfer warrant, version and confidence. Keep prior verdicts; propose corrections through ordinary research governance. One work can have distinct findings relevant to several reasons, but count study once per reason and track shared datasets.
7. Process the remainder of all 807 distinct recorded hashes. Read orphan/uncited works and classify relevance; do not add them solely to increase citation count. If the owner wants every physical filename accounted for, mark duplicate-byte aliases as such, not as 61 new independent readings. Record inaccessible or corrupt works separately. A later added archive file restarts only its relevant coverage, not the entire review.
8. Maintain a running coverage report and substantive objections. Stop claiming full coverage if any file/section/link is unread or unverified; report actual counts, reasons and remaining queue. Re-check claims after any manuscript revision, but never edit frozen rules, change an experiment, open the holdout or use results to select favorable citations.

Recommended local-only artifacts (choose paths under the project's existing ignored research scratch conventions; no new tracked code without authorization): archive inventory, page extraction index, per-work source dossier, per-reason entailment audit, review-disagreement log and coverage report. Commit only permitted concise derived findings and final review updates; no full extracted PDF text or private source files in MidiGenesis.

Suggested minimum dossier schema:

```json
{
  "archive_commit": "<sha>",
  "paper_commit": "<sha>",
  "work_key": "<registered identity>",
  "file": "<archive filename>",
  "sha256": "<verified bytes>",
  "edition": "<preprint version or version of record>",
  "read_status": "unread|partial|full|inaccessible|duplicate_alias",
  "pages_total": null,
  "pages_inspected": [],
  "unread_sections": [],
  "locator": "<PDF page and printed section/table>",
  "claim_reason": "C01-R1",
  "proposition": "<exact inference being audited>",
  "method_and_population": "<actual design, unit, n>",
  "comparison": "<actual comparator and budget>",
  "finding": "<brief attributed paraphrase; uncertainty>",
  "limitations": "<confounds and scope>",
  "verdict": "supports|partial|contrary|unrelated|unresolved",
  "directness": "direct|indirect|not_applicable",
  "transfer_warrant": "<why the result applies or does not>",
  "review_pass": "<separate reviewer identifier>",
  "license_status": "<verified or unknown>",
  "evidence_path": "<local page reference, not public PDF copy>"
}
```

### 10.5 Completion gates for the full-text audit

- All archive tree/index discrepancies reconciled; per-file recorded and actual hashes compared; exact duplicates distinguished from different editions.
- All 547 original paper paths accounted for at the pinned research SHA or documented retrieval failures; actual latest inventory if advanced.
- Every counted and contrary link receives a source-level verdict with locator and methodological check. Every manuscript citation resolves to its exact edition. All high-impact disputes have second-pass verification and disposition.
- All PDF filenames have status; all distinct readable PDF contents read as required, with page coverage, substantive-section coverage and explicit unread/error counts. No pretending that extraction, embeddings, abstract review or prior agent summary is full-text reading.
- Every claim and reason has a clear warrant, direct/indirect evidence assessment, strongest counterargument, open question and testable narrowing, without altering frozen grade rules or hiding contrary results.
- Reconcile report with the current paper, latest owner-approved direction and existing research governance. Update this review with actual achieved coverage and new findings, not imagined results. The full review is only complete when the source audit is complete or the owner explicitly accepts a narrower scope.

## 10A. Independent cross-reference follow-up — 2026-12-07

**Disposition: partial independent audit; full-corpus reading remains outstanding.** This follow-up does not certify that all papers were read. It updates the earlier review with new source-level checks, a stronger link-level archive reconciliation, and a concrete integrity backlog. The original report and one-shot remain intact.

### 10A.1 Fresh snapshot and coverage

Research snapshot [4bb9ab3a227cf781f734318441ed0a7c6cf0ee59](https://github.com/Coastrnaut/MidiGenesis/tree/4bb9ab3a227cf781f734318441ed0a7c6cf0ee59/docs/lab/paper) contains 548 files and 26,390,382 tracked bytes under the paper directory. It is one file larger than the original review snapshot. Archive snapshot remains [78819abaa293f4807db526fa6268f1850f7fb7b9](https://github.com/Coastrnaut/MG-doc/tree/78819abaa293f4807db526fa6268f1850f7fb7b9), 868 PDF filenames plus four metadata files. The independent follow-up retrieved the complete current evidence-register.json, sources.json, claim-evidence-matrix.csv, assertionoutline.md, counterarguments.md, bibliography.bib, artifact-manifest.json and preregistration.json; parsed the register, preregistration and index; inspected selected relevant passages and aggregated every counted evidence link. Also retrieved the existing reread_audit.py and integrate.py tooling and current lab documentation for the cleanup proposal. These retrievals do not imply semantic reading of every line. Attempts to fetch the full paper directory in larger batches hit the connector's maximum calls per invocation; no verified completion record resulted. The private archive's binary PDF contents cannot be efficiently transferred to the available local PDF parser through this connector; the available code execution environment has no network/filesystem/PDF library bridge for that purpose. Three relevant public PDF editions were independently opened and cited pages visually inspected in this follow-up. These are passage checks, not complete readings of those PDFs or verification of byte identity with the private copies.

All 548 paths have been inventoried at the fresh snapshot; **the number of fully semantically reviewed files is not established, and zero private-archive PDFs are newly certified as read in full by this reviewer.** Do not roll these statements into the paper's internal “full text” labels. The following observations are meaningful partial evidence, not a substitute for the requested exhaustive independent audit. The new [cleanup proposal](clean.md) is advisory and no scientific inputs have been moved.

### 10A.2 Link-level PDF provenance, rather than only work-key matching

For each of the 392 counted links in the pinned evidence register, compare its own recorded cache_sha256 against all SHA-256 values in the private archive index. For links without such a match, search for candidate archive records by normalized work key, DOI, or the corresponding sources.json work's recorded cache hashes/expected hash. Neither comparison recomputes the PDF's actual bytes. Exact recorded-hash agreement is a substantially better locator than title matching, but is not independent full-text verification.

| Evidence-link category | Count | Meaning |
|---|---:|---|
| Link's recorded cache SHA-256 appears in archive index | 363 | Candidate exact edition by recorded metadata (92.6% of counted links) |
| Link hash not matched; candidate via work metadata or other register hash | 5 | Resolve exact version and recorded locator |
| No candidate under these matching rules | 24 | 20 distinct work keys; recover or disclose |
| Total | 392 | All counted links included, not a sample |

The prior source summary's nine locally hash-verified works and this index-to-index match are distinct measurements; no contradiction is established. A restored cache may resolve many apparent missing files. The 24 unmatched links are not automatically invalid; aliases, source version, an older unassociated file or missing metadata may explain them. Equally, a matching hash does not establish correct identity/entailment. Never silently substitute another edition.

| Claim | Link hash found in index | Candidate only | Unmatched |
|---|---:|---:|---:|
| C01 | 17 | 1 | 1 |
| C02 | 18 | 0 | 2 |
| C03 | 20 | 1 | 0 |
| C04 | 22 | 0 | 0 |
| C05 | 15 | 0 | 1 |
| C06 | 21 | 0 | 1 |
| C07 | 13 | 0 | 3 |
| C08 | 15 | 0 | 0 |
| C09 | 15 | 0 | 0 |
| C10 | 23 | 0 | 1 |
| C11 | 16 | 0 | 3 |
| C12 | 29 | 0 | 0 |
| C13 | 26 | 1 | 2 |
| C14 | 14 | 0 | 1 |
| C15 | 15 | 1 | 1 |
| C16 | 18 | 0 | 0 |
| C17 | 17 | 0 | 1 |
| C18 | 17 | 0 | 0 |
| C19 | 16 | 0 | 1 |
| C20 | 16 | 1 | 6 |
| Total | 363 | 5 | 24 |

Prioritize C20, C07 and C11 by number of unmatched links, and C01/C02/C05/C06/C13 by main-narrative impact. All 20 unmatched normalized keys are listed here to make resolution actionable (identifiers as recorded; no assertion that each is a valid published work):

- doi:10.48550/arxiv.2305.12295
- arxiv:2510.05881
- arxiv:1612.04742
- doi:10.1145/3689728
- openalex:w7223158108
- doi:10.1016/j.softx.2026.103158
- doi:10.1109/proc.1975.9939
- arxiv:2601.06118
- openalex:w7202357543
- openalex:w7242542998
- doi:10.1136/bmj.b2393
- arxiv:2609.32788
- arxiv:2612.00553
- doi:10.31234/osf.io/wtd8n
- doi:10.1007/s10664-021-09961-9
- doi:10.3389/fninf.2017.00076
- arxiv:2509.05666
- arxiv:2402.07530
- arxiv:2008.01046
- arxiv:2512.00651

Resolution: verify identifiers via publisher/index; compare author/title/year and exact source URL; inspect the 210 unassociated archive rows and exact filenames before downloading another copy; confirm PDF edition and hash; record page and actual finding; if unavailable, label unresolved and do not manufacture support. For the five candidate-only links, require a documented version reconciliation, especially if no link-level hash was recorded. Do not delete valid evidence merely because the archive index is incomplete, and do not adjust the frozen grade rubric.

### 10A.3 Independent source checks — four evidence links in three public PDFs

**S1 — FIGARO: C01-R1 and C16-R1.** von Rütte et al., [arXiv:2201.10936v4, ICLR 2023](https://arxiv.org/pdf/2201.10936v4), pp. 7–8, Tables 3a/3c and discussion of the style-transfer and ablation evaluations. The archive index contains arxiv-2201.10936.pdf and figaro-2201.10936v4.pdf, both with recorded hash 6ca3f144c70e1844cfb32e0e6bad1dc55b254ee82980b58b52ce83b15c4bd5f2, matching both evidence links. Actual private bytes were not rehashed. The public table independently confirms the C16-R1 values: combined expert+learned model meter accuracy 0.997 and density NRMSE 0.238; removing the expert model's grouped metainformation changes the corresponding values from 0.996 to 0.795 and 0.360 to 0.878. The C01-R1 description-fidelity finding is consistent with the table. Important counterexample: Wu & Yang's time-signature accuracy is 1.00 in Table 3a; FIGARO is not superior on every individual metric. The source descriptions are extracted from existing musical sequences; the evaluation includes features supplied in the description. It does not test natural-language interpretation or deterministic procedural execution. The ablation trains separate models and removes grouped information, so it is not an isolated per-field causal effect. **Verdict:** support the narrowly stated fidelity findings, not plan-vs-direct superiority; retain the existing limitation and explicitly distinguish source-conditioned reconstruction from LLM-generated plans. Recheck the precise directness classification against the actual parent proposition, not merely domain similarity.

**S2 — Synchromesh: C01-R2.** Poesia et al., [arXiv:2201.11227v1](https://arxiv.org/pdf/2201.11227v1), pp. 5 and 7, Tables 1–2, sections 3.2 and 4.1. The index's arxiv-2201.11227.pdf recorded hash 4827153776e49b328c65938fabd12939064ba791979a0e0136ef500add1f50e7 matches the registered link. The numeric validity comparisons in the link agree with Table 2. In particular, GPT-3 13B SQL validity improves from 43% to 66% with constrained decoding and 72% with both methods, while execution accuracy only improves from 16% to 20% or 19% respectively. Vega-Lite validity reaches 100% under constrained decoding but exact-match accuracy is 17%. The separate accuracy and validity columns demonstrate why valid output is insufficient evidence of intent satisfaction. The method constrains partial programs during decoding; it does not establish the effect of rejecting completed MGL plans. **Verdict:** indirect support of constrained-output rationale, not empirical support of MidiGenesis's validator or musical correctness. A strong direct-generation baseline should have comparable decoding constraints where available.

**S3 — Grammar-constrained decoding: C01-R2.** Geng et al., [arXiv:2305.13971v6](https://arxiv.org/pdf/2305.13971v6), PDF pp. 6–8, Tables 1–3 and section 5. The index has arxiv-2305.13971.pdf via the work key, but the specific evidence link's cache hash is null; exact edition identity must be resolved before full-text certification. Table 3 reports 100% parse-tree validity for input-dependent grammars on the restricted constituency-parsing sample, while LLaMA-33B reaches F1 54.6; specialized methods are around 92–96 F1 and were tested on the full test set. The source further reports a likelihood alignment problem in which an empty output could be preferred. A grammar can enforce structural validity while permitting an unhelpful but structurally valid answer. **Verdict:** supports the reported structured-NLP result and the distinction between validity and task correctness; indirect transfer only. Do not claim all grammar types guarantee validity, compare unequal test sets as matched, or say that the MGL route prevents every semantic error. Add empty/trivial valid plans and completion checks to any separately authorized future comparator design.

The inspected public passages confirm numeric details of these four link entries but not the entire paper, their complete method/appendix coverage, all source versions or every use elsewhere. Do not update link count or review status automatically on the basis of these notes.

### 10A.4 Additional methodological findings from direct register inspection

1. **Evidence-link directness must be proposition-specific.** FIGARO is direct for the effect of explicit descriptions on that trained model's fidelity, but indirect for a generalist LLM plan plus non-neural realizer outperforming direct writing. Maintain a separate field for domain relevance and inferential applicability. The existing frozen rubric is not changed; this is an editorial recommendation for future review.
2. **Two-stage validity is not enough.** Define four distinct predicates: parse validity, constraint admissibility/compile feasibility, realized-note adherence to the plan, and realized-note adherence to an independently specified brief. A by-construction result at one boundary cannot prove correctness at the next. An empty or trivial but admissible output is a critical negative control.
3. **X1 independent-unit clarity.** The original preregistration specifies the independent unit as a brief with seeds nested and a descriptive Wilson interval for X1's pair-level fraction. Enumerated identity counts are valid descriptive facts; intervals treating correlated seed pairs/fixtures as independent would not support population generalization. Report the count with denominator and explicitly describe whether any interval is conditional on the enumerated inputs. Do not retrospectively change the frozen analysis.
4. **X2 preregistration ambiguity.** The recorded question is directional (structured > prose), while the global procedure describes two-sided family testing, and the arm description says metre is prose-only although the constraints/result table describe both. The current manuscript already explains the ceiling and metadata route. Reconcile the discrepancy explicitly in a methods/deviation note, not by rewriting the registration. Check exact implemented analysis, units and whether the reported post-hoc genre result is independent of the untested LLM contrast.
5. **Artifact manifest compiler identity.** The manifest's environment entry records only “MSVC (CMake CXX compiler id MSVC)” rather than the full compiler version promised in the preregistration. If the actual historical cache/log identifies it, record that evidence separately with its provenance; otherwise retain “not recorded.” No backfill by assumption. Path separators in script keys mix slashes and backslashes: preserve original manifest, and use a documented normalization for future cross-platform verification rather than altering historical hashes.
6. **Avoid confusing record hashes and payload verification.** The Git blob SHA, the source register's PDF SHA-256, the archive index SHA-256 and the evidence-build hash refer to different objects. Report them in separate columns with precise scope. Validate actual restored file hashes before trusting an index-to-index join.

### 10A.5 Next review actions

- REV-01 remains open. Resolve the 24 unmatched links and five candidate-only links first, but retain the other 363 in the actual page-level audit queue.
- REV-02 remains open. A complete semantic audit requires the actual documents and enough model/context/tool throughput to read their substantive sections. Use the existing paper/tools/reread_audit.py, audit/manifest.json, downloads.py and role-owned research process before creating any redundant validator. The current tool exposes claim-level entries, pinned manuscript citation checks, hash and defect validation; inspect its current contract locally.
- REV-08 remains open. Add per-link proposition scope and dependence checks; verify full texts for contrary findings as well as counted links. Do not treat a paper's valid-form result as evidence of successful music generation.
- REV-09 remains open. Explain all unreviewed links and link-bound ambiguities; do not alter counts until the source-level review supports the disposition.
- REV-04 and REV-13 remain open. Check original recorded artifact inputs, compiler identity and exact test implementation; no access to the protected Round 6 holdout or change to any registered rule.
- Apply the broader navigation/publication cleanup only through [clean.md](clean.md)'s proposed review process, preserving reproducibility. No cleanup is a prerequisite to the freeze or an excuse to alter evidence paths.

This follow-up narrows outstanding work into concrete, auditable items and provides new primary-source evidence. It does **not** satisfy the owner's request to independently read all 548 paper files and every PDF in full. The complete review remains an unresolved deliverable, not a future result already performed. Use the existing one-shot below for local execution if the research session has authorized access. The GitHub-only review did not start or control that session.

## 10B. Progress record (research lead)

- **2026-12-07, REV-01 (archive reconciliation), done except three follow-ups:** [research-review-audit/rev01-archive-reconciliation.md](research-review-audit/rev01-archive-reconciliation.md), with the per-link ledger rev01-link-ledger.csv (research/paper:docs/lab/research-review-audit/rev01-link-ledger.csv). The pins are research/paper 6fb973372 and MG-doc 78819abaa.
  - All 868 archive PDFs match `index.csv` on the actual bytes: 807 distinct contents and one empty file.
  - All 392 counted links are located, and none is unavailable. The review's 29 unmatched or candidate-only links resolve: 18 by exact hash, to non-PDF full texts or working-folder copies outside MG-doc, and 11 to a single local edition.
  - Follow-ups:
    - back up 22 works to MG-doc (owner);
    - record the 11 missing hashes after the folder move merges;
    - rerun the stale `sources.json` cache summary.
  - No source has been read in full yet. That is REV-02.
  - Update: the 22 works are now in MG-doc (MG-doc 329ddc9), and the source folder is a junction to MG-doc (owner decision, 2026-12-07).
- **2026-12-07, REV-02 (source-level audit), audit done; corrections pending:** [research-review-audit/rev02-source-audit.md](research-review-audit/rev02-source-audit.md), with one row per link in [rev02-link-verdicts.csv](research-review-audit/rev02-link-verdicts.csv).
  - All 392 counted links were read at the cited source, one AI auditor per claim, plus one lead spot-check per claim (all 20 agreed).
  - Results: 357 findings accurate and 35 overstated, none inaccurate. 134 support their reason and 258 only in narrower wording; none fails to. 30 locators are partly wrong, 2 numbers are wrong, and 50 directness ratings change.
  - Reviewer section-3 objections: 85 confirmed, 17 partly, 4 not.
  - Register corrections applied the same day, with the review round `paper/evidence/literature/review-round17-rev02.json`. The counted set is unchanged (392 links), and indirect counted links rose from 179 to 196. Eight reasons now have no direct counted link.
  - No engineering tasks resulted: C12-R3 was already fixed at 185e8261b, C10-R1 is covered by E15 (MG-779), and C03-R4 is a wording fix.
  - Next: the reason wording (REV-05/08/09), then REV-17.
  - Reason narrowing done (2026-12-07): 109 logged edits in the claims' wording_log, batch 1 (10 edits, 8 reasons with no direct counted link, 6b10a1e3a) and batch 2 (99 edits, cc44d8297; its commit message says 109, which is the total). Proposals were drafted per claim and reviewed by the lead; figures not found in a counted link or checked at the source were dropped. Counted links stay at 392. Four follow-ups settled by the lead (4 more logged edits, 113 in all): C02-R1 names the three unconstrained models (link 29), C13-R4 says gaps of about 1-2% (link 327), C14-R4 marks Stavseth and Shadbahr as uncounted, C20-R4 marks Liang et al. as a contrary entry. (The wording_log holds 114 entries with this label: the 114th is the REV-05 C01-R1 pooled-suites edit, ceb58382d.) Next: REV-05 manuscript sentences, then REV-17.
- REV-05 (2026-12-07, first pass): 38 manuscript edits, listed with old text, new text and basis in research/paper:docs/lab/research-review-audit/rev05-manuscript-edits.json. 22 carry REV-02 reason narrowings into sentences that restate them (Sections 1-3, 9, Appendices C, D, E); 16 narrow comparative, originality, privacy and portability wording (novelty scoped to the sixteen compared systems; offline by default stated as design plus repository tests with no traffic captured; archive transfer tested on one machine; X1 called repetition, not reproduction). Drafted by two read-only agents, reviewed by the lead (three offline phrasings and one overlapping edit reworked). Then settled by the lead: lines 98 and 1251 and reason C01-R1 now say the 0.630 and 0.044 counts pool different item suites, so the drop is not a controlled stacking effect (link 3 audit note; 40 manuscript edits in all; the C01-R1 edit is logged in C01.json under the label "REV-02 reason narrowing"). Table A1 untouched.
- REV-04 (2026-12-07, first pass, open): Section 5.8 already states the denominator flow (229 recorded cells, 183 accepted, 46 failed; 48/77/58 by repair turns), the harness-vs-product repair difference (two turns with full diagnostics and hints vs one turn with codes and locations) and the accepted-only scope. Checked against committed artifacts: per-arm recorded cells 56/55/59/59 and accepted 54/55/46/28, plan hashes 183/183, measures 1-4 (183 valid, 183 byte-identical, 181 roundtrip-identical with 8 events lost in 2 overlap plans, census 181 direct + 2 via version-1 re-encoding), unrealised-construct notes 38/23/5/13 and the run manifest (1,036 commands) all match paper/exp/x8-results.json; the 46 failures split 37 without diagnostics and 9 with (4 parse, 3 name, 2 other) in engineering/rounds/round6/results/mgl-error-taxonomy.json. Not re-verifiable now: the repair-turn split (48/77/58; 0/14/6/28 by arm) and the tool-call counts come only from the raw MG-286 cells, and **the raw record is missing from disk**: all 14 sources in scripts/experiments/corpus_sources.json (.autonomy/evidence/MG-286, MG-375, MG-642, MG-201) are absent, with no copy outside synthetic test fixtures. Last read 2026-12-03/04; the committed census hashes (results/corpus-census.json) can verify a restore. Reported to the PM and lead the same evening as a blocker candidate for the corpus freeze, E56 and the error taxonomy; restoring or deciding is theirs and the owner's. Next: re-verify the repair-turn counts once the record is restored, and check Appendix G.8.
- REV-07 (2026-12-07, done except one item): Table D1 and Section 2 checked against the archived sources, 139 rows (15 systems x 8 cells plus prose and references; research/paper:docs/lab/research-review-audit/rev07-matrix-check.csv with edition, MG-doc file, sha256 and locator per row): 134 verified, 2 overstated, 1 wrong, 2 not found. No unsupported "first". Ten manuscript edits applied (rev07-manuscript-edits.json): four unscoped superlatives ("closest work", "the only comparison we found", Contribution 4) scoped to the works read and the sixteen systems; the SeraEdit sentence no longer says its paper lacks a plan path (R1 manuscript section 2.2 mentions an LLM-refined plan); the ChatMusician title corrected to its ACL Findings edition; editions named for ComposerX (arXiv v2), M6(GPT)3 (arXiv v3; the IEEE version is not in the archive) and MuseCoco (arXiv v1). Limits kept: the SeraEdit code is not in the archive, so its "no persistent locks found" cell cannot be rechecked; the ComposerX ISMIR camera-ready and the SeraEdit version of record were not read. Open: Okuda and Jo is cited as Zenodo 8329764 while the archive copy is 8329765 (likely concept vs version DOI; not confirmable offline), left for REV-17.
- REV-08 (2026-12-07, first pass): a Toulmin record for all 80 reasons in research-review-audit/rev08-toulmin.json, giving proposition, counted evidence with directness, warrant, assumptions, strongest counterexample, scope, falsifier, disposition, class, relevance to the parent claim and evidence dependence. Four read-only agents drafted the records (five claims each); the lead reviewed the edits. Classes: 58 external empirical motivation and 22 design fact; no reason is a within-system observed result or a comparative causal result (the experiments carry those, not the literature reasons). Dispositions: 30 keep, 45 narrow and 5 non-inferential background (C01-R3, C03-R4, C13-R4, C14-R4, C20-R3: true or motivating, but not support for their parent claim). The five keep their place in the twenty-claim archive and are not replaced by invented reasons; their status fields and grades are unchanged (the rubric is frozen). 55 reason narrowings applied, each logged as "REV-08 Toulmin narrowing" in the claim's wording_log (two reviewed by the lead: one unsupported aside dropped, one phrasing smoothed; every added figure was checked against a counted link of its reason). Counted links unchanged at 392, indirect at 196, and every reason still has at least 2 verified links. All 527 contrary entries were checked at the source: 461 accurate, 15 overstated, 2 inaccurate (JSONSchemaBench OpenAI GitHub-Hard 0.09, not 0.13; RO-Crate is Sec 5.3, not 5.2) and 49 not in the archive. Dependence flags: C07's direct support is SeraEdit alone; C08-R2/R3 share one measurement; C09-R2/R3 share sources. Queued for REV-17: the contrary-entry corrections and locators (ChatMusician, PAL, CodeAct, GSM-IC, Sound Check p.29), the C18-R1 argument-note range (14-16% vs about 14-24%), the Okuda and Jo DOI and the unverifiable SCoRe figures. Carried into the manuscript the same day: 11 edits (research/paper:docs/lab/research-review-audit/rev08-manuscript-edits.json) in Sections 5.10 and 5.11 and Appendices C.1, C.4, G.7, G.9, G.11 and I.5; the two sentences that leaned on background reason C20-R3 now say negative findings delimit hypotheses only for the configurations tested. No other manuscript sentence restates a REV-08-narrowed reason or presents a background reason as support. Next: REV-17.
- REV-17 (2026-12-08, first pass; REV work then paused by the owner): the final recheck of citations, locators and numbers after REV-02/05/07/08, one row per finding in research-review-audit/rev17-findings.csv (150 findings) and the applied edits in rev17-edits.json (59). Scope A, text changed in this review (169 reason narrowings, 776 link-field changes, 61 manuscript edits), checked by script and, for the 109 not cleared, at the source: 12 problems, 13 edits (examples: C05-R1's tool gap is 0-3.9, not 1.2-3.9, Table 2; C20-R1 now says Melis et al. is counted under C20-R3; C04-R1's ComposerX locator names the arXiv v2 numbering and the ISMIR copy's 50 pairs from 200). Scope B, the REV-08 queue and contrary entries: 42 checked, 35 problems, 44 edits (15 REV-08 overstatements restated to what the source says; JSONSchemaBench OpenAI 0.09; RO-Crate Sec 5.3; Sound Check Table 1 p.29; C18-R1's 14-16% kept, since 0.24 is a training-set fit, and the note now says new clips). Scope C, the references: 116 entries; every in-text citation resolves and every entry is cited, with no duplicates; the two ambiguous 'Yang et al. 2026' citations now read 'W. Yang et al.' (manuscript, 2 edits). Scope D, dispositions: of 176 reviewer objections, 23 trace to a recorded disposition, 77 partly and 76 not; the proposed disposition and pointer for each untraced one is in the scope-D rows of rev17-findings.csv, which serve as the disposition record (no objection is marked closed without its actual disposition). Two reason texts changed (C20-R1, C12-R3: the provider's lack of an idempotency key now rests on its documentation, not a counted source), so the register was regenerated: counted links 392, indirect 196, every reason still has at least 2 verified links. Not settled: the Okuda and Jo Zenodo id (8329764 vs the archive's 8329765, likely concept vs version, not provable offline); SCoRe, Tan et al. and Angermeir et al. are not in MG-doc, so their contrary figures are marked unchecked; C17's claim text still says 2018-2021 while R1 says 2018-2022; 'which MIDI cannot represent' is unqualified at manuscript lines 475, 1869 and 1885; one DOI was not checkable offline; the 10B count of REV-02 narrowings (113) differs from the wording_log count (115); settled 2026-12-09 in rev17-narrowing-count.md: 113 is right, 114 entries carry the label (one REV-05 edit) and 115 also matches a REV-17 entry that quotes the label. These wait until the owner restarts REV work.

## 11. One-shot for the current research session — complete the full-text adversarial audit

Paste this into the existing research lead session, not a new engineering session:

```text
Continue the existing MidiGenesis research session. The owner asked for a deep critical peer-review-style audit of the assertion outline, all 20 claims and 80 reasons, the argument and paper, using every relevant source PDF in the private Coastrnaut/MG-doc repository, and requested that all paper-folder files and archive material be read. Read docs/lab/research-review.md from origin/main, especially sections 0, 3, 6 and 10. It is a preliminary review, NOT a completed source audit. Preserve all existing owner decisions, current Round 7 engineering-before-freeze direction, scientific-readiness rules, protected holdout and frozen registrations; do not pause active engineering or restart research. Do not add spending, model calls or new experiments under this instruction.

Resolve current research/paper and MG-doc commits and pin the audited versions. Use the authorized local checkout and filesystem; clone MG-doc only if absent and normal authenticated access works. Follow its README and LICENSE. Never redistribute private PDFs, upload the archive to a third-party service without authorization, or expose credentials. Verify all 868 (or current actual count) PDF paths and hashes against index.csv; deduplicate identical bytes without confusing different editions. Reconcile work keys, DOI, arXiv/version of record and source register; run the existing downloads.py --verify using the appropriate research checkout after lawful cache restoration. Record before/after counts and every unmatched/ambiguous/corrupt source. Keep extracted text/index in ignored local scratch. Do not access the protected holdout or its backup.

Build a page-preserving local text index using an available PDF parser, with original PDF SHA, page label and path. Render and inspect actual figures, tables, equations and ambiguous layouts; OCR scanned pages only if necessary and validate. Read the complete paper-folder inventory in batches, not just filenames. Build source dossiers for all unique PDFs, prioritize each citation as it becomes relevant to a reason, and reopen source pages whenever making a finding. Read substantive full text (methods, results, limitations and supplements relevant to the finding), distinguish partial reading and unavailable passages, and log page coverage. Evaluate all counted links, uncounted proposed links, contrary findings and manuscript citations. For each reason inspect the actual primary-source method, comparator, independent unit, n, estimate/uncertainty, limitations, version, exact locator, claim entailment and transfer warrant. Source identity is not entailment. Do not rely on the existing outline's paraphrase alone. Process all remaining archive PDFs and classify relevance; do not inflate counts with duplicate versions or irrelevant work.

Use separately assigned verifier agents to independently challenge every high-impact link and reason; review conflicting verdicts against the PDF. Do not fabricate reviewer identities or call agent review external peer review. Reassess strongest counterarguments, causal identification, novelty, independent measurement, generalization, failure selection, budget matching, statistical inference and artifact availability. Maintain the original 20 claims and 80 reasons as an auditable archive; propose precise narrowing/rejection if warranted, never manufacture a fourth reason. Verify cited numbers and actual findings, especially the high-priority sources listed in section 4. Preserve literature counts separate from experiments. No participant or listening study, no aesthetic claims, no copyright clearance claim.

Do not edit frozen experiment registrations, decision-rules.md, multiplicity registry, claim-table rules, pre-run decisions, or engineering ledgers. Do not compute new statistics on registered protected data; obey current migration equivalence classes and no-peek restrictions. This is a literature/argument review, not an experiment. Coordinate through current PM and engineering lead; do not spawn duplicate sessions or consume their build tokens. Work on research-owned documents, checkpoint in existing governance, and do not merge while a gate runs. No new RP/MG IDs without the approved process. If blocked on access, log it and continue with allowed unblocked source work.

Update docs/lab/research-review.md with actual source-by-source audit findings, objection and response register, full-text coverage counts, claim/reason evaluations and manuscript recommendations. Retain this preliminary report or its dated history; never silently replace an unresolved objection with a false completion. Commit research documentation on the correct role-owned branch according to current rules; PM coordinates publication to main only when safe. Keep the report readable and detailed, with exact references and locators, no bulk copyrighted passages or raw private PDFs. At each checkpoint report current SHAs, read and verified counts, disputed/missing sources, critical findings, remaining scope and actual next actions. Complete only when the coverage criteria in section 10.5 are met, or report exactly what remains. Start by checking local archive access and creating the inventory/coverage ledger.
```

