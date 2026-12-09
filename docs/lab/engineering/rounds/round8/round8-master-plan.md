# MidiGenesis Round 8 — Musical instrument, native engineering and reusable research

**Planning candidate for independent Claude Desktop review | 2026-12-09 | round8/refactor**

**Marked independent PM review, owner compromise, speed-first order and questions for ChatGPT: §11.**

## 1. Mission and governing decisions

MidiGenesis should be an enjoyable musical instrument that produces original, expressive, editable DAW-ready MIDI. A musician should be able to start an idea offline, hear it quickly, explore meaningful alternatives, protect favorite material, develop a full arrangement and import it into a DAW. Research exists to discover what makes the instrument better and turn that knowledge into repeatable improvements. Technical validity, musical diagnostics, personal enjoyment and population-level evidence are distinct.

Round 8 is a comprehensive **refactor-first** program: simplify the entire engineering system, preserve correctness and user data, establish a reusable native experiment kit, improve the five approved musical workflows, qualify actual MIDI in real DAWs, then consolidate documentation. The following prospective study is separate. There is no arbitrary feature ceiling or plan-size requirement. This temporary plan will be absorbed into the final compact library, not kept as a second handbook.

**Authority:** planning and review only. No implementation before actual X06 closeout and owner authorization, no new MG/RP IDs, spending, holdout access, publication, main merge or destructive action authorized by this document. Current live RC1 rules remain in force. Newer explicit owner decisions supersede older conflicting text within their actual scope. This rewrite integrates the owner selections in [Claude's review and amendment §14 at c1c39ea2579e](https://github.com/Coastrnaut/MidiGenesis/blob/c1c39ea2579ec5b2b4e0088b82828833aefc0905/docs/lab/engineering/rounds/round8/round8-master-plan.md#14-independent-pmengineering-review-and-owner-selections-2026-12-09), not merely an appended instruction. Earlier plans remain in ordinary Git history: [66aa81250b51](https://github.com/Coastrnaut/MidiGenesis/blob/66aa81250b511aa7d9ed889a0a2d43ee17fa00cc/docs/lab/engineering/rounds/round8/round8-master-plan.md) (Claude decisions A–H and OD-R8-1..9), [30d0e0b96146](https://github.com/Coastrnaut/MidiGenesis/blob/30d0e0b9614659fcf5e3a5939eed11a31e047e4d/docs/lab/engineering/rounds/round8/round8-master-plan.md) (45 contracts and 270 ACs). No new archive.

### 1.1 Owner-approved policy

| ID | Decision and consequence |
|---|---|
| OD-R8-1 | Old holdout remains sealed. Skip MG-776 holdout entries in RC1. No engineering search, read, copy, use or backup access. |
| OD-R8-2 | Raw run outputs and .mid gitignored, SHA-256 indexed, transferred after runs to existing private MidiGenesis-out as authorized. No new archive. |
| OD-R8-3 | Lighter first-freeze acceptance: exact candidate gate, three green CIs, completed research readiness note, PM GO, accepted freeze. No old A/B/C certificate gate. |
| OD-R8-4 | MG-769 passes only on its original T015–T023, including committed freeze-env, with actual evidence. Supersede thereafter, never manufacture pass. |
| OD-R8-5 | Full Spec Kit workflow on feature branches; specs count as docs, cite exact reachable spec commits in ledger, remove active specs before merge. No specs/ on main after safe migration. |
| OD-R8-6 | Planning/specs/census start Dec 13; implementation only after X06 actual sign-off and authorization. |
| OD-R8-7 | RC1 permanently internal; subsequent paper uses it only as exploratory design rationale, never pooled confirmatory evidence. |
| OD-R8-8 | Later $400 cap covers all paid calls including pilots and retries; local Qwen excluded from monetary cap but compute/time recorded. |
| OD-R8-9 | Research may propose extra RC1 arms before Dec 12 noon EST within actual remaining limits, each separately owner-approved. |
| A | Plain Markdown, roughly 8–12 topic files/12–14 including root governance/legal files, maximum 39 total. No Sphinx/MyST/Sphinx-Needs or renderer project. |
| B | Actual .specify/.claude tool configs, skills and templates excluded from documentation count; test Markdown consolidated/removed or converted into genuine structured inputs. No disguised prose. |
| C | Curate by use case and evidence, not quotas of strategies, metrics or role profiles. Keep useful working experimental strategies; retire only with compatibility and evidence. |
| D | Consolidate real engineering contracts, no ceiling on actual Spec Kit features. |
| E | Five product capabilities: scoped regeneration, loop-to-song, real SMF1/DAW roundtrip, small inspector, curated presets. |
| F | Technical primary study with real owner/volunteer listening only, no paid participants. Owner-preferred B vs C native plus optional planner, separate protocol and spend authorization. |
| G | Retire obsolete document-policing checks in phase 2 after classifying protected behaviors. Move critical readers before deleting any inputs. |
| H | Latest explicit owner direction governs conflicts. |

Owner choices recorded in c1c39ea2579e: merge true duplicate contracts (~34), hybrid experiment migration, retain/de-template original 26 briefs and add pop/R&B/rock, refactor first, retain all acceptance ideas and IDs while deduplicating, keep drag-to-DAW and optional network tool late, actual DAWs Ableton Live on Windows and REAPER (actual platform/version to be recorded). Other hosts including Logic Pro and FL Studio unverified, no purchases. The owner explicitly requests reusable tooling and continuous experimentation to make MidiGenesis a sweet musical instrument.

Retained original 35 decisions where consistent (D06 technical integrity and independent review remain; do not invent mappings for unresolved historical D08 codes): isolated integration, strict parity for mechanical work, separately approved changes, experiment resources protected, stable subsystem architecture, remove round terminology, shared utilities except independent oracles, test consolidation preserving assertions and mutations, build/feedback performance, native governance, independent C++ statistics/theory, minimal native fixtures, opt-in network research, security, documentation last, explicit owner integration decision. Permanent frozen paths, archive projects, old document quotas, Sphinx and 1,000/400 run counts are superseded.

### 1.2 Review refinements and scope

The previous I–R proposals and subsequent S–Z recommendations are integrated below as the recommended implementation design, subject to Claude review and owner authorization. They do not silently expand approved product behavior. I/Q continuous native lab and corpus; J experimental strategy lifecycle; K versioned recipes; L paired MIDI engineering evidence; M fair basic/contextual comparator (owner-preferred); N user-owned MIDI; O groove/phrasing/transitions; P late optional drag (owner choice); R coherent consolidated plan. S–Z: reusable kit, typed definitions over native operations, separate build/test/research workflows, early kit foundation after refactor, seven musical research tracks, tiered release cycle, retire obsolete entries after evidence migration, measure time to new validated experiment. Review each against actual implementation and favor the smallest viable mechanism. No DAW plugin, new DAW, neural model training, cloud service, universal quality score, generic scripting language, automatic publication or unnecessary framework.

### 1.3 Repository facts, verification boundary and known issues

Review baseline: [main d477a50408c3](https://github.com/Coastrnaut/MidiGenesis/commit/d477a50408c34717d60576c90b9ffc6bac817763), [previous branch c1c39ea2579e](https://github.com/Coastrnaut/MidiGenesis/commit/c1c39ea2579ec5b2b4e0088b82828833aefc0905), research/paper [2e54cb0dc0d9](https://github.com/Coastrnaut/MidiGenesis/commit/2e54cb0dc0d99898a0b064b7c2fbcfa0747a8eb1). During this rewrite main advanced by 11 commits to [36d8461e5850](https://github.com/Coastrnaut/MidiGenesis/commit/36d8461e58509da1b8b8b920d177347dca19c893). The inspected delta affects ledger, evidence, current operator/run plan and deviations, not source. The plan incorporates relevant new decisions without merging main during planning. Main subsequently advanced to 3190b5597e03c27e7654af6060f7b9c455e4675c; that additional delta has not been fully reviewed. Re-read live refs, ledger, runbook and balances before work. Review is source/document inspection, not a checkout build, actual census, DAW test or listening result.

- README reports 292 strategies, 57 genre profiles, 129 MGL constructs, 124 metrics, 80 MCP tools and Qt-free C++20 core plus Qt Widgets, CLI/MCP/workspace tooling, offline generation and optional AI planning. Existing features must be audited; counts are not quality evidence. The previous ledger snapshot had 993 features; statuses may change.
- [regenerateRegion](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/src/generators/edit.cpp) already implements basic regional regeneration: time map/key/chords, keeps locked and prior-start notes, clips new duration at end, no explicit collision check in function. It changes tracks sequentially; failure after one track may partially mutate the composition unless caller transaction prevents it. Confirm with independent tests before fixing; separate approved defect from mechanical parity.
- [brief_adherence.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/src/analysis/brief_adherence.cpp) already evaluates adherence, including structure. Extend actual-event checks rather than parallel metric framework. [Professional guide](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/guides/professional.md) describes stems, stems.json, DAW import checklist, locks, alternatives and editing. Audit existing export and UI rather than rebuild.
- [mg_evidence CMake](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/CMakeLists.txt) lists 108 C++ source units: 42 entry-specific, nine shared entry files, 57 other. Retiring entries can reduce compilation, not necessarily 39% of whole build. Claude reported test code 15.8 MB vs source 12.5 MB and tests/r6 27.5 MB; remeasure categories before using as baseline.
- [runner_checks.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/runner_checks.cpp) infers registered mode from bin-root; [experiments.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/experiments.cpp) parses Markdown headings by regex and hashes old scripts; [run_steps.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/run_steps.cpp) carries Python emulation and step subprocess glue. [run.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/run.cpp), runall.cpp, run_state.cpp and journal.cpp already have execution, attempts and resume foundations. Preserve useful semantics, not historic design.
- [op.h](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/op.h) kChildTimeout=900; runall.cpp separate 7200 s default. [real_validation.h](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tests/tools/real_validation.h) embeds research $500, engineering $400 and owner reserve $100 inside current RC1 $1,000 ring cap. The $400 engineering share is NOT the later separate $400 study. Claude reports 300 s default/600 s max request timeout thin for 8192 output tokens and one named mutex lane per machine. Verify actual code/config and operator constraints; do not change live limits.
- [root CMake](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/CMakeLists.txt) adds tools and tests together with MIDIGENESIS_BUILD_TESTS; default [gate](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/cmake/gate.cmake) configures/builds/tests full and core Release, retry reporting. CTest labels alone do not isolate compilation or exclude campaigns. Preserve approved tokens in CLAUDE.md/build_token.cmake: four builds, three tests, gate holds gate.lock and limits to three/two while active, no preemption. Confirm actual rules; shared sccache is approved, not shared build output.
- E06/E29 serial comparison [446f59f233bd](https://github.com/Coastrnaut/MidiGenesis/commit/446f59f233bddd459f0c0c7738e665ac8b3b9a0a) reported passed, identical run folders, 1961/2574 s and ~2.5x slowdown; blocker lifted. The updated [runner-slim report](https://github.com/Coastrnaut/MidiGenesis/blob/36d8461e58509da1b8b8b920d177347dca19c893/docs/lab/engineering/rounds/round7/equivalence/runner-slim.md) explicitly says these extra dry runs are opt-in, off on the gate; the ordinary gate compares entry analyses, so the 75m35s combined serial time is not a recurring gate saving. Measure actual critical path. Repack [87f1272dae](https://github.com/Coastrnaut/MidiGenesis/commit/87f1272dae) reported 23 entries, 14,538 blobs, 14,784 files equal by names/hashes, 76.4→10.6 MB. Do not redo repack.
- Source manuscript reports 183 accepted recorded model plans from 229 cells, narrow deterministic replay and overlap/metric/parser issues, not evidence of good music or provider superiority. Read actual latest paper and authorized findings.
- The previously missing [MIDI-for-Ableton plan](https://github.com/Coastrnaut/MidiGenesis/blob/36d8461e58509da1b8b8b920d177347dca19c893/docs/lab/engineering/rounds/round6/midi-for-ableton-plan.md) is now on main: existing engineering-share exploratory two-song pilot, subsequent owner disposition after pilot, research priority on shared paid lane, five original-brief genres, actual .mid/.mgl + verified SHA index. It distinguishes the current $400 engineering share from the later study. Its five fixture briefs use lo-fi F major 74, pop C major 112, R&B Eb major 80, rock E major 120 and trap C# minor 140 (all 4/4); eventual outputs are separate real baseline inputs, not synthetic DEV table or paper evidence. Actual execution/results remain unverified. The newly documented --cap is cumulative, not incremental: current operator derives song limit from spend-total plus 2.40 and batch limit from starting balance plus 50, subject to approved share and deadline. Future F39/F46 must model cumulative and incremental limits explicitly and test this confusion, not change live rules. Use current operator contract for commands; this plan grants no run authorization.

## 2. Lifecycle, governance and dependency order

### 2.1 RC1 and exploratory closeout

Current $1,000 key-ring window ends Dec 12 23:59 EST; additional research arm proposals cutoff noon Dec 12, within actual approved caps. Respect live operator contract, MG-769 amendment 001, current registrations, costs, freeze and candidate. Pin exact SHA; candidate gate, three green CIs, research readiness note (not template), PM GO, first freeze acceptance; record MG-769 T015–T023 including freeze-env then pass. No permanent freeze after X06; current execution restrictions are not relaxed mid-run.

Use detached worktree, frozen evidence binaries and explicit bin-root, clean class paths including ignored files, external TEMP/TMP/TMPDIR, no enclosing checkout Git reads, no parent walk/holdout, no runtime/toolchain changes. Rerun freeze-env before each run outside repos; compare actual pinned interpreter/hash/isolation, CRT/math runtime, compiler/make, root HEAD and evidence-build; mismatch or failed check => not_run/environment_mismatch, field-specific evidence. Report-only fields remain informational. W17 native mismatch enforcement only before RC1 if explicitly authorized on same candidate; otherwise later migration. Do not use real_validation fullsong --dry-run yes as no-send probe; reported sends; use actual mock/transport-spy and existing runbook. Updated [operator contract](https://github.com/Coastrnaut/MidiGenesis/blob/36d8461e58509da1b8b8b920d177347dca19c893/docs/lab/engineering/rounds/round6/operator/operator-contract.md) §10 governs registered entry invocation rather than 900 s op wrapper, including run-all's 7200 s entry bound, direct run behavior, 300 s studio/MCP and 900 s evidence/legacy child limits, required recording and no uncertain resend. Do not derive execution commands or new limits from this planning document.

| Gate | Required closeout |
|---|---|
| X01 | Actual plan/attempt/condition/brief/seed/version/status/cost inventory; distinguish planned, attempted, valid, invalid, failed, refused, skipped and not estimable. |
| X02 | Finish eligible authorized exploratory arms; retain actual MIDI, all attempts and approved deviations; no hidden retries or spend to exhaust cap. Index and transfer permitted outputs to existing private MidiGenesis-out, verify hashes/access. |
| X03 | Internal-only exploratory report: observed defects, actual artifacts, technical findings, musical observations if any, limitations, denominators and null/negative findings. Hypothesis per finding, not forced conclusions. |
| X04 | Verify real historical references, actual runnable build/runtime and artifact availability, rights/privacy, missing pieces and readers before retirement. Git source alone does not prove environment reproducibility. |
| X05 | Candidate gap/recipe list, rejected options, cost distributions, future experiment priorities and eligible listening material. RC1 curated usable loops/songs separate from all-attempt evidence. |
| X06 | Research + PM independent closeout, owner disposition of unresolved attempts/costs/eligibility/holdout skips, actual freeze acceptance and authorization. No implementation until sign-off. |

Owner blind listening on existing authorized outputs may inform development: randomized anonymous labels, key outside listener folder, consistent lawful rendering, ties/neither, real owner feedback only. No claims of population preference. No paid participants. RC1 technical negative controls need not sound good. The later paper uses internal RC1 only as rationale, never pooled confirmatory observations.

### 2.2 Refactor-first sequencing and gates

Contract names are stable planning handles, not new MG IDs. Consolidate 45→34 by folding F28 into F27 as recommended; then replace overlapping F29/F32 and their merged F30/F37 responsibilities with R8F46. Result: **33 distinct planning contracts**, of which F46 is the reusable kit (not extra duplicate runner). This is within the owner's approximate 34 preference. Each may produce several or many actual Spec Kit features as needed. No case-count or feature-count quota.

| Phase | Entry/exit and main work |
|---|---|
| 0 | After X06 and approved authority: F01/F02, four-digit IDs, spec history and reader transition, safe branch reconciliation. Planning/census from Dec 13 as approved; no deletions until verification. |
| 1 | F05/F06 measured whole-repo census and baseline, actual MIDI, rights/host/cost, existing CMake/test/oracle behavior. |
| 2A | Refactor first: F07/F08/F09/F10, critical F03 reader/governance migration, canonical resources, explicit parsers, native simple architecture. Mechanical parity first, behavior fixes separately approved. |
| 2B | F46 foundation (typed definitions, run context, zero-send, attempt/artifact recording) over refactored utilities, early F39 safety, early F31 disposition and F11/F13/F14/F33/F34 prerequisite contracts as needed. No real new campaign. Kit can initially execute existing offline operations. |
| 2C | Creative slices F11/F13–F20/F22/F23, each with actual MIDI and independent checks, F46 added operations and paired comparisons as needed. F19 early registry interface, later evidence-based promotion. |
| 3 | F24 test/fixture consolidation and obsolete-suite disposition; retain coverage/mutations, independent expectations and real process boundaries. |
| 4 | F27 graph/presets/feedback optimization; early build slice before native closure, final no-Python checks after F35. |
| 5 | F31 selective migration, F33/F34 independent oracle parity, F46 full kit, F35 closure, F36 minimal offline paper checks. Use native tools during development. |
| 6A | F39/F40 security/reliability, F41 preliminary real product qualification incl Ableton Windows and REAPER, actual MIDI/owner tasks. |
| 6B | Late F22 file-drag feasibility and F38 optional research network client, independent tests, then F41 final engineering stabilization exact candidate. If deferred/unsupported document explicitly. |
| 7 | F43 final plain Markdown content/count/link acceptance; no new source work without reopening affected stabilization. F41 final integration readiness after docs (distinct from pre-doc stabilization). |
| Integration | Independent review, latest main reconciliation in isolated branch, exact full gate, owner explicitly decides merge/release. No direct main push from planning or engineering allocation. |
| P | Separate prospective study after qualified engineering/docs/release and approved protocol/budget. |
| Future | F46 tiered release improvement cycle, versioned local dev corpus and evidence-led recipe decisions; no persistent directory freeze. |

Dependency details: F02 must migrate readers before deletion; F03 full obsolete-doc check retirement comes later. F07 prepares canonical resources and loader seam; F46 owns typed definitions and migration, not a second schema. F27 early target refactor enables F35; final F27 depends on native closure, not vice versa. F33/F34 independence guards/goldens can precede final parity, so F46 foundation need not wait for all methods. F39 essential no-send/cap interface before F46 execution, final security after full integration. F46 early runner uses current operations; F14 defect fixed in both B/C before meaningful comparison. F19 interface precedes runner, promotion follows evidence. F22 initial file handoff before F41 preliminary qualification; optional drag and F38 late before final stabilization. F43 depends on final engineering stabilization, final F41 integration readiness depends on F43, not a circular gate. PM constructs actual DAG per allocated feature with staged outputs and avoids artificial blocking of independent work. Scope expansions and unresolved conflicts require owner disposition.

### 2.3 Runbook, branches and historical Spec Kit records

Use round8/refactor integration, feature branches with actual allocated MG IDs, distinct worktrees/binaries/caches/output/temp/ports/credentials and one writer per path. Keep approved machine-wide token pools (4 build, 3 test; while gate.lock active 3/2, no preemption), gate priority, shared approved compiler cache, actual resource limits. Do not interfere with RC1 or modify someone else's worktree. After X06 reconcile current main via normal merge; read research branch without merging it solely for decisions. Old platform/macos-arm64 restricted history not wholesale merged; authorized cherry-picks only, verify unpicked eligible work, separate owner approval before remote deletion. No force pushes. Windows MSVC, Linux GCC/Clang, macOS AppleClang as available; actual platform outcomes and DAW support separate.

Full installed Spec Kit workflow for every coherent actual contract (verify local commands: specify/clarify/plan/checklist/tasks/analyze/implement/gates). Feature spec files live temporarily in branch, commit exact spec/plan/tasks/amendment, ledger cites reachable commit/path/status/evidence and digest if needed, cleanup commit removes active spec files before normal merge. Ordinary ancestry must retain cited commit; squash/delete without ancestry fails. Independent full clone resolves all citations and shallow checkout builds/tests without history or network. Migrate all operational readers to structured ledger first. Optional historical audit may need existing local history and must report missing object honestly. Unknown or missing references block affected deletion; no new archive/tags, no guessed proof. Real status never changed retroactively to pass. Constitution, CLAUDE.md, mg_ledger, governance and role prompts updated by approved transition. No main specs/ after safe migration.

PM schedules and reconciles authority, engineering lead owns integration and code review, research lead owns method/withheld boundary/oracle independence and retirement disposition, QA independently checks expected values and mutation evidence, actual owner/volunteers listen, documentation lead consolidates last. Independent reviewers not original authors for critical expected values. On reset read exact live ref, clean/dirty state, ledger, authority, task predecessors and actual evidence; stop on conflict/unknown dirty changes. Runbook IDs R8F04-AC02 isolation, AC04 token and AC06 reset are operator conduct not product tests; migrate to canonical CLAUDE.md/role instructions. R8F01-AC05 remains ledger concurrency test. Preserve case IDs in evidence. No extra permanent prose report per feature.

## 3. Product: an instrument, not a DAW or benchmark

### 3.1 Five approved capabilities and standing quality tracks

Reuse existing MGL, composition/workspace, generator registry, analysis, Studio and CLI/MCP. Audit current behavior before additions. Provide offline first song without key/account, optional AI with explicit consent/cost, clear errors, cancellation, reversible revisions. The journey is Compose → Listen → Explore → Shape → Export.

| Capability | Delivery |
|---|---|
| Scoped regeneration | Protect selected source/locks, replace only allowed material, read neighboring context if approved, distinct alternatives, factual event diff, accept/reject/undo. Develop user-owned imported MIDI. Fix existing crossing-note collision and potential multi-track atomicity before B/C comparison. |
| Loop-to-song | Develop motifs, coherent roles, form, intentional contrast and transitions, purposeful dynamics and groove; actual short and full MIDI, retain source, no automatic global rewrite. |
| DAW-ready MIDI | Existing stems/export extended where gaps found; SMF1, named aligned tracks, common origin, optional section clips, supported tempo/meter/controller maps; independent parser, real import/edit/export/reimport. |
| Small inspector | Actual-note diagnosis using existing adherence/analysis; file errors vs hard requested constraints vs style-specific advisory. Location and reversible safe repair, no universal aesthetic score. |
| Curated presets | Versioned task/role/style recipes over existing strategies, explicit evidence and limits, experimental access, safe compatibility, promote/demote based on music and actual results. |

Standing research tracks: groove/articulation/dynamics (feel), role coordination (interaction), motifs and source identity (memory), boundaries and transitions (continuity), meaningful alternatives (diversity), time to audible result (responsiveness), keep/edit value and effort (usefulness). A new feature should contribute directly to one approved capability or a required technical dependency. Measure the actual MIDI before and after an intentional musical change; strict parity for mechanical moves. Do not force greater density, harmonic conformity, novelty or score improvement on every genre. Intentional repetition, silence, rubato, chromaticism/modal ambiguity and non-tonal music are valid. Technical checks are gates, musical diagnostics advisory unless explicit brief constraint.

Musical design: share minimal immutable context (actual neighboring notes, chord spans, meter/timebase, phrase/motif/roles and accents), coordinate bass/drums and complementary registers, generate section-specific material, bounded transforms and phrase-aware expression. Reuse existing MGL and recipes, no generic graph/orchestration layer. Derive stable versioned seeds per role/section where useful; preserve current seed behavior when contract unchanged. "More space", "more energy", "tighter groove" must correspond to understandable authorized note changes, not speculative model reasoning. Offer controlled diversity, collapse duplicates, audition at common origin, reject all without mutation. Preserve expert controls and project compatibility. No automatic accepted-state edit or hidden provider.

### 3.2 DAW and independent integrity contract

SMF format 1 multitrack, format 0 fallback when appropriate. Use MIDI Association SMF standard and actual host documentation. Validate byte structure, lengths, format/division, VLQ, running status, same-tick order, velocity-zero note-on, track/channel/pitch/velocity/duration, note pairing, tempo/meter/key/markers/controllers/program/bend where declared, EOT, supported SysEx/meta policy, safe bounds. Independent reader/goldens no exporter echo. Canonical event equality vs byte identity distinct. Define same-channel/pitch overlap and crossing-scope policy; no silent drop, no hanging notes, no desync or unannounced normalization. Preserve leading silence, common origin, loop length, pickup/tail policy, named per-track stems and optional section clips. MIDI contains symbolic events not instrument sounds. Optional preview uses legal consistent instruments; no promise of professional sound design.

Real declared host matrix: Ableton Live on Windows and REAPER (actual OS/version/access verified). Import whole-song and aligned stems, choose tempo map behavior, assign instruments, play, edit one known note/clip, export/reimport and independently compare expected edit/host normalization. Record unsupported metadata, actual timing and limitations. FL Studio/Logic/other hosts unverified; no purchases. Existing standard file handoff reliable fallback. Late simple OS file drag feasibility only, temp lifetime, safe naming, cancel/cleanup, no plugin or proprietary automation; defer if fragile.

### 3.3 Evidence and promotion

Separate hard integrity, actual brief fidelity, style-conditioned diagnostic, actual perceived qualities and producer utility. A metric is not a listener; owner n=1 does not establish population preference. Evidence levels: theory-motivated, technically verified within cases, exploratory, actual human feedback within scope, independently reproduced, prospective confirmation within design, contradicted/not evaluated. Do not put an undifferentiated research-backed flag or universal score on all outputs. Keep complete research attempts, minimal regression fixtures and curated sample MIDI distinct. Curated examples rights-reviewed, seed/version and selection labeled, actual playable file, no private inputs or unlicensed artist material. Keep useful unpromoted strategies; retire only with actual callers, persisted IDs, migration/compatibility, evidence and approval. No forced 30 or 250 strategies. If listening unavailable label technical-only; if evidence weak demote or retain baseline.

## 4. Engineering architecture and build economics

Qt-free C++20 core, domain/arrangement, workspace, analysis, optional provider/privacy adapter, UI/CLI/MCP, evidence/kit, platform and independent oracles with narrow boundaries. Decide actual paths by dependency census. Remove round terminology from active source/test paths, symbols, targets and comments (stable historic IDs and Git remain). Split files by cohesion, coupling/churn/build cost, not line quota. Use descriptive names, explicit units, small ordinary functions/loops/structs, RAII and clear errors. Comments explain musical intent and invariants. Avoid giant wrappers, templates/macros, regex where simple bounded scanning is clearer, Python-style formatting/value semantics and generic step interpreter. Retain justified bounded regex with examples/adversarial cases. Privacy redaction safe for long/Unicode/malformed input; fail closed rather than reveal raw text.

Canonical machine resources outside docs: design tokens/icons, MGL grammar, prompts, study definitions, theory data and actual schemas. Move Ableton host-required control surface from docs/lab/engineering/owner-tools/daw/ableton/MidiGenesisCheck/__init__.py (verify callers including cmake/owner/ableton_import.cmake) to tools/daw/ableton/ or appropriate canonical resource. Preserve resource bytes for mechanical changes, no duplicate hidden source. Core/default native build/tests/gate and offline/mock/replay work with docs absent and Python unavailable. Only actual Spec Kit and required Ableton host Python exceptions, isolated. Optional doc count/link and historical audit separate. No prose parser/hash deciding execution. No new renderer.

### 4.1 Separate four workflows

| Workflow | Required behavior |
|---|---|
| Product build/install | Product core, chosen GUI/CLI/MCP and resources only; no research campaigns, no unnecessary research tool compile/link. |
| Developer feedback | Existing targeted affected tests, fast correctness and relevant independent checks. Unknown dependencies fail closed to full or explicit refusal. No separate cache engine; use existing CMake/CTest and measured dependency map. |
| Full engineering gate | All required product, kit safety, tiny native/mock experiments, independent oracle checks and meaningful real process boundaries. Actual exact candidate, both applicable Qt/core configurations and CI; no skipped/targeted-as-full. |
| Research/extended qualification | Explicitly selected separate target/preset/label for large development corpus, real DAW/listening, extended sanitizers/mutations, prospective campaigns; full release qualification still requires all declared evidence. No automatic calls during configure/build/CTest. |

Research tool build option/target boundaries and test registration/presets must enforce separation; labels alone don't prevent compiling or running. Retain tests validating the kit and safety regardless of optional campaign mode. Do not exclude critical verification simply to accelerate gate. CMake currently couples tools and tests, and injects MG_EVIDENCE/PYTHONDONTWRITEBYTECODE environment globally. Refactor real consumers before removing coupling. Use Qt-free orchestration with narrow optional separately controlled provider boundary, maintain network-free default and independent oracle targets. No unsafe FP flags or warning suppression. Reuse Ninja/sccache and approved token pools, measure wait and cache hits. Current gate retries once and reports known-flaky; retain original failures and explicit follow-up, never treat retry-only pass as clean qualification. Changes to required gate membership must be approved with assertion/mutation map and documented exact scope.

### 4.2 Measurement, not speed promises

At F05/F06 capture exact SHA, host, toolchain, preset/jobs, cache condition, inputs and resource contention. First-party source/test physical/nonblank/noncomment LOC and bytes; exclude vendor/generated/data separately. Count targets/TUs, CTest registrations/cases/assertions, fixture bytes, dynamic reads, regex, duplicate helpers, process launches, coverage branches and mutation groups. Compare clean >=3 and warm >=5 samples separately, median/range, p95 only if enough samples. Measure clean/no-op, leaf cpp/header/test-only/link, configure, mg_evidence compilation/link, affected/full gate, Qt/core separately, cache hits, token wait, memory/disk, CPU/wall and fixture IO. Attribute actual critical path and parallelism, not summed test durations. Record actual test membership and mapped assertions before/after; no speed win by missing coverage. Target twice representative feedback speed (<=50% baseline median) and review proposed >=25% full gate improvement; disclose misses and owner tradeoffs. No claim that removing 42 TUs saves 39% entire build or E06/E29 historical comparisons save 75 minutes every gate. Existing performance reported, not rerun.

Creative metrics: time to first playable sketch, preview/render/variant/export latency, cancellation and UI response, actual human/DAW task time separate. Research productivity metric: elapsed engineer effort and wall time from approved new *data-only* definition to first independently validated MIDI, and separate cost for genuinely novel C++ operation. Compare previous workflow, actual number of edited files, processes and build scope. Proposed objective minutes for ordinary definition after kit, not a guaranteed timing. Measure no-op/research definition edit: no unrelated product recompilation or relink. Full gate regression requires owner-reviewed justification, not arbitrary veto of critical safety.

## 5. Reusable experiment kit (R8F46)

This is the permanent mechanism for continuous musical improvement, not just a practice or a one-off publication harness. Build upon mg_evidence, no second runner or general-purpose workflow engine. Absorb F29/F30/F32/F37 into this contract. Reuse actual manifests/attempt records and add only fields a consumer needs. One small command surface (validate/plan/run or existing equivalents, compare/report, scaffold); exact verbs chosen after inventory. No new GUI, daemon, scheduler, DSL, free-text control flow or duplicate research data model.

### 5.1 Two-layer execution design

1. **Declarative versioned definitions** select existing named operations, approved briefs, arms, seeds, constraints/checks, prespecified analysis, requested mode/limits and output policy. A new comparison of existing operations should need a small data file, no new code or rebuild. Definitions are structured JSON or existing native-compatible format outside docs, strict schema, typed ranges, unknown IDs/fields/version refused, safe paths, no arbitrary shell or expressions.
2. **Small native operations** implement genuine new musical or methodological mechanisms in readable C++ through Spec Kit. Register stable versioned IDs and independent tests. Do not force a novel scientific algorithm through configuration or reintroduce Python step emulation. Prefer direct functions for internal generation/analysis; retain real CLI, independent oracle and kill/recovery process boundaries. Baseline and candidate use the same operation interface.

Illustrative shape, not existing CLI/schema or a spend grant:

```json
{
  "schema_version": 1,
  "id": "scoped-context-dev",
  "question": "Does neighboring context improve the requested edit?",
  "brief_set": "development-v1",
  "seeds": [101, 307, 719],
  "design": {"unit": "brief", "pairing": "brief_seed"},
  "arms": [
    {"id": "B", "operation": "regenerate_basic", "version": 1},
    {"id": "C", "operation": "regenerate_contextual", "version": 1}
  ],
  "checks": ["smf", "locks", "scope", "requested_edit_success"],
  "analysis": {"primary": "requested_edit_success", "method": "paired_binary"},
  "outputs": {"midi": true, "blind_packet": true},
  "requested_mode": "offline_development",
  "requested_budget_usd": 0
}
```

Actual independent authorization policy is separate from definition: mode, approved study ID/version, caller/operator scope, provider/model, cost cap and time window, environment, signed-off protocol and input access. A data file cannot grant itself a paid call or raise a limit. No real transport unless explicitly authorized; dev/mock/replay/dry must have verified zero transport; local Qwen requires its distinct explicitly enabled local-model mode, not an implicit fallback. Treat local Qwen explicit local-model mode with bounded loopback and no silent cloud fallback; offline mode zero outbound. Keep credentials out of definition/manifests/CLI/logs. Prospective version pin is temporary study-specific, not permanent Markdown path locks. Old definitions either supported by explicit schema migration or exact historical release reproduction; do not promise all old experiments run unmodified on future releases.

### 5.2 Execution and safety

Validate definition and input rights, plan attempt IDs and pairing, confirm mode/authorization/environment, reserve worst-case cost before each permitted call, execute native operation, independently validate actual MIDI and intent/scope when applicable, write artifact atomically, verify SHA-256, close attempt with actual outcome/cost, report independent statistics and optional anonymous listening packet, record promotion decision. All planned/attempted/failed/refused/skipped/invalid/cancelled/uncertain retained; no selective rerun or replacement with favorable seed. Retry linked, not independent N. Uncertain charge remains reserved until confirmed, never automatic resend; no implicit provider switch. Explicit per-request timeout, whole-operation/campaign timeout, cancellation, concurrency lane and budgets; no fixed 900 s for everything or compile-time owner shares after RC1. Review 300/600 s request vs output cap actual measurements, no unlimited timeout or bigger cap without approval. Separate exact money arithmetic and owner-only configuration from input parameters. Preserve existing key-ring/one-machine lane until measured authorized redesign. Never use false no-send probe.

Minimal persistent records: existing versioned definition and brief/recipe refs; attempt (ID,parent,unit,arm,seed,build/model/version,status,cost known/uncertain,reason); artifact (actual path/size/hash/type, optional canonical note digest, rights/access); evaluation (method version, value/status, denominator/applicability); optional blind review (anonymous participant/session/item/order, actual response incl ties/neither), promotion (recipe/use case/version,evidence,decision/limits). Reuse actual mg_evidence manifests, journal and index.csv where compatible, not nine new schemas. Explicit missing output, no empty MIDI pretending success. Atomic save, resume checks, safe paths, bounded data and redacted logs. Independent reader and actual-note checks on music output; lock/scope applicable only to scoped task; technical negative controls and no output recorded as designed, not fake pass. Statistics through independent oracles for applicable methods, paired brief-level reporting. Store real MIDI, plan/project and optional legal preview in approved ignored/private output, hash index. Blind filenames/key outside listener folder; no AI human response.

### 5.3 Preserve vs retire current tooling

| Component at reviewed main | Disposition |
|---|---|
| run.cpp / runall.cpp | Retain command/attempt/resume functionality, simplify entry runner and unnecessary child launch. |
| run_state.cpp / journal.cpp | Keep durable append, atomic result, restart/torn-record and provenance checks; direct typed state, no Python Context emulation. |
| runner_checks.cpp, freeze-env | Keep authorization, actual runtime/build/version validation and named mismatches; replace path/Markdown/script/interpreter coupling after X06; pin only relevant current study fields. |
| mg_evidence_poll / proc.cpp | Preserve real kill/restart, bounded process/timeout/cancel where needed, no needless subprocess per internal step. |
| MG-752 op new-experiment | Reuse concept as tiny typed scaffold, default offline, no executable prose. |
| experiments.cpp | Replace Markdown regex registration and old script-tree hash with schema validation; reuse safe generic file/hash logic only. |
| pyfmt.cpp / pyvalue.cpp / run_steps.cpp | Retire emulation and step interpreter after consumers mapped; direct native functions. |
| 42 entries/e*.cpp, 9 entry support units | Census actual active consumers; keep only useful behavior reused by dev corpus/next study. No port quota; retire entry-only implementations and shared emulation when unused. |
| Old Python drivers, packed fixtures, equivalence suites | Hybrid retirement after actual historical proof/reader migration/research approval; keep meaningful invariant/mutation via small native fixture, preserve real boundaries, historical Git references not active duplications. |
| stats/theory oracles | Keep independent executable/authoring, methods needed by actual consumers and required parity; retire unused methods only after evidence and scope review. |
| real_validation / operator safety | Reuse safe consent, no-send, cost and wire logging semantics through narrow common boundary; no forced Qt/network link in kit. |
| mg_paper / mg_lab | Only actual citation/source check and useful dev tooling; no parallel runner, renderer or manuscript framework. |
| tests/r6, tests/r7, tests/evidence | Move retained cases by behavior; consolidate shared setup, preserve negative coverage and genuine process tests; remove obsolete tests only after named disposition and proof. |

### 5.4 Kit implementation slices (planning IDs, no new MG allocation)

| Slice | Entry | Deliverable and acceptance |
|---|---|---|
| KIT-01 typed inputs/scaffold | F07–10 refactored seam | Strict schema, short valid data-only comparison, malformed/unknown/mode refusal, no doc reads, scaffold never dispatches. |
| KIT-02 execution/safety | F39 early guard | Native operation registry and paired plan, transport spy, separate deadlines/concurrency/budget, explicit local/offline/paid policy, negative authorization and uncertain-send tests. |
| KIT-03 provenance/recovery | F08, KIT-02 | Existing manifest/journal reuse, actual atomic MIDI/index, retry parent, kill/restart, tamper/missing/duplicate and no phantom success. |
| KIT-04 independent verification/statistics | F11/F13/F14 as applicable, F33/F34 usable methods | Independent file/lock/intent checks, negative metadata/scope faults, exact paired report with all-attempt denominator, separate oracle boundary. |
| KIT-05 comparison/listening packet | KIT-03/04, F20 | Actual paired complete MIDI and optional lawful render, neutral label/key, ties/neither/not evaluated, no fabricated response. |
| KIT-06 release/promotion | F19 interface, F27 measurement | Same dev set/seed/version comparisons, actual regression and decision record, corpus drift, new definition timing and no unrelated build, no universal score. |

Foundation KIT-01–03 after refactor and safety seam, before major musical behavior work. KIT-04–06 progressively during musical slices and finalize before stabilization. F31 retire obsolete entries only after kit consumer and parity verification. No new schema framework merely to reach six features; split/group as actual contract requires. Gate tests small offline/native/mock, explicit large campaign preset/target only on demand. Acceptance proves a second ordinary comparison added through data alone, a genuinely new native operation through narrow interface, no unauthorized transport, crash/resume and paired independent result; measure creation/validated MIDI and build/gate impact before/after.

### 5.5 Release improvement rule

- Every relevant code change: small affected correctness checks; actual paired musical regression for changed generation, no compulsory owner session or full corpus per commit.
- Significant generator/recipe change: paired actual MIDI against prior qualified version on representative versioned development briefs, independent checks and diagnosis; no selection of winning seeds.
- Every release candidate: prespecified representative development corpus vs previous qualified release using same applicable brief versions/seed policy, actual host qualification; owner one blind listening session on manageable prespecified sample, consenting volunteers only if available. If owner unavailable record not evaluated, don't invent pass; narrow promotion claim or defer affected release decision. Report changed corpus separately.
- Promote/demote per role/task from actual evidence and limitations, record why and next hypothesis from failures. Keep experimental options and user choices. No single score optimization, no compulsory generator count.
- Separate prospective study milestones: fresh withheld set not used for tuning, independent protocol and authorization. No new paid call merely because release cycle runs.

Track seven musical areas in §3.1, choose the smallest falsifiable question, fair baseline and candidate, run local first, actual artifact, independent diagnostics, real audition/producer task if feasible, decide. Example bass/drum accent coordination compares identical brief/seed and allowed notes with and without coordination; assess actual accent relationship, constraints, keep/edit preference and complexity/latency, not an automatic quality win. Failure can justify simpler baseline. A real research result is useful even if negative.


## 6. Consolidated engineering contract ledger

Allocate actual Spec Kit features by coherent behavior and actual gap, not planning count. All 270 original AC IDs are preserved in the compact case index below. The original full fixture/procedure/evidence wording is reachable in 30d0e0b96146; this index is the active scope and intentionally avoids duplicating common evidence rules. Aliases preserve all historical traceability; proposed case is not measured pass. Additional cases required by new design are named in §5 and F14/F39. Independent ratification, exact versioned fixture, expected/actual, negative controls, actual command/operator, candidate SHA, reviewer, failures and limitations required for every executed case. Human tasks labeled manual; operator conduct in runbook. If an old case concerns retired subject, record actual approved disposition rather than fake pass.

### R8F01 — Authority, ledger IDs and integration hygiene

**Phase:** 0. **Entry:** X06 and owner-approved transition. **Owner/reviewer:** PM, ledger engineer, independent QA.

Verify MG-769 original T015–T023, actual status and successor. Amend authority/constitution/role rules, allocate four-digit IDs safely, preserve status semantics and concurrent allocation. Reconcile main by normal merge, separate resources and tokens, authorized macOS cherry-picks only. Runbook §2.3 governs isolation, token priority and resets.

**Exit:** Original pass evidence, ledger roundtrip and MG-999→1000 boundary, stale write refusal, branch ancestry and exact scope review. No automatic main integration.

### R8F02 — Reachable specification history and safe deletion

**Phase:** 0. **Entry:** 01. **Owner/reviewer:** Ledger engineer, Git reviewer, PM.

Inventory all specs and readers (~1143 folders/~10637 files previously reported, remeasure). Migrate operational readers to structured ledger, verify cited exact SHA/path/digest and reachable ancestry in independent full clone; shallow normal build without history. Feature spec commit and cleanup commit preserved by normal merge. Verify every eligible deletion before applying, no recursive blind delete.

**Exit:** Negative squash/dangling ref, missing metadata blocks affected deletion, shallow build without fetch, staged deletion map and no specs on merge candidate. No extra archive.

### R8F03 — Governance retirement

**Phase:** 2A. **Entry:** 01,02 reader precursor,05,07. **Owner/reviewer:** Governance engineer and QA.

Classify every check by protected invariant, keep meaningful safety/oracle/coverage/test honesty; migrate doc-dependent critical checks to typed data. Retire purely obsolete path/text/hash police after actual disposition. Use existing native checks and CTest, not new cache system. Keep selection conservative.

**Exit:** Before/after assertion and negative mutation map; unknown dependencies full fallback; stale/unknown changes not masked. Remove obsolete exemptions only after verification.

### R8F05 — Whole-repo census

**Phase:** 1. **Entry:** 01. **Owner/reviewer:** Architecture and QA.

Measure first-party source/test LOC and bytes, ratio, target/TU counts, registration/case/assertion counts, fixtures/vendor/generated separately. Map include/link/run dependency, dynamic doc reads, regex risk, duplicate helpers, fan-in/churn, coverage/mutants, process and IO hotspots. Bounded root scan no restricted sibling/holdout.

**Exit:** Pinned method, classifications and unknowns, actual dependency trace and independently reviewed baseline. No optimizing a cosmetic count.

### R8F06 — Engineering and musical baseline

**Phase:** 1. **Entry:** 05. **Owner/reviewer:** Build QA, research, owner/operator.

Record exact build and same-host timings per §4.2, independent coverage/mutations, offline/replay and actual MIDI/DAW issues. RC1 eligible outputs and MIDI-for-Ableton actual authorized artifacts if retrieved; latter plan now located at main 36d8461e5850, actual output still unverified. Baseline no new paid calls, representative briefs from real gaps.

**Exit:** Raw comparable timing samples, actual MIDI/hash and negative cases, real host/owner evidence or not evaluated, cost distribution with uncertain charges. Do not tune on holdout.

### R8F07 — Canonical resources and docs-independent execution

**Phase:** 2A. **Entry:** 05,02. **Owner/reviewer:** Architecture/resource engineer.

Inventory all machine readers including dynamic. Move tokens/icons, grammar, prompts, definitions/schema and required Ableton host control surface out of docs; update install and callers. F46 owns typed definition loader. Preserve bytes for mechanical relocation. Test installed path outside checkout and docs absence.

**Exit:** Independent resource digests/expected semantics, path/invalid schema refusal, actual native configure/build/test/dry/mock/replay without docs at final F41. No hidden prose copies.

### R8F08 — Small shared utilities and explicit errors

**Phase:** 2A. **Entry:** 05,07 seam. **Owner/reviewer:** Core and independent oracle reviewer.

Consolidate genuinely identical JSON/path/hash/atomic write/process/status helpers using reliable existing implementation. Explicit types, ownership, units, bounded errors, deterministic ordering; independent oracles not linked to critical product logic/constants. Retain actual process boundaries where subject.

**Exit:** Published hash goldens, JSON precision, atomic failure/recovery, timeout/oversize tests, planted oracle contamination. Remove duplicates only after caller map.

### R8F09 — Capability layout and beginner-readable C++

**Phase:** 2A. **Entry:** 05,08. **Owner/reviewer:** Architecture and subsystem owners.

Organize active source/tests by subsystem, remove round names, split by cohesion/coupling/churn/build impact, delete dead code only after static/dynamic/external caller audit. Small clear functions and comments explaining musical intent. Mechanical parity, stable public IDs and explicit migrations.

**Exit:** Independent beginner walkthrough and before/after outputs, include/link graph, measured build change, compatibility tests; no line quota.

### R8F10 — Bounded parsers and privacy

**Phase:** 2A. **Entry:** 05,08,09. **Owner/reviewer:** Parser/security and QA.

Audit regex sites and input limits, replace opaque patterns with explicit scans/typed schema where simpler. Long-input privacy W15 on MSVC, Unicode/escaped paths/secrets, bounded safe withholding. Keep justified bounded regex with review. Registration parsing replaced by F46.

**Exit:** Hand positives/negatives, long adversarial timing/leak tests, malformed resource refusal, no unredacted fallback.

### R8F11 — Independent SMF contract and producer export pack

**Phase:** 2B/2C. **Entry:** 07,08,06. **Owner/reviewer:** MIDI/export engineer and independent QA.

Implement independent byte/event reader and hand goldens per §3.2, overlap/lifecycle/timing/channel/control contract. Audit existing stems and extend common origin, naming, clip boundaries, maps, atomic safe bundle and reproducibility. Format1 default multitrack, explicit SMF0 fallback, actual host test F22.

**Exit:** No unexplained note loss/hang/desync; exact independent events, malformed and overflow negative, per-track/clip alignment, actual files. Human import task AC06 legacy F12 executed in F22/F41, not simulated.

### R8F13 — Actual-note intent and actionable inspector

**Phase:** 2C. **Entry:** 11,06,09. **Owner/reviewer:** Music-domain/analysis/Studio and independent theory QA.

Extend existing brief_adherence and diagnostics, no duplicate metric framework. Validate actual notes/role/form/map against explicit constraints, label ambiguous/default/not applicable. Small actionable hard vs advisory inspector, location and optional minimal repair preview/undo through F14. Intentional chromaticism/silence not error.

**Exit:** Metadata traps and independent positive/error fixtures, actual event location, safe locked repair refusal and undo. No universal score.

### R8F14 — Scoped regeneration, locks and transactional safety

**Phase:** 2C. **Entry:** 11,13 seam. **Owner/reviewer:** Workspace/composer and QA.

Start existing regenerateRegion and callers. Reproduce same-pitch collision with retained locked/crossing notes, end clipping, potential partial multi-track mutation on later generator failure. Define half-open scope/crossing policy, atomic candidate proposal, stable base revision, no accepted mutation until explicit accept. Correct defects in common B/C baseline; separately approved behavior changes. Imported owned source and factual diff.

**Exit:** Independent exact protected events/ids, planted one-tick outside change, overlap/crossing and stale candidate refusal, failed second track leaves accepted state unchanged, reject/undo restores revision.

### R8F15 — Context-aware regional regeneration

**Phase:** 2C. **Entry:** 14,13,46 foundation. **Owner/reviewer:** Music-domain and research.

Read minimal neighboring phrase/motif, harmony and other role onsets, preserve identical locks and resource policy as B. Use current generator family, no elaborate search. Define boundary and empty-context/conflict behavior. Compare basic vs contextual fairly through kit, actual MIDI, no assumption C wins.

**Exit:** Hard locks equal both arms, independent predeclared boundary/required change checks, all outcomes and actual blinded feedback if available. Retain simpler B if no value.

### R8F16 — Motif identity and phrase development

**Phase:** 2C. **Entry:** 14,13,15 as needed. **Owner/reviewer:** Music theory/composition and QA.

Audit MGL THEME/patch existing transformations; explicit source events and permitted relation, transpose/rhythm/answer/augmentation/sequence where useful and supported. Preserve source and scope, range and phrase constraints; actual event relationship not labels. No new DSL or Musical DNA visualization.

**Exit:** Hand interval/tick fixtures, crossing/constraint refusal, paired actual variation and listening scope. User can reject.

### R8F17 — Loop-to-song and coordinated arrangement

**Phase:** 2C. **Entry:** 14,16,13. **Owner/reviewer:** Arrangement and producer reviewer.

Reuse existing form/roles, section-specific development, intentional density/energy contrast, transition fill/pickup, harmony/rhythm relationships, protect source motif. Support explicit meter and rests, long form/cancel. Compare repeat-only/current/approved coordinated recipe with kit.

**Exit:** Actual full MIDI, independent timeline and required roles, no truncation/lock change, distinct section behavior only if requested; listen full or predeclared excerpt.

### R8F18 — Groove, articulation and expressive role interaction

**Phase:** 2C. **Entry:** 13,16,17. **Owner/reviewer:** Rhythm and independent music QA.

Reuse humanize/expression, explicit grid vs offset, bounded deterministic swing/accents/duration/velocity and role coordination, odd meter. More space/energy/tighter controls tied to actual changes, no random global jitter. Keep straight fallback.

**Exit:** Independent tick/velocity and accent fixtures, same-channel overlap safety, no negative/overflow or locked edit; actual paired MIDI/feedback.

### R8F19 — Curated recipe/strategy lifecycle

**Phase:** 2C/5. **Entry:** 06,13,17,18 interface,46 evidence for promotion. **Owner/reviewer:** Catalog and research.

Inventory stable IDs and callers. Use existing registry and genre profiles, versioned recipe use case/roles/form/range/constraints/evidence/limits. Remove quotas; preserve experimental access and compatible saved projects. Promote/demote after actual paired evidence, no blanket retirement.

**Exit:** Stable ID and version migration, role-specific evidence and actual MIDI, no unsupported quality claims; retirement needs dependency/equivalence or approved behavior change.

### R8F20 — Audition, alternatives and offline inspiration

**Phase:** 2C. **Entry:** 14,17,19 interface. **Owner/reviewer:** Studio and human QA.

Reuse existing Create/Review/transport. Simple offline brief to playable result, distinct alternatives common origin, actual event differences, reject all, undo, cancel. Explicit optional AI consent/fallback. Measure generation/render/interaction independently.

**Exit:** No outbound calls offline, duplicate handling, aligned preview/no stuck notes, accepted state intact, actual latency/feedback. No second playback engine.

### R8F22 — Real DAW handoff and late file drag feasibility

**Phase:** 2C/6B. **Entry:** 11,20; preliminary F41 for drag. **Owner/reviewer:** DAW operator and platform QA.

Actual Ableton Live Windows and REAPER versions/OS. Import whole SMF1 and stems, common origin, tempo/meter, roles, known edit and reimport, independent canonical diff. Standard file export. Late simple OS file drag feasibility after preliminary product qualification, lifetime/cancel/fallback, before final stabilization. Other DAWs unverified, no purchases or plugin.

**Exit:** Actual host artifacts and limitations, no claimed unsupported host, no silent loss/shift. Defer drag if fragile. Human task, not automatic pass.

### R8F23 — Progressive controls, accessibility and producer tasks

**Phase:** 2C/6A. **Entry:** 20,13,22 early. **Owner/reviewer:** Studio UX and independent QA.

Audit existing workspaces and shortcuts, reduce redundant steps, preserve professional controls. First song/import lock/arrange/repair/export task paths, keyboard focus/accessibility names/layout/cancel/recovery. Plain-language controls only if understandable note effect. Real owner/volunteers, no paid participants.

**Exit:** Actual task completion/time/friction/retained music, distinguish automated vs assistive-tech/manual, no invented participants or CSI/success quota. Keep usable fallback.

### R8F24 — Test taxonomy, consolidation and minimal fixtures

**Phase:** 3. **Entry:** 05,09,11,14,02. **Owner/reviewer:** QA and independent research.

Move r6/r7 tests by capability, map stable assertions/expected provenance/coverage/mutations. Parameterize shared setup with individual cases. Retire obsolete RC1 suites under hybrid, shrink retained packed fixtures to native hand cases, verify named Git ref/manifests and mutation groups. Repack already done. Preserve real fault/process boundaries.

**Exit:** Before/after critical assertion/mutation/coverage map, no count target, per-case failures, original refs reachable and no stale consumer. Research approves retirement. No green-by-removal.

### R8F27 — Build graph, CI, test tiers and feedback performance

**Phase:** 4 early/late. **Entry:** 05,06,07,09,24; F35 for final closure. **Owner/reviewer:** Build/platform and QA.

Implement §4 four workflows, targeted fail closed, separate explicit campaign target/preset; no new selection cache engine. Profile graph and CMake/include/link/IO, remove redundant work safely, shared warning flags independent oracles W03, macOS timeout W05 if relevant, Linux runtime info W10, preserve observer path fix. Native closure after F35, measure same-host timing, token wait/cache hit, actual kit productivity and creative latency. Existing tokens remain.

**Exit:** Exact gate membership and mapped assertions, clean/warm timings, target 2x feedback and proposed 25% full gate reduction reviewed, misses disclosed. Critical tests retained, no unsafe FP or fake platform success.

### R8F31 — Hybrid experiment disposition and selective native behavior migration

**Phase:** 2B/5. **Entry:** 02,03 reader seam,46 foundation,33/34 as needed. **Owner/reviewer:** Research/evidence and QA.

Inventory 42 actual registered IDs; retain only behavior consumed by new corpus or study. Preserve attempt lineage, artifact hash, E08 kill/restart, E17/E43 call config/program, E42 pair fields, W17 version checks, E51/E52 oracle consumers. Retire others with ID, exact last reachable commit/manifest/build/artifact refs and one-line reason, verify actual historical access and reader migration, research approves. Unchanged methods verify parity; changed methods explicit redesign. Historical E31 B=C, E39 raw-table, E44/E59 differences and all original entry findings preserved in Git; no live redo mandate.

**Exit:** Complete 42-entry disposition map, retained invariant/mutation map, actual artifact/build availability or explicit limitation, no false equivalence or rerun paid calls. Remove entry-specific code only after approved closure.

### R8F33 — Independent native statistics oracle

**Phase:** 5 early usable subset. **Entry:** 08,46 schema seam. **Owner/reviewer:** Independent oracle author and research.

Separate executable, no product headers/links/constants including portable_math.h; no translation of stats.py/product analysis. Implement methods needed by retained consumers/new protocol plus required MG-721 D/S/P/golden parity. Independent exact enumeration, sorted Walsh, separate Holm/BH and eigen method where required; bootstrap exported-index exact and separately seeded Monte Carlo predeclared tolerance. Unused methods explicitly retire with reference. Research reviews before code and parity/mutation before removal.

**Exit:** R1–R7 and C42: exact discrete/decision, same-machine bit where required, cross-runtime <=4 ULP or relative 1e-12 where applicable, BCa exact/1e-12; no widened tolerances. Hand/published goldens both pass; planted contamination and wrong product value detected.

### R8F34 — Independent native theory oracle

**Phase:** 5 early usable subset. **Entry:** 08,13 seam. **Owner/reviewer:** Independent theory author and research.

Separate executable, independently sourced tables and algorithms. May port independently authored theory_reference.py without reading src/theory. Retain needed voice-leading, key/cadence/spacing/parallel/hidden/crossing/tendency definitions and parity fixtures; E51/E52 native boundary. Retire unused methods only after consumer review. Ambiguous/atonal not false certainty.

**Exit:** Committed theory manifest/goldens, independent positive/negative and mutation, no shared critical constants, exact/tolerance contract; review before retirement.

### R8F35 — Native Python closure and retirement

**Phase:** 5. **Entry:** 31,33,34,46,early 27,36. **Owner/reviewer:** Engineering/research/QA.

Per-script census active native vs approved exception vs retired. MG-965 T007–009/T013/T018 actual status. Convert required residual harness/e81–87/e90–97/planted_e93 cases only if active, hand expected values, no blind port. Paper v1 native stats only if active, historical differences explicit. Remove Python-style wrappers/scripts and old exemption/CI/env coupling once no consumers. Only Spec Kit/required Ableton exceptions.

**Exit:** Independent parity/retirement evidence, planted active Python/stale exemption, docs/interpreter absent native path. No old reference removal before proof.

### R8F36 — Minimal native offline citation/source checks

**Phase:** 5. **Entry:** 08,31,33. **Owner/reviewer:** Research utilities.

Keep only useful citation/source check for two remaining research docs; reuse actual structured source refs and existing stats/table output if consumed, no manuscript framework. Census citations/build_sources/integrate/reread, X1–X8, cookbook/params/songs, ep-pilot/p1; retire unused one-offs with refs. Active necessary behavior folded into kit or existing workspace export, not port quota.

**Exit:** Offline checks valid/missing refs and privacy, deterministic needed output, actual caller disposition. No automatic publication, no network dependency.

### R8F38 — Optional isolated native research network utility

**Phase:** 6B late. **Entry:** 36, preliminary F41, explicit opt-in. **Owner/reviewer:** Network/security and research.

Only active useful literature lookups; approved OpenAlex/Crossref/arXiv endpoints, Semantic Scholar remains blocked unless separately approved. Bounded HTTPS, exact host/redirect revalidation, caps/timeouts, redacted logs, mock/no-send, lawful download limits. Optional target separate from offline core and kit, no new archive.

**Exit:** Zero network default, planted unauthorized host/redirect/key leak/oversize, isolated build, no paid calls unless authorized. Defer if no real use.

### R8F39 — Consent, no-send, budgets and privacy

**Phase:** 2B early/6 final. **Entry:** 10,08,46 interfaces staged. **Owner/reviewer:** Security/provider and independent QA.

Fix reported fullsong dry-run send after X06; transport spy. Separate execution/auth from input definition, owner-only data caps, exact cost reserve and uncertain journal, no silent retry/provider switch. Distinguish cumulative share cap from per-attempt incremental allowance; regression-test newly documented cumulative-cap confusion. Distinct request/operation deadline and concurrency lane, audit actual limits and W07 album-bible 4096 truncation and 8192 tokens/300–600s issue. Redact wire logs; preserve no real spend during test.

**Exit:** Mock zero paid transport, insufficient/concurrent cap refusal, uncertain no resend, explicit consent, truncation and long redaction. No live cap change, no secret exposure.

### R8F40 — Reliability, recovery, security and portability

**Phase:** 6. **Entry:** 09,14,22,24,27,35,39. **Owner/reviewer:** Platform and independent QA.

RAII, bounded inputs, cancellation/timeouts, process cleanup, atomic workspace/artifact saves, stale revision/concurrency, disk full/path traversal/symlinks, kill/restart, malformed MIDI/MGL. Supported sanitizer ASan/UBSan/TSan, actual platform and dependency/license review, beginner walkthrough.

**Exit:** No unresolved critical security/integrity, actual sanitizer/host scope and limitations, preserve fault/process tests.

### R8F41 — Product qualification, stabilization and integration readiness

**Phase:** 6A/6B/7. **Entry:** Product slices,24/27/31–40/46 as applicable,43 for final readiness only. **Owner/reviewer:** QA, PM, research, actual owner/operator.

Preliminary qualification of five capabilities and real DAW tasks, actual rights-reviewed starter MIDI, owner blind session. Late optional drag/network work, then final engineering stabilization on exact candidate per §8; docs only after. After F43 verify actual final diff/ancestry, gate, scope and owner decision. One checklist, no duplicate release gates.

**Exit:** §8 exact candidate checklist, all predecessor evidence, explicit unsupported scopes and missing human/host results, no automatic merge. Reopen affected stabilization after source change.

### R8F43 — Final documentation content and count/link acceptance

**Phase:** 7. **Entry:** F41 engineering stabilization,02,03. **Owner/reviewer:** Documentation and independent editorial QA.

Plain Markdown only, roughly 12–14 total, max39 union. Canonical user journey/recipe/reference/engineering/governance/outline/manuscript and legal content. Rewrite and prune old docs, no archive or Sphinx. All tracked docs tree plus ordinary active docs anywhere, no active specs on merge candidate; actual config exceptions only. Test real examples, links and optional historical citation audit separately. Prune this temporary plan when absorbed and approved.

**Exit:** Count exact list, planted 40th and disguised prose fails, verified source refs/actual commands, no docs read by native paths, privacy RC1 internal, final F41 readiness.

### R8F46 — Reusable native experiment kit and release improvement

**Phase:** 2B/2C/5. **Entry:** 07–10,39 early,11/13/14/33/34 as applicable. **Owner/reviewer:** Research tooling, music domain, independent QA.

Implement §5 KIT-01–06 over existing mg_evidence; absorb F29/F30/F32/F37, no duplicate runners/schema. Typed definitions over named native operations, explicit no-send/auth, provenance/recovery, independent checks and paired statistics, blind MIDI packets and recipe decisions. Early foundation after refactor, finalize as music slices mature. Separate research build/extended preset, all-attempt evidence and versioned dev corpus.

**Exit:** Data-only new comparison no code/rebuild, new native operation when necessary, strict schema, actual MIDI/index, no-send/timeout/resume negatives, independent paired output, actual blind packet/decision, measure new-experiment effort and build/gate.

### 6.1 Legacy contract aliases

- F04 → F01
- F12 → F11
- F21 → F13
- F25 → F24
- F26 → F27
- F28 → F27
- F29 → F46
- F30 → F46
- F32 → F46
- F37 → F46
- F42 → F41
- F44 → F43
- F45 → F41

F46 owns typed definitions, execution, provenance and continuous lab; F31 owns one-time retirement. F27 owns measured performance; F24 owns fixture/test mapping. No duplicate allocation for aliases.

### 6.2 Compact acceptance case index

#### F01 acceptance references

- **R8F01-AC01 — Old ledger roundtrip.** fixture copy with existing pass/blocked/pending entries and amended feature; load, serialize, and compare semantic values. Expect all statuses, IDs, evidence and predecessor edges preserved. Negative: unknown state or dangling edge fails with ID. Evidence: canonical JSON digest, independent diff and migration version.
- **R8F01-AC02 — ID boundary.** fixture IDs MG-998, MG-999 and valid MG-1000; allocate next ID from independent expected fixture. Expect next ID unique and numeric sorting correct. Negative: duplicate/overflow/nondecimal/malformed ID refused. Evidence: allocator log and planted duplicate test.
- **R8F01-AC03 — MG-769 pass.** fixture missing one T015–T023 item or freeze-env evidence; evaluate eligible pass with original contract, then add successor. Expect only fully evidenced original pass can be recorded and successor distinct. Negative: incomplete original remains pending/blocked and fake pass refused. Evidence: checklist and evidence path/commit verification.
- **R8F01-AC04 — Owner authority.** fixture dated rules conflicting with earlier freeze policy; evaluate scope before and after X06. Expect live RC1 remains governed until actual closeout, new policy applies only thereafter. Negative: unknown D08 mapping and unapproved I–R not invented. Evidence: decision matrix and independent PM sign-off.
- **R8F01-AC05 — Concurrency.** two worktrees propose allocation from same prior ledger hash; try second update after first lands. Expect second detects stale ledger and reconciles before ID allocation. Negative: no duplicate ID or loss of unrelated record. Evidence: diff, retry reason and merged ledger test.
- **R8F01-AC06 — Status accounting.** fixtures for passed historical, superseded and blocked features; generate evidence report. Expect distinguish original pass, successor status and retirement reason. Negative: do not report obsolete work as newly passed. Evidence: report snapshot and expected statuses.
- **R8F04-AC01 — Ref drift.** main moved since pinned planning snapshot; compare branches and merge ordinary history. Expect all main changes preserved, only intended differences. Negative: conflict requires semantic review not ours/theirs blanket. Evidence: parents and comparison.
- **R8F04-AC02 — Build isolation.** Runbook: §2.3 isolation runbook. two feature agents use same code on separate worktrees; configure native presets with distinct outputs and temp. Expect no shared binaries/cache/credentials. Negative: wrong shared path is refused or blocked by PM. Evidence: resource map and path trace.
- **R8F04-AC03 — Old macOS branch.** Candidate authorized cherry-pick list and ordinary Git ancestry from the existing platform branch; do not merge restricted branch history or inspect material outside authorized scope; Compare the proposed changes and verify chosen eligible commits, existing cherry-picks, and the candidate ancestry without merging the old branch wholesale. Expect Only approved fixes enter the clean target branch; restricted history does not become an ancestor; eligible unpicked changes and unresolved work are explicitly reported. Negative: A disposable ancestry fixture containing an unauthorized ancestor or unexpected unpicked change is rejected or flagged for PM review; no remote deletion. Evidence: Exact base/candidate SHA, ancestry comparison, authorized cherry-pick map, actual review and applicable license-policy result.
- **R8F04-AC04 — Build token.** Runbook: §2.3 token/runbook. simulate operator retaining exclusive resource; PM requests engineering build. Expect defer build or choose authorized independent resource. Negative: never stop/slow active job by surprise. Evidence: allocation log.
- **R8F04-AC05 — Merge review.** feature branch includes unexpected unrelated file; compare against allowed paths. Expect block integration and reconcile. Negative: no force push or deletion. Evidence: diff and reviewer record.
- **R8F04-AC06 — Context reset.** Runbook: §2.3 reset/runbook. new agent reads exact branch status and ledger from Git; recover eligible task from evidence not chat memory. Expect stale predecessor remains pending. Negative: unknown dirty changes stop work. Evidence: handoff checklist and actual SHA.

#### F02 acceptance references

- **R8F02-AC01 — Citation mapping.** fixture with historical spec, plan, tasks and amendment on an ordinary ancestor; resolve exact SHA/path and digest. Expect all expected source records retrievable. Negative: wrong SHA/path/mismatched digest refuses with feature ID. Evidence: independent full clone and tree inspection.
- **R8F02-AC02 — Squash negative control.** temporary test repo where spec exists only on a feature branch and squash merge omits ancestry; delete disposable branch ref then validate citation reachability. Expect unreachable reference detected before real deletion. Negative: do not claim object presence alone guarantees ancestry. Evidence: git merge-base/ancestor output in test log.
- **R8F02-AC03 — Shallow clone.** disposable shallow checkout lacking old spec commit; configure/build/native tests and ordinary ledger queries. Expect no history fetch or spec read necessary. Negative: explicit historical audit reports unavailable object rather than silent pass. Evidence: trace file accesses and network disabled.
- **R8F02-AC04 — Feature lifecycle.** new test feature with full Spec Kit artifacts committed then removed from active tree; normal merge into disposable integration. Expect ledger citation resolves, specs absent, feature evidence retained. Negative: branch deleted only in disposable test, no loss of reachable ancestor. Evidence: tree/ancestry and count proof.
- **R8F02-AC05 — Missing metadata.** fixture with stale old path only and no cited commit; run pre-deletion audit. Expect block migration for that feature and show remedial item. Negative: never replace missing path with guessed SHA or mark pass. Evidence: negative report with exact ID.
- **R8F02-AC06 — Physical deletion.** staged path list after readers migrated; dry-run compare Git diff, then approved delete on isolated feature. Expect only eligible spec files removed, no production/config/tool files touched. Negative: unknown classification blocks. Evidence: staged path list, clean build with docs absent and optional evidence audit.

#### F03 acceptance references

- **R8F03-AC01 — Obsolete path.** fixture old RC1 Markdown file removed after closeout; run native policy. Expect no failure solely from removed historical path. Negative: critical product invariant still separately checked. Evidence: disposition row and native test.
- **R8F03-AC02 — Critical check migration.** fixture contains actual invalid machine resource formerly caught by doc hash; mutate structured resource field. Expect new check fails with field-specific reason. Negative: valid editorial rename does not fail. Evidence: old/new assertion map and mutant log.
- **R8F03-AC03 — Unknown change.** add new build/resource dependency not represented in cache; request targeted check set. Expect fall back to full required gate or explicit refusal. Negative: do not claim all checks covered. Evidence: selection trace.
- **R8F03-AC04 — Cache invalidation.** fixture changed content with unchanged filename/time, rename/deletion/config version; recompute dependency digest and run affected checks. Expect correct set refreshed. Negative: stale cache never masks failure. Evidence: cache hit/miss logs and expected set.
- **R8F03-AC05 — Oracle isolation.** Shared execution with R8F33-AC01; retain distinct assertion: refuse independent target contamination; negative: shared utility not allowed if critical algorithm/constant. Evidence: negative compile/configure result.
- **R8F03-AC06 — Test honesty.** fixture runner returns zero before assertions execute or prints misleading OK; run validator. Expect detect no assertions or missing last check. Negative: no retries-as-pass. Evidence: per-case results and retained failure record.

#### F05 acceptance references

- **R8F05-AC01 — LOC classification.** small controlled C++ source/test/generated/vendor fixtures with comments and blanks; run counting rule. Expect physical/nonblank/noncomment counts independently hand verified. Negative: unknown path category flagged. Evidence: fixture and count report.
- **R8F05-AC02 — Test denominator.** CTest fixture with parameterized tests and multiple assertions; enumerate registrations, cases and assertions separately. Expect no claim of one test per assertion. Negative: duplicate label detected. Evidence: catalog report.
- **R8F05-AC03 — Dynamic docs read.** fixture program reads path formed at runtime from project root; trace actual invocation. Expect edge detected even if string absent from grep. Negative: do not infer no reads from static search alone. Evidence: trace and source mapping.
- **R8F05-AC04 — Regex census.** include bounded simple pattern and complex path/Unicode redaction; classify by purpose and worst-case risk. Expect retained regex justified, dangerous long input prioritized. Negative: no blanket delete quota. Evidence: pattern record and representative timings.
- **R8F05-AC05 — Restricted paths.** test scan rooted in allowed checkout with external sibling symlink; run bounded inventory. Expect never recurse parent or follow forbidden symlink. Negative: record inaccessible path without peeking. Evidence: scope log.
- **R8F05-AC06 — Dependency graph.** change high-fan-in header and runtime resource in controlled fixture; derive affected targets/cases. Expect compare full graph and observed rebuild. Negative: unknown edges conservatively select full gate. Evidence: graph snapshot and rebuild log.

#### F06 acceptance references

- **R8F06-AC01 — Repeatable baseline.** same build/brief/seed offline on permitted development input; generate twice and compare bytes and canonical events. Expect expected same-build determinism, record mismatches. Negative: different version not claimed equal. Evidence: hashes and independent parser.
- **R8F06-AC02 — Timing hygiene.** representative edit and build with fixed preset/jobs/cache; collect clean and warm separate samples. Expect medians and observed variability with raw timings. Negative: no mix of different hardware or competing build. Evidence: sample manifest.
- **R8F06-AC03 — Coverage denominator.** move-free baseline of critical code paths and mutation groups; run coverage/negative cases. Expect map critical branches and planted faults. Negative: unexecuted or skipped explicitly counted. Evidence: coverage and mutant report.
- **R8F06-AC04 — Musical baseline.** paired example with actual requested tempo/harmony and output; inspect notes independent of plan metadata and audition if available. Expect record objective deviations and listener scope. Negative: no generic quality score. Evidence: MIDI, diagnostic record and anonymized feedback.
- **R8F06-AC05 — DAW baseline.** available host import and export of current sample; record actual version, method and note/timing differences. Expect unavailable host unverified, unsupported metadata noted. Negative: no fabricated host run. Evidence: actual operator checklist and exported artifact.
- **R8F06-AC06 — Cost baseline.** read authorized RC1 spend and attempt summaries after closeout; estimate per-attempt and per-success distribution with retries. Expect no new transport or access restricted holdout. Negative: missing charge treated uncertain. Evidence: source refs and assumptions.

#### F07 acceptance references

- **R8F07-AC01 — Design tokens/icons.** compare old embedded bytes and resource-driven build on same source; generate palette/icon tests and UI smoke. Expect identical design assets for mechanical move. Negative: missing resource fails with clear configure/runtime error. Evidence: digest and actual UI fixture.
- **R8F07-AC02 — Grammar.** existing MGL sample with theme/harmony/patch; compile before/after grammar relocation. Expect canonical plan and note events equal. Negative: malformed grammar/version rejected. Evidence: goldens and parser result.
- **R8F07-AC03 — Prompts.** mock provider request using same approved role prompt; compare actual structured prompt payload before/after move. Expect identical for mechanical change and secrets absent. Negative: missing prompt fails explicitly, no fallback to arbitrary prose. Evidence: redacted payload digest.
- **R8F07-AC04 — Runtime docs absence.** Shared execution with R8F42-AC02; retain distinct assertion: all required paths work without docs reads; negative: planted doc dependency caught. Evidence: trace + command results.
- **R8F07-AC05 — Install resources.** install in path with spaces/unicode, no source checkout; open offline generation and export. Expect canonical assets resolved relative to installation. Negative: no access to checkout parent or unknown cwd. Evidence: installed tree manifest.
- **R8F07-AC06 — Malformed resource.** wrong schema version, duplicate stable ID or traversal path; load. Expect bounded refusal with location, no partial registration. Negative: valid resource still works. Evidence: negative fixtures and error evidence.

#### F08 acceptance references

- **R8F08-AC01 — JSON precision.** fixture int boundary, fractional numeric value, duplicate key, malformed UTF-8; parse/serialize canonical schema. Expect exact accepted types, clear error on invalid. Negative: no silent truncation or partial object. Evidence: hand expected serialized records.
- **R8F08-AC02 — Atomic write.** existing project plus simulated disk-full/permission failure during replacement; attempt save. Expect old file remains intact or documented atomic recovery. Negative: no partial accepted state. Evidence: fault-injection record and hash.
- **R8F08-AC03 — Hash.** known published SHA-256 vectors and large streamed file; compare helper output. Expect exact independent vector match. Negative: read failure not empty-file digest. Evidence: golden and error report.
- **R8F08-AC04 — Process result.** child exits nonzero, timeout, malformed output, huge stderr; invoke bounded runner. Expect typed status distinguishes exit, timeout, parse and resource cap. Negative: no swallowed error or unbounded allocation. Evidence: process logs sanitized.
- **R8F08-AC05 — Deterministic ordering.** unordered input map with equivalent keys; serialize repeatedly. Expect stable canonical order and version. Negative: do not reorder semantically ordered events. Evidence: exact comparison.
- **R8F08-AC06 — Oracle contamination.** Shared execution with R8F33-AC01; retain distinct assertion: reject contamination; negative: generic harmless support only if permitted R1. Evidence: planted failure.

#### F09 acceptance references

- **R8F09-AC01 — Mechanical move.** known MGL compile/sample and project save/export before and after path change; compare canonical outputs and public command behavior. Expect no unintended difference. Negative: missing include/link caught. Evidence: exact gate and hash.
- **R8F09-AC02 — Dead-code proof.** candidate unused wrapper with dynamic registration and external API search; inspect call graph/export/config/runtime. Expect delete only if no required caller or successor present. Negative: unresolved caller blocks. Evidence: search results and tests.
- **R8F09-AC03 — File cohesion.** large implementation with parsing and export responsibilities; split into clear units. Expect review call flow, include graph and build timing. Negative: avoid cyclic includes or increased unnecessary template cost. Evidence: before/after graph and measured timing.
- **R8F09-AC04 — Round names.** active source path/target/comment with historical r6 label; rename by capability and map stable ID. Expect all consumers/CI updated, historical ledger remains readable. Negative: do not change old evidence paths in Git. Evidence: name inventory and tests.
- **R8F09-AC05 — Beginner walkthrough.** reviewer not original author traces scoped generation error; locate validation, lock check, candidate and commit. Expect can explain units and failure without undocumented knowledge. Negative: fix hidden state/overabstracted code. Evidence: review notes in ledger evidence.
- **R8F09-AC06 — External compatibility.** legacy .mgproj/MGL/CLI/MCP identifier; load and execute unchanged public contract. Expect stable behavior or explicit version migration. Negative: no unannounced breaking rename. Evidence: compatibility fixture.

#### F10 acceptance references

- **R8F10-AC01 — Simple IDs.** MG-999, MG-1000 and E02 plus invalid prefix/sign/Unicode digit; parse explicit ASCII grammar where contract requires. Expect correct stable IDs and clear errors. Negative: no regex overmatch. Evidence: hand expected table.
- **R8F10-AC02 — Long redaction.** synthetic 1 MB+ text with planted fake credential at beginning/middle/end; run bounded redaction and measure on MSVC. Expect no secret survives and time/memory bounded by approved limit. Negative: limit refusal with safe placeholder not raw output. Evidence: sanitized timing and leakage checks.
- **R8F10-AC03 — Unicode.** paths and mixed Unicode, escaped JSON key/value, confusable separators; run existing and candidate privacy cases. Expect preserve intended safe output and redact sensitive variants. Negative: ambiguous form safely withheld. Evidence: independent expected fixtures.
- **R8F10-AC04 — Malformed registration.** typed manifest with bad ID/duplicate/missing fields; load. Expect field-level refusal before execution. Negative: no fallback parse of old Markdown or partial registry. Evidence: negative test.
- **R8F10-AC05 — Boundary scanner.** tokens at start/end/adjacent punctuation and repeated delimiters; validate complete token not substring. Expect accepted cases match intended grammar. Negative: adversarial repeated input no pathological backtracking. Evidence: profile and golden cases.
- **R8F10-AC06 — Retained regex.** pattern genuinely simpler with length-bound input; review example, complexity and negative tests. Expect justified bounded pattern accepted. Negative: unbounded unreviewed pattern flagged. Evidence: regex inventory disposition.

#### F11 acceptance references

- **R8F11-AC01 — Header/chunks.** hand-built format 1 with tempo track and two note tracks; parse independently and compare expected events/track count. Expect correct header, lengths, PPQ and EOT. Negative: truncated/oversize chunk refused before allocation. Evidence: byte fixture and oracle report.
- **R8F11-AC02 — Velocity zero.** note-on vel>0 followed by note-on vel0 at expected tick; decode note lifecycle. Expect one note exact duration. Negative: missing off/stuck note reported or refused per policy. Evidence: golden event list.
- **R8F11-AC03 — Same-pitch overlap.** two overlapping identical pitch/channel notes with distinct starts and offs; apply documented pairing/export rule. Expect no silent disappearance, deterministic representation or explicit warning. Negative: unmatched off and ambiguous conversion tested. Evidence: before/after note list and policy.
- **R8F11-AC04 — Tempo/meter.** multi-track piece with tempo changes and 7/8 to 4/4 transition; parse map and reconstruct ticks. Expect common timebase and expected boundaries. Negative: wrong metadata alone doesn't pass. Evidence: hand calculated positions.
- **R8F11-AC05 — Malformed VLQ.** long continuation, overflow, negative conceptual delta, running status after meta where disallowed; parse. Expect bounded refusal with offset/status. Negative: no crash or excessive memory. Evidence: fuzz/negative record.
- **R8F11-AC06 — Channel/control.** percussion role channel policy, melodic programs, sustain/pitch bend fixture; export/import. Expect events preserved under declared support, unsupported events explicit. Negative: no accidental program change or cross-track desync. Evidence: canonical compare.
- **R8F12-AC01 — Aligned tracks.** four-track arrangement with initial silence on one track and varying lengths; export whole song and per-track pack. Expect absolute ticks and common start preserved, names/roles mapped. Negative: no strip-leading-silence drift. Evidence: independent parser comparison.
- **R8F12-AC02 — Section clip.** 8-bar selected region with pickup and sustain crossing boundary; export per documented trim/carry policy. Expect correct loop length, explicit tail/pickup handling, no stuck note. Negative: invalid range refused. Evidence: golden boundary events.
- **R8F12-AC03 — Tempo map.** song with multiple tempo/metre changes; export pack. Expect whole and relevant per-track files consistent with policy. Negative: unsupported host metadata documented not silently asserted. Evidence: oracle and host checklist.
- **R8F12-AC04 — File safety.** target directory with collisions, reserved names, Unicode and permission failure; export with explicit choice. Expect safe names and no overwrite without consent, clear partial/atomic result. Negative: path traversal refused. Evidence: filesystem fault evidence.
- **R8F12-AC05 — Reproducibility.** same project/build/seed repeated export with canonical options; compare symbolic and byte contract. Expect identical where guaranteed, timestamp/manifest policy explicit. Negative: don't confuse preview WAV variation with MIDI identity. Evidence: hash record.
- **R8F12-AC06 — User task.** Manual/human task where applicable. Shared execution with R8F23-AC01; retain distinct assertion: report task time, confusion and unsupported behavior; negative: no fake human feedback. Evidence: actual exported files and observed checklist.

#### F13 acceptance references

- **R8F13-AC01 — Key metadata trap.** plan says D minor while generated notes deliberately fit unrelated material; inspect actual notes and confidence. Expect metadata alone does not satisfy constraint. Negative: modal ambiguity reported not false certainty. Evidence: independent note fixture.
- **R8F13-AC02 — Tempo/meter trap.** metadata says 128/4/4 but event map differs; validate realized map and bar timing. Expect detect actual mismatch. Negative: default/inferred tempo labelled. Evidence: expected tick table.
- **R8F13-AC03 — Role/register.** requested bass range and percussion role with out-of-range planted notes; validate scoped notes. Expect location-specific failure for explicit hard range. Negative: style suggestion remains advisory. Evidence: independent expected notes.
- **R8F13-AC04 — Form.** brief requires sections and lengths, track events extend or gap unexpectedly; compare actual arrangement and explicit boundary policy. Expect detect truncation/extra bars. Negative: intentional intro silence permitted if specified. Evidence: form timeline.
- **R8F13-AC05 — Ambiguous request.** brief with mood term only and no key; interpret defaults and diagnostics. Expect no fabricated explicit requirement, ask/choose documented default. Negative: unsupported command clear. Evidence: request/plan/result trace.
- **R8F13-AC06 — Intentional chromaticism.** licensed/synthetic jazz passing notes against key; apply style-conditioned rule. Expect do not mark every out-of-key note invalid. Negative: hard note bounds still enforced. Evidence: paired positive/negative fixtures.
- **R8F21-AC01 — Hanging note.** Synthetic missing note-off; Inspect. Expect Location and hard issue identified. Negative: Repair not silently saved. Evidence: Golden.
- **R8F21-AC02 — Intentional silence.** Breakdown role explicitly empty; Inspect. Expect No false required-track error. Negative: Plant missing required role elsewhere. Evidence: Positive/negative.
- **R8F21-AC03 — Register clash.** Crowded roles in a defined context; Inspect. Expect Measured overlap as advisory. Negative: No universal dissonance assertion. Evidence: Note ranges.
- **R8F21-AC04 — Locked repair.** Issue inside protected scope; Request repair. Expect Refuse or ask scope change; original exact. Negative: Planted outside edit caught. Evidence: Hash.
- **R8F21-AC05 — Undo.** Shared execution with R8F14-AC04; retain distinct assertion: Exact old revision restored; negative: Stale proposal rejected. Evidence: Diff.
- **R8F21-AC06 — Metadata trap.** Shared execution with R8F13-AC01; retain distinct assertion: Actual evidence and ambiguity; negative: No metadata-only pass. Evidence: Independent fixture.

#### F14 acceptance references

- **R8F14-AC01 — Lock outside.** synthetic four-track 16-bar project, selected lead bars 5–8, melody/chord locks; generate candidate and accept. Expect events outside scope and all locks exact, changes only allowed region. Negative: planted one-tick outside change rejected. Evidence: independent event diff.
- **R8F14-AC02 — Crossing note.** note begins before selection and ends within/after; regen region under defined policy. Expect protected span retained or explicit refused, no silent truncation. Negative: overlap pairing independent. Evidence: golden boundary events.
- **R8F14-AC03 — Stale revision.** create proposal at revision A then user edits project B; attempt accept A. Expect reject stale proposal with rebase/regenerate path, B intact. Negative: no silent overwrite. Evidence: workspace hashes.
- **R8F14-AC04 — Reject and undo.** Accepted workspace at revision A with protected events and at least two valid unaccepted candidate proposals based on A; Audition multiple proposals, reject all and independently verify the accepted state; then generate or reopen a valid candidate, explicitly accept it and undo the revision. Expect Audition and rejection do not modify the accepted revision; undo restores exact prior canonical events and project state under the declared revision policy. Negative: Cancel or simulated crash during preview/save must not create an accepted partial edit; stale candidate or outside-scope mutation is rejected. Evidence: Before/after and restored revision lineage, canonical event hashes, actual fault/recovery status and independent diff.
- **R8F14-AC05 — Determinism.** repeat same seed/scope/base revision/version; compare proposals. Expect same candidate contract deterministic, unrelated locked role unaffected. Negative: different seed not guaranteed better. Evidence: hashes and diversity diagnostic.
- **R8F14-AC06 — Imported idea.** owned synthetic MIDI imported with hook and explicit lock; generate bass/drums in scope. Expect original hook unchanged, new tracks align and playable. Negative: unlicensed/private input not exported to study. Evidence: actual MIDI and provenance.

#### F15 acceptance references

- **R8F15-AC01 — Harmonic join.** region before dominant-to-tonic cadence with neighboring locked chords; basic vs context-aware regen on same brief/seed. Expect both preserve locks, context diagnostic assesses prepared/resolved transition. Negative: no assumption context wins. Evidence: paired MIDI, hand expected boundary.
- **R8F15-AC02 — Rhythm join.** region enters after syncopated pickup and leads to fixed accent; regenerate within scope. Expect measure onset/accent relationship and boundary timing, listen paired. Negative: intentional contrast allowed. Evidence: paired event records.
- **R8F15-AC03 — Motif continuity.** fixed hook before/after region; context supplies motif identity/rhythm. Expect candidate variation preserves chosen relation while changing authorized notes. Negative: do not claim match solely by metadata. Evidence: independent motif check.
- **R8F15-AC04 — Empty context.** selection at song start/end or no neighbor; generate with declared fallback. Expect no out-of-range read or fabricated motif, result marked context unavailable. Negative: same hard lock policy. Evidence: negative cases.
- **R8F15-AC05 — Constraint conflict.** locked adjacent harmony incompatible with requested hard register/motif; attempt context-aware candidate. Expect refusal/limited feasible alternative without rewriting locks. Negative: no silent relaxation. Evidence: typed error and workspace hash.
- **R8F15-AC06 — Fair comparison.** same brief/seed/allowed region/instrument rendering and resources across basic/context arms; run paired local development experiment. Expect all outcomes incl failures recorded, metrics defined before inspection. Negative: no selection of best seeds or claim of population preference. Evidence: manifest and anonymous listening pair.

#### F16 acceptance references

- **R8F16-AC01 — Literal hook.** Four-bar fixed hook with interval/rhythm pattern; Create transposed answer in unlocked phrase. Expect Original exact; answer interval relationship, duration and range as specified. Negative: Out-of-range transpose explicitly refused or permitted alternative. Evidence: Hand note pairs and MIDI.
- **R8F16-AC02 — Rhythmic variation.** Fixed contour and known tick grid; Vary rhythm in selected phrase. Expect Duration sum and permitted rhythm relations, protected material exact. Negative: Overrun or negative duration detected. Evidence: Worked tick table.
- **R8F16-AC03 — Phrase ending.** Repeated motif with requested alternate final two beats; Generate variation. Expect First portion retained and landing condition evaluated from notes. Negative: Wrong cadence planted; intentional ambiguity advisory. Evidence: Paired boundary diagnostics.
- **R8F16-AC04 — Imported motif.** Synthetic owned MIDI with multiple voices; Select one phrase and generate accompaniment. Expect Selected hook exact, new roles aligned. Negative: Ambiguous selection clarified, private input not disclosed. Evidence: Project and MIDI diff.
- **R8F16-AC05 — Constraint conflict.** Shared execution with R8F15-AC05; retain distinct assertion: Typed refusal without truncation or unlock; negative: Cancel leaves workspace intact. Evidence: Revision hash.
- **R8F16-AC06 — Audition.** Manual/human task where applicable. Same source, repetition vs variation with fixed render; Blind owner/volunteer comparison. Expect Ties/neither recorded; scope limited to actual listeners. Negative: No promotion from motif metric alone. Evidence: Anonymous pairs and ratings.

#### F17 acceptance references

- **R8F17-AC01 — Eight-bar source.** Locked hook and 64-bar requested arrangement; Generate intro/build/chorus/break/final. Expect Exact total bars, protected material and role presence; structure actual. Negative: Repeat-only or truncated version diagnosed. Evidence: Full MIDI and timeline.
- **R8F17-AC02 — Odd meter.** 3/4 or 7/8 source with compatible form; Extend sections. Expect Correct tick boundaries and pickup policy. Negative: Unsupported meter conversion refused. Evidence: Independent tick map.
- **R8F17-AC03 — Role dropout.** Drums intentionally absent in breakdown; Generate actual arrangement. Expect Silence and re-entry exactly where intended. Negative: Missing required drums elsewhere flagged. Evidence: Per-section role list.
- **R8F17-AC04 — Transition.** Fixed adjacent harmony and contrasting sections; Add fill/pickup locally. Expect Timing and lock invariants; deliberate contrast allowed. Negative: Plant outside-scope note. Evidence: Event diff and audition.
- **R8F17-AC05 — Long form.** Representative 3–5 minute piece; Generate/export and cancel separate attempt. Expect Finite resource use, complete notes, deterministic version. Negative: No accepted partial on timeout. Evidence: MIDI and timings.
- **R8F17-AC06 — Baseline.** Repeat-only, existing and proposed arrangement same brief; Compare structure and audition. Expect All attempts and uncertainty; no assumption candidate wins. Negative: No best-seed selection. Evidence: Paired full pieces.

#### F18 acceptance references

- **R8F18-AC01 — Swing.** Known PPQ with eighth-note pairs and specified swing; Apply deterministic offset. Expect Expected offsets and downbeats, no negative ticks. Negative: Wrong beat conversion fails. Evidence: Hand tick table.
- **R8F18-AC02 — Accent relationship.** Kick and bass shared accents plus complementary offbeats; Generate variations. Expect Actual intended relationship; not identical rhythms by default. Negative: Displaced accent diagnosed. Evidence: Paired MIDI.
- **R8F18-AC03 — Dynamics.** Phrase with locked lead and editable accompaniment; Apply velocity curve. Expect Valid velocities and meaningful contour; lead exact. Negative: Zero note-on velocity misuse detected. Evidence: Event diff.
- **R8F18-AC04 — Articulation.** Repeated pitch with staccato/legato request; Transform durations. Expect Positive duration and documented overlap policy. Negative: Hanging note or boundary drift fails. Evidence: Oracle result.
- **R8F18-AC05 — Energy/space.** Same region/seed, two explicit controls; Generate alternatives. Expect Observable role-specific density/dynamics differences. Negative: No silent tempo or protected edit. Evidence: Diff and audition.
- **R8F18-AC06 — Odd grouping.** 7/8 2+2+3 accents; Apply groove. Expect Grouping and loop duration correct. Negative: No implicit 4/4 conversion. Evidence: Rhythm fixture.

#### F19 acceptance references

- **R8F19-AC01 — Stable ID.** Legacy project referencing experimental strategy; Load after curation. Expect Same compatible ID or explicit migration. Negative: Unknown ID refused; no hidden replacement. Evidence: Compatibility fixture.
- **R8F19-AC02 — Role specificity.** Minimal techno bass and melodic task; Evaluate intended roles. Expect Promotion scoped to use case. Negative: No universal score. Evidence: Evidence table.
- **R8F19-AC03 — Recipe.** Existing engines with role/range/tempo constraints; Validate and generate. Expect Actual compatible roles and form. Negative: Invalid pairing refused. Evidence: Manifest/MIDI.
- **R8F19-AC04 — Evidence grade.** Technical-only passed candidate; Review label. Expect No claim of listening validation. Negative: Stale evidence prevents unsupported promotion. Evidence: Decision record.
- **R8F19-AC05 — Retirement.** Suspected duplicate with external caller; Audit and compare. Expect Retain until safe migration approved. Negative: No deletion to meet count. Evidence: Caller and regression map.
- **R8F19-AC06 — Version change.** Modified rhythmic recipe; Compare paired old/new output. Expect Intentional version difference and limitations. Negative: Weak evidence demotes candidate. Evidence: MIDI and review.

#### F20 acceptance references

- **R8F20-AC01 — First offline song.** Manual/human task where applicable. Clean install no key or network; Compose and audition short sketch. Expect Actual playable MIDI, no network. Negative: Transport spy detects call. Evidence: Task log.
- **R8F20-AC02 — Diversity.** Multiple seeds/variants of same brief; Compare canonical events. Expect Duplicates collapsed or marked. Negative: Metadata-only differences not counted. Evidence: Event report.
- **R8F20-AC03 — Aligned audition.** Manual/human task where applicable. Two variants at same selected bar; Switch and stop preview. Expect Common origin and no stuck note. Negative: Cancel clears preview. Evidence: Transport test.
- **R8F20-AC04 — Reject all.** Shared execution with R8F14-AC04; retain distinct assertion: Accepted song exact; negative: Crash during preview recovers. Evidence: Hashes.
- **R8F20-AC05 — AI refusal.** Unavailable provider or denied consent; Explicit offline choice. Expect Reason shown, no silent provider retry. Negative: Mock verifies zero transport. Evidence: UI state.
- **R8F20-AC06 — Latency.** Same host representative sketch; Time generation/render/preview separately. Expect Actual timings and responsiveness. Negative: No duplicate/corrupt result for speed. Evidence: MIDI and samples.

#### F22 acceptance references

- **R8F22-AC01 — Whole song.** Manual/human task where applicable. Named SMF1 with tempo changes; Import, play, export/reimport. Expect Required events and timing preserved within stated host policy. Negative: Unverified host not run. Evidence: Operator checklist/files.
- **R8F22-AC02 — Aligned tracks.** Manual/human task where applicable. Shared execution with R8F12-AC01; retain distinct assertion: Alignment correct; workaround explicit; negative: Shifted track detected. Evidence: Tick map.
- **R8F22-AC03 — Tempo/meter.** Manual/human task where applicable. Odd meter and tempo change; Import using documented method. Expect Actual map behavior recorded. Negative: Unsupported marker explicit. Evidence: Host version.
- **R8F22-AC04 — Edit.** Manual/human task where applicable. One intentional host note edit; Export and compare. Expect Only expected edit/normalization. Negative: Unexplained loss blocks support. Evidence: Roundtrip.
- **R8F22-AC05 — File drag.** Manual/human task where applicable. Safe temporary .mid filename; Drop/cancel if feasible. Expect Lifetime, cleanup and fallback correct. Negative: Unsupported host deferred. Evidence: Manual result.
- **R8F22-AC06 — Support claims.** Passed, failed and unavailable host entries; Review guide. Expect Only tested support claimed. Negative: Unverified marketing wording rejected. Evidence: Review.

#### F23 acceptance references

- **R8F23-AC01 — First task.** Manual/human task where applicable. No account/project; Offline compose→audition→export. Expect Actual time/completion and friction. Negative: No simulated participant. Evidence: MIDI and log.
- **R8F23-AC02 — Develop idea.** Manual/human task where applicable. Owned synthetic hook; Import, lock, accompany, accept, undo. Expect Hook exact and clear scope. Negative: Stale revision handled. Evidence: Task evidence.
- **R8F23-AC03 — Keyboard.** Manual/human task where applicable. Core tasks keyboard only; Check focus and accessible names. Expect All mandatory controls reachable. Negative: Focus loss tested. Evidence: Manual/automated.
- **R8F23-AC04 — Layout.** Manual/human task where applicable. Small window and platform fonts; Switch modes/panels. Expect No critical inaccessible control. Negative: Assistive tech unverified if absent. Evidence: Layout.
- **R8F23-AC05 — Recovery.** Invalid brief or export failure; Recover. Expect Cause/action clear, project intact. Negative: No hidden resend. Evidence: Fault test.
- **R8F23-AC06 — Plain controls.** Manual/human task where applicable. Approved more-space control; Compare selected actual notes. Expect Understandable effect and no lock change. Negative: Ambiguity disclosed. Evidence: Pair and feedback.

#### F24 acceptance references

- **R8F24-AC01 — Taxonomy.** Mixed core/r6/r7 cases; Classify and map. Expect Every critical behavior successor. Negative: Unmapped blocks removal. Evidence: Catalog.
- **R8F24-AC02 — Parameterization.** Equivalent setup, distinct inputs; Combine. Expect Exact case failures and expected counts. Negative: One planted case fails. Evidence: Per-case output.
- **R8F24-AC03 — Isolation.** Crash/recovery test; Retain separate process. Expect Fault contained and cleanup verified. Negative: No shared state leak. Evidence: Fault log.
- **R8F24-AC04 — Move.** Rename capability path; Build/test affected. Expect Consumers updated and mutant caught. Negative: Stale resource fails. Evidence: Gate.
- **R8F24-AC05 — Coverage.** Mapped before/after critical code; Measure branch/mutation. Expect No critical regression. Negative: Denominator change disclosed. Evidence: Reports.
- **R8F24-AC06 — Honesty.** Shared execution with R8F03-AC06; retain distinct assertion: Failure not silent green; negative: Retry not pass. Evidence: Negative.
- **R8F25-AC01 — Historical source.** Existing named commit and manifest; Verify reachability/hash. Expect Exact source accessible. Negative: Missing blocks deletion. Evidence: Git proof.
- **R8F25-AC02 — Minimal.** Large capture with one protected behavior; Build small case. Expect Hand expected assertion retained. Negative: Planted mutant fails. Evidence: Map.
- **R8F25-AC03 — Failure.** Crash/timeout/not_estimable old case; Simulate controlled fault. Expect Status and cleanup correct. Negative: No accidental success. Evidence: Fault.
- **R8F25-AC04 — Mutation.** All groups of entry; Run replacement cases. Expect Every required group retained. Negative: Missing group blocks prune. Evidence: Report.
- **R8F25-AC05 — Cost.** Same preset packed extraction/native builder; Measure time/disk. Expect Actual savings disclosed. Negative: No skipped test comparison. Evidence: Samples.
- **R8F25-AC06 — Prune.** Approved mapped fixture; Delete active duplicate and run affected/full. Expect No stale caller, old reference resolves. Negative: Planted stale path caught. Evidence: Trace.

#### F27 acceptance references

- **R8F26-AC01 — Leaf change.** Known mapped source; Select affected tier. Expect Correct cases executed. Negative: Missed edge caught. Evidence: Selection/full compare.
- **R8F26-AC02 — Unknown resource.** Shared execution with R8F03-AC03; retain distinct assertion: Full fallback/refusal; negative: No empty green. Evidence: Trace.
- **R8F26-AC03 — Rename/delete.** Shared execution with R8F03-AC04; retain distinct assertion: Correct affected set; negative: Stale result fails. Evidence: Cache.
- **R8F26-AC04 — Batch.** Shared execution with R8F24-AC02; retain distinct assertion: Per-case status and aggregate failure; negative: Early skip flagged. Evidence: Logs.
- **R8F26-AC05 — Full gate.** Unrelated critical mutant; Full verification. Expect Detected despite targeted pass. Negative: No retry masking. Evidence: Gate.
- **R8F26-AC06 — Extended.** Unavailable sanitizer; Record scope. Expect Not run and follow-up. Negative: No invented coverage. Evidence: Platform log.
- **R8F27-AC01 — Core only.** Qt disabled and docs/Python absent; Configure/build/native check. Expect Core/evidence usable, observer target path valid. Negative: Different binary dirs tested. Evidence: Build log.
- **R8F27-AC02 — Oracle warnings.** Independent target warning fixture; Compile. Expect Warnings enforced without product link. Negative: Planted link rejected. Evidence: Compiler log.
- **R8F27-AC03 — Incremental.** Shared execution with R8F28-AC02; retain distinct assertion: Correct graph and timing; negative: Stale target detected. Evidence: Graph.
- **R8F27-AC04 — Mac runtime.** Slow manifest if available; Profile. Expect Actual bottleneck fixed or disclosed. Negative: No timeout-only pass. Evidence: Samples.
- **R8F27-AC05 — Linux.** New glibc fixture; Report runtime/pin info. Expect Clear informational distinction. Negative: No obsolete RC1 veto. Evidence: Log.
- **R8F27-AC06 — FP.** Compiler flag change; Compare notes and stats. Expect Declared deterministic/tolerance behavior. Negative: Unsafe flag mutant caught. Evidence: Oracle.
- **R8F28-AC01 — Clean/warm.** Shared execution with R8F06-AC02; retain distinct assertion: Comparable raw samples; negative: Different host/load excluded. Evidence: Manifest.
- **R8F28-AC02 — Edit loop.** Leaf cpp/header; Measure rebuild/test. Expect Correct dependencies. Negative: Stale speed caught. Evidence: Log.
- **R8F28-AC03 — Full gate.** Same required assertions; Measure. Expect Actual improvement and preserved checks. Negative: Missing case invalidates comparison. Evidence: Map.
- **R8F28-AC04 — Sketch.** Offline 8-bar brief; Time generation/render. Expect Real playable output and responsive UI. Negative: Cancel safe. Evidence: MIDI.
- **R8F28-AC05 — Variant/export.** Same scope/project; Compare timing. Expect No corrupted/duplicate result. Negative: Independent validation. Evidence: Artifacts.
- **R8F28-AC06 — Tradeoff.** Warm improves, memory worsens; Review both. Expect Explicit decision. Negative: No averaged concealment. Evidence: Report.

#### F31 acceptance references

- **R8F31-AC01 — Family coverage.** All 42 current registered IDs; Map to native family or disposition. Expect Each ID has purpose, successor and approval. Negative: Missing entry blocks retirement. Evidence: Crosswalk.
- **R8F31-AC02 — Step loops.** E06/E17/E29 representative synthetic failure; Execute native driver. Expect Steps and failed iteration retained. Negative: No skipped attempt. Evidence: Attempt record.
- **R8F31-AC03 — Call provenance.** E17/E43 recorded config/program mismatch; Analyze. Expect Refuse mismatch, mutation caught. Negative: Wrong config not accepted. Evidence: Independent case.
- **R8F31-AC04 — Pair fields.** E42 missing or mismatched pair IDs; Validate. Expect Named refusal with exact field. Negative: No silently unpaired inference. Evidence: Negative.
- **R8F31-AC05 — By construction.** E31 B=C fixture; Apply reviewed estimand. Expect Ordinary row vs not_estimable per approved rule. Negative: No retrospective result edit. Evidence: Research decision.
- **R8F31-AC06 — Recovery.** E08 synthetic kill during run; Restart. Expect Actual child/attempt state and no duplicate send. Negative: No partial accepted result. Evidence: Process evidence.

#### F33 acceptance references

- **R8F33-AC01 — Independence.** Planted product include or link; Configure/build guard. Expect Reject, separate authorship documented. Negative: No portable_math.h. Evidence: Negative build.
- **R8F33-AC02 — Paired exact.** Small hand-worked paired sample with ties/zero; Compute Wilcoxon/sign and estimates. Expect Exact expected discrete decision and values. Negative: Plant wrong tie handling. Evidence: Goldens.
- **R8F33-AC03 — Proportions.** Zero/all successes and small contingency tables; Compute intervals/exact tests. Expect Independently expected boundaries. Negative: Invalid n/count refused. Evidence: Goldens.
- **R8F33-AC04 — Adjustments.** Unsorted p-values with ties; Holm/BH. Expect Correct monotonic adjusted values and order. Negative: Planted step error. Evidence: Independent table.
- **R8F33-AC05 — Bootstrap.** Fixed resample indices and separately seeded runs; Compare exact quantiles then Monte Carlo. Expect Index check exact per C42, independent tolerance predeclared. Negative: Off-by-one mutant caught even if Monte Carlo agrees. Evidence: Both checks.
- **R8F33-AC06 — Parity.** All MG-721, D/S/P and runtime pin cases; Compare product, old reference, oracle. Expect Declared exact/4 ULP or relative 1e-12 where applicable and decisions exact. Negative: No broadened tolerance. Evidence: Runtime/fixture logs.

#### F34 acceptance references

- **R8F34-AC01 — Key finder.** Hand tonal and ambiguous note sets; Compute independent estimate. Expect Expected result/confidence or ambiguity. Negative: Metadata trap and modal ambiguity. Evidence: Golden.
- **R8F34-AC02 — Voice leading.** Two hand voices moving parallel vs oblique; Classify actual intervals. Expect Expected parallels/hidden/crossing. Negative: Plant wrong interval. Evidence: Note fixture.
- **R8F34-AC03 — Spacing.** Chord roles crossing with wide intervals; Evaluate specified definitions. Expect Correct scoped flag. Negative: Intentional style not blanket error. Evidence: Expected.
- **R8F34-AC04 — Cadence.** Dominant-tonic and deceptive examples; Classify. Expect Versioned class per definition. Negative: Unsupported ambiguous case not invented. Evidence: Golden.
- **R8F34-AC05 — Parity.** Existing committed theory manifests; Compare native and independent Python reference. Expect Expected parity and mutation groups. Negative: No source contamination. Evidence: Logs.
- **R8F34-AC06 — Consumers.** E51/E52 synthetic replay; Call separate executable. Expect Actual output consumed, failure propagated. Negative: Product link denied. Evidence: Boundary test.

#### F35 acceptance references

- **R8F35-AC01 — Census.** Actual tracked and installed scripts/callers; Classify. Expect Every active script native/approved exception or blocked. Negative: Unknown not silently ignored. Evidence: Inventory.
- **R8F35-AC02 — Residual test.** Old test still imported by harness; Port and compare assertions. Expect Caller native and expected independently retained. Negative: No deletion while imported. Evidence: Map.
- **R8F35-AC03 — Paper v1.** Authorized old input and native stats; Compare required active calculation. Expect Differences findings, historical results untouched. Negative: No retrospective rewrite. Evidence: Report.
- **R8F35-AC04 — No-Python.** Shared execution with R8F42-AC02; retain distinct assertion: Works without invoking Python; negative: Planted active .py fails policy. Evidence: Trace.
- **R8F35-AC05 — Exceptions.** Spec Kit config and host-required Ableton script; Verify isolated usage. Expect Allowed only narrow scope. Negative: Stale/new unapproved exemption fails. Evidence: Policy.
- **R8F35-AC06 — Retirement.** Old source deletion candidate; Research/QA review parity and mutations. Expect References reachable, assertions retained. Negative: Unresolved mismatch blocks. Evidence: Signoff.

#### F36 acceptance references

- **R8F36-AC01 — Citation.** Structured source record with valid/missing ref; Check offline. Expect Clear source-specific issue. Negative: No network. Evidence: Report.
- **R8F36-AC02 — Table.** Small hand dataset with null/failure; Render result table. Expect Deterministic values and denominators. Negative: No excluded failure hidden. Evidence: Golden.
- **R8F36-AC03 — Claim mapping.** Claim with evidence and limitation; Check reference. Expect Actual link/version, no unsupported certainty. Negative: Missing source flagged. Evidence: Map.
- **R8F36-AC04 — Active use.** Candidate one-off script; Trace caller and purpose. Expect Port if active, retire if not. Negative: No quota conversion. Evidence: Disposition.
- **R8F36-AC05 — Privacy.** Private result locator and public view; Generate safe summary. Expect No private locator/content exposed improperly. Negative: Planted secret blocked. Evidence: Test.
- **R8F36-AC06 — Stats.** Historical fixture vs native stats; Compare/disclose. Expect No altered historical result. Negative: Method mismatch flagged. Evidence: Review.

#### F38 acceptance references

- **R8F38-AC01 — Offline.** Default command with network disabled; Run. Expect Zero transport. Negative: Planted request detected. Evidence: Spy.
- **R8F38-AC02 — Allowlist.** Approved and blocked host/redirect; Request mock. Expect Only allowed exact host; blocked refused. Negative: No credential leak. Evidence: Transport fixture.
- **R8F38-AC03 — Cap.** Response/cost/request limit fixture; Preflight. Expect Refuse excess before dispatch. Negative: No silent retry. Evidence: Ledger.
- **R8F38-AC04 — Bounds.** Huge/malformed response; Parse. Expect Bounded error. Negative: No unbounded memory. Evidence: Stress.
- **R8F38-AC05 — Secret.** Synthetic bearer key; Log error. Expect Redacted, no URI key. Negative: Planted leak caught. Evidence: Security.
- **R8F38-AC06 — Isolation.** Core build without optional network; Configure/test. Expect Offline unaffected. Negative: No mandatory dependency. Evidence: Build trace.

#### F39 acceptance references

- **R8F39-AC01 — Dry-run.** Synthetic fullsong with transport spy; Run no-send mode. Expect Zero transport attempts and worst-case preflight. Negative: Planted send fails. Evidence: Spy.
- **R8F39-AC02 — Budget.** Remaining cap smaller than worst-case request; Preflight. Expect Refuse before send. Negative: No cap overflow on concurrent reservations. Evidence: Ledger.
- **R8F39-AC03 — Uncertain.** Timeout after possible dispatch; Recover. Expect Uncertain charge and no automatic resend. Negative: Explicit human approval required. Evidence: Mock journal.
- **R8F39-AC04 — Consent.** Cloud denied/local selected; Generate. Expect No cloud fallback; clear reason. Negative: Provider swap refused. Evidence: Trace.
- **R8F39-AC05 — Truncation.** Album-bible max_tokens fixture; Handle. Expect Explicit truncation/failure, cost/repair tracked. Negative: No accepted incomplete plan. Evidence: Mock result.
- **R8F39-AC06 — Leak.** Synthetic token/path in errors; Redact. Expect No secret in log/manifest. Negative: Adversarial long input bounded. Evidence: Security.

#### F40 acceptance references

- **R8F40-AC01 — Crash save.** Kill during workspace write; Restart. Expect Last accepted revision intact/recoverable. Negative: No partial committed state. Evidence: Hash.
- **R8F40-AC02 — Concurrency.** Two proposals same revision; Accept concurrently. Expect One succeeds, stale refused, no data race. Negative: No lost user edit. Evidence: Thread test.
- **R8F40-AC03 — Disk full.** Artifact write fails; Recover. Expect Clear error and old file intact. Negative: No success record. Evidence: Fault.
- **R8F40-AC04 — Path.** Symlink/traversal and Unicode names; Import/export. Expect Allowed root respected. Negative: No parent scan. Evidence: Negative.
- **R8F40-AC05 — Sanitizers.** Representative parser/generator/workspace stress; Run supported sanitizer jobs. Expect Actual reports no critical unresolved issues. Negative: Unavailable explicitly noted. Evidence: CI logs.
- **R8F40-AC06 — Platform.** Exact candidate on declared toolchains; Compare required behavior. Expect Correct platform differences and runtime info. Negative: No cross-host exact claim beyond contract. Evidence: Build/DAW matrix.

#### F41 acceptance references

- **R8F41-AC01 — Quick inspiration.** Manual/human task where applicable. Shared execution with R8F23-AC01; retain distinct assertion: Actual playable MIDI and task completion observed; negative: No hidden paid dependency. Evidence: Task artifacts.
- **R8F41-AC02 — Scoped work.** Manual/human task where applicable. Shared execution with R8F23-AC02; retain distinct assertion: Protected events exact and choice understandable; negative: Planted outside edit fails. Evidence: Diff.
- **R8F41-AC03 — Arrangement.** Manual/human task where applicable. Shared execution with R8F17-AC01; retain distinct assertion: Actual sections/roles and useful output reviewed; negative: Repeat-only/truncation diagnosed. Evidence: Full MIDI.
- **R8F41-AC04 — Inspector.** Manual/human task where applicable. Shared execution with R8F21-AC04; retain distinct assertion: Correct distinction and reversible safe change; negative: No auto correction. Evidence: Before/after.
- **R8F41-AC05 — Preset.** Manual/human task where applicable. Shared execution with R8F19-AC04; retain distinct assertion: Technical validation, actual human evidence level and rights; negative: No unsupported claims. Evidence: Sample manifest.
- **R8F41-AC06 — Readiness.** Manual/human task where applicable. Owner/volunteer tasks and failed/unavailable host cases; Review. Expect Explicit scope, blockers and limitations. Negative: No fabricated population preference. Evidence: Qualification report.
- **R8F42-AC01 — Exact candidate.** Clean pinned checkout; Run full required gate. Expect Actual results tied to same SHA. Negative: Dirty/change invalidates pass. Evidence: Manifest.
- **R8F42-AC02 — No docs/Python.** Disposable candidate without docs/interpreter; Native full paths. Expect No reads or invocations. Negative: Planted dependency fails. Evidence: Trace.
- **R8F42-AC03 — Science.** Independent oracle parity and changed-method cases; Review. Expect All required evidence and intentional differences. Negative: Mismatch blocks retirement. Evidence: Review.
- **R8F42-AC04 — Coverage.** Critical mutation map after moves; Run relevant groups. Expect No critical regression. Negative: Missing group blocks. Evidence: Report.
- **R8F42-AC05 — Product.** Shared execution with R8F22-AC06; retain distinct assertion: Critical MIDI/lock and host cases pass; negative: Unverified scope labelled. Evidence: MIDI/matrix.
- **R8F42-AC06 — Performance.** Shared execution with R8F28-AC06; retain distinct assertion: Targets measured, misses disclosed; negative: No lost checks. Evidence: Timings.
- **R8F45-AC01 — Branch drift.** Shared execution with R8F04-AC01; retain distinct assertion: Reconcile safely and rerun required gate; negative: No force push. Evidence: Git graph.
- **R8F45-AC02 — Spec lineage.** Shared execution with R8F02-AC04; retain distinct assertion: Durable references; negative: Squash dangling case refused. Evidence: Full clone audit.
- **R8F45-AC03 — Gate evidence.** Shared execution with R8F42-AC01; retain distinct assertion: Same candidate or requalify; negative: Stale logs not pass. Evidence: Manifest.
- **R8F45-AC04 — Release scope.** Shared execution with R8F22-AC06; retain distinct assertion: Honest supported claims; negative: No broad quality guarantee. Evidence: Signoffs.
- **R8F45-AC05 — Owner authorization.** Review approved but merge not authorized; Attempt scheduling. Expect No main update. Negative: Explicit owner gate. Evidence: Decision.
- **R8F45-AC06 — Research handoff.** Qualified release and $400 draft; Prepare protocol only. Expect Separate authorization, withheld and budget controls. Negative: No calls/outcomes yet. Evidence: Protocol readiness.

#### F43 acceptance references

- **R8F43-AC01 — First song.** Manual/human task where applicable. Clean supported install; Follow README/user guide. Expect Actual offline MIDI/export task works. Negative: Stale command caught. Evidence: Operator.
- **R8F43-AC02 — Composer.** Manual/human task where applicable. Recipe and scope examples; Reproduce actual MIDI. Expect Claims/constraints match version. Negative: Unverified quality label rejected. Evidence: Artifacts.
- **R8F43-AC03 — Reference.** CLI/MGL/MCP examples; Verify against actual executable/schema. Expect Valid commands and limits. Negative: Invented command fails. Evidence: Results.
- **R8F43-AC04 — Engineering.** Manual/human task where applicable. Contributor follows build/test instructions; Execute supported path. Expect Docs not machine input. Negative: Stale path/flag caught. Evidence: Logs.
- **R8F43-AC05 — Research.** Internal paper and outline handling; Review privacy/claims. Expect Internal-only, new paper rationale separated. Negative: No unauthorized publication. Evidence: Research review.
- **R8F43-AC06 — Consolidation.** Old navigation/steering duplicates; Map useful content then prune. Expect Single canonical instructions and history references. Negative: Missing critical content blocks. Evidence: Map.
- **R8F44-AC01 — Count boundary.** 39 eligible docs then add 40th; Run optional count. Expect 39 passes count, 40 fails. Negative: No docs-tree vs root loophole. Evidence: Exact lists.
- **R8F44-AC02 — Moved prose.** Rename ordinary guide into data folder; Classify. Expect Still counts/unknown fails. Negative: No hidden exemption. Evidence: Negative.
- **R8F44-AC03 — Config exception.** Actual .specify/.claude tool config and disguised guide; Classify. Expect Only approved tool config exempt. Negative: Disguised prose caught. Evidence: Rules.
- **R8F44-AC04 — Links.** Broken local anchor/source commit; Validate. Expect Clear unresolved ref. Negative: No implicit network fetch. Evidence: Report.
- **R8F44-AC05 — Spec absence.** Shared execution with R8F02-AC04; retain distinct assertion: Fails until safe deletion and cited history; negative: No unreachable reference. Evidence: Tree proof.
- **R8F44-AC06 — Native independence.** Shared execution with R8F42-AC02; retain distinct assertion: No change to product inputs; negative: Planted docs read fails. Evidence: Trace.

#### F46 acceptance references

- **R8F29-AC01 — Definition.** Two-arm synthetic study; Validate/plan. Expect Typed deterministic inputs. Negative: Duplicate/missing ID fails. Evidence: Manifest.
- **R8F29-AC02 — Mode.** No mode or real send under mock; Run. Expect Zero transport/refusal. Negative: No hidden path inference. Evidence: Spy.
- **R8F29-AC03 — Environment.** Pinned build/runtime differs; Preflight. Expect not_run/environment_mismatch before call. Negative: Reported-only difference allowed. Evidence: Matrix.
- **R8F29-AC04 — Schema.** Old supported and unknown version; Load. Expect Explicit migration/refusal. Negative: No coercion. Evidence: Golden.
- **R8F29-AC05 — No docs.** Shared execution with R8F42-AC02; retain distinct assertion: No prose read; negative: Planted dependency caught. Evidence: Trace.
- **R8F29-AC06 — Redesign.** Legacy entry changed; Map successor. Expect Differences explicit, old result unchanged. Negative: No false equivalence. Evidence: Research signoff.
- **R8F30-AC01 — Native generation.** Fixed seed synthetic input; Execute direct driver. Expect Required output/status preserved. Negative: Invalid plan fails. Evidence: MIDI/hash.
- **R8F30-AC02 — Loop failure.** Iteration k fails; Run. Expect Prior attempts retained, exact failure. Negative: No fictitious success. Evidence: Ledger.
- **R8F30-AC03 — CLI boundary.** Child timeout/nonzero; Invoke real executable. Expect Correct bounded status/cleanup. Negative: Direct-call substitution disallowed. Evidence: Fault log.
- **R8F30-AC04 — Serialization.** Required JSON result; Compare old/new. Expect Types/fields/order per contract. Negative: Schema difference approved. Evidence: Parity.
- **R8F30-AC05 — Cancel.** Stop during write; Recover. Expect No partial accepted artifact. Negative: Restart records failed attempt. Evidence: Kill test.
- **R8F30-AC06 — Overhead.** Same fixture old/new; Measure. Expect Actual fewer layers/processes if achieved. Negative: No evidence skipped. Evidence: Trace.
- **R8F32-AC01 — Attempt lineage.** Success, failure, retry and skipped fixture; Write and query manifest. Expect Distinct attempt IDs and unit relationships. Negative: Retry not new independent N. Evidence: Index.
- **R8F32-AC02 — Artifact integrity.** MIDI bytes tampered after write; Verify SHA and canonical parse. Expect Mismatch detected. Negative: Missing file explicit. Evidence: Hash check.
- **R8F32-AC03 — Privacy.** Synthetic fake secret and private path; Export sanitized record. Expect No sensitive value in published view. Negative: Raw access restricted. Evidence: Redaction test.
- **R8F32-AC04 — Atomicity.** Crash between artifact and index; Recover. Expect Incomplete status explicit, no accepted phantom. Negative: No overwrite. Evidence: Fault.
- **R8F32-AC05 — Curated collection.** Select useful output from all-attempt set; Create separate approved sample record. Expect Selection label/provenance and rights. Negative: Not unbiased evidence. Evidence: Manifest.
- **R8F32-AC06 — Replay.** Exact recorded plan/build vs unavailable version; Reproduce offline. Expect Declared equality or clear unavailable. Negative: No automatic model call. Evidence: Hashes.
- **R8F37-AC01 — Dev corpus.** Versioned public synthetic briefs; Run local baseline twice. Expect Deterministic artifacts, all attempts, no network. Negative: Unknown brief version fails. Evidence: Manifest/MIDI.
- **R8F37-AC02 — Regression.** Planted melody/groove boundary defect; Compare relevant diagnostics. Expect Independent fault detected. Negative: No automatic aesthetic claim. Evidence: Paired output.
- **R8F37-AC03 — Blind packet.** Two versions matched brief/render; Randomize anonymous labels/key. Expect Key outside listener folder, ties/neither. Negative: No label leakage. Evidence: Packet index.
- **R8F37-AC04 — Promotion.** Candidate with technical and limited owner feedback; Review by task. Expect Evidence level/limitations/version explicit. Negative: No unsupported broad claim. Evidence: Decision.
- **R8F37-AC05 — Drift.** Change dev corpus/version; Compare reports. Expect Separate version and denominator. Negative: No tuning on withheld. Evidence: Change record.
- **R8F37-AC06 — Simplicity.** Old script/tool with inactive purpose; Review actual use. Expect Retire or native replacement justified. Negative: No port-for-port quota. Evidence: Caller map.

New explicit acceptance (not new allocated tests): F14 atomic second-track failure on multi-track regen, retained same-channel/pitch collision and end-boundary note, exact accepted revision; KIT data-only definition no rebuild, novel native operation seam, separate request/campaign deadline, independent authorization denial, local-only mode and bounded comparison; F27 no unrelated compile/link after data-only edit and actual critical-path/kit productivity measurement. F39 owner-only cap config change cannot be authorized by study file. F46 release corpus version drift and unavailable human feedback explicitly reported.


## 7. Development corpus and musical research cases

Development only: 29 candidate briefs (original 26 plus pop, R&B, rock). Preserve all unique musical ideas; use small typed definitions and native fixtures, not one prose file per brief. No mandate to implement all styles or all combinations. Select a compact representative subset initially from RC1 actual findings, then expand by actual use cases. Existing five fixture genres (lo-fi, pop, R&B, rock, trap) and authorized MIDI-for-Ableton outputs, if located, feed F06 baseline; new DEV-27–29 are synthetic suggestions, not claimed outputs or actual fixture content. No old holdout access or new paid spend. Development cases visible to engineers cannot later be presented as fresh withheld evidence. Keep rights and provenance.

**Timing convention:** table BPM is quarter-note unless indicated dotted-quarter; illustrative 480 PPQ, bar ticks = 480 × 4 × numerator/denominator. Source duration = source bars × bar ticks / 480 × 60 / quarter-note BPM. Dotted-quarter BPM × 1.5 converts to quarter-note BPM. At DEV-21 dotted-quarter=72, 8 bars at 6/8 = 11,520 ticks and 13.333 s, not 20 s (40 bars 57,600 ticks, 66.667 s). Use actual division/map, cumulative ticks for mixed meter, explicitly defined tails/pickups; no generated arithmetic as sole oracle. Independently ratify exact note durations/chord spans/IDs and expected values before executing. Table examples are descriptive briefs, not literal MGL. Use current strategies first.

| ID / style | Meter; BPM and beat unit; key | Source/full bars; harmony | Original seed; bass range | Roles; form | Groove/expression; development; diagnostic risk |
|---|---|---|---|---|---|
| DEV-01 Progressive trance | 4/4; 128 quarter; D minor | 8/64; Dm–Bb–F–C | D4 F4 A4 G4; F4 E4 D4 A3; D2–A2 | kick, hat, bass, chords, arp, lead, pad; 8 intro + 8 build + 16 main + 8 break + 8 build + 16 final | four-on-floor pulse, offbeat bass, sparse hat in intro, purposeful buildup; hook retained in main/final, break contrasts, short fill before re-entry; risk: bass/kick masking and overly dense arp; no automatic tempo rise |
| DEV-02 Minimal techno | 4/4; 126 quarter; A minor | 8/64; Am pedal–Am(add9)–Am–G/A | A3 C4 A3 E4; A3 A3 G3 E4; A1–E2 | kick, hats, percussion, bass, stab; 16 intro + 16 groove + 8 break + 16 return + 8 outro | intentional repetition, sparse offbeat stabs, subtle accent change; vary one percussion part per phrase without forced melodic development; risk: do not penalize low entropy or near-repetition, detect duplicate alternatives |
| DEV-03 Ambient piano and pad | 4/4; 74 quarter; C major | 8/48; Cmaj7–Am7–Fmaj7–Gsus4 | E4 G4 C5 B4; A4 G4 E4 D4; C2–G2 | piano motif, low drone, pad, optional texture; 8 opening + 16 development + 8 sparse center + 16 return | long notes, quiet entries, rests, sustained support; gradual texture change, return motif, no mandatory drums; risk: sustain crossing clip boundary and abrupt cutoff; silence can be intentional |
| DEV-04 Cinematic thematic sketch | 4/4; 92 quarter; E minor | 8/64; Em–C–Am–B7 | E4 G4 B4 A4; G4 F#4 E4 B3; E2–B2 | low strings, ostinato, theme, harmony, percussion; 8 opening + 16 development + 8 suspension + 16 climax + 16 resolution | ostinato below slower theme, section dynamics, sparse suspension; theme returns with different accompaniment, prepare climax and resolution; risk: same register/dynamics for every part, unauthorized theme transposition |
| DEV-05 Cool jazz quartet | 4/4; 112 quarter; F major | 8/32; Gm7–C7–Fmaj7–Dm7 | A4 C5 Bb4 G4; E4 G4 A4 F4; F2–C3 | walking bass, comping piano, lead, ride/drums; 8 head + 8 variation + 8 contrast + 8 head | swing subdivision, comping rests, chord approach notes; voice-leading and turnaround, answer phrase under sparse chords; risk: chromaticism not automatically wrong, excess comping density |
| DEV-06 Acoustic songwriting | 4/4; 96 quarter; G major | 8/48; G–D–Em–C | G4 A4 B4 D5; B4 A4 G4 D4; G2–D3 | melody, acoustic accompaniment, bass, light percussion; 8 intro + 8 verse + 8 chorus + 8 verse + 8 chorus + 8 outro | alternating picked/strum-like note pattern, space for melody; chorus wider activity/register than verse, keep hook; risk: no claim of realistic guitar sound; spacing and role density |
| DEV-07 Folk waltz | 3/4; 102 quarter; D major | 8/32; D–A–Bm–G | F#4 A4 D5 A4; G4 F#4 E4 D4; D2–A2 | melody, bass, chord accompaniment; 8 A + 8 B + 8 A variation + 8 ending | bass beat one, lighter chord pulses 2/3, pickups; answer phrase and cadence, return with variation; risk: wrong 4/4 ticks or extra beat at seam |
| DEV-08 Funk groove | 4/4; 108 quarter; E minor | 8/40; Em7–A7–Em7–B7 | E4 G4 B4 D5; A4 G4 E4 F#4; E2–B2 | kick/snare, hats, syncopated bass, chords, lead; 8 intro + 8 groove + 8 variation + 8 break + 8 return | sixteenth syncopation, complementary kick/bass accents, staccato comping; rhythmic answer, stripped break, return related to hook; risk: unbounded jitter, overlaps, shifted protected bass accents |
| DEV-09 House groove | 4/4; 122 quarter; Bb minor | 8/64; Bbm–Gb–Db–Ab | Bb4 Db5 F5 Eb5; Db5 C5 Bb4 Ab4; Bb1–F2 | kick, clap, hats, bass, chord stab, lead; 16 intro + 16 main + 8 break + 8 build + 16 final | steady pulse, offbeat hats/bass, sparse stabs; role changes/re-entry without unplanned tempo shift; risk: overlapping bass, tail beyond loop, unwanted program changes |
| DEV-10 Drum and bass | 4/4; 174 quarter; F minor | 8/64; Fm–Db–Ab–Eb | F4 Ab4 C5 Bb4; Ab4 G4 F4 Eb4; F1–C2 | breakbeat drums, sub bass, chords, lead, texture; 8 intro + 16 main + 8 break + 16 variation + 16 final | snare accents, bass syncopation and space, not every kick doubled; half-time-feel break without changing tempo, re-entry fill; risk: ms-to-tick timing error at high BPM, dense overlaps |
| DEV-11 Synthwave | 4/4; 100 quarter; C minor | 8/48; Cm–Ab–Eb–Bb | C5 Eb5 G5 F5; Eb5 D5 C5 G4; C2–G2 | drums, bass ostinato, pad, arp, lead; 8 intro + 8 verse + 8 main + 8 bridge + 8 main + 8 outro | steady pulse, gated-like durations, register separation; lead return, bridge contrast, arp continuity; risk: MIDI program is not synth timbre, duplicate pitch collisions |
| DEV-12 Lo-fi hip-hop sketch | 4/4; 82 quarter; Ab major | 8/40; Abmaj7–Fm7–Dbmaj7–Eb7 | C4 Eb4 G4 F4; Eb4 C4 Bb3 Ab3; Ab1–Eb2 | drums, bass, keys, melody; 8 intro + 16 loop development + 8 break + 8 return | bounded laid-back timing, chord extensions, rests; subtle voicing/role variation without forced climax; risk: negative ticks at origin, excessive jitter, chromaticism |
| DEV-13 Hip-hop beat | 4/4; 92 quarter; D minor | 8/40; Dm–Bb–Dm–C | D4 F4 A4 C5; A4 G4 F4 E4; D1–A2 | kick, snare, hats, bass, original melodic fragment; 8 intro + 16 verse + 8 hook + 8 verse | half-time or syncopated accents, restrained accompaniment; hook variation, contrasting verse density; risk: no unlicensed sample or claims of originality by metric |
| DEV-14 Trap-inspired instrumental | 4/4; 140 quarter; G minor | 8/48; Gm–Eb–F–Dm | G4 Bb4 D5 F5; D5 C5 Bb4 A4; G1–D2 | kick, snare, hats, bass, melody, pad; 8 intro + 16 verse + 8 hook + 8 break + 8 hook | bounded subdivisions and rolls, sparse bass; density contrast, stable hook; risk: rapid repeated notes and same-tick ordering, unsupported pitch bends |
| DEV-15 Counterpoint exercise | 4/4; 88 quarter; D minor | 8/32; Dm–Gm–A7–Dm | D4 F4 E4 D4; A4 G4 F4 E4; D2–A2 | two melodic voices, bass, optional harmony; 8 subject + 8 answer + 8 development + 8 cadence | independent melodic motion, spacing, passing notes; answer and development, explicit cadence; risk: parallel/hidden outer voice definitions independently checked |
| DEV-16 Canon exercise | 3/4; 84 quarter; C major | 8/24; C–G–Am–F–Dm–G–C–C | C4 E4 G4 E4; D4 F4 A4 G4; C3–G3 | subject, delayed answer, bass; 8 exposition + 8 development + 8 closing | meter-aware imitation and rhythmic identity; theme relation explicit, cadence and delayed entry; risk: off-by-one delay, range overflow, note tails |
| DEV-17 Modal improvisation | 4/4; 94 quarter; D Dorian | 8/40; Dm7–G/D–Dm7–C/D | D4 F4 A4 B4; C5 A4 G4 E4; D2–A2 | drone/bass, keys, lead, percussion; 8 theme + 16 exploration + 8 contrast + 8 return | modal B natural, flexible rests and phrasing; develop without forcing minor-key cadence; risk: key finding ambiguous, do not force tonal correction |
| DEV-18 Blues-inspired twelve-bar sketch | 4/4; 104 quarter; A | 12/36; A7 x4–D7 x2–A7 x2–E7–D7–A7–E7 | A4 C5 D5 Eb5; E5 D5 C5 A4; A2–E3 | bass, rhythm chords, lead, drums; 12 head + 12 variation + 12 return | shuffle if requested, passing tones, call/response; preserve 12-bar form and turnaround; risk: blue notes not hard errors, wrong 8-bar assumption |
| DEV-19 Bossa-inspired accompaniment | 4/4; 116 quarter; C major | 8/32; Cmaj7–Dm7–G7–Cmaj7 | E4 G4 B4 A4; F4 E4 D4 C4; C2–G2 | bass, syncopated chords, melody, light percussion; 8 A + 8 B + 8 A variation + 8 ending | syncopated chord pattern, complementary bass anchors; phrase answer and turnaround, melody timing exact; risk: no culturally definitive authenticity claim, crowding |
| DEV-20 Odd-meter progressive sketch | 7/8; 110 quarter; E minor | 8/32; Em–Cmaj7–Am–B7 | E4 G4 B4 A4; G4 E4 F#4 D4; E2–B2 | bass, drums, motif, chords; 8 A + 8 B + 8 A variation + 8 closing | 2+2+3 eighth-note accents, bounded expression; motif transformation respects 7/8 length; risk: 4/4 assumption, off-by-one tick, host meter support |
| DEV-21 Compound-meter ballad | 6/8; 72 dotted-quarter; Bb major | 8/40; Bb–Gm–Eb–F | D4 F4 Bb4 A4; G4 F4 Eb4 D4; Bb2–F3 | melody, piano/arpeggio, bass, soft percussion; 8 intro + 8 verse + 8 chorus + 8 verse + 8 end | two groups of three eighths, explicit tempo beat unit; chorus expansion and ending resolution; risk: quarter vs dotted-quarter ambiguity, wrong tempo map |
| DEV-22 Piano solo variation | 4/4; 90 quarter; F major | 8/32; F–Dm–Bb–C | A4 C5 F5 E5; D5 C5 A4 G4; F2–C3 | right-hand motif, left-hand accompaniment; 8 theme + 8 variation + 8 contrasting phrase + 8 return | bounded hand range if requested, phrasing and rests; vary left-hand pattern while melody exact; risk: same-channel overlap across voices, unrealistic span if constrained |
| DEV-23 Imported chord progression | 4/4; 98 quarter; E major | 8/32; E–B–C#m–A | G#4 B4 E5 D#5; C#5 B4 G#4 F#4; E2–B2 | user chords, generated bass, melody, drums; 8 source + 8 verse + 8 chorus + 8 variation | actual imported chord timing, inferred vs explicit harmony; extend protected source and new roles; risk: metadata mismatch, crossing notes, unwanted chord overwrite |
| DEV-24 Imported rhythmic hook | 4/4; 106 quarter; C minor | 8/40; Cm–Fm–Ab–G | C4 Eb4 G4 Bb4; G4 F4 Eb4 D4; C2–G2 | user hook, bass, chords, percussion; 8 source + 8 development + 8 break + 8 return + 8 end | derive rhythmic context from real events and retain leading silence/pickup; answer hook and complement roles; risk: normalizing to first note shifts alignment, protected pickup lost |
| DEV-25 Percussion-only rhythm | 4/4; 120 quarter; unpitched | 4/16; N/A (unpitched) | Rhythm seed only: kick 1/3, snare 2/4, hats eighths; N/A | kick, snare, hats, percussion; 4 groove + 4 variant + 4 break + 4 return | explicit percussion channel, accents and note lifecycle; short fill, break silence; risk: key/scale validation wrongly applied to drums, repeated note lifecycle |
| DEV-26 Atonal texture exercise | 4/4; 80 quarter; no tonal requirement | 8/32; N/A tonal harmony (free texture) | Optional pitch seed: C4 F#4 Db5 A4; Eb4 B4 E5 G4; N/A required bass; optional low texture C2–F#2 | texture, sparse motif, optional percussion; 8 opening + 8 contrast + 8 development + 8 closure | irregular bounded rhythm and deliberate interval contrasts; develop density/texture instead of tonal cadence; risk: universal tonal score rejects intentional dissonance |
| DEV-27 Pop songwriting | 4/4; 104 quarter; G major | 8/48; G–D–Em–C | B4 D5 E5 D5; B4 A4 G4 D4; G2–D3 | melody, chords, bass, drums; 8 intro + 8 verse + 8 chorus + 8 verse + 8 chorus + 8 outro | verse restraint and wider chorus register/activity; retain hook, contrast verse and chorus without automatic tempo change; risk: overcrowded hook, identical sections despite requested contrast |
| DEV-28 R&B accompaniment | 4/4; 88 quarter; Eb major | 8/40; Ebmaj7–Cm7–Fm7–Bb7 | G4 Bb4 C5 Bb4; F4 G4 Eb4 D4; Eb2–Bb2 | keys, bass, drums, lead; 8 intro + 8 verse + 8 chorus + 8 bridge + 8 return | syncopation, extended voicings, bass space, controlled dynamics; accompany protected melody and vary response, leave room for vocal-like phrase; risk: key-only metrics reject useful extensions, dense comping obscures lead |
| DEV-29 Rock arrangement | 4/4; 120 quarter; E minor | 8/48; Em–G–D–C | E4 G4 B4 A4; G4 E4 D4 E4; E2–B2 | bass, drums, chord/riff accompaniment, lead; 8 intro + 8 verse + 8 chorus + 8 verse + 8 chorus + 8 outro | backbeat, eighth-note riff and contrasting drum fills; preserve riff, vary chorus accompaniment and local fills; risk: overlap/clipped repeated notes, no claim of guitar audio realism |

### 7.1 Shared eight-scenario template

For each selected brief, preserve original scenario IDs DEV-xx-01..08 (232 possible cases, not a test-count target). Use prespecified dev seeds e.g. 101, 307, 719, matched inputs and comparable resources/render; record distinct attempts and all failures. A brief is unit, seeds nested; duplicate output or refusal not a new independent unit. Hard checks and actual human feedback separate. Do not require pitched harmony/motif/bass in percussion-only or non-tonal tasks; mark N/A rather than invent error. For DEV-25 use rhythmic identity, for DEV-26 only optional explicit seed relations and texture/density. Applicable independent negative controls and technical evidence from §6; no giant repeated fixture text.

| Scenario | Task and evidence |
|---|---|
| 01 First sketch | Offline brief→actual MIDI; compare default and approved recipe where useful; independent header/map, actual role/intent, note bounds and lifecycle, range if explicit, timing. Plant wrong meter/metadata. Real matched audition if available; valid but boring stays in evidence. |
| 02 Develop own source | Hand fixture/owned source with selected hook, exact notes/IDs and locks. Choose compatible unlocked last two bars or explicit region; half-open ticks, crossing policy; basic vs context with same locks. Preserve actual events and origin, planted one-tick outside change, stale revision, crossing truncation and second-track failure. Accept/reject/undo; hear full join, no empty/identical candidate counted as requested change. |
| 03 Arrangement | Source→declared full bars/form; compare repeat-only/current/candidate as appropriate. Independent cumulative map, actual required roles and intentional silence, motif relation if specified, transition/energy and no unauthorized edits. Plant truncation, identical sections where variation requested, missing role. Listen whole or prespecified excerpt. |
| 04 Expression | One unlocked role, straight vs bounded style-specific variation. Actual tick/velocity/duration/accent relationships, positive duration, no drift/overlap/protected change. Tempo unchanged unless requested; deliberate repetition/dissonance valid. Plant out-of-scope offset and note lifecycle faults. |
| 05 Export | Execute F11/F22 host workflow once, actual whole/per-track/optional clip, common origin including leading silence, tempo/meter and boundary policy. Real available Ableton Windows/REAPER import/play/known edit/export/reimport, unsupported host unverified. Shifted-file control. No duplicate host qualification for each case unless necessary. |
| 06 Diagnostic | Use brief-specific risk from table: hand valid intentional case and planted actual violation, expected hard/advisory/N/A classification, exact location; repair preview only allowed scope and undo; no universal aesthetic correction. |
| 07 Promotion | Paired old/new recipe over prespecified seeds; all attempts, actual events, diagnostic and DAW/owner evidence scope. Promote/demote/retain by task and version, no forced count, no global quality score. Curated examples separate. |
| 08 Boundary fixture | Small native synthetic event case, note before/at region start, exactly at end, crossing policy, actual channel/origin; malformed/overflow/zero velocity/stale revision as relevant. Independent ticks and note pairing; mutation proves fault, no oversized recording necessary. |

Cross-style additions: mixed 4/4→3/4→4/4 map, tempo changes at known ticks, pickup and leading silence, 1-bar and long form/cancel, same-pitch overlap, sustain crossing, repeated same-tick percussion, unsupported controllers/meta/SysEx, channel exhaustion, safe Unicode file naming and overwrite. Minimal fixtures, not full combinatorial generation. Ratify actual selected cases/seed panel/brief version, constraints, host and rights; retain all statuses and artifacts, observed listener feedback or not evaluated. Development corpus changes version, not rewritten outcomes. No need for 232 separate tests or files.

### 7.2 Musical research backlog

Use these questions for the standing tracks, not mandatory experiments. Choose the smallest comparison addressing real observed failure.

| Q | Comparison and outcome |
|---|---|
| 01 | Whole vs scoped: exact protected material, requested edit success, valid DAW file (lock invariant, not evidence of enjoyment). |
| 02 | Basic vs context-aware equal locks: actual boundary constraints, phrase/harmony/rhythm continuity, keep/edit. |
| 03 | Repeated loop/current vs role-aware arrangement: actual form, motif and transitions, full song usefulness. |
| 04 | Independent vs coordinated roles: accent/register/space, actual paired MIDI and producer choice. |
| 05 | Straight vs controlled expression: timing, duration, accent and feel; no blanket jitter. |
| 06 | Random alternatives vs structured variation: canonical duplicate rate, useful diversity and reject-all. |
| 07 | Imported source accompaniment: actual chord/phrase fit, preserved source and observed editing. |
| 08 | Existing vs small style-aware inspector: false positive/negative on intentional/error cases, actionable repair. |
| 09 | Current vs improved export: actual host alignment/edit/reimport and human task effort. |
| 10 | Offline vs local Qwen vs optional paid planning only if justified: same brief and declared resource/time policy, validity/usefulness/cost. |
| 11 | Generic defaults vs curated recipes: role/task success and time to useful candidate, experimental access. |
| 12 | Metadata-only vs actual-event diagnostics: hand negative controls, independent oracle. |
| 13 | Current extension vs explicit motif development: actual relation and structure, full arrangement. |
| 14 | Parameter controls vs observable plain-language change: predictability, actual authorized note diff and undo. |
| 15 | Simple native candidate vs evolutionary search: correctness, useful variation, wall time/cost, actual preference if available. |
| 16 | Previous qualified release vs candidate: versioned paired musical regression and intentional behavior differences. |

### 7.3 Prospective $400 study — owner-preferred design, not spend authorization

Primary focus B vs C native, optional D planner; A technical control. Audit existing regen and fix shared edge/transaction defects in both arms first. B = plausible existing basic lock-and-replace (time/key/chords), C = same generator and exact locks/scope plus declared adjacent notes, motif and other roles' onsets. Fair resource policy and actual version/seed semantics, no deliberately weakened baseline or extra target data. A unrestricted whole-song only technical control, not fair preference competitor if violates task. D optional AI contextual planner under same protections, feasible only after actual cost and precision analysis. Local Qwen outside monetary cap, compute recorded. Native arms generally inexpensive but measure time/compute. No commitment to spend full $400 or buy software. Owner-approved design direction does not register a protocol.

Primary: paired brief-level **success of requested scoped edit** on fresh protected briefs, including meaningful requested change, all declared hard constraints and valid export; independent verifier of actual events, not metadata. Define criteria and failure handling before outputs, avoid trivial lock-only endpoint. Around 30 briefs is planning example not fixed N; use cost, variance/discordance, practical effect, clustering and precision/power. A lock violation is hard engineering failure, reported with count and appropriate interval (zero of 30 independent Bernoulli units gives rough one-sided rule-of-three bound 10%, not zero risk). Primary paired binary difference and interval, discordant pair counts/exact McNemar or justified sign-like inference. If seeds repeated, prespecify aggregation at brief level or justified clustered model; not independent observations. All assigned outcomes remain denominator; valid-only diagnostics reported explicitly conditional. Secondary prespecified boundary target/phrase/cadence/accent and algorithmic repair distance (defined operations/reference and uncertainty, not actual human editing effort), small Holm family chosen prospectively. Separate exploratory diagnostics; no inherited old 17-primary family. No generic Wilcoxon as test of means. Null/negative results publishable; no changing primary after results.

Fresh protected dataset created by research custodian before tuning, overlap audit RC1/dev prompts/derivations, rights, no old holdout access. Brief is unit; variants/tracks/bars/renders/retries/repeated votes nested. Randomize/block by relevant task/style, pairing and seed policy explicit, no favorable seed replacement. Prespecify estimand, exclusions/failure/refusal/invalid/missingness, controls (outside-scope, metadata trap, wrong tick, duplicate, mismatched call, empty candidate, intentional silence/chromaticism), method/version, stopping, uncertainty, multiplicity, exact release/build/runtime, replay vs stochastic provider limits, independent reproduction. Prospective timestamp before formal outcomes; amendments after outcomes exploratory. Plan size/precision using actual RC1 exploratory costs, failure estimates and sensitivity. Example 30 briefs × 2 arms × 3 seeds = 180 planned attempts but 30 paired brief-level units. If small sample/budget inadequate, narrow claim or exploratory pilot; no inflated N.

Listening: actual generated MIDI/consistent lawful rendering and instrument mapping, comparable playback context, enough adjacent music to hear join, full arrangement or predeclared excerpts, no best-snippet selection. Random neutral labels/order, key outside listener folder, owner not labeler; ties/neither/skipped and qualitative issue location. Owner n=1 and consenting volunteers only, no payments, verify applicable ethics/venue rules. Separate keep/edit preference, continuity, interest, actual producer edit task/time/operations and perceived usefulness. No AI listener or generalized audience claim. User task actual observed completion/assistance/effort and retained material, not inferred from algorithmic distance. No telemetry. If human evaluation unavailable, technical claim only and appropriate limitations.

Budget: independently approved $400 hard cap includes pilot, repair/retries and all paid calls; actual provider pricing/version/limits at execution, worst-case reservation and uncertain charges, no automatic retry or fallback. Native and local Qwen first where informative, optional paid D sized from RC1 cost distributions and research precision review. Prefer focused B/C + local or small informative D over broad factorial. No predetermined spend split or authorization. If cap prevents planned N, stop according to prospective rule, report all attempts and missingness.

| Gate | Actual deliverable |
|---|---|
| P01 | RC1 internal design rationale, hypotheses and rejected designs |
| P02 | Primary literature/closest alternatives and bounded novelty |
| P03 | Fair baseline/independent outcomes and controls |
| P04 | Cost and power/precision/failure plan |
| P05 | Fresh protected set and rights/overlap audit |
| P06 | Prospective protocol and exact method/analysis version |
| P07 | Qualified release and zero-send rehearsal |
| P08 | Independent methods/ethics as applicable and separate owner activation/budget |
| P09 | Execute authorized plan, all actual attempts/MIDI/cost/deviations |
| P10 | Prespecified analysis and independent reproduction; effect/interval/limits |
| P11 | Second manuscript, authorized evidence, RC1 internal only as rationale |
| P12 | Independent critical review, owner publication decision, no automatic submission |

Prior-art entry points retained from earlier review: [generative music evaluation survey](https://doi.org/10.1145/3769106), [novice AI steering](https://doi.org/10.1145/3313831.3376739), [MMM-C evaluation](https://doi.org/10.24963/ijcai.2023/640), [comparative music generation](https://doi.org/10.1007/s10994-023-06309-w), [perceived AI music](https://doi.org/10.1145/3511808.3557235), [music generation survey](https://doi.org/10.1007/s10462-026-11582-x). These are inherited candidate sources, not fresh full-paper verification or proof of MidiGenesis quality. Research verifies primary methods/relevance/license and closest prior art before claiming novelty. No new external PDF review in this rewrite.

## 8. Single release qualification checklist and documentation

F41 preliminary qualification tests actual producer workflows before late P/F38; final engineering stabilization after all approved product/security/tooling changes, then F43 editorial work, then final integration readiness. This is the sole release checklist; contract ACs reference it. Distinguish technical pass, actual human observation, not run/unavailable, and blocker. No stale logs, skip, targeted or retry-only pass as complete exact gate. Required extended checks and real host/listening not silently excluded because not in daily default gate.

| Area | Exact candidate evidence / blocking rule |
|---|---|
| Authority/traceability | X06, MG-769 original proof/successor, approved transition, actual ledger and ordinary reachable spec citations, no active specs/ on merge candidate, no guessed status. |
| Offline first song | Actual install/compose→audition→export with no account/key/cloud; observed human task where possible. No hidden transport. |
| Scoped safety | Imported owned hook, lock/scope, alternatives/accept/reject/undo and multi-track atomic failure. Critical loss/unauthorized edit blocks. |
| Arrangement | Actual short/full music, independently checked form/roles/intent, motif/transition and actual feedback or limits. |
| Inspector/presets | Actual note diagnostic and safe repair; intentional style not false hard error; versioned curated recipe evidence and compatibility. |
| MIDI/DAW | Independent SMF parser, note lifecycle, tempo/meter, common origin/stems and actual Ableton Windows + REAPER import/edit/export/reimport for supported versions. Unexpected note loss/desync blocks that workflow. Other hosts unverified. |
| Musician tasks | Owner/volunteer actual first song, imported hook and scoped change, loop-to-song, inspector undo, preset adaptation, DAW transfer. Time/assistance/edit/keep/interest as observed; no invented or population-level preference. Keyboard/accessibility and recovery actual scope. |
| Starter MIDI | Rights-reviewed actual playable examples with version/seed/import steps, curated distinct from all attempts; no fixed pack quota. |
| Native/kit | Docs absent/Python unavailable disposable native configure/build/test/gate/mock/replay, typed data-only experiment, zero-send, actual recovery/attempt/hash/independent results; only two narrow Python exceptions. |
| Independent science | R1–R7 author/link isolation, required MG-721/theory parity, C42 exact/tolerance and bootstrap checks, intentional redesign/retirement evidence. |
| Tests/build | Exact required Qt/core/available platform full gate, critical assertion/mutation/coverage mapping, actual scope and negative cases, no critical loss. |
| Speed/readability | F27 measured comparable before/after including kit productivity; independent walkthrough, regex disposition, disclose target misses, owner review tradeoff. |
| Security/reliability | Transport consent/cap/uncertain, redaction, bounded parsing/path, atomicity/concurrency, actual supported sanitizer and dependency/rights review. Critical unresolved defect blocks affected release. |
| Documentation | After stabilization F43 <=39 union, actual link/command/task checks, no native dependency, legal/internal privacy. Requalify after new source changes. |
| Integration | Latest main reconciled, exact final candidate/diff/evidence and independent PM/research/QA signoffs, owner explicit merge/release decision. No main push from review. |

### 8.1 Final editorial library

Plain Markdown; practical ~12–14 total (8–12 main topics), fewer if useful; hard maximum 39. Count conservative union of all tracked files under docs/ and active documentation anywhere, including root README/CLAUDE/contribution/constitution/legal notices, assertion outline, manuscript and ordinary test prose/spec records on merge candidate. Actual .specify/.claude tool config/skills/templates only approved exceptions; no symlink/zip/generated/hidden prose loopholes. Machine resources outside docs, not disguised guides. No active specs/ on main, ordinary Git history for old prose, existing authorized output refs only. No new archive, renderer, HTML/PDF project. Exact count/list, unknown classification fails, planted 40th file and moved prose negative. Optional links/anchors/count and historical citation checks separate from native execution. Final cleanup is last engineering phase, not before code decoupling. No requirement to keep this large temporary plan in final library; absorb operative policy and useful examples, then prune with approved history.

Content: first-song README; user guide by Compose/Listen/Explore/Shape/Export, offline/AI consent and real DAW instructions/troubleshooting; composer/recipe/theory guide; actual MGL/CLI/MCP/format reference; architecture/engineering/build/test/kit handbook; canonical governance and role instructions; assertion outline and paper(s) within cap; rights/license notices. Earlier eleven volumes are topics only, not files. Verify actual commands and examples on qualified candidate, not generated guesses. RC1 internal permanently; later paper may cite design rationale only. Preserve internal material only under authorized access; do not expose via public documentation. No automatic publication.

## 9. Historical traceability and dispositions

Prior full documents remain in ordinary Git; no separate archive or new active spec copies. The following crosswalk is retained for original 258 planning obligations, not another backlog. Earlier R8F references in this table use **legacy IDs**; resolve every reference using §6.1 aliases (including slash-separated numbers/ranges), then current contract. W02 reported pass, not rerun. Hybrid migration and final Markdown policy override older port-all/path/renderer or archive language. Every retirement requires actual consumer/provenance/coverage disposition; retain every still-applicable assertion/mutation group and give research-approved reasons for groups whose entire obsolete subject is retired. The legacy inventory is not an instruction to port unused methods or recreate deleted checks; a crosswalk is not a pass. Full historical AC wording is at 30d0e0b96146; §6.2 retains all 270 IDs and unique assertions. Shared execution does not erase original fixture variants, procedures or distinct observations: use the pinned original case to recover any necessary variant when designing the actual Spec Kit test.
### 9.1 Original 35 approvals — disposition

| Old approval | Original direction (historical label) | Current controlling contract |
|---|---|---|
| 1B | Comprehensive architecture, refactoring, testing, build and documentation consolidation | R8F01/42 |
| 2B | Start isolated engineering after accepted MG-769 freeze while experiments continue | R8F01/04; superseded timing |
| 3B | One round8/refactor integration branch with scoped feature branches | R8F04 |
| 4A | Strict behavior preservation except separately approved defect fixes | R8F09/14–19; explicit approved changes |
| 5B | Experiments priority; separate worktrees, binaries, caches and output roots with resource limits | R8F04 |
| 6B | Measured comprehensive multi-phase backlog; no arbitrary ceiling | R8F01/05/45 |
| 7A | Full Spec Kit per distinct migration or behavioral contract; group related mechanical edits | R8F01/02/45 |
| 8B | Remove historical round terminology from active implementation paths, symbols, targets and comments; retain historical contracts and traceability | R8F09 |
| 9B | Audit dependencies and reorganize by stable subsystem responsibility | R8F05/09 |
| 10B | Split large implementation files based on cohesion, complexity, coupling and measured build impact | R8F05/09/27 |
| 11B | Canonical resources/ paths; remove active production dependence on historical documentation | R8F07 |
| 12B | Consolidate common JSON, filesystem, hashing, process, schema and errors; preserve oracle independence | R8F08 |
| 13B | Remove verified dead and superseded code with compatibility and regression evidence | R8F09 |
| 14B | Integrate eligible r6/r7 tests in capability-based directories; retain protected originals | R8F24; old live protection superseded after X06 |
| 15B | Consolidate tests based on requirements, assertions, coverage, runtime and mutation effectiveness | R8F24/26 |
| 16B | Minimal deterministic C++ fixtures, archive originals, retain all assertions | R8F25; existing Git only |
| 17B | Keep runners initially; parameterized suites, batching and execution tiers | R8F24/26 |
| 18B | Native governance validators with shared inventories and cached dependency information | R8F03/26 |
| 19B | Dependency-aware targeted checks, full integration gates, scheduled extended verification | R8F26/42 |
| 20B | Baseline line/branch coverage and mutation effectiveness; preserve or improve critical coverage | R8F06/24/42 |
| 21B | Target at least 2x faster representative development feedback and substantial full-gate improvements, measured | R8F28 |
| 22B | Profile CMake configure, compile, link and tests; consolidate unnecessary targets/dependencies | R8F27/28 |
| 23B | Independent C++ statistics oracle, separate algorithms, pinned goldens, parity and mutation proof before eligible Python retirement | R8F33 |
| 24B | Short C++ experiment drivers backed by mg_evidence | R8F29–32 |
| 25B | Exempt Spec Kit, required Ableton, frozen contracts and isolated Sphinx rendering; convert other active tooling | R8F35; only Spec Kit/Ableton exceptions |
| 26B | Separate opt-in C++ research network utility with caps and allowlists | R8F38 |
| 27B | Archive completed one-off studies with original paths, commits and hashes; migrate only active tools | R8F35/36/37; no new archive |
| 28B | Engineering implements; research independently verifies and authorizes eligible retirement | R8F31–35/42 |
| 29B | Paper v1 active stats onto studio stats; parity and disclosure of historical discrepancies | R8F35/36 |
| 30B | Audit sanitizers, ownership, concurrency, privacy, credentials, crash recovery and dependencies | R8F10/39/40 |
| 31B | Formal documentation migration final implementation phase after architecture and tests stabilize | R8F43–44; final phase |
| 32B | Frozen paths/bytes preserved; eligible history archived; active documentation in approved eleven volumes | R8F43/44; Markdown and free paths after X06 |
| 33B | Generate catalogs, API, traceability, test summaries and requirements from authoritative structured sources | R8F07/36/43; optional generated output only |
| 34B | Canonical engineering handbook, active steering register and role operating contracts | R8F01/43 |
| 35B | Merge main only after protected evidence window, full verification, independent review and approved integration | R8F45 |

### 9.2 Original expanded 61 A–G packages — consolidation

| Old ID | Original objective (historical label) | Successor planning contract |
|---|---|---|
| A01 | Pin live repository, branch, ledger, freeze prerequisites and owner decisions | R8F01/04 |
| A02 | Protected manifest and no-peek boundary | R8F01/04; holdout and live RC1 retained, no perpetual doc hash |
| A03 | Experiment resource isolation and abort policy | R8F04 |
| A04 | Feature inventory reconciliation and scheduling | R8F01/05/45 |
| A05 | Repository census and subsystem map | R8F05 |
| A06 | Include, link, runtime, resource and test dependency graph | R8F05/07 |
| A07 | Baseline reproducible build and test timings | R8F06/28 |
| A08 | Coverage, requirement and mutation baseline | R8F06/24 |
| A09 | Deterministic behavior and CLI baseline | R8F06/11 |
| A10 | Active naming and compatibility inventory | R8F05/09 |
| A11 | Large translation unit and header hotspot profile | R8F05/27 |
| A12 | Inventory review and architecture ADR proposal | R8F05/09 |
| B01 | Stable target dependency rules and subsystem seams | R8F09 |
| B02 | Common JSON and canonical serialization | R8F08 |
| B03 | Filesystem, paths and atomic write utility | R8F08/40 |
| B04 | Hashing and manifest utilities | R8F08/32 |
| B05 | Subprocess, environment and error handling | R8F08/30 |
| B06 | Schema/validation utility consolidation | R8F08/29 |
| B07 | Production resource canonical inventory and loader contracts | R8F07 |
| B08 | Resource migration batches and compatibility mapping | R8F07/29 |
| B09 | Capability-oriented product source restructuring | R8F09 |
| B10 | Split hotspot translation units | R8F09/27 |
| B11 | Active round naming migration | R8F09 |
| B12 | Dead code and deprecated path retirement | R8F09 |
| B13 | Product architecture gate | R8F09/42 |
| C01 | Capability test taxonomy and CTest metadata mapping | R8F24 |
| C02 | Move eligible tests/r6 into capability directories | R8F24 |
| C03 | Move eligible tests/r7 into capability directories | R8F24 |
| C04 | Requirement/assertion-aware duplicate analysis | R8F24 |
| C05 | Parameterized suites and table-driven tests | R8F24/26 |
| C06 | Shared deterministic fixture builders | R8F24/25 |
| C07 | Recorded fixture archive and shrink | R8F25; no new archive |
| C08 | Runner batching and process overhead | R8F26/30 |
| C09 | Native governance validator inventory/cache | R8F03/26 |
| C10 | Governance/documentation check consolidation | R8F03/44 |
| C11 | Dependency-aware test selection and fail-closed fallback | R8F26 |
| C12 | Fast/component/full/extended test tiers | R8F26 |
| C13 | Coverage and mutation regression gate | R8F24/42 |
| D01 | CMake target and configuration consolidation | R8F27 |
| D02 | Compile and include optimization | R8F27 |
| D03 | Link and incremental rebuild improvements | R8F27 |
| D04 | Test scheduling/resource bottleneck fixes | R8F26/28 |
| D05 | Cross-platform CI and cache policy | R8F27 |
| D06 | Representative development feedback benchmark | R8F06/28 |
| D07 | Full-gate benchmark and optimization review | R8F28 |
| E01 | Inventory active Python and approved exemptions | R8F35 |
| E02 | One-off archive catalog and reproducibility | R8F35/36/37; retire active obsolete tools, no archive |
| E03 | Oracle independence audit and review boundary | R8F33/34 |
| E04 | Non-oracle parity and retirement protocol | R8F31/35 |
| E05 | Post-port closure and native-only development gate | R8F35/42 |
| F01 | Security threat model and dependency/license inventory | R8F39/40 |
| F02 | Memory ownership and sanitizer campaign | R8F40 |
| F03 | Concurrency and cancellation audit | R8F14/40 |
| F04 | Privacy/credential and network refusal tests | R8F10/39 |
| F05 | Crash recovery, filesystem and transactional fault injection | R8F32/40 |
| F06 | Independent behavior and scientific contract re-verification | R8F42 |
| F07 | Engineering stabilization checkpoint | R8F41/42 |
| G01 | Documentation activation and historical source catalog | R8F43 |
| G02 | Final documentation crosswalk and stale caller migration | R8F07/43 |
| G03 | Documentation final independent acceptance | R8F44 |
| G04 | Final integration readiness certificate | R8F45 |

### 9.3 Native migration inventory R8-01–55 — preserved technical scope, revised dispositions

The following short labels identify the original work; exact old details remain at the pinned source. No historical fixed-path/hash or Sphinx requirements survive as active contracts. Research verifies parity and independent negative controls before source removal, or approves explicit redesign/retirement. Active vs obsolete one-off classification is a census result, not a guess.

| Source ID | Scope retained or disposition | Successor |
|---|---|---|
| R8-01 | Four-digit IDs and bootstrap; use actual current ledger API, no new round-specific runtime naming | R8F01 |
| R8-02 | Independent stats oracle skeleton, planted forbidden product include, hand goldens | R8F33 |
| R8-03 | Paired methods: independent Wilcoxon/sign/permutation/Hodges–Lehmann/TOST/MDE | R8F33 |
| R8-04 | Proportions, exact intervals/tests and Holm/BH independent algorithms | R8F33 |
| R8-05 | Association, reliability, clustered statistics, distinct eigenvalue method | R8F33 |
| R8-06 | Bootstrap both exported-index exact and separate Monte Carlo checks; power/multiverse | R8F33 |
| R8-07 | MG-721/D-S-P/golden parity, exact/C42 tolerances, mutation and source retirement | R8F33/35 |
| R8-08 | Theory oracle skeleton; independently sourced tables, permitted independent Python port | R8F34 |
| R8-09 | Voice leading, parallels, hidden voices, crossing, spacing, tendency tones | R8F34 |
| R8-10 | Cadences and independent key profile | R8F34 |
| R8-11 | Theory fixture parity, E51/E52 executable, independence review then Python removal | R8F34/35 |
| R8-12 | Typed native driver API and explicit attempt/context | R8F29/30 |
| R8-13 | E02/E06/E17/E29/E59, meaningful loops and recorded provenance | R8F31 |
| R8-14 | E43/E63/E57/E52/E31, call provenance, theory oracle and by-construction estimand | R8F31/34 |
| R8-15 | E03/E64/E01/E07/E44, historical pinned behavior vs explicit changes | R8F31 |
| R8-16 | E51/E42/E47/E48/E49, independent theory, pair-field and deviation rules | R8F31/34 |
| R8-17 | E39/E50/E56/E58/E04/E32, historical raw table lineage and actual behavior | R8F31/32 |
| R8-18 | E05/E08/E09/E11/E10, real kill/recovery boundary where required | R8F31/40 |
| R8-19 | E13/E60/E14/E15/E26, actual method and disposition | R8F31 |
| R8-20 | E34/E35/E36/E41/E46/E65, actual method and disposition | R8F31 |
| R8-21 | Remove run_experiment/studio/evidence/freeze/validity and generated client residuals only after native closure | R8F30/35 |
| R8-22 | MG-976/977 residual per-entry tests, native public functions and independent expected values | R8F25/31/35 |
| R8-23 | MG-978/979 residual tests, native cases | R8F25/31/35 |
| R8-24 | MG-980–982 residual tests and no-call-site analysis | R8F25/31/35 |
| R8-25 | e81–87/e90–97, helpers, recording and planted_e93, native or justified retirement | R8F24/25/35 |
| R8-26 | mg_paper offline citation check only if active; actual source refs | R8F36 |
| R8-27 | Source catalog native if active; retire old flat docs/pdf placement rule | R8F36 |
| R8-28 | Paper integration tooling only if active; native simple tables/structured refs | R8F36 |
| R8-29 | Reread audit and decision records as structured active data if needed | R8F36 |
| R8-30 | Optional network client, explicit opt-in allowlist/caps/security/mocks | R8F38 |
| R8-31 | OpenAlex active query only, bounded authorized transport | R8F38 |
| R8-32 | Downloads/citation health only if active and lawful, no archive project | R8F38 |
| R8-33 | Typed themes/experiment definitions, no permanent 42-entry old hash or byte-identical Markdown render | R8F07/29/37 |
| R8-34 | Active feature/block data a0–a5 structured only where machine useful | R8F29/37 |
| R8-35 | Active block data a6–a13 structured only where machine useful | R8F29/37 |
| R8-36 | Retire old frozen proposal rendering as active requirement; useful dev corpus outputs optional | R8F37 |
| R8-37 | Native typed proposal validation on planted defects; no old path freeze | R8F29/37 |
| R8-38 | Power recheck via native stats if active | R8F33/37 |
| R8-39 | Friction mining/check if active, actual task evidence | R8F37 |
| R8-40 | Gate profile/golden churn if active, native measurement | R8F28/37 |
| R8-41 | CLI probe/report if active; actual CLI boundary | R8F26/37 |
| R8-42 | Trace if active, bounded dependency trace | R8F05/37 |
| R8-43 | Hygiene/layout/replay/opportunities: census active vs retired, no resurrecting gone subjects | R8F03/37 |
| R8-44 | Paper/experiment briefs and native studio stats, historical differences reported | R8F35/36 |
| R8-45 | X1/X2 run/analyze only if active, native census if needed | R8F36/37 |
| R8-46 | X3/X4 active driver/analysis or retire with reference | R8F36/37 |
| R8-47 | X5–X7/X8 run active driver or retire with reference | R8F36/37 |
| R8-48 | X8 analysis/post hoc active uses only; no retroactive results | R8F36/37 |
| R8-49 | Cookbook/parameter sweep/refine/listening pairs as useful development corpus/recipes | R8F19/37 |
| R8-50 | Songs/songs2 and keep-songs active builders, actual artifact selection/index separate | R8F32/37/41 |
| R8-51 | ep-pilot/mg621-sentence if active; existing workspace export for p1 extraction | R8F36/37 |
| R8-52 | Native equivalence/disposition report, parity/mutation, approved method differences, named Git refs | R8F31/33/34/35/42 |
| R8-53 | No-Python allowlist narrows to Spec Kit and required Ableton, planted violation/stale check | R8F03/35 |
| R8-54 | Default native CMake/CTest/CI no interpreter dependency | R8F27/35 |
| R8-55 | Final plain Markdown cleanup, canonical guides/runbooks/role amendments after stabilization | R8F43/44 |

### 9.4 Current 17 post-experiments sweep items — actual disposition

| Item | Revised scope | Contract |
|---|---|---|
| W01 | Zero-transport dry-run defect; explicit transport-spy and preflight before any real send | R8F39 |
| W02 | Research 446f59f2 reports E06/E29 serial comparison passed at SIDE_TIMEOUT 4000, identical run folders, blocker lifted; new runner ~2.5x slower (1961 s / 2574 s reported). Preserve result, optimize/verify normal gate rather than treating it as unresolved readiness blocker | R8F26/28/30/31 |
| W03 | Shared warning flags on independent oracle targets, no product links | R8F27/33/34 |
| W04 | MG-962 D16/D18 disposition based on actual review, close or supersede explicitly | R8F01/31/42 |
| W05 | Profile macOS pin-manifest timeout if still relevant; remove obsolete fixed-path check only when protected behavior mapped | R8F27/28 |
| W06 | MG-965 residual active Python T007–009/T013/T018 native closure | R8F35 |
| W07 | Album-bible output cap/truncation, cost/version review and negative tests | R8F39 |
| W08 | MG-896 actual exploratory findings and explicit status/disposition | R8F01/31/42 |
| W09 | Remaining native migration with independent parity and actual active census | R8F29–38 |
| W10 | Linux runner vs pin/runtime information, no obsolete RC1 path dependency | R8F27 |
| W11 | Old Mac branch not wholesale merged; authorized cherry-picks and separate owner deletion approval | R8F04/40 |
| W12 | Recorded call config/program mismatch refusal; independent mutation coverage | R8F31/39 |
| W13 | E31 B=C by-construction secondary estimand, research-approved definition and historical disclosure | R8F31 |
| W14 | E42 pair-fields validation, field-specific refusal | R8F31/39 |
| W15 | Long-input privacy redaction bounded and readable, adversarial performance/leakage | R8F10/39 |
| W16 | Repack landed; verify original named Git commit and manifests/SHA; native minimal fixtures keep every assertion/mutation group before prune; no new archive | R8F25 |
| W17 | Native pinned-environment mismatch refusal for approved study; actual live operator check remains mandatory in RC1, conditional pre-run candidate exception only if specifically authorized | R8F29/39 |

### 9.5 Original 60 documentation modernization rows — simplified plain Markdown disposition

| Old ID | Historical work label | Current contract or retired |
|---|---|---|
| DM-001 | Pin baseline | R8F01/05 |
| DM-002 | Reconcile decisions | R8F01 |
| DM-003 | Identify role ownership | R8F01/04 |
| DM-004 | Reconcile cleanup catalog | R8F05/43 |
| DM-005 | Protected boundaries | R8F01/04; live first-window only, privacy/rights retained |
| DM-006 | Documentation registry | R8F43/44; compact not new registry |
| DM-007 | Preservation schema | R8F02/32; existing refs no archive |
| DM-008 | Migration catalog | R8F07/43 |
| DM-009 | Publication schema | R8F36/43; future publication only separately |
| DM-010 | Archive/rollback policy | R8F02/45; ordinary Git rollback |
| DM-011 | Native target | R8F07/36/44 only useful existing native target |
| DM-012 | Git-tree inventory | R8F05/44 |
| DM-013 | Classification | R8F05/44 |
| DM-014 | Protected-path validation | R8F03/44; retire permanent paths, validate actual refs |
| DM-015 | Exact-byte verification | R8F02/32; original artifact digest where meaningful not prose freeze |
| DM-016 | Markdown links | R8F44 |
| DM-017 | Source references | R8F02/44 |
| DM-018 | Glob dependencies | R8F05/07 |
| DM-019 | Manifest dependencies | R8F07/29 |
| DM-020 | Unified graph | R8F05/07 |
| DM-021 | Spec discovery | R8F02 |
| DM-022 | Requirement extraction | R8F02/43; cited commits not active specs |
| DM-023 | Acceptance extraction | R8F02/24 |
| DM-024 | Plan/task extraction | R8F02 |
| DM-025 | Amendments | R8F02/01 |
| DM-026 | Ledger adapter | R8F01/02 |
| DM-027 | Gate adapter | R8F26/42 |
| DM-028 | Research adapter | R8F32/36 |
| DM-029 | Traceability graph | R8F02/36; small useful traceability |
| DM-030 | Deterministic serialization | R8F08/32 |
| DM-031 | Sphinx configuration | Retired: no Sphinx |
| DM-032 | MyST conventions | Retired: no MyST |
| DM-033 | Needs model | Retired: no Sphinx-Needs |
| DM-034 | Read-only staging | R8F44; plain candidate check, no renderer staging |
| DM-035 | Stable anchors | R8F43/44 |
| DM-036 | Library index | R8F43 |
| DM-037 | Governance volume | R8F43 |
| DM-038 | User manual | R8F43 |
| DM-039 | Composer handbook | R8F43 |
| DM-040 | Architecture volume | R8F43 |
| DM-041 | Technical reference | R8F43 |
| DM-042 | Requirements volume | R8F02/43 |
| DM-043 | Engineering handbook | R8F43 |
| DM-044 | Agent operations | R8F43 |
| DM-045 | Verification volume | R8F43 |
| DM-046 | Scientific volume | R8F36/43 |
| DM-047 | Evidence archive | R8F02/32; no archive project |
| DM-048 | Steering register | R8F01/43 |
| DM-049 | Role prompt composition | R8F01/43 |
| DM-050 | Editorial provenance checks | R8F44 |
| DM-051 | Migration planner | R8F07/43 |
| DM-052 | Migration validator | R8F44 |
| DM-053 | Rollback test | R8F02/40/44 |
| DM-054 | Approved migrations | R8F43 |
| DM-055 | Independent CI | R8F44; optional separate docs check |
| DM-056 | Publication security | R8F39/44 |
| DM-057 | HTML publishing | Retired: no HTML publishing project |
| DM-058 | PDF publishing | Retired: no PDF publishing project |
| DM-059 | Future Spec Kit workflow | R8F01/02 |
| DM-060 | Independent final audit | R8F44/45 |

### 9.6 Cleanup crosswalk

| Old CLEAN item | Disposition |
|---|---|
| 01–04 | Preserve useful MG-255 reader/discovery guidance, real provenance and review history in canonical content or ordinary Git references; R8F43/44 |
| 05 | One handbook/steering authority and ledger-derived status, no generated parallel round navigation requirement; R8F01/43 |
| 06–07 | Reuse and refresh actual inventory/path/dependency findings; R8F05/07/43 |
| 08 | Generated views may be ignored/deleted after consumers migrated; verify real source/consumers, no deterministic renderer project; R8F07/44 |
| 09 | Actual privacy, licensing, rights and release review, not blanket certification; R8F39/40/44 |
| 10 | Internal RC1 stays internal, later manuscript after qualified study, explicit publication approval; §7.3/P01–P12 |
| 11 | Superseded archive/live path restriction after X06, ordinary Git/existing authorized outputs only; R8F02/32/43 |
| 12 | Independent verification, links/schema/reproduction and rollback; R8F42/44/45 |

### 9.7 Musician-first U01–U30 and successor planning contracts

The five capabilities remain approved scope. Proposals I–R are conditional; the mapping does not reinstate all 30 as separately allocated features.

| Old ID | Objective | Disposition |
|---|---|---|
| U01 | Inventory exploratory MIDI by actual musical use and quality issues | X01–X03 |
| U02 | RC1 producer listening and import triage | X02/X03 |
| U03 | Research-to-product gap/decision matrix | X03/X05 |
| U04 | Musician journey, current UX and product capability audit | R8F05/06/23 |
| U05 | Music quality and artifact baseline | R8F06 |
| U06 | Independent SMF correctness contract | R8F11 |
| U07 | DAW export pack and common-origin clips | R8F12 |
| U08 | Actual DAW import matrix and capability profiles | R8F22 |
| U09 | Intent and actual-note constraint validation | R8F13 |
| U10 | Motif identity and lock-preserving transformations | R8F14/16 |
| U11 | Role-aware arrangement and phrase development | R8F17 |
| U12 | Groove, voicing and expressive control | R8F18 |
| U13 | Quality inspector and repair previews | R8F21 |
| U14 | Diverse alternative audition and compare | R8F14/20 |
| U15 | Quick inspiration offline workflow | R8F20 |
| U16 | Develop imported MIDI workflow | R8F14/23 |
| U17 | Beginner/professional progressive controls and accessibility | R8F23 |
| U18 | Musical regression corpus and negative controls | R8F24/37 |
| U19 | DAW interoperability and workflow tests | R8F22/24 |
| U20 | Creative feedback latency and export benchmarking | R8F28 |
| U21 | Experiment artifact/quality pipeline | R8F32/37 |
| U22 | Research-backed capability and preset selection | R8F19/37 |
| U23 | End-to-end producer and beginner pilot | R8F23/41 |
| U24 | Independent musical/DAW release qualification | R8F22/41 |
| U25 | Curated playable MIDI starter collection | R8F41 |
| U26 | Product readiness and evidence-to-feature review | R8F41/42 |
| U27 | Task-first documentation and reproducible examples | R8F43 |
| U28 | Prospective product-relevant experimental design | P01–P08 |
| U29 | Execute and analyze fresh study, deliver MIDI | P09–P10 |
| U30 | Second manuscript and product evidence update | P11–P12 |

### 9.8 Other active-plan IDs and post-study obligations

| Earlier group | Disposition |
|---|---|
| X01–X06 | Retained in §2.1; real RC1 accounting and internal write-up, no fictitious pass or count |
| L01 | R8F01, original MG-769 pass on own contract then supersede after X06 |
| L02 | R8F07/29, typed experiment definitions |
| L03 | R8F05/10, regex/readability census and targeted simplification |
| L04 | R8F07/42, no docs-dependent native paths |
| L05 | R8F08–10, beginner-readable native refactor |
| L06 | R8F09/30, obsolete wrappers after caller mapping |
| L07 | R8F40/42, independent walkthrough |
| L08 | R8F03, retire deleted-doc police in phase 2; prerequisite spec-reader migration R8F02 before deletion |
| M01–M04 | R8F29–31, typed direct native drivers, explicit modes, no Python emulation |
| M05 | R8F33–34, independent stats/theory |
| M06 | R8F36/38, only active offline and optional network utilities |
| M07–M09 | R8F31/32/35/37/42, driver closure, provenance, native-only rehearsal |
| P01–P12 | Preserved as separate research gates in §7.3, not part of the 33 current engineering contracts; no execution before qualified release and authorization |


## 10. Review and execution handoff

### 10.1 Open decisions and risks for the next review

The owner already chose refactor-first, hybrid migration, de-templating, actual host matrix, late drag/network and B/C plus planner direction. Do not reopen casually. Review the recommended implementation choices I–R and S–Z within approved scope; any material behavior or method change needs actual authorization. This rewrite chooses 33 canonical contracts rather than 34–35 by absorbing F29/F32 into F46 and F28 into F27; no loss of scope, actual feature count remains open. Review alias mapping and whether separation of any of these is useful without creating duplicate ownership. Review inherited acceptance cases shared by reference; preserve distinct variants and evidence even when executed together. Check for unintentional overgeneralization of duplicate cases. Add genuinely missing tests from actual code, not arbitrary numbers.

| Risk | Mitigation and review question |
|---|---|
| History loss | Reachability and actual artifact/build access before deletion; missing provenance blocks affected retirement, disclose irreproducible runtime. |
| Refactor-first delays music | Early F06 actual baseline, kit foundation after seams, paired musical changes later; do not postpone all research to end. |
| Kit becomes framework | Two layers, small operations and strict typed data, existing manifests/CLI, no DSL/GUI/service; measure new definition vs novel mechanism effort. |
| Build speed promise unsupported | Exact target/test critical path, Qt/core and token/cache effects, mapped assertions; no claim until measurement. |
| Circular gates | Staged F27/F35, F39/F46, F19/46, F41/43, late F22/F38 before final stabilization. |
| Oracle coupling | Independent authors/targets/algorithms/constants and goldens/parity/mutation before retirement. |
| Technical primary trivial or underpowered | Both B/C same locks, actual requested edit success, prespecified fair comparator and precision, narrow claims. |
| Owner feedback overburden | One manageable blind session per release candidate, no full corpus per commit, unavailable explicitly noted. |
| Cost/authority drift | Separate execution policy, exact budget reservations, no real calls before owner activation, no self-authorizing definitions. |
| Scope creep | Each actual feature cites approved contract and acceptance ID, actual gap/user value, small Spec Kit and clear non-goals; hundreds allowed only if justified. |

### 10.2 Copy-ready Claude Desktop independent review one-shot

```text
You are the independent MidiGenesis PM/engineering reviewer in Claude Desktop. Fetch latest Coastrnaut/MidiGenesis round8/refactor, main and research/paper; verify exact SHAs and actual repo state. Read the entire rewritten docs/lab/engineering/rounds/round8/round8-master-plan.md. Compare with your previous owner choices and feedback at c1c39ea2579ec5b2b4e0088b82828833aefc0905 and prior full AC casebook 30d0e0b9614659fcf5e3a5939eed11a31e047e4d. This is review only, no implementation, no new MG/RP IDs, no real paid requests, no holdout access, no main push/merge, no archive, no interference with RC1. No new permanent review file. Only update planning branch if explicitly asked.

Confirm OD-R8-1..9, A–H, original 35 decisions and actual latest owner selections. $1,000 RC1 exploratory (current approved shares/window unchanged), separate future $400 total paid-call cap, never run counts. Old holdout sealed; MG-769 original pass then successor, lighter first-freeze gate and X06, planning/census Dec13, implementation only after sign-off and authorization. RC1 permanently internal, existing private MidiGenesis-out authorized artifacts and SHA index, no new archive. Verify real latest readiness and spend/outputs without touching restricted material. MIDI-for-Ableton plan now located at main 36d8461e5850; verify actual authorized outputs if available and preserve distinction between its cumulative engineering-share cap and later study.

Challenge the 33 canonical contracts, alias map, retained 270 AC IDs, consolidated 29 brief table and shared eight scenarios, historical crosswalk, staged dependencies and single release checklist. Validate unique requirements not lost through shared execution and no artificial feature/test quota. Check that the broad native refactor, whole-repo census, beginner-readable C++20, round removal, safe bounded parsers, docs-independent machine resources, tests and build optimization remain mandatory. Verify actual code gaps, not just counts. Refactor-first; keep early experiment foundation after architecture seams; no musical changes disguised as parity. Fix current regenerateRegion edge collisions and potential partial mutation only after verified reproduction and approved spec, common B/C safety. Reuse existing brief_adherence, stems, workspace, MGL, Studio and strategy registry.

Focus on the reusable experiment kit F46: one mg_evidence-based tool, no duplicate F29/F32 runner or schema. Evaluate KIT-01..06, two-layer typed definitions/native operations, strict no-send and separate owner execution authority, existing journal/manifest reuse, genuine process boundaries, independent verification and blind listening, exact cost/time/recovery, versioning. Challenge the 42-entry hybrid retirement, actual historical artifact/build availability and assertion/mutation maps. What should survive from run/run-all, runner_checks, freeze-env, journal, poller, MG-752 scaffold and old per-entry suites? Review R1–R7 independence, required MG-721/theory parity, C42 and bootstrap dual check; retire unused methods only after actual consumers/evidence. Verify no generic DSL, scheduler, service or score-chasing.

Review four workflows and build isolation, actual CMake dependency changes and gate scope. Current mg_evidence lists 108 units incl 42 entry implementations; E06/E29 passed serial with ~2.5x slower new runner, and latest report confirms extended dry runs opt-in/off ordinary gate. Do not claim their entire duration as recurring gate savings. Propose specific baseline and after measurements for compile/link, critical path, fixture/process, Qt/core, cache hits, token wait, memory, exact full gate and time to new validated data-only experiment. Keep four build and three test tokens with gate priority; no CTest label-only optimization or silent test exclusion. Measure 2x feedback target and proposed full gate reduction, not promise.

Review the five approved musician workflows and seven standing quality tracks. Every intentional change produces actual before/after MIDI with independent checks. Use Ableton Live Windows and REAPER only as declared hosts (actual versions/availability); others unverified, late drag feasibility/optional network after preliminary qualification and before final stabilization. Owner blind listening on manageable representative release sample, no paid participants or AI listener, no universal aesthetic score. Keep experimental strategies and promote per task/version with actual evidence. No second DAW, plugin, trained model or cloud. Review whether simpler mechanisms achieve same value.

Review the B/C native plus optional D planner study: fair equal locks, primary actual requested edit success at brief-level, A technical control, fresh withheld set, prospective design/analysis/power/precision and failure accounting, independent methods, real owner/volunteer feedback and bounded claims, cap includes pilots/retries; no spending without separate approval. Verify sources and actual methods before claims, RC1 only internal rationale.

Verify safe spec deletion: migrate readers first, exact reachable ordinary merge ancestry, independent full clone and shallow native build, no archive/squash dangling refs. Plain Markdown last, hard <=39 union including paper and assertion outline, practical ~12–14; no Sphinx, no docs-dependent native build and only Spec Kit/required Ableton Python exceptions, move host script outside docs. No hidden prose. Verify phased F41 qualification/stabilization/readiness and F43 final editorial, no automatic main merge.

Deliver APPROVE / APPROVE WITH REQUIRED CHANGES / REVISE, exact verified snapshot and limitations, specific owner decisions preserved/conflicts, verdict on I–R/S–Z, simpler alternatives, actual code/evidence gaps, what is forfeited, dependency/traceability/case corrections, kit and measured build strategy, best musical/research next steps, and decisions requiring owner approval. Be critical, concise and concrete; do not increase plan size for its own sake. Do not claim unrun tests, auditions or peer review. No execution or main change.
```

### 10.3 Future implementation handoff (only after explicit approval)

After actual X06 and owner authorization, PM reloads live refs, ledger, role rules, this reviewed plan and real Spec Kit workflow. Reconcile main only in isolated branch, allocate actual cohesive MG features with predecessor, scope, expected/negative independent cases, reviewer, parity or intentional behavior change, evidence and rollback. Full Spec Kit branch workflow and reachable historical citations before cleanup; no main push. Perform refactor-first census/baseline/resources/utilities/layout/parsers, kit foundation, musical slices with actual MIDI, test/build/hybrid migration and independent oracles, full kit and security. Every feature handback records exact SHA, spec citation, actual commands/results/attempts/artifacts, reviewer, scope and limitations, unresolved blockers and rollback in existing ledger. No pass from proposed text. Respect tokens, no holdout or paid calls. Preliminary product qualification, late approved optional features, final engineering stabilization, final Markdown F43, final integration review and separate owner merge decision. Subsequent prospective study only with qualified release and separate protocol/cost authorization; continuous dev evaluation remains reusable, not perpetual freeze.

## 11. Independent PM review of the 11b22a6ef rewrite, owner compromise and questions for ChatGPT (2026-12-09)

**Marked review.** This section is the Claude PM's independent review of the rewrite at `11b22a6ef545`, recorded at the owner's request. It does not rewrite §1–§10. Where it conflicts with them, the owner directions quoted in §11.1 govern. Planning only: no implementation, MG IDs, paid calls, holdout access, deletion or main merge.

**Snapshot reviewed:** round8/refactor `11b22a6ef545`, main `3190b5597e03` (the RC1 candidate) and research/paper `a3c34cad1c20`.

**Evidence and its limits:**
- Source inspection at the candidate, plus file counts.
- Per-test timings from the candidate gate log MG-963/20261209T185826Z (2,007 tests; build-release 57 s; test-release 2,257 s wall at `-j 24`).
- No build, test run, DAW session or listening was done for this review. Every saving below is an estimate until R8F27 measures it.

**Verdict: APPROVE WITH REQUIRED CHANGES.**

### 11.1 Owner direction (PM session, 2026-12-09 ~15:30 EST, verbatim)

"compromise about 50% and mark your review, also prioritize getting the tests speed and build time fixed first so development moves faster. figuure out what can be done about the slow tests, can we retire them, what is the plan, consider this mark your review and think of other questions for chagpt to review. the goal is to create an excellent musical instrument in c++ for others to enjoy, think of how this can be achieved to create awesome import ready midi files for song creation."

How this section applies it:
- About half of the review's recommendations are **adopted** as required changes (§11.3).
- The other half are **proposed** for ChatGPT to weigh, and are not adopted (§11.4).
- Test speed and build time become the **first engineering work after X06** (§11.2). This is still refactor-first, starting with the part of the system that slows every other change.

### 11.2 Speed first: what makes the gate slow and the plan to fix it

**Measured on the candidate gate:** tests, not compilation, dominate. The warm Release build took 57 s; the tests took 2,257 s wall. Summed test-seconds by family:

| Family | Tests | Test-seconds | Share | What it protects |
|---|---|---|---|---|
| research.r6_e* (RC1 entry dry runs) | 76 | ~4,640 | ~31% | that the 42 RC1 entries run; each step starts real programs through the experiment runner |
| research.r7_equiv_* | 64 | ~3,710 | ~25% | that the C++ ports equal the retired Python (a one-time migration proof) |
| research.r7_runner_slim | 1 | 447 | 3% | the slim runner against the pre-MG-963 runner (one-time) |
| governance.r6_* and r7_* | 208 | ~2,310 | ~15% | a mix of real safety checks, oracle parity and document/path/hash policing |
| governance.temp_leak | 1 | 271 | 2% | that tests leave no temp files; it re-runs about 18 other tests to check this |
| cli | 300 | ~1,220 | ~8% | product CLI behavior (one process per test) |
| core | 514 | ~630 | ~4% | product core |

- The critical path is set by single long tests: `r7_equiv_e15` takes 991 s, and six tests take about 450 s each (`r6_e15_entry_1..4`, `r6_e04`, `r7_runner_slim`).
- Shrinking compiled units (the 42 entry files in mg_evidence) helps the build, but it is not where gate time goes.

**Can they be retired? Mostly yes, after X06, in three tiers.** Nothing changes before X06: the RC1 candidate is frozen, and test registration is a build input.

| Tier | Action | Suites | Condition | Estimated effect |
|---|---|---|---|---|
| A. Move out of the default gate | Relabel into the research-qualification preset (reversible), then delete in R8F24/F31 once replaced | research.r7_equiv_*, research.r6_e*, research.r7_runner_slim | X06 signed off; the candidate gate MG-963 is the last full run of record; each suite gets a disposition row (invariant protected, where it now lives, last commit) approved by research | ~8,800 test-seconds (~59%) leave the default gate; critical path falls from 991 s to ~271 s |
| B. Keep the check, make it cheap | Rewrite as a native or in-process test with one real process-boundary case kept | temp_leak (check leftovers once in a cleanup fixture after the suite, no reruns), journal kill points x4 (~360 s), stats and theory parity (small golden subset in the gate, full parity in the research preset), repo_check self-tests | The same assertions and mutation groups, mapped before and after | Critical path falls to about 100–150 s |
| C. Retire document policing | R8F03 classification: keep safety, oracle and test-honesty checks; retire path, text and hash checks on documents that are being removed | the policing part of governance.r6_/r7_ | Critical readers migrated first (R8F02/F07) | Several hundred test-seconds, plus less churn on every document edit |

**Survivors that must be kept** as small native tests before Tier A is deleted:
- E08 kill/restart and no duplicate send;
- E17/E43 call configuration and program provenance;
- E42 pair fields;
- E51/E52 oracle consumers;
- attempt lineage and artifact hashing;
- one representative end-to-end dry run per runner path.

**Target:** the full gate goes from ~45 min to roughly 10–15 min wall, and the developer feedback loop (`ctest` on affected labels) to a few minutes. Both are estimates; R8F27 measures before and after on the same host, with clean and warm builds.

**Build time.** Warm builds are already fast with sccache. The remaining work:
1. Split `MIDIGENESIS_BUILD_TESTS` into product, test and research-tool options, so a product or developer build does not compile mg_evidence (109 units) or research-only targets.
2. Move `real_validation` out of the `mg_qt_tests` test program into its own small paid-run program. Today's freeze had to add the test program to what it builds and fingerprint the Qt Multimedia libraries it loads.
3. Measure configure time (39 s, plus 7 s for core) and the incremental rebuild after a leaf `.cpp` or header edit.
4. Measure the cold build once, so the sccache benefit is known rather than assumed.

**Speed-first phase order (replaces the phase-4 placement of early F27 work):**
1. X06.
2. R8F01/F02 (only what the speed work needs).
3. R8F05/F06 census and timing baseline (per-family test-seconds, critical path, configure, warm/cold/leaf rebuild).
4. Tier A relabel, then the build option split.
5. Tiers B and C.
6. Measure again.
7. The rest of refactor-first (§2.2 phase 2A onward).

### 11.3 Adopted as required changes (owner compromise, about half)

| # | Change | Reason |
|---|---|---|
| A1 | Speed-first phase as in §11.2, including Tier A right after X06 | Tests dominate; every later feature waits on the gate |
| A2 | Resolve the selection contradiction. R8F03-AC03/AC04 and R8F26-AC01..03 assume a dependency cache, while §4.1 and R8F27 say there is no selection cache engine. Selection uses a map from paths to existing CTest labels, with a full-run fallback when unsure; rewrite those cases accordingly | They cannot both hold |
| A3 | Correct the code facts in §1.3, R8F14 and R8F20 (see the notes below the table) | Avoids building what exists and fixing what is not broken |
| A4 | Paid execution gets its own small program (R8F39/F46), not the Qt test program | See item 2 of the build-time list in §11.2 |
| A5 | Before the $400 study registers its primary, run a free native pilot of B vs C on development briefs and measure how often the arms disagree. If both nearly always succeed (disagreement under ~10% of briefs), choose blinded preference or the continuity measure as primary | A ceiling-level technical endpoint cannot separate the arms |
| A6 | Start the development corpus with 9 briefs, then expand by need: the five MIDI-for-Ableton genres (lo-fi, pop, R&B, rock, trap), DEV-07 (3/4), DEV-20 (7/8), DEV-23 (imported chords) and DEV-24 (imported hook) | Covers the main genres, meter edge cases and user-owned material at a small cost |

Code facts for A3:
- **The "partial change across tracks" defect does not occur in the current callers.** `StudioDocument::apply` (src/gui/document.cpp:342) edits a copy and commits only on success, and `variant_jobs.cpp:347` regenerates on a copy. Keep a function-level contract test; this is not a defect fix.
- **The overlap defect is real.** `regenerateRegion` (src/generators/edit.cpp:127) keeps locked notes inside the region and notes that start before it and sustain into it, then adds new notes with no same-pitch overlap check.
- **Alternatives already exist** (`variant_jobs`, `compare_dock`, `candidate_decisions_panel`), and so do motif transforms (`motif_transforms.cpp`). R8F20 and R8F16 are audit-and-extend work.
- **The kit's named-operation layer largely exists.** `GeneratorRegistry::builtin().run(strategy, input, seed)` plus the existing metrics, behind a thin adapter, gives data-only comparisons over the existing strategies with no new C++.

### 11.4 Proposed but not adopted: for ChatGPT to weigh

| # | Proposal | Trade-off |
|---|---|---|
| P1 | Refactor subsystem by subsystem, starting each subsystem's music work right after its own refactor (order: evidence/kit, then generators/edit, export/DAW, analysis, arrangement), instead of one global phase 2A | First musical results come weeks earlier; more interleaving to manage |
| P2 | Contracts 33 → about 30: drop R8F38 (network research utility, no musical value), fold R8F36 into R8F43, merge R8F05 with R8F06 | Less scope and overhead; literature lookups stay manual |
| P3 | Keep the 270 acceptance IDs as a traceability index only. Features select cases by protected behavior; retired subjects get one-line dispositions; rewrite the merged cases too vague to test (several R8F26/F28 rows) | Less ceremony; needs care not to drop unique variants |
| P4 | Retire specs by triage: a feature that passed and still has tests → its requirement lives in the tests plus one line in the reference doc; a retired subject → Git history; only unclear cases get a person's review | Makes the cut from 1,095 Markdown files (934 under docs/lab), 2,837 files under docs/ and 1,143 spec folders to under 40 feasible |
| P5 | Move curated default first-song recipes per genre (Q11, R8F19) early, seeded from the RC1 and MIDI-for-Ableton outputs | The default song is the biggest lever on first impressions |
| P6 | Drop drag-to-DAW instead of keeping it as a late option | Standard file export works in every host; drag adds platform risk |

### 11.5 Import-ready MIDI: what "awesome" should mean (input for ChatGPT)

The instrument succeeds when a producer drags the file into a DAW, assigns instruments and keeps working. Proposed export profile, to be checked against the real hosts in R8F22:
- SMF format 1, a fixed PPQ (480 or 960), tempo, time signature and key at tick 0, and section markers;
- one named track per role, with one instrument per track and stable channel assignment;
- drums on channel 10 with a GM mapping, and an optional Ableton Drum Rack layout;
- bar-aligned start with leading silence preserved, and loop and section lengths in whole bars;
- per-section clips and per-track stems with a common origin;
- clean note pairing, with no overlapping same-pitch notes and no hanging notes;
- expression written as velocity and optional CC1/CC11 and pitch bend only when declared, with a "quantized, plain" export option for producers who add their own feel.

Musical levers likely to matter most per engineering week, for ChatGPT to rank:
- bass/kick and role coordination;
- section contrast and transitions (fills, pickups, drops);
- motif recurrence and development;
- voice leading and chord voicing spread;
- velocity shape and accents;
- groove templates per genre;
- meaningful alternatives that differ in feel, not only in notes.

### 11.6 Questions for ChatGPT's next review

1. Check the §11.2 tier assignment test by test. Which invariants in research.r6_e*, r7_equiv_*, r7_runner_slim, governance.r6_/r7_ and temp_leak must survive, and what is the smallest native replacement for each? Is any suite wrongly placed in Tier A?
2. Is the speed-first phase correctly ordered against R8F01/F02, R8F03 reader migration and R8F31 retirement? What is the earliest safe point to relabel Tier A after X06?
3. What exactly should R8F27 measure first (configure, warm/cold/leaf rebuild, per-family test-seconds, critical path, token wait), and what realistic full-gate and feedback-loop targets follow from the numbers in §11.2?
4. Should the build option split be three options (product, tests, research tools) or two? Which targets belong in each?
5. Weigh P1–P6 and recommend which to adopt.
6. Propose the concrete import-ready export profile (§11.5) and the host checks that prove it in Ableton Live (Windows) and REAPER. Which defaults differ by host (drum mapping, markers, PPQ, CC)?
7. Rank the musical levers in §11.5 by expected benefit to musicians per engineering week, and name the first three kit experiments that would test them on the 9-brief corpus.
8. What makes the first offline song enjoyable within a minute: which default recipes per genre, and what should a musician hear first?
9. Is the kit adapter over `GeneratorRegistry` enough for data-only experiments, or which operations (edit, arrange, export, evaluate) need native operation IDs from the start?
10. Is the A5 pilot rule the right safeguard for the study's primary, and what primary would you choose if technical success hits a ceiling?
11. Should expressive data (micro-timing, CC, bends) be on or off by default for DAW users, and how should the "quantized, plain" option be exposed?
12. Which acceptance cases and contracts can be cut without losing anything a musician would notice?

End of planning candidate. No execution, spending, deletion, integration or publication authorized by this text.
