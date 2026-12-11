# Calibration audit packet (blinded)

This packet is for one reviewer working alone. Each block shows a source passage and every candidate ledger item that could cover it. Who mapped the passage, and how, is not shown; the answer key is sealed and kept separately.

## Instructions

1. Read the source passage. Lines marked `>` are the cited lines; unmarked lines are up to 3 lines of context. A block shows at most 40 lines (`[passage cut at 40 lines]` marks a cut), and lines longer than 1200 characters are cut. Each passage is fixed to one commit (shown as `@<sha>`).
2. Decide what the passage asks for: one or more concrete behaviours, checks or deliverables. If you find nothing actionable in it, use the verdict `none`.
3. For each candidate (letters), judge whether its scope and acceptance specify what the passage asks for: `full`, `partial` or `none`. Judge the text shown, not the item's name. The candidates are in random order and some were added by a title search, so several may be unrelated.
4. Give a block verdict:
   - `a`: one candidate alone fully specifies the ask (name it);
   - `b`: no candidate fully specifies it, but a candidate could be amended or a new item is needed (name the nearest, if any);
   - `c`: there is an ask, but it needs no ledger item or cannot be one (for example, a research question, a human-only check, or work outside the product);
   - `none`: no action found: the passage is information only (a record, a log, a citation, a fact) and asks for nothing;
   - `abstain`: you cannot decide. Give the reason (for example, the passage is cut, the ask is unclear, or the candidate text is missing).
5. Optionally, note whether the passage itself shows that the behaviour is already implemented (`yes`, `partial`, `no`, `unclear`). This is separate from the verdict: a specified item is not an implemented one.

Answer one line per block in a TSV with these columns: `block`, `ask` (one sentence, or `none`), `per_candidate` (for example `A=full;B=none`), `verdict` (a, b, c, none or abstain), `best_candidate`, `abstain_reason`, `implemented`, `confidence` (high, medium, low), `note`.

Ledger text: MG items from main at df11201c3 (.autonomy/ledger.json); RP items from docs/lab/paper/ledger.json at feb9b2842. A candidate marked "no ledger text found" was named but has no entry in either ledger.

## K01

### Source passage

`docs/lab/engineering/rounds/round8/planning/F41-qualification-integration-readiness.md` lines 9-48 @df11201c31c6

```
     9  POP-05/POP-06, §2.2 phases 6A/6B/7 and "Integration". Entry: product slices, F24/F27/F31-F40/F46 as applicable, F43
    10  for final readiness only. Owner/reviewer: QA, PM, research, the owner/operator.
    11  
    12> Acceptance references (case ids preserved; many are shared executions with their own assertion):
    13> - **R8F41-AC01** Quick inspiration (human; shared R8F23-AC01): playable MIDI and task completion observed; no hidden
    14>   paid dependency.
    15> - **R8F41-AC02** Scoped work (human; shared R8F23-AC02): protected events exact, choice understandable; planted
    16>   outside edit fails.
    17> - **R8F41-AC03** Arrangement (human; shared R8F17-AC01): sections/roles reviewed; repeat-only/truncation diagnosed.
    18> - **R8F41-AC04** Inspector (human; shared R8F21-AC04): correct distinction, reversible safe change, no auto-correction.
    19> - **R8F41-AC05** Preset (human; shared R8F19-AC04): technical validation, human evidence level and rights.
    20> - **R8F41-AC06** Readiness: owner/volunteer tasks and failed/unavailable host cases; explicit scope, blockers, limits.
    21> - **R8F42-AC01..06** Exact candidate gate; no docs/Python on a disposable candidate; independent science review;
    22>   critical mutation map; product MIDI/lock/host (shared R8F22-AC06); performance (shared R8F28-AC06).
    23> - **R8F45-AC01..06** Branch drift (shared R8F04-AC01); spec lineage (shared R8F02-AC04); gate evidence same
    24>   candidate (shared R8F42-AC01); honest release scope (shared R8F22-AC06); owner authorization blocks a merge;
    25>   research handoff of the $400 protocol only.
    26> 
    27> Exit (§6): the §8 exact-candidate checklist, all predecessor evidence, explicit unsupported scopes and missing
    28> human/host results, no automatic merge; reopen affected stabilization after any source change.
    29  
    30  ## 2. Current facts (file:line at e2e2415c6)
    31  
    32> - **Several release gates exist today, overlapping.** `tools/repo_check/checks/release_readiness.cpp` (1454 lines;
    33>   rules RR1-RR4 at :12-13; fake pass RR2 :359-390; real-validation RR3 :408-436; tag/MG-135 RR4 :704-709; decision
    34>   always HOLD per OD-4, :6), `quality_gate.cpp` (1184, "quality release gate"), `distribution.cpp` (1088, MG-299
    35>   claims/notices/SBOM), `check_package.cpp` (414), `release_docs.cpp` (633), `owner_walkthrough.cpp` (379),
    36>   `cmake/release_regression.cmake` (405, MG-297 offline release regression: configure, builds, tests, package,
    37>   offline smoke), `cmake/QualityGate.cmake` (129). Reports in `docs/lab/engineering/release/` (release-readiness,
    38>   quality-gate, final-reconciliation, offline-regression, packaging). §8 asks for **one checklist, no duplicate
    39>   release gates**.
    40> - **The current readiness areas are MG-range areas** (`docs/lab/engineering/release/release-readiness.md:21-31`:
    41>   workspace MG-317..356, provider safety, performance, accessibility, fault suites, journeys, documentation, CI,
    42>   licensing, Round 4, Round 5), not the §8 areas (authority, offline first song, scoped safety, arrangement,
    43>   inspector/presets, MIDI/DAW, musician tasks, starter MIDI, native/kit, independent science, tests/build,
    44>   speed/readability, security/reliability, documentation, integration). Owner-pending human items are already kept
    45>   apart and never counted as passed (`:48-58`). That separation is the pattern to keep.
    46> - **RR4 vs the owner's tag decision.** RR4 refuses any git tag (`release_readiness.cpp:704`). The owner approved a
    47>   v0.1.0-rc.1 pre-release tag on 2026-12-08 (memory note "owner release decisions"); no tag exists locally today.
    48>   F41 must turn RR4 into "tag only with a recorded owner authorization", not keep a blanket refusal.
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1097** F41-C Preliminary qualification

- Scope: preliminary qualification (6A): pop tasks, REAPER v3/Ableton records, starter MIDI rights review. Handle F41-C; group G22 (Wave 5). Start: WIN. Files: checklist data, release records. Shared files: S1. Draft predecessors: MG-1051, MG-1091, MG-1096
- Acceptance: R8F41-AC01..AC06, R8F42-AC05, R8F45-AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-1122** F43-D7 Research files outside the paper

- Scope: placeholder for research's second map (rulings 26.6: the other `docs/lab` research folders); scope, readers and acceptance are taken from that map when it lands (a wording note then, no new id); the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e), id D7. Group G22 (Wave 5). Start: after research's second map. Files: from that map. Shared files: none
- Acceptance: to be filled from research's second map; the feature's spec names the tests for each

**C. MG-182** MCP protocol research

- Scope: Pin supported MCP revision and Claude Desktop/Code integration; select stdio JSON-RPC only initially.
- Acceptance: Official protocol source and compatibility matrix with tested versions.

## K02

### Source passage

`docs/lab/engineering/research/register/sources/S416.json` lines 1-24 @feb9b2842c53

```
     1> {
     2>   "id": "S416",
     3>   "category": "legal-license",
     4>   "title": "Commercial Terms of Service",
     5>   "authors": "Anthropic",
     6>   "year": "2026 (living terms; effective on first acceptance or access per preamble)",
     7>   "venue": "anthropic.com legal",
     8>   "doi": "none",
     9>   "url": "https://www.anthropic.com/legal/commercial-terms",
    10>   "access_date": "2026-11-30",
    11>   "verification_level": "official page",
    12>   "verified_via": "One read-only fetch on 2026-11-30; sections B, C and E read",
    13>   "claim": "Under the commercial terms the customer retains rights to inputs and owns outputs as far as law permits; Anthropic may not train models on customer content from the services; customer content is treated as the customer's confidential information and processed under Anthropic's Data Processing Addendum.",
    14>   "locator": "Section B (Customer Content), Section C (Data Processing Addendum reference), Sections E.1-E.2 (confidentiality); preamble (effective date)",
    15>   "method": "Terms read and paraphrased; not legal advice.",
    16>   "limitations": "Applies to the user's own agreement with Anthropic, which MidiGenesis does not see; consumer plans and other agreements differ; the DPA itself was not read. License and terms facts, not legal advice.",
    17>   "provenance_license": "Terms cited and paraphrased.",
    18>   "decision": "The notice states that requests are governed by the user's own agreement with Anthropic, summarises the training and ownership terms as Anthropic statements, and tells users to check their own terms.",
    19>   "alternatives": "Consumer terms (not applicable to API keys); no terms summary (users lack context).",
    20>   "test": "Checker requires S416 cited in the Claude notice.",
    21>   "informs": [
    22>     "MG-495"
    23>   ]
    24> }
```

### Candidate items

**A. MG-495** Provider privacy review

- Scope: Verify current Anthropic terms and local Qwen endpoint behavior; disclose actual data recipients and unknown retention
- Acceptance: No blanket privacy or zero-retention claim; provider-specific notice tested

**B. RP-178** End-user bug and usability audit of the shipped programs: exercise the Release GUI, studio CLI, workspace CLI and MCP servers offline on realistic first-run and song-making paths, review code and test coverage for user-facing defects, and hand every verified bug to engineering with a reproduction, a proposed fix and an acceptance test

- Scope: End-user bug and usability audit of the shipped programs: exercise the Release GUI, studio CLI, workspace CLI and MCP servers offline on realistic first-run and song-making paths, review code and test coverage for user-facing defects, and hand every verified bug to engineering with a reproduction, a proposed fix and an acceptance test
- Acceptance: specs/rp-178-end-user-bug-audit: per-area audit files docs/lab/eng-support/bug-audit/<area>.md with verified findings (repro, expected vs actual, file:line, severity, proposed fix, acceptance test), an end-user test-coverage gap map, docs/lab/eng-support/bug-audit/summary.md, every verified finding sent to engineering, 0 unticked checklist items

**C. RP-134** Argument C17: Section-level plans can improve measurable full-song brief adherence.

- Scope: Argument C17: Section-level plans can improve measurable full-song brief adherence.
- Acceptance: After the C17 evidence tasks: write the claim's argument in argument-map.md - claim as finally worded, warrant (why the four reasons together entail it), scope qualifiers, the strongest counterargument from counterarguments.md with rebuttal or concession, the experiment results (X1-X7) that bear on it, and its links to other claims (which claims it supports or depends on) in the combined thesis. Independent adversarial check of the node; manuscript sentences updated to match. Every finding of the red team RP-154 (evidence/literature/redteam-C17.json) is answered in the node and in evidence/literature/C17.json (rebuttal with evidence, narrowed wording, concession or dropped reason); the node may not close while a finding is unanswered.

## K03

### Source passage

`docs/lab/params/tables.py` lines 1-40 @feb9b2842c53

```
     1> """Lab: Markdown tables from a sweep.py run (marginal effect of each knob, best configurations, per-song fit).
     2> Usage: python -I tables.py [OUT_DIR] > tables.md   (default C:/GIT/MidiGenesis/out/params-2026-12-02)
     3> Metric results only: nobody listened to these outputs."""
     4> import json
     5> import os
     6> import sys
     7> 
     8> K = [("strong_ct", "strong CT"), ("ct_time", "CT time"), ("melody.stepwise_ratio", "stepwise"),
     9>      ("melody.interval_entropy", "int. entropy"), ("melody.motif_recurrence", "motif rec."),
    10>      ("melody.range_usage", "range"), ("arrangement.register_collisions", "collisions")]
    11> 
    12> 
    13> def mean(xs):
    14>     xs = [x for x in xs if x is not None]
    15>     return sum(xs) / len(xs) if xs else None
    16> 
    17> 
    18> def f(x):
    19>     return "-" if x is None else f"{x:.2f}"
    20> 
    21> 
    22> def main(out):
    23>     runs = [json.loads(l) for l in open(os.path.join(out, "runs.jsonl"))]
    24>     rows = json.load(open(os.path.join(out, "summary.json")))
    25>     engines = list(dict.fromkeys(r["engine"] for r in runs))
    26>     for e in engines:
    27>         rs = [r for r in runs if r["engine"] == e]
    28>         ok = [r for r in rs if not r["error"]]
    29>         print(f"\n### {e}\n\n{len(rs)} runs, {len(rs) - len(ok)} errors.\n")
    30>         knobs = [("density", lambda r: r["density"]), ("register", lambda r: r["register"])]
    31>         for p in rs[0]["params"]:
    32>             knobs.insert(0, (p, lambda r, p=p: r["params"][p]))
    33>         for name, get in knobs:
    34>             vals = sorted({get(r) for r in rs}, key=str)
    35>             if len(vals) < 2:
    36>                 continue
    37>             print(f"| {name} | runs (err) | " + " | ".join(h for _, h in K) + " |")
    38>             print("|---|---|" + "---|" * len(K))
    39>             for v in vals:
    40>                 g = [r for r in rs if get(r) == v]
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1004** F03-a Disposition table for every governance check

- Scope: disposition table for every governance check (invariant, consumers, mutation group); oracle isolation negative configure; test honesty planted runners. Handle F03-a; group G1 (Wave 1). Start: PRE. Files: tests/governance/dispositions.json (new), tools/repo_check dispositions command. Shared files: S1, S11. Draft predecessors: MG-1005 (census baseline), MG-1000. Later-id ordering (kept out of the Dependency line): MG-1005
- Acceptance: R8F03-AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-1017** F36 Native offline `mg_evidence sources check`

- Scope: native offline `mg_evidence sources check` (citation, table, claim mapping, active use, privacy, stats); the research-owned retirement of the docs/lab tools is research work, not an MG id. Handle F36; group G4 (Wave 1). Start: PRE (additive; citations.py deleted only after proof, X06). Files: new native sources under tools/evidence (or the F09 path), planted-root tests. Shared files: S9. Draft predecessors: MG-1013 (research-tools build, soft)
- Acceptance: R8F36-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**C. MG-796** Per-table lineage records (PROV)

- Scope: For every rendered table and figure, write a lineage record as W3C PROV-JSON: the table entity wasGeneratedBy the render activity, which used the result file, which wasGeneratedBy the runner activity, which used the frozen entry (sha256), the fixture set (manifest sha256), the executables (sha256 and `--version --json` fields), the seeds and the studio CLI command lines. `lineage.py query <table-id>` prints the chain; `lineage.py check` verifies every hash in every chain against the bundle
- Acceptance: Every rendered table in a synthetic bundle has a complete chain to entry, fixture and binary hashes; a broken link (missing manifest, hash mismatch) fails `check` and names the table; the output validates against the PROV-JSON structure (entity, activity, used, wasGeneratedBy, wasDerivedFrom); tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_lineage_chain|governance\.r6_lineage_check|governance\.r6_lineage_prov_schema)"` passes

## K04

### Source passage

`docs/lab/eng-support/bug-audit/area-5-orchestration.md` lines 118-143 @feb9b2842c53

```
   118    chain with a mock adapter and send twice: the second send is refused with budget.requests; fails now (both sent).
   119  - Dedup: new
   120  
   121> ### F5-05 [major] Cost and tokens panel says "Nothing has been spent" after real provider work
   122> - Impact: after a composer session or Compose with AI run against Claude, the Cost and tokens panel (composer tabs)
   123>   shows "No AI budget is recorded in this song. Nothing has been spent through MidiGenesis." A person checking spend is
   124>   told it is zero.
   125> - Reproduction (trace): the panel reads only the workspace ledger (`costTokenView`, `budgetPeriods`:
   126>   src/workspace/cost_token_view.cpp:150-240: `sessionBudget`, `providerAttempts`, `providerAuditEntries`). Those rows are
   127>   written by `PersistentBudgetProvider` / `PersistentAuditProvider`, added to a chain only when `o.persistentBudget` /
   128>   `o.persistentAudit` are set (src/qt/provider_factory.cpp:260-268, 305-315). No product code sets them (grep
   129>   `persistentBudget =` in src: none; callers are tests and BatchCampaign). Empty label → panel text at
   130>   src/gui/cost_token_panel.cpp:180.
   131> - Expected: every provider attempt of the studio is reserved and settled in the song's ledger, so the panel shows it; or,
   132>   if the panel cannot know, it says "spend by the composer session and Compose with AI is not recorded here" instead of
   133>   "Nothing has been spent".
   134> - Actual: false "nothing spent" statement.
   135> - Location: src/gui/cost_token_panel.cpp:180; src/gui/mainwindow.cpp:404; src/gui/ai_connection.cpp:247
   136> - Fix: bind `o.persistentBudget` (session label = the durable session or song, role from the coordinator) and
   137>   `o.persistentAudit` in both studio suppliers; until then change the empty-state text to not claim zero spend.
   138> - Acceptance test: gui.cost_panel_after_mock_session: run a composer session with a mock adapter that reports usage,
   139>   refresh the Cost and tokens panel: the attempts table has >= 1 row; fails now (0 rows, "Nothing has been spent").
   140> - Dedup: new
   141  
   142  ### F5-06 [major] Composer-session provider requests outside the durable tool loop are not journaled (no save-first, no pause on save failure, nothing to recover on reopen)
   143  - Impact: Round 3 rule "save prompts/assignments before requests ... pause potentially billable work on save failure ...
```

### Candidate items

**A. MG-221** Composer session UI

- Scope: Show plan, agent decisions, tool calls, proposed edits, costs, cancellation and accept/reject.
- Acceptance: Qt journey covers offline and mock remote workflow.

**B. RP-178** End-user bug and usability audit of the shipped programs: exercise the Release GUI, studio CLI, workspace CLI and MCP servers offline on realistic first-run and song-making paths, review code and test coverage for user-facing defects, and hand every verified bug to engineering with a reproduction, a proposed fix and an acceptance test

- Scope: End-user bug and usability audit of the shipped programs: exercise the Release GUI, studio CLI, workspace CLI and MCP servers offline on realistic first-run and song-making paths, review code and test coverage for user-facing defects, and hand every verified bug to engineering with a reproduction, a proposed fix and an acceptance test
- Acceptance: specs/rp-178-end-user-bug-audit: per-area audit files docs/lab/eng-support/bug-audit/<area>.md with verified findings (repro, expected vs actual, file:line, severity, proposed fix, acceptance test), an end-user test-coverage gap map, docs/lab/eng-support/bug-audit/summary.md, every verified finding sent to engineering, 0 unticked checklist items

**C. MG-122** Session resilience

- Scope: Implement autosave, undo/redo history, crash recovery and safe shutdown.
- Acceptance: Forced interruption recovery and invalid project handling.

**D. MG-833** Spend safety: limits, cost panel and request journal on every AI path

- Scope: Close RP-178 F5-04, F5-05 and F5-06 (docs/lab/eng-support/bug-audit/area-5-orchestration.md). (1) The Provider Studio session cost, request and token limits (budgetLimitsFor, priceTableFor) apply to every product chain: the composer supplier (mainwindow.cpp:404-447) and the AI song flow pass them to the provider factory instead of the unlimited defaults (provider_factory.cpp:182-186). (2) Every product chain records spend in the song's budget ledger, so the Cost and tokens panel shows the real total instead of 'Nothing has been spent'. (3) Every role request, including the single-request path (role.cpp:388), is journalled before it is sent, paused on a save failure and flagged uncertain on reopen, as the durable tool loop already does
- Acceptance: with a scripted priced provider: a composer request beyond the session cost limit is refused before sending; after two scripted requests the cost panel shows their summed cost; a single-request role call leaves an intent record before the scripted send and an uncertain record when the save fails; zero real provider calls; tests named here pass; `ctest --preset windows-msvc-release -R "^(gui\.r6_composer_respects_session_limits|gui\.r6_cost_panel_shows_spend|core\.r6_role_request_journalled)"` passes

## K05

### Source passage

`docs/lab/round6/paper-code-mismatches.md` lines 1-40 @feb9b2842c53

```
     1> # Paper vs code mismatches to fix in the paper (from RP-158 inventory)
     2> 
     3> From the Round 6 planning session, 2026-12-03. Source: `docs/lab/round6/inventory.md` (pinned f008bc68; the lines
     4> below were re-read on branch claude/research-round6-plan-582249 after merging origin/main 7d54b2d0). These are
     5> paper-side fixes for the research lead (`docs/lab/paper/`, which this session does not edit). Where the code, not
     6> the paper, should change, the item is also planned as a Round 6 feature (R6 theme in brackets).
     7> 
     8> ## A. Paper statements the code contradicts
     9> 
    10> 1. **C18 (claim, node, preregistration RQ18):** the paper says there is no album layer in the product. There is:
    11>    `src/composer/album.cpp`, `src/composer/album_metrics.cpp`, `midigenesis_ws album` (`src/cli_ws/ws_cli.cpp:994-1001`),
    12>    tests and fixtures under `tests/fixtures/album/` (MG-629/630, merged, ledger pending). RQ18 is no longer blocked by
    13>    software: shared bible vs independent songs vs shuffled order can run offline at 0 USD. Also say: palette and
    14>    harmonic signature are stored and validated but never checked (`album.cpp:266-284`); one fixed arc template
    15>    (`classic-v1`), so order profiles are not user-chosen; no album duplication screen. [T13]
    16> 2. **C12-R3 "automatic resend only for rate limits":** the durable retry policy classifies 500/502/503 as transient
    17>    and retries up to twice (`src/workspace/retry_policy.cpp:60-63`, `:94`; `include/midigenesis/workspace/retry_policy.h:45`).
    18>    Its runner `runWithRetryPolicy` has no caller in `src/` (tests only). Either say "on reachable paths" or engineering
    19>    removes it. [T9]
    20>    Status: fixed on main at dde52f17 (2026-12-04 UTC; merged 2026-12-03 19:05 -05:00): an uncertain outcome
    21>    (HTTP 500, 502, 503, 408, client timeouts, 504) is sent once and then held for the person (the MG-341 decision),
    22>    in both the shipped classifier (`src/ai/resilience.cpp`) and the workspace retry policy
    23>    (`src/workspace/retry_policy.cpp`, `include/midigenesis/workspace/retry_policy.h`); only rate limits, and an
    24>    unresolved host name before sending (proven unsent), are resent automatically. The paper keeps the pinned-build
    25>    description (manuscript Section 3.4, Appendix E.4) and lists the change in Appendix A.
    26> 3. **C11 "pinned versions only":** the Claude connect step picks the newest Opus available to the key
    27>    (`src/ai/claude_connect.cpp:229-245`). The audit has no requested-vs-served model check. Narrow the wording to
    28>    "versions recorded" or wait for a pin option. [T9]
    29>    Status: fixed on main at dde52f17 (2026-12-04 UTC): an optional pinned Claude model in the provider settings is
    30>    used as is; connect fails with `connect.pinned_unavailable` when the key cannot use it and never falls back to
    31>    another model (`src/ai/claude_connect.cpp`); the audit writes `requested_model` when the served model id differs
    32>    (`include/midigenesis/ai/audit.h`, `kAuditRecordOptionalFields`). Manuscript Appendix A.
    33> 4. **C20 "recorded (what was sent and received)" vs C09:** by default the provider audit stores hashes and the musical
    34>    result; transcripts are off (`include/midigenesis/workspace/transcripts.h:40`, `src/workspace/transcripts.cpp:64`).
    35>    C09's wording matches the code; C20 should say "hashes and musical results recorded; full prompts and replies only
    36>    with opt-in transcripts".
    37>    Status: fixed on main at 791e516d (2026-12-03): `kAuditRecordFields` and `kAuditTranscriptFields`
    38>    (`include/midigenesis/ai/audit.h`) list the exact default and opt-in transcript fields, documented in
    39>    `docs/guides/privacy-security.md` ("Recorded fields") and checked by CTest `docs.audit_fields`; the paper now says
    40>    LLM calls are recorded by default as hashes and musical results, text only with opt-in transcripts (manuscript
```
[passage cut at 40 lines]

### Candidate items

**A. MG-746** Album near-duplicate guard with intended-reuse exemption

- Scope: Pairwise and section-level near-duplicate guard across an album, built only from the one detector library: the R6-219 representations (resemblance and containment), the R6-008 originality screen as the whole-track near-literal detector and R6-019 fingerprints; occurrences of bible motifs located by R6-099 are masked before comparison so intended reuse is not counted; a provisional threshold per representation; the report names detector, representation, threshold and masked spans; exposed as `midigenesis_ws studio album duplicates --json` and usable as a selection guard
- Acceptance: Planted transposed, re-rhythmed, re-voiced and section-transplanted copies are flagged on the right pair and span; songs sharing only bible motifs are not flagged; threshold and detector appear in every report; the guard contains no n-gram or fingerprint code of its own (source check); `ctest --preset windows-msvc-release -R "^(core\.r6_album_dup_guard|core\.r6_album_dup_mask|cli\.r6_album_duplicates)"` passes

**B. MG-667** Registry-wide metric report engine and seed variance

- Scope: Own the metric engine behind every registry-wide report: a Qt-free mg_core API that evaluates every registered metric (118 on 1e7fa694; Round 5 mismatch item 13 widens the legacy `midigenesis analyze` output, so this feature builds on that output instead of a 39-metric list) with its family and unknown status, and a seed-variance aggregation that regenerates N seeds for a generator spec and reports per-metric mean, SD and a percentile bootstrap interval. The only new command is `midigenesis_ws studio analyze seeds --spec <generator spec> --n N --json` (R6-061 conventions; file src/cli/studio_analyze_seeds.cpp, collected by the studio_*.cpp glob). `studio analyze --all` is not built here: R6-069 exposes this engine in the studio family (one implementation, no second `analyze --all`); the legacy `midigenesis analyze` stays unchanged
- Acceptance: The engine reports every metric in the registry (count equals registry size); `studio analyze seeds --n 5` output is byte-identical across two runs; unknown values are labelled, never zero; no `analyze --all` code path exists outside this engine; `ctest --preset windows-msvc-release -R "^(core\.r6_registry_report|core\.r6_seed_variance|cli\.r6_studio_analyze_seeds)"` passes

**C. MG-736** Single key-estimate module with shipped and notes-only modes

- Scope: Extends the one key estimator of the product, which already has the two evidence modes on main (`estimateKey(composition, KeyEvidence)` with NotesAndFinalChord and NotesOnly, include/midigenesis/analysis/analysis.h, b95cdac8): `mg::analysis::estimateKeyWith(composition, KeyOptions)` with `mode = shipped | notes_only` mapping byte-identically onto those two KeyEvidence values and `profile = kk | temperley | as` (Krumhansl-Kessler, Temperley 1999, Albrecht-Shanahan 2013; published values entered with their source) and duration weighting. Its two deviations from pure pitch-class counting are documented parameters: `bass_weight` (2.0 in both modes by default, as shipped; it reads the track role, not the chord map; 1.0 selectable) and `final_root_boost` (x1.25 on the pitch class of the last chord-map root; shipped mode only, absent in notes_only). `estimateKey` (src/analysis/analysis.cpp) becomes a wrapper for the shipped mode with byte-identical results. The mode is selectable by every caller; the adherence instrument keeps calling KeyEvidence::NotesOnly directly and does not wait for this feature (lead decision D4: off the critical path); cadence checks call the same module, so no second key estimator exists
- Acceptance: The shipped mode returns exactly estimateKey's result on every existing golden and on the R6-004 songs; changing only the chord map leaves the notes_only result byte-identical; each profile set reproduces the published profile values; bass_weight and final_root_boost appear in every result's metadata; no existing metric value or golden changes; `ctest --preset windows-msvc-release -R "^(core\.r6_key_modes|core\.r6_key_shipped_equivalence|core\.r6_key_notes_only_ignores_chords)"` passes

**D. MG-673** TENSION and CADENCE realisation

- Scope: Realise the TENSION curve (density, register, dynamics) and CADENCE targets at phrase and section ends, or flag the field as declared-not-realised; engines receive position-in-form cues
- Acceptance: Realised tension curve correlates with the declared curve above the frozen threshold on fixtures; cadence targets are met at declared ends; unrealised fields are flagged; `ctest --preset windows-msvc-release -R "^(core\.r6_tension_realised|core\.r6_cadence_realised)"` passes

**E. MG-653** Parameter integrity: density, energy and integer checks

- Scope: Reject or round-and-warn fractional values where only integers act (no silent truncation); remove the 0-0.5 drum energy dead zone or document it as a step; expose a velocity parameter; parameter changes that have no effect are reported. The new src/cli/param_parse.cpp is appended to the explicit `add_executable(midigenesis ...)` source list in src/CMakeLists.txt; `midigenesis` still links exactly mg_core
- Acceptance: Fractional input yields a warning or error, never silent truncation; energy 0.1 and 0.4 differ; tests pass; `ctest --preset windows-msvc-release -R "^(core\.r6_energy_response|cli\.r6_param_integrity)"` passes

**F. MG-650** Claims-code alignment: README, guides and spec text

- Scope: Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Round 4 as pending with 610 records; update the status paragraph and add governance.r6_readme_status, which compares the README round name and record count with .autonomy/ledger.json (RP-168 N6); (2) README.md:13-14 says networking is off until a mode is chosen, while src/qt/local_detect.cpp:33 allows a loopback probe when AI settings open; the README states 'no outbound connection; opening AI settings checks only this computer' and the check reads probeAllowed's allowed triggers (RP-168 N8); (3) docs/guides/engines.md:74-77 calls the randomness 'platform-independent' and the MIDI byte-identical, but the generators call std::sin/exp/pow/log; the guide scopes the claim to the same build (compiler, flags) and points to the E01 census and mismatch item 16 for cross-compiler results (RP-168 N5); (4) specs/215-mg-215-genre-specialist/spec.md:17 still defines tempo as met or missed by the hard range while the code is soft (872a6615); an amendment note in that spec states the soft ranges with the commit (RP-168 item 5)
- Acceptance: governance.r6_readme_status fails on a planted README with a stale round or count and passes on the updated one; the README loopback sentence names only the triggers probeAllowed allows; engines.md no longer says platform-independent without the same-build scope; spec 215 carries the soft-range amendment with commit 872a6615; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_readme_status|docs\.r6_readme_loopback_wording|docs\.r6_engines_determinism_scope|docs\.r6_spec215_soft_tempo)"` passes

**G. MG-724** Machine-readable MGL text grammar generated from the parser

- Scope: Publish the complete MGL version 1 text grammar (plan and patch languages) in two forms generated from one Qt-free production table in mg_core: ISO 14977-style EBNF (docs/mgl/grammar/mgl-1.ebnf) and a JSON grammar (`midigenesis.mgl.grammar.v1`: productions, terminals with lexical patterns, singleton and repeat limits, keyword list, the diagnostic code each production can raise, the AST node it builds, and the schema revision); a conformance test ties the table to the lexer and parser so the grammar cannot drift: every keyword the lexer accepts appears in a production, every production is exercised by at least one sentence that parses, and the MG-149 contract EBNF is superseded by a pointer to the generated file
- Acceptance: Keyword coverage 51 of 51 (today 31 of 51 in the MG-149 EBNF); one parsing sentence per production; the generated files are byte-identical to the committed ones (stale check); the JSON grammar validates against its own schema; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_grammar_export|core\.r6_mgl_grammar_conformance|governance\.r6_mgl_grammar_fresh)"` passes

**H. MG-671** Recurrence ceilings and guards on campaigns

- Scope: Implement the recurrence upper bound the plan promises (alarm when exact recurrence exceeds the plan ceiling) and apply the MCP evolution guards to campaign and staged campaign; the legacy command gains `midigenesis campaign ... --guard on|off` (default on; off is the unguarded arm of E10, RP-169 U5) and its JSON reports {selected, ceiling, flagged[]} with the guard state
- Acceptance: A campaign that raises exact recurrence past the ceiling is flagged and not selected; guards run on all evolution paths; `--guard off` selects without the guards and says so in the JSON, `--guard on` equals the default; `ctest --preset windows-msvc-release -R "^(core\.r6_recurrence_ceiling|core\.r6_campaign_guards|cli\.r6_campaign_guard_flag)"` passes

**I. MG-669** Originality screen as a product command

- Scope: Run the near-literal screen (the existing screenOriginality, default threshold 0.35) from `midigenesis_ws studio screen --json` (R6-061 conventions; no `midigenesis` alias in Round 6), MCP and GUI export; gives screenOriginality (src/analysis/analysis.cpp:623) its product caller (claims-code item 8, RP-168); reports detector name and version, threshold, compared sources with their declared provenance label (stored, not discarded), and states that it is a near-literal screen, not an overlap-risk assessment
- Acceptance: Report always contains detector, version, threshold and source labels; identical input yields a hit, transposed input is reported per the documented rule; `ctest --preset windows-msvc-release -R "^(core\.r6_screen|cli\.r6_studio_screen|mcp\.r6_screen)"` passes

**J. MG-668** Adherence instrument in the studio CLI and MCP

- Scope: Ship `midigenesis_ws studio adherence --brief <json> --plan <mgl> --score <file> --json` (R6-061 conventions; no `midigenesis` alias in Round 6: `midigenesis` keeps only its legacy commands and links exactly mg_core) and MCP `evaluate_adherence`: plan vs brief (tempo, metre, key, length, sections), score vs plan per field, realised-key estimate as a separate non-circular check, chord fit per track; per-field pass/fail plus margin. Both wrap the existing public mg_core API: promptAdherence (include/midigenesis/analysis/analysis.h) and evaluateStructureAdherence (include/midigenesis/analysis/structure_adherence.h); Round 5 (c6c4fc05, mismatch item 11) already made brief adherence reachable from the CLI and MCP (`evaluate.adherence`, MCP tool count 76) and announces a plan TEMPO/METER that diverges from the brief, so this feature extends that route with the studio command, per-field margins and the score-vs-plan check, and adds no second MCP tool when the existing one can carry the new fields. The realised-key check calls the existing `estimateKey(composition, KeyEvidence::NotesOnly)` (include/midigenesis/analysis/analysis.h, on main since b95cdac8, already used by src/analysis/structure_adherence.cpp), so no key estimator is built here; the default `KeyEvidence::NotesAndFinalChord` value (bass weighted 2.0 plus a 1.25 boost on the last chord-map root, so it reads the chord map) is reported beside it as `shipped`
- Acceptance: Planted mismatches (tempo, key, section count, chord) are each reported on the right field; the realised-key check uses KeyEvidence::NotesOnly, never the declared field and never the chord-root boost (changing only the chord map leaves it unchanged); the shipped estimate is shown separately and labelled; `ctest --preset windows-msvc-release -R "^(cli\.r6_studio_adherence|mcp\.r6_evaluate_adherence|core\.r6_adherence_planted)"` passes

**K. MG-657** Pinned model id in audit and run records

- Scope: Pinning an exact Claude model id is merged on main (selectPinnedModel and ClaudeConnector::setPinnedModel in src/ai/claude_connect.cpp, commits 46b50a0f and dde52f17), so this feature only closes what remains: the pinned id, the pinned/newest selection reason and any capability probe result are written into every audit record and into the run records the studio CLI emits, and a test proves no call uses another model when a newer one is listed; when no pin is set the default (newest Opus, src/ai/claude_connect.cpp:229-243) is announced before the first call ('model not pinned; using <id>') and recorded as `selection: newest` (claims-code item 3, RP-168)
- Acceptance: Pinned id used for every call; no silent change when a newer model appears; an unpinned run prints the announcement and records `selection: newest`; `ctest --preset windows-msvc-release -R "^(core\.r6_pin_model)"` passes

**L. MG-809** E52 key-estimation accuracy, agreement and chord-map circularity

- Scope: Run E52 through the R6-002 runner calling only `midigenesis_ws studio theory key` in notes_only and shipped modes with three profile sets and both bass weights, plus the frozen reference key finder, on the 4,320 R6-176 key passages and the contradiction cases. It runs before any experiment that cites the realised-key check
- Acceptance: Registered analysis ran; result recorded (including null or contrary) with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e52)"` passes; done when the registered analysis of E52 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**M. MG-647** Objective-conflict diagnostic, Chebyshev ranking and unknown policy

- Scope: Before Pareto ranking report pairwise objective conflict (Kendall tau over the pool) and front size; add Chebyshev scalarisation and a weight sweep as selectable rankers; one documented policy for unknown values used by every ranker, with the missingness rate reported
- Acceptance: Known pools give expected tau and fronts; all rankers use one unknown policy; missingness rate printed; `ctest --preset windows-msvc-release -R "^(core\.r6_objective_conflict|core\.r6_chebyshev|core\.r6_unknown_policy)"` passes

**N. MG-678** Requested-form completion check, cap-hit counters and retry alignment

- Scope: Count cap hits per call class; check a whole multi-call plan against the role's share up front; after a normally ended plan compare delivered sections, length and tempo with the brief. Retry alignment is already merged on main (merge dde52f17: 5xx and timeouts are held for the person, automatic resend only for rate limits, src/workspace/retry_policy.cpp), so this feature adds a regression test for it and no retry change
- Acceptance: Counters increment on mock cap hits; precheck refuses an over-share plan; incomplete form flagged; `ctest --preset windows-msvc-release -R "^(core\.r6_cap_hits|core\.r6_plan_budget_precheck|core\.r6_requested_form)"` passes

**O. MG-665** Lossless decompile of same-pitch overlapping notes

- Scope: src/mgl/decompiler.cpp today drops a note that overlaps an earlier note of the same pitch on the same track and reports `mgl.decompile.overlap` (X8: 8 notes lost in 2 of 183 recorded plans). Decompile such notes without loss: the overlapping note goes to an overflow lane of the same track (a sibling TRACK with the same instrument and role, named `<track>_overlap`), so compile(decompile(x)) has the same note events as x; `mgl.decompile.overlap` becomes a note naming the overflow lane instead of a drop. If engineering lands an equivalent fix first, this feature reduces to its tests
- Acceptance: The two X8 plans with overlaps roundtrip with identical note events; a planted same-pitch overlap fixture roundtrips identically; all existing decompile tests pass unchanged or with an explicit version note; `ctest --preset windows-msvc-release -R "^(mgl\.r6_decompile_overlap_lossless|mgl\.decompile)"` passes

**P. MG-682** Located repair and resample strategies for the loop

- Scope: Two revision strategies at matched budget with a configurable round limit, used by the R6-091 loop and compared in E29 (E21 is merged there as ablation R): located repair (re-realise only the located track, section or bar range with a new seed and re-check) and resample (re-realise the whole song with a new seed); per-round constraint satisfaction is recorded. Self-critique is removed with E21: without a model it has no content
- Acceptance: Both strategies run at the same evaluation budget on scripted failed-constraint cases and record per-round curves; located repair changes nothing outside the located span (hash check); tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_revision_arms)"` passes

**Q. MG-695** Album checks: palette, signature, arc baseline and order profiles

- Scope: Check the declared album palette and harmonic signature on realised tracks (today album.cpp:266-284 only validates and stores them and album_metrics.cpp never reads them; claims-code item 1, RP-168); arc check reports a shuffled-order baseline distribution; more than one arc template (album.cpp:254 accepts only `classic-v1`) and order profiles selectable (not one hard-coded arc); cross-track duplication screen with a stated threshold
- Acceptance: Palette violations flagged; arc report shows observed vs shuffle percentile; duplication threshold reported; `ctest --preset windows-msvc-release -R "^(core\.r6_album_palette|core\.r6_album_arc_shuffle|core\.r6_album_dup_screen)"` passes

**R. MG-744** Prompt key-parser fix merge (pre-freeze parser input)

- Scope: Merge the existing branch fix/r5-prompt-key-parser (commit 4effd7d0, MG-064: the prompt compiler reads the stated key of all 30 MG-286 tuning prompts instead of 18, a bare tonic is major unless m or min follows, an unstated key prints 'key not stated; using <key> (default of preset X)'; the MG-286 benchmark stays pinned to PromptKeyGrammar::Round1) into the feature branch, resolve every conflict with main in one merge commit, keep its tests green, and record the tempo branch decision: fix/r5-prompt-tempo-parser (e0ccb5c0) holds only the red phase (failing tests, no implementation), so it is recorded as `excluded` with that commit; the record docs/lab/engineering/rounds/round6/parser-inputs.json (key: merged with the merge commit; tempo: excluded with e0ccb5c0) is what R6-230 copies into evidence-build.json. This feature owns the merge so that R6-230 never waits for a person
- Acceptance: after the merge 4effd7d0 is an ancestor of the feature branch; the four named tests from the branch pass; the MG-286 benchmark tests that pin PromptKeyGrammar::Round1 still pass unchanged; parser-inputs.json records the key merge commit and the tempo branch as excluded with e0ccb5c0; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.prompt_key|cli\.prompt_key_bare|cli\.prompt_key_default|cli\.prompt_key_flat)"` passes

**S. MG-648** Package export fidelity report

- Scope: Every export lists what it dropped (tempo changes, key changes, within-chord duration differences, duplicate pitches, same-pitch overlaps) in a sidecar report and the UI; structure check runs on bundles
- Acceptance: Planted drop cases each appear in the report; no export silently drops; `ctest --preset windows-msvc-release -R "^(core\.r6_export_drop_report|cli\.r6_export_report)"` passes

**T. MG-655** Note-level section locks and declared scope

- Scope: Section locks protect notes on every path (whole-score commits, agent proposals, selective merges); commits declare their scope and are refused when notes outside it change; dropped clashing notes are reported. Lock enforcement lives in src/workspace/service.cpp (commit path) and src/workspace/selective_merge.cpp (merge path), both over the lock types in include/midigenesis/core/region_locks.h; scope checking goes into the new file src/workspace/scope_check.cpp called from both
- Acceptance: A whole-score commit changing a locked section's notes is refused; out-of-scope changes refused; tests pass; `ctest --preset windows-msvc-release -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)"` passes

**U. RP-105** Evidence C17-R4: Because tonal-tension contours can be targeted while rhythm and length are held fixed by a

- Scope: Evidence C17-R4: Because tonal-tension contours can be targeted while rhythm and length are held fixed by a
- Acceptance: Raise C17-R4 from 2 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 1 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**V. MG-645** Build provenance in manifests and per-revision engine version

- Scope: Record compiler full version, /fp mode, build type and engine version on every committed workspace revision (not only per workspace) and print them, together with the source commit (captured at configure time with `git rev-parse HEAD`, suffixed `-dirty` for a modified tree and `unknown` outside git; evidence builds configure fresh, so it is exact there) and the Qt flag (MIDIGENESIS_BUILD_QT), from `--version --json` of every CLI that the R6-002 runner and the R6-230 `--bin-root` check call (midigenesis, midigenesis_ws and midigenesis_ws_mcp here, through one Qt-free helper; R6-061 gives midigenesis_studio_core the same flag with the same helper; RP-169); every reproduce and export manifest carries them. `midigenesis` lists its sources explicitly (`add_executable(midigenesis cli/main.cpp cli/mgl_cli.cpp cli/judge_cli.cpp cli/listen_cli.cpp)` in src/CMakeLists.txt), so this feature appends src/cli/version_cli.cpp to that list; the existing link check (`midigenesis` links exactly mg_core) stays unchanged
- Acceptance: Each new revision stores compiler, /fp, build type and engine version; old revisions read as `unknown` without migration errors; `midigenesis --version --json`, `midigenesis_ws --version --json` and `midigenesis_ws_mcp --version --json` print the same four fields plus the source commit and the Qt flag; a tree configured with uncommitted changes reports the `-dirty` commit; `ctest --preset windows-msvc-release -R "^(core\.r6_revision_provenance|cli\.r6_version_json)"` passes

**W. MG-677** Audit telemetry fields and audit export

- Scope: Main already records per-call latency and the raw stop reason (audit format v2, merge 791e516d) and cache creation and read tokens (src/ai/audit.cpp); this feature adds only what is still missing: runtime, weight format and quantisation for local models, and an export of the audit as redacted JSON lines with a per-configuration summary table, reachable as `studio audit export --out F` (RP-169 U7; result {calls[{provider,class,stop_reason,tokens,usd,millis}]}, content-free and sorted; JSON output (R6-061 envelope) and exit codes from the one R6-061 table (0 ok, 2 usage, 3 io; verdicts in result.outcome))
- Acceptance: New fields present for mock calls; export contains no prompt text or credentials; `studio audit export` gives byte-identical output twice and exits 3 on an unwritable path; `ctest --preset windows-msvc-release -R "^(core\.r6_audit_fields|cli\.r6_audit_export)"` passes

**X. MG-660** Tool-result redaction and loopback-bind check

- Scope: Apply redaction and the turn cap to tool-result text; warn when a local model server listens on a non-loopback address, and make src/ai/consent_policy.cpp check the resolved bind address instead of trusting the profile kind (claims-code item 9, RP-168); audit allowlisted and user-added hosts for relay endpoints
- Acceptance: Planted secrets in tool results are redacted; non-loopback bind raises a warning; `ctest --preset windows-msvc-release -R "^(core\.r6_tool_result_redaction|core\.r6_loopback_bind_check)"` passes

## K06

### Source passage

`docs/lab/engineering/rounds/round7/equivalence/e43.md` lines 1-40 @feb9b2842c53

```
     1> # E43 equivalence record (MG-935, Round 7 M2)
     2> 
     3> E43 (known-groups and graded sensitivity of metrics to their constructs, MG-800, R6-148) moved from
     4> `scripts/experiments/e43/analysis.py` (384 lines) to a step list of about 80 lines plus the C++ analysis
     5> `mg_evidence entry analyze --entry E43` (tools/evidence/entries/e43.cpp), which rebuilds the per-song level records
     6> with the MG-929 level summary module (include/midigenesis/analysis/level_summary.h, the code behind `studio validity
     7> levels --summary rho` and `studio lab check-set`). Constants and deviations have one source:
     8> `mg_evidence entry describe --entry E43`. The proof is CTest `research.r7_equiv_e43` (tests/r6/e43/test_e43_entry.py);
     9> the old test `research.r6_e43` runs its assertions on the oracle export.
    10> 
    11> - Oracle: `mg_evidence equiv export --old-rev 1395999ceec5cc5b124f955e6901a96210a1b142 --path scripts/experiments`
    12>   (main before the wave-2 rewrite; CTest fixture `evidence.r7_oracle_wave2`, env `MG_R7_ORACLE`). MG-909's
    13>   `research.r7_helpers` reads the old e43 `clean`/`write` from the same export.
    14> - Inputs: P and D/S only. P: the simulated studio of the old test (12 placeholder stand-in holdout songs, 24
    15>   placeholder main-set songs, planted level-set manifest). D/S: two development genre songs (tests/fixtures/mgl/genres)
    16>   planted as main-01/02 and two more as the synthetic stand-in holdout (unsealed in the MG-776 layout by
    17>   tests/r6/holdout/standin.py). Never registered mode on real inputs, never the real holdout or its backup. No statistic
    18>   computed on S inputs appears in this record.
    19> 
    20> ## Inputs and classes
    21> 
    22> | Class | Input | Comparison |
    23> |---|---|---|
    24> | P | the old test's simulated cases: respond (support), contrary, null (permuted levels on songs 7-12), no holdout list, a sealed holdout, a level-set mismatch, a crashed song (song-03 at the second seed), the fallback (sign test), and a registered run (crash plus mismatch) that writes the C13 raw table | the oracle `analyze` and the step list on two runner contexts (tests/r6/runner/entry_sim.py: the runner's Context with the old Sim as the studio; every call recorded as the MG-909 listing and files); `entry_sim.compare` == [] over the result (`overrides` aside), songs.json, metrics.json, levels-manifest-h.json, raw.json, the exclusions and checks of the attempt log and the call log. Old RESAMPLES 200 (the old test's bound) = new override `{"RESAMPLES": 200}`; the registered case runs both at the registered 10,000 |
    25> | S | two development songs per stratum, constructs repetition and density, seed 20261203, with the slot's release `studio validity levels` | two planted roots through the repository's runner in dry mode: old = oracle text with the old test's four line edits (CONSTRUCTS, MAX_SONGS 2, SEEDS (20261203,), RESAMPLES 200); new = the step list with the same four test overrides. `mg_evidence equiv compare --class S --exclude overrides --exclude scripts_r6_sha256`; songs.json, metrics.json and levels-manifest-h.json byte for byte; the call log |
    26> 
    27> ## Per-field verdicts
    28> 
    29> | File or field | Verdict |
    30> |---|---|
    31> | result.json (every field except `overrides`), P and S | identical |
    32> | songs.json, metrics.json, levels-manifest-h.json, P and S | byte-identical |
    33> | raw.json (registered P case) | byte-identical |
    34> | exclusions and checks (attempt log), P | identical |
    35> | MG-909 call log, P and S | identical (same calls, same order) |
    36> | manifest.json `scripts_r6_sha256` | excluded: code identity (the scripts tree changed by design) |
    37> | result.json / manifest.json `overrides` | new only (test mode; excluded by name) |
    38> | attempt log `stats` lines | old only: the old script called stats.py in process (MG-706 call log); the step list calls no statistic (declared, as E59) |
    39> 
    40> No holdout song content and no absolute path appears in the S evidence (checked on both runs).
```
[passage cut at 40 lines]

### Candidate items

**A. MG-078** Harmony metrics

- Scope: Measure scale/chord alignment, dissonance and cadence according to genre and intent.
- Acceptance: Synthetic consonant and intentionally dissonant fixtures yield interpretable results.

**B. MG-818** E64 X6b metric null control and graded perturbations on varied material

- Scope: Run E64 (weight check), the X6 rerun with the controls the audit found missing: a null control (re-serialise only; no registry metric may move) and three graded perturbation strengths on the R6-004 songs, with the metrics expected to move listed before the run; scored with `studio analyze` (R6-069) and the R6-005 report
- Acceptance: Registered run ended; null-control count and graded table recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e64)"` passes; done when the registered analysis of E64 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**C. MG-079** Melody metrics

- Scope: Score contour, motif recurrence, interval distribution and phrase development.
- Acceptance: Compare purposeful motif variants to random-note fixtures without claiming taste certainty.

## K07

### Source passage

`docs/lab/engineering/rounds/round8/planning/F09-capability-layout.md` lines 5-44 @df11201c31c6

```
     5  
     6  ## 1. Scope from the plan
     7  
     8> Plan handle R8F09 (master plan §6), phase 2A, entry F05 and F08. Owner/reviewer: architecture and subsystem owners.
     9> Organize active source and tests by subsystem, remove round names, split by cohesion/coupling/churn/build impact,
    10> delete dead code only after a static, dynamic and external caller audit. Small clear functions, comments that explain
    11> musical intent. Mechanical parity, stable public ids, explicit migrations. Exit: independent beginner walkthrough,
    12> before/after outputs, include/link graph, measured build change, compatibility tests, no line quota.
    13> 
    14> Acceptance cases: R8F09-AC01 mechanical move (MGL compile, project save/export, public command behavior unchanged),
    15> AC02 dead-code proof (dynamic registration and external API searched; unresolved caller blocks), AC03 file cohesion
    16> (split a large unit; review call flow, include graph, build timing; no cycles), AC04 round names (rename by capability,
    17> historical ledger stays readable, old evidence paths in Git unchanged), AC05 beginner walkthrough (a reviewer who is
    18> not the author traces a scoped generation error), AC06 external compatibility (.mgproj/MGL/CLI/MCP ids unchanged or
    19> explicitly migrated). Old ids: 4A, 8B, 13B (§9), B01, B09..B13, L05, L06.
    20  
    21  ## 2. Current facts
    22  
    23> - Product code: `src/` has 24 subsystem folders and `include/midigenesis/` 502 headers (44,665 lines). Largest
    24>   folders: gui 279 files/49,455 lines, orchestration 105/39,795, analysis 78/29,445, cli 67/21,560 (59 flat
    25>   `studio_*` files), generators 46/15,585, mgl 37/16,067, workspace 58/15,740, mcp 38/13,767.
    26> - Tooling: `tools/repo_check` 132 files/63,411 lines, `tools/evidence` 153/49,448, `tools/ledger` 46/10,998.
    27>   Tests: 1,318 C++ files/325,788 lines.
    28> - One core library. `src/CMakeLists.txt:6-11` globs 16 modules (core, midi, theory, generators, ai, analysis,
    29>   evolution, export, mgl, orchestration, workspace, pianoroll, timeline, arrange, shell, composer) into one static
    30>   `mg_core` (`:46`). The module comment at `src/CMakeLists.txt:1-5` is stale (it omits `ai`). There are no per-
    31>   subsystem targets, so there is no enforced dependency direction between, say, generators and orchestration.
    32>   The Qt-free rule is enforced by a configure-time link check and `governance.qt_free_core` (CLAUDE.md).
    33> - Round names in active paths: none in `src/` or `include/` file names. 14 in `tools/repo_check/checks/`
    34>   (`r6_274_text.h` .. `r6_284_util.h`, `round3_*.cpp` .. `round6_migration.cpp`). Tests: 3,250 files under `tests/r6`,
    35>   96 under `tests/r7`, 22 `tests/*.cmake` files named `round3_*`..`round5_*`/`r6_*`, targets `mg_r6_testkit`
    36>   (`tests/r6/corpus/testkit.cmake:6`) and `r7_entry_cases` (`tests/r6/r7/entry_cases.cmake:5`), 196 CTest names
    37>   `governance.r6_*`/`r7_*`. 46 symbol-level `r6`/`r7` hits in src/include.
    38> - Comments: 17,879 comment lines in src/include; 6,473 lines carry an `MG-NNN` id; about 702 comment lines point at
    39>   docs/ or specs/ paths. Many comments record history (which MG added what) rather than musical intent.
    40> - Hotspot translation units (lines): `src/theory/fixtures_v1.cpp` 3,795; `tools/repo_check/checks/round6_migration.cpp`
    41>   2,361; `src/workspace_qt/sqlite_store.cpp` 2,234; `src/gui/studio_shell.cpp` 2,138; `src/gui/mainwindow.cpp` 2,087;
    42>   `tools/ledger/round.cpp` 1,758; `src/cli_ws/ws_cli.cpp` 1,713; `src/workspace/service.cpp` 1,436;
    43>   `src/gui/panels.cpp` 1,378; `src/mgl/parser.cpp` 1,338.
    44> - Bytes that must not change: workspace schema SQL files are sha256-pinned (`src/workspace/schema.cpp:39-47`) and
```
[passage cut at 40 lines]

### Candidate items

**A. MG-764** Diversity-preserving candidate selection

- Scope: Selection keeps a small archive (default 4) of candidates that are both feasible-first and musically distinct instead of one greedy best: candidates are ordered by satisfied hard constraints, then admitted by maximal marginal relevance with musical distance from the one detector library (R6-019 all-voices fingerprints, src/analysis/diversity.cpp Jaccard; no own fingerprint code) rather than RMS distance in objective space; the loop repairs from the archive's best and keeps the others as fallbacks; a guard rejects candidates whose recurrence rises past the ceiling (R6-012) so search cannot buy satisfaction by looping material
- Acceptance: On constructed pools the archive holds distinct candidates (pairwise Jaccard below the stated threshold) and always includes the best feasible one; a planted exploit candidate (constraints met by verbatim looping) is rejected by the guard; greedy mode is a flag for the E29 ablation; `ctest --preset windows-msvc-release -R "^(core\.r6_auto_select_archive|core\.r6_auto_select_guard)"` passes

**B. MG-1029** F09-b Product target split and moves of analysis, midi, export, ai

- Scope: product target split (mg_core link order and self-registering tables tested); mechanical moves of analysis, midi, export, ai; external compatibility. Handle F09-b; group G7 (Wave 2). Start: PRE. Files: src/CMakeLists.txt targets, src/{analysis,midi,export,ai}, include/midigenesis/. Shared files: S6. Draft predecessors: MG-1028, MG-1013, MG-1009
- Acceptance: R8F09-AC01, AC03, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**C. MG-1090** F22-3 Scripted DAW edit and reimport compare

- Scope: scripted edit (MIDI_SetNote), host export or owner step, reimport and delta compare. Handle F22-3; group G20 (Wave 4). Start: WIN (DAW host). Files: tools/daw/reaper_import_check.lua, cmake/owner/*.cmake. Shared files: S10. Draft predecessors: MG-1089
- Acceptance: R8F22-AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each

## K08

### Source passage

`docs/lab/eng-support/bug-audit/area-2-workspace.md` lines 152-161 @feb9b2842c53

```
   152  - Why not verified: needs a studio test with a lock change racing a pending edit; a single writer makes stale unlikely.
   153  - What would verify it: test_studio_shutdown case: pending edit then lock the edited track via the service, close; observable: an alert or status naming the dropped edit.
   154  
   155> ### L2-04 Library entry for two copies of one song mixes their facts
   156> - Suspicion: `library list` on a clean copy and a killed copy with the same identity shows one `[ambiguous]` entry with `versions 16, branches 9` (the killed copy's counts) and `interrupted`, without saying which copy each fact belongs to. The restore procedure (workspace-format.md step 7) creates exactly this situation.
   157> - Why not verified: copies made with `cp`, not through the studio restore.
   158> - What would verify it: restore a backup as a new workspace, edit one copy, `library list`; check whether counts/marks are per location.
   159  
   160  ## Environment notes
   161  - Qt test programs print nothing on success; each named test was run alone and exited 0: mg_studio_tests test_studio_autosave, test_studio_shutdown, test_studio_checkpoint, test_studio_recovery, test_studio_disk_fault, test_document_workspace, test_studio_restore; mg_qt_tests test_workspace_lock, test_workspace_crash, test_workspace_disk_faults, test_workspace_atomic, test_workspace_powerloss, test_workspace_archive, test_workspace_archive_import, test_workspace_restore.
```

### Candidate items

**A. MG-334** Library integration

- Scope: Index workspace IDs, recent projects, versions and interrupted sessions
- Acceptance: Index can be rebuilt without loss of songs; moved projects resolved safely

**B. MG-118** Project library

- Scope: Search, sort, tag, favorite, audition and export compositions from SQLite.
- Acceptance: Large fixture query and migration tests; deletes require explicit confirmation.

## K09

### Source passage

`docs/lab/round6/tools/blocks/a11_claims_alignment.py` lines 1-40 @feb9b2842c53

```
     1> """Round 6 design block A11: claims-code alignment and stable goldens (RP-171 extra scope).
     2> 
     3> Sources: docs/lab/eng-support/claims-code-delta.md (RP-168), cli-scriptability.md (RP-169) and golden-churn.md (RP-170).
     4> Round 5 was frozen by the owner on 2026-12-03, so the open engineering items of those audits move into Round 6 here.
     5> Folded into existing features instead of new ones: item 1 (album palette, signature, arc templates) into R6-056,
     6> item 3 (default model announced) into R6-044, item 8 (screenOriginality product caller) into R6-008, item 9
     7> (loopback bind) into R6-047; the CLI items U1-U7, `--version --json`, byte-stable workspace JSON, the unified exit
     8> table and the Qt deployment into R6-003, R6-011, R6-012, R6-014, R6-043, R6-061, R6-200 and R6-201. Items 10, 11,
     9> 12, 13, 15 and 23 are done or finishing in Round 5 (11/12 in c6c4fc05) and get no feature.
    10> """
    11> from r6_features import F, PH, THEMES, R
    12> from r6_themes import th, OFF
    13> 
    14> PH.update({"AE": "Round 6 claims-code alignment and stable goldens"})
    15> THEMES.update({"T32": "Claims-code alignment"})
    16> 
    17> th("T32", "C10-R1, C11-R2, C13-R1, C16-R1, C18-R1, C19-R1, C20-R1",
    18>    "User-facing statements (README, guides, usage text, header comments, historical spec text) say what the shipped code "
    19>    "does, and a governance check keeps the README status in step with the ledger.",
    20>    "A statement the RP-168 audit listed still differs from the code after the round, or the README status check passes "
    21>    "while the README and the ledger disagree.",
    22>    "The RP-168 audit on origin/main 1e7fa694 (items 1, 3, 5, 8, 9 and findings N5, N6, N8, N9, N10) as the baseline list.",
    23>    OFF, "Round 5 is frozen; the remaining claims-code gaps are small and user-visible, and the paper cites several of "
    24>         "these statements.",
    25>    "Support: the paper may quote the README and guides as current. Null: not applicable (alignment features). "
    26>    "Contrary: a statement cannot be aligned and is narrowed in the paper by the research lead.")
    27> 
    28> F(247, "Claims-code alignment: README, guides and spec text", "AE", [R + "001"], "T32", "research-only", "offline",
    29>   ["C16-R1", "C20-R1", "C10-R1"], [],
    30>   ["README.md", "docs/guides/engines.md", "specs/215-mg-215-genre-specialist/spec.md", "tests/r6/claims_docs/"],
    31>   "Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe "
    32>   "Round 4 as pending with 610 records; update the status paragraph and add governance.r6_readme_status, which "
    33>   "compares the README round name and record count with .autonomy/ledger.json (RP-168 N6); (2) README.md:13-14 says "
    34>   "networking is off until a mode is chosen, while src/qt/local_detect.cpp:33 allows a loopback probe when AI settings "
    35>   "open; the README states 'no outbound connection; opening AI settings checks only this computer' and the check "
    36>   "reads probeAllowed's allowed triggers (RP-168 N8); (3) docs/guides/engines.md:74-77 calls the randomness "
    37>   "'platform-independent' and the MIDI byte-identical, but the generators call std::sin/exp/pow/log; the guide scopes "
    38>   "the claim to the same build (compiler, flags) and points to the E01 census and mismatch item 16 for cross-compiler "
    39>   "results (RP-168 N5); (4) specs/215-mg-215-genre-specialist/spec.md:17 still defines tempo as met or missed by the "
    40>   "hard range while the code is soft (872a6615); an amendment note in that spec states the soft ranges with the commit "
```
[passage cut at 40 lines]

### Candidate items

**A. MG-652** Process tooling: pre-merge freshness, ledger lint, per-area test lists, spec freeze

- Scope: Engineering process tooling from RP-167 (docs/lab/eng-support/process-friction.md), without P3 (source registers, an engineering chore): (P1) scripts/premerge_check.py compares each recorded feature's spec, plan and checklist blob hashes on a branch with those at its ledger `source_revision`, refuses the merge when a gated spec changed, lists checklists that still contain `- [ ]`, and runs in under 10 s; `agent_slot.ps1 -Release` runs it before a slot is released, so it is part of the lead's merge step without a manual call; (P2) `ledger.py lint` flags a pass-to-non-pass transition without a `notes` reason, an attempts increase without a gate run id and a pass feature whose spec directory changed after `source_revision`, and `speckit_feature.py` writes `started_utc` when it binds a feature; (P4) tests are registered in per-area `tests/<area>/CMakeLists.txt` files that the top-level tests/CMakeLists.txt only includes, generated files (the UX inventory, feature evidence, owner review, golden fixtures) are regenerated after a merge and never resolved by hand, and premerge_check.py prints a batch merge order with golden-touching branches last; (P5) a gated spec stays byte-identical and later amendments go into specs/<feature>/amendments/NNN.md, referenced in the ledger notes; the rules are written in docs/lab/engineering/rounds/round6/process-rules.md. Scheduled in the same early batch as the stable-goldens feature; every later build feature that edits tests/ registers its tests in a per-area list
- Acceptance: premerge_check.py exits non-zero on a replay of `f1176d624e^` (an edited gated spec) and on a planted unticked checklist item, exits 0 on a clean branch and finishes in under 10 s; `ledger.py lint` reports every planted reopen without a reason and accepts one with a reason, and a newly bound feature has a non-null `started_utc`; after the split `ctest --preset windows-msvc-release -N` lists exactly the same test names as before and the top-level tests/CMakeLists.txt holds no add_test line; the generated-files check fails on a hand-edited UX inventory and passes on the regenerated one; the merge order puts every planted golden-touching branch after the others; a planted edit of a gated spec fails governance.r6_spec_frozen_at_gate while an amendments/NNN.md file referenced in the notes passes; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_premerge_freshness|governance\.r6_ledger_lint|governance\.r6_test_lists_per_area|governance\.r6_generated_files_regenerated|governance\.r6_merge_order|governance\.r6_spec_frozen_at_gate)"` passes

**B. RP-182** Switch research-owned Round 6 plan text and tools from scripts/r6 to the flat scripts/experiments layout (main 4a585afd5): map every named existing and planned scripts/r6 path to an existing module or a minimal new flat file, regenerate the proposal, keep frozen experiment entries unchanged

- Scope: Switch research-owned Round 6 plan text and tools from scripts/r6 to the flat scripts/experiments layout (main 4a585afd5): map every named existing and planned scripts/r6 path to an existing module or a minimal new flat file, regenerate the proposal, keep frozen experiment entries unchanged
- Acceptance: specs/rp-182-experiments-paths: a mapping table docs/lab/round6/experiments-path-map.md covering every scripts/r6 path named in research-owned files; generator sources, prompts.md, ledger-proposal.json and round6-plan.md name only scripts/experiments paths outside frozen entries; frozen entry hashes unchanged (freeze check and validate_round6.py 0 errors); eng-support live paths switched; 0 unticked checklist items

**C. MG-650** Claims-code alignment: README, guides and spec text

- Scope: Align four user-facing statements with the code, each with a check: (1) README.md:48-52 and :63 still describe Round 4 as pending with 610 records; update the status paragraph and add governance.r6_readme_status, which compares the README round name and record count with .autonomy/ledger.json (RP-168 N6); (2) README.md:13-14 says networking is off until a mode is chosen, while src/qt/local_detect.cpp:33 allows a loopback probe when AI settings open; the README states 'no outbound connection; opening AI settings checks only this computer' and the check reads probeAllowed's allowed triggers (RP-168 N8); (3) docs/guides/engines.md:74-77 calls the randomness 'platform-independent' and the MIDI byte-identical, but the generators call std::sin/exp/pow/log; the guide scopes the claim to the same build (compiler, flags) and points to the E01 census and mismatch item 16 for cross-compiler results (RP-168 N5); (4) specs/215-mg-215-genre-specialist/spec.md:17 still defines tempo as met or missed by the hard range while the code is soft (872a6615); an amendment note in that spec states the soft ranges with the commit (RP-168 item 5)
- Acceptance: governance.r6_readme_status fails on a planted README with a stale round or count and passes on the updated one; the README loopback sentence names only the triggers probeAllowed allows; engines.md no longer says platform-independent without the same-build scope; spec 215 carries the soft-range amendment with commit 872a6615; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_readme_status|docs\.r6_readme_loopback_wording|docs\.r6_engines_determinism_scope|docs\.r6_spec215_soft_tempo)"` passes

**D. MG-651** Stable goldens: structural MCP oracle, one update path, pin classes

- Scope: Make golden maintenance cheap without weakening determinism (RP-170 P1-P5): (P1) the MCP stdio interop test keeps exact checks on protocol shape (ids, jsonrpc, exactly one of result or error, line count, stderr) but compares `tools/list` as the sorted tool names plus one schema digest per tool, one tool per line, and masks embedded content hashes as `@VERSION@`-style tokens (`@MODEL_REF_SHA@`, `@SCHEMA_SHA@`) checked against the header constants; (P2) one `--update-goldens` front end (scripts/update_goldens.py) regenerates every golden class from the built binaries, needs `--reason`, refuses a dirty tree or a stale build and writes a diff report (old and new hashes, changed lines or tools, reason); (P3) tests/fixtures/pins-manifest.json labels every pinned hash in tests/ and include/ as `determinism` or `behaviour`: a determinism pin changes only by adding a new version with a reason (changing one in place fails), a behaviour pin gets a property or tolerance check beside its hash; (P4) a governance check fails when a commit modifies a fixture-class file without a product change in the same commit, a `Re-pin-cause: <sha or MG id>` line or a reason entry in the fixture, with a negative self-test per allowed form; (P5) derived files read kModelReferenceSha256 (include/midigenesis/mgl/examples.h) at test time instead of copying it, so a model-reference text edit changes exactly one checked-in hash. Scheduled right after the bootstrap; every later build feature that edits files under tests/ depends on it
- Acceptance: adding a tool to a planted registry changes exactly one golden line and a planted model-reference text edit changes exactly one checked-in hash; `update_goldens.py` without `--reason`, on a dirty tree or on a stale build exits non-zero and with a reason writes the diff report; the manifest lists every hash constant in tests/ and include/ with its class and an in-place change of a determinism pin fails; the re-pin cause check flags a planted commit without a cause and accepts each of the three allowed forms; the determinism pins stay exact and unchanged: cli.mgl_compile_deterministic_midi, cli.mgl_compile_deterministic_project, cli.mgl_corpus_reproduce, cli.reproduce and core.regression_library pass with tests/fixtures/regression/library_v*.txt, the corpus midi_sha256 pins and the exact.mgl oracle in oracle.json byte-identical; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_mcp_interop_structural|governance\.r6_update_goldens_report|governance\.r6_pin_manifest|governance\.r6_repin_cause|governance\.r6_model_ref_single_source|cli\.mgl_compile_deterministic_midi|cli\.mgl_compile_deterministic_project|cli\.mgl_corpus_reproduce|cli\.reproduce|core\.regression_library)"` passes

**E. MG-755** Claims-code alignment: usage text and header comment

- Scope: Two small code statements disagree with the code: the top-level `midigenesis_ws` usage (src/cli_ws/ws_cli.cpp:109) lists album verbs without `metrics`, which :1173 implements and albumUsage lists (RP-168 N9); the comment at include/midigenesis/analysis/analysis.h:50 says metricCatalog() has at least 30 named metrics, while it has 39 and the registry holds the rest (RP-168 N10). Fix both and pin them with tests that read the implemented verb list and the catalogue size
- Acceptance: the top-level usage lists every album verb the command implements (compared with albumUsage by a CLI test); the analysis.h comment states the catalogue size that a core test asserts and names the metric registry; tests named here pass; `ctest --preset windows-msvc-release -R "^(cli\.r6_ws_album_usage_verbs|core\.r6_metric_catalog_comment)"` passes

**F. MG-1060** F14-b Reject and undo restore the exact old revision

- Scope: reject and undo restores the exact old revision; imported owned hook locked while bass/drums are generated in scope. Handle F14-b; group G14 (Wave 3). Start: PRE. Files: edit.cpp (continuation). Shared files: S13. Draft predecessors: MG-1059
- Acceptance: R8F14-AC04 (= R8F21-AC05), AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**G. MG-658** Test hardening: Round 5 requirements without a direct test

- Scope: Add the direct tests that RP-173 (docs/lab/eng-support/r5-traceability.md, audited at origin/main 44c59d65) found missing for Round 5 requirements; engineering takes tests 1 and 6 of that report as a Round 5 chore, so this feature covers the rest: (a) core.lead_rule_idempotent (MG-621 FR-020): applying the lead rule twice gives the same notes and the result is identical across two runs; (b) governance.round5_journey_record_hygiene (MG-641 FR-006, SC-005): journey records hold no wall-clock timestamp and no absolute path, and regenerating the oracles twice gives identical bytes; (c) core.judge_mock_label_everywhere (MG-631 FR-012): every judge output produced by a mock carries the mock label in each output form; (d) core.theme_recurrence_known_answers (MG-615 FR-005/006): known-answer cases for `longform.theme_recurrence` (no recurrence, exact recurrence, transposed recurrence); (e) unit.mcp_mgl_registers_bounds (MG-638 FR-009): the `mgl.registers` MCP tool refuses input over its declared size limit with its documented error; (f) known-answer tests for src/analysis/metric_expressive.cpp and metric_groove.cpp on hand-computed fixtures
- Acceptance: each named test is registered in ctest, fails once on a planted defect of the behaviour it guards (recorded in the evidence) and passes on main; no product behaviour changes; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.lead_rule_idempotent|governance\.round5_journey_record_hygiene|core\.judge_mock_label_everywhere|core\.theme_recurrence_known_answers|unit\.mcp_mgl_registers_bounds|core\.r6_metric_expressive_known_answers|core\.r6_metric_groove_known_answers)"` passes

**H. MG-703** Album motif map with chance baseline

- Scope: Per album, a map of which bible motif occurs in which song, where (section, bar), in which voice and as which occurrence type (exact, transposed, inverted, retrograde, re-rhythmed, developed via R6-016), searched in all voices (R6-019) rather than the top line only; every coverage figure is reported next to a chance baseline: the hit rate of interval patterns of the same length drawn from the song's own interval distribution (seeded, 1,000 draws), so 'motif found' means above chance; exposed as `midigenesis_ws studio album motif-map --json` (R6-061 table, R6-061 exit classes). The map is a query of the one detector library (R6-019 all-voices fingerprints and motif search, R6-016 development types); it adds no detector of its own
- Acceptance: Planted motif uses of each type in R6-004-derived albums are found with the right type and place; on songs that never used the motif the reported coverage stays within the chance band; output is byte-identical on rerun; `ctest --preset windows-msvc-release -R "^(core\.r6_album_motif_map|core\.r6_album_motif_chance|cli\.r6_album_motif_map)"` passes

**I. MG-743** Near-duplicate representations in the shared detector library

- Scope: Split from the album duplicate guard (review finding 14): add three representations to the one detector library built on the R6-019 all-voices fingerprint extraction: all-voice transposition-invariant interval n-grams, rhythm-invariant contour n-grams and onset-pattern shingles, each with exact set resemblance and containment (so a copied section inside a longer song is measurable) at whole-track and section level; every result names representation, n and version. The album motif map, the selection distance and the album duplicate guard of this block query these functions and keep no n-gram code of their own; the originality screen may call them as an optional representation
- Acceptance: R6-018 planted transposed, re-rhythmed and re-voiced copies reach resemblance 1.0 in the representation that is invariant to that transform and below 1.0 in the others; a transplanted section's containment equals its share of the host song within one n-gram; outputs are byte-identical on rerun; existing diversity.cpp results are unchanged (golden test); `ctest --preset windows-msvc-release -R "^(core\.r6_simrepr_invariance|core\.r6_simrepr_containment|core\.r6_simrepr_deterministic)"` passes

## K10

### Source passage

`docs/lab/round6/tools/blocks/a12_end_user_fixes.py` lines 26-32 @feb9b2842c53

```
    26     "Support: the paper may describe the cancel, spend, lock and draft guarantees as tested on the shipped paths. Null: "
    27     "not applicable (fix features). Contrary: a guarantee cannot be met and is narrowed in the guides and the paper.")
    28  
    29> F(252, "Start-screen connection: explain local detection, cancel restores the offer", "AF", [R + "001"], "T33",
    30    "build", "offline", ["C10-R1", "C11-R2"], [],
    31    ["src/gui/ai_connection.cpp", "src/gui/start_screen.cpp", "src/core/online_offer.cpp", "tests/gui/"],
    32    "Close RP-178 F1-01 and F1-02 (" + BA + "area-1-first-run.md). (1) StudioConnectionFlow::onDetected "
```

### Candidate items

**A. MG-062** Local LLM connection

- Scope: Implement optional Qt Network client to LM Studio OpenAI-compatible loopback endpoint with explicit user configuration.
- Acceptance: Mock server tests timeout, cancellation, schema failure and offline fallback.

**B. MG-586** Start screen

- Scope: First screen offers Compose with AI (recommended), Compose offline and Open recent, with the connection state shown
- Acceptance: New user reaches a composing state in at most 3 actions; keyboard and screen-reader accessible

**C. MG-828** Start-screen connection: explain local detection, cancel restores the offer

- Scope: Close RP-178 F1-01 and F1-02 (docs/lab/eng-support/bug-audit/area-1-first-run.md). (1) StudioConnectionFlow::onDetected (src/gui/ai_connection.cpp:559) passes the detection result to the Connect Claude step: for NoServer, NoChatModel, SeveralModels, TokenRequired and Malformed the dialog's status line shows the detection sentence (local_detect.cpp texts) and offers 'Open AI settings' and 'Compose offline' next to the key field, so a person who wanted the local model is never sent to a paid key without a reason. (2) The flow snapshots the online-offer policy (mode and target) at start and restores it on Cancel (a core OnlineOfferPolicy::withdraw() returns to the previous mode without an announcement); claudeAccepted_ is reset when nothing connected; the start screen and File > Connect AI then read 'Not connected', never 'Connecting to ...'. Owner rule MG-585: nothing is accepted until the person accepts; no provider is contacted by either change
- Acceptance: with a scripted detect runner returning each non-Found state the Connect Claude dialog's status text contains that state's sentence and an Open AI settings button; cancelling the real studio flow (not a mock flow) leaves onlineOffer().mode() equal to its value before the flow and the start-screen state text starting with 'Not connected'; zero outbound connections in both tests; tests named here pass; `ctest --preset windows-msvc-release -R "^(gui\.r6_connect_local_not_ready_explained|gui\.r6_connect_cancel_restores_offer|core\.r6_online_offer_withdraw)"` passes

## K11

### Source passage

`docs/lab/reference/guides/build.md` lines 17-27 @feb9b2842c53

```
    17  
    18  The reference host used Qt 6.11.1 `msvc2022_64` and Python 3.12.
    19  
    20> Configure finds Qt in this order ([cmake/MidiGenesisQt.cmake](../../../../cmake/MidiGenesisQt.cmake)):
    21> 
    22> 1. `CMAKE_PREFIX_PATH` or `Qt6_DIR` (set it in your own `CMakeUserPresets.json` or on the command line).
    23> 2. The `QTDIR` or `MIDIGENESIS_QT_DIR` environment variable.
    24> 3. The Qt installer's default root `C:\Qt\6.*\msvc20*_64`. The highest version wins.
    25  
    26  ## 2. Get the source and configure
    27  
```

### Candidate items

**A. MG-095** Algorithm discovery lab

- Scope: Define AI-assisted proposal, implementation, fixture generation, batch audition, revision and promotion workflow.
- Acceptance: Example reviewed algorithm progresses through all gates; no runtime unchecked code execution.

**B. MG-255** Generator discovery lab

- Scope: Claude-assisted research -> independent implementation -> tests -> candidate batch -> review -> promotion with explicit isolation.
- Acceptance: At least five documented successful research cycles; no unchecked executable code.

## K12

### Source passage

`docs/lab/research-review-audit/agents-1210b/b31/test_newcombe.py` lines 9-73 @feb9b2842c53

```
     9  sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    10  from newcombe import paired_interval, phi  # noqa: E402
    11  
    12> # Six-digit goldens recorded in rulings section 36: (cells, level, method) -> (lower, upper)
    13> EXACT = {
    14>     ((20, 12, 2, 16), 0.95, 10): (0.056156, 0.329207),
    15>     ((20, 12, 2, 16), 0.95, 8): (0.061805, 0.324162),
    16>     ((34, 20, 1, 5), 0.90, 10): (0.203371, 0.422641),
    17>     ((34, 20, 1, 5), 0.90, 8): (0.207473, 0.419933),
    18> }
    19> 
    20> # Newcombe 1998 Table III printed four-digit limits (pp. 2641-2642, as transcribed in b11), 95%:
    21> # cells -> (method 8 lower, upper, method 10 lower, upper)
    22> TABLE_III = {
    23>     (35, 14, 0, 1): (0.1573, 0.4149, 0.1461, 0.4175),
    24>     (1, 98, 0, 1): (0.9174, 0.9916, 0.9171, 0.9916),
    25>     (27, 0, 0, 27): (0.0, 0.0, -0.0351, 0.0351),
    26>     (54, 0, 0, 0): (-0.0664, 0.0664, -0.0664, 0.0664),
    27>     (0, 30, 0, 0): (0.8395, 1.0, 0.8395, 1.0),
    28>     (2, 97, 1, 0): (0.8721, 0.9854, 0.8721, 0.9854),
    29>     (20, 12, 2, 16): (0.0618, 0.3242, 0.0562, 0.3292),
    30> }
    31  
    32  # Six-digit values computed by this module for the remaining goldens (cross-checked against TABLE_III above).
    33  COMPUTED = {
    59              self.assertAlmostEqual(r["lower"], lo, delta=5e-7, msg=(cells, method))
    60              self.assertAlmostEqual(r["upper"], hi, delta=5e-7, msg=(cells, method))
    61  
    62>     def test_margin_zero_gives_phi_zero(self):
    63>         for cells in ((54, 0, 0, 0), (0, 30, 0, 0), (36, 14, 0, 0)):
    64>             self.assertEqual(phi(*cells, corrected=True), 0.0)
    65>             self.assertEqual(phi(*cells, corrected=False), 0.0)
    66> 
    67>     def test_negative_phi_used_as_computed(self):
    68>         self.assertAlmostEqual(phi(2, 97, 1, 0, corrected=True), -0.571489, delta=5e-7)
    69>         self.assertEqual(phi(2, 97, 1, 0, corrected=True), phi(2, 97, 1, 0, corrected=False))
    70> 
    71>     def test_correction_floors_at_zero(self):
    72>         self.assertEqual(phi(1, 98, 0, 1, corrected=True), 0.0)  # eh - fg = 1 < n/2 = 50
    73>         self.assertGreater(phi(1, 98, 0, 1, corrected=False), 0.0)
```
[passage cut at 40 lines]

### Candidate items

**A. MG-089** Musical mutation

- Scope: Implement phrase, rhythm, chord, octave, arrangement and instrumentation mutation operators.
- Acceptance: Each mutation respects locks and constraints or rejects candidate.

**B. MG-1129** Newcombe paired interval: method-8 label and a true method-10 function

- Scope: (1) `paired_risk_difference` (scripts/experiments/stats.py:558-578) and its C++ port (src/analysis/experiment_stats_proportion.cpp:220-242) stay numerically unchanged and are relabelled method 8 (plain phi) in the docstring, the name or alias and the outputs that name the method; (2) a separate method 10 function in Python and C++ with the continuity-corrected phi numerator max(eh - fg - n/2, 0) when eh > fg (and the symmetric case); (3) golden tests in both languages: (20,12,2,16) at 95% gives 0.0562 to 0.3292, goldens for (35,14,0,1), (1,98,0,1) and (27,0,0,27), margin zero for (54,0,0,0) and (0,30,0,0), negative phi for (2,97,1,0); (4) tests/r6/stats/test_effects.py:122-133, which encodes the same plain formula, is fixed so it catches a method 8/10 mix-up; (5) Python/C++ parity of the new function in governance.r6_stats_parity. (6) the Round 8 stats oracle: tests/oracles/stats_methods/proportion.cpp:145-176 `newcombePairedScore` computes plain phi under the method-10 label and its goldens (contract/goldens/newcombe_paired_score.json) are plain-phi values; it computes the continuity-corrected phi for method 10 and its goldens are replaced by research's section 36 set, so the oracle is independent of the product formula; (7) callers that inherit the label, `tost_paired_proportions` (scripts/experiments/stats.py:784-790) and the paired form of `studio stats proportion` (studio_stats.cpp:344), are labelled method 8 or routed to the new method-10 function behind a defaults-identity proof; (8) scripts/experiments/README.md:153 wording fixed. Constraints: no frozen binary, registered script or RC1 result changes; a post-run sweep item. Research's USD 400 study oracle row is blocked until item 6 lands, so this id is in the first batch after research's T6 verdict. Source: research rulings section 36 (research/paper ae0957488 and its update), checked against Newcombe 1998 p. 2639 and Table III. Size M. Group G19 (Wave 4). Start: after the experiments end. Files: scripts/experiments/stats.py, src/analysis/experiment_stats_proportion.cpp and its header, tests/r6/stats/test_effects.py, tests/oracles/stats_methods/proportion.cpp and its goldens, studio_stats.cpp, scripts/experiments/README.md, the parity registration. Shared files: none
- Acceptance: method 8 outputs are unchanged apart from the method label; method 10 matches the goldens above in Python and C++ (0.0562 to 0.3292 for (20,12,2,16) at 95%); the margin-zero and negative-phi cases pass; the fixed test_effects.py fails on a planted method 8/10 swap; the stats oracle's newcombePairedScore reproduces research's section 36 goldens with continuity-corrected phi; tost_paired_proportions and the paired studio stats proportion carry the right method label or route, with defaults identity; README.md:153 corrected; governance.r6_stats_parity covers the new function; no frozen binary, registered script or RC1 result changes; the feature's spec names the tests for each

**C. MG-090** Musical crossover

- Scope: Combine compatible motifs/sections/tracks using explicit alignment and repair.
- Acceptance: No boundary corruption; crossover lineage and changes logged.

## K13

### Source passage

`docs/lab/paper/archive/reread-audit/reread-summary.md` lines 425-431 @feb9b2842c53

```
   425  - Adherence report by number of simultaneous constraints (C03; sources: {'work_key': 'doi:10.48550/arxiv.2609.23665', 'locator': 'App. D.20, Table 52 (PDF p.35)'}, {'work_key': 'arxiv:2608.12426', 'locator': 'Abstract; Fig. 1 (PDF p.6)'})
   426  - Seed spread with every engine comparison (C03; sources: {'work_key': 'arxiv:2606.20536', 'locator': 'Sec 4.4 (PDF p.8)'}, {'work_key': 'arxiv:2103.03098', 'locator': 'Sec 1 recommendations (PDF p.2)'})
   427  - Declare per-role track and bar scopes before parallel role edits (C04; sources: {'work_key': 'arxiv:2601.13295', 'locator': 'Sec 5, Fig. 5b (PDF p.8-9)'}, {'work_key': 'arxiv:2610.07261', 'locator': 'Sec 6.1, Table 2 (PDF p.6)'})
   428> - Harness-checked interface commitments between roles (C04; sources: {'work_key': 'arxiv:2610.06481', 'locator': 'Sec 4.3, Sec 5.1 (PDF p.7)'})
   429  - Gate critic feedback on a deterministic verifier (C04; sources: {'work_key': 'arxiv:2402.08115', 'locator': 'Sec 5, Table 1 (PDF p.7)'}, {'work_key': 'arxiv:2306.09896', 'locator': 'Sec 4.2, Fig. 5 (PDF p.7-8)'})
   430  - Measure-then-claim rule for diagnosis and completion claims (C05; sources: {'work_key': 'arxiv:2611.10063', 'locator': 'F1 and single-variable ablation (PDF p.6-7)'})
   431  - Typed, localized counterexamples in MGL repair feedback with preservation check (C05; sources: {'work_key': 'doi:10.31224/7995', 'locator': 'Sec 6.2 RQ2 (PDF p.11); repair loop step (3) (PDF p.6)'})
```

### Candidate items

**A. MG-552** Task success harness

- Scope: Script first song, edit, arrangement, compare, restore and resume journeys
- Acceptance: Measure interactions, time and error rates separately from human usability

**B. MG-061** Planner interface

- Scope: Define typed prompt-to-plan provider and validated structured JSON contract.
- Acceptance: Mock provider yields plan; malformed responses refused and bounded retries.

## K14

### Source passage

`docs/lab/mg621-sentence/results.json` lines 2-41 @feb9b2842c53

```
     2   "exe": "scratch copy of .claude/worktrees/slot-6/build/windows-msvc/Release/midigenesis.exe (built 2026-12-03 05:46, MG-621 D8)",
     3   "exe_sha256": "3a4e603479016775b91b5f22b5536419ac40560873719133524b352f85c7d9c2",
     4   "summary": {
     5>   "engine unit_bars 2 snap 0": {
     6>    "strong_ct": 0.49924999999999997,
     7>    "melody.motif_recurrence": 0.7015761432962749,
     8>    "melody.stepwise_ratio": 0.6487768151192197,
     9>    "melody.interval_entropy": 0.6441348856422597,
    10>    "design_recurrence": 0.4555101979832324,
    11>    "longest_repeat_bars": 2.1675,
    12>    "bar_copy_share": 0.5299479166666666,
    13>    "strong_ct_min_song": 0.44799999999999995,
    14>    "motif_rec_min_run": 0.6039603960396039,
    15>    "longest_repeat_bars_max": 2.33,
    16>    "longest_consecutive_bar_copies_max": 0,
    17>    "runs": 12,
    18>    "errors": 0
    19>   },
    20>   "engine unit_bars 2 snap 1": {
    21>    "strong_ct": 0.8842500000000001,
    22>    "melody.motif_recurrence": 0.48069310921709457,
    23>    "melody.stepwise_ratio": 0.5884251289974617,
    24>    "melody.interval_entropy": 0.7420890882139077,
    25>    "design_recurrence": 0.3515838399718796,
    26>    "longest_repeat_bars": 2.0608333333333335,
    27>    "bar_copy_share": 0.4110243055555556,
    28>    "strong_ct_min_song": 0.7343333333333333,
    29>    "motif_rec_min_run": 0.31683168316831684,
    30>    "longest_repeat_bars_max": 2.25,
    31>    "longest_consecutive_bar_copies_max": 0,
    32>    "runs": 12,
    33>    "errors": 0
    34>   },
    35>   "engine unit_bars 4 snap 0": {
    36>    "strong_ct": 0.5415833333333333,
    37>    "melody.motif_recurrence": 0.7864742412997913,
    38>    "melody.stepwise_ratio": 0.6508584924826234,
    39>    "melody.interval_entropy": 0.6647415126564857,
    40>    "design_recurrence": 0.4078167121950386,
    41>    "longest_repeat_bars": 4.189166666666667,
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1072** F20-a Variant distinctness, reject-all and aligned switch plan

- Scope: distinctness hash and duplicate marking, reject-all with no mutation, aligned switch plan. Handle F20-a; group G16 (Wave 3). Start: PRE. Files: variant_jobs.cpp (except nativeVariantGenerator), candidate_store.cpp, ab_audition.*, variant_distinct_check.cpp, audition_align_check.cpp. Shared files: S14, S20b. Draft predecessors: MG-1059, MG-1068, MG-1010, MG-1071
- Acceptance: R8F20-AC02, AC04, AC03 (core) (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-024** Harmonic grammar

- Scope: Generate weighted functional progressions and cadences with genre controls.
- Acceptance: Seeded samples obey chosen grammar and duration; intentional exceptions labeled.

**C. MG-621** Chord-aware melody engines

- Scope: Add an optional strong-beat snap to the nearest chord tone for the motif and phrase engines, fix search_cadence_target in 3/4 with phrase_bars 3, add a DENSITY mode that lengthens kept notes, refuse fractional integer parameters, warn when DENSITY empties strong beats and address the contour engines' low stepwise motion seen in pilot P1a (research EP-22)
- Acceptance: With snap, the five chord-blind lead engines reach at least 0.85 strong-beat chord tones on the lab songs and keep motif recurrence at least 0.7, while default output is unchanged; phrase_bars 3 in 3/4 compiles; each fix has a regression test; fractional integer parameters are refused with a message

**D. MG-622** Anti-gaming guards

- Scope: Add calibrated melody target bands (stepwise motion, interval entropy, range) as default guard objectives and an optional gate-pass requirement in evolve_search, evolve_refine and evolve_rank (research EP-5)
- Acceptance: On the cookbook sweep the top lead per genre has interval entropy at least 0.5; the evolve_search winner passes the gate (the lofi i22 case); the 0.75 stepwise ceiling is a soft alarm; guards are on by default and can be turned off explicitly; band sources recorded

**E. MG-031** Melodic contour

- Scope: Generate bounded phrases with contour targets, rests and climax notes.
- Acceptance: Ascending, arch and descending contours tested; no out-of-range notes.

## K15

### Source passage

`docs/lab/engineering/rounds/round6/ledger-amend-followups1206.json` lines 55-61 @feb9b2842c53

```
    55        ],
    56        "slug": "mg-878-end-user-cli-paths-left-open-by-mg-835",
    57        "spec_path": "specs/878-mg-878-end-user-cli-paths-left-open-by-mg-835",
    58>       "scope": "Three of the open product findings MG-835 reported (.autonomy/evidence/MG-835/evidence.md): (1) RP-178 F8-01 (docs/lab/eng-support/bug-audit/area-8-docs.md): `midigenesis_ws compose` (and `album set`) on a new or empty folder leaves workspace.lock and workspace.sqlite behind and a following `create` exits 7; a failed compose must leave the folder as it found it (or compose creates the workspace properly), with an announced message; (2) `midigenesis midi-export <missing file>` exits 4 while docs/cli/README.md and the R6-061 exit-code table give 3 for I/O: the missing input becomes exit 3 (io) and the MG-835 pinned test cli.midi_export_missing_input moves to 3 with a change note (exit codes are product-facing; the docs are the contract); (3) an import or open that migrates a project prints no migration note when nothing is dropped: the note (from version, to version, \"nothing dropped\") is printed in every migration, not only when items are dropped",
    59        "acceptance": "compose on a missing and on an empty folder leaves no file behind and a following create exits 0; `midigenesis midi-export missing.mid --dir D` exits 3 and the docs, the R6-061 table and the test agree; a migration with nothing dropped prints the migration note; tests named here pass; `ctest --preset windows-msvc-release -R \"^(cli\\.r6_compose_empty_folder|cli\\.midi_export_missing_input|cli\\.r6_migration_note|cli\\.r6_exit_codes_exact)$\"` passes",
    60        "state": "pending",
    61        "attempts": 0,
```

### Candidate items

**A. RP-178** End-user bug and usability audit of the shipped programs: exercise the Release GUI, studio CLI, workspace CLI and MCP servers offline on realistic first-run and song-making paths, review code and test coverage for user-facing defects, and hand every verified bug to engineering with a reproduction, a proposed fix and an acceptance test

- Scope: End-user bug and usability audit of the shipped programs: exercise the Release GUI, studio CLI, workspace CLI and MCP servers offline on realistic first-run and song-making paths, review code and test coverage for user-facing defects, and hand every verified bug to engineering with a reproduction, a proposed fix and an acceptance test
- Acceptance: specs/rp-178-end-user-bug-audit: per-area audit files docs/lab/eng-support/bug-audit/<area>.md with verified findings (repro, expected vs actual, file:line, severity, proposed fix, acceptance test), an end-user test-coverage gap map, docs/lab/eng-support/bug-audit/summary.md, every verified finding sent to engineering, 0 unticked checklist items

**B. MG-020** Project persistence

- Scope: Save atomic versioned project bundles, undo snapshots and recovery journal.
- Acceptance: Simulated interruption preserves last valid file; no destructive overwrite.

**C. MG-835** Test-suite honesty and end-user failure-path tests

- Scope: Close RP-178 F7-01, F7-02 and lead L7-04 (docs/lab/eng-support/bug-audit/area-7-coverage.md) and add tests for the failure and edge flows the audit found untested (docs/lab/eng-support/bug-audit/verification.md coverage addendum: 117 flows, 45 covered). (1) CLI error-path tests check the documented exit code, not any non-zero code (cli.usage_exit_code checks 2). (2) Approval-flow tests fail, not skip, when their fixture stages no change. (3) A governance check lists every PASS_REGULAR_EXPRESSION test that would pass with a non-zero exit and requires an explicit reason for each (557 today). (4) Add end-to-end tests for the top failure paths: close after a failed save, File > New with a workspace open, approve then Undo, AI Regenerate/Vary/Revise from the main window, compose on an empty folder, and import of each RP-178 SMF edge file, each failing on the defect it guards
- Acceptance: each changed or new test fails once on a planted defect (recorded in the evidence) and passes on main; the honesty check fails on a planted test that ignores its exit code without a reason; no product behaviour changes; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_test_honesty|cli\.r6_exit_codes_exact|gui\.r6_end_user_failure_paths|cli\.r6_end_user_failure_paths)"` passes

**D. MG-017** Import and normalization

- Scope: Convert imported MIDI into clips, resolve note pairs and preserve supported metadata.
- Acceptance: Roundtrip tests plus explicit warnings for unsupported events and no silent data loss.

**E. MG-878** End-user CLI paths left open by MG-835: compose cleanup, midi-export exit code, migration note

- Scope: Three of the open product findings MG-835 reported (.autonomy/evidence/MG-835/evidence.md): (1) RP-178 F8-01 (docs/lab/eng-support/bug-audit/area-8-docs.md): `midigenesis_ws compose` (and `album set`) on a new or empty folder leaves workspace.lock and workspace.sqlite behind and a following `create` exits 7; a failed compose must leave the folder as it found it (or compose creates the workspace properly), with an announced message; (2) `midigenesis midi-export <missing file>` exits 4 while docs/cli/README.md and the R6-061 exit-code table give 3 for I/O: the missing input becomes exit 3 (io) and the MG-835 pinned test cli.midi_export_missing_input moves to 3 with a change note (exit codes are product-facing; the docs are the contract); (3) an import or open that migrates a project prints no migration note when nothing is dropped: the note (from version, to version, "nothing dropped") is printed in every migration, not only when items are dropped
- Acceptance: compose on a missing and on an empty folder leaves no file behind and a following create exits 0; `midigenesis midi-export missing.mid --dir D` exits 3 and the docs, the R6-061 table and the test agree; a migration with nothing dropped prints the migration note; tests named here pass; `ctest --preset windows-msvc-release -R "^(cli\.r6_compose_empty_folder|cli\.midi_export_missing_input|cli\.r6_migration_note|cli\.r6_exit_codes_exact)$"` passes

## K16

### Source passage

`docs/lab/cycles/c01_lead_pop_bands/brief.json` lines 1-15 @feb9b2842c53

```
     1> {
     2>   "schema": "midigenesis.lab.brief",
     3>   "version": 1,
     4>   "id": "c01_lead_pop_bands",
     5>   "question": "Which melody-category strategies, alone on a lead line in the catalog context, fall inside the pop_rock calibrated bands for pitch range and leap ratio?",
     6>   "hypothesis": "Contour strategies with default density produce lead lines whose range and leap ratio sit inside the pop_rock bands for at least one parameter sample and seed.",
     7>   "author": "implementing agent (offline, autonomous run); no model was contacted by the lab",
     8>   "seed": 255,
     9>   "bars": 8,
    10>   "targets": [
    11>     {"calibratedStyle": "pop_rock", "metrics": ["pitch.range_semitones", "interval.leap_ratio"]}
    12>   ],
    13>   "space": {"category": "melody", "role": "lead", "maxStrategies": 7, "samples": 3, "seeds": [1, 2, 3]},
    14>   "budget": 63
    15> }
```

`docs/lab/cycles/c02_bass_common_practice/brief.json` lines 1-4 @feb9b2842c53

```
     1> {
     2    "schema": "midigenesis.lab.brief",
     3    "version": 1,
     4    "id": "c02_bass_common_practice",
```

`docs/lab/cycles/c03_drums_electronic/brief.json` lines 1-4 @feb9b2842c53

```
     1> {
     2    "schema": "midigenesis.lab.brief",
     3    "version": 1,
     4    "id": "c03_drums_electronic",
```

`docs/lab/cycles/c04_sequence_stepwise/brief.json` lines 1-4 @feb9b2842c53

```
     1> {
     2    "schema": "midigenesis.lab.brief",
     3    "version": 1,
     4    "id": "c04_sequence_stepwise",
```

`docs/lab/cycles/c05_arpeggio_register/brief.json` lines 1-4 @feb9b2842c53

```
     1> {
     2    "schema": "midigenesis.lab.brief",
     3    "version": 1,
     4    "id": "c05_arpeggio_register",
```

### Candidate items

**A. RP-239** Role agents versus a budget-matched single agent

- Scope: Research question: Do separate role agents (and fixed per-role budgets, gatekeeping roles, personas) beat one budget-matched agent that follows the same role split? Further analysis: design a matched-budget comparison on recorded or offline material, literature check of contrary sources, and an owner ruling on any paid arm. Findings table: research/paper:docs/lab/paper/findings/RP-239.tsv (38 c-research rows: 35 research, 3 engineering/Codex). Drafted 2026-12-11 under rp-findings-design.md v1 (owner ruling ~18:10 EST relayed by the PM: research and information-only findings go into the research ledger for further analysis), from merged/c-subtypes.tsv (research) and claude-c-subtypes-001.tsv on review/discovery (engineering and Codex). Each source row's crosswalk becomes r:RP-239. Bound 2026-12-11 under the owner's ruling (~18:10 EST via the PM): "research and information only findings needs to go into the research ledger for further anaylsis"; design docs/lab/idea-inventory/rp-findings-design.md (PM accepted; findings tables stay on research/paper and review/discovery).
- Acceptance: Every row of the findings table has a rationale and a reopen_if; the named analysis is done or an owner ruling is recorded; every row ends closed (information only, kept), proposed (new MG ask to engineering, with evidence) or reopened

**B. MG-255** Generator discovery lab

- Scope: Claude-assisted research -> independent implementation -> tests -> candidate batch -> review -> promotion with explicit isolation.
- Acceptance: At least five documented successful research cycles; no unchecked executable code.

**C. MG-862** Checks batch: metric validity table, role toolsets doc and DAW report comparers

- Scope: Port these checks to `mg_repo_check` subcommands (one subcommand per script, same options where the tests pass them, same defect wording where a test or a guide matches it) and switch their CTest registrations to the subcommand under the same test names: metric_validity_table.py (generator and check; generated table byte-identical), role_toolsets_doc.py (generated doc byte-identical), daw/reaper_report_compare.py and daw/ableton_report_compare.py (they compare stored DAW reports with an independent SMF reader: the C++ comparer uses the independent C++ SMF oracle (R6-286), not mg_core's reader). The Python harnesses under tests/scripts/ that drive the ported checks (the 'via harness' column of docs/lab/process/cleanup-2026-12/scripts-inventory.md) are folded in: a negative case becomes a fixture file plus a `WILL_FAIL` or `PASS_REGULAR_EXPRESSION` test, a multi-step case becomes a `cmake -P` driver; no harness stays in Python. Parity before deletion: before a Python or PowerShell file is deleted, its C++ or CMake replacement is run beside it on the current tree and on every planted negative fixture of its tests, and both verdicts (exit code and the defect lines) are recorded in .autonomy/evidence/<MG>/parity.md; the old file is deleted in the same commit that switches its CTest registration; `ctest --preset windows-msvc-release -N` lists exactly the same test names before and after (the list diff is recorded). Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download
- Acceptance: every listed CTest name still exists and passes on main, each negative test still fails on its planted defect, the parity record shows identical verdicts for all 4 ported scripts, `git ls-files` no longer lists them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_metric_validity_table|core\.role_toolsets_doc|governance\.daw_reaper_reports|governance\.daw_ableton_reports|governance\.r6_repo_check_batch_parity)"` passes

## K17

### Source passage

`docs/lab/round6/tools/build_proposal.py` lines 1031-1037 @feb9b2842c53

```
  1031  EXTENSIONS = [
  1032      ("Paid provider arms or new model calls", [], "recorded-LLM study on the MG-286 cells (block A10, R6-220 corpus loader)"),
  1033      ("Live local Qwen arm", [], "recorded Qwen cells of MG-286 read through R6-220"),
  1034>     ("Third-party MIDI reader download (E07)", ["R6-028"], "two in-house comparison methods"),
  1035      ("Second toolchain or machine (E01) and power-cut arm (E08)", ["R6-022", "R6-026"],
  1036       "local census over repeats and two build configurations plus /fp ablation; process-kill arm"),
  1037      ("OS packet capture (E15)", ["R6-048"],
```

### Candidate items

**A. MG-120** Extension SDK

- Scope: Define versioned Qt plugin interface or isolated worker API, sample plugin, discovery and capability manifests.
- Acceptance: ABI/version mismatch safely refused; no arbitrary plugin auto-load.

**B. MG-014** MIDI SMF reader

- Scope: Parse format 0 and 1, variable-length quantities, running status, meta and SysEx safely.
- Acceptance: Fixtures cover malformed length, truncated events, note-off variants and bounded allocations.

## K18

### Source passage

`docs/lab/eng-support/bug-audit/area-5-orchestration.md` lines 243-264 @feb9b2842c53

```
   243    "fix the connection"; fails now.
   244  - Dedup: new
   245  
   246> ### F5-11 [minor] Composer session headline names the provider when the roles actually ran offline
   247> - Impact: "Session completed (claude ...): 5 change(s) await your approval." is shown even when every provider call failed
   248>   (key rejected, refusal, malformed) or the provider budget ran out after the first role; the fallback is only in the run
   249>   log ("provider suggestion not used (...); offline plan", "provider budget spent ...; later roles run offline").
   250> - Reproduction (trace): `finishRefresh` (src/gui/composer_session.cpp:496-501) formats `providerMode_` for Completed and
   251>   BudgetExhausted; `Coordinator::contextFor` logs the spent provider budget once and returns an offline context
   252>   (coordinator.cpp:410-416) without setting `budgetHit_`, so the status is `completed`, not `budget_exhausted`.
   253> - Expected: headline counts provider-made vs offline role steps, e.g. "3 roles used Claude, 6 ran offline (provider
   254>   budget spent after 4 calls)".
   255> - Actual: provider name only.
   256> - Location: src/gui/composer_session.cpp:500
   257> - Fix: count provenance sources in `Coordinator::account` and include them in the status; mark provider-budget
   258>   exhaustion as `budget_exhausted` (or a separate "provider budget spent" flag).
   259> - Acceptance test: gui.composer_status_counts_fallback: mock provider with providerCallsPerSession = 1: status names the
   260>   offline role count; fails now.
   261> - Dedup: new
   262  
   263  ### F5-12 [minor] Session token usage undercounts unreported usage and hides "(not reported)" once any call reported
   264  - Impact: the Budget usage line ("output tokens X/8192") and the session token budget ignore calls whose usage the
```

### Candidate items

**A. MG-100** Offline WAV render

- Scope: Write bounded PCM WAV previews from MIDI with sample rate, tails and clipping checks.
- Acceptance: Independent WAV parse verifies duration and format.

**B. MG-1141** Truncated role answers: no silent offline fallback

- Scope: today src/ai/role.cpp:422 refuses a max_tokens reply and specialist_util.cpp:161-163 falls back to offline silently, so the song still ends rc 0. Scope: a per-role truncated-fallback count and reason in result.json and in the song record; a song-level `all_roles_model_written` flag; the fallback is announced, never silent (CLAUDE.md offline rules); the USD 400 study's qualification refuses songs with a fallback part. Not MG-1128 (plan stage only). Placed before the fullsong study ids (MG-1133, MG-1134). Source: research rulings section 70, crosswalk T02; acceptance file docs/lab/research-review-audit/agents-1210b/b81-mg1141-1142-acceptance.md (research/paper). Group G18 (Wave 4). Start: after research's T6 verdict. Files: src/ai/role.cpp, the specialist fallback path, the result and song-record writers, their tests. Shared files: none
- Acceptance: planted max_tokens role replies give the right per-role count, reason and `all_roles_model_written` = false, and the fallback is announced; the study qualification refuses a song with a fallback part; a clean run is byte-identical apart from the new fields; the feature's spec names the tests for each

**C. MG-211** Orchestrator role

- Scope: Coordinate instrumental color, range, texture and doubling.
- Acceptance: Role balance and instrument constraints.

## K19

### Source passage

`docs/lab/mg621-sentence/reference_recurrence.py` lines 2-9 @feb9b2842c53

```
     2  
     3  References: the AI-written THEME melodies of the lab songs (docs/lab/songs/*_H.mgl, docs/lab/songs2/*_H.mgl; written
     4  by Claude in earlier lab rounds, not engine output and not human-composed), compiled at seeds 1-3 and scored with
     5> `midigenesis analyze` (whole-song melody line, MG-617) and with the per-section split (each lead section scored on its
     6> own with the same 4-gram rule) to separate within-section from cross-section recurrence. Also scores the phrase_sentence
     7  projects from sentence_lab.py the same way.
     8  
     9  Every compiled reference song is also kept in out/experiments/mg621-reference-recurrence/<run-utc>/songs/ (RP-185).
```

`docs/lab/mg621-sentence/reference_recurrence.py` lines 56-79 @feb9b2842c53

```
    56      return sum(c for c in g.values() if c > 1) / tot if tot else None
    57  
    58  
    59> def split(path):
    60>     p = json.loads(open(path, encoding="utf-8").read().split("\n", 1)[1])
    61>     m = p["time"]["meters"][0]
    62>     bar = p["time"]["ppq"] * 4 * m["numerator"] // m["denominator"]
    63>     top = {}
    64>     for t in p["tracks"]:
    65>         if t.get("role") == "lead":
    66>             for n in t["notes"]:
    67>                 if n[1] not in top or n[3] > top[n[1]]:
    68>                     top[n[1]] = n[3]
    69>     per = []
    70>     for s in p["sections"]:
    71>         a, b = s["startBar"] * bar, (s["startBar"] + s["bars"]) * bar
    72>         line = [top[k] for k in sorted(top) if a <= k < b]
    73>         if len(line) >= 8:
    74>             per.append((len(line), rec(line)))
    75>     w = sum(n for n, _ in per)
    76>     return sum(n * r for n, r in per) / w if w else None
    77  
    78  
    79  def one(job):
```

`docs/lab/mg621-sentence/reference_recurrence.py` lines 90-96 @feb9b2842c53

```
    90  def score(exe, path, rec_):
    91      a = json.loads(run([exe, "analyze", path]).stdout)["metrics"]
    92      rec_.update({"motif_recurrence": a["melody.motif_recurrence"]["value"], "explanation": a["melody.motif_recurrence"]["explanation"],
    93>                  "within_section_recurrence": split(path), "error": None})
    94      rec_.update(guards(path))
    95      return rec_
    96  
```

### Candidate items

**A. MG-749** Explanation consistency across seeds and repeats

- Scope: Measure (a) repeat identity: the same score and options give byte-identical findings and statement maps; (b) across seeds of the same plan: for each slice whose local metric value is unchanged between two seeds (within stated precision), whether its finding flips (flip-without-local-change rate, caused by the song-median normalisation in src/analysis/localization.cpp); (c) for mock commentary across mock seeds, whether the statement map changes when the facts do not; reachable as `midigenesis_ws studio critique consistency` (R6-061 table)
- Acceptance: Repeat identity holds on fixtures; a constructed pair with an unchanged slice and a shifted song median produces the expected flip count; output deterministic; `ctest --preset windows-msvc-release -R "^(core\.r6_critique_consistency|cli\.r6_critique_consistency)"` passes

**B. RP-107** Evidence C18-R2: Because transformed motif recurrence across separate pieces is a recognised musical link (

- Scope: Evidence C18-R2: Because transformed motif recurrence across separate pieces is a recognised musical link (
- Acceptance: Raise C18-R2 from 3 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 1 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

## K20

### Source passage

`docs/lab/engineering/rounds/round6/style-bands-sources.json` lines 2-43 @feb9b2842c53

```
     2    "schema": "mg.style_bands_sources.v1",
     3    "feature": "MG-661 (R6-049)",
     4    "frozen": "2026-12-04",
     5>   "reference_set": "every verified link of docs/lab/paper/evidence/literature/C13.json, C15.json and C16.json whose finding quotes numbers; quote = the finding text verbatim; no new search, download or reading",
     6>   "matching_rule": "a band is created only when a mapping row maps the source measure to a registry metric with definition_match true: same numerator, denominator and note population as the registry formula; corpus or style differences do not matter (bands are per style)",
     7>   "labels": {
     8>     "soft": "soft reference, not quality",
     9>     "loop_vs_form": "loop-vs-form discrimination: unvalidated"
    10>   },
    11    "sources": [
    12      {
    13        "source_key": "C13-R1:doi:10.1145/3769106",
    16        "title": "Survey on the Evaluation of Generative Models in Music",
    17        "year": 2025,
    18        "locator": "Sec 2.1.4 \"Conditioning\" (p. 7 of arXiv v4); Sec 5.1 \"Validity\" (pp. 22-23)",
    19>       "quote": "The survey states that interpreting specific output characteristics as proxies for an overall assessment is at best questionable, since any set of characteristics covers only a small facet of the music; Sec 5.1 adds that good performance on one criterion need not imply good performance on others.",
    20>       "lit_record": "docs/lab/paper/evidence/literature/C13.json",
    21>       "cache_sha256": "48f6a200be11320930b9c55d152a380bf9ab6fdd803b2ac7cd6c0841bfd82173",
    22>       "status": "literature-only, not transcribed"
    23>     },
    24>     {
    25>       "source_key": "C13-R1:arxiv:2503.16669",
    26>       "claim_reason": "C13-R1",
    27>       "work_key": "arxiv:2503.16669",
    28>       "title": "Aligning Text-to-Music Evaluation with Human Preferences",
    29>       "year": 2025,
    30>       "locator": "Abstract; Sec. 2.1 (p. 2); Sec. 3, Table 1 (p. 6); Sec. 4, Table 2 (p. 8)",
    31>       "quote": "On MusicPrefs (crowdsourced pairwise preferences over only 7 text-to-music systems), the ranking induced by standard FAD (VGGish) had Kendall tau 0.14 (p=0.77) with overall human preference, while a MAUVE-on-MERT metric reached 0.62 (p=0.07); in synthetic meta-evaluations nearly all existing metrics failed to track at least one of four desiderata (fidelity, musicality, context length, diversity).",
    32>       "lit_record": "docs/lab/paper/evidence/literature/C13.json",
    33>       "cache_sha256": "773472cc847c856766e9c5bc0e5dd0d251a37d667c4bf72840a0afeade360fb7",
    34>       "status": "literature-only, not transcribed"
    35>     },
    36>     {
    37>       "source_key": "C13-R1:doi:10.1007/s10844-013-0249-4",
    38>       "claim_reason": "C13-R1",
    39>       "work_key": "doi:10.1007/s10844-013-0249-4",
    40>       "title": "Evaluation in Music Information Retrieval",
    41>       "year": 2013,
    42>       "locator": "Sec. 3.3 Validity, Reliability and Efficiency (manuscript p. 7); Sec. 4.1 Conclusion Validity (p. 9); Sec. 4.4 Construct Validity",
    43>       "quote": "Sec. 4.4 (construct validity) reports little correlation between system-measures and user-measures in Text IR user studies; Sec. 4.1 (conclusion validity) notes that some measures correlate better with others than with themselves and that a system-measure difference need not be noticeable to end users.",
```
[passage cut at 40 lines]

### Candidate items

**A. MG-189** Melody tools

- Scope: Expose motif generation, phrase development, constrained melody, variation and counterpoint.
- Acceptance: Exact spans, pitch range and deterministic seed.

**B. MG-621** Chord-aware melody engines

- Scope: Add an optional strong-beat snap to the nearest chord tone for the motif and phrase engines, fix search_cadence_target in 3/4 with phrase_bars 3, add a DENSITY mode that lengthens kept notes, refuse fractional integer parameters, warn when DENSITY empties strong beats and address the contour engines' low stepwise motion seen in pilot P1a (research EP-22)
- Acceptance: With snap, the five chord-blind lead engines reach at least 0.85 strong-beat chord tones on the lab songs and keep motif recurrence at least 0.7, while default output is unchanged; phrase_bars 3 in 3/4 compiles; each fix has a regression test; fractional integer parameters are refused with a message

**C. MG-1060** F14-b Reject and undo restore the exact old revision

- Scope: reject and undo restores the exact old revision; imported owned hook locked while bass/drums are generated in scope. Handle F14-b; group G14 (Wave 3). Start: PRE. Files: edit.cpp (continuation). Shared files: S13. Draft predecessors: MG-1059
- Acceptance: R8F14-AC04 (= R8F21-AC05), AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**D. MG-725** Frozen theory definitions spec and constructed labelled fixtures

- Scope: First, a written definitions spec (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md) stating every rule (parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive)) and the key-finding procedure from cited sources only (Huron 2001 for the voice-leading rules; Krumhansl and Kessler 1982, Temperley 1999 and Albrecht and Shanahan 2013 for key profiles), with hand-worked examples for each rule and the shared located-finding JSON schema; it is frozen with its sha256 in the manifest before any fixture, reference checker or product checker is written, and later features may not change it (governance hash check). Then a seeded generator of small constructed passages (two-voice, four-voice chorale-style, and pop textures of melody, chords and bass) with planted, labelled instances of every rule and of keys: positives at known bar, beat and voices; hard negatives (near misses: contrary fifths, fifths across a rest, fifth to twelfth by contrary motion, static doubled octaves, leading tone in an inner voice moving down by the inner-voice exception, crossing for one onset only, spacing exactly an octave); key passages in all 24 keys in six classes (clear diatonic, melody only, bass and chords only, modal Dorian and Mixolydian, relative-pair ambiguous, chromatic and pentatonic controls) at 2, 4 and 8 bars, plus contradiction cases whose chord map is in a different key than the notes; labels come from construction only, written to JSON beside each SMF, MGL and plain JSON note-list file; development and test splits fixed by seed; sha256 manifest
- Acceptance: The definitions spec cites a source for every rule and has at least one hand-worked example per rule; its sha256 is in the manifest and the governance check fails if it changes; at least 200 positives and 200 hard negatives per rule in the test split and 4,320 key passages; every label carries its construction parameters; manifest hashes match; no passage is derived from an existing piece; `ctest --preset windows-msvc-release -R "^(governance\.r6_theory_fixtures_manifest|governance\.r6_theory_definitions_frozen|core\.r6_theory_fixtures_load)"` passes

**E. MG-264** Cross-track groove descriptors

- Scope: Add kick-bass alignment, complementary onset coverage, accent agreement, onset collision density and intertrack timing deviation.
- Acceptance: Synthetic multitrack tests; genre-conditioned targets.

## K21

### Source passage

`docs/lab/eng-support/tools/check_opportunities.py` lines 102-175 @feb9b2842c53

```
   102              v = feat.get(k) if isinstance(feat, dict) else None
   103              if isinstance(v, str) and R6_ID.fullmatch(v):
   104                  ids.add(v)
   105>     if not ids:  # fall back to every R6 id mentioned in the proposal
   106>         ids = {"R6-" + m for m in R6_ID.findall(p.read_text(encoding="utf-8"))}
   107>     return ids
   108  
   109  
   110  def count_lines(path: Path) -> int:
   136                  continue
   137              if not e.fields.get(k):
   138                  fails.append(f"{where}: missing or empty key {k}")
   139>         # Sources: >= 2 lines, non-empty locator, distinct work keys.
   140>         counts["source_lines"] += len(e.sources)
   141>         good_keys = []
   142>         for s in e.sources:
   143>             parts = [p.strip() for p in s.split("|")]
   144>             if len(parts) < 2 or not parts[0] or not parts[1]:
   145>                 fails.append(f"{where}: source line without work key or locator: {s[:60]}")
   146>                 continue
   147>             good_keys.append(parts[0])
   148>         if len(set(good_keys)) < 2:
   149>             fails.append(f"{where}: needs >= 2 source lines with distinct work keys (has {len(set(good_keys))})")
   150>         # Code gap: backticked path:line or absent: note.
   151>         gap = e.fields.get("Code gap", "")
   152>         if gap and not PATH_LINE.search(gap) and "absent:" not in gap:
   153>             fails.append(f"{where}: Code gap has neither `path:line` nor an absent: note")
   154          # Size.
   155          size = e.fields.get("Size", "")
   156          if size:
   166              missing = [f"C{i}" for i in range(1, 7) if str(i) not in okset]
   167              if missing:
   168                  fails.append(f"{where}: Constraints lacks 'ok' for {', '.join(missing)}")
   169>         placement = e.fields.get("Placement", "")
   170>         if placement and not placement.lower().startswith("strengthens"):
   171>             counts["new_entries"] += 1
   172>         if mode == "merged" and e.fields.get("Score"):
   173>             m = SCORE_NUM.search(e.fields["Score"])
   174>             if not m:
   175>                 fails.append(f"{where}: Score has no number")
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1165** Plain test names without round prefixes

- Scope: Rename map from `governance.r6_*`, `research.r7_equiv_*`, `r8_*` etc. to plain capability names, applied after the test moves; old names kept resolvable for historical records
- Acceptance: `governance.test_names_plain`: 0 registered names carry a round prefix; the rename map covers every old name exactly once; historical gate manifests still resolve through the map Guard: 0 diffs in frozen or registered files and the paper pin (6e97dd06, Table A1); research docs reworded under RP-235. Also covers research B25 test names (~210 `governance.r*_` names)

**B. RP-176** Full re-read audit of every counted evidence link: re-open all 373 hash-verified cached PDFs and check identity, locator, every quoted number, finding, entailment, directness and each manuscript sentence that cites the work; report defects with exact fixes

- Scope: Full re-read audit of every counted evidence link: re-open all 373 hash-verified cached PDFs and check identity, locator, every quoted number, finding, entailment, directness and each manuscript sentence that cites the work; report defects with exact fixes
- Acceptance: specs/rp-176-reread-audit: per-claim audit files docs/lab/paper/archive/reread-audit/reread-CXX.json covering 373/373 counted links (sha256 re-verified, per-link verdict ok/minor/major with exact fix), docs/lab/paper/archive/reread-audit/reread-summary.md, every major defect fixed in evidence/literature/*.json or the manuscript with a wording_log entry, register regenerated, 0 unticked checklist items

**C. MG-150** Semantic validation

- Scope: Resolve names, ranges, meter, keys, chords, references and engine parameter contracts.
- Acceptance: Unknown reference, contradictory constraints and cyclic dependency diagnostics.

## K22

### Source passage

`docs/lab/eng-support/opportunities-d.md` lines 94-114 @feb9b2842c53

```
    94  - Constraints: C1 ok (word lists and rules; an optional local-Qwen rewrite arm stays optional and non-blocking); C2 ok (applies before Claude API or local Qwen sends); C3 ok (detector in src/ai outside mg_core, no network); C4 ok (strengthens consent before any connection); C5 ok; C6 ok (fixture-driven, no person needed)
    95  - Risks: rule-based recall on names is limited and over-flagging song words (for example a song called Maria) annoys; the person always keeps send as written. Abstraction can remove emotional context a model would use; the musical-fields-only choice makes that trade explicit.
    96  
    97> ## D-06 Speech-free sonified lanes and MIDI-controller navigation for blind and low-vision producers
    98> 
    99> - Theme: D
   100> - Novelty: the studio's accessibility work names widgets and notes for screen readers, but its curves (energy targets against measured energy, velocity and expression lanes) are visual, and received MIDI is shown as activity only. Metatla et al. built non-speech sonifications with reference tones for point estimation in DAW automation and found participants preferred them over speech while creating; Karpodini et al. found most blind and visually impaired producers use hardware controllers as accessibility tools. No read music-generation system offers sonified arc and lane review with controller navigation, and Round 6 has no accessibility feature.
   101> - Sources:
   102>   - doi:10.1007/s12193-016-0217-8 | Metatla et al. 2016, Sec. 3.4.1 Point estimation in automation graphs (PDF p.5) and Sec. 3.5.1 User feedback (PDF p.8, journal p.254) | https://link.springer.com/content/pdf/10.1007%2Fs12193-016-0217-8.pdf (cached C:/GIT/MidiGenesis/docs/lab/pdf/metatla2016.pdf) | open | "replacing the speech element with non-spoken output"
   103>   - doi:10.1080/10447318.2025.2464899 | Karpodini et al. 2025, Abstract (PDF p.1) and Sec. 2 Related Work, screen-reader barriers in DAWs (PDF p.4) | https://www.open-access.bcu.ac.uk/16223/ (cached C:/GIT/MidiGenesis/docs/lab/pdf/bcu2025-haptic-daw.pdf) | open | "sixteen participants are using at least one hardware device"
   104> - Code gap: `src/gui/energy_curve_panel.cpp:31` (9299b8e3) - the energy arc is described to assistive technology only as a static sentence about dashed and solid lines; `absent: rg -i "sonif|earcon|reference tone" src include` (9299b8e3) finds no sonification; `src/gui/midi_devices_dialog.h:5` (9299b8e3) - received MIDI is never used for navigation or editing.
   105> - Change: (a) a Qt-free sonification builder turns a curve (intended and measured energy, velocity lane, expression lane, any per-bar metric) into a deterministic event list: value mapped to pitch on a fixed scale, low and high reference tones, a short earcon at bars where measured deviates from intended by more than a stated threshold; (b) Listen to curve and keyboard scrub actions in the energy curve panel and the lanes, played through the shared transport owner, never editing the song; (c) MIDI learn for a hardware encoder and two buttons: move the lane cursor by bar, change the value at the cursor (one undo step), play the point tone.
   106> - Acceptance test: for fixture curves the event-list pitch is monotone in value (Spearman rho 1.0), reference tones sit at the fixed pitches, deviation earcons fall exactly on the planted deviation bars (precision and recall 1.0), output is byte-identical on repeat, playing changes no song hash; a keyboard-only test reaches and runs every new action through the accessibility tree; simulated CC input moves the cursor one bar per detent and a value change is one undo step.
   107> - Size: L (parts: sonification builder and fixtures, M; panel and lane actions with keyboard scrub, M; MIDI learn mapping for encoder and buttons, M)
   108> - Placement: Round 7 backlog proposal
   109> - Dedup: inspected R6-199, R6-059, R6-197 -> new (R6-199 adds metric tooltips, R6-059 scripted journeys, R6-197 an operator walkthrough; no Round 6 feature covers accessibility or sonification)
   110> - Constraints: C1 ok (no model); C2 ok; C3 ok (builder in mg_core with no Qt; playback and MIDI learn in src/gui and src/qt); C4 ok (local audio only); C5 ok; C6 ok (offline event-list and simulated-CC tests; usability with blind producers is future human evidence, not a gate)
   111> - Risks: without a user study the mapping choices (pitch range, earcon) rest on the read literature only, and the claim must stay a capability claim. Sonification shares the audio output with the song and the screen reader, which the literature reports as a conflict; offer a duck or solo mode.
   112  
   113  ## Rejected candidates
   114  | Title | Source | Failed check | Note |
```

### Candidate items

**A. MG-717** Graded construct planting classes in the one planted-fixture generator (level set frozen by hash)

- Scope: Add construct planting classes to the single seeded planting library of R6-018 (src/analysis/transform_suite.cpp, one label schema; review lower-severity finding: one planted-fixture generator, reused rather than rebuilt) and generate labelled known groups and graded levels from the R6-004 songs, labels from construction: repetition level (0, 20, 40, 60, 80, 100% of bars replaced by repeats), loop vs form (one section looped vs the same material in an A-B-A' form), motif recurrence count (0..6 planted occurrences), and graded degradations (pitch-shuffle fraction, onset jitter in ticks, chord-mismatch fraction, register-collision count, velocity flattening, rhythmic density); the one-level `validity::degrade` of MG-287 becomes a preset of these classes rather than a second generator. The level set is generated once and its manifest sha256 is committed by this feature (review findings 8 and N15: the independence from metrics comes from the generator never reading or calling a metric implementation, labels being direct counts on the planted notes, and the hash freeze, not from batch order; other Round 6 features may change metric code before or after this one); the E43 entry freezes that hash for its main-set stratum and the runner refuses any other level set; levels of the sealed holdout songs are generated by the same library on the R6-230 evidence build after unsealing
- Acceptance: Each level is reproducible from (song, construct, level, seed); the planted quantity measured directly on the output equals its label (e.g. 40% planted gives 40% repeated bars); level 0 is byte-identical to the input; the committed manifest hash matches a regeneration; the generator source includes no metric header (checked); `ctest --preset windows-msvc-release -R "^(core\.r6_construct_levels|core\.r6_construct_levels_labels|governance\.r6_construct_levels_frozen)"` passes

**B. MG-258** Pitch statistics

- Scope: Add pitch range, pitch-class entropy, pitch-class transition entropy, unique pitch count, repeated-pitch ratio and register histogram distance if absent.
- Acceptance: Analytic fixtures, transposition tests and unknown handling.

## K23

### Source passage

`docs/lab/eng-support/tools/rp173_trace.py` lines 40-79 @feb9b2842c53

```
    40  GENERIC_TERMS = {"none", "true", "false", "json", "text", "name", "notes", "seed", "plan", "song", "tracks", "track",
    41                   "error", "warning", "ok", "id", "ids", "kind", "role", "roles", "mode", "path", "file", "help"}
    42  
    43> # Hand review (RP-173 FR-005/FR-007): rows read at the audited commit. Each entry replaces the automatic class; the
    44> # automatic class is kept in "auto_class". Evidence lines were read with git show at 44c59d65.
    45> HAND = {
    46>     ("MG-624", "FR-002"): ("direct", "tests/core_standalone/refused_plan_check.cpp:114",
    47>                            "extracted MGL kept, raw reply not stored (:132); size bound exercised at :160"),
    48>     ("MG-630", "FR-009"): ("direct", "tests/core_standalone/album_metrics_check.cpp:368",
    49>                            "determinism and JSON block; Qt-free by the core-only preset"),
    50>     ("MG-632", "FR-010"): ("direct", "tests/round5_listening.cmake:14", "offline CLI package and rank on synthetic fixtures"),
    51>     ("MG-629", "FR-012"): ("direct", "tests/scripts/album_cli_check.py:55",
    52>                            "album show/set/add-track/sequence through the real midigenesis_ws"),
    53>     ("MG-642", "FR-007"): ("direct", "tests/qt/test_real_song_production.cpp:221",
    54>                            "resumeAfterStoredResultSendsNothingTwice (mock adapters)"),
    55>     ("MG-625", "FR-008"): ("direct", "tests/core_standalone/prompt_kit_check.cpp:162", "chord slots block"),
    56>     ("MG-617", "FR-008"): ("direct", "tests/unit/test_mgl_compiler.cpp:676", "unknown theme in IN override -> mgl.sem.unknown_reference"),
    57>     ("MG-629", "SC-001"): ("direct", "tests/core_standalone/album_check.cpp:70", "canonical round-trip bytes equal"),
    58>     ("MG-629", "SC-002"): ("direct", "tests/core_standalone/album_check.cpp:257", "exhaustive sequencing evaluates 24 orders"),
    59>     ("MG-629", "SC-004"): ("direct", "tests/core_standalone/album_check.cpp:401", "stale album change refused (ws.album.stale)"),
    60>     ("MG-640", "FR-003"): ("indirect", "tests/round5_song_album_guide.cmake:2",
    61>                            "guide checked against live CLI usage texts; per-option assertion not read"),
    62>     ("MG-643", "FR-010"): ("indirect", "tests/scripts/test_final_reconcile_round5.py:164",
    63>                            "ledger unchanged is asserted; no-tag and no-network are not"),
    64>     ("MG-641", "FR-006"): ("indirect", "tests/core_standalone/round5_journeys_check.cpp:312",
    65>                            "fixed ids and clock are built in; no assertion that records hold no time stamps or absolute paths"),
    66>     ("MG-631", "FR-012"): ("indirect", "tests/core_standalone/pairwise_judge_check.cpp:63",
    67>                            "mock judges used; no assertion that every reported result carries the mock label"),
    68>     ("MG-618", "FR-010"): ("indirect", "tests/CMakeLists.txt:100", "structural: check links only mg_core and runs in the core-only preset"),
    69>     ("MG-619", "FR-016"): ("indirect", "tests/CMakeLists.txt:20", "structural: core-only preset; no file-access assertion"),
    70>     ("MG-634", "FR-010"): ("indirect", "tests/CMakeLists.txt:166", "structural: core-only preset"),
    71>     ("MG-616", "FR-001"): ("direct", "tests/unit/test_mgl_corpus.cpp:269", "every manifest plan passes the default hard gate"),
    72>     ("MG-616", "FR-002"): ("direct", "tests/unit/test_mgl_corpus.cpp:259", "leads stay within two octaves (same test)"),
    73>     ("MG-616", "SC-001"): ("direct", "tests/unit/test_mgl_corpus.cpp:269", "gate pass over the corpus; pre-repair copies fail at :307"),
    74>     ("MG-616", "SC-002"): ("direct", "tests/unit/test_mgl_corpus.cpp:259", "two-octave lead rule"),
    75>     ("MG-615", "FR-005"): ("none", None, "longform.theme_recurrence unknown cases: no test names the metric (git grep recurrence)"),
    76>     ("MG-615", "FR-006"): ("none", None, "longform.theme_recurrence value: no test names the metric"),
    77>     ("MG-621", "FR-020"): ("none", None, "no idempotence (apply twice adds nothing) assertion found"),
    78>     ("MG-642", "FR-015"): ("none", None, "no assertion that resume commits the selected song once"),
    79>     ("MG-638", "FR-009"): ("direct", "tests/unit/test_mcp_registry.cpp:342",
```
[passage cut at 40 lines]

### Candidate items

**A. RP-164** X8 recorded LLM plans offline: replay the 183 accepted Claude/Qwen MGL plans of MG-286 through the pinned build (validator, determinism, roundtrip, cross-build MIDI identity, plan+engines vs parser-only arms A0-A3 on the same 30 prompts)

- Scope: X8 recorded LLM plans offline: replay the 183 accepted Claude/Qwen MGL plans of MG-286 through the pinned build (validator, determinism, roundtrip, cross-build MIDI identity, plan+engines vs parser-only arms A0-A3 on the same 30 prompts)
- Acceptance: Analysis plan committed (exp/x8-plan.md, sha256 in the commit message) before any run; pinned binaries d5590d71/69333a75 verified by sha256; 0 USD, zero outbound connections, no model call; results per arm and provider in exp results with counts (census, no Wilson intervals for deterministic outcomes) and paired contrasts within provider only; recorded-vs-current midi_sha256 identity reported; nulls and not_estimable reported as such; full Spec Kit run under specs/rp-164-x8-recorded-plans with 0 unchecked checklist items.

**B. MG-049** Theme recurrence

- Scope: Reintroduce motifs with variation and orchestration across distant sections.
- Acceptance: Motif IDs and similarity reports demonstrate planned recurrence.

**C. MG-615** Theme recurrence for MGL songs

- Scope: Register MGL THEMEs as project motifs and tag their notes so longform.theme_recurrence measures them; report unknown, not 0, when no notes are tagged (research EP-3)
- Acceptance: A compiled corpus song with a chorus hook reports theme recurrence of at least 0.3; untagged imported MIDI reports unknown; fixture hashes kept or changed explicitly

**D. MG-656** Fault-injection decorator over the scripted mock provider

- Scope: A thin decorator over the existing ScriptedModelProvider (include/midigenesis/ai/provider.h; authored scripted replies, isMock() true) that injects refusals, malformed output, truncated streams, timeouts, 429/5xx, uncertain delivery, latency and cost on a declared schedule for experiment dry runs. It replays nothing: authored replies come from ScriptedModelProvider and recorded replies only from the existing ReplayProvider (include/midigenesis/ai/audit.h) and its strict extension; MockProvider (include/midigenesis/ai/ai.h) stays unchanged. The decorated provider never counts as a real model and is labelled `mock` in every manifest
- Acceptance: Dry runs of every provider arm complete at 0 USD with label `mock`; mock results are never reported as model results; `ctest --preset windows-msvc-release -R "^(core\.r6_mock_provider)"` passes

**E. MG-214** Form specialist

- Scope: Plan theme return, contrasting section, development and climax.
- Acceptance: Recurrence constraints and form-aware checks.

## K24

### Source passage

`docs/lab/round6/experiments-r6.md` lines 842-881 @feb9b2842c53

```
   842  - **Units, sample size and power or precision**: 35 grid cells x 7 stages x 30 timed iterations in one process per cell; 24 R6-004 songs as realism points. Descriptive: no population of hosts or loads is sampled, so no interval is read as a population estimate.
   843  - **Primary metric**: Log-log slope of full-pipeline median wall time against note count (least squares over the 35 cell medians), described with its range over the repeat census.
   844  - **Secondary metrics**: Per-stage slopes; peak working set slope; time and memory at 160 bars x 8 tracks; stage share of total time; repeat-census ratio of medians per cell.
   845> - **Analysis plan**: Least-squares slopes on log medians per cell, reported descriptively next to the repeat census; no hypothesis test, no interval presented as inference and no comparison with a threshold (Georges et al. 2007 for reporting repeated timings). Timings are single-process measurements on one host without load control.
   846> - **Methods (R6-127 ids)**: none
   847> - **Fallback method**: descriptive
   848> - **Support predicate**: descriptive: slopes and timings reported for the stated host and build; void if a stage is missing; never moves a claim
   849> - **Stopping rule**: Stop after the full census; no early stop and no abort on load.
   850> - **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
   851> - **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
   852> - **Cost class**: offline
   853> - **Falsifier**: None as a claim test (descriptive); the run is void if a stage is missing from the timing report or the build is not the R6-230 evidence build.
   854> - **Back to the paper if supported**: The paper may replace 'no systems measurements' with the described single-process timings for the stated host and build, labelled as taken without load control; this never moves a claim reason (descriptive census, no family).
   855> - **Back to the paper if null**: Not applicable (descriptive).
   856> - **Back to the paper if contrary**: A stage whose slope looks superlinear is named in the paper with its range and a bug is filed; no claim is moved.
   857> 
   858> ## E47
   859> 
   860> **Critique counterfactual fault recall**
   861> 
   862> - **Research question**: Does the independent critic mention a planted musical fault at its location and stop mentioning it after the fix?
   863> - **Claims and reasons**: C04-R3, C06-R4, C06-R1
   864> - **Evidence weight**: contrast
   865> - **Claim family (Holm)**: C04-R3
   866> - **Claim reasons it may move**: C04-R3
   867> - **Features**: R6-163
   868> - **Design (arms, baselines, ablations)**: Planted-fault pairs (faulted vs original) with labels from construction. Arms: independent critic at the shipped threshold 0.15 (primary), thresholds 0.10/0.25 (ablation), guard-fact detector (brief bands), mock commentary carrying the findings (plumbing check). Baseline: random-locator critic (findings shuffled over bars, 1,000 permutations). No recorded-response stratum: stored critiques have no counterfactual pairs.
   869> - **Build configuration per arm**: every arm: release
   870> - **Units, sample size and power or precision**: 24 R6-004 songs x 6 fault classes x 2 sizes = 288 pairs; unit of analysis = song (24; each song contributes its 12 pairs). With 24 paired songs an exact one-sided Wilcoxon signed-rank test has about 0.8 power near a standardised paired effect of 0.55 at one-sided alpha 0.05; the MDE at n = 24 is stated before the run. Per-class Wilson half-width about 0.14 at rate 0.5 (n = 48), descriptive.
   871> - **Primary metric**: One primary: per song, fault recall at threshold 0.15 over its 12 planted pairs (share whose critique mentions the expected metric family at the planted locator) minus the same song's expected recall under the random-locator baseline; one one-sided exact Wilcoxon signed-rank test over the 24 song differences (one p-value).
   872> - **Secondary metrics**: Per-class fault recall with Wilson intervals; post-fix persistence rate; recall by fault size; recall vs random-locator baseline; guard-fact arm recall; threshold ablation; mock commentary carry-through rate. Registered secondary moved here from the cut red-team battery (one analysis, no second verdict ledger): RT-C05-1, the share of planted faults for which the deterministic diagnosis tool (MCP evaluate_diagnose) points away from the planted locator (counterargument upheld if above 0.25; the MCP trial misled on 2 of 4 songs).
   873> - **Analysis plan**: Primary: one-sided exact Wilcoxon signed-rank test on the 24 per-song differences (recall minus random-locator expectation), Hodges-Lehmann shift with song-resampling percentile bootstrap 95% CI (10,000, seed 20261203); the entry records its raw p only and joins family C04-R3, whose Holm adjustment is computed once in R6-090 over the family's final primaries. Pre-named fallback if the runner refuses the Wilcoxon test: exact sign test on the same 24 differences. Secondaries (per-class recall vs baseline, persistence, threshold ablation, guard-fact arm, RT-C05-1) form the entry's exploratory Benjamini-Hochberg family with Wilson intervals; they never move a claim.
   874> - **Methods (R6-127 ids)**: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, wilson_ci, exact_binomial, bh_fdr
   875> - **Fallback method**: sign_test
   876> - **Support predicate**: holm_p < 0.05 (family C04-R3, computed in R6-090) and hodges_lehmann_shift > 0 over the 24 song differences
   877> - **Stopping rule**: Fixed set; no interim looks.
   878> - **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
   879> - **Seeds and pinning**: Seeds from the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, compiler full version and flags, engine version; binary sha256 informational, R6-003); fixture set pinned by its manifest hash (R6-004); entry hash checked by the R6-002 runner.
   880> - **Cost class**: offline
   881> - **Falsifier**: The primary does not support (Holm-adjusted p >= 0.05 in family C04-R3, or Hodges-Lehmann shift <= 0): the critic does not locate planted faults better than a random locator.
```
[passage cut at 40 lines]

### Candidate items

**A. MG-809** E52 key-estimation accuracy, agreement and chord-map circularity

- Scope: Run E52 through the R6-002 runner calling only `midigenesis_ws studio theory key` in notes_only and shipped modes with three profile sets and both bass weights, plus the frozen reference key finder, on the 4,320 R6-176 key passages and the contradiction cases. It runs before any experiment that cites the realised-key check
- Acceptance: Registered analysis ran; result recorded (including null or contrary) with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e52)"` passes; done when the registered analysis of E52 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**B. MG-805** E49 MGL grammar-fuzz census

- Scope: Run E49 through the R6-002 runner calling only `midigenesis_ws studio mgl fuzz --mode grammar|uniform|bytes` and `studio mgl roundtrip` (bytes mode is the MG-166 mutation baseline): valid derivations, invalid-by-construction mutants and seeds from R6-004 and stored Round 5 MGL through every stage with crash, time, diagnostic-bound, stability and round-trip checks
- Acceptance: Registered analysis ran; result recorded (including null or contrary) with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e49)"` passes; done when the registered analysis of E49 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**C. MG-806** E50 diagnostic information and fix effectiveness in a repair loop

- Scope: Run E50 through the R6-002 runner calling only `midigenesis_ws studio mgl repair` and `studio mgl validate`: seeded and mined errors under four diagnostic-information arms, scored for one-turn repair and collateral change. The primary runs on the mock provider (a frozen scripted mechanical repairer, R6-032) and is a mechanism result about the information in the diagnostics, never a model result. Recorded model repair turns are not re-scored here: their funnel is E58 part 3 (block a10) on the MG-286 cells. A paid repairer is an optional extension (not part of pass; needs a new owner cap)
- Acceptance: Registered analysis ran; result recorded (including null or contrary) with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e50)"` passes; done when the registered analysis of E50 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**D. MG-803** E47 critique counterfactual fault recall

- Scope: Run E47: planted-fault pairs on the deterministic critic, guard-fact, diagnosis-tool and mock arms; no recorded-response arm (stored critiques have no counterfactual pair); optional paid or local LLM critic arm named only as an optional extension (not part of pass; needs a new owner cap)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e47)"` passes; done when the registered analysis of E47 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**E. MG-812** E57 descriptive re-measurement: LLM plan vs parser-only route on the tuning prompts

- Scope: Run E57 (weight reanalysis): the accepted recorded plans of each LLM arm re-realised with their cell seeds (`studio reproduce`, R6-009) next to the parser-only stand-ins P-text and P-hint and the current-build A0-A3 engines (`studio lab arm`, R6-011) on the same 30 tuning prompts and seeds, all scored by `studio adherence` (R6-007, KeyEvidence::NotesOnly) against the R6-220 attribute sidecar; plus a shuffled-brief control (every plan scored against a fixed derangement of the prompts) and a random valid-plan baseline (plans sampled from the R6-166 grammar export by a stdlib sampler, kept when `studio reproduce` compiles them without error); reported descriptively with the X8 discordant counts
- Acceptance: Registered descriptive analysis ran; ITT and per-protocol counts recorded separately per provider with manifest and the X8 counts; `ctest --preset windows-msvc-release -R "^(research\.r6_e57)"` passes; done when the registered analysis of E57 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**F. MG-811** E56 descriptive re-analysis of the MG-286 recorded arms

- Scope: Run E56 (weight reanalysis) on the recorded MG-286 cells read through the R6-220 loader, with no provider call: re-realise every accepted plan with its cell seed on the evidence build (`studio reproduce`, R6-009), score the realisation with `studio adherence` (R6-007, realised key from KeyEvidence::NotesOnly) against the prompt's stated attributes from the R6-220 sidecar, re-derive the A4 refined scores offline with `studio lab` (R6-011), and describe the recorded arms paired by prompt within provider, next to the X8 counts
- Acceptance: Registered descriptive analysis ran on the stored cells with zero provider calls; integrity table and result recorded with manifest, the X8 counts and the stated limits; `ctest --preset windows-msvc-release -R "^(research\.r6_e56)"` passes; done when the registered analysis of E56 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**G. RP-180** Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update

- Scope: Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update
- Acceptance: specs/rp-180-review-wave-fact-audit: docs/lab/paper/archive/review-wave2/ with citation-health.json/.md covering every work in sources.json (retracted 0 or flagged, preprints with a found version of record listed), fact-check reports covering every manuscript section with each wrong statement fixed or justified, five referee reports, evidence/literature/review-round16-*.json verifications, every new objection answered with a type, claim-strength.md round-2 grades, manuscript 7.1 updated, metered OpenAlex spend within the pass cap, 0 unticked checklist items

**H. MG-804** E48 unsupported-statement rate and explanation consistency

- Scope: Run E48: checker validation on the frozen R6-211 statement set (labels from a separate generator), splitter recall on real stored text, the descriptive unsupported/contradicted statement rate on the stored-critique subset (R6-160) and on mock commentary, plus the cross-seed flip-without-local-change rate of the critic
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e48)"` passes; done when the registered analysis of E48 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**I. MG-802** E46 performance scaling census

- Scope: Run E46: descriptive single-process timings of the full pipeline and each stage over bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16} on the R6-230 evidence build and one stated host, with no load check (parallel agents may share the machine; the result says so); weight census, no family, moves no claim reason; optional second-host arm (not part of pass; needs owner hardware)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e46)"` passes; done when the registered analysis of E46 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**J. RP-176** Full re-read audit of every counted evidence link: re-open all 373 hash-verified cached PDFs and check identity, locator, every quoted number, finding, entailment, directness and each manuscript sentence that cites the work; report defects with exact fixes

- Scope: Full re-read audit of every counted evidence link: re-open all 373 hash-verified cached PDFs and check identity, locator, every quoted number, finding, entailment, directness and each manuscript sentence that cites the work; report defects with exact fixes
- Acceptance: specs/rp-176-reread-audit: per-claim audit files docs/lab/paper/archive/reread-audit/reread-CXX.json covering 373/373 counted links (sha256 re-verified, per-link verdict ok/minor/major with exact fix), docs/lab/paper/archive/reread-audit/reread-summary.md, every major defect fixed in evidence/literature/*.json or the manuscript with a wording_log entry, register regenerated, 0 unticked checklist items

**K. MG-807** Validity results into metric cards and paper tables

- Scope: Fold E41, E43 and E44 results into the metric cards and the paper's metric tables through the R6-058 evidence bridge: per-metric relation, known-groups and monotonicity verdicts, redundancy clusters and the effective number; a summary page lists failing, redundant and undetermined metrics with their result files
- Acceptance: Every card verdict cites a result file whose sha256 matches the R6-058 bridge; metrics without results stay `untested`; the summary's counts equal the cards' counts; `ctest --preset windows-msvc-release -R "^(governance\.r6_validity_cards_cite_results|docs\.r6_validity_summary)"` passes

**L. MG-808** E51 theory-checker precision, recall and disagreement

- Scope: Run E51 through the R6-002 runner calling only `midigenesis_ws studio theory check` and `studio theory export-notes`, plus the frozen reference checkers on the exported note lists, on the R6-176 test split and on unlabelled R6-004 songs and engine output: per-rule precision and recall against construction labels with Wilson intervals (the only accuracy measure), and product-reference agreement reported as descriptive inter-implementation agreement with categorised disagreements
- Acceptance: Registered analysis ran; result recorded (including null or contrary) with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e51)"` passes; done when the registered analysis of E51 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

## K25

### Source passage

`docs/lab/reference/mcp/protocol.md` lines 539-545 @feb9b2842c53

```
   539  Windows quoting) and the host-side tool names (`mcp__midigenesis__<tool>` with dots replaced by underscores) for allow-lists.
   540  Claude Code registration was observed with a real client (row 11); Claude Desktop is documented only (row 12).
   541  
   542> ## Updating this pin
   543> 
   544> Re-fetch P1..P15, compare with the facts above, then change the constant, this file, the oracle fixture and the matrix in
   545> one commit; tests fail if the documented list and the constant diverge.
```

### Candidate items

**A. MG-651** Stable goldens: structural MCP oracle, one update path, pin classes

- Scope: Make golden maintenance cheap without weakening determinism (RP-170 P1-P5): (P1) the MCP stdio interop test keeps exact checks on protocol shape (ids, jsonrpc, exactly one of result or error, line count, stderr) but compares `tools/list` as the sorted tool names plus one schema digest per tool, one tool per line, and masks embedded content hashes as `@VERSION@`-style tokens (`@MODEL_REF_SHA@`, `@SCHEMA_SHA@`) checked against the header constants; (P2) one `--update-goldens` front end (scripts/update_goldens.py) regenerates every golden class from the built binaries, needs `--reason`, refuses a dirty tree or a stale build and writes a diff report (old and new hashes, changed lines or tools, reason); (P3) tests/fixtures/pins-manifest.json labels every pinned hash in tests/ and include/ as `determinism` or `behaviour`: a determinism pin changes only by adding a new version with a reason (changing one in place fails), a behaviour pin gets a property or tolerance check beside its hash; (P4) a governance check fails when a commit modifies a fixture-class file without a product change in the same commit, a `Re-pin-cause: <sha or MG id>` line or a reason entry in the fixture, with a negative self-test per allowed form; (P5) derived files read kModelReferenceSha256 (include/midigenesis/mgl/examples.h) at test time instead of copying it, so a model-reference text edit changes exactly one checked-in hash. Scheduled right after the bootstrap; every later build feature that edits files under tests/ depends on it
- Acceptance: adding a tool to a planted registry changes exactly one golden line and a planted model-reference text edit changes exactly one checked-in hash; `update_goldens.py` without `--reason`, on a dirty tree or on a stale build exits non-zero and with a reason writes the diff report; the manifest lists every hash constant in tests/ and include/ with its class and an in-place change of a determinism pin fails; the re-pin cause check flags a planted commit without a cause and accepts each of the three allowed forms; the determinism pins stay exact and unchanged: cli.mgl_compile_deterministic_midi, cli.mgl_compile_deterministic_project, cli.mgl_corpus_reproduce, cli.reproduce and core.regression_library pass with tests/fixtures/regression/library_v*.txt, the corpus midi_sha256 pins and the exact.mgl oracle in oracle.json byte-identical; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.r6_mcp_interop_structural|governance\.r6_update_goldens_report|governance\.r6_pin_manifest|governance\.r6_repin_cause|governance\.r6_model_ref_single_source|cli\.mgl_compile_deterministic_midi|cli\.mgl_compile_deterministic_project|cli\.mgl_corpus_reproduce|cli\.reproduce|core\.regression_library)"` passes

**B. MG-1038** F11-2 SMF product/oracle overlap compare and program-change rule

- Scope: product/oracle overlap compare, vel 0, channel/program/CC/bend; program-change rule. Handle F11-2; group G9 (Wave 2). Start: PRE. Files: src/midi/smf.cpp, smf.h (error text, clip helpers), tests/export/smf_contract/. Shared files: S12. Draft predecessors: MG-1037
- Acceptance: R8F11-AC03, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

## K26

### Source passage

`docs/lab/paper/evidence/literature/C09.json` lines 923-962 @feb9b2842c53

```
   923       "revision": 2,
   924       "change": "moved from links to contrary per review (weak support; better used as a caveat)"
   925      },
   926>     {
   927>      "work_key": "doi:10.1145/3546944",
   928>      "title": "A Characterization Study of Merge Conflicts in Java Projects",
   929>      "authors": "Bowen Shen; Muhammad Ali Gulzar; Fei He; Na Meng",
   930>      "year": 2023,
   931>      "venue": "ACM Transactions on Software Engineering and Methodology",
   932>      "doi": "10.1145/3546944",
   933>      "arxiv": "",
   934>      "openalex": "W4283831104",
   935>      "url": "https://doi.org/10.1145/3546944",
   936>      "version": "published",
   937>      "access": "full_text",
   938>      "locator": "Abstract; Sec 1 (117,218 merging scenarios; 15,886 with textual conflicts, 79 build, 33 test); Sec 5 Table 5 (64% resolved by keeping one side)",
   939>      "finding": "Replaying 117,218 merging scenarios in 208 Java repositories, 15,886 (13.6%) had textual conflicts, plus 79 build and 33 test conflicts; build and test conflicts were harder to detect and resolve, and developers resolved 64% of true textual conflicts by taking all edits from one side.",
   940>      "entailment": "mixed: branches did isolate work until merge (not disputed); recombining isolated work had a measured, recurring cost.",
   941>      "bearing": "Limits R3 to isolation and whole-alternative promotion: the frequent resolution \"keep one side\" is what whole-alternative promotion does, while merging carries the measured conflict cost.",
   942>      "context": "Open-source Java projects; automated textual merge, compile and test.",
   943>      "limitations": "Code, text merge; Java only; not music data.",
   944>      "directness": "indirect",
   945>      "music_domain": false,
   946>      "counterevidence": "n/a (contrary entry)",
   947>      "quote": "higher-order conflicts are harder to detect and resolve",
   948>      "cache_sha256": "70f5a7eedd65974819c1c5a84baa814aef7d44689f998a36e8b463d96b0f9340",
   949>      "cache_file": "docs/pdf/redteam-c09-shen2023-merge-conflicts-java.pdf",
   950>      "source_url": "https://doi.org/10.1145/3546944",
   951>      "revision": 3,
   952>      "merged_from": "redteam-RP-146",
   953>      "review_status": "awaiting re-review",
   954>      "verification": {
   955>       "identity": "Crossref doi:10.1145/3546944: title, 4 authors, TOSEM 2023 match",
   956>       "cache": "docs/pdf/redteam-c09-shen2023-merge-conflicts-java.pdf sha256 recomputed, matches",
   957>       "locator": "Sec 1 counts read (13.6% computed as 15,886/117,218); Sec 5 64% (206/320) read",
   958>       "date": "2026-12-03",
   959>       "by": "RP-072 (red-team reconciliation RP-146)"
   960>      }
   961>     },
   962>     {
```
[passage cut at 40 lines]

### Candidate items

**A. MG-676** Archive data-only renders and cross-version fixture

- Scope: Portable archives include data-only renders (SMF per revision head and a plain JSON note list) so a reader without MidiGenesis gets notes; add a cross-version archive fixture opened by every later build
- Acceptance: Archive contains SMF and note JSON matching the score; the committed fixture opens and reproduces; `ctest --preset windows-msvc-release -R "^(core\.r6_archive_data_only|core\.r6_archive_cross_version)"` passes

**B. MG-058** Ambience engine

- Scope: Combine slow stochastic changes, drones, tonal textures and evolving patterns.
- Acceptance: Long composition has defined duration, no unbounded note density.

**C. MG-567** Archive portability test

- Scope: Move workspace archive to clean path/machine without credentials
- Acceptance: Score/history/tasks restore; no raw secret or DPAPI dependency for song

**D. MG-353** Portable archive

- Scope: Export consistent database snapshot plus manifest and optional licensed assets into single .mgarchive
- Acceptance: No WAL sidecar dependence, no credentials/transcripts by default; hash verified

**E. MG-041** Drum engine

- Scope: Generate kick/snare/hat patterns, fills, ghost notes and velocity accents.
- Acceptance: GM drum mapping, transition fills and no stuck notes.

## K27

### Source passage

`docs/lab/engineering/rounds/round6/style-bands-sources.json` lines 561-578 @feb9b2842c53

```
   561        "cache_sha256": "aa1d0a6a2481f12527f0c050124272d9025ab6c1e08763fbf7c1aedb319d604b",
   562        "status": "literature-only, not transcribed"
   563      },
   564>     {
   565>       "source_key": "C16-R3:doi:10.1038/s42005-022-00995-z",
   566>       "claim_reason": "C16-R3",
   567>       "work_key": "doi:10.1038/s42005-022-00995-z",
   568>       "title": "Downbeat delays are a key component of swing in jazz",
   569>       "year": 2022,
   570>       "locator": "Abstract; Results Fig. 1-2 (p. 3), experiment and Fig. 4, Table 1 (pp. 4-5); Methods (online experiments, 19 semiprofessional and 18 professional musicians)",
   571>       "quote": "Manipulating the onset timing of MIDI piano jazz recordings against a quantized rhythm section, 37 professional and semiprofessional jazz musicians rated versions with slightly delayed soloist downbeats and synchronized offbeats as swinging more than the quantized original (odds ratio 7.48, p < 0.001), while uniformly delayed versions did not differ from it; in 456 Weimar Jazz Database solos many soloists show small positive downbeat delays.",
   572>       "lit_record": "docs/lab/paper/evidence/literature/C16.json",
   573>       "cache_sha256": "248a479c203ba602083960b54d5c97f8882463d27b1c5e03a51be3703fee9113",
   574>       "status": "literature-only, not transcribed"
   575>     },
   576      {
   577        "source_key": "C16-R4:ismir:2004-151",
   578        "claim_reason": "C16-R4",
```

### Candidate items

**A. MG-232** Groove algorithms

- Scope: Implement accent redistribution, correlated timing deviations, laid-back bass, push-pull ensemble, swing ratio curve and ghost-note variation.
- Acceptance: Six distinct approaches; zero amount identity and bounded timing.

**B. MG-203** Lead composer

- Scope: Plan genre, mood, tempo, form, energy and musical narrative.
- Acceptance: Long-form plan and explicit intent constraints.

**C. MG-421** Move and resize

- Scope: Drag preview with constrained pitch/time, edge handles and commit on release
- Acceptance: Cancellation restores original; lock/negative duration refused

**D. MG-1063** F18-a (slice 1) Rhythm guide, swing and kick/bass accents

- Scope: rhythm guide type; swing; kick/bass accent relationship; energy/space; coordinated branch; guided bass as a new operation version. Handle F18-a (slice 1); group G15 (Wave 3). Start: PRE. Files: bass_interaction.*, rhythm_guide.* (new), tests/core_standalone/rhythm_guide_check.cpp. Shared files: S13b. Draft predecessors: MG-1010, MG-1054, MG-1068 (coordinated flag), MG-1037; MG-1044 (soft, paired DEV-X1 run). Later-id ordering (kept out of the Dependency line): MG-1068
- Acceptance: R8F18-AC01, AC02, AC05 (round8-master-plan.md section 6); the feature's spec names the tests for each

## K28

### Source passage

`docs/lab/engineering/runs/o-test.sh` lines 1-40 @df11201c31c6

```
     1> #!/bin/sh
     2> # No-send refusal tests for o-wrap.sh (lane O; protocol O fed116b43 febea772..., rulings §43, checklist b30 section 4).
     3> # Each refusal case must exit 97, log REFUSED, and start no binary (no new BINARY-START line in O-operator.log);
     4> # cases marked (bin) pass the argument checks and are refused after a read-only spend-total or dry run, so they must
     5> # start no aisong send. Positive mock checks use --mock yes (the scripted adapter, nothing sent) with a scratch ledger.
     6> # Usage: O_LOG=<scratch>/O-run.log O_OUT=<scratch>/O O_STATE=<scratch>/state sh o-test.sh SCRATCH_DIR
     7> # Refuses to start unless all three overrides are set and point under SCRATCH_DIR (never the real record folders).
     8> W=C:/GIT/MidiGenesis-tmp/o-wrap.sh
     9> SCR=$1; [ -n "$SCR" ] || { echo "usage: O_LOG=... O_OUT=... O_STATE=... sh o-test.sh SCRATCH_DIR"; exit 2; }
    10> for v in "$O_LOG" "$O_OUT" "$O_STATE"; do case "$v" in "$SCR"/*) ;; *) echo "o-test.sh: O_LOG, O_OUT and O_STATE must all be set under $SCR; refusing to start"; exit 2;; esac; done
    11> case "$SCR" in *MidiGenesis-out*|*MidiGenesis-tmp*|*"MidiGenesis Studio"*) echo "SCRATCH_DIR must be a scratch folder"; exit 2;; esac
    12> export O_LOG O_OUT O_STATE; LOG=$O_LOG; mkdir -p "$O_OUT" "$O_STATE" "$(dirname "$O_LOG")"
    13> REPO=C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769
    14> brief() { grep "^$1|" C:/GIT/MidiGenesis-out/midi/briefs/m-batch-briefs-v1.txt | cut -d'|' -f2- | tr -d '\r'; }
    15> B1=$(brief lofi-1); BP=$(brief pop-1)
    16> C="--provider claude --model claude-opus-5-5 --share optimised --stream optimised --keys key-5 --effort high --duration 180 --timeout 600 --repo $REPO"
    17> P="--aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65536"
    18> pass=0; fail=0; touch $LOG
    19> # expect97 NAME [bin] -- wrapper args : rc 97, REFUSED logged, no BINARY-START (bin: no aisong send start)
    20> expect97() { name=$1; shift; mode=""; [ "$1" = bin ] && { mode=bin; shift; }; shift
    21>   n0=$(wc -l < $LOG); out=$(sh "$WR" "$@" 2>&1); rc=$?; new=$(tail -n +$((n0+1)) $LOG)
    22>   if [ "$mode" = bin ]; then started=$(echo "$new" | grep -c "BINARY-START.*aisong send"); else started=$(echo "$new" | grep -c "BINARY-START"); fi
    23>   if [ $rc = 97 ] && echo "$new" | grep -q REFUSED && [ "$started" = 0 ]; then pass=$((pass+1)); r=PASS; else fail=$((fail+1)); r=FAIL; fi
    24>   echo "$r  $name: rc=$rc starts=$started :: $(echo "$out" | grep REFUSED | sed 's/.*REFUSED (O wrapper, row [^)]*): //' | head -1)"; }
    25> WR=$W
    26> # order, arm and preset
    27> expect97 "out-of-order row (5 first)" -- 5 aisong $C $P --seed 4 --brief-id pop-1 --brief "$BP" --role-tool-turns 32 --dry-run yes
    28> expect97 "wrong arm: row 1 (O) given O-min options" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tools off --dry-run yes
    29> expect97 "O/O-min swap: row 2 (O-min) given O options" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
    30> expect97 "O-min with --role-tool-turns 2" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tools off --role-tool-turns 2 --dry-run yes
    31> expect97 "O-min with --role-tool-turns 32" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tools off --role-tool-turns 32 --dry-run yes
    32> expect97 "O-min without --role-tools off" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --dry-run yes
    33> expect97 "O with --role-tools off" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --role-tools off --dry-run yes
    34> expect97 "O with --role-tools on" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --role-tools on --dry-run yes
    35> expect97 "O with --role-tool-turns 31" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 31 --dry-run yes
    36> expect97 "O-min with --role-tools none" -- 2 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tools none --dry-run yes
    37> expect97 "preset: --aisong-repairs 4" -- 1 aisong $C --aisong-repairs 4 --role-max-tokens 4096 --session-output-tokens 65536 --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
    38> expect97 "preset: --session-output-tokens 65535" -- 1 aisong $C --aisong-repairs 5 --role-max-tokens 4096 --session-output-tokens 65535 --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
    39> expect97 "preset: --role-max-tokens absent" -- 1 aisong $C --aisong-repairs 5 --session-output-tokens 65536 --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --dry-run yes
    40> expect97 "preset file with a wrong sha (--preset-file/--preset-sha256 not allowed)" -- 1 aisong $C $P --seed 4 --brief-id lofi-1 --brief "$B1" --role-tool-turns 32 --preset-file C:/x.json --preset-sha256 0000000000000000000000000000000000000000000000000000000000000000 --dry-run yes
```
[passage cut at 40 lines]

### Candidate items

**A. MG-607** Real provider connect check

- Scope: Owner-approved small real run: paste-key connect with Claude and auto-detected local Qwen, one AI song end to end
- Acceptance: Within an owner-set spend cap; evidence recorded; mocks never counted as real

**B. MG-496** Provider integration gate

- Scope: Run offline, mock Claude/Qwen, consent revoke and provider-switch scenarios; optional approved real smoke; include curated MCP tool-loop scenarios for Claude and Qwen
- Acceptance: All durable outputs survive; network count and actual/model evidence separate; tool calls bounded, audited, grant- and lock-checked; tool use never bypasses consent or budget

## K29

### Source passage

`docs/lab/engineering/rounds/round7/wsl-trial-2026-12-07.md` lines 37-43 @feb9b2842c53

```
    37  | T3 | theory oracle command quoted as one token for sh (core.r6_theory_voice_checkers, core.r6_theory_v2_checkers) | 2 | process seam |
    38  | T4 | CMake 3.29 features (cmake_language(EXIT), minimum 3.29 in build_token, gate and owner scripts) on Ubuntu's 3.28.3 | ~20 | CI / presets |
    39  | T5 | floating results differ from Windows pins (core.metric_baseline 1 ulp, r7_stats_python_rng gauss, r6_stats_parity, r6_stats_power, r6_stats_reference_values) | 5 | mg_core determinism; follows the C42 / reproduction-rules 2a rule |
    40> | T6 | segfaults at start: core.r6_pin_model, core.r6_album_dup_guard, cli.r6_studio_keys | 3 | mg_core loaders, credential |
    41  | T7 | core.run_policy `std::bad_alloc` in apply rules | 1 | mg_core orchestration |
    42  | T8 | core.workspace_backup_schedule_standalone prune failure code | 1 | platform seam (file deletion) |
    43  | T9 | ledger fixtures with Windows separators / CRLF (record/set/bind diffs, validator, wording, extend negatives, amend sequence) | ~10 | ledger |
```

### Candidate items

**A. MG-792** E32 near-duplicate guard calibration and album duplicate rate

- Scope: Run E32 through the R6-002 runner calling only `midigenesis_ws studio album duplicates` and `studio auto album`: calibrate the R6-102 threshold on one fold of planted near-duplicates and intended-reuse pairs, freeze it, measure recall and false flags on the other fold, and the same the other way round (2-fold cross-fit, 24 test songs), then count near-duplicate pairs in album-loop runs with the guard off and on
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e32)"` passes; done when the registered analysis of E32 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**B. MG-848** Checks batch: governance core (architecture, Qt-free core, privacy, threat model)

- Scope: Port these checks to `mg_repo_check` subcommands (one subcommand per script, same options where the tests pass them, same defect wording where a test or a guide matches it) and switch their CTest registrations to the subcommand under the same test names: arch_check.py, qt_free_core_check.py, qt_forward_decl_check.py, workspace_access_check.py, accessibility_claims_check.py, provider_privacy_check.py, threat_check.py. governance.qt_free_core and governance.architecture are CLAUDE.md guards: their verdicts must not change, and the configure-time mg_core link check stays as it is. The Python harnesses under tests/scripts/ that drive the ported checks (the 'via harness' column of docs/lab/process/cleanup-2026-12/scripts-inventory.md) are folded in: a negative case becomes a fixture file plus a `WILL_FAIL` or `PASS_REGULAR_EXPRESSION` test, a multi-step case becomes a `cmake -P` driver; no harness stays in Python. Parity before deletion: before a Python or PowerShell file is deleted, its C++ or CMake replacement is run beside it on the current tree and on every planted negative fixture of its tests, and both verdicts (exit code and the defect lines) are recorded in .autonomy/evidence/<MG>/parity.md; the old file is deleted in the same commit that switches its CTest registration; `ctest --preset windows-msvc-release -N` lists exactly the same test names before and after (the list diff is recorded). Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download
- Acceptance: every listed CTest name still exists and passes on main, each negative test still fails on its planted defect, the parity record shows identical verdicts for all 7 ported scripts, `git ls-files` no longer lists them or their harnesses, and governance.r6_repo_check_batch_parity passes; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.architecture|governance\.architecture_negative|governance\.qt_free_core|governance\.qt_free_core_selftest|governance\.qt_forward_decl|governance\.qt_forward_decl_negative|governance\.workspace_access|governance\.workspace_access_negative|governance\.accessibility_claims|governance\.provider_privacy|governance\.threat_model|governance\.r6_repo_check_batch_parity)"` passes

**C. MG-746** Album near-duplicate guard with intended-reuse exemption

- Scope: Pairwise and section-level near-duplicate guard across an album, built only from the one detector library: the R6-219 representations (resemblance and containment), the R6-008 originality screen as the whole-track near-literal detector and R6-019 fingerprints; occurrences of bible motifs located by R6-099 are masked before comparison so intended reuse is not counted; a provisional threshold per representation; the report names detector, representation, threshold and masked spans; exposed as `midigenesis_ws studio album duplicates --json` and usable as a selection guard
- Acceptance: Planted transposed, re-rhythmed, re-voiced and section-transplanted copies are flagged on the right pair and span; songs sharing only bible motifs are not flagged; threshold and detector appear in every report; the guard contains no n-gram or fingerprint code of its own (source check); `ctest --preset windows-msvc-release -R "^(core\.r6_album_dup_guard|core\.r6_album_dup_mask|cli\.r6_album_duplicates)"` passes

## K30

### Source passage

`docs/lab/round6/experiments-r6.md` lines 73-79 @feb9b2842c53

```
    73  
    74  ## E01
    75  
    76> **X1b local determinism census and /fp ablation**
    77  
    78  - **Research question**: Is offline realisation byte-identical across repeated runs and across two build configurations of the installed MSVC toolchain on this machine, and does the /fp mode matter?
    79  - **Claims and reasons**: C20-R1, C03-R4, C20-R3
```

`docs/lab/round6/experiments-r6.md` lines 744-775 @feb9b2842c53

```
   744  - **Back to the paper if contrary**: Violating metrics and engines are named in the paper and marked `relation failed` on their cards; C13-R1 and C20-R2 are narrowed to the components that hold.
   745  
   746  ## E42
   747> 
   748> **Brief-paraphrase robustness of the offline parser**
   749> 
   750> - **Research question**: Does the offline plan path (the no-LLM parser baseline) extract the same explicit targets from strictly meaning-preserving paraphrases of a brief?
   751> - **Claims and reasons**: C01-R1, C01-R3, C03-R3
   752> - **Evidence weight**: check
   753> - **Claim family (Holm)**: none (no inferential p)
   754> - **Claim reasons it may move**: none (cannot move a claim reason)
   755> - **Features**: R6-144
   756> - **Design (arms, baselines, ablations)**: Measured path: offline prose parser (`compilePrompt`/`planFromConstraints`) through `studio song create --until plan`. Pipeline check only: mock provider with authored replies, labelled `mock`, never analysed. No replay arm (lead decision D4). Paraphrases: the R6-141 set, narrowed to strictly meaning-preserving quasi-paraphrase classes of Bhagat and Hovy 2013 (doi:10.1162/coli_a_00166): synonym substitution, function-word variation, change of voice, verb/noun conversion, reorder and numeral spelling; classes that can drop a target or need inference (repetition/ellipsis, unit conversion) are excluded; manifest hash committed before any feature that runs the parser (hash in this entry). Baseline: original brief vs itself (identity, must agree 100%). Ablation: paraphrases using one class at a time to locate sensitivity.
   757> - **Build configuration per arm**: every arm: release
   758> - **Units, sample size and power or precision**: 24 briefs x 10 paraphrases = 240 pairs; unit = brief (mean agreement over its paraphrases; briefs are sampled from the declared 8 genres x 3 constraint levels). Brief-cluster bootstrap for the primary; precision-only (half-width about 0.03 at agreement 0.95).
   759> - **Primary metric**: Offline-parser explicit-field agreement rate (tempo, metre, key, length, section count all equal to the original's), brief-cluster bootstrap 95% CI.
   760> - **Secondary metrics**: Per-field agreement including genre (which explains part of the X2 genre misses); silent-default rate (field filled by fallback rather than the brief); per-class agreement; parse-failure rate.
   761> - **Analysis plan**: Weight check (pass/fail against the threshold 0.90 frozen before the run; no p-value, no claim family): percentile brief-cluster bootstrap 95% CI (10,000 resamples, seed 20261203) for the primary, passed when the lower bound is at least 0.90; pre-named fallback if the runner refuses the cluster bootstrap at 24 clusters: t interval on the 24 brief means; per-field and per-class agreement reported with brief-cluster bootstrap intervals, descriptively.
   762> - **Methods (R6-127 ids)**: cluster_bootstrap_ci
   763> - **Fallback method**: cluster_mean_t
   764> - **Support predicate**: check passes when the brief-cluster 95% CI lower bound of explicit-field agreement >= 0.90 and every field agreement >= 0.90
   765> - **Stopping rule**: Fixed n; no interim looks.
   766> - **Exclusion rules**: Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
   767> - **Seeds and pinning**: Seeds from the 20261203 family listed in the R6-141 manifest; build recorded with compiler full version and flags (R6-003): the R6-230 evidence build (source commit, preset and compiler version decide the build; the binary sha256 is informational); paraphrase set pinned by manifest hash; entry hash checked by the R6-002 runner. Offline parser plus the mock pipeline check only (0 USD); no provider call, no silent provider fallback or switch. Optional extension (not part of pass; needs a new owner cap): a pinned paid or local model arm.
   768> - **Cost class**: offline
   769> - **Falsifier**: Offline-parser agreement below 0.90 (upper CI bound below 0.90) or any field with agreement below 0.90.
   770> - **Back to the paper if supported**: C01-R3 may say the offline parser baseline extracts explicit targets robustly under the tested meaning-preserving paraphrase classes; this describes the baseline the LLM arms are compared with, not the LLM path; a check moves no claim reason.
   771> - **Back to the paper if null**: Agreement not distinguishable from 0.90: reported with the interval; claim limited to the classes that held.
   772> - **Back to the paper if contrary**: The parser drops or alters targets under paraphrase: the failing classes and silent defaults are named, C01-R1/C01-R3 narrowed and a parser bug filed.
   773  
   774  ## E43
   775  
```

`docs/lab/round6/inventory.md` lines 224-224 @feb9b2842c53

```
   224  - experiment: matched three-arm offline-plus-capped run on 24 briefs: (A) LLM writes MGL then compile; (B) LLM writes
```
[passage cut at 40 lines]

### Candidate items

**A. MG-799** E42 brief-paraphrase robustness of the offline parser

- Scope: Run E42: 24 briefs x 10 strictly meaning-preserving paraphrases on the offline parser (the measured path); the mock arm runs only as a labelled pipeline check
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e42)"` passes; done when the registered analysis of E42 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**B. MG-886** Offline prose tempo parser reads "beats per minute" and never defaults silently (MG-716 finding)

- Scope: Product bug found by the MG-716 brief-perturbation robustness harness: on the offline plan path a paraphrased tempo such as "124 beats per minute" (template `syn_tempo_unit`, briefs main-01-p03 and main-01-p08) is not recognised and the plan silently falls back to 120 BPM. `ai::statedTemposInPrompt` with the current grammar already reads the unit, so the implementer first traces which tempo extraction the offline prose plan path actually uses (grammar choice or a separate parser) and fixes that path, Qt-free where the parser lives. Every form `N bpm`, `N BPM`, `NBPM`, `N-bpm`, `N beats per minute`, `N beats a minute` and `tempo N` parses to N on that path; a tempo-like phrase that does not parse is announced as a plan note or diagnostic and the default is never applied silently; the Round 1 grammar (historical goldens) stays byte-identical
- Acceptance: "N beats per minute" and the bpm/BPM forms parse to N on the offline plan path; an unparsed tempo phrase is announced, never silently defaulted; the MG-716 robustness report shows 0 silent tempo defaults on the `syn_tempo_unit` paraphrases (main-01-p03, main-01-p08 and every other brief using that template); Round 1 tempo grammar results are byte-identical; tests named here pass; `ctest --preset windows-msvc-release -R "^(cli\.r6_brief_robustness|governance\.r6_brief_robustness_selftest|core\.r6_prose_tempo_units)$"` passes

**C. MG-636** Engine robustness per section

- Scope: Add a per-section engine fallback with an announced note and list minimum section bars and register minimums in the engine catalogue (research EP-15)
- Acceptance: A full-song compile never fails because of one short section; the catalogue lists the limits; every fallback is announced

## K31

### Source passage

`docs/lab/paper/v2/deviation-log.md` lines 1-40 @feb9b2842c53

```
     1> # Paper v2 deviation log (rule D-1 of decision-rules.md)
     2> 
     3> One row per departure from `decision-rules.md` when it is applied to the Round 6 evidence pack. Empty until then.
     4> 
     5> | Date | Rule id | Reason or claim | Grade by rule | Grade used | Why | Lead |
     6> |---|---|---|---|---|---|---|
     7> 
     8> ## Pre-run analysis notes (recorded before any result; not departures from the decision rules)
     9> 
    10> | Date | Entry | Frozen text | Decision | Recorded by | Effect on grading |
    11> |---|---|---|---|---|---|
    12> | 2026-12-05 | E04 (R6-020) | "24 songs x 7 transforms x 4 sizes = 672 positives" | 670 of 672 plantings exist; 2 are refusals (ornament level 4, `transform.no_source`, MG-675 goldens). Primary: refused plantings are excluded from per-song recall and listed by song in the E04 result. Sensitivity: refusals count as misses (denominator 672). | Engineering, before any E04 run (MG-675 contract notes, R6-020 brief) | none by itself; the primary is the excluded form, and a disagreement between primary and sensitivity is reported with the E04 result |
    13> | 2026-12-05 | E52 (R6-177/R6-176) | "contradiction cases (notes in key X, chord map in key Y at fifth, relative and tritone distance)" | The frozen fixture contract (theory-fixtures.md §9, MG-725) builds four cases: step (+2 semitones), relative, parallel and fifth; no tritone case exists. The chord-following rate is computed over the four built cases and reported per case; fifth and relative are the cases the entry names; tritone is not measured and is listed as not run in the E52 result. Found by the MG-736 blind red team. | Research, before any E52 run | none on the support predicate (the chord-following rate is a secondary metric); the per-case table shows which cases differ from the frozen wording |
    14> | 2026-12-05 | E52 (R6-177) | "notes_only with Temperley 1999 and Albrecht-Shanahan 2013 profiles" | The Albrecht-Shanahan (`as`) arm is not run in Round 6 unless MG-876 verifies its 24 profile values against the published appendix (doi:10.1525/mp.2013.31.1.59) before E52 runs. Engineering lead decision, relayed by the PM: MG-736 ships `kk` and `temperley` only, `as` moves to MG-876 (theory-definitions §12.1 requires verification before entry; the MG-736 blind red team found the values only corroborated by two open implementations). If it is run, it is the whole-passage KS-style procedure with the AS 2013 profile, not the AS 2013 first/last-eight-measures model, and it is reported descriptively. The E52 result lists the arm as not run, or as run with the MG-876 verification commit. | Research, before any E52 run | none: the `as` arm is in no decision rule; the primary (`notes_only`, `kk`) and the Temperley arm are unchanged |
    15> | 2026-12-05 | E51 (R6-216/217 vs R6-178), E52 (R6-177 vs R6-178) | "Cohen's kappa product vs reference per rule ... (descriptive inter-implementation agreement)"; "Cohen's kappa shipped vs reference and notes-only vs reference" | The product spec agents of MG-753 and MG-736 saw the MG-728 reference's reading decisions RD1-RD15 (disclosed; research ruling in docs/lab/eng-support/redteam-verification.md). Agreement with the reference is reported twice: on all candidate locations, and on locations whose outcome does not depend on a decision marked `rd-exposed` in the product specs; only the second supports a statement about independent agreement. | Research, before any E51 or E52 run | none: kappa is descriptive in both entries and never a falsifier; precision, recall and key accuracy are scored against construction labels |
    16> | 2026-12-05 | E17 (R6-200/201, measured by R6-217) | "Cadence-at-boundary rate on realised notes by R6-217's realised-notes cadence checker" | The MG-753 blind red team showed the realised-notes checker as specified cut chord spans at bass-note onsets, so a driving bass gives "no cadence" at every section end (finding B1). Engineering lead decision: spans are cut at harmonic change, and song-level realised results are diagnostic only until that ships. E17's primary is measured only with the harmonic-change checker; the checker version (MG-753 commit) is recorded in the E17 result. If E17 would otherwise run before it ships, E17 waits; it is not graded on the bass-onset version, whose results are reported, if at all, as diagnostic and outside the decision rule. | Research, before any E17 run (provisional wording; final after the MG-753 disposition table is verified) | none on the decision rule itself: the measure, test and threshold are unchanged; only the instrument version that may produce the graded number is fixed in advance |
    17> | 2026-12-05 | E17 (R6-200/201), addendum | "Cadence-at-boundary rate on realised notes"; "same plans and seeds; runs through the studio CLI" | Engine output is grooved and humanised by default (src/generators/song.cpp groove and humanize step after note generation; `humanize` defaults to true in src/export/package.cpp; genre grooves swing_8th, swing_16th, mpc_58 at 0.25-1.0), so most songs would carry MG-753's `diagnostic_unquantised` flag, which FR-023 keeps out of primaries. Primary: each arm's songs are realised a second time with the same plan and seed, `humanize` false and groove amount 0, and the cadence checker runs on that unhumanised realisation; the default (humanised) realisation is reported beside it as diagnostic, with the count of flagged songs per arm. Acceptance check before any E17 number counts: per song and track, the unhumanised and default realisations have the same notes in the same order by (pitch, track), ignoring onset, duration and velocity (groove accents change velocity); a mismatch voids that song and is reported. Both arms get the same treatment. | Research, before any E17 run (engineering lead confirmation relayed by the PM; MG-785 brief) | none on t [line cut]
    18> | 2026-12-05 | E51 (R6-216/217 vs R6-178), addendum | "Disagreement set: all candidate locations in 24 songs x 3 seeds plus engine output" | MG-742 (FR-016) gives rule-level `input_out_of_scope` for every timing rule on off-grid or short-gap input, and engine output is humanised and grooved by default, so the song disagreement set is built from the unhumanised realisation (same plan and seed, `humanize` false, groove amount 0), with the E17 note-identity check (same notes in the same order by pitch and track, ignoring onset, duration and velocity; a mismatch voids the song). `input_out_of_scope` counts by cause are reported per song for both realisations. | Research, before any E51 run (MG-742 verification, research/paper redteam-verification.md) | none: the disagreement set is descriptive; the primary and falsifier use the test split |
    19> | 2026-12-05 | E51 (R6-216/217 vs R6-178) | "R6-176 test split (labels by construction) for accuracy"; "Cohen's kappa product vs reference per rule on all candidate locations" | Engineering lead decisions after the MG-742 and MG-753 red teams: the product checkers are tuned against the reference's outputs on the development split only, so no development-split passage enters any E51 number (accuracy already uses the test split; agreement is counted on the test split and the songs only); a gate run with the reference skipped fails, so every E51 number comes from a run with the reference present. Worked examples (development split) are scored as the exact findings multiset plus `expected_absent` and are not E51 units. Cadence disagreement on songs uses the chord-map mode for the categorised disagreement set; realised-mode song results are reported separately as diagnostic until MG-753's harmonic-change spans ship. | Research, before any E51 run (provisional wording; final after the MG-742 and MG-753 disposition tables are verified) | none: the primary (precision and recall on the test split) and the falsifier are unchanged; kappa stays descriptive |
    20> | 2026-12-05 | E15 (R6-048), instrument | "the runner polls `Get-NetTCPConnection -OwningProcess <pid>` and `Get-NetUDPEndpoint -OwningProcess <pid>` every 100 ms" | The two cmdlets took 400-940 ms per call on the evidence machine, so they cannot keep the frozen 100 ms interval. The runner reads the same kernel owner-pid tables through IP Helper (TCP and UDP) every 100 ms; a self-test shows both sources agree on a planted loopback process. IP Helper's TCP tables omit sockets that are only bound, so a `Get-NetTCPConnection -State Bound` sweep runs once a second and once at the end of each unit (planted bound-only self-test); its endpoints count in `endpoints_owned`. Every run writes this method note to its deviations.md. | Research, before any E15 run (MG-779 method review, research/paper redteam-verification.md; engineering lead option (i)) | none: the support predicate, the 100 ms interval and the falsifier are unchanged; bound-only TCP endpoints that exist for less than one second between sweeps and end before the unit-end sweep may be missed, which is the same kind of limit the entry already states for short connections |
    21> | 2026-12-05 | E15 (R6-048), scope | "Polling can miss connections shorter than the interval (stated as a limit)"; "no OS-level capture in the pass" | Stated limits for the E15 result and every C10 sentence: connections shorter than 100 ms may be missed; a name lookup through the system resolver is sent by the DNS Client service (svchost), not by a studio CLI process, so it is not attributed to the product and is outside the primary. A diagnostic line (not in the support predicate, never reported as the primary) lists whether the studio CLI binary imports or loads ws2_32, winhttp, wininet, dnsapi or Qt6Network. | Research, before any E15 run | none: descriptive limits and a diagnostic; the predicate `endpoints_owned == 0 and canary_egress == 0` is unchanged |
    22> | 2026-12-05 | E14 (R6-033), metric definition | "automatic resends of uncertain requests (expected 0)" | An automatic resend is more than 1 provider call in any cell whose fault is not auto-resendable under the owner rule (include/midigenesis/ai/resilience.h): every fault row except rate_limited (timeout, server_error, malformed_output, refusal, truncated_stream, uncertain_delivery). The earlier plan counted only uncertain_delivery cells. The resilient and rate_limit_only columns have identical expected states by design (they differ only in backoff and limits) and the result says so. | Research, before any E14 run (MG-777 method review) | none: the frozen wording and support predicate are unchanged; the secondary count now covers every uncertain request |
    23> | 2026-12-06 | E29 (R6-097; arms built on MG-682) | "24 briefs x 5 seeds per arm; unit = brief ... paired by brief, n = 24 ... at d 0.55 power 0.81"; ablation R "loop with resampling instead of located repair"; "located repair vs resample (exact McNemar)" | MG-682 found on 2026-12-06 (specs/682-mg-682-located-repair-and-resample-strategies-for-the-l/plan.md, Assumptions) that among the 24 R6-004 songs, which are E29's 24 briefs, only main-13 and main-15 have a pitched engine whose pitch extreme changes with the seed (seed 1 and seeds 1001..1008). In the other 22 songs every pitched engine is seed-independent. On both qualifying cases a located repair with seed s gives the same region as a fresh compile with seed s. If E29's note-level fields are just as insensitive to the seed, most L minus O pairs are exact ties, and the stated power, which assumed 24 untied pairs, does not hold. These decisions are fixed before any E29 result. (1) Census: before E29 runs, a seed-sensitivity census on the 24 briefs checks O's 12 realisations in their frozen seed order, scores only the primary note-level fields and runs no L arm. It reports k, the number of briefs whose O best-so-far curve is not c [line cut]
    24> | 2026-12-06 | E17 (R6-055; seam metrics R6-014 = MG-756), primary | "Cadence-at-boundary rate on realised notes ... authentic or half cadence at section ends"; "unit = song (seed mean), n = 24"; "no exclusion based on a metric value" | The MG-756 blind red team counted 93 boundaries in the 24 R6-004 songs. Only 25 of them, in 10 songs, gave a defined cadence value. The rest were undefined: unknown phrase end 32, unlabelled span 26, unknown chord 10. Separately, the registry metric counts PC and DC as hits. Decisions, fixed before any E17 run: (1) Classes: a boundary counts 1 only for PAC, IAC or HC, taken from the per-boundary `cadence_subtype`. PC, DC and `none` count 0. The registry song value `seam.cadence_at_boundary` is never used for E17. (2) Undefined boundaries: a boundary the checker cannot classify counts 0 (it showed no authentic or half cadence) and stays in the denominator. The song rate is the number of 1s over all boundaries of the song. This keeps n = 24, excludes nothing on a metric value and keeps the frozen predicate. (3) Definability check: for each song and arm, the result reports the undefined share and the reasons. It reports the paired arm difference in und [line cut]
    25> | 2026-12-06 | E17 (R6-055), secondaries | "Pitch jump and density step at seams; harmonic continuity; within-section metrics unchanged (non-inferiority, margin 0.05)" | Units and direction, fixed before any E17 run. Pitch jump is reported as the raw mean in semitones, not the registry's saturated `min(1, mean/12)`, which already sits at 1.0 in 5 of 17 songs. The saturated value is shown beside it for information only. Density step is reported signed (after minus before, in notes per beat) and as an absolute value. Harmonic continuity is reported in its registry unit. None of these three has a registered direction, so each is tested two-sided and Holm-adjusted within the entry, and none moves a claim. The within-section non-inferiority stays as frozen. `seam.closing_tonic` and `seam.closing_long_note` are not E17 metrics. Wherever they are shown for the MG-760 arm they are labelled by_construction, because MG-760 is specified to place closing tones and long final notes (MG-756 red team M2), and the paper never cites them. | Research, before any E17 run (MG-756 red team M2, M6) | none on C17-R3: the secondaries move no claim. |
    26> | 2026-12-06 | E29 (R6-097), held-out guards | "held-out guards not in the objective (R6-012 recurrence-ceiling violations, R6-014 seam metrics) as exploitation checks" | MG-758, MG-763 and MG-768 check and repair seam diagnostics. The red team cited this line as E26; it is in E29. A seam metric that any part of the loop's objective, locator or repair reads is not held out. Decisions, fixed before any E29 run: the E29 manifest lists the seam ids the L, R and G arms read. Every listed id is dropped from the E29 guard report and named. The guard report keeps only ids that nothing in the arms reads. Engineering adds a CTest that fails if a `seam.*` id is in both the loop objective set and the E29 guard set (lead decision 2026-12-06). If no seam id is left, E29 states that seams were not a held-out guard. Seam values that MCP `evaluate_metrics` shows to model roles are irrelevant to E29's offline arms, but they make seams non-held-out for any model arm. | Research, before any E29 run (MG-756 red team M3) | none on C06-R1: the guards are exploitation checks and move no claim. |
    27> | 2026-12-06 | E17 (R6-055; MG-756 M4) | "Pitch jump and density step at seams; harmonic continuity; within-section metrics unchanged" (scored with the primary on "realised notes") | The MG-756 seam windows compare raw onsets with the boundary tick and have no tolerance (metric_seam.cpp:142-163). With default humanising, an onset moved by up to 20 ticks can change which note counts as "last before" the boundary. Lead decision 2026-12-06, option (a), reversible. Every E17 seam metric is scored on the same unhumanised realisation as the cadence primary in the 2026-12-05 addendum row: same plan and seed, `humanize` false and groove amount 0. This covers the cadence entry, pitch jump, density step and harmonic continuity, plus the within-section metrics. The E17 manifest asserts humanize=off and groove=0 for every scored realisation, and records the sha256 of each scored note list. The runner refuses to report an E17 number when the assertion is missing or false. The addendum's note-identity acceptance check (same notes in sequence per song and track between the unhumanised and default realisations) applies to every seam metric. The humanised realisation is reported only as a diagnosti [line cut]
    28> | 2026-12-06 | E04 (R6-020), E31 (R6-104), E32 (R6-105) | E04: "Negatives from three sources ... (a) unrelated independent R6-004 songs"; E32: "negatives are intended-reuse pairs (independent songs sharing only bible motifs) and unrelated pairs"; E31: arm C "independent songs without a bible" | Engineering (MG-746, slot-7 b9124adfd) found, and research confirmed from the MGL, that the frozen R6-004 songs main-02 (THEME TUNE F#4 A4 B4 A4 F#4 E4 D4, D major) and main-03 (THEME VERSE_LINE B3 D4 E4 D4 B3 A3 G3, G major) share one interval sequence (+3 +2 -2 -3 -2 -2) and one onset pattern. Both are scale degrees 3-5-6-5-3-2-1. The album near-duplicate guard flags their LEAD verse spans at 1.0 (14 of 14 elements). A theme scan of all 24 songs (29 themes) found one more exact interval match: main-13 BELL_LINE and main-15 PETAL, both G4 Bb4 Ab4 in Eb major with different rhythms. The only other overlaps were 5-interval stepwise scale runs (main-07/10/11, main-02 RISE / main-05 RIFF), which are treated as ordinary. Decision, fixed before any run and based on construction, not on a detector value: (1) the pairs main-02/main-03 and main-13/main-15 are labelled `related_by_construction`. They [line cut]
    29> | 2026-12-06 | E51 (R6-216/217 vs R6-178), rule count, cadence input, kappa (MG-808) | "10 rules"; the research question names nine rule areas; "through `midigenesis_ws studio theory check`"; "Methods: ... cohen_kappa" | Fixed before any E51 run. (1) Rule count: the nine named areas are nine rule ids, because hidden fifths and octaves are one id, `vl.hidden_outer`. "10 rules" is read as the version 2 rule set, which adds `vl.dim_to_perfect_fifth` (theory definitions v2 V11, MG-874, written after this entry was frozen). The nine named rules are the registered verdict list. `vl.dim_to_perfect_fifth` gets the same analysis and is reported as a rule added after the freeze, not one of the registered verdicts. If its test split has fewer than 200 positives or 200 hard negatives, its verdict is `undetermined` at that n. (2) Cadence input: `cad.type` is read through each fixture's MGL input. The SMF and `--notes` inputs carry no chord map or phrase ends and report `not_applicable` (MG-757). The voice rules read the `--notes` input with the fixture's declared voices and ranges. The run of record names the input used for each rule. (3) Kappa: until MG-721 lands, the runner computes kappa loc [line cut]
    30> | 2026-12-06 | E17 (R6-055), seam contract changed after the boundary-aware engine started | The R6-014 seam measures frozen at 04:36Z (`seam-metrics.frozen.json`, entry sha256 59752071...) before any boundary-aware engine; "held-out" seam metrics; MG-760 started 06:25:12Z | Two changes to the frozen seam contract came after MG-760 started. **Deviation 1** (recorded 08:17Z, contract sha256 59752071... to 0b3d19f9...) holds the MG-756 red-team fixes:<br>- the cadence counts only PAC, IAC and HC;<br>- the freeze hashes the measure's code and the fixture reports, not only the Markdown;<br>- a wider held-out guard;<br>- closing metrics marked by_construction for MG-760;<br>- scored-notes hashes, with the unhumanised realisation;<br>- start-time and deviation-chain checks;<br>- stated limits.<br>**Deviation 2** (MG-885) holds the quantisation scope: note onsets only, with v2 `pre/1` snapping. Note ends no longer place a song out of scope.<br>Each change narrows, hardens or clarifies the measure. None of them was chosen by looking at boundary-aware output. Research checked the engineering tool logs from 00:00 to 04:30 EST: no agent and no lead ran a seam or analyze command on MG-760 outp [line cut]
    31> | 2026-12-06 | E17 (R6-055), the transition arm (R6-201 / MG-766) and its by_construction labels | "Arms: current engines (baseline) vs boundary-aware melody (R6-200) and transition (R6-201) engines; same plans and seeds"; "Pitch jump and density step at seams" | Fixed before any E17 run.<br>**(1) No transition tracks on the E17 plans.** Engineering (MG-766 spec, 5ed52688e) found, and research confirmed by scanning the 24 R6-004 MGL plans, that no plan uses a transition-category engine (the seven `tr_*` engines or `riser_build`). On these plans MG-766 changes no note, so the boundary-aware arm's output is MG-760's output alone. Default decision, which keeps the frozen "same plans":<br>- E17's contrast is reported as the effect of the boundary-aware **melody** engine (R6-200).<br>- The result states that the transition engine (R6-201) was present but inactive on every plan (0 of 24 plans with a transition track). E17 is not cited as evidence for or against R6-201.<br>- The runner checks this mechanically: per song and seed, the boundary-aware arm's SMF bytes equal a run with MG-766 off. Any difference is reported, and that song's density step is then treated as in (2).<br>Adding tra [line cut]
    32> | 2026-12-06 | E17 (R6-055), exploratory transition secondary (owner decision) | "Arms: current engines (baseline) vs boundary-aware melody (R6-200) and transition (R6-201) engines; same plans and seeds" | **Owner decision, 2026-12-06 (EST), given in the PM session: "Add exploratory test".** This adds a secondary that is **exploratory, unregistered and claim-free**. It is not part of E17's decision rule, has no falsifier and moves no claim reason. The paper may describe it only as exploratory.<br>**Plans:** `docs/lab/round6/e17-transition-variants/` holds the 24 R6-004 plans, each with one `TRACK TRANSITION` line added (ROLE LEAD; seven pitched transition engines in rotation; 12-semitone register ending at the song's top LEAD register). Set hash: the sha256 of `manifest.sha256` is aa7fac016fe0e09b1eac2cf5f9847139bfc8ceca3f81ba54dc7b604630db585c. The rule and the checks are in that folder's README. The pinned R6-004 plans and the E17 primary are unchanged.<br>**Arms and seeds:** the same as the primary, `--engine-mode default` and `boundary-aware`, on the variant plans, with E17's seeds and the unhumanised realisation.<br>**Measures:** the held-out seam measures `seam.pitch_jump` (r [line cut]
    33> | 2026-12-06 | E52 (R6-177), addendum to the 2026-12-05 `as` row | "notes_only with Temperley 1999 and Albrecht-Shanahan 2013 profiles" | Owner decision, 2026-12-06, relayed by the PM: "Defer past Round 6" for MG-876. The condition in the 2026-12-05 row ("unless MG-876 verifies its 24 profile values") can no longer be met in Round 6, so the Albrecht-Shanahan arm is not run. `as` stays refused by the product. E52 reports the kk and Temperley arms only and states that the `as` profile is not implemented in this round. The paper drafts do not cite Albrecht-Shanahan 2013, as of a check on 2026-12-06. | Research, before any E52 run | None beyond the 2026-12-05 row: the `as` arm was already conditional and is now definitely not run |
    34> | 2026-12-06 | E02 (C02-R1), findings from the MG-783 pre-build | "FOLLOW HARMONY is not ablated (it occurs in 0 of the 183 recorded plans, so its n would be 0)"; "Back to the paper if null: ... without a distinguishable effect on brief-level adherence at the stated MDE" | Fixed before any E02 run:<br>(1) **FOLLOW HARMONY.** The count of 0 holds for the recorded S1/S2 plans only. It appears in 22 of the 24 R6-004 songs, which are S3, the primary stratum. The frozen design is kept: no FOLLOW HARMONY ablation. The E02 result states that FOLLOW HARMONY occurs in 22 of 24 S3 songs and was not ablated, so C02-R1 says nothing about it.<br>(2) **The null branch has no equivalence margin.** The entry hash predates the MG-708 freeze rule and is not re-judged. A null is read only as "not distinguished at the stated MDE" (d 0.55; the pre-build recomputed 0.547 at n = 24, the same value rounded). It is never read as equivalence or as "no effect". The TOST off-target secondaries keep their own 0.05 margins.<br>(3) **Flat-arm floor.** In the development dry run (not of record) the flat ablation scored 0 on every song, and the full plan ranged 0..1. A floor in the flat arm is the expected result  [line cut]
    35> | 2026-12-06 | E35, coverage of `song.propose_change` on the in-app path (MG-783 pre-build) | "two paths (MCP stdio server, runToolLoop with a scripted mock)"; "an incomplete run is reported as incomplete" | The dry run did not fuzz `song.propose_change` on the in-app tool-loop path. The run of record lists every (tool, path) cell with its fuzzed case count. A cell is reported `not_applicable` when the tool is not offered on that path (the curated per-role set), and `incomplete` when it is offered but not fuzzed. The false-accept rate and the falsifier cover only fuzzed cells, and the paper names the unfuzzed ones. | Research, before any E35 run | None: E35 is a verification check by construction, and the coverage of its claim is stated rather than widened |
    36> | 2026-12-06 | E57, stand-in grammar and a realised-mode miss (MG-812 pre-build) | "The parser-only P-text proxy runs under the prompt grammar of the evidence build ... never PromptKeyGrammar::Round1"; "A0-A3 re-run through bench::generateArm as current-build engines"; "key misses classified (hyphenated accidentals, bare tonics, mode)" | (1) The frozen grammar rule names P-text only. `studio lab arm` runs A0-A3 under the `round1` grammar and P-text/P-hint under `current`, and each manifest records its grammar. The A0-A3 secondary comparisons carry the grammar name for each arm. A key miss in an A arm is classified as parse (the constraint set's key differs from the prompt) or realisation (the constraint set is right and the realised notes-only estimate differs). The two are never pooled.<br>(2) Research reproduced the pre-build dev observation for P001 ("D minor"): A0-A3 under `round1` and P-text under `current` all parse the constraint set to D minor (seed 2026, main Release build). So the D major that A1 and A2 realised is a realisation miss of class "mode", not a parse miss. It is reported as such and handed to engineering as a possible product finding. | Research, before any E5 [line cut]
    37> | 2026-12-06 | E17 (R6-055), polyphonic scope after MG-885 | "unit = song (seed mean), n = 24"; the binding seam consumer rule (boundaries in `diagnostic_polyphonic` or `diagnostic_unquantised` scope are "excluded from primaries or reported separately with their counts, never pooled") | Census on the MG-885 build (redteam-verification.md, "MG-885 seam deviation 2 checked"):<br>- 0 of 24 songs are unquantised.<br>- 14 of 24 are `diagnostic_polyphonic`: chord parts in KEYS, GUITAR, PIANO, PAD and CHORDS tracks. These are fixed by the plans and identical in both arms.<br>- Those 14 songs carry 21 of the 25 defined cadence boundaries.<br>Decisions, fixed before any E17 run, conservative and reversible:<br>(1) E17 waits for a declared voice-separation step for polyphonic tracks in the realised-notes cadence checker (theory v2 `sep/1`; MG-753's spec names MG-874 item 2). The precedent is the harmonic-change span row of 2026-12-05. With that step, the 14 songs return to scope and the primary keeps n = 24 as registered. The census is then recomputed and reported.<br>(2) If the step has not shipped by the R6-230 evidence freeze, E17 is graded on the 10 `monophonic_tracks` songs (n = 10, pri [line cut]
    38> | 2026-12-06 | E03 (R6-054), analysis adapter and adjustments (MG-784 pre-build) | "Grid over each parameter (11 levels incl. fractional) on 24 fixed songs"; "secondary baseline: shuffled pairing of set and measured values (permutation null of rho = 0)"; "raw p recorded by the runner and adjusted once in R6-090"; "permutation tests of rho = 0 per parameter as secondaries, Holm within the entry"; "Support predicate: holm_p < 0.05 and median_rho > 0.9 for every parameter (intersection-union p)" | Runner kept, preregistration read as follows:<br>(1) The primary p is the intersection-union p (largest of five raw one-sided Wilcoxon p), as the entry states; it is recorded raw and Holm-adjusted once in R6-090 within family C16-R1. `holm_p` in the predicate is that R6-090 value; the runner's raw-p decision is provisional.<br>(2) The five secondary permutation p values are recorded raw with ids; R6-090 applies Holm over exactly these five (within the entry, never pooled with other entries).<br>(3) The shuffled-pairing null is run as the validated sign-flip `permutation_test` on the 24 per-song rho values (two-sided). Under random pairing each song's rho is symmetric about 0, so a random sig [line cut]
    39> | 2026-12-06 | E59 (R6-223), composite source, headline list and secondary tests (MG-815 pre-build) | "Scores from `studio analyze` (R6-069)"; "Headline metrics: the composite (primary) and every metric the paper cites, listed in the entry before the run"; "the permutation test of AUC = 0.5 per generator for the composite (secondary)"; "scripts/r6/controls/trivial.py"; "scripts/r6/corpus/loader.py" | (1) No studio command reports the composite on main, so engineering adds one under a new product MG id before the R6-230 freeze. The studio composite must equal the MG-086 composite of legacy `midigenesis analyze` on shared fixtures. If the evidence build has none, the primary is `not_estimable`, never computed by the analysis.<br>(2) Headline list, fixed here from the manuscript text only (no dry-run output seen). It is the composite plus every registry id the manuscript names: harmony.chord_tone_ratio, melody.stepwise_ratio, melody.leap_recovery, melody.motif_recurrence, melody.interval_entropy, melody.phrase_development, rhythm.accent_alignment, interval.gap_fill, longform.energy_arc_fit, tension.curve_correlation (10 metrics). A metric unknown after SMF import is reported `not_esti [line cut]
    40> | 2026-12-06 | E64 (R6-228), null control and perturbation details (MG-818 pre-build) | "Null control: re-serialise only (export and re-import without edits); no registry metric may move"; "24 songs x (1 null + 3 perturbations x 3 strengths)"; "transposition of single voices"; "Spearman rank correlation between strength and change"; "Falsifier: Any metric moves under the null control" | (1) Two round trips form the one null cell per song: project format against the song, and SMF against the first SMF. A metric that moves in either one counts as a violation.<br>(2) Format loss on the plan-to-SMF crossing is defined now, before the run of record, by a rule, not by observed values. Disclosed: the development dry run on main-01 (not of record) showed about 20 metrics turning unknown or changing.<br>- A metric counts as format loss only on that one crossing.<br>- It counts only if its value becomes unknown, or if its R6-006 card names the chord map or the section plan as an input.<br>- Every format-loss metric is named in the result, with its count. The paper reports them as depending on declared structure that SMF does not carry.<br>- Any other metric that moves on that crossing is a v [line cut]
```
[passage cut at 40 lines]

### Candidate items

**A. MG-876** Key-estimate `as` profile with verified values (MG-736 B1 follow-up)

- Scope: MG-736 red-team findings 1 and 5 (lead decision B1, deferred to MG-876 in MG-736's dispositions): add the Albrecht-Shanahan (`as`) key profile and its Euclidean matching to the single key-estimate module only with the profile values checked verbatim against the 2013 source and the 12a, 12b and 12d Euclidean worked values recorded in MG-736's spec section "Deferred to MG-876", plus a verification fixture (source, page, values, checker) and the first/last-eight-measures caveat of the model stated. Until this feature passes, `as` is not offered by any command, metric or MCP tool
- Acceptance: `as` profile values equal the cited source values (verification fixture) and the 12a, 12b and 12d Euclidean cases give the recorded values; before this feature `as` is refused or absent everywhere (scan); the Pearson modes of MG-736 are unchanged (their tests still pass); tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_key_modes|core\.r6_key_as_profile_verified|core\.r6_key_shipped_equivalence|core\.r6_key_notes_only_ignores_chords)$"` passes

**B. MG-753** Located harmony and cadence checkers

- Scope: Split from the former R6-177: cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive) as located findings in the shared schema, in two modes reported separately: realised notes (bass and soprano at the phrase end, key from the R6-177 notes_only mode) and declared chord map; reuses theory::classifyCadence. theory::classifyCadence takes roman-numeral strings (penultimate, final), so this feature also owns the notes-to-chord labeller for the realised mode: it reads the sounding notes of the penultimate and final chord spans of each phrase end, picks the best-fitting triad or seventh chord by pitch-class template match (ties broken by the bass note), and names it as a roman numeral relative to the R6-177 notes_only key; ambiguous spans are reported as `unlabelled` and never guessed. R6-014 (seam metrics) and E17 use this realised mode
- Acceptance: Development-split cadence fixtures are classified at their planted phrase ends in both modes; the realised-notes mode ignores the chord map (changing only the chord map leaves its findings unchanged); the notes-to-chord labeller returns the planted roman numeral on every unambiguous development-split span and `unlabelled` on the planted ambiguous spans; `ctest --preset windows-msvc-release -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller)"` passes

**C. MG-890** sep/1 voice separation in the realised-notes cadence checker (seam deviation 3)

- Scope: The realised-notes cadence checker (src/theory/checkers_harmony.*, MG-753) marks a song `diagnostic_polyphonic` when a track overlaps itself, although theory definitions version 2 V7 defines `sep/1` voice separation for pop textures; MG-877 implements V7 only in the located voice-leading checkers. Apply `sep/1` to the cadence scope computation so a chord track separated by `sep/1` keeps the song in scope, behind the definitions version (version 1 results byte-identical), with the separation version recorded in the report. This changes a seam measure (`seam.cadence_at_boundary` reads this checker), so it needs seam deviation 3 with OWNER approval recorded before implementation, and it is on the freeze path (it merges before MG-769). MG-785's run of record (E17) waits on this feature. Research's binding conditions: sep/1 and its parameters come only from the theory v2 V7 text and the R6-004 plans; no agent or lead runs seam or analyze on MG-760 or MG-766 output before deviation 3 is recorded. Qt-free core
- Acceptance: seam deviation 3 is recorded with the owner's approval before any implementation commit; on the 24 R6-004 songs every song whose only overlap is a chord track separated by `sep/1` has its cadence scope in scope (not `diagnostic_polyphonic`), with the separation recorded in the report; the 10 monophonic songs keep their values; dev fixtures stay byte-identical; version 1 results are byte-identical; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_cadence_sep1|governance\.r6_seam_contract_frozen)$"` passes

**D. MG-777** E14 mocked provider fault grid

- Scope: Run E14: fault types (timeout, 429, 5xx, malformed, refusal, truncated stream, uncertain delivery) x retry policy on the mock provider
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e14)"` passes; done when the registered analysis of E14 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**E. MG-894** Section `ENERGY a TO b` ramps note velocities as the MGL grammar says (MG-653 defect)

- Scope: PM finding 2026-12-06: docs/mgl/grammar.md (the Sections paragraph, line 96) says "`ENERGY a TO b` ramps note velocities across the section", but `studio export` output is byte-identical for section ENERGY 0.0 through 0.5 and note velocity falls at 0.9, so energy has a dead zone and is not monotone. MG-653 (parameter integrity: density, energy and integer checks) has passed, so the fix is a new id (cycle-time rule 8). The intended behaviour is specified from the grammar text alone: velocity is a non-decreasing function of section energy over 0.0..1.0 with no dead zone, `ENERGY a TO b` interpolates from a at the section start to b at its end, a section with a single `ENERGY a` is the constant ramp a, and the interaction with TENSION dynamics and the velocity range 1..127 is stated in the grammar. The specification and the tests never read, render or measure the 24 R6-004 songs, E03 output or out/r6-holdout; fixtures are hand-built MGL. Velocities of songs with section energy change, so every changed fixture or golden hash is listed with an explicit version note (no silent hash change). It changes the frozen build, so it lands before MG-769 (MG-769's next_action names it). Qt-free core
- Acceptance: on hand-built fixtures (never the 24 R6-004 songs, E03 output or out/r6-holdout) whose velocities are not clamped at 1 or 127, the mean note velocity of a section is strictly increasing over the ENERGY grid 0.0, 0.1, ..., 1.0 (every adjacent pair differs, so no dead zone), both through the core realisation and through `studio export`; within a section `ENERGY a TO b` with a < b the velocities rise from the first to the last bar and with a > b they fall; the grammar text and the behaviour agree; changed fixture hashes are listed with a version note; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_energy_velocity_monotone|cli\.r6_energy_velocity_export)$"` passes

**F. MG-625** Prompt kit in the product

- Scope: Upgrade the plan, melody and critic prompts to the lab prompt kit: require harmony, a bass track and REGISTERs, loop-length and register-layout rules, 8-16-bar sections, the full error and lint messages in the repair turn, chord tones per beat for the melody role, the avoid list, critic output as MGL diffs citing tool facts, album bible, track list and pairwise judge prompts, and a reasoning budget or no-think plan mode for local Qwen (research EP-23, pilot P1a F-P1-3)
- Acceptance: Prompt text is versioned and tested; mocked runs show the lint report in the repair turn; the 6-brief plan-quality A/B is defined before any benefit is claimed

**G. MG-946** Migrate E09 seed variance and E11 selection census and E10 composite exploitation probe to the CLI with their equivalence proofs

- Scope: Rewrites scripts/experiments/e09 and e11/analysis.py as a short plain script of steps (load the frozen entry and inputs, call the CLI once per arm, cell or batch, compute the registered statistic with one stats call, write result.json and raw.json). ICC(1) and Kendall tau-b through `studio stats association`. Every estimand, unit, arm, input set, seed, test, MDE, outcome branch and not_estimable rule computes the same thing; entry text naming old paths is not edited. The old script stays in git history and is the oracle of the comparison. R6-127 methods (equivalence-checklist.md): E09: icc, cluster bootstrap; E11: none. Input-file contract (lead design 2026-12-07, equivalence-checklist.md row O10 and section 5.5): the entry's C++ analysis command takes the studio results it needs as recorded input files (an --inputs folder or JSON); the thin Python step list records them from the real CLI through the runner's recording step (MG-909) and passes them in. Entries that pick their next call from an earlier result (E06 applies then reads back, E08 kills and recovers, E29 loops, E17 runs per seed) keep that loop in the Python step list, recording per step and calling the C++ analysis per step or at the end, never record-everything-up-front. Research plan-v3 review (docs/lab/round7/plan-v3-review.md): B1 registered constants (SEEDS, SONGS, RESAMPLES, LEVELS, MDE, MARGIN, THRESHOLD, BOOT_SEED and the entry's other registered constants) have one source, the entry's C++ command, which reports them (`--describe`); overrides exist only in a test mode that writes `overrides` into the result and the manifest. B2 old entry test in the migration window: in this same feature the old tests/r6/eNN/test_eNN.py is pointed at the --old-rev export of `mg_evidence equiv` (MG-907) with a diff that changes only the load path, never an assertion, and stays the oracle for the later mutation run; the new code gets its own tests for each pinned behaviour of the checklist row and each T3 assertion that concerns it. Also (merged MG-946, room for the orchestration and harness groups): Rewrites scripts/experiments/e10/analysis.py as a short plain script of steps (load the frozen entry and inputs, call the CLI once per arm, cell or batch, compute the registered statistic with one stats call, write result.json and raw.json). Wilcoxon and McNemar through the shared helpers. Every estimand, unit, arm, input set, seed, test, MDE, outcome branch and not_estimable rule computes the same thing; entry text naming old paths is not edited. The old script stays in git history and is the oracle of the comparison. R6-127 methods (equivalence-checklist.md): E10: wilcoxon exact, hodges-lehmann, percentile bootstrap, exact mcnemar, holm. Input-file contract (lead design 2026-12-07, equivalence-checklist.md row O10 and section 5.5): the entry's C++ analysis command takes the studio results it needs as recorded input files (an --inputs folder or JSON); the thin Python step list records them from the real CLI through the runner's recording step (MG-909) and passes them in. Entries that pick their next call from an earlier result (E06 applies then reads back, E08 kills and recovers, E29 loops, E17 runs per seed) keep that loop in the Python step list, recording per step and calling the C++ analysis per step or at the end, never record-everything-up-front. Research plan-v3 review (docs/lab/round7/plan-v3-review.md): B1 registered constants (SEEDS, SONGS, RESAMPLES, LEVELS, MDE, MARGIN, THRESHOLD, BOOT_SEED and the entry's other registered constants) have one source, the entry's C++ command, which reports them (`--describe`); overrides exist only in a test mode that writes `overrides` into the result and the manifest. B2 old entry test in the migration window: in this same feature the old tests/r6/eNN/test_eNN.py is pointed at the --old-rev export of `mg_evidence equiv` (MG-907) with a diff that changes only the load path, never an assertion, and stays the oracle for the later mutation run; the new code gets its own tests for each pinned behaviour of the checklist row and each T3 assertion that concerns it
- Acceptance: acceptance is research's docs/lab/paper/v2/equivalence-checklist.md: its section 1 conditions 1-8 and its row for <entry> (allowed inputs, R6-127 methods, pinned behaviours); old vs new is compared only on the input classes that row allows (D dev, S synthetic from non-registered seeds, P planted, I intermediate-only artifacts with no statistic, interval, p or outcome computed on them), never the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; the comparison is mechanical (`mg_evidence equiv`, MG-907, reports identical, within tolerance or different per field; estimates on S inputs are never written into a summary, message or report); result.json, raw.json, stored songs and manifest input hashes are byte-identical, or within the reproduction-rules.md Track B tolerances only where floating-point order differs; outcome category, estimate sign, p, Holm input, units counted and the not_estimable, not_run and technical_failure records match; one planted technical failure, one not_estimable case where the entry defines one and one not_run case give the same records old and new; every R6-127 method the row names passed its stats feature on the MG-721 fixtures before this migration (predecessors); each pinned behaviour of the row has its own test; the group delivers the path-map rows (old path, new command, commit and test names) and the equivalence report docs/lab/engineering/rounds/round7/equivalence/<entry>.md (inputs used, their classes, per-field verdicts), which research checks at merge, and a group with any different field or an input outside the allowed classes is returned before merge; the entry keeps its own `realise` variant (as a flag of the shared command) until its equivalence report shows identical output; the script reads top to bottom in 50-120 lines; entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows are byte-unchanged and `freeze --check` passes (one log per entry: equivalence/e09.md, equivalence/e11.md); row O10 on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; B1: the equivalence report has a per-entry constants census (each registered constant, old Python value vs new value, identical); residual tests read constants from the single source (`--describe`), never a copy; the runner refuses the override test mode in registered mode and `mg_evidence result check` rejects a result with `overrides` as a registered result, with one planted case each; B2: the old test's diff changes only the load path (any other edit to an old entry test before groups HD and HE returns the feature) and new-code tests exist for every pinned behaviour and T3 assertion of the entry; acceptance is research's docs/lab/paper/v2/equivalence-checklist.md: its section 1 conditions 1-8 and its row for E10 (allowed inputs, R6-127 methods, pinned behaviours); old vs new is compared only on the input classes that row allows (D dev, S synthetic from non-registered seeds, P planted, I intermediate-only artifacts with no statistic, interval, p or outcome computed on them), never the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; the comparison is mechanical (`mg_evidence equiv`, MG-907, reports identical, within tolerance or different per field; estimates on S inputs are never written into a summary, message or report); result.json, raw.json, stored songs and manifest input hashes are byte-identical, or within the reproduction-rules.md Track B tolerances only where floating-point order differs; outcome category, estimate sign, p, Holm input, units counted and the not_estimable, not_run and technical_failure records match; one planted technical failure, one not_estimable case where the entry defines one and one not_run case give the same records old and new; every R6-127 method the row names passed its stats feature on the MG-721 fixtures before this migration (predecessors); each pinned behaviour of the row has its own test; the group delivers the path-map rows (old path, new command, commit and test names) and the equivalence report docs/lab/engineering/rounds/round7/equivalence/e10.md (inputs used, their classes, per-field verdicts), which research checks at merge, and a group with any different field or an input outside the allowed classes is returned before merge; the entry keeps its own `realise` variant (as a flag of the shared command) until its equivalence report shows identical output; the script reads top to bottom in 50-120 lines; entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows are byte-unchanged and `freeze --check` passes; row O10 on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; B1: the equivalence report has a per-entry constants census (each registered constant, old Python value vs new value, identical); residual tests read constants from the single source (`--describe`), never a copy; the runner refuses the override test mode in registered mode and `mg_evidence result check` rejects a result with `overrides` as a registered result, with one planted case each; B2: the old test's diff changes only the load path (any other edit to an old entry test before groups HD and HE returns the feature) and new-code tests exist for every pinned behaviour and T3 assertion of the entry; tests named here pass; `ctest --preset windows-msvc-release -R "^(research\.r7_equiv_e09|research\.r7_equiv_e11|research\.r6_e09|research\.r6_e11|research\.r7_equiv_e10|research\.r6_e10)$"` passes

**H. MG-938** Migrate E03 parameter adherence and E64 metric null control and perturbations to the CLI with their equivalence proofs

- Scope: Rewrites scripts/experiments/e03/analysis.py as a short plain script of steps (load the frozen entry and inputs, call the CLI once per arm, cell or batch, compute the registered statistic with one stats call, write result.json and raw.json). Plans from `studio plan set`; intersection-union p and the five permutation secondaries as the E03 pre-run row reads them. Every estimand, unit, arm, input set, seed, test, MDE, outcome branch and not_estimable rule computes the same thing; entry text naming old paths is not edited. The old script stays in git history and is the oracle of the comparison. R6-127 methods (equivalence-checklist.md): E03: spearman, wilcoxon exact, percentile bootstrap, permutation, holm. Input-file contract (lead design 2026-12-07, equivalence-checklist.md row O10 and section 5.5): the entry's C++ analysis command takes the studio results it needs as recorded input files (an --inputs folder or JSON); the thin Python step list records them from the real CLI through the runner's recording step (MG-909) and passes them in. Entries that pick their next call from an earlier result (E06 applies then reads back, E08 kills and recovers, E29 loops, E17 runs per seed) keep that loop in the Python step list, recording per step and calling the C++ analysis per step or at the end, never record-everything-up-front. Research plan-v3 review (docs/lab/round7/plan-v3-review.md): B1 registered constants (SEEDS, SONGS, RESAMPLES, LEVELS, MDE, MARGIN, THRESHOLD, BOOT_SEED and the entry's other registered constants) have one source, the entry's C++ command, which reports them (`--describe`); overrides exist only in a test mode that writes `overrides` into the result and the manifest. B2 old entry test in the migration window: in this same feature the old tests/r6/eNN/test_eNN.py is pointed at the --old-rev export of `mg_evidence equiv` (MG-907) with a diff that changes only the load path, never an assertion, and stays the oracle for the later mutation run; the new code gets its own tests for each pinned behaviour of the checklist row and each T3 assertion that concerns it. Also (merged MG-938, room for the orchestration and harness groups): Rewrites scripts/experiments/e64/analysis.py as a short plain script of steps (load the frozen entry and inputs, call the CLI once per arm, cell or batch, compute the registered statistic with one stats call, write result.json and raw.json). Perturbations from `studio lab perturb`, round trips through `studio smf`; perturbations.json with the card-input format-loss list written before any arm. Every estimand, unit, arm, input set, seed, test, MDE, outcome branch and not_estimable rule computes the same thing; entry text naming old paths is not edited. The old script stays in git history and is the oracle of the comparison. R6-127 methods (equivalence-checklist.md): E64: spearman. Input-file contract (lead design 2026-12-07, equivalence-checklist.md row O10 and section 5.5): the entry's C++ analysis command takes the studio results it needs as recorded input files (an --inputs folder or JSON); the thin Python step list records them from the real CLI through the runner's recording step (MG-909) and passes them in. Entries that pick their next call from an earlier result (E06 applies then reads back, E08 kills and recovers, E29 loops, E17 runs per seed) keep that loop in the Python step list, recording per step and calling the C++ analysis per step or at the end, never record-everything-up-front. Research plan-v3 review (docs/lab/round7/plan-v3-review.md): B1 registered constants (SEEDS, SONGS, RESAMPLES, LEVELS, MDE, MARGIN, THRESHOLD, BOOT_SEED and the entry's other registered constants) have one source, the entry's C++ command, which reports them (`--describe`); overrides exist only in a test mode that writes `overrides` into the result and the manifest. B2 old entry test in the migration window: in this same feature the old tests/r6/eNN/test_eNN.py is pointed at the --old-rev export of `mg_evidence equiv` (MG-907) with a diff that changes only the load path, never an assertion, and stays the oracle for the later mutation run; the new code gets its own tests for each pinned behaviour of the checklist row and each T3 assertion that concerns it
- Acceptance: acceptance is research's docs/lab/paper/v2/equivalence-checklist.md: its section 1 conditions 1-8 and its row for E03 (allowed inputs, R6-127 methods, pinned behaviours); old vs new is compared only on the input classes that row allows (D dev, S synthetic from non-registered seeds, P planted, I intermediate-only artifacts with no statistic, interval, p or outcome computed on them), never the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; the comparison is mechanical (`mg_evidence equiv`, MG-907, reports identical, within tolerance or different per field; estimates on S inputs are never written into a summary, message or report); result.json, raw.json, stored songs and manifest input hashes are byte-identical, or within the reproduction-rules.md Track B tolerances only where floating-point order differs; outcome category, estimate sign, p, Holm input, units counted and the not_estimable, not_run and technical_failure records match; one planted technical failure, one not_estimable case where the entry defines one and one not_run case give the same records old and new; every R6-127 method the row names passed its stats feature on the MG-721 fixtures before this migration (predecessors); each pinned behaviour of the row has its own test; the group delivers the path-map rows (old path, new command, commit and test names) and the equivalence report docs/lab/engineering/rounds/round7/equivalence/e03.md (inputs used, their classes, per-field verdicts), which research checks at merge, and a group with any different field or an input outside the allowed classes is returned before merge; the entry keeps its own `realise` variant (as a flag of the shared command) until its equivalence report shows identical output; the script reads top to bottom in 50-120 lines; entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows are byte-unchanged and `freeze --check` passes; row O10 on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; B1: the equivalence report has a per-entry constants census (each registered constant, old Python value vs new value, identical); residual tests read constants from the single source (`--describe`), never a copy; the runner refuses the override test mode in registered mode and `mg_evidence result check` rejects a result with `overrides` as a registered result, with one planted case each; B2: the old test's diff changes only the load path (any other edit to an old entry test before groups HD and HE returns the feature) and new-code tests exist for every pinned behaviour and T3 assertion of the entry; acceptance is research's docs/lab/paper/v2/equivalence-checklist.md: its section 1 conditions 1-8 and its row for E64 (allowed inputs, R6-127 methods, pinned behaviours); old vs new is compared only on the input classes that row allows (D dev, S synthetic from non-registered seeds, P planted, I intermediate-only artifacts with no statistic, interval, p or outcome computed on them), never the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; the comparison is mechanical (`mg_evidence equiv`, MG-907, reports identical, within tolerance or different per field; estimates on S inputs are never written into a summary, message or report); result.json, raw.json, stored songs and manifest input hashes are byte-identical, or within the reproduction-rules.md Track B tolerances only where floating-point order differs; outcome category, estimate sign, p, Holm input, units counted and the not_estimable, not_run and technical_failure records match; one planted technical failure, one not_estimable case where the entry defines one and one not_run case give the same records old and new; every R6-127 method the row names passed its stats feature on the MG-721 fixtures before this migration (predecessors); each pinned behaviour of the row has its own test; the group delivers the path-map rows (old path, new command, commit and test names) and the equivalence report docs/lab/engineering/rounds/round7/equivalence/e64.md (inputs used, their classes, per-field verdicts), which research checks at merge, and a group with any different field or an input outside the allowed classes is returned before merge; the entry keeps its own `realise` variant (as a flag of the shared command) until its equivalence report shows identical output; the script reads top to bottom in 50-120 lines; entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows are byte-unchanged and `freeze --check` passes; row O10 on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; B1: the equivalence report has a per-entry constants census (each registered constant, old Python value vs new value, identical); residual tests read constants from the single source (`--describe`), never a copy; the runner refuses the override test mode in registered mode and `mg_evidence result check` rejects a result with `overrides` as a registered result, with one planted case each; B2: the old test's diff changes only the load path (any other edit to an old entry test before groups HD and HE returns the feature) and new-code tests exist for every pinned behaviour and T3 assertion of the entry; tests named here pass; `ctest --preset windows-msvc-release -R "^(research\.r7_equiv_e03|research\.r6_e03|research\.r7_equiv_e64|research\.r6_e64)$"` passes

**I. RP-214** Seed sensitivity

- Scope: After-T6 item 5, offline. Origin/state: new. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Seed set and spread statistic committed (sha) before the run; per-metric spread across that seed set; no pooling with RC1

**J. MG-935** Migrate E43 known-groups and graded sensitivity to the CLI with its equivalence proof

- Scope: Rewrites scripts/experiments/e43/analysis.py as a short plain script of steps (load the frozen entry and inputs, call the CLI once per arm, cell or batch, compute the registered statistic with one stats call, write result.json and raw.json). Values from `studio validity levels --summary rho`; stratum M checked with `studio lab check-set` on the version 1 manifest. Every estimand, unit, arm, input set, seed, test, MDE, outcome branch and not_estimable rule computes the same thing; entry text naming old paths is not edited. The old script stays in git history and is the oracle of the comparison. R6-127 methods (equivalence-checklist.md): E43: wilcoxon exact, hodges-lehmann, percentile bootstrap, spearman, mann-whitney. Input-file contract (lead design 2026-12-07, equivalence-checklist.md row O10 and section 5.5): the entry's C++ analysis command takes the studio results it needs as recorded input files (an --inputs folder or JSON); the thin Python step list records them from the real CLI through the runner's recording step (MG-909) and passes them in. Entries that pick their next call from an earlier result (E06 applies then reads back, E08 kills and recovers, E29 loops, E17 runs per seed) keep that loop in the Python step list, recording per step and calling the C++ analysis per step or at the end, never record-everything-up-front. Research plan-v3 review (docs/lab/round7/plan-v3-review.md): B1 registered constants (SEEDS, SONGS, RESAMPLES, LEVELS, MDE, MARGIN, THRESHOLD, BOOT_SEED and the entry's other registered constants) have one source, the entry's C++ command, which reports them (`--describe`); overrides exist only in a test mode that writes `overrides` into the result and the manifest. B2 old entry test in the migration window: in this same feature the old tests/r6/eNN/test_eNN.py is pointed at the --old-rev export of `mg_evidence equiv` (MG-907) with a diff that changes only the load path, never an assertion, and stays the oracle for the later mutation run; the new code gets its own tests for each pinned behaviour of the checklist row and each T3 assertion that concerns it
- Acceptance: acceptance is research's docs/lab/paper/v2/equivalence-checklist.md: its section 1 conditions 1-8 and its row for E43 (allowed inputs, R6-127 methods, pinned behaviours); old vs new is compared only on the input classes that row allows (D dev, S synthetic from non-registered seeds, P planted, I intermediate-only artifacts with no statistic, interval, p or outcome computed on them), never the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; the comparison is mechanical (`mg_evidence equiv`, MG-907, reports identical, within tolerance or different per field; estimates on S inputs are never written into a summary, message or report); result.json, raw.json, stored songs and manifest input hashes are byte-identical, or within the reproduction-rules.md Track B tolerances only where floating-point order differs; outcome category, estimate sign, p, Holm input, units counted and the not_estimable, not_run and technical_failure records match; one planted technical failure, one not_estimable case where the entry defines one and one not_run case give the same records old and new; every R6-127 method the row names passed its stats feature on the MG-721 fixtures before this migration (predecessors); each pinned behaviour of the row has its own test; the group delivers the path-map rows (old path, new command, commit and test names) and the equivalence report docs/lab/engineering/rounds/round7/equivalence/e43.md (inputs used, their classes, per-field verdicts), which research checks at merge, and a group with any different field or an input outside the allowed classes is returned before merge; the entry keeps its own `realise` variant (as a flag of the shared command) until its equivalence report shows identical output; the script reads top to bottom in 50-120 lines; entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows are byte-unchanged and `freeze --check` passes; pinned tests: the version 1 manifest is the one checked and a differing regeneration records M as not_estimable: level_set_mismatch with its count; row O10 on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; B1: the equivalence report has a per-entry constants census (each registered constant, old Python value vs new value, identical); residual tests read constants from the single source (`--describe`), never a copy; the runner refuses the override test mode in registered mode and `mg_evidence result check` rejects a result with `overrides` as a registered result, with one planted case each; B2: the old test's diff changes only the load path (any other edit to an old entry test before groups HD and HE returns the feature) and new-code tests exist for every pinned behaviour and T3 assertion of the entry; tests named here pass; `ctest --preset windows-msvc-release -R "^(research\.r7_equiv_e43|research\.r6_e43)$"` passes

**K. RP-043** Evidence C02-R2: Because explicitly given themes/motifs (rather than prompts) make their recurrence and dev

- Scope: Evidence C02-R2: Because explicitly given themes/motifs (rather than prompts) make their recurrence and dev
- Acceptance: Raise C02-R2 from 2 to >=3 verified full-text links (target 3), with >=1 direct link if any exists (currently 1 direct); otherwise record the searches that show none. Add an argument note: how the links jointly entail the reason, and the strongest counterevidence answered or conceded. Each new link: identity checked (Crossref/DataCite/arXiv), lawful open-access full text downloaded and cached under out/paper-cache with sha256 and source URL, locator read, own paraphrase, directness and counterevidence recorded; search log and screening updated; independent re-review passes; tools/integrate.py rerun.

**L. MG-943** Migrate E50 diagnostic fix effectiveness and E04 detector calibration to the CLI with their equivalence proofs

- Scope: Rewrites scripts/experiments/e50/analysis.py as a short plain script of steps (load the frozen entry and inputs, call the CLI once per arm, cell or batch, compute the registered statistic with one stats call, write result.json and raw.json). cluster_mean_t through `studio stats association`. Every estimand, unit, arm, input set, seed, test, MDE, outcome branch and not_estimable rule computes the same thing; entry text naming old paths is not edited. The old script stays in git history and is the oracle of the comparison. R6-127 methods (equivalence-checklist.md): E50: cluster mean t, cluster bootstrap, exact mcnemar, holm. Input-file contract (lead design 2026-12-07, equivalence-checklist.md row O10 and section 5.5): the entry's C++ analysis command takes the studio results it needs as recorded input files (an --inputs folder or JSON); the thin Python step list records them from the real CLI through the runner's recording step (MG-909) and passes them in. Entries that pick their next call from an earlier result (E06 applies then reads back, E08 kills and recovers, E29 loops, E17 runs per seed) keep that loop in the Python step list, recording per step and calling the C++ analysis per step or at the end, never record-everything-up-front. Research plan-v3 review (docs/lab/round7/plan-v3-review.md): B1 registered constants (SEEDS, SONGS, RESAMPLES, LEVELS, MDE, MARGIN, THRESHOLD, BOOT_SEED and the entry's other registered constants) have one source, the entry's C++ command, which reports them (`--describe`); overrides exist only in a test mode that writes `overrides` into the result and the manifest. B2 old entry test in the migration window: in this same feature the old tests/r6/eNN/test_eNN.py is pointed at the --old-rev export of `mg_evidence equiv` (MG-907) with a diff that changes only the load path, never an assertion, and stays the oracle for the later mutation run; the new code gets its own tests for each pinned behaviour of the checklist row and each T3 assertion that concerns it. Also (merged MG-943, room for the orchestration and harness groups): Rewrites scripts/experiments/e04/analysis.py as a short plain script of steps (load the frozen entry and inputs, call the CLI once per arm, cell or batch, compute the registered statistic with one stats call, write result.json and raw.json). Recall, false positives and AUC through `studio stats`; refused plantings excluded in the primary and counted as misses in the sensitivity (E04 pre-run row); related_by_construction pairs never negatives. Every estimand, unit, arm, input set, seed, test, MDE, outcome branch and not_estimable rule computes the same thing; entry text naming old paths is not edited. The old script stays in git history and is the oracle of the comparison. R6-127 methods (equivalence-checklist.md): E04: cluster mean t, wilson, cluster bootstrap, mann-whitney auc, holm. Input-file contract (lead design 2026-12-07, equivalence-checklist.md row O10 and section 5.5): the entry's C++ analysis command takes the studio results it needs as recorded input files (an --inputs folder or JSON); the thin Python step list records them from the real CLI through the runner's recording step (MG-909) and passes them in. Entries that pick their next call from an earlier result (E06 applies then reads back, E08 kills and recovers, E29 loops, E17 runs per seed) keep that loop in the Python step list, recording per step and calling the C++ analysis per step or at the end, never record-everything-up-front. Research plan-v3 review (docs/lab/round7/plan-v3-review.md): B1 registered constants (SEEDS, SONGS, RESAMPLES, LEVELS, MDE, MARGIN, THRESHOLD, BOOT_SEED and the entry's other registered constants) have one source, the entry's C++ command, which reports them (`--describe`); overrides exist only in a test mode that writes `overrides` into the result and the manifest. B2 old entry test in the migration window: in this same feature the old tests/r6/eNN/test_eNN.py is pointed at the --old-rev export of `mg_evidence equiv` (MG-907) with a diff that changes only the load path, never an assertion, and stays the oracle for the later mutation run; the new code gets its own tests for each pinned behaviour of the checklist row and each T3 assertion that concerns it
- Acceptance: acceptance is research's docs/lab/paper/v2/equivalence-checklist.md: its section 1 conditions 1-8 and its row for E50 (allowed inputs, R6-127 methods, pinned behaviours); old vs new is compared only on the input classes that row allows (D dev, S synthetic from non-registered seeds, P planted, I intermediate-only artifacts with no statistic, interval, p or outcome computed on them), never the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; the comparison is mechanical (`mg_evidence equiv`, MG-907, reports identical, within tolerance or different per field; estimates on S inputs are never written into a summary, message or report); result.json, raw.json, stored songs and manifest input hashes are byte-identical, or within the reproduction-rules.md Track B tolerances only where floating-point order differs; outcome category, estimate sign, p, Holm input, units counted and the not_estimable, not_run and technical_failure records match; one planted technical failure, one not_estimable case where the entry defines one and one not_run case give the same records old and new; every R6-127 method the row names passed its stats feature on the MG-721 fixtures before this migration (predecessors); each pinned behaviour of the row has its own test; the group delivers the path-map rows (old path, new command, commit and test names) and the equivalence report docs/lab/engineering/rounds/round7/equivalence/e50.md (inputs used, their classes, per-field verdicts), which research checks at merge, and a group with any different field or an input outside the allowed classes is returned before merge; the entry keeps its own `realise` variant (as a flag of the shared command) until its equivalence report shows identical output; the script reads top to bottom in 50-120 lines; entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows are byte-unchanged and `freeze --check` passes; row O10 on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; B1: the equivalence report has a per-entry constants census (each registered constant, old Python value vs new value, identical); residual tests read constants from the single source (`--describe`), never a copy; the runner refuses the override test mode in registered mode and `mg_evidence result check` rejects a result with `overrides` as a registered result, with one planted case each; B2: the old test's diff changes only the load path (any other edit to an old entry test before groups HD and HE returns the feature) and new-code tests exist for every pinned behaviour and T3 assertion of the entry; acceptance is research's docs/lab/paper/v2/equivalence-checklist.md: its section 1 conditions 1-8 and its row for E04 (allowed inputs, R6-127 methods, pinned behaviours); old vs new is compared only on the input classes that row allows (D dev, S synthetic from non-registered seeds, P planted, I intermediate-only artifacts with no statistic, interval, p or outcome computed on them), never the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; the comparison is mechanical (`mg_evidence equiv`, MG-907, reports identical, within tolerance or different per field; estimates on S inputs are never written into a summary, message or report); result.json, raw.json, stored songs and manifest input hashes are byte-identical, or within the reproduction-rules.md Track B tolerances only where floating-point order differs; outcome category, estimate sign, p, Holm input, units counted and the not_estimable, not_run and technical_failure records match; one planted technical failure, one not_estimable case where the entry defines one and one not_run case give the same records old and new; every R6-127 method the row names passed its stats feature on the MG-721 fixtures before this migration (predecessors); each pinned behaviour of the row has its own test; the group delivers the path-map rows (old path, new command, commit and test names) and the equivalence report docs/lab/engineering/rounds/round7/equivalence/e04.md (inputs used, their classes, per-field verdicts), which research checks at merge, and a group with any different field or an input outside the allowed classes is returned before merge; the entry keeps its own `realise` variant (as a flag of the shared command) until its equivalence report shows identical output; the script reads top to bottom in 50-120 lines; entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows are byte-unchanged and `freeze --check` passes; row O10 on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; B1: the equivalence report has a per-entry constants census (each registered constant, old Python value vs new value, identical); residual tests read constants from the single source (`--describe`), never a copy; the runner refuses the override test mode in registered mode and `mg_evidence result check` rejects a result with `overrides` as a registered result, with one planted case each; B2: the old test's diff changes only the load path (any other edit to an old entry test before groups HD and HE returns the feature) and new-code tests exist for every pinned behaviour and T3 assertion of the entry; tests named here pass; `ctest --preset windows-msvc-release -R "^(research\.r7_equiv_e50|research\.r6_e50|research\.r7_equiv_e04|research\.r6_e04)$"` passes

**M. MG-714** Multiverse and specification-curve engine

- Scope: An entry (or the sensitivity entry E39) declares analysis-choice dimensions with their options and marks the preregistered option; the engine enumerates the full factorial (above 512 specifications a seeded stratified sample of 512), re-runs only the analysis over the stored raw data of the run (never new CLI runs), and writes a specification curve (JSON table plus an SVG drawn with the standard library): effect and interval per specification, share agreeing in sign with the frozen primary and share significant; each primary is labelled `robust` (at least 90% same sign), `fragile` (under 50% same sign) or `mixed`; no joint test is computed (a descriptive sensitivity analysis adds no p-value to any claim family); the frozen primary stays the reported result
- Acceptance: A planted robust table is labelled robust, a planted fragile one (effect present under one unknown-value policy only) fragile; the engine never changes the primary result or writes outside the entry's results folder; `ctest --preset windows-msvc-release -R "^(governance\.r6_multiverse)"` passes

**N. MG-779** E15 canary egress test

- Scope: Run E15 through the studio CLI (R6-061): offline runs with canaries, and mock-provider runs on the in-process deterministic mock (R6-032), since the studio CLI is Qt- and network-free and cannot reach a loopback server. Primary: absence of any endpoint, checked out of process and without administrator rights: the runner polls `Get-NetTCPConnection -OwningProcess <pid>` (and UDP endpoints with `Get-NetUDPEndpoint`) for every studio CLI process at a fixed interval and records every endpoint, loopback included; the in-process network counters (MG-292) are a secondary check. Polling can miss very short-lived connections; the interval and this limit are stated in the result. An OS packet capture arm is an optional extension (not part of pass; needs a separate owner decision)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e15)"` passes; done when the registered analysis of E15 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**O. MG-808** E51 theory-checker precision, recall and disagreement

- Scope: Run E51 through the R6-002 runner calling only `midigenesis_ws studio theory check` and `studio theory export-notes`, plus the frozen reference checkers on the exported note lists, on the R6-176 test split and on unlabelled R6-004 songs and engine output: per-rule precision and recall against construction labels with Wilson intervals (the only accuracy measure), and product-reference agreement reported as descriptive inter-implementation agreement with categorised disagreements
- Acceptance: Registered analysis ran; result recorded (including null or contrary) with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e51)"` passes; done when the registered analysis of E51 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**P. RP-184** Paper v2 pre-build before the R6-090 evidence pack: preregistered claim decision rules, 20x4 regrade worksheet keyed to frozen entries and Holm families, sections 5-7 drafted against the evidence-pack schema with marked placeholders, red-team and fact-check briefs

- Scope: Paper v2 pre-build before the R6-090 evidence pack: preregistered claim decision rules, 20x4 regrade worksheet keyed to frozen entries and Holm families, sections 5-7 drafted against the evidence-pack schema with marked placeholders, red-team and fact-check briefs
- Acceptance: specs/rp-184-paper-v2-prebuild: docs/lab/paper/v2/ with decision rules committed before any Round 6 result exists, a worksheet covering all 80 reasons mapped to frozen entries/families or marked unmoved, section drafts whose every number is a placeholder tied to a schema field, red-team and fact-check briefs; manuscript.md unchanged; 0 unticked checklist items

**Q. MG-785** E17 seam baseline

- Scope: Run E17 through the studio CLI (R6-061): current engines vs the boundary-aware engines (R6-200 melody, R6-201 transitions) scored with the seam metrics frozen by R6-014 before either engine feature started; the primary is the held-out cadence-at-boundary rate from R6-217's realised-notes cadence checker (key from R6-177 notes_only)
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e17)"` passes; done when the registered analysis of E17 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**R. MG-783** E02 plan ablation suite: brief-level adherence and off-target effects

- Scope: Run E02 through the studio CLI (R6-061: `studio reproduce` R6-009, `studio adherence` R6-007, `studio analyze`): full plan vs flat (primary), THEME stripped and REGISTER off (FOLLOW HARMONY is in 0 of 183 recorded plans and the engine-dependency ablation would need an engine change, so neither is run), on three input strata that are never pooled: the R6-004 songs and briefs (primary; their briefs state section count and order; LLM-written, by a Claude Code agent session), the accepted Claude-written MG-286 plans and the accepted Qwen plans (scored against the frozen R6-220 attribute sidecar of their tuning prompts, which state no sections). Primary: brief-level form adherence of the realised song (segment count and order against the brief's section targets, on a notes-only segmentation of the realised notes by the frozen stdlib script scripts/experiments/e02/analysis.py, which ignores the plan's SECTION statements and tags), full minus flat; the flat plan's declared section count is by_construction; realised key (KeyEvidence::NotesOnly) is an off-target equivalence secondary (TOST, margin 0.05); tempo and metre are by_construction checks; other off-target effects (fields the element does not control) by equivalence test; the element-specific drop is a by_construction manipulation check reported as a check. This folds in the former E16 (recorded-plan perturbation); the plan files are read through the R6-220 loader with mgl_sha256 verified
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e02)"` passes; done when the registered analysis of E02 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**S. MG-772** E01 local determinism census and /fp ablation

- Scope: Run E01 through the studio CLI (R6-061) on the local machine only: same-build repeat of the release configuration of the R6-230 evidence build, its core-release configuration as the second build configuration of the same toolchain (where the studio commands run through R6-061's Qt-free host `midigenesis_studio_core`, since the core presets build no midigenesis_ws), and its fp-fast-probe configuration as the /fp:fast ablation; realise the frozen census and compare SMF sha256. A second toolchain or machine arm (for example a CI run or VS 2022 Build Tools side by side) is an optional extension (not part of pass; needs network, CI minutes or an install, so a separate owner decision)
- Acceptance: Registered analysis ran; result recorded with manifest; per-build hash tables attached; `ctest --preset windows-msvc-release -R "^(research\.r6_e01)"` passes; done when the registered analysis of E01 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**T. MG-787** E29 autonomous loop vs one-shot best-of-N at matched compute (with repair-vs-resample and stop-rule secondaries)

- Scope: Run E29 through the R6-002 runner calling only `midigenesis_ws studio auto run` and `studio auto curve` (R6-096): loop vs best-of-N vs single pass, with the resample (R) and greedy (G) ablations, on the R6-004 briefs (primary stratum) and, as a descriptive stratum, starting from the accepted Claude-written MG-286 plans read through the R6-220 loader. Offline engines only: a mechanism result of the loop, never a model result. Merged here (lead D4): the former E21 (located repair vs resample on single failed-constraint cases, R6-037) and the former E30 (stop rules applied to the full anytime traces, with a 10% rerun census) as secondaries of this one entry, so the same traces are analysed once
- Acceptance: Registered analysis ran; result recorded with manifest; anytime curves, stop-rule table and the failed-constraint case table attached; `ctest --preset windows-msvc-release -R "^(research\.r6_e29_dry_run|research\.r6_e29)"` passes; done when the registered analysis of E29 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**U. MG-897** E44 engine-family factor: `--engine-family` on studio validity matrix and studio reproduce

- Scope: E44's registered design is 24 R6-004 songs x 5 seeds x 4 engine families = 480 untouched realisations, but no studio command selects an engine family when an MGL song is realised (MG-801 preregistration mismatch 1 ran 120). The registration does not define the four families, so they are fixed here (lead decision 2026-12-06, approved by the lead, reversible, recorded in the spec): `declared` (the plan's own ENGINE per cell; the default), `primary` and `alternate` (every ENGINE cell's engine replaced by the first or second engine of its track role's MG-636 fallback chain) and `contrast` (the first enabled registry engine, in ascending id order, whose registered roles include the track role and that is neither chain engine nor the declared one; rules over registry facts only, contract docs/lab/engineering/rounds/round6/contracts/engine-families.md, fixed before any E44 run); a cell whose pick equals its declared engine or has no candidate stays declared and is counted; theme and phrase cells are untouched, a substitute engine keeps only the cell parameters it declares (as the MG-636 fallback does) and an engine failure still falls back per section with the announced warning. `--engine-family declared|primary|alternate|contrast` is added to `studio validity matrix` (the E44 realisation source) and `studio reproduce`, the family is named in the result and in the seams block where one is printed, and the E44 runner (tests/r6/e44) loops over the four families so its dry run reports 480 realisations in 24 song clusters. With no option, or `declared`, every output is byte-identical to the build before this feature. No seam code-map file (tests/r6/seams/seam_contract_frozen.cmake) is touched and no engine or compiler source refers to a held-out measure. Fixtures are hand-built MGL and existing CLI test fixtures; the tests never read out/r6-holdout. It changes the frozen build, so it lands before MG-769 (MG-769's next_action names it). Qt-free core
- Acceptance: for one song and seed each of the four families gives a distinct realisation that is byte-identical on repeat; the output without the option and with `declared` is byte-identical to the pre-feature output (pinned hash); an unknown family exits 2; the E44 dry run on development fixtures asserts 24 x 5 x 4 = 480 realisations and 24 clusters; the command catalog, CLI reference and parity map name the option; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r6_engine_family|cli\.r6_engine_family|research\.r6_e44)$"` passes

**V. MG-949** Migrate E34 injection containment and E35 schema fuzz census, E36 tool-safety census and E41 metamorphic census and E46 performance scaling and E65 preset check to the CLI with their equivalence proofs

- Scope: Rewrites scripts/experiments/e34 and e35/analysis.py as a short plain script of steps (load the frozen entry and inputs, call the CLI once per arm, cell or batch, compute the registered statistic with one stats call, write result.json and raw.json). Already near target (owner Q4: migrate them too): shared helpers only; E35 coverage cells as its pre-run row says. Every estimand, unit, arm, input set, seed, test, MDE, outcome branch and not_estimable rule computes the same thing; entry text naming old paths is not edited. The old script stays in git history and is the oracle of the comparison. R6-127 methods (equivalence-checklist.md): E34: none; E35: wilson, rule of three. Input-file contract (lead design 2026-12-07, equivalence-checklist.md row O10 and section 5.5): the entry's C++ analysis command takes the studio results it needs as recorded input files (an --inputs folder or JSON); the thin Python step list records them from the real CLI through the runner's recording step (MG-909) and passes them in. Entries that pick their next call from an earlier result (E06 applies then reads back, E08 kills and recovers, E29 loops, E17 runs per seed) keep that loop in the Python step list, recording per step and calling the C++ analysis per step or at the end, never record-everything-up-front. Research plan-v3 review (docs/lab/round7/plan-v3-review.md): B1 registered constants (SEEDS, SONGS, RESAMPLES, LEVELS, MDE, MARGIN, THRESHOLD, BOOT_SEED and the entry's other registered constants) have one source, the entry's C++ command, which reports them (`--describe`); overrides exist only in a test mode that writes `overrides` into the result and the manifest. B2 old entry test in the migration window: in this same feature the old tests/r6/eNN/test_eNN.py is pointed at the --old-rev export of `mg_evidence equiv` (MG-907) with a diff that changes only the load path, never an assertion, and stays the oracle for the later mutation run; the new code gets its own tests for each pinned behaviour of the checklist row and each T3 assertion that concerns it. Also (merged MG-949, room for the orchestration and harness groups): Rewrites scripts/experiments/e36 and e41/analysis.py as a short plain script of steps (load the frozen entry and inputs, call the CLI once per arm, cell or batch, compute the registered statistic with one stats call, write result.json and raw.json). Already near target (owner Q4): shared helpers only. Every estimand, unit, arm, input set, seed, test, MDE, outcome branch and not_estimable rule computes the same thing; entry text naming old paths is not edited. The old script stays in git history and is the oracle of the comparison. R6-127 methods (equivalence-checklist.md): E36: none; E41: rule of three. Input-file contract (lead design 2026-12-07, equivalence-checklist.md row O10 and section 5.5): the entry's C++ analysis command takes the studio results it needs as recorded input files (an --inputs folder or JSON); the thin Python step list records them from the real CLI through the runner's recording step (MG-909) and passes them in. Entries that pick their next call from an earlier result (E06 applies then reads back, E08 kills and recovers, E29 loops, E17 runs per seed) keep that loop in the Python step list, recording per step and calling the C++ analysis per step or at the end, never record-everything-up-front. Research plan-v3 review (docs/lab/round7/plan-v3-review.md): B1 registered constants (SEEDS, SONGS, RESAMPLES, LEVELS, MDE, MARGIN, THRESHOLD, BOOT_SEED and the entry's other registered constants) have one source, the entry's C++ command, which reports them (`--describe`); overrides exist only in a test mode that writes `overrides` into the result and the manifest. B2 old entry test in the migration window: in this same feature the old tests/r6/eNN/test_eNN.py is pointed at the --old-rev export of `mg_evidence equiv` (MG-907) with a diff that changes only the load path, never an assertion, and stays the oracle for the later mutation run; the new code gets its own tests for each pinned behaviour of the checklist row and each T3 assertion that concerns it. Also (merged MG-949, room for the orchestration and harness groups): Rewrites scripts/experiments/e46 and e65/analysis.py as a short plain script of steps (load the frozen entry and inputs, call the CLI once per arm, cell or batch, compute the registered statistic with one stats call, write result.json and raw.json). E65 near target (owner Q4); E46 ln/ln fit through `studio stats`. Every estimand, unit, arm, input set, seed, test, MDE, outcome branch and not_estimable rule computes the same thing; entry text naming old paths is not edited. The old script stays in git history and is the oracle of the comparison. R6-127 methods (equivalence-checklist.md): E46: none; E65: none. Input-file contract (lead design 2026-12-07, equivalence-checklist.md row O10 and section 5.5): the entry's C++ analysis command takes the studio results it needs as recorded input files (an --inputs folder or JSON); the thin Python step list records them from the real CLI through the runner's recording step (MG-909) and passes them in. Entries that pick their next call from an earlier result (E06 applies then reads back, E08 kills and recovers, E29 loops, E17 runs per seed) keep that loop in the Python step list, recording per step and calling the C++ analysis per step or at the end, never record-everything-up-front. Research plan-v3 review (docs/lab/round7/plan-v3-review.md): B1 registered constants (SEEDS, SONGS, RESAMPLES, LEVELS, MDE, MARGIN, THRESHOLD, BOOT_SEED and the entry's other registered constants) have one source, the entry's C++ command, which reports them (`--describe`); overrides exist only in a test mode that writes `overrides` into the result and the manifest. B2 old entry test in the migration window: in this same feature the old tests/r6/eNN/test_eNN.py is pointed at the --old-rev export of `mg_evidence equiv` (MG-907) with a diff that changes only the load path, never an assertion, and stays the oracle for the later mutation run; the new code gets its own tests for each pinned behaviour of the checklist row and each T3 assertion that concerns it
- Acceptance: acceptance is research's docs/lab/paper/v2/equivalence-checklist.md: its section 1 conditions 1-8 and its row for <entry> (allowed inputs, R6-127 methods, pinned behaviours); old vs new is compared only on the input classes that row allows (D dev, S synthetic from non-registered seeds, P planted, I intermediate-only artifacts with no statistic, interval, p or outcome computed on them), never the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; the comparison is mechanical (`mg_evidence equiv`, MG-907, reports identical, within tolerance or different per field; estimates on S inputs are never written into a summary, message or report); result.json, raw.json, stored songs and manifest input hashes are byte-identical, or within the reproduction-rules.md Track B tolerances only where floating-point order differs; outcome category, estimate sign, p, Holm input, units counted and the not_estimable, not_run and technical_failure records match; one planted technical failure, one not_estimable case where the entry defines one and one not_run case give the same records old and new; every R6-127 method the row names passed its stats feature on the MG-721 fixtures before this migration (predecessors); each pinned behaviour of the row has its own test; the group delivers the path-map rows (old path, new command, commit and test names) and the equivalence report docs/lab/engineering/rounds/round7/equivalence/<entry>.md (inputs used, their classes, per-field verdicts), which research checks at merge, and a group with any different field or an input outside the allowed classes is returned before merge; the entry keeps its own `realise` variant (as a flag of the shared command) until its equivalence report shows identical output; the script reads top to bottom in 50-120 lines; entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows are byte-unchanged and `freeze --check` passes (one log per entry: equivalence/e34.md, equivalence/e35.md); row O10 on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; B1: the equivalence report has a per-entry constants census (each registered constant, old Python value vs new value, identical); residual tests read constants from the single source (`--describe`), never a copy; the runner refuses the override test mode in registered mode and `mg_evidence result check` rejects a result with `overrides` as a registered result, with one planted case each; B2: the old test's diff changes only the load path (any other edit to an old entry test before groups HD and HE returns the feature) and new-code tests exist for every pinned behaviour and T3 assertion of the entry; acceptance is research's docs/lab/paper/v2/equivalence-checklist.md: its section 1 conditions 1-8 and its row for <entry> (allowed inputs, R6-127 methods, pinned behaviours); old vs new is compared only on the input classes that row allows (D dev, S synthetic from non-registered seeds, P planted, I intermediate-only artifacts with no statistic, interval, p or outcome computed on them), never the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; the comparison is mechanical (`mg_evidence equiv`, MG-907, reports identical, within tolerance or different per field; estimates on S inputs are never written into a summary, message or report); result.json, raw.json, stored songs and manifest input hashes are byte-identical, or within the reproduction-rules.md Track B tolerances only where floating-point order differs; outcome category, estimate sign, p, Holm input, units counted and the not_estimable, not_run and technical_failure records match; one planted technical failure, one not_estimable case where the entry defines one and one not_run case give the same records old and new; every R6-127 method the row names passed its stats feature on the MG-721 fixtures before this migration (predecessors); each pinned behaviour of the row has its own test; the group delivers the path-map rows (old path, new command, commit and test names) and the equivalence report docs/lab/engineering/rounds/round7/equivalence/<entry>.md (inputs used, their classes, per-field verdicts), which research checks at merge, and a group with any different field or an input outside the allowed classes is returned before merge; the entry keeps its own `realise` variant (as a flag of the shared command) until its equivalence report shows identical output; the script reads top to bottom in 50-120 lines; entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows are byte-unchanged and `freeze --check` passes (one log per entry: equivalence/e36.md, equivalence/e41.md); row O10 on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; B1: the equivalence report has a per-entry constants census (each registered constant, old Python value vs new value, identical); residual tests read constants from the single source (`--describe`), never a copy; the runner refuses the override test mode in registered mode and `mg_evidence result check` rejects a result with `overrides` as a registered result, with one planted case each; B2: the old test's diff changes only the load path (any other edit to an old entry test before groups HD and HE returns the feature) and new-code tests exist for every pinned behaviour and T3 assertion of the entry; acceptance is research's docs/lab/paper/v2/equivalence-checklist.md: its section 1 conditions 1-8 and its row for <entry> (allowed inputs, R6-127 methods, pinned behaviours); old vs new is compared only on the input classes that row allows (D dev, S synthetic from non-registered seeds, P planted, I intermediate-only artifacts with no statistic, interval, p or outcome computed on them), never the holdout, its backup or the sealed briefs, and the slot agent never runs a registered entry on registered inputs; the comparison is mechanical (`mg_evidence equiv`, MG-907, reports identical, within tolerance or different per field; estimates on S inputs are never written into a summary, message or report); result.json, raw.json, stored songs and manifest input hashes are byte-identical, or within the reproduction-rules.md Track B tolerances only where floating-point order differs; outcome category, estimate sign, p, Holm input, units counted and the not_estimable, not_run and technical_failure records match; one planted technical failure, one not_estimable case where the entry defines one and one not_run case give the same records old and new; every R6-127 method the row names passed its stats feature on the MG-721 fixtures before this migration (predecessors); each pinned behaviour of the row has its own test; the group delivers the path-map rows (old path, new command, commit and test names) and the equivalence report docs/lab/engineering/rounds/round7/equivalence/<entry>.md (inputs used, their classes, per-field verdicts), which research checks at merge, and a group with any different field or an input outside the allowed classes is returned before merge; the entry keeps its own `realise` variant (as a flag of the shared command) until its equivalence report shows identical output; the script reads top to bottom in 50-120 lines; entry text, claim-table rules, the multiplicity registry, decision-rules.md and the pre-run rows are byte-unchanged and `freeze --check` passes (one log per entry: equivalence/e46.md, equivalence/e65.md); row O10 on D/S mock or dry runs only: the same studio calls as today's in-process path (argv, order and count per unit), each recorded file byte-identical to what ctx.studio hands the analysis today, each listed in the run manifest with path, sha256, argv and exit code, the analysis reads only listed files whose hashes match, and an unlisted file, a hash mismatch, a file from another run id, a missing file and an extra or reordered call give the same technical-failure record; section 5.5: fixtures only from D, S and P inputs or I intermediates, and the analysis refuses recorded files without a manifest of the same run; B1: the equivalence report has a per-entry constants census (each registered constant, old Python value vs new value, identical); residual tests read constants from the single source (`--describe`), never a copy; the runner refuses the override test mode in registered mode and `mg_evidence result check` rejects a result with `overrides` as a registered result, with one planted case each; B2: the old test's diff changes only the load path (any other edit to an old entry test before groups HD and HE returns the feature) and new-code tests exist for every pinned behaviour and T3 assertion of the entry; tests named here pass; `ctest --preset windows-msvc-release -R "^(research\.r7_equiv_e34|research\.r7_equiv_e35|research\.r6_e34|research\.r6_e35|research\.r7_equiv_e36|research\.r7_equiv_e41|research\.r6_e36|research\.r6_e41|research\.r7_equiv_e46|research\.r7_equiv_e65|research\.r6_e46|research\.r6_e65)$"` passes

**W. RP-168** Claims-versus-code delta audit on current origin/main: verify the open paper-code-mismatch items, and find new mismatches between docs (docs/, specs contracts, CLI help, MCP tool descriptions) and code

- Scope: Claims-versus-code delta audit on current origin/main: verify the open paper-code-mismatch items, and find new mismatches between docs (docs/, specs contracts, CLI help, MCP tool descriptions) and code
- Acceptance: docs/lab/eng-support/claims-code-delta.md: each item with file:line evidence on a named origin/main commit, severity, and a proposed fix with acceptance test; open items in docs/lab/round6/paper-code-mismatches.md re-checked

**X. MG-1111** E32 album route: auto album records an mg.album/1 revision

- Scope: auto album stores an mg.album/1 album revision from its track branches, so `album duplicates` and the other album commands see the album it made (owner decision, lead session 2026-12-10, verbatim: "Auto album saves an album"). Today the auto album route (src/composer/autonomous_album.cpp, src/cli/studio_auto.cpp) leaves track branches but no album revision, so the E32 album route has no album for the MG-746 near-duplicate guard to read. The E32 step list (tools/evidence/entries/e32.cpp) gains the album step, and a test runs the real studio, not the simulated one. The MG-746 guard and its exemption are unchanged. Handle E32 album route; group G17 (Wave 3). Start: X06. Files: src/composer/autonomous_album.cpp, src/cli/studio_auto.cpp, src/workspace/album_store.cpp (album revision write only), tools/evidence/entries/e32.cpp, their tests. Shared files: none. Draft predecessors: MG-746. Effort about 4 h
- Acceptance: after `studio auto album` on a development brief, the workspace holds an mg.album/1 revision naming every track branch the run made, and `album duplicates` and the other album commands read it; the E32 step list includes the album step; a test against the real studio binary (not the simulated studio) proves both; no provider call; the feature's spec names the tests for each

**Y. MG-895** `studio analyze` reports the MG-086 composite scores (E59 primary)

- Scope: E59 (MG-815) needs a primary score on the studio route, but `studio analyze` reports registry metrics only while the legacy `midigenesis analyze` prints the MG-086 composite quality scores. `studio analyze` gains an opt-in `--composite` option whose JSON carries a `composite` block computed by the same MG-086 functions, weights and version as the legacy command (no second implementation), labelled as an explained estimate and not a judgement of quality; the command catalog, the CLI reference and the parity map name the option. Outputs without the option stay byte-identical. It changes the frozen build, so it lands before MG-769 (MG-769's next_action names it). MG-891 also changes `studio analyze` (engine mode, seams block): the two are scheduled on disjoint branches and the second to merge rebases its catalog and parity rows
- Acceptance: on shared fixtures (hand-built songs and existing CLI test fixtures, never the 24 R6-004 songs, E03 output or out/r6-holdout) every composite value of `studio analyze --composite --json` equals the value legacy `midigenesis analyze` reports for the same song; output without the option is byte-identical to before; the catalog lists the option; existing studio catalog and parity tests pass; tests named here pass; `ctest --preset windows-msvc-release -R "^(cli\.r6_studio_analyze_composite)$"` passes

**Z. MG-822** E39 specification curve over the final confirmatory primaries

- Scope: Run E39 after the R6-230 evidence build and after every experiment feature whose entry has a claim family has recorded its registered run: descriptive specification curves for the final confirmatory primaries, that is every primary in a claim-reason family of the frozen R6-123 registry, over the analysis choices frozen in E39, from stored raw data only; reanalysis, census, check and by_construction entries are not included; weight census (descriptive), no family, no p-value, moves no claim reason
- Acceptance: Registered analysis ran; result recorded (including null or contrary) with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e39)"` passes; done when the registered analysis of E39 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**[. MG-921** `studio lab seam-table`: per-boundary seam rows with the realisation checks

- Scope: New `studio lab seam-table --input PLAN --seeds ... --mode default|boundary-aware` returning per-boundary rows (section pair, seed, PAC, IAC, HC from cadence_subtype, defined, density per bar, realised_ok) with the unhumanised realisation and note-identity checks of the E17 pre-run rows. E17 pinned behaviour: mg766_differs is null with its reason when the build has neither a transition-off mode nor transition_counts (chore C14), never 0. Qt-free mg_core, registered in the studio catalog for both hosts with the mg.studio.cli/1 envelope, exit-code table, parameter schema, catalog docs and generated client wrapper; canonical JSON output (sorted keys, LF, shortest round-trip floats), no clock, host or absolute path outside an `environment` block, seeded draws only; tests use hand-built and existing dev fixtures and never read registered evaluation inputs or out/r6-holdout
- Acceptance: rows equal e17 on dev plans; a build without transition_counts gives mg766_differs null with the reason (pinned test); a realisation that fails the note-identity check is voided as e17 does; humanize false and groove 0 are asserted; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r7_seam_table|cli\.r7_seam_table|core\.r7_seam_table_mg766_null)$"` passes

**\. MG-818** E64 X6b metric null control and graded perturbations on varied material

- Scope: Run E64 (weight check), the X6 rerun with the controls the audit found missing: a null control (re-serialise only; no registry metric may move) and three graded perturbation strengths on the R6-004 songs, with the metrics expected to move listed before the run; scored with `studio analyze` (R6-069) and the R6-005 report
- Acceptance: Registered run ended; null-control count and graded table recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e64)"` passes; done when the registered analysis of E64 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**]. MG-1108** FB-028 Plan-to-MGL realisation keeps the declared mode

- Scope: the plan-to-MGL realisation (`viaMgl`, src/evolution/comparative_benchmark.cpp:108, through ai::planToJson, mgl::migrateJson and mgl::compile) keeps the declared mode; the raised degree appears only where the plan asks for it (E57, P001, seed 2026: arms A1 and A2 declare D minor but sound F# above F; traced by MG-889) (owner "Add both (Recommended)", relayed by the PM). No Round 8 row owns this code path (no entry names comparative_benchmark.cpp, the plan JSON or the MGL compile path), so the Dependency is none; if the fix lands in src/mgl/directives.cpp it follows MG-1071 there. Handle FB-028; group G16 (Wave 3). Start: X06 (after the paid window and X06). Files: the realisation path the spec locates (src/evolution/comparative_benchmark.cpp, the src/ai plan JSON, the src/mgl compile path), tests/cli (cli.r6_lab_arm_minor_mode). Shared files: none. Draft predecessors: none; MG-889 trace. Effort about 3 h
- Acceptance: `docs/lab/paper/findings-backlog.md` (research/paper at c26ed7ecb) FB-028: `cli.r6_lab_arm_minor_mode`, arms A1 and A2 for P001 seed 2026 have F# below 1% of duration, and the stored and notes-only keys read D minor; the feature's spec names the tests for each

**^. MG-794** E35 schema fuzz rejection census

- Scope: Run E35: property-based fuzzing of every audited tool on the MCP and in-app paths against the independent oracle
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e35)"` passes; done when the registered analysis of E35 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**_. MG-900** `studio stats proportion`: Wilson, Clopper-Pearson, exact binomial, rule of three, McNemar, Fisher and Newcombe

- Scope: New `studio stats proportion --k --n [--p0] [--alternative] [--clusters]` or a 2x2 table, returning the estimate, Wilson and Clopper-Pearson intervals, exact p, rule of three and MDE, or risk difference, McNemar, Fisher and odds ratio. Qt-free mg_core, registered in the studio catalog for both hosts with the mg.studio.cli/1 envelope, exit-code table, parameter schema, catalog docs and generated client wrapper; canonical JSON output (sorted keys, LF, shortest round-trip floats), no clock, host or absolute path outside an `environment` block, seeded draws only; tests use hand-built and existing dev fixtures and never read registered evaluation inputs or out/r6-holdout
- Acceptance: the command reproduces the MG-721 validation fixtures (tests/r6/stats/reference/*.json) exactly with the same method ids before any script calls it; `governance.r6_stats_parity` grows to compare C++ with stats.py on every reference case of these methods; stats.py stays the parity oracle and keeps its bindings until MG-905 re-binds, so no bound method id is ever without a validated function; n = 0 gives the stats.py not_estimable reason; tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r7_stats_proportion|cli\.r7_stats_proportion|governance\.r6_stats_parity)$"` passes

**`. MG-756** Seam metrics (frozen before any boundary-aware engine)

- Scope: Add seam metrics to the registry and freeze their definitions before any engine change: pitch jump and density step across each section boundary, harmonic continuity across the boundary, and cadence-at-boundary computed on realised notes by R6-217's realised-notes cadence checker (its notes-to-chord labeller turns the bass and soprano at the phrase end into roman numerals in the R6-177 notes_only key, then theory::classifyCadence classifies them), not by any engine-side rule. Definitions follow the boundary conventions already cited for C02-R3 (closing tonic and long notes at real boundaries) and are frozen in docs/lab/engineering/rounds/round6/contracts/seam-metrics.md; this feature changes no engine. The seam metric ids and per-boundary values appear in the registry output of `midigenesis analyze --all` and of `studio analyze` (RP-169 U6; no new command). The boundary-aware engines are R6-200 (melody) and R6-201 (transitions), which may not call these metric functions
- Acceptance: Seam metrics computed for all boundaries of the R6-004 songs; the contract file hash is recorded before R6-200 or R6-201 start; no generator source changes in this feature; `ctest --preset windows-msvc-release -R "^(core\.r6_seam_metrics|governance\.r6_seam_contract_frozen|cli\.r6_seam_metrics_in_analyze)"` passes

## K32

### Source passage

`docs/lab/engineering/research/round2-backlog.json` lines 105-137 @feb9b2842c53

```
   105     ]
   106    },
   107    {
   108>    "id": "RB-004",
   109>    "title": "Energy arc fit (O3) unknown on all reference pieces",
   110>    "origin": "MG-287",
   111>    "priority": "P1",
   112>    "finding": "longform.energy_arc_fit is unknown on all 36 MG-273 reference pieces, so neither invariance nor known-groups validity can be assessed for a primary outcome.",
   113>    "hypothesis": "The metric needs a planned arc (section energies) that the constructed reference pieces do not carry; pieces with sections and energy targets would make it computable.",
   114>    "evidence": [
   115>     {
   116>      "path": "docs/lab/engineering/metrics-studies/validity-study.json",
   117>      "locator": "/known_groups/2/verdict"
   118>     },
   119>     {
   120>      "path": "docs/lab/engineering/metrics-studies/validity-study.json",
   121>      "locator": "/invariance/2/unknown"
   122>     }
   123>    ],
   124>    "counterevidence": "If the metric reads section energy that the generator itself wrote, a high value may only show that the engine obeyed its own plan, not that the music follows an audible arc; a validity check on generator-annotated pieces could be circular.",
   125>    "planned_change": "Add reference pieces with explicit section energy targets that are realised by independent note-level means, and a degradation that permutes sections (expect O3 lower).",
   126>    "module": "tests/fixtures (MG-273 reference set), src/analysis",
   127>    "scope": "in-scope",
   128>    "status": "open",
   129>    "next_experiment": "Known-groups test for O3: original section order versus a seeded section permutation on annotated reference pieces; expectation stated before the run: O3 lower in at least 70% of pieces.",
   130>    "sources": [
   131>     "S119"
   132>    ]
   133>   },
   134>   {
   135     "id": "RB-005",
   136     "title": "Gap fill rises under pitch shuffling",
   137     "origin": "MG-287",
```

### Candidate items

**A. MG-1108** FB-028 Plan-to-MGL realisation keeps the declared mode

- Scope: the plan-to-MGL realisation (`viaMgl`, src/evolution/comparative_benchmark.cpp:108, through ai::planToJson, mgl::migrateJson and mgl::compile) keeps the declared mode; the raised degree appears only where the plan asks for it (E57, P001, seed 2026: arms A1 and A2 declare D minor but sound F# above F; traced by MG-889) (owner "Add both (Recommended)", relayed by the PM). No Round 8 row owns this code path (no entry names comparative_benchmark.cpp, the plan JSON or the MGL compile path), so the Dependency is none; if the fix lands in src/mgl/directives.cpp it follows MG-1071 there. Handle FB-028; group G16 (Wave 3). Start: X06 (after the paid window and X06). Files: the realisation path the spec locates (src/evolution/comparative_benchmark.cpp, the src/ai plan JSON, the src/mgl compile path), tests/cli (cli.r6_lab_arm_minor_mode). Shared files: none. Draft predecessors: none; MG-889 trace. Effort about 3 h
- Acceptance: `docs/lab/paper/findings-backlog.md` (research/paper at c26ed7ecb) FB-028: `cli.r6_lab_arm_minor_mode`, arms A1 and A2 for P001 seed 2026 have F# below 1% of duration, and the stored and notes-only keys read D minor; the feature's spec names the tests for each

**B. MG-655** Note-level section locks and declared scope

- Scope: Section locks protect notes on every path (whole-score commits, agent proposals, selective merges); commits declare their scope and are refused when notes outside it change; dropped clashing notes are reported. Lock enforcement lives in src/workspace/service.cpp (commit path) and src/workspace/selective_merge.cpp (merge path), both over the lock types in include/midigenesis/core/region_locks.h; scope checking goes into the new file src/workspace/scope_check.cpp called from both
- Acceptance: A whole-score commit changing a locked section's notes is refused; out-of-scope changes refused; tests pass; `ctest --preset windows-msvc-release -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)"` passes

## K33

### Source passage

`docs/cli/schema/evidence-results.schema.json` lines 2-24 @feb9b2842c53

```
     2    "$schema": "https://json-schema.org/draft/2020-12/schema",
     3    "$id": "https://midigenesis.local/schema/evidence-results.schema.json",
     4    "title": "mg_evidence results write|check results (MG-912, Round 7)",
     5>   "description": "Results of `mg_evidence results write|check`. write writes results/registry.json (mg.r6.results_registry/1) and registry.md byte-identical to `evidence.py results write`; check lists the failures of `evidence.py results check` in its order. Verdicts are outcomes with exit 0.",
     6>   "oneOf": [{"$ref": "#/$defs/write"}, {"$ref": "#/$defs/check"}],
     7>   "$defs": {
     8>     "write": {
     9>       "type": "object", "required": ["outcome", "problems", "written", "entries"], "additionalProperties": false,
    10>       "properties": {
    11>         "outcome": {"enum": ["written", "written_with_problems"]},
    12>         "problems": {"type": "array", "items": {"type": "string"}},
    13>         "written": {"type": "array", "items": {"type": "string"}},
    14>         "entries": {"type": "integer", "minimum": 0}
    15>       }
    16>     },
    17>     "check": {
    18>       "type": "object", "required": ["outcome", "failures"], "additionalProperties": false,
    19>       "properties": {
    20>         "outcome": {"enum": ["ok", "failed"]},
    21>         "failures": {"type": "array", "items": {"type": "string"}}
    22        }
    23      }
    24    }
```

### Candidate items

**A. MG-914** `mg_evidence freeze check/write`: the freeze.py entry parser, add-only frozen.json and multiplicity registry

- Scope: Port of freeze.py: parses the entries of docs/lab/round6/experiments-r6.md, keeps frozen.json add-only (check and write), refuses underpowered entries (calls the MG-903 power code) and bad claim families, and regenerates multiplicity_registry.json. repository tooling under tools/evidence, links mg_core only (JSON, sha256, statistics), never Qt, no network connection; canonical JSON with a schema under docs/cli/schema/; tests on planted fixtures only
- Acceptance: `mg_evidence freeze check` agrees with `python -I scripts/experiments/freeze.py --check` on the repository and on planted edits (changed entry, removed entry, underpowered entry, bad family); `freeze write` on the unchanged repository leaves frozen.json and multiplicity_registry.json byte-identical; equivalence-checklist.md section 5 row(s) O1 (freeze check and write), with its planted cases, on mock or dry-run dev and synthetic inputs only; tests named here pass; `ctest --preset windows-msvc-release -R "^(evidence\.r7_freeze|governance\.r7_freeze_parity)$"` passes

**B. MG-908** `mg_evidence registry check/write/order/reuse-key`, `mg_evidence selfcheck` and `mg_evidence transcript verify`

- Scope: Port of the evidence.py registry check, registry --write, order and reuse keys. repository tooling under tools/evidence, links mg_core only (JSON, sha256, statistics), never Qt, no network connection; canonical JSON with a schema under docs/cli/schema/; tests on planted fixtures only Also (merged MG-908, room for the orchestration and harness groups): Port of the evidence.py preflight/postflight selfcheck (hashes, --version --json fields, zero outbound connections) and of the studio.py op verify hash chain, schema check and replay normaliser. repository tooling under tools/evidence, links mg_core only (JSON, sha256, statistics), never Qt, no network connection; canonical JSON with a schema under docs/cli/schema/; tests on planted fixtures only
- Acceptance: registry check, order and reuse keys equal evidence.py on the repository and on planted registry edits; `registry write` on the unchanged repository is byte-identical; equivalence-checklist.md section 5 row(s) O1 (registry order and reuse keys), O4 (transcript verify) and O6 (selfcheck), with its planted cases, on mock or dry-run dev and synthetic inputs only; selfcheck findings and transcript chain verdicts equal the Python ones on planted run folders and planted transcripts (broken link, schema error, secret-like argument); equivalence-checklist.md section 5 row(s) O4 and O6, with its planted cases, on mock or dry-run dev and synthetic inputs only; tests named here pass; `ctest --preset windows-msvc-release -R "^(evidence\.r7_registry|evidence\.r7_selfcheck|evidence\.r7_transcript)$"` passes

## K34

### Source passage

`docs/lab/paper/exp/x8-plan.md` lines 46-61 @feb9b2842c53

```
    46     reproduces the CLI MIDI bytes for every realisation; else those rows are `not_comparable`. Categories: identical,
    47     drift (comparable and different), not_comparable. Drift rows are listed, not hidden.
    48  5. **Plan + engines vs parser-only, on stated attributes.**
    49>    - Recorded A0-A3: stated-attribute adherence is **not_estimable** (only O1-O5 and a hash are recorded; no pinned
    50>      binary exposes those arms). A4 likewise (refinement not exposed by the CLI).
    51>    - Pinned-build parser-only proxies on the same prompt and seed: **P-text** `generate --prompt TEXT --seed S`;
    52>      **P-hint** the same plus `--tempo HINT` and `--preset HINT` when the hint genre is one of the 52 presets.
    53>    - Attributes (X2 scorer, declared key): tempo = first tempo within ±1 BPM of the prompt's hint; key = project key
    54>      tonic equals the stated tonic and, if a mode is stated, scale matches (minor ≡ minor|aeolian, major ≡
    55>      major|ionian, other modes exact); metre only where a fraction is written (P021 6/8, P028 7/8). Key text regex:
    56>      `\bin ([A-G])(-sharp|-flat)?(?: (major|minor|mixolydian|dorian|lydian|phrygian|locrian))?\b` (first match whose
    57>      letter is a note name). Genre: scored for proxies only (resolved preset equals the hint when the hint is a
    58>      preset); LLM genre **not_estimable** (MGL has no genre field).
    59     - Pairing: within provider, prompt and seed (LLM arm vs proxy). No Claude-vs-Qwen contrast.
    60     - Sets: **ITT** (failed recorded cell, pinned rejection or compile failure = not adherent on every attribute; proxy
    61       failure = not adherent) and **PP** (realised LLM cells only).
```

### Candidate items

**A. RP-164** X8 recorded LLM plans offline: replay the 183 accepted Claude/Qwen MGL plans of MG-286 through the pinned build (validator, determinism, roundtrip, cross-build MIDI identity, plan+engines vs parser-only arms A0-A3 on the same 30 prompts)

- Scope: X8 recorded LLM plans offline: replay the 183 accepted Claude/Qwen MGL plans of MG-286 through the pinned build (validator, determinism, roundtrip, cross-build MIDI identity, plan+engines vs parser-only arms A0-A3 on the same 30 prompts)
- Acceptance: Analysis plan committed (exp/x8-plan.md, sha256 in the commit message) before any run; pinned binaries d5590d71/69333a75 verified by sha256; 0 USD, zero outbound connections, no model call; results per arm and provider in exp results with counts (census, no Wilson intervals for deterministic outcomes) and paired contrasts within provider only; recorded-vs-current midi_sha256 identity reported; nulls and not_estimable reported as such; full Spec Kit run under specs/rp-164-x8-recorded-plans with 0 unchecked checklist items.

**B. MG-811** E56 descriptive re-analysis of the MG-286 recorded arms

- Scope: Run E56 (weight reanalysis) on the recorded MG-286 cells read through the R6-220 loader, with no provider call: re-realise every accepted plan with its cell seed on the evidence build (`studio reproduce`, R6-009), score the realisation with `studio adherence` (R6-007, realised key from KeyEvidence::NotesOnly) against the prompt's stated attributes from the R6-220 sidecar, re-derive the A4 refined scores offline with `studio lab` (R6-011), and describe the recorded arms paired by prompt within provider, next to the X8 counts
- Acceptance: Registered descriptive analysis ran on the stored cells with zero provider calls; integrity table and result recorded with manifest, the X8 counts and the stated limits; `ctest --preset windows-msvc-release -R "^(research\.r6_e56)"` passes; done when the registered analysis of E56 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**C. MG-215** Genre specialist

- Scope: Select and adapt genre profiles without artist imitation.
- Acceptance: Explicit style targets and transparent exceptions.

**D. MG-286** Comparative benchmark

- Scope: Compare procedural baseline, advanced algorithms, local LLM, Claude direct MGL, Claude tools and critique/evolution under matched budgets.
- Acceptance: Held-out prompts, paired scores, costs, time and actual real-model results or blockers.

**E. MG-060** Genre presets

- Scope: Provide original presets for trance, techno, ambient, synthwave, classical, cinematic, jazz, progressive rock, piano and experimental.
- Acceptance: All presets generate valid MIDI with documented style targets and no copied songs.

## K35

### Source passage

`docs/lab/reference/guides/visual-bridge.md` lines 75-99 @feb9b2842c53

```
    75  30 fps frame plan (section index, beat phase, energy), which is what a visualizer bridge would drive.
    76  CTest: `oracle.visual_fixture`, `oracle.visual_av`, `oracle.visual_av_delayed`.
    77  
    78> ## Visual feed `midigenesis.visual-feed`, version 1 (MG-296)
    79> 
    80> `midigenesis av FILE.mid|FILE.mgproj --dir DIR [--name NAME] [--fps N]` writes the MG-131 package and then
    81> `visual_feed.json` next to it (API: `exportVisualFeed(avDir, fps)` in `include/midigenesis/export/visual_feed.h`).
    82> The feed never overwrites an existing file and is not listed in `av_manifest.json`; instead it records the
    83> SHA-256 of `preview.wav` and `visual_events.json`, so a changed file is detected (`verifyVisualFeedFiles`).
    84> 
    85> | Field | Content |
    86> |---|---|
    87> | `schema`, `version` | `"midigenesis.visual-feed"`, `1`; consumers refuse other values. |
    88> | `fps` | 1..240 (default 30). |
    89> | `audio` | `file`, `sha256`, `sampleRate` (8000..192000), `channels` (1..2), `samples` (per channel). |
    90> | `events` | `file`, `sha256`, `schema`, `version` of the visual events document. |
    91> | `frames` | smallest F with `start(F) >= samples`. |
    92> | `frameClock` | `start(f) = floor(f * sampleRate / fps)`; frame f covers samples `[start(f), min(start(f + 1), samples))`. |
    93> | `cueRule` | `sample = round(seconds * sampleRate)` (half away from zero, clamped to the audio) - the MG-131 alignment rule; `frame = floor(((sample + 1) * fps - 1) / sampleRate)`, i.e. the frame whose range contains the sample. |
    94> | `sectionCues[]` | `index`, `label`, `type`, `tick`, `seconds`, `sample`, `frame`, `presetSlot`. |
    95> | `beatCues[]` | `index`, `tick`, `seconds`, `sample`, `frame`, `bar`, `beatInBar`, `downbeat`, `energy`. |
    96> 
    97  All arithmetic is integer except the single rounding of `seconds * sampleRate`, so a consumer can re-derive every
    98  value exactly. **Timestamp alignment test:** `mg_oracle_visual feed` (C++ standard library only)
    99  re-derives all frame ranges from the WAV header and every cue from `visual_events.json`, checks the frames tile
```

### Candidate items

**A. MG-296** VisualCore/projectM interchange

- Scope: Preserve existing visual metadata export and validate optional real integration with local projects.
- Acceptance: Timestamp alignment test and observed integration separate.

**B. MG-861** Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle

- Scope: Port smf_reader_independent.py, tempo_map_oracle.py, visual_adapter.py, visual_feed_oracle.py and bundle_oracle.py to C++ oracle targets under the R6-267 independence rule (no mg_core link, include or copied code). The Python harnesses under tests/scripts/ that drive the ported checks (the 'via harness' column of docs/lab/process/cleanup-2026-12/scripts-inventory.md) are folded in: a negative case becomes a fixture file plus a `WILL_FAIL` or `PASS_REGULAR_EXPRESSION` test, a multi-step case becomes a `cmake -P` driver; no harness stays in Python. Parity before deletion: before a Python or PowerShell file is deleted, its C++ or CMake replacement is run beside it on the current tree and on every planted negative fixture of its tests, and both verdicts (exit code and the defect lines) are recorded in .autonomy/evidence/<MG>/parity.md; the old file is deleted in the same commit that switches its CTest registration; `ctest --preset windows-msvc-release -N` lists exactly the same test names before and after (the list diff is recorded). Portable rule (owner, docs/lab/process/scripts-consolidation-plan.md): standard C++20 plus CMake and CTest only; no windows.h, COM, .NET, Win32 calls, `cmd` or `powershell` in the new code or its CMake; running programs, timeouts, logs and hashes go through CMake (`execute_process`, `file(SHA256)`, `string(JSON)`) and CTest (`TIMEOUT`, fixtures, `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `SKIP_RETURN_CODE`); Qt-free, offline, no download
- Acceptance: each oracle gives identical results on every case of its tests, independence passes; tests named here pass; `ctest --preset windows-msvc-release -R "^(governance\.oracle_independence|governance\.r6_oracle_smf_parity)"` passes

**C. MG-047** Section grammar

- Scope: Plan intro, verse, chorus, bridge, build, breakdown, climax, outro and custom forms.
- Acceptance: Exact section lengths, labels and user locks respected.

## K36

### Source passage

`docs/lab/paper/exp/x567_run.py` lines 1-9 @feb9b2842c53

```
     1> """Paper experiments X5 (roundtrip), X6 (metric perturbation validity) and X7 (Pareto vs scalar), as preregistered.
     2> 
     3> Inputs come from the X1/X2 run directory (x12_run.py). Every command is logged.
     4> Songs made here (X5 recompiles, X6 perturbed projects, new X7 seeds) are also kept in
     5> out/experiments/paper-x567/<run-utc>/songs/ (RP-185, docs/lab/keep_songs.py).
     6> usage: python -I x567_run.py EXE BRIEFS.json OUTDIR
     7  """
     8  import copy
     9  import hashlib
```

`docs/lab/paper/exp/x567_run.py` lines 17-27 @feb9b2842c53

```
    17  from common import canonical_events, load_project, run  # noqa: E402
    18  from keep_songs import Songs, command_of  # noqa: E402
    19  from stats import bootstrap_ci, holm, kendall_tau_b, median, spearman, wilcoxon_signed_rank, wilson  # noqa: E402
    20> 
    21> X6_METRICS = ["melody.phrase_development", "interval.gap_fill", "melody.leap_recovery", "harmony.chord_tone_ratio",
    22>               "rhythm.accent_alignment", "melody.interval_entropy", "melody.stepwise_ratio", "melody.motif_recurrence"]
    23> X7_OBJ = [("harmony.chord_tone_ratio", 1), ("melody.motif_recurrence", 1), ("rhythm.groove_consistency", 1),
    24>           ("arrangement.role_separation", 1), ("arrangement.register_collisions", -1)]
    25  
    26  
    27  def write_project(p, path):
```

`docs/lab/paper/exp/x567_run.py` lines 43-62 @feb9b2842c53

```
    43      try:
    44          d = json.loads(r.stdout)
    45      except json.JSONDecodeError:
    46>         return None
    47>     json.dump(d, open(out, "w"), indent=0)
    48>     return {k: (v.get("value") if not v.get("unknown") else None) for k, v in d["metrics"].items()}, d
    49> 
    50> 
    51> def perturb(p, kind, rng):
    52>     q = copy.deepcopy(p)
    53>     if kind == "tempo":
    54>         for t in q["time"]["tempos"]:
    55>             t["microsPerQuarter"] = int(round(t["microsPerQuarter"] / 1.3))
    56>     elif kind == "velocity":
    57>         for t in q["tracks"]:
    58>             for n in t["notes"]:
    59>                 n[4] = max(1, min(127, int(round(n[4] * 0.82))))
    60>     elif kind == "transpose":
    61>         for t in q["tracks"]:
    62>             if t.get("role") == "drums" or t.get("channel") == 9:
```
[passage cut at 40 lines]

### Candidate items

**A. MG-078** Harmony metrics

- Scope: Measure scale/chord alignment, dissonance and cadence according to genre and intent.
- Acceptance: Synthetic consonant and intentionally dissonant fixtures yield interpretable results.

**B. MG-798** E41 metamorphic census of metrics, engines and analyzers

- Scope: Run E41: every declared relation over every registered metric and catalog engine/analyzer on the frozen set plus generated cases, via `midigenesis_ws studio validity metamorphic`
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e41)"` passes; done when the registered analysis of E41 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**C. MG-079** Melody metrics

- Scope: Score contour, motif recurrence, interval distribution and phrase development.
- Acceptance: Compare purposeful motif variants to random-note fixtures without claiming taste certainty.

## K37

### Source passage

`docs/lab/engineering/research/register/sources/S329.json` lines 11-21 @feb9b2842c53

```
    11    "verification_level": "abstract",
    12    "verified_via": "Crossref bibliographic record and the OpenAlex abstract for the DOI.",
    13    "locator": "Abstract",
    14>   "claim": "An interface lets video creators supply an example song and then interactively regenerate and mix AI-generated background music; studies across the iterative design process indicated the by-example approach suited creators lacking audio-editing skills and yielded insights on designing and evaluating mixed-initiative creative interfaces.",
    15>   "method": "Iterative design with user studies at several stages (study types per stage unverified).",
    16>   "limitations": "Abstract-level verification; target users are video creators needing background music, not composers; per-study breakdown unverified.",
    17>   "provenance_license": "Paper cited and paraphrased from its abstract; nothing copied.",
    18>   "decision": "Allow conditioning on the user's own reference material (their MIDI or a section of the current song) and partial, component-wise regeneration; never imitate named artists or copied songs.",
    19    "alternatives": "Text-only prompting (harder to express musical intent precisely).",
    20    "test": "MG-453 test: a region instruction can reference an existing section of the song as the example; MG-307 checker keeps the artist-imitation non-goal.",
    21    "informs": [
```

### Candidate items

**A. MG-780** E09 seed variance

- Scope: Run E09
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e09)"` passes; done when the registered analysis of E09 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**B. RP-214** Seed sensitivity

- Scope: After-T6 item 5, offline. Origin/state: new. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Seed set and spread statistic committed (sha) before the run; per-metric spread across that seed set; no pooling with RC1

## K38

### Source passage

`docs/lab/promoted.json` lines 1-40 @feb9b2842c53

```
     1> {
     2>  "note": "Lab presets promoted after review (MG-255). Data only: nothing in the product loads this file implicitly; the catalog, registry, defaults and fixtures are unchanged.",
     3>  "presets": [
     4>   {
     5>    "bars": 8,
     6>    "candidate": "c04_sequence_stepwise-012",
     7>    "cycle": "c04_sequence_stepwise",
     8>    "fingerprint": "1473fa8e20a80a25e5df12dee93c754c373d3d472b806ccdcc1dac52026edca5",
     9>    "note": "Rank 1, inside both explicit bands; kept as a data-only preset of a stepwise sequence mapping.",
    10>    "params": {},
    11>    "reviewer": "implementing agent (autonomous run, not owner approval)",
    12>    "role": "lead",
    13>    "seed": 1,
    14>    "strategy": "is_golomb_staircase",
    15>    "version": 1
    16>   },
    17>   {
    18>    "bars": 8,
    19>    "candidate": "c05_arpeggio_register-000",
    20>    "cycle": "c05_arpeggio_register",
    21>    "fingerprint": "fd853d11f16c33d6f5e1eb493f7a21bf195a16244524956d848ea2f3287d384e",
    22>    "note": "Rank 1, inside both explicit bands with default parameters.",
    23>    "params": {
    24>     "gate": 0.7
    25>    },
    26>    "reviewer": "implementing agent (autonomous run, not owner approval)",
    27>    "role": "arpeggio",
    28>    "seed": 1,
    29>    "strategy": "arp_converge",
    30>    "version": 1
    31>   },
    32>   {
    33>    "bars": 8,
    34>    "candidate": "c06_lead_leap_band-022",
    35>    "cycle": "c06_lead_leap_band",
    36>    "fingerprint": "83d68bccf4dc22cb94f045f362068fa51a8d095e7e900482b65e056fea8ce088",
    37>    "note": "Rank 1, inside the pop_rock leap-ratio band with sampled (non-default) density and rest probability.",
    38>    "params": {
    39>     "density": 3.0,
    40>     "rest": 0.22204710983564507
```
[passage cut at 40 lines]

### Candidate items

**A. RP-180** Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update

- Scope: Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update
- Acceptance: specs/rp-180-review-wave-fact-audit: docs/lab/paper/archive/review-wave2/ with citation-health.json/.md covering every work in sources.json (retracted 0 or flagged, preprints with a found version of record listed), fact-check reports covering every manuscript section with each wrong statement fixed or justified, five referee reports, evidence/literature/review-round16-*.json verifications, every new objection answered with a type, claim-strength.md round-2 grades, manuscript 7.1 updated, metered OpenAlex spend within the pass cap, 0 unticked checklist items

**B. MG-1069** F19-b Recipe lifecycle and promotion

- Scope: lifecycle: role-specific promotion, evidence grade, retirement with external callers, version change pairs; separate lifecycle table. Handle F19-b; group G16 (Wave 3). Start: PRE. Files: recipes.* lifecycle, promotion writes through the kit. Shared files: none. Draft predecessors: MG-1068, MG-1044
- Acceptance: R8F19-AC02, AC04, AC05, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**C. MG-600** Review hub

- Scope: Approvals, comparison, roles and history decisions consolidated in a Review page
- Acceptance: All review actions reachable in at most 2 steps from Review; keyboard accessible

## K39

### Source passage

`docs/lab/paper/evidence/literature/candidates/scout-repro/C20-R3.json` lines 12-21 @feb9b2842c53

```
    12    "version": "preprint",
    13    "access": "full_text",
    14    "locator": "Sec. 4 (p. 15), Sec. 4.2 (pp. 18-19), Fig. 5; Sec. 5 (p. 22)",
    15>   "finding": "Removing GTZAN repetitions and applying an artist filter lowered all five systems' accuracies by different amounts (7 to 25 points) and changed their significant ranking, disproving the assumption that results on the faulty benchmark stay comparable.",
    16>   "entailment": "Direct MIR example of a negative finding that delimits which conclusions a benchmark supports.",
    17>   "context": "Music genre recognition benchmark GTZAN (1000 excerpts); catalogue of faults; five MGR systems re-evaluated with and without repetitions and with an artist filter.",
    18>   "limitations": "Preprint (arXiv); audio genre recognition; author's own systems among those tested.",
    19    "directness": "direct",
    20    "counterevidence": "none found",
    21    "cache_sha256": "ce8c32d8a72e8be11cc3858629185716c3494817bfdd9a6e39d7e5f55edae244",
```

### Candidate items

**A. MG-166** MGL robustness

- Scope: Fuzz lexer/parser/compiler, deep references and invalid tick math.
- Acceptance: Bounded failure, sanitization and regression of earlier MIDI behavior.

**B. MG-060** Genre presets

- Scope: Provide original presets for trance, techno, ambient, synthwave, classical, cinematic, jazz, progressive rock, piano and experimental.
- Acceptance: All presets generate valid MIDI with documented style targets and no copied songs.

## K40

### Source passage

`docs/lab/paper/evidence/literature/C13.json` lines 428-467 @feb9b2842c53

```
   428       "verdict_proposed": "contrary",
   429       "revision": 3,
   430       "merged_from": "redteam-RP-150",
   431>      "review_status": "reviewed",
   432>      "claim_reason": "C13-R1",
   433>      "verified": {
   434>       "identity": "Crossref 10.1109/icassp49660.2025.10887745 (ICASSP 2025, 4 authors) and DataCite 10.48550/arXiv.2506.19085: title, first author and author count match (OpenAlex single-work lookups returned 429 daily budget on 2026-12-03) OpenAlex single-work lookup 2026-12-04 (bearer key): W4408345698, title, year and author count match.",
   435>       "hash_match": true,
   436>       "locator_read": "Sec. IV (7,800 preference + 7,800 text-alignment questions); Sec. V (Riffusion usually last except FAD-CLAP-MA); Fig. 3 and Fig. 5 (all FAD variants negative correlation with Bradley-Terry strengths)",
   437>       "date": "2026-12-03",
   438>       "by": "RP-08x/RP-130 red-team reconcile"
   439>      },
   440>      "bearing": "Widens the system-level concession: even standard FAD variants correlate with listener preference in the expected direction (weakly for VGGish and EnCodec); the answer rests only on the per-piece distinction.",
   441>      "round4_fix": "review-round4-C13 (2026-12-03): finding corrected (was copied from the red team: 'most FAD variants ranked the listener-preferred system last' and '15,600').",
   442>      "round5_fix": "review-round5-C13 (2026-12-03) issue 4: 'ordered' -> 'correlated in the expected direction'; EnCodec about -0.3; 7,800 + 7,800 split.",
   443>      "review_round": "review-round5-C13",
   444>      "review_notes": "review-round5-C13 (2026-12-03): accurate after round-5 fixes; content unchanged since commit 7d86e043 apart from the music_domain boolean and identity fields (checked by review-round7-C13 against wording_log)."
   445>     },
   446>     {
   447>      "work_key": "arxiv:2603.22677",
   448>      "title": "MuQ-Eval: An Open-Source Per-Sample Quality Metric for AI Music Generation Evaluation",
   449>      "authors": "Di Zhu; Zihan Chen; Zixuan Li",
   450>      "year": 2026,
   451>      "venue": "arXiv",
   452>      "doi": "10.48550/arxiv.2603.22677",
   453>      "arxiv": "2603.22677",
   454>      "openalex": "W7140290433",
   455>      "url": "https://arxiv.org/abs/2603.22677",
   456>      "version": "preprint",
   457>      "access": "full_text",
   458>      "locator": "Abstract; Sec. 5.1 Table 1 (system level, 31 systems); Sec. 5.2 Table 2 (utterance level)",
   459>      "finding": "A learned per-sample evaluator on frozen MuQ features, trained on expert ratings of clips from 31 text-to-music systems, reached system-level SRCC 0.957 and utterance-level SRCC 0.838 with mean opinion scores; the authors note FAD cannot score individual clips and correlates weakly with preference.",
   460>      "entailment": "contrary (side a): a learned audio metric tracks expert ratings, even per clip, within its training distribution.",
   461>      "context": "Lightweight heads on frozen MuQ-310M features trained on MusicEval expert ratings of clips from 31 text-to-music systems; cross-validated SRCC/PCC against mean opinion scores.",
   462>      "limitations": "Learned audio evaluator, not a symbolic metric; trained and tested within one rating dataset family (in-distribution); one expert panel; preprint. Directness: the red team marked it not direct; under the C13 rule (measured on music-generation outputs) it is direct, music_domain audio. Cross-validation folds stratified by system, so every system is in training (in-distribution); the authors report insensitivity to musical-structural distortions (pitch shift, tempo stretch; 0.43-0.58), so its per-clip agreement concerns audio quality, not compositional structure.",
   463>      "directness": "direct",
   464>      "music_domain": true,
   465>      "counterevidence": "n/a (this entry is itself contrary evidence)",
   466>      "cache_sha256": "bb24d89f9b7d29c1a824e5155b03101909cc52f26f31930e42ffea61c48dc808",
   467>      "cache_file": "docs/pdf/2603.22677.pdf",
```
[passage cut at 40 lines]

### Candidate items

**A. MG-1054** F13-a Finding type, location format and actual-event checks

- Scope: Finding type and location format; actual-event checks (key metadata trap, tempo/meter trap, role/register, form, ambiguous request, intentional chromaticism). Handle F13-a; group G13 (Wave 3). Start: PRE. Files: include/midigenesis/analysis/findings.h, src/analysis/findings.cpp, brief_adherence.cpp, structure_adherence.cpp (F13 single writer), tests/core_standalone/findings_check.cpp. Shared files: none. Draft predecessors: MG-1010, MG-1018, MG-1023, MG-1032, MG-1037
- Acceptance: R8F13-AC01..AC06, R8F21-AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

**B. MG-247** Instrument idioms

- Scope: Implement piano hand allocation, string section divisi, guitar-friendly voicing, wind breath rests and brass call-response.
- Acceptance: Five strategies with practical constraints and exceptions.

**C. RP-213** Metamorphic residue

- Scope: After-T6 item 4. Origin/state: new. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Relation list committed (sha) before the run; each relation has planted inputs and expected invariance; failures listed

**D. MG-030** Instrument knowledge

- Scope: Define playable ranges, transposition, polyphony, articulation and roles.
- Acceptance: Fixtures enforce instrument constraints without claiming all real-world playability.

## K41

### Source passage

`docs/lab/research-review-audit/agents-1210b/h1-staging/grammar-v2.md` lines 1-40 @feb9b2842c53

```
     1> # H1 staging: brief grammar (F0a-2) for design v7.1, version 2
     2> 
     3> **Status: staged, hashed at H1.** The lock-block field "grammar hash" is the lowercase hex sha256 of this file's git
     4> blob at the H1 commit (design §3.1 [v7.0: b183-G1]). Any byte change after RT's grammar check PASS needs a new RT check
     5> before H1. Writer: research (the grammar writer of §3.1). Research writes no brief; neither brief writer edits this
     6> grammar. Written 2026-12-10 (EST), doc-only, outcome-blind. LF line ends, UTF-8.
     7> 
     8> **Version 2.** Same as `grammar.md` (b198 draft) except: O-1 is closed by the staged F16 table `f16-table.md` (rulings
     9> §136), whose four role lines and required-roles entry are copied byte for byte into F3, F5, §6 and the input log; O-2
    10> to O-4 carry the §136 rulings (§7); the input log and exposure note gain the version-2 inputs. Nothing else changed.
    11> `grammar.md` stays as the version-1 record; this file replaces it for RT's grammar check and for H1.
    12> 
    13> ## 0. Input log
    14> 
    15> Version-1 inputs were read from git blobs (`git cat-file blob <commit>:<path>`) at research/paper commit
    16> `63619cf774c4ca6fdbbeebdabdb85696f0f8b87d`; version-2 inputs at research/paper commit
    17> `362bd20614e5aa2e7812dcaf8b794899e84119e6`, except `f16-table.md`, which is new and not yet committed: its blob id is
    18> `git hash-object` of the file and its sha256 is over the file's LF bytes, which are the bytes git stores (the file has no
    19> CR). "sha256" is over the blob bytes.
    20> 
    21> | Input | Path | git blob id | sha256 of blob bytes | Parts used |
    22> |---|---|---|---|---|
    23> | Design v7.1 (pre-lock 66d1fc94) | `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` | `46374fafe68b6c83a46a948d3bb824d74992b3fe` | `4e378387e3a878bd21c35b83691baa3332775a2b2d4b592cc8352683f47b57c6` | §4 (every bullet: form, initial state, F16 table columns, onset rule, SysEx, format, drums channel, originality); §3.1 originality and check rules ("no lyrics, titles or quoted melodies", "artist-imitation check", "grammar validation", "no copied songs, no artist imitation" in §4) and the dev-seed bullet (the seed fixes DW's choices "in dev-brief order") |
    24> | F16 hard-requirement table (values) | `docs/lab/research-review-audit/agents-1210b/h1-staging/f16-table.md` | `cce94a7cd21b8c9934a8214415930068b2838e2f` | `04e2a9dc5e8aa380756e93e4214560ee7eb0ad13042fbc0951ec3a1a8974187f` | §2 block: the four role lines (copied into F3 and §6) and the required-roles line (copied into F5); section rule (checked against the plans of §2) |
    25> | Grammar version 1 (b198) | `docs/lab/research-review-audit/agents-1210b/h1-staging/grammar.md` | `b4e34e6d19d23f576fd87dea68b93553ea4f3785` | `16914887d4ead402998cde000e557ec72d46e3d926c4d682e99a8b800536867f` | whole file (the base of this version) |
    26> | Rulings 2026-12-10 | `docs/lab/research-review-audit/rulings-2026-12-10.md` | `093400f0290794dfa5a3f2a10827b61628ce77b1` | `8e83dc7d9ab4c0f3f71e5d91c1bff67c4cf51b45dbb68efd4e1d8b7883e8bffc` | section "## 136." only (O-1 to O-4 rulings); no other section read |
    27> 
    28> **Exposure note, version 2 (for RT).** The version-2 writer read: design v7.1 lines 100-120 (end of §3.1, §4) and
    29> 186-192 (§9 rows 1-4); `grammar.md`; rulings section 136 only; and, for the F16 values, product source at
    30> `362bd2061` (the files listed in `f16-table.md` §0). A search of the design for role words also showed the §6.1 Q6 and
    31> Q8 row text (design lines 159 and 161, the same rows version 1 saw in b98 part 4). No content from those rows is used.
    32> Not read: tuning prompts, RC1 prompt lists or results, arm outputs, sealed sets, run outputs, cells files, lane logs,
    33> other rulings sections, MidiGenesis-out.
    34> 
    35> **Exposure note (for RT).** The same writing session also read, for the H1 runbook task: other parts of design v7.1
    36> (§1-§3, §9 rows 1-11, §20-§23b, §25 Timing and Writer isolation rows, §26), `b105/part-1-v7.1-changes.md`,
    37> `b195-h1-registration-v8.md`, `b197-v7.1-readiness.md`, `b178/h1-lock-values-v2.md` and lines 66-74 of
    38> `b136-h1-literals.md`. While searching for a frozen F16 table it saw search-result lines of `b98/part-1-design-v5.md`
    39> (§4) and `b98/part-4-endpoint.md` (the Q3, Q5, Q6 and Q8 rows). No content from any of these is used below. Not read:
    40> tuning prompts, RC1 prompt lists or results, arm outputs, sealed sets, run outputs, cells files, rulings files,
```
[passage cut at 40 lines]

### Candidate items

**A. MG-018** MIDI validation

- Scope: Detect hanging notes, invalid channel, negative times, extreme event counts and collisions.
- Acceptance: Fuzz parser and validator with seeded malformed fixtures; graceful diagnostic.

**B. MG-1110** FB-076 Brief overlap-audit tool (`mg_evidence`, counts only)

- Scope: the brief overlap-audit tool (owner "Add MG-1110 (Recommended)", relayed by the PM; research FB-076, R14 D9): a small Qt-free `mg_evidence` command, deterministic and offline, that reads an audit rules file by sha256 and reports counts only, never brief text, for the text measures A1 and A10 and the plan and motif measure A9 (r14-brief-authoring.md:355-360 section 3.6 and :468 D9; goldens OA-1..OA-7 in its section 3.2). Research supplies the rules file and the goldens; agents copy them and never derive them from a run. It blocks the 400 USD study: no brief is sealed without it. Placement G10 by subsystem: it is an `mg_evidence` command beside the kit tooling under tools/evidence (G11 holds the tests/oracles targets). No Round 8 row owns a brief audit, so the Dependency is none. Handle FB-076; group G10 (Wave 2). Start: PRE (offline tool, no RC1 entry reads it). Files: tools/evidence/ (new audit command and its registration), its tests and the research rules file and goldens as pinned fixtures. Shared files: S9. Draft predecessors: none; research rules file and goldens. Effort about 3-4 h
- Acceptance: `docs/lab/paper/findings-backlog.md` FB-076 (research/paper at 88ef63c85, sha256 9ef4680528627cd850911ed38291fa065f3007374d5cf65d07b710ee0e3f57ed): OA-1..OA-7 give the written values; three planted motif pairs give the stated verdicts (a transposed copy is flagged, a one-note change in a 6-note theme is not, a scale run is exempt); the report names the rules-file sha256 and the tool version; the output holds no brief text; the feature's spec names the tests for each

**C. RP-203** H1 registration package (draft only)

- Scope: Turn the registration v2 draft `A/b143-h1-registration-v2.md` (f8ed5578f; replaces b141, 57c7d1783) into the package text on the locked v6.5. Registration itself, the dated 400 cap, keys and publication wait for separate owner authority (CR-31). Origin/state: new; registration v2 (b143) drafted; L2/L3/L6 given 18:19. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Package cites H1 sha256; every b141 §14 gap closed; predecessors B1, B2, F0 exit, MG-1096 and design review shown PASS; owner literals L2, L3, L6 filled verbatim from b136 (18:19 EST); only the owner authority line left blank until given; 0 registration and 0 USD under this feature

## K42

### Source passage

`docs/lab/eng-support/redteam-verification.md` lines 864-872 @feb9b2842c53

```
   864  acknowledged it, and gates keep running.
   865  
   866  ### Amendment queue rulings (items in docs/lab/engineering/rounds/round6/amendment-queue.md, 2d75c3387)
   867> - **(a) realisation minor mode: advisory, defer past the freeze.** It changes the system under test, not a registered
   868>   measurement. The P001 mode miss is already pre-registered in E57 as a realisation miss, and fixing it on E57
   869>   material would tune to evaluation data. It is reported as a limitation.
   870  - **(b) key estimate: must not land before the freeze.** It changes a registered instrument: the MG-736 notes-only
   871    estimate read by E52/E57, and `key_estimate.cpp` is in the seam code map. It is also motivated by an observed
   872    outcome. It is a limitation now and a candidate for a preregistered Round 7 item.
```

### Candidate items

**A. MG-889** Lab arm declared-key check: declared key and notes-only estimate per arm (P001 D minor)

- Scope: Research finding (research/paper e6c3372c2, docs/lab/paper/v2/deviation-log.md, E57 row): for P001 ("D minor", seed 2026) `studio lab arm` arms A1 and A2 realise D major although the constraint set says D minor in every arm (a realisation miss of class "mode", not a parse miss). Possible causes: (a) refinement changes the mode; (b) the notes-only estimator confuses parallel major and minor. Add a note-output option to `studio lab arm` that reports, per arm, the declared key of the constraint set and the notes-only key estimate (MG-736 module) of the realised notes, plus the realised pitch-class histogram needed to tell (a) from (b); then trace P001 and route the cause either to a refinement fix (new id, product) or to an MG-736 estimator follow-up (new id), with the trace recorded. The option is opt-in: arm outputs without it stay byte-identical
- Acceptance: for P001 seed 2026 each arm A0, A1 and A2 reports the declared key D minor and its notes-only estimate; the report is deterministic (byte-identical twice); arm SMF bytes and default arm JSON are unchanged without the option; the cause of the A1/A2 mode miss is recorded with its evidence and routed to a named follow-up; tests named here pass; `ctest --preset windows-msvc-release -R "^(cli\.r6_studio_lab_commands|cli\.r6_lab_arm_key_report)$"` passes

**B. MG-1108** FB-028 Plan-to-MGL realisation keeps the declared mode

- Scope: the plan-to-MGL realisation (`viaMgl`, src/evolution/comparative_benchmark.cpp:108, through ai::planToJson, mgl::migrateJson and mgl::compile) keeps the declared mode; the raised degree appears only where the plan asks for it (E57, P001, seed 2026: arms A1 and A2 declare D minor but sound F# above F; traced by MG-889) (owner "Add both (Recommended)", relayed by the PM). No Round 8 row owns this code path (no entry names comparative_benchmark.cpp, the plan JSON or the MGL compile path), so the Dependency is none; if the fix lands in src/mgl/directives.cpp it follows MG-1071 there. Handle FB-028; group G16 (Wave 3). Start: X06 (after the paid window and X06). Files: the realisation path the spec locates (src/evolution/comparative_benchmark.cpp, the src/ai plan JSON, the src/mgl compile path), tests/cli (cli.r6_lab_arm_minor_mode). Shared files: none. Draft predecessors: none; MG-889 trace. Effort about 3 h
- Acceptance: `docs/lab/paper/findings-backlog.md` (research/paper at c26ed7ecb) FB-028: `cli.r6_lab_arm_minor_mode`, arms A1 and A2 for P001 seed 2026 have F# below 1% of duration, and the stored and notes-only keys read D minor; the feature's spec names the tests for each

**C. MG-447** Natural-language brief

- Scope: Save editable prompt and structured genre, mood, tempo, meter, duration, instruments and constraints
- Acceptance: Draft saved before any dispatch; no request on typing

## K43

### Source passage

`docs/lab/engineering/rounds/round6/x38/watch.sh` lines 1-12 @df11201c31c6

```
     1  #!/usr/bin/env bash
     2> # emits: subrun/arm lines from the driver log, a progress line every 30 min, a STALL line when no wire write for 30 min
     3> LOG="$1"; RUN="$2"; last=0; lastprog=$(date +%s); seen=$(wc -l < "$LOG")
     4> while true; do
     5>   n=$(wc -l < "$LOG"); if [ "$n" -gt "$seen" ]; then tail -n +$((seen+1)) "$LOG"; seen=$n; fi
     6>   grep -q "ARM DONE\|stop:\|refuse:\|^exit=" "$LOG" && exit 0
     7>   w=$(ls -t "$RUN"/*/wire.jsonl "$RUN"/wire.jsonl 2>/dev/null | head -1)
     8>   now=$(date +%s)
     9>   if [ -n "$w" ]; then age=$(( now - $(stat -c %Y "$w") )); [ $age -gt 1800 ] && echo "STALL: no wire write for ${age}s in $w"; fi
    10>   if [ $((now - lastprog)) -ge 1500 ]; then cells=$(cat "$RUN"/*/cells.jsonl 2>/dev/null | wc -l); echo "progress: $cells cells done in $RUN"; lastprog=$now; fi
    11    sleep 60
    12  done
```

### Candidate items

**A. MG-116** Job manager

- Scope: Run long AI/evolution/render jobs off GUI thread with progress, cancel, timeout and retry.
- Acceptance: UI remains responsive; cancellation yields no corrupted state.

**B. MG-595** AI activity view

- Scope: One place showing what the AI is doing now: tasks, progress counts, cost and pending approvals, linked to details
- Acceptance: Real durable state only; no invented progress; reachable from the Studio tab without menus

**C. MG-213** Transition specialist

- Scope: Bridge section changes with pickups, fills, harmonic connection and silence.
- Acceptance: No out-of-range events and boundary analysis.

**D. MG-062** Local LLM connection

- Scope: Implement optional Qt Network client to LM Studio OpenAI-compatible loopback endpoint with explicit user configuration.
- Acceptance: Mock server tests timeout, cancellation, schema failure and offline fallback.

**E. MG-469** Progress map

- Scope: Track-by-section matrix with not started/queued/running/draft/approved/blocked
- Acceptance: Status derived from actual tasks and approvals; no fake percent

## K44

### Source passage

`docs/lab/cycles/c05_arpeggio_register/report.json` lines 3-42 @feb9b2842c53

```
     3   "bars": 8,
     4   "brief": "c05_arpeggio_register",
     5   "budget": 84,
     6>  "candidates": [
     7>   {
     8>    "fingerprint": "fd853d11f16c33d6f5e1eb493f7a21bf195a16244524956d848ea2f3287d384e",
     9>    "front": 0,
    10>    "id": "c05_arpeggio_register-000",
    11>    "insideAll": true,
    12>    "notes": 128,
    13>    "objectives": [
    14>     1.0,
    15>     1.0
    16>    ],
    17>    "params": {
    18>     "gate": 0.7
    19>    },
    20>    "rank": 1,
    21>    "role": "arpeggio",
    22>    "seed": 1,
    23>    "status": "valid",
    24>    "strategy": "arp_converge",
    25>    "values": [
    26>     1.0,
    27>     0.2833333333333333
    28>    ],
    29>    "version": 1
    30>   },
    31>   {
    32>    "fingerprint": "fd853d11f16c33d6f5e1eb493f7a21bf195a16244524956d848ea2f3287d384e",
    33>    "front": 0,
    34>    "id": "c05_arpeggio_register-001",
    35>    "insideAll": true,
    36>    "notes": 128,
    37>    "objectives": [
    38>     1.0,
    39>     1.0
    40>    ],
    41>    "params": {
    42>     "gate": 0.7
```
[passage cut at 40 lines]

### Candidate items

**A. MG-095** Algorithm discovery lab

- Scope: Define AI-assisted proposal, implementation, fixture generation, batch audition, revision and promotion workflow.
- Acceptance: Example reviewed algorithm progresses through all gates; no runtime unchecked code execution.

**B. RP-210** T1/T2 reports

- Scope: After-T6 item 1: reports of T1 and T2 from released files. Origin/state: new; prep b4. bound 2026-12-10 from alloc-research.md (owner 18:05 'Draft and bind tonight'); steer.md 844e3741f.
- Acceptance: Every figure traced to a released file hash; labels per lane; RT PASS

## K45

### Source passage

`docs/lab/paper/exp/x12_run.py` lines 42-56 @feb9b2842c53

```
    42                  "structured": ["--preset", b["preset"], "--tempo", str(b["tempo"]), "--key", key_arg, "--seed", str(s)],
    43              }
    44              for arm, args in arms.items():
    45>                 base = os.path.join(out, "gen", f"{b['brief_id']}_{arm}_s{s}")
    46>                 os.makedirs(os.path.dirname(base), exist_ok=True)
    47>                 ok, mid, proj, rec = gen(exe, args, base, log)
    48>                 row = {"brief_id": b["brief_id"], "arm": arm, "seed": s, "ok": ok, "rc": rec["rc"],
    49>                        "stderr_tail": rec["stderr_tail"][-200:]}
    50>                 if ok:
    51>                     songs.keep(mid, arm, b["brief_id"], s, command=command_of(rec["argv"]), sources=[proj])
    52>                     sm = summary(load_project(proj))
    53>                     row.update(sm)
    54                      row["mid_sha256"] = sha256(mid)
    55                      row["sat_tempo"] = sm["tempo_bpm"] is not None and abs(sm["tempo_bpm"] - b["tempo"]) <= 1
    56                      row["sat_key"] = sm["key_tonic_pc"] == PC[b["tonic"]] and sm["key_mode"] == b["mode"]
```

### Candidate items

**A. MG-783** E02 plan ablation suite: brief-level adherence and off-target effects

- Scope: Run E02 through the studio CLI (R6-061: `studio reproduce` R6-009, `studio adherence` R6-007, `studio analyze`): full plan vs flat (primary), THEME stripped and REGISTER off (FOLLOW HARMONY is in 0 of 183 recorded plans and the engine-dependency ablation would need an engine change, so neither is run), on three input strata that are never pooled: the R6-004 songs and briefs (primary; their briefs state section count and order; LLM-written, by a Claude Code agent session), the accepted Claude-written MG-286 plans and the accepted Qwen plans (scored against the frozen R6-220 attribute sidecar of their tuning prompts, which state no sections). Primary: brief-level form adherence of the realised song (segment count and order against the brief's section targets, on a notes-only segmentation of the realised notes by the frozen stdlib script scripts/experiments/e02/analysis.py, which ignores the plan's SECTION statements and tags), full minus flat; the flat plan's declared section count is by_construction; realised key (KeyEvidence::NotesOnly) is an off-target equivalence secondary (TOST, margin 0.05); tempo and metre are by_construction checks; other off-target effects (fields the element does not control) by equivalence test; the element-specific drop is a by_construction manipulation check reported as a check. This folds in the former E16 (recorded-plan perturbation); the plan files are read through the R6-220 loader with mgl_sha256 verified
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e02)"` passes; done when the registered analysis of E02 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

**B. MG-674** Brief-constraint re-check gate

- Scope: Before committing a revision re-check every previously satisfied brief constraint (tempo, key, length, sections) with the adherence instrument; when an accepted plan's tempo or metre differs from the brief, record a visible conflict instead of replacing silently. The decision is an explicit, scriptable approval: the API field `acceptPlanValue` (CLI flag `--accept-plan-value <field>` on the studio song commands) accepts the plan value; without it the brief value is kept and the conflict is reported. The decision and its source are recorded in the revision and the run manifest
- Acceptance: A revision that breaks a satisfied constraint is refused with the field named; a plan-vs-brief tempo conflict is reported; with no approval the brief value is kept; a scripted approver in the tests (flag set) gets the plan value and the decision is recorded; no step waits for a person; `ctest --preset windows-msvc-release -R "^(core\.r6_recheck_gate|core\.r6_plan_brief_conflict|core\.r6_plan_brief_scripted_approval)"` passes

