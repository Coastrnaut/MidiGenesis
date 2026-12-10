# MidiGenesis steering

**Status:** the one current steering document, rewritten brief on the owner's request (2026-12-09: "rewrite the steer.md document into one cohesive document that is brief"). It records decisions and order. It is not a freeze record, protocol or spec.

**History:** the full text of every earlier section stays in git. It is at round8/integ **3294afcef**, sections 1-12, including:
- the D08/D06 decision tables;
- the freeze review FZ-01..15;
- the PM one-shot (§10);
- the documentation-system analysis (§11, the owner's answers in §11.10);
- steering round 2 (§12, the owner's answers in §12.4, the PM assessment in §12.6).

Older references such as "steer.md §10", "sections 8-10", "11.10 Q2" or "FZ-01..03" (CLAUDE.md, the agent runbooks, the readiness matrix) resolve against that commit.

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
