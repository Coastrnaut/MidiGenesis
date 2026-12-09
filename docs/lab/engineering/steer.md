# MidiGenesis engineering steering — 2026-12-08

**Status:** owner-approved decision codes and engineering coordination plan; not a freeze record, protocol amendment, new feature activation, budget approval, or release authorization. Engineering-owned. Read live state before execution.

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

## 8. Copy-ready Claude Desktop one-shot prompts

Use in existing sessions, not new duplicate sessions. First verify repository access and local tools. Choose highest available reasoning effort for review and implementation where appropriate, but do not alter account or spend settings. Each prompt is independently usable; the repository remains authority.

### 8.1 Windows engineering lead — pre-freeze

```text
Continue your existing MidiGenesis engineering lead session on Windows. Read docs/lab/engineering/steer.md in full, root CLAUDE.md, constitution, autocreator, Round 7 plan/amendments, live ledger, role runbooks, prior December 6 steering and scientific-readiness template. Fetch current main and active branches without overwriting dirty work. Verify actual SHAs, gate and build-token state, active roster and CI; do not duplicate agents. Preserve the 20 owner-approved December 8 codes verbatim; PM must recover original option wording before using them as new authority. Continue all independently authorized work.

Reconcile actual remaining Round 7 items, especially MG-944/947, MG-963/964/965 and MG-976..982. Follow dependency order and existing Spec Kit bindings; read every relevant spec, task and amendment; do not repeat completed work. GF attached checks alone are not pass. Recover old-side baselines in isolated worktrees, prove equivalence only on allowed D/S/P/I classes, preserve stats parity, path-map and independent oracles, close all pending tasks before recording gate evidence. Never open holdout, backup or sealed briefs, run registered inputs or emit S estimates. Preserve all 41 migrated test assertions, planted mutations, independent expected values and CTest metadata. Remove duplicated Python only after documented equivalence and dependency closure. Keep allowed oracle, citations and thin scripts. Use actual gate tools, regenerate ledger evidence and owner-review; scoped commits and pushes, no force push.

Reconcile integrated platform chain with Mac/Linux sessions. Require Windows byte identity and actual green Windows/Linux/macOS CI for the candidate, no unapproved patches to Track B. Verify all ordinary and later MG-769 preconditions and actual T015. Rehearse permitted dev-only refusal, resume, manifests and parity. Fill independent engineering certificate from real logs and send SHA to PM and research lead. Do not freeze until both certificates reconcile at the same candidate and existing gate requirements pass. Execute MG-769 only once, via authorized Windows detached build, never from a slot. If already frozen, audit and preserve it; no new record or silent drift. Park only genuine blockers; continue safe work. Report actual pass/pending/block counts, commits, evidence, unresolved items and next action.
```

### 8.2 Research lead — independent readiness and paper

```text
Continue the existing MidiGenesis research session, preserving branch and local work. Read steer.md, December 6 steering, readiness template, Round 7 plan, equivalence checklist, reproduction rules, deviation log, registered hashes, grading rules, research handoff and current PM tracker. Fetch main and review candidate changes by exact SHA. No duplicate research work, no engineering-owned edits, no holdout listing/opening/copying/hashing or backup inspection, no registered runs before freeze, no new spend. Review the remaining migration reports and proposed path-map rows independently; verify per-entry permitted inputs, constants, methods, old/new parity, no-peek, test oracle independence and pinned failure behavior. Review E17 scope and guard, E44 480 rows, E02 floor, E29 ties, E43 independent n, E03 ENERGY, E51/52 references, E59 controls, E64 fixed rule, E26/E39 and all authorized amendments. Preserve byte-identical registered text, 42 entries, 17-primary family and frozen grade rules. Classify findings as freeze blocker, specific run blocker, limitation or future work, not invented acceptance gates.

Provide scientific certificate tied to the exact candidate, independently of engineering; coordinate through PM. After a valid MG-769 record and authorized handoff, verify the run of record, all arms, missingness, effect/CI/MDE and raw/adjusted results; distinguish null, contrary, not_estimable, not_run, checks and exploratory findings. Preserve all 20 claims/80 reasons, fixed core narrative, separation of published literature and local evidence, no subjective quality or human study. Apply v2 rules unchanged even if six-reason target fails. Audit Track A/B outputs without exposing protected artifacts; no change to tolerances after outputs. RP-031 remains separately exploratory under existing approval/cap only. Prepare mechanism-first future proposal without activation, new IDs or new inference spending. Commit only scoped research-owned outputs with provenance. Report blockers and limitations candidly.
```

### 8.3 Project manager — coordination and decision recovery

```text
Resume the existing MidiGenesis PM session and tracker. Read docs/lab/engineering/steer.md, prior owner steering, role runbooks, live ledger and gate state, current branches/CI, readiness template and authorized amendments. Preserve the December 8 approval codes exactly; retrieve the original twenty-question text from the originating conversation, map each approved option verbatim with source/time, distinguish December 6 decision IDs, and append the mapping through engineering lead review. Do not invent meanings or repeat a decision already approved. If source is inaccessible, keep mapping explicitly unresolved and continue independently authorized Round 7 closure.

Keep existing 30-minute heartbeat/45-minute stall policy, role roster and Eastern reporting. Do not reset schedules or launch duplicate agents. Maintain live dependency graph and route remaining tasks to current owners. Distinguish passing gates from complete feature records and recorded predecessor list from additional freeze preconditions. Ensure candidate has all Round 7 closure, three platform CI passes and two independent certificates on same SHA. Classify findings; reconcile without waiving gates. Coordinate single authorized Windows freeze, then registered evidence sequence, private output custody, Track A/B and MG-827 reconciliation. During frozen window isolate unrelated builds and merges; prioritize experiment resources. Escalate only new spend, rights, publication, destructive action, genuine protocol exception or human-only verification. Provide concise actual status, evidence links, role next actions and unresolved owner decisions. Never imply this steering file itself is a freeze, waiver, new feature activation or result.
```

### 8.4 Mac Studio / Linux compatibility specialist

```text
Continue the assigned platform compatibility session only. Read steer.md, CLAUDE.md current platform amendments, Round 7 plan, Linux fix briefs, macos.md and active integration branch policy. Fetch and inspect actual current heads without discarding work; reconcile historical Mac findings with already landed fixes. Mac Studio: use platform/macos-arm64 and push only that branch; Linux: use lead-assigned branch/worktree. Coordinate with engineering lead's integ/platforms chain and existing batch gate; no unauthorized main merge. Use repo's actual presets, record compiler/Qt/CMake/OS versions, exact commands, exit status, warnings/errors and test counts; preserve -ffp-contract=off, deterministic RNG and canonical Windows outputs. No plaintext credentials, no outbound provider, no registered/holdout data, no official run of record. Test dev fixtures only. Report code/patch SHA, canonical note/SMF hashes and failures, classify platform issues, update assigned report via existing ownership. Do not reproduce on Linux until Windows run of record exists and Track B same-commit/no-patches rules authorize it; on mismatch report actual cause rather than alter code inside track. Mac is development-only. Stop only the genuinely blocked item and communicate next safe task.
```

### 8.5 Authorized post-freeze engineering/evidence operator

```text
Resume MidiGenesis after checking actual MG-769 record and PM handoff, not merely a steering statement. Read steer.md, active Round 6 plan, exact MG-769..827 specs, frozen registry, reproduction rules and existing evidence operator runbook. Validate source SHA, build configurations, compiler, flags, input manifests and custody. If record absent or invalid, do not run registered experiments; report blocker and continue allowed isolated work. Execute only registered entries through the actual frozen mg_evidence workflow on Windows machine of record; follow dependency graph, journal/resume, all failure and missingness semantics. Record every attempt and hash in approved private location; no selective reruns, extra arms, threshold changes, new spend or synthetic substitutes. Preserve frozen inputs; no unrelated build-input merges to main. Coordinate Track A and then Track B only under existing authorization, same commit, no patches, correct tolerances. Supply actual results and evidence hashes to research; do not grade or claim scientific support from software checks alone. Reconcile MG-827 only against its real acceptance. Maintain isolated future work, defer MG-896/MG-876 until existing rulings permit, no releases or new feature wave without authorization. Commit scoped authorized evidence records and report actual blockers, failures, null results and next action.
```

## 9. Completion checklist for this steering change

- Exact approvals recorded; original D08 option mapping unresolved and explicitly flagged.
- Existing D06 approvals and subsequent amendments preserved by reference and summary.
- Pinned ledger and gate facts separated from fresh tests; candidate certification not asserted.
- No ledger/spec/protocol/evidence modifications authorized by this file.
- PM refreshes live state, recovers decision text, coordinates existing sessions; implementation proceeds only under actual contracts.
