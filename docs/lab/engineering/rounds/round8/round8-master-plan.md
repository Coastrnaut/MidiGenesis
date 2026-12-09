# MidiGenesis Round 8 — master engineering and two-stage research plan

**Owner direction refreshed 2026-12-09 Eastern; planning only on `round8/refactor`.** MidiGenesis exists to help musicians make music they want to keep, edit and finish: original, expressive, DAW-ready multitrack MIDI from an inspectable research-backed C++ system. RC1 is exploratory, within the existing **$1,000 budget**, on the first freeze before Dec 13. Finish the internal write-up and useful MIDI deliverables; then comprehensive C++ reengineering and final documentation consolidation (39 total maximum); then a separate prospective publication study within **$400**, not 400 runs. No new paid requests or release approval from this plan.

**Decision reconciliation:** main reconciled at [d477a50408c3](https://github.com/Coastrnaut/MidiGenesis/commit/d477a50408c34717d60576c90b9ffc6bac817763); research decisions reviewed at [a1ceb76f6b54](https://github.com/Coastrnaut/MidiGenesis/commit/a1ceb76f6b542d0f353fdc9ebc4cc77f48d55764) without merging the research branch. The owner gave the 2026-12-09 12:05 EST correction and the 12:19 EST rulings directly in the PM session, and approved the review decisions A-H at 13:17 EST there; all are listed in §1.2 and govern this plan. The revert [47f7c4d66](https://github.com/Coastrnaut/MidiGenesis/commit/47f7c4d66) removed only the lead's documentation write-up [20f8b943d](https://github.com/Coastrnaut/MidiGenesis/commit/20f8b943d) of the 12:05 words, on the owner's instruction to the lead, so the owner could commit the plan text from the owner's own session. It does not rescind the instruction. This planning document is not an operator authorization: spending, deletion and execution still need live authority through the PM. Do not modify main or interfere with RC1.

Previous plan: [e118a788d8e6](https://github.com/Coastrnaut/MidiGenesis/commit/e118a788d8e6d8d4b273529f2fa4ee3cc60ecb57); reviewed main: [8c8c47bc2b77](https://github.com/Coastrnaut/MidiGenesis/commit/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84). The latter includes MG-769 amendment 001 (FZ-01/FZ-02), evidence tools and runner/build changes; MG-769 is pending in the reviewed ledger, MG-993 pass. This commit revises the plan only, not experimental inputs, source, ledger or main. No full checkout, build, current LOC census, test execution or fresh experiment verification was performed in this review; those are required deliverables, not claimed results.

## 1. Controlling owner decisions and precedence

1. **Product mission:** generate genuinely useful music, not merely valid files or favorable statistics. Every active engineering/research work package must identify the musician outcome it supports or the reliability/provenance dependency it enables. Keep local-first deterministic native composition, optional AI planning, editable MIDI and user control as the core identity. Experiments must produce usable MIDI where their design involves music generation; negative controls and technical failures are retained as evidence, not marketed as music.
2. Complete RC1 within its existing $1,000 ceiling and authorized window before Dec 13 on the first accepted MG-769 freeze. Keep the running operator environment and original RC1 contract until closeout; scientific interpretation is exploratory. After closeout the old permanent path/byte restrictions, original RC1 hashes and recurring freeze-related veto on reengineering are retired; no perpetual locks on live documents. Maintain accurate historical facts through ordinary Git history and existing authorized result locations, not a newly created archive. Delete/prune/rewrite obsolete material and retain only necessary active records.
3. After RC1 closeout/internal report, refactor active experiment, statistic, validation and research tooling in readable C++20; simplify rather than mechanically port. CMake/build tooling remains; narrow exceptions for Spec Kit and Ableton host-required Python only (no Sphinx; documentation is plain Markdown, §1.2 A). No frozen-RC1 Python exception. Retire dead one-offs rather than port them.
4. Beginner-readable source: simple types/control flow, descriptive names, coherent files, comments explaining musical/technical intent, bounded parsers over opaque regex where feasible, predictable errors and human review. Simplify experiments and infrastructure, remove round terminology and unnecessary build/test duplication without weakening critical behavior.
5. Fewer than 40 total documentation files (39 maximum), including assertion outline and manuscript. Prune, merge and rewrite; Git history is the historical record, no parallel archive tree, archive tag project, extra archive repository or duplicated old documents. No normal build/test/experiment/runtime dependency on documentation. Generated views untracked, optional docs CI. Spec Kit feature records count (§1.2 OD-R8-5); plain Markdown (§1.2 A).
6. After engineering and final documentation qualification, conduct a prospective publication study under the separate $400 budget; number of runs determined from measured RC1 cost, statistical design and budget, not a predetermined count. Select useful questions and designs, not favorable outcomes. No subjective musical-quality claim without appropriate human evidence; no publication/spending authority conferred.
7. Keep prior Spec Kit, isolated branches, measured performance, independent oracles, security, role boundaries, opt-in network, transparent nulls and controlled integration. Product behavior remains the default regression baseline; new musical functionality and intended simplification get separate scoped contracts with explicit evidence. Historical D06 decisions on bounded claims and independent reproduction remain; the old claim structure is a steering input, not a required publication thesis. D08 codes remain unmapped. Retain MIT attribution and third-party notices.

The revised policy supersedes old RC1 permanent freeze/path requirements **after RC1 closeout**, not the operator's current run authorization. PM reconciles the actual owner decision history, CLAUDE.md, constitution, role prompts, ledger and affected specs with dated amendments before execution. Never mark obsolete gates passed without evidence; use supported retired/superseded disposition, preserve prior passed records and raw observations, do not fabricate measurements or spend. No direct implementation on main.

### 1.2 Owner rulings, 2026-12-09 (PM session; these govern)

**12:05 EST correction:** the $1,000 and $400 figures are budgets, not run counts. The current freeze and experiments become an exploratory study run before Dec 13. Then total reengineering, with documents deleted, pruned and rewritten (history in Git, nothing archived): fewer than 40 in total, including the assertion outline and the paper. Then the paper is rewritten and the study rerun as a $400 peer-reviewed study, with much simpler, readable experiment code.

**12:19 EST rulings:**
- OD-R8-1: the old holdout stays sealed and the MG-776 holdout entries are skipped in RC1.
- OD-R8-2: run outputs (.mid files, raw records) stay gitignored with a sha256 index and go to the private MidiGenesis-out repository after the runs.
- OD-R8-3: the lighter readiness check replaces certificates A/B/C: gate, three green CIs, research readiness note, PM GO, then the freeze.
- OD-R8-4: MG-769 is recorded as pass on its own spec (T015-T023, freeze-env committed with the freeze) once the freeze is accepted, then superseded with a successor in phase 0.
- OD-R8-5: Spec Kit records COUNT toward the limit. Each feature runs the full Spec Kit workflow on its own branch; its specs/ folder is deleted before the merge to main and the ledger cites the commit holding it. Main keeps no specs/ folders. The existing ~1,143 feature folders (10,637 files) are deleted in phase 0 after the ledger's evidence links cite commits. Constitution, CLAUDE.md and mg_ledger (pass, frozen-spec checks, evidence report) change to read specs from the cited commit.
- OD-R8-6: planning, specs and the census start Sun Dec 13; implementation after the X06 sign-off.
- OD-R8-7: the RC1 write-up stays internal for good; the $400 paper cites it only as design rationale.
- OD-R8-8: $400 covers every paid call in the new study, including pilots and retries, under a hard cap; local Qwen is outside it.
- OD-R8-9: research may propose extra exploratory arms before Sat Dec 12 12:00 EST, within the remaining caps, each with the owner's approval.

**13:17 EST, review decisions A-H ("all recommended"):**
- A: documentation is plain Markdown, about 8-12 files; Sphinx, MyST and Sphinx-Needs are dropped (§7).
- B: Spec Kit templates and Claude skills under .specify/ and .claude/ are tool configuration and do not count; Markdown under tests/ (136 files) is deleted or converted to structured data.
- C: the CLAUDE.md quotas (>=250 strategies, >=100 metrics, 20 role profiles) are replaced by curated promoted sets with the rest labelled experimental; amendment drafted by the PM.
- D: the ~235 planning packages (X, A-G, 55 migration rows, W01-W17, DM-001..060, U01-U30, P01-P12) are consolidated into about 45 Spec Kit features at allocation; the tables below are inputs, not a feature list.
- E: product scope is five core capabilities (§6.3).
- F: the $400 study's primary endpoint is technical, with human evaluation by volunteers and the owner only (§2.3).
- G: governance and repository checks that police deleted or superseded documents are retired early, in phase 2 (L08), not rewritten.
- H: this section governs wherever the text below differs.

**Amendments the PM drafts for owner approval** (each session commits its own section): CLAUDE.md (quotas, Spec Kit on branches, documentation rules, Python exceptions, freeze-transition bullet after closeout), the constitution (Spec Kit record location, documentation and Python principles), role prompts, and the ledger dispositions for MG-769 and superseded rows.

### 1.1 Reviewed source register

The original source register below intentionally preserves its earlier reviewed SHA. Section 2.0 adds the current main and research decision snapshots; current paths are not permanent post-RC1 contracts.

| Source | Use |
|---|---|
| [docs/lab/engineering/rounds/round8/round8-inventory-draft.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/engineering/rounds/round8/round8-inventory-draft.md) | 55 native migration rows; reconcile active work |
| [docs/lab/engineering/rounds/post-experiments-sweep.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/engineering/rounds/post-experiments-sweep.md) | Historical 16-item input; superseded by current 17-item sweep, see reconciliation below |
| [docs/lab/clean.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/clean.md) | Cleanup inventory; no permanent path restrictions |
| [docs/lab/process/documentation-modernization.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/process/documentation-modernization.md) | 60 modernization rows, eleven volumes, Sphinx/MyST/Needs retained; new count cap |
| [docs/lab/engineering/steer.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/engineering/steer.md) | Earlier roles and decisions, amend contradictions |
| [docs/lab/round8/inventory-review.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/round8/inventory-review.md) | Keep independent method requirements; retire live RC1 hash restrictions |
| [docs/lab/round8/oracle-independence.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/round8/oracle-independence.md) | R1–R7 retained |
| [docs/lab/paper/manuscript.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/paper/manuscript.md) | Internal exploratory research; revise status and steering |
| [docs/lab/paper/v2/decision-rules.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/paper/v2/decision-rules.md) | Historical grading rules; retain via Git history, prune live duplicates and replace for new study |
| [docs/lab/paper/v2/reproduction-rules.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/paper/v2/reproduction-rules.md) | Useful comparison principles, not an RC1 gate |
| [docs/lab/paper/v2/equivalence-checklist.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/paper/v2/equivalence-checklist.md) | Parity and mutation concepts, not old fixed paths |
| [specs/769-mg-769-evidence-build-freeze/amendments/001.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/specs/769-mg-769-evidence-build-freeze/amendments/001.md) | Preserve useful FZ-01/FZ-02 isolation and version recording; retire RC1 lock |
| [tools/evidence/experiments.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/tools/evidence/experiments.cpp) | Regex extracts E-number headings from Markdown; replace with structured manifest and simple ID parser |
| [tools/evidence/runner_checks.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/tools/evidence/runner_checks.cpp) | Reads frozen entries and verifies fixed binary paths/config; redesign mode and version capture |
| [tools/evidence/run_steps.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/tools/evidence/run_steps.cpp) | 31 KB Context-step port with pyfmt/pyvalue and state; simplify typed in-process driver/transaction seams |
| [tools/evidence/main.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/tools/evidence/main.cpp) | Sets PYTHONDONTWRITEBYTECODE; remove after native port |
| [tools/repo_check/checks/no_python_tooling.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/tools/repo_check/checks/no_python_tooling.cpp) | 31 KB round-specific path allowlists and doc references; use small capability-based policy |
| [src/ai/privacy.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/src/ai/privacy.cpp) | Regex redaction and deep-stack safeguards; replace where practical with bounded readable parsing and independent privacy checks |
| [CMakeLists.txt](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/CMakeLists.txt) | Native project and gate driver with Python environment coupling; isolate optional docs and remove active Python dependencies |

These concrete examples are not an exhaustive inventory. Phase 1 scans actual first-party code, tests, resources, scripts, CMake, dynamic file readers, validators and research data paths. Previous counts (993 ledger features, old Python LOC and lab counts) must not be reported as newly measured.

## 2. Research lifecycle: exploration, engineering, new study

### 2.0 Reconciled pre-Round-8 state — 2026-12-09

This is a read-only review of the named commits, not a gate run or RC1 execution. The reconciled branch contains the complete main tree at [d477a50408c3](https://github.com/Coastrnaut/MidiGenesis/commit/d477a50408c34717d60576c90b9ffc6bac817763) plus this single planning document. Do not merge the old macOS branch or research/paper branch as part of this planning review.

| Current source | Reconciled disposition |
|---|---|
| [Research baseline-readiness note](https://github.com/Coastrnaut/MidiGenesis/blob/a1ceb76f6b542d0f353fdc9ebc4cc77f48d55764/docs/lab/round7/baseline-readiness-note.md) (owner rulings 12:05 and 12:19 EST) | Lighter check: candidate gate and three green CIs on exact candidate SHA; research baseline-readiness note replacing certificate B; PM GO; then first freeze. No results confirmatory. Template is not a completed readiness note. |
| [Operator contract, section 8](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/lab/engineering/rounds/round6/operator/operator-contract.md) and [MG-769 amendment 001](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/specs/769-mg-769-evidence-build-freeze/amendments/001.md) | Existing first-freeze run safeguards continue until exploratory window closes; no separate pre-window changes or relaxation from this plan. |
| [W17 / latest sweep](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/lab/engineering/rounds/post-experiments-sweep.md), [88e0f39deb](https://github.com/Coastrnaut/MidiGenesis/commit/88e0f39deb) | In-run pinned environment mismatch check remains queued; mechanical operator check is required now. |
| [Repack merge 87f1272dae](https://github.com/Coastrnaut/MidiGenesis/commit/87f1272dae) | Repack landed: 23 entries, 14,538 blobs / 14,784 files verified by name and SHA; 76.4 MB to 10.6 MB, 14,807 files to 23 manifests plus 23 tar.gz fixtures per commit report. C07/W16 now simplify existing packed fixtures, not redo repack. These existing test inputs are not a new historical archive system. |
| [Runner comparison change 88f7998eec](https://github.com/Coastrnaut/MidiGenesis/commit/88f7998eec) | Per-side timeout override permits E06/E29 serial comparison at 4000 s; default remains 1500. W02 must verify actual results before declaring fixed. |
| [macOS core observer fix d477a50408](https://github.com/Coastrnaut/MidiGenesis/commit/d477a50408c34717d60576c90b9ffc6bac817763) | CMake passes actual mg_repo_check target path instead of guessing sibling executable; preserve platform independence, check three CIs; do not claim rerun passed. |
| [Current ledger](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/.autonomy/ledger.json) | 993 entries: 918 pass, 3 blocked, 72 pending. MG-769, 965, 976–982 and 896 pending, MG-993 pass. Code merges and targeted equivalence evidence are not ledger closure. Re-read live state before assigning work. |
| [Research latest X38 verification ed57f6ae](https://github.com/Coastrnaut/MidiGenesis/commit/ed57f6ae16fef65d81ce01ab7f1711512ff10e0a) and [readiness matrix 827ebf58](https://github.com/Coastrnaut/MidiGenesis/commit/827ebf58968dc5c70c622913e348b99483093e56) | Existing corpus and cost records, E06/E29 precondition and E47 deviation 31; verify current balances and actual run matrix, no rerun or spend implied. |

**RC1 activation and closeout:** no new features/preparation branches or engineering implementation before the paid window closes (Dec 12 23:59 EST) AND the recorded exploratory runs are accounted for, unless the owner separately authorizes a genuine scoped blocker through the PM. This planning-only branch synchronization does not change that rule. Research's latest baseline-readiness note checks minimums 1–4 and 7; holdout remains sealed, skip MG-776 holdout entries, never access holdout or its backup. Keep registration/analysis files unchanged during this first window and append approved deviations; no retroactive confirmatory labels. During runs apply minimums 5,6,8,9 (attempt ledger, hashed outputs in existing authorized MidiGenesis-out results location, prompt records, existing caps). Retain FZ-01/FZ-02 dedicated detached execution tree, recorded frozen binaries/observer/poller, clean checks including ignored files, no enclosing-repo Git reads, TEMP outside all checkouts, frozen environment and no runtime update. Re-run freeze-env before each run and compare pinned fields; differences or refused rerun mean not_run/environment_mismatch. Reproduce reports run_environment differences separately. W17 is not yet the in-run enforcement: do not confuse runbook refusal with code implementation. Holdout policy and live provider/arm authorizations are not relaxed by later editorial cleanup. No recursive scan of checkout parent. Avoid real_validation fullsong --dry-run yes, which can send real requests; use actual approved no-send paths. $1,000 is the exploratory overall ceiling, not a new key allocation: live subcaps, existing spend, approvals and exact expiration govern; $400 future design cap is not authority to spend. Current steering and CLAUDE.md remain operative until superseded via approved amendments. After actual closeout, prune/rewrite obsolete live documents and replace perpetual RC1 path locking with structured versioned provenance; do not create new archives or fabricate missing results. The product and engineering roadmap in this plan is not an authorization to implement before closeout.

### 2.1 RC1 closeout — exploratory functionality and internal paper

Finish the existing $1,000 exploratory campaign on the accepted first freeze within the authorized window before Dec 13. No fixed number of runs or MIDI files. Use the current operator's environment for in-flight jobs, with actual code/version recorded per run. No artificial obligation to satisfy obsolete confirmatory freeze/grade rules. If an obsolete tool blocks completion, use minimal isolated reviewed changes, record version and affected runs; do not introduce uncontrolled mixed binaries. No automatic new spend or expansion merely to hit a count.

Research creates a structured inventory of planned/attempted/completed/valid/failed/skipped runs, unique MIDI files, duplicates, seeds, prompts, arm, model/provider versions, settings, code commit, note/SMF hashes, actual validation performed, metric data, elapsed time/cost where known, artifact locators and missingness. Count run attempts, independent compositions, repeated seeds, variants, tracks and files separately. Retain failure/retry lineage. Assess parse, compile, export/import, reproducibility and functionality with explicit denominators; MIDI syntax validity alone does not prove aesthetic quality. Document failures, deviations, nulls, ceiling effects, invalid metrics, confounders, cost and developer friction. Do not call exploratory p-values confirmatory. If some planned runs cannot finish, disclose and obtain an explicit closeout disposition, not a fabricated completion count.

Rewrite the existing paper as **Internal RC1 exploratory research — not for submission**. Distinguish observed behavior, product tests, exploratory associations, literature, post-hoc explanations and untested hypotheses. Refine assertion outline, claim-to-evidence gaps, alternative explanations, falsifying conditions, candidate experiments and selection rationale. Deliver internal report, run/coverage inventory, defect/optimization backlog, methods audit, candidate-study register and closeout record. Research owns scientific interpretation; engineering owns software fixes.

Keep accurate original observations and existing result references through ordinary Git history and existing authorized output locations; no new archive project or duplicate tree. Record source SHA/path, hash, schema, model/toolchain version, actual result locator, access class and missingness; verify cited artifacts are retrievable before pruning active copies. Delete/prune/rewrite obsolete prose and tooling after closeout. Never publish secrets or treat previously exposed evaluation material as a new independent holdout. Keep future study data separate.

Closeout sign-off: research + PM confirm actual counts, spend, missingness and failures, original result references, internal paper, usable MIDI collection and candidate register. Verify first freeze/window compliance or disclose actual deviations. No recurring RC1 freeze requirement after closeout. Full engineering starts after this closeout; read-only planning now is permitted.

### 2.2 Engineering between studies

Improve the entire system, including research tools, experiment definitions, native statistics, orchestration, build, testing and documentation. RC1 behavior and recorded evidence form a diagnostic baseline, not a prohibition on simplification. Preserve critical product functionality, classify intentional experiment differences, and compare old/new behavior only where meaningful. Research may plan and critique the next study during engineering; no final-study outcomes before release qualification and prospective protocol approval. Complete documentation as final engineering phase, integrate only with owner approval, then activate the separate research campaign.

### 2.3 New publication study — $400 budget

Cherry-pick *questions, workloads, hypotheses, comparisons and designs* from RC1, not favorable outcomes. Possible themes: deterministic generation and MIDI validity, meaningful structure metrics, robustness/workspace integrity, matched-budget AI-assisted planning vs appropriate baselines, mechanism/ablation tests. These are examples, not predetermined results. Review novelty, relevance, construct validity, falsifiability, independent metrics, counterevidence, plausible effect size, dependence, feasibility, power and cost. Record rejected designs and reasons. Do not rank only by RC1 p-values or attractive songs. Exploratory effect estimates may inform conservative power sensitivity, not become confirmatory evidence. Human preference claims require appropriate listening study, ethics/consent and sampling.

**Primary design (owner decision F):** the primary endpoint is technical and cheap: scoped regeneration (selected bars regenerated, everything else locked) versus whole-song regeneration, measuring exact preservation of locked and user material and the number of edits to reach an acceptable DAW export, on fresh briefs with a new withheld set. Baselines: the offline deterministic engine and the AI planner at matched cost; a licensed human-authored reference only as calibration. Human evaluation uses volunteers and the owner only, as blinded randomized keep/edit preference with the key kept outside the listening folder. It is exploratory if underpowered; no participant payments come from the $400. Research design notes: (1) the unit is the brief, not the file; both arms are paired on the same brief and seed, and "acceptable export" and "edits needed" (edit-distance units) are defined in the protocol before any output exists. (2) The new withheld set is written and sealed before any tuning of the scoped path against examples, and the protocol includes an overlap audit against RC1 prompts. (3) In owner listening, a script generates the key and holds it outside the folder; the owner never also tags arms; results are reported as one listener's preference, without generalization.

Budget-first design: derive cost per successful and attempted provider request from RC1 logs (including repair turns, tokens, failures, retry reserves and model versions); include any paid participant compensation/licensing within $400 unless separately authorized. Proposed starting allocation, subject to approved protocol: $240 primary paired comparisons, $80 targeted ablations, $40 independent replication, $40 contingency for prespecified technical failures. This is dollars, not run slots. Offline deterministic checks, replay and local models have no paid-provider charge but report compute/time separately. If human evaluation cannot be adequately powered or ethically conducted within the cap, narrow the claims or report an exploratory pilot; do not substitute AI listeners for humans or imply significance. Estimate sample size, repeated seed/arm dependence, precision and multiplicity prospectively. Budget monitor fails closed before worst-case next request exceeds remaining authorization. Report all attempts and actual expenditure; no forced spending to exhaust the budget.

New protocol before any publication-study outcomes: research questions, hypotheses, primary/secondary/exploratory endpoints, estimands, experimental units and sampling frame, inclusion/exclusion, missing data and failure rules, controls/baselines/matched budgets, randomization/blocking, seeds/data split, fresh prompts/workloads and overlap audit against RC1/dev data, model/provider versions, metrics and independent oracles, analysis and multiplicity families, uncertainty, power/precision, stopping rules, replication, costs/compute cap, privacy and release. Independent research/statistical reviewer approves before outcomes. Register timestamped protocol publicly or privately as authorized, with exact release SHA, build recipe, manifest and evaluation data version. This is versioned reproducibility, not a permanent path freeze. Changes create dated amendments with original analysis preserved; after-outcome modifications are exploratory. New withheld evaluation cases remain separate from developers.

Execute on qualified version, record every run and artifact, reproduce on independent host and alternate platform where applicable with predeclared tolerances. No pooling RC1 and new study as confirmatory by default. Report effect sizes, uncertainty, all preregistered outcomes, nulls, deviations and limitations, not only successes. Deliver raw/tidy data, attempt ledger, deterministic analysis, figures/tables with lineage, replication and independent methods reviews, reproducibility package and second manuscript for actual submission consideration. Simulated reviews are not real external peer review. Separate owner approval for actual publication and paid calls.

## 3. Branches, phases and gates

Use existing `round8/refactor` integration branch, scoped `round8/<assigned-MG>-<capability>` feature branches, one writer per path, separate worktrees, binaries, CMake caches, temp/output directories, credentials and ports. Main and current experiment worktree untouched by the plan. The planning branch now includes main through the reconciled SHA in section 2.0 by non-destructive two-parent merge, with only this master plan differing from that main snapshot. Reconcile newer main changes again after closeout before implementation; preserve existing work and plan commit. Windows MSVC primary development, Linux GCC/Clang and macOS AppleClang development parity; confirm final study platform prospectively. Experiment resources prioritized until operator releases jobs; no shared build token/caches, no force push, no unapproved remote branch deletion. Full integration gate and independent review of exact candidate; only owner-authorized final merge. No recurring old evidence-window gate after actual RC1 closeout.

| Phase | Objective | Exit |
|---|---|---|
| X | RC1 completion, useful MIDI review and internal paper | X01–X06, U01–U03 closeout |
| 0 | Authority/ledger migration and isolation | A01–A04, L01 |
| 1 | Full census and baseline | A05–A12 |
| 2 | Architecture, resources, readability | B01–B13, L02–L06 |
| 3 | Test consolidation | C01–C13; native fixture and test contracts |
| 4 | Build, CI and performance | D01–D07 |
| 5 | Native experiment/research tools and sweep | E01–E05, M01–M09, applicable R8/W rows |
| 6 | Security, reliability, musical/DAW product qualification and stabilization | F01–F07, L07, U23–U26; full native docs-independent gate |
| 7 | **Final engineering implementation: documentation modernization** | G01–G04, DM rows, U27; fewer than 40 total files |
| Integration event | Approved merge and qualified release | Owner, PM, engineering and independent research/QA |
| Separate subsequent study | Publication research, not another Round 8 refactor phase | P01–P12; prospective protocol before outcomes |

Dependencies are logical, not excuses to stall: native tool seams and prerequisite migrations can be pulled earlier where required by test/build decoupling, after closeout. No final editorial migration until phase 6 accepted. Early removal of executable inputs from docs is engineering decoupling, not final documentation migration. If engineering change is needed after phase 7 starts, return to stabilization then reverify docs.

## 4. Architecture and beginner-readable C++

### 4.1 Measure before optimizing

Track first-party production C++ and test C++ LOC (physical/nonblank/noncomment), bytes, test/production ratio, CTest registrations vs cases/assertions, executable targets, headers, scripts, resources, docs, generated/vendor/archive separately. Inventory call/include/link/runtime dependency graphs, dynamic paths, test resources, complexity, duplication, large translation units, regex patterns, Python compatibility utilities, subprocess count, CMake configure/build/link/test timing, coverage and mutation groups. Record pinned tool versions, exact SHA, commands and exclusions. Rank hotspots by comprehension, fan-in/out, change churn, complexity, runtime and build cost; no arbitrary file length target.

Lock representative edit→incremental build→affected tests→validator workflow with same platform, preset, job count, inputs and cache policy. >=5 warmed and >=3 clean samples per scenario, medians, variability and p95 where supported, memory/disk. Measure configure, no-op, single cpp, high-fan-in header, test-only change, link, core and full gate. Aim for at least 2x faster representative feedback (candidate <=50% baseline); proposed >=25% full-gate reduction, ratify baseline and disclose misses. Never remove checks just to meet timings. Separate platform comparisons. No unsafe floating-point optimizations, nondeterministic order or lost error handling.

### 4.2 Stable subsystem boundaries

Audit real src/include/tools/tests before moving. Prefer core/foundation, music domain (MGL/MIDI/theory/generation), composition/workspace, analysis/statistics, AI/provider/privacy, app UI/CLI/MCP, experiment/evidence, research utilities and platform adapters; no generic dumping grounds. Core Qt-free and network-free; dependency direction inward, isolated provider/network edges. Oracles separate. Move machine data to canonical resources/, experiment definitions/fixtures to explicit versioned study/resource roots, executable tools to tools/, tests to capability homes; choose final names through ADR. No scripts, executable experiment input or generated binary assets hidden in docs. Stable IDs rather than old physical path semantics. Explicit schema/versions, canonical JSON and standard library types, deterministic sorting and clear errors. Shared JSON/filesystem/hash/process/schema utilities where semantics match, not oracle math.

Remove active round symbols, paths, targets, comments and duplicate interfaces where safe; retain historical IDs and old-to-new maps, not old paths. Dead code requires caller/export/registration/runtime analysis, compatibility review and tests. Split large cpp files by coherent responsibility, not arbitrary line caps. Separate mechanical moves from intentional behavior changes. Delete unused compatibility wrappers after callers migrate. Avoid excess abstraction; straightforward direct calls over dispatch machinery unless genuinely needed.

### 4.3 Readability contract (mandatory per feature)

- Write as if a new C++ developer must debug it without the original author. Use full descriptive names, small focused functions with obvious input/output, explicit units, ordinary loops and early validation; avoid clever one-liners, nested ternaries, macros, dense templates, generic mega-helpers and implicit state. Prefer standard algorithms only where they improve understanding.
- Every public module has short purpose, ownership, inputs/outputs, invariants, failure modes and a practical example where useful. Explain why, mathematical definitions, nonobvious edge cases and trade-offs; don't narrate each line. Name constants and cite algorithms. No stale round-by-round implementation diaries in comments.
- Audit every regex in first-party code. Prefer simple prefix/suffix checks, digit scanning, tokenization, line parsing, existing JSON parser, bounded state machines, or explicit field validation. Use regex only if clearly simpler, bounded and documented with examples, reason, complexity risks and negative tests. Do not weaken privacy, Unicode, path/credential redaction or parsing semantics. Test adversarial and large input cases; benchmark worst-case CPU/memory. No regex-count quota or outright ban on justified patterns.
- Remove Python-emulation wrappers (`pyfmt`, `pyvalue`, Python-style context steps and subprocess glue) when no longer needed; keep explicit native serialization contracts and test exact old formats where consumers require them. Do not preserve an awkward internal API merely because it existed in RC1.
- Code review includes independent beginner-readable walkthrough: reviewer traces entry point→validation→algorithm→output/error without authors' unstated context; annotate unclear flow, improve and re-review. Complexity and churn metrics guide hotspots, not artificial pass thresholds. For each changed module, document eliminated complexity and any unavoidable complexity. No generated unreadable source as a shortcut.

### 4.4 Native experiment architecture

Replace Markdown-as-input and RC1 freeze-driven mode detection with typed study definitions, explicit execution mode (development/mock/replay/exploratory/approved study), schema validation and versioned run manifests. Provisional model: StudyDefinition, ExperimentDefinition, RunPlan, RunContext, RunResult, ArtifactRecord, AnalysisResult; use simple structs and narrow APIs, verify names against existing code. One short readable C++ driver per experiment or coherent parameterized family; shared operations for planning, seeded generation, workspace actions, metrics, stats, artifacts and failure recording. Prefer in-process calls where appropriate; keep real executable boundaries only where they test actual CLI/independence/security. No new DSL or opaque interpreter; explicit loops and typed parameters. Standard data formats, deterministic IDs, validation, bounded resources, dry-run no transport, explicit refusal, reproducible version records, retry lineage and atomic artifacts. Reuse existing mg_evidence functionality where sound; retire obsolete frozen-entry parsing, hard-coded doc paths, artificial run refusal based solely on RC1 paths, needless per-step JSON I/O and subprocesses. Measure actual simplification.

Research reviews all active 42 entry definitions and old one-offs: retain, merge into parameterized family, simplify, redesign, retire, or replace; map old IDs to new capabilities and independent assertions. Do not require old RC1 42 hashes in the active tree; historical versions remain in Git. For unchanged scientific calculations preserve independent reference results, units, ordering, error/status and numeric tolerances. For redesigned procedures document exactly what changed and why; don't label as identical. New study protocol generated from authoritative structured definitions, not parsed from editorial Markdown. Optional documentation shows human-readable methods and examples.

### 4.5 Product strategy — a research-backed composition instrument, not a benchmark generator

#### North star and competitive thesis

The user opens MidiGenesis because they want an inspiring, editable starting point, an arrangement they can finish, or help with a stubborn musical passage. Success is a musician importing MIDI into their DAW, keeping musical material, making it their own and wanting to return. The distinct proposition is **inspectable creative control + deterministic native composition + useful multitrack DAW handoff + transparent evidence of what actually works**. Not "AI writes a whole song for you", not a generic text-to-audio service, not a claim to objectively score art. Avoid building a competing DAW; integrate cleanly into the user's existing workflow. No paid-provider requirement to enjoy the core, no account requirement for offline generation, no silent outbound requests.

At reviewed main, README reports 292 strategies, 57 genre profiles, 129 MGL constructs, 124 explained metrics, 80 MCP tools, Qt Widgets Studio, multitrack piano roll, alternatives, versioned workspace, MIDI/per-track MIDI/MusicXML/WAV/bundle export. These are repository-reported capabilities, not freshly verified counts or music quality. The existing professional guide exposes Create/Edit/Arrange/Review, region locks, velocity/expression lanes and branch history; the AI guide exposes offline/local/remote modes, consent and costs. MGL already supports form/harmony/themes/engines/PATCH and locks. The sample guide lists four reproducible pieces but explicitly no listening test. The manuscript reports deterministic replay of 183 accepted plans, but no model comparison or quality claim, overlap loss and parser/metric defects. Thus prioritize orchestration and quality of existing capabilities over accumulating hundreds more strategies or metrics. Source links (pin main): [README](https://github.com/Coastrnaut/MidiGenesis/blob/47f7c4d66b4188fc1ae34d68d125330905ea4ecf/README.md), [professional guide](https://github.com/Coastrnaut/MidiGenesis/blob/47f7c4d66b4188fc1ae34d68d125330905ea4ecf/docs/guides/professional.md), [AI composer](https://github.com/Coastrnaut/MidiGenesis/blob/47f7c4d66b4188fc1ae34d68d125330905ea4ecf/docs/guides/ai-composer.md), [engines](https://github.com/Coastrnaut/MidiGenesis/blob/47f7c4d66b4188fc1ae34d68d125330905ea4ecf/docs/guides/engines.md), [MGL](https://github.com/Coastrnaut/MidiGenesis/blob/47f7c4d66b4188fc1ae34d68d125330905ea4ecf/docs/mgl/README.md), [samples](https://github.com/Coastrnaut/MidiGenesis/blob/47f7c4d66b4188fc1ae34d68d125330905ea4ecf/docs/samples/README.md), [manuscript](https://github.com/Coastrnaut/MidiGenesis/blob/47f7c4d66b4188fc1ae34d68d125330905ea4ecf/docs/lab/paper/manuscript.md). Also src/CMakeLists.txt embeds design tokens from docs/lab/engineering/rounds/round3/design/tokens.json and icons: move these into canonical resources before docs cleanup.

#### Creative workflow: Compose → Listen → Explore → Shape → Export

Reuse Studio/MGL/workspace rather than creating another framework. Audit existing behavior first; implement gaps only. Two coherent entry paths: "Quick inspiration" (offline default available immediately; select use case, mood/style, tempo/key optional, length, seed or surprise; audition useful output in minutes), and "Develop my music" (import an owned MIDI, lock melody/chords/drums/sections, add accompaniment, reharmonize, extend an 8-bar loop into arrangement, generate fills, fix transitions or vary rhythm/voicing; preview before applying). Expert mode exposes validated MGL, precise parameter values, arrangement roles and reproducible seed; beginner controls map to documented musical effects. Avoid mandatory provider setup, walls of sliders and forcing advanced theory terms. Clarify ambiguous brief constraints, disclose defaults and unsupported requests, never confuse stated metadata with actual music.

**Signature concepts, subject to feasibility and independently validated gaps:**

- **Idea garden:** 3–5 meaningfully different, seeded alternatives for a brief, with aligned audition/A-B, short section previews, branch comparison, favorite/keep/reject and undo. Deterministic local alternatives cheap; optional AI only when explicitly chosen. Diversity measured and reviewed; don't create identical variants just to fill a grid. Preserve all locked notes, sections, chords, timing and user edits; inspect diff before accept.
- **Musical DNA:** show shared theme, rhythmic cell, chord progression, motif transformation and energy curve across variations; keep seed/strategy/version plus human-readable change explanation. A user can pin the hook and explore alternate bassline, drum groove, orchestration, register or harmony without restarting. Explanations derive from actual note/plan changes, not LLM invented rationales.
- **Arrangement workshop:** phrase-level call/response, motif repetition with variation, chord-aware bass, role/register/space separation, voice leading, genre-appropriate syncopation and groove, section-specific energy/density and transitions, build/drop/breakdown or verse/chorus templates. Controlled tension/release, rests, cadences and expressivity; no universal rules across styles. Support sketch (4–16 bars), loop/section and full song, with tempo/meter and track locks. Reuse existing generators/evolution; rank diversity and constraint satisfaction, not a single opaque score. Explicitly test repeated notes, timing, harmonic alignment and long-form continuity.
- **Producer-ready export pack:** whole-song format 1 SMF, named per-track MIDI aligned to common origin, optional section clips/loops, editable native project/plan, concise generated track/tempo/key/meter/section/seed manifest, optional WAV audition with known instrument mapping. No proprietary project format required; track roles, channel mapping and suggested instrument families are hints, not embedded synth sounds. Avoid unwanted patch/program changes; provide documented options, preserve tempo/meter/markers where supported, explain host differences. One-click save/export and safe filenames; no need to read research docs to create or import.
- **Research-informed presets:** curate a small "recommended starting points" collection per real use case (e.g. electronic groove, ambient/cinematic bed, jazz comping, acoustic sketch, counterpoint, bass/drum writing) based on technical compatibility and actual musician review; label evaluation scope, confidence, limitations and version. Do not claim all genre profiles authentic. Let users access experimental strategies separately; promote based on evidence not strategy count. A failed style is a backlog item, not a marketing claim.
- **Musical quality inspector:** separate file validity, user-request fit, musical structure diagnostics and subjective ratings. Expose concrete warnings with location and optional repair preview (stuck/overlap notes, wrong key evidence, register, excessive density, abrupt transitions, empty track, clipping of phrase), allow intentional musical exceptions and undo. Never optimize subjective taste into one "quality %" or auto-repair creative dissonance. Show why a candidate differs, not a fabricated quality guarantee.

#### DAW-ready is a technical contract and a real musician workflow

Use [MIDI Association Standard MIDI Files](https://midi.org/standard-midi-files) as interchange authority. Target SMF1 for multitrack songs, optional SMF0 single-track/host fallback; no premature MIDI 2.0 migration. Build independent parser-based and hand-checked golden tests for chunk lengths, format, PPQ and delta times, ordered tempo/time-signature/key/marker events, note-on/off (including velocity-zero semantics), channel bounds and mapping, durations, sustain/control changes, program choice, pitch/velocity, overlapping identical pitch/channel policy, no hanging notes, nonempty intended tracks, bar/loop boundaries, track names, common start/end alignment and no unintended silence. Musical constraints check actual realized notes, not just plan metadata. Check no unintended truncation, note loss or tempo drift on roundtrip; retain intentional overlaps or resolve deterministically with explicit policy and documented differences. Separate exact symbolic equality from legitimate host representation changes. Independent reader cannot reuse exporter logic. Create small native fixtures, adversarial inputs and large full arrangements.

Host matrix: Windows Ableton Live, FL Studio and REAPER where licensed/available; macOS Logic Pro and Ableton/REAPER where available; add other DAWs only from actual user demand. Official [Ableton MIDI formats](https://help.ableton.com/hc/en-us/articles/209068169-Understanding-MIDI-files) and [tempo map guide](https://help.ableton.com/hc/en-us/articles/360003387979-Importing-a-tempo-map), [Logic Pro SMF guide](https://support.apple.com/en-tm/guide/logicpro/lgcpdf6a3851/mac), [FL Studio MIDI import](https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/fformats_other_mid.htm) inform tests, not proof of compatibility. Verify exact tested OS/DAW version, import method, track layout and instrument selection, playback, tempo/meter, bar alignment, loop paste, per-track edit, export/reimport and observed unsupported metadata. Manual tests by actual DAW operator; automate only supported public interfaces; do not buy licenses or claim untested compatibility. Proposed release gate: 100% critical cases in the declared supported host/version matrix, no unexplained note loss, hanging notes or track desync, all known unsupported features and workarounds documented; unavailable hosts explicitly unverified. DAW tests cannot be replaced by a self-parser. Default export should work without vendor integration; Ableton script optional.

#### Research-to-product evidence loop

The old paper's internal validity audit is necessary but not sufficient. Treat RC1 as discovery of what music people can build on, not just whether software compiles. Every generative experiment produces (when applicable) actual MIDI and project/plan provenance, comparable audio audition on a fixed legally usable instrument set, and technical validation. Technical stress tests/negative controls do not have to output enjoyable music. Separate three outputs: **all-attempt research data** (including failures/nulls), **development regression cases** (minimal/native), and **musician-facing curated MIDI collection** (clearly labeled selection, never used as unbiased evidence). Keep useful output files in a clean non-doc product/example location or existing authorized output location; no new archival system or duplicated documentation. Include no personal info, unauthorized copyrighted source MIDI, prompts, commercial samples or secrets. Audit input/reference/output licensing, permissions and near-duplicate motifs; do not claim blanket originality or rights clearance. File naming/manifest: study/design/condition/seed/brief/version, roles, key/meter/tempo, actual result status, technical validity, optional human review and selection criteria; product exports use friendly names, research metadata separate.

For each experimental question record a concise Research → Capability → User benefit → Measured evidence → Decision chain. Example: does motif-preserving constrained regeneration improve retention of a user's hook compared with global regeneration? Metric: exact locked-region preservation, paired blind usefulness ratings and edits/time to acceptable export. If null, do not market advantage; diagnose and decide whether still useful. Example: does seeded musical variation with phrase-aware rhythm produce greater useful diversity than seed-only variants under equal time? Compare diversity, constraint fit, blind preference and actual keep rates. Example: does role-aware arrangement outperform independent track generation for perceived coherence and DAW usability? Compare track roles, collision/density diagnostics, blind listening and arrangement editing effort. Example: can local algorithmic presets deliver usable material without paid models? Compare same briefs/time/seed policy to optional AI planning and report cost per usable MIDI and variance, not model rankings by token count. No conclusions without data. Use research to select algorithms, presets, UI defaults, warnings and docs claims; track evidence level (theory-motivated / tested / exploratory / independently confirmed / human evaluated / contradicted). Every promoted marketing claim points to an actual result and scope. Inconclusive or negative evidence may drive simplification and is not buried.

#### Evaluate music, creative work and file integrity separately

1. **Technical validity**: SMF/parser/import/roundtrip, playback timing, note completeness, project recovery, seed repeatability and locks. Deterministic exact gates for invariants.
2. **Intent fidelity**: actual key/mode/chord and rhythm evidence, target meter/tempo/duration/form, role/register/density, prompt constraints, lock and requested edit scope. Independent metrics, explicit ambiguous cases; no copying metadata as proof.
3. **Musical diagnostics**: rhythm/phrasing, motif recurrence/variation, section contrast, melody contour, harmony, bass/drum relationship, voice leading, register, dynamic and timing variation, originality/duplicate risk. Use style-conditioned distributions, reference examples and independent negative controls. No universal optimum; dissonance, repetition and microtiming can be intentional. Keep a small meaningful metric set from existing 124 rather than optimize all simultaneously; report ceiling effects, metric disagreement and uncertainty.
4. **Perceptual quality**: blinded randomized matched-brief pairwise preference, coherence, groove, expressivity, surprise, genre fit and "would keep/edit this MIDI"; allow ties/neither, use fixed instrumentation/loudness/tempo policy where relevant, separate MIDI composition from sound design. Sample full pieces as well as excerpts; don't cherry-pick best seeds. Recruit actual consenting musicians/listeners with appropriate ethics review/permissions; disclose expertise, sampling, attrition, interrater agreement, uncertainty and limitations. AI critique may triage but never masquerades as human listening.
5. **Creative usefulness and fun**: real tasks using Studio then a DAW: make a loop, extend to song, preserve a motif while changing arrangement, export/import/edit. Measure time to first accepted/auditioned/exported MIDI, completion without assistance, unintended repairs, edit burden, retained material/keep rate, perceived control, enjoyment, exploration, willingness to reuse. Counterbalance conditions, include novices and experienced producers where feasible, distinguish usability from output preference. Instrumentation opt-in/local, not surveillance. Avoid claiming real adoption from synthetic user scripts.

Research support to read and verify before formal protocols: [Survey on Evaluation of Generative Models in Music](https://doi.org/10.1145/3769106) argues multidimensional music evaluation including creative use; [MMM-C co-creative usability study](https://ijcai.org/proceedings/2023/640) demonstrates mixed-method musician evaluation; [Novice-AI Music Co-Creation via AI-Steering Tools, CHI 2020](https://doi.org/10.1145/3313831.3376739) motivates user steering, alternative audition and control; [Amuse, CHI 2025](https://doi.org/10.1145/3706598.3713818) motivates testing creativity support and collaboration; [Cherry & Latulipe Creativity Support Index](https://openalex.org/works/W2087641817) motivates separate exploration, expression, immersion, enjoyment, effort and collaboration. These are prior art and method guidance, not validation of MidiGenesis or claims of novelty. Research must verify full papers, attribution and appropriate instruments/license before use. No external PDF was analyzed in this planning review.

#### Product scorecard and experiment design within $400

Primary candidate study question (not approved): can controlled, deterministic, editable hybrid generation provide useful DAW-ready MIDI and creative agency compared with the simplest appropriate baseline? Separate a technical primary (prespecified hard invariant or edit preservation) from a human primary (e.g. blind keep/edit preference or successful DAW task) if feasible. Use only a small number of well-powered comparisons: existing offline preset baseline, same engine without proposed steering/arrangement intervention, optional AI MGL planner under matched time/cost/brief; human-authored licensed reference as calibration not unfair competitor. Block by brief/style/user, paired seeds when valid, counterbalanced tasks, mixed models or cluster-aware inference when warranted, report effect sizes and intervals, multiple testing control, abstentions, ties and failure denominators. Local no-cost runs for technical coverage; paid budget targets genuinely informative comparisons, not measuring every feature. Determine cost after RC1 and only authorize exact approved cap. If no credible human study possible under budget, report technical validation and explicitly exploratory musician pilot, narrow publication thesis; don't equate "valid" with "good music". Research lead selects final endpoints before outcomes, independent review. A showcase is selected separately, not the sample for claims.

Proposed product acceptance targets to ratify against RC1 baseline and available DAWs before implementation: critical MIDI validity and lock preservation 100% on defined acceptance suite; 100% declared host-critical test cases pass; offline first audition/export workflow without network or API key; typical short sketch target <=60 seconds to first playable candidate on recorded representative host (separate generation latency from human decision time); novice task success target >=80% of consenting pilot participants without intervention, time-to-first DAW import <=5 minutes for standard task, no critical accessibility blockers; preference/keep and CSI or equivalent ratings reported with intervals, no imposed universal quality score or unsupported significance. These are proposed usability targets, not measured results or guaranteed powered endpoints. Set thresholds, corpus and review methods before outcomes; if unmet, disclose, improve on development material or narrow release scope, do not tune against withheld study. At least one complete end-to-end DAW task per declared workflow and genre pack; show actual MIDI and reproducible export instructions. Ship a coherent curated starter set of short loops, full arrangements and variations after independent review (suggest 12–24 packs across representative use cases, not a required quota or marketing-only selection). Include source/license and genuine quality limitations. User documentation must enable first sound, lock/edit/variation, DAW export, reproducibility and troubleshooting without reading paper.

## 5. Tests, security, CMake and tooling

Build a per-test catalog with stable assertion IDs, requirement, fixture, expected-source provenance, labels, timeout, isolation, duration, coverage and mutation groups. Move tests/r6 and tests/r7 into capability homes, preserve assertions not historical path names. Parameterize genuinely equivalent cases; use deterministic small C++ fixture builders and hand-checked goldens; verify MG-976..982 recordings are recoverable at their existing Git revision or authorized result locator before pruning active copies, retain necessary manifest references and checksums. Replace recorded archives only after every necessary assertion and mutation group maps; no blanket old/new proof exemption for product regression. Keep runner contracts initially, reduce process overhead where isolation/per-case diagnostics preserved. Native governance shares inventories, dependency data and cache keyed by content/config/schema/version; test dirty tree, rename, deletion and stale-cache cases. Targeted selection fail-closed for unknown graph changes; full integration gate mandatory, extended sanitizers/mutation scheduled. Count tests separately from assertions; no numeric test-reduction quota. Require all critical assertions/mutations and nonregression of critical line/branch coverage with mapped moved code; disclose denominator changes and justified equivalence.

Retain oracle independence in full (see section 9). No product header/link/shared critical constants in independent oracles, distinct algorithms and authors/agent context, hand-checked pinned goldens, Python comparison before retirement. Product and oracle agreement alone insufficient. For statistics do not translate stats.py into oracle (product derived from it); use separate methods. Preserve same-machine exact/cross-runtime declared tolerance and decision equality where applicable; bootstrap shared-index check plus independently seeded Monte Carlo. No widening tolerance after failure. Native theory oracle may port independently authored theory_reference.py without reading product implementation. Research verifies parity and mutation logs before source retirement. Paper v1 active stats use studio stats; record discrepancies in historical report rather than changing old results.

Security/reliability: threat model, dependency/license review, RAII/lifetime, sanitizers (ASan/UBSan/TSan where supported), races/deadlock/cancellation, bounded parsing, atomic saves, kill/restart, disk-full, malformed input, symlink/path traversal, timeouts, privacy, credential redaction, no secret leakage. W15 redaction must be tested against adversarial/large inputs; prefer bounded scanner over complex regex when equivalent, fail safely on ambiguity. Dry-run sends zero transport, no default live calls. Offline native mg_paper/mg_lab or existing tool equivalents; optional isolated mg_paper_net C++ HTTPS with allowlist OpenAlex/Crossref/arXiv (Semantic Scholar remains blocked), explicit opt-in, caps, timeouts, bounded responses, no credential leakage, no unauthorized redirects/spending, recorded responses in tests. No critical unresolved security/integrity finding at stabilization.

Normal CMake configure/build/test/gate and product/experiment execution must work in isolated checkout with docs/ absent and no Python interpreter available. Separate docs-only validation and renderer; explicit machine-readable source paths rather than parsing prose. Default CI uses dependency-aware tests and full gate as prescribed. Maintain platform portability and deterministic FP settings; no retries-as-pass. Profile target graph, redundant headers, link steps, process startups, CMake config, caching and resource limits. Document all measured performance results and trade-offs.

## 6. Spec Kit execution and phased ledger

Use real installed Spec Kit workflow per distinct migration or changed behavioral contract: specify, clarify, plan, checklist, tasks, analyze, implement and actual prescribed gate (verify installed commands and constitution). Group mechanical changes only under one coherent contract. Each spec includes authority IDs, affected prior MG/RP contracts, allowed paths, purpose, measurable acceptance, independent reviewer, baseline, non-goals, compatibility, error/negative tests, readability review, rollback, docs effect and provenance. Record exact candidate SHA, test/coverage/mutation evidence, commands, logs/hashes and comparison, resource usage and reviewer. Allocate real MG IDs through verified ledger mechanics, never invent IDs, silently rewrite passed features, or mark retired work pass. Reconcile prior four-digit support and R8-01 without obsolete freeze gate. Initial packages below are not an arbitrary cap; split or expand after measured inventory. Do not activate ledger in this planning commit.

### 6.1 Active execution ledger (supersedes legacy timing/acceptance)

| ID | Phase | Package | Predecessor | Acceptance |
|---|---|---|---|---|
| X01 | X | RC1 status and actual run plan | none | inventory of intended/actual attempts, versions and authorized limits |
| X02 | X | Complete exploratory run campaign | X01 | valid/fail/skip counts, unique MIDI and missingness; no quota fabrication |
| X03 | X | Internal exploratory paper and findings | X02 | clear exploratory labeling, negative results, claim limits and defects |
| X04 | X | Historical result provenance and pruning readiness | X01,X02 | original result references, verify retrievability through existing history; no new archive |
| X05 | X | Candidate follow-up research register | X03 | prioritized questions, controls, gaps and rejected designs; no new outcomes |
| X06 | X | Closeout | X03–X05,U01–U03 | PM/research signoff; first freeze and window accounted for; no perpetual freeze |
| A01–A04 | 0 | Reconcile authority, ledger, worktree/isolation and pruning and provenance boundary | X06 | dated amendments, explicit superseded status, no shared run resources |
| L01 | 0 | Remove obsolete post-RC1 gate policy | A01–A04 | no recurring old date or MG-769 acceptance blocks after closeout; MG-769 superseded with successor per OD-R8-4; useful run-version/security checks retained |
| A05–A12 | 1 | Measured census, dependency graph, timings, coverage, deterministic baseline, hotspots and ADR | A01–A04 | full first-party metrics and actual graph; independent baseline review |
| B01–B06 | 2 | Stable dependency rules, JSON, filesystem, hashes, process/errors and schema | A05–A12 | clear APIs, negative tests, parity, no oracle coupling |
| B07–B08 | 2 | Canonical structured resources and input migration | B01–B06,L02 | no active executable data in docs, including product source (12 src files read docs paths at d477a5040: protocol prompts, evidence-build.json, theory definitions, experiments-r6.md, MGL grammar) and the design tokens/icons in src/CMakeLists.txt; versioned schemas and caller map |
| B09–B12 | 2 | Capability source layout, cohesive files, round-name and dead code cleanup | A05–A12,B01 | behavior, readable naming and compatibility checks |
| L02 | 2 | Typed experiment definition schema and migration | B01–B06 | no Markdown headings/hash dependence, explicit fields and malformed input tests |
| L03 | 2 | Readability/regex census and prioritized simplification | A05–A12 | every first-party regex and complexity hotspot disposition |
| L04 | 2 | Decouple normal build/test/governance from docs | B07–B08 | normal native commands do not read docs; doc-only validator separate |
| L05 | 2 | Readable core and shared helper refactor | L03,B01 | human walkthrough, measured reductions, explicit errors and comments |
| L06 | 2 | Remove obsolete compatibility abstractions | B09–B12,L05 | callers migrated, no lost required behavior |
| L08 | 2 | Retire governance and repository checks for deleted or superseded documents (decision G) | A05–A12 | each of the 100 tools/repo_check checks and doc-text tests mapped to keep, simplify or delete; deleted checks name the document they policed; no remaining check reads deleted prose |
| B13 | 2 | Architecture gate | B01–B12,L02–L06 | full gate, no unexpected product regression |
| C01–C06 | 3 | Capability test taxonomy, r6/r7 relocation, duplicate analysis, parameterized suites and C++ fixtures | B13 | every critical assertion mapped; fewer redundant setups |
| C07 | 3 | Shrink recorded test fixtures | C06,W16 | verified existing historical locator and assertion/mutation retention |
| C08–C12 | 3 | Batched runners, validators/cache, independent docs checks, selection and tiers | C01–C07,L04 | per-case diagnostic and affected-test proof |
| C13 | 3 | Coverage/mutation gate | C01–C12 | critical coverage/negative tests preserved |
| D01–D05 | 4 | CMake, include/compile/link, scheduling and CI | C13 | reproducible native build and portability |
| D06–D07 | 4 | Feedback/full-gate benchmarking | D01–D05 | 2x feedback target; >=25% full-gate proposed target, disclose misses |
| E01–E04 | 5 | Active Python census, one-off retirement, independent oracle and retirement process | B13 | every active script disposition, parity and research review |
| M01 | 5 | Consolidated native experiment run context and typed API | L02,B13 | direct native calls, explicit errors, deterministic artifacts |
| M02 | 5 | Redesign experiment families for simplicity | M01,X05 | every RC1 entry mapped, distinct intended differences documented |
| M03 | 5 | Replace frozen runner mode and file guards | L01,M01 | explicit modes, version metadata, no historical docs dependence |
| M04 | 5 | Remove Python-semantics emulation and step/process overhead | M01,M02 | measured reduced layers and stable required outputs |
| M05 | 5 | Native statistics/oracle migration | E03 | all R1–R7, independent golden/negative/mutation tests |
| M06 | 5 | Native offline paper/lab and opt-in network utilities | E01,B01 | no active Python; test caps/privacy, explicit schema |
| M07 | 5 | Port or retire all active drivers and harnesses | M02–M06 | disposition for each inventory row, native driver and fixture tests |
| M08 | 5 | Versioned run and study provenance | M03,M07 | every attempt traceable, retrieve historical source/result reference without live path lock |
| M09 | 5 | Native-only campaign rehearsal | M05–M08 | mock/replay/synthetic study executes without Python/docs, no spend |
| E05 | 5 | Native closure | E01–E04,M09,R8-52–54 | no non-exempt active Python; independent comparison and allowlist |
| F01–F05 | 6 | Security, sanitizers, concurrency, privacy, crash recovery and fault injection | B13,C13,E05 | critical findings resolved, no leakage, failure recovery verified |
| L07 | 6 | Independent beginner-readability and regex audit | L03–L06,M07 | reviewer can trace main paths, justified remaining regex, no hidden complexity regressions |
| F06 | 6 | Full behavior and scientific-method re-verification | D07,E05,F01–F05 | product parity, method validation, historical source retrievability and no docs/Python dependency |
| F07 | 6 | Stabilization | F06,L07,U23–U26 | full exact candidate platform gate, product qualification, no critical blockers |
| G01 | 7 | Final documentation catalog and architecture | F07 | 39-file budget, authoritative sources and pruning map |
| G02 | 7 | Consolidate and rewrite eleven volumes | G01,DM-054 | all active docs clear, no duplicate steering, no stale caller |
| G03 | 7 | Independent final docs acceptance | G02,DM-060,U27 | strict count, links, traceability, optional rendering, privacy and readability |
| G04 | 7 | Integration readiness | G03 | exact full native gate with docs absent, independent review, owner merge decision |

Every expanded A–G package retains its original individual row intent in section 10, except superseded freeze/path requirements and explicit revised acceptance above. Expand grouped rows back into individual Spec Kit features or narrower measured packages at allocation. Do not duplicate completed work. R8-01 may be advanced as a prerequisite. W01–W17 may be scheduled in relevant phases after RC1 closeout; W17 is a conditional pre-run exception only with explicit owner authorization and the same candidate gate as specified in the current sweep. PM must not blindly run obsolete acceptance criteria reproduced for historical traceability.

### 6.2 Deferred sweep resolution

| W | Revised action |
|---|---|
| 01 | Zero-transport dry-run defect; preflight and planted transport test |
| 02 | Fix flaky runner or replace obsolete runner with independently tested native path |
| 03 | Shared compiler warnings for independent oracle targets without product links |
| 04 | Disposition MG-962 D16/D18; close or supersede with reason |
| 05 | Profile and fix slow manifest tests on macOS; retire obsolete fixed-path assertions |
| 06 | MG-965 residual Python removal in native rewrite; no obsolete freeze prerequisite |
| 07 | Album-bible stage cap review; version change, cost and truncation tests; no silent change to old run records |
| 08 | MG-896 based on actual exploratory findings; explicit disposition |
| 09 | Entire native migration integrated with M01–M09 |
| 10 | Linux runner/toolchain/pin diagnostics; no artificial frozen RC1 path dependency |
| 11 | Reconcile Mac branch cherry-picks, retain license restriction; never merge old branch wholesale; deletion separately approved |
| 12 | Validate recorded call program/config against its own plan; mutation cases |
| 13 | E31 B=C estimand and not-estimable decision with independent research review; document historical difference |
| 14 | E42 pair-field validation with clear native errors |
| 15 | Bounded, beginner-readable privacy redaction where feasible, adversarial performance and leakage tests |
| 16 | Repack already landed (87f1272dae); simplify packed MG-976..982 recordings after closeout. Verify named existing Git commit and manifests/hash reference in equivalence report before pruning. Keep every assertion and mutation group; no new archive store. |
| 17 | Make environment checks native and explicit: preserve pinned-field mismatch refusal for active study execution (registered-mode freeze-env load/compare, or equivalent versioned study manifest contract after RC1). Test every pinned-field mismatch, invalid/missing manifest, no-send refusal and reported-only fields. Before RC1 ends, operator item 9 remains mandatory and W17 may land only if explicitly authorized and gated with the candidate; never as separate in-window change. |

### 6.3 Musician-first product and evidence ledger (new proposed work packages)

All 30 packages are planning IDs, not activated MG IDs. Audit existing implementation before allocating; split/group by coherent contract, map dependencies and preserve behavior for pure refactors. New product functionality must use distinct Spec Kit contracts. Product tasks may overlap disjoint engineering features after RC1; completion of U23–U26 is required before F07 and documentation remains final. Subsequent U28–U30 are research, not engineering-phase scope.

**Core scope (owner decision E).** At d477a5040 the product already has section locks (31 source files), alternatives (41), per-track export (15), MIDI import (10), regeneration (52), diagnostics and preview, so most U packages refine existing features. Round 8 product work is five capabilities; other U rows are merged into them or into C/D/M packages, or deferred:
1. **Scoped regeneration:** select bars, audition about three alternatives, keep everything else (U10, U14, U16).
2. **Loop-to-song:** extend an 8-bar idea into a full arrangement with role-aware parts and transitions (U11, U12).
3. **Real DAW round-trip and SMF1 export:** correct multitrack format 1, named aligned tracks, tempo/meter, tested in real hosts (U06, U07, U08, U19, U24). Only one source file mentions format 1 today.
4. **Small quality inspector:** hanging notes, overlaps, empty tracks, register clashes, with preview and undo (U13).
5. **Curated presets:** about 30 promoted strategies from the existing 292, the rest labelled experimental (U22, U25).
Deferred or dropped: Musical DNA visualisation beyond a note-level "what changed" diff; fixed quotas (12–24 packs, >=80% novice success, CSI). U18–U21 merge into C01–C06, D06 and M01/M07. Candidate follow-ups for later: drag a clip straight into the DAW, build around the musician's own recorded idea, groove/humanize templates, and "less busy"/"more energy" controls tied to note changes.

| ID | Phase | Package | Prerequisites | Measurable acceptance |
|---|---|---|---|---|
| U01 | X | Inventory exploratory MIDI by actual musical use and quality issues | X01 | Count unique files, roles/forms/validity and costs; identify useful pieces and failures; no new spend |
| U02 | X | RC1 producer listening and import triage | U01 | Review existing output with reproducible playback/DAW where available; label informal exploratory impressions and failures; includes the owner's own blind A/B listening (randomized order, key outside the listening folder), reported as real human evidence with n=1 |
| U03 | X | Research-to-product gap/decision matrix | U01,U02 | Prioritized design hypotheses, useful MIDI collection and internal report; no new confirmatory outcomes |
| U04 | 1 | Musician journey, current UX and product capability audit | A05–A12,U03 | Map quick inspiration, develop existing song, edit and export; inspect existing functions; no duplicate feature |
| U05 | 1 | Music quality and artifact baseline | U04 | Representative genre/brief/task matrix, reference rights, existing metrics validity and timing/keep baseline |
| U06 | 2 | Independent SMF correctness contract | B01,U05 | Goldens, malformed input and overlap/tempo/channel/order invariants, independent reader |
| U07 | 2 | DAW export pack and common-origin clips | U06,B07 | Format 1 and fallback options, named tracks, aligned files, tempo/meter and section metadata; existing export reuse |
| U08 | 2 | Actual DAW import matrix and capability profiles | U07 | Real supported versions/workflows, note/track/tempo fidelity and unsupported features documented |
| U09 | 2 | Intent and actual-note constraint validation | U05,B01 | Actual content checks, ambiguous inputs/defaults, planted mismatch not satisfied by metadata |
| U10 | 2 | Motif identity and lock-preserving transformations | U09,B09 | Exact lock invariants, transparent note/section diffs, undo and determinism |
| U11 | 2 | Role-aware arrangement and phrase development | U09,U10 | Representative sketch/full-form tasks, structural diagnostics and negative cases |
| U12 | 2 | Groove, voicing and expressive control | U11 | Bounded timing, register/velocity/density, style-conditioned rules, audible examples; no arbitrary aesthetic score |
| U13 | 2 | Quality inspector and repair previews | U06,U09,U12 | Actionable locations/reason, no unwanted edits, intentional exceptions, independent validation |
| U14 | 2 | Diverse alternative audition and compare | U10,U11 | Distinct useful alternatives, aligned preview, favorite/keep/reject, branch/undo; no auto overwrite |
| U15 | 2 | Quick inspiration offline workflow | U07,U14 | No account/key/network; clear defaults, preview and immediate export; measured first audition |
| U16 | 2 | Develop imported MIDI workflow | U10,U13,U14 | Lock user motif/sections, scoped accompaniment/extend/variation, import/export fidelity |
| U17 | 2 | Beginner/professional progressive controls and accessibility | U15,U16 | Keyboard navigation, clear names/status, existing workspaces reused, optional MGL/expert parameters |
| U18 | 3 | Musical regression corpus and negative controls | U06–U13,C06 | Native deterministic fixtures, style-sensitive independent assertions, critical lock/MIDI mutation coverage |
| U19 | 3 | DAW interoperability and workflow tests | U07,U08,C12 | Automate independent SMF checks; actual DAW manual checks separate; clear declared coverage |
| U20 | 4 | Creative feedback latency and export benchmarking | U14–U17,D06 | Measured sketch/preview/variation/export time and responsiveness; no UI stall |
| U21 | 5 | Experiment artifact/quality pipeline | M01,U05,U18 | All attempts tracked; MIDI/plan and comparable audition where meaningful; separate evidence and curated samples |
| U22 | 5 | Research-backed capability and preset selection | U21,M05 | Each recommendation links actual evidence/limitation; provisional presets not marketed as proven |
| U23 | 6 | End-to-end producer and beginner pilot | U15–U22,F01 | Real consenting participants or documented operator-only pilot; task success, time, enjoyment, keep/edit and limitations |
| U24 | 6 | Independent musical/DAW release qualification | U18–U23,F06 | Supported host matrix and critical invariants pass; failed/untested claims explicit |
| U25 | 6 | Curated playable MIDI starter collection | U21–U24 | Representative reviewed MIDI, variation/arrangement examples, rights/seed/provenance and actual host import; separate from research sample |
| U26 | 6 | Product readiness and evidence-to-feature review | U23–U25 | Musician benefit demonstrated to available evidence level, no critical blockers, scope narrowed if needed |
| U27 | 7 | Task-first documentation and reproducible examples | U26,G01 | Quick start, workflows, DAW compatibility, music controls, reference examples and claims ledger integrated within total 39 files |
| U28 | subsequent study | Prospective product-relevant experimental design | P01–P08,U26 | $400 costed design, blinded ratings/DAW workflow endpoints or honest technical-only scope, no outcome leakage |
| U29 | subsequent study | Execute and analyze fresh study, deliver MIDI | U28,P09–P10 | All attempts/costs, MIDI/provenance, controls, effects/intervals and limitations; curated set separate |
| U30 | subsequent study | Second manuscript and product evidence update | U29,P11–P12 | Accurate claim grades, useful MIDI delivery, publication review and doc cap retained; no automatic publication |

## 7. Final documentation phase — hard cap of 39 files

Plain Markdown, about 8–12 files (owner decision A); no Sphinx, MyST or Sphinx-Needs and no renderer dependency. The eleven volumes below are a content map, merged into those files. **Maximum 39 tracked files under docs/**, counting every tracked file (Markdown, RST, JSON, config, assets, lockfiles, symlinks, etc.), not merely Markdown. Also impose **maximum 39 active hand-authored documentation files across the repository**, including root README/CLAUDE/CONTRIBUTING and role/steering/guide/manuscript prose outside docs. These two checks are complementary; no hiding moved prose elsewhere. Proposed conservative total budget below counts all docs-tree files plus root-level and other live hand-authored documentation together, so it aims below both maxima. This is the planning interpretation of owner's <40-files goal; if a counting ambiguity arises choose stricter classification or obtain explicit ruling, not a loophole.

Machine-authoritative structured experiment definitions, schemas, tests, data, evidence manifests, generated outputs and required Spec Kit workflow records are not editorial documentation. Spec Kit feature records count (OD-R8-5): they live on feature branches and are deleted before merge, with the ledger citing the commit; main keeps no specs/ folders. Spec Kit templates and skills under .specify/ and .claude/ are tool configuration and do not count (decision B). Markdown under tests/ is deleted or converted to structured data. The ledger JSON is a structured record. Required legal/license notices and tool configuration outside docs are not discretionary prose, but conservatively count root guides and in-tree config. No untracked required docs, submodule workaround, zip of active prose, symlink aliases, generated files committed to dodge count, or hundreds of new split Markdown chapters. Historical content is accessed through old commits and already existing authorized output references, not a new archive directory, project or duplicate records. Generated HTML/PDF/API/catalog/traceability/test summaries are produced on demand in ignored build output or deployment artifacts, not counted as active source files.

Proposed file set (owner decision A; not a mandate to fill):
| File | Count |
|---|---:|
| README (install, first song, export to a DAW) | 1 |
| User guide (Compose, Listen, Explore, Shape, Export; troubleshooting) | 1 |
| Composer handbook (theory, arrangement, presets, examples) | 1 |
| Reference (MGL, CLI, MCP, file formats; generated sections from structured sources) | 1 |
| Architecture and engineering handbook (build, tests, gates, ledger, platforms) | 1–2 |
| Research paper and assertion outline | 2 |
| CLAUDE.md, constitution, CONTRIBUTING, role/steering handbook | 4 |
| LICENSE and third-party notices | 1–2 |
| **Target total** | **12–14 (hard cap 39)** |

Aim for 12–14 files; 39 is the upper limit, not target to fill. Use clear headings, TOCs, stable anchor IDs, cross-links and generated reference sections; avoid giant undifferentiated dumps. A volume may contain coherent sections; split only if count remains below cap and improves navigation. The current master plan, inventories, old steering and one-shots ultimately become canonical handbook/role chapters or are deleted from the active tree, not additional permanent files. Preserve substantive MG-255 discovery guide content, claims/counterevidence, meaningful negative results, history and authorship with compact source references. Original RC1 results remain referenced through existing result locations and Git history. Current internal manuscript can be a chapter or dedicated source within budget; publication manuscript after Round 8 must fit the same active count or replace/merge existing content. Keep final doc count within budget in subsequent study and later work.

| Volume | Canonical scope |
|---|---|
| 01 Project Overview and Governance | Mission, capabilities and limits, principles, constitution view, authority, owner decisions, roadmap, releases, license, documentation governance |
| 02 User Manual | Installation, setup, studio, piano roll, multitrack editing, AI/offline composition, projects, revisions, import/export, playback, troubleshooting, privacy; label implemented/experimental/planned/unavailable |
| 03 Composer and Music Theory Handbook | Harmony, rhythm, counterpoint, voice leading, form, arrangement, orchestration, motifs, dynamics, generators, strategies, cookbook and examples; metrics are computational estimates |
| 04 System Architecture | arc42: goals, constraints, context, strategy, building blocks, runtime, deployment, crosscutting concepts, decisions, quality, risks/debt, glossary; verify against code |
| 05 Technical Reference | MGL, MIDI, CLI, MCP, API, schemas, configuration, generators, metrics, persistence, providers, errors and compatibility |
| 06 Requirements and Specifications | Spec Kit features, requirements, plans, tasks, acceptance, dependencies, amendments, evidence and status |
| 07 Engineering and Contributor Handbook | C++20, CMake, native platforms, testing, gates, ledger, contributor workflows and stable engineering guidance |
| 08 AI and Agent Operations | Roles, provider integration, security, autonomy, canonical prompts and steering |
| 09 Verification and Quality Assurance | CTest, gates, independent oracles, frozen specs, regression, platform parity, security, release readiness; derive status from records |
| 10 Scientific Research and Methods | Questions, theory, prior art, 20 claims/80 reasons where authoritative, methods, experiments, statistics, results, counterarguments and limitations |
| 11 Evidence, Reproducibility and Archives | Original evidence, negative results, historical rounds, review waves, source audits, migration history, reproduction instructions |

Early engineering decoupling: inventory every production/configure/build/test/CI/experiment/governance reader of docs; migrate to typed resources, metadata and explicit manifests. Use C++ extractors/validators where useful, native validation for machine contracts. Documentation-specific optional tools may read docs; normal commands cannot. After stabilization run clean checkout with docs/ absent/renamed (in disposable worktree) and no Python interpreter: configure/build/core/full native tests/gate/experiment dry/mock/replay all work without accessing docs. Plant missing docs input in test to prove detection; trace file accesses and static/dynamic callers, forbid docs dependency for active machine paths. Separate docs CI, generate views from structured sources, deterministic render; doc links/anchors checked there, not in standard build gate. Prose editing/reordering/renaming must not change any product build input or experiment result.

Final acceptance: native count tool reads Git tracked file list safely, classifies all docs/ files and cross-repo active documentation (including case variants, symlinks, generated tracked files and new paths), emits exact path list, counts and exclusion rationale. Fail if either count >=40, unknown classification, duplicate active source or hidden prose archive. Check clean checkout and staged candidate; dirty/untracked required inputs fail. Planted 40th file, moved prose, symlink and generated-file cases must fail. No automatic deletion solely to hit count; review coverage of former useful content via migration catalog. Count check belongs to isolated docs CI or explicit release acceptance, never makes normal product build depend on editorial files. Independent reviewer checks navigation, content accuracy, traceability, historical source retrievability, version labeling, private data and both counts. Document final numbers and path inventory. Publish GitHub Pages/PDF only when separately approved.

Original DM-001–060 and CLEAN items remain as a crosswalk (section 10), with all post-RC1 live-path/byte protection retired, no fixed RC1 paths, no separate archive, and final 39-file acceptance. DM protected-path checks now validate actual source references and private boundaries, not historical current paths; exact-byte checks apply only to original evidence where meaningful, not rewritable prose. DM independent docs CI before final moves; optional rendering does not affect native build. Canonical handbook, steering and role instructions replace scattered copies. No AI-written duplicate status facts; derive actual status from authoritative records.

## 8. Subsequent study planning ledger (separate research activation)

| ID | Work | Acceptance |
|---|---|---|
| P01 | RC1 question and candidate design selection | X05 reviewed after final release; recorded inclusion/rejection and rationale |
| P02 | Literature/closest prior art and alternative explanations | primary sources, critical gaps and bounded claims |
| P03 | Independent metrics and baseline design | construct validity, negative controls, oracle and matched budgets |
| P04 | Prospective sample allocation/power | run-slot vs unit accounting, multiplicity and precision, $400 total budget, actual costs and sample-size rationale justified |
| P05 | New independent inputs and randomization | overlap audit, fresh seeds/workloads, protected future holdout |
| P06 | Protocol and analysis preregistration | complete methods/decision/failure/retry rules, timestamp before outcomes |
| P07 | Release/build/manifest qualification | exact version, clean native dry/mock rehearsal, reproducible artifacts |
| P08 | Independent methods approval and authorization | research/statistical review; owner cost/activation approval |
| P09 | Execute approved new runs | complete attempts, artifacts, versions and deviation records |
| P10 | Analyze and reproduce | all prespecified outcomes, independent replication, effect and uncertainty |
| P11 | Draft second manuscript and evidence package | separate RC1 and new evidence, methods/results/limitations, traceable data |
| P12 | Independent critical review and submission readiness | honest peer-review status, owner release approval, documentation count maintained |

P01–P08 design before outcomes; P09 only after P06–P08. P10–P12 after actual runs. This ledger is not a claim of activation or a fixed quota of successful findings.

## 9. Independent oracles and measurable acceptance

### 9.1 Binding R1–R7 oracle rules (research review incorporated)

R1 separate executable targets mg_oracle_stats/mg_oracle_theory; no product links/includes, not even core/portable_math.h; only standard library, independent test support and third-party math not used by product for same calculation; governance allowlist planted include/link fails. R2 separate method, separate agent session forbidden to read product function; cite primary algorithm. Stats **not** translation of stats.py or src/analysis/experiment_stats*; stats.py only R4 parity reference. Theory may faithfully port independently authored theory_reference.py (MG-728) without reading src/theory; separate methods where applicable. Exact Wilcoxon enumeration/independent recursion, Holm independent sort/step, Hodges-Lehmann sorted Walsh, independent eigenvalue method not product Jacobi; key profile documented alternate method. R3 hand-checked published/worked goldens with SHA-256 and provenance, both product and oracle pass. R4 C++ vs old Python all MG-721 fixtures, theory manifests, D/S/P and goldens; planted wrong product value caught by both. R5 independent critical constants/tables/key profiles/chord vocabularies from sources; disagreement is finding. R6 preregister exact/floating tolerances; same-machine bit equality, cross-runtime pins <=4 ULP or relative 1e-12 for derived values as reproduction rule 2a/C42, identical decisions, log ucrtbase/glibc/runtime versions; never broaden after failure. R7 research spec review before implementation and independent parity/mutation log review before switch/removal. Bootstrap two checks: same exported resample indices exact percentile/cluster, BCa exact or 1e-12; separately seeded generator Monte Carlo tolerance set in advance (e.g., four SE at stated B, approved before run). Do not replace the index-based check with loose Monte Carlo agreement. No product source or constant copying under utility consolidation.

### 9.2 Final gates

| Measure | Acceptance |
|---|---|
| RC1 | actual attempt/valid/failure/MIDI counts, spend/window/freeze accounting, usable MIDI inventory, internal write-up and existing historical sources verified |
| Active freeze rules | first RC1 freeze respected; no recurring date, permanent doc path or MG-769 gate after closeout; recorded versions remain meaningful |
| Documentation count | <=39 docs-tree tracked files AND <=39 active hand-authored documentation files repository-wide; exact lists and planted failure tests |
| Documentation independence | normal configure/build/test/gate and experiment dry/mock/replay pass without docs or Python; no actual doc reads |
| Native code | no active experiment/research Python; only narrow external tool exceptions, tested allowlist |
| Readability | every changed subsystem independent walkthrough; all regex classified, bounded or replaced; comments and straightforward code; no unjustified complexity |
| Behavior | critical product regression and all required assertions preserved; explicit reviewed experiment changes |
| Tests | no critical coverage/mutation regression; each retained assertion traceable; no false pass/skips |
| Performance | >=2x representative median feedback target; measured full gate target and disclosed misses |
| Reliability/security | no unresolved critical failures; sanitizer/platform/negative tests and isolation |
| Science | independent oracle methods, goldens, parity, negative controls; prospective new-study plan before outcomes |
| Musical and DAW utility | U23–U26, real supported DAW imports, critical MIDI and locks, actual usable MIDI starter set, independent scope/claims review; report pilot results and misses |
| Research-to-product | U21/U22, every promoted capability mapped to real evidence and limitations; all-attempt data separate from showcase |
| Final integration | exact candidate full verification; phase 7 complete; independent review and explicit owner merge approval |

## 10. Historical inventory crosswalk — reference only, not active freeze or path requirements

The following original approved tables are preserved for audit and completeness. Their phase numbers, old path/hash checks, old date gates, freeze prerequisites, exact RC1 outcome/entry contracts and historical slot-hour estimates are **not executable instructions**. Sections 1–9 control; the owner correction prohibits new archives. Historical archive/restore wording means verify existing Git/result references then prune/delete active copies. All old run-count and perpetual RC1 freeze language is historical only. The original first freeze and exploratory window still apply before closeout. Apply original technical intent and predecessor dependencies only after reconciliation; map each to retained, superseded, completed, archive, merge, or new scoped contract. R8-33/R8-36 no longer require 42 live entry hashes or unchanged frozen.json; archive originals and test typed conversion or explicitly redesigned methods. R8-52 records parity for retained behavior and intentional changes separately; no forced equivalence for redesigned experiments. W01–17 revised dispositions above; W17 was added after the historical 16-row inventory. All documentation items final phase except prerequisite engineering decoupling. Historical appendix itself will be archived/consolidated during final phase, not kept as an extra file.

### 10.1 Original 35 owner choices (modified by section 1)

| Approval | Direction |
|---|---|
| 1B | Comprehensive architecture, refactoring, testing, build and documentation consolidation |
| 2B | Start isolated engineering after accepted MG-769 freeze while experiments continue |
| 3B | One round8/refactor integration branch with scoped feature branches |
| 4A | Strict behavior preservation except separately approved defect fixes |
| 5B | Experiments priority; separate worktrees, binaries, caches and output roots with resource limits |
| 6B | Measured comprehensive multi-phase backlog; no arbitrary ceiling |
| 7A | Full Spec Kit per distinct migration or behavioral contract; group related mechanical edits |
| 8B | Remove historical round terminology from active implementation paths, symbols, targets and comments; retain historical contracts and traceability |
| 9B | Audit dependencies and reorganize by stable subsystem responsibility |
| 10B | Split large implementation files based on cohesion, complexity, coupling and measured build impact |
| 11B | Canonical resources/ paths; remove active production dependence on historical documentation |
| 12B | Consolidate common JSON, filesystem, hashing, process, schema and errors; preserve oracle independence |
| 13B | Remove verified dead and superseded code with compatibility and regression evidence |
| 14B | Integrate eligible r6/r7 tests in capability-based directories; retain protected originals |
| 15B | Consolidate tests based on requirements, assertions, coverage, runtime and mutation effectiveness |
| 16B | Minimal deterministic C++ fixtures, archive originals, retain all assertions |
| 17B | Keep runners initially; parameterized suites, batching and execution tiers |
| 18B | Native governance validators with shared inventories and cached dependency information |
| 19B | Dependency-aware targeted checks, full integration gates, scheduled extended verification |
| 20B | Baseline line/branch coverage and mutation effectiveness; preserve or improve critical coverage |
| 21B | Target at least 2x faster representative development feedback and substantial full-gate improvements, measured |
| 22B | Profile CMake configure, compile, link and tests; consolidate unnecessary targets/dependencies |
| 23B | Independent C++ statistics oracle, separate algorithms, pinned goldens, parity and mutation proof before eligible Python retirement |
| 24B | Short C++ experiment drivers backed by mg_evidence |
| 25B | Exempt Spec Kit, required Ableton, frozen contracts and isolated Sphinx rendering; convert other active tooling |
| 26B | Separate opt-in C++ research network utility with caps and allowlists |
| 27B | Archive completed one-off studies with original paths, commits and hashes; migrate only active tools |
| 28B | Engineering implements; research independently verifies and authorizes eligible retirement |
| 29B | Paper v1 active stats onto studio stats; parity and disclosure of historical discrepancies |
| 30B | Audit sanitizers, ownership, concurrency, privacy, credentials, crash recovery and dependencies |
| 31B | Formal documentation migration final implementation phase after architecture and tests stabilize |
| 32B | Frozen paths/bytes preserved; eligible history archived; active documentation in approved eleven volumes |
| 33B | Generate catalogs, API, traceability, test summaries and requirements from authoritative structured sources |
| 34B | Canonical engineering handbook, active steering register and role operating contracts |
| 35B | Merge main only after protected evidence window, full verification, independent review and approved integration |

### 10.2 Original expanded 61 packages (historical acceptance wording)

| ID | Phase | Objective | Predecessors | Owner | Acceptance |
|---|---:|---|---|---|---|
| A01 | 0 | Pin live repository, branch, ledger, freeze prerequisites and owner decisions | none | PM | Candidate SHA and state, source register, unresolved decisions, worktree inventory; no activation |
| A02 | 0 | Protected manifest and no-peek boundary | A01 | research + lead | Exact Git blob/SHA-256 for authorized frozen paths, signed disposition; holdout/backup excluded before traversal |
| A03 | 0 | Experiment resource isolation and abort policy | A01 | lead + operator | Separate worktree, binary, cache, temp, ports, credentials and output roots; offline dev; priority and stop drill |
| A04 | 0 | Feature inventory reconciliation and scheduling | A01,A02 | PM | Every source row mapped to active, archive, superseded, done or blocked, no duplicate MG allocations |
| A05 | 1 | Repository census and subsystem map | A02,A03 | architecture | Tracked first-party code/tests/docs/generated/vendor counts and LOC, sizes, generated files separated; no holdout |
| A06 | 1 | Include, link, runtime, resource and test dependency graph | A05 | architecture | Static edges plus glob/runtime discovery; cycles, dynamic callers and unknowns logged |
| A07 | 1 | Baseline reproducible build and test timings | A03,A05 | build | Windows primary and Linux/macOS dev; >=5 warmed samples, >=3 clean samples per case, medians and raw logs |
| A08 | 1 | Coverage, requirement and mutation baseline | A05,A06 | QA | Line/branch counts by subsystem, test assertion/requirement maps and every protected mutation group |
| A09 | 1 | Deterministic behavior and CLI baseline | A02,A05 | QA + research | Pinned D/S/P corpus, output/exit/CLI/schema hashes, test registration metadata and freeze certificate |
| A10 | 1 | Active naming and compatibility inventory | A06,A09 | architecture | All historical round tokens classified: active eligible, compatibility alias, scientific ID, frozen or historical |
| A11 | 1 | Large translation unit and header hotspot profile | A06,A07 | build | Rank LOC, complexity, fan-in/out, include cost, edit frequency, compile trace and measured rebuild contribution |
| A12 | 1 | Inventory review and architecture ADR proposal | A05-A11 | PM + reviewer | Independent baseline approval; no fixed deletion count; graph and ownership signed |
| B01 | 2 | Stable target dependency rules and subsystem seams | A12 | architecture | Layer rules validated; forbidden dependency mutation fails; core Qt-free |
| B02 | 2 | Common JSON and canonical serialization | B01,A09 | core | Existing schema behavior, ordering, formatting and refusal parity; independent oracles excluded |
| B03 | 2 | Filesystem, paths and atomic write utility | B01,A09 | core | CRLF/UTF-8/path, symlink containment, locks, permissions and recovery tests |
| B04 | 2 | Hashing and manifest utilities | B01,A09 | core | Pinned digests, missing/extra/reordered/tampered input refusals |
| B05 | 2 | Subprocess, environment and error handling | B01,A09 | core | argv/exit/stdout/stderr/timeouts and Windows/Linux/macOS behavior preserved |
| B06 | 2 | Schema/validation utility consolidation | B02,B04 | core | Schema versions, validation messages and refusal parity; no oracle code sharing |
| B07 | 2 | Production resource canonical inventory and loader contracts | A06,B03 | architecture + research | Approved resources/ source of truth; all production consumers explicit; immutable docs remain |
| B08 | 2 | Resource migration batches and compatibility mapping | B07 | core | Old/new hashes identical, install/package lookup deterministic, no production load from eligible historical prose |
| B09 | 2 | Capability-oriented product source restructuring | B01,A11 | architecture | Per-subsystem Spec Kit slices; move-only commits separated from logic edits; ABI/API/CLI parity |
| B10 | 2 | Split hotspot translation units | B09,A11 | architecture + build | Cohesive ownership, measured include/rebuild benefit; no arbitrary line cap |
| B11 | 2 | Active round naming migration | A10,B09 | architecture | Rename paths, symbols, targets, labels/comments only where eligible; historic IDs/aliases remain resolvable |
| B12 | 2 | Dead code and deprecated path retirement | B09,B11 | QA | Reachability/callers/exports/fixtures and negative checks, compatibility disposition per deletion |
| B13 | 2 | Product architecture gate | B02-B12 | lead + reviewer | No unauthorized behavior or frozen diff; full branch verification and dependency audit |
| C01 | 3 | Capability test taxonomy and CTest metadata mapping | A08,B01 | QA | All current tests classified; stable old-to-new test map and exact protected exceptions |
| C02 | 3 | Move eligible tests/r6 into capability directories | C01,B13 | QA | Every test registered and mapped; old contract name alias as needed; frozen originals unchanged |
| C03 | 3 | Move eligible tests/r7 into capability directories | C01,B13 | QA | Same conditions as C02; no protected relocation |
| C04 | 3 | Requirement/assertion-aware duplicate analysis | A08,C01 | QA | Cluster equivalent assertions, unique scenarios, execution costs; independently approve each deletion |
| C05 | 3 | Parameterized suites and table-driven tests | C04 | QA | Per-case diagnostics and stable identities; mutation map preserves every case |
| C06 | 3 | Shared deterministic fixture builders | C04,B03 | QA | Small explicit generated data, independent expected results, byte-stable seeds |
| C07 | 3 | Recorded fixture archive and shrink | C06,W16 | QA + research | Archive originals+manifest+SHA at immutable location; cite equivalence report; every mutation group still has a case |
| C08 | 3 | Runner batching and process overhead | C05,A07 | build + QA | Existing runner contracts preserved; compare per-case verdicts and test isolation |
| C09 | 3 | Native governance validator inventory/cache | B02-B06,A06 | governance | One scan per invocation; cache keyed on content+schema+tool+config, stale/tampered cache tests |
| C10 | 3 | Governance/documentation check consolidation | C09 | governance | Same failures for planted defects, no duplicate normative rule; independent validation preserved |
| C11 | 3 | Dependency-aware test selection and fail-closed fallback | A06,C01,C09 | QA + CI | Planted affected tests always selected; unknown graph changes force full suite |
| C12 | 3 | Fast/component/full/extended test tiers | C08,C11 | QA + CI | Local targeted speed; full gates mandatory; scheduled sanitizers/mutation and platform matrix |
| C13 | 3 | Coverage and mutation regression gate | C02-C12,A08 | independent QA | All critical assertions and mutation groups preserved; line/branch nonregression or approved equivalence mapping |
| D01 | 4 | CMake target and configuration consolidation | A07,B13,C13 | build | No unnecessary duplication; preserve compiler flags and isolation; clean configure parity |
| D02 | 4 | Compile and include optimization | A11,D01 | build | Measured header reductions; optional PCH/unity only if deterministic and no hidden include defects |
| D03 | 4 | Link and incremental rebuild improvements | D01,D02 | build | Target graph and binary contracts preserved; no optimization/FP drift |
| D04 | 4 | Test scheduling/resource bottleneck fixes | C12,D01 | build | Stable isolation and no retries-as-pass; record per-test p50/p95 and wall time |
| D05 | 4 | Cross-platform CI and cache policy | D01-D04 | CI | Windows MSVC, Linux GCC/Clang, macOS AppleClang; per-toolchain keys, no experiment cache |
| D06 | 4 | Representative development feedback benchmark | D05,A07 | independent QA | Median candidate <=50% baseline for locked representative workflow; disclose every regression |
| D07 | 4 | Full-gate benchmark and optimization review | D06,C13 | lead | Target >=25% full-gate wall reduction as proposed working threshold, ratify with baseline; no fewer checks by fiat |
| E01 | 5 | Inventory active Python and approved exemptions | A04,A12 | engineering + research | Classify every tracked script; active callers identified; no broad exemption |
| E02 | 5 | One-off archive catalog and reproducibility | E01 | research | Original path, commit, SHA-256, report, reason and restore instructions; active use blocked from retirement |
| E03 | 5 | Oracle independence audit and review boundary | E01 | research | Separate agent contexts, R1-R7 and planted violations; no product headers/constants |
| E04 | 5 | Non-oracle parity and retirement protocol | E01,A09 | research + QA | D/S/P comparisons; all outputs and mutations; research owns its retirement commits |
| E05 | 5 | Post-port closure and native-only development gate | R8-52,R8-53,R8-54,E02 | lead | No active non-exempt Python; optional Sphinx separate; no false pass on old frozen reproduction |
| F01 | 6 | Security threat model and dependency/license inventory | A06,B13 | security | Trust boundaries, credential flows, dependency versions, license/known risks and owners |
| F02 | 6 | Memory ownership and sanitizer campaign | F01,C13 | security + QA | ASan/UBSan on supported toolchains; leak/lifetime checks; findings classified and no critical unresolved |
| F03 | 6 | Concurrency and cancellation audit | F01 | security + QA | Thread/resource ownership, races, deadlocks, cancellation and timeouts; TSan where supported |
| F04 | 6 | Privacy/credential and network refusal tests | F01,R8-30 | security | Redaction and secret handling, no plaintext fallback, offline default, caps/allowlists, no live tests |
| F05 | 6 | Crash recovery, filesystem and transactional fault injection | F01,B03 | QA | Kill/restart, disk full, malformed data, interrupted saves, cleanup, no silent loss |
| F06 | 6 | Independent behavior and scientific contract re-verification | B13,C13,D07,E05,F02-F05 | research + QA | Frozen path/hash diff zero, every critical mutation and reproducibility contract retained |
| F07 | 6 | Engineering stabilization checkpoint | F06 | PM + lead | Full branch gate and platform CI, outstanding separately approved defects resolved or disclosed; architecture/test freeze before docs |
| G01 | 7 | Documentation activation and historical source catalog | F07 | documentation + research | DM baseline and CLEAN dispositions accepted; protected records read-only |
| G02 | 7 | Final documentation crosswalk and stale caller migration | DM-054,R8-55 | documentation + lead | No stale active paths; historical aliases and frozen citations retained; source-of-truth ownership |
| G03 | 7 | Documentation final independent acceptance | DM-060,G02 | independent reviewer | Eleven volumes, full provenance, deterministic staging, publication privacy and all integrity checks |
| G04 | 7 | Final integration readiness certificate | G03 | PM + research + lead | Window closed, runs recorded, evidence reconciled, current main diff reviewed, fresh full verification; explicit owner merge approval |

### 10.3 Original 55 Python/native migration rows

| Source ID | Original proposed feature (subject to overrides above) | Historical h | Predecessors |
|---|---|---:|---|
| R8-01 | Four-digit MG ids in mg_ledger and mg_repo_check (`MG-\d{3,4}`), id-map and validator cases, Round 8 bootstrap (`mg_ledger extend --round 8`) | 2.5 | MG-993 |
| R8-02 | Oracle target skeleton under tests/oracles/stats: allow-list (R1) with a planted product include that must fail, golden table with sources and sha256 (R3), canonical JSON output, Linux build. Research review 2026-12-07 (6fb973372): not translated from `stats.py` or `src/analysis/experiment_stats*`; `stats.py` is only the R4 parity reference | 2.5 | R8-01, MG-905, MG-965, MG-966 |
| R8-03 | Paired methods: exact Wilcoxon by full enumeration, sign, permutation with a separately seeded reference generator, Hodges-Lehmann from sorted Walsh averages, TOST, MDE (R2 separate algorithms) | 3.0 | R8-02 |
| R8-04 | Proportions and adjustment: Wilson, Clopper-Pearson by beta-quantile bisection, exact binomial, McNemar, Fisher by enumeration, Newcombe, rule of three; Holm by sort-and-step and BH, written separately | 2.5 | R8-02 |
| R8-05 | Association: Spearman and Kendall by pair counting, ICC(1) from ANOVA sums, AUC and Cliff's delta by pair counting, kappa, cluster mean t, eigenvalues by a different method than the product's Jacobi | 3.0 | R8-02 |
| R8-06 | Bootstrap (percentile, cluster, BCa) with stated tolerances, power simulation and multiverse summary. Research review 2026-12-07 (6fb973372), two checks: (a) exact recompute of each percentile, cluster and BCa interval from the resample indices the product exports as a test fixture (exact, or 1e-12 for BCa); (b) with the oracle's own generator, agreement within a Monte Carlo tolerance stated in advance (for example 4 standard errors at a stated B). Check (b) alone would miss an off-by-one in the quantile position | 3.0 | R8-03, R8-04 |
| R8-07 | R4 parity switch: C++ oracle equals stats.py on every MG-721 fixture, D/S/P case and golden, under reproduction-rules 2a / C42 (same-machine bit equality; at most 4 ULP or relative 1e-12 against pins from another C runtime; identical decisions; runtime version in the log; research review 2026-12-07 (6fb973372)); mutation log; `governance.r6_stats_parity` rebased on the C++ oracle; delete stats.py, tests/r6/stats/*.py, tests/r6/runner/test_stats_parity.py and tests/r6/stats/r7/make_pins.py (Q1) | 2.5 | R8-03..R8-06, research R7 review |
| R8-08 | Oracle executable skeleton under tests/oracles/theory: allow-list, hand-labelled goldens with sha256, key profiles typed in from the published tables (R5), definitions versions 1-3. Research review 2026-12-07 (6fb973372): may be a faithful port of `theory_reference.py` (written independently of `src/theory`, MG-728) by a session that does not read `src/theory`; no rewrite from scratch without need | 2.5 | R8-01, MG-924, MG-928, MG-937 |
| R8-09 | Voice-leading definitions: parallels, hidden outer voices, crossing, spacing, tendency tones | 3.0 | R8-08 |
| R8-10 | Cadence classes and the reference key finder (a documented profile method different from src/theory, R2) | 3.0 | R8-08 |
| R8-11 | R4 parity against theory_reference.py on every committed theory fixture manifest and the goldens; E51 and E52 call the oracle executable; delete theory_reference.py and test_theory_reference.py; `governance.r7_generator_independence` extended to the oracle | 2.5 | R8-09, R8-10, MG-940, MG-962 |
| R8-12 | Entry-driver API in mg_evidence: `run --entry Exx` dispatch to C++ drivers, the context (studio call with row O10 recording, write, outcome rules, the paired/one-sample/proportion helpers), per-step recording for looping entries, path-map row format | 3.0 | MG-963, MG-964, MG-965, MG-975 |
| R8-13 | Drivers E02, E06, E17, E29, E59 (pinned E17 and E59 behaviours; E06, E17 and E29 keep their per-step loops) | 3.0 | R8-12, MG-930..MG-934 |
| R8-14 | Drivers E43, E63, E57, E52, E31 (pinned E43 behaviour; E52 calls the theory oracle once R8-11 lands, theory_reference.py as a subprocess before) | 3.0 | R8-12, MG-935..MG-937 |
| R8-15 | Drivers E03, E64, E01, E07, E44 (pinned E44 behaviour) | 3.0 | R8-12, MG-938, MG-939 |
| R8-16 | Drivers E51, E42, E47, E48, E49 | 3.0 | R8-12, R8-11, MG-940, MG-941 |
| R8-17 | Drivers E39, E50, E56, E58, E04, E32 (pinned E39 raw-table sha) | 3.0 | R8-12, MG-942..MG-944 |
| R8-18 | Drivers E05, E08, E09, E11, E10 (E08 keeps its kill-and-recover loop) | 2.5 | R8-12, MG-945, MG-946 |
| R8-19 | Drivers E13, E60, E14, E15, E26 | 2.5 | R8-12, MG-947, MG-948 |
| R8-20 | Drivers E34, E35, E36, E41, E46, E65 | 3.0 | R8-12, MG-949 |
| R8-21 | Delete run_experiment.py, studio.py (with the generated api client and its generator), evidence.py and the validity, corpus and freeze remnants; r6-* skills and runbooks call mg_evidence directly; row O9 contracts against the executables; scripts/experiments removed as a folder | 3.0 | R8-13..R8-20, MG-961 |
| R8-22 | Residual per-entry tests I (entries of MG-976 and MG-977, 12 files) to C++ unit tests of the drivers' public functions, hand-written expected values | 3.0 | R8-13, R8-14, R8-15, MG-976, MG-977 |
| R8-23 | Residual per-entry tests II (entries of MG-978 and MG-979, 12 files) | 3.0 | R8-15, R8-16, R8-17, MG-978, MG-979 |
| R8-24 | Residual per-entry tests III (entries of MG-980..MG-982, 17 files, several with no call sites) | 3.0 | R8-17..R8-20, MG-980..MG-982 |
| R8-25 | Fixture analyses e81-e87 and e90-e97 to C++ test-only drivers; tests/r6/r7 (helpers, recording step, planted_e93) re-expressed against mg_evidence or deleted with their subject; tests/r6 removed as a Python tree | 2.5 | R8-21, MG-971, MG-972 |
| R8-26 | `mg_paper` skeleton (tools/paper, mg_core only, no Qt, no network) and `mg_paper citations check` replacing citations.py and test_citations.py (same CTest name) | 3.0 | R8-01, MG-906, MG-973 |
| R8-27 | `mg_paper sources build` replacing build_sources.py (flat docs/lab/pdf rule kept: refuses a nested folder) | 3.0 | R8-26 |
| R8-28 | `mg_paper integrate` replacing integrate.py and test_integrate_redteam.py | 3.0 | R8-26 |
| R8-29 | `mg_paper reread-audit` replacing reread_audit.py; peer-review/decisions.py becomes a JSON table | 2.5 | R8-26 |
| R8-30 | `mg_paper_net` skeleton on the Qt Network HTTPS stack: offline unless `--network`, host allowlist (OpenAlex, Crossref, arXiv; Semantic Scholar stays blocked), key read from file and sent only as a bearer header, metering and caps, redacted logs, recorded-response test fixtures | 3.0 | R8-26 |
| R8-31 | `mg_paper_net openalex` replacing oa.py (passes, logs and caps) | 3.0 | R8-30 |
| R8-32 | `mg_paper_net downloads` and `citation-health` replacing downloads.py and citation_health.py | 3.0 | R8-30, R8-27 |
| R8-33 | `mg_lab` skeleton (tools/lab, mg_core only); r6_themes and r6_experiments data to JSON with a byte-identical render check. Research review 2026-12-07 (6fb973372): the 42 entry texts move byte for byte; acceptance includes "`freeze --check` gives the same 42 entry hashes"; experiments-r6.md and frozen.json stay unchanged | 3.0 | R8-01 |
| R8-34 | r6_features and blocks a0-a5 data to JSON | 3.0 | R8-33 |
| R8-35 | blocks a6-a13 data to JSON | 3.0 | R8-33 |
| R8-36 | `mg_lab proposal render` replacing build_proposal.py; regenerated docs/lab/round6 artefacts byte-identical; `freeze --check` gives the same 42 entry hashes and experiments-r6.md and frozen.json are unchanged (research review 2026-12-07 (6fb973372)) | 3.0 | R8-34, R8-35 |
| R8-37 | `mg_lab proposal validate` replacing validate_round6.py (same findings on planted defects) | 3.0 | R8-36 |
| R8-38 | `mg_lab power-recheck` over `studio stats power` replacing power_recheck.py | 2.5 | R8-33, MG-903 |
| R8-39 | `mg_lab friction mine` and `check` replacing rp167_mine.py and rp167_check.py | 3.0 | R8-33 |
| R8-40 | `mg_lab gate-profile` and `golden-churn` replacing rp166_gate_profile.py and rp170_golden_churn.py | 3.0 | R8-33 |
| R8-41 | `mg_lab cli-probe` replacing rp169_probe.py and rp169_report.py | 2.5 | R8-33 |
| R8-42 | `mg_lab trace` replacing rp173_trace.py | 2.5 | R8-33 |
| R8-43 | rp172 hygiene probe and report ported; rp172_run and rp172_trace retired (their subjects are gone); rp174 layout and replay ported, rp174_validate retired after parity with helpers/source_register.h; check_opportunities ported | 3.0 | R8-33 |
| R8-44 | paper/exp common, briefs and stats over `studio stats`, parity on the v1 inputs with differences reported as findings | 2.5 | R8-33, MG-899..MG-905 |
| R8-45 | X1 and X2 (x12_run, x12_analyze); tests/cmake/x1_census.cmake calls the C++ command | 3.0 | R8-44 |
| R8-46 | X3 and X4 (x3_run, x4_run) | 3.0 | R8-44 |
| R8-47 | X5-X7 and the X8 run (x567_run, x8_run) | 3.0 | R8-44 |
| R8-48 | X8 analysis and the four post hoc scripts | 3.0 | R8-47 |
| R8-49 | cookbook (sweep, score, listening pairs) and params (sweep, refine, tables) | 3.0 | R8-33, MG-917..MG-919 |
| R8-50 | songs and songs2 builders and helpers; keep_songs.py becomes `mg_evidence keep-songs` with the runner's index columns | 3.0 | R8-33, R8-12 |
| R8-51 | ep-pilot and mg621-sentence; p1/extract.py replaced by the existing `midigenesis_ws` export path | 3.0 | R8-33, MG-913 |
| R8-52 | Round 8 equivalence report (per group: inputs, compared files, verdicts, R4 and mutation logs) and the path-map rows, committed before the last removals | 2.0 | all R8 port features |
| R8-53 | `governance.r6_no_python_tooling` allow-list shrinks to `.specify/` plus the approved exemptions (Q5, Q6); planted violation; stale-entry check | 2.0 | R8-52 |
| R8-54 | CMake, CTest presets and CI (windows-ci and the Linux job) no longer need a Python interpreter to build or test | 2.5 | R8-53, MG-992, MG-993 |
| R8-55 | Docs: README, docs/guides, scripts/README removed, runbooks and the CLAUDE.md engineering-section wording proposal (the research section is research's) | 2.0 | R8-53 |

### 10.4 Original 16 sweep items

| Sweep # | Item | Source / ruling | Done when / prerequisites |
|---|---|---|---|
| 1 | `real_validation fullsong` honours `--dry-run yes` (today it ignores the flag and sends real requests) | X38 accidental partial MG-375 run, deviations.md item 25 | a dry run sends nothing and prints a worst-case preflight like bench and production; a test proves zero transport attempts |
| 2 | research.r7_runner_slim flake | gate GD (passed only on the rerun) | isolation, RUN_SERIAL or timeout fix; out of the known-flaky list |
| 3 | `mg_oracle_*` targets get the shared warning flags (`mg_add_oracle_target` never calls `mg_apply_flags`) | C4505 chore hand-back | oracle targets build clean with /W4 /w14505 /w15245 and GCC/Clang -Wall |
| 4 | MG-962 open items D16 and D18 | MG-962 merge 548367eec | both closed or given a reasoned disposition |
| 5 | research.r6_pin_manifest runtime on 3-core macOS runners (600 s timeout hit) | macos-ci 48132869664 | only if the freeze fix round did not already settle it |
| 10 | linux-ci information-only "runner vs pin set" record step (as macos-ci has), so a new ubuntu-latest glibc shows up before tests fail | Linux-failures hand-back 2026-12-08 (glibc-2.43 set) | linux-ci prints the runner glibc and whether a matching pin set exists, without failing |

| Sweep # | Item | Needs |
|---|---|---|
| 6 | MG-965 follow-up: T007-T009 and T013 and T018 (remove freeze.py, validity.py, run_experiment.py, studio.py residuals) | amendments 001-003; T009 not applicable before MG-769 (owner option A, amendment 002), T018 narrowing of the studio.py and run_experiment.py residuals (amendment 003) |
| 7 | MG-642 album-bible (AB) stage output limit 4096 is too small for the current model (X38 regen: response.truncated, stop_reason max_tokens, AB held) | research and owner ruling: it changes the stage table of a recorded experiment |
| 8 | MG-896 | the run results |
| 9 | Round 8, all remaining Python to C++ (about 45-55 features) | design after the runs of record; research's oracle-independence note |
| 11 | macOS branch retirement (owner-confirmed 2026-12-08 17:20 EST, "confirmed", relayed by the PM; the plan only, not the deletion): the Mac session (6ad5f17e6, 2026-12-08 17:19) says platform/macos-arm64 is never merged into main (its history holds the old C55 merge cc1501292 with the licence texts the owner's term scan forbids; about 300 commits already cherry-picked). After the runs: the Mac confirms nothing unpicked is left; the lead takes docs/lab/macos.md as a docs-only commit; a new branch is cut from main (suggested platform/macos-arm64-r8) with a macos-ci on.push.branches edit for the lead to pick; deleting the old branch needs the owner's confirmation | runs only after the runs of record; platform/macos-arm64 is never merged; deleting the old remote branch needs a separate owner confirmation at that time; until then cherry-picks only |
| 12 | mg_evidence entry analyze: refuse a recorded call whose config or program differs from the plan (MG-976 amendment 002: no mutation case for the E43/E17 calls groups because the check does not exist) | new MG id under tools/; mutation case for the calls groups |
| 13 | E31 B = C: decide with research whether B = C should give a not_estimable B-C secondary (the merged MG-937 contract gives an ordinary row, b_c_by_construction true; MG-977 evidence/equivalence-notes.md) | research ruling, then a new MG id if the contract changes |
| 14 | E42 registered-mode pair-fields refusal (parked in MG-978 amendment 002) | new MG id under tools/ |
| 15 | Windows redaction of very long text: the MSVC regex has no size bound, so redacting text over about 1 MB takes minutes (redaction_long_input_check case 4 passed 600 s on windows-ci); bound or withhold, with a measured limit | product change in src/ai/privacy.cpp with its own MG id |
| 16 | Shrink the MG-976..982 recorded test fixtures (owner 2026-12-09 "approve all recommended"): replace the tests/r6/eNN/recorded.tar.gz recordings of full old-harness runs (about 77 MB before the pre-gate tar.gz repack) with small cases generated in C++ at test time, then retire the archives | research conditions (2026-12-09, via the PM): (1) before removing anything, archive the tar.gz files with their manifests and sha256s at a fixed place (the private MidiGenesis-out repo, or a named commit) and cite it in the round-7 equivalence report; (2) the small cases keep every assertion, so each mutation-map group still has a case. With both, no old-versus-new re-proof is needed |

### 10.5 Original cleanup crosswalk

| CLEAN key | Phase 7 disposition |
|---|---|
| 01–04 | Existing paper reader guide, lab navigation/MG-255 unchanged, provenance and review history already added; refresh links/status only after reconciliation |
| 05 | One canonical engineering handbook and generated round/feature navigation; no competing ledger |
| 06–07 | Reuse lab-inventory.csv and path-map.md, refresh static+dynamic dependencies and protection classification; phase 1 engineering graph feeds phase 7 |
| 08 | Thirteen derived views reproduced with line-ending/date/cache-path differences; retain tracked views until consumer proof and approved deterministic regeneration |
| 09 | Prior quick privacy/license checks not blanket release certification; per-source license, citations, restricted visibility and publication scan |
| 10 | Concise manuscript/supplement proposal only after results/Paper v2 and research authorization; not rewrite of original |
| 11 | Archive eligible history in place or authorized moves, exact source references; frozen records never move |
| 12 | Governance, link, schema, reproducibility, independent research equivalence and rollback |

Existing 2026-12-07 path migration: paper/lit → paper/evidence/literature; peer-review → archive/review-wave1; review2 → archive/review-wave2; audit → archive/reread-audit. Reconcile C39/mg_ledger repath and actual HEAD, no repeat move. Prior path issue dropped source discovery 697→17, then restored 697; test dynamic globs/load order, not just textual links. 1,255 unreferenced-by-token files not necessarily unused, generic per-feature stubs and empty negative results not duplicates. Preserve root notes where ordered, decision-rules.md unedited, paper/v2 pre-run records, all original review waves and manuscript citations. Source register count must match actual accepted baseline; no target 697 if legitimately changed before migration. Private MG-doc stays private; public views never contain holdout, PDFs/full text, secrets, private transcript or unauthorized material.

Native registry classifies protected, active normative, generated, historical, restricted and eligible prose with owner, path, commit/blob/hash and render policy; dependency graph includes links, literal/constructed paths, globs, manifests, source registrations, workflows, ledger, agent prompts and historical citations; unknowns block moves. Stable Needs IDs for MG/RP requirements/test/evidence/decisions/claims, exact provenance and relationships; extract Spec Kit specs/plans/tasks/amendments/contracts and actual gate status, not checkboxes. Reuse source adapters and canonical serialization, stable sorting and controlled timestamps; compare canonical model across platforms. Staging under isolated build/documentation; read-only sources; bounded parser/directives, symlink/path traversal protection. Generate catalogs/API/traceability/test summaries/requirements on demand and CI. Sphinx html/PDF versioned with source SHA, fonts/lock config, reproducibility scope (if PDF bytes not reproducible, state content/metadata contract). External links separated from deterministic offline render. Editorial rewrite removes duplicate filler, not requirements, negative results, warnings or limitations; independently compare source and code. Canonical active steering and role operating contracts, archive obsolete prompts with provenance; future Spec Kit documentation acceptance via approved workflow.

### 10.6 Original 60 documentation modernization rows

| ID | Work | Dependencies |
|---|---|---|
| DM-001 | Pin baseline | none |
| DM-002 | Reconcile decisions | 001 |
| DM-003 | Identify role ownership | 002 |
| DM-004 | Reconcile cleanup catalog | 001 |
| DM-005 | Protected boundaries | 003–004 |
| DM-006 | Documentation registry | 005 |
| DM-007 | Preservation schema | 005 |
| DM-008 | Migration catalog | 006–007 |
| DM-009 | Publication schema | 006 |
| DM-010 | Archive/rollback policy | 007–008 |
| DM-011 | Native target | 006 |
| DM-012 | Git-tree inventory | 011 |
| DM-013 | Classification | 012 |
| DM-014 | Protected-path validation | 007,012 |
| DM-015 | Exact-byte verification | 014 |
| DM-016 | Markdown links | 012 |
| DM-017 | Source references | 012 |
| DM-018 | Glob dependencies | 017 |
| DM-019 | Manifest dependencies | 012 |
| DM-020 | Unified graph | 016–019 |
| DM-021 | Spec discovery | 012 |
| DM-022 | Requirement extraction | 021 |
| DM-023 | Acceptance extraction | 021 |
| DM-024 | Plan/task extraction | 021 |
| DM-025 | Amendments | 024 |
| DM-026 | Ledger adapter | 021 |
| DM-027 | Gate adapter | 026 |
| DM-028 | Research adapter | 019 |
| DM-029 | Traceability graph | 022–028 |
| DM-030 | Deterministic serialization | 029 |
| DM-031 | Sphinx configuration | 030 |
| DM-032 | MyST conventions | 031 |
| DM-033 | Needs model | 029,031 |
| DM-034 | Read-only staging | 015,031 |
| DM-035 | Stable anchors | 033–034 |
| DM-036 | Library index | 035 |
| DM-037 | Governance volume | 036 |
| DM-038 | User manual | 036 |
| DM-039 | Composer handbook | 036 |
| DM-040 | Architecture volume | 036 |
| DM-041 | Technical reference | 036 |
| DM-042 | Requirements volume | 033,036 |
| DM-043 | Engineering handbook | 036 |
| DM-044 | Agent operations | 036 |
| DM-045 | Verification volume | 027,036 |
| DM-046 | Scientific volume | 028,036 |
| DM-047 | Evidence archive | 028,036 |
| DM-048 | Steering register | 037,044 |
| DM-049 | Role prompt composition | 048 |
| DM-050 | Editorial provenance checks | 037–049 |
| DM-051 | Migration planner | 020,050 |
| DM-052 | Migration validator | 051 |
| DM-053 | Rollback test | 052 |
| DM-054 | Approved migrations | 053,055, authorization |
| DM-055 | Independent CI | 030–036 |
| DM-056 | Publication security | 009,055 |
| DM-057 | HTML publishing | 056,060, authorization |
| DM-058 | PDF publishing | 056,060, authorization |
| DM-059 | Future Spec Kit workflow | 042,055, authorization |
| DM-060 | Independent final audit | 054–056,059; validate unpublished HTML/PDF candidates |

## 11. PM operating model

PM is single scheduler and authority reconciler; engineering lead owns integration, architecture/QA/build/security agents implement scoped features, research lead owns RC1 interpretation and future protocol, independent oracles/reviewers have separate author context, documentation lead owns final 39-file library. Operator owns active run resources. Explicit allowed paths, one writer, exact commit IDs, build token and isolated worktrees. On context reset, reread current Git, ledger, owner decisions and outstanding blockers. Never infer passed status. Report actual state, metrics, blockers, next eligible feature and rollback. No silent scope changes, publication, budget increase, or direct main implementation. Retain data integrity even when live paths are free.

## 12. Single Claude Desktop PM orchestration one-shot — copy from here to end

```text
You are the MidiGenesis PM in Claude Desktop Code. Read the current Round 8 master plan in full, current main, actual owner decisions and revert history (20f8b943 / 47f7c4d6), CLAUDE.md, constitution, ledger, steering, inventory, sweep, clean.md, documentation modernization, oracle-independence and inventory-review. Pin exact commits, verify integrations, installed Spec Kit skills and worktrees. The owner's 2026-12-09 rulings in §1.2 (12:05, 12:19 and review decisions A-H) govern; the revert removed only the lead's write-up. Live authority for spending, deletion and execution remains with the PM and operator. Review this reconciled plan and report contradictions before executing anything; do not treat approval of review as authorization to implement. Planning assumptions are $1,000 RC1 exploratory budget (first freeze before Dec 13), $400 subsequent publication research budget, not run counts; no new archives, prune/delete/rewrite after closeout, history in ordinary Git; 39 total documentation files maximum including assertion outline, manuscript and Spec Kit records on main (aim 12–14 plain Markdown files); about 45 consolidated Spec Kit features; the five core product capabilities in §6.3. Do not modify main, in-flight inputs or spend without live authorization.

North star: help a musician create inspiring, editable, DAW-ready MIDI and enjoy shaping it into their music. Not more tests or features for their own sake. RC1 must produce actual useful music where appropriate, as well as evidence and failures. Under the accepted first freeze and authorized window record actual attempts, spend, MIDI, version, prompts/arms, valid/fail/skip, cost and missingness; research reviews actual MIDI and DAW use informally, flags musical and technical defects, separates all-attempt evidence from curated outputs, writes the internal exploratory paper and research-to-product backlog. Do not claim listening study or musical superiority without real evidence. Retain accurate historical data via ordinary Git/existing authorized result references, no new archives. Research/PM close out before full engineering. After RC1 no permanent freeze or document path restrictions; amend active contracts and ledger explicitly, never falsely mark obsolete gates passed.

Reconcile original A–G, 55 migration, current 17 sweep (original 16 plus W17), 60 DM rows and U01–U30. Read section 2.0 and the latest research baseline-readiness note: lighter check, exact candidate gate, three green CIs, note, PM GO, first freeze; holdout sealed and MG-776 entries skipped. Keep existing operator safeguards and environment check. No engineering before paid window closes and recorded exploratory runs accounted for. Recheck current ledger and all caps, no duplicate repack or claimed test pass. Feature branches from round8/refactor, separate worktrees, outputs, caches, tokens, credentials and resource caps; normal merges only. Allocate verified MG IDs, full installed Spec Kit per contract; audit existing functionality before proposing duplicates. Measure source/test ratios, dependency and regex hotspots, coverage, mutations, baseline build and user workflow timing. Refactor to beginner-readable native C++ with descriptive names, explicit types, purposeful comments, straightforward bounded parsing instead of opaque regex, stable subsystem boundaries, no round terminology. Move executable data and design tokens/icons out of docs; replace Markdown registrations and Python emulation with typed experiment definitions, simple native drivers, deterministic recording and explicit modes. Preserve product functionality; new musical behavior has distinct spec/approval and regression evidence. R1–R7 independent oracles, distinct stats algorithms, goldens, parity and mutation checks; no silent changes. C++ active tooling; only Spec Kit/Ableton/isolated Sphinx exceptions; no Python or docs in normal build/test/gate/experiment. Offline first, opt-in network caps and allowlists, no spending expansion.

Prioritize U packages: inspect existing Studio, MGL, workspace, strategies, metrics and export. Design a simple Compose–Listen–Explore–Shape–Export journey for novice and professional. Quick offline inspiration, develop imported MIDI, protect motif/chords/sections with locks, diverse alternatives and audition/diff/undo, role-aware arrangement, phrase transitions, groove/expression and actionable quality inspector. Do not introduce a competing DAW, duplicate existing controls, opaque score or automatic overwrites. Test actual note content, not metadata. Export SMF1 multitrack, named aligned tracks and optional section clips, tempo/meter and documented host limitations, project/seed manifest and optional legally usable preview. Independently validate MIDI and test real licensed/available DAWs (Ableton, FL Studio, REAPER, Logic where available); untested host/version explicitly unverified. Keep user choice and privacy. Evaluate technical validity, intent fidelity, musical diagnostics, real listening and real producer task utility separately. Curate representative useful MIDI outputs as a separate showcase, never substitute curated wins for all-attempt research. Use prior art linked in 4.5 as research starting points, verify full methods; no claim of novelty without review. Require independent U23–U26 product qualification with actual MIDI, user task evidence where feasible, compatibility matrix and limitations; don't fabricate human feedback.

Consolidate tests into capability homes, minimal deterministic native fixtures, independent assertions and mutation coverage, remove old duplicates only after mapping and existing-history verification. Dependency-aware targeted and mandatory full gates, no retries-as-pass. Benchmark 2x feedback and full gate, no check weakening. Security/sanitizers, concurrency, bounded redaction, recovery, privacy, platform parity and beginner-readable walkthrough. Certify F07 including product quality before final documentation; if engineering changes reopen F07.

Final engineering phase: rewrite and prune documentation to fewer than 40 total files, including assertion outline and manuscript, eleven cohesive volumes, Sphinx/MyST/Needs, arc42/ADRs/Diataxis, canonical handbook/steering/roles; no archive tree or duplicate old docs, generated views untracked. Machine records not disguised prose, audit exact counts and no loopholes. Task-first quick start, first sound, loops, arrangement, lock/variation, DAW import/export and troubleshooting, examples with actual tested MIDI, evidence-backed claims and limits. Verify clean normal build/full native tests/gate/experiment with docs absent and Python unavailable; optional docs renderer/validation separate. Count both docs-tree and live documentation across repo, planted 40th file fails. No extra docs to support research unless within cap. Final G04 exact candidate with independent review and owner merge approval; no main implementation.

After qualified engineering/docs and approved integration, research selects new study questions from RC1 discoveries, not favorable outcomes. Within $400 total budget, estimate actual request and participant costs, prospectively justify sample/units/power/precision, controls/paired designs, fresh data, blinded listening/producer task metrics if feasible, preregister before results, independent methods review, explicit activation/cost approval. Technical evidence alone cannot establish good music. If human evaluation underpowered/unavailable narrow claims and disclose; never simulate listeners as real. All attempts including failures/nulls, MIDI and provenance, actual costs, uncertainty, effect sizes, independent reproduction, curated output distinct from evidence. Write second manuscript with clear scope and limitations, actual user value, reproducible artifacts, no publication without owner approval. Retain cap. At each feature handback record exact SHA, commands/logs/hashes, acceptance, differences, coverage/mutation, timings, independent reviewer and rollback; after reset reread ledger/Git and reconcile. No fake pass or unapproved work. Report blockers and next eligible work.
```
