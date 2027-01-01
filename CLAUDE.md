# MidiGenesis — agent runbook

Working rule (owner decision 97, 2026-12-14: "yes approve all as recommended", via the PM; confirmed in the lead
session, "Yes, apply both"): The working tree describes the current product. The ledger owns open work, dependencies and
acceptance. Preserve every open, blocked and parked item. Use an existing MG id where it fits. New capabilities and changed
public contracts need an MG id. Every feature with an MG id gets a spec folder through the full Spec Kit workflow
(owner 2026-12-17, lead session: "in the future, all features need spec files"). Routine fixes, refactors and documentation
without an MG id need a focused diff and relevant checks, without the skills, a new id or a separate gate. Group related changes behind one product gate. Update readers with every move. Keep at most 40 tracked docs files
including paper and contracts. History lives in Git. Historical freezes govern reproduction at the cited revision only. No
tags, bundles, history rewrites or force pushes.
Constitution: `.specify/memory/constitution.md` (3.1.0). Phase 2 of the slim-down (the approved STEER.md proposal on
steer/codex, waves 0-4) carries this out; until a wave removes a check, CI may still run it.
Execution ledger: `.autonomy/ledger.json` (validate with `mg_ledger validate`; mg_ledger is built by the Release build or
`cmake --build --preset windows-msvc-release --target mg_ledger`). The generated ledger views (`mg_ledger evidence`,
`mg_ledger owner-review --write`) are optional build outputs; regenerate them only while a CI check still requires them.
Engineering plans, round folders, release, security, research register and reports live under docs/lab/engineering/ and are engineering-owned; the rest of docs/lab is research-owned.

## Hard rules
- **No co-author or AI attribution anywhere**: no `Co-Authored-By:` trailers, no "Generated with
  Claude Code" lines in commits, PRs, docs or code.
- Platforms: native Windows x64 is the primary platform (MSVC + CMake presets + Qt 6 msvc20xx_64) and the only one
  for runs of record. Owner amendment 2026-12-06 (Round 7, before the MG-769 freeze): Linux x64 is added as a second
  platform (GCC/Clang presets, Qt 6 for Linux, a Linux CI job, platform seams instead of scattered `_WIN32`, a
  credential store replacing DPAPI there). Platform seams leave Windows outputs byte-identical. WSL/Linux may run the
  reproduction Track B as a same-commit comparison with no platform patches, on dev fixtures until the Windows record
  exists. Still no MinGW and no Python GUI.
  Owner amendment 2026-12-07 (direct, lead session; constitution 2.3.0 Principle I): macOS arm64 is a development
  platform with macos-ci, alongside Linux; Windows stays the only platform for runs of record. platform/macos-arm64 is
  merged into main through the batch gates, and main is kept current with it until the MG-769 candidate SHA (the Mac
  session pushes only to that branch). Windows, Linux and macOS CI must all be green before the freeze.
  Integrated platform chain (owner 2026-12-07, Linux/macOS/CI work only: C45..C49, C53, C54, the macOS merge and the
  macOS test fixes): everything is implemented on one integration branch (`integ/platforms`) without per-fix builds,
  test runs or gates (cycle-time rule 2 and the per-feature build/test check do not apply to it), then one combined
  build and test on Windows, Linux and macOS, a fix round, and one batch gate before the merge to main. Windows
  byte-identity and "nothing reaches main without a passing gate" still hold.
- `mg_core` (src/core, midi, theory, generators, analysis, evolution, export) must never link Qt.
- Tooling is C++ and CMake. The only Python tooling is the experiment and paper-evidence pipeline in
  `scripts/experiments/` (owner 2026-12-05: renamed from `scripts/r6/`). Keep that Python brief and easy for a person
  to read, in as few files as reasonable: add to an existing file unless a new one is clearly needed.
  Owner amendment 2026-12-12 (PM session ~13:03 EST, RP-711 "A"; confirmed in the lead session, "Yes, apply both"):
  REAPER Lua host scripts are allowed for DAW automation. They run inside REAPER, which the owner installs; the build,
  tests and gates never need REAPER, and no other new scripting language is added under this exception.
  Owner amendment 2026-12-06 (Round 7, before the MG-769 freeze): "the python experiments are too complex to follow,
  add more c++ code to simplify the python scripting". Heavy experiment logic (statistics, including the stats.py port
  to C++, metrics, MIDI/MGL handling, hashing, manifests, registry and evidence checks) moves into Qt-free C++ behind
  `studio` commands and the separate `mg_evidence` tool. Each experiment's Python becomes a short plain script of
  steps calling those commands (about 50-120 lines). Python stays only for those scripts, the stats parity oracle until
  `governance.r6_stats_parity` covers every method, the independent theory reference, and citations.py. Every move is
  proven equivalent on dev, synthetic and planted inputs only before the old Python is removed (round7-plan.md).
  Owner amendment 2026-12-09 (steer.md 11.10 Q2 "A Narrow Python (Rec.)"; confirmed in the lead session, "Yes, add it",
  then "Align to 11.10 (Recommended)"): the documentation system is a second named Python exception, replacing DOCMOD-05.
  Sphinx, MyST and Sphinx-Needs (Sphinx-Test-Reports only if its fixture pilot passes, 11.10 Q1) run only in one locked
  docs environment (pinned versions and wheel hashes, licences recorded, no automatic downloads) used by a separate docs CI
  job and one local docs command. It holds only Sphinx configuration and small read-only adapters (ledger JSON, existing
  JUnit and manifest artifacts, and the versioned test-to-requirement mapping file of 11.10 Q4). It never builds the
  product, runs CTest, calls a provider or writes ledger status. Documentation is never a CMake target, build step,
  test-preset step or gate step, and no product build, test or runtime reads `manual/`. It applies from the owner's Wave 0
  activation after the evidence lane; no other Python is added under it. Owner amendment 2026-12-10 (PM session 18:11 EST: "i want to add sphinx and new requiresments and spec kit retirement after the next release candidate. so the code is stabler and more amtrure, then we can add documentation. so its parked in the backlog. not to be delted during the documentation restructure"; confirmed in the lead session, "Yes, add it"): the documentation system (Sphinx, MyST, Sphinx-Needs, the V-model and traceability work, the new requirements and Spec Kit retirement) is parked in the backlog and starts only after the next release candidate, once the code is more stable. Its planned features are allocated and specified now but not implemented before then, and they are never deleted or archived during any documentation restructure. Before then the repository is made easier to read: plain English and basic programming skills are enough, with no regex knowledge needed to understand or run anything documented.
  Spec files have one home: `specs/NNN-…` (until an owner-approved pilot moves them into the manual). The manual reads them in place at build time; rendered output stays in the build folder and is never committed, and no spec file is copied or mirrored elsewhere (owner 2026-12-10, PM session 15:14 EST "Yes, make it explicit": "i dont want to copy spec kit files into two places, that seems redundant"; confirmed in the lead session, "Yes, add it").
- Offline default: zero outbound connections unless user explicitly enables a provider. Permit configured Claude HTTPS and approved compatible HTTPS LLM endpoints, and localhost HTTP (LM Studio/Qwen). Enforce TLS, host/redirect allowlists, consent, minimized payload, secure Windows credential storage, redacted logs, rate/time/token/cost limits and cancellation. No silent remote fallback, telemetry, automatic downloads, unauthorized spending or unsupported consumer-account automation. Mocks never count as real models.
  Owner amendment 2026-12-01 (Round 4, MG-585): the studio offers AI generation first (start screen) and falls back to
  offline. Still: zero outbound connections until the person accepts; cloud consent recorded; the offline fallback is
  always announced (never silent); no silent switch from one remote provider to another; no automatic resend of
  uncertain requests. Pasting a Claude API key may connect with the newest Opus and derived parameters (MG-587/588);
  a running loopback LM Studio model may be auto-detected and offered (MG-589).
  Owner amendment 2026-12-11 (~17:25 EST, PM session: "approved as recommended"; confirmed in the lead session,
  "Yes, add both"): exception to "unsupported consumer-account automation": experiment lanes may run Claude Code CLI
  headless mode (`claude -p`) on the owner's subscription (MG-1205..1224, research amendment v2 f663de224). Conditions:
  research's isolation flags, never `--bare`; the run refuses to start when any API-key variable is set and logs the auth
  mode; a lane stops when weekly usage rises 5 points or reaches 85%; we never read, copy or log Claude Code's stored
  credentials or other secrets. Only lanes started with an explicit CLI backend use it, never the in-app path. CLI cells
  are a separate arm, never pooled with API cells, with the CLI version and flags recorded per cell; transcripts stay in
  out/ run folders and only their hashes are committed (owner ~17:40 EST via PM, "yea approved as recommended").
  Owner amendment 2026-12-13 (~23:00 EST, PM session: "yes allow claude code in the studio"; confirmed in the lead
  session, "yes add it"): this replaces "never the in-app path" above. The studio may use Claude Code CLI headless mode
  as an opt-in backend that is always announced. The conditions above still hold: research's isolation flags, never
  `--bare`; refuse to start when any API-key variable is set, and log the auth mode; never read, copy or log Claude Code's
  stored credentials or other secrets. A usage guard pauses at the configured 5-hour limit. Owner amendment 2026-12-22 (lead session: "yes remove the 79% and make it a priority for musics next build"; via the PM, decisions 338 and 341: "i dont want the 79% safeguard anymore", "it needs to run until 100%"): the 79% weekly stop is removed, and CLI sends may run until the CLI account's weekly usage reaches 100%.
  Each call records the CLI version and flags. The person consents before the first call and sees the outbound content
  and usage before each send. Owner amendment 2026-12-17 (decision 201, "Approve the plan once"; confirmed in the lead
  session, "Yes, add it"): for a factory batch the person may instead approve the exact recorded plan once (every cell's
  brief and prompt hash, the arm, N and the caps); the approval is recorded, any send whose bytes differ from an approved
  cell is refused, each song records its outbound content and usage, and the usage guard, consent before the first call,
  no silent fallback or switch and no automatic resend still hold. There is no silent fallback or switch to the API or another provider, and the API and
  offline paths are unchanged. In experiments, CLI cells stay a separate arm.
- No specialized neural music models, training, tokenizer expansion or distillation in active scope. Preserve historical specs/evidence; remove obsolete runtime candidates and paths with migration tests (MG-138). Claude via official API or local stdio MCP, local Qwen optional. Core remains Qt/network-free.
- Research primary literature and official APIs; record source, claims, limitations, provenance and independent fixtures in docs/lab/engineering/research/round2-musical-intelligence.md and the source register. No copied music/corpora or fabricated listening.
  Owner amendment 2026-12-18 (lead session: "yes, approve the amendment and start the lakh scoring, download the dataset
  yourself into midigenesis tmp"): the Lakh MIDI Dataset (and similar collections the owner approves) may be scored
  offline to derive metric statistics for a cross-genre CHART score. The files stay outside every repository, in
  MidiGenesis-tmp, are never committed, shared, rendered or used to generate, copy or imitate music, and only aggregate
  statistics with the dataset's attribution are kept. It is downloaded once, on the owner's instruction; the build,
  tests and gates never download it. A score derived from it is never optimised against until research's damaging-edit
  (gameability) check passes, and it rewards no move toward the typical value (one-sided range terms only).
  Owner amendment (decision 271, 2026-12-18, lead session: "Yes, add it"): the CHART, for every genre, grades each
  screened metric (one per correlated cluster) from the song's genre P5 (P95) up to P75 (P25) and never beyond,
  averaged within six fixed equal-weight musical families, where research's damage check confirms its direction in
  that genre; terms that the frozen genre-character rule marks for a genre stay one-sided P5/P95 gates there; it
  replaces the range CHART once it passes section 9 pooled and per genre.
  Owner exception (decision 260, 2026-12-18, lead session: "approved"): one exploratory experiment, E-pre, before that
  check: 8 v1 titles, score-aware edits against the unlocked prototype, labelled E-pre exploratory, never v4 or an
  improvement claim, analysed as a gaming dataset after the lock. Research ranks the titles and Music sees only the 8 ids;
  the CHART is read in report mode only and never set as a target. Every other part of this rule still holds.
- Implement MGL, musical tool registry/MCP, 20 role profiles, localized critique, >=250 strategies and >=100 metrics. Enforce track/chord/note locks, transactional changes and user approvals. Preserve historical fixture hashes or version changes explicitly.
- Preserve the MIT license. No artist imitation, no copied songs.
- **Three simpler rules (decision 494, owner 2026-12-31 09:58 EST, PM session: "Yes, all three"; confirmed in the lead
  session: "Yes to all three simpler rules. One reader's written report may tick off all boxes of a feature at once.")**,
  in the words the owner read: (1) "Planted faults only where they matter most: money, keys, consent, privacy and lost
  work. Elsewhere, an ordinary test or a reader's judgement is enough." (2) "One reader's report ticks off a whole feature
  at once." (3) "You approve only the texts that matter: money, keys, consent, privacy, deleting, and everything shown
  before you press Send. Other new sentences go in directly, and you get a list so you can still object." A feature or
  text that may belong to one of these areas counts as belonging to it. The reader is not the builder; the report is named
  in the commit (one per feature), and a box that the report calls unmet stays open. Where an acceptance outside these
  areas demands a planted fault, decision 494 is noted beside it.
- **Commit regularly: one scoped commit after each completed task** (not batched at the end).
- **Work autonomously with best judgement**: resolve routine and reversible decisions (including
  `/speckit-clarify` questions) with documented defaults; stop only for real blockers (rights, credentials,
  spend, tags/releases/publication, destructive operations, human-only validation).
  **Never stop a run to ask (lesson 2026-12-04)**: overnight the lead blocked the whole run with a question about
  MG-654's architecture allow-list, an ordinary reversible choice. During autonomous and overnight runs never ask a
  blocking question: take the recommended option (the conservative one where a security rule is involved), record it
  as a reversible lead decision in the commit, ROSTER and spec notes, report it in the next summary, and keep every
  slot and gate moving. For a real blocker, park only that item and continue all other work.
  **Fix your own record mistakes without stopping (lesson 2026-12-06)**: the lead ticked MG-882's T013 in tasks.md
  after gate BG and recorded pass, so the frozen-spec check failed on main. The lead then asked the owner for
  `mg_ledger set --reopen-owner`, and gate BH sat idle for about 1.5 h waiting for an answer. A tool flag or message
  that names the owner is not by itself a blocker. Correcting the lead's own ledger, record or merge mistake is
  routine and reversible: reopen with `--reopen-owner "lead correction under the owner's standing rule of 2026-12-06:
  <what went wrong>"`, re-record on the next gate, report it in the next summary and keep every gate moving. Prevention:
  never edit a gated feature's specs/ folder after its gate. Later work goes in `amendments/NNN.md` named in the
  ledger notes, or the feature is recorded on a later gate whose revision contains the edit.
- No force pushes or destructive git operations; commit per feature with evidence.
- **Push to GitHub regularly** (`git push origin main` right after every merge commit and every ledger/record
  commit, not batched); owner-authorized. Pushing does not disturb a running gate, so never hold commits back for
  one; check `git log origin/main..main` at every agent notification. Never force-push; no tags or releases
  without separate authorization.
- **Use multiple agents in parallel to go faster**: fan out independent work (disjoint files) to
  subagents; keep native builds, gate runs, ledger updates and commits serialized in the main thread.
  Tune for throughput: run about 6 worktree agents at once on disjoint subsystems and start the next batch
  as soon as one is merged. Agents check each feature with a build plus the feature's own tests
  (`ctest -R ...`) and targeted tests (cycle-time rule 2); the lead merges a batch and runs ONE full gate on clean main
  for the whole batch, recording every ID of the batch from that manifest.
  **Keep all ~6 slots full at all times**: when an agent finishes, launch its replacement in the same turn
  BEFORE merging or gating its work; keep a ready queue of next features with briefs; an unrecorded predecessor
  is not a blocker (disjoint files plus a divergence note); gates and CI never hold a slot empty. Check the
  running agent count at every notification.
- **Fast gate (owner decision 96, 2026-12-14: "do the slim down now and get me a gate that passes in 30 minutes,
  im not waiting hours for the next gate"; confirmed in the lead session, "yes, put the fast gate wording in
  CLAUDE.md")**: always use `cmake -DGATE_ACTION=run -DGATE_FEATURE=MG-NNN -DGATE_PRESET_FAMILY=windows-msvc-ninja -P
  cmake/gate.cmake` (or `cmake --workflow --preset gate`). Its default steps are configure, build-release and
  test-product. test-product runs only the product guards: the Release suite without the labels `history` and `full`
  (tests/gate_scope.cmake). The Qt-free proof in the gate is the configure-time mg_core link-closure guard plus
  governance.qt_free_core, build.qt_free_core_guard and build.core_only; CI keeps the Qt-free core builds and the Debug
  compile check for the full and the core build. The separate core steps and the full Release suite still run by name
  when needed (before a release candidate, for example):
  `-DGATE_STEPS=configure,build-release,test-release,core-configure,core-build-release,core-test-release`. Phase-1
  stopgap: CI still runs the `history` and `full` labels. In phase 2, with the owner's approval, the history checks are
  removed outright, not kept in CI, so that any file can be edited, moved or deleted without them blocking it while CI
  stays green. CI skips docs-only pushes (docs/lab/**,
  specs/rp-*/**, top-level *.md) and caches compiles with sccache (owner 2026-12-05: local Ninja agent builds use
  sccache too, see the slot rules; this reverses the Dec 4 CI-only decision). Round 5 scope is frozen (owner
  2026-12-04): new fixes get Round 6 IDs. After each merge, product guards are checked by the next gate; governance
  and docs checks run in CI (phase 1 only, see above). Test presets run ctest in parallel (`jobs` 16; owner 2026-12-07 "Yes, use 24": the gate's release test steps pass `-j 24`, `GATE_TEST_JOBS` overrides); mark any test that shares
  files with others `RUN_SERIAL`.
- **Speed rules (owner, 2026-11-30)**: worktree agents build Release only (no Debug build; the
  CI still compiles Debug). Research/design-only features (no C++/CMake changes) skip native builds and tests; CI
  runs the governance and docs checks (phase 1 only). The core-only test presets exclude the build-independent
  `governance.*`/`docs.*` Python checks (they run in the Release suite in CI).
  Agent cap: 6 build-heavy agents plus up to 2 doc/research-only agents. Owner 2026-12-03: agents build and test with at most 8
  jobs (`-j 8`, ctest `-j 8`); scripts start at most 4 helper processes at once (process-start failures 0xc0000142 seen under load).
  Owner 2026-12-20 (lead session, "Normal priority (Recommended)", confirming the 12-12 "yes normal priority"): agent
  builds and tests run at normal priority, not below-normal (measured: a small build 13 s at normal against 45-131 s at
  below-normal, a process start 211 ms against 6,645 ms). The build and test token pools and the gate share still keep
  the gate's CPU.
  B6 (owner, 2026-12-03): agents never build or test the `windows-msvc-core*` presets; gates build and test the
  Release core and CI keeps the Debug core. The Qt-free rule stays guarded by the configure-time mg_core link check
  and CTest `governance.qt_free_core`.
- **Feature groups per agent (owner 2026-12-05, lesson; resized by decisions 438 and 446, 2026-12-23; owner's yes in
  the lead session 2026-12-24, "Yes, update it")**: each build-slot agent works a group of up to 20 features with
  finished specs, from one area and at most two user paths. The group joins in parts that share one path: 5-7 features
  per part, or 3-5 per part for Music's chart and factory paths (a chart-language change, its warnings, golden lines
  and test charts stay in one part). After each feature: an incremental build of the touched targets and that
  feature's own tests. Once per part: first merge the current integ/rolling tip into the part's branch, then run the
  part's user-path test and the area tests, then renew the generated lists in a separate last commit. Another agent
  converges the part on that final commit (the lists commit). Before the part joins, it names every golden-song or
  golden-state change it intends (song or file, and line). A golden change that no part named is red (decision 446,
  A9). A group shares one subsystem and has files disjoint from the other slots' groups, and no feature in it waits
  on another slot. Features that need a spec (see the working rule
  above) get the Spec Kit skills, one specs/ directory each and the checklist review; commit after every logical step.
  It works on one group branch (`feat/mg-AAA-BBB-<area>`) and builds and tests incrementally. It runs the targeted
  tests of cycle-time rule 2 after its final `git merge main` and reports per feature. The lead merges the group once and records every id
  in it from one batch gate. Size each group to finish in about 4-6 h. Cycle-time rule 7 still splits a single
  oversized feature. Lesson 2026-12-05: Round 6 agents were briefed one feature each. That repeated slot set-up, cold
  builds, main merges and full test runs for every feature and cut throughput well below Round 5.
- **Cycle-time rules (owner, 2026-12-04; items 1-5 and 7-9 approved, item 6 rejected)**:
  1. The batch gate runs in its own worktree on a pinned commit (`cmake -P cmake/gate.cmake` with `-DGATE_WORKTREE=ON -DGATE_COMMIT=<rev>`); merges to main
     continue while it runs.
  1a. Rolling joins (decision 446): parts join integ/rolling one at a time. Before each join, a merge-tree check runs
     the part against the tip and against every other queued part. After each join, the pre-gate check runs in a
     second build tree. If a part turns the check red (red after its merge, green at the merge's parent), a revert
     commit on the integration branch takes it out, naming the part, the red test and the merge. The group's agent
     fixes the part on the part's own branch, and the part rejoins with a fresh merge within 24 h of the revert
     commit. Otherwise its ids go back to the ready queue with the revert named in their ledger notes. main moves
     only to a gated commit.
  2. Owner 2026-12-07 ("Yes, targeted tests"), amended by owner decision 96 (2026-12-14): after their final
     `git merge main` agents run targeted tests through the test pool: (a) each feature's own tests (the feature
     regexes), (b) the tests of every area they changed (tests registered from the touched tests/ subfolders, plus
     the CLI, MCP and studio suites when src/cli*, src/mcp or src/studio changed). When the change touches tests/,
     cmake/ or CMake files, they also run (c) `ctest --preset agent-ninja-product`, the gate's product guards. They
     no longer run `^(governance|docs)\.`. The gate runs the product guards; CI runs the whole suite, `history` and
     `full` included, until phase 2. If gate failures rise clearly above about 20% over the next two days, go back
     to the full agent run. Also (d) the part's user-path test, through the real binary or the offscreen window
     action, checking the text the person sees, and, where the part books a send or writes stored state, killing
     after that step and restarting (nothing sent twice, the answer back or named, nothing older written back). It
     runs once per part before the part joins and then stays in the gate tier, so every later gate runs it. A slow
     one is split or made faster. A flaky one becomes a fix item. A part may join with it quarantined (known-flaky
     line plus fix id), but no feature of that part is recorded as passed until the test is fixed and green in a gate
     (decision 446).
  3. The lead skips local re-verification when a branch already contains current main and has a green full-suite
     log; the gate is the backstop.
  4. A spec or plan edit that changes no FR/SC id gets a wording note (`mg_ledger wording`) instead of a re-gate.
  5. Batch gates run on a schedule (about every 2 h), not when everything is ready. Lesson 2026-12-04: MG-621/638/639
     sat merged but unrecorded for hours because a fixed gate failure was not re-gated while more branches were
     merged. The moment a gate failure is fixed, re-gate that commit in a gate worktree and keep merging meanwhile;
     at every notification, if no gate runs and main has unrecorded merged features, start one.
  6. A failing batch gate still blocks the whole batch (per-feature recording despite unrelated failures rejected).
  7. Features estimated over 3 h are split; the largest are scheduled first.
  8. A change to a passed feature becomes a new MG ID (or next round), never a reopen.
  9. sccache with one shared cache dir across slots, installed by hand by the owner; the build never downloads it.
     Owner 2026-12-05: active for local Ninja builds (`windows-msvc-ninja` presets, MIDIGENESIS_SCCACHE ON); the
     shared cache lives in `<main>/.sccache` (gitignored, used by every slot, worktree and gate); the VS
     `windows-msvc` preset stays for the IDE.
- **Throughput rules (owner, 2026-12-04 evening, all five approved)**:
  1. Tooling first: every build slot goes to the C++/CMake tooling batches (MG-838..869), ledger/gate pieces
     (MG-838..842) first, then the check batches. No new Round 6 product features or product chores start until the
     tooling is complete; ones already running finish. MG-866 (needs 12 product features) is deferred; MG-869 was
     pulled forward by the owner on 2026-12-05 ahead of MG-866 (which still waits on its product predecessors) and
     split into MG-869, MG-869b and MG-869c (lead, cycle-time rule 7).
  2. Five build agents (not 6-8), still `-j 8` below-normal; doc-only agents unchanged. Superseded 2026-12-05 by the
     slot rules below (owner approved C): 6-7 agents with a build token.
- **Slot rules (owner, 2026-12-05)**: (A) when the priority lane has fewer ready items than free slots, fill the rest
  with the next lane's items on disjoint files; the priority lane still takes each slot that frees up first. (B) Stagger
  agent starts by about 20-30 min so build phases do not collide. (C) Run 6-7 agents, but at most 5 concurrent
  `cmake --build` or full `ctest` runs: agents run them through the machine-wide build token
  (`cmake -P cmake/build_token.cmake -- <command>`, tokens under `.claude/worktrees/build-tokens/`, released when the
  process ends; `-DMODE=try` returns 2 when all are taken so the agent keeps doing Spec Kit work). `-j 8` stays
  (normal priority since 2026-12-20); gates take no token and keep priority. Owner 2026-12-06 ("do number 2"): while a gate runs, agents get only
  3 of the 5 tokens (the gate holds `gate.lock` in the token folder and never waits; agents already holding token 4
  or 5 are not preempted; `MG_BUILD_TOKEN_GATE_SLOTS` overrides the 3; enforced by chore C12). Owner 2026-12-07
  ("approved", build engineer's test-token proposal): once `build/test-token-pool` is merged and gated, the token
  folder has two pools: 4 build tokens for `cmake --build` (including scripts that build before testing) and 3 test
  tokens for `ctest` runs (`-DPOOL=test`); while a gate holds `gate.lock`, builds get 3 and tests 2; holders are not
  preempted. Until then the 5-token rule above applies. Owner 2026-12-20 (lead session, "6 tokens at -j 5 (Recommended)", build engineer's measurement: 24 cores, 32 threads, 64 GB): the build pool has 6 tokens and agent builds use `-j 5` (30 compilers, the same CPU as 4 x `-j 8`); while a gate holds `gate.lock`, builds get 4 of the 6; the reserved critical-path token is the 6th, so other agents use at most 5. This replaces the 4-token and `-j 8` build figures above; ctest keeps `-j 8` and the 3-token test pool. Reserved critical-path slot (owner 2026-12-18, lead session: "yes, add the reserved critical path slot"; lesson: the MG-3709 selection run waited about 20 minutes behind four full rebuilds started after a gate merge): one of the 4 build tokens is reserved for the critical-path agent the lead names; other agents use at most 3. Under rolling joins it is held by the integration builder's check after each join (decision 446). A critical-path agent builds only the targets it needs (`--target ...`), not the whole preset. Agents off the critical path do not merge main mid-chain; they merge just before their gate. Agent builds and tests (owner 2026-12-05, Ninja + sccache), from the
  slot root: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset
  agent-ninja-release` and the same wrapper for `ctest --preset
  agent-ninja-release` (outputs in build/windows-msvc-ninja/Release; msvc_env loads the developer environment).
  Gates move to the Ninja presets only after one batch gate has passed on VS with the Ninja merge in place.
  Priority lane after MG-869 (owner 2026-12-05): repo cleanups and
  documentation updates, then product features.
  One integration builder per batch (owner decision 216, 2026-12-17, R9-39: "Yes, change the slot rules"; confirmed in
  the lead session, "yes approved"): each batch has one integration build agent (the lead's integration slot, or one
  agent the lead names). Only it merges the batch's branches into the integration branch, builds it, runs the targeted
  tests and publishes the drop; it also does the rolling joins of cycle-time rule 1a, the check after each merge and any revert commits (decision 446). Each drop is a read-only folder per commit (`MidiGenesis-tmp/build-proto-<sha>/` with
  SHA256SUMS); `build-proto-LATEST.txt` is updated only after its sums are written and checked. The other agents never
  build the integration branch: they use a drop's binaries read-only and build only their own branch in their own slot
  (a private build tree that no other agent, gate or drop reads). Build and test tokens and their counts are unchanged.
  3. Gate ctest reruns a failure once (`--repeat until-pass:2`); a test that passes only on the rerun goes to the run's
     `known-flaky.txt` and gets a follow-up fix (RUN_SERIAL, timeout or isolation). A test that fails twice still blocks
     the batch (cycle-time rule 6 holds).
  4. No plan amendments mid-stream: collect them and apply once a day in one window between gates, with the
     governance/migration test fixes in the same change.
  5. A helper agent does routine lead work: ledger records and report regeneration, research/paper merges, ROSTER
     upkeep and post-merge governance/docs runs; ledger writes stay serialized through that one helper. The lead keeps
     merges, gates and assignments.
- **Schedule rules (owner, 2026-12-05, PM's four proposals adopted)**: (1) features whose only open predecessor is
  MG-769 are pre-built now (specify..implement, tests on dev fixtures, divergence note); pass still needs the
  frozen-build run after MG-769, in bulk through MG-786 where possible; MG-776 uses a synthetic stand-in and never
  reads out/r6-holdout before MG-769 passes. (2) Pipelined Spec Kit: a successor runs specify..tasks once its
  predecessor's contracts and plan are fixed; implement waits until the predecessor is reported done. (3) MG-753 runs
  beside MG-742 (the located-finding schema is frozen in MG-725); the dependency edit goes in the amendment window.
  (4) Doc-only slots take features with no C++. The PM's ranked queue is `.claude/worktrees/pm/ready-queue.md`.
- **Warm build slots (owner, 2026-12-03)**: build-heavy agents work in persistent slots
  (`.claude/worktrees/slot-1..8`) instead of fresh worktrees, so their builds are incremental. The lead prepares a
  slot with `cmake -P cmake/msvc_env.cmake -- cmake -DSLOT=N -DBRANCH=<branch> -DCONFIGURE_PRESET=windows-msvc-ninja
  -P cmake/agent_slot.cmake` (no `CORE`, see B6; owner 2026-12-05 Ninja + sccache), spawns the agent without worktree isolation and
  tells it to work only in that slot's absolute path. After merging, the lead runs `cmake -DSLOT=N -DACTION=release -P
  cmake/agent_slot.cmake` (its default pre-merge check is `mg_ledger premerge`) and deletes the branch; the slot and
  its build trees stay (`-DACTION=list` shows the slots). `CMAKE_SUPPRESS_REGENERATION`
  is ON in the presets, so builds never re-run CMake by themselves: re-run `cmake --preset ...` after changing any
  CMake file (the gate, CI and `cmake/agent_slot.cmake` configure explicitly).
- **Interrupted agents must be resumable (lesson 2026-12-03)**: three agents stopped on a usage limit. One was in
  the middle of `git merge main` and two had uncommitted edits. Their agent IDs were lost when the lead's context was
  compacted, so fresh agents had to work out the state again. The limit had also cleared long before the reset date
  the error message gave. So:
  - Agents commit work in progress after every Spec Kit step and every logical unit, so a stop leaves a clean slot.
  - Agents merge main at the start or right before finishing, resolve the whole merge in one go and commit it at
    once; a merge is never left open while building or testing.
  - The lead keeps `.claude/worktrees/ROSTER.md` (gitignored) current: one line per running agent with agent id,
    slot, branch, feature, stage and start time. The lead updates it at every spawn, report and failure, and reads it
    after a compaction to resume agents with SendMessage instead of starting fresh ones.
  - When an agent fails (limit, crash), the lead records the slot state in the roster immediately (`git status`,
    MERGING or not, last commit). It retries a limit failure at the next natural checkpoint instead of waiting for
    the date in the error message.
- **Heartbeat for silent stalls (lesson 2026-12-05)**: the last tooling agent (MG-867) reported "waiting on its own
  background work" after that work had already ended; nothing ran in its slot and nothing woke the agent or the lead
  for about 8 hours, until the owner asked whether something was hung. The lead is only re-invoked by notifications,
  so:
  - While agents or gates run and no other wake-up is certain, the lead keeps one background heartbeat (`sleep 1800`
    as a background task, renewed each time it fires).
  - At every heartbeat and notification the lead checks each running agent's slot: last commit time, `git status`,
    and whether its ctest/cmake/cl processes are alive. No commit and no live process for 45 minutes means stalled:
    resume it at once with SendMessage (commit WIP, stop waiting on dead background work, rerun in the foreground).
  - Agents never wait on a background build or test without a bound: long steps run in the foreground or with
    `ctest --timeout 900`, and a step hung for 30 minutes is stopped and reported instead of waited on.
- **At most 10 remote branches during active development** (owner 2026-12-10, PM session 19:04 EST: "why are there 30 branches on github? ... we should have at most 10 branches during active agent developemnt if the agents are pushing to github"; confirmed in the lead session, "Yes, add it"). Agents push only to their own feature branch; the lead deletes each branch from GitHub right after it is merged; batch branches are folded into one candidate branch per gate instead of being pushed separately; the remote branch count is checked at every heartbeat. Permanent branches (main, research/paper, platform/macos-arm64) and branches of running paid lanes are kept until their lanes end.
- **Keep the Mac busy** (owner 2026-12-10, PM session ~19:18 EST: "remember to keep the mac busy and checking at every hearthbeat, this will keep the mac working"; confirmed in the lead session, "Yes, add it"). At every heartbeat the lead and the PM read docs/lab/macos.md on platform/macos-arm64, post each new gate candidate and merge sha there as the Mac's next build target, and post a replacement target before deleting any branch the Mac builds. A Mac with no new post for a heartbeat gets a new task posted at once.
- **Overnight standing authorization** (owner 2026-12-10 ~22:06 EST in the PM session and ~22:40 EST in the lead session: "keep working all through the night, use your best judgement for things, dont stop to prompt me ... do this uninterrupted without pausing for me to make choices or approvals. remember this"; owner in the lead session ~22:50 EST: "edit claude anyway"). During unattended runs the lead asks the owner nothing: CLAUDE.md lesson wording, deviation items with research rulings, merges and gates proceed on best judgement, each recorded as a lead decision under this authorization and reported in the next summary. Real blockers (spend above approved caps, tags, releases or publication, destructive git, evidence or holdout deletion, credentials, frozen-record rewrites) park only that item; everything else keeps moving.
- **Never hold work for an answer (decision 449, owner 2026-12-24 09:20 EST, PM session: "it looks like engineering
  and development stopped early last night with prompts for me, why? learn the lesson and commit it to claude, to not
  stop all work when theres available budget on the usage and work in the backlog and ledger, learn this learn
  lesson"; owner's yes in the lead session, "yes add the lesson and push it")**: when usage budget and ready ledger
  work exist, never stop or hold work to wait for an owner or PM answer. Take the recommended option, record it as
  reversible, keep the slots full, and ask only in the summary. A pacing question is never a reason to hold the load
  below the token-budget rule. Lesson: on 12-23 from about 21:22 the lead held the agent count while a pacing question
  waited, and groups 2-6 sat ready, specs written but not built, for about 10-12 hours.
- **Two lanes always move in parallel** (owner 2026-12-11 ~13:29 EST, PM session: "are research and engineering both idling?
  why are we working towards the documents audit and engineering towards the next gate? learn the lesson and remember it
  and commit it to claude"; confirmed in the lead session, "yes, add it to claude and push"). The document audit (two-reader
  discovery, steer.md §11) and engineering's gate path are separate lanes. The audit runs as a side lane: research's readers
  plus at most one engineering reader agent. The lead's main line stays the next gate: fixes, the gate run and records. The
  PM never moves a session's main line onto the PM's current topic. At every heartbeat the PM checks that each session's
  main line is active (a gate running or being fixed; research reading slices) and restarts an idle lane at once. Lesson:
  on 12-11, from about 12:40 to 13:30, the PM pointed both sessions at the audit; the G-R8-3 fixes waited for the window
  reset, no gate ran, and research waited.
- **Keep CI green**: GitHub Actions (`windows-ci`) must keep building and passing on main. After pushes, check
  `gh run list --branch main` at the next natural checkpoint and fix failures in a scoped commit; never wait or
  block on CI before continuing work.
  A test that passes locally and fails in CI is first recorded as a CI fault. If the fault isn't explained within
  24 h, it becomes a code-fault item. Each repair names the finished feature and the audit line it closes (decision
  446, A11).
- **Clean up after agents**: once an agent's branch is merged into main, remove its worktree
  (`git worktree remove`) and delete its branch (`git branch -d`), after verifying it is merged and clean.
  Owner 2026-12-05: keep `.claude/worktrees` cleaned up continuously, not in batches. After every merge, release
  the build slot (`-DACTION=release`) and remove the doc-only `agent-*` worktree and its branch. At every heartbeat,
  remove any worktree whose branch is merged and clean, then `git worktree prune`, and delete old build/gate logs.
  Keep the slots, gate, pm, research-paper and build-tokens folders. Never touch out/r6-holdout or its backup.
- **Freeze transition (owner 2026-12-08 ~20:50 EST, steer.md sections 8-10, fdf1e160c)**: "Orchestrate all steering,
  engineering coordination, scientific readiness reviews, final gate reconciliation, MG-769 freeze, and experimental
  execution through your existing PM session." The PM session is the single coordinator until evidence closeout: it
  sends scoped briefs (owner, input SHA, scope, prohibitions, evidence, acceptance) and the other sessions act on them
  without separate owner prompts. No new features, Round 8 or prep branches before the paid window closes and the runs
  of record exist. Owner amendment 2026-12-09 (~16:25 EST, PM session, OD-R8-16; confirmed in the lead session, "Yes,
  amend it"): "i want to begin executing this plan immediate after the freeze, i want the runs to go on in parralell".
  Round 8 therefore starts once MG-769 is recorded pass, in parallel with the paid runs. Until Sat Dec 12 23:59 EST:
  runs first (owner 2026-12-09 ~17:10 EST, lead session: "resume full working with 6 to 8 agents", replacing the
  earlier cap of 3 Round 8 build agents; the build/test token pools and gate.lock still cap concurrent builds), Round 8 on round8/* branches only with no merge into main, no full gates,
  and quiet windows for E46/E41/E49. Owner 2026-12-09 (lead session, "Yes, apply both"): until the X06 closeout, Round 8
  ledger allocations, binds and records live only on `round8/integ` (a branch-local pending ledger); main's
  `.autonomy/ledger.json` gets no Round 8 change, and Round 8 passes are recorded only after the merge into main.
  Owner amendment 2026-12-09 (~20:45 EST, PM session; confirmed in the lead session, "Yes, amend it"): "round8 can merge
  into main after the experiments are done, while the midi run is happening. so focus on finishing the epxeriments plan and
  completing those runs first, so we can merge ronud8 into main and start gating again". The paid lane runs all evidence
  first (RP-031 stage 2, then the supplement blocks R-1..R-6 back to back, the 35 non-quiet offline entries beside them,
  then one quiet window for E06/E29/E41/E46/E49 with nothing else on the machine) and the MIDI lane after it. Once the
  experiments are done (RP-031 stage 2, R-1..R-6 and all 40 offline entries recorded, E43/E63 not_run holdout_sealed,
  with research's verdict that its last evidence line has ended), Round 8 merges into main through batch gates while the
  MIDI lane runs: the round8/integ pending ledger moves into main's ledger and Round 8 passes are recorded from main
  gates. From that point this replaces the "no merge into main", "no full gates" and "main's ledger gets no Round 8
  change until X06" rules above. Gates and builds never touch the frozen bin-root, the freeze worktree, the reserve-build
  binary or the MidiGenesis-out run folders; the MIDI lane uses the bin-root binaries only.
  Owner amendment 2026-12-10 (~13:20 EST, PM session: "use key 5 to run a five dollar pilot, we need the steering get
  development and all branches consolidated so we start gaating again", then "Now, beside the runs (Rec.)"; confirmed in
  the lead session, "Yes, amend and start"): Round 8 consolidation into main starts now, beside the paid runs, instead of
  after the experiments. round8/integ, integ-next and the other round8/* branches merge into main through batch gates; the
  round8/integ pending ledger moves into main's ledger and Round 8 passes are recorded from main gates. Gates and builds
  never touch the frozen bin-root, the freeze worktree, the reserve-build binaries or the MidiGenesis-out run folders, and
  they pause during quiet windows (E13, E06, E29, E41, E46, E49). The paid runs keep priority on the machine.
  Stages: last gate, candidate reconciliation (the 12 Round 7 ids, the 97 predecessors,
  MG-890/891/894/895/897 and all MG-898..993, three CIs green on the candidate), measurement containment (steer
  FZ-01..03), certificates A/B/C on one candidate, then one detached MG-769 freeze only on the PM's GO, then per-entry
  release. The gate result, candidate SHA, freeze record, MG-769 pass and first registered run are separate facts.
  Never use real_validation fullsong --dry-run as a no-send probe.
- **Paid key switching (owner 2026-12-09 and 2026-12-10, lesson from the 12-10 key-2 stop)**: owner, PM session ~10:56
  EST: "learn the lesson from this stop and commit it to memor and claude, next time we run into our spending limit for
  key 3, automatically switch to key 4 and repeat the runs to not lose any work"; confirmed in the lead session 11:01 EST
  ("Yes, add it (Recommended)"). Any provider spend refusal ('reached your specified API usage limits', 'Your credit
  balance is too low' or another billing/credit refusal) switches to the next key automatically (2->3->4->5) with no
  owner or PM ask. The driver stops at the first spend refusal, never continues later rows on a dead key, and reruns the
  refused song as the same cell (row, brief, seed, settings, order) on the next key as attempt 2, keeping the attempt-1
  log. Zero-token refusals are operational, not study failures; their worst-case bookings are corrected in the
  reconciliation. Ledger caps are not account balances. The lane stops and reports only when every remaining key refuses.
  Owner amendment 2026-12-10 (PM session 14:58 EST, "7A per-lane keys (Rec.)"; confirmed in the lead session, "Yes, amend
  it"): keys are mapped per lane, replacing the 2->3->4->5 ring switch above. The frozen ring uses key 3, then key 5 only
  after its logged release; P1 uses key 4 only; O, P5 and P2 use key 5. A spend refusal on a lane's last key stops that
  lane: the refused cell is kept and reruns only as the same cell on a later approved key. A 429 rate limit never switches
  keys. No lane writes to another lane's key or ledger. Owner, PM session 2026-12-10 17:56 EST ("learn the lesson, remember the lesson and commit it to claude, keep the keys and pai runs moving when they are queued"; confirmed in the lead session, "Yes, add both"): no paid key sits idle while its lane has approved, queued work. Each lane's next line (protocol, package, GO, deviation item) is prepared while the current line runs, and drivers chain lines automatically under standing GOs. At every heartbeat the lead and the PM check each key's lane log; a key with queued work and no send for 20 minutes is restarted at once, or the blocker goes to the owner at once. Deliberate pauses are short and logged with a restart time. Lesson: on 12-10 key 3 sat idle about 3 h (14:37-17:42) under an existing standing GO and key 5 about 2 h after lane O ended, because the next line was prepared only after the previous one ended.
- **Token budget (owner 2026-12-10, lesson from the 12-10 pace)**: owner, PM session 12:19 EST: "learn the lesson, remember
  the lesson and commit it to memory so we dont hit 5 hour session limits"; 12:21 "yea update claude too"; confirmed in the
  lead session 12:22 EST ("Yes, add it"). The 5-hour plan window is shared by every session. At every heartbeat and before any
  large task, the PM and the lead check usage with `mcp__ccd_session_mgmt__get_usage` and compare the percent used with the
  time elapsed in the window (about 20% per hour is sustainable). If the projected use reaches 100% before the reset, cut
  agents in both sessions at once (on 12-10: 3 engineering and 2 research agents, the paid-run and T6 critical path keeping
  priority) and tell the owner the numbers. This overrides the 6-8 agent rule while the budget is short. Briefs and reports
  stay short and point to files rather than pasting them.
  Owner amendment (lead session 12:24 EST): "the rule should try to target 100% usage, not just make cuts, it also needs to
  keep agents working to maintain full usage". The aim is to use the whole window, reaching about 100% at the reset, not
  to stay under it: when the projected use at the reset is clearly below 100%, add agents back (resume paused ones from
  ROSTER.md first, then the ready queue) until the projection is near 100%; when it is above, cut. Re-check at every
  heartbeat and adjust both ways, so agents keep working and no usage is left unspent at the reset.
  Owner, PM session 12:26 EST (confirmed in the lead session 12:34 EST, "Yes, extend it"): "use agents effiencinty and
  intelligently to achieve 100% usage on the 5 hour windows. dont just cut agents, also make sure we are working on things
  and backlog to keep the system progressing and research flowing with the 100% usage target". So: spend the window on
  the highest-value ready work (paid-run and T6 path first, then the ready backlog: paused agents, queued ids, open
  research asks); match the work to the budget rather than idling, and keep research's requests answered so its lane
  never stalls on engineering.
  Owner, PM session 12:58 EST (confirmed in the lead session, "Yes, add it"): "if we are at 40% usage with 4 hours left,
  why did research just add new agents, that will make us hit the session usage limit early. learn the lesson, remember it
  and commit it claude". Pacing decisions use the required pace = (100 - used%) / hours left, from `get_usage`, against
  the slope of the last 30 minutes or more; never a window of 15 minutes or less, and never the whole-window average.
  Add agents only when that slope is clearly under the required pace (at least 3 points per hour), one agent at a time,
  waiting a heartbeat to see the effect. Cut at once when over. Count the PM's own heavy drafting as load: while it
  runs, no session adds agents. When unsure, hold.
  Owner, lead session 2026-12-10 ~13:35 EST ("remember this, learn the lesson and commit it to claude"): "the tokens
  pace needs to consider the total usage already used. adding a new agent now is not a good idea bc we have already used
  so much. we need to pace". Lesson: at 13:32 the lead added an agent from a 34-minute slope of ~10.6%/h under the
  ~17%/h required, with 44% already used and 3h18m left; it was stopped. The total already used comes first: add an agent
  only when the used percent is clearly behind the elapsed share of the window (for example under 35% used at the
  half-way point), never from a quiet slope alone. Once a large share is spent, hold the agent count and pace the rest;
  a new task goes to an existing agent or the lead, not a new agent.
  Owner, PM session 13:38 EST (confirmed in the lead session, "Yes, add it"): "the only exception for extra agents is
  for the fsteering rounds, that is slloerd, remember this snd learn the lesson and commit to claude". Exception: steering
  rounds (the steer.md §13 exchanges) may use extra agents in engineering and research to prepare their inputs, even
  when the total used is ahead of the window's share. The count returns to the paced level when the round is committed. Owner, PM session 2026-12-10 15:17 EST ("are we working hard enough? looks like we might be under utilizing the usage. learn the lesson, remember it and commit it claude"; confirmed in the lead session, "Yes, add it"): the pacing check is two-sided at every heartbeat. When the total used is clearly behind the elapsed share and the 30-minute slope is under the required pace, add agents in both sessions at once, several in one step when the gap is large. After a steering round or other burst, re-plan the count against the window right away: the paced level is what the window needs, not a minimum.

## Round 3 Studio 2.0 rules
- Single durable Song Workspace Service for manual edits, MGL, agents, workbench, CLI and MCP. Persistent revision and branches, atomic validated commits, lock checks and stale revision refusal. No competing mutable scores. Preserve old .mgproj import/export and support a project directory plus portable archive.
- Save prompts/assignments before requests, reserve budget durably, persist every validated musical output/candidate/proposal/decision before display; periodic 10-second checkpoint default. Pause potentially billable work on save failure. Do not auto-resend uncertain requests or automatically contact providers on reopen. Raw transcripts opt-in redacted DPAPI encryption, excluded from portable archive by default; deletion must not remove musical work. Exception (owner decision 474, 2026-12-28): a paid AI answer may be kept as a plain-text file before it is shown, so that a crash or a closed window does not lose it. This covers exactly three kinds: the answers of Compose with Claude (`compose-plans`), of Claude Code (`claude-cli`, with the raw output stream of a stopped send) and of the Claude API in the AI verbs panel (`claude-api`). Each kind lies in the application data folder outside the song, so no portable archive or song backup holds it. It holds the answer only, as it came; the program adds no key, credential or request to it. It stays until the person deletes it. The privacy guide names its folder and how to delete it. Deleting it never removes musical work. Any other text kept this way needs a new owner decision. No credentials in workspace.
- Owner amendment 2026-12-01: role tasks offer Claude and local Qwen a curated per-role subset of the MCP musical tool
  registry (read/analyze/propose only, at most 20 strict tools) via the provider factory tool loop; tool changes are staged
  proposals only; no shell/network/file/code tools; measure plan-only vs tool-use (MG-375) before claiming benefit.
- Guided, collaborative, autonomous modes; autonomous works on a draft branch, explicit user promotion. Provider per role, common consent/budget/privacy/audit pipeline; offline default and no silent fallback. Durable task DAG, real provenance, no invented progress. Preserve existing 20 roles, MGL, MCP and generation/evaluation engine.
- Qt Widgets, AI-first and professional workspace modes; custom multi-track color-coded piano roll with active-track editing, ghost layers, noncolor cues, accessible keyboard equivalent, raster fallback and measured optional GPU acceleration. Research HCI/DAWs/AI co-creation, verify fault injection, usability and performance; no fabricated listening or human evidence. Read the active AutoCreator in full.
- Do not re-append the 280 entries. Preserve prior records and round-specific reports; if MG-301 is pending use its archived spec and scope (first 301 entries) for final reconciliation. If concurrent agents have unpublished work, coordinate and merge without overwriting their valid evidence; lead serializes ledger writes.

## Build
```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
```
Qt-free core proof: `cmake --preset windows-msvc-core` + `windows-msvc-core-debug` build/test presets.

## Spec Kit
Spec Kit 1.2.4, Claude integration, Python scripts (`.specify/scripts/python`). Skills:
`/speckit-specify`, `-clarify`, `-plan`, `-checklist`, `-tasks`, `-analyze`, `-implement`,
`-converge`. One `specs/NNN-mg-XXX-slug/` directory per feature.
**When to use Spec Kit (owner 2026-12-17, lead session: "in the future, all features need spec files, remember this";
this narrows decision 97)**: every feature with an MG id gets its `specs/NNN-mg-XXX-slug/` folder through the full Spec
Kit workflow before merge (bind the MG id with `mg_ledger bind`, then specify, clarify, plan, checklist with every item
reviewed, tasks, analyze, implement and converge, through the Skill tool; never scripts that write spec artifacts
directly). A feature built as a focused diff without spec files is not accepted, and mg_ledger is not bypassed for missing
specs. Routine fixes, refactors and documentation that carry no MG id need a focused diff and relevant checks only.
Lesson 2026-12-17: 16 gated F-programme features had no or partial spec folders and could not be recorded; the specs were
written afterwards.
Owner amendment 2026-12-09 (steer.md 11.10 Q5/Q6, owner: "Align to 11.10 (Recommended)"): the canonical `specs/NNN-…`
folders stay the home of specs. The manual holds a read-only shadow projection of them. Any change to Spec
Kit output (for example writing needs pages or temporary spec folders) needs a pilot and a separate owner amendment, and
the constitution's canonical-folder rule is reviewed then. Spec files have one home: `specs/NNN-…` (until an owner-approved pilot moves them into the manual). The manual reads them in place at build time; rendered output stays in the build folder and is never committed, and no spec file is copied or mirrored elsewhere (owner 2026-12-10, PM session 15:14 EST "Yes, make it explicit": "i dont want to copy spec kit files into two places, that seems redundant"; confirmed in the lead session, "Yes, add it"). Retiring spec folders (MG-1086 replacement, owner decision 97): After X06 migrate every live reader. Retire passed and
explicitly superseded spec folders in two or three ordinary commits grouped by reader, using the same product batch gate.
Record each pre-cut parent in the deleting commit message and recover paths and hashes from its diff and parent. No
100-folder limit, separate signatures, extra gates or tags. Preserve open, blocked, parked, registered, unresolved and
protected folders.
**Review checklists before implement, not after the gate (lesson 2026-12-03; applies to specified work)**: Round 5 agents generated checklists
but left every item `[ ]`. `mg_ledger set ... pass` refuses unchecked items, and editing spec.md/plan.md after the gated
revision makes the evidence stale, so 23 of 27 gated features needed spec fixes and a second gate. Every feature agent
therefore evaluates each checklist item against spec/plan/contracts right after `/speckit-checklist` and before
`/speckit-analyze`. It ticks only items that are really met, fixes the spec or plan for the rest (contradictions
between FR and Clarifications, undefined terms such as "fair share" or "the test set", Given/When/Then missing for
a story, evidence logs not named, unstated privacy/no-resend/no-silent-switch rules), and reports 100% ticked
before the branch is merged. The lead checks `grep -c "\- \[ \]" specs/<feature>/checklists/*.md` is 0 at merge.
Generic requirements.md items: product-facing names (CLI commands, MCP tools, diagnostic codes, test names) and
constitution-mandated constraints (Qt-free core, `python -I`) are not implementation details; internal function or
class names in a spec are.

## Research lead (owner, 2026-12-02; this section is owned by the research session)
- Section ownership (owner, 2026-12-03): CLAUDE.md serves both sessions. The research session edits only this
  section; engineering edits every other section. Each change is a small commit touching CLAUDE.md alone, reaching
  main between gates. A change needed in the other side's section goes to that session as a message.
- A separate research lead session studies how AI (in-app Claude API and local Qwen, and Claude Code over MCP/CLI)
  uses MidiGenesis to make strong songs and albums as MIDI. It develops strategies and plans for engineering to
  implement, including the full-song and album production strategy with Claude and Qwen.
- Research never implements product changes (no src/, CMake, presets, tests, specs or MG IDs). It runs the existing
  binaries, writes measuring scripts, MGL test songs, listening sets and write-ups under `docs/lab/` (large audio in
  the gitignored `out/`), and sends proposals with evidence and acceptance criteria to the engineering session.
  Proposals stay backlog until the owner starts the next round.
- Research uses parallel subagents for independent experiments, commits and pushes its docs per task, spends no
  provider budget without a new owner-approved cap, and leaves in-flight engineering files and LM Studio runs alone.
- Blind A/B listening: randomized order, answer key kept outside the listening folder, metrics treated as guards
  rather than quality judgements.
- Keep research agent slots full (owner, 2026-12-03): run every independent research ledger feature in parallel
  (one agent per claim, disjoint files), refill at every agent notification, and never sit idle while
  `docs/lab/paper/ledger.json` has open features. Doc-only research agents are not bound by the engineering
  build-slot cap.
- Offload findings to engineering (owner, 2026-12-04): as research runs and new findings arise, hand each verified,
  actionable finding to the engineering session right away as a task: the finding, evidence (file:line, numbers, report
  path on research/paper), the proposed change, an acceptance test and a suggested placement (chore now, new Round 6 MG
  id, or owner decision). Add Round 6 items to the plan generator too, and reflect landed commits in the paper's post-pin
  table and `docs/lab/round6/paper-code-mismatches.md`. Research still never implements product changes.
- Stay busy while waiting (owner, 2026-12-06: "stay busy, start work on other things while waiiting"): when a task
  waits on engineering shas, gates or the candidate SHA, list what is blocked and start the next unblocked research
  task in the same turn (paper narrative, Round 7 draft, reproduction plan, limitation wording, literature). Never end
  a turn only to wait. Pick up pending verifications when their shas arrive. Freeze, no-peek and role limits still hold.
- Before asking engineering to merge research commits that touch the plan generator or other governed docs, run
  `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` against the merged result (lesson 2026-12-06:
  a generator rule change dropped recorded predecessors of MG-728 and failed gate BL). Run it only through the build
  token (owner 2026-12-06: "tell research not to run governvnsce and doc checks eithout taking  b build token"), at
  normal priority (owner 2026-12-20 in the research session: "yes, update the CLAUDE.md priority line to normal"):
  `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- ctest ...`, with `-DMODE=try` to keep doing
  doc work while every token is taken.
- PDF cache (owner 2026-12-06): `docs/lab/pdf` holds all cached PDFs (and their text extracts) in one flat folder,
  no subfolders; tools write there flat (`downloads.py` by basename; `build_sources.py` refuses a nested folder).
  Give new files unique names (a claim or topic prefix in the name, not a folder), and update references when a
  file moves. A private copy of the PDFs is kept in the private GitHub repo MG-doc.
- Steering through the PM (owner 2026-12-08): all steering runs through the PM session under steer.md §10. Research
  reports to the PM (owner 2026-12-09: "resume full working with 6 to 8 agents", doc-only agents, no builds or tokens during the runs). It keeps its own verdicts: certificate B on the exact
  candidate SHA, the FZ rulings and the run-readiness matrix. Approvals are still relayed verbatim with the time.
- Never look idle (owner 2026-12-11 13:30 EST, relayed verbatim by the PM: "are research and engineering both idling? why
  are we working towards the documents audit and engineering towards the next gate? learn the lesson and remember it and
  commit it to claude"). Lesson: research ran one or two background agents and ended its turns while they worked, so the
  session showed "waiting for input" and looked idle. Research's main line (now the documents audit) runs back to back
  in parallel with engineering's gates: the next batch is launched in the same turn the last one lands, the lead itself
  works an unblocked item (a ruling, a check, a merge request, a draft) instead of ending a turn only to wait, and the
  agent count is paced by the token-budget rule toward about 100% of each window, not held at one. Questions go to the
  PM at once; everything else is decided on best judgement and recorded.
- Don't prompt the owner for simple requests (owner 2026-12-16, research session: "yea automtically do this kind
  of stuff from now on, dont prompt me for simple reuqests, remember this and commit it to claude"). Routine, reversible
  research work proceeds without asking: reading and reviewing Codex or steer-dialogue answers the PM copies to files
  outside steer, replying to peers, reviews, rulings, records and agent batches. Research still never opens steer.md or
  STEER.md itself, and still asks the owner for spend, holdout access, frozen-record rewrites, publication and other
  real blockers.

## Resume
Read `.autonomy/ledger.json` → `current` feature and `next_action`, the latest
`.autonomy/checkpoints/*.md`, `git log`, then continue that feature.
