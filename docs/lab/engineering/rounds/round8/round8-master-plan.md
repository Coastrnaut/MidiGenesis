# MidiGenesis Round 8 — master engineering and two-stage research plan

> **Owner correction, 2026-12-09 about 12:05 EST (direct, in the PM session, relayed verbatim by the PM; this block governs wherever the text below differs):**
> "its not 1000 runs and 400 runs, its 1000$ and 400$, i wanted the plan to be to turn the current freeze and experiments into an exploratory run that we still execture before dec 13, then we plan a total reegineering effort that allows full documenation cleanup for a new peer reviewed experiment for 400$ budget after the first freeze and $1000 budget. this allows us to learn from the experience, use the funds available now, and plan for future runs with engineering tthe software without limitations of not being able to move historical documents.  nothing should be archived, it still lives in git, it should be deleted and pruned and rewritten into other documents, less than 40 total including the assertion outline and research paper. the first experimental run is for an exploratory study for the paper. the paper will be rewritten and rerun with a $400 budget after the frist freeze and runs are done, also for the paper, the experiments neeed to be much simplier to understand and read the code."
>
> Reading rules for this plan: every "approximately 1,000 runs/run attempts" means the existing **$1,000 budget** for the current exploratory window, executed before Dec 13 on the first freeze (MG-769); every "approximately 400 run slots" means a **$400 budget** for the new peer-reviewed study after the reengineering. Nothing is archived: wherever this plan says archive, archive copy, archive map or archive/restore, read **delete, prune and rewrite into other documents**; history lives in Git only. The documentation cap is **fewer than 40 documents in total, including the assertion outline and the research paper**. The first run is the exploratory study for the paper; the paper is rewritten and rerun on the $400 budget after the first freeze and runs; experiment code must be much simpler to read.

**Revised owner direction, 2026-12-09 Eastern. Planning only; integration branch `round8/refactor`.** The first exploratory runs (the existing $1,000 budget) are for MIDI generation, product characterization and testing functionality. Finish their internal research write-up, then refactor and optimize the whole system in readable C++. Documentation consolidation is the final engineering implementation phase, with **strictly fewer than 40 active documentation files**. After engineering and documentation are complete, select and conduct a fresh approximately 400-run publication-quality study. RC1 is exploratory only; the first manuscript is an internal research and steering document.

Previous plan: [e118a788d8e6](https://github.com/Coastrnaut/MidiGenesis/commit/e118a788d8e6d8d4b273529f2fa4ee3cc60ecb57); reviewed main: [8c8c47bc2b77](https://github.com/Coastrnaut/MidiGenesis/commit/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84). The latter includes MG-769 amendment 001 (FZ-01/FZ-02), evidence tools and runner/build changes; MG-769 is pending in the reviewed ledger, MG-993 pass. This commit revises the plan only, not experimental inputs, source, ledger or main. No full checkout, build, current LOC census, test execution or fresh experiment verification was performed in this review; those are required deliverables, not claimed results.

## 1. Controlling owner decisions and precedence

1. RC1 results, original registrations, freeze records, deviations, evidence documents and related files are now **unfrozen in the active tree**. The old MG-769 acceptance, December 12 calendar gate, exact RC1 registration/entry hash and permanent original-path/byte restrictions no longer gate Round 8. No live file or directory is permanently locked for RC1 reproduction. This does not permit falsifying historical observations, destroying provenance, exposing private data or modifying an in-flight job behind the operator's back.
2. Finish exploratory experiments and internal paper first. Then complete the comprehensive refactor and native C++ rewrite, followed by formal documentation modernization. The new publication study occurs after both. Do not require the old RC1 evidence grades or a freeze certificate as a condition for engineering. Preserve raw original outputs and snapshots in Git or verified private content-addressed archives, rather than copies throughout the current tree.
3. Rewrite and simplify every active experiment, driver, statistic, validation tool and research workflow in maintainable C++20. Do not mechanically translate Python idioms or retain unnecessary old compatibility layers. Active experiment execution, analysis, research utilities, tests and governance are native C++; standard CMake/build tooling remains. The only existing external exceptions are required Spec Kit scripts, Ableton's host-required Python, and isolated Sphinx rendering. No frozen-RC1 Python exception. Archive completed one-offs instead of porting dead tools. No Python interpreter in default configure/build/test or experiment execution.
4. Prioritize readability for a beginning human C++ programmer: descriptive names, explicit types and simple flow, cohesive files, purposeful comments and examples, straightforward parsers instead of opaque regex wherever feasible, bounded processing and predictable errors. Simplify experiment designs and infrastructure, remove artificial round terminology, reduce duplicated tests and unnecessary builds without weakening functional correctness or independent verification.
5. **Less than 40 files** is a hard documentation acceptance gate (39 maximum, not 40). All active human-readable docs and the docs tree must be clean and freely reorganizable, with no normal build/test/experiment/runtime dependency on documentation paths or text. No relocating the old Markdown sprawl to another active directory to pass the count. Historical prose lives in Git/verified archive; generated views are not committed. See section 7 for counting, file budget and verification.
6. Research uses RC1 observations to steer the actual publication study, not to select favorable results for a paper. Select the new study within a $400 budget after refactor, prospectively justify questions, methods, sample sizes, controls and analysis. New evidence is separate from RC1. Peer-reviewable is a quality objective, not guaranteed acceptance. Future study manifests identify versions without reintroducing permanent filesystem restrictions.
7. Preserve the prior approvals on isolated branches, Spec Kit, measured performance, independent oracles, security, role boundaries, separate opt-in network utility, transparent negative results, review and controlled integration. Product behavior remains the default regression contract; intended experiment/tool simplifications and product fixes get explicit specs, tests, and disclosed differences. New spending, publication, access to private/sealed material and remote-branch deletion are not automatically authorized.

This ruling supersedes the earlier 35-decision plan wherever it enforces RC1 freezes, immutable paths, original-window dates, fixed RC1 claim grading or blocks simplification. It supersedes conflicting portions of older steering, sweep, inventory, documentation modernization, MG-769/MG-914 and other freeze-dependent contracts; the technical goals and historical records remain. The PM must implement dated authority amendments to CLAUDE.md, constitution if necessary, role prompts, ledger and affected specs/gates. Do not mark MG-769 or an obsolete requirement as passed without satisfying its original contract; record retired/superseded status and successor explicitly using supported ledger mechanics or a reviewed schema extension. Existing passed evidence remains historically accurate. D08 codes remain unmapped; no invented permissions. Prior D06 bounded claims, independent review, negative controls, platform reproduction, transparent nulls and MIT attribution remain; the old fixed 20-claim/80-reason outline is a steering input rather than mandatory publication structure.

### 1.1 Reviewed source register

All links point to the reviewed main snapshot; source paths are not permanent contracts.

| Source | Use |
|---|---|
| [docs/lab/engineering/rounds/round8/round8-inventory-draft.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/engineering/rounds/round8/round8-inventory-draft.md) | 55 native migration rows; reconcile active work |
| [docs/lab/engineering/rounds/post-experiments-sweep.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/engineering/rounds/post-experiments-sweep.md) | 16 items; replace old time/freeze gate with actual RC1 closeout |
| [docs/lab/clean.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/clean.md) | Cleanup inventory; no permanent path restrictions |
| [docs/lab/process/documentation-modernization.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/process/documentation-modernization.md) | 60 modernization rows, eleven volumes, Sphinx/MyST/Needs retained; new count cap |
| [docs/lab/engineering/steer.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/engineering/steer.md) | Earlier roles and decisions, amend contradictions |
| [docs/lab/round8/inventory-review.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/round8/inventory-review.md) | Keep independent method requirements; retire live RC1 hash restrictions |
| [docs/lab/round8/oracle-independence.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/round8/oracle-independence.md) | R1–R7 retained |
| [docs/lab/paper/manuscript.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/paper/manuscript.md) | Internal exploratory research; revise status and steering |
| [docs/lab/paper/v2/decision-rules.md](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/paper/v2/decision-rules.md) | Historical grading rules; archive, replace for new study |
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

### 2.1 RC1 closeout — exploratory functionality and internal paper

Finish the exploratory runs within the existing $1,000 budget and authorized limits, before Dec 13 on the first freeze. Use the current operator's environment for in-flight jobs, with actual code/version recorded per run. No artificial obligation to satisfy obsolete confirmatory freeze/grade rules. If an obsolete tool blocks completion, use minimal isolated reviewed changes, record version and affected runs; do not introduce uncontrolled mixed binaries. No automatic new spend or expansion merely to hit a count.

Research creates a structured inventory of planned/attempted/completed/valid/failed/skipped runs, unique MIDI files, duplicates, seeds, prompts, arm, model/provider versions, settings, code commit, note/SMF hashes, actual validation performed, metric data, elapsed time/cost where known, artifact locators and missingness. Count run attempts, independent compositions, repeated seeds, variants, tracks and files separately. Retain failure/retry lineage. Assess parse, compile, export/import, reproducibility and functionality with explicit denominators; MIDI syntax validity alone does not prove aesthetic quality. Document failures, deviations, nulls, ceiling effects, invalid metrics, confounders, cost and developer friction. Do not call exploratory p-values confirmatory. If some planned runs cannot finish, disclose and obtain an explicit closeout disposition, not a fabricated 1,000.

Rewrite the existing paper as **Internal RC1 exploratory research — not for submission**. Distinguish observed behavior, product tests, exploratory associations, literature, post-hoc explanations and untested hypotheses. Refine assertion outline, claim-to-evidence gaps, alternative explanations, falsifying conditions, candidate experiments and selection rationale. Deliver internal report, run/coverage inventory, defect/optimization backlog, methods audit, candidate-study register and closeout record. Research owns scientific interpretation; engineering owns software fixes.

Preserve original snapshots and raw artifacts at an immutable Git commit/tag or private content-addressed store (e.g. existing private output repository if authorized). Record original path, source SHA, blob/hash, schema, toolchain, version, archive locator, access class and restore recipe. Verify representative restores. Record unavailable artifacts explicitly. No requirement to duplicate originals in the live tree. Original raw records are not edited; updated summaries have a dated provenance trail. Old RC1 sealed/holdout material is no longer an active freeze constraint but remains subject to privacy and explicit data access; never treat exposed material as a fresh independent holdout. No access to future study withheld outcomes during development.

Closeout sign-off: research + PM confirm actual counts, missingness and failures, archive/restore samples, internal paper and candidate register. No MG-769 certificate or old calendar gate. Full engineering starts after this closeout; read-only planning now is permitted.

### 2.2 Engineering between studies

Improve the entire system, including research tools, experiment definitions, native statistics, orchestration, build, testing and documentation. RC1 behavior and recorded evidence form a diagnostic baseline, not a prohibition on simplification. Preserve critical product functionality, classify intentional experiment differences, and compare old/new behavior only where meaningful. Research may plan and critique the next study during engineering; no final-study outcomes before release qualification and prospective protocol approval. Complete documentation as final engineering phase, integrate only with owner approval, then activate the separate research campaign.

### 2.3 New publication study — $400 budget

Cherry-pick *questions, workloads, hypotheses, comparisons and designs* from RC1, not favorable outcomes. Possible themes: deterministic generation and MIDI validity, meaningful structure metrics, robustness/workspace integrity, matched-budget AI-assisted planning vs appropriate baselines, mechanism/ablation tests. These are examples, not predetermined results. Review novelty, relevance, construct validity, falsifiability, independent metrics, counterevidence, plausible effect size, dependence, feasibility, power and cost. Record rejected designs and reasons. Do not rank only by RC1 p-values or attractive songs. Exploratory effect estimates may inform conservative power sensitivity, not become confirmatory evidence. Human preference claims require appropriate listening study, ethics/consent and sampling.

Proposed illustrative allocation (not approved): 160 matched comparative generation slots, 100 robustness/determinism/workspace slots, 80 mechanism/ablation slots, 40 independent replication/negative-control slots, 20 prespecified reserves. Total 400. Research may replace the allocation entirely. Define run slot vs independent experimental unit, repeated seeds/arms/variants/tracks and paired designs; 400 MIDI files do not imply N=400. Justify power or precision prospectively per primary contrast, multiplicity and dependence. If budget insufficient, narrow scope or seek approval, never inflate significance. Prespecify reserve/retry use; report every attempt and failure, never replace valid inconvenient results.

New protocol before any publication-study outcomes: research questions, hypotheses, primary/secondary/exploratory endpoints, estimands, experimental units and sampling frame, inclusion/exclusion, missing data and failure rules, controls/baselines/matched budgets, randomization/blocking, seeds/data split, fresh prompts/workloads and overlap audit against RC1/dev data, model/provider versions, metrics and independent oracles, analysis and multiplicity families, uncertainty, power/precision, stopping rules, replication, costs/compute cap, privacy and release. Independent research/statistical reviewer approves before outcomes. Register timestamped protocol publicly or privately as authorized, with exact release SHA, build recipe, manifest and evaluation data version. This is versioned reproducibility, not a permanent path freeze. Changes create dated amendments with original analysis preserved; after-outcome modifications are exploratory. New withheld evaluation cases remain separate from developers.

Execute on qualified version, record every run and artifact, reproduce on independent host and alternate platform where applicable with predeclared tolerances. No pooling RC1 and new study as confirmatory by default. Report effect sizes, uncertainty, all preregistered outcomes, nulls, deviations and limitations, not only successes. Deliver raw/tidy data, attempt ledger, deterministic analysis, figures/tables with lineage, replication and independent methods reviews, reproducibility package and second manuscript for actual submission consideration. Simulated reviews are not real external peer review. Separate owner approval for actual publication and paid calls.

## 3. Branches, phases and gates

Use existing `round8/refactor` integration branch, scoped `round8/<assigned-MG>-<capability>` feature branches, one writer per path, separate worktrees, binaries, CMake caches, temp/output directories, credentials and ports. Main and current experiment worktree untouched by the plan. After closeout, reconcile newer main changes by ordinary non-destructive merge; preserve existing work and plan commit. Windows MSVC primary development, Linux GCC/Clang and macOS AppleClang development parity; confirm final study platform prospectively. Experiment resources prioritized until operator releases jobs; no shared build token/caches, no force push, no unapproved remote branch deletion. Full integration gate and independent review of exact candidate; only owner-authorized final merge. No old evidence-window date gate.

| Phase | Objective | Exit |
|---|---|---|
| X | RC1 completion, archive and internal paper | X01–X06 closeout |
| 0 | Authority/ledger migration and isolation | A01–A04, L01 |
| 1 | Full census and baseline | A05–A12 |
| 2 | Architecture, resources, readability | B01–B13, L02–L06 |
| 3 | Test consolidation | C01–C13; native fixture and test contracts |
| 4 | Build, CI and performance | D01–D07 |
| 5 | Native experiment/research tools and sweep | E01–E05, M01–M09, applicable R8/W rows |
| 6 | Security, reliability, stabilization | F01–F07, L07; full native docs-independent gate |
| 7 | **Final engineering implementation: documentation modernization** | G01–G04, DM rows, fewer than 40 files |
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

Research reviews all active 42 entry definitions and old one-offs: retain, merge into parameterized family, simplify, redesign, archive, or replace; map old IDs to new capabilities and independent assertions. Do not require old RC1 42 hashes in the active tree; original archived versions remain reproducible. For unchanged scientific calculations preserve independent reference results, units, ordering, error/status and numeric tolerances. For redesigned procedures document exactly what changed and why; don't label as identical. New study protocol generated from authoritative structured definitions, not parsed from editorial Markdown. Optional documentation shows human-readable methods and examples.

## 5. Tests, security, CMake and tooling

Build a per-test catalog with stable assertion IDs, requirement, fixture, expected-source provenance, labels, timeout, isolation, duration, coverage and mutation groups. Move tests/r6 and tests/r7 into capability homes, preserve assertions not historical path names. Parameterize genuinely equivalent cases; use deterministic small C++ fixture builders and hand-checked goldens; archive MG-976..982 recordings before retirement, retain manifests and checksums/restore locator. Replace recorded archives only after every necessary assertion and mutation group maps; no blanket old/new proof exemption for product regression. Keep runner contracts initially, reduce process overhead where isolation/per-case diagnostics preserved. Native governance shares inventories, dependency data and cache keyed by content/config/schema/version; test dirty tree, rename, deletion and stale-cache cases. Targeted selection fail-closed for unknown graph changes; full integration gate mandatory, extended sanitizers/mutation scheduled. Count tests separately from assertions; no numeric test-reduction quota. Require all critical assertions/mutations and nonregression of critical line/branch coverage with mapped moved code; disclose denominator changes and justified equivalence.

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
| X04 | X | Historical archive and restore | X01,X02 | original raw records, provenance manifest and sampled restores |
| X05 | X | Candidate follow-up research register | X03 | prioritized questions, controls, gaps and rejected designs; no new outcomes |
| X06 | X | Closeout | X03–X05 | PM/research signoff; no old freeze gate |
| A01–A04 | 0 | Reconcile authority, ledger, worktree/isolation and archival boundary | X06 | dated amendments, explicit superseded status, no shared run resources |
| L01 | 0 | Remove obsolete RC1 gate policy | A01–A04 | no old date or MG-769 acceptance blocks; useful run-version/security checks retained |
| A05–A12 | 1 | Measured census, dependency graph, timings, coverage, deterministic baseline, hotspots and ADR | A01–A04 | full first-party metrics and actual graph; independent baseline review |
| B01–B06 | 2 | Stable dependency rules, JSON, filesystem, hashes, process/errors and schema | A05–A12 | clear APIs, negative tests, parity, no oracle coupling |
| B07–B08 | 2 | Canonical structured resources and input migration | B01–B06,L02 | no active executable data in docs; versioned schemas and caller map |
| B09–B12 | 2 | Capability source layout, cohesive files, round-name and dead code cleanup | A05–A12,B01 | behavior, readable naming and compatibility checks |
| L02 | 2 | Typed experiment definition schema and migration | B01–B06 | no Markdown headings/hash dependence, explicit fields and malformed input tests |
| L03 | 2 | Readability/regex census and prioritized simplification | A05–A12 | every first-party regex and complexity hotspot disposition |
| L04 | 2 | Decouple normal build/test/governance from docs | B07–B08 | normal native commands do not read docs; doc-only validator separate |
| L05 | 2 | Readable core and shared helper refactor | L03,B01 | human walkthrough, measured reductions, explicit errors and comments |
| L06 | 2 | Remove obsolete compatibility abstractions | B09–B12,L05 | callers migrated, no lost required behavior |
| B13 | 2 | Architecture gate | B01–B12,L02–L06 | full gate, no unexpected product regression |
| C01–C06 | 3 | Capability test taxonomy, r6/r7 relocation, duplicate analysis, parameterized suites and C++ fixtures | B13 | every critical assertion mapped; fewer redundant setups |
| C07 | 3 | Shrink recorded test fixtures | C06,W16 | verified archive and assertion/mutation retention |
| C08–C12 | 3 | Batched runners, validators/cache, independent docs checks, selection and tiers | C01–C07,L04 | per-case diagnostic and affected-test proof |
| C13 | 3 | Coverage/mutation gate | C01–C12 | critical coverage/negative tests preserved |
| D01–D05 | 4 | CMake, include/compile/link, scheduling and CI | C13 | reproducible native build and portability |
| D06–D07 | 4 | Feedback/full-gate benchmarking | D01–D05 | 2x feedback target; >=25% full-gate proposed target, disclose misses |
| E01–E04 | 5 | Active Python census, one-off archive, independent oracle and retirement process | B13 | every active script disposition, parity and research review |
| M01 | 5 | Consolidated native experiment run context and typed API | L02,B13 | direct native calls, explicit errors, deterministic artifacts |
| M02 | 5 | Redesign experiment families for simplicity | M01,X05 | every RC1 entry mapped, distinct intended differences documented |
| M03 | 5 | Replace frozen runner mode and file guards | L01,M01 | explicit modes, version metadata, no historical docs dependence |
| M04 | 5 | Remove Python-semantics emulation and step/process overhead | M01,M02 | measured reduced layers and stable required outputs |
| M05 | 5 | Native statistics/oracle migration | E03 | all R1–R7, independent golden/negative/mutation tests |
| M06 | 5 | Native offline paper/lab and opt-in network utilities | E01,B01 | no active Python; test caps/privacy, explicit schema |
| M07 | 5 | Port or retire all active drivers and harnesses | M02–M06 | disposition for each inventory row, native driver and fixture tests |
| M08 | 5 | Versioned run and study provenance | M03,M07 | every attempt traceable, restore old archive without live path lock |
| M09 | 5 | Native-only campaign rehearsal | M05–M08 | mock/replay/synthetic study executes without Python/docs, no spend |
| E05 | 5 | Native closure | E01–E04,M09,R8-52–54 | no non-exempt active Python; independent comparison and allowlist |
| F01–F05 | 6 | Security, sanitizers, concurrency, privacy, crash recovery and fault injection | B13,C13,E05 | critical findings resolved, no leakage, failure recovery verified |
| L07 | 6 | Independent beginner-readability and regex audit | L03–L06,M07 | reviewer can trace main paths, justified remaining regex, no hidden complexity regressions |
| F06 | 6 | Full behavior and scientific-method re-verification | D07,E05,F01–F05 | product parity, method validation, archive restoration and no docs/Python dependency |
| F07 | 6 | Stabilization | F06,L07 | exact candidate full platform gate, no critical blockers |
| G01 | 7 | Final documentation catalog and architecture | F07 | 39-file budget, authoritative sources and archive map |
| G02 | 7 | Consolidate and rewrite eleven volumes | G01,DM-054 | all active docs clear, no duplicate steering, no stale caller |
| G03 | 7 | Independent final docs acceptance | G02,DM-060 | strict count, links, traceability, optional rendering, privacy and readability |
| G04 | 7 | Integration readiness | G03 | exact full native gate with docs absent, independent review, owner merge decision |

Every expanded A–G package retains its original individual row intent in section 10, except superseded freeze/path requirements and explicit revised acceptance above. Expand grouped rows back into individual Spec Kit features or narrower measured packages at allocation. Do not duplicate completed work. R8-01 may be advanced as a prerequisite. W items may be scheduled in relevant phases after RC1 closeout; no old date restrictions. PM must not blindly run obsolete acceptance criteria reproduced for historical traceability.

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
| 16 | Archive MG-976..982 recordings, manifests and hashes; minimal native fixtures preserving all necessary assertions/mutation groups |

## 7. Final documentation phase — hard cap of 39 files

Retain Sphinx + MyST + Sphinx-Needs, arc42/ADRs/Diátaxis and eleven volumes as the logical architecture. **Maximum 39 tracked files under docs/**, counting every tracked file (Markdown, RST, JSON, config, assets, lockfiles, symlinks, etc.), not merely Markdown. Also impose **maximum 39 active hand-authored documentation files across the repository**, including root README/CLAUDE/CONTRIBUTING and role/steering/guide/manuscript prose outside docs. These two checks are complementary; no hiding moved prose elsewhere. Proposed conservative total budget below counts all docs-tree files plus root-level and other live hand-authored documentation together, so it aims below both maxima. This is the planning interpretation of owner's <40-files goal; if a counting ambiguity arises choose stricter classification or obtain explicit ruling, not a loophole.

Machine-authoritative structured experiment definitions, schemas, tests, data, evidence manifests, generated outputs and required Spec Kit workflow records are not editorial documentation. Preserve necessary Spec Kit specs/plans/tasks/ledger as structured workflow records (generate human views); audit and count them separately, do not move old Markdown into specs or disguise prose as data. Consolidate obsolete historical spec snapshots into Git/archive when tooling permits; if active Spec Kit prose is actually a user/contributor guide it counts. Required legal/license notices and tool configuration outside docs are not discretionary prose, but conservatively count root guides and in-tree config. No untracked required docs, submodule workaround, zip of active prose, symlink aliases, generated files committed to dodge count, or hundreds of new split Markdown chapters. Archived historical content is accessed through old commits/private artifact store and compact catalog, not a current archive directory of thousands of documents. Generated HTML/PDF/API/catalog/traceability/test summaries are produced on demand in ignored build output or deployment artifacts, not counted as active source files.

Proposed physical budget (not a mandate to fill it):
| Component | Maximum files |
|---|---:|
| Eleven volume source files, one per volume | 11 |
| Library index | 1 |
| Sphinx conf and pinned renderer dependency lock | 2 |
| Optional presentation/static/template files | 3 |
| Canonical research steering/internal RC1 report (may instead be chapters) | 2 |
| Canonical PM/role operating material (may instead be volume 08) | 3 |
| Root README, CLAUDE, contributing and essential root prose allowance | 5 |
| Other justified live documentation allowance | 5 |
| Contingency | 7 |
| **Total ceiling** | **39** |

Prefer 16–25 actual active source files where readable; 39 is the upper limit, not target to fill. Use clear headings, TOCs, stable anchor IDs, cross-links and generated reference sections; avoid giant undifferentiated dumps. A volume may contain coherent sections; split only if count remains below cap and improves navigation. The current master plan, inventories, old steering and one-shots ultimately become canonical handbook/role chapters or archived provenance, not additional permanent files. Preserve substantive MG-255 discovery guide content, claims/counterevidence, meaningful negative results, history and authorship with compact source references. Raw RC1 archive remains independently locatable. Current internal manuscript can be a chapter or dedicated source within budget; publication manuscript after Round 8 must fit the same active count or replace/merge existing content. Keep final doc count within budget in subsequent study and later work.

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

Final acceptance: native count tool reads Git tracked file list safely, classifies all docs/ files and cross-repo active documentation (including case variants, symlinks, generated tracked files and new paths), emits exact path list, counts and exclusion rationale. Fail if either count >=40, unknown classification, duplicate active source or hidden prose archive. Check clean checkout and staged candidate; dirty/untracked required inputs fail. Planted 40th file, moved prose, symlink and generated-file cases must fail. No automatic deletion solely to hit count; review coverage of former useful content via migration catalog. Count check belongs to isolated docs CI or explicit release acceptance, never makes normal product build depend on editorial files. Independent reviewer checks navigation, content accuracy, traceability, archive restoration, version labeling, private data and both counts. Document final numbers and path inventory. Publish GitHub Pages/PDF only when separately approved.

Original DM-001–060 and CLEAN items remain as a crosswalk (section 10), with all live-path/byte protection replaced by historical archive integrity, no fixed RC1 paths, and final 39-file acceptance. DM protected-path checks now validate provenance/archive access and private boundaries, not current paths; DM exact-byte checks only apply to historical original artifacts, not rewritable prose. DM independent docs CI before final moves; optional rendering does not affect native build. Canonical handbook, steering and role instructions replace scattered copies. No AI-written duplicate status facts; derive actual status from authoritative records.

## 8. Subsequent study planning ledger (separate research activation)

| ID | Work | Acceptance |
|---|---|---|
| P01 | RC1 question and candidate design selection | X05 reviewed after final release; recorded inclusion/rejection and rationale |
| P02 | Literature/closest prior art and alternative explanations | primary sources, critical gaps and bounded claims |
| P03 | Independent metrics and baseline design | construct validity, negative controls, oracle and matched budgets |
| P04 | Prospective sample allocation/power | run-slot vs unit accounting, multiplicity and precision, the $400 budget justified |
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
| RC1 | actual attempt/valid/failure/MIDI counts, internal write-up and historical archive/restore verified |
| Active freeze rules | no obsolete RC1 date, permanent doc path or MG-769 acceptance gate; recorded versions remain meaningful |
| Documentation count | <=39 docs-tree tracked files AND <=39 active hand-authored documentation files repository-wide; exact lists and planted failure tests |
| Documentation independence | normal configure/build/test/gate and experiment dry/mock/replay pass without docs or Python; no actual doc reads |
| Native code | no active experiment/research Python; only narrow external tool exceptions, tested allowlist |
| Readability | every changed subsystem independent walkthrough; all regex classified, bounded or replaced; comments and straightforward code; no unjustified complexity |
| Behavior | critical product regression and all required assertions preserved; explicit reviewed experiment changes |
| Tests | no critical coverage/mutation regression; each retained assertion traceable; no false pass/skips |
| Performance | >=2x representative median feedback target; measured full gate target and disclosed misses |
| Reliability/security | no unresolved critical failures; sanitizer/platform/negative tests and isolation |
| Science | independent oracle methods, goldens, parity, negative controls; prospective new-study plan before outcomes |
| Final integration | exact candidate full verification; phase 7 complete; independent review and explicit owner merge approval |

## 10. Historical inventory crosswalk — reference only, not active freeze or path requirements

The following original approved tables are preserved for audit and completeness. Their phase numbers, old path/hash checks, old date gates, freeze prerequisites, exact RC1 outcome/entry contracts and historical slot-hour estimates are **not executable instructions**. Sections 1–9 control. Apply original technical intent and predecessor dependencies only after reconciliation; map each to retained, superseded, completed, archive, merge, or new scoped contract. R8-33/R8-36 no longer require 42 live entry hashes or unchanged frozen.json; archive originals and test typed conversion or explicitly redesigned methods. R8-52 records parity for retained behavior and intentional changes separately; no forced equivalence for redesigned experiments. W01–16 revised dispositions above. All documentation items final phase except prerequisite engineering decoupling. Historical appendix itself will be archived/consolidated during final phase, not kept as an extra file.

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
You are the MidiGenesis PM in Claude Desktop Code. Read this entire revised Round 8 master plan on round8/refactor and current main, pin actual commits, read CLAUDE.md, constitution, ledger, research/engineering steering, inventory, sweep, clean.md, documentation modernization, oracle-independence and inventory-review. Verify installed Spec Kit skills, Git/worktrees/build token and required integrations before editing. The latest owner ruling supersedes RC1 freeze/date/path constraints: approximately 1,000 exploratory attempts/MIDI outputs for functionality and discovery, internal paper only; after closeout, comprehensive readable native C++ refactoring and final documentation cleanup; then a separate approximately 400-run prospective publication study. Do not treat old RC1 gate, frozen path/byte rules, MG-769 pending or December date as activation requirements. Archive original history and raw records; no permanent current-tree freeze. No falsification, private disclosure or unauthorized paid calls. Do not access future evaluation holdout during development.

First finish RC1 under authorized resources, preserve running jobs, record actual versions, attempts, valid/fail/skip/unique MIDI counts and missingness. Research writes internal exploratory paper, claim-gap and methods audit, defects and candidate register, archives original sources/results/provenance and verifies restores. Obtain RC1 closeout signoff or explicit disposition of unfinished runs. No new confirmatory outcomes. Use existing round8/refactor with scoped branches, isolated worktrees, builds, outputs, caches and resource caps; no main implementation. Amend conflicting active steering, contracts, ledger and governance rules explicitly, never falsely mark retired MG-769 or other work pass. Preserve prior records and all still-applicable approvals. Reconcile all original 61 expanded, 55 migration, 16 sweep and 60 documentation items; historical appendix is reference only, new gates control. Allocate actual MG IDs through verified tools. No arbitrary feature ceiling. Full installed Spec Kit workflow for each distinct contract; split measured work, one writer per path, independent review, separate mechanical moves and intentional changes.

Measure whole repository code/test ratios, coverage/mutations, dependency/regex/complexity hotspots, build and runtime baseline. Reorganize stable subsystems, make C++ readable to a beginner, simple explicit typed flow and useful comments, small coherent files, straightforward scanners instead of avoidable regex, independently verify privacy and adversarial inputs. Remove artificial round terminology, Python emulation and unnecessary subprocesses. Move active machine inputs/resources and executable tools out of docs. Replace Markdown registration parsing and freeze modes with typed versioned study manifests, explicit run modes, native drivers over a simpler mg_evidence API, deterministic artifacts and attempt logs. Research may merge/simplify/redesign experiments explicitly. Preserve product functionality, independent oracles R1-R7, goldens, separate methods, parity and mutation evidence; archive old code/results, don't require old RC1 live hashes. Port active tools to C++, retire dead scripts, only external Spec Kit/Ableton/isolated Sphinx exceptions. Native build/test/experiment must work without Python. Offline by default; network tool opt-in, caps and allowlists. No hidden behavior changes.

Consolidate r6/r7 tests into capability directories, parameterize and use minimal deterministic native fixtures, archive old recordings with hashes and restore proof; all critical assertions/mutation groups retained. Native governance and dependency-aware tests, full required gates, scheduled extended checks; no retries-as-pass. Profile and optimize CMake/compile/link/test; target 2x representative feedback and measured full-gate improvement without weakening verification. Security/reliability audit, sanitizers, resource ownership, privacy, races, cancellation, crash recovery and platform parity. Independently review beginner readability and justify any remaining complex regex. Stabilize engineering and certify F07 before final editorial migration.

Final engineering phase ONLY: consolidate and rewrite active documentation into eleven logical Sphinx/MyST/Needs volumes; use arc42/ADRs/Diataxis, canonical handbook/steering/role contracts and generated references. Hard cap: fewer than 40, maximum 39 tracked files in docs/ counting all file types, AND maximum 39 live hand-authored documentation files across repo. Aim 16–25 actual source files, use proposed total budget, do not relocate Markdown clutter, commit generated views, hide prose in data/specs or duplicate archive files. Preserve history in Git/private archive with compact provenance catalog. Rewrite/move/delete eligible live docs freely. Normal configure/build/test/full native gate and experiment dry/mock/replay must work in disposable checkout without docs and without Python; optional docs renderer/validators separate. Trace file dependencies, verify no docs reads. Native count/independent docs CI emits exact lists, fails on 40th file, hidden prose, unknown classification, symlinks and tracked generated artifacts; both counts and content coverage reviewed. Final publication manuscript must also fit cap. If engineering changes needed after stabilization, return to F07 and reverify docs. No permanent RC1 document restrictions. No publication without approval.

Each handback records exact SHA, specs, old/new mappings, commands/log hashes, assertions/coverage/mutations, timings, intentional differences, reviewer, rollback and blockers. Reconcile after resets, never fake pass. At final G04 present complete exact candidate verification and ask owner for merge approval; no direct main implementation. After engineering and documentation qualification and approved integration, separately activate P01–P12 research: use RC1 to select designs and hypotheses, not positive outcomes. Prospective power/precision, independent unit definition, baselines, multiplicity, fresh data, preregistered endpoints and failure/retry rules; independent methods signoff and cost approval before any new study results. Approximately 400 run slots not guaranteed N or significance. Record all attempts, nulls, deviations, effect sizes and uncertainty; independent replication and second manuscript, distinguish exploratory vs new evidence. Do not pretend AI reviews are real peer review. Keep owner informed of decisions and actual blockers; never promise background work.
```
