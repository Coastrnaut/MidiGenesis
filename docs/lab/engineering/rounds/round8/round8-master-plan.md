# MidiGenesis Round 8 — musician-first engineering and continuous musical research master plan

**Review candidate, 2026-12-09 | Branch: `round8/refactor` | Planning only**

**Mission:** deliver an original, expressive, enjoyable, reliable, fully documented local-first MIDI composition system which makes useful editable music for real digital audio workstations (DAWs). Research is a recurring mechanism for improving that music, not the product's reason for existence. Round 8 is a cohesive reengineering effort with musical deliverables at every relevant milestone. The first exploratory paper is permanently internal; the subsequent publication-quality study tests a focused question against independent evidence. Neither a passing build nor a statistically significant technical result, by itself, proves that people enjoy the music.

**Authority:** this rewrite is submitted for independent Claude Desktop PM/engineering review. It incorporates owner decisions already recorded by Claude, and proposes improvements from the subsequent ChatGPT review. Proposed enhancements do not revoke approved scope, constitute new MG/RP features, authorize implementation, spend, delete, publish, access the sealed holdout, or merge to main. A PM review is not an execution approval. All actual repository changes outside this planning file require the authorized session's ordinary workflow. In particular the current RC1 campaign remains operationally controlled by its own accepted freeze and runbook. This document is not a live-run instruction or a machine input.

## 0. Read this plan efficiently

This is one master plan, not a new documentation hierarchy. Sections 1–7 establish the operative planning policy, decisions and evidence rules. Section 8 defines the proposed consolidated engineering contracts; section 9 specifies a candidate musical development corpus; section 10 defines experiment methods and the ongoing research loop. Section 11 provides independent verification, product qualification and final documentation handoff. Section 12 maps previous planning inventories to successor contracts so none disappear silently. Section 13 contains the copy-ready review-only prompt for Claude and the future implementation prompt to use only upon approval. All detailed examples are proposed designs and hypothetical fixtures, not measured results. Case IDs are planning IDs, not active test names. The agent implementing a contract must confirm existing names and capabilities first; do not manufacture command-line interfaces merely because pseudo-commands or artifact names appear here. Paths and schema names proposed here are illustrative until approved in the corresponding Spec Kit contract.

**Review and owner selections of 2026-12-09 are in §14 (the reusable experiment kit amendment for ChatGPT review is §14.10); they govern conflicting text below (decision H).** A reader deciding whether to approve should start with §§1–3 and the decision review in §13. Engineering uses §8 as its initial contract inventory and the relevant §9/§10 cases. Research uses §§4, 9, 10 and the holdout boundary. The PM uses §§2, 6, 8, 11–13. A future reader should eventually need only the final Markdown library; this large plan is temporary and will be merged into or pruned from the active tree during final documentation cleanup. Its history remains reachable in Git.

## 1. Snapshot, authority and scope

### 1.1 Verified starting point

- Previous reconciled planning commit [441f1616a55a](https://github.com/Coastrnaut/MidiGenesis/commit/441f1616a55ae18259a028f248c8ce67bd40f376).
- Claude-reviewed owner-decision plan [66aa81250b51](https://github.com/Coastrnaut/MidiGenesis/commit/66aa81250b511aa7d9ed889a0a2d43ee17fa00cc) is the authority baseline for this rewrite. Its 140,026-character source is retained in ordinary Git history. The previous plan, historical tables, old paths and approval codes are traceable there. No new archive system.
- Reviewed main [d477a50408c3](https://github.com/Coastrnaut/MidiGenesis/commit/d477a50408c34717d60576c90b9ffc6bac817763); reviewed research/paper [a1ceb76f6b54](https://github.com/Coastrnaut/MidiGenesis/commit/a1ceb76f6b542d0f353fdc9ebc4cc77f48d55764), refreshed at [446f59f233bd](https://github.com/Coastrnaut/MidiGenesis/commit/446f59f233bddd459f0c0c7738e665ac8b3b9a0a). Research branch was read, not merged. The earlier reconciliation incorporated 42 main-side commits; the branch was zero behind at that snapshot. Re-read branch tips before every future allocation; no stale snapshot is a current gate.
- The README reports 292 strategies, 57 genre profiles, 129 MGL constructs, 124 metrics and 80 MCP tools. The product has a Qt-free C++20 core, Qt Widgets Studio, CLI, MCP, workspace tools, versioned revisions, alternatives, a multitrack piano roll, offline generation, optional local/remote AI planning and MIDI/per-track MIDI/MusicXML/WAV exports. These are repository-reported counts and capabilities, not freshly measured quality or verified release readiness. Existing functionality must be audited before adding anything.
- The reviewed ledger contained 993 features (918 pass, 3 blocked, 72 pending), MG-769/965/976–982/896 pending and MG-993 pass. Actual statuses can change. Merged code and reported targeted passes do not equal a ledger pass. Do not edit historic results to make a dashboard look tidy.
- Main's manuscript describes 183 accepted recorded model plans from 229 cells, narrow deterministic replay, overlap losses and parser/metric issues; explicitly no listening-study or comparative model-quality conclusion. Those observations motivate independent review and musical improvement, not marketing proof.
- No full local checkout, build, code census, DAW operation, human evaluation or fresh experiment was performed in this rewrite. Source-specific statements are based on pinned repository material reviewed earlier and must be checked by engineering. Proposed numerical targets, test cases, corpus briefs, sample-size calculations and recipes are illustrative until prospectively approved. No actual human study, release, integration, or external peer review is claimed.

Primary repository source register (pin every URL; do not treat source paths as permanent):

| Source | What to reconcile |
|---|---|
| [README and capability summary](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/README.md) | Current product surface, local-first posture, license, release caveats |
| [Professional Studio guide](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/guides/professional.md) | Existing Create/Edit/Arrange/Review, locks, transport, alternatives, revisions, expression, export |
| [AI composer guide](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/guides/ai-composer.md) | Modes, consent, budgets, provider routing, recovery, local/offline fallback |
| [Engines](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/guides/engines.md) and [MGL](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/mgl/README.md) | Strategy families, genre profiles, theme/harmony/section/patch semantics, existing examples |
| [Sample compositions](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/samples/README.md) | Reproducible four samples; no listening-study claims |
| [Main manuscript](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/lab/paper/manuscript.md) | Exploratory paper input, limitations, audit findings |
| [Engineering steering](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/lab/engineering/steer.md) | Operator boundaries, D06 decisions, D08 ambiguity, known no-send defect |
| [Current sweep W01–W17](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/lab/engineering/rounds/post-experiments-sweep.md) | Deferred engineering, explicit exception for W17 before candidate only |
| [Operator contract](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/lab/engineering/rounds/round6/operator/operator-contract.md) and [MG-769 amendment 001](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/specs/769-mg-769-evidence-build-freeze/amendments/001.md) | Current first-freeze safeguards, not perpetual Round 8 policy |
| [Baseline readiness note](https://github.com/Coastrnaut/MidiGenesis/blob/a1ceb76f6b542d0f353fdc9ebc4cc77f48d55764/docs/lab/round7/baseline-readiness-note.md) | Research's 12:05/12:19 rulings; template, not a signed note |
| [Inventory draft](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/engineering/rounds/round8/round8-inventory-draft.md), [inventory review](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/round8/inventory-review.md), [oracle independence](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/round8/oracle-independence.md) | 55 migration rows, R1–R7, historical exact contracts superseded where approved |
| [Documentation modernization](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/process/documentation-modernization.md) and [cleanup](https://github.com/Coastrnaut/MidiGenesis/blob/8c8c47bc2b77ab8ec3ad8ffafe273ef216241b84/docs/lab/clean.md) | Original 60 DM rows and cleanup keys; renderer and archival scheme superseded |
| [CMake root](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/CMakeLists.txt), [source CMake](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/src/CMakeLists.txt) | Existing Qt-free/Qt split, design token/icon document reads, tool coupling |
| [Evidence entry parser](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/experiments.cpp), [runner checks](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/runner_checks.cpp), [run steps](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/run_steps.cpp) | Replace Markdown registrations, implicit modes and Python-style context emulation with typed native contracts |
| [Privacy](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/src/ai/privacy.cpp) and [no-Python check](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/repo_check/checks/no_python_tooling.cpp) | Bound redaction and simplify large round/path-specific governance without weakening security |

### 1.2 Approved owner decisions — unambiguous current policy

The 12:05 EST owner correction says the figures are $1,000 and $400, not run counts; current freeze and pre-Dec-13 runs are exploratory; then full reengineering, documentation deleted/pruned/rewritten with history in Git, fewer than 40 total including outline and paper; then a new $400 study and simpler experiment code. Claude's reviewed commit explains that [revert 47f7c4d66](https://github.com/Coastrnaut/MidiGenesis/commit/47f7c4d66b4188fc1ae34d68d125330905ea4ecf) removed the lead's write-up of [20f8b943d](https://github.com/Coastrnaut/MidiGenesis/commit/20f8b943d4fe0632e3c5d96b1868cff999b36ed7) so the owner could commit plan text from the owner's own session; it did not rescind the correction. This account is recorded by the PM, not independently reconstructed from personal conversations. Do not revive the earlier run-count interpretation.

| ID | Owner-approved ruling (from Claude's §1.2) | Implementation consequence |
|---|---|---|
| OD-R8-1 | Old holdout stays sealed; MG-776 holdout entries skipped in RC1 | No read, search, unseal, copy, summarize, replay, hash-by-opening, or use of its backup by Round 8 engineering; respect actual authorization |
| OD-R8-2 | .mid/raw run outputs gitignored with SHA-256 index and sent to private MidiGenesis-out after runs | Outputs are research artifacts, not active source documentation; do not create a new archival repository; preserve access rules |
| OD-R8-3 | Lighter check replaces A/B/C: candidate gate, three green CIs, research readiness note, PM GO, then freeze | Note is completed on exact candidate; no retroactive pass, no old certificate dependency |
| OD-R8-4 | MG-769 pass on its own spec T015–T023, including freeze-env committed, when accepted; then superseded by successor phase 0 | Never mark pass merely because obsolete; keep ledger lineage and original proof |
| OD-R8-5 | Spec Kit feature records count; full workflow in each feature branch, specs removed before merge, ledger cites commit; main no specs/ folders | Migrate readers and establish permanent Git ancestry of the cited commit before deletion; ~1,143 folders and 10,637 files reported, remeasure |
| OD-R8-6 | Planning/specs/census start Sun Dec 13; implementation after X06 sign-off | Review-only now; planning does not permit implementation or build-input changes in the window |
| OD-R8-7 | RC1 write-up permanently internal; later paper uses it only as design rationale | No confirmatory pooling or automatic public release of internal results |
| OD-R8-8 | $400 covers all future paid calls, pilots/retries; local Qwen outside it | Track actual authorized spending, reserve worst-case cost before dispatch, no implicit extra budget |
| OD-R8-9 | Research may propose extra exploratory arms before Sat Dec 12 noon EST within remaining caps, each owner-approved | No automatic new arm, no cutoff extension, no new calls from this plan |

| ID | Approved PM review decision | Operative interpretation |
|---|---|---|
| A | Plain Markdown; about 8–12 files | Final practical budget about 12–14 total including root governance/license files; maximum 39 total, not a quota. No Sphinx, MyST, Sphinx-Needs or renderer implementation. |
| B | .specify and .claude templates/skills are tool configuration; test Markdown deleted/structured | Do not disguise human docs as config; preserve essential explanations in source comments or canonical handbook; count ordinary documentation elsewhere |
| C | Replace quotas >=250 strategies, >=100 metrics, 20 role profiles with promoted curated sets; rest experimental | No arbitrary numbers or deletions for cosmetic reduction. Existing usable generators remain accessible or explicitly retired with evidence. |
| D | About 45 consolidated Spec Kit features from ~235 packages | Planning estimate, not a cap; split mixed contracts when justified; retain traceability and no duplicate work |
| E | Five core product capabilities | Scoped regeneration, loop-to-song, real DAW roundtrip/SMF1, small inspector, curated presets; continuous musical evaluation and contextual control proposed as cross-cutting acceptance, not a sixth approved major UI system |
| F | Technical primary endpoint; owner/volunteer human evaluation only | Preserve approved technical comparison; propose a stronger baseline/continuity endpoint for review; no paid participants, AI stand-ins or unsupported population claim |
| G | Retire checks policing deleted/superseded docs in phase 2 (L08) | Pre-deletion reader migration required; classify each check by the behavior it protects; later remove purely obsolete checks, not critical assertions |
| H | Latest owner decisions govern inconsistent older text | This rewrite deliberately removes conflicting active instructions rather than asking agents to interpret stale directions |

Earlier 35 approvals remain operative where not superseded. Comprehensive architecture, isolated branches, strict refactor parity, resource priority, evidence-preserving test consolidation, native governance, build measurement, independent statistical/theory oracles, separate opt-in network research, security, role-specific review, final editorial migration, and explicit owner merge approval remain. Historical freeze path locks, frozen Python exception, separate archives, old run counts, renderer publishing project and unbounded strategy/metric quotas are superseded. D06 technical integrity and independent review remain; D08 codes stay unmapped and not invented. Owner direction supersedes prior text only within its actual scope. No automatic publishing, branch deletion or paid requests. Research's independent review does not substitute for explicit owner release approval.

### 1.3 Proposed refinements I–R — for Claude review and owner decision

These are recommendations from the latest independent review. The five approved capabilities remain the scope spine. Integrate cross-cutting requirements without adding unnecessary UI, services or a second engine. Where a refinement changes product behavior, experiment design or governance, PM must obtain the relevant approval before executing.

| Proposal | Recommendation | What would be lost if rejected | Low-complexity alternative |
|---|---|---|---|
| I | Continuous native musical research loop as recurring practice | $400 study may become a one-off tool and no routine musical quality feedback | Extend existing mg_evidence and analysis commands, not a new framework |
| J | Preserve useful experimental strategies; promote by purpose/evidence | Rare musical strengths and future research options disappear | Stable experimental catalog, retire only with caller/compatibility/quality proof |
| K | Versioned musical recipes combining roles, form, rhythm and expression | Users choose algorithms without a coherent musical outcome | Use existing genre profiles/MGL with data-backed role coordination |
| L | Separate music quality engineering from UX work | Clean GUI can mask weak compositions | Each vertical slice includes actual before/after MIDI and independent technical checks |
| M | Add basic lock-and-replace and context-aware comparison to subsequent study | Primary scoped-vs-unrestricted comparison may merely prove locks by construction | Technical preservation gate remains; prespecified continuity contrast among lock-respecting methods |
| N | User-supplied MIDI development as core task | Repeated real producer workflow deferred; generator only helps blank slate | Import, choose scope, lock, accompaniment/extend using existing APIs |
| O | Groove, expression, thematic development, transitions as acceptance within loop-to-song | Correct but mechanical or disconnected tracks | Simple deterministic transformations and musical fixtures, not trained models |
| P | Evaluate low-complexity direct MIDI drag transfer; defer plugin | Friction going from Studio into DAW | Standard file export/reveal remains reliable fallback, no promise of every host |
| Q | Versioned development music corpus and musical regression | Tuning and curation become anecdotal; regressions missed | Compact structured briefs, native fixtures, no output dumps in docs |
| R | One internally consistent plan with traceable consolidated contracts | Ambiguous old instructions and duplicated work | Canonical decision table, explicit dispositions, one-shots consistent with it |

Do not infer approval of I–R from the request to write this review candidate. If Claude identifies a superior narrower solution, preserve the musical outcome and present the alternative. Owner approval is required for substantive scope changes. All examples in subsequent sections show how these proposals could be implemented if accepted; mark mandatory approved contracts separately from proposed enhancements. Review decisions A–H are not reopened by accident.

### 1.4 What we deliberately forfeit and how to manage it

Plain Markdown forfeits a dedicated searchable Sphinx site, autogenerated documentation relations and packaged PDF manuals; it does not forfeit accurate linking, discoverability or evidence. Use GitHub-rendered Markdown, a concise index, anchors, source-linked tables, and optional simple reference output from authoritative code/config if demonstrably useful. No compulsory renderer. Avoid giant dumped API descriptions; prefer concrete examples and canonical schema references. If real users need a site later, separately approve a deployment-only tool without coupling build or research.

Deleting feature spec trees forfeits immediate browsing of requirements in the working checkout. Preserve the original commits through ordinary merge ancestry; the ledger references exact commit, path, digest and review result. Build in a shallow checkout must work without those historical files; an optional historical evidence audit can require history and fail with an actionable missing-object message. Verify reachability in a new independent clone, including a squash-merge negative case. Do not use dangling object hashes or remote branch names as permanent references. Do not introduce a separate archive, duplicate docs, hidden compressed prose or extra repository. If a branch cannot be preserved through ordinary merge ancestry, defer deletion and resolve governance explicitly. A normal CI gate must not silently fetch private history.

Consolidating 235 planning packages into ~45 contracts forfeits some one-task-per-spec granularity but reduces agent orchestration. Retain specific acceptance IDs, small commits and predecessor graph inside each feature. Do not group unrelated algorithm changes, test reorganization and governance mutation under one vague feature. Track real complexity and split when necessary. Four-digit MG ID support must precede allocation. The agent's context reset uses immutable ledger references, not an assumption that all work before a date completed.

Curating ~30 promoted strategies forfeits the appearance of a feature-count race. It can improve discoverability but may hide unusual musical options. Use role- and style-specific promotion, experimental access, transparent fallback, compatibility for persisted recipe/strategy IDs, and explicit retirement decisions. Do not remove rarely used algorithms solely for being unpromoted. Measure actual duplication or defects, and separate removing a UI quota from removing working source.

Five capabilities limit simultaneous UX projects. Forfeit a new DAW plugin, elaborate visualization, cloud library, social platform, trained preference model and sprawling controls for Round 8. Keep the valuable underlying behaviors (motif identity, editable scoped alternatives, coherent arrangement, expressive phrasing, and import/export). Proposed direct drag transfer is only a small feasibility slice with ordinary file fallback. Do not build a DAW. Audio rendering is audition, not a complete mixing/mastering engine or guarantee of production quality.

Technical-primary publication keeps cost controllable and claims defensible; it forfeits a strong broad claim that MidiGenesis makes better music for all musicians. Preserve a modest real owner/volunteer exploratory listening and production task; never substitute synthetic AI ratings or represent owner preference as population evidence. A nontrivial comparator with equal locks matters more than a large run count. The music is a product outcome independent of whether the paper proves superiority. If the evidence is insufficient, qualify the claim and improve the next release.

Retiring old governance is not permission to remove a security check, independent oracle or negative case merely because it reads a deleted document. Preserve behavior, replace a prose dependency with a machine-authoritative invariant, then remove the obsolete path check. The before/after test map and independent mutation evidence are the review artifact.

## 2. Research lifecycle and sequencing

### 2.1 Current RC1: exploratory, still controlled

Do not begin implementation before X06. The owner-authorized paid window closes Sat Dec 12 at 23:59 EST; new exploratory arms may only be proposed by research before noon that day within actual remaining caps and separately approved. The $1,000 overall figure is not a new key allocation; existing per-arm and per-key limits, actual charges, consent and expiration govern. No spending merely to exhaust a budget. Planning/specs/census may start Sun Dec 13; implementation only after X06 sign-off. This document's drafting is planning review only, not pre-window feature preparation or build-input change.

The lighter check is an ordered sequence: pin exact candidate SHA; candidate gate; three green CIs on that SHA; completed research baseline-readiness note; PM GO; accepted first MG-769 freeze. Complete MG-769 T015–T023 including freeze-env record on its own contract before pass, then supersede in phase 0. No old A/B/C certificate requirement. Do not infer the template is signed. If the candidate changes, gate and readiness evidence must refer to the actual candidate, not an earlier SHA.

Maintain dedicated detached execution worktree, recorded frozen mg_evidence/poller/observer/build, explicit bin-root, clean before/after class paths including ignored files, no bytecode residue, no enclosing-repository Git reads, TEMP/TMP/TMPDIR outside all repositories, and no runtime/toolchain updates during the window. Never walk the checkout parent or the holdout backup. Rerun freeze-env into a temporary path outside every repository before each run; compare pinned interpreter hash/version/isolation, CRT/math runtime, compiler/make program, root HEAD, evidence-build hash; named mismatch or failed rerun => not_run/environment_mismatch and record field differences. Report-only fields remain informational; reproduce reports run_environment separately. W17 (native in-run comparison) is currently a queued task, not implemented enforcement; may land before runs only by explicit authorized same-candidate gate, never a separate window change. Follow operator contract section 8 and actual research readiness note. Do not use real_validation fullsong --dry-run yes as a no-send probe; it was reported to send real requests. Use verified mock/zero-transport mechanisms and authorized run procedures. Existing runbooks control actual commands, not this plan.

Holdout remains sealed; skip MG-776 holdout entries. Do not broaden a corpus scan or artifact audit into restricted material. Keep registration and analysis fixed during this first window; append only approved deviations; label every observation exploratory. Same-machine reproducibility and precise provenance are useful even for exploratory work. No hidden provider substitution or uncertain-outcome retry. RC1 can yield useful MIDI without providing confirmatory evidence of music quality.

Source reconciliation: repack [87f1272dae](https://github.com/Coastrnaut/MidiGenesis/commit/87f1272dae) reports 23 entries, 14,538 blobs and 14,784 files equal by name/hash, 76.4 MB→10.6 MB and 14,807 files→23 manifests + 23 tar.gz fixtures. Do not repeat it. Existing fixtures are test inputs, not a newly created historical archive. Future minimal C++ fixtures must retain mutation groups and assertion coverage before removing packed copies; cite their current named Git revision and manifests in equivalence evidence. [88f7998eec](https://github.com/Coastrnaut/MidiGenesis/commit/88f7998eec) supplies a 4000 s E06/E29 serial comparison override while registered default stays 1500. The subsequent [research readiness-matrix update 446f59f233bd](https://github.com/Coastrnaut/MidiGenesis/commit/446f59f233bddd459f0c0c7738e665ac8b3b9a0a) reports the comparison PASSED on Dec 9, identical run folders, E06 1961 s and E29 2574 s, new runner about 2.5x slower, blocker lifted. Treat this as reported evidence, not a fresh run by this review; preserve it, investigate the remaining performance gap and verify ordinary gate scope rather than repeating or treating the resolved comparison as pending. [d477a50408](https://github.com/Coastrnaut/MidiGenesis/commit/d477a50408c34717d60576c90b9ffc6bac817763) supplies actual CMake target path for observer in Qt-free core macOS job; don't claim CI rerun passed. Research's [X38 verification](https://github.com/Coastrnaut/MidiGenesis/commit/ed57f6ae16fef65d81ce01ab7f1711512ff10e0a) and [readiness matrix](https://github.com/Coastrnaut/MidiGenesis/commit/827ebf58968dc5c70c622913e348b99483093e56) supply existing cost/corpus/check evidence; verify latest actual operator balances and E47 deviation 31. Do not invent proof of current completion.

### 2.2 X01–X06 closeout and learning deliverables

X01: reconcile authorized plan vs actual attempts, run mode, brief, condition, seed, version, costs, status, output URI/hash, note/SMF identity, elapsed time and missingness. Distinguish planned, attempted, completed, valid, failed, refused, skipped, not_estimable; count distinct briefs, variants, tracks and output files separately. No artificial 1,000/400 run quota. X02: complete eligible exploratory runs; label versions and deviations; do not force new spend or selective rerun. Store outputs gitignored, indexed by SHA-256, in existing private MidiGenesis-out after runs according to OD-R8-2. Verify actual references and access before pruning local redundant copies; no new archive.

X03: research writes a permanent internal exploratory paper, with scope and limitations, all denominators, negative/null results, defects, ceiling effects, actual musical observations and uncertainty. Organize findings as actionable causal hypotheses, not as a forced old 20-claim/80-reason thesis. Separate algorithmic symptoms (harmonic discontinuity, dead texture, timing) from output serialization (lost notes), UX (cannot audition easily), model planning (intent missed), metric flaws (metadata falsely credited) and experimental artifacts (duplicate seeds). Each finding links to an actual result or is labeled hypothesis. X04: verify provenance in existing Git/results locations and no private disclosure; identify what can be deleted after X06. X05: candidate register, rejected designs, cost distribution, priorities, sample availability, rights, and potential study focus. X06: independent research and PM closeout account for unresolved attempts, spend, eligibility, skipped holdout, limitations, first freeze acceptance, and useful MIDI inventory. Owner disposition for incomplete items; no fictitious count or pass.

For music-generating runs, retain the actual MIDI when available and permitted. Categorize by usable loop, complete arrangement, interesting fragment, technically broken, not musically useful, or not evaluated. These are editorial triage labels, not scientific ratings. Preserve valid but unattractive cases in complete attempt evidence; negative controls and fault-injection cases need not make enjoyable music. Where feasible, generate standardized preview with legally usable instruments from already recorded MIDI without new paid calls, and perform actual host import. Owner blind listening: randomize anonymous file names/order, key outside folder, owner does not tag arms, compare same brief with controlled rendering, preserve ties/neither and no retroactive exclusion; describe one listener, not independent participant count from repeated songs. Volunteers only, appropriate consent and review, no paid compensation in the approved plan. Do not mix the curated sample pack with the unfiltered scientific sample.

Each RC1 defect yields one short record: observed artifact and version; reproduction steps; actual vs expected; musical or technical impact; hypothesis; relevant acceptance case; cost/priority; owner/research/engineering disposition. The internal paper never becomes the public confirmatory evidence. The next study cites it only as design rationale, discloses exploratory selection and uses fresh withheld cases. Existing sealed holdout is not repurposed. No need to retain active copies of old Markdown after engineering readers are replaced.

### 2.3 After RC1: phases, gates and vertical slices

| Stage | Purpose | Entry | Exit |
|---|---|---|---|
| X | Existing exploratory campaign and internal report | Current authorized runbook | X06 actual sign-off; no outstanding authority ambiguity |
| 0 | Authority/ledger migration, safe Git provenance and spec cleanup | Dec 13 planning/census allowed; implementation after X06 | Historical requirements reachable; ledger/constitution amendments approved; reader migration before deletion |
| 1 | Whole-repo census, architecture and musical baseline | Approved authority, isolated resources | Measured dependencies, code/test ratios, actual product and quality baseline, representative briefs and technical fixtures |
| 2–5 | Simplify C++, tests/build, native research tools and improve music in vertical slices | Cohesive contracts, predecessor acceptance, separate behavior-change specs | Native docs-independent commands, preserved technical invariants, real usable MIDI after each affected slice |
| 6 | Full security, reliability, portability, musical and DAW qualification | All core contracts reviewed | Exact candidate tested, explicit unsupported hosts/genres/claims, no critical blockers |
| 7 | Final editorial consolidation (last engineering implementation stage) | Phase 6 accepted; machine resources already moved | Plain Markdown, <=39 total, all references and reproducible user examples validated independently |
| Integration | Owner-authorized integration and release consideration | Exact qualified candidate and review | Explicit owner merge approval; no direct main implementation; publication still separate |
| P | Subsequent prospective $400 study | Qualified release, protocol, reviewer and authorization | Fresh evidence, all attempts, analysis, independent reproduction, second manuscript; no automatic submission |
| Future | Continuous improvement on future versions | New work approved through normal process | Repeatable local development corpus, measured regression, promotion decisions; confirmatory studies separately versioned |

Phase numbers are responsibilities, not a requirement to wait for every unrelated cleanup before producing music. After authority and baseline, use vertical slices: isolate a subsystem, mechanically preserve behavior, then separately spec the intended musical improvement, generate real MIDI from a paired brief, run independent invariants, audition and inspect results, document whether the improvement is supported. Do not label subjective improvements as strict refactor parity. Research may design future studies while engineering works, but no access to new withheld outcomes, no final-study calls or tuning on withheld cases before approved protocol/release. Early decoupling of machine inputs from docs, spec deletion after safe transition, and retirement of obsolete checks are engineering work authorized by OD-R8-5/G, not final editorial rewrite. Phase 7 is still last. If a product bug appears during documentation, reopen the affected contract, requalify phase 6, then revalidate docs.

### 2.4 Branches and collaboration

Use round8/refactor only as the integration branch; scoped feature branches use real allocated MG IDs. One writer per path and worktree. Reconcile current main again after X06 via non-destructive merge; no force-push, no direct main edits, no old macOS branch wholesale merge, no research branch merge simply to read its decisions. Existing platform/macos-arm64 history contains owner-restricted material; only authorized cherry-picks, verify unpicked changes, take approved docs-only record and cut fresh branch from main if authorized. Remote deletion requires separate owner approval. Preserve ordinary ancestry of all cited spec commits. Use distinct worktrees, binaries, CMake caches, output/temp dirs, credentials and ports; no timing contamination (**REWRITE NOTE §14.8:** keep the current build/test token pools until a Round 8 amendment changes them; isolation means separate worktrees, caches and outputs). Run operator owns live resources. Windows MSVC primary, Linux GCC/Clang and macOS AppleClang verified as applicable; actual DAW availability separately documented. No unsupported platform guarantee.

PM is scheduler and authority reconciler. Engineering lead owns integration and technical review. Research lead owns scientific interpretation, protocol, withheld boundary and independent oracle review; do not force research to implement product code or engineers to certify their own metrics. QA independently owns expected results, mutation and release evidence. Musical review is a real human activity (owner and volunteers), not delegated to an AI claiming to have listened. Documentation lead owns final editorial library; all feature agents provide facts and examples but do not create permanent parallel steering. Security review sees sanitized manifests, never secrets. On every reset: fetch refs, identify exact worktree and dirty state, read latest authority/ledger, verify current task predecessors and evidence, reconcile conflicts through PM; don't infer completion from context, commit count, or agent claims. Stop on unresolved authority, nontrivial changes, invalid outcomes, security or cost issue.

## 3. Product strategy and alternatives

### 3.1 North star: finishable music, not a laboratory UI

People should choose MidiGenesis to get an inspiring starting point, build around their own idea, explore alternatives, develop a full arrangement and move into their DAW with minimal friction. The product is not a competing DAW, a text-to-audio service, a generator of musical scores for benchmarks, or a replacement for musical judgment. The value proposition is inspectable symbolic composition: native deterministic engines, optional AI planning with consent, precise musical controls, reversible user-directed editing and reliable interoperable MIDI. No account/API key needed for core offline use. No silent outbound calls, hidden fallback or user telemetry. The product must still be useful if all paid providers are unavailable.

The five approved capabilities in E are the product spine. Proposed refinements I–R are acceptance-level improvements within that spine or explicit feasibility follow-ups. Keep scope disciplined: reuse existing MGL, workspace, generation, analysis, evolution, UI, CLI and export APIs. Audit the claimed 31 files mentioning locks, 41 alternatives, 15 per-track export, 10 import, 52 regeneration and single source mention of format 1 from Claude's review; these are textual search counts, not proof of feature correctness. Use actual code paths and tests, not count of occurrences.

1. Scoped regeneration: select a musical region and roles, preserve everything outside scope and explicit locks, audition a small number of meaningfully different alternatives, show a factual diff, accept or discard with undo. Proposed context-aware regeneration listens (algorithmically) to preceding/following phrase, harmony and groove without rewriting protected notes. User-provided MIDI is a central proposed use case. Existing workspace branch and revision controls enforce acceptance.
2. Loop-to-song: turn an 8-bar sketch into an arrangement, retaining theme and user constraints, using role-aware parts, intentional form, variation, phrase-level transitions and energy/density/expression. The target is finishable material, not a guarantee of professional composition. Proposed recipe packs reuse existing genre profiles; no artificial strategy quota.
3. DAW-ready SMF1 and real roundtrip: multitrack Standard MIDI File format 1, per-track/optional section exports with clear origin, track names and tempo/meter maps, supported controller behavior, exact note events within declared host limits. Actual import/edit/export/reimport in available hosts; no self-parser as sole proof. Standard file export works everywhere it is supported regardless of optional transfer integration.
4. Small inspector: identify actionable issues such as stuck/overlapping same-pitch notes, empty required tracks, register clashes, intent mismatch and abrupt boundaries where measured. Explain location and actual rule, distinguish hard invalidity from musical suggestion, offer preview and undo where a safe fix exists, no opaque universal score or unwanted automatic editing.
5. Curated presets and continuous evidence: select reliable musical recipes/strategies based on specific role and use case, keep other working strategies experimental, review new evidence each version, make actual playable starter MIDI available where approved and rights permit. Proposed continuous native lab is a crosscutting improvement mechanism, not a new user-facing dashboard.

Creative journey: Compose → Listen → Explore → Shape → Export. Quick inspiration begins with mood/style, optional key/tempo, length, and one obvious offline path. Develop my idea begins with import, inspect, choose a scope and lock, then accompaniment, extension or variation. Professional users can access precise MGL and parameters. Beginner controls use plain musical language mapped to actual note/plan changes: more space (density/rests), more energy (role-specific rhythm/dynamics/arrangement), preserve hook (scope/lock), alternate harmony (compatible chord/voicing changes), groove tighter/looser (bounded timing), develop the breakdown (form). Do not present vague sliders whose effects cannot be explained or verified. Defaults are documented, constraints validated, unsupported requests surfaced, ambiguous inputs clarified. Display cost/consent for AI, offline alternative visible. Respect intentional dissonance and nonstandard meter. Render preview with a consistent locally available instrument mapping, disclose playback limitations; MIDI itself contains instructions rather than an audio recording or sound design.

### 3.2 Alternatives review and prioritization rubric

| Option | Benefit | Cost/risk | Round 8 disposition |
|---|---|---|---|
| Improve existing MGL/native role coordination | Leverages deterministic architecture and transparent behavior | Requires careful timing/harmony contracts | Preferred; audit existing functionality |
| Generate all notes with an LLM | Flexible natural language, potential surprise | Token cost, hallucinated notes, fragile constraints and reproduction | Not default; optional comparative research only with approval |
| Train a symbolic neural model | Potential complex style modeling | Dataset licensing, training cost, distribution and reproducibility | Defer; not necessary to improve current system |
| Generate audio instead of MIDI | Immediate polished sound | Loses editability; audio rights and synthesis complexity | Out of scope |
| Build VST3/AU plugin | In-DAW convenience | Real-time callback, host validation, signing and platform complexity | Defer; optional simple file drag feasibility only |
| Broaden to all genres at equal quality | Market breadth | Test explosion, shallow recipes, false authenticity claims | Promote small diverse set based on actual evidence |
| Universal quality score | Easy ranking | Goodhart effects, style bias and false aesthetic certainty | Reject; separate hard checks, diagnostics, optional preference |
| Separate research DSL/runtime | Flexible experiments | Another interpreter, abstractions, docs and tooling debt | Reject; small typed native drivers over existing APIs |
| Sphinx/automated documentation site | Navigation/relations | Superseded, tooling complexity | Reject for Round 8; plain Markdown |
| Delete all experimental strategies | Smaller source and UI | Lost creative and research breadth, broken projects | Reject blanket deletion; classify by evidence |
| Keep all 292 equally prominent | Discoverability of all options | Overwhelming selection, weak defaults | Curated promoted set plus experimental access |
| Preference learning from users | Personalization | Privacy, bias, overfit, training complexity | Explicit local user preferences first; no silent data capture |
| Full automatic correction | Faster cleanup | Could destroy intentional style | Preview and opt-in, exact diff and undo |
| Compare only against unrestricted regen | Simple technical claim | Tautology: protected notes preserved by design | Keep as engineering check; propose fair lock-respecting comparator |

For candidate work, PM records (1) direct musician task, (2) current evidence of gap, (3) simplest approach, (4) implementation/readability burden, (5) correctness and security risk, (6) experiment cost, (7) interoperability impact, (8) tradeoff and rollback. Qualitative low/medium/high with rationale is sufficient; no artificial multi-criteria number pretending precision. Prefer improvements that make complete output materially better, reduce creative friction, or prevent loss of user work. If an improvement does not support one of the five capabilities or a critical dependency, defer it. Avoid feature-count ceilings as incentives; approximately 45 grouped contracts are a planning estimate.

### 3.3 Musical coordination — one system, not independent tracks

Use the existing MGL plan as an inspectable source of intended structure, not a claim of actual realization. Form, sections, motif IDs, harmony spans, roles, tempo/meter and requested constraints guide native generation. A shared immutable musical context carries only necessary typed fields; each generator owns its role and reads context through simple APIs. Avoid introducing a new framework. Coordinate bass and percussion accent relationships, melodic rhythm and chord changes, voice leading and register, phrase boundaries, call/response, accompaniment restraint, transitions, articulation and expression. Make the musical relationships explicitly testable. Where a role uses random choices, derive stable per-role/section seeds from versioned deterministic inputs so editing an unrelated role does not unintentionally perturb protected material. Preserve established seed behavior for unchanged contracts; changes are new versioned behavior with before/after evidence, not hidden regression.

Hard constraints: bounds, lock preservation, authorized edit scope, note lifecycle, requested structural constraints where representable, safe import/export, atomic revisions. Soft diagnostics: harmonic tension, motif recurrence, diversity, density, groove, phrase contour, role compatibility, register use and expressive variation. Soft diagnostics must be style-conditioned and optional. Do not penalize intentional repetition, chromaticism, silence, rubato or modal ambiguity with universal rules. Independent expected-note examples and negative cases show actual behavior. A recipe combines existing strategies for a useful task: purpose, style context, version, role assignments, form, constraints, tempo/meter envelope, variation policy, recommended ranges, known failure cases, evidence references and compatible project schema. No new DSL; use typed data/MGL where suitable.

Ten proposed musical mechanisms to investigate, not ten mandatory new subsystems: motif transformations (transpose, rhythm variation, augmentation/diminution within constraints); rhythmic coordination (kick/bass accents and complementary melody); harmonic preparation and resolution; section energy envelopes; phrase-aware dynamics/timing; call/response; complementary pitch registers and spacing; controlled repetition and variation; transition-specific fills/pickups; purposeful restraint. Select from RC1 findings and existing capabilities. Each change has a small note-level fixture, a paired whole composition, a diagnostic independent of its own code, and actual audition. Avoid over-engineering evolutionary search; compare simple deterministic defaults before sophisticated candidate ranking. A candidate that passes hard invariants may still be musically uninteresting. User chooses between distinct alternatives with same audition context and can reject all. No auto acceptance, no hidden state change.

### 3.4 DAW contract

The canonical interchange target is SMF format 1 for multitrack arrangements; fallback SMF0 where appropriate and documented. Use the [MIDI Association Standard MIDI Files](https://midi.org/standard-midi-files) specification as authority; do not invent claims from extension alone. Parse actual bytes with an independent reader/goldens, not exporter echo. Validate header/chunk length, track count/format/division, VLQ delta encoding bounds, running status and status transitions, note-on velocity zero, ordered same-tick events, program/CC/pitch-bend mapping, note-on/off pairing, same-pitch/channel overlap policy, end-of-track, exact ticks, tempo/time signature/key/markers where supported, declared track names, common origin and loop boundaries. Preserve valid intentional overlaps through defined representation or explain deterministic conversion; never silently drop notes. Use 64-bit checked accumulation where appropriate. Limit malformed length and allocation; handle unsupported SysEx/meta with explicit policy; no untrusted external resource reads. Distinguish symbolic equivalence from byte equality; exact same-build repeatability vs legal host changes. Format 1 conventional tempo track policy, common timebase, default tempo when none, multiple changes, pickup/anacrusis and odd meters; test all relevant boundary cases. Don't treat MIDI as sound; instrument assignment and audio preview are separate.

Use actual licensed/available Windows Ableton Live, FL Studio, REAPER and macOS Logic Pro/Ableton/REAPER as candidate host matrix, not a promise of all. Version/OS, import method, track mapping, tempo/meter, start/time alignment, note events, expression, loop handling, edit, export/reimport, playback and unsupported metadata recorded. [Ableton MIDI file guide](https://help.ableton.com/hc/en-us/articles/209068169-Understanding-MIDI-files) and [tempo map guide](https://help.ableton.com/hc/en-us/articles/360003387979-Importing-a-tempo-map) explain host behavior; check current official manuals for others before test. No purchasing software or unauthorized host automation. Validate one whole-song import/export and one scoped edit per declared host/workflow. If unavailable mark unverified, document fallback, narrow support statement. A plugin is not required for useful DAW export. A simple file drag must have safe lifetime, correct file naming, exact origin, no unintended writes, cancellation and normal Save/Export fallback; evaluate before committing scope.

## 4. Scientific principles and research-backed improvement

### 4.1 Distinct outcomes

Technical validity is necessary, not sufficient. Separate five layers:
- Hard file/product integrity: independent MIDI parser, locks, transactional revision and reproducibility.
- Intent fidelity: actual notes, timing, roles and form satisfy explicit brief rather than copied metadata; ambiguity explicitly reported.
- Musical diagnostics: style-specific structure, variation, timing, harmony, expressive and role relationships; validated against hand examples and negative controls.
- Perceived musical qualities: human listener judgments, blind paired preferences, ties/neither, real ratings of usefulness/interest/coherence; not manufactured by AI.
- Creative utility: actual producer tasks, time to audition/export, completion, edit burden, retained material, enjoyment/control and reuse intent; not inferred solely from distance in MIDI events.

Current literature motivates these separations: [Survey on the Evaluation of Generative Models in Music](https://doi.org/10.1145/3769106) surveys both system output and use; [Novice-AI Music Co-Creation via AI-Steering Tools](https://doi.org/10.1145/3313831.3376739) provides prior evidence for controlled voice lanes, semantic/example steering and alternatives; [MMM-C user study](https://ijcai.org/proceedings/2023/640) examines co-creative interaction; [Recent advances in music generation](https://doi.org/10.1007/s10462-026-11582-x) notes limitations of objective descriptors as proxies for enjoyment and interaction. These are verified source entry points (abstract/landing-page level, not a new full-paper review), not proof about MidiGenesis. Research must read actual methods, verify relevance and license, challenge closest prior art, and avoid claiming novelty from an incomplete search. No unauthorized PDF collection or publication. The cited work motivates design, not empirical thresholds or definitive effectiveness.

### 4.2 Continuous musical improvement loop (proposal I/Q)

Maintain a small native lab workflow reusing mg_evidence, studio/core statistics and existing tools: choose a representative development brief; generate baseline and candidate using recorded versions/seed; independently validate MIDI and explicit constraints; compare relevant diagnostics and factual note diffs; render or audition; diagnose one hypothesis; implement a scoped change; repeat on development cases; verify unrelated invariants and independent negative controls; review promotion; record decision and next gap. No service, scheduler daemon, training pipeline, telemetry or standalone new UI required. Use versioned structured brief/recipe/manifest records, not Markdown-driven execution. Four experiment classes: fast correctness regression; larger musical regression corpus; exploratory experiments; separate prospective confirmatory studies. Correctness and musical regression may evolve with version; report corpus drift and never optimize against an unchanged withheld set. Confirmatory protocol freezes inputs/methods by version references for that study only, not permanent file paths or editorial constraints.

A musical scorecard is diagnostic, not a ranking of art. Track performance per task/style and role; preserve individual metrics, distributions, denominators, uncertainty, exceptions and known biases. A promoted recipe requires reproducible technical pass, relevant declared constraints, independent review of representative MIDI, actual DAW handoff in supported host, human feedback scope, and no unresolved critical defects. If listening unavailable label technical-only/experimental, not proven enjoyable. A strategy may be strong for one role and poor for another. Retire only with verified callers, persisted-project compatibility, explicit evidence and owner approval where behavior changes. Prefer explicit local preferences to hidden learning. Keep all-attempt research evidence, small regression fixtures, and editorial curated samples distinct. No user-private MIDI or prompts in public sample packs; verify rights and licenses. Do not guarantee originality by a metric.

### 4.3 Subsequent $400 study (approved F, proposed M)

The approved technical primary is scoped vs whole-song regeneration on fresh briefs, measuring locked/user material preservation and defined edit requirement; owner and volunteers only for human preference. The proposed improvement is to retain the approved preservation contrast as a technical baseline but avoid a trivial by-construction claim. Add a **basic lock-and-replace** comparator with the same allowed region/locks as context-aware regeneration. Under matched briefs, seeds where meaningful, budgets, constraints and output handling, compare basic region regeneration against context-aware regeneration for actual boundary continuity and requirement fit. Optional AI-planning contrast only if the primary design remains adequately supported within cost. Whole-song arm is a negative/control comparison, not a fair quality competitor if it violates the user's explicit task. This change to primary estimand or additional arms requires review and approval; do not silently replace F. Distinguish algorithmic edit distance (measured notes/events) from observed human editing effort (tasks/time). The latter cannot be declared technical and measured without people. If locks are enforced by construction, report exact violation count as a system invariant and make the nontrivial scientific question about quality of localized changes, conditional on safe scope, with prespecified independent diagnostics. Do not claim causal superiority from convenience listening.

Use the brief as unit, not file, track, bar, pairwise vote or retry; paired arms on same brief and seed, nested repeats handled at unit/cluster. New withheld set created by authorized research custodian before tuning, sealed separately from old holdout, overlap audit against RC1/dev prompts and derived material; developers do not see outcomes. Prospective protocol with primary/secondary/exploratory outcomes, estimand, sampling frame, randomization/blocking, exclusions/failure/missingness, negative controls, multiplicity, power/precision, cost, stopping, retries, exact versions, replication, analysis, data rights and release. Independent methods review and timestamp before outputs; changes after seeing outcomes exploratory. Failed generation is retained in denominator, no replacement with favorable seed. Human owner n=1 plus volunteers if available and consented; anonymous randomized A/B, key outside folder and owner not arm labeler, fixed rendering and matched playback, ties/neither, repeated measures and bias acknowledged, no paid participants. Avoid premature broad genre/authenticity claims. If no credible human study, publish only appropriately bounded technical results and exploratory feedback; product still must deliver real MIDI.

Budget $400 hard cap covers every paid call (pilots, repairs, retries), local Qwen outside cap but compute/time recorded. Do not prespend or assume $400 calls feasible; estimate from actual RC1 per-attempt and per-success distributions, worst-case token/output limits and failure overhead. Allocate after method/power review, favor offline/native controls and local Qwen; pay only where information about optional planner is valuable. If resources too small, reduce contrasts or make pilot explicitly exploratory; never inflate N or significance. A deterministic cap ledger reserves worst-case incremental cost before sending, consumes actual known charge, preserves uncertain outcomes without automatic retry, does not allow implicit provider switch. Existing authorization governs. No fixed dollar split required. Primary study, all outcomes, independent reproduction, second manuscript and honest limitations; RC1 internal permanently and cited only as rationale. Publication needs separate owner approval and actual external review, not simulated peer review.

## 5. Architecture, verification and simplicity policy

Keep Qt-free C++20 core, platform adapters, composition/domain, workspace, analysis/statistics, AI/provider/privacy, UI/CLI/MCP, experiment/evidence and independent oracles with narrow boundaries. Actual folder names decided after dependency census. No artificial round names in active source paths, symbols, targets or comments; preserve historical IDs in structured lineage and Git. Source and tests organized by capability. Simple data structs, explicit units, descriptive names, ordinary loops and validation, RAII, clear errors, small cohesive functions and files. Explain musical intent, formulas and invariants; comments are not a transcript of implementation history. Avoid generic dumping grounds, elaborate templates, macros, nested ternaries, reflection-like dispatch, large wrappers and unnecessary subprocess/JSON step layers. Split large files by cohesion, coupling, complexity, churn and measured build impact, not a line-count quota. Use ordinary standard library/CMake and existing appropriate dependencies. Audit every regex: prefer bounded scans, prefix checks, digit scanning, line/token parsing or existing JSON parser when clearer; retain justified bounded regex with example, complexity analysis and tests. Privacy redaction must not weaken on Unicode, path or credential edge cases; long MSVC input failure W15 needs measured bounds, no unsafe fallback.

Move all machine-consumed input/resources outside docs (design tokens, icons, prompts, evidence build record schemas, theory definitions, experiments, MGL grammar). Typed structured manifest or resource, stable IDs and schema versions; authoritative source single copy. Product core, full native gate and experiment dry/mock/replay must work in disposable checkout with docs absent and no Python. Spec Kit tooling and host-required Ableton Python are the only narrow exceptions, isolated from default build/test/runtime. No renderer dependency. Default native commands cannot parse or hash editorial prose. Optional separate doc link/count check and explicit historical audit may read docs/history. Retire dead tools rather than translate; migrate active tools to simple C++20, remove Python-style wrappers and step interpreter, direct native functions where appropriate. Retain process boundaries for independent oracles, actual CLI/host/security contracts. Shared utilities only for genuinely equivalent semantics; no shared oracle algorithms, critical constants or headers.

Census: first-party production and test physical/nonblank/noncomment LOC, bytes, ratios, build targets and translation units, CTest registrations vs actual cases/assertions, fixtures/data/vendor/generated separate, dependency include/link/run graphs, dynamic file accesses, regex, duplicated helpers, complexity/fan-in/churn, process counts, coverage and mutation groups, resource use. Exact SHA, toolchain, exclusions and commands; don't report historic estimates as new measurements. Baseline same platform/preset/job count/cache policy and workload, >=5 warmed and >=3 clean samples for configure/no-op/cpp edit/header edit/test-only/link/targeted/full gate, median/range and p95 only with adequate sample; track peak RAM/disk. Target 2x median representative feedback (<=50% baseline) and proposed >=25% full gate reduction subject to measured baseline. No removing critical coverage, mutation, compiler diagnostics or unsafe FP optimization for speed. Separate platform comparisons and disclose misses.

Tests: stable assertion IDs mapped to requirements, independent expected provenance, fixture, labels, timeouts, duration, coverage and mutation groups. Consolidate r6/r7 into capability directories, equivalent setup parameterized, keep per-case reporting, isolation and negative tests. No numerical test count quota. Small C++ fixtures and hand-checked goldens replace packed recorded cases only after every required assertion/mutation group retained and named historical Git reference verified. Preserve real CLI/DAW/process boundaries where meaningful; targeted dependency-aware selection fails closed for unknown changed graph, full exact integration gate mandatory, extended sanitizer/mutation scheduled. No retry-as-pass or skipped gate disguised as pass. No critical coverage regression with moved-code denominator mapping; independent reviewer approves equivalence. Tests may detect intentionally changed behavior, spec explains difference.

Security: explicit consent, no key in logs/env/path, bounded parser/response, no silent network/fallback, worst-case cap and no uncertain resend, process timeout/cancellation, RAII, atomic saves, path traversal/symlink/disk-full/kill/restart, races and stale revision, sanitizer and dependency/license review. Threat model and actual external interface tests. No critical unresolved security/integrity findings. Native offline paper/lab utility only if active; separate opt-in C++ HTTPS research client restricted to OpenAlex, Crossref, arXiv, Semantic Scholar remains blocked; explicit opt-in, caps, no redirects to unapproved host, bounded responses and redacted logs, recorded mocks, no credentials exposed. No cloud backend or mandatory paid service.

Independent oracles R1–R7: separate executable targets, no product includes/links or shared critical constants (not even portable_math.h), standard library/independent support and truly independent math. Separate author session must not read product implementation; statistics oracle not a translation of stats.py or src/analysis/experiment_stats*; old stats.py only parity reference. Theory oracle may port independently authored theory_reference.py without reading src/theory. Hand-checked/published goldens and hashes both pass. Preserve R4 parity on MG-721 fixtures, D/S/P cases, theory manifests, goldens; planted wrong product value detected; independent constants/tables from source; disagreement is evidence. Exact discrete and decisions, same-machine bit equality where declared; cross-runtime derived values at most 4 ULP or relative 1e-12 where C42 rule applies, predeclared not broadened after failure, log CRT/math runtime. Bootstrap two checks: exported resample indices exact percentile/cluster (BCa exact or 1e-12) plus independently seeded Monte Carlo tolerance specified before runs (e.g. four standard errors at stated B if research approves). Different algorithms: exact Wilcoxon enumeration/recursion, independent Holm sort-and-step, sorted Walsh averages, independent eigenvalue method rather than product Jacobi, independently sourced theory definitions. Research spec review before coding and independent parity/mutation review before retiring old sources. No self-verifying refactor.

## 6. Spec Kit, Git provenance and documentation policy

Before deleting any specs in phase 0, inventory feature records, existing ledger references, all readers, current branch histories and missing objects. Establish a ledger citation for each retained historical contract: feature ID, exact reachable commit SHA, repo-relative path at that commit, content digest if necessary, approval/status, acceptance result and successor. Ordinary merges preserve the commit with spec/plan/tasks/checklists/amendments and later deletion commit as ancestors; do not squash away cited histories then delete branch. A shallow checkout must build and run normally without historical file reads. Historical evidence audit is opt-in and reports missing history honestly; verify in independent full clone and shallow clone. Implement reader migration in phase 0 before deleting ~1,143 existing folders (remeasure). Obsolete doc-only police removed in phase 2 L08 after classifying every check, preserve critical invariants with structured inputs. This sequencing clarification resolves a potential phase 0/2 circular dependency without revoking G. If any tool still requires spec path, block deletion, change tool or defer. Do not make normal CTest/gate need network/full history.

Each actual feature runs installed Spec Kit full workflow (verify exact local commands, generally specify → clarify → plan → checklist → tasks → analyze → implement → required gate), on its own branch with real allocated MG ID. No fabricated command options or IDs. Each contract includes owner authority, allowed paths, predecessor, problem and user benefit, non-goals, expected inputs/outputs/errors, baseline, acceptance cases, independent reviewer, compatibility, security, performance, readable code, evidence, rollback, documentation implications. Group mechanical moves only when contract coherent; separate product behavior changes and method changes. Commit spec state, record cited commit, then remove active feature specs before main integration, preserving ancestry; normal merge, not a new archive. No active specs folders on main after migration. The feature branch may temporarily contain its own working specs; count toward that branch, enforce final cap on integration/main candidate, not by moving prose to hidden folders. Do not delete a feature's only evidence before verified reference. Update constitution, CLAUDE.md, role prompts, mg_ledger, pass/frozen-spec checks, evidence report and affected callers with owner-approved amendments. Explicit superseded/retired lineage, never retroactive fake pass.

Documentation final: plain Markdown, practical target about 12–14 total active files; hard maximum 39 including assertion outline, paper, root README/CLAUDE/CONTRIBUTING, constitution and other human-readable docs, all tracked files in docs/, ordinary tests Markdown and active feature specs on merge candidate. .specify/.claude tool templates/skills excluded as approved config only; machine resources, structured records and generated ignored output not disguised prose. Count unified active set, conservative double-category union not separate loopholes; emit exact list and rationale, unknown classification fails, symlinks and generated committed prose fail, planted 40th file fails. No extra archive project, archive trees or compressed old prose. Historical data in ordinary Git and existing authorized outputs, not mirrored docs. Keep MIT/third-party notices accurate; count conservatively. Final docs content: README first song, user guide, composer/theory and recipe handbook, technical reference (MGL/CLI/MCP/formats), architecture/engineering and governance, role instructions, assertion outline and research paper within cap, rights notices. Eleven earlier logical volumes can be content topics merged into these files, not eleven new physical requirements. Internal RC1 paper stays internal: do not publish it through a public site; private access and Git history as authorized, compact design rationale in future manuscript. Before replacing/merging manuscript, preserve ordinary Git history and respect privacy; count every active document. Optional plain Markdown link/anchor/count checks separate from native gate. Final editorial work after phase 6, and requalify if new engineering bug. No Sphinx, MyST, Sphinx-Needs or HTML/PDF publishing project in Round 8. Do not add a new renderer to meet legacy DM rows.

## 7. Definition of delivery and review standard

No contract is complete until actual evidence supports its acceptance: exact candidate, commands, data/fixture hashes, status, expected/actual comparison, adverse cases, review, timings where relevant, rollback, dependency and intended changes, limitations. When a contract creates music, also provide actual MIDI and a clear audition/import path, not just a chart or theoretical metric. Keep technical acceptance separate from taste; report objective evidence and actual human feedback scope. Musical examples and QA output go to appropriate ignored/private location; ship only authorized curated examples in canonical non-doc resources. Use no extra document files for every feature. The ledger is source of status; no agents maintaining duplicate prose dashboards.

Final release-candidate gate: X06 accounted; MG-769 correct pass/successor; current authority amended; no active specs folders on merge candidate; no docs/Python default dependency; code readability independent walkthrough, critical coverage/mutation preserved, independent oracles verified, security and portability tested; performance target measured/disclosed; five product tasks demonstrably work including actual DAW import in declared hosts; scoped locks exact; full arrangement and useful MIDI set; no hidden privacy/cost issues; research lab can rerun local development corpus with complete attempt accounting; promoted recipes grounded in actual evidence and limitations; plain Markdown <=39 total, no stale links/instructions; final full exact gate and owner merge decision. Technical validity cannot establish musical quality; if owner/volunteer listening only, label preference evidence accordingly. If an unavailable DAW, underpowered evaluation, unresolved serious defect, dependency failure or missing result prevents claim, narrow scope or block release; never invent success. New publication study separate authorization after qualified integration.


## 8. Consolidated proposed engineering contracts

**REWRITE NOTE (§14.3):** owner chose "~34, merge true duplicates"; merged contracts are listed in §14.3 and the hybrid experiment rule in §14.4 re-scopes F29–F31, F35, F36. These 45 planning contracts are an allocation estimate, not MG IDs or a mandate to implement every proposed idea. Each has a single coherent acceptance boundary; split after measured census if necessary. Every case below is a proposed acceptance design, not an existing test or measured pass. The contract owner selects actual commands and fixture locations from the repository; independent reviewer ratifies expected values before implementation. Cases marked by a proposed I–R refinement are conditional on approval. Preserve the approved five product capabilities and all applicable historic obligations. Use §12 for old-ID traceability. The detailed cases support implementation planning; do not commit separate permanent prose per case.

**Common acceptance protocol for every R8F case:** use a small versioned synthetic or authorized development fixture, record exact inputs and environment, and ratify independent expected behavior before running the actual isolated candidate. No sealed material. Exercise the real boundary when it is the subject; no mock substitute for an actual host or participant. Record exact candidate SHA, actual command/manual method, observed outcome/denominator, artifact and reviewer, including failures and limitations. Negative cases must demonstrably catch the relevant fault; do not retry to manufacture green. A proposed case is not a test result. The same evidence contract applies to all 270 cases, whether the individual reviewer-evidence field is concise or detailed.

### 8.1 Authority, architecture and the first creative vertical slice

#### R8F01 — Authority reconciliation and feature-ID transition

**Phase:** 0. **Entry prerequisites:** X06; owner-approved amendments. **Accountable roles:** PM + ledger engineer; independent research/QA. **Authority/trace:** OD-R8-4/5/6, A–H.

**Problem and value.** Current steering and ledger embed freeze/date/round assumptions, and new features need four-digit IDs. Establish authority before any destructive cleanup.

**Contract boundary.** Existing ledger schema and mg_ledger; CLAUDE.md/constitution amendments; explicit predecessor and successor relationships; feature ID allocation API. Preserve historical statuses and actual evidence.

**Design choice and non-goals.** A simple existing ledger extension is preferred to a new tracker. Supersession must not erase historical proof; old feature IDs retain stable meaning.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Read exact ledger and all active role instructions; reconcile 35 prior choices, OD-R8-1..9, A–H and proposed I–R.
2. Confirm X06 sign-off and record actual MG-769 T015–T023 proof including freeze-env before pass.
3. Add explicit retired/superseded disposition if existing schema cannot express it; validate backward compatibility.
4. Verify MG-999→MG-1000 allocation, sorting, ID validation and uniqueness; update only necessary callers.
5. Approve dated authority amendments and role responsibilities; record new phase gates.
6. Re-read ledger after concurrent updates and apply safe merge, never overwrite other work.

**Acceptance casebook — R8F01.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F01-AC01 — Old ledger roundtrip

- **Fixture and precondition:** fixture copy with existing pass/blocked/pending entries and amended feature.
- **Procedure:** load, serialize, and compare semantic values.
- **Pass condition:** all statuses, IDs, evidence and predecessor edges preserved.
- **Adverse/control:** unknown state or dangling edge fails with ID.
- **Evidence for reviewer:** canonical JSON digest, independent diff and migration version.

##### R8F01-AC02 — ID boundary

- **Fixture and precondition:** fixture IDs MG-998, MG-999 and valid MG-1000.
- **Procedure:** allocate next ID from independent expected fixture.
- **Pass condition:** next ID unique and numeric sorting correct.
- **Adverse/control:** duplicate/overflow/nondecimal/malformed ID refused.
- **Evidence for reviewer:** allocator log and planted duplicate test.

##### R8F01-AC03 — MG-769 pass

- **Fixture and precondition:** fixture missing one T015–T023 item or freeze-env evidence.
- **Procedure:** evaluate eligible pass with original contract, then add successor.
- **Pass condition:** only fully evidenced original pass can be recorded and successor distinct.
- **Adverse/control:** incomplete original remains pending/blocked and fake pass refused.
- **Evidence for reviewer:** checklist and evidence path/commit verification.

##### R8F01-AC04 — Owner authority

- **Fixture and precondition:** fixture dated rules conflicting with earlier freeze policy.
- **Procedure:** evaluate scope before and after X06.
- **Pass condition:** live RC1 remains governed until actual closeout, new policy applies only thereafter.
- **Adverse/control:** unknown D08 mapping and unapproved I–R not invented.
- **Evidence for reviewer:** decision matrix and independent PM sign-off.

##### R8F01-AC05 — Concurrency

- **Fixture and precondition:** two worktrees propose allocation from same prior ledger hash.
- **Procedure:** try second update after first lands.
- **Pass condition:** second detects stale ledger and reconciles before ID allocation.
- **Adverse/control:** no duplicate ID or loss of unrelated record.
- **Evidence for reviewer:** diff, retry reason and merged ledger test.

##### R8F01-AC06 — Status accounting

- **Fixture and precondition:** fixtures for passed historical, superseded and blocked features.
- **Procedure:** generate evidence report.
- **Pass condition:** distinguish original pass, successor status and retirement reason.
- **Adverse/control:** do not report obsolete work as newly passed.
- **Evidence for reviewer:** report snapshot and expected statuses.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. Revert schema change and preserve old ledger snapshot if migration validation fails; no deletions or activation until owner-approved transition.

#### R8F02 — Reachable historical specifications and safe deletion

**Phase:** 0. **Entry prerequisites:** 01. **Accountable roles:** Ledger engineer + Git workflow reviewer; PM approves deletion. **Authority/trace:** OD-R8-5, B/G, DM-021..029, D35.

**Problem and value.** The owner wants main without specs/ and fewer than 40 docs. Moving requirements to Git history can break shallow builds and evidence links if citations are unreachable. Migrate readers before deletion, not after.

**Contract boundary.** Structured ledger SpecReference with exact commit/path/digest as needed and status/evidence; optional offline historical audit. Actual schema chosen after census; no new archive, tags or separate repo.

**Design choice and non-goals.** Ordinary merge retains feature commits; squash followed by branch deletion is incompatible unless actual cited commit already reachable through retained ordinary history. No new archive or tag policy. Normal gate uses active ledger fields, optional history audit requires local objects.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Inventory all specs folders and paths, current ledger links, read/write consumers in mg_ledger, repo_check, CMake, skills, CI and templates.
2. Map each feature to a reachable ordinary ancestor containing its records; verify full clone resolves the cited blob.
3. Add reader adapter separating operational metadata from optional historical inspection; use existing Git CLI without network, bounded output and explicit error.
4. Change pass/frozen-spec checks and evidence report to validate cited commits at the appropriate review tier, not default configure/build.
5. Exercise complete new feature workflow with spec commit, implementation commit, cleanup commit and normal merge.
6. Only after independent verification and approval remove old specs/ in phases with exact path list, no broad recursive delete; preserve branch ancestry.
7. Block on missing or restricted record, resolve privately, don't invent provenance.

**Acceptance casebook — R8F02.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F02-AC01 — Citation mapping

- **Fixture and precondition:** fixture with historical spec, plan, tasks and amendment on an ordinary ancestor.
- **Procedure:** resolve exact SHA/path and digest.
- **Pass condition:** all expected source records retrievable.
- **Adverse/control:** wrong SHA/path/mismatched digest refuses with feature ID.
- **Evidence for reviewer:** independent full clone and tree inspection.

##### R8F02-AC02 — Squash negative control

- **Fixture and precondition:** temporary test repo where spec exists only on a feature branch and squash merge omits ancestry.
- **Procedure:** delete disposable branch ref then validate citation reachability.
- **Pass condition:** unreachable reference detected before real deletion.
- **Adverse/control:** do not claim object presence alone guarantees ancestry.
- **Evidence for reviewer:** git merge-base/ancestor output in test log.

##### R8F02-AC03 — Shallow clone

- **Fixture and precondition:** disposable shallow checkout lacking old spec commit.
- **Procedure:** configure/build/native tests and ordinary ledger queries.
- **Pass condition:** no history fetch or spec read necessary.
- **Adverse/control:** explicit historical audit reports unavailable object rather than silent pass.
- **Evidence for reviewer:** trace file accesses and network disabled.

##### R8F02-AC04 — Feature lifecycle

- **Fixture and precondition:** new test feature with full Spec Kit artifacts committed then removed from active tree.
- **Procedure:** normal merge into disposable integration.
- **Pass condition:** ledger citation resolves, specs absent, feature evidence retained.
- **Adverse/control:** branch deleted only in disposable test, no loss of reachable ancestor.
- **Evidence for reviewer:** tree/ancestry and count proof.

##### R8F02-AC05 — Missing metadata

- **Fixture and precondition:** fixture with stale old path only and no cited commit.
- **Procedure:** run pre-deletion audit.
- **Pass condition:** block migration for that feature and show remedial item.
- **Adverse/control:** never replace missing path with guessed SHA or mark pass.
- **Evidence for reviewer:** negative report with exact ID.

##### R8F02-AC06 — Physical deletion

- **Fixture and precondition:** staged path list after readers migrated.
- **Procedure:** dry-run compare Git diff, then approved delete on isolated feature.
- **Pass condition:** only eligible spec files removed, no production/config/tool files touched.
- **Adverse/control:** unknown classification blocks.
- **Evidence for reviewer:** staged path list, clean build with docs absent and optional evidence audit.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. If any citation cannot resolve, stop deletion and retain affected directory until repair. Revert migration/deletion commit using Git, never rewrite history.

#### R8F03 — Governance and obsolete check retirement

**Phase:** 2. **Entry prerequisites:** 01,02,05,07. **Accountable roles:** Native governance engineer; independent QA. **Authority/trace:** G/L08, D18–20, R8-53.

**Problem and value.** Large round/path-specific validators enforce historical prose. Classify actual checks, keep meaningful invariants and retire document-policing ones without replacing each obsolete rule with another framework.

**Contract boundary.** One capability-based native policy inventory, assertion-to-requirement map, optional docs-only validators, explicit dependency-aware gate tiers. Existing mg_repo_check where feasible.

**Design choice and non-goals.** Do not create a second giant governance registry that reproduces old prose. Small native checks named by behavior, common inventory/cache only where semantics match.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Enumerate all tools/repo_check checks and doc-text CTest registrations (Claude reports ~100 checks; remeasure).
2. Record subject, inputs, failure examples, runtime, related requirement, keep/simplify/delete, rationale and reviewer.
3. Identify early blockers to phase 0 spec deletion, migrate minimum readers first.
4. Move critical security/behavior checks to structured contracts, replace brittle regex and Markdown text/path checks with typed invariants.
5. Retire only pure obsolete rules after owner-approved disposition; remove stale exceptions.
6. Keep independent oracle isolation, no-peek, no-Python, test honesty and security behaviors.
7. Test graph/cache invalidation and unknown changes; document no longer checking a removed document.

**Acceptance casebook — R8F03.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F03-AC01 — Obsolete path

- **Fixture and precondition:** fixture old RC1 Markdown file removed after closeout.
- **Procedure:** run native policy.
- **Pass condition:** no failure solely from removed historical path.
- **Adverse/control:** critical product invariant still separately checked.
- **Evidence for reviewer:** disposition row and native test.

##### R8F03-AC02 — Critical check migration

- **Fixture and precondition:** fixture contains actual invalid machine resource formerly caught by doc hash.
- **Procedure:** mutate structured resource field.
- **Pass condition:** new check fails with field-specific reason.
- **Adverse/control:** valid editorial rename does not fail.
- **Evidence for reviewer:** old/new assertion map and mutant log.

##### R8F03-AC03 — Unknown change

- **Fixture and precondition:** add new build/resource dependency not represented in cache.
- **Procedure:** request targeted check set.
- **Pass condition:** fall back to full required gate or explicit refusal.
- **Adverse/control:** do not claim all checks covered.
- **Evidence for reviewer:** selection trace.

##### R8F03-AC04 — Cache invalidation

- **Fixture and precondition:** fixture changed content with unchanged filename/time, rename/deletion/config version.
- **Procedure:** recompute dependency digest and run affected checks.
- **Pass condition:** correct set refreshed.
- **Adverse/control:** stale cache never masks failure.
- **Evidence for reviewer:** cache hit/miss logs and expected set.

##### R8F03-AC05 — Oracle isolation

- **Fixture and precondition:** planted product include or link on independent oracle.
- **Procedure:** execute policy.
- **Pass condition:** refuse independent target contamination.
- **Adverse/control:** shared utility not allowed if critical algorithm/constant.
- **Evidence for reviewer:** negative compile/configure result.

##### R8F03-AC06 — Test honesty

- **Fixture and precondition:** fixture runner returns zero before assertions execute or prints misleading OK.
- **Procedure:** run validator.
- **Pass condition:** detect no assertions or missing last check.
- **Adverse/control:** no retries-as-pass.
- **Evidence for reviewer:** per-case results and retained failure record.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. If a planted critical fault escapes, restore check or replacement before merging; keep check disposition pending; no timing trade for lost invariant.

#### R8F04 — Isolated integration and platform-branch reconciliation

**Phase:** 0. **Entry prerequisites:** 01,X06. **Accountable roles:** PM + platform lead. **Authority/trace:** OD-R8-6, D2/3/5/35, W11.

**Problem and value.** Concurrent agents and old macOS history pose integration and timing risks. Preserve active experiment resources and normal ancestry while avoiding accidental merge of restricted branch history.

**Contract boundary.** Worktree/resource allocation map, exact branch/ref/allowed path, build-token ownership, platform cherry-pick review, gate handback. No new orchestrator service.

**Design choice and non-goals.** Use existing Git/worktrees and role process; no background daemon, no force push. Actual host constraints trump target parallelism.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. After X06 fetch current main and review deltas; ordinary merge into round8/refactor, retain latest plan and resolve conflicts by semantic review.
2. Pin base SHA for each scoped feature; enforce one writer per path, separate build caches, output/temp dirs/ports and credentials.
3. Confirm Mac session has no unpicked eligible fixes; never wholesale merge platform/macos-arm64 history.
4. If owner authorizes, take approved docs-only record and cut clean branch from approved main base, CI branch filter only through reviewed change.
5. Verify branch ancestry and restrictive license policy.
6. Gate review independently; remote deletion separate approval.

**Acceptance casebook — R8F04.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F04-AC01 — Ref drift

- **Fixture and precondition:** main moved since pinned planning snapshot.
- **Procedure:** compare branches and merge ordinary history.
- **Pass condition:** all main changes preserved, only intended differences.
- **Adverse/control:** conflict requires semantic review not ours/theirs blanket.
- **Evidence for reviewer:** parents and comparison.

##### R8F04-AC02 — Build isolation

- **Fixture and precondition:** two feature agents use same code on separate worktrees.
- **Procedure:** configure native presets with distinct outputs and temp.
- **Pass condition:** no shared binaries/cache/credentials.
- **Adverse/control:** wrong shared path is refused or blocked by PM.
- **Evidence for reviewer:** resource map and path trace.

##### R8F04-AC03 — Old macOS branch

- **Fixture and precondition:** Candidate authorized cherry-pick list and ordinary Git ancestry from the existing platform branch; do not merge restricted branch history or inspect material outside authorized scope.
- **Procedure:** Compare the proposed changes and verify chosen eligible commits, existing cherry-picks, and the candidate ancestry without merging the old branch wholesale.
- **Pass condition:** Only approved fixes enter the clean target branch; restricted history does not become an ancestor; eligible unpicked changes and unresolved work are explicitly reported.
- **Adverse/control:** A disposable ancestry fixture containing an unauthorized ancestor or unexpected unpicked change is rejected or flagged for PM review; no remote deletion.
- **Evidence for reviewer:** Exact base/candidate SHA, ancestry comparison, authorized cherry-pick map, actual review and applicable license-policy result.


##### R8F04-AC04 — Build token

- **Fixture and precondition:** simulate operator retaining exclusive resource.
- **Procedure:** PM requests engineering build.
- **Pass condition:** defer build or choose authorized independent resource.
- **Adverse/control:** never stop/slow active job by surprise.
- **Evidence for reviewer:** allocation log.

##### R8F04-AC05 — Merge review

- **Fixture and precondition:** feature branch includes unexpected unrelated file.
- **Procedure:** compare against allowed paths.
- **Pass condition:** block integration and reconcile.
- **Adverse/control:** no force push or deletion.
- **Evidence for reviewer:** diff and reviewer record.

##### R8F04-AC06 — Context reset

- **Fixture and precondition:** new agent reads exact branch status and ledger from Git.
- **Procedure:** recover eligible task from evidence not chat memory.
- **Pass condition:** stale predecessor remains pending.
- **Adverse/control:** unknown dirty changes stop work.
- **Evidence for reviewer:** handoff checklist and actual SHA.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. Stop concurrent writes or resource contention; preserve logs and use ordinary revert/merge, never reset someone else's branch or change running worktree.

#### R8F05 — Repository census and dependency inventory

**Phase:** 1. **Entry prerequisites:** 01,04. **Accountable roles:** Architecture lead + QA. **Authority/trace:** D8–13, D15/18/20/22, A05–A12, L03.

**Problem and value.** No meaningful simplification without a measured baseline. Identify actual source/test scale, complexity, readers of prose, and runtime/build dependencies; historical counts are hypotheses.

**Contract boundary.** Native or standard-tool census report from pinned SHA: path categories, LOC variants, bytes, translation units, graph edges, test catalog, regex list, process/IO hotspots, coverage/mutation grouping. Generated report ignored or structured; no permanent prose file.

**Design choice and non-goals.** Do not optimize solely by LOC or count; use actual complexity, coupling, change cost, coverage and user latency. Avoid scanning restricted sibling locations.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Define inclusion/exclusion and line-count method (physical/nonblank/noncomment separately; distinguish vendor/generated/resources).
2. Enumerate tracked first-party paths safely; compare source vs test ratio, CTest registrations vs cases/assertions.
3. Inspect CMake targets and includes/link dependencies, static/dynamic file readers, resource/grammar/prompt inputs.
4. Trace configure, run, native gate, CLI/MCP/evidence reads in disposable permitted environment (never parent/holdout).
5. Map regex patterns with use/security/complexity/inputs, large files by cohesion/fan-in/churn.
6. Measure duplicate helpers by semantics, process launches and serialized steps; rank actual hotspots.
7. Reconcile missing/unobservable data and independently review classification.

**Acceptance casebook — R8F05.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F05-AC01 — LOC classification

- **Fixture and precondition:** small controlled C++ source/test/generated/vendor fixtures with comments and blanks.
- **Procedure:** run counting rule.
- **Pass condition:** physical/nonblank/noncomment counts independently hand verified.
- **Adverse/control:** unknown path category flagged.
- **Evidence for reviewer:** fixture and count report.

##### R8F05-AC02 — Test denominator

- **Fixture and precondition:** CTest fixture with parameterized tests and multiple assertions.
- **Procedure:** enumerate registrations, cases and assertions separately.
- **Pass condition:** no claim of one test per assertion.
- **Adverse/control:** duplicate label detected.
- **Evidence for reviewer:** catalog report.

##### R8F05-AC03 — Dynamic docs read

- **Fixture and precondition:** fixture program reads path formed at runtime from project root.
- **Procedure:** trace actual invocation.
- **Pass condition:** edge detected even if string absent from grep.
- **Adverse/control:** do not infer no reads from static search alone.
- **Evidence for reviewer:** trace and source mapping.

##### R8F05-AC04 — Regex census

- **Fixture and precondition:** include bounded simple pattern and complex path/Unicode redaction.
- **Procedure:** classify by purpose and worst-case risk.
- **Pass condition:** retained regex justified, dangerous long input prioritized.
- **Adverse/control:** no blanket delete quota.
- **Evidence for reviewer:** pattern record and representative timings.

##### R8F05-AC05 — Restricted paths

- **Fixture and precondition:** test scan rooted in allowed checkout with external sibling symlink.
- **Procedure:** run bounded inventory.
- **Pass condition:** never recurse parent or follow forbidden symlink.
- **Adverse/control:** record inaccessible path without peeking.
- **Evidence for reviewer:** scope log.

##### R8F05-AC06 — Dependency graph

- **Fixture and precondition:** change high-fan-in header and runtime resource in controlled fixture.
- **Procedure:** derive affected targets/cases.
- **Pass condition:** compare full graph and observed rebuild.
- **Adverse/control:** unknown edges conservatively select full gate.
- **Evidence for reviewer:** graph snapshot and rebuild log.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. If census classification disputed, mark unknown and review. Do not move/delete based on unverified heuristic; regenerate report from exact SHA.

#### R8F06 — Reproducible engineering and musical baseline

**Phase:** 1. **Entry prerequisites:** 05. **Accountable roles:** Build/QA and research; owner listening optional. **Authority/trace:** D20–22, U04/U05/U20, I/Q.

**Problem and value.** Without stable baseline, cleaner code or more metrics can hide worse music and slower feedback. Capture paired artifacts and reproducible timing before changes.

**Contract boundary.** Baseline manifest: exact build/toolchain/preset, seeds/brief versions, output MIDI/plan hashes, independent validation, host/renderer version, test coverage/mutations, elapsed/CPU/RAM/disk, observed usability. Existing private outputs, no new archive.

**Design choice and non-goals.** Choose compact stratified baseline; don't run huge cartesian product or treat convenience owner ratings as population. Record first audition and first DAW transfer separately from generator CPU.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Select representative development briefs and synthetic edge fixtures from §9 only after RC1 findings, without restricted data.
2. Record actual current output and failures for offline and optional authorized replay/local model paths; no paid calls.
3. Standard preview where rights permit, manual DAW import available hosts, actual musical issues categorized.
4. Establish configure/no-op/cpp/header/test-only/link/targeted/full timings with same machine/preset/job count/cache; >=5 warmed, >=3 clean samples, median/variability; p95 only enough data.
5. Baseline independent assertions, mutation groups, coverage denominator and current resource usage.
6. Pin artifacts, version and observed limitations; independent review before optimizing.

**Acceptance casebook — R8F06.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F06-AC01 — Repeatable baseline

- **Fixture and precondition:** same build/brief/seed offline on permitted development input.
- **Procedure:** generate twice and compare bytes and canonical events.
- **Pass condition:** expected same-build determinism, record mismatches.
- **Adverse/control:** different version not claimed equal.
- **Evidence for reviewer:** hashes and independent parser.

##### R8F06-AC02 — Timing hygiene

- **Fixture and precondition:** representative edit and build with fixed preset/jobs/cache.
- **Procedure:** collect clean and warm separate samples.
- **Pass condition:** medians and observed variability with raw timings.
- **Adverse/control:** no mix of different hardware or competing build.
- **Evidence for reviewer:** sample manifest.

##### R8F06-AC03 — Coverage denominator

- **Fixture and precondition:** move-free baseline of critical code paths and mutation groups.
- **Procedure:** run coverage/negative cases.
- **Pass condition:** map critical branches and planted faults.
- **Adverse/control:** unexecuted or skipped explicitly counted.
- **Evidence for reviewer:** coverage and mutant report.

##### R8F06-AC04 — Musical baseline

- **Fixture and precondition:** paired example with actual requested tempo/harmony and output.
- **Procedure:** inspect notes independent of plan metadata and audition if available.
- **Pass condition:** record objective deviations and listener scope.
- **Adverse/control:** no generic quality score.
- **Evidence for reviewer:** MIDI, diagnostic record and anonymized feedback.

##### R8F06-AC05 — DAW baseline

- **Fixture and precondition:** available host import and export of current sample.
- **Procedure:** record actual version, method and note/timing differences.
- **Pass condition:** unavailable host unverified, unsupported metadata noted.
- **Adverse/control:** no fabricated host run.
- **Evidence for reviewer:** actual operator checklist and exported artifact.

##### R8F06-AC06 — Cost baseline

- **Fixture and precondition:** read authorized RC1 spend and attempt summaries after closeout.
- **Procedure:** estimate per-attempt and per-success distribution with retries.
- **Pass condition:** no new transport or access restricted holdout.
- **Adverse/control:** missing charge treated uncertain.
- **Evidence for reviewer:** source refs and assumptions.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. If baseline incomplete, report exact gaps and narrow comparison. No fabricated results or retrospective threshold tuning.

#### R8F07 — Canonical resources and documentation-independent execution

**Phase:** 2. **Entry prerequisites:** 05,02. **Accountable roles:** Architecture/resource engineer + QA. **Authority/trace:** D11, B07–B08/L02/L04, DM dependency rows.

**Problem and value.** Product and evidence tooling read docs paths. Decouple editable prose from build, runtime and experiments before final cleanup.

**Contract boundary.** Canonical resources and structured study inputs with versioned schemas, resolver rooted in installed/checkout resource location; CMake embedding as appropriate. Examples: tokens/icons, prompts, theory definitions, evidence build records, MGL grammar, registration data.

**Design choice and non-goals.** Prefer existing simple JSON/resource loaders, embedding only necessary small immutable resources. Avoid runtime path discovery that walks checkout parent. No hidden documentation copy under resources.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Inventory actual 12 reported src docs readers and all CMake/tools/CI/test readers, including dynamic paths.
2. Classify actual machine input vs prose.
3. Move data to approved capability resources outside docs, stable IDs, schema validation, single authority; update callers, install/export rules and content digests.
4. Preserve bytes for unchanged product behavior (design token palette, icon loading, grammar semantics, prompts) during mechanical move; intentional changes separate spec.
5. Replace Markdown entry heading parser with typed registration inputs after first window.
6. Version run manifests without permanent paths.
7. Run isolated checkout with docs absent and no Python, trace configure/build/test/gate/CLI/mock/replay.
8. Keep optional editorial link/count check separate.

**Acceptance casebook — R8F07.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F07-AC01 — Design tokens/icons

- **Fixture and precondition:** compare old embedded bytes and resource-driven build on same source.
- **Procedure:** generate palette/icon tests and UI smoke.
- **Pass condition:** identical design assets for mechanical move.
- **Adverse/control:** missing resource fails with clear configure/runtime error.
- **Evidence for reviewer:** digest and actual UI fixture.

##### R8F07-AC02 — Grammar

- **Fixture and precondition:** existing MGL sample with theme/harmony/patch.
- **Procedure:** compile before/after grammar relocation.
- **Pass condition:** canonical plan and note events equal.
- **Adverse/control:** malformed grammar/version rejected.
- **Evidence for reviewer:** goldens and parser result.

##### R8F07-AC03 — Prompts

- **Fixture and precondition:** mock provider request using same approved role prompt.
- **Procedure:** compare actual structured prompt payload before/after move.
- **Pass condition:** identical for mechanical change and secrets absent.
- **Adverse/control:** missing prompt fails explicitly, no fallback to arbitrary prose.
- **Evidence for reviewer:** redacted payload digest.

##### R8F07-AC04 — Runtime docs absence

- **Fixture and precondition:** disposable checkout with docs directory renamed/absent and network/Python unavailable.
- **Procedure:** configure, native build/tests/gate and dry/mock/replay.
- **Pass condition:** all required paths work without docs reads.
- **Adverse/control:** planted doc dependency caught.
- **Evidence for reviewer:** trace + command results.

##### R8F07-AC05 — Install resources

- **Fixture and precondition:** install in path with spaces/unicode, no source checkout.
- **Procedure:** open offline generation and export.
- **Pass condition:** canonical assets resolved relative to installation.
- **Adverse/control:** no access to checkout parent or unknown cwd.
- **Evidence for reviewer:** installed tree manifest.

##### R8F07-AC06 — Malformed resource

- **Fixture and precondition:** wrong schema version, duplicate stable ID or traversal path.
- **Procedure:** load.
- **Pass condition:** bounded refusal with location, no partial registration.
- **Adverse/control:** valid resource still works.
- **Evidence for reviewer:** negative fixtures and error evidence.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. Revert affected caller/resource move if compatibility or install breaks. During transition no deletion until all consumers migrated; no symlink alias to old docs.

#### R8F08 — Small shared native utilities and typed errors

**Phase:** 2. **Entry prerequisites:** 05,07. **Accountable roles:** Core/tool architecture; independent oracle reviewer. **Authority/trace:** D12, B02–B06.

**Problem and value.** JSON, filesystem, hashing, process and error logic may be duplicated or emulate Python. Consolidate only equivalent semantics and preserve independence of scientific validation.

**Contract boundary.** Simple native helpers for JSON parsing/schema, safe paths/atomic writes, SHA-256, bounded subprocess result, typed error/status and stable deterministic sort; no shared oracle math/constants.

**Design choice and non-goals.** Prefer existing standard library and maintained dependencies; avoid reimplementing cryptographic primitives. Shared transport/hash only if not compromising independent oracle method; document exception and reviewer.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Find actual callers and compare semantics/error cases; select existing reliable implementation, avoid a generic mega-library.
2. Introduce small explicit API with units, ownership and examples.
3. Migrate one caller at a time with parity fixtures; remove duplicate only after caller/export search.
4. Keep process boundaries for real CLI, independent oracle and security tests.
5. Provide testable clock/transport seams only where needed.
6. Check JSON number precision, UTF-8, canonical ordering, missing/unknown fields, duplicate keys, path and hash failures; no error converted silently to success.
7. Independent oracles use their own critical calculations and constants; governance plants forbidden includes/links.

**Acceptance casebook — R8F08.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F08-AC01 — JSON precision

- **Fixture and precondition:** fixture int boundary, fractional numeric value, duplicate key, malformed UTF-8.
- **Procedure:** parse/serialize canonical schema.
- **Pass condition:** exact accepted types, clear error on invalid.
- **Adverse/control:** no silent truncation or partial object.
- **Evidence for reviewer:** hand expected serialized records.

##### R8F08-AC02 — Atomic write

- **Fixture and precondition:** existing project plus simulated disk-full/permission failure during replacement.
- **Procedure:** attempt save.
- **Pass condition:** old file remains intact or documented atomic recovery.
- **Adverse/control:** no partial accepted state.
- **Evidence for reviewer:** fault-injection record and hash.

##### R8F08-AC03 — Hash

- **Fixture and precondition:** known published SHA-256 vectors and large streamed file.
- **Procedure:** compare helper output.
- **Pass condition:** exact independent vector match.
- **Adverse/control:** read failure not empty-file digest.
- **Evidence for reviewer:** golden and error report.

##### R8F08-AC04 — Process result

- **Fixture and precondition:** child exits nonzero, timeout, malformed output, huge stderr.
- **Procedure:** invoke bounded runner.
- **Pass condition:** typed status distinguishes exit, timeout, parse and resource cap.
- **Adverse/control:** no swallowed error or unbounded allocation.
- **Evidence for reviewer:** process logs sanitized.

##### R8F08-AC05 — Deterministic ordering

- **Fixture and precondition:** unordered input map with equivalent keys.
- **Procedure:** serialize repeatedly.
- **Pass condition:** stable canonical order and version.
- **Adverse/control:** do not reorder semantically ordered events.
- **Evidence for reviewer:** exact comparison.

##### R8F08-AC06 — Oracle contamination

- **Fixture and precondition:** attempt to link helper carrying product constants or algorithm into oracle.
- **Procedure:** run independent target guard.
- **Pass condition:** reject contamination.
- **Adverse/control:** generic harmless support only if permitted R1.
- **Evidence for reviewer:** planted failure.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. Retain old helper until all callers and behavior proven, revert individual mechanical migrations rather than entire branch.

#### R8F09 — Capability source layout and beginner-readable implementation

**Phase:** 2. **Entry prerequisites:** 05,08. **Accountable roles:** Architecture lead + subsystem owners. **Authority/trace:** D8–10/13, L05/L06/B09–13.

**Problem and value.** Historical rounds in implementation obscure responsibilities; large cohesive violations and obsolete wrappers impede new contributors.

**Contract boundary.** Stable capability homes and dependency direction; clear public interfaces, small explicit functions, comments describing musical/technical why; no artificial line quotas.

**Design choice and non-goals.** No namespace churn solely for cosmetic symmetry; no automatic file splitting or elimination of useful abstraction. Keep stable external IDs for projects and API; internal names can change.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Map src/include/tools and tests to stable core, music domain, composition/workspace, analysis, AI/provider, app, evidence, platform; audit actual dependencies and public compatibility.
2. Move mechanical files/symbols/targets/comments separately from behavior changes; use compatibility aliases only if justified and temporary.
3. Split high-coupling translation units by responsibility, remove dead code after caller/export/registration/runtime inspection.
4. Replace Python-like context wrappers and generic dispatch with direct functions when safe.
5. Review names, units, ownership, error path and nonobvious formulas.
6. Independent beginner walkthrough of entry→validation→algorithm→output/error, fix unclear flow; measure build effects.

**Acceptance casebook — R8F09.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F09-AC01 — Mechanical move

- **Fixture and precondition:** known MGL compile/sample and project save/export before and after path change.
- **Procedure:** compare canonical outputs and public command behavior.
- **Pass condition:** no unintended difference.
- **Adverse/control:** missing include/link caught.
- **Evidence for reviewer:** exact gate and hash.

##### R8F09-AC02 — Dead-code proof

- **Fixture and precondition:** candidate unused wrapper with dynamic registration and external API search.
- **Procedure:** inspect call graph/export/config/runtime.
- **Pass condition:** delete only if no required caller or successor present.
- **Adverse/control:** unresolved caller blocks.
- **Evidence for reviewer:** search results and tests.

##### R8F09-AC03 — File cohesion

- **Fixture and precondition:** large implementation with parsing and export responsibilities.
- **Procedure:** split into clear units.
- **Pass condition:** review call flow, include graph and build timing.
- **Adverse/control:** avoid cyclic includes or increased unnecessary template cost.
- **Evidence for reviewer:** before/after graph and measured timing.

##### R8F09-AC04 — Round names

- **Fixture and precondition:** active source path/target/comment with historical r6 label.
- **Procedure:** rename by capability and map stable ID.
- **Pass condition:** all consumers/CI updated, historical ledger remains readable.
- **Adverse/control:** do not change old evidence paths in Git.
- **Evidence for reviewer:** name inventory and tests.

##### R8F09-AC05 — Beginner walkthrough

- **Fixture and precondition:** reviewer not original author traces scoped generation error.
- **Procedure:** locate validation, lock check, candidate and commit.
- **Pass condition:** can explain units and failure without undocumented knowledge.
- **Adverse/control:** fix hidden state/overabstracted code.
- **Evidence for reviewer:** review notes in ledger evidence.

##### R8F09-AC06 — External compatibility

- **Fixture and precondition:** legacy .mgproj/MGL/CLI/MCP identifier.
- **Procedure:** load and execute unchanged public contract.
- **Pass condition:** stable behavior or explicit version migration.
- **Adverse/control:** no unannounced breaking rename.
- **Evidence for reviewer:** compatibility fixture.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. Revert mechanical move independently; keep old alias until explicit compatibility transition, never silently break persisted projects or MCP contract.

#### R8F10 — Bounded parsers and privacy redaction

**Phase:** 2. **Entry prerequisites:** 05,08,09. **Accountable roles:** Parser/security engineer; independent security review. **Authority/trace:** W15, L03/L05, D30.

**Problem and value.** Opaque regex can obscure behavior and cause pathological MSVC performance. Simplify safely, especially privacy redaction and registration parsing.

**Contract boundary.** Readable bounded scanners/token parsers where feasible; explicit limits and error offsets; redaction conservative fail-safe, no secret echo. Keep justified bounded regex.

**Design choice and non-goals.** Not a regex ban. Prefer existing parser for structured JSON; don't invent general language. Security semantics take precedence over performance.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Inventory regex use sites and input trust/limits, identify worst cases.
2. Replace simple ID/heading/path/token validation with explicit digit/prefix/line scans or typed schema; no regex-derived Markdown registration in active path.
3. Redesign privacy.cpp long input handling with bounded processing and conservative redaction; measure >1 MB reported issue on MSVC, adversarial malformed/Unicode/path/credential cases.
4. Separate parsing semantics from formatting; document retained regex examples and complexity justification.
5. Test exact accepted/rejected cases and independent redaction expectations; no risky logging of secrets.
6. If ambiguous or limit exceeded, withhold sensitive text with clear status rather than return raw input.

**Acceptance casebook — R8F10.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F10-AC01 — Simple IDs

- **Fixture and precondition:** MG-999, MG-1000 and E02 plus invalid prefix/sign/Unicode digit.
- **Procedure:** parse explicit ASCII grammar where contract requires.
- **Pass condition:** correct stable IDs and clear errors.
- **Adverse/control:** no regex overmatch.
- **Evidence for reviewer:** hand expected table.

##### R8F10-AC02 — Long redaction

- **Fixture and precondition:** synthetic 1 MB+ text with planted fake credential at beginning/middle/end.
- **Procedure:** run bounded redaction and measure on MSVC.
- **Pass condition:** no secret survives and time/memory bounded by approved limit.
- **Adverse/control:** limit refusal with safe placeholder not raw output.
- **Evidence for reviewer:** sanitized timing and leakage checks.

##### R8F10-AC03 — Unicode

- **Fixture and precondition:** paths and mixed Unicode, escaped JSON key/value, confusable separators.
- **Procedure:** run existing and candidate privacy cases.
- **Pass condition:** preserve intended safe output and redact sensitive variants.
- **Adverse/control:** ambiguous form safely withheld.
- **Evidence for reviewer:** independent expected fixtures.

##### R8F10-AC04 — Malformed registration

- **Fixture and precondition:** typed manifest with bad ID/duplicate/missing fields.
- **Procedure:** load.
- **Pass condition:** field-level refusal before execution.
- **Adverse/control:** no fallback parse of old Markdown or partial registry.
- **Evidence for reviewer:** negative test.

##### R8F10-AC05 — Boundary scanner

- **Fixture and precondition:** tokens at start/end/adjacent punctuation and repeated delimiters.
- **Procedure:** validate complete token not substring.
- **Pass condition:** accepted cases match intended grammar.
- **Adverse/control:** adversarial repeated input no pathological backtracking.
- **Evidence for reviewer:** profile and golden cases.

##### R8F10-AC06 — Retained regex

- **Fixture and precondition:** pattern genuinely simpler with length-bound input.
- **Procedure:** review example, complexity and negative tests.
- **Pass condition:** justified bounded pattern accepted.
- **Adverse/control:** unbounded unreviewed pattern flagged.
- **Evidence for reviewer:** regex inventory disposition.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. Disable affected unsafe output path or revert bounded scanner change if regression; maintain safe withholding, no fallback to unredacted output.

#### R8F11 — Independent SMF event contract and canonical note model

**Phase:** 2. **Entry prerequisites:** 07,08,06. **Accountable roles:** MIDI/core engineer; independent parser QA. **Authority/trace:** E3, U06, O.

**Problem and value.** Valid-looking .mid may lose notes or misalign tracks. Establish exact event semantics and independent oracle before adding export features.

**Contract boundary.** Canonical symbolic event model with ticks/timebase, track/channel/pitch/velocity, duration, tempo/meter/control/meta and explicit overlap policy; independent SMF reader/golden fixtures; format 0/1 contract.

**Design choice and non-goals.** No MIDI 2.0 or proprietary format expansion. Independent reader does not call product parser/exporter or share critical event logic. Use standard data not new score format.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Audit existing importer/exporter and overlap issue reported in manuscript.
2. Read SMF authority and current host behavior.
3. Define same-tick ordering, note-on velocity zero, note pairing, channel mapping, timebase/VLQ, chunk length/format, end-of-track, tempo/meter maps and unsupported metadata.
4. Use checked arithmetic/bounded allocations; define intentional overlaps and note-off matching, no silent loss.
5. Build independent parser using separate implementation and hand-authored bytes; compare canonical events and same-build exact bytes separately.
6. Add malformed and stress fixtures, maintain public compatibility.
7. Validate actual note content, not file extension.
8. Confirm legal host transformations and documentation requirements.

**Acceptance casebook — R8F11.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F11-AC01 — Header/chunks

- **Fixture and precondition:** hand-built format 1 with tempo track and two note tracks.
- **Procedure:** parse independently and compare expected events/track count.
- **Pass condition:** correct header, lengths, PPQ and EOT.
- **Adverse/control:** truncated/oversize chunk refused before allocation.
- **Evidence for reviewer:** byte fixture and oracle report.

##### R8F11-AC02 — Velocity zero

- **Fixture and precondition:** note-on vel>0 followed by note-on vel0 at expected tick.
- **Procedure:** decode note lifecycle.
- **Pass condition:** one note exact duration.
- **Adverse/control:** missing off/stuck note reported or refused per policy.
- **Evidence for reviewer:** golden event list.

##### R8F11-AC03 — Same-pitch overlap

- **Fixture and precondition:** two overlapping identical pitch/channel notes with distinct starts and offs.
- **Procedure:** apply documented pairing/export rule.
- **Pass condition:** no silent disappearance, deterministic representation or explicit warning.
- **Adverse/control:** unmatched off and ambiguous conversion tested.
- **Evidence for reviewer:** before/after note list and policy.

##### R8F11-AC04 — Tempo/meter

- **Fixture and precondition:** multi-track piece with tempo changes and 7/8 to 4/4 transition.
- **Procedure:** parse map and reconstruct ticks.
- **Pass condition:** common timebase and expected boundaries.
- **Adverse/control:** wrong metadata alone doesn't pass.
- **Evidence for reviewer:** hand calculated positions.

##### R8F11-AC05 — Malformed VLQ

- **Fixture and precondition:** long continuation, overflow, negative conceptual delta, running status after meta where disallowed.
- **Procedure:** parse.
- **Pass condition:** bounded refusal with offset/status.
- **Adverse/control:** no crash or excessive memory.
- **Evidence for reviewer:** fuzz/negative record.

##### R8F11-AC06 — Channel/control

- **Fixture and precondition:** percussion role channel policy, melodic programs, sustain/pitch bend fixture.
- **Procedure:** export/import.
- **Pass condition:** events preserved under declared support, unsupported events explicit.
- **Adverse/control:** no accidental program change or cross-track desync.
- **Evidence for reviewer:** canonical compare.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. Block release on lost/stuck notes or malformed acceptance; revert exporter changes independently and record unsupported cases honestly.

#### R8F12 — Producer-ready export pack and standard file handoff

**Phase:** 2. **Entry prerequisites:** 11,07. **Accountable roles:** Export engineer + UI/DAW reviewer. **Authority/trace:** E3, U07.

**Problem and value.** Musicians need usable files, not just raw events. Align tracks and optional clips, preserve maps and make handoff obvious without proprietary plugin.

**Contract boundary.** Existing export API extended only where gaps found: whole-song SMF1, named per-track MIDI from common origin, optional section/loop clips, project/MGL and version/seed manifest, optional lawful WAV preview; SMF0 fallback.

**Design choice and non-goals.** File export primary; no plugin, no DAW-native session format. A generated manifest is machine metadata, not a new prose doc. Include only necessary artifacts.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Audit current export and sample pack behavior.
2. Define default track naming/role/channel and program policy, common start/end, tempo/meter/markers, optional clips and pickup/tail behavior.
3. Use independent SMF contract; decide format 1 layout, per-track map inclusion and host limitations.
4. Safe file naming, collision/overwrite confirmation, atomic bundle or explicit partial failure status; deterministic output when requested.
5. Reuse existing export UI/CLI and workspace rather than new exporter.
6. Document instrument hints, no claim MIDI contains actual synth sounds; preview optional.
7. Verify on actual DAWs via F22.
8. Consider direct drag only in F22 feasibility scope.

**Acceptance casebook — R8F12.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F12-AC01 — Aligned tracks

- **Fixture and precondition:** four-track arrangement with initial silence on one track and varying lengths.
- **Procedure:** export whole song and per-track pack.
- **Pass condition:** absolute ticks and common start preserved, names/roles mapped.
- **Adverse/control:** no strip-leading-silence drift.
- **Evidence for reviewer:** independent parser comparison.

##### R8F12-AC02 — Section clip

- **Fixture and precondition:** 8-bar selected region with pickup and sustain crossing boundary.
- **Procedure:** export per documented trim/carry policy.
- **Pass condition:** correct loop length, explicit tail/pickup handling, no stuck note.
- **Adverse/control:** invalid range refused.
- **Evidence for reviewer:** golden boundary events.

##### R8F12-AC03 — Tempo map

- **Fixture and precondition:** song with multiple tempo/metre changes.
- **Procedure:** export pack.
- **Pass condition:** whole and relevant per-track files consistent with policy.
- **Adverse/control:** unsupported host metadata documented not silently asserted.
- **Evidence for reviewer:** oracle and host checklist.

##### R8F12-AC04 — File safety

- **Fixture and precondition:** target directory with collisions, reserved names, Unicode and permission failure.
- **Procedure:** export with explicit choice.
- **Pass condition:** safe names and no overwrite without consent, clear partial/atomic result.
- **Adverse/control:** path traversal refused.
- **Evidence for reviewer:** filesystem fault evidence.

##### R8F12-AC05 — Reproducibility

- **Fixture and precondition:** same project/build/seed repeated export with canonical options.
- **Procedure:** compare symbolic and byte contract.
- **Pass condition:** identical where guaranteed, timestamp/manifest policy explicit.
- **Adverse/control:** don't confuse preview WAV variation with MIDI identity.
- **Evidence for reviewer:** hash record.

##### R8F12-AC06 — User task

- **Fixture and precondition:** novice chooses export and imports into available host.
- **Procedure:** complete named track mapping with no engineering docs.
- **Pass condition:** report task time, confusion and unsupported behavior.
- **Adverse/control:** no fake human feedback.
- **Evidence for reviewer:** actual exported files and observed checklist.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. Keep existing export path as fallback if new option fails; no partial silent bundle or overwrite; revert new behavior without data loss.

#### R8F13 — Actual-note intent and constraint validation

**Phase:** 2. **Entry prerequisites:** 11,06,09. **Accountable roles:** Music-domain engineer + independent theory reviewer. **Authority/trace:** U09, E1/E2/E4, D23.

**Problem and value.** A plan can repeat key/tempo metadata without actual music satisfying the brief. Validate realized content and distinguish hard requests from suggestions.

**Contract boundary.** Typed constraint/intent result: requirement ID, scope, observed value, pass/fail/ambiguous/not applicable, diagnostic location and evidence; no universal aesthetic score.

**Design choice and non-goals.** No attempt to prove music is good using a single number; ambiguous musical attributes may be not_estimable. Hard vs soft distinction versioned.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Audit existing MGL lint, metrics and validation; separate brief parsing, requested vs inferred/default fields, actual events and interpretation.
2. Define hard constraints for explicit meter/tempo/form/roles/register/locks and supported harmony/rhythm semantics.
3. Independent check computes from notes/maps, not copied metadata.
4. Use style-conditioned diagnostics for key ambiguity, intentional chromaticism, silence/density and expressive timing.
5. Return clear location and expected/actual; do not automatically rewrite.
6. Test planted metadata-only correctness, missing/ambiguous constraints and unsupported requests.
7. Reuse existing theory APIs while independent oracle remains separate.

**Acceptance casebook — R8F13.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F13-AC01 — Key metadata trap

- **Fixture and precondition:** plan says D minor while generated notes deliberately fit unrelated material.
- **Procedure:** inspect actual notes and confidence.
- **Pass condition:** metadata alone does not satisfy constraint.
- **Adverse/control:** modal ambiguity reported not false certainty.
- **Evidence for reviewer:** independent note fixture.

##### R8F13-AC02 — Tempo/meter trap

- **Fixture and precondition:** metadata says 128/4/4 but event map differs.
- **Procedure:** validate realized map and bar timing.
- **Pass condition:** detect actual mismatch.
- **Adverse/control:** default/inferred tempo labelled.
- **Evidence for reviewer:** expected tick table.

##### R8F13-AC03 — Role/register

- **Fixture and precondition:** requested bass range and percussion role with out-of-range planted notes.
- **Procedure:** validate scoped notes.
- **Pass condition:** location-specific failure for explicit hard range.
- **Adverse/control:** style suggestion remains advisory.
- **Evidence for reviewer:** independent expected notes.

##### R8F13-AC04 — Form

- **Fixture and precondition:** brief requires sections and lengths, track events extend or gap unexpectedly.
- **Procedure:** compare actual arrangement and explicit boundary policy.
- **Pass condition:** detect truncation/extra bars.
- **Adverse/control:** intentional intro silence permitted if specified.
- **Evidence for reviewer:** form timeline.

##### R8F13-AC05 — Ambiguous request

- **Fixture and precondition:** brief with mood term only and no key.
- **Procedure:** interpret defaults and diagnostics.
- **Pass condition:** no fabricated explicit requirement, ask/choose documented default.
- **Adverse/control:** unsupported command clear.
- **Evidence for reviewer:** request/plan/result trace.

##### R8F13-AC06 — Intentional chromaticism

- **Fixture and precondition:** licensed/synthetic jazz passing notes against key.
- **Procedure:** apply style-conditioned rule.
- **Pass condition:** do not mark every out-of-key note invalid.
- **Adverse/control:** hard note bounds still enforced.
- **Evidence for reviewer:** paired positive/negative fixtures.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. If constraint evaluator falsely rejects intended music, downgrade specific diagnostic to advisory pending independent review rather than silently weakening hard safety.

#### R8F14 — Scoped regeneration and exact edit-scope protection

**Phase:** 2. **Entry prerequisites:** 11,13,09. **Accountable roles:** Workspace/composer engineer + QA. **Authority/trace:** E1, U10/U14/U16, F, N.

**Problem and value.** The core differentiator is editing musical material without destroying the user's work. Scope and locks are hard transactional invariants.

**Contract boundary.** Existing workspace revision/lock/patch APIs, selection as typed track/role/time region, candidate proposal with base revision and exact event diff; accept/reject/undo, deterministic seed.

**Design choice and non-goals.** Simplest safe transaction over existing workspace, not new revision system. No automatic global fix or overwrite. Partial regeneration need not require paid model.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Audit existing lock and regeneration semantics including overlapping notes, controllers, section spans and concurrent revision checks.
2. Define editable intersection of selection and unlocked material; preserve all outside and protected elements including crossing-boundary note policy.
3. Generate proposal in isolated candidate, never mutate accepted workspace until explicit accept and correct revision.
4. Offer small number distinct alternatives with shared audition origin; user may reject all.
5. Show factual diff (notes/time/track and requested changes), undo via revision.
6. Reject stale/invalid proposals atomically.
7. Test independent canonical events and negative mutations for exact protection, with imported MIDI use case if N accepted.
8. Separate basic lock-and-replace from context-aware F15; no hidden behavior change.

**Acceptance casebook — R8F14.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F14-AC01 — Lock outside

- **Fixture and precondition:** synthetic four-track 16-bar project, selected lead bars 5–8, melody/chord locks.
- **Procedure:** generate candidate and accept.
- **Pass condition:** events outside scope and all locks exact, changes only allowed region.
- **Adverse/control:** planted one-tick outside change rejected.
- **Evidence for reviewer:** independent event diff.

##### R8F14-AC02 — Crossing note

- **Fixture and precondition:** note begins before selection and ends within/after.
- **Procedure:** regen region under defined policy.
- **Pass condition:** protected span retained or explicit refused, no silent truncation.
- **Adverse/control:** overlap pairing independent.
- **Evidence for reviewer:** golden boundary events.

##### R8F14-AC03 — Stale revision

- **Fixture and precondition:** create proposal at revision A then user edits project B.
- **Procedure:** attempt accept A.
- **Pass condition:** reject stale proposal with rebase/regenerate path, B intact.
- **Adverse/control:** no silent overwrite.
- **Evidence for reviewer:** workspace hashes.

##### R8F14-AC04 — Reject and undo

- **Fixture and precondition:** Accepted workspace at revision A with protected events and at least two valid unaccepted candidate proposals based on A.
- **Procedure:** Audition multiple proposals, reject all and independently verify the accepted state; then generate or reopen a valid candidate, explicitly accept it and undo the revision.
- **Pass condition:** Audition and rejection do not modify the accepted revision; undo restores exact prior canonical events and project state under the declared revision policy.
- **Adverse/control:** Cancel or simulated crash during preview/save must not create an accepted partial edit; stale candidate or outside-scope mutation is rejected.
- **Evidence for reviewer:** Before/after and restored revision lineage, canonical event hashes, actual fault/recovery status and independent diff.


##### R8F14-AC05 — Determinism

- **Fixture and precondition:** repeat same seed/scope/base revision/version.
- **Procedure:** compare proposals.
- **Pass condition:** same candidate contract deterministic, unrelated locked role unaffected.
- **Adverse/control:** different seed not guaranteed better.
- **Evidence for reviewer:** hashes and diversity diagnostic.

##### R8F14-AC06 — Imported idea

- **Fixture and precondition:** owned synthetic MIDI imported with hook and explicit lock.
- **Procedure:** generate bass/drums in scope.
- **Pass condition:** original hook unchanged, new tracks align and playable.
- **Adverse/control:** unlicensed/private input not exported to study.
- **Evidence for reviewer:** actual MIDI and provenance.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. If scope or revision safety fails, disable affected scoped mode until fixed; accepted song remains unchanged; ordinary revert candidate commits.

#### R8F15 — Context-aware region regeneration and musical continuity

**Phase:** 2. **Entry prerequisites:** 14,13,06. **Accountable roles:** Music-domain engineer; independent research. **Authority/trace:** M/L/O proposed within E1.

**Problem and value.** Simple region replacement may preserve notes yet create an abrupt musical join. Evaluate context-aware regeneration as a narrow improvement, not a new generator framework.

**Contract boundary.** Immutable context with preceding/following phrase, harmony spans, accent pattern, motif and role hints; candidate generation uses allowed region only; independent boundary diagnostics; basic comparator retained.

**Design choice and non-goals.** Avoid neural model training and complex search; use existing theory/generators. A context mechanism is valuable only if independent diagnostics and actual audition show benefit within style.

**Implementation sequence (Spec Kit tasks after actual inspection):**

1. Inspect existing generator context and MGL patch/compile behavior.
2. Define context window with explicit units and missing-context policy; read adjacent protected notes without modifying.
3. Candidate generator considers harmonic entry/exit, rhythm alignment, motif compatibility, density and register continuity; simple deterministic rules first.
4. Distinguish deliberate contrast from accidental discontinuity.
5. Build fair basic lock-and-replace using same scope/locks/seed/budget and no extra context; compare paired development briefs.
6. Preserve hard invariants; if no feasible candidate, report conflict or request narrower/changed constraint, no lock bypass.
7. Keep all candidates/negative results in research, choose product alternatives transparently.
8. F15 implements only if M/O approved; approved F comparison stays baseline.

**Acceptance casebook — R8F15.** Record case status and actual artifact/command in the feature evidence; expected behavior is to be ratified independently, not obtained by echoing the product implementation. The following cases intentionally exercise different failure surfaces, not a numeric test-count quota.

##### R8F15-AC01 — Harmonic join

- **Fixture and precondition:** region before dominant-to-tonic cadence with neighboring locked chords.
- **Procedure:** basic vs context-aware regen on same brief/seed.
- **Pass condition:** both preserve locks, context diagnostic assesses prepared/resolved transition.
- **Adverse/control:** no assumption context wins.
- **Evidence for reviewer:** paired MIDI, hand expected boundary.

##### R8F15-AC02 — Rhythm join

- **Fixture and precondition:** region enters after syncopated pickup and leads to fixed accent.
- **Procedure:** regenerate within scope.
- **Pass condition:** measure onset/accent relationship and boundary timing, listen paired.
- **Adverse/control:** intentional contrast allowed.
- **Evidence for reviewer:** paired event records.

##### R8F15-AC03 — Motif continuity

- **Fixture and precondition:** fixed hook before/after region.
- **Procedure:** context supplies motif identity/rhythm.
- **Pass condition:** candidate variation preserves chosen relation while changing authorized notes.
- **Adverse/control:** do not claim match solely by metadata.
- **Evidence for reviewer:** independent motif check.

##### R8F15-AC04 — Empty context

- **Fixture and precondition:** selection at song start/end or no neighbor.
- **Procedure:** generate with declared fallback.
- **Pass condition:** no out-of-range read or fabricated motif, result marked context unavailable.
- **Adverse/control:** same hard lock policy.
- **Evidence for reviewer:** negative cases.

##### R8F15-AC05 — Constraint conflict

- **Fixture and precondition:** locked adjacent harmony incompatible with requested hard register/motif.
- **Procedure:** attempt context-aware candidate.
- **Pass condition:** refusal/limited feasible alternative without rewriting locks.
- **Adverse/control:** no silent relaxation.
- **Evidence for reviewer:** typed error and workspace hash.

##### R8F15-AC06 — Fair comparison

- **Fixture and precondition:** same brief/seed/allowed region/instrument rendering and resources across basic/context arms.
- **Procedure:** run paired local development experiment.
- **Pass condition:** all outcomes incl failures recorded, metrics defined before inspection.
- **Adverse/control:** no selection of best seeds or claim of population preference.
- **Evidence for reviewer:** manifest and anonymous listening pair.

**Exit and handback.** Independent review must establish the contract boundary and all relevant AC cases, identify intentional differences versus the baseline, check affected predecessor and downstream callers, preserve critical assertions and mutation groups, verify actual source readability and record any unimplemented or deferred condition. For musical output, supply actual MIDI and an audition/import method where applicable; subjective observations have a declared human scope. For technical-only features, do not invent a musical claim. Record candidate commit, reachable Spec Kit commit, actual tests and failures, resource measurements if applicable, and remaining blockers in the ledger. If context produces worse/monotonous music or violates locks, keep basic regen as default and retain experimental candidate only with explicit scope.


### 8.2 Musical development, producer workflow, testing and native infrastructure

#### R8F16 — Motif identity and phrase development

**Phase:** 2. **Predecessors:** 13,14;15 if approved. **Roles:** Music domain and independent theory QA. **Authority:** E1/E2; proposed N/O.

**Problem and value.** Preserve memorable ideas while developing them, without a separate Musical DNA visualization engine.

**Contract boundary.** Existing MGL THEME, sections, patches, note IDs and typed transformations; explicit selected source, permitted relation, scope, seed and revision.

**Implementation sequence:**

1. Audit existing transforms.
2. Define motif identity from actual events and a declared transform, not metadata.
3. Implement transposition, rhythmic variation, sequence, augmentation/diminution and answer only where useful and supported.
4. Preserve locked material; check register and phrase duration.
5. Use existing workspace diff and undo.
6. Compare paired MIDI against simple repetition; no claim every variation sounds better.

**Design limits and rollback.** Do not introduce another DSL or graph renderer. Retain basic scoped generation if transform fails.

**Acceptance casebook:**

##### R8F16-AC01 — Literal hook

- **Fixture:** Four-bar fixed hook with interval/rhythm pattern.
- **Procedure:** Create transposed answer in unlocked phrase.
- **Expected:** Original exact; answer interval relationship, duration and range as specified.
- **Negative or control:** Out-of-range transpose explicitly refused or permitted alternative.
- **Reviewer evidence:** Hand note pairs and MIDI.

##### R8F16-AC02 — Rhythmic variation

- **Fixture:** Fixed contour and known tick grid.
- **Procedure:** Vary rhythm in selected phrase.
- **Expected:** Duration sum and permitted rhythm relations, protected material exact.
- **Negative or control:** Overrun or negative duration detected.
- **Reviewer evidence:** Worked tick table.

##### R8F16-AC03 — Phrase ending

- **Fixture:** Repeated motif with requested alternate final two beats.
- **Procedure:** Generate variation.
- **Expected:** First portion retained and landing condition evaluated from notes.
- **Negative or control:** Wrong cadence planted; intentional ambiguity advisory.
- **Reviewer evidence:** Paired boundary diagnostics.

##### R8F16-AC04 — Imported motif

- **Fixture:** Synthetic owned MIDI with multiple voices.
- **Procedure:** Select one phrase and generate accompaniment.
- **Expected:** Selected hook exact, new roles aligned.
- **Negative or control:** Ambiguous selection clarified, private input not disclosed.
- **Reviewer evidence:** Project and MIDI diff.

##### R8F16-AC05 — Constraint conflict

- **Fixture:** Locked rhythm and too-short destination.
- **Procedure:** Request augmentation.
- **Expected:** Typed refusal without truncation or unlock.
- **Negative or control:** Cancel leaves workspace intact.
- **Reviewer evidence:** Revision hash.

##### R8F16-AC06 — Audition

- **Fixture:** Same source, repetition vs variation with fixed render.
- **Procedure:** Blind owner/volunteer comparison.
- **Expected:** Ties/neither recorded; scope limited to actual listeners.
- **Negative or control:** No promotion from motif metric alone.
- **Reviewer evidence:** Anonymous pairs and ratings.

#### R8F17 — Loop-to-song, coordinated arrangement and transitions

**Phase:** 2. **Predecessors:** 13,14,16. **Roles:** Composition engineer and producer reviewer. **Authority:** E2; proposed K/O.

**Problem and value.** A repeated loop is not necessarily a song. Generate intentional sections, thematic development and role coordination.

**Contract boundary.** Existing arrangement/timeline and MGL form, extension request with source motif, target bars, roles, locks, tempo/meter and versioned recipe.

**Implementation sequence:**

1. Inspect current forms and templates.
2. Define section-level role and energy policy, entry/exit and source relationship.
3. Develop distinct sections, complement rhythm/harmony, use fills and pickups in editable region.
4. Preserve requested silence, odd meter, boundary note policy and user material.
5. Compare repeat-only/current arrangement to candidate, audition actual full pieces, retain failures.

**Design limits and rollback.** Reuse native generator/arranger; no new framework, mastering or universal quality score. Failed extension leaves source intact.

**Acceptance casebook:**

##### R8F17-AC01 — Eight-bar source

- **Fixture:** Locked hook and 64-bar requested arrangement.
- **Procedure:** Generate intro/build/chorus/break/final.
- **Expected:** Exact total bars, protected material and role presence; structure actual.
- **Negative or control:** Repeat-only or truncated version diagnosed.
- **Reviewer evidence:** Full MIDI and timeline.

##### R8F17-AC02 — Odd meter

- **Fixture:** 3/4 or 7/8 source with compatible form.
- **Procedure:** Extend sections.
- **Expected:** Correct tick boundaries and pickup policy.
- **Negative or control:** Unsupported meter conversion refused.
- **Reviewer evidence:** Independent tick map.

##### R8F17-AC03 — Role dropout

- **Fixture:** Drums intentionally absent in breakdown.
- **Procedure:** Generate actual arrangement.
- **Expected:** Silence and re-entry exactly where intended.
- **Negative or control:** Missing required drums elsewhere flagged.
- **Reviewer evidence:** Per-section role list.

##### R8F17-AC04 — Transition

- **Fixture:** Fixed adjacent harmony and contrasting sections.
- **Procedure:** Add fill/pickup locally.
- **Expected:** Timing and lock invariants; deliberate contrast allowed.
- **Negative or control:** Plant outside-scope note.
- **Reviewer evidence:** Event diff and audition.

##### R8F17-AC05 — Long form

- **Fixture:** Representative 3–5 minute piece.
- **Procedure:** Generate/export and cancel separate attempt.
- **Expected:** Finite resource use, complete notes, deterministic version.
- **Negative or control:** No accepted partial on timeout.
- **Reviewer evidence:** MIDI and timings.

##### R8F17-AC06 — Baseline

- **Fixture:** Repeat-only, existing and proposed arrangement same brief.
- **Procedure:** Compare structure and audition.
- **Expected:** All attempts and uncertainty; no assumption candidate wins.
- **Negative or control:** No best-seed selection.
- **Reviewer evidence:** Paired full pieces.

#### R8F18 — Groove, articulation, dynamics and rhythm coordination

**Phase:** 2. **Predecessors:** 13,16,17. **Roles:** Rhythm engineer and independent music QA. **Authority:** E2/E4; proposed O/K.

**Problem and value.** MIDI can sound mechanical despite valid notes. Add purposeful timing and dynamics rather than random jitter.

**Contract boundary.** Role-specific deterministic beat/tick offsets, phrase velocities/articulation, groove policies and optional understandable controls tied to actual event differences.

**Implementation sequence:**

1. Audit existing expression and humanize.
2. Separate grid from expressive offset, define swing and odd-meter bounds.
3. Coordinate bass/drum accents, dynamic contour, articulation and rests.
4. Preserve duration positivity, note order, locked events and region boundaries.
5. Compare straight vs controlled variation.
6. Measure actual onset differences and listen with same rendering.
7. Expose more space/energy/tightness only after review.

**Design limits and rollback.** No uncontrolled jitter or trained performance model. Keep straight mode and disable poorly supported recipes.

**Acceptance casebook:**

##### R8F18-AC01 — Swing

- **Fixture:** Known PPQ with eighth-note pairs and specified swing.
- **Procedure:** Apply deterministic offset.
- **Expected:** Expected offsets and downbeats, no negative ticks.
- **Negative or control:** Wrong beat conversion fails.
- **Reviewer evidence:** Hand tick table.

##### R8F18-AC02 — Accent relationship

- **Fixture:** Kick and bass shared accents plus complementary offbeats.
- **Procedure:** Generate variations.
- **Expected:** Actual intended relationship; not identical rhythms by default.
- **Negative or control:** Displaced accent diagnosed.
- **Reviewer evidence:** Paired MIDI.

##### R8F18-AC03 — Dynamics

- **Fixture:** Phrase with locked lead and editable accompaniment.
- **Procedure:** Apply velocity curve.
- **Expected:** Valid velocities and meaningful contour; lead exact.
- **Negative or control:** Zero note-on velocity misuse detected.
- **Reviewer evidence:** Event diff.

##### R8F18-AC04 — Articulation

- **Fixture:** Repeated pitch with staccato/legato request.
- **Procedure:** Transform durations.
- **Expected:** Positive duration and documented overlap policy.
- **Negative or control:** Hanging note or boundary drift fails.
- **Reviewer evidence:** Oracle result.

##### R8F18-AC05 — Energy/space

- **Fixture:** Same region/seed, two explicit controls.
- **Procedure:** Generate alternatives.
- **Expected:** Observable role-specific density/dynamics differences.
- **Negative or control:** No silent tempo or protected edit.
- **Reviewer evidence:** Diff and audition.

##### R8F18-AC06 — Odd grouping

- **Fixture:** 7/8 2+2+3 accents.
- **Procedure:** Apply groove.
- **Expected:** Grouping and loop duration correct.
- **Negative or control:** No implicit 4/4 conversion.
- **Reviewer evidence:** Rhythm fixture.

#### R8F19 — Evidence-backed presets and strategy lifecycle

**Phase:** 2/5. **Predecessors:** 06,13,17,18 for recipe interface; final promotion uses F37 evidence if approved. **Roles:** Catalog engineer and research lead. **Authority:** C/E5; proposed J/K/I/Q.

**Problem and value.** Replace arbitrary quotas with useful curated recipe/strategy choices while preserving experimental breadth.

**Contract boundary.** Existing registry with stable ID, version, role/style/use case, bounds, evidence, state promoted/experimental/needs improvement/retired and limitations.

**Implementation sequence:**

1. Inventory 292 reported strategies and actual saved-project references.
2. Select candidates based on use-case evidence, no mandatory 30.
3. Build coordinated recipes from existing roles, form and expression.
4. Keep working experimental strategies accessible; retire only verified duplicates/defects with migration evidence.
5. Record promotion criteria, technical/subjective scope and version.
6. Remove quota governance with authority amendment.

**Design limits and rollback.** No global ranking, forced quota or hidden substitution. Demote rather than delete if evidence weak.

**Acceptance casebook:**

##### R8F19-AC01 — Stable ID

- **Fixture:** Legacy project referencing experimental strategy.
- **Procedure:** Load after curation.
- **Expected:** Same compatible ID or explicit migration.
- **Negative or control:** Unknown ID refused; no hidden replacement.
- **Reviewer evidence:** Compatibility fixture.

##### R8F19-AC02 — Role specificity

- **Fixture:** Minimal techno bass and melodic task.
- **Procedure:** Evaluate intended roles.
- **Expected:** Promotion scoped to use case.
- **Negative or control:** No universal score.
- **Reviewer evidence:** Evidence table.

##### R8F19-AC03 — Recipe

- **Fixture:** Existing engines with role/range/tempo constraints.
- **Procedure:** Validate and generate.
- **Expected:** Actual compatible roles and form.
- **Negative or control:** Invalid pairing refused.
- **Reviewer evidence:** Manifest/MIDI.

##### R8F19-AC04 — Evidence grade

- **Fixture:** Technical-only passed candidate.
- **Procedure:** Review label.
- **Expected:** No claim of listening validation.
- **Negative or control:** Stale evidence prevents unsupported promotion.
- **Reviewer evidence:** Decision record.

##### R8F19-AC05 — Retirement

- **Fixture:** Suspected duplicate with external caller.
- **Procedure:** Audit and compare.
- **Expected:** Retain until safe migration approved.
- **Negative or control:** No deletion to meet count.
- **Reviewer evidence:** Caller and regression map.

##### R8F19-AC06 — Version change

- **Fixture:** Modified rhythmic recipe.
- **Procedure:** Compare paired old/new output.
- **Expected:** Intentional version difference and limitations.
- **Negative or control:** Weak evidence demotes candidate.
- **Reviewer evidence:** MIDI and review.

#### R8F20 — Audition alternatives and quick offline inspiration

**Phase:** 2. **Predecessors:** 14,17,19. **Roles:** Studio engineer and human reviewer. **Authority:** E1/E2/E5; U14/U15.

**Problem and value.** Fast aligned audition and reversible choices make music exploration enjoyable without paid setup.

**Contract boundary.** Existing Studio, transport, workspace alternatives and proposals; clear offline entry, common audition origin, factual differences, accept/reject/undo.

**Implementation sequence:**

1. Audit start screen and modes.
2. Simplify short brief/style/length/optional key/tempo/seed.
3. Provide a few truly distinct alternatives, label duplicates.
4. Reuse transport with fixed audition context and safe cancellation.
5. Explain actual note/role changes, not fabricated AI reasoning.
6. Preserve consent, explicit fallback and no accepted mutation during audition.
7. Measure first playable result separately from user decision.

**Design limits and rollback.** No second playback engine, forced account, decorative dashboard or universal score. Existing export path remains fallback.

**Acceptance casebook:**

##### R8F20-AC01 — First offline song

- **Fixture:** Clean install no key or network.
- **Procedure:** Compose and audition short sketch.
- **Expected:** Actual playable MIDI, no network.
- **Negative or control:** Transport spy detects call.
- **Reviewer evidence:** Task log.

##### R8F20-AC02 — Diversity

- **Fixture:** Multiple seeds/variants of same brief.
- **Procedure:** Compare canonical events.
- **Expected:** Duplicates collapsed or marked.
- **Negative or control:** Metadata-only differences not counted.
- **Reviewer evidence:** Event report.

##### R8F20-AC03 — Aligned audition

- **Fixture:** Two variants at same selected bar.
- **Procedure:** Switch and stop preview.
- **Expected:** Common origin and no stuck note.
- **Negative or control:** Cancel clears preview.
- **Reviewer evidence:** Transport test.

##### R8F20-AC04 — Reject all

- **Fixture:** Several proposals auditioned.
- **Procedure:** Reject then inspect revision.
- **Expected:** Accepted song exact.
- **Negative or control:** Crash during preview recovers.
- **Reviewer evidence:** Hashes.

##### R8F20-AC05 — AI refusal

- **Fixture:** Unavailable provider or denied consent.
- **Procedure:** Explicit offline choice.
- **Expected:** Reason shown, no silent provider retry.
- **Negative or control:** Mock verifies zero transport.
- **Reviewer evidence:** UI state.

##### R8F20-AC06 — Latency

- **Fixture:** Same host representative sketch.
- **Procedure:** Time generation/render/preview separately.
- **Expected:** Actual timings and responsiveness.
- **Negative or control:** No duplicate/corrupt result for speed.
- **Reviewer evidence:** MIDI and samples.

#### R8F21 — Small actionable quality inspector

**Phase:** 2. **Predecessors:** 11,13,14,18. **Roles:** Analysis/Studio and independent QA. **Authority:** E4; U13.

**Problem and value.** Meaningful issue locations and reversible repairs are better than a 124-metric dashboard.

**Contract boundary.** Hard errors vs advisories, rule/version/location/observed value, optional repair preview through existing revision/locks.

**Implementation sequence:**

1. Audit current diagnostics.
2. Begin stuck/overlap, empty required roles, register clash and actual intent mismatch.
3. Distinguish intended silence/dissonance.
4. Use independent rules and positive/negative cases.
5. Show factual location, repair only in allowed scope, preview and undo.
6. Keep ambiguous cases advisory/refused; no automatic global fix.

**Design limits and rollback.** No music quality percent. Disable misleading diagnosis rather than weaken file integrity.

**Acceptance casebook:**

##### R8F21-AC01 — Hanging note

- **Fixture:** Synthetic missing note-off.
- **Procedure:** Inspect.
- **Expected:** Location and hard issue identified.
- **Negative or control:** Repair not silently saved.
- **Reviewer evidence:** Golden.

##### R8F21-AC02 — Intentional silence

- **Fixture:** Breakdown role explicitly empty.
- **Procedure:** Inspect.
- **Expected:** No false required-track error.
- **Negative or control:** Plant missing required role elsewhere.
- **Reviewer evidence:** Positive/negative.

##### R8F21-AC03 — Register clash

- **Fixture:** Crowded roles in a defined context.
- **Procedure:** Inspect.
- **Expected:** Measured overlap as advisory.
- **Negative or control:** No universal dissonance assertion.
- **Reviewer evidence:** Note ranges.

##### R8F21-AC04 — Locked repair

- **Fixture:** Issue inside protected scope.
- **Procedure:** Request repair.
- **Expected:** Refuse or ask scope change; original exact.
- **Negative or control:** Planted outside edit caught.
- **Reviewer evidence:** Hash.

##### R8F21-AC05 — Undo

- **Fixture:** Valid scoped repair.
- **Procedure:** Preview, accept, undo.
- **Expected:** Exact old revision restored.
- **Negative or control:** Stale proposal rejected.
- **Reviewer evidence:** Diff.

##### R8F21-AC06 — Metadata trap

- **Fixture:** Correct key label, conflicting notes.
- **Procedure:** Inspect.
- **Expected:** Actual evidence and ambiguity.
- **Negative or control:** No metadata-only pass.
- **Reviewer evidence:** Independent fixture.

#### R8F22 — Actual DAW roundtrip and direct-file transfer feasibility

**Phase:** 2/6. **Predecessors:** 11,12,20. **Roles:** DAW operator, platform QA. **Authority:** E3; proposed P.

**Problem and value.** Users need real host handoff. Self-parser cannot demonstrate this.

**Contract boundary.** Declared host/version matrix, actual SMF1 and aligned per-track import/edit/export/reimport; optional simple OS file drag feasibility with safe fallback.

**Implementation sequence:**

1. Inventory owner-accessible licensed hosts. **Owner 2026-12-09 (§14.2): Ableton Live (Windows) and REAPER**; Logic Pro and FL Studio not owned, unverified.
2. Read official docs for actual method.
3. Test same synthetic pack, record tempo choice, track mapping, playback instrument, edit, re-export and independent canonical comparison.
4. Record unsupported host metadata.
5. Evaluate low-complexity file drag only if supported, temp lifetime and cancellation.
6. Do not buy software or create VST/AU.

**Design limits and rollback.** Claim only tested versions/workflows. Standard Save/Export remains fallback; defer direct drag if fragile.

**Acceptance casebook:**

##### R8F22-AC01 — Whole song

- **Fixture:** Named SMF1 with tempo changes.
- **Procedure:** Import, play, export/reimport.
- **Expected:** Required events and timing preserved within stated host policy.
- **Negative or control:** Unverified host not run.
- **Reviewer evidence:** Operator checklist/files.

##### R8F22-AC02 — Aligned tracks

- **Fixture:** Per-track files with initial silence.
- **Procedure:** Import at common origin.
- **Expected:** Alignment correct; workaround explicit.
- **Negative or control:** Shifted track detected.
- **Reviewer evidence:** Tick map.

##### R8F22-AC03 — Tempo/meter

- **Fixture:** Odd meter and tempo change.
- **Procedure:** Import using documented method.
- **Expected:** Actual map behavior recorded.
- **Negative or control:** Unsupported marker explicit.
- **Reviewer evidence:** Host version.

##### R8F22-AC04 — Edit

- **Fixture:** One intentional host note edit.
- **Procedure:** Export and compare.
- **Expected:** Only expected edit/normalization.
- **Negative or control:** Unexplained loss blocks support.
- **Reviewer evidence:** Roundtrip.

##### R8F22-AC05 — File drag

- **Fixture:** Safe temporary .mid filename.
- **Procedure:** Drop/cancel if feasible.
- **Expected:** Lifetime, cleanup and fallback correct.
- **Negative or control:** Unsupported host deferred.
- **Reviewer evidence:** Manual result.

##### R8F22-AC06 — Support claims

- **Fixture:** Passed, failed and unavailable host entries.
- **Procedure:** Review guide.
- **Expected:** Only tested support claimed.
- **Negative or control:** Unverified marketing wording rejected.
- **Reviewer evidence:** Review.

#### R8F23 — Progressive controls, accessibility and producer tasks

**Phase:** 2/6. **Predecessors:** 20,21,22. **Roles:** Studio UX and QA. **Authority:** E1/E2/E4; U17/U23; proposed N/O.

**Problem and value.** Make existing advanced functions understandable without replacing the interface.

**Contract boundary.** Existing Create/Edit/Arrange/Review and professional modes, plain-language controls, accessible labels, keyboard and task paths.

**Implementation sequence:**

1. Audit panels and actual tasks.
2. Map first song, import/lock, variant/arrange, inspect/repair, export/undo.
3. Remove redundant steps only with evidence, preserve expert precision.
4. Plain language maps to actual transformations; explicit defaults/errors.
5. Test keyboard focus, names, layout, cancellation, recovery and real operator on available platforms.
6. Volunteer/owner only; no imposed CSI or >=80% success quota.

**Design limits and rollback.** No wholesale Qt rewrite or fabricated usability study. Keep reliable alternate path.

**Acceptance casebook:**

##### R8F23-AC01 — First task

- **Fixture:** No account/project.
- **Procedure:** Offline compose→audition→export.
- **Expected:** Actual time/completion and friction.
- **Negative or control:** No simulated participant.
- **Reviewer evidence:** MIDI and log.

##### R8F23-AC02 — Develop idea

- **Fixture:** Owned synthetic hook.
- **Procedure:** Import, lock, accompany, accept, undo.
- **Expected:** Hook exact and clear scope.
- **Negative or control:** Stale revision handled.
- **Reviewer evidence:** Task evidence.

##### R8F23-AC03 — Keyboard

- **Fixture:** Core tasks keyboard only.
- **Procedure:** Check focus and accessible names.
- **Expected:** All mandatory controls reachable.
- **Negative or control:** Focus loss tested.
- **Reviewer evidence:** Manual/automated.

##### R8F23-AC04 — Layout

- **Fixture:** Small window and platform fonts.
- **Procedure:** Switch modes/panels.
- **Expected:** No critical inaccessible control.
- **Negative or control:** Assistive tech unverified if absent.
- **Reviewer evidence:** Layout.

##### R8F23-AC05 — Recovery

- **Fixture:** Invalid brief or export failure.
- **Procedure:** Recover.
- **Expected:** Cause/action clear, project intact.
- **Negative or control:** No hidden resend.
- **Reviewer evidence:** Fault test.

##### R8F23-AC06 — Plain controls

- **Fixture:** Approved more-space control.
- **Procedure:** Compare selected actual notes.
- **Expected:** Understandable effect and no lock change.
- **Negative or control:** Ambiguity disclosed.
- **Reviewer evidence:** Pair and feedback.

#### R8F24 — Capability-based test taxonomy and consolidation

**Phase:** 3. **Predecessors:** 05,09,11,14. **Roles:** QA and module owners. **Authority:** D14–20; C01–C06.

**Problem and value.** Consolidate historical r6/r7 test directories while retaining assertions, not a count target.

**Contract boundary.** Stable assertion/requirement/fixture/expected provenance/label/isolation/duration/coverage/mutation map; parameterized native suites.

**Implementation sequence:**

1. Enumerate registrations, cases and assertions separately.
2. Move by capability; map every critical behavior and old Git reference.
3. Combine equivalent setup, retain separate per-case labels and true process boundaries.
4. Preserve independent expected values and mutation groups.
5. Measure rebuild/runtime and critical branch coverage; distinguish retired doc-only checks.

**Design limits and rollback.** No arbitrary test-count reduction, giant opaque batch or retries-as-pass. Restore unmapped critical checks.

**Acceptance casebook:**

##### R8F24-AC01 — Taxonomy

- **Fixture:** Mixed core/r6/r7 cases.
- **Procedure:** Classify and map.
- **Expected:** Every critical behavior successor.
- **Negative or control:** Unmapped blocks removal.
- **Reviewer evidence:** Catalog.

##### R8F24-AC02 — Parameterization

- **Fixture:** Equivalent setup, distinct inputs.
- **Procedure:** Combine.
- **Expected:** Exact case failures and expected counts.
- **Negative or control:** One planted case fails.
- **Reviewer evidence:** Per-case output.

##### R8F24-AC03 — Isolation

- **Fixture:** Crash/recovery test.
- **Procedure:** Retain separate process.
- **Expected:** Fault contained and cleanup verified.
- **Negative or control:** No shared state leak.
- **Reviewer evidence:** Fault log.

##### R8F24-AC04 — Move

- **Fixture:** Rename capability path.
- **Procedure:** Build/test affected.
- **Expected:** Consumers updated and mutant caught.
- **Negative or control:** Stale resource fails.
- **Reviewer evidence:** Gate.

##### R8F24-AC05 — Coverage

- **Fixture:** Mapped before/after critical code.
- **Procedure:** Measure branch/mutation.
- **Expected:** No critical regression.
- **Negative or control:** Denominator change disclosed.
- **Reviewer evidence:** Reports.

##### R8F24-AC06 — Honesty

- **Fixture:** Batch skips one case.
- **Procedure:** Validate result.
- **Expected:** Failure not silent green.
- **Negative or control:** Retry not pass.
- **Reviewer evidence:** Negative.

#### R8F25 — Minimal C++ fixtures replacing packed recordings

**Phase:** 3. **Predecessors:** 24,02. **Roles:** Fixture engineer and independent research. **Authority:** W16; C07; R8-22–25.

**Problem and value.** Repack landed; shrink full captures into understandable native fixtures without losing evidence.

**Contract boundary.** Small deterministic C++ builders, hand expectations, named existing Git commit/manifest/hash references. No new archive.

**Implementation sequence:**

1. Review 87f1272dae, 23 entries and MG-976–982 amendments.
2. Verify historical source and cite equivalence.
3. Map assertions/mutation groups; design minimal fixture per behavior, preserve real CLI/kill boundary.
4. Research approves conditions before pruning packed inputs.
5. Remove obsolete loaders only after caller verification; do not redo repack.

**Design limits and rollback.** No blanket exemption from product regression proof. Keep affected packed file if mapping incomplete.

**Acceptance casebook:**

##### R8F25-AC01 — Historical source

- **Fixture:** Existing named commit and manifest.
- **Procedure:** Verify reachability/hash.
- **Expected:** Exact source accessible.
- **Negative or control:** Missing blocks deletion.
- **Reviewer evidence:** Git proof.

##### R8F25-AC02 — Minimal

- **Fixture:** Large capture with one protected behavior.
- **Procedure:** Build small case.
- **Expected:** Hand expected assertion retained.
- **Negative or control:** Planted mutant fails.
- **Reviewer evidence:** Map.

##### R8F25-AC03 — Failure

- **Fixture:** Crash/timeout/not_estimable old case.
- **Procedure:** Simulate controlled fault.
- **Expected:** Status and cleanup correct.
- **Negative or control:** No accidental success.
- **Reviewer evidence:** Fault.

##### R8F25-AC04 — Mutation

- **Fixture:** All groups of entry.
- **Procedure:** Run replacement cases.
- **Expected:** Every required group retained.
- **Negative or control:** Missing group blocks prune.
- **Reviewer evidence:** Report.

##### R8F25-AC05 — Cost

- **Fixture:** Same preset packed extraction/native builder.
- **Procedure:** Measure time/disk.
- **Expected:** Actual savings disclosed.
- **Negative or control:** No skipped test comparison.
- **Reviewer evidence:** Samples.

##### R8F25-AC06 — Prune

- **Fixture:** Approved mapped fixture.
- **Procedure:** Delete active duplicate and run affected/full.
- **Expected:** No stale caller, old reference resolves.
- **Negative or control:** Planted stale path caught.
- **Reviewer evidence:** Trace.

#### R8F26 — Dependency-aware native test tiers and full gate

**Phase:** 3. **Predecessors:** 03,07,24,25. **Roles:** QA/build governance. **Authority:** D18–20; C08–C13.

**Problem and value.** Faster feedback must not suppress failures or misrepresent scope.

**Contract boundary.** Explicit fast/affected/full/extended tiers, content/config/schema cache and per-case status; full exact integration gate.

**Implementation sequence:**

1. Inspect current runners.
2. Map static/dynamic dependencies, fail closed on unknown change.
3. Cache only valid deterministic inventory keyed by actual content and configuration.
4. Batch only with diagnostics; retain independent boundaries.
5. Record exact candidate, actual executed/skipped/failure reasons.
6. Separate doc-only checks from native gate.

**Design limits and rollback.** No targeted-as-full or retries-as-pass. Disable cache/batching on incorrect selection.

**Acceptance casebook:**

##### R8F26-AC01 — Leaf change

- **Fixture:** Known mapped source.
- **Procedure:** Select affected tier.
- **Expected:** Correct cases executed.
- **Negative or control:** Missed edge caught.
- **Reviewer evidence:** Selection/full compare.

##### R8F26-AC02 — Unknown resource

- **Fixture:** New dynamic path.
- **Procedure:** Request targeted.
- **Expected:** Full fallback/refusal.
- **Negative or control:** No empty green.
- **Reviewer evidence:** Trace.

##### R8F26-AC03 — Rename/delete

- **Fixture:** Changed bytes same mtime.
- **Procedure:** Invalidate cache.
- **Expected:** Correct affected set.
- **Negative or control:** Stale result fails.
- **Reviewer evidence:** Cache.

##### R8F26-AC04 — Batch

- **Fixture:** One case planted fail.
- **Procedure:** Run.
- **Expected:** Per-case status and aggregate failure.
- **Negative or control:** Early skip flagged.
- **Reviewer evidence:** Logs.

##### R8F26-AC05 — Full gate

- **Fixture:** Unrelated critical mutant.
- **Procedure:** Full verification.
- **Expected:** Detected despite targeted pass.
- **Negative or control:** No retry masking.
- **Reviewer evidence:** Gate.

##### R8F26-AC06 — Extended

- **Fixture:** Unavailable sanitizer.
- **Procedure:** Record scope.
- **Expected:** Not run and follow-up.
- **Negative or control:** No invented coverage.
- **Reviewer evidence:** Platform log.

#### R8F27 — CMake target graph, warnings and portable CI

**Phase:** 4. **Predecessors:** 07,09,24,26 for early build work; F35 for final interpreter-independent build closure only. See §12.9. **Roles:** Build and platform leads. **Authority:** D21/22; W03/W05/W10; R8-54.

**Problem and value.** Improve measured build graph while preserving determinism and optional Qt-free native core.

**Contract boundary.** Existing presets and targets; shared oracle warnings, isolated optional GUI/network, no docs/Python default, real platform/runtime diagnostics.

**Implementation sequence:**

1. Profile configure/include/compile/link; remove measured redundant targets/headers/config triggers.
2. Evaluate PCH/unity only with evidence.
3. Apply warning flags independently to oracle targets.
4. Fix macOS manifest timing only if unresolved; Linux glibc/pin info; retain observer target path fix.
5. Remove Python coupling after tooling migration.
6. Verify clean build on exact platform candidate and actual CIs.

**Design limits and rollback.** No unsafe FP or suppressed warnings; revert optimization if correctness/portability suffers.

**Acceptance casebook:**

##### R8F27-AC01 — Core only

- **Fixture:** Qt disabled and docs/Python absent.
- **Procedure:** Configure/build/native check.
- **Expected:** Core/evidence usable, observer target path valid.
- **Negative or control:** Different binary dirs tested.
- **Reviewer evidence:** Build log.

##### R8F27-AC02 — Oracle warnings

- **Fixture:** Independent target warning fixture.
- **Procedure:** Compile.
- **Expected:** Warnings enforced without product link.
- **Negative or control:** Planted link rejected.
- **Reviewer evidence:** Compiler log.

##### R8F27-AC03 — Incremental

- **Fixture:** Leaf cpp and header changes.
- **Procedure:** Build.
- **Expected:** Correct graph and timing.
- **Negative or control:** Stale target detected.
- **Reviewer evidence:** Graph.

##### R8F27-AC04 — Mac runtime

- **Fixture:** Slow manifest if available.
- **Procedure:** Profile.
- **Expected:** Actual bottleneck fixed or disclosed.
- **Negative or control:** No timeout-only pass.
- **Reviewer evidence:** Samples.

##### R8F27-AC05 — Linux

- **Fixture:** New glibc fixture.
- **Procedure:** Report runtime/pin info.
- **Expected:** Clear informational distinction.
- **Negative or control:** No obsolete RC1 veto.
- **Reviewer evidence:** Log.

##### R8F27-AC06 — FP

- **Fixture:** Compiler flag change.
- **Procedure:** Compare notes and stats.
- **Expected:** Declared deterministic/tolerance behavior.
- **Negative or control:** Unsafe flag mutant caught.
- **Reviewer evidence:** Oracle.

#### R8F28 — Developer and musician feedback performance

**Phase:** 4. **Predecessors:** 06,26,27,20. **Roles:** Performance and QA. **Authority:** D21/22; U20.

**Problem and value.** Measure user and developer iteration rather than arbitrary optimization.

**Contract boundary.** Versioned benchmark cases and raw timings for configure/no-op/cpp/header/test/link/gate and sketch/variant/export; resource use.

**Implementation sequence:**

1. Reuse baseline same platform, preset, jobs, cache and inputs. >=5 warm/3 clean, median/range, no p95 with tiny n.
2. Profile actual process, IO, include/link bottlenecks.
3. Target 2x representative feedback, proposed 25% full gate reduction, disclose misses.
4. Measure first playable candidate, preview and cancellation separately from human task time.
5. Verify coverage and musical output.

**Design limits and rollback.** No cherry-picking or reduced checks. Report tradeoffs; revert unsafe speedup.

**Acceptance casebook:**

##### R8F28-AC01 — Clean/warm

- **Fixture:** Fixed baseline/candidate.
- **Procedure:** Collect separately.
- **Expected:** Comparable raw samples.
- **Negative or control:** Different host/load excluded.
- **Reviewer evidence:** Manifest.

##### R8F28-AC02 — Edit loop

- **Fixture:** Leaf cpp/header.
- **Procedure:** Measure rebuild/test.
- **Expected:** Correct dependencies.
- **Negative or control:** Stale speed caught.
- **Reviewer evidence:** Log.

##### R8F28-AC03 — Full gate

- **Fixture:** Same required assertions.
- **Procedure:** Measure.
- **Expected:** Actual improvement and preserved checks.
- **Negative or control:** Missing case invalidates comparison.
- **Reviewer evidence:** Map.

##### R8F28-AC04 — Sketch

- **Fixture:** Offline 8-bar brief.
- **Procedure:** Time generation/render.
- **Expected:** Real playable output and responsive UI.
- **Negative or control:** Cancel safe.
- **Reviewer evidence:** MIDI.

##### R8F28-AC05 — Variant/export

- **Fixture:** Same scope/project.
- **Procedure:** Compare timing.
- **Expected:** No corrupted/duplicate result.
- **Negative or control:** Independent validation.
- **Reviewer evidence:** Artifacts.

##### R8F28-AC06 — Tradeoff

- **Fixture:** Warm improves, memory worsens.
- **Procedure:** Review both.
- **Expected:** Explicit decision.
- **Negative or control:** No averaged concealment.
- **Reviewer evidence:** Report.

#### R8F29 — Typed native study definitions and explicit modes

**Phase:** 2 prerequisite/5. **Predecessors:** 01,07,08. **Roles:** Research tooling and lead. **Authority:** L02/M03; R8-12/33–37; W17.

**Problem and value.** Markdown registration and implicit binary modes obstruct cleanup. Version study contracts rather than historical paths.

**Contract boundary.** Typed StudyDefinition/ExperimentDefinition/RunPlan, schema/version, explicit dev/mock/replay/exploratory/approved study, units/arms/inputs/budget/output and version fields.

**Implementation sequence:**

1. Inventory all 42 active definitions; classify retain/merge/redesign/retire.
2. Move machine inputs to structured resource, stable IDs and simple validation.
3. Explicit execution mode, no path-based inference; mock/replay/dry zero transport.
4. Preserve useful pinned-environment mismatch W17 for approved study.
5. Schema migration, clear errors, no permanent historical document locks.
6. Research approves method changes.

**Design limits and rollback.** No DSL or interpreter; unknown mode/schema refused. Retain old reader until eligible post-closeout migration verified.

**Acceptance casebook:**

##### R8F29-AC01 — Definition

- **Fixture:** Two-arm synthetic study.
- **Procedure:** Validate/plan.
- **Expected:** Typed deterministic inputs.
- **Negative or control:** Duplicate/missing ID fails.
- **Reviewer evidence:** Manifest.

##### R8F29-AC02 — Mode

- **Fixture:** No mode or real send under mock.
- **Procedure:** Run.
- **Expected:** Zero transport/refusal.
- **Negative or control:** No hidden path inference.
- **Reviewer evidence:** Spy.

##### R8F29-AC03 — Environment

- **Fixture:** Pinned build/runtime differs.
- **Procedure:** Preflight.
- **Expected:** not_run/environment_mismatch before call.
- **Negative or control:** Reported-only difference allowed.
- **Reviewer evidence:** Matrix.

##### R8F29-AC04 — Schema

- **Fixture:** Old supported and unknown version.
- **Procedure:** Load.
- **Expected:** Explicit migration/refusal.
- **Negative or control:** No coercion.
- **Reviewer evidence:** Golden.

##### R8F29-AC05 — No docs

- **Fixture:** Docs absent, mock input structured.
- **Procedure:** Run.
- **Expected:** No prose read.
- **Negative or control:** Planted dependency caught.
- **Reviewer evidence:** Trace.

##### R8F29-AC06 — Redesign

- **Fixture:** Legacy entry changed.
- **Procedure:** Map successor.
- **Expected:** Differences explicit, old result unchanged.
- **Negative or control:** No false equivalence.
- **Reviewer evidence:** Research signoff.

#### R8F30 — Native run context, driver API and process simplification

**Phase:** 5. **Predecessors:** 29,08,09. **Roles:** Evidence engineer and independent QA. **Authority:** M01/M04; R8-12/21.

**Problem and value.** Python-like pyfmt/pyvalue and per-step subprocess/JSON glue obscure behavior.

**Contract boundary.** Simple typed RunContext/RunResult/ArtifactRecord and direct native calls; real CLI and oracle boundaries retained.

**Implementation sequence:**

1. Inspect run_steps, runner_checks and main.
2. Identify emulation and needless serialization.
3. Define explicit typed operations, per-step status, cancellation/atomic artifact writes.
4. Convert coherent driver family at a time; keep real process boundaries for CLI/independence/fault tests.
5. Compare required external outputs, remove wrappers after callers migrate.
6. Measure process count/IO/runtime.
7. Preserve failure lineage.

**Design limits and rollback.** No new generic dispatch language. Roll back driver independently if parity fails.

**Acceptance casebook:**

##### R8F30-AC01 — Native generation

- **Fixture:** Fixed seed synthetic input.
- **Procedure:** Execute direct driver.
- **Expected:** Required output/status preserved.
- **Negative or control:** Invalid plan fails.
- **Reviewer evidence:** MIDI/hash.

##### R8F30-AC02 — Loop failure

- **Fixture:** Iteration k fails.
- **Procedure:** Run.
- **Expected:** Prior attempts retained, exact failure.
- **Negative or control:** No fictitious success.
- **Reviewer evidence:** Ledger.

##### R8F30-AC03 — CLI boundary

- **Fixture:** Child timeout/nonzero.
- **Procedure:** Invoke real executable.
- **Expected:** Correct bounded status/cleanup.
- **Negative or control:** Direct-call substitution disallowed.
- **Reviewer evidence:** Fault log.

##### R8F30-AC04 — Serialization

- **Fixture:** Required JSON result.
- **Procedure:** Compare old/new.
- **Expected:** Types/fields/order per contract.
- **Negative or control:** Schema difference approved.
- **Reviewer evidence:** Parity.

##### R8F30-AC05 — Cancel

- **Fixture:** Stop during write.
- **Procedure:** Recover.
- **Expected:** No partial accepted artifact.
- **Negative or control:** Restart records failed attempt.
- **Reviewer evidence:** Kill test.

##### R8F30-AC06 — Overhead

- **Fixture:** Same fixture old/new.
- **Procedure:** Measure.
- **Expected:** Actual fewer layers/processes if achieved.
- **Negative or control:** No evidence skipped.
- **Reviewer evidence:** Trace.


### 8.3 Native evidence, stabilization, documentation and integration

#### R8F31 — Native experiment family migration and simplification

**Phase:** 5. **Predecessors:** 29,30,33,34 as applicable. **Roles:** Evidence and research leads, independent QA. **Authority:** M02/M07; R8-13–20; W12–14.

**Problem and value.** Migrate each active experiment by scientific purpose rather than mechanically porting all Python scripts.

**Contract boundary.** Short named C++ drivers or coherent parameterized families, explicit per-attempt state, independent expected observations and recorded outcome rules.

**Implementation sequence:**

1. Inventory 42 registered entry definitions and map each retained/merged/redesigned/retired ID.
2. Preserve pinned historical results via Git.
3. Prioritize families by actual dependencies and required future use, not E-number.
4. For unchanged scientific methods compare required inputs, calls, status, output and statistics; explicit redesign requires research approval.
5. E06/E17/E29 preserve meaningful per-step loops; E08 kill/recovery boundary; E51/E52 independent theory oracle; E17/E43 recorded-call checks; E39 raw-table and E44/E59 historical differences documented; E42 pair-field refusal; E31 B=C decision after methods review.
6. Remove dead drivers only with caller and assertion map.

**Design limits and rollback.** No live historical exact hash requirement after RC1, no automatic re-running paid experiments, no fake equivalence.

**Acceptance casebook:**

##### R8F31-AC01 — Family coverage

- **Fixture:** All 42 current registered IDs.
- **Procedure:** Map to native family or disposition.
- **Expected:** Each ID has purpose, successor and approval.
- **Negative or control:** Missing entry blocks retirement.
- **Reviewer evidence:** Crosswalk.

##### R8F31-AC02 — Step loops

- **Fixture:** E06/E17/E29 representative synthetic failure.
- **Procedure:** Execute native driver.
- **Expected:** Steps and failed iteration retained.
- **Negative or control:** No skipped attempt.
- **Reviewer evidence:** Attempt record.

##### R8F31-AC03 — Call provenance

- **Fixture:** E17/E43 recorded config/program mismatch.
- **Procedure:** Analyze.
- **Expected:** Refuse mismatch, mutation caught.
- **Negative or control:** Wrong config not accepted.
- **Reviewer evidence:** Independent case.

##### R8F31-AC04 — Pair fields

- **Fixture:** E42 missing or mismatched pair IDs.
- **Procedure:** Validate.
- **Expected:** Named refusal with exact field.
- **Negative or control:** No silently unpaired inference.
- **Reviewer evidence:** Negative.

##### R8F31-AC05 — By construction

- **Fixture:** E31 B=C fixture.
- **Procedure:** Apply reviewed estimand.
- **Expected:** Ordinary row vs not_estimable per approved rule.
- **Negative or control:** No retrospective result edit.
- **Reviewer evidence:** Research decision.

##### R8F31-AC06 — Recovery

- **Fixture:** E08 synthetic kill during run.
- **Procedure:** Restart.
- **Expected:** Actual child/attempt state and no duplicate send.
- **Negative or control:** No partial accepted result.
- **Reviewer evidence:** Process evidence.

#### R8F32 — Versioned artifact provenance, privacy and reproducible MIDI outputs

**Phase:** 5. **Predecessors:** 29,30,31. **Roles:** Evidence engineer and research reviewer. **Authority:** OD-R8-2; M08; U21.

**Problem and value.** Experiments must deliver actual playable MIDI and accurate all-attempt evidence without building a new archive.

**Contract boundary.** Versioned run/attempt/artifact manifests, hashes, relative paths, role/seed/brief/version, status, costs, input rights/access. Existing authorized private MidiGenesis-out and ignored local output.

**Implementation sequence:**

1. Define manifest schema with stable attempt IDs and explicit missing outputs.
2. Record code/build/model versions, inputs/seed/mode, transport/repair, timestamps, cost known/uncertain, status, MIDI event/hash, plan/project, optional legal preview and diagnostic version.
3. Write atomically, index SHA-256, ensure unique path/no collisions; separate curated sample selection and tiny regression fixtures from complete evidence.
4. Validate actual artifact bytes, no unauthorized raw prompts/private MIDI or secrets.
5. Reproduce exact version or report unavailable; preserve ordinary Git source refs; no machine dependence on editorial docs.

**Design limits and rollback.** No new archive, secret disclosure, universal originality claim or automatic publication. Missing result never invented.

**Acceptance casebook:**

##### R8F32-AC01 — Attempt lineage

- **Fixture:** Success, failure, retry and skipped fixture.
- **Procedure:** Write and query manifest.
- **Expected:** Distinct attempt IDs and unit relationships.
- **Negative or control:** Retry not new independent N.
- **Reviewer evidence:** Index.

##### R8F32-AC02 — Artifact integrity

- **Fixture:** MIDI bytes tampered after write.
- **Procedure:** Verify SHA and canonical parse.
- **Expected:** Mismatch detected.
- **Negative or control:** Missing file explicit.
- **Reviewer evidence:** Hash check.

##### R8F32-AC03 — Privacy

- **Fixture:** Synthetic fake secret and private path.
- **Procedure:** Export sanitized record.
- **Expected:** No sensitive value in published view.
- **Negative or control:** Raw access restricted.
- **Reviewer evidence:** Redaction test.

##### R8F32-AC04 — Atomicity

- **Fixture:** Crash between artifact and index.
- **Procedure:** Recover.
- **Expected:** Incomplete status explicit, no accepted phantom.
- **Negative or control:** No overwrite.
- **Reviewer evidence:** Fault.

##### R8F32-AC05 — Curated collection

- **Fixture:** Select useful output from all-attempt set.
- **Procedure:** Create separate approved sample record.
- **Expected:** Selection label/provenance and rights.
- **Negative or control:** Not unbiased evidence.
- **Reviewer evidence:** Manifest.

##### R8F32-AC06 — Replay

- **Fixture:** Exact recorded plan/build vs unavailable version.
- **Procedure:** Reproduce offline.
- **Expected:** Declared equality or clear unavailable.
- **Negative or control:** No automatic model call.
- **Reviewer evidence:** Hashes.

#### R8F33 — Independent native statistics oracle and numerical parity

**Phase:** 5. **Predecessors:** 08,29; independent author context. **Roles:** Research oracle engineer, independent research reviewer. **Authority:** R1–R7; R8-02–07; W03.

**Problem and value.** Retire Python stats while maintaining truly independent verification, not duplicate product algorithm.

**Contract boundary.** Separate mg_oracle_stats executable with standard library/independent support, hand-worked and published goldens, canonical result; no product headers/links/constants.

**Implementation sequence:**

1. Build target allowlist and planted forbidden include/link.
2. Implement paired exact Wilcoxon enumeration, sign/permutation independent generator, sorted Walsh Hodges–Lehmann, TOST/MDE; proportions Wilson/Clopper–Pearson via independent inversion, exact binomial, McNemar/Fisher enumeration, Newcombe/rule of three; Holm/BH separate sorting; Spearman/Kendall pairs, ICC(1), AUC/Cliff, kappa, clustered mean, independent eigen method; bootstrap percentile/cluster/BCa, power/multiverse.
3. Use old stats.py only R4 reference, not source.
4. Hand goldens independently check both.
5. Apply C42 tolerances and same-machine exact where required.
6. Bootstrap exported-index exact and separately seeded Monte Carlo tolerance prespecified.
7. Research reviews method before code and parity/mutation before deletion.

**Design limits and rollback.** Do not read product stats implementation or translate stats.py. Shared warnings allowed; no common critical math. If mismatch unresolved retain reference and block retirement.

**Acceptance casebook:**

##### R8F33-AC01 — Independence

- **Fixture:** Planted product include or link.
- **Procedure:** Configure/build guard.
- **Expected:** Reject, separate authorship documented.
- **Negative or control:** No portable_math.h.
- **Reviewer evidence:** Negative build.

##### R8F33-AC02 — Paired exact

- **Fixture:** Small hand-worked paired sample with ties/zero.
- **Procedure:** Compute Wilcoxon/sign and estimates.
- **Expected:** Exact expected discrete decision and values.
- **Negative or control:** Plant wrong tie handling.
- **Reviewer evidence:** Goldens.

##### R8F33-AC03 — Proportions

- **Fixture:** Zero/all successes and small contingency tables.
- **Procedure:** Compute intervals/exact tests.
- **Expected:** Independently expected boundaries.
- **Negative or control:** Invalid n/count refused.
- **Reviewer evidence:** Goldens.

##### R8F33-AC04 — Adjustments

- **Fixture:** Unsorted p-values with ties.
- **Procedure:** Holm/BH.
- **Expected:** Correct monotonic adjusted values and order.
- **Negative or control:** Planted step error.
- **Reviewer evidence:** Independent table.

##### R8F33-AC05 — Bootstrap

- **Fixture:** Fixed resample indices and separately seeded runs.
- **Procedure:** Compare exact quantiles then Monte Carlo.
- **Expected:** Index check exact per C42, independent tolerance predeclared.
- **Negative or control:** Off-by-one mutant caught even if Monte Carlo agrees.
- **Reviewer evidence:** Both checks.

##### R8F33-AC06 — Parity

- **Fixture:** All MG-721, D/S/P and runtime pin cases.
- **Procedure:** Compare product, old reference, oracle.
- **Expected:** Declared exact/4 ULP or relative 1e-12 where applicable and decisions exact.
- **Negative or control:** No broadened tolerance.
- **Reviewer evidence:** Runtime/fixture logs.

#### R8F34 — Independent native theory oracle and actual-note diagnostics

**Phase:** 5/2. **Predecessors:** 08,13; independent author context. **Roles:** Theory oracle engineer, research. **Authority:** R1–R7; R8-08–11.

**Problem and value.** Musical diagnostics need independent verification beyond product labels and theory helpers.

**Contract boundary.** Separate mg_oracle_theory with independently sourced profiles and chord definitions, hand goldens, output schema. Permitted independent theory_reference.py port.

**Implementation sequence:**

1. Audit independent MG-728 theory reference and goldens; separate author may port without reading src/theory.
2. Type published profile tables independently; version definitions.
3. Verify voice-leading parallels, hidden outer voices, crossing, spacing, tendency tones, cadence classes, reference key method different from product as applicable.
4. Include non-tonal/ambiguous cases and no universal aesthetic claim.
5. Compare every committed theory fixture/golden; route E51/E52 to oracle; mutation and independence review before old Python removal.

**Design limits and rollback.** No shared critical theory tables/headers. Theory correctness is not human preference. Retain old oracle until proof.

**Acceptance casebook:**

##### R8F34-AC01 — Key finder

- **Fixture:** Hand tonal and ambiguous note sets.
- **Procedure:** Compute independent estimate.
- **Expected:** Expected result/confidence or ambiguity.
- **Negative or control:** Metadata trap and modal ambiguity.
- **Reviewer evidence:** Golden.

##### R8F34-AC02 — Voice leading

- **Fixture:** Two hand voices moving parallel vs oblique.
- **Procedure:** Classify actual intervals.
- **Expected:** Expected parallels/hidden/crossing.
- **Negative or control:** Plant wrong interval.
- **Reviewer evidence:** Note fixture.

##### R8F34-AC03 — Spacing

- **Fixture:** Chord roles crossing with wide intervals.
- **Procedure:** Evaluate specified definitions.
- **Expected:** Correct scoped flag.
- **Negative or control:** Intentional style not blanket error.
- **Reviewer evidence:** Expected.

##### R8F34-AC04 — Cadence

- **Fixture:** Dominant-tonic and deceptive examples.
- **Procedure:** Classify.
- **Expected:** Versioned class per definition.
- **Negative or control:** Unsupported ambiguous case not invented.
- **Reviewer evidence:** Golden.

##### R8F34-AC05 — Parity

- **Fixture:** Existing committed theory manifests.
- **Procedure:** Compare native and independent Python reference.
- **Expected:** Expected parity and mutation groups.
- **Negative or control:** No source contamination.
- **Reviewer evidence:** Logs.

##### R8F34-AC06 — Consumers

- **Fixture:** E51/E52 synthetic replay.
- **Procedure:** Call separate executable.
- **Expected:** Actual output consumed, failure propagated.
- **Negative or control:** Product link denied.
- **Reviewer evidence:** Boundary test.

#### R8F35 — Residual Python removal, driver test parity and native closure

**Phase:** 5. **Predecessors:** early F27 build slice (not final F27 closure), 31,32,33,34,36, and 37/38 if active and approved. See §12.9. **Roles:** Engineering and independent research/QA. **Authority:** R8-21–25/44–55; E01–05; W06.

**Problem and value.** Remove remaining active Python without converting obsolete one-offs or breaking independent verification.

**Contract boundary.** Per-file disposition, native fixtures/driver API, equivalence report with exact refs and intentional differences; only Spec Kit and required Ableton host Python exemptions.

**Implementation sequence:**

1. Inventory actual scripts and callers including freeze.py, validity.py, run_experiment.py, studio.py, generated API client, evidence.py and residual test/harness scripts.
2. Resolve MG-965 T007–009/T013/T018 status.
3. Convert active residual per-entry tests to native public functions with hand expected values; e81–87/e90–97 test-only drivers if still relevant, planted_e93 and helper/recording cases; retire unused subject.
4. Replace active paper v1 stats with studio stats and disclose historical differences; old X1–X8 scripts retained only via Git if inactive.
5. Research signs equivalence/mutations before delete.
6. Shrink no-Python allowlist, test planted violation/stale exemption, remove default CMake/Python env coupling.
7. Re-run docs/Python absent full native paths.

**Design limits and rollback.** No blind Python-to-C++ port, no frozen RC1 or renderer exception after closeout; no deletion of only independent reference before verification.

**Acceptance casebook:**

##### R8F35-AC01 — Census

- **Fixture:** Actual tracked and installed scripts/callers.
- **Procedure:** Classify.
- **Expected:** Every active script native/approved exception or blocked.
- **Negative or control:** Unknown not silently ignored.
- **Reviewer evidence:** Inventory.

##### R8F35-AC02 — Residual test

- **Fixture:** Old test still imported by harness.
- **Procedure:** Port and compare assertions.
- **Expected:** Caller native and expected independently retained.
- **Negative or control:** No deletion while imported.
- **Reviewer evidence:** Map.

##### R8F35-AC03 — Paper v1

- **Fixture:** Authorized old input and native stats.
- **Procedure:** Compare required active calculation.
- **Expected:** Differences findings, historical results untouched.
- **Negative or control:** No retrospective rewrite.
- **Reviewer evidence:** Report.

##### R8F35-AC04 — No-Python

- **Fixture:** Candidate environment with interpreter unavailable.
- **Procedure:** Native configure/build/gate/dry/mock/replay.
- **Expected:** Works without invoking Python.
- **Negative or control:** Planted active .py fails policy.
- **Reviewer evidence:** Trace.

##### R8F35-AC05 — Exceptions

- **Fixture:** Spec Kit config and host-required Ableton script.
- **Procedure:** Verify isolated usage.
- **Expected:** Allowed only narrow scope.
- **Negative or control:** Stale/new unapproved exemption fails.
- **Reviewer evidence:** Policy.

##### R8F35-AC06 — Retirement

- **Fixture:** Old source deletion candidate.
- **Procedure:** Research/QA review parity and mutations.
- **Expected:** References reachable, assertions retained.
- **Negative or control:** Unresolved mismatch blocks.
- **Reviewer evidence:** Signoff.

#### R8F36 — Native offline paper and reproducibility tooling

**Phase:** 5. **Predecessors:** 08,29,32,33. **Roles:** Research utilities and research lead. **Authority:** R8-26–29/44–51; M06.

**Problem and value.** Keep only useful active paper tooling; do not automate sprawling manuscript integrations.

**Contract boundary.** Existing or small mg_paper offline command paths for active citation/source checks, structured evidence/claim mapping, deterministic tables and actual stats; no documentation-driven execution.

**Implementation sequence:**

1. Audit citations.py, build_sources.py, integrate.py, reread_audit.py, peer-review decisions and v1 exp/paper scripts.
2. Identify remaining active uses after RC1 internal write-up; port only useful capabilities to native simple commands.
3. Use authoritative source metadata and typed records; citations validate refs not prose style.
4. Research decides whether X1–X8/post hoc, cookbook/params/songs/songs2, ep-pilot/mg621-sentence still needed; use existing midigenesis_ws export for p1/extract where suitable.
5. Preserve actual historical findings and status in Git.
6. Generate deterministic tables into ignored output if useful; no giant paper integration framework.

**Design limits and rollback.** No automatic writing/publication or PDF scraping; private sources stay authorized; no Python default.

**Acceptance casebook:**

##### R8F36-AC01 — Citation

- **Fixture:** Structured source record with valid/missing ref.
- **Procedure:** Check offline.
- **Expected:** Clear source-specific issue.
- **Negative or control:** No network.
- **Reviewer evidence:** Report.

##### R8F36-AC02 — Table

- **Fixture:** Small hand dataset with null/failure.
- **Procedure:** Render result table.
- **Expected:** Deterministic values and denominators.
- **Negative or control:** No excluded failure hidden.
- **Reviewer evidence:** Golden.

##### R8F36-AC03 — Claim mapping

- **Fixture:** Claim with evidence and limitation.
- **Procedure:** Check reference.
- **Expected:** Actual link/version, no unsupported certainty.
- **Negative or control:** Missing source flagged.
- **Reviewer evidence:** Map.

##### R8F36-AC04 — Active use

- **Fixture:** Candidate one-off script.
- **Procedure:** Trace caller and purpose.
- **Expected:** Port if active, retire if not.
- **Negative or control:** No quota conversion.
- **Reviewer evidence:** Disposition.

##### R8F36-AC05 — Privacy

- **Fixture:** Private result locator and public view.
- **Procedure:** Generate safe summary.
- **Expected:** No private locator/content exposed improperly.
- **Negative or control:** Planted secret blocked.
- **Reviewer evidence:** Test.

##### R8F36-AC06 — Stats

- **Fixture:** Historical fixture vs native stats.
- **Procedure:** Compare/disclose.
- **Expected:** No altered historical result.
- **Negative or control:** Method mismatch flagged.
- **Reviewer evidence:** Review.

#### R8F37 — Continuous musical lab, development corpus and promotion loop

**Phase:** 5/2 vertical slices. **Predecessors:** 06, early F19 catalog/interface (not final promotion), 29,30,32,33,34. **Roles:** Research, music-domain and QA. **Authority:** Proposed I/J/K/Q; E5; R8-33–43/49–51.

**Problem and value.** A one-time paper does not ensure future music improves. Build a small repeatable local evaluation practice using existing tools.

**Contract boundary.** Versioned structured development briefs/recipes, paired candidate/baseline native run, independent diagnostics, listening packet and promotion record; optional simple mg_lab capability or existing mg_evidence commands.

**Implementation sequence:**

1. Audit active mg_lab proposal/corpus/friction/gate-profile/CLI/trace/hygiene/opportunities tools and old blocks/themes/features.
2. Retain only actual useful functions; convert active definitions to typed resources; retire obsolete Markdown render/freeze checks.
3. Select compact §9 corpus with explicit dev-only role and seed policy; avoid old sealed holdout.
4. Generate MIDI and all-attempt manifests, actual-note checks, paired version comparisons, anonymous legal audition packet; no paid provider by default.
5. Separate fast correctness, musical regression, exploratory and prospective study.
6. Record effect/limitations/next hypothesis; promotion by task and version.
7. Keep research feedback small and native.

**Design limits and rollback.** No scheduler daemon, ML training, new GUI dashboard, giant DSL or universal musical score. Conditional on approved I/Q; reuse existing native API.

**Acceptance casebook:**

##### R8F37-AC01 — Dev corpus

- **Fixture:** Versioned public synthetic briefs.
- **Procedure:** Run local baseline twice.
- **Expected:** Deterministic artifacts, all attempts, no network.
- **Negative or control:** Unknown brief version fails.
- **Reviewer evidence:** Manifest/MIDI.

##### R8F37-AC02 — Regression

- **Fixture:** Planted melody/groove boundary defect.
- **Procedure:** Compare relevant diagnostics.
- **Expected:** Independent fault detected.
- **Negative or control:** No automatic aesthetic claim.
- **Reviewer evidence:** Paired output.

##### R8F37-AC03 — Blind packet

- **Fixture:** Two versions matched brief/render.
- **Procedure:** Randomize anonymous labels/key.
- **Expected:** Key outside listener folder, ties/neither.
- **Negative or control:** No label leakage.
- **Reviewer evidence:** Packet index.

##### R8F37-AC04 — Promotion

- **Fixture:** Candidate with technical and limited owner feedback.
- **Procedure:** Review by task.
- **Expected:** Evidence level/limitations/version explicit.
- **Negative or control:** No unsupported broad claim.
- **Reviewer evidence:** Decision.

##### R8F37-AC05 — Drift

- **Fixture:** Change dev corpus/version.
- **Procedure:** Compare reports.
- **Expected:** Separate version and denominator.
- **Negative or control:** No tuning on withheld.
- **Reviewer evidence:** Change record.

##### R8F37-AC06 — Simplicity

- **Fixture:** Old script/tool with inactive purpose.
- **Procedure:** Review actual use.
- **Expected:** Retire or native replacement justified.
- **Negative or control:** No port-for-port quota.
- **Reviewer evidence:** Caller map.

#### R8F38 — Isolated optional native research network utility

**Phase:** 5. **Predecessors:** 08,36; owner approves opt-in. **Roles:** Network/security engineer and research. **Authority:** D26; R8-30–32; M06.

**Problem and value.** Literature lookup may be useful but must never couple offline product or research generation to network.

**Contract boundary.** Separate optional mg_paper_net or existing isolated C++ HTTPS capability; explicit network flag, host allowlist OpenAlex/Crossref/arXiv, Semantic Scholar blocked; caps and redacted output.

**Implementation sequence:**

1. Audit actual active lookup/download/citation-health uses, avoid new dependency if retired.
2. Implement only approved endpoints with explicit consent, timeouts, bounded payload, redirects revalidated, metering, no credentials in URI/log; keys if needed read securely and sent only to authorized host.
3. Default offline and mock recorded responses.
4. Limit download/path writes and respect rights; no automatic corpus download or new archive.
5. Verify default build/runtime independent of network client.

**Design limits and rollback.** No service or automatic publication, no unauthorized paid call. Disable client if allowlist/cap/security failure.

**Acceptance casebook:**

##### R8F38-AC01 — Offline

- **Fixture:** Default command with network disabled.
- **Procedure:** Run.
- **Expected:** Zero transport.
- **Negative or control:** Planted request detected.
- **Reviewer evidence:** Spy.

##### R8F38-AC02 — Allowlist

- **Fixture:** Approved and blocked host/redirect.
- **Procedure:** Request mock.
- **Expected:** Only allowed exact host; blocked refused.
- **Negative or control:** No credential leak.
- **Reviewer evidence:** Transport fixture.

##### R8F38-AC03 — Cap

- **Fixture:** Response/cost/request limit fixture.
- **Procedure:** Preflight.
- **Expected:** Refuse excess before dispatch.
- **Negative or control:** No silent retry.
- **Reviewer evidence:** Ledger.

##### R8F38-AC04 — Bounds

- **Fixture:** Huge/malformed response.
- **Procedure:** Parse.
- **Expected:** Bounded error.
- **Negative or control:** No unbounded memory.
- **Reviewer evidence:** Stress.

##### R8F38-AC05 — Secret

- **Fixture:** Synthetic bearer key.
- **Procedure:** Log error.
- **Expected:** Redacted, no URI key.
- **Negative or control:** Planted leak caught.
- **Reviewer evidence:** Security.

##### R8F38-AC06 — Isolation

- **Fixture:** Core build without optional network.
- **Procedure:** Configure/test.
- **Expected:** Offline unaffected.
- **Negative or control:** No mandatory dependency.
- **Reviewer evidence:** Build trace.

#### R8F39 — Consent, cost, privacy and paid-call safety

**Phase:** 6/early blocker. **Predecessors:** 10,29,30,32. **Roles:** Security and AI provider engineer, independent QA. **Authority:** W01/W07/W12/W14; D30; OD-R8-8.

**Problem and value.** Paid provider bugs can spend money or leak data; ensure true no-send and predictable costs.

**Contract boundary.** Explicit transport authorization, budget reservation/charge/uncertain state, provider/model/version consent, sanitized request logs, mode-aware zero-transport guards.

**Implementation sequence:**

1. Fix real_validation fullsong dry-run defect after RC1 or scoped authorized blocker; test transport count zero rather than assume flag.
2. Audit opt-in, loopback/local vs cloud, provider allowlist, key storage and per-role routing.
3. Hard cap reserves worst-case call including output/repair before dispatch; record actual/uncertain charge; no automatic uncertain resend or silent provider switch.
4. W07 album-bible output limit 4096 review actual truncation/cost, explicit versioned change only, no historical record rewrite.
5. Validate recorded program/config and pair fields in driver.
6. Redact logs boundedly; privacy and cancellation.
7. Simulate all network cases without actual spend.

**Design limits and rollback.** No new paid call authority. Unsafe provider path disabled until fixed.

**Acceptance casebook:**

##### R8F39-AC01 — Dry-run

- **Fixture:** Synthetic fullsong with transport spy.
- **Procedure:** Run no-send mode.
- **Expected:** Zero transport attempts and worst-case preflight.
- **Negative or control:** Planted send fails.
- **Reviewer evidence:** Spy.

##### R8F39-AC02 — Budget

- **Fixture:** Remaining cap smaller than worst-case request.
- **Procedure:** Preflight.
- **Expected:** Refuse before send.
- **Negative or control:** No cap overflow on concurrent reservations.
- **Reviewer evidence:** Ledger.

##### R8F39-AC03 — Uncertain

- **Fixture:** Timeout after possible dispatch.
- **Procedure:** Recover.
- **Expected:** Uncertain charge and no automatic resend.
- **Negative or control:** Explicit human approval required.
- **Reviewer evidence:** Mock journal.

##### R8F39-AC04 — Consent

- **Fixture:** Cloud denied/local selected.
- **Procedure:** Generate.
- **Expected:** No cloud fallback; clear reason.
- **Negative or control:** Provider swap refused.
- **Reviewer evidence:** Trace.

##### R8F39-AC05 — Truncation

- **Fixture:** Album-bible max_tokens fixture.
- **Procedure:** Handle.
- **Expected:** Explicit truncation/failure, cost/repair tracked.
- **Negative or control:** No accepted incomplete plan.
- **Reviewer evidence:** Mock result.

##### R8F39-AC06 — Leak

- **Fixture:** Synthetic token/path in errors.
- **Procedure:** Redact.
- **Expected:** No secret in log/manifest.
- **Negative or control:** Adversarial long input bounded.
- **Reviewer evidence:** Security.

#### R8F40 — Reliability, fault recovery, concurrency, sanitizers and portability

**Phase:** 6. **Predecessors:** 09,14,22,24,27,35,39. **Roles:** Reliability/platform/security QA. **Authority:** D30; F01–F05; W11/W15.

**Problem and value.** A musician cannot trust a generator that loses work or crashes. Verify actual failure boundaries.

**Contract boundary.** RAII/ownership and atomic revision/artifact operations, cancellation/timeouts, process cleanup, platform seams; sanitizer/negative and dependency/license evidence.

**Implementation sequence:**

1. Audit resource ownership, threads, stale revisions, data races/deadlocks, process lifetime and crash recovery.
2. Test disk-full, permission, path traversal/symlink, malformed MIDI/MGL, cancellation and kill/restart; bounded allocation and logging.
3. Run ASan/UBSan/TSan where supported, platform-specific coverage explicit.
4. Verify actual Windows/Linux/macOS core/UI as applicable and no old restricted Mac branch merge.
5. Review dependencies and rights notices, no critical unresolved security/integrity issue.
6. Independent beginner walkthrough and regex disposition audit.

**Design limits and rollback.** Do not replace true kill/host boundary with mocks. Unavailable sanitizer/platform not claimed. Block critical defects.

**Acceptance casebook:**

##### R8F40-AC01 — Crash save

- **Fixture:** Kill during workspace write.
- **Procedure:** Restart.
- **Expected:** Last accepted revision intact/recoverable.
- **Negative or control:** No partial committed state.
- **Reviewer evidence:** Hash.

##### R8F40-AC02 — Concurrency

- **Fixture:** Two proposals same revision.
- **Procedure:** Accept concurrently.
- **Expected:** One succeeds, stale refused, no data race.
- **Negative or control:** No lost user edit.
- **Reviewer evidence:** Thread test.

##### R8F40-AC03 — Disk full

- **Fixture:** Artifact write fails.
- **Procedure:** Recover.
- **Expected:** Clear error and old file intact.
- **Negative or control:** No success record.
- **Reviewer evidence:** Fault.

##### R8F40-AC04 — Path

- **Fixture:** Symlink/traversal and Unicode names.
- **Procedure:** Import/export.
- **Expected:** Allowed root respected.
- **Negative or control:** No parent scan.
- **Reviewer evidence:** Negative.

##### R8F40-AC05 — Sanitizers

- **Fixture:** Representative parser/generator/workspace stress.
- **Procedure:** Run supported sanitizer jobs.
- **Expected:** Actual reports no critical unresolved issues.
- **Negative or control:** Unavailable explicitly noted.
- **Reviewer evidence:** CI logs.

##### R8F40-AC06 — Platform

- **Fixture:** Exact candidate on declared toolchains.
- **Procedure:** Compare required behavior.
- **Expected:** Correct platform differences and runtime info.
- **Negative or control:** No cross-host exact claim beyond contract.
- **Reviewer evidence:** Build/DAW matrix.

#### R8F41 — Musician-facing product qualification and curated starter MIDI

**Phase:** 6. **Predecessors:** 11–23,37 if approved,39,40. **Roles:** Product QA, owner and volunteer reviewers. **Authority:** E1–E5; U23–U26; F07.

**Problem and value.** Product must deliver music users can actually import and develop, not only green tests.

**Contract boundary.** End-to-end task matrix and actual MIDI packs with rights/provenance, declared support and evidence levels; human feedback separate from technical gates.

**Implementation sequence:**

1. Use representative §9 cases based on RC1 and actual scope.
2. Test first offline sketch, imported hook/scoped alternatives, loop-to-song, inspector repair, curated preset and real DAW handoff.
3. Independent MIDI/lock checks, actual host import/edit/export; record failures/limitations, no untested compatibility.
4. Owner/volunteer exploratory listening and task review only, consent and blind keys where relevant.
5. Select useful starter examples separately from all-attempt research, actual .mid and optional safe preview, documented source/seed/version/rights.
6. Narrow unsupported genres/workflows; no fixed pack quota or invented ratings.
7. Review end-user journey without engineering docs.

**Design limits and rollback.** No claim of broad musical superiority. No release of private outputs. If critical MIDI/user work loss unresolved block supported workflow.

**Acceptance casebook:**

##### R8F41-AC01 — Quick inspiration

- **Fixture:** Fresh install offline.
- **Procedure:** Compose/listen/export/import.
- **Expected:** Actual playable MIDI and task completion observed.
- **Negative or control:** No hidden paid dependency.
- **Reviewer evidence:** Task artifacts.

##### R8F41-AC02 — Scoped work

- **Fixture:** Owned synthetic hook.
- **Procedure:** Lock/variant/accept/undo.
- **Expected:** Protected events exact and choice understandable.
- **Negative or control:** Planted outside edit fails.
- **Reviewer evidence:** Diff.

##### R8F41-AC03 — Arrangement

- **Fixture:** 8-bar source and intended form.
- **Procedure:** Extend/export/play.
- **Expected:** Actual sections/roles and useful output reviewed.
- **Negative or control:** Repeat-only/truncation diagnosed.
- **Reviewer evidence:** Full MIDI.

##### R8F41-AC04 — Inspector

- **Fixture:** Real synthetic problem and intended dissonance.
- **Procedure:** Inspect/repair.
- **Expected:** Correct distinction and reversible safe change.
- **Negative or control:** No auto correction.
- **Reviewer evidence:** Before/after.

##### R8F41-AC05 — Preset

- **Fixture:** Promoted recipe with declared scope.
- **Procedure:** Generate sample and import.
- **Expected:** Technical validation, actual human evidence level and rights.
- **Negative or control:** No unsupported claims.
- **Reviewer evidence:** Sample manifest.

##### R8F41-AC06 — Readiness

- **Fixture:** Owner/volunteer tasks and failed/unavailable host cases.
- **Procedure:** Review.
- **Expected:** Explicit scope, blockers and limitations.
- **Negative or control:** No fabricated population preference.
- **Reviewer evidence:** Qualification report.

#### R8F42 — Full native stabilization and scientific-method re-verification

**Phase:** 6. **Predecessors:** 03,07,24–41 as applicable. **Roles:** Independent engineering/research/QA and PM. **Authority:** F06/F07/L07; D35.

**Problem and value.** Before editorial cleanup, certify exact candidate and preserved scientific/technical integrity.

**Contract boundary.** Full exact native gate, affected independent oracle/coverage/mutation evidence, docs/Python absent execution, product qualification and security/platform report.

**Implementation sequence:**

1. Reconcile current main safely, actual ledger status and all predecessors.
2. Verify no unapproved behavior differences, native tooling closure, structured method/version records, independent oracles and parity, case coverage and mutation map, readable source audit, full supported platform gates, actual DAW matrix and performance targets.
3. In disposable checkout without docs/Python run normal configure/build/test/gate/mock/replay; trace reads and network.
4. Resolve critical blockers, document misses and unverified scope, PM/research/QA review exact SHA.
5. Only after acceptance final editorial migration.

**Design limits and rollback.** No skipped or targeted-as-full verification, no main merge. If engineering changes after F07 reopen stabilization.

**Acceptance casebook:**

##### R8F42-AC01 — Exact candidate

- **Fixture:** Clean pinned checkout.
- **Procedure:** Run full required gate.
- **Expected:** Actual results tied to same SHA.
- **Negative or control:** Dirty/change invalidates pass.
- **Reviewer evidence:** Manifest.

##### R8F42-AC02 — No docs/Python

- **Fixture:** Disposable candidate without docs/interpreter.
- **Procedure:** Native full paths.
- **Expected:** No reads or invocations.
- **Negative or control:** Planted dependency fails.
- **Reviewer evidence:** Trace.

##### R8F42-AC03 — Science

- **Fixture:** Independent oracle parity and changed-method cases.
- **Procedure:** Review.
- **Expected:** All required evidence and intentional differences.
- **Negative or control:** Mismatch blocks retirement.
- **Reviewer evidence:** Review.

##### R8F42-AC04 — Coverage

- **Fixture:** Critical mutation map after moves.
- **Procedure:** Run relevant groups.
- **Expected:** No critical regression.
- **Negative or control:** Missing group blocks.
- **Reviewer evidence:** Report.

##### R8F42-AC05 — Product

- **Fixture:** Declared supported DAW and tasks.
- **Procedure:** Review actual artifacts.
- **Expected:** Critical MIDI/lock and host cases pass.
- **Negative or control:** Unverified scope labelled.
- **Reviewer evidence:** MIDI/matrix.

##### R8F42-AC06 — Performance

- **Fixture:** Measured baseline vs candidate.
- **Procedure:** Review.
- **Expected:** Targets measured, misses disclosed.
- **Negative or control:** No lost checks.
- **Reviewer evidence:** Timings.

#### R8F43 — Final plain Markdown documentation content and user journey

**Phase:** 7. **Predecessors:** 42. **Roles:** Documentation lead with engineering/research reviewers. **Authority:** A/B; D31–34; U27; DM content rows.

**Problem and value.** Deliver a concise useful library after engineering stabilizes, not another documentation project.

**Contract boundary.** Approximately 12–14 total active files, hard <=39; plain Markdown, canonical README/user/composer/reference/engineering/governance, assertion outline and paper, root/license/roles counted conservatively.

**Implementation sequence:**

1. Inventory remaining live docs and useful content; merge topics, remove obsolete duplicates and archive proposals (history in Git only).
2. Rewrite task-first first song, offline/AI consent, audition, locks, arrange, DAW import/export, troubleshooting, actual tested examples; composer guide explains recipes/theory and evidence limits; technical reference accurate MGL/CLI/MCP/schema; engineering architecture/build/test/governance/roles; research internal paper/outline and future paper count, privacy.
3. Verify commands in actual candidate, not generated AI guesses.
4. Retain legal notices and canonical source links.
5. Optional simple structured reference output only on demand, no renderer.
6. Delete master plan after active content and decisions absorbed and approved.

**Design limits and rollback.** No Sphinx/MyST/Needs, HTML/PDF publishing project or hidden docs. Preserve history and internal-only material access; do not add one file per topic.

**Acceptance casebook:**

##### R8F43-AC01 — First song

- **Fixture:** Clean supported install.
- **Procedure:** Follow README/user guide.
- **Expected:** Actual offline MIDI/export task works.
- **Negative or control:** Stale command caught.
- **Reviewer evidence:** Operator.

##### R8F43-AC02 — Composer

- **Fixture:** Recipe and scope examples.
- **Procedure:** Reproduce actual MIDI.
- **Expected:** Claims/constraints match version.
- **Negative or control:** Unverified quality label rejected.
- **Reviewer evidence:** Artifacts.

##### R8F43-AC03 — Reference

- **Fixture:** CLI/MGL/MCP examples.
- **Procedure:** Verify against actual executable/schema.
- **Expected:** Valid commands and limits.
- **Negative or control:** Invented command fails.
- **Reviewer evidence:** Results.

##### R8F43-AC04 — Engineering

- **Fixture:** Contributor follows build/test instructions.
- **Procedure:** Execute supported path.
- **Expected:** Docs not machine input.
- **Negative or control:** Stale path/flag caught.
- **Reviewer evidence:** Logs.

##### R8F43-AC05 — Research

- **Fixture:** Internal paper and outline handling.
- **Procedure:** Review privacy/claims.
- **Expected:** Internal-only, new paper rationale separated.
- **Negative or control:** No unauthorized publication.
- **Reviewer evidence:** Research review.

##### R8F43-AC06 — Consolidation

- **Fixture:** Old navigation/steering duplicates.
- **Procedure:** Map useful content then prune.
- **Expected:** Single canonical instructions and history references.
- **Negative or control:** Missing critical content blocks.
- **Reviewer evidence:** Map.

#### R8F44 — Unified documentation count, links and independent editorial acceptance

**Phase:** 7. **Predecessors:** 43,02,03. **Roles:** Independent docs QA and PM. **Authority:** OD-R8-5; A/B/G; DM validation.

**Problem and value.** Prevent recurrence of documentation sprawl and misleading traceability without coupling build to prose.

**Contract boundary.** Optional native or simple existing docs check: exact union count of active docs plus all docs-tree files, classification, anchor/link and source refs; <=39 total; no main specs folders.

**Implementation sequence:**

1. Define conservative counting rules including paper/outline/root governance/spec records/tests prose, approved config exceptions only.
2. Count tracked files and merge candidate union; unknown classification fails, no symlink/zip disguised prose, generated views untracked.
3. Check links/anchors, command examples and actual source refs, historical audit optional local history not ordinary build.
4. Test planted 40th file, moved prose, hidden/unknown category, generated tracked docs and dangling citation.
5. Verify independent full native no-docs execution still works.
6. Publish exact list/count and review; no automated deletion solely to meet count.

**Design limits and rollback.** No new renderer or permanent huge policy registry. If count or useful content fails, revise library; do not hide files.

**Acceptance casebook:**

##### R8F44-AC01 — Count boundary

- **Fixture:** 39 eligible docs then add 40th.
- **Procedure:** Run optional count.
- **Expected:** 39 passes count, 40 fails.
- **Negative or control:** No docs-tree vs root loophole.
- **Reviewer evidence:** Exact lists.

##### R8F44-AC02 — Moved prose

- **Fixture:** Rename ordinary guide into data folder.
- **Procedure:** Classify.
- **Expected:** Still counts/unknown fails.
- **Negative or control:** No hidden exemption.
- **Reviewer evidence:** Negative.

##### R8F44-AC03 — Config exception

- **Fixture:** Actual .specify/.claude tool config and disguised guide.
- **Procedure:** Classify.
- **Expected:** Only approved tool config exempt.
- **Negative or control:** Disguised prose caught.
- **Reviewer evidence:** Rules.

##### R8F44-AC04 — Links

- **Fixture:** Broken local anchor/source commit.
- **Procedure:** Validate.
- **Expected:** Clear unresolved ref.
- **Negative or control:** No implicit network fetch.
- **Reviewer evidence:** Report.

##### R8F44-AC05 — Spec absence

- **Fixture:** Merge candidate with active specs directory.
- **Procedure:** Inspect.
- **Expected:** Fails until safe deletion and cited history.
- **Negative or control:** No unreachable reference.
- **Reviewer evidence:** Tree proof.

##### R8F44-AC06 — Native independence

- **Fixture:** Docs edited/renamed absent.
- **Procedure:** Run native gate.
- **Expected:** No change to product inputs.
- **Negative or control:** Planted docs read fails.
- **Reviewer evidence:** Trace.

#### R8F45 — Integration readiness, owner decision and continuous handoff

**Phase:** 7/integration. **Predecessors:** 42–44. **Roles:** PM, independent engineering/research, owner. **Authority:** D35; G04; I/Q proposed.

**Problem and value.** Close Round 8 with a clear qualified candidate and sustainable improvement practice, not an automatic merge or one-time paper.

**Contract boundary.** Exact candidate status, ledger evidence/ancestry, qualification and doc count, unresolved risks, review/owner decision, next $400 study prerequisites and ongoing dev corpus workflow.

**Implementation sequence:**

1. Verify branch against latest main, reconcile any new work without changing main.
2. Inspect full candidate diff and all feature spec references reachable through merge ancestry, no active specs folders.
3. Verify final gate exact SHA and docs count, product MIDI and actual supported host matrix, research scope, known limitations and performance.
4. PM collects independent signoffs and owner decision; only explicit later authorization permits merge/release.
5. Hand off approved release version to separate prospective study and recurring native dev evaluation, never tune on new withheld set.
6. Preserve ordinary Git history, remove temporary planning docs only per approved cleanup.

**Design limits and rollback.** No main push or publication from this review. If candidate changes, requalify affected gates; no assumed approval.

**Acceptance casebook:**

##### R8F45-AC01 — Branch drift

- **Fixture:** Main advances after candidate.
- **Procedure:** Compare.
- **Expected:** Reconcile safely and rerun required gate.
- **Negative or control:** No force push.
- **Reviewer evidence:** Git graph.

##### R8F45-AC02 — Spec lineage

- **Fixture:** Feature spec commit then cleanup.
- **Procedure:** Verify ancestry and no active specs.
- **Expected:** Durable references.
- **Negative or control:** Squash dangling case refused.
- **Reviewer evidence:** Full clone audit.

##### R8F45-AC03 — Gate evidence

- **Fixture:** Candidate exact SHA vs prior logs.
- **Procedure:** Review.
- **Expected:** Same candidate or requalify.
- **Negative or control:** Stale logs not pass.
- **Reviewer evidence:** Manifest.

##### R8F45-AC04 — Release scope

- **Fixture:** DAW matrix, actual MIDI, listening limits.
- **Procedure:** Review.
- **Expected:** Honest supported claims.
- **Negative or control:** No broad quality guarantee.
- **Reviewer evidence:** Signoffs.

##### R8F45-AC05 — Owner authorization

- **Fixture:** Review approved but merge not authorized.
- **Procedure:** Attempt scheduling.
- **Expected:** No main update.
- **Negative or control:** Explicit owner gate.
- **Reviewer evidence:** Decision.

##### R8F45-AC06 — Research handoff

- **Fixture:** Qualified release and $400 draft.
- **Procedure:** Prepare protocol only.
- **Expected:** Separate authorization, withheld and budget controls.
- **Negative or control:** No calls/outcomes yet.
- **Reviewer evidence:** Protocol readiness.


## 9. Development music corpus: candidate recipes, tasks and acceptance fixtures

The examples in this section are newly authored synthetic briefs for development and producer tasks. They are illustrative, not a mandate to implement a style, not actual output or approved paid runs, and never a new withheld study set. Research and PM select a compact subset after X06 from real RC1 findings and actual generator support. Do not commit individual prose files. Implement small typed inputs and native fixture builders, store generated output ignored/private as authorized, and maintain version and rights provenance. No named artist imitation or unlicensed input. Use a fixed prespecified development seed panel, e.g. 101, 307, 719; do not replace unsuccessful seeds. Test only meaningful combinations, not all cross-products. Every generated example retains actual .mid and provenance, all failures in the attempt ledger, and independent byte/event validation. A musical score is not a listening result.

For hand arithmetic in the candidate fixtures, use an illustrative 480 PPQ timebase if supported, or convert exactly to actual division. Quarter=480 ticks; 4/4=1920, 3/4=1440, 6/8=1440, 7/8=1680 per bar. Tempo is quarter-note BPM unless a brief explicitly uses another beat unit, which requires an explicit conversion. Chord sequences, motifs and range examples are initial suggestions; ratify exact event durations and chord spans before running. Separate hard requests from musical suggestions. Do not use pitch-class statistics to judge percussion, ambiguous modes or atonal textures. For every task, compare actual event values rather than copied metadata. Actual human audition only by owner/volunteers, with anonymous matched rendering, ties/neither, scope and consent; no paid participants and no generalization from owner n=1. User-selected alternatives are product choices, not unbiased study evidence.

### 9.1 Corpus manifest (planning examples)

| Brief | Musical task | Meter | Source bars | Full bars | Tempo | Key/mode |
|---|---|---|---:|---:|---|---|
| DEV-01 | Progressive trance | 4/4 | 8 | 64 | 128 | D minor |
| DEV-02 | Minimal techno | 4/4 | 8 | 64 | 126 | A minor |
| DEV-03 | Ambient piano and pad | 4/4 | 8 | 48 | 74 | C major |
| DEV-04 | Cinematic thematic sketch | 4/4 | 8 | 64 | 92 | E minor |
| DEV-05 | Cool jazz quartet | 4/4 | 8 | 32 | 112 | F major |
| DEV-06 | Acoustic songwriting | 4/4 | 8 | 48 | 96 | G major |
| DEV-07 | Folk waltz | 3/4 | 8 | 32 | 102 | D major |
| DEV-08 | Funk groove | 4/4 | 8 | 40 | 108 | E minor |
| DEV-09 | House groove | 4/4 | 8 | 64 | 122 | Bb minor |
| DEV-10 | Drum and bass | 4/4 | 8 | 64 | 174 | F minor |
| DEV-11 | Synthwave | 4/4 | 8 | 48 | 100 | C minor |
| DEV-12 | Lo-fi hip-hop sketch | 4/4 | 8 | 40 | 82 | Ab major |
| DEV-13 | Hip-hop beat | 4/4 | 8 | 40 | 92 | D minor |
| DEV-14 | Trap-inspired instrumental | 4/4 | 8 | 48 | 140 | G minor |
| DEV-15 | Counterpoint exercise | 4/4 | 8 | 32 | 88 | D minor |
| DEV-16 | Canon exercise | 3/4 | 8 | 24 | 84 | C major |
| DEV-17 | Modal improvisation | 4/4 | 8 | 40 | 94 | D Dorian |
| DEV-18 | Blues-inspired twelve-bar sketch | 4/4 | 12 | 36 | 104 | A |
| DEV-19 | Bossa-inspired accompaniment | 4/4 | 8 | 32 | 116 | C major |
| DEV-20 | Odd-meter progressive sketch | 7/8 | 8 | 32 | 110 | E minor |
| DEV-21 | Compound-meter ballad | 6/8 | 8 | 40 | 72 | Bb major |
| DEV-22 | Piano solo variation | 4/4 | 8 | 32 | 90 | F major |
| DEV-23 | Imported chord progression | 4/4 | 8 | 32 | 98 | E major |
| DEV-24 | Imported rhythmic hook | 4/4 | 8 | 40 | 106 | C minor |
| DEV-25 | Percussion-only rhythm | 4/4 | 4 | 16 | 120 | unpitched |
| DEV-26 | Atonal texture exercise | 4/4 | 8 | 32 | 80 | no tonal requirement |

### 9.2 Detailed brief and scenario catalog

**REWRITE NOTE (§14.5):** owner chose "Keep 26, de-template": replace the 208 templated sub-scenarios below with one table and one shared template, keeping each brief's unique text; DEV-21 timing must state the beat unit (dotted-quarter = 72 gives 13.333 s for 8 bars); add DEV-27..29 (pop, R&B, rock) from the MIDI-for-Ableton genres.

**Common review record:** Before running any selected brief, ratify actual recipe/brief version, exact source note durations and chord spans, selected roles and editable scope, independent expected timeline, seed panel, baseline version, host availability and rights. After running, record attempt IDs, accepted/failed/refused/skipped/duplicate status, artifact paths and hashes, independent diagnostics, actual listener/operator observation or not evaluated, limitations, proposed fix or promotion decision and relevant feature. Never fill results from this plan. Every change to a development brief increments its version; do not reuse these cases as fresh withheld publication evidence.

#### DEV-01 — Progressive trance

**Intent and recipe.** Create an editable progressive trance in D minor, 128 BPM, 4/4; 8 source bars and optional 64-bar arrangement. Proposed harmony: Dm–Bb–F–C. Original synthetic motif seed material: D4 F4 A4 G4; F4 E4 D4 A3. Suggested bass range where appropriate: D2–A2. Roles: kick, hat, bass, chords, arp, lead, pad. Form: 8 intro + 8 build + 16 main + 8 break + 8 build + 16 final. Rhythm and expression: four-on-floor pulse, offbeat bass, sparse hat in intro, purposeful buildup. Development: hook retained in main/final, break contrasts, short fill before re-entry. Diagnostic risk: bass/kick masking and overly dense arp; no automatic tempo rise.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 122880) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 128 BPM is 15.000 seconds, ignoring tail and tempo changes; whole arrangement duration is 120.000 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles kick, hat, bass, chords, arp, lead, pad. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat four-on-floor pulse, offbeat bass, sparse hat in intro, purposeful buildup as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-01-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 128 BPM, 4/4, 8 bars, D minor, proposed roles kick, hat, bass, chords, arp, lead, pad. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range D2–A2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-01-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (D4 F4 A4 G4; F4 E4 D4 A3), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from kick, hat, bass, chords, arp, lead, pad; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects four-on-floor pulse, offbeat bass, sparse hat in intro, purposeful buildup. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-01-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 64 bars using 8 intro + 8 build + 16 main + 8 break + 8 build + 16 final, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 122880) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: hook retained in main/final, break contrasts, short fill before re-entry. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-01-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: four-on-floor pulse, offbeat bass, sparse hat in intro, purposeful buildup. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 128 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-01-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-01-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: bass/kick masking and overly dense arp; no automatic tempo rise. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-01-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context hook retained in main/final, break contrasts, short fill before re-entry is the musical hypothesis and bass/kick masking and overly dense arp; no automatic tempo rise is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-01-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-02 — Minimal techno

**Intent and recipe.** Create an editable minimal techno in A minor, 126 BPM, 4/4; 8 source bars and optional 64-bar arrangement. Proposed harmony: Am pedal–Am(add9)–Am–G/A. Original synthetic motif seed material: A3 C4 A3 E4; A3 A3 G3 E4. Suggested bass range where appropriate: A1–E2. Roles: kick, hats, percussion, bass, stab. Form: 16 intro + 16 groove + 8 break + 16 return + 8 outro. Rhythm and expression: intentional repetition, sparse offbeat stabs, subtle accent change. Development: vary one percussion part per phrase without forced melodic development. Diagnostic risk: do not penalize low entropy or near-repetition, detect duplicate alternatives.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 122880) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 126 BPM is 15.238 seconds, ignoring tail and tempo changes; whole arrangement duration is 121.905 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles kick, hats, percussion, bass, stab. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat intentional repetition, sparse offbeat stabs, subtle accent change as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-02-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 126 BPM, 4/4, 8 bars, A minor, proposed roles kick, hats, percussion, bass, stab. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range A1–E2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-02-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (A3 C4 A3 E4; A3 A3 G3 E4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from kick, hats, percussion, bass, stab; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects intentional repetition, sparse offbeat stabs, subtle accent change. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-02-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 64 bars using 16 intro + 16 groove + 8 break + 16 return + 8 outro, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 122880) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: vary one percussion part per phrase without forced melodic development. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-02-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: intentional repetition, sparse offbeat stabs, subtle accent change. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 126 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-02-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-02-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: do not penalize low entropy or near-repetition, detect duplicate alternatives. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-02-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context vary one percussion part per phrase without forced melodic development is the musical hypothesis and do not penalize low entropy or near-repetition, detect duplicate alternatives is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-02-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-03 — Ambient piano and pad

**Intent and recipe.** Create an editable ambient piano and pad in C major, 74 BPM, 4/4; 8 source bars and optional 48-bar arrangement. Proposed harmony: Cmaj7–Am7–Fmaj7–Gsus4. Original synthetic motif seed material: E4 G4 C5 B4; A4 G4 E4 D4. Suggested bass range where appropriate: C2–G2. Roles: piano motif, low drone, pad, optional texture. Form: 8 opening + 16 development + 8 sparse center + 16 return. Rhythm and expression: long notes, quiet entries, rests, sustained support. Development: gradual texture change, return motif, no mandatory drums. Diagnostic risk: sustain crossing clip boundary and abrupt cutoff; silence can be intentional.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 92160) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 74 BPM is 25.946 seconds, ignoring tail and tempo changes; whole arrangement duration is 155.676 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles piano motif, low drone, pad, optional texture. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat long notes, quiet entries, rests, sustained support as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-03-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 74 BPM, 4/4, 8 bars, C major, proposed roles piano motif, low drone, pad, optional texture. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range C2–G2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-03-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (E4 G4 C5 B4; A4 G4 E4 D4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from piano motif, low drone, pad, optional texture; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects long notes, quiet entries, rests, sustained support. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-03-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 48 bars using 8 opening + 16 development + 8 sparse center + 16 return, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 92160) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: gradual texture change, return motif, no mandatory drums. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-03-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: long notes, quiet entries, rests, sustained support. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 74 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-03-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-03-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: sustain crossing clip boundary and abrupt cutoff; silence can be intentional. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-03-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context gradual texture change, return motif, no mandatory drums is the musical hypothesis and sustain crossing clip boundary and abrupt cutoff; silence can be intentional is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-03-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-04 — Cinematic thematic sketch

**Intent and recipe.** Create an editable cinematic thematic sketch in E minor, 92 BPM, 4/4; 8 source bars and optional 64-bar arrangement. Proposed harmony: Em–C–Am–B7. Original synthetic motif seed material: E4 G4 B4 A4; G4 F#4 E4 B3. Suggested bass range where appropriate: E2–B2. Roles: low strings, ostinato, theme, harmony, percussion. Form: 8 opening + 16 development + 8 suspension + 16 climax + 16 resolution. Rhythm and expression: ostinato below slower theme, section dynamics, sparse suspension. Development: theme returns with different accompaniment, prepare climax and resolution. Diagnostic risk: same register/dynamics for every part, unauthorized theme transposition.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 122880) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 92 BPM is 20.870 seconds, ignoring tail and tempo changes; whole arrangement duration is 166.957 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles low strings, ostinato, theme, harmony, percussion. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat ostinato below slower theme, section dynamics, sparse suspension as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-04-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 92 BPM, 4/4, 8 bars, E minor, proposed roles low strings, ostinato, theme, harmony, percussion. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range E2–B2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-04-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (E4 G4 B4 A4; G4 F#4 E4 B3), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from low strings, ostinato, theme, harmony, percussion; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects ostinato below slower theme, section dynamics, sparse suspension. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-04-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 64 bars using 8 opening + 16 development + 8 suspension + 16 climax + 16 resolution, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 122880) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: theme returns with different accompaniment, prepare climax and resolution. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-04-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: ostinato below slower theme, section dynamics, sparse suspension. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 92 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-04-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-04-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: same register/dynamics for every part, unauthorized theme transposition. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-04-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context theme returns with different accompaniment, prepare climax and resolution is the musical hypothesis and same register/dynamics for every part, unauthorized theme transposition is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-04-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-05 — Cool jazz quartet

**Intent and recipe.** Create an editable cool jazz quartet in F major, 112 BPM, 4/4; 8 source bars and optional 32-bar arrangement. Proposed harmony: Gm7–C7–Fmaj7–Dm7. Original synthetic motif seed material: A4 C5 Bb4 G4; E4 G4 A4 F4. Suggested bass range where appropriate: F2–C3. Roles: walking bass, comping piano, lead, ride/drums. Form: 8 head + 8 variation + 8 contrast + 8 head. Rhythm and expression: swing subdivision, comping rests, chord approach notes. Development: voice-leading and turnaround, answer phrase under sparse chords. Diagnostic risk: chromaticism not automatically wrong, excess comping density.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 61440) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 112 BPM is 17.143 seconds, ignoring tail and tempo changes; whole arrangement duration is 68.571 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles walking bass, comping piano, lead, ride/drums. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat swing subdivision, comping rests, chord approach notes as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-05-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 112 BPM, 4/4, 8 bars, F major, proposed roles walking bass, comping piano, lead, ride/drums. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range F2–C3; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-05-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (A4 C5 Bb4 G4; E4 G4 A4 F4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from walking bass, comping piano, lead, ride/drums; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects swing subdivision, comping rests, chord approach notes. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-05-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 32 bars using 8 head + 8 variation + 8 contrast + 8 head, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 61440) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: voice-leading and turnaround, answer phrase under sparse chords. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-05-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: swing subdivision, comping rests, chord approach notes. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 112 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-05-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-05-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: chromaticism not automatically wrong, excess comping density. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-05-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context voice-leading and turnaround, answer phrase under sparse chords is the musical hypothesis and chromaticism not automatically wrong, excess comping density is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-05-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-06 — Acoustic songwriting

**Intent and recipe.** Create an editable acoustic songwriting in G major, 96 BPM, 4/4; 8 source bars and optional 48-bar arrangement. Proposed harmony: G–D–Em–C. Original synthetic motif seed material: G4 A4 B4 D5; B4 A4 G4 D4. Suggested bass range where appropriate: G2–D3. Roles: melody, acoustic accompaniment, bass, light percussion. Form: 8 intro + 8 verse + 8 chorus + 8 verse + 8 chorus + 8 outro. Rhythm and expression: alternating picked/strum-like note pattern, space for melody. Development: chorus wider activity/register than verse, keep hook. Diagnostic risk: no claim of realistic guitar sound; spacing and role density.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 92160) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 96 BPM is 20.000 seconds, ignoring tail and tempo changes; whole arrangement duration is 120.000 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles melody, acoustic accompaniment, bass, light percussion. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat alternating picked/strum-like note pattern, space for melody as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-06-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 96 BPM, 4/4, 8 bars, G major, proposed roles melody, acoustic accompaniment, bass, light percussion. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range G2–D3; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-06-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (G4 A4 B4 D5; B4 A4 G4 D4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from melody, acoustic accompaniment, bass, light percussion; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects alternating picked/strum-like note pattern, space for melody. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-06-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 48 bars using 8 intro + 8 verse + 8 chorus + 8 verse + 8 chorus + 8 outro, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 92160) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: chorus wider activity/register than verse, keep hook. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-06-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: alternating picked/strum-like note pattern, space for melody. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 96 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-06-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-06-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: no claim of realistic guitar sound; spacing and role density. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-06-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context chorus wider activity/register than verse, keep hook is the musical hypothesis and no claim of realistic guitar sound; spacing and role density is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-06-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-07 — Folk waltz

**Intent and recipe.** Create an editable folk waltz in D major, 102 BPM, 3/4; 8 source bars and optional 32-bar arrangement. Proposed harmony: D–A–Bm–G. Original synthetic motif seed material: F#4 A4 D5 A4; G4 F#4 E4 D4. Suggested bass range where appropriate: D2–A2. Roles: melody, bass, chord accompaniment. Form: 8 A + 8 B + 8 A variation + 8 ending. Rhythm and expression: bass beat one, lighter chord pulses 2/3, pickups. Development: answer phrase and cadence, return with variation. Diagnostic risk: wrong 4/4 ticks or extra beat at seam.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1440 ticks. The source occupies [0, 11520), and the proposed arrangement [0, 46080) before documented tails/pickups. The source halfway boundary is tick 5760. The last two-bar selected region is bars 7–8 (zero-based ticks [8640, 11520) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 102 BPM is 14.118 seconds, ignoring tail and tempo changes; whole arrangement duration is 56.471 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles melody, bass, chord accompaniment. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat bass beat one, lighter chord pulses 2/3, pickups as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-07-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 102 BPM, 3/4, 8 bars, D major, proposed roles melody, bass, chord accompaniment. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 11520) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range D2–A2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-07-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (F#4 A4 D5 A4; G4 F#4 E4 D4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from melody, bass, chord accompaniment; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [8640, 11520) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects bass beat one, lighter chord pulses 2/3, pickups. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 8640, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-07-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 32 bars using 8 A + 8 B + 8 A variation + 8 ending, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 46080) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: answer phrase and cadence, return with variation. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-07-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: bass beat one, lighter chord pulses 2/3, pickups. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1440 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 102 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-07-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 11520 ticks at illustrative PPQ; the two-bar selected clip nominal length is 2880, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-07-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: wrong 4/4 ticks or extra beat at seam. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-07-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context answer phrase and cadence, return with variation is the musical hypothesis and wrong 4/4 ticks or extra beat at seam is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-07-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 8640, one note beginning exactly there, one ending exactly 11520, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-08 — Funk groove

**Intent and recipe.** Create an editable funk groove in E minor, 108 BPM, 4/4; 8 source bars and optional 40-bar arrangement. Proposed harmony: Em7–A7–Em7–B7. Original synthetic motif seed material: E4 G4 B4 D5; A4 G4 E4 F#4. Suggested bass range where appropriate: E2–B2. Roles: kick/snare, hats, syncopated bass, chords, lead. Form: 8 intro + 8 groove + 8 variation + 8 break + 8 return. Rhythm and expression: sixteenth syncopation, complementary kick/bass accents, staccato comping. Development: rhythmic answer, stripped break, return related to hook. Diagnostic risk: unbounded jitter, overlaps, shifted protected bass accents.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 76800) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 108 BPM is 17.778 seconds, ignoring tail and tempo changes; whole arrangement duration is 88.889 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles kick/snare, hats, syncopated bass, chords, lead. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat sixteenth syncopation, complementary kick/bass accents, staccato comping as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-08-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 108 BPM, 4/4, 8 bars, E minor, proposed roles kick/snare, hats, syncopated bass, chords, lead. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range E2–B2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-08-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (E4 G4 B4 D5; A4 G4 E4 F#4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from kick/snare, hats, syncopated bass, chords, lead; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects sixteenth syncopation, complementary kick/bass accents, staccato comping. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-08-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 40 bars using 8 intro + 8 groove + 8 variation + 8 break + 8 return, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 76800) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: rhythmic answer, stripped break, return related to hook. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-08-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: sixteenth syncopation, complementary kick/bass accents, staccato comping. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 108 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-08-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-08-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: unbounded jitter, overlaps, shifted protected bass accents. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-08-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context rhythmic answer, stripped break, return related to hook is the musical hypothesis and unbounded jitter, overlaps, shifted protected bass accents is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-08-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-09 — House groove

**Intent and recipe.** Create an editable house groove in Bb minor, 122 BPM, 4/4; 8 source bars and optional 64-bar arrangement. Proposed harmony: Bbm–Gb–Db–Ab. Original synthetic motif seed material: Bb4 Db5 F5 Eb5; Db5 C5 Bb4 Ab4. Suggested bass range where appropriate: Bb1–F2. Roles: kick, clap, hats, bass, chord stab, lead. Form: 16 intro + 16 main + 8 break + 8 build + 16 final. Rhythm and expression: steady pulse, offbeat hats/bass, sparse stabs. Development: role changes/re-entry without unplanned tempo shift. Diagnostic risk: overlapping bass, tail beyond loop, unwanted program changes.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 122880) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 122 BPM is 15.738 seconds, ignoring tail and tempo changes; whole arrangement duration is 125.902 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles kick, clap, hats, bass, chord stab, lead. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat steady pulse, offbeat hats/bass, sparse stabs as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-09-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 122 BPM, 4/4, 8 bars, Bb minor, proposed roles kick, clap, hats, bass, chord stab, lead. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range Bb1–F2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-09-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (Bb4 Db5 F5 Eb5; Db5 C5 Bb4 Ab4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from kick, clap, hats, bass, chord stab, lead; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects steady pulse, offbeat hats/bass, sparse stabs. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-09-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 64 bars using 16 intro + 16 main + 8 break + 8 build + 16 final, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 122880) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: role changes/re-entry without unplanned tempo shift. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-09-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: steady pulse, offbeat hats/bass, sparse stabs. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 122 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-09-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-09-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: overlapping bass, tail beyond loop, unwanted program changes. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-09-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context role changes/re-entry without unplanned tempo shift is the musical hypothesis and overlapping bass, tail beyond loop, unwanted program changes is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-09-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-10 — Drum and bass

**Intent and recipe.** Create an editable drum and bass in F minor, 174 BPM, 4/4; 8 source bars and optional 64-bar arrangement. Proposed harmony: Fm–Db–Ab–Eb. Original synthetic motif seed material: F4 Ab4 C5 Bb4; Ab4 G4 F4 Eb4. Suggested bass range where appropriate: F1–C2. Roles: breakbeat drums, sub bass, chords, lead, texture. Form: 8 intro + 16 main + 8 break + 16 variation + 16 final. Rhythm and expression: snare accents, bass syncopation and space, not every kick doubled. Development: half-time-feel break without changing tempo, re-entry fill. Diagnostic risk: ms-to-tick timing error at high BPM, dense overlaps.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 122880) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 174 BPM is 11.034 seconds, ignoring tail and tempo changes; whole arrangement duration is 88.276 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles breakbeat drums, sub bass, chords, lead, texture. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat snare accents, bass syncopation and space, not every kick doubled as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-10-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 174 BPM, 4/4, 8 bars, F minor, proposed roles breakbeat drums, sub bass, chords, lead, texture. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range F1–C2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-10-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (F4 Ab4 C5 Bb4; Ab4 G4 F4 Eb4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from breakbeat drums, sub bass, chords, lead, texture; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects snare accents, bass syncopation and space, not every kick doubled. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-10-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 64 bars using 8 intro + 16 main + 8 break + 16 variation + 16 final, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 122880) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: half-time-feel break without changing tempo, re-entry fill. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-10-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: snare accents, bass syncopation and space, not every kick doubled. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 174 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-10-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-10-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: ms-to-tick timing error at high BPM, dense overlaps. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-10-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context half-time-feel break without changing tempo, re-entry fill is the musical hypothesis and ms-to-tick timing error at high BPM, dense overlaps is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-10-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-11 — Synthwave

**Intent and recipe.** Create an editable synthwave in C minor, 100 BPM, 4/4; 8 source bars and optional 48-bar arrangement. Proposed harmony: Cm–Ab–Eb–Bb. Original synthetic motif seed material: C5 Eb5 G5 F5; Eb5 D5 C5 G4. Suggested bass range where appropriate: C2–G2. Roles: drums, bass ostinato, pad, arp, lead. Form: 8 intro + 8 verse + 8 main + 8 bridge + 8 main + 8 outro. Rhythm and expression: steady pulse, gated-like durations, register separation. Development: lead return, bridge contrast, arp continuity. Diagnostic risk: MIDI program is not synth timbre, duplicate pitch collisions.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 92160) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 100 BPM is 19.200 seconds, ignoring tail and tempo changes; whole arrangement duration is 115.200 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles drums, bass ostinato, pad, arp, lead. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat steady pulse, gated-like durations, register separation as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-11-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 100 BPM, 4/4, 8 bars, C minor, proposed roles drums, bass ostinato, pad, arp, lead. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range C2–G2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-11-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (C5 Eb5 G5 F5; Eb5 D5 C5 G4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from drums, bass ostinato, pad, arp, lead; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects steady pulse, gated-like durations, register separation. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-11-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 48 bars using 8 intro + 8 verse + 8 main + 8 bridge + 8 main + 8 outro, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 92160) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: lead return, bridge contrast, arp continuity. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-11-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: steady pulse, gated-like durations, register separation. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 100 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-11-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-11-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: MIDI program is not synth timbre, duplicate pitch collisions. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-11-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context lead return, bridge contrast, arp continuity is the musical hypothesis and MIDI program is not synth timbre, duplicate pitch collisions is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-11-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-12 — Lo-fi hip-hop sketch

**Intent and recipe.** Create an editable lo-fi hip-hop sketch in Ab major, 82 BPM, 4/4; 8 source bars and optional 40-bar arrangement. Proposed harmony: Abmaj7–Fm7–Dbmaj7–Eb7. Original synthetic motif seed material: C4 Eb4 G4 F4; Eb4 C4 Bb3 Ab3. Suggested bass range where appropriate: Ab1–Eb2. Roles: drums, bass, keys, melody. Form: 8 intro + 16 loop development + 8 break + 8 return. Rhythm and expression: bounded laid-back timing, chord extensions, rests. Development: subtle voicing/role variation without forced climax. Diagnostic risk: negative ticks at origin, excessive jitter, chromaticism.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 76800) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 82 BPM is 23.415 seconds, ignoring tail and tempo changes; whole arrangement duration is 117.073 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles drums, bass, keys, melody. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat bounded laid-back timing, chord extensions, rests as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-12-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 82 BPM, 4/4, 8 bars, Ab major, proposed roles drums, bass, keys, melody. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range Ab1–Eb2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-12-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (C4 Eb4 G4 F4; Eb4 C4 Bb3 Ab3), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from drums, bass, keys, melody; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects bounded laid-back timing, chord extensions, rests. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-12-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 40 bars using 8 intro + 16 loop development + 8 break + 8 return, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 76800) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: subtle voicing/role variation without forced climax. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-12-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: bounded laid-back timing, chord extensions, rests. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 82 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-12-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-12-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: negative ticks at origin, excessive jitter, chromaticism. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-12-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context subtle voicing/role variation without forced climax is the musical hypothesis and negative ticks at origin, excessive jitter, chromaticism is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-12-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-13 — Hip-hop beat

**Intent and recipe.** Create an editable hip-hop beat in D minor, 92 BPM, 4/4; 8 source bars and optional 40-bar arrangement. Proposed harmony: Dm–Bb–Dm–C. Original synthetic motif seed material: D4 F4 A4 C5; A4 G4 F4 E4. Suggested bass range where appropriate: D1–A2. Roles: kick, snare, hats, bass, original melodic fragment. Form: 8 intro + 16 verse + 8 hook + 8 verse. Rhythm and expression: half-time or syncopated accents, restrained accompaniment. Development: hook variation, contrasting verse density. Diagnostic risk: no unlicensed sample or claims of originality by metric.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 76800) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 92 BPM is 20.870 seconds, ignoring tail and tempo changes; whole arrangement duration is 104.348 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles kick, snare, hats, bass, original melodic fragment. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat half-time or syncopated accents, restrained accompaniment as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-13-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 92 BPM, 4/4, 8 bars, D minor, proposed roles kick, snare, hats, bass, original melodic fragment. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range D1–A2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-13-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (D4 F4 A4 C5; A4 G4 F4 E4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from kick, snare, hats, bass, original melodic fragment; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects half-time or syncopated accents, restrained accompaniment. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-13-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 40 bars using 8 intro + 16 verse + 8 hook + 8 verse, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 76800) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: hook variation, contrasting verse density. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-13-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: half-time or syncopated accents, restrained accompaniment. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 92 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-13-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-13-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: no unlicensed sample or claims of originality by metric. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-13-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context hook variation, contrasting verse density is the musical hypothesis and no unlicensed sample or claims of originality by metric is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-13-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-14 — Trap-inspired instrumental

**Intent and recipe.** Create an editable trap-inspired instrumental in G minor, 140 BPM, 4/4; 8 source bars and optional 48-bar arrangement. Proposed harmony: Gm–Eb–F–Dm. Original synthetic motif seed material: G4 Bb4 D5 F5; D5 C5 Bb4 A4. Suggested bass range where appropriate: G1–D2. Roles: kick, snare, hats, bass, melody, pad. Form: 8 intro + 16 verse + 8 hook + 8 break + 8 hook. Rhythm and expression: bounded subdivisions and rolls, sparse bass. Development: density contrast, stable hook. Diagnostic risk: rapid repeated notes and same-tick ordering, unsupported pitch bends.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 92160) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 140 BPM is 13.714 seconds, ignoring tail and tempo changes; whole arrangement duration is 82.286 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles kick, snare, hats, bass, melody, pad. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat bounded subdivisions and rolls, sparse bass as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-14-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 140 BPM, 4/4, 8 bars, G minor, proposed roles kick, snare, hats, bass, melody, pad. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range G1–D2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-14-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (G4 Bb4 D5 F5; D5 C5 Bb4 A4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from kick, snare, hats, bass, melody, pad; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects bounded subdivisions and rolls, sparse bass. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-14-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 48 bars using 8 intro + 16 verse + 8 hook + 8 break + 8 hook, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 92160) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: density contrast, stable hook. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-14-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: bounded subdivisions and rolls, sparse bass. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 140 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-14-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-14-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: rapid repeated notes and same-tick ordering, unsupported pitch bends. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-14-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context density contrast, stable hook is the musical hypothesis and rapid repeated notes and same-tick ordering, unsupported pitch bends is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-14-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-15 — Counterpoint exercise

**Intent and recipe.** Create an editable counterpoint exercise in D minor, 88 BPM, 4/4; 8 source bars and optional 32-bar arrangement. Proposed harmony: Dm–Gm–A7–Dm. Original synthetic motif seed material: D4 F4 E4 D4; A4 G4 F4 E4. Suggested bass range where appropriate: D2–A2. Roles: two melodic voices, bass, optional harmony. Form: 8 subject + 8 answer + 8 development + 8 cadence. Rhythm and expression: independent melodic motion, spacing, passing notes. Development: answer and development, explicit cadence. Diagnostic risk: parallel/hidden outer voice definitions independently checked.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 61440) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 88 BPM is 21.818 seconds, ignoring tail and tempo changes; whole arrangement duration is 87.273 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles two melodic voices, bass, optional harmony. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat independent melodic motion, spacing, passing notes as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-15-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 88 BPM, 4/4, 8 bars, D minor, proposed roles two melodic voices, bass, optional harmony. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range D2–A2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-15-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (D4 F4 E4 D4; A4 G4 F4 E4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from two melodic voices, bass, optional harmony; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects independent melodic motion, spacing, passing notes. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-15-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 32 bars using 8 subject + 8 answer + 8 development + 8 cadence, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 61440) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: answer and development, explicit cadence. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-15-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: independent melodic motion, spacing, passing notes. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 88 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-15-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-15-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: parallel/hidden outer voice definitions independently checked. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-15-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context answer and development, explicit cadence is the musical hypothesis and parallel/hidden outer voice definitions independently checked is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-15-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-16 — Canon exercise

**Intent and recipe.** Create an editable canon exercise in C major, 84 BPM, 3/4; 8 source bars and optional 24-bar arrangement. Proposed harmony: C–G–Am–F–Dm–G–C–C. Original synthetic motif seed material: C4 E4 G4 E4; D4 F4 A4 G4. Suggested bass range where appropriate: C3–G3. Roles: subject, delayed answer, bass. Form: 8 exposition + 8 development + 8 closing. Rhythm and expression: meter-aware imitation and rhythmic identity. Development: theme relation explicit, cadence and delayed entry. Diagnostic risk: off-by-one delay, range overflow, note tails.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1440 ticks. The source occupies [0, 11520), and the proposed arrangement [0, 34560) before documented tails/pickups. The source halfway boundary is tick 5760. The last two-bar selected region is bars 7–8 (zero-based ticks [8640, 11520) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 84 BPM is 17.143 seconds, ignoring tail and tempo changes; whole arrangement duration is 51.429 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles subject, delayed answer, bass. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat meter-aware imitation and rhythmic identity as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-16-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 84 BPM, 3/4, 8 bars, C major, proposed roles subject, delayed answer, bass. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 11520) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range C3–G3; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-16-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (C4 E4 G4 E4; D4 F4 A4 G4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from subject, delayed answer, bass; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [8640, 11520) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects meter-aware imitation and rhythmic identity. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 8640, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-16-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 24 bars using 8 exposition + 8 development + 8 closing, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 34560) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: theme relation explicit, cadence and delayed entry. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-16-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: meter-aware imitation and rhythmic identity. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1440 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 84 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-16-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 11520 ticks at illustrative PPQ; the two-bar selected clip nominal length is 2880, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-16-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: off-by-one delay, range overflow, note tails. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-16-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context theme relation explicit, cadence and delayed entry is the musical hypothesis and off-by-one delay, range overflow, note tails is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-16-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 8640, one note beginning exactly there, one ending exactly 11520, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-17 — Modal improvisation

**Intent and recipe.** Create an editable modal improvisation in D Dorian, 94 BPM, 4/4; 8 source bars and optional 40-bar arrangement. Proposed harmony: Dm7–G/D–Dm7–C/D. Original synthetic motif seed material: D4 F4 A4 B4; C5 A4 G4 E4. Suggested bass range where appropriate: D2–A2. Roles: drone/bass, keys, lead, percussion. Form: 8 theme + 16 exploration + 8 contrast + 8 return. Rhythm and expression: modal B natural, flexible rests and phrasing. Development: develop without forcing minor-key cadence. Diagnostic risk: key finding ambiguous, do not force tonal correction.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 76800) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 94 BPM is 20.426 seconds, ignoring tail and tempo changes; whole arrangement duration is 102.128 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles drone/bass, keys, lead, percussion. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat modal B natural, flexible rests and phrasing as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-17-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 94 BPM, 4/4, 8 bars, D Dorian, proposed roles drone/bass, keys, lead, percussion. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range D2–A2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-17-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (D4 F4 A4 B4; C5 A4 G4 E4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from drone/bass, keys, lead, percussion; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects modal B natural, flexible rests and phrasing. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-17-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 40 bars using 8 theme + 16 exploration + 8 contrast + 8 return, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 76800) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: develop without forcing minor-key cadence. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-17-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: modal B natural, flexible rests and phrasing. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 94 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-17-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-17-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: key finding ambiguous, do not force tonal correction. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-17-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context develop without forcing minor-key cadence is the musical hypothesis and key finding ambiguous, do not force tonal correction is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-17-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-18 — Blues-inspired twelve-bar sketch

**Intent and recipe.** Create an editable blues-inspired twelve-bar sketch in A, 104 BPM, 4/4; 12 source bars and optional 36-bar arrangement. Proposed harmony: A7 x4–D7 x2–A7 x2–E7–D7–A7–E7. Original synthetic motif seed material: A4 C5 D5 Eb5; E5 D5 C5 A4. Suggested bass range where appropriate: A2–E3. Roles: bass, rhythm chords, lead, drums. Form: 12 head + 12 variation + 12 return. Rhythm and expression: shuffle if requested, passing tones, call/response. Development: preserve 12-bar form and turnaround. Diagnostic risk: blue notes not hard errors, wrong 8-bar assumption.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 23040), and the proposed arrangement [0, 69120) before documented tails/pickups. The source halfway boundary is tick 11520. The last two-bar selected region is bars 11–12 (zero-based ticks [19200, 23040) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 104 BPM is 27.692 seconds, ignoring tail and tempo changes; whole arrangement duration is 83.077 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles bass, rhythm chords, lead, drums. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat shuffle if requested, passing tones, call/response as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-18-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 104 BPM, 4/4, 12 bars, A, proposed roles bass, rhythm chords, lead, drums. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 23040) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range A2–E3; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-18-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (A4 C5 D5 Eb5; E5 D5 C5 A4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from bass, rhythm chords, lead, drums; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 11–12 (zero-based ticks [19200, 23040) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects shuffle if requested, passing tones, call/response. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 19200, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-18-03 — Full arrangement from source and musical continuity

Extend the 12-bar idea into 36 bars using 12 head + 12 variation + 12 return, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 69120) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: preserve 12-bar form and turnaround. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-18-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: shuffle if requested, passing tones, call/response. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 104 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-18-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 23040 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-18-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: blue notes not hard errors, wrong 8-bar assumption. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-18-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context preserve 12-bar form and turnaround is the musical hypothesis and blue notes not hard errors, wrong 8-bar assumption is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-18-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 19200, one note beginning exactly there, one ending exactly 23040, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-19 — Bossa-inspired accompaniment

**Intent and recipe.** Create an editable bossa-inspired accompaniment in C major, 116 BPM, 4/4; 8 source bars and optional 32-bar arrangement. Proposed harmony: Cmaj7–Dm7–G7–Cmaj7. Original synthetic motif seed material: E4 G4 B4 A4; F4 E4 D4 C4. Suggested bass range where appropriate: C2–G2. Roles: bass, syncopated chords, melody, light percussion. Form: 8 A + 8 B + 8 A variation + 8 ending. Rhythm and expression: syncopated chord pattern, complementary bass anchors. Development: phrase answer and turnaround, melody timing exact. Diagnostic risk: no culturally definitive authenticity claim, crowding.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 61440) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 116 BPM is 16.552 seconds, ignoring tail and tempo changes; whole arrangement duration is 66.207 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles bass, syncopated chords, melody, light percussion. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat syncopated chord pattern, complementary bass anchors as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-19-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 116 BPM, 4/4, 8 bars, C major, proposed roles bass, syncopated chords, melody, light percussion. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range C2–G2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-19-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (E4 G4 B4 A4; F4 E4 D4 C4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from bass, syncopated chords, melody, light percussion; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects syncopated chord pattern, complementary bass anchors. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-19-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 32 bars using 8 A + 8 B + 8 A variation + 8 ending, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 61440) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: phrase answer and turnaround, melody timing exact. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-19-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: syncopated chord pattern, complementary bass anchors. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 116 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-19-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-19-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: no culturally definitive authenticity claim, crowding. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-19-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context phrase answer and turnaround, melody timing exact is the musical hypothesis and no culturally definitive authenticity claim, crowding is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-19-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-20 — Odd-meter progressive sketch

**Intent and recipe.** Create an editable odd-meter progressive sketch in E minor, 110 BPM, 7/8; 8 source bars and optional 32-bar arrangement. Proposed harmony: Em–Cmaj7–Am–B7. Original synthetic motif seed material: E4 G4 B4 A4; G4 E4 F#4 D4. Suggested bass range where appropriate: E2–B2. Roles: bass, drums, motif, chords. Form: 8 A + 8 B + 8 A variation + 8 closing. Rhythm and expression: 2+2+3 eighth-note accents, bounded expression. Development: motif transformation respects 7/8 length. Diagnostic risk: 4/4 assumption, off-by-one tick, host meter support.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1680 ticks. The source occupies [0, 13440), and the proposed arrangement [0, 53760) before documented tails/pickups. The source halfway boundary is tick 6720. The last two-bar selected region is bars 7–8 (zero-based ticks [10080, 13440) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 110 BPM is 15.273 seconds, ignoring tail and tempo changes; whole arrangement duration is 61.091 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles bass, drums, motif, chords. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat 2+2+3 eighth-note accents, bounded expression as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-20-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 110 BPM, 7/8, 8 bars, E minor, proposed roles bass, drums, motif, chords. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 13440) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range E2–B2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-20-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (E4 G4 B4 A4; G4 E4 F#4 D4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from bass, drums, motif, chords; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [10080, 13440) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects 2+2+3 eighth-note accents, bounded expression. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 10080, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-20-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 32 bars using 8 A + 8 B + 8 A variation + 8 closing, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 53760) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: motif transformation respects 7/8 length. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-20-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: 2+2+3 eighth-note accents, bounded expression. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1680 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 110 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-20-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 13440 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3360, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-20-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: 4/4 assumption, off-by-one tick, host meter support. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-20-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context motif transformation respects 7/8 length is the musical hypothesis and 4/4 assumption, off-by-one tick, host meter support is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-20-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 10080, one note beginning exactly there, one ending exactly 13440, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-21 — Compound-meter ballad

**Intent and recipe.** Create an editable compound-meter ballad in Bb major, 72 BPM, 6/8; 8 source bars and optional 40-bar arrangement. Proposed harmony: Bb–Gm–Eb–F. Original synthetic motif seed material: D4 F4 Bb4 A4; G4 F4 Eb4 D4. Suggested bass range where appropriate: Bb2–F3. Roles: melody, piano/arpeggio, bass, soft percussion. Form: 8 intro + 8 verse + 8 chorus + 8 verse + 8 end. Rhythm and expression: two groups of three eighths, explicit tempo beat unit. Development: chorus expansion and ending resolution. Diagnostic risk: quarter vs dotted-quarter ambiguity, wrong tempo map.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1440 ticks. The source occupies [0, 11520), and the proposed arrangement [0, 57600) before documented tails/pickups. The source halfway boundary is tick 5760. The last two-bar selected region is bars 7–8 (zero-based ticks [8640, 11520) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 72 BPM is 20.000 seconds, ignoring tail and tempo changes; whole arrangement duration is 100.000 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles melody, piano/arpeggio, bass, soft percussion. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat two groups of three eighths, explicit tempo beat unit as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-21-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 72 BPM, 6/8, 8 bars, Bb major, proposed roles melody, piano/arpeggio, bass, soft percussion. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 11520) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range Bb2–F3; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-21-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (D4 F4 Bb4 A4; G4 F4 Eb4 D4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from melody, piano/arpeggio, bass, soft percussion; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [8640, 11520) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects two groups of three eighths, explicit tempo beat unit. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 8640, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-21-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 40 bars using 8 intro + 8 verse + 8 chorus + 8 verse + 8 end, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 57600) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: chorus expansion and ending resolution. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-21-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: two groups of three eighths, explicit tempo beat unit. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1440 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 72 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-21-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 11520 ticks at illustrative PPQ; the two-bar selected clip nominal length is 2880, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-21-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: quarter vs dotted-quarter ambiguity, wrong tempo map. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-21-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context chorus expansion and ending resolution is the musical hypothesis and quarter vs dotted-quarter ambiguity, wrong tempo map is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-21-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 8640, one note beginning exactly there, one ending exactly 11520, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-22 — Piano solo variation

**Intent and recipe.** Create an editable piano solo variation in F major, 90 BPM, 4/4; 8 source bars and optional 32-bar arrangement. Proposed harmony: F–Dm–Bb–C. Original synthetic motif seed material: A4 C5 F5 E5; D5 C5 A4 G4. Suggested bass range where appropriate: F2–C3. Roles: right-hand motif, left-hand accompaniment. Form: 8 theme + 8 variation + 8 contrasting phrase + 8 return. Rhythm and expression: bounded hand range if requested, phrasing and rests. Development: vary left-hand pattern while melody exact. Diagnostic risk: same-channel overlap across voices, unrealistic span if constrained.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 61440) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 90 BPM is 21.333 seconds, ignoring tail and tempo changes; whole arrangement duration is 85.333 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles right-hand motif, left-hand accompaniment. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat bounded hand range if requested, phrasing and rests as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-22-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 90 BPM, 4/4, 8 bars, F major, proposed roles right-hand motif, left-hand accompaniment. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range F2–C3; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-22-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (A4 C5 F5 E5; D5 C5 A4 G4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from right-hand motif, left-hand accompaniment; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects bounded hand range if requested, phrasing and rests. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-22-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 32 bars using 8 theme + 8 variation + 8 contrasting phrase + 8 return, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 61440) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: vary left-hand pattern while melody exact. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-22-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: bounded hand range if requested, phrasing and rests. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 90 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-22-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-22-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: same-channel overlap across voices, unrealistic span if constrained. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-22-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context vary left-hand pattern while melody exact is the musical hypothesis and same-channel overlap across voices, unrealistic span if constrained is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-22-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-23 — Imported chord progression

**Intent and recipe.** Create an editable imported chord progression in E major, 98 BPM, 4/4; 8 source bars and optional 32-bar arrangement. Proposed harmony: E–B–C#m–A. Original synthetic motif seed material: G#4 B4 E5 D#5; C#5 B4 G#4 F#4. Suggested bass range where appropriate: E2–B2. Roles: user chords, generated bass, melody, drums. Form: 8 source + 8 verse + 8 chorus + 8 variation. Rhythm and expression: actual imported chord timing, inferred vs explicit harmony. Development: extend protected source and new roles. Diagnostic risk: metadata mismatch, crossing notes, unwanted chord overwrite.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 61440) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 98 BPM is 19.592 seconds, ignoring tail and tempo changes; whole arrangement duration is 78.367 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles user chords, generated bass, melody, drums. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat actual imported chord timing, inferred vs explicit harmony as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-23-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 98 BPM, 4/4, 8 bars, E major, proposed roles user chords, generated bass, melody, drums. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range E2–B2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-23-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (G#4 B4 E5 D#5; C#5 B4 G#4 F#4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from user chords, generated bass, melody, drums; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects actual imported chord timing, inferred vs explicit harmony. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-23-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 32 bars using 8 source + 8 verse + 8 chorus + 8 variation, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 61440) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: extend protected source and new roles. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-23-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: actual imported chord timing, inferred vs explicit harmony. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 98 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-23-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-23-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: metadata mismatch, crossing notes, unwanted chord overwrite. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-23-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context extend protected source and new roles is the musical hypothesis and metadata mismatch, crossing notes, unwanted chord overwrite is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-23-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-24 — Imported rhythmic hook

**Intent and recipe.** Create an editable imported rhythmic hook in C minor, 106 BPM, 4/4; 8 source bars and optional 40-bar arrangement. Proposed harmony: Cm–Fm–Ab–G. Original synthetic motif seed material: C4 Eb4 G4 Bb4; G4 F4 Eb4 D4. Suggested bass range where appropriate: C2–G2. Roles: user hook, bass, chords, percussion. Form: 8 source + 8 development + 8 break + 8 return + 8 end. Rhythm and expression: derive rhythmic context from real events and retain leading silence/pickup. Development: answer hook and complement roles. Diagnostic risk: normalizing to first note shifts alignment, protected pickup lost.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 76800) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 106 BPM is 18.113 seconds, ignoring tail and tempo changes; whole arrangement duration is 90.566 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles user hook, bass, chords, percussion. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat derive rhythmic context from real events and retain leading silence/pickup as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-24-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 106 BPM, 4/4, 8 bars, C minor, proposed roles user hook, bass, chords, percussion. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range C2–G2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-24-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (C4 Eb4 G4 Bb4; G4 F4 Eb4 D4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from user hook, bass, chords, percussion; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects derive rhythmic context from real events and retain leading silence/pickup. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-24-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 40 bars using 8 source + 8 development + 8 break + 8 return + 8 end, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 76800) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: answer hook and complement roles. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-24-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: derive rhythmic context from real events and retain leading silence/pickup. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 106 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-24-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-24-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: normalizing to first note shifts alignment, protected pickup lost. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-24-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context answer hook and complement roles is the musical hypothesis and normalizing to first note shifts alignment, protected pickup lost is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-24-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-25 — Percussion-only rhythm

**Intent and recipe.** Create an editable percussion-only rhythm in unpitched, 120 BPM, 4/4; 4 source bars and optional 16-bar arrangement. Proposed harmony: none. Original synthetic motif seed material: kick 1/3, snare 2/4, hats eighths. Suggested bass range where appropriate: not applicable. Roles: kick, snare, hats, percussion. Form: 4 groove + 4 variant + 4 break + 4 return. Rhythm and expression: explicit percussion channel, accents and note lifecycle. Development: short fill, break silence. Diagnostic risk: key/scale validation wrongly applied to drums, repeated note lifecycle.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 7680), and the proposed arrangement [0, 30720) before documented tails/pickups. The source halfway boundary is tick 3840. The last two-bar selected region is bars 3–4 (zero-based ticks [3840, 7680) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 120 BPM is 8.000 seconds, ignoring tail and tempo changes; whole arrangement duration is 32.000 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles kick, snare, hats, percussion. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat explicit percussion channel, accents and note lifecycle as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-25-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 120 BPM, 4/4, 4 bars, unpitched, proposed roles kick, snare, hats, percussion. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 7680) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range not applicable; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-25-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (kick 1/3, snare 2/4, hats eighths), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from kick, snare, hats, percussion; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 3–4 (zero-based ticks [3840, 7680) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects explicit percussion channel, accents and note lifecycle. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 3840, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-25-03 — Full arrangement from source and musical continuity

Extend the 4-bar idea into 16 bars using 4 groove + 4 variant + 4 break + 4 return, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 30720) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: short fill, break silence. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-25-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: explicit percussion channel, accents and note lifecycle. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 120 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-25-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 7680 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-25-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: key/scale validation wrongly applied to drums, repeated note lifecycle. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-25-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context short fill, break silence is the musical hypothesis and key/scale validation wrongly applied to drums, repeated note lifecycle is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-25-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 3840, one note beginning exactly there, one ending exactly 7680, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

#### DEV-26 — Atonal texture exercise

**Intent and recipe.** Create an editable atonal texture exercise in no tonal requirement, 80 BPM, 4/4; 8 source bars and optional 32-bar arrangement. Proposed harmony: free. Original synthetic motif seed material: C4 F#4 Db5 A4; Eb4 B4 E5 G4. Suggested bass range where appropriate: C2–F#2. Roles: texture, sparse motif, optional percussion. Form: 8 opening + 8 contrast + 8 development + 8 closure. Rhythm and expression: irregular bounded rhythm and deliberate interval contrasts. Development: develop density/texture instead of tonal cadence. Diagnostic risk: universal tonal score rejects intentional dissonance.

**Independent timeline.** At the illustrative 480 PPQ, bar size is 1920 ticks. The source occupies [0, 15360), and the proposed arrangement [0, 61440) before documented tails/pickups. The source halfway boundary is tick 7680. The last two-bar selected region is bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ); explicit note lifecycles crossing either boundary require the declared lock policy. Full-source duration at constant quarter-note 80 BPM is 24.000 seconds, ignoring tail and tempo changes; whole arrangement duration is 96.000 seconds. This is a hand check of the proposed grid, not a claim about a generated file. Independently derive actual timeline from the realized MIDI tempo/meter map and compare appropriate units. For percussion-only, no key/melodic range constraint; for modal/atonal examples, no forced major/minor inference.

**Recipe decision.** Start with existing matching profile/strategies if available, then compare a simple coordinated recipe using roles texture, sparse motif, optional percussion. Select only supported role and parameter ranges. The actual implementation should inspect the existing MGL grammar and generate/validate a plan from the typed brief; the chord/motif description above is not literal MGL syntax. Preserve seed, strategy versions and input constraints. Treat irregular bounded rhythm and deliberate interval contrasts as a proposed style-specific direction, not a universal quality threshold. If a specific mechanism is unsupported, disclose or keep experimental rather than add a new engine solely for this brief.

##### DEV-26-01 — First playable sketch and independent intent validation

Input: fresh offline workspace with explicit 80 BPM, 4/4, 8 bars, no tonal requirement, proposed roles texture, sparse motif, optional percussion. Use the synthetic motif and harmony as constraints only after the exact spans/notes are ratified. Generate one baseline candidate with existing default, and one candidate using an approved recipe if available, same brief and declared seed. No real provider call. Independently inspect MIDI header, format/division, actual tempo/meter, note counts, role tracks, note lifecycle and exact bounds [0, 15360) with explicit tail policy. Check actual requested harmonic/rhythmic content rather than simply reading the plan label. If a bass is requested, evaluate range C2–F#2; absent bass requirement is not an error. Capture canonical note events, seed/version, output hash, elapsed generation/preview times and actual failure status. For listening use same lawful instrument mapping and time origin. Ask which candidate is a usable starting point, including neither; no claim that one is better if no listener. A planted incorrect meter or metadata-only correct label must fail the relevant hard check. A technically valid but boring candidate remains in the evidence set.

##### DEV-26-02 — Develop a user-owned source without destroying it

Construct a tiny owned/synthetic MIDI or current accepted workspace based on the source motif (C4 F#4 Db5 A4; Eb4 B4 E5 G4), with exact durations and event identities recorded before generation. Lock the selected hook and any explicit chord/tempo/meter constraints. Select a compatible editable role from texture, sparse motif, optional percussion; if the sole role is protected, choose a smaller unprotected region or refuse. Select bars 7–8 (zero-based ticks [11520, 15360) at 480 PPQ), preserve outside events and user locks including crossing notes according to explicit policy. Ask for useful accompaniment, answer or replacement that respects irregular bounded rhythm and deliberate interval contrasts. Basic baseline fills only the allowed region from the same generator without adjacent context. Proposed context-aware version reads neighboring notes, chord span and rhythm but never modifies them. Independently compare canonical event multiset outside selection and protected event IDs, including controller/tempo map under contract. Report count of exact violations and whether candidate rejected, not percentage of notes guessed correct. Check changes actually occur only where requested; an empty or identical candidate is a distinct outcome, not automatically success. Save proposal, audition, accept only selected candidate, then undo and compare original revision/hash. Plant a one-tick edit just outside 11520, a crossing-note truncation and a stale revision; verify each cannot silently mutate accepted music. For owner listening, compare the basic and contextual region with identical preceding/following playback so the transition can be heard. The result supports an editing mechanism only to the extent of actual evidence.

##### DEV-26-03 — Full arrangement from source and musical continuity

Extend the 8-bar idea into 32 bars using 8 opening + 8 contrast + 8 development + 8 closure, keeping explicit source material protected at its chosen destination. Use exact cumulative bar boundaries and note range [0, 61440) apart from documented pickup/tail. Compare repeat-only source expansion, current arrangement method and proposed role-aware arrangement only when approved; do not require all arms for ordinary regression. State intended development before generation: develop density/texture instead of tonal cadence. Verify actual sections, durations, role presence/intentional silence, motif relationship and changes in density or dynamics consistent with declared recipe. Compare adjacent boundary notes and harmonic/rhythmic relationships using independent diagnostics; intentional contrast is not a failure. Check source/locks remain exact and any new notes belong to editable regions. For full-song listening render entire arrangement or predeclared comparable sections, not only the best 8 bars. Ask whether structure develops and whether a producer would keep or edit it; log qualitative issue location if disliked. No universal genre authenticity claim. Plant wrong total duration, repeated identical sections where variation is explicitly requested, and missing required role; independent timeline/role/variation checks distinguish these from deliberate minimal repetition. Capture full MIDI, actual arrangement plan/version, section event counts, render and evaluation status.

##### DEV-26-04 — Coordinated rhythm, expression and controlled variation

Take the same source and choose one unlocked role that can be changed without altering tempo, meter, key or protected material. Compare a straight/reference generation with a style-specific variation: irregular bounded rhythm and deliberate interval contrasts. Define actual desired transformation in ticks/velocities/durations before output; e.g. an accent relation, swing pair policy, density change or phrase dynamic contour, not random jitter or a vague score. At 480 PPQ, a sixteenth is 120 ticks and an eighth is 240 ticks; for this meter each bar has 1920 ticks, so verify offsets cannot create negative starts, unintended loop overrun or zero-length notes. Tempo 80 controls real-time conversion and must remain unchanged unless requested. Validate explicit note/channel bounds, note-on/off pairs, same-pitch overlap policy and protected events. If the requested change is "more space", compare actual note activity/rests in the selected role rather than force global deletion; if "more energy", define role-specific activity and dynamic change before generation. Do not infer that increased density or velocity is inherently better. Record paired MIDI and independent event summary; listen using consistent preview. Plant a timing offset crossing the scope, velocity zero interpreted as unintended note-off, and duplicated note-on; relevant safety checks must catch them. If variation is unhelpful but technically valid, retain outcome and consider demotion of recipe.

##### DEV-26-05 — Producer-ready export and DAW handoff

Export the actual accepted source or arrangement as whole-song SMF1 where multitrack, named aligned per-track MIDI and optional selected region clip under the documented export policy. For a single track or host fallback use SMF0 only when explicit. Verify actual division, tempo/meter maps, common origin, role mapping, note lifecycles, explicit leading silence and expected section boundaries. The source clip length is 15360 ticks at illustrative PPQ; the two-bar selected clip nominal length is 3840, with explicit treatment of pickups/sustain/notes crossing region. A host may normalize metadata, program choices or representation; document actual supported semantics, not a byte-equality assumption across hosts. Import in a real licensed available DAW, assign instruments, play, edit one known selected note/event, export/reimport and compare independently against original plus intentional edit and permitted host normalization. Record OS/DAW version, import settings, timing/track names, unsupported metadata, any unexpected shifts and user effort. If no host available, mark unverified and keep independent file checks separate. Test per-track alignment by planting a leading silence on one role and a shifted file negative control. Standard Save/Export remains available even if optional direct drag is unsupported. No simulated DAW result or proprietary plugin dependency.

##### DEV-26-06 — Style-specific diagnostic and counterexample

The main diagnostic trap for this brief is: universal tonal score rejects intentional dissonance. Design two small hand-authored fixtures, one representing a valid intentional use and one representing the actual error. For example, if repetition/rests or chromaticism is intentional, preserve the valid fixture and make the invalid fixture violate an explicit requested constraint (not subjective taste). If timing/overlap is the issue, use exact event ticks/IDs and independent expected lifecycle. Run the small inspector on both, check correct distinction between hard invalidity, requested constraint mismatch, advisory and not applicable/ambiguous. Point to actual bar/role/event location; no generic red quality score. Where repair is supported, preview the minimal authorized diff; reject if locked/outside region and ensure undo restores exact revision. Record why the control is valid in this musical setting and why the error is not. Run a planted mutation that ignores the specific diagnostic or mistakes metadata for evidence, with independent expected result. The valid case must not be automatically corrected. Treat human reaction as exploratory if observed; do not force a style into a universal tonal model.

##### DEV-26-07 — Strategy promotion and research-to-product decision

Compare the baseline and candidate recipe under this brief with the prespecified local seed panel and actual same-version independent checks. The unit is the brief for comparative inference; seeds are nested repeats, not independent new songs by default. Preserve all attempt statuses, including duplicate variants, refused requests, invalid exports and valid but uninteresting outputs. Record relevant role fit, actual motif/form/density/timing diagnostics, observed DAW usability and any human feedback with participant scope. For this specific context develop density/texture instead of tonal cadence is the musical hypothesis and universal tonal score rejects intentional dissonance is a known possible failure mode. Evaluate which strategy/recipe choices are robust for this role, style and task; mark promoted, experimental, needs improvement or retire candidate based on documented criteria, no fixed number of winners. A technically valid output with no listening evidence can be labeled technical-only; no claim of proven musical quality. If results are inconclusive, prioritize a focused next hypothesis or retain baseline. Use an actual paired before/after artifact and independent diagnostic source; no hidden selection or editing of previous results. Choose a separate curated sample only after review/rights checks; it is not the scientific sample.

##### DEV-26-08 — Boundary and robustness fixture for regression

For deterministic native correctness, use a short hand-checked variant of the same meter/tempo and roles, not a costly full generator run. Put a valid note near tick 11520, one note beginning exactly there, one ending exactly 15360, and a deliberate crossing-note example with specified policy; use actual role/channel assignments and preserve the intended source. Add malformed or unsupported input only in separate negative fixture. Independently calculate expected scope membership using half-open interval semantics plus explicit crossing-event policy, actual note-off pairing, bar index and elapsed timing. If a generated project imports with leading silence, keep absolute origin. Test zero-duration, out-of-range pitch/velocity, invalid channel, malformed SMF length or stale revision as relevant. A valid intentional rest or missing optional role must not fail; malformed input must refuse boundedly without accepting a partial project or making network calls. Record exact expected events and failure statuses, and a planted outside-scope or off-by-one mutant caught by the case. Prefer this minimal native fixture over storing a large recording. Link to R8F11, R8F14, R8F21, R8F24/25 as applicable. Reuse shared fixture setup only if semantics match; preserve separate assertion IDs.

### 9.3 Cross-style and host-boundary cases outside individual recipes

A compact additional synthetic matrix is appropriate because not every product error is style-specific. Include tempo map changes at exact section boundaries, a mixed 4/4→3/4→4/4 timeline (derive cumulative ticks rather than multiplying all bars), pickup/anacrusis, leading silence, very short 1-bar project, long arrangement with cancellation, intentionally overlapping same-pitch notes, sustain crossing selected region, repeated percussion attacks at identical timestamps, unsupported controller/meta/SysEx policy, channel mapping exhaustion, Unicode filenames and safe overwrite/refusal. For each choose one actual representative brief or minimal hand fixture, not a combinatorial explosion. Independently inspect note events and actual host import. No new generator strategy is needed just to exercise a file edge case.


## 10. Continuous musical research program and subsequent publication study

### 10.1 The research laboratory is a method, not another application

The proposed laboratory is a permanent *practice* implemented with the smallest useful extension of the existing native C++ toolchain. Its purpose is to answer a product question, produce actual MIDI, validate the output independently, allow human review, and decide what to change. It does not require a separate product GUI, cloud service, scheduler, training pipeline, new documentation generator, or another experiment language. R8F37 is conditional on approval of I/Q; the approved curated-preset capability already needs a modest repeatable evidence process even if the broader proposal is narrowed. The researcher should not be forced to maintain multiple overlapping data models or manually edit prose to execute a run.

The cycle is: identify a musician problem → record the smallest falsifiable question → choose a baseline and candidate → produce complete MIDI artifacts on a versioned development set → independently validate technical correctness → compare appropriate musical diagnostics → listen and/or perform a real producer task where feasible → diagnose → make a separately specified change → run regression → decide promote, keep experimental, revise or retire. Each cycle has a stop rule: do not endlessly polish an unimportant strategy, or optimize a metric whose relation to the real task is weak. The loop ends for a given release when its product acceptance is satisfied or scope is narrowed with documented limitations. It continues on later releases with new questions.

Suggested native execution classes (names illustrative, adapt to existing CLI rather than invent commands):

| Class | Typical trigger | Data allowed | Execution and evidence | Decision |
|---|---|---|---|---|
| Correctness | A relevant code change | Small synthetic/native fixtures | Exact independent assertions, unit/component, mutation as relevant, no transport | Block incorrect change |
| Musical regression | An accepted generator, recipe, arrangement or diagnostic change | Versioned development briefs only | Paired complete MIDI, per-task independent diagnostics, actual preview if available | Identify regression/benefit and relevant quality gap |
| Exploratory | RC1 follow-up hypothesis or proposed engine improvement | Development briefs and specifically authorized references | Focused comparison, declared protocol, all attempts, exploratory owner/volunteer feedback | Retain baseline, revise, promote provisionally, or design formal study |
| Prospective | New qualified release and explicit study approval | Fresh protected set and declared sampling frame | Predeclared estimand, design, budget, independent methods review, frozen-by-version inputs for that study, complete analysis | Bounded published claim only after separate review |
| Release qualification | Final candidate | Native fixtures, development corpus, authorized DAW tasks | Exact candidate full gate, real DAW matrix, actual usable starter MIDI and limits | Owner accepts, narrows, or blocks release |

A passing correctness case is an engineering fact about an implementation and fixture, not independent proof of musical quality. A development regression dataset is allowed to evolve; never claim improvements on it are unbiased evidence of generalization. A formal evaluation set is controlled by research and cannot be used for tuning. The old holdout remains sealed. Versioned input and method records preserve reproducibility without perpetuating a directory freeze. If a future study requires a temporary execution restriction, bind it only to that study's approved data/version/authorization; the rest of the product and documentation remain free to evolve in isolated branches.

### 10.2 Common records and operational contracts

Use a versioned, simple structured representation, reusing existing schemas where appropriate. The names below are design vocabulary, not code that already exists. Each field should exist only if consumed by an actual tool, required for reproduction or needed for scientific interpretation. Prefer ordinary structs, typed IDs and explicit errors. No free-text field should determine an executable rule. Human-readable notes explain a decision but are not parsed for control flow.

| Record | Minimum useful fields | Important invariants |
|---|---|---|
| DevelopmentBrief | stable ID/version, intended use, source/rights, role/meter/tempo and beat unit, length/form, optional harmony/motif, explicit constraints vs suggestions, editable scope/locks, actual source digest | No hidden holdout reference; source events and allowed scope versioned; defaults explicit |
| Recipe | stable ID/version, roles/strategies and versions, parameter bounds, section/phrase behavior, fallback, compatibility, use case and evidence level | No hidden change of saved projects; experimental vs promoted explicit; no universal quality score |
| StudyDefinition | study ID/version/class, research question, units, conditions, inputs, method and metric versions, planned sample, analysis, exclusions and budget | Approved mode cannot run without explicit authorization; dev/mock/replay cannot send paid transport |
| RunPlan | study version, brief/condition/seed/revision, execution mode, provider/model/settings, planned limits and expected artifacts, pinned runtime fields where applicable | All conditions and seeds known before execution; no infer-mode-from-path; unknown schema rejected |
| Attempt | unique attempt ID, parent/retry relationship, unit and condition, start/end/status, software/build/toolchain, provider provenance, known/uncertain charge, error/deviation | Retry not independent N; no hidden substitution; actual status retained; no secret in logs |
| Artifact | attempt ID, media kind, safe locator, byte size, SHA-256, optional canonical note digest, format/track/timebase, access/rights and missingness | No phantom file accepted; write and verify atomically; raw MIDI and output in existing authorized private/ignored locations |
| Evaluation | attempt/unit/condition, independent method version, observed values and units, denominator/applicability, hard pass vs advisory vs not evaluated, uncertainty and reference | Actual note/event computation, not metadata; failure stays in denominator; no aesthetic inference from one diagnostic |
| HumanReview | anonymized participant/session ID, consent and role scope, blinded item IDs/order, fixed render policy, response including ties/neither, actual task/time/observations | Never synthetic human result; avoid personal details, private key separate; one listener is one listener |
| PromotionDecision | recipe/strategy version and use case, relevant evidence refs, known limitations, approved state, reviewer/date and rationale | No promotion solely by score or count; no unsupported generalization; demotion/revert supported |

Recommended attempt status semantics: planned (not dispatched), refused/not_run (precondition or budget failure, reason), running (actual started), completed_valid (all hard output checks for declared task), completed_invalid (output exists but fails), failed (execution or generation failure), cancelled, skipped (predeclared reason or approved deviation), uncertain_charge (provider may have billed; financial state separate from output), not_estimable (analysis outcome, not a successful generation). Reuse current names if they already have well-defined equivalent semantics; do not proliferate new enums just for wording. A completed_valid status never means good music. Model output parsed/accepted, native generation, MIDI validation, DAW import and human review are separate steps; record which were actually done.

Canonical artifacts: actual MIDI, versioned plan or workspace snapshot where needed, independently derived event/timeline report, per-attempt outcome and structured evaluation. Optional audio audition uses legally usable consistent instruments and rendering settings, and must be explicitly identified as rendering of the MIDI. No generic audio samples substituted for actual results. For failure, write explicit reason and missing-artifact record rather than an empty .mid pretending success. For historical research, keep real outputs gitignored with SHA-256 index and existing private MidiGenesis-out location; no new archival system, no public access or disclosure inferred. Curated samples may be copied to appropriate non-doc product resources only after rights and authorization, with clear selection labels; they are not the all-attempt research dataset. If a source cannot be legally shared, disclose reproducibility limits rather than publish restricted material. Ensure all records containing paths, prompts or errors are sanitized for their intended visibility. Do not log provider credentials, raw secrets or unnecessary personal data. Maintain plain Markdown only for human explanation.

Implementation flow: validate typed input → check mode, authorization, budget and version → reserve worst-case permitted cost only for authorized real call → create attempt and safe output location → execute native functions with cancellation and named error propagation → independently validate output → write artifacts atomically and verify digest → close attempt with actual status/cost → evaluate independent measures → optionally form blind packet → record research decision. On failure, preserve earlier accepted workspace and partial attempt record; no automatic uncertain-charge retry. Separate independent oracle invocations and actual CLI tests where independence/real boundary matters. Reuse existing mg_evidence, studio, mg_ledger and native analysis rather than porting old step emulation wholesale. Validate sample schema and failure semantics in R8F29–32 and R8F39.

### 10.3 Candidate research questions and decision table

These are proposed questions selected for direct product value. They are not authorized experiments, existing results, or claims of novelty. The research lead must select only a small number based on RC1 evidence, feasibility, actual gaps and appropriate baseline. Use native local generation for most mechanism exploration. The future paid budget is not a mandate to test every question.

| Q | Musician problem / hypothesis | Comparison | Technical or musical diagnostic | Real human task / decision |
|---|---|---|---|---|
| Q01 | Scoped editing destroys favorite material | Current whole-song vs scoped regeneration | Exact protected-event change count, allowed region coverage, valid export | Keep favorite hook while replacing selected phrase; if invariant fails block |
| Q02 | Basic replacement creates awkward joins | Basic lock-and-replace vs context-aware with same scope/locks | Independent boundary requirement fit, actual notes, rhythm and harmonic transition | Which complete context would listener keep? Improve context only with evidence |
| Q03 | Extending a loop sounds like repetition without form | Repeat-only/current arrangement vs role-aware arrangement | Real section map, requested motif relations, role changes and transitions | Listen to full song or predeclared comparable excerpts; select useful arrangement |
| Q04 | Independent tracks crowd one another | Independent role generation vs coordinated roles | Register overlap, onsets, intentional rests and role-specific constraints | Can producer keep the parts after instrument assignment? |
| Q05 | Groove sounds mechanical | Straight vs bounded phrase-aware variation | Actual offset/duration/accents, locked events, no hanging notes | Matched audition of rhythmic feel, editability; preserve straight fallback |
| Q06 | Random alternatives are redundant | Same baseline seeds vs structured variations | Canonical event duplicates, per-task diversity conditioned on constraint satisfaction | Compare a few meaningful choices; record neither/ties |
| Q07 | Generated harmony conflicts with imported source | Default vs context-aware accompaniment from actual imported notes | Independent chord-span/role fit and exact original source | Build around owned motif/chords; compare editing effort |
| Q08 | Inspector overcorrects creative intent | Broad tonal/metric warning vs small style-conditioned rules | False positive/negative on hand valid/error fixtures | Does actionable location help without forcing edits? |
| Q09 | User must do too much before DAW import | Existing export workflow vs aligned named SMF1 pack | Actual host import, note/time/role fidelity, required manual fixes | Observed task completion/time; standard fallback retained |
| Q10 | Offline output is less useful than optional planning | Existing offline vs local Qwen vs paid planner only if feasible | Same brief, comparable resource/cost/time, constraint fit and valid MIDI | Blind preference and user effort; report provider version, not universal ranking |
| Q11 | Broad strategy catalog hides good starting points | Existing generic defaults vs curated role-specific recipes | Success by role/style/task and actual output integrity | Find first useful candidate; explicit experimental access retained |
| Q12 | Current metrics reward metadata not notes | Product metric vs independent note-based measure | Planted wrong notes/correct labels, oracle agreement and counterexamples | Do not promote misleading metric; narrow claim |
| Q13 | Long form loses theme continuity | Current extension vs explicit motif transformations | Source note/interval/rhythm relation and section timing | Full song keep/edit preference, inspect return and variation |
| Q14 | "More energy" is ambiguous | Existing parameter knobs vs explicit role-specific density/dynamics change | Actual authorized event differences and control fidelity | Can musician predict changes and undo? |
| Q15 | Expensive search improves score but not usefulness | Simple deterministic candidate vs existing evolutionary refinement | Hard constraints, diverse candidates, wall time/cost and independent metrics | Retain simplest if no observed utility gain |
| Q16 | New generator refactor degrades musical output | Previous qualified version vs candidate on fixed dev set | Exact unchanged behavior or explicit versioned change, musical regression | Paired audition and diagnosis; no tuning on withheld |

A question qualifies for formal study only if (a) it is not fully guaranteed by a hard invariant, (b) a credible counterfactual is available, (c) outcome definition independently measures something meaningful, (d) failure/null results would actually change a decision, (e) actual sampling/cost/reproduction is feasible, and (f) claims can be bounded to the design. Q01 remains the owner-approved primary design direction. Q02 is the proposed improvement M, not an authorized replacement. Other questions are development/research backlog ideas, not mandatory new paid experiments.

### 10.4 Proposed subsequent study: focused, fair, technically primary

**Approved anchor F.** The PM-approved plan says scoped regeneration vs whole-song regeneration, exact preservation of locked/user material and defined edits needed to reach an acceptable DAW export, paired on fresh briefs and seeds where appropriate. Human evaluation is owner/volunteers only, exploratory if underpowered. Preserve this as the controlling approved direction until owner approves any change. The approved technical primary can be separated into a hard scope-preservation engineering gate and a prespecified measured edit-distance endpoint. Do not silently call subjective human time a technical measure.

**Proposed refinement M.** Unrestricted regeneration is a useful negative/control contrast for lock preservation, but by itself may be trivial: scoped regeneration is supposed to prohibit edits outside scope. If the study aims to make a scientifically interesting contribution, compare scoped methods that share identical lock guarantees. A basic lock-and-replace algorithm receives the target region and constraints but no adjacent phrase information beyond what is necessary to execute the same brief. The context-aware candidate additionally uses allowed adjacent musical context to generate continuity. Both are forced to preserve exactly the same protected events, use the same actual generator family where possible, permitted region and output handling. A contrast between these two asks whether contextual planning improves boundary/requirement fidelity or reduces required repair without changing user material. It is not automatically evidence of musical enjoyment. Consider optional AI planner only as a separate condition if it adds an informative contrast and adequate resources remain. Whole-song remains a technical control, not necessarily a fair musical preference comparator under a scope-preserving task. Research and owner approve whether the nontrivial endpoint becomes primary or secondary, and whether to use fewer conditions.

| Proposed arm | Allowed edit region | Context | Purpose and limitation |
|---|---|---|---|
| A: whole-song regeneration | Full song under its documented ordinary contract | Existing baseline | Technical negative/control contrast; if it is allowed to overwrite locked material it cannot be treated as equally satisfying the musician's task |
| B: basic lock-and-replace | Same selected region and protected-event policy as C | Minimal baseline context, explicit brief and necessary constraints | Fairer algorithmic comparator for localized generation |
| C: context-aware native | Same region and protections as B | Declared neighboring phrase/harmony/rhythm/motif context | Tests proposed mechanism, not a presupposed win |
| D: optional contextual planner | Same region and protections | Same permitted context plus explicitly chosen local/remote planning | Optional only after method/cost review; provider/version and actual charges recorded |

B and C need not both be newly implemented if actual current software already provides comparable modes; audit and use existing methods. Do not deliberately cripple baseline or give candidate extra resources or target information. If candidate requires additional computation, measure it; use a matched budget/time policy or clearly define resource difference and estimand. The baseline must be a plausible simplest useful method, not a fake intentionally bad generator. All arms share actual input brief/source, locked-event definition, permitted scope, tempo/meter, output validation, rendering and failure accounting. Pair seeds only where RNG/parameter semantics make comparison meaningful; otherwise document independent randomization. Prespecify any repair policy and distinguish human editing from automatic postprocessing. An identical or empty replacement may preserve locks but fail the intended change; count it as its own declared failure/outcome. Do not select the most attractive result from an arm unless the user-selection process itself is the randomized studied intervention and all candidates are included.

Possible predeclared technical endpoints (research selects one primary and a small secondary set, before outputs):

- Hard lock violation indicator and count: independently compare the canonical protected event identity/multiset and required maps between source and accepted candidate under declared crossing-note and host normalization policy. One wrong tick/pitch/velocity/duration/control/track or deleted/inserted protected event is a violation. A candidate that refuses rather than corrupting the accepted project is a correct refusal but not necessarily a successful generation.
- Success of requested scoped edit: independent verifier checks that a requested meaningful change occurred in allowed region and all declared hard constraints/valid export pass. Define "acceptable technical export" solely from protocol requirements, not post-hoc listener taste. Report all attempts and failures as primary denominator. Consider a paired success-rate difference with exact paired inference and confidence interval; if used as secondary, do not quietly upgrade after seeing results.
- Independently measured boundary requirement satisfaction: define concrete task-specific harmonic, rhythmic, or phrase relation at entry/exit before generation. For example, an explicit target pickup accent or selected cadence is checkable; a vague "sounds seamless" is not a technical outcome. Use hand positives/negatives and appropriate not-applicable cases. Do not optimize diagnostic weights after outcomes. Avoid a composite unless its interpretation and independent validation are justified.
- Algorithmic required repair distance: define the reference/constraint target and event edit operations with units, tie policy, matching and treatment of failed outputs before runs. Avoid equating minimum distance from a chosen reference to human preference or actual editing effort. If more than one musically valid target exists, distance to a single reference may penalize legitimate alternatives; use explicit constraint violations/repair operations where possible. If no valid independent reference or repair definition exists, don't call this a primary metric.
- Resource and reproducibility measures: generation/repair latency, actual token/monetary cost, repeatability within declared version, export integrity, failure/refusal status. These are secondary descriptive or prespecified inferential outcomes, not musical quality.

Human endpoints: blinded keep/edit preference between matched candidate contexts, boundary continuity and interest as separate ordinal/qualitative questions; a real producer edit/export task if feasible, recording actual operations, time and whether they would retain material. Owner n=1 and consenting volunteers only; no participant payments. A listener who rates multiple pieces is not multiple independent participants. Record tie/neither, skipped item, task failure, playback/instrument settings and qualitative issue location. Do not present volunteer feedback as representative population without justified sampling. Do not claim peer review simply because Claude/ChatGPT critiqued a document.

### 10.5 Protocol, sampling and statistical reasoning

The following checklist is the proposed protocol skeleton, not a registered protocol. Fill it with actual choices after RC1 and release qualification; independent methods reviewer signs off before generation of formal evaluation outcomes. A subsequent change is a dated amendment, with post-outcome changes clearly exploratory and original analysis preserved through ordinary Git history. No private holdout access by developers. The earlier RC1 internal report is cited only for design rationale, never combined with fresh observations as confirmatory evidence.

1. State product task, research question, intervention/control, scope of inference, hypothesis and falsifier. Explicitly identify whether the contrast tests lock correctness, a contextual mechanism, or optional AI planning. Do not claim technical correctness automatically means listener preference.
2. State target sampling frame (e.g., authorized synthetic/editable user-style briefs representing defined workflows), inclusion/exclusion, styles/roles/meters, source rights, and what target population is *not* represented. Use no old sealed holdout. Research independently generates a fresh protected set before tuning and records overlap audit against RC1/development prompts and derivations.
3. Define experimental unit as brief (unless a different justified unit is prospectively approved). Candidate variants, seeds, tracks, bars, audio renders, retries and repeated votes are nested observations, not independent N. Prespecify pairing by brief and seed where meaningful, blocking by style/task and ordering; randomize within block and record seed/key. Prevent leakage between arms or researchers and tuning. Keep generated filenames neutral during listening.
4. Define primary outcome, exact independent method/version and units; one main contrast and a small secondary set. Decide estimand across all assigned attempts, handling failure, refusal, invalid export, missing reference, ties and unavailable cases. Predeclare success requirement, thresholds and whether inference is conditional on valid candidates; conditional comparisons cannot obscure differences in failure rates. No post-hoc dropping difficult styles.
5. Define baseline implementation/version, fair budget/time and same allowed region, treatment of model and generator randomness, no hidden tuning, no extra candidate selection. Define actual export/host normalization and independent validation. Research reviews that metrics do not reward copied plan metadata or favor one arm by construction.
6. Plan sample size or precision from conservative plausible effect and variance assumptions, using RC1 estimates only as exploratory inputs and sensitivity ranges. Account for brief-level clustering, pairing, multiple comparisons and expected failures. A cost-constrained pilot is legitimate; a small sample does not authorize a strong inferential claim. State stopping rule (fixed planned N/approved cap or explicit valid sequential design), not stop when p-value looks good.
7. Select prespecified analysis. For paired binary outcome, report both success proportions and discordant pair counts, paired difference and interval, and an appropriate exact McNemar/sign-like test where assumptions hold. For paired ordinal/continuous diagnostic, summarize per-brief differences, median/mean and interval, with paired permutation/sign/Wilcoxon as justified by assumptions and ties; don't use Wilcoxon as a generic test of means. Use cluster-aware interval/resampling for nested repeats. If meaningful, report effect size and practical threshold, not just p-values. Multiple planned secondary tests use prespecified family/correction (e.g., Holm for familywise error); exploratory diagnostics labeled separately. Do not mechanically inherit the old 17-primary Holm family; prospectively define a new one.
8. Define adverse and negative controls: planted outside-scope note, metadata-only correct label with actual wrong note, wrong tick/bar mapping, mismatched recorded call, duplicate seed/output, invalid/empty candidate and intentional silence/chromaticism positive. Independent reviewer validates expected outcomes. No product code used as sole oracle.
9. Predeclare numerical reproducibility and environment policy (see R1–R7), exact release SHA, build recipe, platform/runtime, provider/model revision/settings, input/metric versions and independent replication. Repeatability within same build/seed is distinct from cross-version behavior and real provider stochasticity. Record unknown model revision explicitly; replay of a recorded plan does not prove an independent model call reproduces it.
10. Document human evaluation consent, participant scope, anonymity, listening instructions, fixed rendering and loudness/tempo policy, key custody, withdrawal and missingness. No paid participants; verify any institutional/venue ethics requirements before recruiting or public claims. Owner listens without access to label key; independent non-listener prepares packet or small native randomization tool holds key separately. Avoid collecting unnecessary personal data.
11. Document $400 hard paid-call cap, local Qwen compute excluded but recorded, all pilots/retries and uncertain charges included in cap reservation policy, actual provider constraints and worst-case next-call cost. Obtain separate owner cost/activation approval. No automatic calls from a protocol draft.
12. Document data/artifact release scope, rights and privacy, actual reproducibility package and limitations, independent statistical/methods reviewer, and final owner approval for publication. No invented DOI/citation, sample, review or result.

Illustrative arithmetic for review (not empirical observations): if 30 fresh briefs each have two arms and three seeds, there are 180 planned generation attempts but only 30 paired brief-level units, not 180 independent songs. If one candidate fails on two seeds of a brief, retain those failures in declared success aggregation rather than replace them. If a brief's paired valid diagnostics are missing for one arm, report that missingness; analyze the prespecified all-assigned success endpoint and any clearly conditional diagnostic separately. If only 30 independent briefs and zero observed violations, a rough one-sided rule-of-three upper bound is around 3/30 = 10% under independent Bernoulli assumptions; it is not proof of a zero population violation rate. Exact intervals and actual assumptions should be used in analysis. Deterministic fixture coverage provides a different type of correctness evidence. For illustrative continuous paired endpoint, normal-approximation planning N ≈ ((z_(1-alpha/2)+z_(1-beta))*sigma_d/delta)^2; e.g., alpha .05, power .8, standardized paired effect .5 gives about 32 independent paired units before failures or design complications. This is not a required N, exact Wilcoxon power or a promise of statistical adequacy; use justified paired/cluster simulation and sensitivity with actual data. If budget/time supports only an exploratory pilot, state that.

Example decision record (hypothetical values deliberately absent): protocol version; exact release SHA; brief-level unit count planned/attempted/analyzable; by-arm attempted/completed valid/refused/invalid/failed; paired discordant counts; prespecified effect estimate and interval; secondary diagnostics and multiplicity; deviations; actual monetary cost; human participant count and response distribution including ties; source and artifact references; independent replication; claim level and limitation. Do not prefill a favorable effect, p-value, confidence interval or listening rating.

### 10.6 Budget design: buy information, not volume

Obtain actual RC1 cost distribution from authorized records after closeout. For each proposed paid condition, estimate request count, input/output token cap, repair and retry policy, provider pricing/version as verified at execution, worst-case call charge, known current spend and uncertain outstanding charge. Treat every actual paid request in pilot or analysis generation as part of the $400 cap; local Qwen is outside the monetary cap per OD-R8-8, but record machine time, compute and any limits. No paid participants or unauthorized licensing/DAW purchases. Determine allocation only after research selects the primary comparison and feasible design. Prefer deterministic native and replay/local generation for file correctness, scope invariants, negative controls, metric validation, independent oracles, arrangement mechanism development and most ablations. Paid optional planner is useful only where the hypothesis genuinely requires that capability.

A safe budgeting calculation: remaining authorized balance = cap minus known actual charges minus reserved worst-case in-flight/uncertain liability. Before a new request, reserve its worst-case permitted charge including any request already committed; refuse if greater than remaining balance. Record actual charge when known, release unused reservation only when confirmed, preserve uncertain status and no automatic retry. Exact rounding and concurrent reservation semantics defined in code; use integer minor units or a documented exact monetary representation, not floating comparison error. A planning estimate is never a provider billing confirmation. If a lower-than-expected completion rate consumes budget, stop according to cap and report missingness; never increase cap automatically. If a cheaper local/recorded arm is substituted, it is a different condition and must be preapproved, not silent.

Candidate planning alternatives: (1) all-native B vs C focused technical study, optional paid planner pilot if resources available; strongest feasibility and low cost but no paid AI comparative claim; (2) native B/C plus small local Qwen comparison, computational cost measured and scope explicit; (3) prospectively powered paid planner contrast against native/local matched budget only if actual cost supports it; greater relevance to AI assistance but smaller sample and version/reproduction concerns; (4) broad multiple genre/provider/strategy comparison under $400, likely too diffuse unless narrowed by RC1; reject large factorial by default. Owner/volunteer listening can be conducted on the same appropriately selected paired outputs without participant payment, but time/consent constraints still matter. Research should recommend the strongest feasible design rather than exhaust the budget. No fixed $240/$80/$40/$40 allocation inherited; those old illustrative amounts are superseded as a recommendation, not an authorized expenditure.

### 10.7 Listening and actual producer-task evaluation

A musical evaluation is not an LLM reviewing MIDI metadata. For each authorized listening packet, use actual generated MIDI and a fixed documented legal rendering context. Choose roles/instruments consistently across conditions so instrument/timbre choices do not confound symbolic composition. Normalize loudness only by a declared policy that does not erase intended dynamic differences; keep tempo, playback segment and context fixed unless the task explicitly tests those attributes. For scoped replacement, include enough preceding and following material to judge the join, not an isolated region only. For full arrangement, use whole piece or predeclared comparable excerpts and disclose limitations. Do not select the best snippet after hearing outputs. Randomize file labels and order with a reproducible independent key held outside the listening folder; no source metadata or filenames revealing arm. Research custodian records mapping; owner/listener not also arm labeler. Allow ties, neither and not evaluated, with optional qualitative issue location. Avoid using a human-authored reference as an unfair ground truth for preference; a licensed reference can calibrate instructions if predeclared. No named artist imitation or unlicensed music.

A short listening rubric (not a composite score): which candidate would you keep/edit for this brief (A/B/tie/neither); how coherent is the selected transition or phrase; does rhythm/interaction feel purposeful; is the idea interesting enough to develop; what specific bar/role is problematic; would you need major editing or minor editing, and why. Define response labels and instructions before study. Do not force every task to use all dimensions; fatigue, playback environment and expertise matter. Record actual response, not an assumed answer. Repeated ratings by one owner across briefs can inform that owner's preference and development priorities; they are not independent people and cannot establish general audience preference. Volunteers only with consent and appropriate handling; no claims of human evaluation if no real participants or no actual listening. If no credible evaluation, qualify the software by technical correctness and owner development review where available, not musical superiority.

Producer tasks differ from listening: (T1) first offline idea to actual MIDI/DAW import, (T2) import an owned hook, protect it, develop another role, audition and keep/reject alternatives, (T3) expand short loop into a form, edit a transition and export, (T4) diagnose a real problem, preview repair, undo, (T5) load a promoted recipe and adapt it with plain-language controls, (T6) export whole song/per-track files and reimport after known DAW edit. Record actual completion, assistance, time to first audition and first acceptable import, user-initiated operations, unintended corrections, retained material, chosen candidate or neither, recovery and observed frustration/enjoyment. Distinguish generation CPU time from human decision and DAW task time; do not substitute note edit distance for actual human work. Counterbalance comparison order when feasible; same task/brief and reasonable learning/fatigue control. A technical task script checks software behavior, not real human usability. No imposed CSI or novice-success quota; report actual scope and outcomes, use relevant established instruments only if justified and approved. No silent telemetry. Product qualification can use actual owner/operator task as a limited test; research claims must state scope.

### 10.8 Prior art and evidence-to-feature discipline

Public source entry points checked for this review at landing-page/abstract level (not a full systematic literature review): [Lerch et al., Survey on the Evaluation of Generative Models in Music](https://doi.org/10.1145/3769106), [Louie et al., Novice-AI Music Co-Creation via AI-Steering Tools](https://doi.org/10.1145/3313831.3376739), [Evaluating Human-AI Interaction via Usability, User Experience and Acceptance Measures for MMM-C](https://doi.org/10.24963/ijcai.2023/640), [Deep learning's shallow gains: a comparative evaluation of algorithms for automatic music generation](https://doi.org/10.1007/s10994-023-06309-w), [An Empirical Study on How People Perceive AI-generated Music](https://doi.org/10.1145/3511808.3557235), [Recent advances in music generation: methods, evaluation, and challenges](https://doi.org/10.1007/s10462-026-11582-x). These motivate multidimensional evaluation, fair baseline selection and human-centered testing; none validates MidiGenesis, establishes novelty or mandates a metric. Research reads actual methods and limitations, verifies author/date/license and compares closest symbolic generators/co-creative tools before claiming contribution. Do not quote or paraphrase more than needed. No full external PDF review was performed here.

For each promoted capability, maintain a compact evidence record in existing authoritative structured data/ledger: capability/recipe/version; musician task and hypothesis; baseline; method and independent checker; actual artifact/result reference; scope and uncertainty; counterexamples/limitations; evidence level (theory-motivated, technically verified, exploratory, human-evaluated within scope, independently reproduced, prospectively confirmed, contradicted/not evaluated as applicable); product decision and next question. Do not use one undifferentiated "research-backed" flag. A technique supported in literature but not tested here is theory-motivated. A passing implementation is technically verified for tested cases. A positive exploratory preference is labeled exploratory, not independently confirmed. A preregistered result with appropriate independent reproduction can support a bounded claim, not universal quality. A contradicted or null result may still support a simpler default or feature retirement. Every marketing/help statement uses appropriate evidence level. User documentation explains controls and limitations without requiring the paper; research document explains methods and evidence, not a sales pitch.

### 10.9 Publication study gates P01–P12

| Gate | Deliverable | Pass condition | Hold/block conditions |
|---|---|---|---|
| P01 | RC1 design-rationale and candidate register | Actual closeout, questions selected on relevance and falsifiability, rejected designs documented | No result cherry-picking, no old holdout |
| P02 | Literature and closest alternatives | Verified primary methods and bounded novelty/claims | Unsupported source or copied marketing claim |
| P03 | Independent outcomes and fair baselines | Nontrivial technical contrast if M approved, hard scope invariant separately, controls | Product metric self-reference or unfair baseline |
| P04 | Cost/precision plan | Actual RC1 cost assumptions, independent units/paired design, hard $400 cap, failure allowance | Insufficient resources without narrowed claims |
| P05 | Fresh withheld evaluation set | Custodian, rights, overlap audit and sealed inputs before tuning | Developer access/outcome leakage |
| P06 | Prospective protocol | Timestamp before outputs, primary/secondary methods and analysis/failure rules | Ambiguity, retrospective outcome choice |
| P07 | Release qualification | Exact qualified code/build, native no-send rehearsal, versioned artifacts | Stale or unqualified candidate |
| P08 | Independent methods and owner approval | Review of design, ethics where applicable, budget and live activation | Review-only plan is not spend authorization |
| P09 | Execute | All assigned attempts, actual MIDI/status/cost/version/changes, no hidden retry | Cap or environment mismatch; stop and record |
| P10 | Analyze/reproduce | Prespecified outcomes with effects/intervals, independent verification and limitations | Missingness, deviation or mismatch disclosed not hidden |
| P11 | Second manuscript and evidence package | Bounded new-study claims, RC1 internal only as rationale, traceable authorized artifacts | No broad quality claim from technical results |
| P12 | Independent critical review and submission decision | Actual reviewer scope, owner publication approval, documentation cap maintained | No automatic submission or simulated peer review claim |

The research workstream after Round 8 is deliberately distinct from the last engineering documentation phase. If study finds a product defect, record it, version the fix under normal process and requalify; do not silently patch the study build or retroactively substitute results. Continuous future development is not a perpetual freeze.

## 11. Product qualification, performance and delivery

### 11.1 Release checklist and decision semantics

| Dimension | Required evidence at exact candidate | Blocking condition / allowed limitation |
|---|---|---|
| MIDI correctness | Independent format/event tests, actual full and per-track export, hand goldens, malformed input and mutation cases | Unexplained lost/stuck notes, desync or invalid accepted file blocks declared workflow |
| Scoped safety | Exact protected-event checks, crossing policy, stale proposal and undo/fault tests | One critical unauthorized edit or lost revision blocks release of scoped capability |
| Musical intent | Actual-note constraints and style-conditioned diagnostics, counterexamples | False hard constraint or unsupported style not disclosed blocks relevant claim |
| Arrangement | Actual short and full pieces, form/role/transition checks, clear declared limits | Missing requested structure/required role or unsupported generator behavior not disclosed |
| Creative workflow | Real first-song/import/lock/variation/arrange/export tasks where available | Critical inaccessible control or unavoidable account/network for offline core |
| DAW interoperability | Actual licensed available host/version import/edit/export/reimport, independent event comparison and limitations | No claim for untested host; critical data loss blocks that support statement |
| Musical evidence | Real audition/owner or volunteer feedback if done, all-attempt evidence and representative paired MIDI | No generic assertion of good music without real evidence; narrow claim if under-evaluated |
| Curated examples | Actual playable rights-reviewed MIDI, seed/recipe/version, supported import instructions, separate selection record | Private/unlicensed content or invalid files blocked |
| Code readability | Independent human-readable walkthrough of changed paths, all regex classified and bounded where needed | Hidden complexity/security problem or unclear critical error path requires review |
| Native tooling | No active Python outside two narrow exceptions; no docs in normal native paths; independent study modes | Planted Python/prose dependency or real send in no-send mode blocks |
| Tests/build | Exact full gate, actual platform runs and critical assertions/coverage/mutation mapping | No skipped/targeted/retry-as-pass or unresolved critical failure |
| Performance | Same-host baseline and candidate timing, actual target and misses | No requirement to falsify timing by dropping tests; owner review tradeoffs |
| Scientific verification | R1–R7 separate oracles, old parity before retirement, intentional method differences | Oracle coupling or unresolved critical mismatch blocks retirement |
| Security/reliability | Consent/cap, privacy, sanitizer/fault/atomicity/path/recovery checks | Critical security/integrity unresolved blocks |
| Documentation | Final Markdown library, unified <=39, no active specs on merge candidate, reachable historical citations, task-tested instructions | Count or hidden doc/read dependency fails; phase 7 after stabilization |
| Release authority | Latest main reconciliation, actual exact candidate evidence, independent reviews, owner approval | Do not merge main or publish merely because this plan is approved |

### 11.2 Continuous version comparison and release notes

The smallest useful release-note evidence record is the exact version plus a small number of paired development artifacts for changed music behavior, the actual defect fixed, independent hard checks and relevant diagnostics, any actual human review, compatibility and limitations. Do not create a new prose file per release; use canonical existing release/ledger mechanism and concise user-facing change notes. A changed recipe that improves a specific use case but worsens another may be offered as an explicit option, not universal replacement. A new default requires demonstrated benefit and no critical regression on representative declared scope. Preserve stable strategy and recipe IDs and version migration. A user can choose earlier deterministic behavior where supported; avoid promising indefinite backward bit-identical reproduction across versions. Keep old results traceable through ordinary Git and existing output references. Requalify affected workflows when new code changes after final documentation or publication version pin.

### 11.3 Final document content and budget

A practical proposed set (plain Markdown, no renderer; exact names decided after migration): README, user guide, composer/recipes handbook, technical reference, architecture/engineering handbook, CLAUDE.md, constitution, contribution/role and governance instructions merged where coherent, assertion outline, research manuscript(s) within cap with internal RC1 privacy, LICENSE and third-party notices. Aim about 8–12 main topic docs and roughly 12–14 total including root/legal/governance, not a requirement to fill a quota. Count the conservative union of all tracked files under docs and active documentation elsewhere, including specs on merge candidate, paper and outline. Approved .specify/.claude tool config exception only for actual config/skills/templates. Do not relocate thousands of docs into test resources or generated prose. No Sphinx, MyST, Sphinx-Needs, extra historical archive, or HTML/PDF publishing work. Prior eleven volumes are content topics, not file-count requirements. Main has no specs/ after safe ledger/reader transition. The temporary large plan is not a permanent extra volume; absorb useful policy, task examples and references or prune it after approval, history in ordinary Git. Keep native product execution independent from prose, and optional editorial count/link/historical source audits distinct.

Suggested information architecture: first page quickly shows how to install, compose offline and export a MIDI; user guide follows Compose–Listen–Explore–Shape–Export with actual verified examples and failure recovery; composer handbook explains selected recipes, meter/tempo, motif, role interaction, groove and constraints with illustrative MIDI and limitations; technical reference lists actual MGL/CLI/MCP/schema and interoperability details without invented commands; engineering handbook explains dependency layout, build/test/gate, new feature lifecycle, history citations, research boundary and maintenance; governance/agent roles single canonical authority, no scattered one-shots; assertion outline and manuscript reflect real evidence and publication status. Legal notices intact. Optional generated reference tables only from authoritative machine-readable fields, not required inputs. Editorial reviewer tests examples and links on actual candidate, checks privacy and all old useful content dispositions. If historical internal paper lives in prior private Git commit, retain appropriate authorized source reference; do not republish internal text. Future paper replaces/merges appropriate content while remaining within cap.

### 11.4 Handoff and reset protocol for agents

Each feature handback records actual MG ID, contract R8F mapping, owner authority and proposal status, exact base and candidate SHA, reachable spec commit/path, allowed paths and diff, predecessor state, actual commands and per-case expected/observed results, independent reviewer and mutation/coverage mapping, artifacts/rights/access and musical scope where applicable, performance and security, intentional changes, unresolved blockers and rollback. Keep it in existing ledger/evidence, not a new active Markdown report per feature. PM reviews before next allocation; no assistant or agent marks pass from planned acceptance text. If worktree has unexpected dirty changes, stop and reconcile one-writer rule. If plan conflicts with newer owner instruction, record precise conflict and obtain current approval; do not guess. If provider budget uncertain, refuse real dispatch. If withheld/old holdout is in scope accidentally, stop without inspecting. If main advances, reconcile ordinary ancestry only in authorized isolated branch; no force push or main push. On context reset, reload live refs, ledger, authority, feature contract and actual evidence; do not trust conversation summary as executable state.

## 12. Traceability from prior approved and proposed inventories

This section is a **disposition crosswalk, not another active backlog**. The precise old text, estimates, historical prerequisites and acceptance details remain in [Claude's reviewed plan 66aa81250b51](https://github.com/Coastrnaut/MidiGenesis/blob/66aa81250b511aa7d9ed889a0a2d43ee17fa00cc/docs/lab/engineering/rounds/round8/round8-master-plan.md). The crosswalk preserves every old planning ID and relevant intent, while superseded path freezes, archival schemes, Sphinx requirements, quotas and run counts are not carried forward as active instructions. PM validates each disposition against real implementation before allocation. A mapping is not a pass. Rows mapped to a conditional I–R proposal require approval; if not approved use the simpler approved contract and explicit deferred disposition. Old W16 named historical Git reference meets the original allowed named-commit option, no new archive. Old exact hashes remain historical evidence, not immutable active docs. All numerical time estimates from prior inventories are retired planning estimates, remeasure.

### 12.1 Original 35 approvals — disposition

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

### 12.2 Original expanded 61 A–G packages — consolidation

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

### 12.3 Native migration inventory R8-01–55 — preserved technical scope, revised dispositions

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

### 12.4 Current 17 post-experiments sweep items — actual disposition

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

### 12.5 Original 60 documentation modernization rows — simplified plain Markdown disposition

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

### 12.6 Cleanup crosswalk

| Old CLEAN item | Disposition |
|---|---|
| 01–04 | Preserve useful MG-255 reader/discovery guidance, real provenance and review history in canonical content or ordinary Git references; R8F43/44 |
| 05 | One handbook/steering authority and ledger-derived status, no generated parallel round navigation requirement; R8F01/43 |
| 06–07 | Reuse and refresh actual inventory/path/dependency findings; R8F05/07/43 |
| 08 | Generated views may be ignored/deleted after consumers migrated; verify real source/consumers, no deterministic renderer project; R8F07/44 |
| 09 | Actual privacy, licensing, rights and release review, not blanket certification; R8F39/40/44 |
| 10 | Internal RC1 stays internal, later manuscript after qualified study, explicit publication approval; §10/P01–P12 |
| 11 | Superseded archive/live path restriction after X06, ordinary Git/existing authorized outputs only; R8F02/32/43 |
| 12 | Independent verification, links/schema/reproduction and rollback; R8F42/44/45 |

### 12.7 Musician-first U01–U30 and successor planning contracts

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

### 12.8 Other active-plan IDs and post-study obligations

| Earlier group | Disposition |
|---|---|
| X01–X06 | Retained in §2.2; real RC1 accounting and internal write-up, no fictitious pass or count |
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
| P01–P12 | Preserved as separate research gates in §10.9, not part of the 45 engineering estimate; no execution before qualified release and authorization |

### 12.9 Dependency sequencing and prevention of circular gates

The R8F numbers are planning handles, not a strict serial order. The PM creates a DAG from actual contracts and verifies no cycles before allocation. A range in a predecessor field means applicable specific prerequisites, not an instruction to make every optional proposal mandatory. F27 has an early build-graph/warnings/platform slice and a final no-Python closure slice after F35; F35 requires the early slice, not the final slice. Similarly F07 moves resources and prepares the loader seam, F29 establishes the typed study schema and driver input migration; coordinate them as small precursor subcontracts without requiring the final no-doc/Python full gate until F42. F34 can provide an early independent theory check before musical diagnostics and final migration parity in phase 5. F19 has an early catalog/versioning slice and later promotion using F37 evidence; F37 depends on catalog interface, not final promotion, so there is no promotion/evaluation cycle. F22 early interoperability feasibility informs design, final real-host verification follows product changes. F23 task-path design early and human qualification later. F28 early benchmark guides optimizations, final benchmark after native closure. F03 reader-dependent critical checks needed for F02 deletion must be migrated in F02 before deletion; purely obsolete document police retirement follows census as G/L08. No early deletion merely to simplify a later check.

The final dependency spine is X06 → authority and historical reader migration → measured census/baseline → coherent architecture/resource and creative slices → verification/build/native research slices → reliability/qualification → final exact native stabilization → final plain Markdown → independent doc/integration readiness → owner decision → separate prospective study. Allow parallel disjoint features with resource/authority controls. If a proposed refinement is rejected, remove its hard dependency and preserve the approved five capabilities by simpler method. If a genuine blocker requires changing order, PM records reason and independent reviewers ratify. A large mixed feature is split rather than hiding a cycle. Do not activate new feature IDs in this plan.

## 13. Claude Desktop independent review and future execution handoff

### 13.1 Review questions and decision register

Claude's next review should not merely approve this plan because it is detailed. Challenge every proposal and the cost of the plan itself. Confirm the five approved capabilities, nine owner rulings, A–H and unchanged earlier decisions; review I–R individually. Verify that the large temporary master plan is still a planning artifact, not a permanent documentation burden or a mandate for hundreds of files/tests. The 45 consolidated contracts, acceptance casebook and development corpus are estimates/examples, not numerical quotas. Identify existing functionality that makes a new contract unnecessary; propose merging or deleting unnecessary work without weakening actual musician outcomes or scientific independence.

Review the following decision tensions explicitly:

| Question | Preferred proposal | Alternative to consider |
|---|---|---|
| Does continuous research need a new tool? | Reuse mg_evidence/native analysis with a small repeatable dev workflow | Keep manual/native comparison only if sufficient; no lab framework |
| Should only curated strategies remain? | Keep experimental working options with compatibility and evidence | Retire proven duplicates/defects; no forced count |
| How to coordinate whole-song quality? | Existing MGL/role context and recipes with intentional structure | Simpler existing form/role rules if equivalent; don't add general orchestration layer |
| Is context-aware regen worth implementing? | Compare fair basic scoped baseline with same locks, actual boundary/utility evidence | Keep current scoped implementation if context adds no value or cost too high |
| How to prioritize human outcomes under $400? | Technical primary plus actual owner/volunteer listening/task feedback with honest limits | Technical-only paper with exploratory product feedback if human study infeasible |
| How much DAW integration? | Real SMF1/roundtrip and standard file export, optional simple drag feasibility | Defer drag if fragile, no plugin in Round 8 |
| Is 45 the right number? | Estimate, group cohesive work, split large contracts | Fewer or more actual MG features after census; no quota |
| Will spec deletion break traceability? | Reader migration and ordinary ancestry before deletion, shallow normal build | Defer specific deletion until citations resolvable; no new archive |
| How many docs? | Plain Markdown 12–14 approximate, hard <=39 union | Fewer if user navigation preserved; no renderer |
| How to measure music quality? | Independent hard constraints, style-specific diagnostics, real human feedback | No universal score; narrower claims where evidence insufficient |

Any recommendation that expands owner-approved scope or changes the study primary requires explicit owner decision before execution. A review may revise this plan on the planning branch only if separately authorized. Do not commit review text to main, do not begin engineering or spend because the plan was reviewed. The next approved implementation one-shot must reflect actual updated decisions and the latest repository state, not blindly replay this draft.

### 13.2 Copy-ready Claude Desktop PM/engineering independent review one-shot

```text
You are the independent MidiGenesis PM/engineering reviewer in Claude Desktop. Review the rewritten Round 8 master plan on round8/refactor at docs/lab/engineering/rounds/round8/round8-master-plan.md. Fetch exact latest branch SHA, main and research/paper, verify current status. Read the entire replacement, not only headings or summary. Compare it to Claude's prior approved commit 66aa81250b511aa7d9ed889a0a2d43ee17fa00cc and the actual owner history. Use read-only Git first. This is review only: no implementation, no new MG/RP IDs, no paid calls, no holdout access, no main push or merge, no new archive, no extra permanent review file. Do not interrupt running RC1 or alter its inputs, binaries, registration, authorization, current branches or output. Report actual status and limitations. Use installed integrations only as authorized.

Confirm OD-R8-1..9, A–H and the original 35 decisions with explicit supersessions. The owner-approved figures are $1,000 exploratory RC1 and $400 later research budget, not run counts. RC1 first freeze and paid window retain actual live operator safeguards; lighter exact-candidate gate, three green CIs, completed research readiness note, PM GO, MG-769 pass on own T015–T023 then successor after closeout; old holdout sealed and MG-776 holdout entries skipped. New research status may supersede snapshot; read actual latest run matrix. Research reported E06/E29 serial comparison passed but slower; verify, do not repeat or rerun paid work. Planning/specs/census start Dec 13, implementation after actual X06. RC1 internal permanently, outputs gitignored indexed and existing private MidiGenesis-out as authorized, no new archive. No automatic spend/publication/main integration.

Independently challenge proposals I–R. The five approved product capabilities are scoped regeneration, loop-to-song, real DAW roundtrip/SMF1, small inspector and curated presets. The new suggestions embed musical quality and continuous research, user-owned input, role coordination, groove/phrasing, fair contextual comparator, optional low-cost direct file transfer and a dev corpus. Determine whether each is valuable, already implemented, overcomplicated, or can be achieved more simply. Compare real code and guides, not just text search counts. Inspect current MGL, native generators, workspace locks/revisions, alternatives, arrangement, MIDI importer/exporter, Qt Studio, CLI/MCP, diagnostics, provider and resource boundaries. Do not propose a second DAW, trained model, plugin, service, research DSL, universal aesthetic score or quota merely to add features. The goal is actually useful, enjoyable, editable DAW-ready MIDI. Every musical change should produce paired real MIDI and independent validation; human feedback must be real, not AI listening claims.

Review all 45 R8F contracts, proposed acceptance cases and DEV brief catalog. They are planning candidates, not mandatory new feature/test counts. Consolidate or split by coherent contract and actual repository gaps; audit each old A–G, R8-01–55, W01–17, DM-001–060, U01–U30, L/M and P crosswalk. Verify no lost critical obligation. Challenge dependencies including F02 before physical spec deletion, phased F27/F35, F07/F29, F19/F37, F22/23 early vs final qualification. Identify contradictions, infeasible assumptions, repeated boilerplate or tests that should be smaller. The large plan is temporary, not a permanent doc target. Independently inspect code hotspots, tests-to-code ratio, actual build/CI, Python emulation, doc readers, regex/privacy, dependency and governance checks; distinguish findings from unmeasured hypotheses. Favor beginner-readable C++20, simple native drivers and data, actual performance measurement, no loss of independent assertions/mutations. Keep R1–R7 stats/theory oracles separate authors/algorithms/constants; stats not a port of product-derived stats.py, independent theory port allowed, goldens/parity/C42 and both bootstrap checks. Preserve native no-send, cap, privacy and fault behavior.

Verify OD-R8-5: Spec Kit records count and live on feature branches, full workflow, ledger cites exact reachable historical commit/path. Migrate all readers/checks before deleting existing specs; ordinary merge ancestry, not squash-and-delete dangling citation. Main keeps no specs after approved migration. Normal shallow native build/gate independent from history and docs; optional full-history audit. Retire purely obsolete doc-policing checks G/L08 in phase 2 after behavior mapping; no weakened security or correctness. Only Spec Kit and required Ableton host Python exceptions; no Sphinx/MyST/Needs or renderer. Plain Markdown final editorial phase after stabilization; unified hard max 39 total including assertion outline, paper, root guides and active specs on merge candidate; about 12–14 target, no hidden prose or archive. Test actual user guide and DAW workflow.

Challenge proposed $400 study. Approved F remains technical primary, owner/volunteer only; M proposes equal-lock basic replacement vs context-aware comparator with whole-song control, optional AI arm only if feasible. Assess whether primary is trivial by construction, define nontrivial independent technical outcome, distinguish algorithmic edit distance from real human effort, no broad quality claim without credible real data. Fresh withheld set before tuning, old holdout sealed, brief-level paired units not files/seed count, all attempts, failure/missingness, prespecified analysis/multiplicity/power/precision, cost reserve and independent methods approval. Local native/Qwen coverage where useful; paid calls only later approved within $400 including pilots/retries, no paid participants. Internal RC1 cited only as rationale; no automatic publication.

Deliver a critical decision-focused review in the session: overall APPROVE / APPROVE WITH REQUIRED CHANGES / REVISE; verified SHA and evidence; approved decisions preserved/conflicts; I–R verdict each with simpler alternatives; what we forfeit and whether tradeoff is worth it; concrete musical improvements and actual implementation gaps; strongest feasible study alternative; ledger consolidation/sequence corrections; spec deletion/traceability and docs issues; risk register and exact suggested edits; questions requiring owner decision. Prioritize direct musician value, correctness, independent science and maintainability, not feature count or length. No fake tests or musical results. No changes to main. Ask owner to approve revised scope before executing anything.
```

### 13.3 Future implementation one-shot (not active until owner authorization)

```text
Use only after the owner approves the reviewed Round 8 plan and explicitly authorizes implementation following the actual RC1 X06 sign-off. You are MidiGenesis PM in Claude Desktop with engineering/research/QA roles, not an unlimited autonomous operator. Fetch current Git refs, read exact current master plan and owner amendments, actual ledger and CLAUDE.md/constitution. Verify live constraints, installed Spec Kit workflow, role permissions and isolated worktrees. If X06, original MG-769 acceptance, or owner authority unresolved, stop and report. No main push or merge unless separately explicit owner-approved final candidate. No holdout access or new paid calls from this prompt.

Mission: deliver useful, expressive, editable DAW-ready music and a research-backed continuous improvement method. Preserve the approved five capabilities and only implement approved I–R refinements. Do not create a second DAW, plugin, model training/service, universal aesthetic score, research DSL or unnecessary framework. Audit existing behavior before adding work. Convert current plan estimates into real cohesive Spec Kit contracts through verified MG allocation; about 45 is an estimate, not a ceiling. Record actual predecessors, allowed paths, reviewer, baseline, negative and independent expected cases, rollback, product and research impact. Every feature uses full installed Spec Kit workflow on its branch; commit specs and record reachable exact citation, delete active spec files before integration while preserving ordinary ancestry. Migrate readers before deleting old specs; no full Git history/network required for normal build. No extra archive, docs quota loophole or direct main implementation.

After authority and census, execute coherent vertical slices: mechanically simplify and prove behavior, then separately implement approved music improvements, generate paired real MIDI from development briefs, independently validate hard locks, note lifecycles, actual intent/form and file interchange, audition with actual humans where feasible, record failures and evidence limits. Improve role-aware arrangement, scoped editing, optional contextual regeneration if approved, groove/expression, curated recipes and accessible existing workflows. Use actual supported DAW import/edit/export/reimport, no self-parser alone or untested compatibility claims; ordinary file export fallback. Offline core without account/network; no hidden calls. Keep experimental strategies if useful; promote by specific task and actual evidence, retire only after compatibility/approval. Separate all-attempt outputs, small native fixtures and curated samples, record rights and actual hashes, existing private output as authorized, no new archive. No fabricated musical quality or user feedback.

Simplify code by capability, native C++20, small explicit types/functions and comments explaining musical intent, bounded scanners over opaque regex where clearer, remove round naming, dead code and Python-style emulation, direct native drivers. Move executable data out of docs; no Markdown registration or normal docs/Python dependency. Only Spec Kit/Ableton narrow Python exemptions. Independent R1–R7 stats/theory methods, goldens, parity/mutations, C42 tolerances and bootstrap checks; separate author context, no product-derived oracle. Maintain security/privacy/cap/no-send and fault recovery. Consolidate tests without losing critical assertions, affected/full/extended gate honesty, measure baseline and feedback/full-gate performance, disclose misses. Maintain one writer per path and separate worktrees/resources, no force push. On reset reread Git/ledger, actual evidence and task state, not memory. No pass without actual logs and independent review.

Final stabilization exact candidate: full native required platform gates, docs absent/Python unavailable in disposable checkout, actual supported DAW tasks and useful MIDI starter material, security/coverage/mutation/oracle/readability review and evidence limits. Only then final plain Markdown editorial consolidation, <=39 total including assertion outline, manuscript and root/active spec records, practical target about 12–14; no Sphinx/MyST/Needs, no archive, main no specs, historical refs reachable, optional docs count/link audit separate. Verify first-song and export instructions on actual software. If engineering changes reopen stabilization. Obtain explicit owner final integration decision; no automatic main push.

After qualified engineering/documentation and separately approved release, research selects focused new study from RC1 rationale, not favorable outcomes, within hard $400 paid-call cap including pilots/retries. Use approved F and any approved M refinement only, prospective fresh protected set, brief-level paired design, independent technical outcome, actual real listening/task scope, all attempts/costs, analysis/uncertainty and independent reproduction. No paid participants, no old holdout access, no synthetic human evidence. Internal RC1 never public. New paper bounded to real evidence and separate publication approval. Continue native dev regression/promotion loop on later approved releases; never tune against withheld results. Hand back exact candidate, reachable spec refs, actual commands/results/artifacts and reviewer, unresolved blockers, intentional changes and rollback at each feature. The product is the objective; the paper is evidence, not the purpose of making music.
```

## 14. Independent PM/engineering review and owner selections (2026-12-09)

**Status.** This is the review that §13.2 asks for. It was done in the PM session on 2026-12-09 against this plan at 30d0e0b96 and the code at main d477a5040, read-only. The owner then chose among consolidation options in the PM session, and this section records those choices. They govern any earlier text in this plan that conflicts with them (decision H). The rewrites they require are marked **REWRITE NOTE** where they apply, so that no idea is lost before its redundant text is removed. This section does not authorize implementation, spend, new MG IDs or any change to main.

### 14.1 Verdict

**REVISE, then approve.** The direction is right and every earlier owner decision is preserved correctly:
- OD-R8-1..9, A–H, the $1,000 and $400 figures, MG-769's lineage, the sealed holdout, Spec Kit on branches, no specs/ on main, plain Markdown and at most 39 documents;
- music first in purpose, no universal score, real listening only, the brief as the unit of analysis, readers migrated before deletion, and the squash-merge negative control.

What needs revision is size and redundancy, not direction:
- §9 is 369 KB (53% of the plan). It is 26 briefs, each followed by the same eight machine-generated sub-scenarios (208 in total). Five template sentences each occur exactly 26 times.
- The 270 acceptance cases are 45 × 6 of one form, and several test agent conduct rather than product behavior.
- The release checks are specified four times: §7, §11.1, F41/F42/F45 and §10.7 T1–T6.

The plan was read in full. Every contract and every non-§9 section was read line by line. In §9, DEV-01 was read in full, the unique intent paragraph of every brief was read, and the brief-specific substitutions were spot-checked.

### 14.2 Owner selections (PM session, 2026-12-09, the owner's chosen options)

| Topic | Owner's choice | Effect on this plan |
|---|---|---|
| Contracts | "~34, merge true duplicates" | 45 → 34 contracts (§14.3). Each contract may become as many Spec Kit features as its work needs, hundreds in total if quality requires. Only true duplicates are merged; every idea is kept. |
| Experiments | "Hybrid" | Port to clean native C++ only what the development corpus and the next study reuse. Retire the other exploratory-run (RC1) entries with Git references and a one-line reason each (§14.4). |
| Corpus | "Keep 26, de-template" | Keep all 26 styles and their unique musical content in one table. Write the eight scenarios once as a shared template, fix the generated arithmetic, and add the MIDI-for-Ableton genres as baseline sources (§14.5). |
| Sequencing | "Refactor first, as written" | Keep §2.3 and §12.9 order: authority, census and baseline, resources, utilities, layout and parsers, then the musical slices. The review's music-first alternative is not adopted. |
| $400 study | "B vs C native + planner" | The recommended design in §14.6. It still needs the owner's separate approval before any spend. |
| Acceptance cases | "Keep all, dedupe" | Keep every case's idea. Merge cases that repeat across contracts and the release checks. Move agent-conduct cases to the runbook (§14.7). |
| Drag-to-DAW (P) and network client (F38) | "Keep both, late" | Both stay as contracts, scheduled after product qualification (F41). Drag is a feasibility slice with ordinary file export as the fallback. The network client is opt-in and isolated. |
| DAW hosts | "Ableton Live (Windows)", "REAPER" | The declared real-host matrix is Ableton Live on Windows plus REAPER. Logic Pro and FL Studio are not owned and stay unverified. Nothing is purchased. |

### 14.3 Contract consolidation: 45 → 34

| Successor | Merged from | Reason |
|---|---|---|
| R8F01 Authority, ledger IDs and integration hygiene | F01 + F04 | Both are phase 0 authority and branch/resource rules for the same PM and ledger owner |
| R8F11 SMF event contract and producer export pack | F11 + F12 | One event model and its export; an export pack can't be accepted without the SMF contract |
| R8F13 Actual-note intent validation and inspector | F13 + F21 | The inspector is the user-facing view of the same note-based checks |
| R8F24 Test taxonomy, consolidation and minimal fixtures | F24 + F25 | Same assertion and mutation map. With the hybrid, many packed fixtures are retired rather than shrunk |
| R8F27 Build graph, CI, test tiers and feedback performance | F26 folded into F27 and F28 | Test tiers are a build/CI concern. No separate test-selection cache engine: the full gate stays mandatory and targeted runs fail closed (F26's acceptance cases are kept) |
| R8F29 Typed study definitions and native run context | F29 + F30 | One typed driver API. Explicit modes, run context and process simplification share callers |
| R8F32 Development-corpus runner and provenance | F32 + F37 | One small runner over existing commands, with attempt, artifact and review records |
| R8F41 Product qualification, stabilization and integration readiness | F41 + F42 + F45 | One exact-candidate qualification. §11.1 is its single checklist; §7 and §10.7 reference it instead of restating it |
| R8F43 Final documentation and count/link acceptance | F43 + F44 | The ≤39 count and link check is a small test inside the documentation contract |

The other 25 contracts stay separate:
- F02, F03, F05–F10, F14–F20, F22, F23 and F28 (performance measurement; may later fold into R8F27 if the census shows little work);
- F31 (re-scoped by §14.4), F33 and F34 (separate for oracle independence), F35 and F36 (re-scoped by §14.4), F38, F39 and F40.

Merged acceptance cases keep their original IDs (for example R8F12-AC03 stays citable) so §12's crosswalk remains valid.

**REWRITE NOTE (§8):** when this plan is next edited, rewrite the merged contracts as single entries under the successor IDs above, keep every original AC ID and idea, and delete the duplicated wording. Until then the 45 entries remain readable and §14.3 governs.

### 14.4 Experiments: hybrid disposition (F29–F31, F35, F36)

The exploratory study (RC1) stays permanently internal (OD-R8-7). The frozen MG-769 build plus Git already reproduce it, so its 42 entries do not all need native drivers. The rule:

1. **Port to native C++** only behavior that the development corpus (R8F32) or the next prospective study reuses:
   - per-attempt status and retry lineage;
   - artifact provenance and SHA-256 index;
   - kill/restart recovery (E08 boundary);
   - recorded-call config/program checks (E17/E43, W12);
   - pair-field refusal (E42, W14);
   - the separately seeded environment check (W17);
   - the consumers of the independent theory and statistics oracles (E51/E52, F33/F34).
2. **Retire** every other entry after X06. Record one line per entry in the ledger: the entry ID, the last commit and manifest that hold it, and why it is not reused. Delete its driver, packed fixture and Python only after the readers are migrated (F02/F03) and research signs off.
3. Remove the Python-imitation layer (pyfmt/pyvalue, the step interpreter, per-step subprocess/JSON glue) instead of translating it.
4. **F33/F34 scope:** the oracles implement every method that the next study's protocol or a ported consumer uses, plus parity for the MG-721 and theory fixtures. Methods that no remaining consumer calls are listed as retired with their stats.py reference commit, not ported.
5. F35 becomes the closing census: every remaining script is native, an approved exception, or retired.
6. F36 keeps only the offline citation and source check that the two remaining research documents need.

### 14.5 Corpus: de-template §9 and correct it

- **One table, 26 rows.** Each row holds a brief's unique content: style, meter, tempo and beat unit, key or mode, source and full bars, harmony, motif seed, bass range, roles, form, rhythm and expression, development, and diagnostic risk.
- **The eight sub-scenarios written once** (sketch, develop own source, full arrangement, rhythm and expression, export and DAW, style diagnostic, promotion, boundary fixture), with the per-brief values as parameters.
- **Corrections:**
  - DEV-21 (6/8 ballad, 72): the generated timeline assumes quarter-note BPM (20.000 s for 8 bars), while the brief's own named risk is quarter vs dotted-quarter. State the beat unit explicitly; with dotted-quarter = 72 the 8 bars last 13.333 s. Recheck every computed timeline with an independent tool before using it as an expected value, because the generated values are not independent.
  - DEV-25 (percussion only) and DEV-26 (atonal): sub-scenarios that assume a motif, harmony or bass range must be marked "not applicable" in the table, not left as template text.
- **New baseline sources:**
  - The $400 engineering MIDI-for-Ableton runs (Dec 10–12, plan docs/lab/engineering/rounds/round6/midi-for-ableton-plan.md) produce real songs in the five fixture genres in tests/fixtures/mgl/genres (lo-fi, pop, R&B, rock, trap). They feed R8F06's musical baseline and the owner's blind listening.
  - Lo-fi and trap overlap DEV-12 and DEV-14; pop, R&B and rock become DEV-27..29 in the table.
  - RC1 failures (X03) select which briefs run first.

**REWRITE NOTE (§9.2):** replace the 208 templated sub-scenarios with the table and the single template above, keeping every brief's unique text. Delete the repetitions in the same edit.

### 14.6 Recommended $400 study design (owner-preferred; needs separate approval before any spend)

Facts checked in the code at d477a5040:
- "Regenerate selection" (Ctrl+R, src/gui/mainwindow.cpp:839/1668) already calls `edit::regenerateRegion` (src/generators/edit.cpp). This is arm B, the basic lock-and-replace. Its generator context carries only the time map, key and chords: no neighbouring notes, motif or other tracks.
- `regenerateRegion` keeps notes that start before the region and sustain into it, and keeps locked notes inside it. It then adds new notes with no same-pitch or overlap check, and cuts every new note off at the region's end. The likely results are clashes and abrupt cut-offs exactly at the joins a listener hears. This is read from the code, not yet tested. F14 should treat it as its first defect.

Design:
- **Arms.**
  - B: the existing `regenerateRegion`, with the edge defect fixed in both arms.
  - C: B plus read-only context, meaning the neighbouring phrase, motif and the onsets of other tracks. The same mechanism serves Q04, role coordination.
  - A: whole-song regeneration, as a technical control only.
  - D: optional AI-planner arm.
- **Primary outcome.** Paired success of the requested scoped edit, judged by an independent verifier on about 30 fresh briefs, with the brief as the unit and an exact McNemar or sign test. Lock violations are a hard gate expected to be zero, reported with an exact upper bound (about 3/30 by the rule of three).
- **Secondary outcomes.** Prespecified boundary requirements (for example a target pickup accent or cadence) and algorithmic repair distance, under a Holm family defined in advance.
- **Cost.** The native arms cost almost nothing. The $400 funds arm D and its pilot (OD-R8-8), sized from the actual RC1 cost per attempt.
- **Listening.** Blind listening by the owner and volunteers on matched pairs, with the key held outside the listening folder.

### 14.7 Acceptance cases: keep all, deduplicate

- Keep every case's idea and ID.
- Where the same check appears in several places (release checks in §7, §11.1, F41/F42/F45 and §10.7 T1–T6; DAW checks in F12, F22 and DEV-xx-05), §11.1 and the owning contract hold it and the others reference it.
- R8F04-AC02 (build isolation), AC04 (build token) and AC06 (context reset) test agent or operator conduct rather than product behavior. They move to the runbook (CLAUDE.md and the role instructions) and stay citable by ID.
- R8F01-AC05 (concurrent ledger allocation) stays a test, because it exercises the ledger tool.
- The human-task cases in R8F23 and R8F12-AC06 stay, labelled as human tasks rather than automated tests.
- Each Spec Kit spec may add cases. None are removed without a note naming the case that now covers them.

### 14.8 Contradictions and corrections

| Where | Problem | Correction |
|---|---|---|
| §2.4 | "no shared build token, resource cap" conflicts with the current slot and token rules in CLAUDE.md (4 build and 3 test tokens; the gate holds gate.lock) | Keep the token pools until a Round 8 amendment changes them; isolation means separate worktrees, caches and output folders, not separate tokens |
| F22, §3.4 | Host list includes FL Studio and Logic Pro, which are not owned | Declared matrix: Ableton Live (Windows) and REAPER; others "unverified" |
| §5, F35 | The Ableton Python exception's script is docs/lab/engineering/owner-tools/daw/ableton/MidiGenesisCheck/__init__.py (a Live control-surface script, also cmake/owner/ableton_import.cmake) | Move it out of docs/ (e.g. tools/daw/ableton/) in F07, so it neither counts as a document nor depends on docs/ |
| F39 | Missing the paid-run lessons of 2026-12-09 | Add: `op run`/`op plan` bound the whole entry at 900 s (op.h:38); share caps are compile-time constants (tests/tools/real_validation.h:21-23), so moving money needs a code change and should become data with an owner-only setting; the per-request timeout (300 s default, 600 s max) is thin against 8192 output tokens; one key-ring run per machine (named mutex) means research and engineering share one lane; `fullsong --dry-run` is not a no-send probe |
| F14, F15 | Written as if scoped regeneration were new | Start from `regenerateRegion` and the existing locks, branches and alternatives; F14's first task is the region-edge defect in §14.6 |
| F12 | Written as if per-track export were new | Stems export with stems.json and a DAW import checklist already exists (docs/guides/professional.md:205); F12 closes gaps (common origin, clip trimming, naming) |
| F13 | Written as if intent checks were new | src/analysis/brief_adherence.cpp already checks per-section roles, energy, motif return and key; extend it to note-based evidence rather than duplicating it |
| F19 | Phase 2/5 waits on F37 (now R8F32) | Recipe interface in phase 2; promotion decisions use R8F32 evidence when available |
| §10.2 | Nine record types plus F32's manifest plus existing mg_evidence manifests and real_validation's index.csv | Reuse existing manifests; add only the fields a consumer reads (attempt, artifact, review, promotion) |

### 14.9 Risks

1. **Spec-history deletion (F02).** A squash merge or deleted branch could orphan cited commits. Mitigation: ordinary merges, the AC02 negative control, and verification in an independent clone before any deletion.
2. **Refactor-first delays audible improvement (owner's choice).** Mitigation: R8F06 records the musical baseline early, using the RC1 and MIDI-for-Ableton songs; each later slice reports paired MIDI against it.
3. **Oracle independence erodes during porting.** Mitigation: separate author sessions, a planted include/link guard, and parity plus mutation checks before any retirement.
4. **Scope growth from hundreds of Spec Kit features.** Mitigation: each feature cites one of the 34 contracts and an AC ID; PM refuses features without a contract.
5. **The study primary becomes trivial.** Mitigation: B and C share identical lock guarantees, and the primary is edit success, not lock preservation.

### 14.10 Amendment: reusable experiment kit and release improvement cycle (owner direction 2026-12-09; for ChatGPT review)

**Owner direction (PM session, 2026-12-09):** "i want this plan to create midigenesis into a sweet musical instrument for people to enjoy. it needs to get better through reusable research tooling and continuous experiments." The owner asked for this amendment and for the next reviewer to weigh it closely, lean toward implementing it, and give feedback on how it will speed up the build.

**Gap in the plan as written.** The plan treats continuous research as a practice (§4.2, §10.1, R8F32), not a reusable tool. It repeatedly says "no lab framework" (§10.1, §13.1), and the hybrid choice in §14.4 retires most of the current experiment tooling without naming which generic C++ parts become the permanent kit. Nothing fixes a per-release improvement routine. Nothing defines how a new experiment is added quickly. Instrument qualities (feel, response, time to hear an idea) appear only as UX checks, not as things experiments measure and improve.

**Proposal: one contract, R8F46 "Reusable experiment kit", built on mg_evidence rather than replacing it.**
- **Typed experiment definition.** One short versioned data file per experiment: question, briefs, arms, seeds, the checks to run, analysis, budget and mode. A new experiment is a new definition file, not new code. No scripting language and no free-text control flow.
- **One runner command** (an mg_evidence verb or a small sibling tool) with safety built in:
  - zero transport unless the mode is authorized;
  - worst-case budget reserved before each call;
  - full attempt log, with no resend of uncertain requests;
  - environment check;
  - SHA-256-indexed MIDI outputs.
- **Automatic checks on every generated file:** the independent SMF reader (R8F11), locks and scope (R8F14) and actual-note intent (R8F13).
- **Statistics report** through the independent oracles (R8F33/F34), with the brief as the unit and pairing.
- **Blind listening packet** with randomized names and the answer key stored outside the listening folder.
- **Promote/demote record** for recipes and strategies (R8F19).
- **Port, don't retire, the generic parts of today's C++ experiment tooling:**
  - `mg_evidence run` and `run-all` and their registered preflight (runner_checks);
  - freeze-env;
  - attempt and provenance records;
  - the new-experiment scaffold (MG-752);
  - the oracles.
  Retire only one-off code tied to specific RC1 entries (§14.4 otherwise unchanged).

**Release improvement cycle (a rule, not a tool):**
1. Every release runs the development corpus (§14.5) against the previous release with the kit.
2. The owner does one blind listening session on the paired output.
3. Recipes are promoted or demoted from the evidence.
4. The next hypotheses are chosen from what failed.

**Standing instrument-quality track:** groove feel, how well the parts fit together (role coordination), naturalness of region edges, variety of alternatives, and time from idea to audible result. These make MidiGenesis enjoyable to play with; each gets experiments through the kit.

**Pros:**
- Improvement becomes routine and cheap: testing an idea takes minutes.
- Safety lives in one place instead of being spread across the operator wrapper, real_validation and per-entry code. That spread caused this week's surprises: the 900 s whole-entry bound and the compile-time budget shares.
- Releases are comparable over time on the same music set and checks.
- Less code: one generic runner replaces 42 bespoke entries, the Python-imitation layer and much of tests/r6. tests/r6 is 27.5 MB, and test code (15.8 MB) currently exceeds product source (12.5 MB).
- The independent oracles and the listening protocol are reused, not rebuilt for every study.

**Cons and limits:**
- Up-front cost of roughly 3–6 Spec Kit features before the first payoff, after the refactor contracts in the order the owner chose.
- Risk that it grows into a second product. Limits: typed definitions only, no DSL or scripting, a small fixed set of commands, no GUI, no daemon or scheduler.
- The definition format must be versioned so old experiments still run on new releases.
- Risk of gaming: diagnostics must never become the target. The owner's blind listening remains the final judge, and there is no universal score (§3.2).

**Expected build and test impact:**
- The kit is one command-line target on the Qt-free core, like mg_evidence today. It is not rebuilt by unrelated changes; incremental cost is seconds.
- The gate runs only the kit's unit tests and a few tiny fixture experiments. Real experiments run on demand, never inside the build or the default test run, under their own CTest label and their own CMake option so core-only and GUI builds can skip them.
- The heavy parts of today's gate are the bespoke per-entry suites and long equivalence runs (the E06/E29 serial comparison took 1961 s and 2574 s on the candidate). Replacing them with one generic runner should shorten the full gate.
- R8F27/F28 measures gate and feedback times before and after. A change that makes either slower without the owner's acceptance is blocked.

**Request to the next reviewer (ChatGPT):** review this amendment closely and weigh its pros and cons against the rest of the plan. The owner's intent is to implement it, so lean toward a workable version rather than rejecting it, and name any narrower design that delivers the same continuous improvement. Specifically, give feedback on:
1. how the kit and the retirement of bespoke experiment suites will speed up the build, the full gate and developer feedback, with the measurements R8F27/F28 should take to prove it;
2. which current C++ tools and tests become the kit and which are retired;
3. the smallest definition format that still covers the next $400 study (§14.6) and the per-release cycle;
4. how to keep it from becoming a framework or a score-chasing loop;
5. where R8F46 fits in the dependency order of §12.9.

End of replacement plan. This document is a planning and review artifact; no execution, spending, deletion, integration or publication has been authorized by its text.
