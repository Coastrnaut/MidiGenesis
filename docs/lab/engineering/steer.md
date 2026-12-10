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
- **Repository size:** `specs/` holds 1,143 top-level directories (10,638 tracked files, 39,552,690 bytes) [corrected in 11.8: Git tree counts, not filesystem allocation or ledger feature count]. `docs/` outside `docs/lab` holds 76 files. Earlier owner decision: fewer than 40 docs in total (doc-cut packet: 34 planned).
- **Records that limit "retiring" specs:**
  - gated spec folders are evidence for recorded ledger passes; `governance.r6_spec_frozen_at_gate` exercises planted repositories, while `mg_ledger premerge frozen` and `validate` enforce real-tree evidence [corrected in 11.8: distinguish harness from production reader];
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
  - CTest can write JUnit (`ctest --output-junit`); Windows CI already exports it. Existing artifacts can feed docs, but CTest execution itself requires built tests and requirement links need a mapping [corrected in 11.8: JUnit is not automatic traceability or a build-free test run].
  - Source: https://sphinx-test-reports.readthedocs.io/
- **Eclipse S-CORE docs-as-code:** the strongest worked example of this approach at scale.
  - A Sphinx-Needs metamodel in YAML declares types, mandatory options, link rules and checks; process requirements are traced to tool requirements.
  - Its lesson (DR-007): keeping the metamodel and the process description in separate places created a cyclic dependency. Keep them in one place.
  - Sources: https://eclipse-score.github.io/docs-as-code/main , https://eclipse-score.github.io/score/main/design_decisions/DR-007-infra.html
- **Alternatives:**
  - StrictDoc (Apache-2.0, its own SDoc format, ReqIF/HTML/PDF export, only partly Sphinx-compatible);
  - Doorstop (one YAML file per requirement; too many files for a "few docs" goal);
  - BMW LOBSTER + TRLC (traceability evidence; LOBSTER AGPL-3.0, TRLC GPL-3.0; separate tool evaluation, not relicensing their code as MIT) [corrected in 11.8: distinct licenses and distribution obligations].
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
| DOCMOD-04 and CLAUDE.md: frozen and gated records keep exact paths and bytes | retire the Spec Kit feature files | Deleting gated specs breaks current validation/premerge even if a tag exists; preservation and reader migration need separate owner authorization [corrected in 11.8: current readers require live paths and compare gated revisions]. |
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

### 11.8 Independent review (ChatGPT, 2026-12-09 EST, main SHA 55b1cfa0d37285d152242ee71175006cd9a7b74f)

**Verdict: approve the direction conditionally; do not activate migration.** The living backlog and a single Sphinx manual are compatible goals. Requirements recovery, test-result display and historical evidence preservation are different jobs. A clean current checkout must not come at the expense of evidence integrity. The largest blockers are current live-path spec validators, protected-path authority, existing build-consumed documentation resources, and the still-unapproved docs Python/retirement exceptions. This is decision support, not new owner approval.

#### 11.8.1 Verification and correction register

Snapshot: [main 55b1cfa0d372](https://github.com/Coastrnaut/MidiGenesis/tree/55b1cfa0d37285d152242ee71175006cd9a7b74f). Read Section 11 and relevant prior steering, DOCMOD, constitution, CLAUDE.md, tree metadata, selected source and CTest registrations, Spec Kit templates/helpers and example feature specs MG-001, MG-769, MG-987. Read ledger structure only, not status or private run material. The following are static findings, not a build, full dependency census or a test verdict. No holdout/backup, credentials, registered runs, private raw output or frozen files were accessed for migration. The owner quote and approved DOCMOD choices remain unchanged. The original section's remaining recommendations are proposals; the qualifications here supersede the review's advice, not owner authority.

| Section / assertion | Finding | Evidence / correction |
|---|---|---|
| 11.1 living backlog started, 111 IDs | Confirmed file and ID mentions, not execution status | [chore/r8-living-backlog at 5fdd61e89c67](https://github.com/Coastrnaut/MidiGenesis/blob/5fdd61e89c67034c5cf79a8002b502672a5d027d/docs/lab/engineering/backlog.md) contains 111 distinct four-digit MG identifiers and says it folds the plan/register, retaining section references, machine-readable plan and append manifest. Direct backlog fetch on round8/integ returned 404. No claim that the chore merged, ledger matches every row, or a session acknowledged it. Status copy is non-authoritative. |
| 11.1 machine readers | Partly confirmed | Main [ledger.cpp:200–287](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tools/ledger/ledger.cpp#L200-L287) parses archived plans and configured active plan; it does not automatically read arbitrary backlog Markdown. The chore branch describes separate Round 8 plan inputs; this is not proof that main supports those inputs. [repath.cpp:211–245](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tools/ledger/repath.cpp#L211-L245) derives protected registration paths and [repath.cpp:354–389](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tools/ledger/repath.cpp#L354-L389) compares bytes; it is not a general backlog parser. Verify branch readers before retiring stubs, and never edit registration text or pins. Deviation 41 and actual amendment-window authority were not independently verified here. |
| 11.2 DOCMOD decisions | Confirmed | [DOCMOD-01..15 and DM-001..060](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/docs/lab/process/documentation-modernization.md#1-objective-and-authority). Eleven volumes, C++ extraction, archive tag, protected paths/bytes, read-only planning, independent CI and separate publication approval are standing decisions. The later proposals do not by themselves supersede them. Absence of implemented docs workflow on main confirmed by workflow tree (Windows/Linux/macOS only); no claim about unmerged local work. |
| 11.2 counts | Corrected inline | Git trees at pinned commit: specs/ 1,143 immediate tree entries, 10,638 blobs, 39,552,690 bytes (39.55 MB / 37.72 MiB); docs/ 2,841 blobs, 54,025,264 bytes, 76 outside docs/lab. Counts include non-Markdown files; not a count of approved features. 66 MB could be allocated disk size or a prior checkout; not verified. 34 planned / under 40 is a historical policy reference, not an actual current count; exact doc-cut packet and counting semantics not independently recovered. |
| 11.2 gated folders | Corrected inline | [tests/governance/CMakeLists.txt](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tests/governance/CMakeLists.txt) registers governance.r6_spec_frozen_at_gate; [planted harness](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tests/r6/process/spec_frozen.cmake) runs mg_ledger premerge frozen against synthetic repositories. It is not itself a census of live folders. [commands.cpp:446–510](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tools/ledger/commands.cpp#L446-L510) diffs whole spec paths at gated source revision vs target, marks removal as FROZEN-DRIFT, with narrow amendment/wording/repath exceptions. [validate.cpp:744–792](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tools/ledger/validate.cpp#L744-L792) checks live required files, tasks/checklists, clarification markers and stale spec/plan; :604 requires source ancestry of checkout HEAD. A tag alone fixes none of these. |
| 11.2 freeze and citations | Partly confirmed | Candidate 3190b5597 is documented in steering and the freeze amendment contract; the actual freeze record/hash and full research citation set were not independently opened/verified. Treat as protected under owner instruction regardless. No inference that X06 or any run passed. |
| 11.2 Python | Confirmed with qualification | [CLAUDE.md:27–36](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/CLAUDE.md#L27-L36) limits general project tooling to C++/CMake with experiment exception. Its Spec Kit section explicitly uses existing Python scripts. DOCMOD already proposes isolated rendering, but still asks for a narrow governance exception; extending Python extraction beyond rendering needs explicit owner words. |
| 11.3 Sphinx tools | Confirmed features; corrected integration claim | See external sources in 11.8.3. CTest labels and arbitrary test properties are not interchangeable; a separate artifact adapter is needed. Existing Windows CI exports JUnit already. |
| 11.3 S-CORE | Confirmed example, qualify inference | S-CORE DR-007 describes a cyclic inter-repository dependency, with alternatives; choose one versioned metamodel and examples locally, not an automotive compliance claim or wholesale copy of its Bazel stack. |
| 11.3 alternatives and reverse recovery | Partly confirmed | LOBSTER/TRLC licenses differ (inline correction). Recovery literature is suggestive, not a validated method for this repo; no evidence of a comparable thousand-folder Spec Kit migration was established. |
| 11.4 extraction/build independence | Conflict overstated | A C++ extractor in a separate on-demand build can be independent of the product build. Current DOCMOD-05 proposes C++ tooling and optional CMake targets. Owner must choose whether to retain an isolated C++ tool or allow docs-only Python; no product target or default gate may invoke either docs renderer or extractor. |
| 11.4 deletion | Corrected inline | DOCMOD-04 explicitly keeps frozen paths/bytes, DOCMOD-06 already approves archive policy concept but actual tag creation still separately authorized. Exact original paths in Git history are not exact paths in a working checkout. A path-pinned consumer that cannot be migrated stays live. |
| 11.4 doc count / manual | Confirmed policy ambiguity | Moving thousands of pages to manual/ is not genuine cleanup by itself. Owner must redefine count transparently; preserve essential content and protected artifacts. Exact earlier delete/not-archive quote outside Section 11 not independently verified. |
| 11.4 Spec Kit | Confirmed conflict | [constitution:79–88](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/.specify/memory/constitution.md#L79-L88) requires canonical folders; CLAUDE.md requires eight skills and no script substitution; [.specify common.py:140–190](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/.specify/scripts/python/common.py#L140-L190) supports explicit feature directory but returns spec.md, plan.md, tasks.md and companion paths. Templates and skills may expect headings and FR/SC syntax. No drop-in retarget proven. |
| 11.4 timing | Confirmed as controlling constraint | DOCMOD-12 forbids migration during evidence window. Current owner hard constraint allows doc-only planning on round8/integ, not implementation, tools, CI changes, tags or deletion. Existing backlog chore is distinct. Window expiration alone is insufficient: wait actual evidence completion and applicable X06 approval. |
| 11.5–11.7 proposed actions | Not verified implementations | DOC-V1..12, DV-01..12 and estimates are proposals. No docs job, migration, benchmark or publication executed. Weeks of effort is unmeasured. Risks include silent requirement loss, false coverage, path consumers, extension compatibility and public/private mixing. |

Additional verified readers (not exhaustive):

| Reader / actual location | Consequence |
|---|---|
| [src/CMakeLists.txt:50–117](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/src/CMakeLists.txt#L50-L117) and [build_record.cpp:332–342](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tools/evidence/build_record.cpp#L332-L342) | Reads and embeds design/tokens.json, design/icons/*.svg and round4/ux/ia-catalogue.json under docs/lab/engineering/rounds. They are build inputs, not editorial files. Move to canonical resource paths only in a separately gated engineering change after RC1; verify generated bytes and runtime behavior. |
| [docs_check.cpp:1–60](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tools/repo_check/checks/docs_check.cpp#L1-L60), docs.check / docs.check_negative, r6-277 jobs driver | Existing checks run built CLI/MCP/workspace tools for examples, counts, generated MGL pages, links and samples. Checks public docs/guides, mgl, mcp, cli, architecture, catalog, metrics, samples, README and examples/README; also named docs/lab generated references. Link check is not all docs/lab. Split pure prose checks from executable product contracts; don't retire the latter just to save time. |
| [tests/ledger_cpp/CMakeLists.txt](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tests/ledger_cpp/CMakeLists.txt) | governance.ledger_validator, ledger_wording, baseline_integrity, owner_review, baseline_report, extend cases and bind depend on plans/specs/ledger/history or planted cases. Keep old behavior and explicitly test retired cases. |
| [tests/repo_check/batches/r6-291.cmake](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tests/repo_check/batches/r6-291.cmake), governance.round6_migration | Historic plans, id map, append/amendment manifests and ledger must still reconcile. Preserve machine-readable entries; a human backlog is not a replacement parser input. |
| [CMakeLists.txt:82–112](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/CMakeLists.txt#L82-L112), [tests/CMakeLists.txt](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/tests/CMakeLists.txt) | Tests and tools share build option; suites split by subsystem and legacy rounds. No direct mapping from family name to V level. CTest can register multi-assertion runners; count test registration separately from internal cases and assertions. |
| [Windows CI:238–240, 299–322](https://github.com/Coastrnaut/MidiGenesis/blob/55b1cfa0d37285d152242ee71175006cd9a7b74f/.github/workflows/windows-ci.yml#L238-L240) | Already emits per-shard JUnit and uploads/merges reports. Check actual artifact retention and identity before relying on it. Do not rerun tests in docs CI. Adding manual/ outside current path-ignore rules can trigger product CI; after evidence lane, design and test safe filters, never skip build-driving changes. |

Unverified dependencies include constructed paths, generated reports, install/package rules, product examples, research hash/citation relationships, agent skills and private evidence consumers. A targeted read is not a license to delete any folder. Inventory only allowlisted tracked paths; no traversal of excluded trees. Unknown edges block the affected retirement.

#### 11.8.2 Decision red team

These are recommendations; the strongest objection is deliberately stated for each. A changed option needs explicit owner disposition, especially where DOCMOD already governs.

| Decision | Recommendation and why | Strongest objection to recommendation | Missing option / alternative |
|---|---|---|---|
| DOC-V1 | A with pilot: keep approved Sphinx/MyST/Needs; Test-Reports optional adapter, not primary evidence store. | Extension/version coupling and large graphs can create a second complex toolchain; a nice dashboard may hide missing evidence. | A-lite: Needs plus static imported JSON, add Test-Reports only if fixture parity works. |
| DOC-V2 | A revised: completely separate docs CI, no product CMake target; minimal docs-only Python adapter if owner expands DOCMOD-05. | This breaks earlier C++ extraction choice; maintaining Python parsers risks scope creep. | B-isolated: separately built native extractor, own cache/artifact, never part of product builds; preserve DOCMOD-05 if Python expansion refused. |
| DOC-V3 | A revised: top-down product intent plus bottom-up observed behavior, independent reconciliation of all historical obligations. | Recovered implementation may encode bugs; tests may verify wrong or partial behavior. A clean slate can erase privacy/security or unrealized requirements. | Hybrid: baseline all historic FR/SC and other obligations into a noncanonical disposition inventory, then derive a small reviewed current model; not bulk publication. |
| DOC-V4 | A tailored: four verification pairings as a taxonomy, only three mandatory authored levels (stakeholder, system, component/interface); detailed unit contracts only when justified. | Four compulsory layers create fake one-to-one links and duplicate trivial requirements; three alone can obscure internal invariants. | Risk-based depth, optional design/unit nodes; same four verification categories. |
| DOC-V5 | Neither as written: explicit versioned test mapping plus existing JUnit and non-test evidence; labels optional. | Curated mapping costs maintenance and can drift when tests renamed/split. | Sidecar registration IDs and checks for unmapped/obsolete tests, with per-assertion links where one runner covers multiple requirements. |
| DOC-V6 | B initially, then staged A: retain eight skills and canonical folders until compatibility and owner amendment proven. Generate read-only projection; author canonical product requirements once. | Temporary coexistence may duplicate content and prolong cleanup. | Minimal Spec Kit transaction packet with stable references to canonical needs, then retire packet only after archived-reader migration. Do not delete immediately at record. |
| DOC-V7 | A revised: retain all protected paths by default; exact commit/path/blob archive resolver with independent deletion authorization for eligible items. | History-dependent validation complicates shallow clones/offline access; archived material can become inaccessible; tag cannot preserve a live path. | Keep live protected specs indefinitely, shrink only unprotected/eligible folders; use immutable revision links plus optional authorized tag for discoverability. |
| DOC-V8 | B revised: one manual tree under docs/ or manual/, redefine cap as maintained standalone prose outside canonical manual, report actual total files too. Prefer docs/ unless reader migration or navigation favors manual/. | Relaxing the cap invites growth and moving source may hide clutter. | Chapter budgets and duplicate-content checks, report protected/structured/generated/source counts separately; no hard cap that incentivizes giant files. |
| DOC-V9 | A: ledger alone owns feature state; requirements lifecycle is a separate field (proposed/current/superseded), not pass. | Ledger feature pass is too coarse for individual requirement evidence; stale artifacts can mislead. | Separate read-only coverage verdict by requirement/config/revision, with missing/stale/unverified explicit and no write-back. |
| DOC-V10 | A revised: Wave 0 foundation and zero-deletion pilot; first retirement only after resolver/consumers and independent loss audit. | A conservative pilot delays visible reduction; parallel delivery may produce more specs. | Pilot one closed subsystem plus one active feature in shadow mode; cap migration workload, scale only on measured results. |
| DOC-V11 | A qualified: research stays separate, link approved references and concise public methods/limitations if authorized. DOCMOD-15 curated scientific volumes not silently cancelled. | A manual without method/evidence context obscures research-derived claims; private links may be broken for public readers. | Internal curated scientific view and public redacted summary, separated publication profiles. |
| DOC-V12 | A with strict boundary: only doc-only planning on round8/integ now; implementation after evidence finish and authorized transition; deletion after actual X06 plus per-path clearance. | Waiting may waste quiet planning capacity or delay later migration. | Prepare schemas/checklists and backlog proposals now, no execution, tags or changes to main build inputs; begin waves only on real release. |

#### 11.8.3 Research additions and engineering design

Sources are official project documentation/repositories or standards catalogues unless labelled otherwise. Versions below are observed reference versions, not a tested compatible lock or claims about latest releases. Resolve exact dependency constraints, license files, wheel hashes and Python version in the pilot; record direct and transitive licenses, no automatic network downloads in normal build. Do not adopt newly released packages solely because of their version.

| Tool / method | Evidence and practical takeaway |
|---|---|
| Sphinx | Python renderer, BSD license (see [project license](https://www.sphinx-doc.org/en/master/license.html)); reference release 9.2.0 dated 2026-10-20 per [contents/changelog](https://www.sphinx-doc.org/en/master/contents.html). [sphinx-build](https://www.sphinx-doc.org/en/master/man/sphinx-build.html) supports clean builds, warning failure and parallelism. Use a separate job, clean HTML and strict references; LaTeX/PDF optional separate job, no generated HTML committed. Linkcheck contacts external URLs: local cross-references/offline paths in required build, network link audit separately, not evidence of requirement coverage. |
| MyST Parser | MIT; reference 5.2.0 (Nov 2026), [package history](https://pypi.org/project/myst-parser/) and [official docs](https://myst-parser.readthedocs.io/en/latest/). Supports Markdown with directives; legacy GitHub Markdown links/anchors need migration tests. Disable untrusted extensions/raw execution, use explicit stable anchors; prose not all needs. |
| Sphinx-Needs (useblocks) | MIT [license](https://sphinx-needs.readthedocs.io/en/latest/license.html); [9.4.0 changelog](https://sphinx-needs.readthedocs.io/en/latest/changelog.html), [docs](https://sphinx-needs.readthedocs.io/en/latest/), [demo](https://sphinx-needs-demo.readthedocs.io/). Typed nodes, links, filtering, import/export. Pin schema and IDs; reject broken links, duplicate IDs, cycles for hierarchical relations, wrong endpoint types, missing provenance. Version-sensitive link options and incremental state require clean rebuild before retirement. No auto-generated giant all-needs graph. |
| Sphinx-Test-Reports | [configuration](https://sphinx-test-reports.readthedocs.io/en/latest/configuration.html), [changelog](https://sphinx-test-reports.readthedocs.io/en/latest/changelog.html), [package 3.0.1](https://pypi.org/project/sphinx-test-reports/3.0.1/). JUnit property links require comma-delimited values; determine compatible release and license at lock (not independently verified here). [CLI](https://sphinx-test-reports.readthedocs.io/en/stable/cli.html) supports standalone needs.json conversion in documented versions; ID regex and generated case IDs must be checked. Test result needs are observations, not canonical test definitions. |
| CTest | [official command reference](https://cmake.org/cmake/help/latest/manual/ctest.1.html), [CMake 3.31.12 source, WriteJUnitXML](https://github.com/Kitware/CMake/blob/v3.31.12/Source/CTest/cmCTestTestHandler.cxx). JUnit output since CMake 3.21; emits test name/time/status and cmake_labels as a semicolon-separated property in reviewed implementation, not arbitrary custom requirement properties. Verify actual installed CMake output with fixture. JSON-v1 registration inventory and JUnit results are different artifacts. |
| Eclipse S-CORE | [Docs-as-Code](https://eclipse-score.github.io/docs-as-code/main/), [tool requirements v7.0.1](https://eclipse-score.github.io/docs-as-code/v7.0.1/internals/requirements/requirements.html), [DR-007](https://eclipse-score.github.io/score/pr-3413/design_decisions/infrastructure/DR-007-infra.html). Real project using a typed metamodel and rules, exported data and tool verification. Reuse concepts, not safety certification claims or entire process stack. Check actual project and dependency license before copying anything. |
| StrictDoc | Apache-2.0 [supported formats](https://strictdoc-project.github.io/formats/), [FAQ](https://strictdoc.readthedocs.io/en/latest/latest/docs/strictdoc_03_faq.sdoc-TABLE.html), [0.33.0](https://pypi.org/project/strictdoc/0.33.0/). Dedicated SDoc and ReqIF/exports; credible alternative if requirements exchange becomes central. Sphinx integration is not seamless round-trip authoring. Do not operate both canonical requirements models. |
| Doorstop | [docs](https://doorstop.readthedocs.io/en/latest/index.html), [item format](https://doorstop.readthedocs.io/en/latest/reference/item.html), [repository](https://github.com/doorstop-dev/doorstop). Version-controlled item files and traceability validation. Historical package license varies (e.g. [1.6b2 LGPLv3](https://pypi.org/project/doorstop/1.6b2/)); verify current release/license, not recommended for file-count goal. No current release verified here. |
| BMW LOBSTER / TRLC | [LOBSTER AGPL-3.0](https://github.com/bmw-software-engineering/lobster/blob/main/packages/lobster-monolithic/README.md), [TRLC GPL-3.0](https://github.com/bmw-software-engineering/trlc/). Traceability evidence and typed requirements language respectively. Independent command use need not relicense original MIT code, but redistribution/modification/integration has obligations; no vendoring or license conclusion without review. Versions not verified. Not necessary for pilot. |
| arc42, Diátaxis, ADR | [arc42](https://arc42.org/), [template license](https://arc42.org/license/), [Diátaxis](https://diataxis.fr/start-here/), [Nygard ADR](https://www.cognitect.com/blog/2011/11/15/documenting-architecture-decisions). Use arc42 for context, boundaries, runtime, interfaces and quality risks; Diátaxis for tutorial/how-to/reference/explanation; ADR for context, decision, consequences, supersession. They complement rather than duplicate the V. arc42 template license is distinct from authored content; check attribution/share-alike if copying template. |
| ISO/IEC/IEEE 29148 and 15288 | Official [29148:2018](https://www.iso.org/standard/72089.html), [draft revision](https://www.iso.org/standard/94091.html), [15288:2023](https://www.iso.org/standard/81702.html). Requirements processes/information items and system life-cycle processes respectively; public summaries do not mandate four V levels or waterfall. Use clear, necessary, feasible, verifiable and traceable requirements as engineering guidance, not a claim of conformity or access to the complete paid standards. Verification asks whether specified requirements are met; validation asks whether intended use is met. Tailor to music product and distinguish human acceptance from technical tests. |

Performance evidence is limited. The maintainer's [historical synthetic benchmark](https://sphinx-needs.readthedocs.io/en/stable/performance/script.html) reports 6,108.26 s, 728.82 s and 564.76 s for a 100-page/10,000-need/100-needtable case across its tested configurations. These are old, workload-specific measurements, not predictions of current versions or MidiGenesis. The [maintainer benchmark workflow](https://sphinx-needs.readthedocs.io/en/latest/contributing.html) tracks build time and peak memory. Measure actual cold and warm HTML, needs.json size, peak RSS, incremental change, link validation and optional PDF separately at 500/2,000/10,000 needs plus realistic edge densities and test-result snapshots. Record pinned versions, runner resources, command and repeated samples. Proposed pilot budgets: cold HTML <=120 s at 2,000 needs, <=300 s at 10,000 on designated docs runner, warm edit <=30 s, peak <=2 GiB; review rather than falsify if exceeded. These are proposed thresholds, not measured results. Limit full-graph renderings and broad filters; preserve correctness if optimization needed.

Examples and evidence limitations: [Zephyr requirements guidance](https://docs.zephyrproject.org/latest/safety/safety_requirements/getting_started/getting_started_with_requirements.html) shows an established RTOS adopting StrictDoc for requirements; [ONAP migration guide](https://docs.onap.org/en/latest/guides/onap-documentation/needs-sphinxcontrib-to-sphinx-needs.html) describes migrating an existing needs documentation toolchain; S-CORE shows a real metamodel. None proves that a thousand historical, gated Spec Kit folders were safely retired. [REVERE](https://ucrel-web.lancs.ac.uk/people/paul/publications/rgs99_refsq.pdf), [RREDD](https://sol.sbc.org.br/index.php/sbqs/article/view/15435), [Reversa preprint](https://arxiv.org/abs/2605.18684) are candidate recovery literature, not independently replicated evidence for this project; full texts and results were not verified here. Do not call these proof of reverse-V success. No independent benchmark of the full proposed stack or verified comparable deletion case was located. Validate through controlled project pilot.

**Recommended reverse-V method.** Start from owner/user goals, actual supported workflows, governance/security constraints and product boundaries. Build a provisional current requirement model, inspect implemented CLI/MCP/UI and tests for observed behavior, compare every still-binding obligation (including unimplemented, blocked, negative, privacy, performance and limitations). Classify recovered behavior as observed, inferred or proposed, not desired merely because it exists. Resolve differences through owner/lead review; do not canonize bugs. Preserve retired/superseded obligations in a provenance inventory with successor or signed reason. Assign stable product IDs independent of MG feature and FR sequence; retain aliases such as MG_001_FR_001 with exact source revision/path/anchor. A many-to-many mapping is normal. No test-count or traceability-count target substitutes for substantive review.

| V layer | Example for MidiGenesis | Verification / validation |
|---|---|---|
| Stakeholder need | Musician develops and exports an editable song without losing chosen material | Actual owner/user workflow and DAW import, listening only when actually performed |
| System requirement | Offline generation and locked-region preservation; export retains timing and track roles | End-to-end system acceptance, independent MIDI parser, negative controls |
| Architecture / component / interface | Workspace transaction, generator boundary, CLI/MCP contract, provider consent and provenance | Integration, fault injection, parity, no-send and architectural constraints |
| Detailed design / unit (only as needed) | Tick arithmetic, bounded parsing, RNG substreams, overlap and lock enforcement | Unit/property/mutation checks, independent oracle |

Represent need, req, design, test, evidence, decision and limitation nodes. Keep feature MG record imported read-only; separate requirement lifecycle from feature state and test outcome. Example links derives_from, refines, satisfies, verifies, evidenced_by and supersedes, with typed endpoints and cardinality rules. A test may verify several requirements only with explicit assertion references; several tests or inspection may verify one requirement. Separate automated checks, manual acceptance, DAW/device results, and scientific exploratory results. A skipped, flaky, stale, unobserved or simulated result cannot verify a real capability. Record config/platform, exact source/manifest SHA, method, expected/actual result and reviewer. Windows run-of-record status is not granted to Linux/macOS development results. No link graph implies independent correctness.

**Artifact-only test and build contract.** Product CI remains responsible for compiling and executing its existing tests. Reuse already generated JUnit and approved manifest summaries, with revision, preset/configuration, tool version, shard, attempt, exit status and artifact digest; never relabel older data as current. A docs-only allowlisted mapping from stable test key (configuration + CTest name + assertion identifier if applicable) to canonical needs IDs joins these artifacts. If using Test-Reports, transform a *derived copy* to add a dedicated comma-separated requirement property; retain original XML bytes and provenance, do not mutate original evidence. Labels may help selection but not automatically become requirement IDs; CMake labels are semicolon lists, so explicit mapping is safer than changing test registration or trusting arbitrary property export. Reject unknown names, duplicate shard cases, missing configs and mismatched source; preserve failure/disabled/skipped/retry/unknown. Missing artifacts yield explicit unavailable/stale coverage, not pass. Strip system-out, absolute paths and sensitive metadata from public derivatives; never import unrestricted raw runs. Use bounded XML parser without external entities and safe JSON schema. Docs runner never builds product, invokes CTest, calls provider, reads live run trees, or writes ledger. Use fixtures for adapter tests; artifact download only from authorized exact run; no live dependency on a build job, no scheduling of product CI from docs, no product target referencing manual, no docs step in default gate. Existing native checks that protect product behaviors remain until replacement equivalence and owner approval. Separate pure documentation acceptance from product integration/verification; a changed safety check or moved runtime resource is a gated engineering change, not docs CI.

**Spec retirement protocol.** DOCMOD-04 conflicts with physical removal of gated paths. Until explicit amendment, no gated or frozen deletion, even after X06. A tag at migration baseline may point to a later working version, not original gated bytes; use each record's original source_revision + spec_path and exact per-file Git blob/byte digest, plus named amendments and current approved wording/repath history. Preserve all historic versions and actual path references, not just spec.md. Tag is optional discoverability/retention aid, not authority or sole locator. If authorized, use a protected annotated tag on verified pre-migration commit and prove original revisions remain reachable through ordinary history; no tag created here. Record separate append-only retirement manifest/catalog keyed by original MG ID, each file and revision, old path, blob, SHA-256/size, disposition, successor IDs, reader mapping, approvals and rollback commit. Do not rewrite frozen historical ledger record fields, registrations, deviations or manifests. Extend validators with an explicit retired-spec resolver for approved entries: live mode unchanged; archived mode checks exact original tree, recorded task/checklist/clarification semantics, amendments, source ancestry, permitted drift, and required completeness. Missing objects, shallow clone without archive data, wrong revision/path/hash, unapproved removal, tampering or dangling successor fail closed; no network fetch hidden in product build. Full-history independent preservation audit and small explicit product integrity check only as authorized. If old direct consumer requires original live path, keep that file/folder until migrated and independently accepted. Research path/hash pins remain live unless owner and research explicitly authorize a compatible resolution; no access to holdout or sealed backup for proof. Existing repath is for narrow substitutions, not deletion exemption. Recover exact bytes in a fresh full-history clone using Git object reads on allowlisted paths; compare negative fixtures and before/after validator results including governance.r6_spec_frozen_at_gate, ledger_validator, round6_migration, owner_review, baseline checks. Revert ordinary migration commit on failure; never edit gated evidence or rewrite history to make checks green.

#### 11.8.4 Wave plan and backlog reconciliation

All execution below is proposed and deferred until actual evidence runs finish and owner authorizes activation. Only doc-only planning on round8/integ before then. No new IDs, tag, CI, renderer installation, spec modification or deletion in this review. Preserve feature throughput: one dedicated docs lane initially, product delivery proceeds on existing dependencies; integrate product-required reader changes as small normal gated features, not a sprawling documentation refactor. Each wave has a small signed acceptance and rollback boundary. No target number of retired folders at the expense of evidence.

| Wave | Scope / retirements | Acceptance and safety | Docs CI only |
|---|---|---|---|
| P (planning only) | Inventory design, authority conflicts, mapping, metamodel sketch, draft backlog. Zero folders retired. | Owner decisions, exact baseline, allowlist and ownership; no environment/RC1 change. | None yet. |
| 0 (post-evidence foundation) | Locked separate docs environment, stable metamodel, read-only ledger/Spec Kit inventory, sample system needs and one subsystem, artifact adapter fixtures. Zero retirement. | Clean docs build from checkout without C++ compiler/binaries, no product gate dependency, original files intact, fixture positives/negatives, license/security inventory, initial measured costs and no fabricated result. Compare against baseline. | Schema/link/type/cycle/provenance checks, HTML, synthetic JUnit/ledger cases, offline internal references, timing/RSS. |
| 1 (reverse-V pilot) | One closed, low-risk subsystem (candidate: basic MIDI I/O or MGL parser after actual consumer audit) plus one active feature in shadow mode. Sample MG-001 and MG-987 for format diversity, not a deletion list. Zero retirement; map all FR/SC, clarifications, tests and obligations, current manual. | Independent loss audit AC-021, negative and blocked obligations retained, actual user/system/component mapping, existing product evidence identified, human validation limits explicit. No feature pass inferred. | Coverage inventory, orphan/duplicate/alias checks, example references, clean vs incremental consistency, approved artifact display. |
| 2 (reader and policy migration) | Migrate exact consumers and introduce retired-spec resolver only after owner amendment; keep live evidence until proved. Move build-driving assets only in separately gated work. Zero deletion until resolver accepted. | Planted archive success and failures; exact historical record equality; spec/plan/task/checklist semantics; registered paths unchanged; full-history independent restore; normal native gates for C++/CMake/test changes, no mg_core Qt linkage. | Catalog and restoration tests on synthetic fixtures, completeness and source provenance, no product tests run in docs job. |
| 3 (first bounded retirement) | Select up to 10 actual ledger-confirmed eligible closed folders from pilot subsystem; exact paths and reasons in signed catalog before removal. No pending/blocked/ambiguous or protected live-pin folders. Retire only after actual X06 and authorized archive policy. | Each file mapped/retained/superseded with reviewer; original versions reachable, hashes match, current docs cover every still-binding obligation; compare validators before/after; rollback drill. Product-side integrity check remains. No deletion if unknown consumer. | Restore and link checks, per-folder disposition completeness, HTML and artifact provenance. |
| 4 (rolling subsystem waves) | MIDI/MGL/CLI/MCP; generators/theory/analysis; workspace/storage and studio/audio; optional providers/security; build/verification and contributor docs. Start with batches 10–25 eligible folders, expand only on measured defect/review cost. Actual folder list derived from approved inventory and ledger, not numeric ranges. | Each wave repeats loss audit, independent reviewer, unchanged protected files, test evidence and runtime consumer proof. New feature docs delivered with feature; old specs stay until separate retirement accepted. Review backlog throughput and stop if regressions rise. | Requirement/test graph, local links, examples from existing artifacts, stale/unknown results, per-wave catalog and performance metrics. |
| 5 (future Spec Kit and consolidation) | Pilot approved template/output integration; then shrink eligible completed packets. Consolidate manual/user handbook/reference/architecture, retained governance entry points, generated views and eligible docs/ prose; preserve scientific and protected trees. | Eight skills unchanged unless owner explicitly changes; canonical folder rule amended before change; actual skills tested on a planted feature, bind/checklists/analyze/converge/gate and rollback proven. No immediate deletion on record. Verify doc count honestly and old links/paths. | Template/projection fixture tests, manual navigation, cross-reference, public/private profile, no C++ invocation. |
| 6 (release docs) | Independent final audit, versioned HTML/PDF; no further deletion by default. Publication separate owner action. | All protected records remain verifiable; unresolved limitations and out-of-scope items clear; accessibility/navigation and license/privacy checks; exact version and source, reproducible model and content. No release or tag without explicit permission. | Clean HTML, PDF on demand, redaction allowlist, offline link integrity, optional external link job, publication artifact review. |

No specific historical folder is authorized for deletion by this table. A folder with a current ledger pass can still be blocked by a live reader, amendment, frozen citation or missing artifact. A completed feature does not imply its spec is disposable. The total eligible count and actual first batch are unknown until inventory and independent review. Product build independence means no additional product build/gate overhead attributable to docs rendering; it does not mean weakening existing safety checks.

Re-scope DV handles (no allocation here):

| Handle | Revised deliverable / wave |
|---|---|
| DV-01 | Minimal typed metamodel and rule fixtures / 0 |
| DV-02 | Explicit docs Python scope, lock, license and reproducibility / 0 |
| DV-03 | Standalone docs CI, input allowlists, negative independence test, performance budgets / 0 |
| DV-04 | Read-only test registration-to-requirement sidecar and JUnit adapter; no mandatory label changes / 0–1 |
| DV-05 | Read-only ledger view, provenance and stale status / 0 |
| DV-06 | Stakeholder needs, intended workflows and recovery inventory / 1 |
| DV-07 | System requirements, independent acceptance and per-obligation dispositions / 1 |
| DV-08 | Component interfaces, arc42 and risk-based detailed design / 1 and 4 |
| DV-09 | Shadow Spec Kit projection then authorized workflow compatibility pilot / 1 and 5 |
| DV-10 | Protected path/byte catalog, archive resolver, explicit owner tag policy and migration/negative tests / 2 |
| DV-11 | First signed retirement and repeated subsystem waves / 3–4 |
| DV-12 | Independent loss audit per wave, honest count and final release verification / all |

DM-001..060 disposition, grouped exhaustively below. These are proposed consolidations, not cancellations of approved acceptance criteria. Keep DM IDs and crosswalk until actual feature allocation; unresolved scope remains in backlog, not discarded.

| DOCMOD handles | Fold / retain / drop proposal |
|---|---|
| 001–010 | Fold into P, DV-01/02/10/12: baseline, decisions, ownership, protected boundaries, registry, preservation, migration/publication schema, rollback. |
| 011 | Supersede standalone default-build mg_docs target only if DOC-V2 owner approves; otherwise isolate native extractor. |
| 012–020 | Fold into DV-05/10/12: Git inventory, classification, exact bytes and direct/dynamic dependency graph, links/source/glob/manifest checks. |
| 021–030 | Fold into DV-04/05/06/07/08/09/10: discovery, requirements, acceptance, tasks/amendments, ledger, gate and research pointers, traceability and deterministic serialization. Research adapter read-only approved references, no new raw-data ingestion. |
| 031–035 | Fold into DV-01/02/03/10: Sphinx/MyST, metamodel, staging, stable anchors. |
| 036–045 | Fold into DV-06/07/08/09/12 and waves 4–5: library index, governance, user/composer manuals, architecture, reference, requirements, engineering, agents, verification. Keep content purpose, not rigid physical volumes if owner agrees. |
| 046–047 | Retain under research authority; internal curated links/views and public allowlist, no movement of original evidence. DOCMOD-15 still binding until changed. |
| 048–050 | Fold into DV-09/12: active steering, canonical role prompts and independent editorial provenance; no duplicate hand-maintained prompt system. |
| 051–054 | Fold into DV-10/11/12: migration plan, validation, rollback and separately approved moves. |
| 055–056 | Fold into DV-03/12: independent CI and publication security. |
| 057–058 | Retain as separate optional publication jobs, owner authorization; HTML/PDF from same canonical manual. |
| 059–060 | Fold into DV-09/12: future workflow amendment and independent final audit. |

#### 11.8.5 Owner decision questions (recommended option first)

The following choices are standalone and intentionally fewer than the original separate questions where related. No answer is assumed. Choices that change standing DOCMOD or CLAUDE.md/constitution rules require actual owner words and lead-session amendments.

1. **Documentation toolchain (V1):** A. Keep Sphinx/MyST/Needs and pilot Test-Reports only if fixture-compatible. B. Sphinx/Needs with plain JSON result views only. C. StrictDoc instead.
2. **Docs isolation and Python (V2):** A. Allow narrowly scoped Python rendering and read-only docs adapter/validation in separately locked CI; replace DOCMOD-05 native extractor requirement. B. Keep DOCMOD-05, compile Qt-free extraction tool separately from product and use Python for rendering only. Neither adds docs to product CMake/gates.
3. **Requirements reconstruction and V depth (V3/V4):** A. Top-down product intent + observed behavior + independent legacy obligation disposition; three mandatory authored layers and optional detailed design/unit, four verification categories. B. Four compulsory authored levels. C. Bulk import then prune. All preserve unresolved and negative requirements.
4. **Verification data (V5/V9):** A. Existing JUnit/manifest artifacts + versioned explicit mappings, ledger alone owns feature status; missing/stale visible. B. Requirement labels in CTest plus adapter (still no docs job running tests). C. Manual mapping/results only.
5. **Future Spec Kit (V6):** A. Keep eight skills and current folders initially, shadow projection, then pilot owner-approved output changes with canonical needs and minimal transaction packets. B. Permanent mirror with all folders retained. C. Immediate retarget only after proven skill/reader compatibility and explicit amendment.
6. **Historical specs (V7):** A. After X06 and explicit amendment, migrate readers first, preserve exact per-record commit/path/bytes, authorize protected archive tag separately, retire eligible folders in signed waves; keep every unresolved/live-pin folder. B. Retain all gated folders in live tree; retire only unprotected prose. C. Move eligible files to archive directory instead of history-backed retirement. No option permits changing frozen bytes or registration.
7. **Documentation layout/count (V8):** A. One canonical manual tree, fewer than 40 standalone maintained prose documents outside it as a goal, report actual page/file/protected counts; no hiding counts. B. Fixed cap includes every source page (accept a smaller manual). C. No numeric cap, use duplicate-content and maintenance measures.
8. **Wave scope (V10):** A. Zero-deletion pilot, reader migration, then small retirement waves tied to feature delivery. B. Retain all history until full manual complete, then staged retirement. C. Manual-only modernization without retirement.
9. **Scientific volumes and publication (V11):** A. Keep research-owned originals, internal curated references and separate authorized public summaries; amend DOCMOD-15 if replacing volumes. B. Retain eleven-volume curated scientific views as originally approved. C. Link-only manual and no scientific view. Publication still separately authorized.
10. **Timing (V12):** A. Doc-only planning now on round8/integ; actual implementation after evidence completion and owner activation, deletion only after X06 plus per-path approval. B. All planning and execution after X06. No option permits RC1 interference.

**PM next action:** present questions, obtain precise owner decisions once, reconcile with DOCMOD and active backlog in the authorized planning lane. Do not allocate DV/MG features, implement, change CI, create tags, retire folders or modify main code on the basis of this review. Refresh actual main and branch refs at activation. This review did not run tests or prove archive migration, and did not verify all dynamic readers or a real full-stack performance result. Preserve these limits in the handoff.

### 11.9 Owner decisions on DOC-V1..DOC-V12 (2026-12-09, about 21:24 EST)

**Superseded by 11.10.** The owner's "all recommended" was recorded here against the PM options in 11.5. The owner then answered the independent review's questions (11.8.5) one by one, and those answers stand.

The owner answered "all recommended" in the PM session, given after the choices in 11.5 were presented with recommendations first. So every DOC-V decision takes its option (A):

| Decision | Approved option |
|---|---|
| DOC-V1 | A: Sphinx + MyST + Sphinx-Needs + Sphinx-Test-Reports, in a locked, separate docs environment |
| DOC-V2 | A: docs build only in their own CI job and local command; no CMake target; DOCMOD-05's `mg_docs` is dropped |
| DOC-V3 | A: rebuild top-down from the running product, then link in still-valid Spec Kit FR/SC as `derived_from`; retire the rest |
| DOC-V4 | A: four V levels, each paired with a test level |
| DOC-V5 | A: requirement ids in CTest labels or properties, exported with `ctest --output-junit`, imported by Sphinx-Test-Reports |
| DOC-V6 | A: keep the eight-skill Spec Kit workflow, retargeted to write needs pages; `specs/NNN/` becomes temporary |
| DOC-V7 | A: wave-by-wave deletion of spec folders behind one annotated archive tag |
| DOC-V8 | A: the manual sources live in one top-level `manual/` tree, counted as one system; `docs/` stays within the cap |
| DOC-V9 | A: `.autonomy/ledger.json` stays the status authority; the manual reads it only |
| DOC-V10 | A: Wave 0 scope as in 11.5; later waves follow the backlog |
| DOC-V11 | A: paper and research records stay out of the manual, which links to them |
| DOC-V12 | A: the backlog chore now; DV items planned on `round8/integ` now (doc-only); Wave 0 implementation after Round 8 reaches main; deletions only after X06 |

These decisions supersede DOCMOD-05 (C++ extraction and `mg_docs`) and narrow DOCMOD-15 (the scientific volumes become links). All other DOCMOD decisions stand where compatible.

Still to come, each needing separate owner words:
1. **Python exception:** the CLAUDE.md wording for the Sphinx docs environment (DOC-V1/V2), in the lead session.
2. **Spec Kit rule:** the CLAUDE.md change retargeting Spec Kit output to the manual (DOC-V6), in the lead session.
3. **Archive tag:** creating the annotated archive tag before the first retirement wave (DOC-V7).
4. **Publication:** GitHub Pages or PDF (DOCMOD-10 stays: separate authorization).

The independent ChatGPT review (11.8), when added, may recommend changes. The owner decides whether to revisit any choice.

### 11.10 Owner decisions on the independent review's questions (2026-12-09, about 21:35 EST; supersede 11.9)

The owner answered each question in 11.8.5 in the PM session, after the PM put them as standalone questions. The answers are verbatim option labels, and all are the recommended option A:

| Question | Owner answer | Meaning (from 11.8.5) |
|---|---|---|
| Q1 Toolchain (V1) | "A Sphinx+Needs, pilot (Rec.)" | Keep Sphinx/MyST/Sphinx-Needs; pilot Sphinx-Test-Reports only if fixture-compatible |
| Q2 Isolation and Python (V2) | "A Narrow Python (Rec.)" | Narrowly scoped Python for rendering and read-only docs adapters and validation, in a separately locked CI; replaces DOCMOD-05's native-extractor requirement; nothing added to product CMake or gates |
| Q3 Reconstruction and depth (V3/V4) | "A 3 levels + optional (Rec.)" | Top-down product intent plus observed behaviour plus an independent disposition of every legacy obligation; three mandatory authored layers (stakeholder, system, component/interface), optional detailed design/unit, four verification categories |
| Q4 Verification data (V5/V9) | "A Mapping file (Rec.)" | Existing JUnit/manifest artifacts plus a versioned, explicit test-to-requirement mapping; the ledger alone owns feature status; missing or stale results shown |
| Q5 Spec Kit (V6) | "A Shadow, then pilot (Rec.)" | Keep the eight skills and current folders at first; shadow projection into the manual; then pilot owner-approved output changes |
| Q6 Historical specs (V7) | "A Signed waves (Rec.)" | After X06 and an explicit amendment: migrate readers first, preserve exact per-record commit/path/bytes, archive tag authorized separately, eligible folders retired in signed waves; unresolved or live-pinned folders kept |
| Q7 Layout and count (V8) | "A One manual, honest count (Rec.)" | One canonical manual tree; a goal of fewer than 40 standalone maintained prose documents outside it; actual page, file and protected counts reported |
| Q8 Waves (V10) | "A Zero-deletion pilot (Rec.)" | Zero-deletion pilot, then reader migration, then small retirement waves tied to feature delivery |
| Q9 Science and publication (V11) | "A Curated internal (Rec.)" | Research-owned originals, internal curated references, separately authorized public summaries; DOCMOD-15 to be amended to match |
| Q10 Timing (V12) | "A Plan now (Rec.)" | Doc-only planning now on round8/integ; implementation after the evidence finishes and owner activation; deletion only after X06 plus per-path approval |

**Effect on earlier decisions:**
- DOCMOD-05 (C++ extraction) is replaced by Q2.
- DOCMOD-15 is to be amended per Q9.
- Every other DOCMOD decision stands.
- The wave plan and the DV-01..DV-12 re-scope in 11.8.4 are the planning basis.

**Still needs separate owner words:**
1. **CLAUDE.md Python exception** for the locked docs environment (Q2), in the lead session, before Wave 0.
2. **Amendment for any Spec Kit output change** (Q5), at the pilot.
3. **Amendment for spec retirement and the archive tag** (Q6), after X06.
4. **Wave 0 activation** after the evidence lane.
5. **Any publication.**

**Not authorized now:**
- allocating DV/MG ids;
- implementation;
- CI changes;
- tags;
- retirement;
- main code changes.

## 12. Steering round 2: repo state and high-value opportunities (owner request 2026-12-09, about 22:00 EST)

**Owner request (paraphrased by the PM):**
- another round of independent steering;
- deep research on the state of the repository;
- high-value opportunities to implement and to experiment, generating more work for the living backlog.

**Process:**
1. The independent reviewer writes 12.2 on `round8/integ`.
2. The PM reviews it in 12.3.
3. The owner decides in 12.4.
4. Only then does the reviewer update `docs/lab/engineering/backlog.md` on `chore/r8-living-backlog`, through a second prompt.

### 12.1 PM brief: state at the request

**Branches:**
- `main` carries the freeze records, deviation items 36-41 and sections 8-11 of this file.
- `round8/integ` (after main is merged into it) carries the Round 8 work in progress: 61 commits of tooling, layout, governance and the pending branch-local ledger.
- `chore/r8-living-backlog` (18124b2bf) holds the living backlog. It folds the Round 8 master plan, the fold register and the Wave P documentation plan, and merges into `round8/integ` at the next amendment window.

**RC1 (exploratory, owner 2026-12-09 12:05 EST):**
- MG-769 freeze 3190b5597, record 3b30d4a9b. The paid lane runs until Sat Dec 12 23:59 EST under a combined 1000 USD cap: Evidence 500, MIDI 400, buffer 100.
- **Evidence lane, in order:**
  1. RP-031 stage 2 (running);
  2. supplement blocks R-1..R-6;
  3. offline entries, from a detached worktree at 3b30d4a9b (deviation disclosures pending): 24 ordinary entries, plus 11 corpus entries run as frozen without the regenerated corpus (owner 21:44 EST);
  4. one quiet window for E06/E29/E41/E46/E49;
  5. the MIDI lane (high-effort songs for Ableton) after that.
- Round 8 merges into main through batch gates once the experiments are done, while MIDI runs (deviation item 41, CLAUDE.md 55b1cfa0d).

**Decided directions:**
- Reproduction in the order Windows (same host), then Linux (WSL), then macOS (A-ind).
- The 400 USD study is exploratory, on research-written development briefs; it makes no confirmatory claim.
- The documentation system per 11.10: Sphinx/MyST/Sphinx-Needs, a reverse-V with three authored layers, a mapping file for tests, Spec Kit unchanged with a shadow projection, a zero-deletion pilot, then signed retirement waves after X06.
- Repository Python is cut to the experiment pipeline and, from Wave 0, the docs environment.

**Known gaps the reviewer may weigh:**
- the frozen runner has no route to the X38 regenerated corpus;
- evidence-build.json is untracked at the freeze SHA (a registration gap);
- MG-1086 spec deletion is re-scoped to 11.10;
- product items deferred in the post-experiments sweep: the fullsong dry-run probe, runner_slim flake, oracle flags, MG-962 D16/D18, pin_manifest, MG-965 follow-up, MG-642 AB 4096, MG-896.

### 12.2 Independent review (ChatGPT, 2026-12-09 EST, round8/integ SHA 463505914ecdccbbbaedcbcb79bb8c84a9cae318, backlog SHA 2df1d91f63a5b1eec731dd92137d2ee3787f5876)

**Disposition: conditional approval of a musician-first next tranche, with safety, evidence integrity and measured engineering feedback ahead of feature expansion.** The system already has substantial machinery. The highest return comes from making existing capabilities dependable, audible, steerable and transferable into Ableton. Do not add another generation engine, another workspace or another agent framework merely to increase the feature count.

This is an independent planning review, not an implementation authorization, gate result or scientific finding. The owner and PM must decide in 12.3–12.4 before a later backlog amendment. No MG IDs are allocated. No paid run, build, test, tag, deletion or publication was initiated. No protected data was accessed. All execution recommendations below mean after the applicable authorization and evidence-lane release, with the original rules in force.

#### 12.2.1 Repository state

**Snapshot and method.** [Integration snapshot](https://github.com/Coastrnaut/MidiGenesis/tree/463505914ecdccbbbaedcbcb79bb8c84a9cae318); [living backlog snapshot](https://github.com/Coastrnaut/MidiGenesis/blob/2df1d91f63a5b1eec731dd92137d2ee3787f5876/docs/lab/engineering/backlog.md). The inspected integration tip is 463505914 itself. The backlog is newer than 18124b2bf. The two are separate snapshots, not one atomic checkout. Read the PM brief, earlier steering and owner decisions, backlog contract and item tables, source and test registrations, master plan, selected research reports, experiment README, project rules, and ledger state fields. This was a scoped Git/API source review, not a full checkout, line-by-line audit of all translation units, expanded CTest inventory or independent run of the research pipeline. The Git tree counts below are exact for the enumerated trees. Unknowns are not passes.

Labels used throughout: **V** = verified code, source text or Git/CI metadata at stated revision; **R** = reported measurement/claim in repository, not independently reproduced; **I** = inference, proposal or estimate; **U** = unavailable/unverified. Source paths with line numbers refer to the pinned integration snapshot unless stated otherwise.

**What is present today**

| Capability | Evidence and boundary |
|---|---|
| Offline composition foundation | V: src/CMakeLists.txt:38–48 builds mg_platform and mg_core; mg_core links the platform abstraction, not Qt in that declaration. Core offline/network-free and deterministic requirements are explicit in .specify/memory/constitution.md:19–23. This is architecture inspection, not a new dependency audit. |
| MIDI score representation and interchange | V: src/midi/smf.cpp:57–120 bounded file/track/event/meta parsing; :155 same-tick program ordering; :170 writer; :285–315 overlap policy/report; :346 onward versioned score-to-SMF conversion. V: src/export/production_midi.cpp:139–215 resolves control-lane types, reserved controllers and track names. R: the existing master plan describes production export/stems. Verify actual loss modes rather than claiming all MIDI is round-trippable. |
| Theory, MGL, generation and arrangement | V: src/theory, src/mgl, src/generators, src/arrange and src/composer exist with nontrivial implementation. src/generators/edit.cpp:127–175 supplies key, chords, meter and seeded substream to a selected strategy and regenerates notes. R: master plan §1.3 lists 292 strategies, 57 genres, 129 MGL constructs, 124 metrics and 80 MCP tools from README. U: exact live catalog counts at this SHA. Do not confuse catalog entries with audible usefulness. |
| Analysis and evolution | V: src/analysis, src/evolution and src/mcp/evolution_tools.cpp exist. Analysis includes album duplicates, motif map, relations and sequence. R: manuscript reports specific metric and parser defects. I: use actual-event diagnostic findings instead of treating a composite as a quality oracle. |
| Persistent studio and edit history | V: src/workspace/service.cpp:46–109 uses revision tokens, revision loading and lock identity; src/gui/document.cpp:73–83 and :133–254 has autosave/checkpoint/journal and asynchronous store scheduling. Constitution :72–73 requires one transaction path, durable acknowledgments and recovery. U: current end-to-end recovery behavior without a run. |
| AI-assisted orchestration | V: src/orchestration/role_tool_session.cpp:8–33 builds role-specific allowed tools from an immutable snapshot; :49–52 bounds staged proposals; src/orchestration/variant_jobs.cpp:268–276 validates request/token/time budgets. V: src/ai/provider.cpp, provider_profile.cpp and src/qt exist. R: manuscript identifies Claude and local Qwen as used providers. Consent, no silent fallback and no automatic downloads remain requirements; no fresh real provider validation was undertaken. |
| Album workflow | V: src/composer/album.cpp:44–104 validates text, motif structure, UTF-8 and strict JSON fields; src/cli/studio_album_export.cpp:64–74 addresses revision or branch; file implements album/export operations. R: docs/lab/production-strategy.md:75–105 proposes album bible, track arc and per-track production. I: improve continuity and usability of that path rather than build a second album format. |
| GUI, piano roll and audio preview | V: src/gui, src/pianoroll, src/timeline, src/export/audio.cpp, streaming.cpp and render_cache.cpp present. FluidSynth adapter already exists, see OPP-06; current optional library and SoundFont are not bundled. U: actual installed real backend/latency/audio quality. |
| CLI and MCP | V: src/CMakeLists.txt:153–181 creates midigenesis, mg_mcp, midigenesis_mcp, mg_studio_cli and midigenesis_studio_core; src/cli/studio_core.cpp:36–92 declares exit/error conventions; album export source at :1–6 documents common core and manifest. U: exact current exposed command/tool enumeration and complete GUI/CLI/MCP behavioral equivalence. |
| Experiment infrastructure | V: scripts/experiments/README.md:24–46 describes native mg_evidence run, registry, op, results, release/build and thin Python wrappers, alongside independent Python stats/theory references. tools/evidence contains execution, statistics, verification and reporting sources. R: old Python/native equivalence reports exist; not independently rerun. |

**Size and shape (V: nontruncated scoped Git trees, C/C++ suffixes cpp, cc, cxx, h, hpp, c).** Bytes are uncompressed Git blob lengths, not LOC, installed size, complexity, unique physical files on disk or coverage. No full-repository recursive traversal was needed.

| Tree | Tracked blobs | C/C++ blobs | C/C++ bytes |
|---|---:|---:|---:|
| src | 942 | 925 | 12,826,062 |
| include | 502 | 502 | 2,366,740 |
| tools | 342 | 334 | 5,898,328 |
| tests | 6,418 | 1,319 | 16,202,944 |
| scripts | 66 | 0 | 0 |

Tests contain 1.066 times the C/C++ bytes of src+include, or 0.768 times the total including tools. Neither ratio establishes excessive testing: generated fixtures, duplication, case registration and actual runtime matter more. Top src groups by C/C++ bytes: gui 2,270,642; orchestration 1,901,026; analysis 1,416,205; cli 1,191,177; generators 862,418; mgl 816,158; workspace 753,807; mcp 711,594. Largest candidates: theory/fixtures_v1.cpp 179,332 B, workspace_qt/sqlite_store.cpp 129,670 B, gui/mainwindow.cpp 122,526 B, gui/studio_shell.cpp 117,265 B; tests/tools/real_validation.cpp 253,849 B; tools/repo_check/checks/round6_migration.cpp 118,533 B. They warrant cohesion, consumer, mutation and build-impact analysis, not automatic splitting. tests/r6 contains 3,250 tracked blobs, 297 C/C++ blobs; tests/r7 96 and 18 respectively. Tools/repo_check contains 132 C/C++ blobs and 3,090,279 bytes; tools/evidence 153 and 2,313,046 bytes. scripts/experiments is 65 tracked blobs in the scoped scripts tree; no claim of 65 experiment entries.

**Architecture seams and cost.** V: root CMakeLists.txt:65–89 enables Qt/tests and includes tools and tests in the same test option. src/CMakeLists.txt:38–48 and :153–185 separates platform, core, MCP, CLI and Qt entry. The architecture should preserve core math/score semantics, platform IO, one workspace mutation boundary, shared export/diagnostic contracts and provider policy outside core. R: master plan §1.3 identifies runtime resources under historical docs paths and multiple evidence runner paths; §4.2 calls for measured target/TU/dependency/regex/IO inventory. I: focus on removing duplicate orchestration and parser semantics only after proving parity; avoid source moves that produce broad rebuilds without measurable benefit.

**Tests.** V: tests/CMakeLists.txt:23 onward includes per-area files and additional historical registrations. Static counts below are literal direct add_test(NAME ...) registration sites in each named tests/<suite>/CMakeLists.txt, excluding comments, without expanding loops/includes/macros/configuration. They are not counts of actual registered tests, internal assertions or passing tests. Qt also has 24 mg_add/mg_register call sites, repo_check has two, and many include files contribute registrations. Zero direct sites is not zero tests.

| Suite | Direct sites | Suite | Direct sites |
|---|---:|---|---:|
| core | 188 | mcp | 21 |
| workspace | 34 | evaluation | 5 |
| generators | 29 | playback | 15 |
| orchestration | 13 | qt | 24 |
| policy | 3 | governance | 66 |
| repo_check | 0 | catalog | 15 |
| cli | 123 | ledger_cpp | 25 |
| evidence | 30 | mgl | 19 |
| regression | 13 | fluidsynth | 3 |

U: current expanded counts by suite and preset, test-level timing distribution, skips, retries and full gate wall. Do not configure or run on the active evidence machine to answer this. MG-1005/1007 must obtain exact CTest JSON-v1 inventories on authorized disposable builds and join to JUnit; preserve setup/cleanup, fixture and resource relationships, split CTest registration count from internal cases. R: master plan :232 cites historical MG-963/20261209T185826Z: 2,007 registrations, warm Release build 57 s, configure 39 s, core build 7 s, tests 2,257 s wall at -j24. Reported categories include 76 RC1 r6 registrations (~4,640 summed test-seconds), 64 r7 equivalence (~3,710), 208 governance (~2,310), CLI (~1,220), core (~630); runner slim 447 s, E15 parity 991 s, temp_leak 271 s. These may overlap and are not additive wall savings. Baseline scope differs from today's snapshot. Long E06/E29 extra equivalence runs are already reported opt-in, not ordinary gate cost. See master plan §§4.2–4.3; keep approved per-test signoff and coverage equivalence.

**Ledger and CI.** V: parsed state fields of .autonomy/ledger.json only: 1,104 records, 931 pass, 170 pending, 3 blocked. All 111 MG-1000..1110 pending. Earlier pending MG-770..827 and MG-896; blocked MG-010, MG-135, MG-876. No gate result inferred from spec checkboxes, file presence or the feature branch roster. A historical pass is not an assertion about all current configurations or real provider capabilities.

V: CMakePresets.json:10–112 includes Windows MSVC, VS2022, Ninja, core and gate presets; CLAUDE.md and constitution :7–23 establish native Windows MSVC as runs-of-record, Linux/macOS as development. Windows, Linux and macOS workflow files exist in .github/workflows. GitHub Actions push-run query for exact integration SHA returned no records; this is not a failure or a success. Verified historical workflow metadata:

| Commit | Windows | Linux | macOS |
|---|---|---|---|
| 6834610c2ef8fcfe07f20b264d2407ac91920f23 | [success](https://github.com/Coastrnaut/MidiGenesis/actions/runs/48448246396) | [success](https://github.com/Coastrnaut/MidiGenesis/actions/runs/48448246079) | [success](https://github.com/Coastrnaut/MidiGenesis/actions/runs/48448246086) |
| 244efc807fa104aa859ba4441b0db0cd82bed4cd | [failure](https://github.com/Coastrnaut/MidiGenesis/actions/runs/48420813034) | [failure](https://github.com/Coastrnaut/MidiGenesis/actions/runs/48420812977) | [failure](https://github.com/Coastrnaut/MidiGenesis/actions/runs/48420813048) |
| 3190b5597e03c27e7654af6060f7b9c455e4675c | [success](https://github.com/Coastrnaut/MidiGenesis/actions/runs/48393647012) | [success](https://github.com/Coastrnaut/MidiGenesis/actions/runs/48393647073) | [failure](https://github.com/Coastrnaut/MidiGenesis/actions/runs/48393646856) |

R: docs/lab/macos.md:6–15 describes a different earlier patched snapshot, draw-order and FMA defects fixed and sample MIDI parity, absent native secure-store/observer capabilities at that time; this is not proof of present absence or completion. Inspect current native seams and exact workflow artifacts before claiming parity. No macOS branch deletion/merge is authorized by this review. Current run-of-record and reproduction policy remains.

**Scientific state (R, not fresh results).** docs/lab/paper/manuscript.md:7–24 reports seven preplanned offline experiments with partly ceiling-limited outcomes, post-hoc parser fallback/integer truncation/overlap/metric assignment findings; descriptive replay of 183 accepted plans from 229 recorded cells; 58 cells needed a second repair outside the one-repair product limit. All accepted plans remained valid and reruns were byte-identical; two earlier outputs needed export-format qualification; decompile/recompile lost eight overlapping notes. Metadata key/tempo matching is not actual-note proof. The manuscript makes no model superiority or musical quality claim. Do not use the 183 accepted subset as unconditional success probability. Selection, repairs, failure denominators, actual-note outcomes and uncertainty must remain visible. The paper's earlier baseline.md:49–70 catalog count mismatch illustrates why generated documentation and actual binary identity matter. Research-review.md:19–32 identifies comparative advantage, novelty and construct validity as unresolved. Reproduction-rules.md (paper/v2):5–42 distinguishes canonical identity, numeric tolerance, decision parity and audio exclusions. No new RC1 result is asserted: 12.1 supplies current lane status and gaps, not observed private data. The $400 development-brief study is exploratory and distinct from the current RC1 MIDI share. No claim of listening or participant evidence.

#### 12.2.2 Backlog reconciliation

V: all 111 item headings in the integration round8-plan.md were parsed; backlog status table agrees with ledger at pinned snapshots. Backlog's “How this backlog works” contract preserves machine-read plan and append manifest, status owned by ledger, owner decisions, and historical citations. Do not replace the machine-readable contract or allocate identifiers in this review.

| Finding | Disposition / why |
|---|---|
| G1 MG-1000..1004 reported converged on feature branch; other groups in progress | R: roster. V: all pending in authoritative integration ledger. No item can be marked done or discarded as obsolete on this evidence. Merge/acceptance required. |
| MG-1012 | V: row explicitly says master-plan AC to be added. Specify normalized release folder file set, exact bytes, exclusions, independent negative mutation and same-candidate provenance. |
| MG-1003 / MG-1006; MG-1004 / MG-1005 | V: later-ID ordering in scope. Draft API/dispositions can begin early, but complete consumer/test-census signoff waits on actual inventories. |
| MG-1043 / MG-1078 | V: combined dependency + later-ID scope creates a cycle if treated as whole-feature start edges. Split mock-only registry design and live-authorization activation; MG-1078 may consume mock contract before live route enablement. No paid call until the whole safety chain passes. |
| MG-1045 / MG-1047; MG-1046 / MG-1069; MG-1049 / MG-1054 | V: later ordering. Separate interface draft from final paired-check/statistics, corpus promotion and finding vocabulary acceptance. Do not invent test outputs while waiting. |
| MG-1056,1059,1063,1066 / MG-1068 | V: recipe/interface ordering in scope. Agree a thin shared interface before parallel code, then actual implementation and acceptance. |
| MG-1057 / MG-1059; MG-1061 / MG-1063; MG-1062 / MG-1072 | V: later ordering. Repair refusal needs authoritative scope validation; context needs shared math; fair comparison needs variant job interface. Prevent duplicate implementations. |
| MG-1073 / MG-1078; MG-1077 / MG-1091 | V: paid refusal and export recovery end conditions. Mock UI can precede qualification; no real paid acceptance or DAW support claim until final prerequisites. |
| MG-1084 / MG-1085; MG-1098 / MG-1100 | V: later ordering. Do not delete a live Python caller or sign final readiness before needed documentation disposition. |
| MG-1086 / DV-10–12 | V: existing deletion title conflicts with 11.10 signed retirement requirements unless narrowed. Q6/Q8/Q10 control; no gated folder deletion at this item by default. Retain historical read API, plan retirement only; activation, zero-deletion pilot, reader migration and explicit per-path approval first. |
| MG-1053,1099,1100 | V: docs count/link/final prose work overlaps Wave P/DV planning. No docs rendering/validation target, CTest registration or normal gate step. Keep product-contract checks as engineering work; do not duplicate manual pages or impose 14 final prose files regardless of approved layout. |
| Python policy | V: CLAUDE.md:37–45 already records owner confirmation of narrow docs exception, effective from Wave 0. Backlog says still needs owner words; stale at this snapshot. MG-1084's restrictive description must distinguish existing Spec Kit mechanics, experiment Python and authorized docs environment. Wave 0 activation remains separate. |
| MG-1109 paid route | V: scope points to new scoped/whole-song templates; predecessor only MG-1044 in table. Add phase constraints for MG-1078–1081 safety, payload minimization and applicable research/owner authorization; no new calls in test. |
| MG-1102–1108,1110 | V: research handoff acceptance pointers exist. Do not duplicate lock oracle, negative controls, composite distinctions, melody extraction, mode correction or brief-overlap audit. U: no full independent verification of all cited research handoff criteria at this review. Keep approved no-chord-export-change decision. |
| MG-1082–1085 / MG-1035 | V: already planned native wrappers, retirement and reduced fixtures. Do not add a second experiment framework. Retain independent oracle, original equivalence proof and protected fixtures until approved preservation contract. |
| Product modules already present | V: existing audition, album, generator, workspace, export and role-tool code. I: amend F13–F23 as audit-and-extend rather than greenfield. U: which specific ACs already pass; demand exact test/caller evidence before closing any item. |

Seventeen plan entries have later-ID ordering conditions. The dependency field only accepts earlier IDs, so the graph of machine edges is not the complete readiness model. Propose a typed, phase-aware eligibility record for draft/implement/accept/activate that points to existing ledger and owner authority; fail closed on missing condition; check cycles only among corresponding phases. No second status field and no historical plan rewrites. Validate all 111 entries against the approved plan, positive/negative cases for the MG-1043/MG-1078 cycle, stale branch, blocked predecessor, X06 absence and incomplete acceptance. Scope amendment only after owner decision.

Post-experiment sweep reconciliation (V: docs/lab/engineering/rounds/post-experiments-sweep.md:13–35 states these; R: reported underlying incidents, not independently reproduced):

| Outstanding | Recommended destination |
|---|---|
| fullsong --dry-run sends despite flag | OPP-01; MG-1078/1081 contract; P0 refuse-before-transport, new item only if scope cannot safely fit. |
| runner_slim flaky; pin_manifest macOS timeout | OPP-05/25; MG-1034/1094. First verify whether existing fix resolved it. |
| oracle warnings; MG-962 D16/D18 | OPP-05/22; MG-1047–1050 and 1094; identify open obligations and independent oracle flags, not just suppress warnings. |
| MG-965 residual scripts | OPP-22; MG-1082–1085. |
| MG-642 AB 4096 truncation | OPP-18/26, new post-window product contract; no mutation to registered stage table. |
| MG-896 | U: run results required; do not infer disposition. |
| wrong config/program in recorded-call analysis; E42 registered pair refusal; E31 B=C | OPP-12; research ruling and new versioned reader/analysis contracts, never retrofit results. |
| Windows long regex redaction | OPP-17; MG-1031 and 1080. |
| frozen corpus route, evidence-build.json not tracked, environment mismatch | OPP-12; disclose gap as reported in 12.1, later native checks and clean future registration. No changes to frozen candidate or retroactive tracking. |
| old recorded tar fixtures | MG-1035/OPP-22; retain signed provenance and assertion coverage. No access to private evidence storage in this review. |

No definite already-completed or obsolete allocated feature was established by the inspected ledger. The stale Python prerequisite, superseded spec deletion assumption and overlapping documentation scope are confirmed planning corrections, not evidence that their implementation is done. Preserve remaining acceptance. Before any later amendment, PM should refresh branch heads, record exact owner words and distinguish fold, additional AC, new scope and research-only proposal.

#### 12.2.3 Ranked opportunities

**Ranking method (I).** Rank by expected musician benefit, catastrophic-risk reduction, research leverage and reuse per engineering hour, not a numerical claim of measured ROI. Safety blockers outrank cosmetic gain. Estimates S <3 h, M 3–12 h, L >12 h of incremental implementation/research effort after prerequisites; excludes waiting for X06, owner/DAW access, full gate queue and uncertain research iteration. L items split into named independently testable M/S-sized slices; if further scope discovered, split before allocation. All are proposals, not new IDs. The 27 are 13 implementation (I), 9 experiments (E), 5 health (H). Fold into current work where possible. References are source paths at pinned SHA, or external sources identified in 12.2.4. Acceptance targets are proposed, not achieved.

| Rank / handle / type / size | Opportunity and value | Evidence, dependency and placement | Risks and acceptance |
|---|---|---|---|
| 1 OPP-01 I M | **Fail-closed paid dry-run and exact preflight.** Prevent inadvertent spending and make Claude/Qwen collaboration trustworthy. | R: post-experiments-sweep:13 fullsong flag incident; MG-1078–1081,1101,1109. Wave 4 safety scope, zero-transport fixture before any live activation; never change RC1. | Risk: a mock hides an alternate transport path. Enumerate every entry (fullsong/album/bench/production/CLI/MCP as applicable); inject transport spy, invalid/stale auth, exhausted cap, truncation and cancellation. All dry-run paths zero attempted sends; disclose worst-case reserve, cumulative vs incremental caps and unknown cost; no implicit provider switch or resend. |
| 2 OPP-02 I L (M+M+M) | **Scoped regeneration with explicit strategy, protected notes and transactional failure.** Essential to keeping a good chorus and replacing only a weak bass line. | V: src/generators/edit.cpp:127–175 validates tracks, silently chooses default for unknown stored engine, mutates tracks sequentially, keeps locked/prior-start notes and clips new durations; no explicit retained/new overlap check. Existing caller copy paths reported in master plan §1.3. Fold MG-1057,1059–1062; depends on shared recipe interface and workspace. Split contract/collision, staged transaction, UI+CLI/MCP parity. | Risk: falsely label UI partial mutation as demonstrated; direct core mutation is distinct. Plant locked notes, crossing notes, duplicate IDs, second-track failure, stale revision and unknown strategy; assert no change outside authorized interval/fields and exact rollback of score and ID allocator on any failure. Show explicit replacement strategy and note diff, reject all leaves original hash. |
| 3 OPP-03 H M | **Phase-aware backlog readiness and acceptance repair.** Avoid slot deadlock and repeated planning. | V: 17 later-ID conditions and MG-1043/1078 cycle under naive whole-feature edges; MG-1012 AC missing. Wave 1 G1/G2, fold MG-1001/1002/1004, no second ledger. | Risk: new governance layer costs more than benefit. Validate all 111 current plan entries; cycle fixture with mock/live phases resolves, real cycle/refused condition blocks; missing AC and stale readiness rejected. Human-readable reason with one authoritative status pointer; measure PM time. |
| 4 OPP-04 I L (M+M+M) | **Ableton-ready producer pack.** Make output genuinely editable rather than just downloadable. | V: src/midi/smf.cpp:155,285–315,346+; src/export/production_midi.cpp:139–215; studio_album_export.cpp:1–6. Fold MG-1037–1041 and 1088–1091, no previously rejected chord export change. Split SMF contract, stems/section alignment, atomic pack/loss report. | Risk: DAW import drops or maps metadata differently; don't promise .als/.alc equivalence. Independent parser fixture with odd meter, tempo changes, leading silence, drum channel, bank/program, CC/pitch bend and overlapping notes. Exact normalized placement and conductor, report unsupported items, stable per-track names; repeat byte-equal output; reject overwrite without consent. Actual Live roundtrip in OPP-14. |
| 5 OPP-05 H L (M+M+M) | **Reduce critical-path gate time while retaining assertions.** Historical 37m37s test wall dwarfs warm build. | R: master plan §4.3; runner_slim.cmake:22–23,157–159 launches old/new development dry run; tests/fluidsynth/CMakeLists.txt:36–39 serial loader. Fold MG-1005–1014,1033–1036,1094. Split census/timing, isolation/shards, safe selection/equivalence. | Risk: fake speed by moving cost or weakening coverage. Same candidate/preset/hardware, clean >=3/warm >=5, actual expanded inventory + mutation map + fixture dependencies, measure wall/p95 only when enough samples, report extended/release cost. Target existing 2x feedback and 25% full-gate improvement; misses disclosed, no arbitrary deletion. |
| 6 OPP-06 I L (M+M+M) | **Optional offline FluidSynth preview pack.** Likely large perceived improvement over oscillator for auditioning real arrangements; detailed assessment below. | V: include/midigenesis/export/fluidsynth.h:2–5 explicitly forbids link/bundle/download today, existing backend and platform loader. src/export/instrument_source.cpp:26–78 approved bank/fallback; tests/fluidsynth/CMakeLists.txt mocks. New owner-amended product packaging scope after RC1; fold only if F20/F40/qualification scope covers it. Split legal/repro build, packaging/selection, real render validation. | Risk: sample rights, LGPL, ABI/signing, startup, larger install; sound improvement not composition improvement. Offline clean installation, actual backend, original MIDI hash unchanged, controls/percussion and safe fallback, reproducible dependency list, user replacement/relink rights. No bundle until legal gate. |
| 7 OPP-07 I M | **One excellent offline first-song recipe and a short editable hook.** Fast tangible benefit instead of more strategy count. | V: existing generators/composer/gui; R: master plan §3.2 pop slice. Fold MG-1056,1066,1068,1074,1096. Use same underlying commands and workspace. | Risk: canned or homogeneous output. On original fixtures, create first audible 8-bar sketch, save, edit/lock hook, vary backing, undo, export. Proposed 60 s time-to-first-preview measured not promised; zero provider transport; actual notes satisfy declared meter and range. |
| 8 OPP-08 E M | **Falsify metrics with independent planted contrasts before optimization.** Prevent score gaming and misleading scientific claims. | R: manuscript :7–24; existing MG-1047–1050,1058,1102–1107. Research-owned DEV protocol, after independent oracles. | Risk: testing a metric against itself. Plant one-note transposition, wrong mode, missing rhythm, silence, repetitions, overlap and lock corruption; predeclare expected direction or undefined. Separate metric definitions, compare independent implementations; publish all failures, avoid one scalar “quality”. |
| 9 OPP-09 I M | **Aligned alternatives with factual note diffs and selective promotion.** User hears options and keeps only wanted changes. | V: variant_jobs.cpp:268–276, role staging and existing audition/export sources; R: reuse matrix §3.2. Fold MG-1072/1073/1075. | Risk: misleading comparisons due to different loudness/time origins. Same tempo/origin/render config, show scope/rhythm/pitch/velocity differences, duplicate detection and reject-all. Apply only selected candidate on current revision, stale refusal, stop/all-notes-off, undo byte-identical canonical score. |
| 10 OPP-10 I L (M+M+M) | **Role-tool edit preview and compact context.** Let Claude or Qwen propose actionable changes without taking over. | V: role_tool_session.cpp:8–33,49–52,103; workspace/service.cpp:46–109. After OPP-01/02; extend existing role profiles and MG-1109, not a new agent framework. Split context view, proposal review, parity/refusal. | Risk: stale data, secret leakage, excessive tools, model ambiguity. Fixture with locked regions, unknown tool, oversized context, stale revision and refusal; no mutation before explicit accept; same typed request on GUI/CLI/MCP, zero transport in mocks, visible provider and cost. |
| 11 OPP-11 E M | **Paired context-aware vs context-free scoped regeneration.** Learn whether harmonic/rhythm joins reduce mechanical discontinuity. | MG-1061/1062,1043/1045,1102/1103. Offline original DEV briefs, same locked region, seed schedule and generation budget. | Risk: unequal operations or post-hoc metric choice. Predefine join, lock and edit-cost primary outcomes; report pairing and failures, independent actual-note comparator; no listening/quality claim. |
| 12 OPP-12 E L (M+M+M) | **Future clean evidence-route and registration-gap reconstruction.** Find whether missing inputs or tool identity explain non-reproduction. | R: 12.1 frozen runner lacks X38 corpus route, evidence-build untracked; sweep :29–35. After X06, research proposal, MG-1044/1046/1051, new reader contracts if approved. Split discrepancy matrix, synthetic route/identity refusal, future prospective run. | Risk: retrospective repair presented as original. Preserve historic outcome categories, label missing input/not-run as applicable; only authorized DEV copies, no protected data. Exact config/program/candidate identity mismatch planted refusal; report future version separately. Never add old build record retroactively. |
| 13 OPP-13 I L (M+M+M) | **Coordinated groove and expression.** Bass, drums and accompaniment respond to a common rhythm guide rather than competing. | R: master plan §3.2 rhythm_arrangement/bass_interaction/groove_algorithms; existing generation groups. Fold MG-1063–1067,1068. Split guide/accents, dynamics/articulation, odd-meter arrangements. | Risk: hard-coded generic groove, quantization or excessive density. Original 4/4 and 7/8 cases, explicit swing/accent guide, onset relationships and playable ranges measured; preserve locks and timing; no covert quality score optimization. |
| 14 OPP-14 E M | **Actual Ableton roundtrip qualification.** Test the destination the owner cares about. | MG-1088–1091, OPP-04. Ableton official interchange docs in 12.2.4. Research/engineering proposal after authorization, available licensed DAW. | Risk: vendor behavior depends on Live version/edition, no device-chain data in MIDI. Import synthetic multitrack SMF and section stems into Arrangement, edit known notes, export/consolidate, compare via independent parser. Log version/settings/manual steps and exact losses; no claim of full DAW compatibility if unavailable. |
| 15 OPP-15 I L (M+M+M) | **Motif-to-song and phrase contrast.** Preserve an original musical identity across verse, chorus and bridge. | R: master plan §3.2 existing motif transforms and arrangement. Fold MG-1066/1067/1070/1071, after scope/recipe. Split motif contract, structure/variation, audition/export. | Risk: repetitive copy or excessive transformation. Original 8-bar motif fixtures, known allowed transforms, boundary and cadence checks, A/B structure and role dropout; locked hook unchanged, explain source lineage; no artist imitation. |
| 16 OPP-16 E M | **Matched-resource tool-use vs plan-only ablation.** Determine whether actual tools improve constraint completion rather than increasing cost. | R: manuscript :58–59 explicitly unresolved; MG-1109 and OPP-01/10. Research proposal; mock/offline first, paid only separately authorized. | Risk: prompt or token budgets differ, provider drift, conditioning on success. Equal briefs/task info, matched time/token/request/cost ceilings, fixed tool access by arm, log all refusals/truncation/cost. Compare actual-note constraint completion and protected edit integrity, not aesthetic superiority. |
| 17 OPP-17 H M | **Bound privacy redaction and shared error utilities.** Avoid minute-scale UI stalls and accidental disclosure. | V: src/ai/privacy.cpp:33–42 regex iteration, :78 cap, :125–129 deep regex limit; R: sweep :31 long input incident. Fold MG-1023–1027,1031/1032,1080. | Risk: truncation before scanning leaks tail or removes useful context. Bounded scanner fail-closed, synthetic secret and Unicode corpus with size/deadline limits; no raw input in logs, no transport on uncertain redaction; compare prior valid inputs and platform behavior. |
| 18 OPP-18 I M | **Compact album-bible stages with revision continuity.** Prevent truncated plans and incoherent track decisions. | V: album.cpp:44–104 strict motif/field checks; R: sweep :25 AB 4096 truncation; production-strategy §4. Fold existing album/workspace where possible, new versioned stage contract only after owner/research decision. | Risk: silently raising budget or dropping important constraints. Structured bounded per-stage output, explicit completion/refusal, revision/album identity; planted truncation and incompatible motif/arc changes cannot commit or resend; previous album preserved. |
| 19 OPP-19 E L (M+M+M) | **Reproduction ladder Windows same host, WSL Linux, macOS.** Isolate toolchain/architecture differences. | R: paper/v2/reproduction-rules.md:5–42; macos.md:14–15. Owner order in 12.1. After evidence lane, same authorized source and DEV inputs, A-ind as approved. Split Windows repeat, Linux compare, Mac compare. | Risk: patched build presented as same-commit or non-Windows as record. Preserve exact canonical note/MIDI comparison, numeric rules and outcome decisions; report library_unspecified/mismatch honestly, no audio equality claim; record toolchain/FP flags and exclusions. |
| 20 OPP-20 I M | **Recovery, progress, keyboard and refusal actions.** Make long operations understandable and reversible. | V: gui/document.cpp:73–83,133–254; constitution :72–73; MG-1074–1077/1092–1093. Extend existing widgets, not second studio shell. | Risk: false “saved” indicator, blocked main thread. Keyboard-only original brief→preview→edit→export, focus/large text/small window checks, injected disk full and stale revision; accurate saved/pending/error state, cancel and no hidden retry. No user-study claims. |
| 21 OPP-21 E M | **Renderer-controlled acoustic evaluation.** Separate audible timbre from symbolic score quality. | V: optional FluidSynth backend and oscillator; tests use mock libraries. Depends OPP-06 actual lawful local backend. Offline synthetic scores only. | Risk: louder sounds judged better; no human listening study. Same MIDI hash, backend/version/bank/gain/rate fixed, objective non-silence/clipping/velocity/CC/percussion/latency, compare within renderer where relevant. Report acoustic fidelity checks, not aesthetic quality. |
| 22 OPP-22 H L (M+M+M) | **Retire redundant Python glue, historical naming and fixture overhead only with proof.** Reduce maintenance and simplify native workflows. | R: scripts/experiments/README :24–46, sweep :24–35; MG-1028–1035,1042–1048,1082–1087. Split caller census, independent native parity, authorized retirement. | Risk: shared oracle code destroys independence; path/hash breaks. Keep approved reference until independently proven on synthetic/planted cases; exact CLI outputs/refusals, mutation group coverage and recoverable bytes; no protected deletion, no Python change outside authorized policy. |
| 23 OPP-23 I M | **Bound preview latency, cache identity and cancel.** Fast iteration increases usefulness. | V: src/export/render_cache.cpp, streaming.cpp, variant_jobs.cpp:268–276; F20/F40 and MG-1096. After preview and workspace contracts. | Risk: stale audio after editing or switching bank, stuck notes. Cache key includes score revision, backend/bank version, gain/rate and relevant settings; planted cache miss after any change, bounded memory, cancel/stop all notes, measure warm/cold p50/range. |
| 24 OPP-24 E L (M+M+M) | **Exploratory development-brief approach comparison.** Compare scoped S, whole-song W and S-nolock without a confirmatory claim. | Existing $400 proposal, MG-1109,1110,1102–1106. Research owns protocol; do not create duplicate study or modify approved allocations. Split fixture/budget dry-run, approved execution, complete reporting. | Risk: brief overlap, cherry-picking, unequal budgets and post-hoc endpoint selection. Audit counts-only overlap before runs, paired briefs/arms and complete attempt accounting; predeclare descriptive estimands and uncertainty; explicit dated cap before any call; no spending authorized here. |
| 25 OPP-25 I L (M+M+M) | **Real cross-platform packaging and offline readiness.** Make Linux/macOS usable development platforms while retaining Windows record. | V: src/qt/CMakeLists.txt:17,29 platform seams; historical CI table and macos.md report. MG-1093/1094, OPP-06 if approved; split package manifest, clean-install checks, platform repair. | Risk: ABI, secure store, unsigned libs and misleading CI green. Clean disposable native Windows/Linux/macOS launch, no network before consent, storage refusal without plaintext fallback, actual audio if installed, package license and replacement test; record exact SHA and unsupported cells. |
| 26 OPP-26 E M | **Album-stage output compression/truncation ablation.** Learn whether smaller structured outputs improve completion and costs. | R: AB 4096 incident; OPP-18 and OPP-01. Start with synthetic/mock output limits and DEV replay, paid arm only if owner separately approves. | Risk: changing registered stage semantics, shorter but incomplete album. Same brief/required fields; measure valid completion, field retention, truncation, requests and cost including failures; no auto-resend or retrospective protocol change. |
| 27 OPP-27 E M | **Constraint sensitivity and seed robustness on original fixtures.** Detect ignored controls and unstable musical behavior. | V: generation uses seed/substream in edit.cpp:139–157; R: manuscript metadata vs actual note gap. MG-1010,1054,1058,1107/1108. Research proposal. | Risk: multiple comparisons and accidental overfit to easy fixtures. Predeclare single-factor contrasts, fixed seed panel, invalid and null controls; actual-note mode/range/rhythm/structure metrics, full denominator and variability, no training or copied corpus. |

**First five.** (1) prevents irreversible cost; (2) protects the user's creative investment, the central differentiator; (3) unblocks existing work without another feature pile; (4) makes composition useful in the owner's actual DAW; (5) improves throughput of nearly every subsequent change. OPP-06 is the next musician-visible candidate and may move ahead of later product work if a license audit and small real-render pilot pass; it must not displace safety. Order is priority, not permission to bypass dependencies. Under RC1 restrictions only allowed planning/refinement can occur; do not run benchmarks or new experiments on the quiet host.

**Expanded decision assessment: FluidSynth and SoundFonts (OPP-06/21).**

V: include/midigenesis/export/fluidsynth.h:2–5 explicitly says the existing backend is pure C++20 with a table of FluidSynth 2.x function pointers filled by the platform loader outside core; application does not link, bundle or download the library or SoundFont; oscillator is default. src/export/fluidsynth.cpp:23–57 binds synth/bank/program/note/CC/pitch-bend/render calls; :74–83 bounds and checks SoundFont files. src/export/instrument_source.cpp:26–41 requires approved entries with hash, license and approver; :47–78 distinguishes configured/failed/oscillator banners. tests/fluidsynth/CMakeLists.txt:5–39 explicitly uses substitute libraries and core mock table; not evidence of real FluidSynth rendering. src/qt/CMakeLists.txt:29 documents dlopen seam on Linux. Keep the core Qt-free, network-free and without a mandatory library linkage. Existing instrument fallback is visible; do not generalize that to silent provider fallback.

External V: [FluidSynth project](https://www.fluidsynth.org/), [source and license](https://github.com/FluidSynth/fluidsynth/blob/master/LICENSE), [source file license header](https://github.com/FluidSynth/fluidsynth/blob/master/src/synth/fluid_gen.c), [official licensing FAQ](https://www.fluidsynth.org/wiki/LicensingFAQ/) establish open-source SoundFont synthesis and LGPL-2.1-or-later for inspected upstream code. The release page lists 2.6.1 at retrieval ([releases](https://github.com/FluidSynth/fluidsynth/releases)); not a recommendation to pick latest blindly. FAQ warns optional GPL dependencies (including VST3 as described there) may change binary license; confirm exact build options and transitive license at packaging, rather than assuming all upstream configurations are LGPL. [LGPL 2.1 §§4,6](https://opensource.org/license/LGPL-2.1) provides the actual distribution conditions. MidiGenesis's original MIT code can generally remain MIT when using a compliant separate library; that does not relicense FluidSynth, dependency code or samples as MIT. This is engineering/legal-risk analysis, not a legal clearance.

**What sounds better (I):** the oscillator is a useful always-available diagnostic preview but a good sampled SoundFont can supply recognizable piano attacks/decays, strings, bass timbre and percussion kits, velocity layers and distinct program sounds. FluidSynth implements sample-based playback, not song generation. The same notes may be more intelligible and pleasant to audition, allowing a musician to notice arrangement issues earlier. The bank, instrument programming, gain and mix determine much of the improvement. It will not improve harmony, phrasing, rhythm, arrangement or MIDI fidelity by itself, and it will not automatically mix/master. Professional Ableton instruments and multi-gigabyte libraries may sound better and provide articulations/effects not captured in a GM bank. No comparative audio was rendered/listened to in this review. Do not label the acoustic hypothesis a measured improvement.

| Choice | Advantages | Drawbacks / prerequisites |
|---|---|---|
| A — optional offline preview pack (recommended conditionally) | One deliberate local install delivers library and audited GM sounds; existing base package stays small and usable; consistent audition target. | Needs explicit no-bundle policy amendment, source/license and sample audit, per-platform binaries, replacement path and release validation. No auto-download; separately supplied installer/archive. |
| B — bundle library only | Removes ABI/install friction while letting users choose banks. | Still LGPL/dependency distribution work; not useful out of box until a bank is provided and approved. |
| C — existing user-provided library and bank | Lowest release/legal footprint; already implemented seam. | Installation/version/rights friction for novices, difficult to reproduce real preview, oscillator often first impression. |
| D — mandatory FluidSynth or broad plugin host | Uniform backend if supported; broader possible sound palette. | Mandatory dependency undermines core independence and clean offline baseline; plugin ABI/security/licensing and platform support increase maintenance; reject for this tranche. |

SoundFont candidates must be considered separately from synthesizer. A permissive software license does not automatically cover every sample, patch or distributed recording. Candidate shortlist (none cleared):
- FluidR3 GM: Debian stable [fluid-soundfont 3.1-5.3 source package](https://packages.debian.org/stable/source/sound/fluid-soundfont) and [GM package](https://packages.debian.org/bookworm/sound/fluid-soundfont-gm); MIT notices for original FluidR3/mono are reproduced in [FluidR3Mono license](https://github.com/LibreScore/sf3/blob/master/FluidR3Mono_License.md). Start here because the licensing trail is relatively explicit; check authoritative tarball COPYING and each sample provenance, exact SF2/SF3 compatibility and audio rights. Distribution metadata alone is not complete rights clearance.
- GeneralUser GS: [author site](https://www.schristiancollins.com/generaluser) and [author's license](https://github.com/mrbumpy409/GeneralUser-GS/blob/main/documentation/LICENSE.txt) describe broad music-creation use but acknowledge uncertainty about original source of some samples. Useful comparison for a user-owned bank; avoid default redistribution unless the exact release rights and provenance are adequately resolved. Do not equate custom license with MIT.
- MuseScore General/Lite: [MuseScore handbook](https://musescore.org/en/handbook/3/soundfonts-and-sfz-files), [example downstream source/copyright inventory](https://github.com/LibreScore/sf3/blob/master/sf3/MuseScore_General_Lite.copyright). Candidate for size/quality tradeoff, not blanket license assurance; exact revision and all sample sources need upstream verification. Do not substitute proprietary Muse Sounds or assume same rights.

Release checklist: exact binary and source revisions, dependency graph/SBOM and checksums for shipped package; keep applicable license notices and complete corresponding source/build instructions for LGPL library and modifications as required; permit user modification/replacement using suitable shared-library mechanism or appropriate relink materials, no EULA prohibition on reverse engineering needed for debugging modifications. Security integrity checks must not defeat legally required compatible replacement rights: offer explicit local user-library selection outside the approved pack, visibly marked unsupported/unqualified for reference audio if changed, with ABI checks and no silent downgrade. Sign/notarize macOS packages with a tested permitted replacement mechanism; do not promise App Store compliance (upstream FAQ specifically cautions). Windows DLL search path must be explicit, avoid accidental current-directory loading; Linux distribution ABI/loader and dependency versions; macOS architecture and dylib install names/signing. No broad search paths, network fetch, telemetry or automatic SoundFont download. Keep copyrighted assets out of source repo unless explicit clearance; use approved distribution artifact channels only. Record rights to redistribute bank and use generated audio, any attribution/limitations, and owner/license reviewer signoff. The official FAQ distinguishes output rights from the library license; rights still depend on MIDI and bank inputs.

Cost/quality pilot: measure incremental archive/install bytes and memory rather than guess. SF2 samples can dominate footprint; smaller compressed bank may trade decode cost, sound quality or compatibility. Measure cold load, first audible preview and warm switch, render speed, memory and cache size on same approved host after quiet window. Propose budget for pilot review (not existing requirement): additional installed pack <=200 MiB, first load <=5 s and warm preview <=1 s for eight bars; review misses against actual quality/use, not conceal them. A separate pack may justify higher footprint. Test actual versioned backend on clean offline Windows first, then Linux/macOS development; distinguish missing audio device from render failure.

Acceptance fixture matrix: original synthetic multitrack MIDI including GM piano/bass/strings and drum kit, two velocities, CC7/11/sustain, pitch bend, bank/program and tempo changes; render identical MIDI with oscillator and FluidSynth. Compare MIDI hashes, actual event schedule, sample rate/length, non-silence, clipping, instrument-dependent spectra/envelopes and velocity response (not require a simplistic monotonic amplitude for every patch); check sustain/release, pitch bend, percussion routing, cancellation/all-notes-off and bounded resource use. Wrong ABI/incomplete symbol, corrupt/oversized bank, missing asset and changed approved hash yield specific reason and visible fallback/refusal. Preserve exact original MIDI and record backend/version/bank digest/config in derived audio metadata. No mock test is a real-render pass. No blind listening by invented participants; objective audio checks and honest uncertainty. Keep paper symbolic claims independent of renderer selection.

**Recommendation:** retain current default/no-bundle behavior until the owner explicitly amends it; approve a small offline optional pack feasibility and rights review first. If there is no fully auditable bank or compliant package, choose C, not an automatic download or mandatory bundle. This is likely among the best usability improvements per implementation hour because the adapter already exists, but the legal and packaging work is real.

#### 12.2.4 External research and experiment design

External URLs were checked for relevance in this review. Sources below are public official pages or papers; no protected content, training corpus or third-party song is imported. Papers are used for mechanism/design guidance, not reproduced results. Abstract/summary-level review where noted, not a claim of full-text systematic review.

| Source | Relevant finding and limits | MidiGenesis implication |
|---|---|---|
| Louie et al., CHI 2020, [Novice-AI Music Co-Creation via AI-Steering Tools](https://doi.org/10.1145/3313831.3376739) | Research on steerable co-creation with deep generative models; different interface/model and participants. No direct effectiveness estimate for MidiGenesis. | OPP-02/09/10: allow partial control, auditable alternatives and selective acceptance. Do not adopt its trained models or reproduce human study. |
| Huang et al., ISMIR 2020, [AI Song Contest](https://arxiv.org/abs/2010.05388), [publication](https://research.google/pubs/ai-song-contest-human-ai-co-creation-in-songwriting/) | Reports co-creation practice and need for decomposable, steerable and interpretable systems. Contest context and human evidence are not equivalent to this product. | Separate planning, generation, editing and audition; musician retains authority. Album workflow should support revision, not one-shot autonomy. |
| [ComposerX](https://arxiv.org/abs/2404.18081) (2024) | Multi-agent symbolic composition with LLMs; abstract-level comparison. Role decomposition is not novel by itself. Different task and evaluation; not proof of benefit from adding more agents. | OPP-16: equal-resource tool/role ablation rather than claim architecture superiority; compare existing route and competent baseline. |
| [Can LLMs understand LilyPond?](https://arxiv.org/abs/2606.08722) (2026 preprint) | Abstract reports executable symbolic generation and disagreement between descriptor and embedding evaluations. Preliminary and different representation/models. | Separate syntax success, actual constraints and music proxies; no new embedding/neural model. |
| Dong et al., ISMIR 2020, [MusPy toolkit](https://muspy.readthedocs.io/en/latest/), [metrics](https://muspy.readthedocs.io/en/stable/metrics.html) | Objective pitch/rhythm/structure descriptors are useful diagnostics; some undefined for empty inputs. Tool documentation is not validation of MidiGenesis metrics. | OPP-08/27: independent planted cases, explicit undefined values, no universal score. Implement authorized native reference only if needed; no Python outside allowed experiment/docs scope. |
| [Survey on Evaluation Metrics for Music Generation](https://arxiv.org/abs/2509.00051) (2025 preprint), [2026 review](https://doi.org/10.1007/s10462-026-11582-x) | Evaluation spans symbolic and acoustic measures; no single measure covers all aspects. Review/abstract evidence; not a validated product-specific metric. | Report per-construct outcomes and uncertainty, no aesthetic inference. Independent oracle avoids shared algorithm bugs. |
| Ableton [Understanding MIDI files](https://help.ableton.com/hc/en-us/articles/209068169-Understanding-MIDI-files), [Importing a tempo map](https://help.ableton.com/hc/en-us/articles/360003387979-Importing-a-tempo-map), [Live Clips](https://help.ableton.com/hc/en-us/articles/209071569-Using-Live-Clips-alc-files), [Editing MIDI](https://www.ableton.com/en/manual/editing-midi/) | Official vendor documentation: SMF0/1/2 import, Arrangement tempo-map import, individual MIDI clip export/consolidation, .alc includes Live-specific device chain/settings beyond MIDI. Vendor docs, not tested in current repo. | OPP-04/14: favor standard multitrack MIDI plus aligned clips, manifest and clear import recipe; qualify actual supported events. No claim of Ableton device preset/session fidelity, no reverse-engineered proprietary formats. |
| Ableton [Live Set Export API documentation](https://ableton.github.io/export/index.html) | Vendor describes an API for creating clips; integration and exact license/platform/version availability not audited. | Optional future discovery only after current SMF pack proves useful; do not add dependency or promise native Live Set export now. |
| MIDI Association [Standard MIDI Files](https://midi.org/standard-midi-files), [MIDI 2.0 collection](https://midi.org/midi-2-0-core-specification-collection), [UMP and MIDI 2.0 protocol](https://midi.org/universal-midi-packet-ump-and-midi-2-0-protocol-specification) | Official specifications distinguish existing SMF and UMP-based MIDI Clip File; MIDI 2.0 is not an automatic upgrade of .mid interoperability. Full normative conformance review not performed. | Keep versioned MIDI 1.0 SMF current. Future isolated discovery for per-note expression/UMP after concrete target DAW and host support verified; do not claim MIDI 2.0 via high-resolution internal ticks or add mandatory hardware dependency. |
| [CTest official manual](https://cmake.org/cmake/help/latest/manual/ctest.1.html) | JSON-v1 inventory, fixtures, resource groups and selection facilities are documented. Exact installed CMake behavior must be checked. | OPP-03/05: dependency-aware selection with fail-closed unknowns, not blanket regex exclusion; preserve fixture graph and exact evidence. |
| Rothermel/Harrold et al., [empirical safe regression selection](https://ieeexplore.ieee.org/document/689399/); [regression selection review](https://doi.org/10.1145/3057269) | Selection can be justified under explicit safety assumptions; studies do not establish a speedup or complete fault detection for this repo. | Map changed behavior to assertions and consumers, planted/mutation checks, periodic full comparison; no silent gate reduction. |
| FluidSynth [upstream project](https://www.fluidsynth.org/), [licensing FAQ](https://www.fluidsynth.org/wiki/LicensingFAQ/), [LGPL text](https://opensource.org/license/LGPL-2.1) | Official capabilities and license information; not comparative audio measurements. See bank sources in OPP-06. | Optional renderer packaging only after legal and actual-backend validation. |

**Proposed research operating principles.** Research lead should approve the unit of analysis before each prospective DEV experiment (brief × seed × arm, or song/region where applicable). Pair arms on same original briefs and seed schedule when legitimate; no copy of real songs, artist prompts or new corpus acquisition. Record all attempted cells including invalid, failed, refused, truncated, unavailable and not-estimable. Predeclare endpoints, exact fixtures/operation versions and denominators, inspect actual notes with independent code, retain per-brief differences and uncertainty. Averages alone hide failure. No post-hoc change to registered primary, no combining different stage/candidate identities, no treating repeated seeds as independent briefs. Sensitivity/ablation is exploratory unless a separate prospective protocol with adequate design and approval says otherwise. No claim about human satisfaction, listening preference or market fit from metrics alone.

| Sequence | Research proposal | Spending and release condition |
|---|---|---|
| R-A | OPP-08 planted metric/oracle checks, OPP-27 seed/control sensitivity | $0 new provider spend; after authorized offline execution window. Establish trustworthy diagnostics first. |
| R-B | OPP-11 paired context regeneration, OPP-21 same-MIDI renderer checks | $0 new provider spend; only after corresponding product contracts and approved local renderer. |
| R-C | OPP-14 DAW roundtrip, OPP-19 reproduction ladder, OPP-12 clean prospective provenance | $0 new provider spend proposed; existing authorized local tools only, no DAW purchase authorized. Windows repeat first, then Linux then Mac. |
| R-D | OPP-16 tool vs plan-only; OPP-26 compression mock/offline feasibility | $0 mock/DEV first. If a separate paid pilot is useful, propose at most USD 20 total across explicitly agreed cells, actual feasible cap based on observed costs; not authorized, no automatic top-up. |
| R-E | OPP-24 existing separate $400 exploratory DEV study | Retain existing proposal, research design and owner approval process; no incremental spend or reallocation authorized here. Confirm exact dated USD cap, feasibility and no overlap with another paid pilot before execution. |

Use actual cost/time/request accounting with failed and repaired cells, not a per-success denominator alone. Limit small paid pilot to a prespecified number of paired DEV briefs only if budget can support all arms; refuse rather than selectively dropping a costly arm. Model/provider comparisons need exact model identifier, endpoint, settings and uncertainty; no silent fallback or auto-retry. The $20 is a proposed ceiling for a distinct future pilot, not a new approval, estimate of provider price or addition to RC1. If not feasible, stay offline or seek new owner decision.

The research goal is not to maximize an aggregate score. It is to learn which mechanisms reliably deliver an editable, coherent symbolic arrangement within explicit user constraints, and where they fail. Existing manuscript contribution remains narrow. No new confirmatory result is claimed.

#### 12.2.5 Owner decisions (recommended option first)

These are new decision questions, not amendments or approvals. Keep approved Section 11.10 and existing research constraints. PM may consolidate answers verbatim into 12.4; only after that perform the separate backlog amendment prompt. No feature IDs now.

1. **Safety and creative priority:** A. OPP-01 paid preflight then OPP-02 scoped regeneration before additional provider capability (recommended). B. Prioritize offline editing only, defer all new paid work. C. Continue existing order with paid route held until safety complete.
2. **Backlog allocation:** A. Fold existing-scope opportunities into current items with exact acceptance/phase amendments; allocate new work only for genuinely new contracts (recommended). B. Separate features for each distinct opportunity. C. Keep all existing scope unchanged and defer these proposals. No historical gated records edited.
3. **Ableton delivery:** A. Standard SMF producer pack plus actual Live import/edit/re-export qualification (recommended). B. SMF pack plus independent parser only, no actual DAW support claim. C. Defer Ableton-specific qualification. No chord-export change or proprietary format work by default.
4. **FluidSynth:** A. Authorize planning/rights feasibility for an optional offline shared-library + audited GM SoundFont preview pack; separate explicit no-bundle amendment and release approval before distribution (recommended). B. Library-only pack after amendment. C. Keep current user-installed approach. No mandatory renderer or automatic download.
5. **Creative workflow:** A. First-song recipe, scoped edit, aligned audition and motif-to-song on the existing workspace (recommended). B. Prioritize album composition first. C. Add more generation strategies first, only on demonstrated missing musical behavior.
6. **Album truncation:** A. Versioned compact structured stage output with explicit refusal/revision safety, mock and DEV study before any paid route (recommended). B. Seek new approved output budget only after measured need. C. Defer album changes. No change to frozen stage table.
7. **Offline experiments:** A. Metric falsification and control sensitivity first, then context/renderer and DAW/reproduction (recommended). B. Reproduction first after existing record, then metric work. C. Product-only tests; defer new exploratory experiments.
8. **Future paid research:** A. No spend now; prepare offline feasibility and, if useful, return for a separate dated USD 20 maximum pilot decision, preserve distinct $400 exploratory proposal (recommended). B. No additional small paid pilot; consider only already proposed study after authorization. C. No future paid study until further owner review. None of these options by itself authorizes spending.
9. **Engineering throughput:** A. Measure critical path, preserve mutation/fixture coverage, implement safe phase-aware selection and shared utilities (recommended). B. Full gate on every change without selection; optimize build only. C. Defer speed work except known flake/security defects. No weakening existing accepted gates.
10. **Platforms:** A. Windows same-host reproducibility, then Linux WSL, then native macOS; qualify real offline packaging on all three without changing run-of-record policy (recommended). B. Windows only until musician workflow complete. C. Continue existing port work in parallel after quiet window, retain prescribed research reproduction order.

**Handoff and review limits.** PM should reconcile these recommendations with current branch states, not auto-allocate 27 new features. The completed review does not establish exact current expanded test counts, full code reachability/dead-code inventory, actual audio quality, current DAW behavior, all dynamic dependency readers or experimental results. It does establish the state counts, static size, concrete source risks, current planning inconsistencies and scoped proposals. No protected path was opened, no private result was inspected, no code/test run occurred, no scientific outcome was created and no new spending authorized. Owner decisions, actual evidence closeout, phase authority and separate license/publication approvals remain prerequisites.

### 12.3 PM review of 12.2 (2026-12-09, about 22:50 EST)

**Verdict: accept 12.2 as the planning basis, with the corrections and owner words below.** It is careful and keeps to the rules. Its central direction fits the owner's goals: make existing features dependable, audible, steerable and transferable into a DAW before adding more. This review folds in two inputs:
- **Engineering:** the lead's input, at `C:/GIT/MidiGenesis-tmp/steer12-lead-input.md`. Doc-only; `ctest -N` listings were taken from non-frozen trees only.
- **Research:** the research input, `docs/lab/research-review-audit/steer12-research-input.md` on `research/paper` (c8966b51a, rev b, with per-OPP files beside it; unfinished parts marked PARTIAL).

Nothing here allocates an id or authorizes spend, implementation, a tag or a deletion.

#### 12.3.1 Owner words given during this review (verbatim, PM session, 2026-12-09)

| Time (EST) | Owner words | Effect |
|---|---|---|
| 22:25 | "i dont want any manual steps in ableton" | OPP-14 (an owner-run Live round trip) is dropped. Research's N2 (comparing the owner's own Ableton edits) is dropped. Ableton is qualified only by automated means: the SMF producer pack, the independent parser, and checks against Ableton's documented MIDI import rules. There is no claim of tested Live behaviour. |
| ~22:30 | "automate daw work with reaper scripts" | DAW qualification becomes an automated REAPER round trip using ReaScript (12.3.4). |
| 22:31 | "Wrapper guard now (Recommended)" | The MIDI lane runs only through a new wrapper, `mw.sh` (MidiGenesis-out 090d55e, sha256 e84edad1…0f77). It refuses `fullsong` in any form, any option not on a per-command allowlist, and any binary-hash mismatch, all before exec. `rv2.sh` stays unchanged for R-1..R-6. The binary fix is Round 8 NEW-1/NEW-2 (backlog fa78d4f26). Research's GO is still needed before the reserve preflight and M0. |

#### 12.3.2 Corrections to 12.2 (verified by engineering or research)

1. **Test counts.**
   - The expanded `ctest -N` gives 2,001 on main's tree and 2,008 on the integ slot tree; the MG-769 gate reported 2,007.
   - Largest groups: core 514, Qt/GUI executables 470, governance 301, cli 300, research 153. There are 159 RUN_SERIAL tests and none disabled.
   - The "direct sites" table in 12.2.1 undercounts badly (governance 66 sites against 301 tests; qt 24 against 470).
2. **`fullsong --dry-run` is still unfixed** on main and on the reserve branch:
   - `cmdFullSong` never reads the flag;
   - `Args` keeps unknown keys silently.
   This is now V, not R. It is guarded by `mw.sh` (12.3.1).
3. **CI at 244efc807.** The same 4 governance tests failed on all three platforms, because the MG-769 record commit edited a gated spec. That was fixed by reopen and re-record, and main has been green on all three since 6834610c2. The macOS "failure" at 3190b5597 was a *cancelled* shard (MG-1011 fixes the signal).
4. **runner_slim** has been RUN_SERIAL since e07760e56, which is in the freeze, with no flake since. Close it after two more clean gates. **pin_manifest** has only a macOS CI workaround (dac22af7f), so it is an MG-1034/1094 performance item.
5. **Backlog.**
   - Exactly 17 later-id conditions; MG-1043/1078 is the only cycle, and it is already phased (mock now, live after X06).
   - MG-1012's acceptance gap is in the plan and backlog only: the spec has FR-001..010, so map R8F27-AC07 at the window.
   - MG-1086 is closed by the owner's "11.10 governs (Recommended)" (18124b2bf); its title and OD-R8-5 wording are renamed at the window.
   - The backlog Python text is stale against CLAUDE.md 547e7db7f.
   - MG-1109 needs MG-1078..1081 and MG-1101 as implement-phase conditions.
6. **OPP-09** folds into MG-1060/1072/1073, not MG-1075.
7. **The scientific state (12.2.1), per research:**
   - The 48/77/58 repair-turn split comes from the lost raw record and cannot be verified, and the nine X8 error codes were derived by elimination.
   - The manuscript now frames RC1 as exploratory.
   - Literature: 392 links (196 direct, 118 analogous, 78 background); not a systematic review.
   - 150 metrics are documented, 8 with construct evidence and none validated against listeners.

8. **Claims research found wrong or outdated** (file:line in research's opp-* files):
   - **OPP-02:** the strategy is logged (edit.cpp:173), but the GUI discards the log (mainwindow.cpp:1681-1682).
   - **OPP-09:** selective acceptance already exists (MG-508, selective_acceptance.cpp).
   - **OPP-10:** staging, the review panel and propose-only tests already exist.
   - **OPP-11:** the "context-free" arm is in fact chord-aware (edit.cpp:138-155).
   - **OPP-16:** in RC1 the tools arm was cheaper (largest cell 0.120 against 0.165 USD).
   - **OPP-17:** the regex limit applies on Linux and macOS only; Windows is unbounded.
   - **OPP-18/26:** the 4096 album truncation is in the test harness (real_validation.cpp:3304), not in the product.
   - **OPP-23:** the cache key, the 256 MiB bound and cancel already exist (render_cache.h:42-52).
   - **OPP-19:** follows the old Track A; deviation items 38-40 changed it.
   - **OPP-21:** misses the existing audio metrics (metric_audio.cpp:93-107).
   - **OPP-25:** misses the C55/C56 packaging.
   - **OPP-07:** cites §3.2 where §3.3 is meant.
   - **12.2.1:** the ledger counts are round8/integ's branch-local ledger, and round8 pushes do not trigger CI.
   - **12.2.4:** the 2026 review (10.1007/s10462-026-11582-x) is a general music-generation review, not an evaluation-metrics review. The Ableton pages hold details 12.2 omits: Live exports SMF0 only, one clip, 96 ppq, and no tempo-map export.
9. **Risks 12.2 missed** (verified by research or engineering):
   - real_validation drops a bare trailing `--dry-run` (:4927-4930), ignores unknown flags (:818-834), and checks production's `--dry-run` loosely (:4295).
   - `--preflight` probes only on the exact value "yes", and any other value sends (:4943 at 102204dcb). OPP-01 needs strict values on every no-send flag.
   - SMF export can shorten locked notes (smf.cpp:287-311).
   - An explicit strategy runs on every selected track whatever its role (edit.cpp:144).
   - GUI regeneration takes an unrecorded wall-clock seed (mainwindow.cpp:840).
   - Save blocks the UI thread with no bound (document.cpp:162-166).
   - `governance.daw_reaper_reports` and `daw_ableton_reports` PASS when no local evidence exists (daw_reports.cpp:534); they should report not_run (OD-R8-15).
   - SMF V3 was never imported into REAPER.
   - Manual DAW steps remain in Round 8 (MG-1090/1091, R8F22-AC01..04, master plan §3.5).

**Research ranking of the 27, top to bottom:** OPP-01, 02, 13, 04, 07, 20, 09, 15 first. Low: OPP-03 (process only), 05 (most gate time disappears with MG-1084's Python retirement), 12, 18, 19, 21, 22, 25. Only OPP-06 has no existing item. Engineering ranks 03 and 05 higher for throughput. The PM keeps 12.2's first five, with OPP-13 and OPP-20 as the next musician-visible items.

#### 12.3.3 Verdicts on the 27 opportunities

| OPP | PM verdict | Placement (fold target or NEW handle) |
|---|---|---|
| 01 paid dry-run refusal | **Agree; part done now** (`mw.sh`) | MG-1078 (R8F39-AC01), MG-1081; NEW-1/NEW-2 recorded |
| 02 scoped regeneration | **Agree, amend AC.** edit.cpp:141-172 can return an error after an earlier track changed, so add "a second-track failure leaves the score and id allocator byte-identical" | MG-1059, 1060, 1061/1062 |
| 03 phase-aware readiness | **Amend: keep it small.** Type existing plan fields; no second status | NEW (tools/ledger, an `mg_ledger ready` style), with NEW-4 |
| 04 Ableton-ready pack | **Agree, automated qualification only** | MG-1037..1041 (G9), MG-1088..1091 (G20, re-scoped in 12.3.4) |
| 05 gate time | **Amend:** measure first, no promised 25% | MG-1005..1009, 1013/1014, 1033..1036, 1094; NEW-3 as AC on MG-1034 |
| 06 FluidSynth preview pack | **Amend: rights and feasibility only**, after X06. Behaviour stays user-installed (C) until an amendment | NEW (feasibility) |
| 07 first-song recipe | **Agree** | MG-1056, 1066, 1068, 1074, 1096 |
| 08 metric falsification | **Agree, amend:** build on the per-metric register and the independent oracle (MG-1047), no holdout | research R-A; MG-1102..1107 |
| 09 aligned alternatives | **Agree** (fold corrected) | MG-1060, 1072, 1073 |
| 10 role-tool edit preview | **Defer** until OPP-01/02 contracts exist | NEW, Wave 3 or later |
| 11 context vs context-free | **Agree, amend:** actual-note joins plus D_lock; no overlap with the 400 USD briefs | research R-B |
| 12 evidence-route reconstruction | **Narrow to M:** the disclosure half is done (deviation item 42); what remains is a prospective clean-registration contract | research R-C |
| 13 groove and expression | **Agree** | MG-1063..1068 |
| 14 Live round trip | **Dropped (owner 22:25)** | replaced by the REAPER round trip |
| 15 motif to song | **Agree** | MG-1066, 1067, 1070, 1071 |
| 16 tool-use vs plan-only | **Amend:** analyse MG-375 and the R-1 claude-tools data first. Any paid cells are feasibility only | research R-D |
| 17 bounded redaction | **Agree, start earlier:** relax MG-1031's MG-1029 predecessor to a soft one | MG-1031, 1032, 1080 |
| 18 compact album stages | **Amend:** refusal and accounting are already MG-1079; the compact stage contract is NEW and needs a research and owner ruling; never touch MG-642's stage table | MG-1079; NEW |
| 19 reproduction ladder | **Agree:** already designed, order fixed by the owner (deviation item 40) | research R-C |
| 20 recovery and keyboard | **Agree** | MG-1074..1077, 1092/1093 |
| 21 renderer acoustic checks | **Amend:** engineering QA, not an experiment. Use REAPER's ReaSynth renders, which avoid the SoundFont rights question; checks only (non-silence, clipping, onset timing), no quality claim | with MG-1090 and OPP-06 |
| 22 Python retirement with proof | **Agree** | MG-1028, 1035, 1042..1048, 1082..1087 |
| 23 preview cache identity | **Agree, as AC** (cache key covers revision, backend/bank digest, gain, rate) | MG-1096, 1073 |
| 24 the 400 USD exploratory study | **Agree, keep as designed** (rev c) | research; owner decisions pending |
| 25 cross-platform packaging | **Amend:** the CI half is scoped; packaging follows OPP-06 | MG-1011, 1093, 1094; NEW with OPP-06 |
| 26 album compression ablation | **Agree:** offline from recorded outputs first; a paid arm only under a separate dated cap | research R-D |
| 27 seed and control sensitivity | **Agree:** merge into R-A with OPP-08, after E07/E09/E44/E59 report | research R-A |

**Net:** 19 fold into existing items or research proposals, OPP-14 is dropped, OPP-10 is deferred, and NEW handles are OPP-03, OPP-06 feasibility, OPP-18's stage contract and OPP-25 packaging.

#### 12.3.4 REAPER automation (owner direction)

**What already exists** (main, verified):
- `cmake/owner/reaper_import.cmake` starts `reaper -nosplash -new owner-tools/daw/reaper_import_check.lua` once, with a job list, a timeout of at most 300 s and a done marker. It exits 4 (SKIPPED) when REAPER is absent.
- The Lua script imports each file, writes JSON reports, can render through ReaSynth, and quits without saving.
- `mg_repo_check daw-reaper-reports` compares the reports with the independent SMF reader.
- 41 files were recorded on REAPER 7.86 on Dec 1, and those findings led to the versioned SMF export (smf.h:57).

**What still needs doing:**
- The only manual step was REAPER's one-time multi-track import prompt. Proposal: a pinned, isolated resource folder (`-cfgfile`) that carries that preference. The exact `reaper.ini` key is unverified.
- Scripted edits (`MIDI_GetNote/SetNote`), re-export (report "not automated" if it needs a dialog), a ReaSynth render, and a 4-file comparison: original, MidiGenesis-edited, REAPER import-export, REAPER-edited.

**Research's design** (steer12-reaper-automation.md):
- a portable profile with preset preferences;
- import, with a full per-note report;
- a round-trip write;
- the N2' edits from a shared JSON, then an edited write;
- an optional ReaSynth render;
- the C++ SMF reader compares the 4 files, with 9 failure classes.

ReaScript is Lua 5.4, command-line script runs work since v6.80, and the note, CC, tempo and render APIs are complete. "Export project MIDI" has no API (it is a dialog action), so the edited file is written by a script writer labelled "not a host export", or by write-back. It runs on the owner's machine only, about 3 days, inside MG-1090.

**Limits:**
- REAPER is a GUI application with no official headless or CI support; its command-line flags are documented only in community references.
- So it runs on the owner's machine only, as a local `cmake -P` step, never in CI. CI keeps the report-replay and comparator tests.
- Licence: a 60-day evaluation, then one computer at a time; silent on automated use.
- REAPER is not installed on this machine.

**Placement:** MG-1088..1091 (G20) are re-scoped to the automated round trip; MG-1020 moves the Lua to `tools/daw/`. 15 backlog rows that assume a manual DAW step are listed in the lead input, section 6, for re-scoping at the amendment window. The now-unused Ableton control-surface Python is proposed for retirement, with the owner's per-path approval.

#### 12.3.5 New ideas from engineering and research (for 12.5)

| Handle | Source | Idea | Size / cost |
|---|---|---|---|
| NEW-1 | eng | Refuse unhonoured `--dry-run` (fullsong, resume, resolve, connect) before dispatch; in Round 8 (the RC1 guard is `mw.sh`) | S |
| NEW-2 | eng | Strict per-command argument allowlists in real_validation, mg_evidence and the studio CLIs: an unknown option exits 2 | S-M |
| NEW-3 | eng | Convert RUN_SERIAL to CTest RESOURCE_LOCK or fixtures, measured on the same host (AC on MG-1034) | M |
| NEW-4 | eng | Record-commit preflight: run the three frozen-drift checks before any ledger record or reopen push (would have prevented the 244efc807 triple-red) | S |
| NEW-5 | eng | Section form edit: duplicate, move or delete a song section as one undoable operation, with join repair and locks kept | M |
| N1 | research | MIDI-lane defect loop: diagnostics, guard metrics, MGL round trip and export-loss check over every RC1 MIDI-lane song; classify defects by stage; each class becomes a ticket with a fixture | $0 |
| N2' | research | Scripted edit round trip, run in two arms: MidiGenesis CLI/MCP and REAPER ReaScript. A 4-file independent-parser comparison separates SMF-path loss from edit-scope errors | $0 |
| N3 | research | Failure replay corpus: every failed, refused or truncated paid cell (stage 2, R-1..R-6) becomes a regression fixture for MG-1078..1081 and the repair loop | $0 |
| N4 | research | Local Qwen arm on the same development briefs, matched to the Claude cells; the only provider comparison with no API spend | $0 |
| N5 | research | Acceptance at the product's one-repair limit from the RC1 bench records, separate from the harness figures | $0 |
| R-6 | research | Planted-defect calibration of the critique roles | $0 |
| R-7 | research | Deterministic constraint repair before an LLM repair turn | $0 |
| R-8 | research | Metamorphic tests for generators and export | $0 |
| R-9 | research | Declared vs realised song form | $0 |
| R-10 | research | Prompt caching and a batch route (saves paid spend) | $0 to build |
| R-11 | research | Hook-diversity guard; playability profiles; energy-arc audit; REAPER take-lane export | $0 |
| R-12 | research | Qwen draft plus Claude review cascade | ~10 USD, needs a new dated owner cap |

**Research principles added to 12.2.4:**
- arm labels stay coded until the analysis script is frozen;
- no holdout use and no peeking;
- metrics are guards, never quality judgements;
- every song is kept as .mid with a sha256 index;
- every experiment runs as a Spec Kit RP feature.
R-A goes first, and step W of R-C can run beside it. The 20 USD pilot is feasibility only, needs its own dated owner cap, and is not authorized.

#### 12.3.6 Recommendations on 12.2.5 (owner decides in 12.4)

| Q | Engineering | Research | PM |
|---|---|---|---|
| Q1 safety and creative priority | A, plus NEW-1 | — | **A** (the guard is already in place for RC1) |
| Q2 backlog allocation | A | — | **A** |
| Q3 Ableton delivery | superseded | superseded | **Superseded by the owner's 22:25/22:30 words:** an SMF pack, the independent parser, Ableton's documented rules and the automated REAPER round trip |
| Q4 FluidSynth | A | (OPP-21 via ReaSynth) | **A** (feasibility and rights only) |
| Q5 creative workflow | A | — | **A**, plus NEW-5 |
| Q6 album truncation | A | — | **A** |
| Q7 offline experiments | — | A | **A** |
| Q8 future paid research | — | A | **A** |
| Q9 engineering throughput | A, amended: measure first, no promised 25% | — | **A amended** |
| Q10 platforms | A | — | **A** |

Research recommends A for every question, with Q3 settled by the REAPER automation.

**New owner questions raised in this review:**
- REAPER: install it (an owner action; no automatic download), a licence (the 60-day evaluation was used on 12-01, and no licence approval is on record), whether preferences may be preset in a portable profile, and the export route when no dialog-free export exists;
- the REAPER script language: a narrow Lua exception for `tools/daw/*.lua` (lead recommends), against Python or a C++ extension;
- installing and licensing REAPER (an owner action);
- retiring the Ableton control-surface Python;
- the three pending research questions (the 400 USD study's money and pilot rules, the listening key, the literature scope).

### 12.4 Owner decisions (reserved)

### 12.5 Independent review, second pass: additional ideas (reserved for the reviewer)
