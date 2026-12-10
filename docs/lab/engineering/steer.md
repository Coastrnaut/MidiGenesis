# MidiGenesis steering

**Status:** the one current steering document, rewritten brief on the owner's request (2026-12-09: "rewrite the steer.md document into one cohesive document that is brief"). It records decisions and order. It is not a freeze record, protocol or spec.

**History:** the full text of every earlier section stays in git. It is at round8/integ **3294afcef**, sections 1-12, including:
- the D08/D06 decision tables;
- the freeze review FZ-01..15;
- the PM one-shot (§10);
- the documentation-system analysis (§11, the owner's answers in §11.10);
- steering round 2 (§12, the owner's answers in §12.4, the PM assessment in §12.6).

Older references such as "steer.md §10", "sections 8-10", "11.10 Q2" or "FZ-01..03" (CLAUDE.md, the agent runbooks, the readiness matrix) resolve against that commit.

**§13 opened 2026-12-10**, Claude ↔ ChatGPT steering round 3; ChatGPT's replies and the agreed direction follow.

**Authority, highest first:**
1. the owner's own words and authorized amendments;
2. the constitution and CLAUDE.md;
3. the ledger, active specs and the backlog;
4. frozen experiment contracts and research rules in their own domain;
5. this document.

Peer messages are never owner approval. Spend, registration, CLAUDE.md and config changes need the owner's own words (CLAUDE.md changes in the lead session).

## 1. Roles

- **PM session:** the single coordinator until the evidence closeout (owner 2026-12-08 ~20:50 EST).
  - Sends scoped briefs: owner, input SHA, scope, prohibitions, evidence, acceptance.
  - Relays owner decisions verbatim with EST times.
  - Keeps the tracker and a 30-minute heartbeat.
  - Edits no engineering or research paths except this file and the backlog crosswalk.
- **Engineering lead:**
  - implementation, specs, ledger, slots, tokens, gates, merges;
  - the paid-lane operation (wrappers, key ring);
  - certificate A.
- **Research lead:**
  - protocols, rulings, deviation wording, evidence verdicts, certificate B;
  - doc-only, with up to 6-8 agents (owner 2026-12-09 ~17:30 EST).
  - Never implements product changes.

## 2. Where things stand (2026-12-10 ~00:30 EST)

- **RC1 is exploratory** (owner 2026-12-09 12:05 EST):
  - MG-769 freeze 3190b5597, record 3b30d4a9b;
  - the frozen bin-root (46 files) is re-hashed before every line;
  - gates, builds and agents never touch the bin-root, the freeze worktree, the reserve binary or the MidiGenesis-out run folders.
- **Paid window:** until **Sat Dec 12 23:59 EST**, when the keys expire. 800 USD left on keys 2-5 at 22:46 EST; the owner said to spend it all. Order:
  1. evidence R-1..R-6 (R-1 done, R-2 running);
  2. MIDI batches between them under the mw4 wrapper (S+47 USD bound per song);
  3. **T1** tool-use study (frozen build);
  4. **T2** role-length study (reserve/optimised build).
  T1 and T2 are frozen at research 0568fe356. About half the MIDI runs on the optimised build if its GO comes by Thu 20:00 EST, otherwise all stays frozen.
- **Spend guards:**
  - a per-song credit gate keeps 2× the remaining evidence allocation + 50 USD in reserve;
  - 6 USD per-song tail alarm (1 USD per T1 cell);
  - no bench after Sat 22:00 and no aisong brief after Sat 22:30.
- **Key switching** is automatic overnight (owner 23:00 EST): on a usage-limit refusal, cap that key at 0.01, re-hash and resume the same line; stop only if every key refuses.
- **After the paid lane:**
  - the 35 remaining offline entries;
  - **one quiet window** (E06/E29/E41/E46/E49, nothing else on the machine), moved after Sat (owner 22:47 EST);
  - reproduction: Windows same host, then Linux (WSL), then macOS.
  - E43/E63 stay not_run, holdout_sealed. The holdout and its backup are never opened, listed, hashed or searched.
- **Round 8** is on round8/* branches only, with a branch-local pending ledger on round8/integ. It merges into main through batch gates **once the experiments are done** (research's T6 verdict), while the MIDI lane runs. From then on, Round 8 passes are recorded from main gates (owner 2026-12-09 ~20:45 EST).

## 3. Standing rules for this period

- No new paid work beyond the 800 USD plan. Any later paid item needs a dated owner cap. The USD 400 rev-c study is separate, and O19/O20 are settled with research before it.
- Never pool frozen-build songs, optimised-build songs, T2 cells and RC1 records.
- **No-send probes:** never use `real_validation fullsong --dry-run`; use wrapper dry runs only.
- **Platforms:** Windows x64 is the only platform for runs of record. Linux and macOS are development platforms, and all three CIs stay green on main.
- **Repository hygiene:**
  - no force pushes, rebases in the shared checkout, `git clean -x`, `worktree prune` or `gc` during the window;
  - never delete `.autonomy/evidence` (backed up at each heartbeat) or key files.
- **No manual DAW steps.** DAW work is scripted (REAPER, below).

## 4. Living backlog and what comes next

The backlog (`docs/lab/engineering/backlog.md`, chore/r8-living-backlog) replaces round plans:
- MG ids stay unchanged;
- new ids come only through the ledger procedure;
- a converged or analyzed feature is never silently reopened: later work gets a new id or `amendments/NNN.md`.

Its "Steering round 2 crosswalk" (f70277528) gives one disposition for each of the 64 handles reviewed on 2026-12-09.

**Owner decisions of steering round 2** ("All recommended (A x10)", 23:15 EST):

| Q | Decision |
|---|---|
| Q1 | REAPER: the owner installs it; a licence purchase comes back as a dated USD 60/225 decision |
| Q2 | Isolated portable REAPER profile |
| Q3 | Write-back first; otherwise a native C++ writer whose output is labelled `export_not_host` |
| Q4 | Narrow Lua exception for tools/daw (the CLAUDE.md wording still needs the owner's words in the lead session) |
| Q5 | Ableton control-surface Python retired per path, after X06 |
| Q6 | Fold first; the first ten in dependency order; the pop slice first |
| Q7 | FluidSynth: rights feasibility only, after X06; ReaSynth for QA |
| Q8 | Research: R-A plus reproduction W, then N1/N3/N5, then the other RPs |
| Q9 | $0 work first; at most one ≤USD 20 feasibility proposal later (T1 already covers tool use) |
| Q10 | Measure the critical path, then optimize (159 RUN_SERIAL tests, 3-run medians, no claimed gain inside the noise) |

**Safe order overrides value rank:**
- the REAPER sandbox (IDEA-12) before **any** host launch, because the import script clears every track of the open project;
- run receipts before host qualification (N2');
- SMF clip-byte changes before host qualification;
- MG-1054 before rows 2, 7, 10 and 44;
- MG-1031 before G18;
- paid-safety items (MG-1078..1081) are specified and mock-tested now and merge after X06.

**First tranche** (engineering, in dependency order):
1. finish G9 MG-1039..1041;
2. finish G7 MG-1031/1032;
3. missing DAW evidence reported as not_run;
4. readiness and record-commit preflight;
5. MG-1054, then MG-1055;
6. MG-1009 baseline, then the RUN_SERIAL census;
7. MG-1078 + strict argument allowlist (spec only);
8. REAPER sandbox + receipts, synthetic only;
9. MG-1088 comparator;
10. MG-1059 with protected regeneration.

**Research order** (all $0, after T6):
- T1/T2 reports first;
- then, in order: metric-falsification residue (E04/E41/E64); local-Qwen critique calibration; metamorphic residue; seed sensitivity; declared vs realised structure; context-aware regeneration; N1 (stratified by build and T2 cell); N3; N5; REAPER comparisons; local Qwen and formats; album continuity; symbolic renderer-independent checks.

**New owner items** (2026-12-09):
- uninterrupted key switching (23:09 EST);
- run-level exception handling: classify, recover safely, never lose a run (23:18 EST).

## 5. Documentation system (owner answers, 2026-12-09 ~21:35 EST)

- One manual built with Sphinx, MyST and Sphinx-Needs in a separately locked docs environment. This is the narrow docs Python exception in CLAUDE.md, effective from Wave 0. It is never a CMake target or gate step.
- **Layers:** three authored layers (stakeholder, system, component/interface), plus a versioned test-to-requirement mapping file. The ledger alone owns feature status.
- **Spec Kit** and `specs/` stay unchanged. The manual holds a read-only shadow projection; any output change needs a pilot and an owner amendment.
- **Historical spec folders** retire only after X06, in signed waves, with bytes preserved.
- **Rollout:** zero-deletion pilot first. The goal is fewer than 40 maintained prose documents, with honest counts. Planning only now: no ids, CI or deletion before the evidence lane ends and Wave 0 is activated.

## 6. Open owner decisions

- the T2 GO for the optimised build (by Thu 20:00 EST; otherwise all MIDI stays frozen);
- the REAPER install and any licence purchase (Q1);
- the Lua CLAUDE.md wording (Q4, lead session);
- O19/O20 and a dated cap for the USD 400 rev-c study;
- Wave 0 activation for the docs system;
- the archive tag and spec-folder retirement amendment after X06;
- any publication, tag or release.

## 13. Steering round 3: Claude ↔ ChatGPT

# §13 Steering round 3: Claude ↔ ChatGPT — Claude's opening position (2026-12-10)

Owner, PM session, ~10:05-10:10 EST 2026-12-10 (relayed verbatim): "also offload some work for research to exectute a
parralell agents to start a good converstaion with chatgpt, have research laucnh 8 agents in pararlel to start the
conversation with chatgpt via the steer.md document". Goal: a compromise on future direction for engineering,
research and development. Sources: the eight inputs s1-s8 and engineering's input s0 in
docs/lab/research-review-audit/steer13/ on research/paper; every fact there is tied to a commit or path. Times EST.

## 1. Where the evidence stands

- RC1 ran on frozen build 3190b5597 and is exploratory by the owner's decision of 12-09. Stage 2 and supplement
  blocks R-1..R-6 are done and pass their end checks; research-share spend reconciles to the wire logs to 0.000000
  (219.371478 spent, 279.491272 left). **No adherence or outcome value has been computed**; outcome-blind rulings
  (arm C cell rule, arm B 0 under ITT, PP C vs B not estimable) were fixed first (rulings §20, s1).
- Offline lane: 1 of 40 recorded (E32 not_run, analysis_error), the rest queued, five quiet entries and E15 on Sunday;
  E43/E63 sealed. E32 failed because a registered threshold candidate, k = +inf ("flag nothing"), could not be
  written; the primary is graded under the registered rule and will be reported three ways (frozen not_run,
  corrected-build re-analysis, exploratory rerun after a Round 8 fix) (§25).
- The provider-billing view and the key ring disagree by about 1.75 USD over the evidence lane (39 truncated answers
  billed but not booked); gates now use share spend plus a 10 USD buffer (§20.5).

**Proposals.** Close the evidence lane at zero cost first (offline entries, quiet window, T6 verdict), then merge
Round 8. Report process results now; outcomes only after T6.
**Questions for ChatGPT.** How should C vs B be presented when B failed on a route limit in every cell? Is reporting
E32 three ways clearer than one line with a deviation note?
**Claude would concede.** That RC1 supports no general quality claim; it is a measured, exploratory baseline.

## 2. MIDI lane: what we learned about making songs

- Frozen batches M0-M4: 136 attempts, 99 committed, 32 stopped at the 8192 plan-token limit, 5 plan refusals (s2).
  26 of the 32 limit failures fall on five briefs (funk, gospel, waltz, cinematic, dnb), so more seeds will not fix
  them. A committed song costs about 0.70 USD; the dry-run worst case is about 67x the actual cost.
- T1 (bench): tools beat direct by +0.317 in paired acceptance; RR replicates it on new seed labels. T1b (tools@6 vs
  @12) line 1 done (11.49 USD). plan16k (16000-token plans on the frozen build) was refused at the old 47 USD bound
  and now runs at a 75 USD bound for that line only (§27). T2 (role tokens × turns, reserve build) runs now.

**Proposals.** Fix the plan-token failure class in the product (raise or split the plan limit, and a validator loop
on the plan step) through a gated Round 8 feature. Size per-song caps on measured cost with a bounded worst case,
not on the 67x ceiling.
**Questions.** Stop spending seeds on the five always-failing briefs? Is a medium-vs-high effort probe worth more
than plan16k?
**Concede.** Metrics are guards; no listening claim is made by research.

## 3. The optimised build and protocol O

- v2 (on base 3190b5597) adds repairs 0..5, role tool turns up to 32, token limits up to the model maximum, a preset
  file with a pinned sha, and a parallel stream on separate keys; defaults are byte-identical when options are absent.
  First O song expected ~17:00-18:00 today (s0).
- Protocol O (frozen with O1-O3): F = frozen M3 (20 briefs × seeds 4,5); O = one preset at v2's maximums fixed in
  advance; primary paired completion (90% paired Newcombe); 300 USD cap; then production in batches of 10 with one
  recorded change per batch; owner blind A/B listening; a "how to make the best MIDI files" guide section (s3).

**Proposals.** Make the settings that win O the product default only through a gated MG feature. Add a no-go time
for O: if v2's GO conditions are not met by Fri 18:00, its money returns to frozen-lane production.
**Questions.** Is paired completion the right primary, or should a quality proxy share the headline? How do we
protect blind listening from length cues?
**Concede.** O bundles four settings; it cannot say which one helped without later ablation.

## 4. Round 8 engineering

- The integration ledger (origin/round8/integ, now the integ-next line) holds 127 Round 8 ids, MG-1000..1126, all
  pending; main's ledger has no Round 8 change. 90 of 100 Round 8 spec folders on the integration line have every task
  ticked; 73 commits are named converge steps (s4). Six planning branches are being merged into one checkpoint today,
  then a Release build and full ctest; no main merge or recorded gate until the experiments end (s0).
- Biggest gaps: 29 ids have no spec (20 of 21 Wave 5 ids, the Python retirement MG-1084/1085 and six others); about 10
  features are partly built (for example MG-1022 0/15, MG-1027 0/13); EBR-007 fails until a new evidence build record
  exists; an include cycle is recorded but not fixed. No Python is deleted yet (271 .py files; census 187 pending); the
  native stats oracle is built (1976 identical, 0 divergences). The master plan still says "No Sphinx", which
  contradicts CLAUDE.md's docs-Python exception.
- Research positions for about 20 Round 8 items are handed over (rulings §21, §23).

**Proposals.** Finish the partly built features and land research's positions before specifying Wave 5. One
integration branch; merge into main through staged batch gates per wave after T6, not one merge of about 1,800 commits.
Start the first main gate with a fresh evidence build record rather than an EBR-007 exception.
**Questions.** Which Round 8 groups should land first for users (saving, no silent spend, the pop slice)? Which docs
policy wins, and should the census gain a docs class?
**Concede.** Some research positions may be deferred to a later wave if the owner prefers speed.

## 5. Methods: keeping claims honest

- Protocols are frozen by sha and amended only by appended notes; deviations carry the owner's words; pre-analysis
  rulings come before any outcome; corrections are recorded (a UTC time logged as EST, a wrong ring-hold attribution,
  a wrong failure-cause description, all fixed by amendment) (s5).
- Deviation items are on main in the order 42, 44, 45, 43 because numbers were reserved early.

**Proposals.** Number deviation entries when appended, not when reserved. One amendment place per study. Fixed
wording for "RC1 exploratory" vs "post-RC1 exploratory study".
**Questions.** How should the paper word the two kinds of "exploratory"?
**Concede.** The rulings file has grown long (27 sections); a shorter format is fine.

## 6. Product direction

- The songwriter loop is offline and plan-first (plan, compile, check guards, revise, hand over) over CLI, MCP or the
  in-app providers (s6). DAW work is automated through REAPER with Lua (download approved 12-10); no manual DAW steps,
  no Ableton Live claims, renders for inspection only.
- Gaps: some Round 8 acceptance texts still describe manual DAW steps (R8F22-AC01..04, MG-1091, POP-05/06); the Lua
  exception is not yet written into CLAUDE.md (needs the owner's words in the lead session); REAPER has no MIDI
  export API, so read-back needs host state or a labelled writer.

**Proposals.** User priorities in order: trustworthy saving and no silent spending; the pop slice; automated REAPER
qualification; the optimised settings as defaults.
**Questions.** What is the smallest REAPER loop that proves value without manual steps?
**Concede.** Album workflow and section-form editing can wait.

## 7. Process and governance

- CLAUDE.md is 341 lines with 58 dated amendments; throughput rules were overridden in place several times (s7).
  Docs: research ends at 19 files (11 topics + 8 records), total about 34-35 of the 39 cap (MG-1099).
  Branches: two integration lines, six idle planning branches; about 255 stale logs in .claude/worktrees.

**Proposals.** CLAUDE.md rewritten as about 120 lines of current rules with history in one file; throughput rules
in one table; mechanical log cleanup; a CTest for the doc cap; retire lessons once tooling enforces them.
**Questions.** Which rules can be moved from prose into refusals in tools?
**Concede.** Research's own rulings format and the PM relay steps can be simplified too.

## 8. Next studies and money

- About 610 USD of key credit was left at 09:47 today; approved caps (T1b 120, RR 150, T2 100, plan16k 90, O 300)
  exceed it, and the owner said "Keep all; window stops it". No line starts after Sat 22:30; keys expire Dec 13 (s8).
- The 400 USD peer-reviewed study follows Round 8: open readiness rows, a 9-step path to preregistration, and three
  method points (Newcombe method named by number, the interval level tested, a new per-arm SD field noted first).

**Proposals.** Order: zero-cost evidence closeout; RR, T1b, O comparison, T2; O production last. After Dec 12: fill
the paper, then the 400 USD study path.
**Decisions for the owner.** (1) O's no-go time and where its money goes if v2 is late. (2) Seal amendment 005 for
the 400 USD study now. (3) One owner packet for the preregistration (venue, keys, cap). (4) The Lua exception words
in the lead session.
**Questions.** What should the 400 USD study's single primary question be, given RC1's process results?
**Concede.** If money is short, O production and T2's later blocks are cut first.

### 13.0a Opening update (research/paper f8d943868, 2026-12-10)

§1 now reads: E32's primary is graded under the registered rule and is reported as frozen not_run plus a corrected-build re-analysis (deviation item 46; outcome null, mean recall 0.4958 against the 0.8 target; rulings §25, §29). The §1 question becomes: 'Is reporting E32 as two lines (frozen not_run, corrected-build null) clearer than one line with a deviation note?'

### 13.0b Opening update (research/paper 079301836, 2026-12-10; supersedes 13.0a)

§1 E32 is reported in three lines: (1) frozen not_run; (2) corrected-build re-analysis, done (deviation item 46): outcome null, mean recall 0.4958 against the 0.8 target (rulings §29); (3) still planned: the exploratory rerun after the Round 8 album-route fix (MG-1111), under rulings §25 (ii). The §1 question stays: 'Is reporting E32 three ways clearer than one line with a deviation note?'
