# MidiGenesis Round 8 — master engineering plan

**Owner decisions approved 2026-12-09 (Eastern). Status: approved design and planning-only commit; implementation gated.**  
**Integration branch:** `round8/refactor`. **Reviewed baseline:** [`888126a7e4446562675135d4e3d059c485e34137`](https://github.com/Coastrnaut/MidiGenesis/commit/888126a7e4446562675135d4e3d059c485e34137) (main, 2026-12-09 10:24:25 EST). This document is the PM's canonical Round 8 execution plan, not a freeze certificate, protocol amendment, permission to run paid experiments, ledger mutation, or authorization to merge main. Formal documentation migration is the **last implementation phase**. Historical source plans are preserved.

## 1. Purpose, evidence and authority

Make MidiGenesis read and behave like a coherent C++20 software system rather than a sequence of implementation rounds: stable subsystems, smaller maintainable implementation units where evidence warrants, explicit dependencies, canonical resources, independent scientific verification, a leaner but stronger test system, faster native feedback and one formal documentation library. Preserve the observable product and scientific behavior. Do not optimize file/test counts at the expense of information or evidence.

The pinned ledger contains **993 features: 918 pass, 72 pending, 3 blocked**. MG-769, MG-896, MG-965 and MG-982 are pending; MG-993 is pass. Pending MG-769–827, MG-896, MG-944/947/963–965/976–982; blocked MG-010/135/876. Do not infer completion from a source revision or task checkmark. The Git tree returned 41,066 entries including directories (not a source-file count); no fresh local build, coverage, mutation, performance or full dependency audit was executed for this plan. The source inventory's 297 Python files/80,387 lines and projected ~200 non-exempt files/~39,700 lines plus residual files were historical estimates, not this commit's verified LOC. Likewise the older cleanup census of 2,654 files/48.76 MB and 1,776 engineering files is not a current ratio. Phase 1 measures current first-party production/test LOC, bytes and target/run counts with reproducible commands. No estimate is an acceptance result.

### 1.1 Source register (read these exact baselines, then reconcile live state)

| Source | Pinned location | Treatment |
|---|---|---|
| 55-row Python inventory | [docs/lab/engineering/rounds/round8/round8-inventory-draft.md](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/docs/lab/engineering/rounds/round8/round8-inventory-draft.md) (blob `ed983a635ddb92d317ad4b05a2d969e6d8d9b399`) | Preserve original; crosswalk below |
| 16-item sweep | [docs/lab/engineering/rounds/post-experiments-sweep.md](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/docs/lab/engineering/rounds/post-experiments-sweep.md) (blob `ce4ce433d5c7c9d26deaa8c811c447d0b3900f66`) | Preserve original; crosswalk below |
| 60-item documentation modernization | [docs/lab/process/documentation-modernization.md](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/docs/lab/process/documentation-modernization.md) (blob `308d0371c8753056dfe7ef7d3e0b8e895e60e4e9`) | Preserve original; crosswalk below |
| Lab cleanup | [docs/lab/clean.md](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/docs/lab/clean.md) (blob `7a7a2d76060ff82ee9e203afafb298c2389a980a`) | Preserve original; crosswalk below |
| Engineering steering | [steer.md](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/docs/lab/engineering/steer.md) | Prior decisions and role gates |
| Research review | [inventory-review.md](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/docs/lab/round8/inventory-review.md) | Mandatory amendments |
| Oracle independence | [oracle-independence.md](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/docs/lab/round8/oracle-independence.md) | Mandatory R1–R7 |
| Engineering constitution, role rules, ledger | [.specify/memory/constitution.md](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/.specify/memory/constitution.md), [CLAUDE.md](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/CLAUDE.md), [.autonomy/ledger.json](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/.autonomy/ledger.json) | Normative, reconcile exact live instructions |
| Scientific contract | MG-769 spec, Round 7 plan/amendments and Track B runbook, paper/v2/reproduction-rules.md and equivalence-checklist.md, registered experiments, multiplicity registry and decision rules | Read original contracts; never amend via cleanup |

Owner instructions and explicit amendments govern; constitution, CLAUDE.md, accepted specs/ledger, independently owned scientific contracts govern their domains. This plan resolves only the newly approved Round 8 scope. Preserve D06-01C through D06-12B as recorded in steer.md: hybrid architecture and bounded claims; dual engineering/scientific review; registered studies unchanged; separately registered follow-ups; independent oracles/negative controls; 20 claims/80 reasons and fixed narrative center; transparent nulls; independent physical host/alternate platform reproduction; isolated unrelated work; bounded album contribution; targeted literature/counterevidence; separate mechanism research activation. D08 option codes remain unmapped per owner ruling, not inferred. Honor MG-876 deferral, MG-896 conditional work, platform batch-gate exception exactly as written, MIT license and attribution. No new study, result reinterpretation, funding or publication under this plan.

### 1.2 All 35 binding owner decisions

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

## 2. Activation, protected evidence and branch policy

Three distinct permissions must not be conflated:

- **Now:** this plan is a single documentation-only commit on round8/refactor based on the pinned main snapshot. No feature branches, changes to build inputs, ledger, tests, freeze records, production code, CI, registrations or experiments. The branch exists to store the plan, not as a sweep preparation branch. MG-769 pending means no implementation may start.
- **After accepted MG-769:** PM verifies all Round 7 preconditions and the actual detached Windows freeze certificate (not merely MG-993 or a gate result); only unrelated, non-interfering engineering phases 1–4/eligible audits may start on isolated worktrees. This applies the new 2B/5B approval, not blanket override of the stricter source sweep or research migration gates. Any work involving a frozen caller, entry, oracle, experiment tooling, evidence fixture, paid-run output or contested overlap is parked. No preparation branches for sweep items before their window. Preserve current engineering priority and obtain lead/experiment operator confirmation of resources; if unable, pause engineering only.
- **After paid evidence window and recorded runs:** the sweep's earliest time is Saturday Dec 12 2026 23:59 EST (Dec 13 04:59 UTC), **and** the runs of record must be recorded; later if delayed. Research migration design/activation follows evidence pack and results red-team/research authorization. Keep the main build-input merge ban throughout the protected window; no implementation merge to main until independent final verification, evidence reconciliation and owner approval. If new evidence window dates supersede, stricter actual gate controls. No speculative unlocking by clock alone.

Freeze is immutable: Windows x64 MSVC is sole run-of-record, Linux x64 GCC/Clang and macOS arm64 AppleClang are development platforms. Preserve MG-769 and MG-914 contracts, 42 registered entry hashes, experiment registration and frozen.json bytes, pre-run notes, decision rules, multiplicity registry, sealed briefs, manifests, seeds, prompts, scoring, statistical thresholds and all run records. Track B reproduces the frozen commit/binaries; HEAD reruns must be labeled post-Round-8 and never overwrite records. Never enumerate, list, open, hash, copy or search protected holdout or backup, including through broad glob, test selection or inventory. Prune before traversal, use explicit allowed roots; fail closed on uncertain path. No provider calls, spending, paid requests, sealed inputs, experimental re-registration or experiment changes.

### 2.1 Worktrees and resource controls

One integration branch, no force push or destructive reset. After actual freeze acceptance, compare planning branch to the verified current main freeze lineage; lead integrates permissible main updates into round8/refactor using normal Git merge/fast-forward where possible (no rewriting others' work); if branch conflicts with protected scope, stop and reconcile. Preserve the plan commit. Use scoped branch names `round8/<assigned-MG>-<slug>` (avoid nested ref under round8/refactor). One writer per path/target; separate local worktree per agent. Lead owns integration branch merges; PM owns ledger ordering and slot coordination; research owns research records; independent verifier not implementation author. Feature branches derive from latest accepted integration revision. No direct main worktree edits by agents.

Suggested Windows layout (verify actual paths, do not overwrite): C:\\GIT\\MidiGenesis (existing experiment/operator tree), C:\\GIT\\MidiGenesis-r8 (integration), C:\\GIT\\MidiGenesis-r8-<slot> (feature), dedicated build/r8-<slot> or separate external build root, distinct temp/cache/output root and test-only credentials. Never reuse experiment CMake cache, build token, executable, user settings, journal, sockets, ports, output, provider accounts or pinned binaries. Use offline mock transport and development-only outputs. On Mac Studio use separately owned worktree and developer presets. Record resolved canonical roots and verify non-overlap before each build.

Operator sets CPU, RAM, I/O, disk and concurrency limits against observed spare capacity, with experiments priority. Start with one engineering build/test slot and low priority; expand only with operator agreement and measured slack. No heavy full gates or sanitizer/coverage jobs while experiments need resources. Monitor CPU/RAM/commit, disk latency/free space, process IDs, experiment heartbeat and error/latency trend; stop engineering immediately on pressure, heartbeat degradation, uncertain resource overlap or operator request. Do not terminate operator processes. Existing build-token and slot limits are mandatory; no parallel agents bypass them. Record caps and abort rehearsal in A03. CI also isolated; no frozen artifacts sent to CI.

### 2.2 Branch acceptance and rollback

Feature PRs target integration, not main. Before merge: spec, reviewed contract, explicit allowed paths, baseline/evidence comparison, targeted and prescribed full gate (current gate rules), independent reviewer, protected diff check, exact commit SHA, ledger evidence, rollback commit or revert procedure. Rename/move-only and semantic edits separate. No speculative feature IDs or backdating passed records. Never mark a failed/canceled/skipped test green. Document approved skip as such. Revert ordinary commits; never rewrite history. When a defect is discovered, create a proposed separate MG contract and obtain owner approval; do not slip changed output into a refactor. Freeze safety defects go to PM/research/operator, not unilateral fixes on the frozen run.

## 3. Phased implementation dependency model

| Phase | Objective | Earliest / gate |
|---|---|---|
| 0 — authorization and isolation | Read-only baseline, branch policy, protect evidence, reconcile sources | Plan now; operational activation only after accepted MG-769 |
| 1 — measured census | Dependency graphs, test/code ratios, coverage, timings, naming and compatibility | A01–04; isolated post-freeze, approved D/S/P |
| 2 — architecture | Stable layers, infrastructure, resources, source layout, dead code | A12; independent B13 |
| 3 — testing | Rehome eligible tests, assertions/fixtures, native validators, selection and tiers | B13 and per-feature gates; C07 only after sweep W16 |
| 4 — build/CI | Measured CMake, compilation, link and full gate feedback | C13; D07 performance report |
| 5 — evidence/tool migration and sweep | Independent oracles, C++ entry drivers, research tools, archive, approved defect queue | Paid window closed + runs recorded; evidence pack and red-team for research ports; relevant predecessor checks |
| 6 — hardening and stabilization | Security, reliability, full parity and independent evidence review | Phase 5 closure or explicitly deferred nonblocking defects; F07 |
| 7 — **final implementation phase: formal documentation** | Native extraction, Sphinx 11 volumes, eligible migration, final verification | F07 and research/owner authorization for moves; no previous phase may depend on physical documentation migration |
| Integration event (not implementation phase) | Merge verified integration branch into main | G04, exact candidate plus owner approval; no implementation on main |

Phase ordering is a default dependency graph, not permission to overlap conflicting edits. If a deferred test fixture blocks phase 3, finish noninterfering work and keep the relevant gate pending until phase 5 eligibility; D work may proceed on approved disjoint contracts with provisional measurements, final C13/D07 follow C07. Security inventory/analysis may start earlier in isolated read-only mode, but final hardening follows ports. No formal documentation migration, Sphinx setup, large editorial rewrite, archival of documentation or docs layout change until F07; minimal path/caller contracts, Spec Kit artifacts and necessary local code comments are normal feature evidence, not formal documentation migration. If a post-doc engineering defect requires code changes, return to phase 6, re-certify, repeat affected phase 7 checks. No subsequent implementation phase after docs.

## 4. Measurement and architecture design

### 4.1 Baseline census and feedback

Produce machine-readable census with baseline SHA, tool versions, exclusions, commands and raw outputs. Count tracked first-party production C/C++ headers and sources, test C/C++, active scripts, CMake, resources, docs, specs, generated files, vendor code and archive independently. Count physical and nonblank/noncomment lines via a pinned parser; record known limitations on macros and generated code; report test LOC / production LOC, test bytes / code bytes, test executable count, CTest registrations and parameter cases separately. Never interpret test count as assertion count. Include top translation units and test files by noncomment LOC, complexity, include depth/fan-in/out, duplicated logic, compile trace, link cost, runtime and recent change churn. Use Git tracked path lists excluding forbidden prefixes before expansion; no recursively walking out/ or private backups.

Benchmark on fixed device/toolchain/preset/flags/config and D fixtures, isolated resources, same job counts and cache policy. Capture configure (cold/warm), clean build, no-op, one cpp edit, widely included header edit, one test edit, link, targeted suite, core gate and full gate (including setup/validators). At least 5 warmed samples and 3 clean runs per scenario; randomize order where practical, report median, p95 where sample allows, variation, hardware, peak memory and disk; don't compare incompatible machines. Lock representative feedback workflow and weights before optimization (edit → incremental build → affected tests → validators). Decision 21B: at least 2x faster median, candidate <=0.5 baseline. Proposed operational full gate target >=25% lower median wall time with all checks; calibrate with approved baseline and report if missed, never drop checks or change workload to hit it. Use CMake trace/profiling, compiler timing, Ninja/MSBuild logs as applicable; measure before adopting PCH/unity/cache or job changes. Report per-platform speedups, worst regressions and trade-offs; if improvement not achievable, PM must document measured bottleneck and seek explicit disposition rather than claiming success.

### 4.2 Stable subsystem organization

Do not force a new directory tree without dependency evidence. Proposed capability homes: foundational core (types, deterministic math, serialization, IO), music domain (MGL/MIDI, theory, generation, editing), composition/workspace (project/revision/transactions), analysis/metrics (non-oracle production statistics), AI/provider/privacy orchestration, app UI/CLI/MCP interfaces, evidence tools, paper/lab research tools, platform adapters. Inspect actual src/, include/, tools/, CMake and public APIs; map current directories to proposed responsibility, inbound/outbound dependencies, runtime ownership and consumers. Preserve core Qt-free/no network. UI and provider/network edge layers depend inward; research tools may use stable product core APIs but independent oracles never do. Resolve cycles by interfaces or ownership, not generic utility dumping. Keep headers self-contained, no transitive include reliance, explicit linking and test dependency policies.

Classify every historical round name: research protocol ID and frozen path (keep), historical spec/ledger/traceability (keep), compatibility interface (alias/map and deprecation contract), active internal implementation (rename by capability). Preserve MG/RP/E identities. Avoid global string replacement. Retain old CTest names where contract requires, even when physical tests move; record exception and eventual approved alias, do not break pinned gate queries. Rename only eligible active comments/targets/symbols/paths. Split large cpp files by ownership/cohesion/complexity/coupling and rebuild cost, not a fixed LOC limit; separate mechanical moves from behavior changes. Consolidate JSON, filesystem, hashing, process and schema/error utilities only after comparing semantics; errors, failure modes and formatting are interfaces. Use RAII, narrow APIs and platform seams. Remove dead code only with symbol/reference/caller and runtime/registration analysis, exported API compatibility, build and regression evidence. Unknown consumers block deletion.

Production resources: inventory data loaded from historical docs, schemas/templates, tables and literature-dependent checks; identify authoritative owner and hashed sources. Move/copy eligible active product resources to canonical resources/ capability locations, version schema, hash/compare and test installation/runtime path resolution. Immutable historical files remain; duplication while compatibility needed explicitly cataloged. Scientific records remain authoritative research inputs, not generalized product assets; don't relocate protected data or rewrite frozen citations. Later documentation views read authoritative structured sources. No active production dependency on eligible historical prose after migration; any unavoidable protected compatibility dependency is a documented blocker requiring research/owner disposition, not silent copy.

## 5. Verification, testing and regression contracts

Build a per-test catalog (stable ID, current and proposed path/name, requirement/contract, subsystem, inputs, fixtures, assertion list, expected-source provenance, labels, timeout, RUN_SERIAL, working dir, dependency/allowlist, duration, coverage, mutations, owner, protected status). Map every old assertion to new case; prove old/new failure for each planted defect. Measure redundant setups and equivalent assertions using actual coverage and mutation matrices, not text similarity. Never weaken thresholds, merge distinct failure behavior or discard negative tests. Keep independently authored oracles and separate runner contracts; parameterization must report per-case failures. Protected originals untouched; eligible r6/r7 tests reorganized by capability (evidence/entry, stats, theory, governance, CLI, workspace, generator, integration, etc.) after graph validation. Preserve registration names/labels/timeout/RUN_SERIAL and exact skip reasons unless explicitly approved contract migration.

C07/W16: the MG-976..982 recorded archives (~77 MB historical pre-repack estimate) must first be archived with original manifests and SHA-256 at a fixed private MidiGenesis-out location or immutable named commit; cite that locator in Round 7 equivalence report via its authorized owner. Generate small deterministic C++ cases at test time, hand-checked expected values, each mutation-map group represented. Verify archive restoration and every assertion before retirement. Research conditions permit no old-versus-new re-proof only when both conditions fulfilled; still require actual assertion/mutation and archive evidence. No change to run-of-record fixtures or protected originals.

Start with existing runners, batch process startups only if isolation, per-case verdict/diagnostics, seed, environment, working dir, timeout and cleanup preserved. Fast smoke/local, subsystem targeted, full required gates, scheduled extended (sanitizers/mutations/platform). Dependency-aware selection maps changed paths to transitive targets/tests/requirements/resources; compare against full outcomes for planted changes, unknown paths, graph/cache/config changes force full run. Full integration gate remains mandatory; no targeted suite substitutes for required full gate. No flaky retries treated as proof; quarantine only with tracked reason, reproducible failure and owner disposition. Native governance validators share one inventory and parsed dependency information, cached by content/config/tool/schema/revision, invalidated for moves, deletes and dirty worktree changes; verify stale-cache and planted false-negative detection. Preserve scientific oracle isolation.

Baseline line and branch coverage by subsystem and critical requirement, count reachable covered/total (map moved lines or changed denominator transparently), mutation killed/survived/timeout/equivalent with fixed critical mutation groups. Require no critical coverage/behavior loss, 100% required assertion-map preservation and no required mutation escapes; overall nonregression or independently justified equivalent mapping, not blanket percentage waivers. Compare observable output/CLI/errors, schema, canonical note and SMF hashes, deterministic RNG/order/float behavior, replay, project save/recovery, privacy, refusals. D/S/P only for migrations; I inputs only where original contract allows and intermediate-only, no stats/estimates/outcomes. Preserve O9/O10, M-4, T1–T3, Windows canonical identity, existing tolerances and exact scientific decisions. No fast math or changes to FMA/FP policy. Never widen tolerance after failure.

## 6. Spec Kit workflow and ledger rules

The ledger below has planning IDs, not activated MG IDs. Existing MG/RP histories remain untouched. R8-01..55 retain original inventory IDs, DM-001..060 original documentation IDs, W01..16 sweep, A–G expansion. The expansion is not a cap. Allocate real four-digit MG IDs only via verified mg_ledger workflow after activation, MG-994..999 used/released according to actual ledger, preserve mappings. Check MG-993 pass and existing four-digit support, implement only missing R8-01 work; bootstrap `mg_ledger extend --round 8` only after prerequisite and research closure authority, not in a planning commit. If early phase needs IDs, lead/PM must resolve supported allocation without freezing/unintentionally changing Round 6 amendments; otherwise restrict early work to read-only planning until bootstrap. One spec per distinct migration/behavioral contract; group related mechanical changes with same ownership/rollback and explicit paths. Split oversized/hotspot work into measured subsystem features and append via controlled ledger. Don't invent passed IDs or edit gated tasks; amendments via existing rules.

For every feature: verify actual installed Spec Kit skills and CLAUDE.md, invoke full installed workflow (typically specify → clarify → plan → checklist → tasks → analyze → implement, plus current gate/constitution workflow as applicable; inventory says eight skills, inspect real commands). Spec prompt: describe feature objective, source/decision IDs, affected existing MG contracts, behavior invariants, allowed inputs and paths, non-goals, dependency constraints, independent verifier, measurable tests, rollback and documentation acceptance. Clarify unresolved decisions before implementation; don't ask repeated approved questions. Plan includes alternatives, baseline, interfaces, files, dependency graph, resource cap, risks; checklist covers freeze, tests, privacy, portability. Tasks include old-side proof before removal, negative tests, mutation, logs, gate and reviewer. Analyze inconsistencies before implement; run current prescribed test/build token flow. Record exact candidate SHA, commands, logs and digests, test counts/coverage/mutations, comparison results, skip reasons, path map and reviewer. Gate before marking pass. Reconcile status on resume. Do not fabricate command syntax or evidence.

### 6.1 Expanded engineering ledger (initial measured work packages)

Every row inherits section 6, phase gates and protected restrictions. Ranges are inclusive; conditional gates explicitly park affected work. A–G IDs are temporary planning keys. The acceptance column is additional to common gate.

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

### 6.2 Original Python migration ledger retained (55 source rows)

Source estimates are historical slot-hours only, not a new schedule or promise. Reconcile each row against actual state and source predecessors; all implementation here is **phase 5** except read-only planning, and R8-55 is moved to phase 7. R8-01 may be needed for authorized early isolated feature allocation only as described above; no source ledger alteration on this commit. R8-52 proof precedes final retirement; group-level proof is required before each deletion, regardless of closure ordering. Rows mentioning whole directories, deletion or documentation are **conditional** on protected classification, research authorization, active-use disposition and frozen-path preservation. No removal of protected originals, no unconditional directory delete. Historical labels are not proposed new active names. R8-53 includes all four approved exemption classes and R8-54 includes macOS plus Windows/Linux; docs renderer and frozen reproduction are separate. R8-39–51: archive completed one-offs rather than porting, unless proven still active; R8-44 stats and R8-45 census remain active obligations; do not rerun historical studies or inspect holdout. R8-26–29 preserve actual moved literature paths and counts. Group G entry text copied byte-for-byte; no registration edits; defer if generator changes would alter frozen text. R8-21 removes only eligible wrappers and R8-25 only eligible Python tree contents.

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

### 6.3 Deferred sweep ledger (16 items; stricter time gate)

Preserve the exact source item and acceptance/ruling text below. IDs W01–W16 refer to numbered rows. No sweep preparation branches before closure. Sweep's original ~5 items per slot and single batch gate apply only if still authorized and safe; feature Spec Kit contracts and isolation remain. No behavior-changing item (especially W01, W07, W12–15) gets implemented without separate approved defect/contract ruling as required; open items are not blanket authorizations. W07 changes a registered stage table, never change the old run contract; new approved follow-up only. W08 depends on actual results. W11 plan only, original macOS branch never merged, cherry-picks only, separate owner deletion confirmation required; verify unpicked work and docs-only report before lead creates new branch. W16 both research conditions mandatory. For W06 reconcile MG-965 amendments and exact remaining residuals; never revive removed code.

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

## 7. C++ research tooling and independent oracles

### 7.1 Equivalence and active-use policy

Old implementation remains until mechanical comparison and group-level proof committed. Engineering adds and gates native replacement; research independently reruns workflow on D inputs and commits comparison with its eligible retirement, between gates using existing build token; all output files covered for hashed/cited records. Archive completed one-off studies with original Git path, immutable commit/blob, SHA-256, report, reason, restoration recipe, owner and any external lawful artifact locator; no migration if no active consumer, no archive if frozen or active. Preserve old paths/bytes in gated/frozen contracts, including RP-158 checker. Explicit Python allowlist: .specify/ required tooling; Ableton Live remote script required by host; frozen contracts by exact scope; isolated Sphinx rendering lock/environment. No other active general-purpose Python, no broad docs/lab exemption. Default native build/test requires no Python interpreter; Sphinx separate target/CI, not app dependency. Retain old frozen checkout ability and Python required by historical reproduction.

Use `mg_evidence equiv compare` (verify installed command) or byte comparison, exact files, canonical output, failure parity and all mutations. Every moved script has old path, command, revision, tests and evidence map. For entries preserve row O10 studio calls order/count, loops (E06/08/17/29), E17/E43/E44/E59 pins and E39 raw-table SHA, manifest input hashes, result.json/raw.json/songs index, exact code identity exceptions in rule 5.3. One short readable C++ driver per entry over mg_evidence recording API; no new DSL. E51/E52 invoke independent theory executable as process. Driver unit tests are not independent oracles; public interfaces and hand-written expectations. Fixture analyses are test-only. Row O9 argument/exit contracts remain. Never run on registered inputs. Preserve all 42 entry hashes and frozen.json/experiments-r6.md byte identity; convert generator literals by deterministic extraction, validate full output and planted failures. Old Python must stay until verified retirement; no reverse-engineered goldens from replacement.

Native tool homes provisional: mg_paper offline Qt-free (citations, sources, integrate, reread-audit), mg_lab Qt-free proposal/active support and v1 analysis, mg_evidence drivers and keep-songs; inspect existing targets before adding duplicates. mg_paper_net separate Qt Network HTTPS, default offline, explicit --network, allowlist OpenAlex/Crossref/arXiv, Semantic Scholar blocked, caps/rate limits, bearer key from secure file only, redact logs, refuse redirects to disallowed host, bounded response and timeouts, recorded responses in tests only. No new network or spending authority. Paper v1 stats use studio stats on allowed v1 fixtures, discrepancies reported in post-pin table, never silently overwrite numbers. Preserve historical exact tool versions for reproduction.

### 7.2 Binding R1–R7 oracle rules (research review incorporated)

R1 separate executable targets mg_oracle_stats/mg_oracle_theory; no product links/includes, not even core/portable_math.h; only standard library, independent test support and third-party math not used by product for same calculation; governance allowlist planted include/link fails. R2 separate method, separate agent session forbidden to read product function; cite primary algorithm. Stats **not** translation of stats.py or src/analysis/experiment_stats*; stats.py only R4 parity reference. Theory may faithfully port independently authored theory_reference.py (MG-728) without reading src/theory; separate methods where applicable. Exact Wilcoxon enumeration/independent recursion, Holm independent sort/step, Hodges-Lehmann sorted Walsh, independent eigenvalue method not product Jacobi; key profile documented alternate method. R3 hand-checked published/worked goldens with SHA-256 and provenance, both product and oracle pass. R4 C++ vs old Python all MG-721 fixtures, theory manifests, D/S/P and goldens; planted wrong product value caught by both. R5 independent critical constants/tables/key profiles/chord vocabularies from sources; disagreement is finding. R6 preregister exact/floating tolerances; same-machine bit equality, cross-runtime pins <=4 ULP or relative 1e-12 for derived values as reproduction rule 2a/C42, identical decisions, log ucrtbase/glibc/runtime versions; never broaden after failure. R7 research spec review before implementation and independent parity/mutation log review before switch/removal. Bootstrap two checks: same exported resample indices exact percentile/cluster, BCa exact or 1e-12; separately seeded generator Monte Carlo tolerance set in advance (e.g., four SE at stated B, approved before run). Do not replace the index-based check with loose Monte Carlo agreement. No product source or constant copying under utility consolidation.

## 8. Security and reliability

Build threat model covering AI/provider credentials, API/MCP boundaries, data parsing, project persistence, plugin/device/DAW IO, research network clients, subprocess and filesystem. Inventory dependencies/licenses/versions and credible vulnerabilities; do not auto-upgrade in a refactor without compatibility proof. ASan/UBSan where supported, TSan for appropriate development target, MSVC diagnostics and compiler warnings; track unsupported configurations explicitly. Focus resource ownership/lifetime, cancellation, races, queue bounds, lock order, file descriptors/handles, crash recovery and transaction atomicity. Inject disk-full/permission failure, killed process, malformed/huge JSON, symlink traversal, timeout and provider refusal using dev fixtures; no production provider calls. Preserve refusal behavior; distinguish approved defects from behavior-preserving refactor. W15 requires separate approved contract to bound/withhold long redaction input; demonstrate privacy and latency without leaking input. No credentials, raw transcripts, private local paths or private source PDFs in public artifacts. Require no unresolved critical security or evidence-integrity finding before stabilization; lower risks require documented owner disposition.

## 9. Final phase — formal documentation modernization

The exact approved design is [docs/lab/process/documentation-modernization.md](https://github.com/Coastrnaut/MidiGenesis/blob/888126a7e4446562675135d4e3d059c485e34137/docs/lab/process/documentation-modernization.md). It is not superseded in technical scope. Its 15 approvals (DOCMOD-01..15), all 60 planned rows and formal acceptance remain, now all implementation deferred to phase 7. Prior CLEAN additive work stays; reconcile, don't redo. Native C++20 inventory/extraction/validation (reuse repo_check/mg_ledger/shared utilities; provisional mg_docs only if needed), Sphinx + MyST + Sphinx-Needs, arc42/ADRs/Diátaxis, deterministic structured extraction. Isolated pinned Python renderer only; normal builds no renderer. Independent docs CI precedes physical moves; public GitHub Pages/versioned PDFs require separate publication approval. AI editorial autonomy only for eligible content; no AI-generated extraction/status. No second source of truth, no new gate bypass, no edits to frozen/gated paths/bytes. Annotated archive tag before physical migration with owner approval, history preserved; migration catalog records original commit/path/blob/SHA, destination, consumers, owner, approval, rollback and status; read-only staged views link original.

### 9.1 Eleven volumes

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

Each volume has an introduction, contents, source revision, version, status, provenance and cross-references. One authoritative source per fact; do not create a competing constitution, ledger or manuscript. Preserve the MG-255 discovery guide. Curate scientific views without changing original records. Distinguish observed, design rationale, exploratory, proposed and untested; simulated reviews are not human peer review.

### 9.2 Cleanup crosswalk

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

### 9.3 Complete original DM ledger, final-phase only

DM-001..010 may use prior read-only findings, but no activation/physical work before F07. Preserve all dependencies; DM-055 precedes DM-054, DM-060 audit before publication, DM-057/058 require separate authorization. DM-059 workflow activation requires owner approval. DM-060 validates unpublished candidate outputs. The source plan's AC register remains binding; section 10 adds cross-phase requirements. R8-55 and G02 complete active caller/navigation updates here.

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

## 10. Measurable acceptance matrix and decision checkpoints

| Gate | Mandatory evidence / pass criterion |
|---|---|
| Freeze activation | Actual accepted MG-769 record; all preconditions and exact frozen candidate independently verified; no pending Round 7 falsely counted |
| Isolation | Zero shared writable experiment roots, binaries/caches/credentials/ports; zero unauthorized experiment/network calls; resource limits/abort proof |
| Protected integrity | Zero changes to frozen paths/bytes and registered identities; same 42 entry hashes; zero holdout enumeration/access; no history rewrite |
| Census | 100% authorized tracked paths classified or explicit unknown; LOC/bytes and test-to-code ratios with commands, exclusions, SHA |
| Architecture | Every eligible active historical round term removed or cataloged exception; no unexplained dependency cycle or unauthorized production historical doc dependency; public contracts preserved |
| Refactoring | No observable behavior changes outside separately approved defect contracts; old/new deterministic fixtures and failure parity |
| Testing | Every required old assertion mapped; 100% required mutation groups retained and killed; no lost critical line/branch coverage; overall comparisons with denominator disclosed |
| Fixtures | Archived original tarballs/manifests/hashes, immutable locator cited, every mutation group represented; no protected changes |
| Test selection | Planted dependency changes select all affected tests; unknowns trigger full suite; independent full gate still required |
| Performance | Representative median feedback at least 2x faster; full-gate substantial improvement measured against locked baseline (proposed >=25% threshold); no hidden skips, no inflated resource usage |
| Oracles | R1–R7 and amendments, separate context/methods, independent goldens/pins, full parity/mutation proof and research signoff |
| Native tools | All active non-exempt Python retired only after proof and authorization; native product build/test without Python; approved exceptions precise |
| Security | No unresolved critical/high evidence-integrity, credential or reliability blockers; supported sanitizer/mutation results and documented limitations |
| Docs | All 11 volumes, structured traceability, authoritative sources, protected byte/path checks, every moved path cataloged and no unresolved consumers, no publication leakage, independent CI and restore test |
| Integration | Window closed, runs recorded, evidence pack and research reconciliation complete, current main reviewed, exact integration candidate full required gates/platform CI and independent reviews, explicit owner approval |

Every feature has entry/exit gates; failed metrics produce a blocker/disposition, not a waiver by PM. Record before/after values, exact SHA, toolchain, logs and independent reviewer. Feature completion does not imply science validated. No scientific claim beyond registered evidence. For final main integration use a normal merge/PR, compare against latest main, re-run full exact candidate checks if base changes, no force push or merge conflicts auto-resolved in frozen paths. Tag/release/publication separately authorized. If no owner approval, stop with ready-to-review branch and certificate.

## 11. PM operating model, risks and recovery

PM is sole orchestration coordinator: maintain live feature crosswalk (planning ID → MG ID, dependency, role, branch, path locks, state, evidence, blockers, activation), resume from actual Git and ledger after every context reset. Lead owns gates/merge to integration; architecture/core/build/QA agents handle disjoint feature slices; Mac agent owns dev platform and sends exact commits; security agent independently audits; research lead controls scientific contract, oracle source review and research-owned deletions; experiment operator controls all experiment resources; independent QA reviews actual artifacts, not agent claims; documentation lead activates only phase 7, publication agent only after approval. No parallel writers on same files. Use existing Claude Desktop sessions/roles and build token; no duplicate sessions, no unsupported shell capability assumptions. Handbacks include exact branch/commit, paths, checks, logs, pending issue, next action and whether gate held. PM does not mark passed from prose, ask only unresolved contract decisions and preserve earlier decisions. Stop affected feature if authority conflict, missing baseline, unknown consumer, mutation escape, freeze/resource violation, CI regression, license/privacy issue or behavior drift. Park and continue genuinely independent eligible work; do not unblock by changing thresholds or tests.

Principal risks: experiment starvation (resource caps/abort), hidden runtime docs dependency (graph and planted dynamic discovery), test reduction conceals regression (assertion/mutation mapping), oracle correlated bugs (R1–R7), float/runtime drift (pinned rules), old paths cited by frozen sources (retain immutable originals/aliases), id exhaustion (verified ledger bootstrap), branch divergence (no force/reset, reviewed forward merge), archive loss (fixed hash/restore), network leakage (offline/caps), premature docs migration (F07 checkpoint). Old schedule estimates and file counts are not deadlines. Record all open defects in appropriate ledger without implementation until approved. Existing MG-769 pending is the immediate implementation blocker; current plan is the only requested change.

## 12. Single Claude Desktop PM orchestration one-shot — copy from here to end

```text
You are the MidiGenesis project manager in Claude Desktop, not an autonomous experiment operator. Continue the existing PM/engineering/research sessions rather than starting duplicate roles. Read this Round 8 master plan from origin/round8/refactor at docs/lab/engineering/rounds/round8/round8-master-plan.md, and read the exact pinned source register then current live revisions: round8-inventory-draft.md, post-experiments-sweep.md, clean.md, docs/lab/process/documentation-modernization.md, steer.md, research oracle-independence.md and inventory-review.md, root CLAUDE.md, constitution, current ledger, Round 7 amendments/Track B, MG-769, reproduction rules, equivalence checklist and role runbooks. Verify available Git, Spec Kit skills, build tokens, connectors/tools and role communications; use installed exact commands, never fabricate capability or results. Reconcile live main SHA and integration head, actual dirty work, experiment operator and resource state, gate records and approved owner choices. Do not repeat approved questions. All 35 Round 8 approvals and earlier decisions remain binding. D08 mapping remains unresolved; never invent it.

This branch presently contains planning only. Until independently accepted MG-769 freeze, do not implement, allocate features, create feature branches, change ledger or consume build resources. Preserve existing Round 7 work. After acceptance, only isolated unrelated approved work may start; keep sweep and all evidence/research tooling ports deferred until the paid window ends AND runs of record are recorded; research ports also wait for evidence pack/results red-team and independent authorization. The recorded cutoff is Dec 12 2026 23:59 EST, subject to later authorized changes. No main implementation or build-input merge during evidence window. No sweep preparation branches. Do not access/list/hash/copy protected holdout or backup or sealed inputs: prune before traversal, use explicit development-only allowlists. Do not execute experiments, spend money, call live providers or edit any experimental input, registered text, frozen.json, decision rules, seeds, manifests, prompts, results or frozen contracts. Windows MSVC sole run-of-record; Track B frozen checkout. Linux/macOS dev only.

When eligible, establish one round8/refactor integration branch with per-feature round8/<MG>-<slug> branches and separate worktrees, build caches, outputs, temp, credentials, ports and resource caps. Preserve the existing planning commit and integrate only authorized current main changes by normal Git operations. Coordinate with experiment operator; start one low-priority slot, increase only with approval, stop engineering upon resource pressure. Never stop experiments, bypass build token, overwrite operator artifacts, force push or reset another agent's work. Verify clean explicit allowed paths and protected digests before every change. Read exact approved baseline and capture ledger/source hashes and branch ancestry. No implementation on main.

Build the live crosswalk from sections 6.1–6.3 and 9.3. Keep all A–G, R8-01..55, W01..16 and DM-001..060 records with disposition, dependency, source and real MG mapping; do not create arbitrary count ceiling. Use approved ledger mechanism and verify four-digit bootstrap/predecessors; if early activation cannot safely allocate IDs without closing research amendments, restrict to read-only planning until resolved. Preserve historical IDs, no double allocations or retroactive pass. Reconcile already completed items, archive completed one-offs with original path/commit/hash/report, only migrate active tools. Allocate additional scoped features based on measurements. For each distinct migration or behavior contract, perform full installed Spec Kit workflow (verify exact skills; specify/clarify/plan/checklist/tasks/analyze/implement plus prescribed gate workflow), pin allowed inputs and paths, non-goals, predecessor gates, measurable acceptance, independent verifier, failure/mutation cases, rollback and documentation acceptance. Group mechanical moves only where same contract; separate move-only and functional edits. Never retrofit gated specs/tasks; use amendment rules. Require separate approval for any defect fix, including sweep items changing behavior; no silent scientific contract change.

Phase 1 census: first-party production and test LOC/bytes, generated/vendor/docs/specs separately, ratio of tests to production code, test registrations vs cases, dependency/include/link/runtime/glob graph, code hotspot complexity/coupling, compile trace, CMake configure/build/link/test profiles, coverage and critical mutation baseline. Lock representative development feedback benchmark, toolchain/preset/resources and sample protocol. Report raw logs, medians and denominators. Phase 2: stable subsystem boundaries, core Qt-free, explicit resources/, common JSON/filesystem/hash/process/schema/error utilities, no oracle contamination; eligible active round terminology removed with compatibility map, refactor large cpp files by measured cohesion/coupling/build impact, verified unreachable code only. Preserve behavior and all protected paths. Phase 3: capability-based r6/r7 test organization with protected originals, assertion/requirement maps, parameterization/batching, deterministic fixtures, native governance shared inventories/cache, dependency-aware targeted checks and mandatory full gates plus extended verification. Do not shrink MG-976..982 fixtures until W16 eligible; archive originals/manifests/SHA at fixed private location/named commit, cite Round 7 equivalence report, preserve each assertion and mutation group. Defer blocked steps without falsely closing gates. Phase 4: profile/optimize CMake targets/includes/link/test scheduling, no unsafe FP flags, compare at least 2x representative feedback goal and substantial full gate improvement against locked baseline; report failures, do not weaken tests. Maintain Windows/Linux/macOS supported dev gates.

Phase 5 only after stricter closure: execute eligible sweep and active migration features; original inventory details and research amendments binding. W07 registered stage change needs separate research/owner ruling, never rewrite old protocol. W11 never merge platform/macos-arm64; verify unpicked changes and get separate deletion confirmation. Use short C++ entry drivers over mg_evidence, preserve O9/O10 call order/count, loop behavior and all pins. D/S/P only; I only intermediate as explicitly contracted, no evaluation or holdout. Old-side proof and group equivalence before removal; research independently reruns D workflow and commits eligible retirement with all-output equivalence for hashed/cited tools. Stats oracle not translated from stats.py or product; separate author context forbidden product source, alternative algorithms, no product headers/links/constants, pinned hand-checked goldens, both Python and C++ parity/mutations, R1-R7 research review. Theory oracle faithful independent-reference port allowed without product source. Same-machine bit equality, cross-runtime rule 2a/C42 limits and runtime version; bootstrap index-based exact/BCa tolerance and independent seeded Monte Carlo checks. Never widen tolerances. Generator retains 42 exact entry hashes and frozen registration bytes. Paper v1 studio stats parity; discrepancies disclosed, never overwrite historical numbers. Separate opt-in mg_paper_net with caps/host allowlist/secure key/redacted logs/recorded tests; no live calls. Exempt only required Spec Kit, Ableton, frozen contracts, isolated Sphinx. Native regular build/tests no Python.

Phase 6: independent security/dependency/license, sanitizers, ownership, concurrency, privacy, credentials, crash recovery and fault injection. Run full branch/platform gates, compare deterministic outputs, protected hash/path checks, coverage/critical mutation and every assertion, independent research review. Stabilize architecture/test contracts; F07 signoff. Only then activate final phase 7. Implement all applicable DM features and CLEAN dispositions using C++ extraction + Sphinx/MyST/Needs; arc42/ADRs/Diataxis; 11 volumes, canonical handbook/steering/role contracts; read-only frozen views, deterministic requirements/API/catalog/traceability/test summaries, isolated renderer, archive tag/crosswalk/rollback. Preserve history, old exact paths/bytes and negative results. Reconcile already completed path moves and dynamic callers, no repeat moves or unreviewed deletion. Mandatory independent docs CI precedes approved physical migration; no private PDF/transcripts/credentials/holdout exposure; publication separately approved. If any new engineering changes required after F07, return to phase 6 and re-certify then repeat documentation verification. Documentation is last implementation phase.

At each feature handback collect exact SHA, path diff, commands, raw logs+hashes, test counts, assertion/coverage/mutation map, old/new comparison, timing, resource usage, independent reviewer and rollback. Update authorized ledger only after actual required gate passes; canceled/skipped/failed is not pass. Continue disjoint authorized work while blocked, never bypass an authority gate. Re-read actual Git and ledger after context reset; preserve all role rules and live work. Final readiness requires paid window closed, recorded runs, evidence reconciliation, full exact candidate verification on required platforms, independent engineering/research/docs reviews, protected diff zero and current main comparison. Present a single readiness certificate and wait for explicit owner merge approval; no implementation or automatic merge on main, no publication without separate authorization. Report blockers, decisions, metrics and exact commit links truthfully. End with next eligible feature or stop condition, not a claim of future asynchronous work.
```
