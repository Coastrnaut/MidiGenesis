# MidiGenesis engineering backlog

The living backlog: every planned engineering item, its order, its status pointer and its acceptance, in one file.

Owner direction, PM session 2026-12-09, verbatim: "as part of round 8, i want to incorporate the featurelist and
speckit plan and round document so fo instance this round 8 document into a living backlog markdown document, i want
this transition to occur immediate as an engineering chore, the features should continue as they are, but we need to
shift thinking from rounds to backlog."

## How this backlog works

- **Single source of planning truth.** This file replaces the former plan document
  `docs/lab/engineering/rounds/round8/round8-master-plan.md` (now a stub that points here) and the former fold
  register `docs/lab/engineering/rounds/round8/planning/fold-register.md` (retired; its text is Part C below). Plans,
  order, owner decisions, contracts, acceptance criteria and folds live here and nowhere else.
- **Items are ordered by wave.** A wave is a set of groups that can start together; a group is about five related
  items worked on one branch by one slot agent. Waves replace rounds as the planning unit. Within a wave the groups
  run in parallel on disjoint files; the item's predecessors decide what may start.
- **Ids and ledger entries are unchanged.** Every item keeps its MG id, ledger record, spec slug, branch name and
  Spec Kit folder. Status is never written here: it is the `state` of the item's record in `.autonomy/ledger.json`
  (on `round8/integ` until the merge into main after the X06 closeout), set only by `mg_ledger`. The status column
  is a copy refreshed when this file is edited.
- **The machine-read feature list stays where it is.** `mg_ledger` parses the item headings, dependencies, slugs,
  scopes and acceptance ids from `docs/lab/engineering/rounds/round8/round8-plan.md` (after
  `docs/lab/engineering/autocreator.md`), and `extend --check-manifest` compares it with
  `docs/lab/engineering/rounds/round8/ledger-append.json`. Both files keep their paths and bytes; this backlog
  cites them and never copies their entries as a second editable list. The codes in the plan's entries (PRE, WIN, X06,
  S1 to S21) are explained in `docs/lab/engineering/rounds/round8/design-questions.md`, section "Allocation of the ids".
- **Old section citations still resolve.** Ledger acceptance fields, feature specs and code comments cite
  "round8-master-plan.md section 6", "§4.2" or "12.1 item 1". Part B keeps that text verbatim with its section
  numbers, so such a citation means the same-numbered section of Part B. Folded text in Parts B and C keeps its
  original wording (including "Round 8"), because it carries owner-decision quotes (OD-R8-xx), pinned commits and
  sha256 values that must not change.
- **Pinned files are referenced, never edited.** Research files cited by commit and sha256 (Part C's golden pins,
  protocol clauses, study inputs) and every registration path of `tools/ledger/repath.cpp` are read only, at their
  pins.
- **How a new item is added.** (1) The owner's decision is quoted verbatim with date and session (for example "Add
  MG-1110 (Recommended)", PM session 2026-12-09). (2) The lead appends the entry to the feature list
  `round8-plan.md` (only ever appended, never inserted) and runs `mg_ledger extend` on `round8/integ`, regenerating
  `mg_ledger evidence` and `mg_ledger owner-review --write` in the same commit. (3) The same change adds a row here
  in its wave and group, with the quote, and any fold text in Part C. Scope folded into an existing item goes into
  Part C first and reaches the feature list in the next amendment window.
- **Spec Kit.** Each item runs all eight Spec Kit skills (bind, specify, clarify, plan, checklist, tasks, analyze,
  implement, converge) in its own `specs/NNNN-mg-NNNN-<slug>/` folder. A gated item's specs folder is never edited;
  later changes go to `amendments/NNN.md` or a new item.
- **Documentation is never part of the build.** Source: steer.md 11.10 Q2, owner answer verbatim "A Narrow Python
  (Rec.)", PM session 2026-12-09 about 21:35 EST. It supersedes 11.9.
  - The planned documentation system is never a product CMake target and never a build, test-preset or gate step:
    one `manual/` tree built with Sphinx + MyST + Sphinx-Needs.
  - There is no `mg_docs` C++ tool. Q2 replaces DOCMOD-05.
  - Only narrowly scoped Python is allowed: rendering, read-only docs adapters and validation. It runs only in a
    separately locked docs CI job and a local docs command.
  - The CLAUDE.md exception for that environment needs the owner's words before Wave 0 (11.10, "Still needs separate
    owner words" item 1).
  - The docs side reads the ledger and existing JUnit/manifest artifacts as data only. It never builds the product,
    runs CTest, calls a provider or writes status.
  - No product build, test or runtime reads `manual/`.
  - An item that would add a docs check to CMake, CTest or the gate is a conflict. It goes to the lead (Part D,
    "Conflicts for the lead"), not into the build.
  - Checks that run built product tools to verify examples are product contracts and stay until F03 disposes of them.
  - Build-input readers of files under `docs/` are gated engineering items, never docs work ("Build-input readers"
    under the documentation section below).
- **The documentation system is in Wave P (planning) only.**
  - Its handles DV-01..DV-12 are proposed handles, not items.
  - Allocating DV or MG ids is not authorized (11.10).
  - Wave 0 needs the owner's activation after the evidence lane (11.10, "Still needs separate owner words" item 4).
  - Spec Kit and `specs/` are unchanged (Q5).
- **Document count.** The cap is 39 counted documents (Part C, "Documentation count scope"). Q7, owner answer
  verbatim "A One manual, honest count (Rec.)":
  - the manual is one canonical tree;
  - the goal is fewer than 40 standalone maintained prose documents outside it;
  - the actual page, file and protected counts are reported next to that number.

  Adding to this backlog file changes the count by zero.

## Spec Kit plan and status pointers

| What | Where |
|---|---|
| Item status (authoritative) | `.autonomy/ledger.json` on `round8/integ`, block `round8` and records MG-1000..MG-1110; `build/windows-msvc/Release/mg_ledger.exe validate` |
| Machine-read feature list | `docs/lab/engineering/rounds/round8/round8-plan.md` (read by `mg_ledger`; unchanged) |
| Append provenance | `docs/lab/engineering/rounds/round8/ledger-append.json` (format `midigenesis.round8.ledger_append_provenance`; unchanged) |
| Generated status views | `docs/lab/engineering/reports/feature-evidence.md` (`mg_ledger evidence`), `docs/lab/engineering/rounds/round2/owner-review.md` (`mg_ledger owner-review --write`) |
| Per-item Spec Kit folders | `specs/NNNN-mg-NNNN-<slug>/` on the item's group branch until merged (the Items table names the branch) |
| Live slot and branch state | `.claude/worktrees/ROSTER.md` (lead, gitignored); copied into the tables below when this file is edited |
| Contracts and acceptance criteria | Part B section 6 (R8Fnn-ACnn) and 6.2 (compact acceptance case index) |
| Folds into existing items, pins | Part C |
| Questions, risks and measurements of the planning notes of 9 December 2026 | `docs/lab/engineering/rounds/round8/design-questions.md` |

## Unallocated and held items

Not yet items with ids. Each needs an owner decision quote and an `mg_ledger extend` before it gets one.

| Item | Source | State |
|---|---|---|
| Arm-D planner path and the independent continuity oracle | Part C, "400 USD study staging" | held with no id until the A5 pilot |
| FB-030 | Part C, "Not placed" | a later wave |
| FB-032 | Part C, "Not placed" | held until E65's result |
| R8F38 optional research network utility | Part B §6 (R8F38, deferred) | deferred, not allocated |
| Review of 54 rows in tests/governance/dispositions.json: they got the default "keep" when they were added; the owning features still owe a review of each invariant text and mutation group | commit 34085a108 (MG-1004) | open, no id |
| CLAUDE.md "Authoritative scope" still names the master plan path; repoint it to this file | this chore | lead edit (engineering section of CLAUDE.md) |
| Rerun the 11 corpus entries (E02, E04, E07, E13, E29, E44, E48, E56, E57, E58, E59) on the X38 regenerated corpus on a later build (Round 8 or the 400 USD study), labelled as such; needs a corpus route the frozen runner lacks, and E48's rebuilt stored manifest | deviation item 42 (74acb434b); owner 'Run as frozen (Recommended)', PM session 2026-12-09 21:44 EST | backlog; Round 8 or the 400 USD study |
| Binary fix for the unhonoured `real_validation fullsong --dry-run` (NEW-1: refuse before any dispatch on fullsong, resume, resolve and connect) and silently ignored unknown options (NEW-2: strict per-command argument allowlist in the CLIs); until then the MIDI-lane wrapper mw.sh refuses them (exit 97) and the frozen and reserve binaries stay untouched | owner 'Wrapper guard now (Recommended)', PM session 2026-12-09; lead steer 12.2 input NEW-1/NEW-2 | Round 8 binary fix; allocation at the amendment window |
| Oracle follow-up after MG-1048: independent oracles for cluster_mean_t (E04/E32/E50), spearman (E03), mann_whitney_auc (E59) now; cohen_kappa (with the E51/E52 switch), tost (per-variant goldens, before E63) and permutation_test before first primary use; kendall_tau_b no oracle (E11 census only) | research r8-oracle-coverage-ruling.md (research/paper) via PM 2026-12-09 | Round 8 follow-up; allocation at the amendment window |
| Harden the oracle-independence guard: cmake/OracleIndependence.cmake flags only mg_-prefixed links (:37); add compile definitions, forced includes, product data reads and subfolders; OracleIndependenceTest.cmake:30-35 names only 2 targets | research oracle-independence-criteria.md 4a4f3600f (provisional) via PM 2026-12-09 | Round 8 follow-up; allocation at the amendment window |
| governance.daw_reaper_reports / daw_ableton_reports pass vacuously without local evidence (tools/repo_check/checks/daw_reports.cpp:534, 'local evidence not available' returns OK); report SKIPPED instead | lead REAPER-history fact sheet 2026-12-09 | fold into the OD-R8-15 per-test audit |
| Role output limit from the budget: aisong role answers are hard-capped at 400 output tokens (specialist_util.cpp:144, theorist.cpp:443 at 3190b5597); 70 of 73 stage-2 max_tokens endings cut a tool call (response.tool_input). Derive the role limit from the session budget instead of a literal | research note via PM 2026-12-09 23:09 (T2 design midi-tooluse-synthesis.md 0bbc15a6f); lead code read 2026-12-09 | Round 8 product fix after T2 measures 400 vs 1500 |
| Bench tool-iteration value set (owner 2026-12-10 via PM, verbatim: "Yes, add it"; research T1 report 4030b3f67, verdict "limit 6 still binding", follow-up 2d3384181): the flag already exists (bench `--tool-iterations`, default 6, range 1..32, real_validation.cpp:2262, comparative_benchmark.cpp:421; `tool_iterations` already in the run record :2307/:2434). Narrow the bench/lab surface to the value set {6, 9, 12}, default 6, byte-identical when absent, any other value refused before any send, recorded in the checkpoint. The in-app role loops keep their own turn limit (4, range 2..8; the role-turn flag T2 tests). No default change without study T1b (tools@6 vs tools@12 paired on the same 30 prompts, new seeds 4/5, medium + a high replicate, >=30 pairs; default 12 only if (a) loop_limit at 12 <=3/60, (b) acceptance point estimate >=0 and 90% Newcombe lower bound >-0.05, (c) USD per accepted plan <=1.25x that at 6; 9 only if 12 fails (c) and 9 passes all three; T1b needs an owner cap, exploratory). Relation: MG-1101 (final turn without tools) changes how a capped tool loop ends, so land after MG-1101; sits beside the role-limit item above. Not before the paid lane closes; no change to the frozen or reserve builds | research T1 report 4030b3f67 + 2d3384181 via PM 2026-12-10 | NEW, no id until its group's turn (round8/integ ledger) |
| Experiment analysis errors must carry the message and the input line (lead 2026-12-10, from RC1 E32; PM asked to file it beside the canon non-finite item): E32's run of record (rc1/offline/E32-r2) ended `not_run`, reason `analysis_error: RuntimeError`, and summary.json plus E-32/runner.log hold only that string: no exception message, no failing input or line. The runner should record the exception text, the entry step and the input path/line for every analysis_error, so a not_run is diagnosable without a rerun; acceptance: a planted analysis failure on a dev fixture yields summary.json `reason` with the message and a runner.log line naming the input. No change to registered outcomes. | |
| Per-request reservation journal for the key ring and shares (lead 2026-12-10; research rulings §24, 5d14481bf): the ring ledger keeps only per-key reservedMicros, so a hold left by settle(keepReserved) for an uncertain request (RC1: 0.130600 ring, 0.137250 research share, both before stage 1) cannot be traced to its request. Record each reservation with request id, label, share, worst, time and its settle outcome (released, charged, kept uncertain); spend-total lists kept holds by request. Acceptance: a planted uncertain request shows its id, worst and time in spend-total, and a later settle removes it. No resend rule change. |
| REAPER + Lua (owner decisions, PM session 2026-12-10 09:28 EST, verbatim: 'Approve download now'; 'Lua (Recommended)'; lead session: 'Yes, download and install'): REAPER 7.86 Windows x64 is installed at C:/Program Files/REAPER (x64) (reaper.exe 7.86, sha256 1d3befc95395b722d16647dc92b9fc6ba35b8f67037227fe1f6dbb12e35a7c1d). Official installer reaper786_x64-install.exe (17254928 bytes, sha256 02af50cc5c5417b92efde1e8fbdb4f37564e8545c3da409782ecbe7c0e90df76, Authenticode valid, Cockos Incorporated) downloaded from reaper.fm 2026-12-10; the existing install was the same version, so it was not re-run (UAC cancelled, exit 1223). Scripts are REAPER ReaScript Lua (owner-tools/daw/reaper_import_check.lua pattern). Research conditions: install/render only outside the quiet window and never while a paid line or offline entry needs quiet; renders are inspection audio, not listening evidence, no tested-in-Live claim; REAPER version, installer sha256 and each Lua script sha256 recorded before any render is cited; study use (N2') needs its own protocol and research ruling. Unblocks OPP-21 and R-11d (G20).
| E32 album route (owner, lead session 2026-12-10, verbatim: 'Auto album saves an album'): auto album records an mg.album/1 album revision from its track branches, so album duplicates and every album command see it; add the E32 step-list change and a test against the real studio (not the simulated one). Then E32 reruns in full on that build: offline, no spend, exploratory, not RC1, after research's ruling and outside the paid lane and quiet window. Needs a Round 8 MG id on round8/integ (lead).
| role_tools.cpp:3-4 header comment does not match the per-role tool sets in the file (:31-90); correct it | research note via PM 2026-12-09 23:09 | Round 8 chore |
| aisong dry run overstates the song worst case about 20x: it prices every role call at --max-tokens (8192) x --max-calls (32) while roles are capped at 400 and sessions use 19-24 calls (rv:2830-2836 at 3190b5597); price roles at their real limit | research note via PM 2026-12-09 23:09; stage-2 records 46.70 worst vs 0.14-0.67 charged | Round 8 product fix (keep the cap check an upper bound) |
| Uninterrupted key switching (owner 2026-12-09 23:09 EST, research session, verbatim: "can wwe add automatic key switching that doesnt interrupt runs as a new feature to the backlog"): on a DEFINITE usage-limit or credit/billing refusal the ring caps or marks the key, rolls over with an announced, logged switch and sends that same request ONCE on the next key, and the run continues. Only definite refusals qualify (timeouts and uncertain results never resent); at most one refused request per key; a refused request reporting 0 tokens is charged 0, not its worst case; cap, share and combined checks run before the resend; every switch in the wire log and ring ledger; all keys refused is a clean stop. Acceptance: mock per refusal class (resend on next key exactly once); uncertain result never resent; all keys refused (clean stop, documented rc); mid-song aisong switch completes the song; spend file and ring agree to the cent; byte-identical with no refusal. Never touches the frozen or running binaries | owner via research and PM 2026-12-09 23:09 | Round 8 feature after the RC1 runs |
| Run-level exception handling: classify, recover safely, never lose a run (owner 2026-12-09 23:18 EST, PM session, verbatim: "also consider adding exception handling to the backlog, along with the automatic key switching that doeesnt interfere with runs"). (1) One provider error taxonomy, one action each: definite refusals (usage limit, credit, auth, invalid request) take the key-switch path; 429 and 529/503 before sending get a bounded backoff and retry of the SAME unsent request within a time budget; timeouts and drops after sending are uncertain and never resent (as today); malformed or truncated responses keep the existing failure kinds; no silent fallback to another provider. (2) Exception safety in the runners (real_validation bench/aisong/fullsong, studio and mg_evidence entry points): a top-level catch writes a final result record (rc, failure_kind, last request); no exception escapes past a pending dispatch without its spend line settled; checkpoint and spend written atomically. (3) Per-cell and per-song isolation: an exception in compile, export or a role is recorded as a failed cell/song with its cause and the line continues; only safety stops (caps, lock, all keys refused, uncertain-state invariants) end a line. (4) Resume after any crash or kill reaches an exactly accounted state (no double charge, no lost record). Acceptance (mock provider and fault injection): each error class to its action; 429/529 retried within budget then a clean stop; exceptions mid-cell, mid-song and mid-export write the record, the next cell runs, totals agree to the cent; a kill during dispatch is uncertain, never resent, resume exact; disk-full on checkpoint write is a clean refusal, not corruption; byte-identical when nothing fails. Fold check before allocation: MG-1078..1081 (no-send/argument safety), MG-1027 (process scope), the OPP-20 save path; also the 0xc0000142 child-start popup seen 2026-12-09 23:2x in r6_journal_kill_points (child launchers must set SetErrorMode / CREATE_DEFAULT_ERROR_MODE, fixed in code per the owner's rule). Never touches the frozen or running binaries | owner via PM 2026-12-09 23:18 | Round 8 feature after the RC1 runs, companion to uninterrupted key switching; likely split into 3-4 gated features (taxonomy+retry, runner exception safety, isolation, resume/atomic writes) |
| `mg_ledger record` should refuse a gate manifest whose test-release or core-test-release log has a Skipped, Not Run or failed test outside the gate-evidence host-skip list (tools/repo_check/checks/gate_evidence.cpp hostSkipAllowed), the same rule governance.gate_evidence applies afterwards; note only, no code yet | lead correction 2026-12-12: G-R8-7 (20261211T204803Z) was recorded with build.tiers and build.tier_gate Skipped (Visual Studio MSBuild probe bug, fixed in e66ac7cf5); governance.gate_evidence refused it at G-R8-10 and its 9 passes were reopened | backlog |
| PG-49: role-scoped calibrated bands (bass, drums, lead) offered beside whole-piece bands; nearest MG-273, MG-661 (pass); the band scope statement is MG-1272 (PG-48) | docs/lab/idea-inventory/merged/none-b-review/proposals-grouped-lead.tsv (review/discovery 34e7fee48); owner 2026-12-11 22:07 EST via PM, verbatim: "Research picks data first (Recommended)" | pending backlog, no id: waits on research's data proposal and owner approval of data and licences |
| DV-01..DV-12 documentation system (proposed handles) | steer.md 11.8.4 re-scope; owner answers in 11.10 (2026-12-09, supersede 11.9) | Wave P planning only; not authorized for allocation (steer 11.10); Wave 0 needs owner activation after the evidence lane |
| Fuzz recheck: named among the uncarried process asks of codex-wave-018:26 with no further text on main or steer/codex; what is to be rechecked (which fuzz corpus, which check) is unknown | MG-3534 (RP-773) | open, no id; the owning reader states the recheck before it can be allocated |

## Gate-time proposals P3 and P7 and their process asks (MG-3534)

Research's gate-time profile (docs/lab/eng-support/gate-time-profile.md on research/paper, section 7) proposed P3
(run the negative checker self-tests only when checker files change, under a `checker-selftest` label) and P7 (a
CI-parity smoke step in the lead gate). RP-773 found neither adopted nor closed, and listed process asks that no
item carried. Lead decision 2026-12-18 (MG-3534), reversible: P3 and P7 are **not adopted** and the gate stays as it
is, the conservative option; research's owner packet card 29 needs no owner words. Facts checked on 2026-12-18
against `ctest -N` of the Release tree (2672 tests). States: done (a registered test or gate step holds it), not
adopted, record only (a record with nothing to build), not carried (no current owner, reason given), open.

| Item (source) | State | Evidence | Home or reason; when to look again |
|---|---|---|---|
| P3 checker self-tests only when checker files change (P-E-0187) | not adopted | No `checker-selftest` label in cmake/gate.cmake, tests/ or .github/. The gate's test-product step runs only the product guards (tests/gate_scope.cmake). The Windows, Linux and macOS CI jobs run every test except `registered_run`, self-tests included, on every push | P3's own acceptance 2 and 3 (CI runs the self-tests on every main push; a broken checker is caught by CI) already hold, and the fast gate (owner decision 96) took the time P3 aimed at. Look again when phase 2 stops CI running the self-tests, or when the test-product step takes over 30 min on three gates in a row |
| P7 CI-parity smoke in the lead gate (P-E-0188) | not adopted | All 516 `test_*` Qt tests are registered with `QT_QPA_PLATFORM=offscreen`, so the gate already runs them headless. governance.owner_scripts is C++ now and in the gate list. The remaining CI-only causes (runner disk and PDB limits, the Qt install action) exist only on the hosted runner | Look again when a failure passes the lead gate and fails CI on the same revision twice within 7 days, or when CI on main stays red for over 6 hours |
| Anchor fix: cite a quoted anchor, not a CLAUDE.md line number (RR18-0025) | done | No text in tests/, tools/, cmake/, docs/lab/engineering or the ledger cites CLAUDE.md by line number (one planted case in tools/repo_check/checks/no_python_tooling.cpp only). tests/governance/repo_structure/python_exceptions.tsv cites quoted anchors | python_exceptions.tsv, read by mg_repo_check python-policy (governance.r8_no_python_selftest) |
| Coverage-index row-count check (RR18-0027) | record only | Delivered as governance.coverage_index_counts (46d8debe9), retired by phase 2 D3 (cf1b87619); not registered now | docs/lab/engineering/backlog/coverage-index.tsv keeps the data; no check now |
| python-check-profile revalidation (CX015-0030) | record only | The profile measured the Python checkers, all ported to mg_repo_check; no PowerShell module lookup or indexed-blob cache remains in tools/, tests/governance or cmake/ | The measured tooling no longer exists, so there is nothing to revalidate |
| MG-1185 no-growth ratchet data (63 area rows) | record only | docs/lab/history-words/engineering-ratchet.tsv; its check governance.no_round_wording was retired by phase 2 D3 | That file; history checks are removed under owner decision 97 |
| ebr-007 owner waiver | record only | docs/lab/engineering/gates/ebr-007-waiver.json | That file; the waiver mechanism is held by governance.gate_waiver |
| Engineering allow-list | record only | docs/lab/history-words/engineering-allow-list.tsv, read by tools/repo_check/checks/round_wording.cpp, whose tests were retired by phase 2 D3 | That file |
| Core-step dropped tests (484) | record only | tests/governance/gate_core_step/core-step-dropped-tests.tsv | That file, held by governance.gate_core_step_dropped_list and governance.gate_core_step_dropped_list_selftest |
| PAUSE marker in every driver (codex-wave-018:26) | not carried | The paid lanes ended on 2026-12-12 and no driver runs. tools/evidence/journal.h keeps the pause hook (`--test-pause-file`) | No lane to carry it. Look again before the next paid or quiet-window lane starts |
| Anchor wording (codex-wave-018:26) | done | The anchor fix row above | The anchor fix row |
| Fuzz recheck (codex-wave-018:26) | open | The source names it only | Row in "Unallocated and held items" above |
| Inventory evidence (codex-wave-018:26) | done | cmake/gate.cmake writes `<step>-inventory.txt` and checks that the waived name is listed once and that executed tests equal the inventory minus one (chore CR-01) | governance.gate_waiver |

## Steering round 2 crosswalk (steer.md 12.5.3 → backlog)

**Sources:**
- 12.5.3 at round8/integ b232f7c2f;
- the owner's answers in 12.4 (b5af6d19b, "All recommended (A x10)", 2026-12-09 23:15 EST);
- the PM final assessment in 12.6 (3294afcef), with the lead's input (MidiGenesis-tmp/steer12-6-lead-input.md) and research's input (research/paper 1eec1c84f + e079b4b8c).

**How to read it:**
- Every handle has one disposition.
- **No MG ids are allocated here.** "NEW" items get ids only through the ledger procedure, on round8/integ, at their group's turn.
- Folds into features that have converged or reached analyze go through amendments/NNN.md or a new id, never a gated spec edit.
- **Rank is value. Order is 12.6.3** (the sandbox first among host items, receipts before N2', MG-1054 before rows 2/7/10/44, MG-1031 before G18, row 1 merges only after X06).

**Dispositions:** FOLD (into a feature's existing scope) · AC (extends a feature's acceptance; amendment if past specify) · NEW (new feature) · RP (research proposal) · DONE-BY (already specified or in flight: retired as new work) · MERGE (into another row) · HOLD (with its prerequisite) · RETIRE (with evidence).

| Row | Handles | Disposition | Target / note | Wave/group | Lead |
|---:|---|---|---|---|---|
| 1 | OPP-01, NEW-1, NEW-2 | FOLD + NEW | MG-1078 (real_validation dry-run/unknown keys) + MG-1081; NEW strict per-command allowlist for the studio CLIs and mg_evidence (NEW-2). Specified and mock-tested before X06; merged after X06 | 4/G18 | eng |
| 2 | OPP-02 | AC + NEW | MG-1059 amendment (all-or-nothing, allocator rollback, per-role strategy, recorded seed, exact scope); NEW SMF export V4 lock-protected; NEW GUI seed and scope display (mainwindow.cpp:840, :1674-1682) | 3/G14 + 2/G9 | eng |
| 3 | IDEA-07, DAW honesty | NEW + AC | NEW small item: missing DAW evidence reported as not_run (daw_reports.cpp:531-536); IDEA-07 run nonce and receipt as an AC on MG-1088/1089 | tools/repo_check; 4/G20 | eng |
| 4 | OPP-04 | DONE-BY | MG-1037..1041 (G9 in flight); the Ableton documented-rules profile goes on MG-1088 | 2/G9 | eng |
| 5 | OPP-05, NEW-3 | AC + NEW | Measurement on MG-1009; the OD-R8-15 per-test census of the 159 RUN_SERIAL tests; NEW RESOURCE_LOCK/fixture conversion in batches of about 20, measured (12.6.3) | 1/G2 → 2/G8 | eng |
| 6 | OPP-03, NEW-4 | NEW | Typed readiness conditions + record-commit preflight (tools/ledger); MG-1012 AC07 is a wording note | 1/G1,G3 | eng |
| 7 | OPP-13 | AC | MG-1063..1068 (guide-absent byte identity, post-humanize onset) before MG-1063 specify; after MG-1054 | 3/G15 | eng |
| 8 | N2' | AC + NEW | MG-1088..1091, re-scoped to Q3-A (no owner step); NEW export_not_host writer from the host report (Qt-free C++ tool); after IDEA-12 and IDEA-07; host halves wait for Q1 install and Q4 words | 4/G20 | eng |
| 9 | OPP-20 | AC | MG-1092 (bounded responsive save) + MG-1076/1077 (keyboard, recovery) | 4/G21 + 3/G17 | eng |
| 10 | OPP-08, OPP-27, R-8 | RP (narrowed) + FOLD | The residue of E04/E41/E64 and per-strategy relations of the Round 8 engines; MG-1102..1108 where oracles apply; after T6 | 2/G11 → 3 | research |
| 11 | OPP-07 | FOLD | MG-1056/1066/1068/1074/1096 (pop first-song slice, master §3.3) | 3 → 5 | eng |
| 12 | N1 | RP | MIDI-lane defect loop, stratified by build sha and T2 cell; never pooled with RC1 | 3/G13 + 2/G9 | research |
| 13 | OPP-17 | DONE-BY | MG-1031 FR-002/FR-009 (linear scan, 8 MiB on every platform) | 2/G7 | eng |
| 14 | N3, N5 | RP | N3 failure replay (with T1/T2 failures as fixtures); N5 merged with T1's analysis (`--repairs 1`), RC1 bench records separate | 2/G10 → 4 | research |
| 15 | OPP-09 | AC | MG-1060/1072/1073; reuse MG-508 selective acceptance | 3/G16,G17 | eng |
| 16 | NEW-5 | NEW | Undoable section duplicate/move/delete; audit existing arrange operations first; after MG-1061 | 3/G15/G16 | eng |
| 17 | OPP-15 | FOLD | MG-1066/1067/1070/1071 | 3/G15,G16 | eng |
| 18 | OPP-11 | RP | R-B context comparison after MG-1061/1062; not the USD 400 study's briefs | 3/G14 | research |
| 19 | OPP-12 | AC | MG-1043/1044/1051 prospective registration contract; never a retroactive RC1 repair | 2/G10,G12 | eng |
| 20 | R-7 | AC + NEW | Refusal half: AC on MG-1057; native minimal hard-constraint repair: NEW | 3/G13 → 4 | eng |
| 21 | R-6 | RP (narrowed) | Local-Qwen critique role only, reusing E47's planted-pair design with new fixtures | 2/G10 → 3 | research |
| 22 | R-9 | MERGE → 22+25 | One "declared vs realised structure" RP | 3/G13,G15 | research |
| 23 | R-11a | MERGE → E32 follow-up | Cross-seed and cross-track hook slice of the same guard | 3/G16 | research |
| 24 | R-11b | NEW | Instrument playability profile (too large for an AC on MG-1055) | 3/G13 | eng |
| 25 | R-11c | MERGE → 22+25 | — | 3/G15 | research |
| 26 | R-11d | NEW | REAPER take-lane alternatives, after MG-1090 | 4/G20 | eng |
| 27 | OPP-16 | DONE-BY (T1) | T1 is the tools-vs-direct feasibility study (0568fe356, inside the 800); the remainder is offline analysis only; the USD 20 tool-use ceiling is withdrawn | — | research |
| 28 | OPP-19 | FOLD | Existing reproduction ladder R-C: W, then WSL, then A-ind (deviation items 38-40) | after evidence | research |
| 29 | OPP-21 | AC | MG-1090 ReaSynth render check reusing metric_audio.cpp:93-107; needs REAPER installed | 4/G20 | eng |
| 30 | OPP-23 | AC | MG-1096/1073 cache identity audit (render_cache.h:24-52 exists) | 3/G17 → 5 | eng |
| 31 | OPP-18, OPP-26 | AC + NEW + HOLD | AC on MG-1079; NEW "role answer limit derived from the budget + honest dry-run pricing + IDEA-17" after T2 (bl role-limit and pricing rows); NEW versioned compact album stage after the research ruling | 4/G18 | eng |
| 32 | OPP-22 | DONE-BY | MG-1028/1035/1042..1048/1082..1087 in flight | 2 → 4/G19 | eng |
| 33 | OPP-06, OPP-25 | HOLD + AC | FluidSynth rights feasibility (doc-only, after X06, Q7-A); package qualification on MG-1051/1052 | 4/G21 → 5 | eng |
| 34 | OPP-10 | NEW (deferred) | Incremental role-tool review audit (note-level diff, stale, cap visibility) after rows 1/2 | 3/G17+ | eng |
| 35 | N4 | RP | Local Qwen matched DEV arm | 2/G10 → 3 | research |
| 36 | R-10 | NEW (2 items, HOLD) | Prompt cache; batch accounting. After X06 and the USD 400 study design; NOT in MG-1109 | 4/G18 | eng |
| 37 | OPP-24 | FOLD | Existing rev-c USD 400 study (readiness, execution and report as separate RP features); O19/O20 settled with research before it; a dated owner cap is needed | 4 | research |
| 38 | R-12 | RP (HOLD) | After N4 and T1; offline half $0; no cap now (Q9-A) | 4 | research |
| 39 | IDEA-01 | DONE-BY + NEW | Mostly MG-1040 (FR-005/006); the residue (writing program/bank/bend at clip start) is NEW, before any host qualification run | 2/G9 | eng |
| 40 | IDEA-02 | DONE-BY | MG-1040 FR-004/006; the empty-last-bar fixture becomes an MG-1040 test task | 2/G9 | eng |
| 41 | IDEA-03 | NEW | DAW instrument routing dictionary | 3/G17 | eng |
| 42 | IDEA-04 | AC | MG-1055 advisory boundary finding, after the MG-1040 report fields | 3/G13 | eng |
| 43 | IDEA-05 | NEW | Album transition audition and cue sheet | 3/G16 | eng |
| 44 | IDEA-06 | AC | MG-1062 constraint-conflict provenance | 3/G14 | eng |
| 45 | IDEA-08 | AC | MG-1088 native tempo integral; host half needs REAPER | 4/G20 | eng |
| 46 | IDEA-09 | AC | MG-1089/1090 all-take offsets | 4/G20 | eng |
| 47 | IDEA-10 | NEW (A+B) | REAPER stems + linear mix reconstruction | 4/G20 | eng |
| 48 | IDEA-11 | AC + RP | MG-1088 host-specific cases reusing E07's event classes | 4/G20 | eng + research |
| 49 | IDEA-12 | NEW (first host item) | DAW sandbox and owned-process lifecycle; before ANY host launch, including the Q2 key discovery | 4/G20 pre-host | eng |
| 50 | IDEA-13 | NEW | Provider capability fingerprint, after MG-1031 | 4/G18 | eng |
| 51 | IDEA-14 | NEW (later) | Revision-bound incremental AI context | 3/G17 → 4 | eng |
| 52 | IDEA-15 | NEW | Untrusted musical text and tool-output boundary (not MG-1080) | 4/G18 | eng |
| 53 | IDEA-16 | NEW | Parallel-role proposal conflict matrix | 3/G17 | eng |
| 54 | IDEA-17 | MERGE → row 31 NEW item | Role limit + honest dry-run pricing + request envelope | 4/G18 | eng |
| 55 | IDEA-18 | AC | MG-1041 precision-loss report (MG-1037 has ppq_not_integral) | 2/G9 | eng |
| 56 | IDEA-19 | AC | MG-1034 immutable fixture with isolated copies | 2/G8 | eng |
| 57 | IDEA-20 | AC | Measurement on MG-1008; refactor slice on MG-1029 | 1/G2 → 2/G7 | eng |
| 58 | IDEA-21 | AC + RP | MG-1093 locale/path; research same-commit diagnostics (the Windows record stays the record) | 4/G21 | eng + research |
| 59 | IDEA-22 | DONE-BY | MG-1027 (whole child tree stopped); the macOS/Linux record goes in MG-1094 | 1b/G6 | eng |
| 60 | IDEA-23 | MERGE → 60+62 | One local-Qwen RP with two pre-declared contrasts | 3/G16 | research |
| 61 | IDEA-24 | RP | Album identity and transition oracle (declared constraints only) | 3/G16 | research |
| 62 | format comparison | MERGE → 60+62 | — | 3/G16 | research |
| 63 | paraphrase | RP (narrowed) | LLM arm on newly written paraphrases; never E63's held-out phrasings | 3/G13 | research |
| 64 | personal profile | HOLD | Only after separate owner approval, after POP-06 | 3/G16 | eng |

**Also added tonight** (owner 2026-12-09, separate rows above):
- "Uninterrupted key switching" (23:09);
- "Run-level exception handling" (23:18, split into 3-4 features).

**Gating dependencies on the owner:**
- the REAPER install and licence (Q1);
- the Lua words in the lead session (Q4);
- a dated cap for any paid item (rows 37, 38, any feasibility pilot).

## Backlog reassessment (lead, 2026-12-10)

**Sources:** this file at 52fc58341 (crosswalk f70277528; tonight's rows); the lead's 12.6 input (first ten); steer.md 12.6 at round8/integ 3294afcef; round8-plan.md on round8/integ (MG-1000..1110 scopes).
**Rules:**
- Doc-only reassessment. No MG ids. `NG-x` handles get ids only through the round8/integ ledger, at their group's turn, with an owner decision quote (`mg_ledger extend`).
- Hours include the full eight-skill Spec Kit run and the targeted tests.
- Pending inputs: T1 (frozen bench, tools vs direct, 120 cells) and T2 (reserve build, role tokens 400/1500 x tool turns 4/8, 96 songs).

### R1. Order of all open items (dependency order; the 12.6.3 hard rules override rank)

**Verdict on the first ten:**
- The lead's first ten (12.6.3) still hold. No new item moves into them.
- Key switching and run-level exception handling touch the paid run lane. Their implementation starts only at X06, after the RC1 runs and the MIDI lane end, and after MG-1078/1079/1081. They never touch the frozen bin-root or the reserve binary.
- Two in-place widenings, no new slots:
  - **#3/#4:** the four-digit id chores join the tools/ledger and repo_check slot (same files). The vacuous daw_* row and row 3a are one item.
  - **#7:** once MG-1078/1079 have their contracts (pipelined Spec Kit), NG-B and NG-C may run specify..tasks on a round8 branch, mock-only. Their implement step waits for X06.

| # | Item | Wave/group | Waits on |
|---:|---|---|---|
| 0 | In-flight groups to done: G2 (MG-1009 baseline), G3, G4, G5, G6 MG-1027 (+AC child error mode), G7 MG-1028..1032, G8 MG-1033..1036, G9 MG-1037..1041 (+AC IDEA-18 on MG-1041, IDEA-02 fixture on MG-1040), G10, G11 MG-1047..1050, G12 | 1-2 | as in the ledger |
| 1-10 | The 12.6.3 first ten unchanged (G9, G7, row 3a, row 6, MG-1054/1055, MG-1009 + census, MG-1078+NEW-2 spec-only, IDEA-12+IDEA-07 synthetic, MG-1088 native, MG-1059+OPP-02), with the NG-A widening | as 12.6.3 | as 12.6.3 |
| 11 | NG-I oracle follow-ups (now set) + guard hardening | 2/G11 lineage | MG-1048 |
| 12 | G11 MG-1102, MG-1106 | 2/G11 | MG-1037; MG-1105 |
| 13 | NG-E SMF clip-byte items (V4 lock export, IDEA-01 residue, routing dictionary) | 2-3 | MG-1040/1041; **before any host qualification run** |
| 14 | NG-F1 (sandbox, export_not_host writer), synthetic only | 4/G20 pre-host | #8, MG-1088 schema 2 |
| 15 | G13 rest (MG-1056..1058, 1104, 1105, 1107); G14 MG-1060..1062 (+IDEA-06 AC); G15 MG-1063..1067 (+OPP-13 AC) | 3 | MG-1054 |
| 16 | NG-G (minimal repair, playability) | 3 | MG-1055, MG-1057 |
| 17 | G16, G17; then NG-H (studio/workspace NEW items) | 3 | MG-1061 (NEW-5); G17 (IDEA-16, OPP-10) |
| 18 | NG-J RESOURCE_LOCK batches (tranche 1) | 2/G8 lineage | MG-1009 baseline, per-test census, MG-1033/1034; never in a quiet window |
| 19 | **X06 opens.** G18: MG-1078 implement, MG-1081, MG-1079, MG-1080 (after MG-1031 merges), MG-1101, MG-1082 | 4/G18 | X06; MG-1031 |
| 20 | **NG-B** provider layer: error taxonomy + pre-send retry, key-switch resend, mid-song continuity, capability fingerprint | 4, G18 slot continued | MG-1079 (same key_ring.cpp/budget.cpp; owns no-resend); MG-1031 for the fingerprint |
| 21 | **NG-C** runner lane: NEW-2 allowlist, runner exception safety, per-cell/song isolation, exact resume, role limit + honest pricing | 4, second slot | MG-1078 + MG-1081 (real_validation moves to mg_real_run); EH-a's taxonomy from NG-B; T2 result and MG-1101 for the role-limit item |
| 22 | MG-1109 scoped paid route (soft: after KS-a, so the study route uses the ring's switch path) | 2/G10 → 4 | MG-1044, MG-1080, MG-1081 |
| 23 | G19 MG-1083..1087; G21 MG-1092 (+EH-d fault-map rows), MG-1093, MG-1094 | 4 | X06; MG-1059 |
| 24 | G20 host halves (MG-1089..1091) + NG-F2 | 4 | owner Q1 install, Q4 Lua words, #14 |
| 25 | NG-D held paid-route items | 4-5 | X06, the USD 400 study design, research rulings |
| 26 | G22 MG-1095..1100; FluidSynth feasibility (doc-only slot) | 5 | all of the above; X06 |

### R2. Regrouping of the NEW items (one subsystem and disjoint files per group)

| Group | Subsystem / files | Features (handle: h) | Total h | Wave | Suggested slot |
|---|---|---|---:|---|---|
| NG-A ledger + repo_check | tools/ledger, tools/repo_check | A1 DAW missing evidence → not_run/SKIPPED (row 3a = the daw_* vacuous row): 1 · A2 typed readiness conditions: 2.5 · A3 record-commit preflight: 2 · A4 four-digit id parsing (`isMgId`, `fnum`, `mgIdAtLeast3` → mgid.h): 1.5 | 7 | now (1-2) | slot-1 (freed G1) |
| NG-B provider layer | src/ai providers, key_ring.cpp, budget.cpp, transport | B1 (EH-a) error taxonomy, one action per class, bounded pre-send backoff for 429/529/503: 3 · B2 (KS-a) definite refusal → cap/mark key, announced switch, one resend on the next key, 0-token refusal charged 0, cap/share checks before resend: 3 · B3 (KS-b) mid-song aisong/bench continuity, all keys refused = clean stop with documented rc, wire log and ring agree to the cent: 2.5 · B4 IDEA-13 capability fingerprint: 2.5 | 11 | 4 (X06) | G18's slot, after MG-1079 |
| NG-C runner lane | real_validation / mg_real_run, studio + mg_evidence entry points, src/ai role files | C1 NEW-2 strict per-command allowlist (studio CLIs, mg_evidence): 3 · C2 (EH-b) top-level catch, final result record, no pending spend left unsettled: 3 · C3 (EH-c) per-cell/per-song isolation; only safety stops end a line: 2.5 · C4 (EH-d) exact resume after kill, atomic checkpoint + spend (MG-1025 writer), disk-full refusal: 3 · C5 role limit from the budget + honest dry-run pricing + IDEA-17 + role_tools.cpp:3-4 comment: 3 | 14.5 | 4 (X06; C5 after T2) | a second G18-lane slot once MG-1081 lands |
| NG-D paid route, held | real_validation album stage, the paid request path | D1 versioned compact album stage: 3 · D2 prompt cache: 3 · D3 batch accounting: 3 · D4 IDEA-15 untrusted text/tool-output boundary (not held; may start first): 3 · D5 regenerated-corpus route + E48 manifest for the 11-entry rerun: 3 | 15 | 4-5 | G18 lineage after NG-C |
| NG-E SMF/export | src/export (smf.cpp, clips, production_midi.cpp) | E1 SMF export V4 lock-protected rewrite refusal: 3 · E2 IDEA-01 residue (program/bank/bend at clip start; reverses an MG-1040 clarification, so after it): 2 · E3 IDEA-03 DAW instrument routing dictionary: 3 | 8 | 2-3 | slot-8 (G9 lineage) |
| NG-F1 DAW pre-host | tools/daw, cmake/reaper_import.cmake | F1 IDEA-12 sandbox + owned-process lifecycle (+ r6-289 driver test): 2.5 · F2 export_not_host writer (Qt-free tool, SMF oracle as checker): 3 | 5.5 | 4/G20 pre-host | same slot as first-ten #8/#9 |
| NG-F2 DAW host | tools/daw Lua + runner | F3 isolated profile / preference keys (Q2): 2 · F4 IDEA-10A stems: 3 · F5 IDEA-10B linear mix reconstruction: 3 · F6 R-11d take-lane alternatives: 3 | 11 | 4/G20 | G20 slot after Q1/Q4 |
| NG-G musical analysis | src/analysis, repair | G1 R-7 native minimal hard-constraint repair: 3 · G2 R-11b instrument playability profile: 3 | 6 | 3 | G13 slot after MG-1057 |
| NG-H studio/workspace | src/studio, src/workspace arrange | H1 NEW-5 undoable section duplicate/move/delete (audit first): 3 · H2 GUI seed and scope display (mainwindow.cpp:840, :1674-1682): 1.5 · H3 IDEA-05 album transition audition + cue sheet: 3 · H4 IDEA-16 parallel-role conflict matrix: 3 · H5 OPP-10 incremental role-tool review audit (deferred): 3 · H6 IDEA-14 revision-bound AI context (later): 3 | 16.5 | 3 → 4 | G17 slot; split into H1-H3 then H4-H6 |
| NG-I oracles | tests/oracles, cmake/OracleIndependence*.cmake | I1 cluster_mean_t + spearman + mann_whitney_auc oracles: 3 · I2 guard hardening (compile definitions, forced includes, product data reads, subfolders, all targets): 2 · I3 cohen_kappa, tost (per-variant goldens), permutation_test, before first primary use: 3 | 8 | 2 | G11 slot (slot-2) |
| NG-J test locks | tests/** CMake registration | J1..J8: RESOURCE_LOCK/FIXTURES batches of about 20 tests, slowest first, 2 h each; keep a batch only on a measured gain; stop after J2 if there is no gain | 8 (J1-J4) + 8 (J5-J8 if kept) | 2 → 3 | G8 lineage (slot-3) |
| doc-only | — | FluidSynth rights feasibility (Q7-A, after X06): 2 | 2 | 5 | doc-only slot |

**Splits:**
- Nothing above is over 3 h.
- Exception handling is split four ways: B1, C2, C3, C4. The child-start popup half goes to MG-1027 as an AC.
- Key switching is split in two: B2 and B3.
- RESOURCE_LOCK is one feature per batch.

**Total:**
- NEW items come to about 112 h (120 h if J5-J8 are kept), and HOLD row 64 is not counted.
- At about 8 productive hours per slot-day, that is about 14-15 group-slot-days: about 3 calendar days at 5-6 build agents if nothing waits.
- It will not run that fast. The real path is gated by X06 (NG-B/C/D), T2 (C5), MG-1054/1057 (NG-G/H) and REAPER Q1/Q4 (NG-F2).

### R3. Duplicates and conflicts with MG-1000..1110

| New item | Overlaps | Disposition |
|---|---|---|
| EH-a error taxonomy | MG-1023 explicit error convention (G6, done) | AC: B1 reuses MG-1023's error type and exit-code table; no second convention |
| EH-a "uncertain never resent" | MG-1079 (no resend, durable reserve) | FOLD: already MG-1079 scope. B1 adds only the taxonomy table and the pre-send retry of 429/529/503 |
| KS "refused at 0 tokens charged 0" | MG-1079 durable reserve | AC on MG-1079 (not yet specified): a definite refusal releases its reserve |
| KS-a/b key ring | MG-1079 owns key_ring.cpp and budget.cpp | NEW, sequenced after MG-1079 on the same slot (no parallel edits) |
| KS resend payload | MG-1080 payload minimisation | AC on B2: the resend is the byte-identical minimised request |
| KS on the study route | MG-1109 (bench transport unchanged) | AC on MG-1109: the route calls the ring's switch path, with no switching of its own. Soft order after B2 |
| EH-b/c/d runner files | MG-1078 (dry-run, unknown keys in real_validation), MG-1081 (moves real_validation to mg_real_run) | NEW, sequenced after MG-1081 to avoid editing files mid-move; NEW-1 = MG-1078 (DONE-BY) |
| EH-d disk full, crash | MG-1092 fault map (disk full, crash save), MG-1025 atomic writer | AC on MG-1092 (its fault map gets the runner rows); C4 reuses MG-1025. The runner code is NEW |
| EH child-start popup (0xc0000142) | MG-1027 runBounded (held), IDEA-22 | AC on MG-1027 before its implement: SetErrorMode / CREATE_DEFAULT_ERROR_MODE in child launchers, plus a census of the other launchers |
| Role limit + pricing (C5) | MG-1079 truncation (album bible 4096), MG-1101 final turn without tools | NEW, after MG-1101 (both change how a capped tool loop ends). MG-1079 keeps the album-bible cap; D1 owns the compact stage |
| role_tools.cpp header comment | C5 files | FOLD into C5 (a one-line chore) |
| daw_* vacuous row | crosswalk row 3a; OD-R8-15 audit | MERGE: one item, A1. The audit references it |
| IDEA-18 precision loss | MG-1041 (MG-1037 has ppq_not_integral) | AC on MG-1041 (report only), not NEW |
| NEW-2 allowlist | MG-1078 (real_validation only) | NEW (C1), on other files; shares the unknown-key refusal code style with MG-1078 |
| E1 SMF V4 | MG-1038 (converged overlap compare) | NEW; V2/V3 stay reproducible |
| I1/I3 oracles | MG-1048 parity, MG-1102/1106 | NEW, after MG-1048; disjoint metrics |
| D5 corpus route | MG-1044 lineage/replay, the 400 USD study | NEW, HOLD; the rerun is labelled and never replaces the frozen records |

### R4. Blockers on the owner

| Blocker | Gates |
|---|---|
| Q1: REAPER install and licence (install state unknown; no licence on record) | NG-F2, the host halves of MG-1089..1091, rows 26/29/45-48 |
| Q4: the Lua exception in the owner's own words in the lead session (CLAUDE.md hard rules) | NG-F Lua edits; the .lua rule in no_python_tooling |
| A dated cap for each paid item | rows 37/38, any feasibility pilot, a paid D5 rerun, any paid check of D2/D3 |
| One allocation approval per NG group at the amendment window (the `mg_ledger extend` quote) | every NG id |
| Confirm the B1 pre-send retry time budget (recommended default: 120 s, then a clean stop) and that a definite-refusal resend on the next key fits the no-resend rule. Non-blocking: the 23:00/23:09/23:18 words cover it | NG-B specify |
| Row 64 personal profile: separate approval after POP-06 | H (not counted) |

**T1/T2 gating:**
- C5's role-limit half waits for T2.
  - If 1500 tokens / 8 turns beats 400 / 4 within cost: derive the limit from the budget.
  - If there is no gain: keep 400 and ship only the honest pricing.
- If T2 is late, the pricing half splits off and lands first, keeping the cap check an upper bound.
- T1 retires row 27 as offline analysis. It gates no engineering item.

## Waves at a glance

| Wave | Group | Items | Branch | Slot (roster) |
|---|---|---|---|---|
| 1 | G1 governance tools (tools/ledger, new repo_check checks) | 5: MG-1000..MG-1004 | `round8/mg-1000-1004-governance` (all five converged; waits for the integ merge) | done |
| 1 | G2 census and baseline | 6: MG-1005..MG-1010 | `round8/mg-1005-1010-census` | slot-2 |
| 1 | G3 build and CI | 4: MG-1011..MG-1014 | `round8/mg-1011-1014-buildci` | slot-3 |
| 1 | G4 experiment catalog and offline sources (partly research-decided; small builds) | 3: MG-1015..MG-1017 | `round8/mg-1015-1017-crosswalk` | slot-5 |
| 1b | G5 canonical resources | 5: MG-1018..MG-1022 | `round8/mg-1018-1022-resources` | slot-1 |
| 1b | G6 shared utilities | 5: MG-1023..MG-1027 | `round8/mg-1023-1027-errors-helpers` (MG-1023..1026 done at 4a43f9d37, MG-1026 T016 open by design; MG-1027 held) | done; slot-8 now G9 |
| 2 | G7 layout and bounded parsers | 5: MG-1028..MG-1032 | MG-1028..1030 implementing on `round8/mg-1028-1030-split` (slot-5); MG-1031/1032 through analyze on `round8/mg-1031-1032-scanner` (slot-1), MG-1031 implement after MG-1029 | slot-5, slot-1 |
| 2 | G8 test layout and selection | 4: MG-1033..MG-1036 | MG-1036 implementing with MG-1051/1052 on `round8/mg-1036-1052-select-release` (slot-3); MG-1033..1035 not yet assigned | slot-3 |
| 2 | G9 SMF contract and export pack (F11 with F12) | 5: MG-1037..MG-1041 | MG-1037 done; MG-1038..1041 implementing on `round8/mg-1037-1041-smf` | slot-8 |
| 2 | G10 native experiment kit (F46, absorbs F29, F30, F32, F37) | 8: MG-1042, MG-1043, MG-1044, MG-1045, MG-1046, MG-1103, MG-1109, MG-1110 | MG-1110 implemented and converged; the other seven through analyze on `round8/mg-1042-1110-expkit` (2a98ef97e); MG-1042 implement after MG-1032 | paused (slot freed) |
| 2 | G11 independent oracles | 6: MG-1047, MG-1048, MG-1049, MG-1050, MG-1102, MG-1106 | MG-1047/1049/1050 implementing on `round8/mg-1047-1050-oracles` (research scope changes applied); MG-1048 after MG-1042; MG-1102/1106 not started | slot-2 |
| 2 | G12 readiness tooling | 3: MG-1051..MG-1053 | MG-1051/1052 implementing on `round8/mg-1036-1052-select-release` (slot-3); MG-1053 not started | slot-3 |
| 3 | G13 actual-note intent and inspector (F13 with F21) | 8: MG-1054, MG-1055, MG-1056, MG-1057, MG-1058, MG-1104, MG-1105, MG-1107 | not started | none yet |
| 3 | G14 scoped and contextual regeneration | 4: MG-1059..MG-1062 | not started | none yet |
| 3 | G15 groove and loop-to-song | 5: MG-1063..MG-1067 | not started | none yet |
| 3 | G16 recipes, motif and audition core | 6: MG-1068, MG-1069, MG-1070, MG-1071, MG-1072, MG-1108 | not started | none yet |
| 3 | G17 studio tasks | 5: MG-1073..MG-1077 | not started | none yet |
| 4 | G18 paid safety (X06) | 6: MG-1078, MG-1079, MG-1080, MG-1081, MG-1082, MG-1101 | not started | none yet |
| 4 | G19 Python closure and retirement (X06) | 5: MG-1083..MG-1087 | not started | none yet |
| 4 | G20 DAW qualification (F22) | 4: MG-1088..MG-1091 | not started | none yet |
| 4 | G21 reliability (F40) | 3: MG-1092..MG-1094 | not started | none yet |
| 5 | G22 qualification and final documents | 6: MG-1095..MG-1100 | not started | none yet |
| P (docs) | Documentation system (V-model, Sphinx + sphinx-needs), Wave P planning only | 12 proposed handles DV-01..DV-12 (not authorized for allocation, steer 11.10) | no branch; Wave 0 after owner activation post evidence lane | none |

## Status

Status is the ledger `state` of each record in `.autonomy/ledger.json` on `round8/integ` (the branch-local pending ledger). This file never sets it; `mg_ledger` does. At this revision: 111 pending (111 items, MG-1000..MG-1110).

## Items

Columns: id and title as in the ledger; status = ledger state; group and slot from the roster (blank when not started); predecessors = the ledger's predecessor list (further non-id conditions are in the item's scope in the ledger and in the feature list); Spec Kit folder = the ledger's `spec_path`, with the branch that holds it when it exists; acceptance = the ledger's acceptance ids, defined in Part B section 6 unless the row names another source.

### Wave 1

#### G1 governance tools (tools/ledger, new repo_check checks)

Branch `round8/mg-1000-1004-governance`, slot-1 (done; slot now G5): all five converged on the branch; waits for the merge into round8/integ.

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1000 | F01-a MG-769 pass record check and owner authority matrix | pending | none | `specs/1000-mg-1000-mg-769-pass-record-check/` (on `round8/mg-1000-1004-governance`) | R8F01-AC03, AC04 (Part B §6) |
| MG-1001 | F01-b Ledger roundtrip, stale concurrent allocation refusal, status accounting | pending | none | `specs/1001-mg-1001-ledger-roundtrip-status-accounting/` (on `round8/mg-1000-1004-governance`) | R8F01-AC01, AC05, AC06 (Part B §6) |
| MG-1002 | F04 Integration review: ref drift, authorized cherry-picks, allowed paths | pending | none | `specs/1002-mg-1002-integration-review/` (on `round8/mg-1000-1004-governance`) | R8F04-AC01, AC03, AC05 (AC02, AC04, AC06 runbook text drafted for the lead) (Part B §6) |
| MG-1003 | F02-a Reachable spec history read API | pending | MG-1001 | `specs/1003-mg-1003-reachable-spec-history-read-api/` (on `round8/mg-1000-1004-governance`) | R8F02-AC01, AC02, AC03, AC05 (Part B §6) |
| MG-1004 | F03-a Disposition table for every governance check | pending | MG-1000 | `specs/1004-mg-1004-disposition-table-every-governance-check/` (on `round8/mg-1000-1004-governance`) | R8F03-AC05, AC06 (Part B §6) |

#### G2 census and baseline

Branch `round8/mg-1005-1010-census`, slot-2: in progress.

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1005 | F05-a `mg_repo_check test-census` from the ctest json-v1 reader | pending | none | `specs/1005-mg-1005-mg-repo-check-test-census/` (on `round8/mg-1005-1010-census`) | R8F05-AC02, AC05 (Part B §6) |
| MG-1006 | F05-b LOC classification, docs-read trace, regex census, dependency graph | pending | MG-1005 | `specs/1006-mg-1006-loc-classification-docs-read-trace/` (on `round8/mg-1005-1010-census`) | R8F05-AC01, AC03, AC04, AC06 (Part B §6) |
| MG-1007 | F24-a Capability catalog TSV per preset/platform | pending | MG-1005 | `specs/1007-mg-1007-capability-catalog-tsv-per-preset/` (on `round8/mg-1005-1010-census`) | R8F24-AC01, AC05, AC06 (Part B §6) |
| MG-1008 | F27-F (F28) Build and generation timing tooling | pending | MG-1005 | `specs/1008-mg-1008-build-timing-tooling/` (on `round8/mg-1005-1010-census`) | R8F28-AC01..AC03 tooling, AC04..AC06 samples (Part B §6) |
| MG-1009 | F06-a Repeatable baseline, timing hygiene, coverage denominator | pending | MG-1005, MG-1008 | `specs/1009-mg-1009-repeatable-baseline-timing-hygiene-coverage/` (on `round8/mg-1005-1010-census`) | R8F06-AC01, AC02, AC03 (Part B §6) |
| MG-1010 | F06-b Musical, DAW and cost baselines | pending | MG-1009 | `specs/1010-mg-1010-musical-daw-cost-baselines/` (on `round8/mg-1005-1010-census`) | R8F06-AC04, AC05, AC06 (Part B §6) |

#### G3 build and CI

Branch `round8/mg-1011-1014-buildci`, slot-3: in progress.

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1011 | F27-A CI signal: concurrency and cancel policy | pending | none | `specs/1011-mg-1011-ci-signal-concurrency-cancel-policy/` (on `round8/mg-1011-1014-buildci`) | R8F27-AC04, AC05 (Part B §6) |
| MG-1012 | F27-B Byte-equal release-folder manifest | pending | MG-1011 | `specs/1012-mg-1012-byte-equal-release-folder-manifest/` (on `round8/mg-1011-1014-buildci`) | R8F27 repro item (`specs/1012-mg-1012-byte-equal-release-folder-manifest/spec.md`; master plan AC to be added in the amendment window) (Part B §6) |
| MG-1013 | F27-C Tools, tests and research-tools build option split | pending | MG-1006 | `specs/1013-mg-1013-tools-tests-research-tools-build/` (on `round8/mg-1011-1014-buildci`) | R8F27-AC01, AC02, AC03, AC06 (Part B §6) |
| MG-1014 | F27-D (F26) Tiers T0 fast, T1 gate, T2 extended, T3 release | pending | MG-1007 | `specs/1014-mg-1014-test-tiers/` (on `round8/mg-1011-1014-buildci`) | R8F26-AC05, AC06 (Part B §6) |

#### G4 experiment catalog and offline sources (partly research-decided; small builds)

Branch `round8/mg-1015-1017-crosswalk`, slot-5: in progress.

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1015 | F31-A 42-entry crosswalk | pending | none | `specs/1015-mg-1015-42-entry-crosswalk/` (on `round8/mg-1015-1017-crosswalk`) | R8F31-AC01, AC03 (Part B §6) |
| MG-1016 | F31-B Invariant-only tests for the 18 entries | pending | MG-1015 | `specs/1016-mg-1016-invariant-only-tests-18-entries/` (on `round8/mg-1015-1017-crosswalk`) | R8F31-AC02, AC04, AC05 (Part B §6) |
| MG-1017 | F36 Native offline `mg_evidence sources check` | pending | MG-1013 | `specs/1017-mg-1017-native-offline-mg-evidence-sources/` (on `round8/mg-1015-1017-crosswalk`) | R8F36-AC01..AC06 (Part B §6) |

### Wave 1b

#### G5 canonical resources

Branch `round8/mg-1018-1022-resources`, slot-1: in progress (MG-1022 Windows-held after analyze).

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1018 | F07-1 (+F07-3) Canonical resources tree, manifest and CMake embed | pending | MG-1003, MG-1006 | `specs/1018-mg-1018-canonical-resources-tree/` (on `round8/mg-1018-1022-resources`) | R8F07-AC01, AC03, AC06 (Part B §6) |
| MG-1019 | F07-2 MGL diagnostics registry moved to resources/mgl | pending | MG-1018 | `specs/1019-mg-1019-mgl-diagnostics-registry-moved-resources/` (on `round8/mg-1018-1022-resources`) | R8F07-AC02 (Part B §6) |
| MG-1020 | F07-5 Move the Lua and Ableton host scripts to tools/daw | pending | MG-1018 | `specs/1020-mg-1020-move-lua-ableton-host-scripts/` (on `round8/mg-1018-1022-resources`) | R8F07-AC04 (part), AC05 (Part B §6) |
| MG-1021 | F03-b Doc-dependent critical checks move to typed data | pending | MG-1004, MG-1018 | `specs/1021-mg-1021-doc-dependent-critical-checks-move/` (on `round8/mg-1018-1022-resources`) | R8F03-AC02 (Part B §6) |
| MG-1022 | F07-4 Explicit research inputs: remove implicit docs defaults | pending | MG-1018 | `specs/1022-mg-1022-explicit-research-inputs-remove-implicit/` (not created yet) | R8F07-AC04 (part) (Part B §6) |

#### G6 shared utilities

Branch `round8/mg-1023-1027-errors-helpers`, slot-8: in progress (MG-1027 Windows-held).

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1023 | F08-1 Explicit error convention, exit-code table, no-throw helpers | pending | MG-1006 | `specs/1023-mg-1023-explicit-error-convention-exit-code/` (on `round8/mg-1023-1027-errors-helpers`) | supports R8F08-AC01..AC06 (Part B §6) |
| MG-1024 | F08-2 JSON precision, UTF-8 check and deterministic ordering | pending | MG-1023 | `specs/1024-mg-1024-json-precision-utf8/` (on `round8/mg-1023-1027-errors-helpers`) | R8F08-AC01, AC05 (Part B §6) |
| MG-1025 | F08-3 One durable atomic writer, read and path helpers | pending | MG-1018, MG-1023 | `specs/1025-mg-1025-one-durable-atomic-writer-read/` (on `round8/mg-1023-1027-errors-helpers`) | R8F08-AC02 (Part B §6) |
| MG-1026 | F08-4 SHA-256, CRC-32 and FNV helpers in one place | pending | MG-1023 | `specs/1026-mg-1026-hash-helpers/` (on `round8/mg-1023-1027-errors-helpers`) | R8F08-AC03, AC06 (Part B §6) |
| MG-1027 | F08-5 `runBounded` in mg_platform | pending | MG-1023 | `specs/1027-mg-1027-runbounded-mg-platform/` (on `round8/mg-1023-1027-errors-helpers`) | R8F08-AC04 (Part B §6) |

### Wave 2

#### G7 layout and bounded parsers

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1028 | F09-a Dead-code removal and round-name renames of repo_check checks | pending | MG-1006, MG-1023, MG-1024, MG-1025, MG-1026 | `specs/1028-mg-1028-dead-code-removal-round-name/` (not created yet) | R8F09-AC02, AC04 (Part B §6) |
| MG-1029 | F09-b Product target split and moves of analysis, midi, export, ai | pending | MG-1009, MG-1013, MG-1028 | `specs/1029-mg-1029-product-target-split-moves-analysis/` (not created yet) | R8F09-AC01, AC03, AC06 (Part B §6) |
| MG-1030 | F09-c Moves of generators, orchestration, cli, mcp | pending | MG-1029 | `specs/1030-mg-1030-moves-generators-orchestration-cli-mcp/` (not created yet) | R8F09-AC05 (Part B §6) |
| MG-1031 | F10-a Boundary secret scanner replacing regex redaction | pending | MG-1006, MG-1024, MG-1029 | `specs/1031-mg-1031-boundary-secret-scanner-replacing-regex/` (not created yet) | R8F10-AC02, AC03, AC05 (Part B §6) |
| MG-1032 | F10-b Simple-id checks without regex and retained-regex bounds | pending | MG-1031 | `specs/1032-mg-1032-simple-id-checks-without-regex/` (not created yet) | R8F10-AC01, AC04, AC06 (Part B §6) |

#### G8 test layout and selection

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1033 | F24-b Capability layout moves of tests | pending | MG-1004, MG-1007, MG-1029 | `specs/1033-mg-1033-capability-layout-moves-tests/` (not created yet) | R8F24-AC04 (Part B §6) |
| MG-1034 | F24-c Test parameterization and per-test temp isolation | pending | MG-1033 | `specs/1034-mg-1034-test-parameterization-per-test-temp/` (not created yet) | R8F24-AC02, AC03 (Part B §6) |
| MG-1035 | F25 Minimal C++ fixtures replacing the 23 recorded.tar.gz | pending | MG-1033 | `specs/1035-mg-1035-minimal-c-fixtures-replacing-23/` (not created yet) | R8F25-AC01..AC06 (Part B §6) |
| MG-1036 | F27-E (F26) Dependency-aware test selection | pending | MG-1004, MG-1006, MG-1014 | `specs/1036-mg-1036-dependency-aware-test-selection/` (not created yet) | R8F26-AC01..AC04 + R8F03-AC03, AC04 (Part B §6) |

#### G9 SMF contract and export pack (F11 with F12)

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1037 | F11-1 SMF oracle contract byte fixtures and error offsets | pending | MG-1018, MG-1023 | `specs/1037-mg-1037-smf-oracle-contract-byte-fixtures/` (not created yet) | R8F11-AC01, AC02, AC05 (Part B §6) |
| MG-1038 | F11-2 SMF product/oracle overlap compare and program-change rule | pending | MG-1037 | `specs/1038-mg-1038-smf-product-oracle-overlap-compare/` (not created yet) | R8F11-AC03, AC06 (Part B §6) |
| MG-1039 | F11-3 Odd-meter tempo map, common origin, one conductor in the pack | pending | MG-1010, MG-1038 | `specs/1039-mg-1039-odd-meter-tempo-map-common/` (not created yet) | R8F11-AC04, R8F12-AC01, AC03 (Part B §6) |
| MG-1040 | F11-4 Section clips in the export pack | pending | MG-1039 | `specs/1040-mg-1040-section-clips-export-pack/` (not created yet) | R8F12-AC02 (Part B §6) |
| MG-1041 | F11-5 Bundle staging, replace consent and repeat-export byte identity | pending | MG-1025, MG-1040 | `specs/1041-mg-1041-bundle-staging-replace-consent-repeat/` (not created yet) | R8F12-AC04, AC05 (Part B §6) |

#### G10 native experiment kit (F46, absorbs F29, F30, F32, F37)

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1042 | F46 KIT-01 `mg.kit.definition/1` typed definitions outside docs | pending | MG-1018, MG-1022, MG-1023, MG-1024, MG-1032 | `specs/1042-mg-1042-kit-definitions/` (not created yet) | R8F29-AC01, AC04, AC05, AC06 (Part B §6) |
| MG-1043 | F46 KIT-02 Versioned operation registry and modes | pending | MG-1042 | `specs/1043-mg-1043-kit-operation-registry/` (not created yet) | R8F29-AC02, AC03, R8F30-AC01..AC06 (Part B §6) |
| MG-1044 | F46 KIT-03 Attempt lineage, artifact integrity and replay | pending | MG-1025, MG-1043 | `specs/1044-mg-1044-kit-attempt-lineage/` (not created yet) | R8F32-AC01..AC06 (Part B §6) |
| MG-1045 | F46 KIT-04/05 Independent paired checks and blind listening packet | pending | MG-1037, MG-1044 | `specs/1045-mg-1045-kit-paired-checks-listening/` (not created yet) | R8F37-AC03 + verification (Part B §6) |
| MG-1046 | F46 KIT-06 Versioned dev corpus and promotion record | pending | MG-1045 | `specs/1046-mg-1046-kit-dev-corpus-promotion/` (not created yet) | R8F37-AC01, AC02, AC04, AC05 (Part B §6) |
| MG-1103 | REV10 S-10 Negative and positive controls N1-N4 and P1-P3 | pending | MG-1045, MG-1050, MG-1059, MG-1102 | `specs/1103-mg-1103-negative-positive-controls/` (not created yet) | `docs/lab/research-review-audit/rev10-round8-handoff.md` section 11 (handoff on research/paper at 32c168faf): on a dev brief with n = 20 locked notes, N_scope = 12 and 3 scope checks, the N1, N2, N3, N4, P1 and P2 values given there, each reproduced by both product and oracle |
| MG-1109 | Scoped paid request builder: S, W and S-nolock templates on a new paid route | pending | MG-1044 | `specs/1109-mg-1109-scoped-paid-request-builder/` (not created yet) | the scoped request shape, the S, W and S-nolock templates and their mock/zero-transport tests of `docs/lab/research-review-audit/design-gap-routes.md` sections 1, 2, 4 (route B, S-nolock) and 6 (route C, W whole-song) (research/paper at d00a009aa) and `docs/lab/research-review-audit/option3-400-proposal.md` (research/paper at f0037281d); no test makes a paid call |
| MG-1110 | FB-076 Brief overlap-audit tool (`mg_evidence`, counts only) | pending | none | `specs/1110-mg-1110-brief-overlap-audit-tool/` (not created yet) | `docs/lab/paper/findings-backlog.md` FB-076 (research/paper at 88ef63c85, sha256 9ef4680528627cd850911ed38291fa065f3007374d5cf65d07b710ee0e3f57ed): OA-1..OA-7 give the written values; three planted motif pairs give the stated verdicts (a transposed copy is flagged, a one-note change in a 6-note theme is not, a scale run is exempt); the report names the rules-file sha256 and the tool version; the output holds no brief text |

#### G11 independent oracles

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1047 | F33-a Stats oracle independence, paired exact and proportions | pending | MG-1015, MG-1026 | `specs/1047-mg-1047-stats-oracle-independence-paired-exact/` (not created yet) | R8F33-AC01, AC02, AC03 (Part B §6) |
| MG-1048 | F33-b Stats oracle adjustments, bootstrap and parity | pending | MG-1042, MG-1047 | `specs/1048-mg-1048-stats-oracle-adjustments-bootstrap-parity/` (not created yet) | R8F33-AC04, AC05, AC06 (Part B §6) |
| MG-1049 | F34-a Theory oracle: key finder, voice leading, spacing, cadence | pending | MG-1047 | `specs/1049-mg-1049-theory-oracle-key-finder-voice/` (not created yet) | R8F34-AC01..AC04 (Part B §6) |
| MG-1050 | F34-b Theory oracle parity and consumers | pending | MG-1015, MG-1049 | `specs/1050-mg-1050-theory-oracle-parity-consumers/` (not created yet) | R8F34-AC05, AC06 (Part B §6) |
| MG-1102 | REV10 S-2/S-7 O2/O3 locked-material and edit-cost oracle with pinned fixtures G01-G21 | pending | MG-1037 | `specs/1102-mg-1102-lock-edit-cost-oracle-fixtures/` (not created yet) | the planted-case table and independence rules R1-R7 of `docs/lab/research-review-audit/rev10-round8-handoff.md` section 3, and section 8 (21 of 21 cases pass on both sides, 21 of 21 perturbed runs fail on both sides with the perturbed field named, fixture manifest sha256 equal to the S-6 value) (handoff on research/paper at 32c168faf) |
| MG-1106 | REV12 Independent port of the baseline composite members | pending | MG-1105 | `specs/1106-mg-1106-independent-baseline-composite-port/` (not created yet) | `docs/lab/research-review-audit/rev12-construct-checks.md` (research/paper at 51932a979) section 4 item 4 and the planted cases of sections 3.3-3.13 with research's values; governance.oracle_independence lists the port |

#### G12 readiness tooling

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1051 | F41-A Typed release checklist and exact-candidate binding | pending | MG-1002, MG-1004 | `specs/1051-mg-1051-typed-release-checklist-exact-candidate/` (not created yet) | R8F42-AC01, R8F45-AC03, AC05 (Part B §6) |
| MG-1052 | F41-B Disposable candidate checks | pending | MG-1007, MG-1008, MG-1051 | `specs/1052-mg-1052-disposable-candidate-checks/` (not created yet) | R8F42-AC02, AC04, AC06 (Part B §6) |
| MG-1053 | F44 Documentation count and link checks | pending | MG-1006 | `specs/1053-mg-1053-documentation-count-link-checks/` (not created yet) | R8F44-AC01..AC06 (Part B §6) |

### Wave 3

#### G13 actual-note intent and inspector (F13 with F21)

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1054 | F13-a Finding type, location format and actual-event checks | pending | MG-1010, MG-1018, MG-1023, MG-1032, MG-1037 | `specs/1054-mg-1054-finding-type-location-format-actual/` (not created yet) | R8F13-AC01..AC06, R8F21-AC06 (Part B §6) |
| MG-1055 | F13-b Inspector findings and opt-in findings JSON | pending | MG-1038, MG-1054 | `specs/1055-mg-1055-inspector-findings/` (not created yet) | R8F21-AC01, AC02, AC03 (Part B §6) |
| MG-1056 | G3 hooks Hook checks on actual notes (POP-01) | pending | MG-1054 | `specs/1056-mg-1056-hook-checks-actual-notes/` (not created yet) | POP-01, R8F13-AC03 advisory (Part B §6) |
| MG-1057 | F13-c Repair inside protected scope refused | pending | MG-1054 | `specs/1057-mg-1057-repair-inside-protected-scope-refused/` (not created yet) | R8F21-AC04 (Part B §6) |
| MG-1058 | F13-d Metric relations: accent_alignment fix and declaration check | pending | MG-1054 | `specs/1058-mg-1058-metric-relations-accent-alignment-fix/` (not created yet) | metric relations (`specs/1058-mg-1058-metric-relations-accent-alignment-fix/spec.md`) (Part B §6) |
| MG-1104 | REV12 C_F/C_W Distinct composite names and a planted gaming case | pending | MG-1058 | `specs/1104-mg-1104-distinct-composite-names-gaming-case/` (not created yet) | `docs/lab/research-review-audit/rev12-construct-checks.md` (research/paper at 51932a979) sections 3.3 and 5 (risk 1): distinct names in CLI output and reports, refusal of the old name with a pointer, and the F-rep/F-CT1 planted case |
| MG-1105 | REV12 C_W Weight-profile composite on SMF input without silent renormalisation | pending | MG-1104 | `specs/1105-mg-1105-weight-composite-smf-no-renormalisation/` (not created yet) | `docs/lab/research-review-audit/rev12-construct-checks.md` (research/paper at 51932a979) sections 3.4, 3.11, 3.12 and 5 (risk 3): unknown weight units reported, energy_arc_fit and role_separation undefined with a reason on those inputs |
| MG-1107 | FB-024 One melody-line rule across metric families | pending | MG-1058 | `specs/1107-mg-1107-one-melody-line-rule/` (not created yet) | `docs/lab/paper/findings-backlog.md` (research/paper at c26ed7ecb) FB-024: on the dev set, report the share of songs where the lines differ and the metric deltas; after the change all families read the same line |

#### G14 scoped and contextual regeneration

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1059 | F14-a Scoped regeneration: locks, crossing notes, stale revision, determinism | pending | MG-1010, MG-1030, MG-1038, MG-1054 | `specs/1059-mg-1059-scoped-regeneration-locks-crossing-notes/` (not created yet) | R8F14-AC01, AC02, AC03, AC05 (Part B §6) |
| MG-1060 | F14-b Reject and undo restore the exact old revision | pending | MG-1059 | `specs/1060-mg-1060-reject-undo-restore-exact-old/` (not created yet) | R8F14-AC04 (= R8F21-AC05), AC06 (Part B §6) |
| MG-1061 | F15-a Read-only RegionContext with harmonic and rhythm joins | pending | MG-1060 | `specs/1061-mg-1061-read-only-regioncontext-harmonic-rhythm/` (not created yet) | R8F15-AC01, AC02, AC04 (Part B §6) |
| MG-1062 | F15-b Motif continuity, constraint conflict, fair two-arm comparison | pending | MG-1043, MG-1061 | `specs/1062-mg-1062-motif-continuity-constraint-conflict-fair/` (not created yet) | R8F15-AC03, AC05, AC06 (Part B §6) |

#### G15 groove and loop-to-song

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1063 | F18-a (slice 1) Rhythm guide, swing and kick/bass accents | pending | MG-1010, MG-1037, MG-1044, MG-1054 | `specs/1063-mg-1063-rhythm-guide-swing-accents/` (not created yet) | R8F18-AC01, AC02, AC05 (Part B §6) |
| MG-1064 | F18-b (slice 2) Dynamics curve and articulation | pending | MG-1063 | `specs/1064-mg-1064-dynamics-curve-articulation/` (not created yet) | R8F18-AC03, AC04 (Part B §6) |
| MG-1065 | F18-c (slice 3) 7/8 2+2+3 through additiveMeter | pending | MG-1064 | `specs/1065-mg-1065-seven-eight-additive-meter/` (not created yet) | R8F18-AC06 (Part B §6) |
| MG-1066 | F17-a Eight-bar source to song | pending | MG-1044, MG-1054, MG-1063 | `specs/1066-mg-1066-eight-bar-source-song/` (not created yet) | R8F17-AC01, AC03, AC04, AC06 (Part B §6) |
| MG-1067 | F17-b Odd meter and long form in song from source | pending | MG-1065, MG-1066 | `specs/1067-mg-1067-odd-meter-long-form-song/` (not created yet) | R8F17-AC02, AC05 (Part B §6) |

#### G16 recipes, motif and audition core

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1068 | F19-a Recipes interface, validation, CLI and MCP tools | pending | MG-1010, MG-1018, MG-1023, MG-1030, MG-1032 | `specs/1068-mg-1068-recipes-interface-validation-cli-mcp/` (not created yet) | R8F19-AC01, AC03 (Part B §6) |
| MG-1069 | F19-b Recipe lifecycle and promotion | pending | MG-1044, MG-1068 | `specs/1069-mg-1069-recipe-lifecycle-promotion/` (not created yet) | R8F19-AC02, AC04, AC05, AC06 (Part B §6) |
| MG-1070 | F16-a Motif identity: hook answer, rhythmic variation, phrase ending | pending | MG-1054, MG-1059 | `specs/1070-mg-1070-motif-identity-hook-answer-rhythmic/` (not created yet) | R8F16-AC01, AC02, AC03 (Part B §6) |
| MG-1071 | F16-b Imported motif, audition and MGL fold diagnostic | pending | MG-1070 | `specs/1071-mg-1071-imported-motif-audition-mgl-fold/` (not created yet) | R8F16-AC04, AC05, AC06 (Part B §6) |
| MG-1072 | F20-a Variant distinctness, reject-all and aligned switch plan | pending | MG-1010, MG-1059, MG-1068, MG-1071 | `specs/1072-mg-1072-variant-distinctness-reject-all-aligned/` (not created yet) | R8F20-AC02, AC04, AC03 (core) (Part B §6) |
| MG-1108 | FB-028 Plan-to-MGL realisation keeps the declared mode | pending | none | `specs/1108-mg-1108-plan-to-mgl-keeps-declared-mode/` (not created yet) | `docs/lab/paper/findings-backlog.md` (research/paper at c26ed7ecb) FB-028: `cli.r6_lab_arm_minor_mode`, arms A1 and A2 for P001 seed 2026 have F# below 1% of duration, and the stored and notes-only keys read D minor |

#### G17 studio tasks

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1073 | F20-b Audition panels: duplicates, difference, stop and refusal journey | pending | MG-1072 | `specs/1073-mg-1073-audition-panels-duplicates-difference-stop/` (not created yet) | R8F20-AC03 (UI), AC05 (Part B §6) |
| MG-1074 | F23-1 First-song task path audit | pending | MG-1055, MG-1072 | `specs/1074-mg-1074-first-song-task-path-audit/` (not created yet) | R8F23-AC01 (automated) (Part B §6) |
| MG-1075 | F23-2 Develop-idea task path | pending | MG-1060, MG-1074 | `specs/1075-mg-1075-develop-idea-task-path/` (not created yet) | R8F23-AC02 (Part B §6) |
| MG-1076 | F23-3 Keyboard journeys, focus, small window and large font | pending | MG-1075 | `specs/1076-mg-1076-keyboard-journeys-focus-small-window/` (not created yet) | R8F23-AC03, AC04 (Part B §6) |
| MG-1077 | F23-4 Recovery messages for invalid brief and export failure | pending | MG-1041, MG-1076 | `specs/1077-mg-1077-recovery-messages-invalid-brief-export/` (not created yet) | R8F23-AC05 (Part B §6) |

### Wave 4

#### G18 paid safety (X06)

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1078 | F39-A Authorization record and real dry-run | pending | MG-1024, MG-1043 | `specs/1078-mg-1078-authorization-record-real-dry-run/` (not created yet) | R8F39-AC01, AC04 (Part B §6) |
| MG-1079 | F39-B Share cap, durable reserve, no resend, deadlines, truncation | pending | MG-1078 | `specs/1079-mg-1079-share-cap-durable-reserve/` (not created yet) | R8F39-AC02, AC03, AC05 (Part B §6) |
| MG-1080 | F39-C Payload minimisation and leak checks through the F10 scanner | pending | MG-1031, MG-1078 | `specs/1080-mg-1080-payload-minimisation-leak-checks-through/` (not created yet) | R8F39-AC06 (Part B §6) |
| MG-1081 | F39-D (with F27-C) Paid program split into mg_real_run | pending | MG-1013, MG-1078 | `specs/1081-mg-1081-paid-program-split/` (not created yet) | paid program split (Part B §6) |
| MG-1082 | F35-A MG-965 reconciliation and thin wrapper replacement | pending | MG-1015, MG-1081 | `specs/1082-mg-1082-mg-965-reconciliation-thin-wrapper/` (not created yet) | R8F35-AC01, AC03 (Part B §6) |
| MG-1101 | F39-E Final turn without tools at the tool-loop limit | pending | MG-1078, MG-1079 | `specs/1101-mg-1101-final-turn-without-tools/` (not created yet) | R8F39-AC02, AC03 (spec item from the RP-031 A+B research finding; appended id so no row is renumbered) (Part B §6) |

#### G19 Python closure and retirement (X06)

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1083 | F35-B Family D Python tests converted to C++ or CMake | pending | MG-1014, MG-1082 | `specs/1083-mg-1083-family-d-python-tests-converted/` (not created yet) | R8F35-AC02 (Part B §6) |
| MG-1084 | F35-C No-Python policy test and Python retirement | pending | MG-1048, MG-1050, MG-1083 | `specs/1084-mg-1084-no-python-policy-test-python/` (not created yet) | R8F35-AC04, AC05, AC06 (Part B §6) |
| MG-1085 | F31-C Entry retirements and kit-op migration | pending | MG-1016, MG-1046, MG-1082 | `specs/1085-mg-1085-entry-retirements-kit-op-migration/` (not created yet) | R8F31-AC06 + the 15 retirements (Part B §6) |
| MG-1086 | F02-b Feature lifecycle and specs/ folder deletion | pending | MG-1003 | `specs/1086-mg-1086-feature-lifecycle-specs-folder-deletion/` (not created yet) | R8F02-AC04, AC06 (Part B §6) |
| MG-1087 | F03-c Retire obsolete checks and relabel | pending | MG-1021, MG-1036, MG-1086 | `specs/1087-mg-1087-retire-obsolete-checks-relabel/` (not created yet) | R8F03-AC01 (Part B §6) |

#### G20 DAW qualification (F22)

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1088 | F22-1 DAW report schema 2 and exact comparator | pending | MG-1020, MG-1040 | `specs/1088-mg-1088-daw-report-schema-2-exact/` (not created yet) | R8F22-AC01, AC03 (native) (Part B §6) |
| MG-1089 | F22-2 Pack and clip placement check | pending | MG-1041, MG-1088 | `specs/1089-mg-1089-pack-clip-placement-check/` (not created yet) | R8F22-AC02 (native) (Part B §6) |
| MG-1090 | F22-3 Scripted DAW edit and reimport compare | pending | MG-1089 | `specs/1090-mg-1090-scripted-daw-edit-reimport-compare/` (not created yet) | R8F22-AC04 (Part B §6) |
| MG-1091 | F22-4 DAW qualification evidence and support claims | pending | MG-1072, MG-1090 | `specs/1091-mg-1091-daw-qualification-evidence-support-claims/` (not created yet) | R8F22-AC05, AC06 (Part B §6) |

#### G21 reliability (F40)

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1092 | F40-A Fault map and reliability tests | pending | MG-1025, MG-1034, MG-1059 | `specs/1092-mg-1092-fault-map-reliability-tests/` (not created yet) | R8F40-AC01, AC02, AC03 + MAL, PROC (Part B §6) |
| MG-1093 | F40-B Path, symlink, device-name and Unicode tests | pending | MG-1092 | `specs/1093-mg-1093-path-symlink-device-name-unicode/` (not created yet) | R8F40-AC04 (Part B §6) |
| MG-1094 | F40-C Sanitizers, platform matrix and license rerun | pending | MG-1011, MG-1078, MG-1084, MG-1091, MG-1093 | `specs/1094-mg-1094-sanitizers-platform-matrix-license-rerun/` (not created yet) | R8F40-AC05, AC06 (Part B §6) |

### Wave 5

#### G22 qualification and final documents

| Id | Title | Status | Predecessors | Spec Kit folder | Acceptance |
|---|---|---|---|---|---|
| MG-1095 | F23-5 Owner-approved more-space control with note diff | pending | MG-1077 | `specs/1095-mg-1095-owner-approved-more-space-control/` (not created yet) | R8F23-AC06, R8F23-AC01/AC02 human parts, R8F12-AC06 (Part B §6) |
| MG-1096 | F20-c First offline song and latency on the pop slice | pending | MG-1056, MG-1066, MG-1073 | `specs/1096-mg-1096-first-offline-song-latency-pop/` (not created yet) | R8F20-AC01, AC06 (Part B §6) |
| MG-1097 | F41-C Preliminary qualification | pending | MG-1051, MG-1091, MG-1096 | `specs/1097-mg-1097-preliminary-qualification/` (not created yet) | R8F41-AC01..AC06, R8F42-AC05, R8F45-AC04 (Part B §6) |
| MG-1098 | F41-D Final readiness | pending | MG-1002, MG-1097 | `specs/1098-mg-1098-final-readiness/` (not created yet) | R8F45-AC01, AC02, AC06, R8F42-AC03 (Part B §6) |
| MG-1099 | F43-a Documentation consolidation below 40 docs | pending | MG-1018, MG-1053, MG-1086, MG-1087 | `specs/1099-mg-1099-documentation-consolidation-below-40-docs/` (not created yet) | R8F43-AC06 (Part B §6) |
| MG-1100 | F43-b The 14 final documents | pending | MG-1097, MG-1099 | `specs/1100-mg-1100-14-final-documents/` (not created yet) | R8F43-AC01..AC05 (Part B §6) |

### Documentation system (V-model, Sphinx + sphinx-needs): Wave P planning only

**Owner decisions.** steer.md 11.10, PM session 2026-12-09 about 21:35 EST, on main at 14ec612d8. The owner answered
the independent review's ten questions (11.8.5) with these option labels, all option A:

| Question | Owner answer (verbatim label) |
|---|---|
| Q1 | "A Sphinx+Needs, pilot (Rec.)" |
| Q2 | "A Narrow Python (Rec.)" |
| Q3 | "A 3 levels + optional (Rec.)" |
| Q4 | "A Mapping file (Rec.)" |
| Q5 | "A Shadow, then pilot (Rec.)" |
| Q6 | "A Signed waves (Rec.)" |
| Q7 | "A One manual, honest count (Rec.)" |
| Q8 | "A Zero-deletion pilot (Rec.)" |
| Q9 | "A Curated internal (Rec.)" |
| Q10 | "A Plan now (Rec.)" |

These answers supersede 11.9's "all recommended" record. The planning basis is the wave plan and the DV-01..DV-12
re-scope of steer.md 11.8.4 (11.10, "Effect on earlier decisions").

**What this means now:**
- **Proposed handles only.** DV-01..DV-12 are proposed handles, not authorized for allocation (steer 11.10). They have
  no MG ids, ledger records or feature-list entries, now or at the amendment window, until the owner authorizes
  allocation.
- **Wave P only.** Doc-only planning on `round8/integ` (Q10). 11.10 does not authorize allocating DV or MG ids,
  implementation, CI changes, tags, retirement or main code changes.
- **Wave 0 needs the owner's activation after the evidence lane** (11.10, "Still needs separate owner words" item 4).
  Round 8 reaching main does not activate it by itself. The CLAUDE.md Python exception (item 1) comes before Wave 0.
- **Spec Kit and `specs/` are unchanged (Q5).** The eight skills, the current folders and the CLAUDE.md Spec Kit rule
  stay. A read-only shadow projection into the manual comes later (DV-09). Any Spec Kit output change needs an owner
  amendment at the pilot (item 2).
- **No spec-folder retirement until all of the following (Q6, Q8, Q10):**
  - X06 and an explicit owner amendment (item 3);
  - a zero-deletion pilot and reader migration;
  - then only in small signed waves with per-path approval.

  Unresolved or live-pinned folders are kept. The archive tag is authorized separately. It is an optional aid to
  finding old files, not the authority or the only locator (11.8.3, "Spec retirement protocol"). No folder is named
  for deletion here (11.8.4).
- **Research records (Q9).**
  - Research-owned originals stay in place.
  - The manual holds internal curated references to them.
  - Public summaries are separately authorized.
  - DOCMOD-15 is to be amended to match.
- **Publication** of any kind needs separate owner words (item 5; DOCMOD-10).
- **Feature throughput is kept.** One dedicated docs lane at first. Product delivery continues on its existing
  dependencies (11.8.4).

#### Proposed wave plan (steer.md 11.8.4)

Acceptance, safety and docs-CI columns are in the 11.8.4 table and are not copied here.

| Wave | Scope (summary) | Starts after | Spec folders retired |
|---|---|---|---|
| P | Inventory design, authority conflicts, mapping, metamodel sketch, draft backlog (this section) | now (Q10) | zero |
| 0 | Locked separate docs environment, stable metamodel, read-only ledger and Spec Kit inventory, sample system needs and one subsystem, artifact-adapter fixtures | owner activation after the evidence lane; CLAUDE.md Python words | zero |
| 1 | Reverse-V pilot: one closed, low-risk subsystem (candidate MIDI I/O or the MGL parser, after a consumer audit) plus one active feature in shadow mode | Wave 0 accepted | zero |
| 2 | Reader and policy migration; retired-spec resolver; build-driving assets move only in separately gated work | X06 and the owner amendment (Q6) | zero until the resolver is accepted |
| 3 | First bounded retirement: up to 10 ledger-confirmed, eligible, closed folders from the pilot subsystem, in a signed catalog | Wave 2 accepted; archive policy authorized; DV-12 audit | up to 10, signed |
| 4 | Rolling subsystem waves, 10-25 eligible folders per batch, growing only on measured cost | each wave's audit | signed per wave |
| 5 | Future Spec Kit pilot and consolidation of the manual | owner amendment (Q5) | eligible completed packets only |
| 6 | Release docs, independent final audit, versioned HTML/PDF | publication separately authorized | none by default |

#### Proposed DV handles (steer.md 11.8.4 re-scope)

| Handle | Proposed deliverable | Status | Wave | Depends on | 11.10 answers | Acceptance pointer |
|---|---|---|---|---|---|---|
| DV-01 | Minimal typed metamodel and rule fixtures (see note 1) | proposed handle (not authorized for allocation, steer 11.10) | 0 | Wave 0 activation | Q1, Q3, Q4 | steer.md 11.8.3 "Recommended reverse-V method"; 11.8.4 DV-01 and the Wave 0 row |
| DV-02 | Docs Python scope, lock, licences and reproducibility (see note 2) | proposed handle (not authorized for allocation, steer 11.10) | 0 | Wave 0 activation; the owner's CLAUDE.md Python words | Q1, Q2 | 11.8.3 tool table; 11.8.4 DV-02 |
| DV-03 | Standalone docs CI, input allowlists, negative independence test, performance budgets (see note 3) | proposed handle (not authorized for allocation, steer 11.10) | 0 | DV-01, DV-02 | Q2 | 11.8.3 performance paragraph and "Artifact-only test and build contract"; 11.8.4 DV-03 and the Wave 0 row |
| DV-04 | Explicit, versioned test-to-requirement mapping file plus a read-only JUnit/manifest adapter; no CTest labels and no change to test registration (see note 4) | proposed handle (not authorized for allocation, steer 11.10) | 0-1 | DV-01, DV-03 | Q1, Q4 | 11.8.3 "Artifact-only test and build contract"; 11.8.4 DV-04 |
| DV-05 | Read-only ledger view with provenance and stale status (see note 5) | proposed handle (not authorized for allocation, steer 11.10) | 0 | DV-01, DV-03 | Q4 | 11.8.2 DOC-V9 row; 11.8.4 DV-05 |
| DV-06 | Stakeholder needs, intended workflows and a recovery inventory (see note 6) | proposed handle (not authorized for allocation, steer 11.10) | 1 | Wave 0 accepted | Q3 | 11.8.3 reverse-V method and V-layer table; 11.8.4 DV-06 and the Wave 1 row |
| DV-07 | System requirements, independent acceptance and a disposition for every obligation (see note 7) | proposed handle (not authorized for allocation, steer 11.10) | 1 | DV-06 | Q3 | 11.8.3; 11.8.4 DV-07; DOCMOD AC-021 |
| DV-08 | Component interfaces, arc42 and risk-based detailed design | proposed handle (not authorized for allocation, steer 11.10) | 1 and 4 | DV-07 | Q3 | 11.8.3 arc42/Diátaxis/ADR row; 11.8.4 DV-08 |
| DV-09 | Read-only shadow Spec Kit projection, then an owner-approved workflow pilot (see note 8) | proposed handle (not authorized for allocation, steer 11.10) | 1 (shadow), 5 (pilot) | DV-01, DV-07; the pilot needs the owner's amendment | Q5 | 11.8.2 DOC-V6 row; 11.8.4 DV-09 and the Wave 5 row |
| DV-10 | Protected path and byte catalog, retired-spec resolver, explicit owner tag policy, migration and negative tests (see note 9) | proposed handle (not authorized for allocation, steer 11.10) | 2 | DV-05; X06 and the owner amendment (Q6) | Q6, Q8 | 11.8.3 "Spec retirement protocol"; 11.8.4 DV-10 and the Wave 2 row |
| DV-11 | First signed retirement, then repeated subsystem waves (see note 10) | proposed handle (not authorized for allocation, steer 11.10) | 3-4 | DV-10 accepted; DV-12 audit; X06; amendment; per-path approval | Q6, Q8, Q10 | 11.8.4 Wave 3 and Wave 4 rows and DV-11 |
| DV-12 | Independent loss audit per wave, honest count and final release verification (see note 11) | proposed handle (not authorized for allocation, steer 11.10) | all | repeats before each retirement and at release | Q3, Q7, Q8 | 11.8.4 DV-12; DOCMOD AC-021 |

**Notes on the handles:**
1. **DV-01 metamodel.**
   - Node types: need, req, design, test, evidence, decision, limitation.
   - Typed links with cardinality rules: derives_from, refines, satisfies, verifies, evidenced_by, supersedes.
   - Three mandatory authored layers (stakeholder, system, component/interface). Detailed design and unit are optional.
     There are four verification categories (Q3).
   - The requirement lifecycle is a field kept separate from feature state.
   - Stable product ids, with aliases such as MG_001_FR_001.
   - One versioned metamodel, kept in one place.
2. **DV-02 docs environment.**
   - Sphinx, MyST and Sphinx-Needs are locked.
   - Sphinx-Test-Reports is piloted only if it works on the fixtures (Q1).
   - Direct and transitive licences and wheel hashes are recorded. Nothing is downloaded automatically.
3. **DV-03 docs CI.**
   - No product build or gate step. The docs job never builds the product, invokes CTest, calls a provider, reads
     live run trees or writes the ledger.
   - The required build checks offline internal references. The network link audit is a separate job.
   - Proposed budgets, to be measured and not assumed: cold HTML at most 120 s for 2,000 needs and 300 s for 10,000;
     a warm edit at most 30 s; peak memory at most 2 GiB.
4. **DV-04 test mapping.**
   - The stable test key is configuration + CTest name + assertion id where one applies.
   - The adapter works on a derived copy and keeps the original XML bytes.
   - Unknown, duplicate or mismatched entries are rejected. A missing result shows as unavailable or stale, never as
     a pass.
5. **DV-05 ledger view.**
   - The ledger alone owns feature status.
   - A separate coverage verdict per requirement shows missing, stale and unverified explicitly, with no write-back.
6. **DV-06 stakeholder needs.** Top-down product intent combined with observed behaviour.
7. **DV-07 system requirements.**
   - Every legacy obligation gets an independent disposition, including unimplemented, blocked, negative, privacy,
     performance and limitation items.
   - Recovered behaviour is classed observed, inferred or proposed.
   - Retired or superseded obligations stay in a provenance inventory.
8. **DV-09 Spec Kit.**
   - The shadow projection leaves the eight skills and the current `specs/` folders unchanged.
   - The pilot runs on a planted feature and covers bind, checklists, analyze, converge, gate and rollback.
   - Nothing is deleted when an item is recorded.
9. **DV-10 catalog and resolver.**
   - An append-only retirement catalog keyed by the original MG id. Each entry records the file, revision, old path,
     blob, sha256 and size, disposition, successor ids, reader mapping, approvals and rollback commit.
   - An archived-mode resolver in the ledger validators. It fails closed and does no hidden network fetch.
   - The tag is optional and separately authorized. Frozen records are never rewritten.
   - The resolver is a C++ change to `mg_ledger`, so it is a normally gated engineering item, not docs work.
10. **DV-11 retirement waves.** Up to 10 eligible closed folders from the pilot subsystem first, then 10-25 per
    subsystem wave.
11. **DV-12 audit and count.** Actual page, file and protected counts are reported (Q7).

#### Build-input readers (gated engineering items, never docs work)

steer.md 11.8.1 ("Additional verified readers") names these readers of files under `docs/`. They are not editorial
files. Each moves or changes only in a separately gated engineering item after RC1, never as documentation work,
with the generated bytes and runtime behaviour verified.

| Reader (main at 55b1cfa0d) | Input | Backlog item |
|---|---|---|
| `src/CMakeLists.txt:50-117`, MG-410 | `docs/lab/engineering/rounds/round3/design/tokens.json`, embedded in mg_core at configure time | MG-1018 (F07-1, canonical resources tree, manifest and CMake embed; G5) |
| `src/CMakeLists.txt:50-117`, MG-403 | `docs/lab/engineering/rounds/round3/design/icons/*.svg` (glob), embedded | MG-1018 |
| `src/CMakeLists.txt:50-117`, MG-598 | `docs/lab/engineering/rounds/round4/ux/ia-catalogue.json`, embedded | MG-1018 |
| `tools/evidence/build_record.cpp:332-342` `buildInput()` | names the same three inputs as build inputs (MG-769 amendment 001, FZ-02 safeguard 3) | MG-1018, in the same gated change as the move; the frozen RC1 build record is not edited |
| `tools/repo_check/checks/docs_check.cpp`, `docs.check` / `docs.check_negative` | public docs, guides and named `docs/lab` references, checked by running built CLI/MCP/workspace tools | MG-1004 / MG-1087 (F03 disposition): product contracts stay; pure prose checks may move to the docs CI job |
| `tests/ledger_cpp/CMakeLists.txt` (ledger_validator, ledger_wording, baseline_integrity, owner_review, baseline_report, extend, bind) | plans, specs, ledger and history, or planted cases | DV-10 (resolver) and MG-1003 / MG-1086 (F02); old behaviour kept, retired cases tested explicitly |
| `tests/repo_check/batches/r6-291.cmake`, governance.round6_migration | historic plans, id map, append and amendment manifests | none to move; the machine-readable entries stay, and this backlog is not a parser input |
| `.github/workflows/windows-ci.yml:238-240, 299-322` | per-shard JUnit output | DV-04 reads the existing artifacts, and the docs CI never reruns tests. A `manual/` path filter is designed and tested only after the evidence lane |

11.8.1 also notes that unverified dependencies remain. Those are constructed paths, generated reports, install rules,
examples, research hash/citation links, agent skills and private evidence consumers. An unknown edge blocks the
affected retirement.

Part D gives the DOCMOD DM-001..DM-060 crosswalk to these handles and the conflicts with existing rows for the lead.

## Part B. Contracts, decisions and acceptance (folded from the former master plan)

Folded verbatim from `docs/lab/engineering/rounds/round8/round8-master-plan.md` at round8/integ 1334e4b3b (sha256 of the folded file 9ac5e0a8504c1f5c2a1d38519d762cb38c33d441757eb5a706d53e6ff64accc6, title "MidiGenesis Round 8 — Musical instrument, native engineering and reusable research"). Only the heading levels moved down by one; every section number, owner-decision quote (OD-R8-xx), commit and hash is unchanged, so "master plan section N" means section N below. In this backlog's own words the text's "Round 8" is the current backlog and its stages are waves.

**Owner-approved Round 8 execution baseline | 2026-12-09 | round8/refactor**

**OWNER-APPROVED (OD-R8-14/15/16): isolated planning/specification/census and implementation from the recorded MG-769 freeze, subject to §12 startup prerequisites; RC1 has priority.** No additional blanket scope approval is required; operational exceptions and main integration remain separate. Individual safety dispositions, feature acceptance, paid research and main integration retain their separate approval requirements. This is not an assertion that X06 has occurred.

**Final integrated review:** [OD-R8-14/15 and required corrections](https://github.com/Coastrnaut/MidiGenesis/commit/0aa485b9b6ae0ea31ce98413e48064b169706c68), [OD-R8-10..13](https://github.com/Coastrnaut/MidiGenesis/commit/44b2b26c3e36c55c0b034d54a5842d41817e73f3) and [A1–A6/P1–P6](https://github.com/Coastrnaut/MidiGenesis/commit/f0b371f6f8979f5f5d45645677bac7fb648f9ad9) integrated; no new execution in this review. Inspected main 3190b5597e03c27e7654af6060f7b9c455e4675c and research/paper 2e9ecebb53877be7052522f6732a7f3909b4b200 (conditional readiness, not closeout).

### 1. Mission and governing decisions

MidiGenesis should be an enjoyable musical instrument that produces original, expressive, editable DAW-ready MIDI. A musician should be able to start an idea offline, hear it quickly, explore meaningful alternatives, protect favorite material, develop a full arrangement and import it into a DAW. Research exists to discover what makes the instrument better and turn that knowledge into repeatable improvements. Technical validity, musical diagnostics, personal enjoyment and population-level evidence are distinct.

Round 8 is a comprehensive **speed-first, then refactor-first** program: simplify the entire engineering system, preserve correctness and user data, establish a reusable native experiment kit, improve the five approved musical workflows, qualify actual MIDI in real DAWs, then consolidate documentation. The following prospective study is separate. There is no arbitrary feature ceiling or plan-size requirement. This temporary plan will be absorbed into the final compact library, not kept as a second handbook.

**Authority:** OD-R8-14 authorizes the agreed scope; OD-R8-16 supersedes its start gates only. No execution before the recorded MG-769 freeze and §12 startup checks; X06-specific retirement and evidence dependencies remain. This baseline alone authorizes no paid calls, holdout access, publication, main merge or unreviewed deletion. Current live RC1 rules remain in force. Newer explicit owner decisions supersede older conflicting text within their actual scope. This rewrite integrates the owner selections in [Claude's review and amendment §14 at c1c39ea2579e](https://github.com/Coastrnaut/MidiGenesis/blob/c1c39ea2579ec5b2b4e0088b82828833aefc0905/docs/lab/engineering/rounds/round8/round8-master-plan.md#14-independent-pmengineering-review-and-owner-selections-2026-12-09), not merely an appended instruction. Earlier plans remain in ordinary Git history: [66aa81250b51](https://github.com/Coastrnaut/MidiGenesis/blob/66aa81250b511aa7d9ed889a0a2d43ee17fa00cc/docs/lab/engineering/rounds/round8/round8-master-plan.md) (Claude decisions A–H and OD-R8-1..9), [30d0e0b96146](https://github.com/Coastrnaut/MidiGenesis/blob/30d0e0b9614659fcf5e3a5939eed11a31e047e4d/docs/lab/engineering/rounds/round8/round8-master-plan.md) (45 contracts and 270 ACs). No new archive.

#### 1.1 Owner-approved policy

| ID | Decision and consequence |
|---|---|
| OD-R8-1 | Old holdout remains sealed. Skip MG-776 holdout entries in RC1. No engineering search, read, copy, use or backup access. |
| OD-R8-2 | Raw run outputs and .mid gitignored, SHA-256 indexed, transferred after runs to existing private MidiGenesis-out as authorized. No new archive. |
| OD-R8-3 | Lighter first-freeze acceptance: exact candidate gate, three green CIs, completed research readiness note, PM GO, accepted freeze. No old A/B/C certificate gate. |
| OD-R8-4 | MG-769 passes only on its original T015–T023, including committed freeze-env, with actual evidence. Supersede thereafter, never manufacture pass. |
| OD-R8-5 | Full Spec Kit workflow on feature branches; specs count as docs, cite exact reachable spec commits in ledger, remove active specs before merge. No specs/ on main after safe migration. |
| OD-R8-6 | Historical start gate superseded by OD-R8-16; X06-specific safeguards remain. |
| OD-R8-7 | RC1 permanently internal; subsequent paper uses it only as exploratory design rationale, never pooled confirmatory evidence. |
| OD-R8-8 | Later $400 cap covers all paid calls including pilots and retries; local Qwen excluded from monetary cap but compute/time recorded. |
| OD-R8-9 | Research may propose extra RC1 arms before Dec 12 noon EST within actual remaining limits, each separately owner-approved. |
| OD-R8-10 | Audit **every registered test in every applicable configuration** before any default-gate membership change. No family-only shortcut; E15 current egress canaries stay. |
| OD-R8-11 | Pop is the first complete offline song workflow, REAPER import and owner listening before widening the initial nine-brief panel. |
| OD-R8-12 | Defer custom drag-to-DAW; use existing automated REAPER import for qualification. Optional later safe Open in REAPER only if worthwhile; no Ableton automation claim. |
| OD-R8-13 | F38 network research utility deferred out of Round 8; manual literature research. |
| OD-R8-14 | Owner approved this plan with minor corrections in [0aa485b9b6ae](https://github.com/Coastrnaut/MidiGenesis/commit/0aa485b9b6ae0ea31ce98413e48064b169706c68), planning/specs/census from Dec 13 and execution after actual X06 sign-off. No separate study activation or main merge authorized. |
| OD-R8-15 | Every registered test individually reviewed and signed off per applicable configuration. Generate rows from actual registrations; work slowest first; grouping is scheduling only. Unknown/mixed retains current membership. |
| OD-R8-16 | Owner 2026-12-09 ~16:25 EST (PM session, verbatim): "i want to begin executing this plan immediate after the freeze, i want the runs to go on in parralell". Supersedes the Dec 13 / X06 start gates of OD-R8-14 only: planning, census and implementation begin once the MG-769 freeze is recorded, in parallel with the RC1 paid runs. Paid runs keep priority (gates and run tokens first, at most 3 Round 8 build agents until Dec 12 23:59 EST); Round 8 work stays on round8/* branches and worktrees, never the frozen bin-root or the candidate; no merge into main until the paid window closes; no paid calls, holdout access or RC1 changes. |
| A | Plain Markdown, roughly 8–12 topic files/12–14 including root governance/legal files, maximum 39 total. No Sphinx/MyST/Sphinx-Needs or renderer project. |
| B | Actual .specify/.claude tool configs, skills and templates excluded from documentation count; test Markdown consolidated/removed or converted into genuine structured inputs. No disguised prose. |
| C | Curate by use case and evidence, not quotas of strategies, metrics or role profiles. Keep useful working experimental strategies; retire only with compatibility and evidence. |
| D | Consolidate real engineering contracts, no ceiling on actual Spec Kit features. |
| E | Five product capabilities: scoped regeneration, loop-to-song, real SMF1/DAW roundtrip, small inspector, curated presets. |
| F | Owner-preferred B vs C native plus optional planner; real owner/volunteer listening only, no paid participants. Technical primary is provisional pending free development pilot (A5); decide informative endpoint before fresh evaluation, separate protocol and spend authorization. |
| G | Retire obsolete document-policing checks in phase 2 after classifying protected behaviors. Move critical readers before deleting any inputs. |
| H | Latest explicit owner direction governs conflicts. |

Owner choices recorded in c1c39ea2579e: merge true duplicate contracts (~34), hybrid experiment migration, retain/de-template original 26 briefs and add pop/R&B/rock, refactor first, retain all acceptance ideas and IDs while deduplicating, previously keep drag-to-DAW and optional network tool late (superseded by OD-R8-12/13), actual DAWs Ableton Live on Windows and REAPER (actual platform/version to be recorded). Other hosts including Logic Pro and FL Studio unverified, no purchases. The owner explicitly requests reusable tooling and continuous experimentation to make MidiGenesis a sweet musical instrument.

Retained original 35 decisions where consistent (D06 technical integrity and independent review remain; do not invent mappings for unresolved historical D08 codes): isolated integration, strict parity for mechanical work, separately approved changes, experiment resources protected, stable subsystem architecture, remove round terminology, shared utilities except independent oracles, test consolidation preserving assertions and mutations, build/feedback performance, native governance, independent C++ statistics/theory, minimal native fixtures, opt-in network research, security, documentation last, explicit owner integration decision. Permanent frozen paths, archive projects, old document quotas, Sphinx and 1,000/400 run counts are superseded.

#### 1.2 Review refinements and scope

The previous I–R proposals and subsequent S–Z recommendations are integrated below as the recommended implementation design, within the owner-approved baseline, subject to individual feature scope and acceptance. They do not silently expand approved product behavior. I/Q continuous native lab and corpus; J experimental strategy lifecycle; K versioned recipes; L paired MIDI engineering evidence; M fair basic/contextual comparator (owner-preferred); N user-owned MIDI; O groove/phrasing/transitions; P drag deferred per OD-R8-12; R coherent consolidated plan. S–Z: reusable kit, typed definitions over native operations, separate build/test/research workflows, early kit foundation after refactor, seven musical research tracks, tiered release cycle, retire obsolete entries after evidence migration, measure time to new validated experiment. Review each against actual implementation and favor the smallest viable mechanism. No DAW plugin, new DAW, neural model training, cloud service, universal quality score, generic scripting language, automatic publication or unnecessary framework.

#### 1.2.1 Claude review decisions and scope resolution

The owner directed a roughly 50% compromise and prioritized reducing test/build time first. Preserve A1–A6 from the marked PM review: early isolated speed work after the recorded freeze (OD-R8-16), path-to-CTest-label selection without a new cache, correct code observations, isolate paid execution from mg_qt_tests, free B/C pilot before choosing primary, start nine briefs, pop first. Prior A–H, OD-R8-1..15, refactor, native tooling and documentation constraints continue. Do not reinterpret the compromise as permission to halve verification or features.

| Proposal | Integrated disposition (subject to individual feature acceptance) |
|---|---|
| P1 subsystem slices | Accept with guard: early common resource/interface/architecture seams, then refactor a coherent subsystem and qualify parity before intentional musical improvement in that subsystem. Keep evidence/kit foundation early; generator/edit, export, analysis, arrangement can overlap when dependencies permit. No new behavior hidden in mechanical work. |
| P2 contract reduction | Consolidate actual overlapping work, not arbitrary counts. F38 deferred by OD-R8-13; F36 can fold into F43, F05/F06 allocated together if useful. Keep historical IDs. |
| P3 acceptance index | Accept: all 270 IDs are traceability, not 270 separately mandatory executions. Map each to current behavior, actual case, shared execution or approved retired subject. Preserve unique variants, critical assertions and mutation groups. |
| P4 spec triage | Modify: automation can inventory, find callers and propose disposition. Passed feature plus existing test is not sufficient proof of current requirement or justification; inspect meaningful requirements, amendments, source and independent test coverage, preserve concise current product contract in Markdown and reachable history. Review ambiguous/high-risk and deletion batches. No formal model or renderer. |
| P5 early recipes | Accept: default first-song experience before long-tail generator catalog work; actual RC1/MIDI-for-Ableton evidence where authorized, otherwise native development examples. |
| P6 drag | Owner deferred custom drag; qualify existing REAPER automation, optional later safe Open in REAPER. Standard MIDI file export remains portable. |

Additional recommendations: an auditionable song-seed workflow, role-coordinated recipes, section-based development, a plain vs expressive export profile, reusable section clips and small user-directed controls (§3). Treat as refinements to five approved capabilities, not new independent applications. All proposed scope reviewed before implementation. No advanced documentation, Sphinx, formal V-model reconstruction, generated documentation framework or training/service work.

#### 1.3 Repository facts, verification boundary and known issues

Review baseline: [main d477a50408c3](https://github.com/Coastrnaut/MidiGenesis/commit/d477a50408c34717d60576c90b9ffc6bac817763), [previous branch c1c39ea2579e](https://github.com/Coastrnaut/MidiGenesis/commit/c1c39ea2579ec5b2b4e0088b82828833aefc0905), research/paper [2e54cb0dc0d9](https://github.com/Coastrnaut/MidiGenesis/commit/2e54cb0dc0d99898a0b064b7c2fbcfa0747a8eb1). During this rewrite main advanced by 11 commits to [36d8461e5850](https://github.com/Coastrnaut/MidiGenesis/commit/36d8461e58509da1b8b8b920d177347dca19c893). The inspected delta affects ledger, evidence, current operator/run plan and deviations, not source. The plan incorporates relevant new decisions without merging main during planning. Main subsequently advanced to 3190b5597e03c27e7654af6060f7b9c455e4675c; that additional delta has not been fully reviewed. Re-read live refs, ledger, runbook and balances before work. Review is source/document inspection, not a checkout build, actual census, DAW test or listening result.

- README reports 292 strategies, 57 genre profiles, 129 MGL constructs, 124 metrics, 80 MCP tools and Qt-free C++20 core plus Qt Widgets, CLI/MCP/workspace tooling, offline generation and optional AI planning. Existing features must be audited; counts are not quality evidence. The previous ledger snapshot had 993 features; statuses may change.
- At [edit.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/src/generators/edit.cpp#L127), regional regeneration already uses time/key/chords and the builtin registry, preserves locked/prior-start notes, clips fresh durations, and has no explicit same-pitch overlap check between fresh and retained notes. This is a concrete collision risk to reproduce and correct. The function mutates tracks sequentially; [StudioDocument::apply](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/src/gui/document.cpp#L342) operates on a copy and commits only after success. Verified [variant_jobs.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/src/orchestration/variant_jobs.cpp#L332-L347) also copies the base score. Do not label current UI partial-change a proven defect. Retain function/caller transaction contract and failure injection. Existing alternatives and motif transforms are audit-and-extend, not greenfield. See reuse matrix §3.2. GeneratorRegistry::builtin().run is the first adapter seam, not a complete full-song runner.
- [brief_adherence.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/src/analysis/brief_adherence.cpp) already evaluates adherence, including structure. Extend actual-event checks rather than parallel metric framework. [Professional guide](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/docs/guides/professional.md) describes stems, stems.json, DAW import checklist, locks, alternatives and editing. Audit existing export and UI rather than rebuild.
- The earlier CMake review counted 108 evidence source units at d477a50408c3; Claude reports 109 at candidate 3190b5597e03. Root [CMake](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/CMakeLists.txt) couples tools and tests under MIDIGENESIS_BUILD_TESTS. Recount actual graph, do not infer whole-build speedup from entry files. Claude reports 1,095 Markdown files, 2,837 docs-tree files and 1,143 spec folders; remeasure actual tracked classifications. No complete repository census was performed in this review.
- [runner_checks.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/runner_checks.cpp) infers registered mode from bin-root; [experiments.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/experiments.cpp) parses Markdown headings by regex and hashes old scripts; [run_steps.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/run_steps.cpp) carries Python emulation and step subprocess glue. [run.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/run.cpp), runall.cpp, run_state.cpp and journal.cpp already have execution, attempts and resume foundations. Preserve useful semantics, not historic design.
- [op.h](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tools/evidence/op.h) kChildTimeout=900; runall.cpp separate 7200 s default. [real_validation.h](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/tests/tools/real_validation.h) embeds research $500, engineering $400 and owner reserve $100 inside current RC1 $1,000 ring cap. The $400 engineering share is NOT the later separate $400 study. Claude reports 300 s default/600 s max request timeout thin for 8192 output tokens and one named mutex lane per machine. Verify actual code/config and operator constraints; do not change live limits.
- [root CMake](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/CMakeLists.txt) adds tools and tests together with MIDIGENESIS_BUILD_TESTS; default [gate](https://github.com/Coastrnaut/MidiGenesis/blob/d477a50408c34717d60576c90b9ffc6bac817763/cmake/gate.cmake) configures/builds/tests full and core Release, retry reporting. CTest labels alone do not isolate compilation or exclude campaigns. Preserve approved tokens in CLAUDE.md/build_token.cmake: four builds, three tests, gate holds gate.lock and limits to three/two while active, no preemption. Confirm actual rules; shared sccache is approved, not shared build output.
- E06/E29 serial comparison [446f59f233bd](https://github.com/Coastrnaut/MidiGenesis/commit/446f59f233bddd459f0c0c7738e665ac8b3b9a0a) reported passed, identical run folders, 1961/2574 s and ~2.5x slowdown; blocker lifted. The updated [runner-slim report](https://github.com/Coastrnaut/MidiGenesis/blob/36d8461e58509da1b8b8b920d177347dca19c893/docs/lab/engineering/rounds/round7/equivalence/runner-slim.md) explicitly says these extra dry runs are opt-in, off on the gate; the ordinary gate compares entry analyses, so the 75m35s combined serial time is not a recurring gate saving. Measure actual critical path. Repack [87f1272dae](https://github.com/Coastrnaut/MidiGenesis/commit/87f1272dae) reported 23 entries, 14,538 blobs, 14,784 files equal by names/hashes, 76.4→10.6 MB. Do not redo repack.
- Source manuscript reports 183 accepted recorded model plans from 229 cells, narrow deterministic replay and overlap/metric/parser issues, not evidence of good music or provider superiority. Read actual latest paper and authorized findings.
- The previously missing [MIDI-for-Ableton plan](https://github.com/Coastrnaut/MidiGenesis/blob/36d8461e58509da1b8b8b920d177347dca19c893/docs/lab/engineering/rounds/round6/midi-for-ableton-plan.md) is now on main: existing engineering-share exploratory two-song pilot, subsequent owner disposition after pilot, research priority on shared paid lane, five original-brief genres, actual .mid/.mgl + verified SHA index. It distinguishes the current $400 engineering share from the later study. Its five fixture briefs use lo-fi F major 74, pop C major 112, R&B Eb major 80, rock E major 120 and trap C# minor 140 (all 4/4); eventual outputs are separate real baseline inputs, not synthetic DEV table or paper evidence. Actual execution/results remain unverified. The newly documented --cap is cumulative, not incremental: current operator derives song limit from spend-total plus 2.40 and batch limit from starting balance plus 50, subject to approved share and deadline. Future F39/F46 must model cumulative and incremental limits explicitly and test this confusion, not change live rules. Use current operator contract for commands; this plan grants no run authorization.

- Main delta from 36d8461e5850 to 3190b5597e03 includes freeze candidate fixes (VS MSBuild fallback and frozen mg_qt_tests real_validation), not proof of a new native test baseline. PM must verify live RC1 evidence. [REAPER compatibility guide](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/docs/lab/reference/guides/daw-compatibility.md) records REAPER 7.86/x64 portable on 2026-12-01, 41 files twice; version 2 export fixed stem naming and overlap shortening with explicit rewrite reporting. Version 3 changes modal key metadata, bank/program ordering and absent key/tempo handling; previous version 2 evidence does not qualify version 3. Ableton Live 12.4.16 Standard automated attempt was incomplete, not a pass. Existing CMake launcher, ReaScript report and C++ report comparator are reusable; actual installed versions/access must be checked.

### 2. Lifecycle, governance and dependency order

#### 2.1 RC1 and exploratory closeout

Current $1,000 key-ring window ends Dec 12 23:59 EST; additional research arm proposals cutoff noon Dec 12, within actual approved caps. Respect live operator contract, MG-769 amendment 001, current registrations, costs, freeze and candidate. Pin exact SHA; candidate gate, three green CIs, research readiness note (not template), PM GO, first freeze acceptance; record MG-769 T015–T023 including freeze-env then pass. No permanent freeze after X06; current execution restrictions are not relaxed mid-run. The [research readiness addendum at 2e9ecebb5387](https://github.com/Coastrnaut/MidiGenesis/blob/2e9ecebb53877be7052522f6732a7f3909b4b200/docs/lab/round7/baseline-readiness-note.md) reports exact candidate 3190b5597 gate MG-963/20261209T200610Z: 2007/2007 Release and 921/921 core, no known-flaky. Linux CI passed; Windows/macOS were pending when written. READY WITH CONDITIONS is not PM GO, actual freeze acceptance or X06. C1 sealed holdout skips, C2 frozen release program/config and paid call provenance, C3 Qt DLL/plugin listing/hash and PATH check before paid windows remain live pre-run conditions as specified by that note/current operator contract. PM must verify current CIs and actual freeze records; no changes to frozen candidate or live run instructions from this plan.

Use detached worktree, frozen evidence binaries and explicit bin-root, clean class paths including ignored files, external TEMP/TMP/TMPDIR, no enclosing checkout Git reads, no parent walk/holdout, no runtime/toolchain changes. Rerun freeze-env before each run outside repos; compare actual pinned interpreter/hash/isolation, CRT/math runtime, compiler/make, root HEAD and evidence-build; mismatch or failed check => not_run/environment_mismatch, field-specific evidence. Report-only fields remain informational. W17 native mismatch enforcement only before RC1 if explicitly authorized on same candidate; otherwise later migration. Do not use real_validation fullsong --dry-run yes as no-send probe; reported sends; use actual mock/transport-spy and existing runbook. Updated [operator contract](https://github.com/Coastrnaut/MidiGenesis/blob/36d8461e58509da1b8b8b920d177347dca19c893/docs/lab/engineering/rounds/round6/operator/operator-contract.md) §10 governs registered entry invocation rather than 900 s op wrapper, including run-all's 7200 s entry bound, direct run behavior, 300 s studio/MCP and 900 s evidence/legacy child limits, required recording and no uncertain resend. Do not derive execution commands or new limits from this planning document.

| Gate | Required closeout |
|---|---|
| X01 | Actual plan/attempt/condition/brief/seed/version/status/cost inventory; distinguish planned, attempted, valid, invalid, failed, refused, skipped and not estimable. |
| X02 | Finish eligible authorized exploratory arms; retain actual MIDI, all attempts and approved deviations; no hidden retries or spend to exhaust cap. Index and transfer permitted outputs to existing private MidiGenesis-out, verify hashes/access. |
| X03 | Internal-only exploratory report: observed defects, actual artifacts, technical findings, musical observations if any, limitations, denominators and null/negative findings. Hypothesis per finding, not forced conclusions. |
| X04 | Verify real historical references, actual runnable build/runtime and artifact availability, rights/privacy, missing pieces and readers before retirement. Git source alone does not prove environment reproducibility. |
| X05 | Candidate gap/recipe list, rejected options, cost distributions, future experiment priorities and eligible listening material. RC1 curated usable loops/songs separate from all-attempt evidence. |
| X06 | Research + PM independent closeout, owner disposition of unresolved attempts/costs/eligibility/holdout skips, actual freeze acceptance and X06 sign-off. X06 closes RC1; OD-R8-16 allows isolated engineering earlier, not separate study/main authority. |

Owner blind listening on existing authorized outputs may inform development: randomized anonymous labels, key outside listener folder, consistent lawful rendering, ties/neither, real owner feedback only. No claims of population preference. No paid participants. RC1 technical negative controls need not sound good. The later paper uses internal RC1 only as rationale, never pooled confirmatory observations.

#### 2.2 Speed-first and staged refactor/creative sequencing

Contract names are 33 stable planning handles, not MG IDs, mandatory feature counts or a requirement to execute every legacy AC. F27 speed work comes first after the recorded freeze and minimum authority/reader/census preparation; live-gate membership changes retain their X06 gate; do not wait for complete architecture migration. Preserve research and safety invariants before changing required gate membership. Later F27 remeasures final native closure. Proposal P1 allows coherent subsystem refactor/creative slices after shared seams, each with independent parity then separately approved behavior change.

| Phase | Work and exit |
|---|---|
| 0 | Recorded MG-769 freeze, §12 authority/bootstrap, F01 authority, F02 minimal provenance/reader work necessary for speed, isolated reconciliation under OD-R8-16; X06 remains required for live retirement/closeout. No changes to live candidate. |
| 1A | F05/F06 focused speed baseline, actual MG-963 log and **every-test** audit OD-R8-10; independent disposition and replacement proof before any default membership change. |
| 1B | F27 early: Tier A move eligible historical suites to explicit qualification, split CMake options/targets; Tier B cheaper equivalent checks and Tier C obsolete prose checks only after reader migration; compare exact before/after. F24/F31 review retirement, no physical removal yet without proof. |
| 1C | Finish whole-repo census, musical baseline and authorized RC1/MIDI-for-Ableton artifact review. Keep developer loop fast. |
| 2A | Common refactor seams F07/F08/F09/F10, F03 remaining governance, docs-independent resources and bounded parsers. Preserve public compatibility and actual outputs. |
| 2B | F46 early foundation and F39 no-send/safety, native operation adapter; F19/F20 pop-first hook/ensemble baseline, minimal F11 independent MIDI verification. |
| 2C | Pop vertical slice §3.3 first, then remaining initial eight briefs after actual qualification/listening; coherent subsystem slices: F14/F15 edit and context, F11/F22 export, F13 analysis/inspector, F16/F17/F18 motif/arrangement/groove, F19/F20/F23 audition, presets and accessible workflow. Each uses actual MIDI, separate parity and approved improvement; dependencies determine order, not rigid serial list. |
| 3–5 | Complete F24 fixture/test migration, F31 historical entry disposition, F33/F34 independent oracles, F35 native closure, F36 needed offline checks, F46 kit completion and free musical pilots. Final F27 measurement and no-Python closure. |
| 6A | F39/F40 reliability/security, F41 preliminary product qualification and real Ableton Windows/REAPER tasks, usable starter MIDI and actual human review if available. |
| 6B | Optional safe Open in REAPER only if justified after preliminary qualification and owner approval; F38 and custom drag deferred. Final engineering stabilization. |
| 7 | F43 final plain Markdown pruning, <=39, independent documentation and final integration readiness F41; no new source work without reopening affected stabilization. |
| Integration | Exact final candidate, required native gate plus applicable explicit research/extended qualification, latest main reconciliation in isolated branch, owner explicit merge/release. |
| P / future | Separate $400 prospective study and tiered continuous research-backed musical release loop. |

Dependency rules: F02 reader/provenance seam precedes any affected deletion. F03 classify meaningful checks before relabel/retirement; do not delay cheap safe selection change for whole-corpus retirement. Early F27 requires complete every-test audit, approved disposition and runnable safety replacements; final F27 depends on F35. F07 resource seam before F46 typed inputs; F39 no-send before kit execution. Early kit can use current registry and tiny independent checks, final parity F33/F34 later. F19 interface precedes recipe promotion; evidence comes from F46. F14 verified common safety for B/C. F22 reuse existing REAPER qualification before widening pop; optional Open in REAPER after preliminary qualification only if retained. Final engineering stabilization before F43 editorial; final F41 readiness after F43, not a cycle. PM approves staged actual feature DAG, one writer per path. No full repository rewrite before any musician can hear improvement.

#### 2.3 Runbook, branches and historical Spec Kit records

Use round8/refactor for the reviewed plan, round8/integ for isolated execution from the freeze-record revision, and round8/feat/* for allocated feature groups; distinct worktrees/binaries/caches/output/temp/ports/credentials and one writer per path. Keep approved machine-wide token pools (4 build, 3 test; while gate.lock active 3/2, no preemption), gate/run priority, a separate Round 8 compiler cache during RC1 (ordinary shared-cache policy resumes only after isolation release), actual resource limits. Do not interfere with RC1 or modify someone else's worktree. After X06 reconcile current main via normal merge; read research branch without merging it solely for decisions. Old platform/macos-arm64 restricted history not wholesale merged; authorized cherry-picks only, verify unpicked eligible work, separate owner approval before remote deletion. No force pushes. Windows MSVC, Linux GCC/Clang, macOS AppleClang as available; actual platform outcomes and DAW support separate.

Full installed Spec Kit workflow for every coherent actual contract (verify local commands: specify/clarify/plan/checklist/tasks/analyze/implement/gates). Feature spec files live temporarily in branch, commit exact spec/plan/tasks/amendment, ledger cites reachable commit/path/status/evidence and digest if needed, cleanup commit removes active spec files before normal merge. Ordinary ancestry must retain cited commit; squash/delete without ancestry fails. Independent full clone resolves all citations and shallow checkout builds/tests without history or network. Migrate all operational readers to structured ledger first. Optional historical audit may need existing local history and must report missing object honestly. Unknown or missing references block affected deletion; no new archive/tags, no guessed proof. Real status never changed retroactively to pass. Constitution, CLAUDE.md, mg_ledger, governance and role prompts updated by approved transition. No main specs/ after safe migration.

PM schedules and reconciles authority, engineering lead owns integration and code review, research lead owns method/withheld boundary/oracle independence and retirement disposition, QA independently checks expected values and mutation evidence, actual owner/volunteers listen, documentation lead consolidates last. Independent reviewers not original authors for critical expected values. On reset read exact live ref, clean/dirty state, ledger, authority, task predecessors and actual evidence; stop on conflict/unknown dirty changes. Runbook IDs R8F04-AC02 isolation, AC04 token and AC06 reset are operator conduct not product tests; migrate to canonical CLAUDE.md/role instructions. R8F01-AC05 remains ledger concurrency test. Preserve case IDs in evidence. No extra permanent prose report per feature.

### 3. Product: a creative song-development instrument

#### 3.1 North star and differentiator

The result should be an original musical idea a producer wants to keep working on, not a collection of individually plausible tracks or a benchmark score. The product occupies the space between a blank DAW project and a fully produced track: **from an idea to a coherent, editable arrangement with a musical identity, in minutes, offline**. A proposed target is first audible useful sketch within 60 seconds on a measured representative host; measure actual elapsed and listening/decision time separately. Do not promise this before measurement. Ableton already has clip-level generation/transformation ([Live 12 MIDI Tools](https://www.ableton.com/en/live-manual/12/midi-tools/)); merely adding random notes is not differentiation. MidiGenesis should coordinate *multiple roles and sections*, preserve the parts a musician likes, and deliver portable full-song material for any verified DAW. UJAM's [editable phrase workflow](https://support.ujam.com/hc/en-us/articles/360011297379-How-to-use-MIDI-Drag-Drop) is useful prior art for editable handoff, not a mandate to clone plugins. No new DAW, audio workstation, sample library, plugin, training, cloud service or elaborate interface framework.

#### 3.2 Five approved capabilities as one musical experience

Spark → Explore → Develop → Arrange → Deliver remains the user journey. Create an original memorable hook, hear it with a coordinated ensemble, keep it, vary a chosen part, build a song, export. Offline first; optional AI remains explicit. Five approved capabilities (scoped regeneration, arrangement, MIDI delivery, inspector, curated presets) share existing workspace and revision model. Progressive disclosure; no second DAW or duplicate editor.

**Audit, wire, qualify, then fill gaps.** For each module trace actual UI/CLI/MGL caller, typed inputs and output, default recipe path, independent assertion, real generated MIDI and known limitations. Record existing/partial/gap/unused and planned work cancelled or narrowed. A file name, profile description or passing metric is not proof the product uses a capability.

| Module / existing asset | Audit and remove duplicate planned work if already works |
|---|---|
| composer/quickstart.cpp, genre_profiles.cpp, song.cpp | Verify actual no-key path, draft→generation and playback, pop recipe controls and actual genre-specific notes; reuse quickstart, not another wizard. Profile strings are not evidence. |
| melody.cpp, melody_search, melodic_expectation, motif_transforms, motif_lane | Audit candidate hooks and rhythm/contour/repetition, preserve motif events under transforms, existing identity and phrase relations. Reuse algorithms, no new score engine or motif visualization unless real gap. |
| variant_jobs (orchestration), compare_dock, candidate_decisions_panel, ab_audition, FluidSynth | Existing alternatives/revision proposals/copy, time-aligned audition, selection/cancel/undo; reuse compare UI, no second preview engine. Verify actual distinctness and fast native path. |
| rhythm_arrangement, bass_interaction, groove_algorithms, register_planner | Reuse groove templates, actual existing bass interactions (e.g. contrary lead), score-wide register plan and explicit role constraints. Audit whether current pop passes actual drum onsets to bass; do not infer from text. Add only missing thin coordination seam. |
| energy_curve, motif_lane, section_edit, templates, template_alternative, generators/song.cpp, transition_generation | Audit real song generation, existing form/section contrast, motif pickup and drum-fill devices; reuse section models and transformations, not another arrangement graph. Verify all intended sections have actual notes/roles and contrast. |
| edit.cpp, StudioDocument::apply, workspace/region_locks | Confirm existing copy-on-success transaction; reproduce fresh/retained same-pitch collision, test exact scopes and caller failure. Don't rewrite safe workspace history. |
| analysis/brief_adherence, existing metrics and inspector | Reuse actual-note checks and diagnostics; only add meaningful independent constraint/repair gaps; advisory not universal quality score. |
| production_midi.cpp, export_assistant, existing stems and oracle.export_bundle | Verify existing conductor, stems.json, DAW checklist, articulation maps/CC lanes, export reports and independent parser. New section clips and exact manifest semantics only where absent; no second pack writer or SMF parser if existing independent oracle suffices. |
| owner/reaper_import.cmake, reaper_import_check.lua, mg_repo_check daw-reaper-reports | Reuse existing automation and independent comparator; expand report and roundtrip only where lacking; move executable Lua outside docs. No new proprietary automation engine. |

Code inspection confirmed the [bass interaction implementation](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/src/generators/bass_interaction.cpp) and [fixed style kick generation](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/src/generators/rhythm_arrangement.cpp), plus [whole-mix register planner](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/src/arrange/register_planner.cpp) and [transition devices](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/src/generators/transition_generation.cpp). The registered bi_contrary_to_lead currently constructs a synthetic guideLead; its contraryBass helper takes a sorted, non-overlapping pitched lead and uses pitch direction, not kick timing. Neither proves real cross-role drum coupling. Kick patterns are style-fixed in rhythm_arrangement.cpp. StrategyInput in [math.h](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/include/midigenesis/generators/math.h) has Context, role, form, span, range and parameters, not other-role events. In song.cpp the track loop generates independently and later applies groove/humanization. F18 introduces the minimal opt-in seam below; verify actual paths and compare existing output first. Keep old strategies selectable and compatible.

#### 3.3 Pop first: the smallest complete musical instrument slice (OD-R8-11)

One style, one actual end-to-end workflow, not nine parallel implementations. Baseline existing pop generation with the authorized MIDI-for-Ableton pop brief if available (C major, 112 quarter BPM, 4/4); otherwise original synthetic equivalent, explicitly labeled, no RC1 claim. User may choose other key/tempo. Start four roles: lead hook, chord accompaniment, bass, drums. Optional pad/counterline only if it adds value. Use existing strategy IDs after registry audit, not imagined APIs. Example harmonic brief I–V–vi–IV, configurable, original two-bar motifs and no copied song. User owns the final choice.

| Step | Minimum playable delivery and evidence |
|---|---|
| POP-01 Spark | Generate up to three 2–4 bar hooks using existing melody/motif strategies. Default declared vocal-like lead range spans at most about 18 semitones, adjustable for user/instrument; no claim this guarantees singability. Check actual bounds, phrase/rhythm/contour/repetition and strong-beat chord tones using existing isStrongBeat/chord_snap and independent theory diagnostics (math.h); intentional non-chord tones allowed and reported, no blanket rejection or forced snap. Reject invalid/identical candidates, not unfamiliar ideas. Audition over comparable backing, keep one or neither; no catchiness score. |
| POP-02 First 8 bars | Develop selected hook into a coherent eight-bar ensemble. F18 opt-in read-only cross-role event seam: generate drums first for the coordinated recipe, pass actual kick onsets/accents in canonical ticks to eligible bass operation; use register planner/chord spans, preserve lead. Compare current vs coordinated baseline, verify actual final timing after groove/humanization. Measure first playable sketch <=60 s target, preview/no outbound. |
| POP-03 Explore/develop | Compare two or three candidates (e.g. restrained/driving), same origin and locked hook/harmony. Select a 2–4 bar bass or accompaniment region; regenerate with shared safety, compare actual changes, reject/accept/undo, preserve protected events. No forced variant count or hidden auto-accept. |
| POP-04 Arrange | Existing form/transition/motif tools produce 80 bars: intro 8, verse 16, build 8, chorus 16, break 8, return 16, outro 8. Chorus carries selected hook, verse uses space/answer or transformed motif; selected fills/pickups only near transitions, rhythm/harmony consistent, clear ending. At 112 qpm 4/4 and 480 PPQ this is 153,600 ticks (about 171.43 s before tails); verify actual division/map, not just metadata. Shorter form available. Do not require 80 bars for every user. |
| POP-05 Deliver | Existing production MIDI folder + section clips only if needed; actual song and four aligned track files, section map and optional region-local clips, default producer-ready and explicit plain/grid export. Independent oracle validates notes/locks/tempo/length/channel/overlap; no unreported rewrite. Automated REAPER qualification §3.5 plus actual host export/edit/reimport. |
| POP-06 Listen/decide | Owner listens to anonymous baseline/candidate previews with comparable lawful instruments and selected full-song context; ties/neither allowed. Actual task: keep hook, change bass, arrange/export, assign instruments in REAPER and edit one note. Record time, help, kept material, frustration and next improvement. One session with manageable pairs, not repeated rating of all candidates. No simulated listener or population claim. |

Exit before expansion: actual complete, editable pop MIDI and independently verified critical scope/file invariants, real REAPER import and owner listening/producer task with observed result and decision. If owner unavailable or no convincing output, record blocker/limited technical result and owner disposition before widening; do not declare enjoyment proved. The goal is a piece the owner would choose to continue developing, not merely 80 valid bars. Iterate one small musical change at a time using kit.

Scope guard: no additional genres, controls or tooling beyond the approved pop path and its essential engineering dependencies until POP-06 actual REAPER qualification and owner listening/disposition. No automatic widening on technical pass alone. Then widen to eight other initial briefs: actual lo-fi/R&B/rock/trap fixture genres, DEV-07 3/4, DEV-20 7/8, DEV-23 imported chords, DEV-24 imported hook. Lo-fi space/voicing, R&B syncopation, rock riff/backbeat, trap half-time/hat/bass interplay, meter-appropriate pulse and exact owner source. Retain all 29 briefs as optional future test coverage; no count quota. Avoid rewriting an already useful generator. No paid model or new assets required.

#### 3.4 Music priorities, not a new quality score

Safety zero: exact locks, note lifecycle, actual DAW interchange and recovery. Musical priorities for first pop slice: (1) memorable hook and motif identity (human selection, no catchy classifier), (2) bass/kick and complementary register/space, (3) section contrast and transitions, (4) voice-leading/voicing, (5) accents, articulation and velocity shape, (6) purposeful style-specific groove, (7) useful alternatives (existing UI reused from day one). Ordering is an engineering hypothesis, revise based on real MIDI and user task. Use already available transforms, register planner, groove and energy curves before writing new code. Keep repetition, silence, chromaticism and intentional dissonance where wanted. Controls such as keep hook, more space, vary phrase and develop arrangement must show actual scope/event changes, reversible and not a vague quality slider. No automatic overwrite or promise of musical preference.

#### 3.5 Producer song pack and existing REAPER automation

Extend, don't replace, [production_midi.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/src/export/production_midi.cpp) and export_assistant. Existing song/stems share conductor, stems.json, checklist, articulation maps and CC lanes. Preserve current export version and explicit rewrite reports; any change in SMF semantics versioned and approved. Format 1 whole song, explicit format 0 fallback; keep exact existing/imported division or 480 PPQ when appropriate for generated material (960 only if needed). Known tempo/meter/key at tick 0 when declared, later changes/section markers, no invented key/tempo for undeclared imports. Named roles, stable channel policy, GM drums channel 10 and explicit rack mapping only tested, no unsolicited instrument program/CC/bend. Preserve intended time/velocity/duration and declared authored controllers/articulations; independently check note pairing, overlap, velocity-zero note-on, bounds, common origin and reported normalization. No loss of protected material. Plain/grid is explicit export-only projection, preserve source and locks, note lengths/meaningful velocity unless specified, warn/refuse conflicting conversion. No silent export change.

New gap: optional section clips derived from actual arrangement, region-local time with absolute placement and intended bars/ticks in manifest; explicit crossing-note/tail/pickup/sustain policy, do not truncate protected notes or fabricate sounding notes for trailing silence. Reuse existing stems.json/manifest and atomic file output, deterministic safe names, no duplicate pack schema; include source/seed/version only as useful, optional legally rendered preview. Host may trim item tails or ignore marker metadata: manifest and tested instructions retain intended origin and length. Standard file handoff always available.

**REAPER qualification, reuse the real host.** [cmake/owner/reaper_import.cmake](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/cmake/owner/reaper_import.cmake) already launches supplied REAPER once with bounded job list, timeout <=300 s and done marker; [ReaScript](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/docs/lab/engineering/owner-tools/daw/reaper_import_check.lua) imports via InsertMedia, reports actual take/track/tempo/time-signature/marker/item data and optional ReaSynth render, clears scratch and quits. [DAW guide](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/docs/lab/reference/guides/daw-compatibility.md) records 41 files twice on REAPER 7.86/x64 (Dec 1, v2), actual v1 overlap/naming issues and v2 fixes, current SMF v3 not qualified. CTest governance.daw_reaper_reports and mg_repo_check daw-reaper-reports compare archived host reports with independent SMF reader. Reuse this path; update evidence version requirement to current qualified run without deleting historic v2 evidence. Current reports summarize pitch range, counts, first/last QN/time, channel/CC lanes, programs and existing marker names/positions: these are not sufficient for every interior note or bend. Do not build a replacement reporter.

| Extend existing reports only where necessary | Qualification |
|---|---|
| Actual exact notes | Full canonical tuples (track/take, channel, pitch, velocity, start/end project QN, muted if applicable), sorted multiset including repeated identical events; compare every note to independent SMF in rational ticks/QN with declared bounded host rounding (derive tolerance from division/report precision). Plant one changed interior pitch/duration/velocity with unchanged count/range. |
| Maps / markers / expression | Existing marker names/start and tempo/meter, add region end if relevant, actual per-event CC/program/bend/channel/time where authored, not just counts. Verify v3 modal metadata, bank/program order and undeclared defaults where supported; report host normalization, not false equality. |
| Stems / clips | Import all stems together at same origin as a pack (existing per-file import alone insufficient); verify role assignment, exact common time, silent leading bars and intended tail length. Insert section clips at declared absolute start, include nonzero placement and local tempo context, verify actual item vs manifest interval and report trim. Prevent duplicate tempo/marker insertion when assembling stems/clips; one authoritative conductor. |
| Edit and roundtrip | Use documented REAPER MIDI_GetNote/MIDI_SetNote/MIDI_Sort ([ReaScript API](https://www.reaper.fm/sdk/reascript/reascripthelp.html)) for one deterministic safe selected note edit in scratch; compare report pre/post to independently computed single-event delta. Export actual project MIDI with host's Export Project MIDI action/dialog and reimport through existing script. Verify documented version supports safe automation before using it; otherwise owner performs actual export step. A custom SMF writer or report is not a host export. Record exact version/settings and input/output hashes. |
| Privacy/safety | Use explicitly supplied owner-approved REAPER path, isolated scratch/new instance with no unsaved session, bounded jobs/outputs and time, no network or overwrite, existing import prompt owner confirms once (expand tracks, map, markers). No license purchase or assumption installed. Missing app=not run, no fabricated pass. |

Move Lua to canonical tools/daw/ location with F07 and update actual launcher/packaging. Retain host-required ReaScript Lua exception (separate from Spec Kit and required Ableton Python). Native product/gate do not depend on REAPER or Lua interpreter; archived report replay can stay small and native. Actual host qualification separate. Ableton Windows manual import/edit/export/reimport remains required for declared support; existing control surface attempt incomplete. Other DAWs unverified. Optional **Open in REAPER** after pop qualification only if user saves meaningful time: separate safe non-destructive new-project/import mode, no use of destructive test clear/quit script on active user project, no unsaved project loss, explicit host path/confirmation, no global settings modification, fallback standard file handoff. Recommend defer UI integration until actual owner use justifies; custom drag and F38 network tools deferred. No proprietary project files or third-party dependency.

#### 3.6 Research-backed improvement without score chasing

Seven standing tracks: feel, role interaction, musical memory, continuity, meaningful diversity, responsiveness, and creative usefulness. Keep technical integrity, actual brief fidelity, style-conditioned diagnostics, perceived qualities and producer utility separate. Every intentional generator change: paired MIDI with previous qualified version or fair baseline, independent negative controls, actual human feedback when available, all attempts. No preference claims from metadata or AI listener. Owner/volunteer scope stated, ties/neither permitted, no telemetry. Keep working experimental strategies available and stable IDs, curated recipes evidence/version/task-specific; no quotas. Curated examples rights-reviewed separate from all-attempt evidence and minimal test fixtures. A null result may justify simpler baseline. No universal quality score or marketing claims beyond evidence.

### 4. Engineering architecture and build economics

Qt-free C++20 core, domain/arrangement, workspace, analysis, optional provider/privacy adapter, UI/CLI/MCP, evidence/kit, platform and independent oracles with narrow boundaries. Decide actual paths by dependency census. Remove round terminology from active source/test paths, symbols, targets and comments (stable historic IDs and Git remain). Split files by cohesion, coupling/churn/build cost, not line quota. Use descriptive names, explicit units, small ordinary functions/loops/structs, RAII and clear errors. Comments explain musical intent and invariants. Avoid giant wrappers, templates/macros, regex where simple bounded scanning is clearer, Python-style formatting/value semantics and generic step interpreter. Retain justified bounded regex with examples/adversarial cases. Privacy redaction safe for long/Unicode/malformed input; fail closed rather than reveal raw text.

Canonical machine resources outside docs: design tokens/icons, MGL grammar, prompts, study definitions, theory data and actual schemas. Move required REAPER Lua script and Ableton host-required control surface from docs/lab/engineering/owner-tools/daw/ableton/MidiGenesisCheck/__init__.py (verify callers including cmake/owner/ableton_import.cmake) to tools/daw/ableton/ or appropriate canonical resource. Preserve resource bytes for mechanical changes, no duplicate hidden source. Core/default native build/tests/gate and offline/mock/replay work with docs absent and Python unavailable. Only actual Spec Kit and required Ableton host Python exceptions, isolated; host-required ReaScript Lua is separately allowed, no native build/runtime dependency. Optional doc count/link and historical audit separate. No prose parser/hash deciding execution. No new renderer.

#### 4.1 Separate build targets and test/research workflows

Use existing MIDIGENESIS_BUILD_QT and MIDIGENESIS_BUILD_TESTS; add a narrowly named research-tools option (e.g. MIDIGENESIS_BUILD_RESEARCH_TOOLS) with explicit preset combinations, not a third redundant "product" toggle if core is always built. Audit dependencies before choice. Product targets core/CLI/Studio/workspace/MCP and required resources; optional Qt separate. Developer tests may need small native kit/oracle targets; distinguish small safety harness from campaign entry library. Do not make all tests disappear when research disabled or leave all historical entries linked through mg_core_tests. Build actual target graph, not only CTest labels. Standard product config no research campaign build. Full native gate still builds/runs required product plus native safety/independent verification; explicit research qualification builds remaining historical/extended runners and runs applicable suites. Paid execution separate small program (existing real_validation implementation migrated only after X06), not mg_qt_tests; shared native logic, narrow provider/Qt linkage where actually necessary, no test executable accidentally authorizing spend. Preserve exact freeze and live safeguards until authorized successor. No docs/Python in normal build/runtime, approved Spec Kit and required Ableton host Python exceptions only.

| Workflow | Membership and proof |
|---|---|
| Product | Actual required core/optional GUI/CLI/MCP, no research-only compilation or network/docs dependency. |
| Developer feedback | Static reviewed path-to-existing-CTest-label map, fast affected tests. Unknown/shared header/config/resource/rename/deletion/dirty or unmapped dependency → full relevant gate or explicit refusal. No custom selection cache, no stale saved success. Compare selection with full on planted changes. |
| Full engineering gate | Required native tests and small kit safety/oracles/real boundary, actual Qt/core applicable configs, exact candidate and independent expected results; no skip or retry-only pass. Explicit membership baseline and new manifest. |
| Extended / research qualification | Opt-in historical migration comparisons, retained broader per-entry tests, full oracle parity/mutations/sanitizer as appropriate, dev corpus and actual DAW/listening; required when affected or at qualification, not automatically on every build. No paid calls from test registration. |

Keep machine tokens (four builds, three tests, gate priority 3/2) and separate worktrees/artifacts, shared approved sccache. CTest labels/filters can move execution, but compile target graph/preset dependencies separately. Existing gate retries once and records known flaky; preserve original failures, no retry-only qualification. Actual required membership change approved with disposition and critical replacement before exclusion.

#### 4.2 Measurement, not speed promises

At F05/F06 capture exact SHA, host, toolchain, preset/jobs, cache condition, inputs and resource contention. First-party source/test physical/nonblank/noncomment LOC and bytes; exclude vendor/generated/data separately. Count targets/TUs, CTest registrations/cases/assertions, fixture bytes, dynamic reads, regex, duplicate helpers, process launches, coverage branches and mutation groups. Compare clean >=3 and warm >=5 samples separately, median/range, p95 only if enough samples. Measure clean/no-op, leaf cpp/header/test-only/link, configure, mg_evidence compilation/link, affected/full gate, Qt/core separately, cache hits, token wait, memory/disk, CPU/wall and fixture IO. Attribute actual critical path and parallelism, not summed test durations. Record actual test membership and mapped assertions before/after; no speed win by missing coverage. Target twice representative feedback speed (<=50% baseline median) and review proposed >=25% full gate improvement; disclose misses and owner tradeoffs. No claim that removing 42 TUs saves 39% entire build or E06/E29 historical comparisons save 75 minutes every gate. Existing performance reported, not rerun.

Creative metrics: time to first playable sketch, preview/render/variant/export latency, cancellation and UI response, actual human/DAW task time separate. Research productivity metric: elapsed engineer effort and wall time from approved new *data-only* definition to first independently validated MIDI, and separate cost for genuinely novel C++ operation. Compare previous workflow, actual number of edited files, processes and build scope. Proposed objective minutes for ordinary definition after kit, not a guaranteed timing. Measure no-op/research definition edit: no unrelated product recompilation or relink. Full gate regression requires owner-reviewed justification, not arbitrary veto of critical safety.


#### 4.3 Speed-first test triage: evidence and safe execution order

Claude's marked review [f0b371f6f897](https://github.com/Coastrnaut/MidiGenesis/commit/f0b371f6f8979f5f5d45645677bac7fb648f9ad9) reports MG-963/20261209T185826Z: 2,007 tests, warm Release build 57 s, tests 2,257 s wall at -j24 (37m37s); configure 39 s plus core 7 s. Summed test-seconds: 76 RC1 r6 ~4,640; 64 r7 equivalence ~3,710; runner slim 447; 208 round governance ~2,310; temp_leak 271; CLI ~1,220; core ~630. These are Claude-reported timings, not independently rerun or complete full-gate wall; sums are not critical path. E15 parity 991 s and several 450 s tests are major candidates; RUN_SERIAL journal shard 3 and runner slim change actual critical path. Earlier long E06/E29 comparisons already opt-in/off ordinary gate. Do not infer 59% wall reduction from 8,800 test-seconds. Proposed 10–15 min full native gate and few-minute affected loop are stretch planning targets, not measured forecast; compare same actual baseline scope; preserve 2x representative feedback objective, >=25% full-gate reduction target and critical verification. Report new mandatory release/extended total cost as well as ordinary gate so savings are not hidden deferral.

**No blanket wildcard relabel.** Earliest safe Tier A is after X06, original evidence/actual gate and artifacts verified, PM/research/QA approval, actual per-test assertion/fixture/consumer map, and replacement/default smoke tests already runnable on exact candidate. A last-of-record run is historical migration proof, not proof all current safety invariants can disappear. Inspect CTest JSON/registration, actual source and assertions; list name, subject, real boundary, runtime/PROCESSORS/RUN_SERIAL/fixtures/dependencies, critical mutation group, replacement/qualification trigger, last commit and reviewer. Do not traverse protected holdout or run actual paid calls. Start with the slowest proven historical-only tests. No deletion during relabel. The following is a targeted source-informed family triage, **not a completed test-by-test audit**.

| Family / tier | Smallest safe surviving verification / retirement condition |
|---|---|
| r7_equiv_* (A) | Move one-time Python-vs-C++ historical parity to explicit affected qualification when its subject survives; retain independent hand goldens and actual semantic/error/negative cases in native gate. Full parity required before old oracle deletion or relevant migration. Audit each mixed suite; no blanket label. |
| r6_e* (A/B) | Full legacy entry dry campaigns opt-in if old workflow no longer daily; entry-specific assertions remain until mapped. E08 real kill/restart/no duplicate send, E17/E43 recorded call/program, E42 pair fields, E51/E52 independent oracle boundary, artifact hash/lineage, one real no-send path per active runner kept. E15 egress is not disposable: [experiments.cmake lines 134–187](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/tests/r6/experiments.cmake#L134-L187) separates planted canaries/poller/import checks and four real-entry dry shards (all catalog commands). Keep representative real binary loopback/poller and negative egress, explicit full catalog coverage for affected execution/security release until replaced; map each canary, not remove security by family. |
| r7_runner_slim (A) | Historical comparison opt-in after documented accepted proof; active runner journal/preflight/cancel/hash/analysis invariants and representative actual CLI retained. |
| r6/r7 governance (B/C) | Classify actual checks: keep holdout boundary, no-send/privacy/authorization, independent oracle separation, provenance/lineage, real test honesty and relevant model/metric rules. No access to holdout required to validate boundary. Retire obsolete path/prose/hash policy after X06 and reader migration; don't retain equivalent doc police in new framework. |
| temp_leak (B) | Replace reported repeated execution with unique per-test temp roots, before/after enumeration and cleanup fixture checking leaked files and processes even on failures. Plant leaked temp and process, verify failure; real cleanup/permission/kill cases stay. Confirm original protected scope across all roots; a cleanup fixture alone cannot prove a crashed test cleaned up. |
| journal kill points (B) | [experiments.cmake lines 311–341](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/tests/r6/experiments.cmake#L311-L341) uses four shards, shard 3 serial due to live process-tree timing. Small native transition/torn-record cases plus representative actual kill/restart at required durability boundary, full extended kill-point matrix when changed. Preserve every critical crash window/mutation, no fake in-process substitution for real kill. |
| stats/theory parity (B) | Independent hand/published goldens and critical exact decisions in ordinary gate; full parity, numerical tolerance, both bootstrap checks and mutation during migration/affected qualification. Do not use product to produce oracle values. |
| CLI and core (B) | Preserve actual process interface and error/exit contracts with representative boundary; batch pure function cases only where equivalent, maintain individual case IDs/results. Profile 300 reported CLI and 514 core registrations rather than combine arbitrarily. |

Sequence: baseline exact log/CTest graph, select top eligible historical comparisons, map and plant negatives, relabel reversible and test membership, target/preset split, optimize fixtures/kill paths, retire obsolete prose checks after reader seam, rerun actual required/affected and extended checks, record before/after and unresolved. Only later F24/F31 physical retirement with provenance/consumer/independent proof. Capture configure/cold/warm/no-op/leaf/header/test-only/link, Qt vs core, evidence TU compile/link, actual critical path and per-family CPU/wall, tokens/cache, process/IO/memory/disk. Measure on same host with defined cache/load; no premature concurrency tuning or timeout reduction. Keep ordinary and research qualification durations separate. PM may allocate these as first focused features; do not wait for all F07–F35 work.

**OD-R8-10/15 audit record (one row per actual registered test/configuration, including generated/sharded/fixture tests).** Use existing structured ledger/evidence or compact TSV, not new Markdown files. Required columns: exact candidate SHA/config/platform, CTest name/ID, source registration + expanded command and properties (labels, fixtures setup/required/cleanup, resource locks, serial, processors, timeout, pass/fail/skip), measured wall/CPU and critical path, actual assertion IDs and subject/fixture/expected provenance, consumers/requirement/safety and mutation group, duplicate or historical-only reason, proposed retain/replace/extended/retire, exact replacement/default test + negative proof and qualification trigger, actual last proof SHA/artifact, independent research/QA/PM disposition. Inventory from actual ctest --show-only=json-v1 on all required presets and reconcile executed log counts, not static regex alone. Every row reviewed before any default membership change; unknown/mixed blocks relabel until resolved. Track individually signed-off rows / actual registered rows by preset/platform and total, with unknown/mixed separately; 100% disposition review required before any default membership change, not 100% test pass. Reported 2,007 Release and 921 core rows on the Windows candidate alone (2,928 configuration-specific registrations before Linux/macOS); actual other lists and total must be measured. Slowest-first ordering is not permission to replace individual sign-offs with a family decision. Reconcile any added/removed/renamed registration against the pinned inventory. Do not execute paid or holdout tests in census. Preserve CTest fixture/lock semantics and failure honesty.

**First audit candidates, source inspection only (not final approval):**

| Actual test | Current protected behavior / proposed disposition |
|---|---|
| research.r7_equiv_e15 (~991 s on earlier reported gate) | Located [entries/m7/CMakeLists.txt](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/tests/evidence/entries/m7/CMakeLists.txt#L25-L41) and [test_e15_entry.py](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/tests/r6/e15/test_e15_entry.py#L62-L138). Python -I harness, wave7 oracle from Git rev 99dda71f1ebf17ad19cbc2432b65c1cd21e594d8, 1800 s timeout, PROCESSORS 2. Ten simulated conditions including endpoints/bound sockets/leak/no-flow/echo/no-categories/poll-error/no-mock, fixed override/refusal/missing-key and real dry run/not_run. Old/new parity must leave final native gate; retain current safety/refusal/negative behavior through actual native replacements before any relabel. | 
| research.r7_equiv_e15_failing_verdict | Separate registration with --plant-difference and WILL_FAIL TRUE; preserve planted comparison mismatch detection and expected failure reason, not just any nonzero exit. Individually sign off before moving historical comparison. |
| evidence.r7_oracle_wave7 | Shared setup fixture; also attached to r6_e60/e14/e13/e13_loader_parity/e15/e15_entry_1..4/e26 where registered. Audit every consumer and remove only resolved historical dependencies; retaining a dependent native safety test can still pull Git export back into gate. E15 residual Python poller/retry checks (test_e15.cpp and residual_e15.py) must migrate independently. |
| research.r6_e15_entry_1 | [test_e15_dry_run.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/tests/r6/e15/test_e15_dry_run.cpp): actual dry runner and studio CLI catalog sweep, planted song/brief 1; E15-D00/02–05, missing catalog controls, endpoints_owned/canary_egress zero, every call polled, no endpoint, redaction and diagnostic imports. Current safety, retain. |
| research.r6_e15_entry_2 | Same real assertions, different planted song/brief 2; retain until equivalent per-command coverage and actual poller controls demonstrated. |
| research.r6_e15_entry_3 | Same real assertions, planted song/brief 3; retain now, later deduplicate only exact equivalent coverage with all command paths. |
| research.r6_e15_entry_4 | Same, planted song/brief 4; retain now. Four shards are distinct cases, not four redundant invocations by assumption. |
| research.r6_e15 | Existing planted canaries/poller and import-table check; actual egress guard remains default. Use representative real process + comprehensive current command catalog no-send checks, independently planted endpoint/egress detection. Reduce repeated full song runs only with approved proof. |
| research.r6_e04 (~450 s reported) | [test_e04.cpp](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/tests/r6/e04/test_e04.cpp): recorded 24-song/672 cases, negative source/self-match, miss/tie/false-positive/calibration, AUC residual Python oracle, MDE/raw p, actual input hash. Historical corpus-specific replay can qualify extended/retire after consumer review; retain small independent motif-retrieval positives/negatives, exact AUC tie and missing/refusal/denominator checks if used. Inspect dry_run separately; actual no-send and method-not-validated refusal are meaningful. No full corpus in ordinary gate once proven unnecessary. |
| research.r7_runner_slim (~447 s reported, serial) | [runner_slim.cmake](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/tests/r6/runner/slim/runner_slim.cmake) and [cases.txt](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/tests/r6/runner/slim/cases.txt): historical old/new exact command comparison and E02 dry comparison; also bad entry/verb/path/session, secret-like refusal, missing tool/freeze mismatch, planted wrong exit, actual no-send. Preserve small current native CLI/refusal/mismatch/error cases before moving historical comparison to extended. Part 3 E06/E29 already opt-in. |
| governance.temp_leak (~271 s reported) | [temp_leak.cmake](https://github.com/Coastrnaut/MidiGenesis/blob/3190b5597e03c27e7654af6060f7b9c455e4675c/tests/governance/temp_leak.cmake) documents ~200,000 old leftovers; reruns registered representative tests in private TEMP, respects fixture setup and resource locks, checks failure and expected cache exception. Keep current test until same scope covered by first-run per-test temp isolation/after-check preserving test exit + failure/pass regex and fixture semantics, plus crash/child leak negatives. Capture leak before cleanup, do not delete to make green. Debug MG_KEEP_TEMP skip not a qualified pass. |

Earliest relabel: after X06, authority + complete individually signed-off audit + approved exact per-test/config map + runnable safety replacement and negative proof + actual historical run and artifact references. First engineering priority is audit, not removing labels. Compare full native and applicable explicit extended scope, report total release cost; no promise 10–15 min until measurement.

### 5. Reusable experiment kit (R8F46)

This is the permanent mechanism for continuous musical improvement, not just a practice or a one-off publication harness. Build upon mg_evidence, no second runner or general-purpose workflow engine. Absorb F29/F30/F32/F37 into this contract. Reuse actual manifests/attempt records and add only fields a consumer needs. One small command surface (validate/plan/run or existing equivalents, compare/report, scaffold); exact verbs chosen after inventory. No new GUI, daemon, scheduler, DSL, free-text control flow or duplicate research data model.

#### 5.1 Two-layer execution design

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

#### 5.1.1 Initial native operations and first three musical experiments

GeneratorRegistry::builtin().run(strategy,input,seed) is enough for data-only comparisons of existing single-role algorithms. Use a thin adapter, not a new registry duplicate. Add stable operation IDs only for actual different boundaries: generate existing full composition/recipe; compare/transform scoped workspace proposal; arrange existing source; export SMF/pack; evaluate actual events through independent reader/diagnostics. Reuse existing functions and state types, not sequential JSON subprocess interpreter. Keep independent stats/theory and actual CLI/kill boundary separate. Compose fixed explicit arm operations, no arbitrary user script. Version IDs and input semantics. First runnable local experiment should use existing generator + independent MIDI check and actual file. Then add scoped, arrangement and export operations as needed; no paid mode in initial implementation.

First three proposed zero-paid dev experiments run on pop first (POP-01–06), then expand to applicable other initial briefs after actual owner disposition. Pair baseline/candidate same brief/seed/locks/constraints/version and declared computation; all attempts retained. No new held-out material, no assuming candidate wins.

| Experiment | Hypothesis and comparison | Independent outcome and decision |
|---|---|---|
| DEV-X1 Pocket/space | Current pop baseline vs same strategies with actual shared kick/accent and register context, audit existing bass_interaction/register planner; expand by demonstrated need. | Actual note accent relations, explicit density/overlap/role bounds, no lock/SMF violation; matched real audition and keep/edit, no universal groove metric. Promote only scoped useful recipe. |
| DEV-X2 Song identity | Current pop arrangement vs selected hook preserved and developed through actual verse/chorus/transition structure; reuse existing motif and transition devices. | Actual section length/roles, motif relation, boundary conditions, no repeated-only failure where change requested; full/predeclared excerpt listening, actual usable arrangement. Simpler baseline retained if no benefit. |
| DEV-X3 Contextual edit | Basic vs contextual scoped regen, same verified overlap/transaction safety, pop selected hook first; imported hook/chords after initial qualification. | Requested meaningful edit success, actual locks, independent boundary requirements and discordance by brief; real blind continuity/keep-edit if available. Feasibility pilot for future study, not prospective evidence. |

Optional free first-song recipe A/B compares current default vs small curated coordination recipe in same genre, time to first playable output and observed actual producer keep/edit. No new benchmark framework. Use F46 operation seam for all; actual experiments scheduled only after authorization and X06.

#### 5.2 Execution and safety

Validate definition and input rights, plan attempt IDs and pairing, confirm mode/authorization/environment, reserve worst-case cost before each permitted call, execute native operation, independently validate actual MIDI and intent/scope when applicable, write artifact atomically, verify SHA-256, close attempt with actual outcome/cost, report independent statistics and optional anonymous listening packet, record promotion decision. All planned/attempted/failed/refused/skipped/invalid/cancelled/uncertain retained; no selective rerun or replacement with favorable seed. Retry linked, not independent N. Uncertain charge remains reserved until confirmed, never automatic resend; no implicit provider switch. Explicit per-request timeout, whole-operation/campaign timeout, cancellation, concurrency lane and budgets; no fixed 900 s for everything or compile-time owner shares after RC1. Review 300/600 s request vs output cap actual measurements, no unlimited timeout or bigger cap without approval. Separate exact money arithmetic and owner-only configuration from input parameters. Preserve existing key-ring/one-machine lane until measured authorized redesign. Never use false no-send probe.

Minimal persistent records: existing versioned definition and brief/recipe refs; attempt (ID,parent,unit,arm,seed,build/model/version,status,cost known/uncertain,reason); artifact (actual path/size/hash/type, optional canonical note digest, rights/access); evaluation (method version, value/status, denominator/applicability); optional blind review (anonymous participant/session/item/order, actual response incl ties/neither), promotion (recipe/use case/version,evidence,decision/limits). Reuse actual mg_evidence manifests, journal and index.csv where compatible, not nine new schemas. Explicit missing output, no empty MIDI pretending success. Atomic save, resume checks, safe paths, bounded data and redacted logs. Independent reader and actual-note checks on music output; lock/scope applicable only to scoped task; technical negative controls and no output recorded as designed, not fake pass. Statistics through independent oracles for applicable methods, paired brief-level reporting. Store real MIDI, plan/project and optional legal preview in approved ignored/private output, hash index. Blind filenames/key outside listener folder; no AI human response.

#### 5.3 Preserve vs retire current tooling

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

#### 5.4 Kit implementation slices (planning IDs, no new MG allocation)

| Slice | Entry | Deliverable and acceptance |
|---|---|---|
| KIT-01 typed inputs/scaffold | F07–10 refactored seam | Strict schema, short valid data-only comparison, malformed/unknown/mode refusal, no doc reads, scaffold never dispatches. |
| KIT-02 execution/safety | F39 early guard | Native operation registry and paired plan, transport spy, separate deadlines/concurrency/budget, explicit local/offline/paid policy, negative authorization and uncertain-send tests. |
| KIT-03 provenance/recovery | F08, KIT-02 | Existing manifest/journal reuse, actual atomic MIDI/index, retry parent, kill/restart, tamper/missing/duplicate and no phantom success. |
| KIT-04 independent verification/statistics | F11/F13/F14 as applicable, F33/F34 usable methods | Independent file/lock/intent checks, negative metadata/scope faults, exact paired report with all-attempt denominator, separate oracle boundary. |
| KIT-05 comparison/listening packet | KIT-03/04, F20 | Actual paired complete MIDI and optional lawful render, neutral label/key, ties/neither/not evaluated, no fabricated response. |
| KIT-06 release/promotion | F19 interface, F27 measurement | Same dev set/seed/version comparisons, actual regression and decision record, corpus drift, new definition timing and no unrelated build, no universal score. |

Foundation KIT-01–03 after refactor and safety seam, before major musical behavior work. KIT-04–06 progressively during musical slices and finalize before stabilization. F31 retire obsolete entries only after kit consumer and parity verification. No new schema framework merely to reach six features; split/group as actual contract requires. Gate tests small offline/native/mock, explicit large campaign preset/target only on demand. Acceptance proves a second ordinary comparison added through data alone, a genuinely new native operation through narrow interface, no unauthorized transport, crash/resume and paired independent result; measure creation/validated MIDI and build/gate impact before/after.

#### 5.5 Release improvement rule

- Every relevant code change: small affected correctness checks; actual paired musical regression for changed generation, no compulsory owner session or full corpus per commit.
- Significant generator/recipe change: paired actual MIDI against prior qualified version on representative versioned development briefs, independent checks and diagnosis; no selection of winning seeds.
- Every release candidate: prespecified representative development corpus vs previous qualified release using same applicable brief versions/seed policy, actual host qualification; owner one blind listening session on manageable prespecified sample, consenting volunteers only if available. If owner unavailable record not evaluated, don't invent pass; narrow promotion claim or defer affected release decision. Report changed corpus separately.
- Promote/demote per role/task from actual evidence and limitations, record why and next hypothesis from failures. Keep experimental options and user choices. No single score optimization, no compulsory generator count.
- Separate prospective study milestones: fresh withheld set not used for tuning, independent protocol and authorization. No new paid call merely because release cycle runs.

Track seven musical areas in §3.1, choose the smallest falsifiable question, fair baseline and candidate, run local first, actual artifact, independent diagnostics, real audition/producer task if feasible, decide. Example bass/drum accent coordination compares identical brief/seed and allowed notes with and without coordination; assess actual accent relationship, constraints, keep/edit preference and complexity/latency, not an automatic quality win. Failure can justify simpler baseline. A real research result is useful even if negative.


### 6. Consolidated engineering contract ledger

Allocate actual Spec Kit features by coherent behavior and actual gap, not planning count. All 270 original AC IDs are preserved in the compact case index below. The original full fixture/procedure/evidence wording is reachable in 30d0e0b96146; this index is the active scope and intentionally avoids duplicating common evidence rules. Aliases preserve all historical traceability; proposed case is not measured pass. Additional cases required by new design are named in §5 and F14/F39. Independent ratification, exact versioned fixture, expected/actual, negative controls, actual command/operator, candidate SHA, reviewer, failures and limitations required for every executed case. Human tasks labeled manual; operator conduct in runbook. If an old case concerns retired subject, record actual approved disposition rather than fake pass.

#### R8F01 — Authority, ledger IDs and integration hygiene

**Phase:** 0. **Entry:** X06 and owner-approved transition. **Owner/reviewer:** PM, ledger engineer, independent QA.

Verify MG-769 original T015–T023, actual status and successor. Amend authority/constitution/role rules, allocate four-digit IDs safely, preserve status semantics and concurrent allocation. Reconcile main by normal merge, separate resources and tokens, authorized macOS cherry-picks only. Runbook §2.3 governs isolation, token priority and resets.

**Exit:** Original pass evidence, ledger roundtrip and MG-999→1000 boundary, stale write refusal, branch ancestry and exact scope review. No automatic main integration.

#### R8F02 — Reachable specification history and safe deletion

**Phase:** 0. **Entry:** 01. **Owner/reviewer:** Ledger engineer, Git reviewer, PM.

Inventory all specs and readers (~1143 folders/~10637 files previously reported, remeasure). Migrate operational readers to structured ledger, verify cited exact SHA/path/digest and reachable ancestry in independent full clone; shallow normal build without history. Feature spec commit and cleanup commit preserved by normal merge. Verify every eligible deletion before applying, no recursive blind delete.

**Exit:** Negative squash/dangling ref, missing metadata blocks affected deletion, shallow build without fetch, staged deletion map and no specs on merge candidate. No extra archive.

#### R8F03 — Governance retirement

**Phase:** 2A. **Entry:** 01,02 reader precursor,05,07. **Owner/reviewer:** Governance engineer and QA.

Classify every check by protected invariant, keep meaningful safety/oracle/coverage/test honesty; migrate doc-dependent critical checks to typed data. Retire purely obsolete path/text/hash police after actual disposition. Use existing native checks and CTest, not new cache system. Keep selection conservative.

**Exit:** Before/after assertion and negative mutation map; unknown dependencies full fallback; stale/unknown changes not masked. Remove obsolete exemptions only after verification.

#### R8F05 — Whole-repo census

**Phase:** 1. **Entry:** 01. **Owner/reviewer:** Architecture and QA.

Measure first-party source/test LOC and bytes, ratio, target/TU counts, registration/case/assertion counts, fixtures/vendor/generated separately. Map include/link/run dependency, dynamic doc reads, regex risk, duplicate helpers, fan-in/churn, coverage/mutants, process and IO hotspots. Bounded root scan no restricted sibling/holdout.

**Exit:** Pinned method, classifications and unknowns, actual dependency trace and independently reviewed baseline. No optimizing a cosmetic count.

#### R8F06 — Engineering and musical baseline

**Phase:** 1. **Entry:** 05. **Owner/reviewer:** Build QA, research, owner/operator.

Record exact build and same-host timings per §4.2, independent coverage/mutations, offline/replay and actual MIDI/DAW issues. RC1 eligible outputs and MIDI-for-Ableton actual authorized artifacts if retrieved; latter plan now located at main 36d8461e5850, actual output still unverified. Baseline no new paid calls, representative briefs from real gaps.

**Exit:** Raw comparable timing samples, actual MIDI/hash and negative cases, real host/owner evidence or not evaluated, cost distribution with uncertain charges. Do not tune on holdout.

#### R8F07 — Canonical resources and docs-independent execution

**Phase:** 2A. **Entry:** 05,02. **Owner/reviewer:** Architecture/resource engineer.

Inventory all machine readers including dynamic. Move tokens/icons, grammar, prompts, definitions/schema and required Ableton host control surface out of docs; update install and callers. Move required REAPER ReaScript Lua to tools/daw/ with caller/installation updates; host script exception only, no Lua dependency in native gate. F46 owns typed definition loader. Preserve bytes for mechanical relocation. Test installed path outside checkout and docs absence.

**Exit:** Independent resource digests/expected semantics, path/invalid schema refusal, actual native configure/build/test/dry/mock/replay without docs at final F41. No hidden prose copies.

#### R8F08 — Small shared utilities and explicit errors

**Phase:** 2A. **Entry:** 05,07 seam. **Owner/reviewer:** Core and independent oracle reviewer.

Consolidate genuinely identical JSON/path/hash/atomic write/process/status helpers using reliable existing implementation. Explicit types, ownership, units, bounded errors, deterministic ordering; independent oracles not linked to critical product logic/constants. Retain actual process boundaries where subject.

**Exit:** Published hash goldens, JSON precision, atomic failure/recovery, timeout/oversize tests, planted oracle contamination. Remove duplicates only after caller map.

#### R8F09 — Capability layout and beginner-readable C++

**Phase:** 2A. **Entry:** 05,08. **Owner/reviewer:** Architecture and subsystem owners.

Organize active source/tests by subsystem, remove round names, split by cohesion/coupling/churn/build impact, delete dead code only after static/dynamic/external caller audit. Small clear functions and comments explaining musical intent. Mechanical parity, stable public IDs and explicit migrations.

**Exit:** Independent beginner walkthrough and before/after outputs, include/link graph, measured build change, compatibility tests; no line quota.

#### R8F10 — Bounded parsers and privacy

**Phase:** 2A. **Entry:** 05,08,09. **Owner/reviewer:** Parser/security and QA.

Audit regex sites and input limits, replace opaque patterns with explicit scans/typed schema where simpler. Long-input privacy W15 on MSVC, Unicode/escaped paths/secrets, bounded safe withholding. Keep justified bounded regex with review. Registration parsing replaced by F46.

**Exit:** Hand positives/negatives, long adversarial timing/leak tests, malformed resource refusal, no unredacted fallback.

#### R8F11 — Independent SMF contract and producer export pack

**Phase:** 2B/2C. **Entry:** 07,08,06. **Owner/reviewer:** MIDI/export engineer and independent QA.

Implement independent byte/event reader and hand goldens per §3.2, overlap/lifecycle/timing/channel/control contract. Audit existing stems and extend common origin, naming, clip boundaries, maps, atomic safe bundle and reproducibility. Format1 default multitrack, explicit SMF0 fallback, actual host test F22.

**Exit:** No unexplained note loss/hang/desync; exact independent events, malformed and overflow negative, per-track/clip alignment, actual files. Human import task AC06 legacy F12 executed in F22/F41, not simulated.

#### R8F13 — Actual-note intent and actionable inspector

**Phase:** 2C. **Entry:** 11,06,09. **Owner/reviewer:** Music-domain/analysis/Studio and independent theory QA.

Extend existing brief_adherence and diagnostics, no duplicate metric framework. Validate actual notes/role/form/map against explicit constraints, label ambiguous/default/not applicable. Small actionable hard vs advisory inspector, location and optional minimal repair preview/undo through F14. Intentional chromaticism/silence not error.

**Exit:** Metadata traps and independent positive/error fixtures, actual event location, safe locked repair refusal and undo. No universal score.

#### R8F14 — Scoped regeneration, locks and transactional safety

**Phase:** 2C. **Entry:** 11,13 seam. **Owner/reviewer:** Workspace/composer and QA.

Start existing regenerateRegion, StudioDocument::apply and variant caller. Confirm same-pitch collision between fresh and retained locked/crossing notes, end clipping and exact policy; independently test existing copy-on-success caller transaction and direct function contract (not proven UI atomicity defect). Correct verified overlap issue under separately approved behavior spec, preserve common B/C safety. Define half-open scope and crossing-note/overlap policy, accepted revision and candidate proposal. Imported owned source, factual diff, accept/reject/undo. Avoid changing protected notes to make overlap disappear; refuse/choose eligible alternative.

**Exit:** Independent protected events, planted one-tick outside change, same-pitch/crossing/end boundary, stale candidate refusal, failure on later track leaves accepted revision unchanged under actual caller contract, reject/undo. Direct API mutation semantics explicitly documented/tested; do not claim UI defect fixed without reproduction.

#### R8F15 — Context-aware regional regeneration

**Phase:** 2C. **Entry:** 14,13,46 foundation. **Owner/reviewer:** Music-domain and research.

Read minimal neighboring phrase/motif, harmony and other role onsets, preserve identical locks and resource policy as B. Use current generator family, no elaborate search. Define boundary and empty-context/conflict behavior. Compare basic vs contextual fairly through kit, actual MIDI, no assumption C wins.

**Exit:** Hard locks equal both arms, independent predeclared boundary/required change checks, all outcomes and actual blinded feedback if available. Retain simpler B if no value.

#### R8F16 — Motif identity and phrase development

**Phase:** 2C. **Entry:** 14,13,15 as needed. **Owner/reviewer:** Music theory/composition and QA.

Audit MGL THEME/patch existing transformations; explicit source events and permitted relation, transpose/rhythm/answer/augmentation/sequence where useful and supported. Preserve source and scope, range and phrase constraints; actual event relationship not labels. No new DSL or Musical DNA visualization.

**Exit:** Hand interval/tick fixtures, crossing/constraint refusal, paired actual variation and listening scope. User can reject.

#### R8F17 — Loop-to-song and coordinated arrangement

**Phase:** 2C. **Entry:** 14,16,13. **Owner/reviewer:** Arrangement and producer reviewer.

Reuse existing form/roles, section-specific development, intentional density/energy contrast, transition fill/pickup, harmony/rhythm relationships, protect source motif. Support explicit meter and rests, long form/cancel. Compare repeat-only/current/approved coordinated recipe with kit.

**Exit:** Actual full MIDI, independent timeline and required roles, no truncation/lock change, distinct section behavior only if requested; listen full or predeclared excerpt.

#### R8F18 — Groove, articulation and expressive role interaction

**Phase:** 2B/2C pop seam first, then broader expression after 16/17. **Entry:** 13 seam, F07–10 shared refactor, F19 initial recipe/interface and F46 foundation; F20 basic audition may proceed independently, not a prerequisite for rhythm guide. Full arrangement/phrase work after 16/17 as applicable. **Owner/reviewer:** Rhythm and independent music QA.

The existing StrategyInput/Context carries no other-role notes; contraryBass uses a pitched guide and the registered bi_contrary_to_lead constructs guideLead. Do not pass drum pitches into a contrary-pitch algorithm. Prefer the smallest optional immutable typed rhythmic guide (e.g. bounded kick onset/accent view over selected absolute tick span, with explicit role/mapping and lifetime for the synchronous operation) supplied to an eligible bass operation; reuse current rhythm and chord-tone selection rather than new registry. Compare this with a narrow composition-level adapter; choose one seam after actual caller audit. No global mutable composition, circular role dependencies, implicit reorder or generic graph. Absent/disabled input takes exact existing route, RNG substreams, role order, errors and output; all prior strategies deterministic byte-identical for same version/inputs/seed when unused (pin metadata/serialization). Explicit opt-in coordinated recipe generates kick before bass, reads only allowed immutable events, handles empty/missing/unsupported guide by documented fallback/refusal, leaves locked source and accepted revisions intact. Groove/humanization and register/density post-processing must not silently defeat actual kick-bass relationship; verify final events, not only pre-transform guide. Use explicit units and half-open span, simple bounded lookup, no raw dangling views across async work. Preserve existing stable IDs and ABI/API compatibility where required; approved behavior change only for new opted-in path.

Reuse existing expression/humanize, grid vs offset, deterministic accents/durations/velocity and role interaction. No new controls or genres before POP-06; later odd-meter and broader variation only after pop disposition. Keep straight fallback.

**Exit:** Before/after same-version unused-guide goldens for all existing strategies/affected paths with fixed seeds; independently planted changed guide onset produces expected local bass response (not arbitrary global shift), empty guide, invalid tick, missing role, repeated seed, lock/overlap and final timing controls. Actual paired pop MIDI/owner feedback, no preference claim without listening. No broadened work until pop gate.

#### R8F19 — Curated first-song recipes and strategy lifecycle

**Phase:** 2B early defaults, 2C/5 refinement. **Entry:** 06, F46 foundation for comparison,13/17/18 as applicable for richer recipes. **Owner/reviewer:** Catalog and research.

Start with §3 pop-first slice and actual current default output, then remaining eight briefs; curate small genre/use-case recipes over existing stable strategies and actual authorized RC1/MIDI-for-Ableton artifacts where available. Provide first audible coordinated sketch without key/account; select meaningful role/form/constraints and supported default tempo/key. Retain working experimental access, version recipe, compatibility and evidence levels. Iterate pocket, section contrast, motif, voicing, expression through paired MIDI; no quota or forced deletion.

**Exit:** Stable IDs and saved project migration, actual first-song MIDI and independent intent/role checks, honest listening scope, no generic superiority, measured time and real task. Promote/demote per task; retire only with dependency/evidence review.

#### R8F20 — Audition, alternatives and offline inspiration

**Phase:** 2B/2C. **Entry:** 14 seam,19 early recipe,17 for full song. **Owner/reviewer:** Studio and human QA.

Audit and extend existing variant_jobs, compare dock, candidate decisions and transport as reported by Claude; no new alternative engine. Deliver §3 Spark→Explore→Develop→Arrange→Deliver with existing UI. Short first playable ensemble, a few materially distinct takes with matched origin, factual difference, keep/reject, undo, clear scope and cancel. Optional AI explicit consent, no hidden fallback; preserve advanced settings. Measure first generation/preview and user decision separately.

**Exit:** Offline no outbound, actual distinct playable alternatives, duplicate handling, no accepted state mutation before accept, playback/cancel/recovery, first-song target measured, actual feedback or not evaluated.

#### R8F22 — Portable producer song pack and real DAW qualification

**Phase:** pop first 2C, then 6A (host qualification). **Entry:** F11/F20, existing export and REAPER audit §3.2/3.5. Reuse production_midi/export_assistant, owner REAPER CMake launcher, ReaScript and native comparator; move Lua via F07. Qualify SMF v3/current version and section clips, exact note event report, real edit/host export/reimport. Existing report replay is not fresh host evidence. Ableton manual operator task until automation qualified. Custom drag deferred; optional safe Open in REAPER only after preliminary qualification and explicit owner approval; no test clear/quit against user's session.

**Exit:** Actual whole song, aligned stems/clips and verified host placement, exact note/map/declared expression comparison with documented normalization; actual REAPER and available declared host evidence, no unsupported claim or silent loss. Standard export fallback.

#### R8F23 — Progressive controls, accessibility and producer tasks

**Phase:** 2C/6A. **Entry:** 20,13,22 early. **Owner/reviewer:** Studio UX and independent QA.

Audit existing workspaces and shortcuts, reduce redundant steps, preserve professional controls. First song/import lock/arrange/repair/export task paths, keyboard focus/accessibility names/layout/cancel/recovery. Plain-language controls only if understandable note effect. Real owner/volunteers, no paid participants.

**Exit:** Actual task completion/time/friction/retained music, distinguish automated vs assistive-tech/manual, no invented participants or CSI/success quota. Keep usable fallback.

#### R8F24 — Test taxonomy, consolidation and minimal fixtures

**Phase:** 3. **Entry:** 05,09,11,14,02. **Owner/reviewer:** QA and independent research.

Move r6/r7 tests by capability, map stable assertions/expected provenance/coverage/mutations. Parameterize shared setup with individual cases. Retire obsolete RC1 suites under hybrid, shrink retained packed fixtures to native hand cases, verify named Git ref/manifests and mutation groups. Repack already done. Preserve real fault/process boundaries.

**Exit:** Before/after critical assertion/mutation/coverage map, no count target, per-case failures, original refs reachable and no stale consumer. Research approves retirement. No green-by-removal.

#### R8F27 — Speed-first build graph, CI, test tiers and feedback performance

**Phase:** 1A/1B early, final native closure later. **Entry:** X06,01,02 minimum reader/provenance,05/06 focused baseline,03/24/31 early disposition/safety replacements; final closure after 35. **Owner/reviewer:** Build/platform, research and QA.

Execute §4.1–4.3: recover actual log and audit every registration/configuration individually; audit Python/history-dependent r7_equiv and fixture consumers first, forced out of final native gate only after current invariants replaced and proof reviewed; Tier A reversible relabel eligible historical checks only after required safety replacements, Tier B cheap equivalent checks, Tier C obsolete document police after migration. Static path-to-CTest-label selection with full fallback, no cache engine. Split target/options and paid-run program from test binary with F39/F46, measure configure/cache/critical path, preserve actual native/Qt/core and independent gate. Shared warnings W03 independent oracles, macOS timeout W05 if relevant, Linux runtime W10, observer path fix. Preserve tokens, no unsafe flags. Final F35 closure and exact remeasurement.

**Exit:** 100% individually reviewed dispositions across actual required configurations before changing default membership; approved replacement/fixture graph, actual native plus required explicit research/extended verification, same-host baseline/after timings and actual targets/test membership, 2x representative feedback and >=25% ordinary full-gate reduction targets, 10–15 min gate stretch estimate verified or revised, report total release qualification cost and misses. Critical assertions and mutations retained, no fabricated pass.

#### R8F31 — Hybrid experiment disposition and selective native behavior migration

**Phase:** 2B/5. **Entry:** 02,03 reader seam,46 foundation,33/34 as needed. **Owner/reviewer:** Research/evidence and QA.

Inventory 42 actual registered IDs; retain only behavior consumed by new corpus or study. Preserve attempt lineage, artifact hash, E08 kill/restart, E17/E43 call config/program, E42 pair fields, W17 version checks, E51/E52 oracle consumers. Retire others with ID, exact last reachable commit/manifest/build/artifact refs and one-line reason, verify actual historical access and reader migration, research approves. Unchanged methods verify parity; changed methods explicit redesign. Historical E31 B=C, E39 raw-table, E44/E59 differences and all original entry findings preserved in Git; no live redo mandate.

**Exit:** Complete 42-entry disposition map, retained invariant/mutation map, actual artifact/build availability or explicit limitation, no false equivalence or rerun paid calls. Remove entry-specific code only after approved closure.

#### R8F33 — Independent native statistics oracle

**Phase:** 5 early usable subset. **Entry:** 08,46 schema seam. **Owner/reviewer:** Independent oracle author and research.

Separate executable, no product headers/links/constants including portable_math.h; no translation of stats.py/product analysis. Implement methods needed by retained consumers/new protocol plus required MG-721 D/S/P/golden parity. Independent exact enumeration, sorted Walsh, separate Holm/BH and eigen method where required; bootstrap exported-index exact and separately seeded Monte Carlo predeclared tolerance. Unused methods explicitly retire with reference. Research reviews before code and parity/mutation before removal.

**Exit:** R1–R7 and C42: exact discrete/decision, same-machine bit where required, cross-runtime <=4 ULP or relative 1e-12 where applicable, BCa exact/1e-12; no widened tolerances. Hand/published goldens both pass; planted contamination and wrong product value detected.

#### R8F34 — Independent native theory oracle

**Phase:** 5 early usable subset. **Entry:** 08,13 seam. **Owner/reviewer:** Independent theory author and research.

Separate executable, independently sourced tables and algorithms. May port independently authored theory_reference.py without reading src/theory. Retain needed voice-leading, key/cadence/spacing/parallel/hidden/crossing/tendency definitions and parity fixtures; E51/E52 native boundary. Retire unused methods only after consumer review. Ambiguous/atonal not false certainty.

**Exit:** Committed theory manifest/goldens, independent positive/negative and mutation, no shared critical constants, exact/tolerance contract; review before retirement.

#### R8F35 — Native Python closure and retirement

**Phase:** 5. **Entry:** 31,33,34,46,early 27,36. **Owner/reviewer:** Engineering/research/QA.

Per-script census active native vs approved exception vs retired. MG-965 T007–009/T013/T018 actual status. Convert required residual harness/e81–87/e90–97/planted_e93 cases only if active, hand expected values, no blind port. Paper v1 native stats only if active, historical differences explicit. Remove Python-style wrappers/scripts and old exemption/CI/env coupling once no consumers. Only Spec Kit/required Ableton Python exceptions, plus isolated required REAPER Lua host script.

**Exit:** Independent parity/retirement evidence, planted active Python/stale exemption, docs/interpreter absent native path. No old reference removal before proof.

#### R8F36 — Minimal native offline citation/source checks

**Phase:** 5. **Entry:** 08,31,33. **Owner/reviewer:** Research utilities.

Keep only useful citation/source check for two remaining research docs; reuse actual structured source refs and existing stats/table output if consumed, no manuscript framework. Census citations/build_sources/integrate/reread, X1–X8, cookbook/params/songs, ep-pilot/p1; retire unused one-offs with refs. Active necessary behavior folded into kit or existing workspace export, not port quota.

**Exit:** Offline checks valid/missing refs and privacy, deterministic needed output, actual caller disposition. No automatic publication, no network dependency.

#### R8F38 — Optional research network utility (deferred)

OD-R8-13: not in Round 8 execution. Keep historical handle/acceptance IDs and prior dispositions for future separately approved work; manual literature lookup. No new native network client, downloads, dependency, allocated MG features or release blocker. Existing product provider security/no-send and privacy F39 remain mandatory.

#### R8F39 — Consent, no-send, budgets and privacy

**Phase:** 2B early/6 final. **Entry:** 10,08,46 interfaces staged. **Owner/reviewer:** Security/provider and independent QA.

Fix reported fullsong dry-run send after X06; transport spy. Separate execution/auth from input definition, owner-only data caps, exact cost reserve and uncertain journal, no silent retry/provider switch. Distinguish cumulative share cap from per-attempt incremental allowance; regression-test newly documented cumulative-cap confusion. Distinct request/operation deadline and concurrency lane, audit actual limits and W07 album-bible 4096 truncation and 8192 tokens/300–600s issue. Redact wire logs; preserve no real spend during test.

**Exit:** Mock zero paid transport, insufficient/concurrent cap refusal, uncertain no resend, explicit consent, truncation and long redaction. No live cap change, no secret exposure.

#### R8F40 — Reliability, recovery, security and portability

**Phase:** 6. **Entry:** 09,14,22,24,27,35,39. **Owner/reviewer:** Platform and independent QA.

RAII, bounded inputs, cancellation/timeouts, process cleanup, atomic workspace/artifact saves, stale revision/concurrency, disk full/path traversal/symlinks, kill/restart, malformed MIDI/MGL. Supported sanitizer ASan/UBSan/TSan, actual platform and dependency/license review, beginner walkthrough.

**Exit:** No unresolved critical security/integrity, actual sanitizer/host scope and limitations, preserve fault/process tests.

#### R8F41 — Product qualification, stabilization and integration readiness

**Phase:** 6A/6B/7. **Entry:** Product slices,24/27/31–40/46 as applicable,43 for final readiness only. **Owner/reviewer:** QA, PM, research, actual owner/operator.

Preliminary qualification of five capabilities and real DAW tasks, actual rights-reviewed starter MIDI, owner blind session. Optional safe Open in REAPER only after preliminary qualification and owner approval; drag/network deferred. Then final engineering stabilization on exact candidate per §8; docs only after. After F43 verify actual final diff/ancestry, gate, scope and owner decision. One checklist, no duplicate release gates.

**Exit:** §8 exact candidate checklist, all predecessor evidence, explicit unsupported scopes and missing human/host results, no automatic merge. Reopen affected stabilization after source change.

#### R8F43 — Final documentation content and count/link acceptance

**Phase:** 7. **Entry:** F41 engineering stabilization,02,03. **Owner/reviewer:** Documentation and independent editorial QA.

Plain Markdown only, roughly 12–14 total, max39 union. Canonical user journey/recipe/reference/engineering/governance/outline/manuscript and legal content. Rewrite and prune old docs, no archive or Sphinx. All tracked docs tree plus ordinary active docs anywhere, no active specs on merge candidate; actual config exceptions only. Test real examples, links and optional historical citation audit separately. Prune this temporary plan when absorbed and approved.

**Exit:** Count exact list, planted 40th and disguised prose fails, verified source refs/actual commands, no docs read by native paths, privacy RC1 internal, final F41 readiness.

#### R8F46 — Reusable native experiment kit and release improvement

**Phase:** 2B/2C/5. **Entry:** 07–10,39 early,11/13/14/33/34 as applicable. **Owner/reviewer:** Research tooling, music domain, independent QA.

Implement §5 KIT-01–06 over existing mg_evidence; absorb F29/F30/F32/F37, no duplicate runners/schema. Typed definitions over named native operations, explicit no-send/auth, provenance/recovery, independent checks and paired statistics, blind MIDI packets and recipe decisions. Early foundation after refactor, finalize as music slices mature. Separate research build/extended preset, all-attempt evidence and versioned dev corpus.

**Exit:** Data-only new comparison no code/rebuild, new native operation when necessary, strict schema, actual MIDI/index, no-send/timeout/resume negatives, independent paired output, actual blind packet/decision, measure new-experiment effort and build/gate.

#### 6.1 Legacy contract aliases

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

#### 6.2 Compact acceptance case index

##### F01 acceptance references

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

##### F02 acceptance references

- **R8F02-AC01 — Citation mapping.** fixture with historical spec, plan, tasks and amendment on an ordinary ancestor; resolve exact SHA/path and digest. Expect all expected source records retrievable. Negative: wrong SHA/path/mismatched digest refuses with feature ID. Evidence: independent full clone and tree inspection.
- **R8F02-AC02 — Squash negative control.** temporary test repo where spec exists only on a feature branch and squash merge omits ancestry; delete disposable branch ref then validate citation reachability. Expect unreachable reference detected before real deletion. Negative: do not claim object presence alone guarantees ancestry. Evidence: git merge-base/ancestor output in test log.
- **R8F02-AC03 — Shallow clone.** disposable shallow checkout lacking old spec commit; configure/build/native tests and ordinary ledger queries. Expect no history fetch or spec read necessary. Negative: explicit historical audit reports unavailable object rather than silent pass. Evidence: trace file accesses and network disabled.
- **R8F02-AC04 — Feature lifecycle.** new test feature with full Spec Kit artifacts committed then removed from active tree; normal merge into disposable integration. Expect ledger citation resolves, specs absent, feature evidence retained. Negative: branch deleted only in disposable test, no loss of reachable ancestor. Evidence: tree/ancestry and count proof.
- **R8F02-AC05 — Missing metadata.** fixture with stale old path only and no cited commit; run pre-deletion audit. Expect block migration for that feature and show remedial item. Negative: never replace missing path with guessed SHA or mark pass. Evidence: negative report with exact ID.
- **R8F02-AC06 — Physical deletion.** staged path list after readers migrated; dry-run compare Git diff, then approved delete on isolated feature. Expect only eligible spec files removed, no production/config/tool files touched. Negative: unknown classification blocks. Evidence: staged path list, clean build with docs absent and optional evidence audit.

##### F03 acceptance references

- **R8F03-AC01 — Obsolete path.** fixture old RC1 Markdown file removed after closeout; run native policy. Expect no failure solely from removed historical path. Negative: critical product invariant still separately checked. Evidence: disposition row and native test.
- **R8F03-AC02 — Critical check migration.** fixture contains actual invalid machine resource formerly caught by doc hash; mutate structured resource field. Expect new check fails with field-specific reason. Negative: valid editorial rename does not fail. Evidence: old/new assertion map and mutant log.
- **R8F03-AC03 — Unknown dependency.** Unmapped source/resource/header/config change; select via path-to-label map; expect conservative full relevant gate/refusal, not empty success. Compare selected and full test list.
- **R8F03-AC04 — Changed inputs.** Rename/delete/config or changed content; re-evaluate current changed paths and mapping each invocation, fallback full on uncertainty; no cached selection/pass. Plant omitted dependency and verify fallback.
- **R8F03-AC05 — Oracle isolation.** Shared execution with R8F33-AC01; retain distinct assertion: refuse independent target contamination; negative: shared utility not allowed if critical algorithm/constant. Evidence: negative compile/configure result.
- **R8F03-AC06 — Test honesty.** fixture runner returns zero before assertions execute or prints misleading OK; run validator. Expect detect no assertions or missing last check. Negative: no retries-as-pass. Evidence: per-case results and retained failure record.

##### F05 acceptance references

- **R8F05-AC01 — LOC classification.** small controlled C++ source/test/generated/vendor fixtures with comments and blanks; run counting rule. Expect physical/nonblank/noncomment counts independently hand verified. Negative: unknown path category flagged. Evidence: fixture and count report.
- **R8F05-AC02 — Test denominator.** CTest fixture with parameterized tests and multiple assertions; enumerate registrations, cases and assertions separately. Expect no claim of one test per assertion. Negative: duplicate label detected. Evidence: catalog report.
- **R8F05-AC03 — Dynamic docs read.** fixture program reads path formed at runtime from project root; trace actual invocation. Expect edge detected even if string absent from grep. Negative: do not infer no reads from static search alone. Evidence: trace and source mapping.
- **R8F05-AC04 — Regex census.** include bounded simple pattern and complex path/Unicode redaction; classify by purpose and worst-case risk. Expect retained regex justified, dangerous long input prioritized. Negative: no blanket delete quota. Evidence: pattern record and representative timings.
- **R8F05-AC05 — Restricted paths.** test scan rooted in allowed checkout with external sibling symlink; run bounded inventory. Expect never recurse parent or follow forbidden symlink. Negative: record inaccessible path without peeking. Evidence: scope log.
- **R8F05-AC06 — Dependency graph.** change high-fan-in header and runtime resource in controlled fixture; derive affected targets/cases. Expect compare full graph and observed rebuild. Negative: unknown edges conservatively select full gate. Evidence: graph snapshot and rebuild log.

##### F06 acceptance references

- **R8F06-AC01 — Repeatable baseline.** same build/brief/seed offline on permitted development input; generate twice and compare bytes and canonical events. Expect expected same-build determinism, record mismatches. Negative: different version not claimed equal. Evidence: hashes and independent parser.
- **R8F06-AC02 — Timing hygiene.** representative edit and build with fixed preset/jobs/cache; collect clean and warm separate samples. Expect medians and observed variability with raw timings. Negative: no mix of different hardware or competing build. Evidence: sample manifest.
- **R8F06-AC03 — Coverage denominator.** move-free baseline of critical code paths and mutation groups; run coverage/negative cases. Expect map critical branches and planted faults. Negative: unexecuted or skipped explicitly counted. Evidence: coverage and mutant report.
- **R8F06-AC04 — Musical baseline.** paired example with actual requested tempo/harmony and output; inspect notes independent of plan metadata and audition if available. Expect record objective deviations and listener scope. Negative: no generic quality score. Evidence: MIDI, diagnostic record and anonymized feedback.
- **R8F06-AC05 — DAW baseline.** available host import and export of current sample; record actual version, method and note/timing differences. Expect unavailable host unverified, unsupported metadata noted. Negative: no fabricated host run. Evidence: actual operator checklist and exported artifact.
- **R8F06-AC06 — Cost baseline.** read authorized RC1 spend and attempt summaries after closeout; estimate per-attempt and per-success distribution with retries. Expect no new transport or access restricted holdout. Negative: missing charge treated uncertain. Evidence: source refs and assumptions.

##### F07 acceptance references

- **R8F07-AC01 — Design tokens/icons.** compare old embedded bytes and resource-driven build on same source; generate palette/icon tests and UI smoke. Expect identical design assets for mechanical move. Negative: missing resource fails with clear configure/runtime error. Evidence: digest and actual UI fixture.
- **R8F07-AC02 — Grammar.** existing MGL sample with theme/harmony/patch; compile before/after grammar relocation. Expect canonical plan and note events equal. Negative: malformed grammar/version rejected. Evidence: goldens and parser result.
- **R8F07-AC03 — Prompts.** mock provider request using same approved role prompt; compare actual structured prompt payload before/after move. Expect identical for mechanical change and secrets absent. Negative: missing prompt fails explicitly, no fallback to arbitrary prose. Evidence: redacted payload digest.
- **R8F07-AC04 — Runtime docs absence.** Shared execution with R8F42-AC02; retain distinct assertion: all required paths work without docs reads; negative: planted doc dependency caught. Evidence: trace + command results.
- **R8F07-AC05 — Install resources.** install in path with spaces/unicode, no source checkout; open offline generation and export. Expect canonical assets resolved relative to installation. Negative: no access to checkout parent or unknown cwd. Evidence: installed tree manifest.
- **R8F07-AC06 — Malformed resource.** wrong schema version, duplicate stable ID or traversal path; load. Expect bounded refusal with location, no partial registration. Negative: valid resource still works. Evidence: negative fixtures and error evidence.

##### F08 acceptance references

- **R8F08-AC01 — JSON precision.** fixture int boundary, fractional numeric value, duplicate key, malformed UTF-8; parse/serialize canonical schema. Expect exact accepted types, clear error on invalid. Negative: no silent truncation or partial object. Evidence: hand expected serialized records.
- **R8F08-AC02 — Atomic write.** existing project plus simulated disk-full/permission failure during replacement; attempt save. Expect old file remains intact or documented atomic recovery. Negative: no partial accepted state. Evidence: fault-injection record and hash.
- **R8F08-AC03 — Hash.** known published SHA-256 vectors and large streamed file; compare helper output. Expect exact independent vector match. Negative: read failure not empty-file digest. Evidence: golden and error report.
- **R8F08-AC04 — Process result.** child exits nonzero, timeout, malformed output, huge stderr; invoke bounded runner. Expect typed status distinguishes exit, timeout, parse and resource cap. Negative: no swallowed error or unbounded allocation. Evidence: process logs sanitized.
- **R8F08-AC05 — Deterministic ordering.** unordered input map with equivalent keys; serialize repeatedly. Expect stable canonical order and version. Negative: do not reorder semantically ordered events. Evidence: exact comparison.
- **R8F08-AC06 — Oracle contamination.** Shared execution with R8F33-AC01; retain distinct assertion: reject contamination; negative: generic harmless support only if permitted R1. Evidence: planted failure.

##### F09 acceptance references

- **R8F09-AC01 — Mechanical move.** known MGL compile/sample and project save/export before and after path change; compare canonical outputs and public command behavior. Expect no unintended difference. Negative: missing include/link caught. Evidence: exact gate and hash.
- **R8F09-AC02 — Dead-code proof.** candidate unused wrapper with dynamic registration and external API search; inspect call graph/export/config/runtime. Expect delete only if no required caller or successor present. Negative: unresolved caller blocks. Evidence: search results and tests.
- **R8F09-AC03 — File cohesion.** large implementation with parsing and export responsibilities; split into clear units. Expect review call flow, include graph and build timing. Negative: avoid cyclic includes or increased unnecessary template cost. Evidence: before/after graph and measured timing.
- **R8F09-AC04 — Round names.** active source path/target/comment with historical r6 label; rename by capability and map stable ID. Expect all consumers/CI updated, historical ledger remains readable. Negative: do not change old evidence paths in Git. Evidence: name inventory and tests.
- **R8F09-AC05 — Beginner walkthrough.** reviewer not original author traces scoped generation error; locate validation, lock check, candidate and commit. Expect can explain units and failure without undocumented knowledge. Negative: fix hidden state/overabstracted code. Evidence: review notes in ledger evidence.
- **R8F09-AC06 — External compatibility.** legacy .mgproj/MGL/CLI/MCP identifier; load and execute unchanged public contract. Expect stable behavior or explicit version migration. Negative: no unannounced breaking rename. Evidence: compatibility fixture.

##### F10 acceptance references

- **R8F10-AC01 — Simple IDs.** MG-999, MG-1000 and E02 plus invalid prefix/sign/Unicode digit; parse explicit ASCII grammar where contract requires. Expect correct stable IDs and clear errors. Negative: no regex overmatch. Evidence: hand expected table.
- **R8F10-AC02 — Long redaction.** synthetic 1 MB+ text with planted fake credential at beginning/middle/end; run bounded redaction and measure on MSVC. Expect no secret survives and time/memory bounded by approved limit. Negative: limit refusal with safe placeholder not raw output. Evidence: sanitized timing and leakage checks.
- **R8F10-AC03 — Unicode.** paths and mixed Unicode, escaped JSON key/value, confusable separators; run existing and candidate privacy cases. Expect preserve intended safe output and redact sensitive variants. Negative: ambiguous form safely withheld. Evidence: independent expected fixtures.
- **R8F10-AC04 — Malformed registration.** typed manifest with bad ID/duplicate/missing fields; load. Expect field-level refusal before execution. Negative: no fallback parse of old Markdown or partial registry. Evidence: negative test.
- **R8F10-AC05 — Boundary scanner.** tokens at start/end/adjacent punctuation and repeated delimiters; validate complete token not substring. Expect accepted cases match intended grammar. Negative: adversarial repeated input no pathological backtracking. Evidence: profile and golden cases.
- **R8F10-AC06 — Retained regex.** pattern genuinely simpler with length-bound input; review example, complexity and negative tests. Expect justified bounded pattern accepted. Negative: unbounded unreviewed pattern flagged. Evidence: regex inventory disposition.

##### F11 acceptance references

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

##### F13 acceptance references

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

##### F14 acceptance references

- **R8F14-AC01 — Lock outside.** synthetic four-track 16-bar project, selected lead bars 5–8, melody/chord locks; generate candidate and accept. Expect events outside scope and all locks exact, changes only allowed region. Negative: planted one-tick outside change rejected. Evidence: independent event diff.
- **R8F14-AC02 — Crossing note.** note begins before selection and ends within/after; regen region under defined policy. Expect protected span retained or explicit refused, no silent truncation. Negative: overlap pairing independent. Evidence: golden boundary events.
- **R8F14-AC03 — Stale revision.** create proposal at revision A then user edits project B; attempt accept A. Expect reject stale proposal with rebase/regenerate path, B intact. Negative: no silent overwrite. Evidence: workspace hashes.
- **R8F14-AC04 — Reject and undo.** Accepted workspace at revision A with protected events and at least two valid unaccepted candidate proposals based on A; Audition multiple proposals, reject all and independently verify the accepted state; then generate or reopen a valid candidate, explicitly accept it and undo the revision. Expect Audition and rejection do not modify the accepted revision; undo restores exact prior canonical events and project state under the declared revision policy. Negative: Cancel or simulated crash during preview/save must not create an accepted partial edit; stale candidate or outside-scope mutation is rejected. Evidence: Before/after and restored revision lineage, canonical event hashes, actual fault/recovery status and independent diff.
- **R8F14-AC05 — Determinism.** repeat same seed/scope/base revision/version; compare proposals. Expect same candidate contract deterministic, unrelated locked role unaffected. Negative: different seed not guaranteed better. Evidence: hashes and diversity diagnostic.
- **R8F14-AC06 — Imported idea.** owned synthetic MIDI imported with hook and explicit lock; generate bass/drums in scope. Expect original hook unchanged, new tracks align and playable. Negative: unlicensed/private input not exported to study. Evidence: actual MIDI and provenance.

##### F15 acceptance references

- **R8F15-AC01 — Harmonic join.** region before dominant-to-tonic cadence with neighboring locked chords; basic vs context-aware regen on same brief/seed. Expect both preserve locks, context diagnostic assesses prepared/resolved transition. Negative: no assumption context wins. Evidence: paired MIDI, hand expected boundary.
- **R8F15-AC02 — Rhythm join.** region enters after syncopated pickup and leads to fixed accent; regenerate within scope. Expect measure onset/accent relationship and boundary timing, listen paired. Negative: intentional contrast allowed. Evidence: paired event records.
- **R8F15-AC03 — Motif continuity.** fixed hook before/after region; context supplies motif identity/rhythm. Expect candidate variation preserves chosen relation while changing authorized notes. Negative: do not claim match solely by metadata. Evidence: independent motif check.
- **R8F15-AC04 — Empty context.** selection at song start/end or no neighbor; generate with declared fallback. Expect no out-of-range read or fabricated motif, result marked context unavailable. Negative: same hard lock policy. Evidence: negative cases.
- **R8F15-AC05 — Constraint conflict.** locked adjacent harmony incompatible with requested hard register/motif; attempt context-aware candidate. Expect refusal/limited feasible alternative without rewriting locks. Negative: no silent relaxation. Evidence: typed error and workspace hash.
- **R8F15-AC06 — Fair comparison.** same brief/seed/allowed region/instrument rendering and resources across basic/context arms; run paired local development experiment. Expect all outcomes incl failures recorded, metrics defined before inspection. Negative: no selection of best seeds or claim of population preference. Evidence: manifest and anonymous listening pair.

##### F16 acceptance references

- **R8F16-AC01 — Literal hook.** Four-bar fixed hook with interval/rhythm pattern; Create transposed answer in unlocked phrase. Expect Original exact; answer interval relationship, duration and range as specified. Negative: Out-of-range transpose explicitly refused or permitted alternative. Evidence: Hand note pairs and MIDI.
- **R8F16-AC02 — Rhythmic variation.** Fixed contour and known tick grid; Vary rhythm in selected phrase. Expect Duration sum and permitted rhythm relations, protected material exact. Negative: Overrun or negative duration detected. Evidence: Worked tick table.
- **R8F16-AC03 — Phrase ending.** Repeated motif with requested alternate final two beats; Generate variation. Expect First portion retained and landing condition evaluated from notes. Negative: Wrong cadence planted; intentional ambiguity advisory. Evidence: Paired boundary diagnostics.
- **R8F16-AC04 — Imported motif.** Synthetic owned MIDI with multiple voices; Select one phrase and generate accompaniment. Expect Selected hook exact, new roles aligned. Negative: Ambiguous selection clarified, private input not disclosed. Evidence: Project and MIDI diff.
- **R8F16-AC05 — Constraint conflict.** Shared execution with R8F15-AC05; retain distinct assertion: Typed refusal without truncation or unlock; negative: Cancel leaves workspace intact. Evidence: Revision hash.
- **R8F16-AC06 — Audition.** Manual/human task where applicable. Same source, repetition vs variation with fixed render; Blind owner/volunteer comparison. Expect Ties/neither recorded; scope limited to actual listeners. Negative: No promotion from motif metric alone. Evidence: Anonymous pairs and ratings.

##### F17 acceptance references

- **R8F17-AC01 — Eight-bar source.** Locked hook and 64-bar requested arrangement; Generate intro/build/chorus/break/final. Expect Exact total bars, protected material and role presence; structure actual. Negative: Repeat-only or truncated version diagnosed. Evidence: Full MIDI and timeline.
- **R8F17-AC02 — Odd meter.** 3/4 or 7/8 source with compatible form; Extend sections. Expect Correct tick boundaries and pickup policy. Negative: Unsupported meter conversion refused. Evidence: Independent tick map.
- **R8F17-AC03 — Role dropout.** Drums intentionally absent in breakdown; Generate actual arrangement. Expect Silence and re-entry exactly where intended. Negative: Missing required drums elsewhere flagged. Evidence: Per-section role list.
- **R8F17-AC04 — Transition.** Fixed adjacent harmony and contrasting sections; Add fill/pickup locally. Expect Timing and lock invariants; deliberate contrast allowed. Negative: Plant outside-scope note. Evidence: Event diff and audition.
- **R8F17-AC05 — Long form.** Representative 3–5 minute piece; Generate/export and cancel separate attempt. Expect Finite resource use, complete notes, deterministic version. Negative: No accepted partial on timeout. Evidence: MIDI and timings.
- **R8F17-AC06 — Baseline.** Repeat-only, existing and proposed arrangement same brief; Compare structure and audition. Expect All attempts and uncertainty; no assumption candidate wins. Negative: No best-seed selection. Evidence: Paired full pieces.

##### F18 acceptance references

- **R8F18-AC01 — Swing.** Known PPQ with eighth-note pairs and specified swing; Apply deterministic offset. Expect Expected offsets and downbeats, no negative ticks. Negative: Wrong beat conversion fails. Evidence: Hand tick table.
- **R8F18-AC02 — Accent relationship.** Kick and bass shared accents plus complementary offbeats; Generate variations. Expect Actual intended relationship; not identical rhythms by default. Negative: Displaced accent diagnosed. Evidence: Paired MIDI.
- **R8F18-AC03 — Dynamics.** Phrase with locked lead and editable accompaniment; Apply velocity curve. Expect Valid velocities and meaningful contour; lead exact. Negative: Zero note-on velocity misuse detected. Evidence: Event diff.
- **R8F18-AC04 — Articulation.** Repeated pitch with staccato/legato request; Transform durations. Expect Positive duration and documented overlap policy. Negative: Hanging note or boundary drift fails. Evidence: Oracle result.
- **R8F18-AC05 — Energy/space.** Same region/seed, two explicit controls; Generate alternatives. Expect Observable role-specific density/dynamics differences. Negative: No silent tempo or protected edit. Evidence: Diff and audition.
- **R8F18-AC06 — Odd grouping.** 7/8 2+2+3 accents; Apply groove. Expect Grouping and loop duration correct. Negative: No implicit 4/4 conversion. Evidence: Rhythm fixture.

##### F19 acceptance references

- **R8F19-AC01 — Stable ID.** Legacy project referencing experimental strategy; Load after curation. Expect Same compatible ID or explicit migration. Negative: Unknown ID refused; no hidden replacement. Evidence: Compatibility fixture.
- **R8F19-AC02 — Role specificity.** Minimal techno bass and melodic task; Evaluate intended roles. Expect Promotion scoped to use case. Negative: No universal score. Evidence: Evidence table.
- **R8F19-AC03 — Recipe.** Existing engines with role/range/tempo constraints; Validate and generate. Expect Actual compatible roles and form. Negative: Invalid pairing refused. Evidence: Manifest/MIDI.
- **R8F19-AC04 — Evidence grade.** Technical-only passed candidate; Review label. Expect No claim of listening validation. Negative: Stale evidence prevents unsupported promotion. Evidence: Decision record.
- **R8F19-AC05 — Retirement.** Suspected duplicate with external caller; Audit and compare. Expect Retain until safe migration approved. Negative: No deletion to meet count. Evidence: Caller and regression map.
- **R8F19-AC06 — Version change.** Modified rhythmic recipe; Compare paired old/new output. Expect Intentional version difference and limitations. Negative: Weak evidence demotes candidate. Evidence: MIDI and review.

##### F20 acceptance references

- **R8F20-AC01 — First offline song.** Manual/human task where applicable. Clean install no key or network; Compose and audition short sketch. Expect Actual playable MIDI, no network. Negative: Transport spy detects call. Evidence: Task log.
- **R8F20-AC02 — Diversity.** Multiple seeds/variants of same brief; Compare canonical events. Expect Duplicates collapsed or marked. Negative: Metadata-only differences not counted. Evidence: Event report.
- **R8F20-AC03 — Aligned audition.** Manual/human task where applicable. Two variants at same selected bar; Switch and stop preview. Expect Common origin and no stuck note. Negative: Cancel clears preview. Evidence: Transport test.
- **R8F20-AC04 — Reject all.** Shared execution with R8F14-AC04; retain distinct assertion: Accepted song exact; negative: Crash during preview recovers. Evidence: Hashes.
- **R8F20-AC05 — AI refusal.** Unavailable provider or denied consent; Explicit offline choice. Expect Reason shown, no silent provider retry. Negative: Mock verifies zero transport. Evidence: UI state.
- **R8F20-AC06 — Latency.** Same host representative sketch; Time generation/render/preview separately. Expect Actual timings and responsiveness. Negative: No duplicate/corrupt result for speed. Evidence: MIDI and samples.

##### F22 acceptance references

- **R8F22-AC01 — Whole song.** Manual/human task where applicable. Named SMF1 with tempo changes; Import, play, export/reimport. Expect Required events and timing preserved within stated host policy. Negative: Unverified host not run. Evidence: Operator checklist/files.
- **R8F22-AC02 — Aligned tracks.** Manual/human task where applicable. Shared execution with R8F12-AC01; retain distinct assertion: Alignment correct; workaround explicit; negative: Shifted track detected. Evidence: Tick map.
- **R8F22-AC03 — Tempo/meter.** Manual/human task where applicable. Odd meter and tempo change; Import using documented method. Expect Actual map behavior recorded. Negative: Unsupported marker explicit. Evidence: Host version.
- **R8F22-AC04 — Edit.** Manual/human task where applicable. One intentional host note edit; Export and compare. Expect Only expected edit/normalization. Negative: Unexplained loss blocks support. Evidence: Roundtrip.
- **R8F22-AC05 — File handoff (historical drag case).** Custom drag deferred OD-R8-12. Test standard export/open folder; optional approved Open in REAPER must preserve active project, bounded new-project import, explicit fallback. No pass claimed for deferred drag.
- **R8F22-AC06 — Support claims.** Passed, failed and unavailable host entries; Review guide. Expect Only tested support claimed. Negative: Unverified marketing wording rejected. Evidence: Review.

##### F23 acceptance references

- **R8F23-AC01 — First task.** Manual/human task where applicable. No account/project; Offline compose→audition→export. Expect Actual time/completion and friction. Negative: No simulated participant. Evidence: MIDI and log.
- **R8F23-AC02 — Develop idea.** Manual/human task where applicable. Owned synthetic hook; Import, lock, accompany, accept, undo. Expect Hook exact and clear scope. Negative: Stale revision handled. Evidence: Task evidence.
- **R8F23-AC03 — Keyboard.** Manual/human task where applicable. Core tasks keyboard only; Check focus and accessible names. Expect All mandatory controls reachable. Negative: Focus loss tested. Evidence: Manual/automated.
- **R8F23-AC04 — Layout.** Manual/human task where applicable. Small window and platform fonts; Switch modes/panels. Expect No critical inaccessible control. Negative: Assistive tech unverified if absent. Evidence: Layout.
- **R8F23-AC05 — Recovery.** Invalid brief or export failure; Recover. Expect Cause/action clear, project intact. Negative: No hidden resend. Evidence: Fault test.
- **R8F23-AC06 — Plain controls.** Manual/human task where applicable. Approved more-space control; Compare selected actual notes. Expect Understandable effect and no lock change. Negative: Ambiguity disclosed. Evidence: Pair and feedback.

##### F24 acceptance references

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

##### F27 acceptance references

- **R8F26-AC01 — Known leaf change.** Compare current path-to-label selection against actual full suite for planted leaf and relevant mutant. Record selected/executed names; unknown coverage triggers full.
- **R8F26-AC02 — Unknown resource.** Shared execution with R8F03-AC03; unknown dependency must run full relevant gate or refuse, no empty green.
- **R8F26-AC03 — Rename/delete.** Shared execution with R8F03-AC04; re-evaluate mapping from actual changes, conservative full fallback, no stale selection cache.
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

##### F31 acceptance references

- **R8F31-AC01 — Family coverage.** All 42 current registered IDs; Map to native family or disposition. Expect Each ID has purpose, successor and approval. Negative: Missing entry blocks retirement. Evidence: Crosswalk.
- **R8F31-AC02 — Step loops.** E06/E17/E29 representative synthetic failure; Execute native driver. Expect Steps and failed iteration retained. Negative: No skipped attempt. Evidence: Attempt record.
- **R8F31-AC03 — Call provenance.** E17/E43 recorded config/program mismatch; Analyze. Expect Refuse mismatch, mutation caught. Negative: Wrong config not accepted. Evidence: Independent case.
- **R8F31-AC04 — Pair fields.** E42 missing or mismatched pair IDs; Validate. Expect Named refusal with exact field. Negative: No silently unpaired inference. Evidence: Negative.
- **R8F31-AC05 — By construction.** E31 B=C fixture; Apply reviewed estimand. Expect Ordinary row vs not_estimable per approved rule. Negative: No retrospective result edit. Evidence: Research decision.
- **R8F31-AC06 — Recovery.** E08 synthetic kill during run; Restart. Expect Actual child/attempt state and no duplicate send. Negative: No partial accepted result. Evidence: Process evidence.

##### F33 acceptance references

- **R8F33-AC01 — Independence.** Planted product include or link; Configure/build guard. Expect Reject, separate authorship documented. Negative: No portable_math.h. Evidence: Negative build.
- **R8F33-AC02 — Paired exact.** Small hand-worked paired sample with ties/zero; Compute Wilcoxon/sign and estimates. Expect Exact expected discrete decision and values. Negative: Plant wrong tie handling. Evidence: Goldens.
- **R8F33-AC03 — Proportions.** Zero/all successes and small contingency tables; Compute intervals/exact tests. Expect Independently expected boundaries. Negative: Invalid n/count refused. Evidence: Goldens.
- **R8F33-AC04 — Adjustments.** Unsorted p-values with ties; Holm/BH. Expect Correct monotonic adjusted values and order. Negative: Planted step error. Evidence: Independent table.
- **R8F33-AC05 — Bootstrap.** Fixed resample indices and separately seeded runs; Compare exact quantiles then Monte Carlo. Expect Index check exact per C42, independent tolerance predeclared. Negative: Off-by-one mutant caught even if Monte Carlo agrees. Evidence: Both checks.
- **R8F33-AC06 — Parity.** All MG-721, D/S/P and runtime pin cases; Compare product, old reference, oracle. Expect Declared exact/4 ULP or relative 1e-12 where applicable and decisions exact. Negative: No broadened tolerance. Evidence: Runtime/fixture logs.

##### F34 acceptance references

- **R8F34-AC01 — Key finder.** Hand tonal and ambiguous note sets; Compute independent estimate. Expect Expected result/confidence or ambiguity. Negative: Metadata trap and modal ambiguity. Evidence: Golden.
- **R8F34-AC02 — Voice leading.** Two hand voices moving parallel vs oblique; Classify actual intervals. Expect Expected parallels/hidden/crossing. Negative: Plant wrong interval. Evidence: Note fixture.
- **R8F34-AC03 — Spacing.** Chord roles crossing with wide intervals; Evaluate specified definitions. Expect Correct scoped flag. Negative: Intentional style not blanket error. Evidence: Expected.
- **R8F34-AC04 — Cadence.** Dominant-tonic and deceptive examples; Classify. Expect Versioned class per definition. Negative: Unsupported ambiguous case not invented. Evidence: Golden.
- **R8F34-AC05 — Parity.** Existing committed theory manifests; Compare native and independent Python reference. Expect Expected parity and mutation groups. Negative: No source contamination. Evidence: Logs.
- **R8F34-AC06 — Consumers.** E51/E52 synthetic replay; Call separate executable. Expect Actual output consumed, failure propagated. Negative: Product link denied. Evidence: Boundary test.

##### F35 acceptance references

- **R8F35-AC01 — Census.** Actual tracked and installed scripts/callers; Classify. Expect Every active script native/approved exception or blocked. Negative: Unknown not silently ignored. Evidence: Inventory.
- **R8F35-AC02 — Residual test.** Old test still imported by harness; Port and compare assertions. Expect Caller native and expected independently retained. Negative: No deletion while imported. Evidence: Map.
- **R8F35-AC03 — Paper v1.** Authorized old input and native stats; Compare required active calculation. Expect Differences findings, historical results untouched. Negative: No retrospective rewrite. Evidence: Report.
- **R8F35-AC04 — No-Python.** Shared execution with R8F42-AC02; retain distinct assertion: Works without invoking Python; negative: Planted active .py fails policy. Evidence: Trace.
- **R8F35-AC05 — Exceptions.** Spec Kit config and host-required Ableton script; Verify isolated usage. Expect Allowed only narrow scope. Negative: Stale/new unapproved exemption fails. Evidence: Policy.
- **R8F35-AC06 — Retirement.** Old source deletion candidate; Research/QA review parity and mutations. Expect References reachable, assertions retained. Negative: Unresolved mismatch blocks. Evidence: Signoff.

##### F36 acceptance references

- **R8F36-AC01 — Citation.** Structured source record with valid/missing ref; Check offline. Expect Clear source-specific issue. Negative: No network. Evidence: Report.
- **R8F36-AC02 — Table.** Small hand dataset with null/failure; Render result table. Expect Deterministic values and denominators. Negative: No excluded failure hidden. Evidence: Golden.
- **R8F36-AC03 — Claim mapping.** Claim with evidence and limitation; Check reference. Expect Actual link/version, no unsupported certainty. Negative: Missing source flagged. Evidence: Map.
- **R8F36-AC04 — Active use.** Candidate one-off script; Trace caller and purpose. Expect Port if active, retire if not. Negative: No quota conversion. Evidence: Disposition.
- **R8F36-AC05 — Privacy.** Private result locator and public view; Generate safe summary. Expect No private locator/content exposed improperly. Negative: Planted secret blocked. Evidence: Test.
- **R8F36-AC06 — Stats.** Historical fixture vs native stats; Compare/disclose. Expect No altered historical result. Negative: Method mismatch flagged. Evidence: Review.

##### F38 acceptance references (deferred, not allocated in Round 8)

- **R8F38-AC01 — Offline.** Default command with network disabled; Run. Expect Zero transport. Negative: Planted request detected. Evidence: Spy.
- **R8F38-AC02 — Allowlist.** Approved and blocked host/redirect; Request mock. Expect Only allowed exact host; blocked refused. Negative: No credential leak. Evidence: Transport fixture.
- **R8F38-AC03 — Cap.** Response/cost/request limit fixture; Preflight. Expect Refuse excess before dispatch. Negative: No silent retry. Evidence: Ledger.
- **R8F38-AC04 — Bounds.** Huge/malformed response; Parse. Expect Bounded error. Negative: No unbounded memory. Evidence: Stress.
- **R8F38-AC05 — Secret.** Synthetic bearer key; Log error. Expect Redacted, no URI key. Negative: Planted leak caught. Evidence: Security.
- **R8F38-AC06 — Isolation.** Core build without optional network; Configure/test. Expect Offline unaffected. Negative: No mandatory dependency. Evidence: Build trace.

##### F39 acceptance references

- **R8F39-AC01 — Dry-run.** Synthetic fullsong with transport spy; Run no-send mode. Expect Zero transport attempts and worst-case preflight. Negative: Planted send fails. Evidence: Spy.
- **R8F39-AC02 — Budget.** Remaining cap smaller than worst-case request; Preflight. Expect Refuse before send. Negative: No cap overflow on concurrent reservations. Evidence: Ledger.
- **R8F39-AC03 — Uncertain.** Timeout after possible dispatch; Recover. Expect Uncertain charge and no automatic resend. Negative: Explicit human approval required. Evidence: Mock journal.
- **R8F39-AC04 — Consent.** Cloud denied/local selected; Generate. Expect No cloud fallback; clear reason. Negative: Provider swap refused. Evidence: Trace.
- **R8F39-AC05 — Truncation.** Album-bible max_tokens fixture; Handle. Expect Explicit truncation/failure, cost/repair tracked. Negative: No accepted incomplete plan. Evidence: Mock result.
- **R8F39-AC06 — Leak.** Synthetic token/path in errors; Redact. Expect No secret in log/manifest. Negative: Adversarial long input bounded. Evidence: Security.

##### F40 acceptance references

- **R8F40-AC01 — Crash save.** Kill during workspace write; Restart. Expect Last accepted revision intact/recoverable. Negative: No partial committed state. Evidence: Hash.
- **R8F40-AC02 — Concurrency.** Two proposals same revision; Accept concurrently. Expect One succeeds, stale refused, no data race. Negative: No lost user edit. Evidence: Thread test.
- **R8F40-AC03 — Disk full.** Artifact write fails; Recover. Expect Clear error and old file intact. Negative: No success record. Evidence: Fault.
- **R8F40-AC04 — Path.** Symlink/traversal and Unicode names; Import/export. Expect Allowed root respected. Negative: No parent scan. Evidence: Negative.
- **R8F40-AC05 — Sanitizers.** Representative parser/generator/workspace stress; Run supported sanitizer jobs. Expect Actual reports no critical unresolved issues. Negative: Unavailable explicitly noted. Evidence: CI logs.
- **R8F40-AC06 — Platform.** Exact candidate on declared toolchains; Compare required behavior. Expect Correct platform differences and runtime info. Negative: No cross-host exact claim beyond contract. Evidence: Build/DAW matrix.

##### F41 acceptance references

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

##### F43 acceptance references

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

##### F46 acceptance references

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

New explicit acceptance (not new allocated tests): F14 verify accepted workspace unchanged on second-track failure under existing copy-on-success caller, retained same-channel/pitch collision and end-boundary note, exact accepted revision; KIT data-only definition no rebuild, novel native operation seam, separate request/campaign deadline, independent authorization denial, local-only mode and bounded comparison; F27 no unrelated compile/link after data-only edit and actual critical-path/kit productivity measurement. F39 owner-only cap config change cannot be authorized by study file. F46 release corpus version drift and unavailable human feedback explicitly reported.


### 7. Development corpus and musical research cases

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

#### 7.0 Initial nine-brief development panel

Start with pop end-to-end §3.3; only after owner disposition expand to remaining four actual MIDI-for-Ableton genre briefs (lo-fi, R&B, rock, trap; actual approved outputs distinct from synthetic DEV table), DEV-07, DEV-20, DEV-23 and DEV-24. See §3.3/§5.1.1 for recipes and first three experiments. Select suitable cases within panel, expand toward 29 only for real gaps. No fixed run count or requirement to execute all eight scenarios for each. Actual RC1 outputs still unverified by ChatGPT. Free pilot before prospective primary selection; no old holdout. Preserve original IDs and unique scenarios for later use.

#### 7.1 Shared eight-scenario template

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

#### 7.2 Musical research backlog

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

#### 7.3 Prospective $400 study — owner-preferred design, not spend authorization

Primary focus B vs C native, optional D planner; A technical control. Audit existing regen, correct verified overlap defect and verify shared existing transaction safety in both arms first. B = plausible existing basic lock-and-replace (time/key/chords), C = same generator and exact locks/scope plus declared adjacent notes, motif and other roles' onsets. Fair resource policy and actual version/seed semantics, no deliberately weakened baseline or extra target data. A unrestricted whole-song only technical control, not fair preference competitor if violates task. D optional AI contextual planner under same protections, feasible only after actual cost and precision analysis. Local Qwen outside monetary cap, compute recorded. Native arms generally inexpensive but measure time/compute. No commitment to spend full $400 or buy software. Owner-approved design direction does not register a protocol.

**A5 endpoint selection before registration:** execute free native B/C pilot on development-only nine-brief panel, extend by justified needs, with verified common safety, predeclared edit-success criteria, actual MIDI and independent checks. Estimate brief-level discordance and uncertainty; if both nearly always succeed (Claude proposes under ~10% discordance, not a hard statistical guarantee), binary success is likely uninformative. Nine briefs are too few for precise threshold selection; examine interval/sensitivity and qualitative failure pattern, do not tune on new withheld evaluation data. Keep exact locks and file validity as hard engineering gates regardless. Choose primary *before* prospective protocol and fresh evaluation with independent methods and owner review: (1) paired requested-edit success if meaningful discordance; (2) independently defined task-specific boundary requirement/continuity measure if valid, sensitive and interpretable; (3) blinded actual keep/edit or continuity preference only if real consenting owner/volunteer sampling can support a bounded estimand. With owner n=1, primary can be that owner's paired judgments over sampled briefs, not population musical preference; do not silently substitute technical metric for human preference or vice versa. Prefer nontrivial independently measurable technical continuity if human sample insufficient; if no informative endpoint, redesign/narrow to exploratory rather than spend $400.

Prespecify effect/interval, paired unit (brief), aggregation of nested seeds, failure/refusal/invalid treatment, ties/neither and missingness. Paired binary difference/discordant counts and exact McNemar when justified; ordinal/continuous paired analysis or clustered interval suited to assumptions, no generic Wilcoxon as mean test. Algorithmic edit distance distinct from observed producer effort. All assigned attempts retained, valid-only diagnostic explicitly conditional. Small prespecified secondary family with Holm if justified, no inherited 17-primary quota. Null/negative results valid. Around 30 briefs illustrative, not a fixed N. No endpoint changes after prospective outcomes except clearly exploratory amendment.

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

### 8. Single release qualification checklist and documentation

F41 preliminary qualification tests actual producer workflows before any optional Open in REAPER; drag/F38 deferred; final engineering stabilization after all approved product/security/tooling changes, then F43 editorial work, then final integration readiness. This is the sole release checklist; contract ACs reference it. Distinguish technical pass, actual human observation, not run/unavailable, and blocker. No stale logs, skip, targeted or retry-only pass as complete exact gate. Required extended checks and real host/listening not silently excluded because not in daily default gate.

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
| Native/kit | Docs absent/Python unavailable disposable native configure/build/test/gate/mock/replay, typed data-only experiment, zero-send, actual recovery/attempt/hash/independent results; only two narrow Python exceptions, plus isolated required REAPER Lua host script. |
| Independent science | R1–R7 author/link isolation, required MG-721/theory parity, C42 exact/tolerance and bootstrap checks, intentional redesign/retirement evidence. |
| Tests/build | Exact required Qt/core/available platform full gate, critical assertion/mutation/coverage mapping, actual scope and negative cases, no critical loss. |
| Speed/readability | F27 measured comparable before/after including kit productivity; independent walkthrough, regex disposition, disclose target misses, owner review tradeoff. |
| Security/reliability | Transport consent/cap/uncertain, redaction, bounded parsing/path, atomicity/concurrency, actual supported sanitizer and dependency/rights review. Critical unresolved defect blocks affected release. |
| Documentation | After stabilization F43 <=39 union, actual link/command/task checks, no native dependency, legal/internal privacy. Requalify after new source changes. |
| Integration | Latest main reconciled, exact final candidate/diff/evidence and independent PM/research/QA signoffs, owner explicit merge/release decision. No main push from review. |

#### 8.1 Final editorial library

Plain Markdown; practical ~12–14 total (8–12 main topics), fewer if useful; hard maximum 39. Count conservative union of all tracked files under docs/ and active documentation anywhere, including root README/CLAUDE/contribution/constitution/legal notices, assertion outline, manuscript and ordinary test prose/spec records on merge candidate. Actual .specify/.claude tool config/skills/templates only approved exceptions; no symlink/zip/generated/hidden prose loopholes. Machine resources outside docs, not disguised guides. No active specs/ on main, ordinary Git history for old prose, existing authorized output refs only. No new archive, renderer, HTML/PDF project. Exact count/list, unknown classification fails, planted 40th file and moved prose negative. Optional links/anchors/count and historical citation checks separate from native execution. Final cleanup is last engineering phase, not before code decoupling. No requirement to keep this large temporary plan in final library; absorb operative policy and useful examples, then prune with approved history.

Content: first-song README; user guide by Compose/Listen/Explore/Shape/Export, offline/AI consent and real DAW instructions/troubleshooting; composer/recipe/theory guide; actual MGL/CLI/MCP/format reference; architecture/engineering/build/test/kit handbook; canonical governance and role instructions; assertion outline and paper(s) within cap; rights/license notices. Earlier eleven volumes are topics only, not files. Verify actual commands and examples on qualified candidate, not generated guesses. RC1 internal permanently; later paper may cite design rationale only. Preserve internal material only under authorized access; do not expose via public documentation. No automatic publication.

### 9. Historical traceability and dispositions

Prior full documents remain in ordinary Git; no separate archive or new active spec copies. The following crosswalk is retained for original 258 planning obligations, not another backlog. Earlier R8F references in this table use **legacy IDs**; resolve every reference using §6.1 aliases (including slash-separated numbers/ranges), then current contract. W02 reported pass, not rerun. Hybrid migration and final Markdown policy override older port-all/path/renderer or archive language. Every retirement requires actual consumer/provenance/coverage disposition; retain every still-applicable assertion/mutation group and give research-approved reasons for groups whose entire obsolete subject is retired. The legacy inventory is not an instruction to port unused methods or recreate deleted checks; a crosswalk is not a pass. Full historical AC wording is at 30d0e0b96146; §6.2 retains all 270 IDs and unique assertions. Shared execution does not erase original fixture variants, procedures or distinct observations: use the pinned original case to recover any necessary variant when designing the actual Spec Kit test.
#### 9.1 Original 35 approvals — disposition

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
| 26B | Separate opt-in C++ research network utility with caps and allowlists | R8F38 (deferred OD-R8-13) |
| 27B | Archive completed one-off studies with original paths, commits and hashes; migrate only active tools | R8F35/36/37; no new archive |
| 28B | Engineering implements; research independently verifies and authorizes eligible retirement | R8F31–35/42 |
| 29B | Paper v1 active stats onto studio stats; parity and disclosure of historical discrepancies | R8F35/36 |
| 30B | Audit sanitizers, ownership, concurrency, privacy, credentials, crash recovery and dependencies | R8F10/39/40 |
| 31B | Formal documentation migration final implementation phase after architecture and tests stabilize | R8F43–44; final phase |
| 32B | Frozen paths/bytes preserved; eligible history archived; active documentation in approved eleven volumes | R8F43/44; Markdown and free paths after X06 |
| 33B | Generate catalogs, API, traceability, test summaries and requirements from authoritative structured sources | R8F07/36/43; optional generated output only |
| 34B | Canonical engineering handbook, active steering register and role operating contracts | R8F01/43 |
| 35B | Merge main only after protected evidence window, full verification, independent review and approved integration | R8F45 |

#### 9.2 Original expanded 61 A–G packages — consolidation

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

#### 9.3 Native migration inventory R8-01–55 — preserved technical scope, revised dispositions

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
| R8-30 | Optional network client, explicit opt-in allowlist/caps/security/mocks | R8F38 (deferred OD-R8-13) |
| R8-31 | OpenAlex active query only, bounded authorized transport | R8F38 (deferred OD-R8-13) |
| R8-32 | Downloads/citation health only if active and lawful, no archive project | R8F38 (deferred OD-R8-13) |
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

#### 9.4 Current 17 post-experiments sweep items — actual disposition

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

#### 9.5 Original 60 documentation modernization rows — simplified plain Markdown disposition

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

#### 9.6 Cleanup crosswalk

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

#### 9.7 Musician-first U01–U30 and successor planning contracts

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

#### 9.8 Other active-plan IDs and post-study obligations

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


### 10. Review and execution handoff

#### 10.1 PM decision and review boundary

A1–A6 and OD-R8-10..15 are integrated. Independent review accepts Claude's minor corrections with the explicit rhythm-guide distinction, shared fixture audit and advisory hook checks above. 33 handles, F38 deferred. Scope approved; isolated start under OD-R8-16 and §12, with X06-specific dependencies retained; do not grow it with repeated review amendments. Subsequent implementation details and findings belong in allocated Spec Kit feature records and existing ledger. Keep historical crosswalk until features are allocated and provenance accepted.

| Risk | Mitigation and review question |
|---|---|
| History loss | Reachability and actual artifact/build access before deletion; missing provenance blocks affected retirement, disclose irreproducible runtime. |
| Refactor-first delays music | Early F06 actual baseline, kit foundation after seams, paired musical changes later; do not postpone all research to end. |
| Kit becomes framework | Two layers, small operations and strict typed data, existing manifests/CLI, no DSL/GUI/service; measure new definition vs novel mechanism effort. |
| Build speed promise unsupported | Exact target/test critical path, Qt/core and token/cache effects, mapped assertions; no claim until measurement. |
| Circular gates | Staged F27/F35, F39/F46, F19/46, F41/43; optional Open in REAPER before final stabilization only if approved. |
| Oracle coupling | Independent authors/targets/algorithms/constants and goldens/parity/mutation before retirement. |
| Technical primary trivial or underpowered | Both B/C same locks, actual requested edit success, prespecified fair comparator and precision, narrow claims. |
| Owner feedback overburden | One manageable blind session per release candidate, no full corpus per commit, unavailable explicitly noted. |
| Cost/authority drift | Separate execution policy, exact budget reservations, no real calls before owner activation, no self-authorizing definitions. |
| Scope creep | Each actual feature cites approved contract and acceptance ID, actual gap/user value, small Spec Kit and clear non-goals; hundreds allowed only if justified. |

#### 10.2 PM handoff

Use the single copy-ready PM one-shot and startup checklist at the end of this plan (§12.4). It supersedes the earlier handoff prompt, not the approved feature contracts or owner decisions.

#### 10.3 Approved implementation handoff (isolated start after recorded freeze)

After the recorded MG-769 freeze PM may plan/specify/census and implement within OD-R8-16, subject to §12 startup and resource isolation. Reload live refs, ledger, role rules, this plan and real Spec Kit workflow; preserve X06-dependent actions. No additional blanket approval needed for agreed scope; individual required dispositions, behavior changes outside scope and main merge still separately controlled. Reconcile main only in isolated branch, allocate actual cohesive MG features with predecessor, scope, expected/negative independent cases, reviewer, parity or intentional behavior change, evidence and rollback. Full Spec Kit branch workflow and reachable historical citations before cleanup; no main push. Perform speed-first focused census/baseline, approved early F27 triage/replacements and target split, then full census/refactor seams and coherent subsystem slices with kit foundation, musical slices with actual MIDI, test/build/hybrid migration and independent oracles, full kit and security. Every feature handback preserves exact SHA, spec citation, actual commands/results/attempts/artifacts, reviewer, scope/limitations, blockers and rollback on the isolated branch; only the lead records accepted passes on main after the authorized integration and successful exact-merge gate. No pass from proposed text. Respect tokens, no holdout or paid calls. Preliminary pop-first product qualification, then wider initial panel; optional safe Open in REAPER only if approved, final engineering stabilization, final Markdown F43, final integration review and separate owner merge decision. Subsequent prospective study only with qualified release and separate protocol/cost authorization; continuous dev evaluation remains reusable, not perpetual freeze.

### 12. Execution mechanics for the parallel start (independent final review, 2026-12-09)

**Verdict: BLOCKED for bound feature execution; plan-only handoff after these corrections.** Review of 496972e56d86 against main 3190b5597 and research readiness 2e9ecebb5387. OD-R8-14/15/16 scope is closed. Q-R8 recommendations below are not owner decisions. No new MG IDs, implementation, paid calls, holdout or main merge in this review.

#### 12.1 Startup prerequisites and ledger mechanics

1. **Bootstrap is a tooling migration, not a docs-only append.** `mg_ledger extend --round 8` is unsupported: main's `tools/ledger/commands.cpp:692+` roundCfg recognizes only 4/5/6; `round.cpp` bootstrap is Round 6-specific. Round 7 plan §4 used the `round7pre1206` Round 6 amendment, NOT extend 7; it reserves MG-994..999 and requires four-digit support in both tools. Do not consume those IDs or invent a new round block. Lead needs an explicit owner-authorized, isolated pre-feature tooling chore (no circular bind prerequisite) to support variable-width IDs (retain existing zero-padding), cumulative declarations, append manifests, validator, bind, repo checks, reports, spec paths, references and old-round amendment closure; verify the actual latest allocation baseline and all consumers. Preserve prior records exactly. No bootstrap on main during RC1.
   - Parser `tools/ledger/ledger.cpp:200–287` reads archived plans plus the active plan (`MG_PLAN_PATH`); a standalone round8-plan.md is not automatically consumed. Generated entries use `### Phase — <phase>`, `#### MG-<digits> — <name>`, then one line `**Dependency:** <none or comma-separated earlier IDs>. **Spec slug:** <lowercase-hyphen-slug>. **Scope:** <scope> **Acceptance:** <acceptance>`. Current header parser accepts exactly three digits; update and test before any allocation. Round8-plan.md may be the entry source only after parser/generator wiring and exact active-plan consistency. Allocate actual cohesive gaps, not one ID per planning handle.
   - In the isolated branch: dry-run, generate/check append manifest and baseline hash, append once, regenerate evidence index/owner review/counts, validate/lint, verify bind, predecessor order and historical records. Tests: `governance.ledger_validator`, `governance.ledger_extend_negative`, `governance.ledger_extend_round5_negative`, `governance.ledger_extend_round6`, `governance.round6_amend_sequence`, `governance.r6_ledger_cpp_bind_diff`, `governance.r6_mg_ledger_commands`, `governance.owner_review`, `governance.baseline_integrity`, `governance.baseline_report`, `governance.r6_repo_check_helpers` and `governance.r6_repo_check_batch_parity`; add planted new-round/four-digit positive and negative cases. Use the actual registered plan-generator checks and docs/governance suite; confirm exact names from CTest on the isolated build.
2. **No accepted passes during RC1.** Validator :409–411/:604 tests ancestry of the checkout HEAD, not specifically main; a branch can validate its own ancestor, but that is not main acceptance. Retain branch-local pending allocation and targeted manifests, no `record`/pass or fabricated full gate, no changes to the live ledger/current pointer, no history rewrite. Lead reconciles live RC1 ledger changes without overwriting them and serializes writes. After authorized non-squash integration run the full batch gate on exact clean main merge SHA, with normal CI/real gates and immutable spec evidence, then record; no pass if gate fails. Do not remove active specs until readers/validator have migrated and cited commits are reachable.
3. **RC1 resource admission.** No more than three Round 8 build agents total; targeted rule 2 tests only, at most -j 8 below-normal, through existing 4 build/3 test pools (3/2 during a gate), nonblocking admission; no full gate, core gate, campaign or benchmark during the window. Reserve tokens for the operator before granting any new work; holders are not preempted, so drain before any announced run that needs them. PM/operator must explicitly release quiet windows: no builds, tests, configuration, scans, indexing or cache writes on the measurement host during E46/E41/E49 or any timing-sensitive run; defer timing baseline to an uncontended window. If no spare resource or operator acknowledgment, use static planning only on separate worktree/host. Runs never queue behind Round 8.
   - Never touch freeze tree/bin-root, live main worktree, RC1 outputs/journals, registered inputs, credentials, holdout/backup, shared Qt/PATH/Python/compiler/CRT/SDK, power settings, LM Studio/GPU, provider ports or shared temp/cache. Separate absolute roots, cache, process environment, ports and credentials (no provider credentials in Round 8); no global installs, updates, cleanup or process killing. Check disk/RAM/CPU/GPU/I/O/thermal headroom, child processes, token ownership and quiet schedule; stop admitting work on contention. Use only synthetic/planted/authorized development inputs, no registered tests that read live artifacts or send. Operator owns MG-769 amendment 001 pre/post checks, freeze-env, hashed driving inputs, actual binary paths, C1 holdout skip, C2 call provenance, C3 Qt DLL/plugin hash listing and unchanged toolchain; never alter or rerun those checks on its behalf. Record resource admissions and exceptions in existing PM tracker.
4. **Authority before startup, migration before retirement.** Owner-direct lead-session amendment to CLAUDE.md authoritative scope/active plan/freeze transition and explicit isolated branch, pending-ledger, gate/slot/cache exceptions; reconcile steer.md §10 with OD-R8-16, preserve all RC1 restrictions. Constitution 2.3.0 scope still says 610 features, has one-feature/dependency order, native Debug/Release/CTest, spec-path and minimum catalog requirements. Owner-direct versioned amendments and dependent artifact review before conflicting work (especially spec deletion, test/gate changes and any catalog reduction). The scripts/experiments Python exception is in CLAUDE.md lines 27–36, not constitution 2.3.0; explicit owner amendment before F35 retirement, preserve independent oracles and live RC1 readers. No retroactive approval or research-owned edits.
5. **Census cost (Q-R8-2 recommendation).** Extend existing Qt-free mg_repo_check with test-census (registered checks/*.cpp subcommand, planted self-tests; no separate tool). In isolated configurations consume CTest JSON-v1 lists and existing gate timings; reconcile full per-config registration keys and source/fixture/dependency fingerprints, including conditional or disabled cases, timing unknowns and actual default membership. TSV under isolated .autonomy/evidence/round8/census/; slowest first. Each row gets a human/agent reviewer identity, exact input revision, disposition, reason and evidence. One reviewer may sign an individually examined unchanged retain row; second independent reviewer for changed disposition/membership, critical safety or uncertain classification, and independently reconcile completeness and digest of the whole census. Unknown/mixed stays retained; no automatic or family-level sign-off, no default membership changes until OD-R8-10/15 and §4 prerequisites met. Re-review changed rows; retain old versions.

#### 12.2 Spec Kit and group execution

- After the freeze record, PM checks the actual accepted freeze provenance, outstanding RC1 gate/run reservations, resource admission and direct authority. Prepare `round8/integ` from the recorded freeze commit (include reviewed plan via normal history-preserving integration); all engineering/bootstrap stays there or `round8/feat/*`, not main. Until bootstrap passes, do only isolated static planning and the explicitly authorized pre-feature chore; no bind or allocated-feature implementation.
- Bind each actual MG feature, then specify, clarify, plan, checklist (evaluate/tick or fix before analyze), tasks, analyze, implement, converge; one canonical specs directory per feature, commit each step. Cite handle/AC, independent oracle, negative tests, parity vs approved intentional change; golden changes require explicit approval. Do not edit gated specs; use amendments or re-gate. Five related features per group is a target, not a quota; one subsystem, disjoint files, no implementation blocked on another slot. Lead merges groups to round8/integ, agents merge that ref (not main) and rerun targeted checks after final integration update.
- **G1**: F01/05/06 authority, census and baseline, in dependency order; census tool belongs to F05; timings only when measurement host is released. **G2**: F02 provenance/reader planning and independent seams; F07 implementation waits for F05 and F02. **G3**: plan F19 initial recipe/interface then F18 guide and advisory hook checks; planning is independent, not a passed predecessor. Implement only after F06, F46, F13 and F07–10 relevant seams; richer F19 waits for F17/18 as applicable. Split initial interface from richer recipe to avoid cycle; schedule other ready work rather than wait. No new genre/control before pop disposition.
- After paid window close AND verified no ongoing RC1 run depends on affected inputs, obtain owner integration decision (Q-R8-1); recommended first engineering merge after X06. Until then branch work continues, X06-dependent retirement stays held. After authorization, reconcile latest main/ledger and spec ancestry, merge without squash, run one exact-main batch gate, record only genuine passes; normal ~6 slots only after operator resource release.

#### 12.3 Decisions for owner (recommendations, not approvals)

| ID | Question | Independent recommendation |
|---|---|---|
| Q-R8-1 | First engineering merge after window close or X06? | X06. Paid-key expiry is not completion of offline runs, reruns, custody or analysis. Earlier merge only by explicit owner exception after operator/research attest all affected dependencies immutable and no ongoing run can be affected; no retirement before its own gate. |
| Q-R8-2 | One signature on unchanged retain rows? | Yes with §12.1(5): individual evidence-linked review, independent second review for changed/critical/uncertain rows and independent full inventory reconciliation. No blanket retention certification. |
| Q-R8-3 | Merge this plan into main now? | Not automatically. Compared to 3190b5597 the branch changes only this plan, but is diverged; buildInput() does not classify this path as BUILD, and some docs ARE BUILD/runtime inputs. Prefer defer until X06; separate owner-authorized plan-only exception possible in a quiet window if PM proves candidate/freeze inputs, runtime doc hashes and registrations unchanged, checks merged-result docs/governance (including actual doc/link/count/plan checks) with token and no registered/paid/holdout activity, and confirms no CI/gate or ledger churn. Do not merge bootstrap or governing changes under this exception. |

**Owner decisions 2026-12-09 16:47 EST (PM session, owner's chosen options verbatim):** Q-R8-1 "After X06 (Recommended)"; Q-R8-2 "Yes (Recommended)"; Q-R8-3 "Defer to X06 (Recommended)"; pre-feature ledger compatibility chore "Authorize the chore (Recommended)" (isolated lead chore on round8/integ: four-digit MG ids in mg_ledger, mg_repo_check, the plan parser, bind and spec paths, negative tests, independent review, historical records unchanged; MG-994..999 stay reserved, Round 8 ids start at MG-1000 once the chore is verified). CLAUDE.md active-scope and pending-ledger amendments still need the owner's direct words in the lead session.

**Owner direction 2026-12-09 ~16:55 EST (PM session, verbatim): "make checking the 15 other branches a first priority in the next round" / "after build optimization".** round8/refactor is the single Round 8 branch (no round9 branch). Merged branches and worktrees were removed locally and on GitHub; the unmerged branches were kept by owner choice. First Round 8 work after the build/test speed work (F05/F06/F27 census and build optimization): check each kept unmerged branch against main (patch content, not ancestry), then bring the owner a keep/delete list. Kept: chore/c55-linux-package claude/linux-ci-speed-a6a471 feat/amend1207-a-f feat/mg-896-consent-store feat/mg-960-965-equivalence-removal feat/mg-970-973-evidence-harnesses feat/mg-974-975-corpus-harnesses feat/mg-976-979-entry-tests-1 feat/mg-980-982-entry-tests-2 integ/f7-linux integ/f8-linux integ/f9-main-precheck run/x38-regen.

#### 12.4 Single copy-ready Claude Desktop PM one-shot and startup checklist

Paste the entire following prompt into the existing PM session. This is a handoff to the current PM, not a new engineering or research session. Use the existing tracker, role channels and ledger. The checklist is initially unverified; actual evidence, not this prompt, determines readiness.

```text
You are the existing MidiGenesis PM and sole coordinator of the Round 8 engineering transition. Continue the existing campaign; do not launch a second PM, restart RC1, or reopen owner-approved Round 8 content. The owner wants isolated engineering to begin as soon as the MG-769 freeze is recorded, in parallel with the RC1 runs (OD-R8-16). Preserve OD-R8-14/15, the original feature contracts, independent acceptance, and X06-dependent retirement gates. This prompt does not itself approve Q-R8-1/2/3, authorize the pre-feature compatibility chore, amend governing documents, authorize paid work, or authorize a merge to main.

1. LOAD AND RECONCILE THE APPROVED PLAN.
Fetch origin/main, origin/round8/refactor and relevant research/paper refs without changing live worktrees or resetting local work. Read the entire docs/lab/engineering/rounds/round8/round8-master-plan.md from round8/refactor, including §§10 and 12, the original scope approvals, and the independent correction commit dc20af3f423f3f43d1bc6b5309a2df46672a8a78. Record actual plan/head/candidate/freeze SHAs. Read CLAUDE.md, .specify/memory/constitution.md, docs/lab/engineering/steer.md §10, the MG-769 original spec/tasks/amendment 001, operator contract, research readiness addendum and current run readiness, Round 7 plan §4, active plan, ledger and role tracker. Inspect current source changes since review baseline 3190b5597; verify actual status instead of assuming the reviewed tooling or RC1 state is unchanged. Do not inspect protected holdout/backup or live private raw outputs as Round 8 work. Preserve existing uncommitted work, research role boundaries and the live operator's control. If newer verified owner rulings differ, record their precise scope, source and effect; do not infer approval from this prompt.

2. OBTAIN ONLY THE NECESSARY DECISIONS.
Report the independent review's BLOCKED verdict for bound execution, not the approved scope. Present one compact owner decision request for unresolved Q-R8-1 (recommend first engineering merge after X06), Q-R8-2 (recommend one individually evidenced reviewer for unchanged retain, two for changed/critical/uncertain, plus independent completeness reconciliation), Q-R8-3 (recommend defer plan-only merge), and explicit authorization of the isolated ledger compatibility chore. Request owner-direct lead-session authority for CLAUDE.md active scope, freeze transition, isolated branch/pending ledger, token/cache/gate and merge exceptions; identify relevant constitution scope/workflow and later verification/spec-path/catalog amendments. Use the owner's actual words and normal amendment procedure, not an invented quotation or agent decision. Preserve the live RC1 governing documents and research-owned sections. Prepare necessary branch-local governing changes only under authority; do not merge them to main during RC1. Later Python retirement requires the separate CLAUDE.md owner amendment; do not conflate that exception with constitution 2.3.0. Do not re-ask decisions already explicitly approved; park only affected actions and continue safe planning within the existing authority.

3. STARTUP CHECKLIST — PM OWNS ACTUAL VERIFICATION.
Maintain this checklist in the existing PM tracker, not a competing ledger or new permanent Markdown report. For every line record VERIFIED / BLOCKED / NOT YET APPLICABLE, exact evidence pointer or reason, responsible role and next safe action. Never tick a box on intent or a relayed unsourced claim.
[ ] Actual accepted MG-769 freeze provenance, record/source/build identities and applicable acceptance evidence verified; do not confuse candidate, freeze record, ledger pass or first run.
[ ] Current operator/PM GO, RC1 reservations and remaining gates confirmed; research C1 holdout exclusions, C2 per-run call provenance and C3 Qt DLL/plugin listing are owned and verified by the authorized operator before affected runs.
[ ] OD-R8-16 and startup governing exceptions reconciled with owner-direct authority; Q-R8 decisions and pre-feature chore authorization recorded or held as unresolved.
[ ] round8/integ created from the actual freeze-record revision with the reviewed plan incorporated by authorized history-preserving integration; execution branches remain round8/feat/*; no main changes.
[ ] Separate worktrees, binaries, caches, temp/output roots, process environment and ports verified; no provider credentials available to Round 8; no shared runtime mutation.
[ ] Operator has reserved run resources and released the current engineering admission window; at most three Round 8 build agents, token pool rules and below-normal -j 8 limits enforced; E46/E41/E49 and all measurement quiet windows protected.
[ ] Pre-feature compatibility chore explicitly authorized, scoped, independently reviewed and verified against actual tooling; no feature IDs assigned before compatibility is demonstrated.
[ ] Isolated pending-ledger append dry-run, manifest, baseline/hash, contiguous IDs, predecessor validation, bind, old-record equality, report regeneration and targeted governance/negative tests actually verified.
[ ] G1/G2/G3 dependency order, file ownership, feature scope, independent oracle and next safe work verified; no idle build slots awaiting cross-group dependencies.
[ ] No paid calls, holdout access, registered/RC1 test execution by Round 8, full gates during window, main merges, premature retirements or accepted ledger passes.

4. ISOLATE FIRST; RC1 ALWAYS WINS.
Before the freeze and required authorization, remain in the already-permitted read-only readiness lane. After the freeze, permit only admitted work. No Round 8 write to the live main worktree, detached freeze tree, frozen bin-root, RC1 journals or outputs, registered inputs, credentials, Qt/Python/compiler/SDK/CRT/PATH, LM Studio/GPU, power settings or shared cache/temp. No installs/updates, process killing or cleanup of someone else's work. Use explicit synthetic/planted/development-only inputs and no-send tests; audit tests before running them. Reserve run tokens BEFORE admitting work; existing holders cannot be preempted. Use machine-wide build/test pools (4/3, reduced to 3/2 while gate.lock is active), try/nonblocking acquisition, below-normal priority, at most -j 8 and at most three Round 8 build agents until Dec 12 23:59 EST at minimum. Do not run full/core gates, campaigns or benchmarks during the window. No builds/tests/configuration/scans/indexing/cache writes on the measurement host during timing-sensitive runs. Drain ahead of announced quiet windows and verify CPU/RAM/GPU/disk/I/O/thermal headroom. If a run could wait, contend or lose provenance, stop admitting engineering work and switch to static planning on an isolated host/worktree. Only the authorized operator controls RC1. Do not rerun a freeze or experiment to resolve an engineering issue.

5. RESOLVE THE LEDGER BLOCKER BEFORE ALLOCATION.
Verify current tools/ledger/main.cpp, commands.cpp, round.cpp, ledger.cpp, validate.cpp, bind and report consumers, mg_repo_check, Spec Kit scripts and tests. At review baseline, extend supports only 4/5/6, the heading parser accepts exactly three digits, and Round 7 used a Round 6 amendment and reserved the remaining three-digit IDs. A standalone round8-plan.md is not automatically read. Do not assume extend --round 8 works; do not consume reserved IDs, manually fabricate JSON, rename historical IDs, create duplicate ledgers or bypass bind. If already fixed, verify actual changes and evidence instead of reimplementing. Otherwise after owner authority and freeze, assign one isolated pre-feature compatibility chore to the lead, with explicit test-first scope, independent reviewer, preserved historical records, rollback and tracked evidence; no circular bind requirement for this chore. Support the actual round append/declaration, four-digit and existing IDs, parser/generator, active-plan input, manifests, spec paths, bind, validators, reports, ID map/reference consumers and historical amendment closure. Use §12.1's exact entry format and named governance checks, including governance.round6_migration, and enumerate actual registered plan-generator/docs checks; add planted positive and negative new-round/ID cases. Run only safe targeted checks through admitted tokens. Dry-run against a copy, compare historical records as data, validate, check generated reports, then allocate actual cohesive gaps once on round8/integ; keep main untouched. Until compatibility is demonstrated, status is BLOCKED FOR BINDING, not passed or allocated.

6. EXECUTE THE APPROVED BACKLOG WITHOUT EXPANDING IT.
Once startup and compatibility pass, lead allocates only justified cohesive gaps from the existing handles/ACs. Use the real installed Spec Kit workflow for every allocated feature: bind, specify, clarify, plan, checklist (evaluate/tick or fix before analyze), tasks, analyze, implement, converge; one spec directory and commit per step. Include exact plan handle/AC, predecessor, independent oracle, negative cases, parity or separately authorized intentional change, evidence/rollback and reviewer. Group about five related features by subsystem when possible; no implementation waits on another slot. Assign G1 F01/05/06 in order (census tool is mg_repo_check test-census under F05); G2 F02 reader/provenance and F07 only after F05/F02; G3 planning F19 initial interface then F18 and advisory hook checks. Do not implement G3 before the required F06/F46/F13/F07–10 seams; richer F19 waits for F17/18 as applicable. Preserve the pop-first REAPER/owner-listening gate, speed-first work, actual independent evidence, current default-gate safety, and final documentation sequence. Collect baseline timings only in released uncontended windows. No new features merely to reach a quota, no new network tool, drag-to-DAW or documentation framework. Additional detail belongs in feature specs.

7. CENSUS AND EVIDENCE DISCIPLINE.
Collect CTest JSON-v1 registration lists for every applicable configuration without running the suite; include conditionals, disabled and unknown timing cases, actual source/fixture/dependency and default membership. Existing gate logs supply timing data. Verify each row individually and record exact revision, reviewer, reason and evidence. Apply Q-R8-2 only once decided by the owner; absent decision do not reduce required independent review. Unknown/mixed retains existing membership. No default membership changes before complete census, runnable safety replacements, negative/mutation evidence, actual X06 and required disposition approvals. Agents report implementation and targeted results, not accepted passes. Keep branch-local pending allocation, exact commit/log/manifest/spec citations, attempts, limitations and reviewer. No mg_ledger record/pass, fabricated full gate or edit to live ledger/current pointer. After final integration update, repeat applicable rule 2 targeted tests, with no registered or paid activity. Lead merges completed groups into round8/integ only, without squash; preserve spec ancestry and never edit gated specs outside permitted amendment/re-gate flow.

8. INTEGRATION AND HANDOFF.
A paid-key deadline is not closeout. No Round 8 main merge before Dec 12 23:59 EST; default recommendation is wait for actual X06 and explicit owner integration decision. If owner later authorizes an earlier post-window merge, require operator/research confirmation no ongoing run can be affected and preserve X06-specific retirement gates. A plan-only exception requires separate explicit authorization, exact merged-tree input equivalence, safe applicable docs/governance checks including link/count/plan checks and operator quiet-window release; it never includes ledger/bootstrap/governing changes. Do not push main merely because this prompt was pasted. Once separately authorized, reconcile live RC1 ledger changes without overwriting them, preserve spec/history ancestry with non-squash integration, full batch gate exact clean main merge revision, normal CI/real acceptance and record actual passes only after success. Release normal slot counts only after operator resource release. No separate study, paid calls, holdout, unreviewed deletion, release or publication authorized.

9. PM REPORTING AND CONTINUITY.
Use established tracker, 30-minute heartbeat/45-minute stall policy, real role acknowledgments and owner decision log. Send scoped briefs with role, exact SHA, allowed paths, forbidden actions, dependency/entry gates, expected evidence, reviewer and next handoff. Never claim a message delivered without confirmation. Report current Eastern time, verified plan/main/freeze refs, checklist status and evidence, pending owner-only decisions, operator resource reservations, slots/branches, tests actually run, actual blockers vs limitations, and next safe action. Do not present estimates as completion or green targeted tests as a full gate. Do not expand this master plan again: feature-level findings go in their proper specs, the existing tracker and authorized ledger. Continue unrelated permitted work while a genuine blocker is held. Start bound feature execution only when startup and tooling prerequisites are verified. Return the readiness verdict and precise next permitted action to the owner.
```

End of owner-approved scope and independent execution review. Start only under OD-R8-16 and §12 prerequisites. No separate study, holdout access, main merge, unreviewed deletion or publication authorized.

## Part C. Fold register (folded from the former fold register)

Folded verbatim from `docs/lab/engineering/rounds/round8/planning/fold-register.md` at round8/integ 1334e4b3b (title "Round 8 fold register"; sha256 of the folded file 824c61eded14efdd507e047716b27d0e2146c41a2ee6d0f5600ce904f99d46a3), which is retired by this change. Heading levels moved down by one and the one relative path `../round8-plan.md` is written out in full; every row, owner quote, commit and sha256 pin is unchanged. A specify step that cited "the row here" now cites the same row of Part C. New folds are appended here.

Scope additions placed into existing Round 8 entries before their specify step. The plan entries in
`docs/lab/engineering/rounds/round8/round8-plan.md` are not edited mid-stream; the fold text is applied to them in the next amendment window.
Each feature's specify step cites the row here and the named source. Research owns the values in its sources:
agents copy cases verbatim, and corrections arrive only as dated research correction notes applied as specify
amendments (the pinned source files are never edited).

Sources (all on `origin/research/paper`):
- H10 = `docs/lab/research-review-audit/rev10-round8-handoff.md`
- S6 = `docs/lab/research-review-audit/s6-golden-cases.md` at a3e01b71a
- P06 = `docs/lab/research-review-audit/mg1106-port-rules-goldens.md` at 3c4062bd6
- R12 = `docs/lab/research-review-audit/rev12-construct-checks.md`
- R15 = `docs/lab/research-review-audit/rev15-fixture-scan.md` at c2ad026f7
- FB = `docs/lab/paper/findings-backlog.md` at c26ed7ecb

Owner decisions cited below were given in the PM session on 2026-12-09 and relayed verbatim by the PM.

| Fold | Into | Source | Acceptance (summary; full text in the source) | Decision |
|---|---|---|---|---|
| S-1 note-tuple layer: tuple, scaling to 480 PPQ, region rule, unclosed-note flag (today tests/oracles/fileformat/smf.cpp:182-183 throws) | MG-1037 (product compare MG-1038) | H10 §2 | planted cases of H10 §2; unclosed note ends at end of track with a flag | placements approved (PM, ~19:30) |
| S-6 SMF byte fixtures G09, G10 (384 PPQ), G14, G17 | MG-1037 | S6 | cases verbatim | as above |
| Track identity: the note tuple keys on the track-name meta text; the track index is a recorded field, never part of the key; a missing or duplicate name sets `track_id_ambiguous` and the index breaks the tie with the flag kept | MG-1037, MG-1102 | research ruling (PM relay ~20:00) | planted missing-name and duplicate-name cases | research ruling |
| S-2 + S-7 O2/O3 lock and edit-cost oracle, G01-G21, 26-row mutation log; provisional rulings (program change on a locked track is a violation; invalid output P = 0/\|L\|, E = E_max; empty lock set P = 0/0) | MG-1102 (new) | H10 §3, §8; S6 | S6 cases verbatim | "Add MG-1102 and 1103 (Recommended)" |
| S-10 controls N1-N4, P1-P3 (N1, N3 first; P1 after MG-1059) | MG-1103 (new) | H10 §11 | H10 §11 | as above |
| S-3 P, D_lock, E and round trip in kit verify | MG-1045 | H10 §4 | H10 §4 | placements approved |
| S-5 exact McNemar named in the spec | MG-1047 | H10 §6 | H10 §6 | as above |
| S-4 key part (metadata trap, modal ambiguity) | MG-1049 | H10 §5 | H10 §5 | as above |
| S-4 range, density, program, bar-count checks (chord-at-bar dropped) | MG-1050 | H10 §5 | H10 §5 | S-12 "No, not checked (Recommended)" (option B) |
| S-8 fidelity fields (lock-table hash, request-template hash, endpoint host) and checker; xref MG-1078 | MG-1044 | H10 §9 | H10 §9 | placements approved |
| FB-011 seeded interleaved per-brief arm order (bench mode records and enforces it) | MG-1043 | FB FB-011 | recorded order = master-seed permutation | placement table approved (~20:00) |
| FB-011 planted swap fails the fidelity checker | MG-1044 | FB FB-011 | planted swap fails | as above |
| FB-015 index.csv sha256 re-check command | MG-1044 | FB FB-015 | FB-015 | as above |
| FB-014 evidence record hashes all 46 release-folder files and records the Qt version string | MG-1012 | FB FB-014 | FB-014 | as above |
| FB-016 second-host reproduction of the study build (compared via MG-1012's manifest) | MG-1097 | FB FB-016 | FB-016 | as above |
| FB-017 no C-library transcendental call in src/generators outside the portable module | MG-1094 | FB FB-017 | census clean; goldens unchanged or re-pinned with a version bump | as above |
| FB-034 note that the qt-docs stubs are synthetic | MG-1094 | FB FB-034 | note present | as above |
| W3C notice for tests/fixtures/musicxml/xsd-4.0/xml.xsd in its SOURCE.md (xsd byte-unchanged) | MG-1094 | R15 | notice present, xsd unchanged | placement given (~19:10) |
| FB-019 runner within 2x of the old runner; research.r7_runner_slim passes under -j 24 first attempt, no RUN_SERIAL | MG-1009 | FB FB-019 | FB-019 | placement table approved |
| FB-025 metrics whose input is lost through SMF become not_estimable (no default 0.5) | MG-1105 | FB FB-025 | FB-025 | as above |
| REV-12 item 3, weight-profile composite on SMF: unknown units reported, no silent renormalisation | MG-1105 (new) | R12 | R12 | "Add all three (Recommended)" |
| D1 D2 D3 D4 D7 D8 D9 doc-vs-code decisions (clarify step, research reviews; D2 informs MG-1107) | MG-1105 | P06 | goldens record both values | mapping sent (~19:50) |
| REV-12 item 1, key verdict reads `defined` (empty song + C major target gives undefined); modal tonic checked | MG-1054 (+ MG-1049 oracle case) | R12 | R12 | approved |
| FB-029 third-poor key estimate reported as undefined/ambiguous at low margin | MG-1054 (+ MG-1049) | FB FB-029 | FB-029 | placement table approved |
| D5 D6 key verdict on undefined input; key-tie rule | MG-1054 (+ MG-1049) | P06 | P06 | mapping sent |
| REV-12 item 4, E41 accent_alignment cell (gap > 17.8) and progressive_trance zero-weight syncopation refused | MG-1058 | R12 | R12 | approved |
| REV-12 item 2, distinct composite names, old CLI name refused with a pointer, planted gaming case; lands only at X06 | MG-1104 (new) | R12 | repeated note must not outscore a varied melody | "Add all three (Recommended)" |
| Independent port of the composite members under R1-R7, 73 goldens + 73 planted rows | MG-1106 (new) | P06 | tolerances exact / 1e-9 / 1e-7 | as above |
| FB-024 one melody-line rule across metric families | MG-1107 (new) | FB FB-024 | FB-024 | "Add both (Recommended)" |
| FB-028 viaMgl keeps the declared mode; starts after X06 | MG-1108 (new) | FB FB-028 | cli.r6_lab_arm_minor_mode | as above |

Not placed in Round 8: FB-030 (later round); FB-032 held until E65's result. RC1-visible metric value changes land
only at X06, with a version bump where goldens change.

### Golden pins (fixed specify inputs for G11)

Agents verify each file's sha256 (committed LF bytes, read with `git show origin/research/paper:<path>`) before use
and refuse a mismatch.

| File (docs/lab/research-review-audit/) | sha256 | Commit |
|---|---|---|
| s6-golden-cases.md | 9fad50fa81aa470d30534d5d94f85d395de802cd299e9d40206251d6fb65ff6c | 41942816c |
| mg1106-port-rules-goldens.md | 05bfa312270a296dc88a4346e2ab620cd011ffb73fd0c5e4f699e5805b1b492d | 3c4062bd6 |
| mg1106-amendment-001.md (rulings F1, A1-A5; 6/8 case CT68: 11/12 expected, a tick-in-bar lookup gives 8/12) | 55cca955079bcbbaca42404dc5c0ee7e7bb1c3dc3bbd6218e1364d521ea4f08e | 4e2b21aff |

Rulings in goldens-second-pass.md (2150399d7): a locked track with a changed program contributes no tuples to O
(S-6 G12b); G22 is base B0, an empty lock set and output B0. The second pass agreed on all 66 sampled cases.

### MG-1044 protocol clauses (declared context)

Specify input for MG-1044, valid for either O13 design: `docs/lab/research-review-audit/s9-s11-protocol-clauses.md` at 297361a3a (sha256 a65e156ed4f0e3f373364ca4b69ee4ded1dc7eeb36087e407b88abc4702b8d7c), clauses S9-12a and S9-12b and
the mechanism table S9-5. New mechanisms M7 (declared context, locked; native C and paid D) and M8 (offline unlocked
whole-song; native A); native B maps to M5 as E0. Pre-dispatch record fields on every arm: `route`,
`context_sha256`, `regen_scope_sha256`; brief manifest adds `declared_context_sha256`, `scope_sha256`,
`whole_song_scope_sha256`. Failure codes route_mismatch, context_mismatch, context_empty, context_given,
pair_differs, scope_not_whole; one passing and one failing planted record per mechanism.

### Documentation count scope (owner decision)

Owner, PM session 2026-12-09, verbatim: "Also count tool READMEs". The docs target is a hard cap of 39 counted
documents; it replaces the plan's "12-14 total". Counted: docs/, root and legal files, and the 43 test, script and
example READMEs, which are folded into ONE engineering testing volume (target about 32 engineering documents; research
keeps 17). Excluded: specs/ (to 0 on main per plan), test fixtures and tool config (.claude, .specify). Research's
count: `docs/lab/research-review-audit/doc-count-40.md` at 77123960a (sha256 69886796945b78a3a66689bb04f1c7c38e116e0409c09d27c973f58ae3315824). Applies to MG-1053 (count check: 39 passes, 40 fails, README scope included),
MG-1099 and MG-1100 (F43); the plan entries take this text in the next amendment window.

### 400 USD study staging (owner decision)

Owner, PM session 2026-12-09, verbatim: "i agree, as you recommneded". No study budget is committed now; the split is
decided after the A5 pilot. New id MG-1109 (scoped paid request builder: S, W and S-nolock request templates on a new
paid route; today the only paid route is the whole-song bench, comparative_benchmark.cpp:425/441), placed with
MG-1043/1044, lands at X06. Inputs on origin/research/paper: `docs/lab/research-review-audit/option3-400-proposal.md`
at f0037281d (sha256 a80a147074ba418b32e46d98c935c6f2d6c5d71302f7f87532783fba481b06e7) and
`docs/lab/research-review-audit/design-gap-routes.md` at d00a009aa (sha256
b62a66b92256ea846e549105f13abbe62f8ceaf684194b22f264b3df7e3b0fdc). Held with no ids until A5 shows the need: the
arm-D planner path and the independent continuity oracle.

| Fold | Into | Source |
|---|---|---|
| Eight-arm seeded order (extends FB-011) | MG-1043 | option3-400-proposal.md |
| First-request hash (with M7/M8 above) | MG-1044 | option3-400-proposal.md, design-gap-routes.md |
| Native arm A | MG-1062 | option3-400-proposal.md |

### MG-1109 specify input (design-gap-routes.md §6)

`docs/lab/research-review-audit/design-gap-routes.md` at d00a009aa (sha256 b62a66b92256ea846e549105f13abbe62f8ceaf684194b22f264b3df7e3b0fdc), section 6, the same pin as the staging section, for
MG-1109. W is a mode (scope `whole`) of the new builder, not the RC1 bench route; the bench route stays unchanged
(acceptance: comparative_benchmark's paid route is byte-unchanged in behaviour, so RC1 records and reproduction are
untouched). S records `scope_stripped_request_sha256`; W's first-request hash must equal it (failure code
request_differs), checked in MG-1044. About 16.5 h: MG-1109 is split at its specify step under cycle-time rule 7 and the
layout is reported to the PM. Arm D stays held with no id until A5. Research owns the P06 text.

### Red-team items for the paid routes (option3-400-redteam.md)

| Fold | Into | Source |
|---|---|---|
| MG-1109 dependencies: MG-1044, MG-1080 and MG-1081; MG-1059 is not a predecessor. The plan entry takes this in the next amendment window | MG-1109 | option3-400-redteam.md (research/paper) |
| Cap, shares and end date configurable per study (today hard-coded 1000 / 500 / 400 / Dec 12). Planted tests: a request over the configured cap is refused; a request after the configured end date is refused | MG-1079 | as above |

Dedicated study keys with console spend limits are an owner choice at study time (no engineering item). About 21 h of
paid-route engineering follows X06.

### Funding rule T4 (research aa9786350; check `docs/lab/research-review-audit/t4-refusal-code-check.md` at f7dbb4411, sha256 1cd2b93898ce136569ca4c0719b47f72394afc1c741a79b342f1cd89a3f65721, section 4)

| Fold | Into | Source |
|---|---|---|
| The attempt record gets a TYPED `refusal_code` field, separate from the free-text `reason`, holding the workspace code verbatim (`ws.service.locked`, from src/cli/studio_plan.cpp:283 and the service at service.cpp:555/:586), never the MCP rename `mcp.compile.locked` (authoring_tools.cpp:156). Checker failures `refusal_code_missing` (a refused S, S-nolock or D attempt with no code) and `field_missing`. Four planted mock-only records, zero paid calls | MG-1044 | t4-refusal-code-check.md section 4 |
| The scoped request builder writes `refusal_code` from the plan-path result | MG-1109 | as above |

### 400 USD study amendment-window hand-off (research `docs/lab/research-review-audit/round8-amendments-study400.md` at f28633904, sha256 9e26955354882ee2fb83381ef9c5d4def67638a7fb5762874561d2e5a4e77170)

Folded now; the plan entries change at the amendment window.

| Fold | Into | Notes |
|---|---|---|
| Typed `refusal_code` (the workspace code verbatim, never the MCP rename), S9-7 and S9-13 folded in; checker codes `refusal_code_missing`, `field_missing`; a closed status set so T2 is never unknown; 9 mock tests, about 1.5 h | MG-1044 | supersedes nothing in the T4 rows above; adds the closed status set and the test count |
| Budget profile: a Qt-free profile (cap, shares, end date, opening balance, key labels, its own ledger), byte-identical to the frozen behaviour when absent (today hard-coded at real_validation.h:21-26 and key_ring.h:31-40, hard stop 2026-12-13T04:59Z, so the frozen design cannot run the 400 study after Dec 13); owner-only shares open only through a ledger entry quoting the owner; the profile sha256 on every dispatch line; 12 mock tests, about 5.5 h in two slices | MG-1079 | the one-off chore/reserve-share-midi branch (this window only, never merged, X06 decides) is not this design |
| Dependencies MG-1043, 1044, 1078, 1079, 1080, 1081 (not MG-1059); specify input re-pinned from d00a009aa (withdrawn "base kept" rule) to f7dbb4411; effort 4-6 h (research) vs about 16.5 h (this register) reconciled at specify with the rule-7 split; 13 mock tests | MG-1109 | |
| Arm D and the continuity oracle | held | no id until A5 |

### Study blockers FB-075, FB-076, FB-078 (research `docs/lab/paper/findings-backlog.md` at 88ef63c85, sha256 9ef4680528627cd850911ed38291fa065f3007374d5cf65d07b710ee0e3f57ed)

| Fold | Into | Notes |
|---|---|---|
| FB-076: the brief overlap-audit tool, a Qt-free `mg_evidence` command with research's goldens OA-1..OA-7 and the planted motif pairs; no 400-study brief is sealed without it | MG-1110 (new) | owner, PM session 2026-12-09, verbatim: "Add MG-1110 (Recommended)"; one extend on round8/integ, 110 -> 111 |
| FB-075: the export writes each MGL track name as the SMF track-name meta event (brief locks match tracks by name), and every engine note stays within its declared register (the RANGE checks rely on it); tests for both | MG-1059 / MG-1050 (at specify) | consistent with the track-identity rule above (key on the track-name meta text) |
| FB-078: a blind pair-count mode for T3 that prints only the discordant count and n_pairs, never a per-brief field; planted test that no per-brief field is printed | MG-1102 | falls back to the kit operations if MG-1102 is too full at specify; the PM is told |
| Holm fill uses the existing `studio stats adjust` (MG-902) | none | no change needed |

### Documentation cut decisions (research `docs/lab/research-review-audit/doc-cut-decision-packet.md` at 6154a8f17, sha256 d7666902da7cd9428bcbab3c7a9459ef65a04064804170fe8f8d039bdcb80e45)

Owner, PM session 2026-12-09, verbatim: "Accept all recommended". Planned total 34 documents under the cap of 39. Engineering parts
land after the runs and X06.

| Fold | Into | Owner of the change |
|---|---|---|
| Q1: move the E17 variant files unchanged into tests/fixtures/; fold their README into the one engineering testing volume | MG-1053 / MG-1099 / MG-1100 (the docs features; placed at specify) | engineering |
| Q7: repoint help.json's default away from p1/RESULTS.md and re-record help.json | MG-1053 / MG-1099 / MG-1100 (placed at specify) | engineering |
| Q6: the 400 USD study protocol is one frozen file, counted in the 34 | MG-1109 and the docs count check | engineering count, research text |
| Q2: experiments-r6.md stays permanently | none | research |
| Q3: keep 6 v2/ records, merge 14 | none | research |
| Q5: locator table in the paper README | none | research |

### governance.r6_evidence_build_record on Round 8 branches (PM ruling 2026-12-09)

Expected failure on round8/* branches until X06, cause "post-freeze build-input change on a Round 8 branch"; any other failure of the
test is a real failure; X06 cannot close with it failing.

| Fold | Into | Notes |
|---|---|---|
| Teach the check about post-freeze rounds (a Round 8 build-input change on a round8/* branch is accepted with its round recorded; a post-freeze build-input change on main without a new freeze record is still refused) or re-scope the evidence build record; planted tests for both cases; never merely disabled | MG-1000 (governance) | owner of the fix before X06 |

### MG-1110 scope additions (research `docs/lab/research-review-audit/r14-corpus-procedure.md` at effb7789e, sha256 afe2ff2df17c6d290a4eb1a39f0b8de8e7be96a512b5416de6a96e15f43c7afb)

| Fold | Into | Notes |
|---|---|---|
| Corpus input: reads MusicXML (OpenEWLD lead sheets), MIDI (Mutopia) or a plain note list; corpus and brief fingerprints come from ONE canonical token string | MG-1110 | otherwise the hashes never match |
| Keyed fingerprints: HMAC with a custodian-only key, never in the repo, read from outside the tree at run time; planted test that the key never appears in any output or log | MG-1110 | |
| No network: MG-1110 never downloads anything; research fetches the two owner-approved corpora | MG-1110 | |

## Part D. DOCMOD DM-001..DM-060 crosswalk to the proposed DV handles

Source: `docs/lab/process/documentation-modernization.md` section 12 (the same file on main and on `round8/integ`;
read only, not edited).

**Basis.**
- steer.md 11.8.4's DM disposition, refined item by item here.
- The owner's answers in steer.md 11.10 (on main at 14ec612d8), which supersede 11.9.

**Effect of the answers on DOCMOD.**
- Q2 replaces DOCMOD-05 (the native `mg_docs` extractor).
- DOCMOD-15 is to be amended per Q9.
- Every other DOCMOD decision stands.

**Rules for this crosswalk (11.8.4).**
- The mappings are proposed consolidations, not cancellations of approved acceptance criteria.
- DM ids and this crosswalk are kept until a real feature allocation, which is not authorized now (11.10).
- Unresolved scope stays in the backlog and is not discarded.

Part B §9.5 is the folded master plan's earlier plain-Markdown disposition of the same 60 rows. It stays verbatim. For
the documentation system this Part D is the current planning crosswalk, and the two disagree in the places listed
under "Conflicts for the lead".

**Disposition keys:**
- **folded into DV-nn:** the need becomes acceptance scope of that proposed handle.
- **folded into waves 4-5:** manual content written with the subsystem waves and consolidation. Each wave's DV-12
  audit covers it. 11.8.4 keeps content purpose, not rigid physical volumes.
- **retain (research authority):** stays under research authority with internal curated views (Q9).
- **retain (separate publication job):** an optional publication job that needs the owner's separate authorization.
- **superseded by Q2:** the native default-build `mg_docs` target that Q2 replaces.

| DM | DOCMOD title | Disposition | Note |
|---|---|---|---|
| DM-001 | Pin baseline | folded into Wave P / DV-10 | Exact baseline commit; the archive tag (if authorized) points at a verified pre-migration commit |
| DM-002 | Reconcile decisions | folded into Wave P / DV-01 | DOCMOD vs 11.10 recorded once beside the metamodel |
| DM-003 | Identify role ownership | folded into Wave P / DV-01 | Ownership and allowlist (Wave P acceptance) |
| DM-004 | Reconcile cleanup catalog | folded into Wave P / DV-10 | clean.md catalog and the census (MG-1005) |
| DM-005 | Protected boundaries | folded into DV-10 | Protected paths, `tools/ledger/repath.cpp` registration paths, holdout excluded before traversal |
| DM-006 | Documentation registry | folded into DV-01 / DV-12 | Manual structure in the metamodel; honest counts in DV-12 |
| DM-007 | Preservation schema | folded into DV-10 | Per-record commit, path, blob, sha256, size |
| DM-008 | Migration catalog | folded into DV-10 | The append-only retirement catalog |
| DM-009 | Publication schema | folded into DV-12 | Release verification; any publication separately authorized (11.10 item 5) |
| DM-010 | Archive/rollback policy | folded into DV-10 | Tag policy explicit and separately authorized; ordinary revert on failure |
| DM-011 | Native target | superseded by Q2 | No default-build `mg_docs` target; nothing added to product CMake or gates |
| DM-012 | Git-tree inventory | folded into DV-05 | The read-only ledger and Spec Kit inventory of Wave 0 (allowlisted tracked paths only) |
| DM-013 | Classification | folded into DV-10 | |
| DM-014 | Protected-path validation | folded into DV-10 | Resolver checks, fail closed |
| DM-015 | Exact-byte verification | folded into DV-10 | Exact original bytes from Git objects in a full-history clone |
| DM-016 | Markdown links | folded into DV-12 | Offline internal references in DV-03; link integrity in each wave audit |
| DM-017 | Source references | folded into DV-10 | Consumer audit; an unknown consumer blocks the retirement |
| DM-018 | Glob dependencies | folded into DV-10 | As DM-017 |
| DM-019 | Manifest dependencies | folded into DV-10 | As DM-017 |
| DM-020 | Unified graph | folded into DV-10 | As DM-017 |
| DM-021 | Spec discovery | folded into DV-05 | Read-only Spec Kit inventory |
| DM-022 | Requirement extraction | folded into DV-07 | Per-obligation dispositions, not a bulk import (Q3) |
| DM-023 | Acceptance extraction | folded into DV-07 | Independent acceptance |
| DM-024 | Plan/task extraction | folded into DV-09 | The read-only shadow projection |
| DM-025 | Amendments | folded into DV-10 | Named amendments and approved wording/repath history kept with each record |
| DM-026 | Ledger adapter | folded into DV-05 | |
| DM-027 | Gate adapter | folded into DV-04 | Existing gate/CI JUnit artifacts through the mapping file |
| DM-028 | Research adapter | folded into DV-06 | Read-only approved research references only, no new raw-data ingestion (11.8.4); with DM-046/047 under research authority |
| DM-029 | Traceability graph | folded into DV-01 / DV-04 | Typed links; test links through the mapping file |
| DM-030 | Deterministic serialization | folded into DV-03 | Clean, reproducible docs builds and stable output |
| DM-031 | Sphinx configuration | folded into DV-02 | |
| DM-032 | MyST conventions | folded into DV-01 | Stable anchors, no untrusted extensions or raw execution |
| DM-033 | Needs model | folded into DV-01 | |
| DM-034 | Read-only staging | folded into DV-03 | Clean build from the checkout with input allowlists; no `mg_docs` stage step |
| DM-035 | Stable anchors | folded into DV-01 / DV-10 | Stable ids and old-id aliases |
| DM-036 | Library index | folded into DV-06 | The manual's root and navigation start with the Wave 1 pilot |
| DM-037 | Governance volume | folded into waves 4-5 | Constitution and CLAUDE.md stay authoritative |
| DM-038 | User manual | folded into waves 4-5 | |
| DM-039 | Composer handbook | folded into waves 4-5 | |
| DM-040 | Architecture volume | folded into DV-08 | |
| DM-041 | Technical reference | folded into waves 4-5 | MGL, MIDI, CLI, MCP |
| DM-042 | Requirements volume | folded into DV-06 / DV-07 | |
| DM-043 | Engineering handbook | folded into waves 4-5 | Absorbs the testing volume of Part C's count scope |
| DM-044 | Agent operations | folded into DV-09 / wave 5 | |
| DM-045 | Verification volume | folded into DV-04 / DV-12 | |
| DM-046 | Scientific volume | retain (research authority) | Internal curated views, public summaries only if authorized (Q9); DOCMOD-15 to be amended |
| DM-047 | Evidence archive | retain (research authority) | No movement of original evidence (11.8.4) |
| DM-048 | Steering register | folded into DV-09 | Active steering; no duplicate hand-maintained prompt system |
| DM-049 | Role prompt composition | folded into DV-09 | Canonical role prompts |
| DM-050 | Editorial provenance checks | folded into DV-12 | |
| DM-051 | Migration planner | folded into DV-10 | |
| DM-052 | Migration validator | folded into DV-10 | Planted positive and negative cases |
| DM-053 | Rollback test | folded into DV-10 / DV-11 | Rollback drill before each retirement |
| DM-054 | Approved migrations | folded into DV-11 | Signed waves after X06 and the amendment |
| DM-055 | Independent CI | folded into DV-03 | |
| DM-056 | Publication security | folded into DV-12 | Redaction allowlist, public/private profiles |
| DM-057 | HTML publishing | retain (separate publication job) | Owner authorization (11.10 item 5; DOCMOD-10) |
| DM-058 | PDF publishing | retain (separate publication job) | As DM-057 |
| DM-059 | Future Spec Kit workflow | folded into DV-09 | Pilot only after the owner's amendment (Q5) |
| DM-060 | Independent final audit | folded into DV-12 | |

**Counts:**

| Disposition | Count |
|---|---|
| folded into a DV handle (including Wave P) | 50 |
| folded into waves 4-5 (manual content) | 5 |
| retain (research authority) | 2 |
| retain (separate publication job) | 2 |
| superseded by Q2 | 1 |
| **Total** | **60** |

No DM row is dropped as a duplicate: 11.8.4 consolidates them and keeps the ids.

### Conflicts for the lead

The owner's 11.10 answers contradict the existing text below. Those rows are kept verbatim and are not rewritten.
They are listed for a decision at the next amendment window.
- Part B is folded verbatim.
- The feature-list entries change only through the amendment window.
- Row H of Part B §1.1 says "Latest explicit owner direction governs conflicts".

1. **"No Sphinx" and "no V-model" text vs Q1, Q3 and Q7. Open.**
   - Where:
     - Part B §1.1 row A ("No Sphinx/MyST/Sphinx-Needs or renderer project") and that section's last paragraph
       ("Sphinx ... superseded");
     - §1.2.1, last paragraph ("No advanced documentation, Sphinx, formal V-model reconstruction, generated
       documentation framework");
     - §4 ("No new renderer");
     - §8.1 ("Plain Markdown ... No new archive, renderer, HTML/PDF project");
     - R8F43 ("Plain Markdown only ... no archive or Sphinx");
     - the §9.3 intro ("No ... Sphinx requirements survive as active contracts");
     - §9.5's DM rows marked "Retired" (DM-031..033, DM-057/058) and DM-034 ("no renderer staging").
   - The 11.10 answers are later, so they govern under row H. The wording changes only when Wave 0 is activated.
2. **MG-1053 (F44) is a docs check inside the build vs Q2. Open.**
   - Its feature-list entry names a "count/link checker (repo_check) on planted roots". That is a C++ check
     registered in CTest, so it would run in the Release suite and the gate.
   - R8F44-AC04 (offline links) overlaps DV-03 and DV-12.
   - The count rule must follow Q7: one manual tree, a goal of fewer than 40 standalone documents outside it, and the
     actual page, file and protected counts reported. Part C's hard cap of 39 stands for documents outside the manual.
   - The lead's options:
     - (a) move the prose count and link checks to the docs CI job when Wave 0 is activated;
     - (b) keep only the spec-absence (AC05) and native-independence (AC06) assertions native, because they protect
       build inputs.
3. **The existing `docs.*` CTest family vs Q2. Open.**
   - `docs.check` and `docs.check_negative` run in the Release suite and after each merge.
   - 11.8.1 separates two kinds:
     - checks that run built CLI, MCP or workspace tools on examples are product contracts and stay;
     - pure prose checks may move to the docs CI job.
   - The lead should place this in MG-1004/MG-1087 (F03).
4. **MG-1099/MG-1100 (F43, "the 14 final files", plain Markdown) vs Q7. Open.**
   - Q7 calls for one canonical manual tree, so the lead decides at their specify step whether the final documents
     become manual chapters.
   - Their docs/ prose deletions are not spec-folder retirement, so Q6/Q8 do not apply to them.
5. **R8F02 (MG-1003 reachable spec history, MG-1086 specs/ folder deletion) vs Q5, Q6 and Q8. Resolved by the owner
   on 2026-12-09 (PM session, verbatim): "11.10 governs (Recommended)".**
   - Decision row: MG-1086's spec-folder deletion is re-scoped to follow steer.md 11.10 Q6/Q8: a zero-deletion pilot,
     readers migrated first, then signed waves after X06 with each record's exact commit, path and bytes preserved and
     an explicit amendment. MG-1086's other cleanup carries on unchanged. OD-R8-5 ("No specs/ on main") is read under
     this decision.
   - Application: through `amendments/NNN.md` in MG-1086's specs/ folder at the next amendment window (its spec folder is
     not created yet; if it is gated by then, never edit spec.md or plan.md, only the amendment).
   - Background (unchanged below):
   - MG-1086 and OD-R8-5 ("remove active specs before merge. No specs/ on main after safe migration") would delete
     spec folders.
   - Q5 keeps the current folders. Q6/Q8 allow retirement only after X06, an explicit amendment, a zero-deletion
     pilot and reader migration, in signed waves with per-path approval.
   - R8F02 and OD-R8-2/§8.1 say "No extra/new archive". Q6 has the tag authorized separately and optional.
   - DV-10's catalog and resolver overlap MG-1003 (already on `round8/mg-1000-1004-governance`). At allocation time
     the lead decides whether they fold into MG-1003/MG-1086.
6. **DV-04 labels vs §4.1 and OD-R8-10/15. Resolved by Q4.**
   - DV-04 is an explicit, versioned mapping file.
   - There are no CTest labels and no change to test registration, so there is no conflict with label selection or
     gate membership.
7. **"Only two narrow Python exceptions" (§4, §4.1, §8 Native/kit row) vs Q2. Open.**
   - The locked docs environment is a third, named exception. §9.2 row 25B already names "isolated Sphinx
     rendering".
   - It needs the owner's CLAUDE.md words before Wave 0 (11.10 item 1).
8. **The Spec Kit rule and the constitution's canonical folders vs a retarget. Moot until the pilot.**
   - Q5 keeps the eight skills and the current folders.
   - A CLAUDE.md or constitution change comes up only with the owner's amendment at the DV-09 pilot (11.10 item 2).

## Part E: open proposals from other pages

Open ideas that had pages of their own until 12 December 2026. None has been dropped; none has started.

### Round 7 backlog (engineering, proposals only)

Status 2026-12-07: the owner started the Round 7 engineering items on 2026-12-06 (Linux support and moving experiment
logic into C++; [round7-plan.md](rounds/round7/round7-plan.md), MG-898..MG-993, before the MG-769 freeze). The proposals below are
not in that scope and stay backlog until the owner schedules them.

Proposals stay backlog until the owner starts Round 7; none of them is in Round 6 scope. Source of the research
handoff: docs/lab/eng-support/opportunities.md (research/paper, 4dfaf356b; "Engineering handoff" holds the task briefs with finding, evidence,
proposed change, acceptance test and size).

#### RP-177 top 8 (research handoff 2026-12-04)

| Rank | Id | Score | Direction | Code gap named by research |
|------|----|-------|-----------|----------------------------|
| 1 | OPP-01 | 3.00 | Minimal conflict sets for infeasible constraint requests (QuickXplain over engine constraints) | src/generators/melody_search.cpp:19, melody_tools.cpp:203 |
| 2 | OPP-02 | 2.85 | Harmony-relative abstract theme melody (DEGREES item realised by the MG-222 solver) | see opportunities.md |
| 3 | OPP-03 | 2.85 | Similarity-banded motif development plans across sections and album tracks | see opportunities.md |
| 4 | OPP-04 | 2.85 | Measure-then-claim contract for role results and critic diffs | result_ingestion.cpp:259 |
| 5 | OPP-05 | 2.85 | Held-out audit metrics withheld from optimising loops, with a gap report | see opportunities.md |
| 6 | OPP-06 | 2.65 | Phrase/section structure by minimum description length, scored against the plan | see opportunities.md |
| 7 | OPP-07 | 2.65 | Set-versus-set comparison that states its n and what it can detect | see opportunities.md |
| 8 | OPP-08 | 2.65 | Note-level authorship ledger, per track and section and in the export | see opportunities.md |

#### Owner decisions needed

- OPP-24 verifier-gated local-first Qwen to Claude cascade: changes provider scope (no silent switch between providers
  is a standing rule), so it waits for an owner decision.

#### Taken as Round 6 chores instead (not Round 7)

- Wizard Complexity/Creativity sliders have no effect (RP-177 D).
- Synthetic calibration held-out leak, set v2 (RP-177 C-06).
- Prompt-kit "recorded but not generated" keyword list out of date (RP-177 A).
- OPP-14 SMF export invents a key signature and 120 qpm tempo for songs that declare neither.

Broader Round 7 themes from research (docs/lab/eng-support/opportunities.md, research/paper, 4dfaf356b): OPP-15 (D-03) declared and measured
effect for every steering control, OPP-03 (A-06) planned motif development per occurrence.

### Post-experiments sweep (queued 2026-12-08)

Owner 2026-12-08 (engineering session): "queue it up for after the runs" / "after the experiments". Nothing here
starts before the paid experiment window closes (Sat Dec 12 23:59 EST) and the runs of record are recorded. No
preparation branches before then; the build-input merge ban of the evidence window (owner steering 2026-12-06) holds.
Items get MG ids when the sweep starts, are grouped about 5 per slot agent with the full Spec Kit workflow, and land
through one batch gate.

#### Build and test items

| # | Item | Source | Done when |
|---|---|---|---|
| 1 | `real_validation fullsong` honours `--dry-run yes` (today it ignores the flag and sends real requests) | X38 accidental partial MG-375 run, deviations.md item 25 | a dry run sends nothing and prints a worst-case preflight like bench and production; a test proves zero transport attempts |
| 2 | research.r7_runner_slim flake | gate GD (passed only on the rerun) | isolation, RUN_SERIAL or timeout fix; out of the known-flaky list |
| 3 | `mg_oracle_*` targets get the shared warning flags (`mg_add_oracle_target` never calls `mg_apply_flags`) | C4505 chore hand-back | oracle targets build clean with /W4 /w14505 /w15245 and GCC/Clang -Wall |
| 4 | MG-962 open items D16 and D18 | MG-962 merge 548367eec | both closed or given a reasoned disposition |
| 5 | research.r6_pin_manifest runtime on 3-core macOS runners (600 s timeout hit) | macos-ci 48132869664 | only if the freeze fix round did not already settle it |
| 10 | linux-ci information-only "runner vs pin set" record step (as macos-ci has), so a new ubuntu-latest glibc shows up before tests fail | Linux-failures hand-back 2026-12-08 (glibc-2.43 set) | linux-ci prints the runner glibc and whether a matching pin set exists, without failing |

#### Spec-first items (rulings needed before implement)

| # | Item | Needs |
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
| 17 | `mg_evidence run` (registered mode) loads freeze-env.json and refuses `environment_mismatch` on any pinned-field difference (operator-contract section 8 item 9 is a mechanical runbook refusal until then; research ruling 2026-12-09) | new MG id under tools/evidence; may land before the runs only if gated with the candidate, never as a separate change in the evidence window |

### v0.1.0-rc.2 platform packages: input notes

These are input notes for the two packaging features planned after the Round 6 runs of record (after 2026-12-12 23:59 EST): Linux x64 and macOS arm64. They are not a spec. The features get new MG ids and run the full Spec Kit workflow. Nothing here changes a build input before the MG-769 candidate SHA, and v0.1.0-rc.1 is the Windows package only (MG-135).

Owner decisions on 2026-12-08, made in the PM session ("all recommended"):

- Both packages ship as v0.1.0-rc.2, around 2026-12-13 to 14.
- The Linux TGZ is a linux-ci workflow artifact only.
- macOS uses ad-hoc signing, with no Developer ID.
- No GitHub Release page and no binary upload (OD-4 still holds them).

#### Shared

- Windows build inputs stay byte-identical. Everything new sits under `if(APPLE)` / `elseif(UNIX)` in `cmake/MidiGenesisInstall.cmake`. The Windows zip is proved unchanged by its package hash.
- Package names:
  - Linux: `MidiGenesis-<version>-linux-x64`
  - macOS: `MidiGenesis-<version>-macos-arm64`
- Every package carries:
  - LICENSE;
  - THIRD_PARTY_NOTICES;
  - the LGPL written offer (OD-1);
  - the Qt licence texts, taken from the per-platform Qt root. The current copy is `if(WIN32)` only.
- If the Linux or macOS build ships FFmpeg, the FFmpeg notice and the same written offer go with it. OD-2 (the VC++ runtime) applies to Windows only.

#### macOS (notes from the Mac session, 2026-12-08)

1. On macOS, `qt_generate_deploy_app_script` deploys only `MACOSX_BUNDLE` targets. With `NO_UNSUPPORTED_PLATFORM_ERROR`, the other tools are skipped silently and would ship without Qt: `midigenesis_ws`, `midigenesis_ws_mcp` and `midigenesis_visualhost`. Plan:
   - put those tools inside `MidiGenesis.app/Contents/MacOS`;
   - run `macdeployqt` once, with one `-executable=` per tool.
2. Build the package on macos-ci from the official Qt kit: Qt 6.8.3 on the macos-26 runner. Do not use a local Homebrew Qt, whose dylibs can target a newer macOS than the runner.
3. Ad-hoc signing comes after deploy, because `macdeployqt` breaks the linker signatures. Either:
   - use `-codesign=-`, or
   - run a final `codesign --force --deep -s -`.

   CI then checks the result with `codesign --verify --deep --strict`.
4. Set `INSTALL_RPATH @executable_path/../Frameworks` with `MACOSX_RPATH ON`. CI runs `otool -L` on every binary and fails on any `/opt/homebrew` or runner path.
5. Release notes, first-open text: on macOS 15 and later, Control-click → Open no longer bypasses Gatekeeper. Give two ways in:
   - System Settings → Privacy & Security → "Open Anyway";
   - `xattr -dr com.apple.quarantine MidiGenesis.app`.
6. THIRD_PARTY_NOTICES also covers the plugins that `macdeployqt` adds: platforms/cocoa, imageformats and multimedia.
7. No Python goes in the bundle.
8. Smoke test, all run from inside the `.app`:
   - run `--version --json`;
   - `codesign --verify`;
   - the `otool` path scan.

#### Linux

- Use CPACK_GENERATOR `TGZ` with `INSTALL_RPATH $ORIGIN/../lib`, and deploy Qt through the same deploy script (C45 made it run off Windows).
- The smoke test runs on WSL Ubuntu-24.04 from a clone outside `/mnt/c`, and on linux-ci. It extracts the TGZ, then runs `--version --json` with no Qt on `PATH` or `LD_LIBRARY_PATH`.

### Proposed CLAUDE.md "Authoritative scope" paragraph (CR-19 (c))

**Status:** proposal only. CLAUDE.md is not changed by this branch. The new wording needs the owner's own words in
the lead session (steer.md section 4, item 3; closure item CR-19). Once approved, the same change re-pins
`tests/governance/r8/authority.json` (entry `CLAUDE-round8-scope`, which cites the current line) and the anchor of any
evidence disposition that quotes it.

#### Current paragraph (first line of CLAUDE.md, unchanged)

Starts: "Authoritative scope: Owner 2026-12-09: Round 8 (`docs/lab/engineering/rounds/round8/round8-master-plan.md` on
`round8/refactor`, OD-R8-16) is the active plan ..."; it names the round plans, their id ranges and the archive.

#### Proposed replacement

> Authoritative scope: Owner 2026-12-10 (steer.md section 4, "we need to move away from using the term rounds and move
> into using a traditional ever changin backlog of features"): work is one living backlog of features. Its status
> record is `.autonomy/ledger.json` (the only status record); `mg_ledger backlog` lists the open features with their
> predecessors and group and start labels, and `docs/lab/engineering/backlog.md` is the readable view, with an
> "unallocated" section for proposals that have no id yet. New work gets the next MG id only through
> `mg_ledger allocate` (dry run by default; `--apply` in the owner's allocation window) and is bound and specified
> through the Spec Kit workflow below; branches are named `feat/mg-NNNN-<slug>`. A converged feature is never
> reopened: later work gets a new id or `amendments/NNN.md`. The coverage index is
> `docs/lab/engineering/backlog/coverage-index.tsv` (lead-written). Steering: `docs/lab/engineering/steer.md`.
> History keeps its names: the ledger's round2..round8 blocks, the plans under `docs/lab/engineering/rounds/` (the
> four-digit entries in `rounds/round8/round8-plan.md`, the earlier plans in `docs/lab/engineering/autocreator.md` and
> `rounds/archive/`), frozen and dated records and the registration paths of `tools/ledger/repath.cpp`.
> Constitution: `.specify/memory/constitution.md`.

The two lines that follow the paragraph today (execution ledger, and regenerating `mg_ledger evidence` and
`mg_ledger owner-review --write` after every ledger update) stay as they are.

#### Points for the owner

1. The "Round 8 ... stays on branches until the X06 closeout" clause is dropped: the 2026-12-10 13:20 amendment
   already merges round8/* into main through batch gates.
2. Other CLAUDE.md sections still use round wording in dated amendments (Round 3 Studio 2.0 rules, Round 5 freeze and
   so on). They are dated history and are left as they are; only the scope paragraph changes.
3. The governance re-pin (`tests/governance/r8/authority.json`) lands in the same commit as the CLAUDE.md change, so
   the authority check never sees one without the other.
