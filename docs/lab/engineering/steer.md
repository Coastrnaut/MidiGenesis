# MidiGenesis engineering steering — 2026-12-08

**Status:** owner-approved decision codes and engineering coordination plan, refreshed for the last gate and MG-769 freeze transition on 2026-12-08 evening EST. Engineering-owned; PM orchestrates execution across existing roles using the single one-shot in section 10. Not a freeze record, protocol amendment, new feature activation, budget approval, or release authorization. Read live state before execution. Sections 8–10 supersede stale operational status and inconsistent earlier implementation suggestions, but preserve all binding owner rulings and scientific contracts.

## 1. Authority, decision register and precedence

Owner instruction, 2026-12-08 Eastern:

> Approve these 20 MidiGenesis steering decisions: 1B, 2C, 3B, 4B, 5B, 6B, 7B, 8B, 9B, 10A, 11B, 12C, 13B, 14B, 15B, 16B, 17B, 18B, 19B, 20B. Refresh the latest repository state, develop the comprehensive pre-freeze and post-freeze engineering steering document at docs/lab/engineering/steer.md, include detailed implementation priorities, role-specific instructions, acceptance criteria, dependency sequencing, and copy-ready Claude Desktop one-shot prompts. Preserve prior approved decisions, protected research protocols and active engineering work. Commit the document to the repository.

The original twenty-question option text was not recoverable from the available conversation history. The codes below are verbatim approvals, **not a reconstructed mapping**. PM must retrieve the original question/options from the originating owner conversation and append an exact mapping with provenance before relying on any option for a new action. Do not ask the owner to reapprove an already documented choice. Until mapped, continue the independently authorized active work below; do not infer permission for new scope, spending, protocol changes or publication. The operational priorities in this document are steering recommendations derived from repository contracts, not invented definitions of these choices.

| Decision | Approved option | Semantic mapping |
|---|---|---|
| D08-01 | B | Recover original option text |
| D08-02 | C | Recover original option text |
| D08-03 | B | Recover original option text |
| D08-04 | B | Recover original option text |
| D08-05 | B | Recover original option text |
| D08-06 | B | Recover original option text |
| D08-07 | B | Recover original option text |
| D08-08 | B | Recover original option text |
| D08-09 | B | Recover original option text |
| D08-10 | A | Recover original option text |
| D08-11 | B | Recover original option text |
| D08-12 | C | Recover original option text |
| D08-13 | B | Recover original option text |
| D08-14 | B | Recover original option text |
| D08-15 | B | Recover original option text |
| D08-16 | B | Recover original option text |
| D08-17 | B | Recover original option text |
| D08-18 | B | Recover original option text |
| D08-19 | B | Recover original option text |
| D08-20 | B | Recover original option text |

PM 2026-12-08 ~16:50 EST: searched all local session transcripts; source not found; mapping unresolved; no option is relied on for new action. Owner 2026-12-08 ~16:52 EST ("all recommended", PM options list item 4): leave the D08 mapping unresolved unless the original question text is supplied. Reviewed by the engineering lead before commit.

The separately numbered December 6 decisions remain binding, with their later explicit amendments:

| Decision | Preserved direction |
|---|---|
| D06-01C | Hybrid AI/procedural symbolic architecture; bounded measured claims. |
| D06-02B | Engineering gate plus independent scientific-readiness review. |
| D06-03B | Preserve registered studies; separately register stronger follow-ups. |
| D06-04B | Matched-budget LLM follow-up; RP-031 exploratory only within existing authorization. |
| D06-05B | Independent symbolic-analysis oracles and negative controls. |
| D06-06B | Retain 20 claims and 80 reasons; fixed 4–6 central claims in narrative. |
| D06-07B | Transparent evaluation regardless of result; no significance hunting. |
| D06-08C | Independent physical host reproduction and supported alternate toolchain/OS. |
| D06-09B | Isolated unrelated engineering during frozen evidence window. |
| D06-10B | Album-level contribution secondary, bounded to computational evidence. |
| D06-11B | Targeted literature review, counterevidence and closest prior art. |
| D06-12B | Mechanism-first future research, separate activation. |

Source: [December 6 steering](../agents/steering/2026-12-06.md). Later owner amendments take precedence: finish all engineering Round 7 MG-898..993 **before** MG-769 and experiments; Linux x64 secondary; macOS arm64 development platform; Windows x64 remains sole run-of-record platform; orchestration and test harnesses migrate to C++, including all 41 in-process entry tests scheduled last. The research Round 7 study remains a separate post-freeze proposal, not activated. Respect the integrated platform-chain batch-gate exception exactly as defined in CLAUDE.md, not as a general permission to skip gates.

Authority order: actual owner instructions and authorized amendments; constitution and CLAUDE.md; active specs, ledger and engineering plan; immutable experiment contracts and research-owned rules within their domain; this coordination document. Conflicts are reconciled by PM and relevant lead, never by silent rewriting. Earlier historical scope/status counts are not current. Keep MIT license and existing attribution conventions.

## 2. Pinned review and limitations

Reviewed main at [6123ea6d47252611e83bd8dfb8485c89fc7518eb](https://github.com/Coastrnaut/MidiGenesis/commit/6123ea6d47252611e83bd8dfb8485c89fc7518eb), 2026-12-08 16:19:03 Eastern. Ledger at that SHA: **993 features, 918 pass, 72 pending, 3 blocked**. Gate GF on 8c7c48f00 reports 2001/2001 full and 917/917 core, no known-flaky. MG-962 and MG-970 recorded pass. The 97 ordinary MG-769 predecessors pass; later preconditions still govern. MG-769 itself pending. This is a repository evidence review, not a new build/test run. No private outputs or holdout were inspected; no full source/test audit or independent test execution performed. Tree inventory and targeted governing files reviewed; agents must inspect feature specs and current evidence in full before implementing.

Pending: MG-769..827 (59 freeze/evidence/reconciliation records); MG-896; MG-944,947,963–965,976–982 (12 Round 7 records). Blocked: MG-010,135,876; verify actual blocker records and leave honest. MG-876 expressly deferred beyond R6, requires lawful primary-source verification of 24 profile values; keep as profile refused until verified. MG-896 is deferred per earlier steering, not an implicit waiver or freeze blocker; check current ruling.

CI observation: macos-ci 48163858040 and linux-ci 48163858331 on 6123ea6d4 in progress; windows-ci 48158319104 on eebd8b60c in progress. Recent runs cancelled by superseding commits; cancellation is not a failure diagnosis or pass. Verify all three green for the actual candidate, with exact SHA, not a badge from older code. Do not claim macOS compatibility solely from historical [Mac report](../macos.md), which predates platform authorization; reconcile current branch and actual CI.

Read at startup: [autocreator](autocreator.md), [Round 7 plan](rounds/round7/round7-plan.md), [amendments](rounds/round7/amendments-2026-12-07.md), [Track B](rounds/round7/track-b-runbook.md), [reproduction rules](../paper/v2/reproduction-rules.md), [prior steering](../agents/steering/2026-12-06.md), [readiness template](../agents/steering/freeze-readiness-template.md), [equivalence checklist](../paper/v2/equivalence-checklist.md), [future research design](../agents/steering/round7-research-design.md), root CLAUDE.md, constitution, .autonomy/ledger.json, role runbooks and live local trackers. Inspect actual branches, slots, gates, task amendments and CI; no stale branch checkout/reset.

## 3. Execution graph and priorities

P0 = freeze blocker; P1 = authorized evidence sequence; P2 = isolated/deferred product work; P3 = separately proposed research. Existing feature dependencies are authoritative. The table adds coordination edges, not ledger mutations.

| Work | Prerequisites | Owner / exit |
|---|---|---|
| P0-A reconcile snapshot | Fetch main and active branch heads, identify dirty work and gate tokens | PM + lead: live state, no duplicate agents |
| P0-B finish MG-944/947 | Existing stats/CLI prerequisites, old-side proof | Engineering + independent research acceptance |
| P0-C close MG-963/964 | MG-962 pass and per-feature dependencies; preserve baseline | Lead: both wrapper halves, complete tasks, actual gate records |
| P0-D close MG-965 | MG-963/964 pass and later prerequisites | Lead: removal proven, amendment tasks complete |
| P0-E close MG-976..982 | Migrations and MG-967..975, existing last-wave ordering | Test lead: all 41 converted or already evidenced as specified |
| P0-F platform and candidate audit | Integrated platform chain and all Round 7 records accepted | Lead: Windows byte identity, three green CI configurations |
| P0-G evidence rehearsal + independent review | Same candidate, all preconditions | Engineering/research separate certificates; PM reconciles |
| P0-H MG-769 freeze | P0-A..G complete, actual MG-769 contract | Authorized Windows lead: one detached freeze record |
| P1-A official experiments | Frozen build, registered inputs and run-specific preconditions | Authorized operators: immutable records |
| P1-B evidence pack, reproduction, grading | Valid Windows record and prescribed dependencies | Research + lead: Track A/B, E26/E39, MG-827 reconciliation |
| P2 product maintenance | Isolated branch/resources; merge only after evidence closure | Lead: no frozen-input drift |
| P3 future mechanism studies | Actual R6 outcomes, new protocol, owner activation/funding | Research: proposal only until approved |

### 3.1 Close remaining migrations before deleting legacy code

MG-944: E56 recorded-arm reanalysis and E58 recorded-plan drift. MG-947: E13 telemetry census, E60 stale-base refusal, E14 mocked provider faults. Both remain pending at the snapshot. Check each actual feature task and old/new path, per-entry allowed fixture class, method binding, constants census, output and failure parity, argv/order/count per unit, manifest hash/run-id integrity. For intermediate-only I inputs no statistic, interval, p or outcome may be computed. No S estimate in report/message. Reject unlisted, missing, extra, reordered, wrong-run or hash-mismatched file. Retain old realization variant until proven identical. Research reviews path-map rows and per-entry evidence, no guessed equivalence or retroactive report. Never change registered text to reflect a new source path.

MG-962 is recorded pass but any subsequent affected change must retain its evidence validity. Do not delete old-side implementation or fixture baselines before required comparison. If old-side baseline is missing, recover the exact approved historical revision in a separate clean worktree; do not recreate expected outputs from the replacement. Use only allowed D/S/P/I classes per checklist. Do not amend passing frozen specs; use numbered amendment machinery and later gate if appropriate.

MG-963: both run_experiment.py slim and studio.py forwarding (plan sub-id MG-963b) complete in a gate containing both. Match argv, exit codes, stdout/stderr, refusals, operator replay; governance.r7_thin_wrappers and duplicate-check guard. MG-964: evidence.py thin wrapper for run-all/cleanroom/reproduce/release; journal resume and canonical bundle parity; dev dry-run byte identity excluding explicitly mapped record identity fields. MG-965: only after MG-963/964 records pass and actual additional prerequisites (914/917/927/962 plus ledger list). Close amendment 001 T007–T009/T013, old-side baselines and residual removal; no direct stats.py imports from entry analysis, parity for all methods; retain permitted independent oracle and citations.py; 50–120 line scripts or named justified exemptions. Run exact tests in acceptance contract; no weakening thresholds.

MG-976..982 convert remaining fixture-fed test groups: 976 E02/06/17/29/59/43; 977 E63/57/52/31/03/64; 978 E01/07/44/51/42/47; 979 E48/49/39/50/56/58; 980 E04/32/05/08/09/11; 981 E10/60/14/15/26; 982 E34/35/36/41/46/65. These are the 41 in-process conversions. Preserve CTest name, labels, timeout, RUN_SERIAL, cwd, skip honesty, pass condition, all pinned cases and expected fixtures. Prove old/new mutation failures mechanically with unchanged planted count; assertion map one-to-one, never fewer; residual Python census equal or justified per-site, not a blanket deletion; independent expected values (hand-written, pinned, external test oracle), no circular test. Run each T3 exact assertion and no-peek guard. Do not implement generic mock studio; use real CLI recorded inputs and tiny failure stand-ins only where authorized. Keep task/gate/ancestry truthful: GF checks attached to pending features do not satisfy incomplete tasks; record passes in dependency order using actual gate revisions.

### 3.2 Platform and deterministic behavior

Windows MSVC remains primary; Qt-free mg_core and evidence logic; no Qt/network dependency in core. Use existing CMake presets and build-token limits. GCC/Clang Linux x64 and AppleClang macOS arm64 development builds follow current platform contract. Keep platform differences behind narrow seams (process/env, credentials, project locks, MIDI and dynamic loaders). Refuse unsafe credential storage; no plaintext fallback. No MinGW, Python GUI, new music model, telemetry or unapproved provider calls.

Windows outputs byte-identical across portability fixes; no fast math, no native-architecture optimization or FMA changes contrary to rules; deterministic full-key tie ordering, specified RNG draw order and resampling, canonical float formatting. Use only dev fixtures in Linux/macOS CI. Respect the approved integ/platforms combined gate workflow and Mac branch platform/macos-arm64 ownership; Mac Studio agent pushes only its branch and communicates exact patches to lead. Do not duplicate already landed work. Verify current integrated chain, C45..49/C53/C54 and macOS test fixes as appropriate, rather than reopen automatically. Record compiler/Qt/CMake versions, flags, failures, canonical note and SMF hashes; verify Windows, Linux and macOS CI green for candidate. A cancelled CI run requires actual evidence, not a waiver. No additional platform or package-release commitment.

### 3.3 Spec Kit and gate procedure

Reuse existing slots, actual installed Spec Kit workflow and feature bindings. For each unfinished ID read its spec.md, plan.md, tasks.md, amendments and current ledger scope; execute only missing work. Where a new authorized spec is required, follow installed /speckit.specify, /speckit.clarify, /speckit.plan, /speckit.tasks, /speckit.analyze and /speckit.implement (verify available commands and repository wrapper syntax; do not create duplicate feature IDs). Capture red/green and targeted checks, complete task evidence before gate, then lead-controlled integration and ledger pass. Reconcile spec and evidence ancestry; use mg_ledger validate, evidence, owner-review --write as established; never hand-edit generated reports or identity fields. Scoped commits and pushes per runbook; no force push, reset or stash another agent's work. Reserve MG-994..999 per active ruling, no consumption by this document. Routine reversible choices documented, genuine blockers parked individually while independent work continues.

## 4. Freeze certification: go/no-go

Do not open/list/copy/hash holdout or its backup to certify readiness; use committed seal metadata only. No registered experiment on registered inputs before authorized freeze. Research-owned checklist and frozen byte hashes are binding; D/S/P/I use per row only. Keep 42 entries, primary family 17, all arms, estimands, units, methods, seeds, thresholds, failure rules, pre-run notes and grading rules intact.

Engineering certificate: all ordinary and later authorized preconditions including MG-894/895/897 and MG-898..993 pass; verify MG-890/891 and parser ruling, current amendment list, no unresolved freeze-critical finding; actual candidate descends from required revisions; three green platform CI, native Windows gate, core Qt-free; evidence build preflight and planted wrong-build refusal; no unapproved source drift, adequate disk/resources and isolated outputs. Use actual MG-769 spec including T015, build-freeze --check-only only if available and as contracted, no premature build/write. Rehearse journal resume, reuse key refusal, missing-method, invalid-input and manifest checks on dev fixtures only.

Research certificate: independently verify Track C equivalence and path map (including O10, T1–T3 and residual tests), stats parity per MG-721 including machine-of-record rounding rule, frozen hash and no-peek audit, existing controls, endpoint definitions and missingness. Specifically review E02 floor, E29 ties, E43 independent n, E17 exact count, note identity, MG-890/891 scope and defined cadence; E03 ENERGY on separate dev fixtures, E51/52 independent reference status, E59 control and MG-895 parity, E64 fixed input rule, E26/E39 requirements. Check E44 four families and 480 rows. No power or equivalence overclaim. Classify findings freeze blocker / run blocker / limitation / future study. Non-estimability or limited sensitivity alone is not a blanket blocker.

PM: use companion readiness template, same candidate SHA and driving-tree references, independent sign-offs, changed-path impact review after any intervening source change. No freeze based on test totals alone. Hold official run if candidate differs materially or CI not green; do not stop independent authorized work. If already frozen, audit actual record and never redo silently. Owner approval needed only for genuine new authorization, not routine corrections.

Authorized Windows lead executes MG-769 once using its exact contract, detached worktree at candidate SHA, three named configurations and full compiler flags; fp-fast-probe /fp:fast only there; record parser merged/excluded and binary hashes (informational where contract allows rebuilt binary difference). Run governance.r6_evidence_build_record, after_products and configurations checks; verify planted wrong_build refusal and matching rebuild acceptance. Keep frozen record and inputs immutable. Any actual deviation goes through formal dated process; no silent re-freeze.

## 5. Post-freeze evidence and research

Priority is registered evidence on Windows machine of record using the frozen source, recorded compiler, presets, driving tree and manifest. Follow MG-770..827 actual dependency graph; MG-785/E17 also waits on MG-890/891. Use mg_evidence journal and resume controls as implemented; retain every attempt, stdout/stderr, exit status, inputs/hash, unit count and raw artifacts in approved custody. No synthetic or mock result passed off as a live model. Technical failure distinct from scientific null. Record not_run as blocker where spec requires, not_estimable with reason, support, null, contrary, check/census, reanalysis and by-construction separately. Raw and adjusted p, effect/CI, achieved n/MDE and failure denominator; apply exact frozen 17-primary Holm and v2 grade rules, no replacement fixtures, selective rerun or hidden exclusion. Six-reason target not a pass or publication criterion.

Reconcile E26 repeatability and E39 raw-table evidence with frozen rules; no unsupported scientific claims from software test counts. MG-827 requires actual full gate and every Round 6 record passed or not_applicable with reason, no blocked Round 6 record, each experiment result with outcome, and governance/docs tests. Never mark done on prose alone.

RP-031 exploratory pilot only under existing authorized hard cap USD 40 within combined budget; no spend before MG-769, pin served/requested model, dry-run cap/rollover, prior protocol and custody, no significance test or family inclusion. If resources unavailable, report limitation; no new spend or substitution authorized. No human participants, listening study, subjective ratings or musical preference claims.

Track A independent physical Windows host with same source and allowed inputs; distinguish repeatability from reproduction. Track B Linux same commit, no patches, after Windows record exists; linux-gcc configure/build/test per runbook, compare using mg_evidence bundle/equiv commands. Track B note hashes and statuses exact; other tolerances as reproduction-rules.md, not changed after output. SMF writer differences reported per contract, audio out of scope; library_unspecified mismatch not a pass. macOS development results not official reproduction without separate authorized protocol. Private MidiGenesis-out holds approved full outputs/diffs; public repo only permitted hashes and report, not protected artifacts or transcripts. No copying holdout to new host without existing custody authority.

Research lead maintains all 20 claims/80 reasons and fixed central narrative; distinguish external scholarly evidence from local experiments and exploratory results. Apply grade branches without tuning; disclose limitations, negative results, power, scope and disagreement. Fact-check, red-team, direct source verification and audit complete before proposing publication. No submission, public release, redistribution or license expansion authorized. Keep manuscript and research files research-owned.

## 6. Isolated post-freeze engineering queue

The following is prioritization, not activation. Keep main frozen-input compatible until evidence window closure and approved merge. Separate worktrees/build roots/output directories; prioritize registered jobs and avoid timing contamination. Do not reassign active agents or reset timers. PM records resource conflicts and yields compilation capacity to experiments.

| Priority | Proposed work | Dependencies and acceptance |
|---|---|---|
| P2.1 | MG-896 unified CLI/GUI consent | After existing deferral lifted; migrate recorded consent both directions, never grant silently, planted absent consent stays absent, audit parity |
| P2.2 | MG-876 verified key profile | Lawful full-text source, verified table/page/DOI/24 values and independent checker; Pearson modes unchanged; no inferred values |
| P2.3 | Portability follow-ups | Actual Track B and macOS findings; isolated patches, regression matrix, no rebranding mismatch as reproduction |
| P2.4 | GUI composition workflow polish | Existing Qt Widgets/accelerated layered piano roll, AI-first and DAW workspaces; keyboard/accessibility and dev-fixture regression, no human study |
| P2.5 | Persistence and provider hardening | Existing project directory/archive, branching revisions, atomic saves and optional encrypted local transcripts; fault injection, rollback, per-agent provider consent, no silent fallback |
| P2.6 | Packaging and maintainability | Existing release/license reviews, reproducible package checks and protected public-facing docs; no release without owner authorization |

Preserve guided/collaborative/autonomous composition modes, per-agent provider choice, deterministic plan realization, track/chord/note locks, durable transaction/revision history and offline defaults. Keep canonical plan/score state, documented migrations and recovery tests; no unrelated architectural rewrite during evidence work. User-facing improvements must not modify measurement inputs or frozen results. Future feature scope requires normal Spec Kit/ledger approval, not arbitrary IDs. Post-freeze merge gates revalidate full tests and archived evidence remains traceable to original SHA.

Research Round 7 proposal: after actual R6 results and limitations, prioritize plan-first vs direct notes vs engine-only, specialization under matched budgets, tool grounding, plan/seed sensitivity, localized repair vs best-of-N, independent oracle validity, section structure, secondary album structure and reproduction. Use new development and separately sealed evaluation data, prospective registration, independent units/controls, matched tokens/time/repair budgets, effect size/MDE and predeclared analysis. No human research, no paid calls without existing or new explicit authorization. See separate approved-direction research design; no new experiment IDs here.

## 7. Role-specific operating contracts

Engineering lead owns implementation, specs, ledger, build token, roster, integration, gates and engineering certificate. Verify actual feature completeness and dependency order, never record pass on attached tests alone. Delegate disjoint work; no slot reassignments without reconciliation. Mac/Linux specialists own scoped platform patches and dev reports; no official runs or direct pushes to main outside lead workflow. Test specialist owns independent oracles, mutation matrix and evidence; research independently reviews equivalence. Research lead owns research branch, path-map review, scientific certificate, protocol and manuscript; no engineering-path edits outside authorized coordination. PM owns decision provenance, cross-role reconciliation, 30-minute heartbeat/45-minute stall rule per existing tracker, Eastern reporting, blockers and escalation. No duplicated agents, changed schedules or global pause. Actual owner remains sole authority for new spend, publication, releases and protected protocol exceptions.

Each handoff: role, time Eastern, source and branch SHAs, active feature/slot, dependency states, changed paths, test command/exit/count and evidence hashes, remaining tasks, risk/blocker class, next safe action, owner-only decisions. Distinguish observed vs inferred. No secrets, prompts containing protected data, or synthetic estimates. PM updates existing tracker instead of creating a competing ledger. Do not add AI attribution or co-author trailers; no force pushes. If a real blocker arises, isolate it and continue independent authorized work.


## 8. Final gate and freeze transition — independent engineering review (2026-12-08 evening EST)

The owner reports the last gate is running and requests a deep pre-freeze risk review, then directs that **one PM one-shot orchestrate all steering**. This is a transition to controlled experimental operations, not a new development round. Do not interrupt the running gate for this documentation update. The PM is the coordination authority, not a substitute for engineering acceptance or independent scientific review. The owner retains authority for new scope, spending, publication, release, destructive operations and protected protocol deviations. Maintain the existing role boundaries, PM heartbeat, tracker, and build-token discipline. Drain existing engineering work rather than launching new features.

### 8.1 Snapshot, new evidence and limitations

Pinned review: [main 285dd7df1931b12bfddc310206024e7586937964](https://github.com/Coastrnaut/MidiGenesis/commit/285dd7df1931b12bfddc310206024e7586937964). Reviewed live ledger, earlier steering, research-lead handoff, working readiness report, MG-769 tasks and command contract, evidence-build-preconditions.json, post-experiments sweep, amendment queue, reproduction rules, recent commit patches and selected actual evidence-tool sources (tools/evidence/CMakeLists.txt, build_record.cpp, build_commands.cpp, runner_checks.cpp, entries/recorded.cpp; scripts/experiments/evidence.py and run_experiment.py). Targeted repository evidence and source audit, not an exhaustive line-by-line code audit or native build. Local gate output, private results, local keys and sealed material not inspected. The PM must refresh from the actual gate/candidate and resolve whether findings have already been addressed by active engineering.

Ledger at reviewed commit: **993 total, 918 pass, 72 pending, 3 blocked**. MG-769..827 (59 freeze/evidence/reconciliation items) pending, MG-896 deferred pending, MG-944/947/963–965/976–982 (12 remaining Round 7 records) pending. MG-010,135,876 blocked; preserve actual rulings. Merge [7f7f389a](https://github.com/Coastrnaut/MidiGenesis/commit/7f7f389af1f9ac6f935d956805b25c0a3475b5b2) reports MG-976..978 targeted 520 green tests and 43/20/44 old=new mutation cases, with explicit exceptions. This is not final gate acceptance. Windows cross-drive E05 harness fix e8e9bd6c follows CI failure 48192522761; macOS packaging invalid-byte search fix 0ad9dfa7 landed. CI for the requested snapshot returned macos-ci 48203680147, linux-ci 48203677401, windows-ci 48203677480 in progress; verify exact head SHA and conclusions independently. Owner reports the final local gate is running; this review does not know its exact ID, pinned revision or outcome.

The research lead handoff in docs/lab/agents/research-lead.md is a historical ~18:00 snapshot; newer approved deviation rows and commits take precedence. Research gets one existing session only, no subagents. The December 8 D08 semantic mapping remains unresolved by express PM/owner ruling; do not ask again or block freeze on it absent original wording. The separately approved documentation modernization stays read-only planning until the evidence window closes. No protected path moves or rewritten bytes.

### 8.2 Priority zero — freeze the measurement system as well as the music engine

These findings are not authority to edit product code while the final gate runs. PM assigns evidence collection to the lead and independent assessment to research. First use the actual candidate, existing approved dev-only rehearsals, static evidence and planted checks; classify unresolved material risks. Prefer verifiable operational containment to expanding scope. If a genuine blocker needs code, seek the smallest scoped fix through actual owner/amendment/gate authority. No registered inputs to prove a fix. Do not waive required gates.

**FZ-01 — Frozen evidence executable and helper provenance.** Confirmed source facts at the pinned SHA: scripts/experiments/evidence.py FREEZE_CONFIGS explicitly lists midigenesis, midigenesis_ws, midigenesis_ws_mcp and midigenesis_studio_core for release and fp-fast-probe, and two product CLIs for core-release; mg_evidence is not listed. freeze_build builds named targets and copies a Release folder; config_record records only listed CLIs. tools/evidence/CMakeLists.txt defines a separate mg_evidence executable and E15 poller subdirectory. Shared output location does not establish dependency or fresh-build provenance. run_experiment.py find_evidence searches --evidence-bin, MG_EVIDENCE, supplied bin paths, and then ordinary build trees; evidence.py forwards through the same resolver. tools/evidence/runner_checks.cpp validates the recorded product CLIs, not every executable used by the actual pipeline. Risk: stale or missing measurement processor despite correct frozen music-engine binaries. This is a source-level risk, not an observed detached-build failure.

- Engineering must inspect the candidate target dependency graph and approved detached rehearsal artifact inventory; verify every actual runtime executable (mg_evidence, necessary poller and other required helpers) is built from the exact candidate and correct configuration. Capture target/build log, source SHA, configuration, toolchain, path and SHA256 for each required executable. Include original-run executable hashes in private custody without changing the contract's matching-version rebuild criterion. Do not invent unsupported product version fields for mg_evidence.
- Verify explicit supported executable selection (--evidence-bin or MG_EVIDENCE as appropriate) for every wrapper and nested child; no fallback to a development build, stale environment override, PATH executable, unintended --dev-bin or --runner. Do not assume the same configuration is appropriate for all product calls; verify planned release/core-release/fp-fast-probe selection and correct evidence/helper path. Check actual executable inventory, no-send dev-only routes and missing/wrong-tool behavior. Log exact invocation and selected binary provenance without secrets.
- If the existing target-only freeze lacks necessary tools, use only a lead/research-reviewed same-candidate artifact solution consistent with the actual contract, or propose a narrowly authorized freeze-tool fix with affected gates rerun. A detached build containing all required tools and a proven no-fallback invocation chain are required for valid evidence handoff. Unresolved measurement-executable provenance is a recommended global freeze hold, not an existing automated test failure.

**FZ-02 — Freeze guard coverage gap.** tools/evidence/build_record.cpp buildInput() lines 332–338 checks src/, include/, cmake/, CMakePresets.json and CMakeLists.txt outside tests/. Ordinary .cpp/.h changes under tools/evidence/ do not match. The old MG-769 T005/T007 contract also explicitly permits scripts/experiments changes. Round 7 placed registered-run, analysis, statistics orchestration, evidence and reproduction logic in those paths. A green build-check record cannot alone certify measurement-input immutability.

- Record a candidate driving-input inventory using the actual dependency closure: source, headers, tools/evidence and other linked tooling, build/dependency pins, scripts/experiments and entry/runtime plans, registries, validated methods, fixture manifests, operator rules, and machine-consumed documentation. Preserve Git tree/blob identities and exact runtime copies for allowed paths. Check against candidate before runs and merges; no access to sealed holdout/backup, use committed seal metadata only. Separate protected inputs from authorized evidence outputs, append-only deviations, ledger records and permitted manuscript/report updates.
- Pin execution to a controlled candidate checkout or equivalent reviewed immutable input set; verify no dirty/untracked shadow input changes or unintended loader/environment differences. Retain actual compiler, linker, SDK, Qt, CRT, Python and build-tool versions. Record ucrtbase.dll and Python version per v2 reproduction rules.
- Do not silently expand the frozen MG-769 contract; assess a minimal guard amendment only through the proper process. If no code change is authorized, use enforceable operational merge/run checks and independently reviewed provenance in the existing readiness report and private run records. A discovered measurement-input change holds affected runs even if legacy governance says OK. Uncontrolled measurement inputs are a recommended global freeze hold.

**FZ-03 — Automated check-only does not alone enforce the later Round 7 owner ruling.** At the pinned snapshot MG-769 lists 97 ordinary ledger predecessors and evidence-build-preconditions.json contains five IDs: MG-890,891,894,895,897. The Python required_ids() and C++ build_record.cpp use the union of these lists; MG-769 ledger next_action separately requires MG-898..993 under round7pre1206. The reviewed preconditions file does not enumerate those 96 IDs. PM must have engineering verify the candidate version of both code paths and independently reconcile all ordinary predecessors, five explicit later IDs and all 96 Round 7 entries against actual pass state and ancestor source revisions, with task/amendment closure. Read JSON outcome, not exit code 0 alone. Compare C++ check-only with retained Python freeze preflight on the exact candidate. Do not interpret preconditions_ok as the wider owner authorization. If a machine-readable closure fix is proposed, use actual amendment authority; do not hand-edit records. Preserve MG-896 and MG-876 deferrals.

**FZ-04 — Last gate, CI, candidate and freeze identity.** Let the current gate complete; obtain pinned SHA, manifest, exit codes, full/core Release counts, failed/skipped/known-flaky tests and log hashes. Verify all Round 7 IDs accepted after actual tasks and amendments, including MG-944/947 recorded-corpus regeneration and T013/T019 evidence; MG-963/964 wrappers; MG-965 approved residuals; MG-976..982 all 41 converted tests, mutation maps and retained independent oracles. Do not treat attached historical checks or targeted green tests as closure. Compare gate and CI source revisions to candidate; record changed paths and actual driving-input equivalence where only permitted record/doc changes differ. Docs consumed by the runtime are not automatically non-driving. Require actual Windows/Linux/macOS CI green for the candidate driving revision under existing rules; cancellation is not acceptance. Renew impacted gate/certification after material changes; never tick tasks after the gate and represent old evidence as covering new work. Check the recent E05 cross-drive harness and macOS packaging fixes. Record and dispose of any skipped test honestly. Keep native Windows machine of record, Linux Track B alternate, macOS development-only.

**FZ-05 — Independent scientific review and no-peek delta.** Use one authoritative existing working report docs/lab/agents/readiness/mg-769-readiness.md. A: engineering; B: independent research; C: PM; D: run oversight. Research's cac9854ca review is a pre-check, not final signature. Reconcile exact candidate, 42 registered entries, 17-primary family, byte-identical registered text against approved baseline, append-only deviations, Track C D/S/P/I rules and path-map evidence, independent oracles, and all candidate-dependent scientific rows. Verify E49 D16 and recorded D/dry-run seeds >=10000000 and off run_seeds per actual ruling, E49-D16-refused, accepted D3 and declined D21. Review actual no-peek audit through last gate; explicitly disclose already approved exposures, not an assertion that none occurred. No new registered-mode runs, S estimates, or access to holdout or backup. Retain earlier steering requirements for E02 floor, E29 tied pairs, E43 independent n, E03 ENERGY, E17 24-song scope, E44 four families/480 rows, E51/52 reference status, E59 controls, E64 fixed pre-cell rules and E26/E39 modifiers. Separate limitations from global and run-specific blockers. Research must sign independently, not be directed by PM to certify a preferred answer.

### 8.3 Run-specific verification and known limitations

| ID | Finding/source | PM disposition and owner |
|---|---|---|
| FZ-06 | MG-976 amendment 002, commit 7f7f389a: E17/E43 recorded-call config/program mutation missing; old stub rejected debug instead of release, new entry analysis passed. Sweep item 12 defers code fix. | Keep deferred code fix. Engineering/operator independently compare recorded program/config/argv/order/count, actual executable provenance, reply/index hashes against the authorized plan before affected analyses are accepted. Preserve original calls; hold affected run if provenance fails. Research reviews sufficiency and whether other entries are affected. Compensating review is not a passed missing mutation. |
| FZ-07 | E42 registered-mode pair-fields refusal gap (sweep item 14). | Before E42 verify required fields/plan using authorized metadata/normal run checks; refuse under existing rules if invalid. No invented fields, scorer patch or silent substitution. |
| FZ-08 | E15 stack-overflow recheck owed on big gate build (research handoff). | Engineering produces actual prescribed planted-test evidence on gate build and confirms frozen poller provenance; hold E15 only if unresolved. |
| FZ-09 | E32 part 2 owner-approved not run, deviations 29/30, fcc9bc4e; C59b fixtures merged c250894a. | Supersedes earlier pending E32 choice. Verify Part 1 fixtures generator/pins/manifest, 14 fixture checks and research acceptance. Part 1 runs as registered, part 2 secondaries not estimable, not technical exclusions. Keep clean-4 exposure disclosure; never recover deleted outputs. |
| FZ-10 | E31 primary not_estimable because album links absent; B–C secondary degenerate/by construction; exposure row approved. | Report according to exact research ruling. No album writer, new metric or modified arm now; retain disclosure. |
| FZ-11 | E04 registered positive checked in product test, deviation 28. | Verify candidate test uses development material/off-list seed; retain disclosure alongside result. No pre-run rerun of exposed positive. |
| FZ-12 | E39 raw-table coverage: readiness report specifies eight of 17 primaries mapped, remaining nine mixed by rule. | Verify current C13/C20 and actual source coverage, schemas, rows, run IDs and hashes before each applicable source run. No retroactive raw data masquerading as run-of-record output. Apply frozen M-2. |
| FZ-13 | MG-965 residuals and amendments 001–003; post-experiments sweep item 6. | Keep actual authorized byte-identical retained files (including freeze.py, studio.py and run_experiment.py as ruled); preserve needed old independent oracle files. No cleanup reopen. |
| FZ-14 | E05 mixed-drive fix; Windows large-text redaction timeout; macOS CI package fix. | Confirm current gate/CI affected tests and packaging; no product redaction change now except genuine demonstrated security blocker via approval. Never leak responses/secrets. |
| FZ-15 | E03/E17/E44/E59/E11/E26/E64/E51/E52 conditions from readiness and research handoff. | Research verifies current specific preconditions rather than reopening resolved chores. Preserve E52 excluded as arm and E51 disclosed disagreement; E17 variants exploratory and authorized identity wording; E64 card inputs fixed before first cell; E11 pool, E59 composite, E26 lineage and repeatability. |

### 8.4 Operational preparation — before any registered work

PM coordinates the following in existing tracker/runbooks and readiness report. These are verification tasks and recommendations, not new scientific gates or experiments.

1. Host isolation: allow current gate to release build token. Drain slots, avoid competing builds during freeze and experiments, verify free disk against actual rehearsal sizes plus raw evidence, three builds, private backup and required rebuilds; check power, sleep/restart and planned updates, orphan children, full Git history, exact source SHA and clean execution input state. Do not disable security controls or delete other agents' work. Pin interpreter/runtime, MSVC/SDK/Qt/build flags and ucrtbase.dll. Respect the existing FP rules; no performance tuning that alters experimental outputs.
2. Paid-window safety: research handoff records keys expire Sat Dec 12 23:59 EST; research Evidence share USD 500, X38 up to 415 cumulative, RP-031 40, remaining authorized stage 2 including approved rollover. Verify current approved balances and precise expiry, no new authorization, no keys in messages. **Do not use real_validation fullsong --dry-run yes as a no-send probe: sweep item 1 records it ignores the flag and sends real requests.** Use only verified no-send paths and actual authorized mock/zero-transport checks; RP-031 real vault/ledger no-send probe stopped before dispatch as prescribed. Verify per-key/arm worst-case budget, consent, provider/model/version/settings, no automatic uncertain-request resend or silent remote fallback. Record refusals as not_run, never substitute. Prioritize time-sensitive approved paid work only after valid MG-769 pass and run-specific conditions; blocked paid paths do not block independent offline runs.
3. Evidence custody: verify approved private MidiGenesis-out access and capacity with non-sensitive dev material if permitted; original run IDs and immutable outputs, per-song .mid SHA256 index, manifest and raw files, private logs and backups, no public raw prompts/provider traces/song artifacts/holdout/custody details. Verify journal resume, kill points/torn-record, reuse-key refusal, missing/wrong build, unique run paths and complete planned cardinality on allowed dev/planted inputs only. No duplicate paid requests when resuming. Preserve original attempts, failures and stdout/stderr with redaction. Never edit generated numbers or journals by hand.
4. Execution order: PM and research derive a 42-entry matrix in existing tracker from actual MG-770..827 graph and registry: configuration, entry inputs, method, arms, unit/seed counts, prerequisite, raw output, responsible operator, run blockers and custody. Record X38 regenerated corpus and actual MG-944/947 parity checks, no extra calls. Preserve E26/E39 order and holdout unseal MG-776 only by authorized operator after freeze and prescribed sequence. Track A independent Windows host and Track B same-commit Linux no-patch reproduction after original runs as authorized; retain mismatches without overwriting original. Do not change frozen tolerances/grades after seeing outputs.
5. Scope and branch control: post-experiments-sweep says no Round 8 preparation branches or implementation before the paid window closes AND runs of record are recorded. This supersedes earlier generic isolated-work suggestions. Mac branch retirement item 11: never directly merge platform/macos-arm64 history; cherry-pick only authorized fixes, retirement after runs, separate owner approval for remote deletion. No documentation migration, remaining Python conversion, UX, sanitizer campaigns, tuning/optimization, releases or new mechanism studies before evidence closure unless a genuine scoped blocker is authorized. Keep frozen research original paths/bytes. No new MG/RP IDs from this review.

## 9. PM-controlled execution and acceptance sequence

| Stage | Responsible / independent reviewer | Exit evidence |
|---|---|---|
| 0 Running gate | Engineering lead / PM observes | Actual pinned gate result and logs; no interruption merely for steering. |
| 1 Candidate reconciliation | Lead / PM | Required IDs passed with source ancestry; actual affected CI green; driving-tree delta; no unresolved gate defect. |
| 2 Measurement containment | Lead / independent research | FZ-01..03: runtime closure and proven tool selection, input protection, complete owner-required dependency closure; actual defects resolved or formally ruled. |
| 3 Certification | Engineering A, research B, PM C | Same candidate and driving inputs; independent signatures, no-peek delta, recorded disposition of findings and no unresolved global blocker. |
| 4 MG-769 execution | Authorized Windows lead | Actual T015 acceptance and check-only preconditions_ok plus wider owner-required closure. Explicit pinned source; one authorized real detached freeze through build token under actual contract. |
| 5 Freeze acceptance | Engineering lead / research reviews evidence | T016 outcome frozen and committed record, T017 prescribed same-version rebuild, T019 live ok not pre_freeze, T020 Qt split, T021 private evidence, T023 required full gate/report, accepted MG-769 ledger pass. |
| 6 Entry release | Authorized operator / research / PM | Per-entry prerequisites, exact executable provenance, budget/custody/recovery and permitted holdout sequence. Only eligible runs released. |
| 7 Evidence closeout | Research + engineering / PM | MG-770..827 actual dependencies, all outcomes and raw lineage, frozen Holm/grades, E26/E39, Track A/B, evidence reconciliation and remaining post-window conditions. |

Separate five facts: gate result; candidate source SHA; freeze record/source SHA; MG-769 pass; first registered run. One does not imply the next. Do not re-freeze to conceal a discrepancy. Existing contract permits different rebuilt binary SHA256 with matching version fields; retain that rule while hashing exact originals for custody. Record preconditions_ok and all required actual outcomes, not just exit 0. Do not manually tick tasks from this document.

Decision logic: GO to certification after gate/ledger/CI reconciliation; GO to real freeze after actual preconditions and both independent certificates plus measurement containment; GO to each entry only after accepted MG-769 and its own required conditions. HOLD global for unmet binding prerequisites or uncontrolled candidate/measurement provenance. HOLD affected entry for run-specific issues; continue independent eligible work. Known low power, null/contrary findings, E31/E32 disclosed limitations and authorized deferrals do not justify product changes. For genuinely new material defects, supply a minimal permitted dev/plant reproduction, affected source and entry, smallest proposed fix or operational containment, re-gate/certificate impact and required authority. PM never unilaterally changes a registered method or declares a role's work passed.

## 10. Single Claude Desktop one-shot — PM orchestrates all steering

This is the sole active copy-ready prompt. Paste it into the existing PM session, not the engineering or research sessions. The PM reads this document and sends scoped task briefs to existing sessions using the established communication/tracker workflow. Other roles do not need separate owner-pasted prompts. If automated inter-session messaging is unavailable, PM prepares precise handoff messages in the established tracker, labels delivery unverified, and continues coordination using available channels; do not pretend a message was delivered. The following is coordination authority only, not new spending, release, or protocol approval.

```text
Resume your EXISTING MidiGenesis project manager session. You are the single orchestrator of all engineering steering, final gate reconciliation, scientific certification, MG-769 freeze, experimental run release and evidence closeout. The owner is running the last gate and preparing to freeze code for the experiments. The owner wants only this one PM prompt; coordinate existing role sessions yourself. Use the highest available reasoning effort for critical reviews within existing account settings and resource limits. Do not launch a new general development wave, duplicate sessions or ask the owner to paste separate prompts.

STARTUP AND AUTHORITY
Read docs/lab/engineering/steer.md in full, especially sections 8–10; CLAUDE.md, constitution, current .autonomy/ledger.json, existing PM tracker/roster and role runbooks, actual MG-769 spec/tasks/contracts/amendments, Round 7 plan and amendments, post-experiments-sweep, docs/lab/agents/research-lead.md, readiness/mg-769-readiness.md, v2 reproduction rules, equivalence checklist, frozen registry and deviation logs. Fetch live main and relevant branch refs, gate worktree SHA, gate log and token, CI run head SHAs/statuses, pending IDs and actual role handoffs without resetting dirty work. Do not rely on old counts or assume the gate passed. Preserve all D06 and later owner rulings and the D08 codes; leave the D08 semantic mapping unresolved unless original wording is supplied, per owner decision. Respect actual ownership, research single-session/no-subagent rule, frozen research paths and bytes, and prior approved deviations. No holdout/backup inspection, listing, hashing or copying; committed seal metadata only. No registered experiments before accepted MG-769 and applicable run prerequisites. No new paid calls without existing authorization; never treat a relayed agent opinion as owner approval.

ORCHESTRATION AND COMMUNICATION
Own the existing tracker, not a competing ledger. Maintain the established 30-minute heartbeat/45-minute stall policy and Eastern reporting. Identify actual current engineering lead, single research lead, test specialist, Mac/Linux specialists and evidence operator. Send role-specific briefs yourself through established available channels, referencing the exact candidate and steering finding IDs. Each brief has owner, input SHA, authorized scope, dependencies, explicit prohibited actions, evidence required, acceptance conditions and next handoff. Require acknowledgements and actual evidence; if no cross-session messaging is available, prepare the exact brief in the existing tracker and report delivery as unverified. Never claim another agent ran work merely because you sent a task. No duplicate agents or branch conflicts. Do not edit engineering-owned or research-owned paths as PM; route the task to its owner. No force push, destructive actions, branch deletion or release/tag without appropriate owner authorization. Stop scheduling new engineering features; drain existing authorized slots and reserve machine resources for the freeze and evidence.

PHASE 1 — LET LAST GATE FINISH
Ask lead for actual gate manifest, source SHA, full/core Release results, skipped/failed/known-flaky names, log hashes, build token and branch integration state. Let current gate finish without interruption from this steering change. Reconcile every pending Round 7 item, MG-944/947 recorded-corpus checks and T013/T019, MG-963/964 wrappers, MG-965 amendments and retained files, MG-976..982 all 41 converted tests and mutation proof exceptions, independent oracles and residual census. Verify ledger acceptance only after actual tasks complete and source revisions are ancestors. Confirm all 97 ordinary MG-769 predecessors, five later explicit IDs MG-890/891/894/895/897 and ALL MG-898..993. The freeze preconditions file and C++/Python required-ID unions may not enumerate the whole later wave; preconditions_ok alone is not sufficient. Compare actual gate and CI SHAs with proposed candidate and classify changed paths, including code-consumed docs. Require existing CI and gate rules, Windows/Linux/macOS green for actual driving revision, explicit equivalent-tree justification for permitted record-only differences, actual renewed evidence for affected material changes. No waivers by PM. Verify E05 cross-drive harness and macOS packaging fixes. Maintain blocker list by severity and owner, not a new feature queue.

PHASE 2 — FREEZE MEASUREMENT SYSTEM
Direct engineering to investigate FZ-01..03 at actual candidate using static source, approved detached rehearsal and allowed development/planted checks only. mg_evidence is not explicitly listed in reviewed Python FREEZE_CONFIGS; actual wrapper resolver can fall back to ordinary build trees, and record validates listed product CLIs. Prove all actual evidence tools and required helpers including E15 poller are built from candidate source, in correct designated configuration/location, with build logs and executable SHA256; prove explicit executable selection all the way through nested wrapper/child calls, no stale env/PATH/development fallback. Preserve actual product version/rebuild contract; do not invent mg_evidence version fields. If necessary use a reviewed same-candidate artifact procedure permitted by contract, or route smallest scoped tooling fix through actual authority and re-gate. The reviewed buildInput guard omits ordinary tools/evidence sources and scripts/experiments are outside it; enforce independently reviewed protected driving-input inventory, immutable execution inputs, exact tree/blob IDs and pre-run/pre-merge comparison, allowing only actual authorized evidence outputs. Include transitive build inputs, dependency pins, runtime scripts/registries, methods, fixture manifests and machine-consumed docs, not protected sealed files. Record compiler, CRT/ucrtbase, Python, Qt, build tools and settings. Do not broaden freeze protocol unilaterally. Ask research independently whether the containment and Track C evidence support valid measurement. Hold global freeze if real unresolved executable provenance or measurement-input isolation risks remain; do not hold on speculative defects already disproved by actual evidence.

PHASE 3 — INDEPENDENT CERTIFICATES
Assign engineering lead certificate A and research lead certificate B in the existing readiness report; PM owns C and coordinates D. Both must refer to the same actual candidate and driving tree, not earlier pre-check cac9854ca. Research is one session; no subagents, no product edits. Have research perform full candidate delta/no-peek review, frozen registration/hash verification from approved baseline, 42 entries and 17 primaries, append-only approved deviations, per-entry D/S/P/I constraints, Track C equivalence, independent oracle/method parity and code-dependent checks. Review accepted D3/declined D21, E49 D16 and recorded D/dry-run seeds >=10000000 and off run_seeds, E49-D16-refused. Verify E02 floor, E29 ties, E43 independent n, E17 all 24 and defined cadence/identity rule, E03 ENERGY, E44 480/four families, E51/52 reference limits, E59 controls, E64 fixed perturbation rule, E26/E39. Disclose already approved E04 and E31/E32 pre-run exposures accurately; never reconstruct removed outputs or compute S estimates. Research decides independent verdict; you coordinate, not instruct it to pass. Preserve registered text and grades; classify every issue global freeze blocker, specific run blocker, limitation or deferred work. Reconcile actual new rows of section 8.3: E17/E43 missing recorded-call config/program check (defer code, independent actual provenance verification), E42 pair-fields gap, E15 recheck on big gate build, E32 part 1 approved as registered and part 2 not run, E31 primary not_estimable and B-C degenerate, E39 source raw-table coverage and all current readiness rows. Do not reopen owner-approved deferrals or tune to desired results. Require dated signed A and B and PM reconciliation C against exact candidate, with evidence links and disposition.

PHASE 4 — OPERATIONAL PREPARATION AND GO/NO-GO
Assign host and artifact checks: free disk based on actual rehearsal, full history, gate/build-token release, no competing builds, orphan children, power/restart/update hazards, private output capacity and permissions, exact approved custody, original artifact hashes, journal/resume/reuse/kill-point tests on permitted dev material. No security disablement or holdout access. Verify real provider balance and deadline metadata under existing rulings: keys expire Sat Dec 12 23:59 EST per research handoff; research share USD 500 including X38 cumulative up to 415, RP-031 cap 40 and approved remaining/rollover supplement. Never reveal keys or assume unused cap; confirm actual approved balances and provider/model/version/settings. Do NOT invoke real_validation fullsong --dry-run yes as a no-send test; known sends despite flag. Research/operator use only verified zero-transport mock and prescribed no-send real vault/ledger preflight stopped before dispatch. No silent fallback, retry of uncertain sends or extra costs. Build the 42-entry dependency/run-readiness matrix in existing tracker. Reconcile X38 regenerated corpus, E39 raw tables, E26, MG-776 authorized sequence and paid window priorities. Hold only ineligible routes; preserve independent offline work. No new prep branches or documentation migration, Round 8 coding, product improvements, experiments or release until actual post-window conditions; Mac branch cherry-pick-only per later owner ruling, retirement/deletion only after runs and appropriate approval.

PHASE 5 — AUTHORIZE EXISTING OPERATOR HANDOFF, NOT NEW SCOPE
Once binding prerequisites, actual final gate/CI, measurement containment and A/B/C signatures are satisfied, coordinate authorized Windows lead to complete T015 on pinned exact candidate. Use actual MG-769 command/contract and build token: check-only outcome preconditions_ok, then one real detached freeze, exact candidate and configurations, T016 record with frozen outcome. Do not trigger it yourself if another authorized lead is already executing; avoid duplicate freeze. Verify record and actual used tool paths, T017 same-version rebuild, T019 live ok not pre_freeze, T020 Qt split, T021 private logs, T023 actual required full gate/report and accepted MG-769 ledger pass. Preserve original source/binary/script provenance; same-version rebuild binary SHA may differ per contract. A gate pass, freeze record, accepted MG-769 and first registered run are separate facts. If record already exists audit instead of recreating it. No silent re-freeze or tampering with evidence. If any global blocker arises, pause freeze only, report exact evidence, smallest proposed disposition, gate/certificate impact and authority needed. Keep other safe work moving.

PHASE 6 — ORCHESTRATE EXPERIMENTS AND CLOSEOUT
After accepted MG-769, release only eligible registered entries through authorized operators and actual MG-770..827 dependency graph. Use frozen candidate runtime and exact tool paths; retain every attempt, manifests, raw tables, unit IDs, failures, journals and hashes in approved private custody. Holdout unseal MG-776 is authorized-operator-only at the prescribed stage. No pre-freeze access. E17/E43 recorded-call provenance, E42 required fields, E15 recheck and other specific prerequisites must reconcile before affected entries/results. Prioritize authorized paid runs within exact budget/deadline, RP-031 exploratory only with its own frozen protocol and no-send checks; no arm substitution, selective reruns, changed seeds, extra spending or synthetic live outputs. Research independently reviews outcomes (support, null, contrary, not_estimable, not_run, checks/census/reanalysis/by-construction), effect/CI/MDE, raw and adjusted p, actual n and denominator, frozen 17-primary Holm and v2 grades; keep six-reason target separate from acceptance. Track A independent Windows host and Track B same-commit Linux no-patch as authorized after Windows run of record; never overwrite it. Report mismatches and limitations without changing tolerances. Reconcile E26/E39, raw-table provenance, actual MG-827 criteria, public vs private custody and evidence pack. No scientific support inferred from passing software tests. After paid window closes AND runs of record exist, coordinate post-experiments sweep only under its actual authorization; documentation modernization planning may continue read-only until approved migration, no movement of protected material.

ONGOING PM DELIVERABLE
Maintain existing heartbeat/tracker, chronological actual actions and outstanding acknowledgements. For each update report Eastern time, main/gate/candidate/freeze SHAs (or unknown), feature counts from actual ledger, gate/CI results and log links, named role handoffs/acknowledgements, FZ finding disposition with source/evidence, blockers vs run limitations vs deferred work, next safe task, paid budget remaining from authorized records (never credentials), and owner-only decisions. Do not invent status, test outputs, time estimates or completed messages. Escalate only real blockers/new spend/rights/publication/protocol exceptions/destructive actions; make reversible operational choices under standing rules with rationale. The immediate success condition is a defensible frozen experimental measurement system and controlled handoff, not another engineering feature wave or a favorable paper result. Continue coordinating all steering through yourself as the PM; do not ask the owner to issue separate role prompts.
```

## 11. Backlog transition and V-model documentation system (owner direction 2026-12-09 evening EST; PM analysis for review)

**Status:** PM decision analysis for owner review. Item 11.1 is an owner-directed engineering chore that has started. Items 11.2–11.7 are options only; no engineering starts on them until the owner chooses. The owner-approved DOCMOD-01..15 decisions in [documentation-modernization.md](../process/documentation-modernization.md) stay in force where this section does not change them; every conflict is named in 11.4.

Owner instruction, verbatim (PM session, 2026-12-09):

> as part of round 8, i want to incorporate the featurelist and speckit plan and round document so fo instance this round 8 document into a living backlog markdown document, i want this transition to occur immediate as an engineering chore, the features should continue as they are, but we need to shift thinking from rounds to backlog. and for another item, i want to consider the documentation of the repo, i think there is a real opporuntity for synergy here if we can combine the speckit documents and the documentation files in docs together into a sphinx documenation system with needs and the v model. i wanna break down the system into specs, and rebuild using the speckit documents as input, iteritevely rebuild the speckit documents into a spinx doucmentation set. reference the lab/process/documentation plan. i want the sphinx needs to tracks requirements, this should be analyze further and put into the backlog on the round 8 branch. i want specifi emphasis on the v model and iterivetly retiring the speckit documentaiton into a fully finish documentaiton system for the musical platform. redo everything from scrath with the v model in reverse then rebuild with what you can from the existing speckit docsuments that still apply. many wont apply anymore and just be retired. the goal is to have a clean repo with very few docs in the docs folder and a comprehensive manual and sphinx dodcumentation that is compltely indeptendnt of the c++ build, so it doesnt slow anything down. backlog features can be implemented in waves and translated over to the documentation in waves to retriere the speckit feature files.

### 11.1 Living backlog: chore started now

Sent to the engineering lead (PM session, about 21:00 EST).
- **What it is:** one doc-only agent, on a branch off `round8/integ`, makes a single living backlog file, for example `docs/lab/engineering/backlog.md`.
- **What goes into it:** the Round 8 master plan, the fold register, the feature list MG-1000..1110 (ids unchanged) and the Spec Kit pointers.
- **Each item records:** id, title, status (from the pending ledger), wave/priority, slot, dependencies, Spec Kit link and acceptance pointer.
- **The old planning files:** the round plan and fold register become stubs or are retired. Pinned (sha256) files are referenced, never edited.
- **Language:** moves from "rounds" to "backlog / waves". Running features, branches and ledger entries continue unchanged.
- **Tooling:** the agent lists which tools (`mg_ledger`, the plan generator, governance tests, `tools/ledger/repath.cpp` registration paths) read the round files, and breaks none of them.
- **Merge:** into `round8/integ` at the next amendment window. No `main` change before the evidence lane is done (deviation item 41).

### 11.2 Current state relevant to the decision

- **Existing design:** DOCMOD-01..15 already approve Sphinx + MyST + Sphinx-Needs, eleven volumes, deterministic Spec Kit extraction, arc42/ADR/Diátaxis, independent docs CI, GitHub Pages and PDFs (publication separately authorized), and a 60-item DM backlog (DM-001..060). It is read-only planning, not started.
- **Repository size:** `specs/` holds 1,143 feature folders (about 66 MB). `docs/` outside `docs/lab` holds 76 files. Earlier owner decision: fewer than 40 docs in total (doc-cut packet: 34 planned).
- **Records that limit "retiring" specs:**
  - gated spec folders are evidence for recorded ledger passes, and `governance.r6_spec_frozen_at_gate` reads them;
  - research registrations and paper records cite some by path and hash;
  - the RC1 freeze record names 3190b5597.
- **Python rule:** CLAUDE.md allows Python only for the experiment pipeline. Round 8 moves the rest to C++. Sphinx is Python, so any Sphinx route needs a narrow, named documentation exception (DOCMOD already flagged this).

### 11.3 Existing software and method (web research, 2026-12-09)

- **Sphinx-Needs** (useblocks, MIT):
  - typed "need" objects (requirement, spec, implementation, test, or custom types) with link types, filters, tables, flows and a needs.json export/import (`needimport`, `needs_external_needs`);
  - MyST Markdown is supported;
  - its official demo models an automotive V with ASPICE SYS.1–SYS.5 and SWE.1–SWE.6 levels.
  - Sources: https://sphinx-needs.readthedocs.io/ , https://sphinx-needs-demo.readthedocs.io/ , https://x-as-code.useblocks.com/tutorials/sphinx-needs-setup.html
- **Sphinx-Test-Reports:**
  - imports JUnit XML results as need objects;
  - `tr_property_link_types` turns a JUnit property into links to requirement ids;
  - CTest can write JUnit (`ctest --output-junit`), so the right side of the V can be fed from real test runs without touching the C++ build.
  - Source: https://sphinx-test-reports.readthedocs.io/
- **Eclipse S-CORE docs-as-code:** the strongest worked example of this approach at scale.
  - A Sphinx-Needs metamodel in YAML declares types, mandatory options, link rules and checks; process requirements are traced to tool requirements.
  - Its lesson (DR-007): keeping the metamodel and the process description in separate places created a cyclic dependency. Keep them in one place.
  - Sources: https://eclipse-score.github.io/docs-as-code/main , https://eclipse-score.github.io/score/main/design_decisions/DR-007-infra.html
- **Alternatives:**
  - StrictDoc (Apache-2.0, its own SDoc format, ReqIF/HTML/PDF export, only partly Sphinx-compatible);
  - Doorstop (one YAML file per requirement; too many files for a "few docs" goal);
  - BMW LOBSTER + TRLC (traceability evidence; AGPL-3.0, fine as an outside tool but not to vendor into an MIT repo).
  - Sources: https://strictdoc.readthedocs.io/en/latest/strictdoc_02_faq.html , https://github.com/bmw-software-engineering/lobster/wiki
- **"Reverse V" (re-documenting an existing system):** requirements-recovery work (REVERE, RREDD) and a 2026 preprint on AI-assisted reverse documentation (Reversa) agree on three points.
  - Legacy documents are not reliable truth: recover from the running system and tests first, then use old documents as evidence.
  - Keep recovered and verified items apart from carried-over items.
  - Sources: https://ucrel-web.lancs.ac.uk/people/paul/publications/rgs99_refsq.pdf , https://sol.sbc.org.br/index.php/sbqs/article/view/15435 , https://arxiv.org/pdf/2605.18684
- **Limits:** the search results were mostly vendor documentation, the reverse-V literature is thin, and no tool was run here. Treat this as a reading list, not a verified evaluation.

### 11.4 Conflicts with existing approved decisions (owner must resolve)

| Existing rule | Owner direction 12-09 | Conflict |
|---|---|---|
| DOCMOD-05: C++ extraction and validation (`mg_docs`), Sphinx renders | "completely indeptendnt of the c++ build" | An `mg_docs` C++ tool adds to the C++ build; a Python Sphinx extension adds Python. |
| DOCMOD-04 and CLAUDE.md: frozen and gated records keep exact paths and bytes | retire the Spec Kit feature files | Deleting gated specs breaks recorded evidence and `r6_spec_frozen_at_gate` unless an archive tag holds them (needs owner authorization). |
| Owner 12-09: "delete, not archive"; fewer than 40 docs | a "comprehensive manual" | Sphinx source pages are many files; the count rule must say what a "doc" is. |
| CLAUDE.md: Spec Kit's eight skills for every feature | retire Spec Kit documentation iteratively | Either Spec Kit writes into the Sphinx tree, or the workflow rule changes. |
| CLAUDE.md / Round 8: Python only for experiments | Sphinx is Python | Needs a named documentation-environment exception. |
| DOCMOD-12: physical migration only after the evidence window | "immediate" backlog chore | Only the backlog chore (11.1) is immediate; the docs system waits for a wave. |

### 11.5 Decisions for the owner (options, pros and cons, PM recommendation first)

**DOC-V1. Toolchain.**
- (A, recommended) **Sphinx + MyST + Sphinx-Needs + Sphinx-Test-Reports,** in a locked, separate docs environment with a narrow Python exception. Pro: mature, V-model demos exist, already chosen by DOCMOD-01, tests link in from CTest JUnit. Con: a Python exception, and a docs CI job to maintain.
- (B) **StrictDoc.** Pro: built for requirements, ReqIF export. Con: its own format, weaker manual and prose story, still Python.
- (C) **Our own C++ generator.** Pro: no Python. Con: rebuilds what Sphinx gives, slows Round 8, adds to the C++ build. Not recommended.

**DOC-V2. Independence from the C++ build.**
- (A, recommended) **Docs build only in their own CI job and local command.** There is no CMake target. Inputs are plain files plus exported JSON (the ledger and CTest JUnit) read as data. DOCMOD-05's `mg_docs` is dropped; any checks are Sphinx-Needs warnings-as-errors plus a small docs test set inside the docs job.
- (B) **Keep a small Qt-free `mg_docs` extractor,** built only on demand (not in the normal build). Pro: C++ rule kept. Con: still C++ work and maintenance.

**DOC-V3. Reverse-V method.**
- (A, recommended) **Rebuild top-down from the running product, then harvest.**
  1. Write the V skeleton fresh: stakeholder needs, then system requirements, architecture, component specs, with a verification level for each, recovered from the current code, CLI/MCP and test suites.
  2. Each existing Spec Kit FR/SC that still describes the product is linked in as `derived_from: MG_xxx_FR_yy`; the rest is retired.
  - Pro: clean and true to today's product, few documents.
  - Con: more up-front writing; needs an independent check that nothing still-binding is lost (DOCMOD AC-021).
- (B) **Import all Spec Kit requirements as needs first, then prune.** Pro: nothing lost, mechanical. Con: imports about 1,100 features of noise, the opposite of "from scratch".
- (C) **Rebuild with no harvest.** Pro: fastest clean slate. Con: loses real acceptance criteria and security/privacy rules. Not recommended.

**DOC-V4. V levels.**
- (A, recommended) **Four levels** (user needs, system requirements, architecture/component, unit), paired with acceptance, system, integration and unit tests, which map to the existing CTest families.
- (B) **ASPICE-style SYS.1–5 and SWE.1–6.** Pro: an industry standard. Con: too heavy for a one-team music product.
- (C) **Three levels.** Pro: smallest. Con: weak architecture traceability.

**DOC-V5. Where tests come from (right side of the V).**
- (A, recommended) **Requirement ids in CTest labels or properties,** exported with `ctest --output-junit`, imported by Sphinx-Test-Reports. Coverage gaps then show automatically.
- (B) **Hand-written test needs.** Con: drift.

**DOC-V6. Spec Kit's future.**
- (A, recommended) **Keep the eight-skill workflow for new backlog items, but retarget its output.**
  - The spec, plan and tasks become needs pages in the Sphinx tree; the `specs/NNN/` folder is temporary working space, deleted when the item is recorded.
  - Changes CLAUDE.md's Spec Kit rule; owner words needed.
- (B) **Keep `specs/` as is** and only mirror it into Sphinx. Con: two sources of truth, no cleanup.
- (C) **Drop Spec Kit.** Con: loses the clarify/checklist/analyze discipline.

**DOC-V7. Retiring existing spec folders.**
- (A, recommended) **Wave-by-wave deletion behind one annotated archive tag.**
  - The tag preserves original bytes in git history (tag creation needs owner authorization).
  - Ledger entries and governance tests are repointed to "tag + path", with a planted test proving a retired spec is still readable from the tag.
  - Specs cited by research registrations or the RC1 freeze record are deleted only after research confirms the citation resolves through the tag.
- (B) **Move to an archive folder.** Con: contradicts "delete, not archive" and the doc count.
- (C) **Keep them all.** Con: no clean repo.

**DOC-V8. "Few docs" rule and layout.**
- (A, recommended) **Sphinx sources live in one top-level `manual/` tree,** counted as one documentation system, not as individual docs. `docs/` keeps only the README-level files and licences, fitting the existing 34/39 cap. Built HTML/PDF is never committed.
- (B) **Sources under `docs/`,** with the cap redefined.
- (C) **Count every source page.** Con: unworkable for a full manual.

**DOC-V9. Status source of truth.**
- (A, recommended) **`.autonomy/ledger.json` stays the status authority.** Sphinx reads it as data and never writes status; pass is never inferred from text.
- (B) **Needs become the status authority.** Con: a second ledger, and DOCMOD forbids competing ledgers.

**DOC-V10. Scope of the first wave.**
- (A, recommended) **Wave 0:**
  - skeleton, metamodel (in one place, per S-CORE DR-007) and docs CI;
  - the user-needs and system-requirement levels for the musical platform (studio, MGL, generators, AI providers, MIDI I/O);
  - the CTest JUnit import;
  - retire the first batch of spec folders whose features are fully covered.
  - Then waves follow the backlog, so each backlog wave ships code and its docs, and retires its spec folders.
- (B) **Docs-first big bang.** Con: blocks feature work and invites loss.

**DOC-V11. Paper and research records.** (A, recommended) Out of scope for the V-model manual. They stay research-owned under the doc cut already approved; the manual links to them. The scientific volumes of DOCMOD-15 shrink to links.

**DOC-V12. Timing.**
- (A, recommended) **The backlog chore now (11.1).** Wave 0 analysis and backlog items are added on `round8/integ` now, as doc-only work. Wave 0 implementation starts once Round 8 merges into main (after the evidence lane, item 41). Deletions only after the X06 closeout.
- (B) **Everything after X06.**

### 11.6 Proposed backlog items (on `round8/integ`, after the owner's choices; no ids allocated yet)

Temporary ids DV-01..DV-12, to be mapped to MG ids at allocation:

| Id | Item |
|---|---|
| DV-01 | Docs metamodel (types, link types, levels, mandatory fields) |
| DV-02 | Locked docs environment and Python exception record |
| DV-03 | Docs CI job (warnings-as-errors, needs checks, link check offline) |
| DV-04 | CTest requirement-id labels plus JUnit export and import |
| DV-05 | Ledger JSON read-only adapter |
| DV-06 | Wave 0 user needs |
| DV-07 | Wave 0 system requirements |
| DV-08 | Architecture level (arc42 skeleton) |
| DV-09 | Spec Kit retarget (templates write needs pages) |
| DV-10 | Archive tag and retirement procedure, with planted tests |
| DV-11 | First retirement wave |
| DV-12 | Independent loss audit (DOCMOD AC-021) and doc-count check |

DM-001..060 are re-scoped against DV-01..12 in the same pass, and duplicates are dropped.

### 11.7 Risks

- **Silent loss of a still-binding rule when specs retire.** Mitigated by the independent loss audit and the archive tag.
- **A second source of truth.** Mitigated by DOC-V9 and the retargeted Spec Kit.
- **The Python exception creeping beyond docs.** Mitigated by a named, locked environment and a governance test.
- **Docs drifting from code.** Mitigated by the right side of the V coming from real CTest runs.
- **Disturbing frozen evidence.** Mitigated: nothing frozen is deleted before X06 and the research check.
- **Effort.** A full manual is weeks of agent work; waves keep feature delivery moving.
