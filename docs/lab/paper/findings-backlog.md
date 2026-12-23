# Findings backlog: research findings for engineering, with dispositions

**Draft for the REV-16 consolidation.** Research, 2026-12-09. This is file 10 of the 11 final paper files planned in
[../research-review-audit/rev06-16-internal-paper-plan.md](../research-review-audit/rev06-16-internal-paper-plan.md)
(section 6.1, row 10). It is the single list of every actionable research finding handed, or still to hand, to
engineering. Nothing here allocates an MG id, edits a plan or ledger, or changes a registration.

## Pins

| What | Commit |
|---|---|
| research/paper (sources read) | 32c168faf |
| origin/round8/integ (`docs/lab/engineering/rounds/round8/round8-plan.md`, MG-1000..MG-1101; cited "r8plan:line") | c4b46f8aa |
| origin/main (`.autonomy/ledger.json` states) | 244efc807 |

## Sources

- [../research-review-audit/rev18-reconciliation.md](../research-review-audit/rev18-reconciliation.md) (111
  recommendations). Only the items that need engineering or the owner are carried here. The paper-side items
  (REV-04, 06, 09, 11, 12 text, 14, 15, 16, 17 and the claim wording rows) are research work, not engineering
  findings. They stay in rev18 and go to `reviews.md`.
- [../research-review-audit/rev10-fidelity-and-oracles.md](../research-review-audit/rev10-fidelity-and-oracles.md)
  ("rev10") and its backlog brief
  [../research-review-audit/rev10-round8-handoff.md](../research-review-audit/rev10-round8-handoff.md) ("handoff";
  briefs 55b47fcd7, owner decisions 1ca16744c).
- [../research-review-audit/rev12-metric-validity.md](../research-review-audit/rev12-metric-validity.md) ("rev12").
- [../research-review-audit/rev15-fixture-scan.md](../research-review-audit/rev15-fixture-scan.md) ("rev15").
- [../research-review-audit/directness-disagreements.md](../research-review-audit/directness-disagreements.md).
- [../round6/paper-code-mismatches.md](../round6/paper-code-mismatches.md) ("mismatches", items 1-28).
- [../round7/baseline-readiness-note.md](../round7/baseline-readiness-note.md) ("baseline").
- [v2/rp031-stage1-commands.md](v2/rp031-stage1-commands.md) and [v2/rp031-report.md](v2/rp031-report.md).
- E41 and E57: `git grep accent_alignment` and `git grep E57` in docs/lab; the E57 row of
  [v2/deviation-log.md](v2/deviation-log.md) (line 36); `specs/889-mg-889-lab-arm-declared-key-check-declared-key-and/trace.md`;
  `docs/lab/engineering/rounds/round6/amendment-queue.md` ("queue").
- [handoff.md](#merged-from-docslabpaperhandoffmd-rp-223-wave-2-2026-12-10) section 5, proposals 1-9 of 2026-12-03 (the plan merges them here). Line numbers of `handoff.md` refer to b3a560b02.
- `git log research/paper --since=2026-12-07 --grep=finding`. Most hits are engineering commits merged into the
  branch. Research findings among them: 5a561c6e2 (corpus loss, FB-066) and c3edfe1a2 (a check that
  `cli.r6_studio_lab_plant_detect_rank` uses development songs and a seed outside the registered rule; no action).
  The engineering-found items in that log (runner-slim `dirty_tree`, 3fe1dc336; the E32 missing route, 20f04eb27;
  the replay `<run_id>-3` folder, afa4a8b96) are engineering's own and are not listed.

Not merged in this draft: `engineering-plan.md` (historical proposals of 2026-12-02). REV-16 decides whether any of
it survives.

## Keys

**Status**
- **H-MG**: handed to engineering, and an MG row covers it (a backlog row on round8/integ, an owner-approved new
  backlog id, or an open id first raised during the experiment work). "Partial" means the row covers only part.
- **H-NR**: handed (message, note or amendment queue), but no current MG row covers it.
- **OD**: owner decision (made or pending).
- **NH**: not yet handed.
- **RO**: research-owned. No engineering hand-off is needed.
- **C**: closed. Handed and fixed on main, or settled by a decision.

**Blocks the 400 USD study**: **Yes** (must land before the study's paid pilot or its protocol freeze, P06);
**Cond.** (blocks only under a stated condition); **Release** (needed for the study's artifact package, not its
runs); **No**.

## Counts

67 findings after deduplication.

| Status | Count | Ids |
|---|---|---|
| H-MG | 15 | FB-001..007, 012, 013, 018, 020..023, 026 |
| H-NR | 5 | FB-019, 028, 029, 030, 032 |
| OD | 6 | FB-008, 027, 031, 035, 040, 041 |
| NH | 9 | FB-011, 014, 015, 016, 017, 024, 025, 033, 034 |
| RO | 6 | FB-009, 010, 036, 037, 038, 039 |
| C | 26 | FB-042..067 |

Block the 400 USD study: **12 Yes** (FB-001..012), **1 Cond.** (FB-031), **4 Release** (FB-033..036). All others No.

## 1. Study instruments (REV-10): oracles, fidelity, controls, safety

### FB-001 SMF note-tuple oracle layer (S-1)
- **Finding.** The study needs note tuples at 480 PPQ with program per track, but the SMF oracle has no track id, no
  PPQ scaling and throws on an unclosed note.
- **Evidence.** rev10:205, :212-221, :328; handoff:50-99 (`tests/oracles/fileformat/smf.h:47-49`,
  `smf.cpp:167-186`).
- **Change.** A tuple layer in `mg_oracle_smf`: integer PPQ scaling with a defect flag, unclosed notes ended and
  flagged, onset half-open regions, channel left out, `--tuples` mode.
- **Acceptance.** Hand cases T1-T8 (handoff:84-93) give the written tuples; the nine planted corrupt files still fail;
  `governance.r6_oracle_smf_parity` stays 23/23.
- **Status.** H-MG: MG-1037 (r8plan:173-175), plus the SMF-level goldens G09, G10, G14, G17 (owner placement,
  handoff:438-457).
- **Placement.** Backlog wave 2, G9. First raised in: engineering master plan.
- **Blocks 400 USD study.** Yes.

### FB-002 Lock and edit-cost oracle, pinned goldens and mutation log (S-2 + S-7)
- **Finding.** No code computes locked-note survival (P, D_lock) or edit cost (E). E06 scores the refusal decision,
  not the resulting notes.
- **Evidence.** rev10:101, :206-207, :226-257, :329, :334; handoff:101-155, :273-293.
- **Change.** New oracle target (multiset tuples, sorted merge), case files G01-G21 pinned by sha256, one planted
  wrong value per case.
- **Acceptance.** The handoff table (handoff:118-135) reproduced exactly; 21 of 21 perturbed runs fail with the field
  named; `governance.oracle_independence` lists the target.
- **Status.** H-MG: MG-1102, owner-approved ("Add MG-1102 and 1103 (Recommended)", handoff:440-442, 1ca16744c). Not
  yet in round8-plan.md at c4b46f8aa.
- **Placement.** Backlog, G11 after MG-1037. First raised in: engineering master plan.
- **Blocks 400 USD study.** Yes.

### FB-003 Product-side P, D_lock, E and round trip (S-3)
- **Finding.** The product has no P, D_lock or E command, so the oracle has nothing to compare with.
- **Evidence.** rev10:208, :330; handoff:156-181.
- **Change.** Product computation in the kit verify step with the same JSON fields, and a field-by-field compare.
- **Acceptance.** Reproduces FB-001 and FB-002 values; 24/24 round-trip tuples equal; a planted D_lock off by one on
  G02 gives exactly one mismatch.
- **Status.** H-MG: MG-1045 (r8plan:207-209), by amendment (handoff:456).
- **Placement.** Backlog wave 2, G10. First raised in: engineering master plan.
- **Blocks 400 USD study.** Yes.

### FB-004 Scope-check oracle (S-4)
- **Finding.** Scope checks need an independent key finder and counting checks. The only third key profile ("as") is
  unverified, and no labeller derives chords from notes.
- **Evidence.** rev10:209, :331; handoff:182-226 (`key_estimate.h:24-29`, `theory_reference.py:38-44`).
- **Change.** Key by a third cited profile (or the weaker R2 case, stated); range, notes per bar, program and bar
  count by counting on tuples.
- **Acceptance.** K1-K5, R1, D1, PR1, B1 (handoff:205-214); each check fails on every pilot base song.
- **Status.** H-MG: MG-1049 (key) and MG-1050 (counting checks) (handoff:450-451). The chord-at-bar check is dropped.
- **Placement.** Backlog wave 2, G11. First raised in: engineering master plan.
- **Blocks 400 USD study.** Yes. See FB-031 for the key profile.

### FB-005 Exact McNemar in the C++ stats oracle (S-5)
- **Finding.** The product and the Python oracle have exact McNemar; `mg_oracle_stats` does not.
- **Evidence.** rev10:210, :332; handoff:227-254 (`experiment_stats.h:213`, `stats.py:72`).
- **Change.** Exact binomial enumeration on the discordant counts.
- **Acceptance.** b=8, c=1 two-sided p = 0.0390625; one-sided 0.01953125; b=6, c=0 p = 0.03125; b=c=5 p = 1;
  b=-1 refused.
- **Status.** H-MG: MG-1047 (r8plan:217-219; handoff:452).
- **Placement.** Backlog wave 2, G11. Before P06. First raised in: engineering master plan.
- **Blocks 400 USD study.** Yes.

### FB-006 Per-arm fidelity fields and checker (S-8)
- **Finding.** Records cannot show that an arm got its treatment: no lock-table hash, request-template hash or
  endpoint host. Tool arms record `tool_calls` but no metric reports use.
- **Evidence.** rev10:136, :184-187, :259-276, :335; handoff:294-340.
- **Change.** Add `lock_table_sha256`, `request_template_sha256`, `endpoint_host`, `provider_calls`,
  `output_sha256`, `base_sha256` and the three model ids; a rules-file checker.
- **Acceptance.** The ten planted records of handoff:318-330 give the listed verdicts; a failure never removes a cell
  from ITT.
- **Status.** H-MG: MG-1044 (r8plan:203-205), cross-referenced with MG-1078 (handoff:453).
- **Placement.** Backlog wave 2, G10. First raised in: engineering master plan.
- **Blocks 400 USD study.** Yes.

### FB-007 Negative and positive controls (S-10)
- **Finding.** No generator exists for the controls N1-N4 and P1-P3 that show the scorer is not 1 by construction.
- **Evidence.** rev10:278-290, :337; handoff:355-385.
- **Change.** A 0 USD generator per dev brief; expected values written by research first.
- **Acceptance.** The values at handoff:371-377 (for example N3 k = 1, 2, 5 gives P = 19/20, 18/20, 15/20).
- **Status.** H-MG: MG-1103, owner-approved, N1 and N3 first, P1 after MG-1059 (handoff:440-442). Not yet in
  round8-plan.md.
- **Placement.** Backlog, after MG-1102; P1 after MG-1059 (r8plan:271-273). First raised in: engineering master plan.
- **Blocks 400 USD study.** Yes.

### FB-008 Primary analysis on oracle values (S-11 item 6)
- **Finding.** The protocol must say which side, oracle or product, gives the primary values.
- **Evidence.** rev10:304-305, :338; handoff:347-352.
- **Change.** Research recommends the oracle values as primary, with product values beside them.
- **Acceptance.** A recorded owner or P08 reviewer decision in the protocol.
- **Status.** OD (pending; owner or P08 reviewer).
- **Placement.** Study protocol, P06/P08.
- **Blocks 400 USD study.** Yes.

### FB-009 Hand goldens and oracle spec review (S-6)
- **Finding.** The goldens need hand-computed values. Two case defects are known: G10 cannot occur at 96 PPQ
  (480/96 = 5), and G08 needs P = 1/2.
- **Evidence.** rev10:243, :333; handoff:60-64, :137-138, :255-272.
- **Change.** Research writes the case file (G01-G21, T1-T8, K1-K5, McNemar), restates G10 at 384 PPQ, and a second
  pass rechecks at least 5 cases.
- **Acceptance.** Every case has a derivation line; the second pass agrees; the file is pinned by sha256.
- **Status.** RO (handoff:454).
- **Placement.** Research, before FB-001, FB-002, FB-004 implement.
- **Blocks 400 USD study.** Yes.

### FB-010 Fidelity rules and acceptance rule in the protocol (S-9, S-11 text)
- **Finding.** The fidelity pass rules and the oracle-product agreement rule exist only in rev10.
- **Evidence.** rev10:259-276, :292-311, :336, :338; handoff:341-354.
- **Change.** Research writes both into the protocol, keyed on mechanisms, mapped to the final arm names.
- **Acceptance.** Every arm has a rule naming its record field; the protocol names the oracle targets and the FB-002
  fixture sha256.
- **Status.** RO.
- **Placement.** Research, P04-P06.
- **Blocks 400 USD study.** Yes.

### FB-011 Seeded, interleaved arm order
- **Finding.** `bench` runs arms A and B in its own loop and other arms are separate commands, so provider drift is
  confounded with arm (in RP-031, arm C always ran last).
- **Evidence.** v2/rp031-report.md:277-278; rev10:171; rev10:261-263 (the study's global check expects arm order
  derived from the master seed).
- **Change.** The study harness runs arms per brief in a seeded permutation and records it.
- **Acceptance.** For a fixed master seed, the recorded order per brief equals the precomputed permutation; a planted
  swapped order fails the fidelity checker.
- **Status.** NH. No row names it; MG-1043 (operation registry) or MG-1044 could hold it.
- **Placement.** Backlog kit (G10), with FB-006. First raised in: engineering master plan.
- **Blocks 400 USD study.** Yes.

### FB-012 Real dry-run for `real_validation fullsong`
- **Finding.** `fullsong` has no dry-run. A "priced dry run" sent real requests (1.451910 USD, 2 uncertain).
- **Evidence.** v2/deviation-log.md:101; deviations.md item 25; r8plan:357 (`real_validation :1967`).
- **Change.** A real dry-run with a transport spy, and an authorization record.
- **Acceptance.** A dry-run counts 0 sends on the spy; R8F39-AC01, AC04.
- **Status.** H-MG: MG-1078 (r8plan:355-357).
- **Placement.** Backlog wave 4, G18, start X06. First raised in: engineering master plan.
- **Blocks 400 USD study.** Yes (no-send probe before any paid call).

## 2. Build, provenance and reproduction

### FB-013 Byte-reproducible build
- **Finding.** A same-machine rebuild of the freeze matched 1 of 8 binaries. The bin-root bytes are the only identity
  of what ran.
- **Evidence.** baseline:140-152, :156 (/Brepro already set, `cmake/MidiGenesisCompilerFlags.cmake:28, 50, 52`).
- **Change.** Remove path and timestamp embedding (/d1trimfile, /PDBALTPATH, -ffile-prefix-map, resource stamps).
- **Acceptance.** Two clean builds in different folders give a byte-equal "sha256 size path" release manifest,
  checked in CI.
- **Status.** H-MG: MG-1012 (r8plan:61-63). Its master-plan AC is still to be added.
- **Placement.** Backlog wave 1, G3. First raised in: engineering master plan.
- **Blocks 400 USD study.** No. Fallback: hash and keep the bin-root, as in RC1.

### FB-014 Evidence record: hash the whole release folder and record the Qt version
- **Finding.** The record hashes 8 tools but not the other programs and DLLs in the release folder, and its "qt" field
  is a flag, not a version. Research added a manual manifest and Qt listing.
- **Evidence.** baseline:79-83, :124-125, :153-156; cddd8b152 (46-file manifest).
- **Change.** The record lists every file in the release folder with sha256, and the Qt version string.
- **Acceptance.** On the freeze tree the record's file list equals the 46-file manifest; "qt" reads 6.11.1; a planted
  changed DLL is refused.
- **Status.** NH for the record fields. MG-1012 covers a release-folder manifest in CI, not the evidence record.
- **Placement.** Backlog (F41 release checklist or F46 kit records). First raised in: engineering master plan.
- **Blocks 400 USD study.** No (manual manifest and Qt listing work).

### FB-015 Index re-check command
- **Finding.** No studio or mg_evidence command re-checks the `index.csv` sha256 values on the frozen build; research
  used `cmake -E sha256sum` per file.
- **Evidence.** v2/rp031-stage1-commands.md:242-243.
- **Change.** A command that verifies every `index.csv` row against the file on disk.
- **Acceptance.** Clean index passes; a planted changed file and a missing file are each reported by path.
- **Status.** NH. MG-1044 ("artifact integrity", r8plan:203-205) may cover it but does not name it.
- **Placement.** Backlog kit, G10. First raised in: engineering master plan.
- **Blocks 400 USD study.** No.

### FB-016 Independent-host reproduction for the new study
- **Finding.** RC1 is same-machine repeatable only. Independent-host reproduction (Tracks A and B) moved to the new
  study.
- **Evidence.** rev18-reconciliation.md:61 (REV-13), :260 (open item 13, owner Engineering).
- **Change.** A reproduction run of the study build on a second host, with the comparison rules of
  `reproduction-rules.md`.
- **Acceptance.** The second host reproduces the study's integer outputs and decisions; differences are listed.
- **Status.** NH as a row. Related: MG-1012 (FB-013), MG-1094 platform matrix (r8plan:425-427).
- **Placement.** Backlog qualification or the study plan. First raised in: engineering master plan.
- **Blocks 400 USD study.** No (it limits the claim).

### FB-017 Remaining C math-library calls in generators
- **Finding.** Portable sin, cos, log and Box-Muller cover the Gaussian sampler and four chaotic engines only. Other
  generator files still call the C library.
- **Evidence.** mismatches:262-266 (b9fd5893).
- **Change.** Route the remaining transcendental calls through the portable module.
- **Acceptance.** A census finds no C-library transcendental call in src/generators outside the portable module;
  goldens unchanged or re-pinned with a version bump.
- **Status.** NH (remainder of mismatch 28).
- **Placement.** Backlog (F40 platform work) or later. First raised in: engineering master plan.
- **Blocks 400 USD study.** No (one platform of record).

## 3. Runtime and tests

### FB-018 Final turn without tools at the tool-loop limit
- **Finding.** RP-031 arm B hit `tool.loop_limit` in 6 of 6 stage-1 cells at `--tool-iterations 2`. The loop ends
  with no final answer.
- **Evidence.** v2/rp031-stage1-commands.md:232-234; v2/rp031-report.md:279-280; `src/ai/toolloop.cpp:66`, `:190`
  (r8plan:459).
- **Change.** At the limit, send one request with tools withheld, cost reserved first, journaled, never resent.
- **Acceptance.** MG-1101 tests (1)-(5): one tools-withheld request; valid answer accepted; invalid outcome with no
  further request; reserve shortfall refused before send; no resend after a crash.
- **Status.** H-MG: MG-1101 (r8plan:457-459, "spec item from the RP-031 A+B research finding"). Changing RC1 arm B
  is an owner decision, not made.
- **Placement.** Backlog wave 4, G18, start X06, never on the frozen build. First raised in: engineering master plan.
- **Blocks 400 USD study.** No (the study arms use no tool loop).

### FB-019 New runner speed and the runner_slim flake
- **Finding.** The new runner is about 2.5x to 2.7x slower than the old one, and `research.r7_runner_slim` failed once on its
  2x rule under -j 24.
- **Evidence.** baseline:45-46; e07760e56 (RUN_SERIAL; 677 s against 337 s, rerun passed).
- **Change.** Bring `mg_evidence run` within 2x of the old runner without RUN_SERIAL.
- **Acceptance.** `research.r7_runner_slim` passes SC-006 under -j 24 on the first attempt, three gates running.
- **Status.** H-NR. N4 placed it in the reengineering backlog and it is on the post-experiments sweep; no round8-plan row names it.
- **Placement.** Backlog (F27 timing, MG-1008/1009) or the sweep. First raised in: engineering master plan.
- **Blocks 400 USD study.** No.

### FB-020 `core.redaction_long_input` near the CI time limit
- **Finding.** The test took 530.75 s on one CI run and timed out at 600 s on the freeze candidate; locally 0.11 s.
- **Evidence.** baseline:95-100.
- **Change.** Replace the slow regex redaction.
- **Acceptance.** R8F10-AC02, AC03, AC05; the test runs well under its limit on the hosted runner.
- **Status.** H-MG: MG-1031 ("fixes the slow core.redaction_long_input", r8plan:145-147).
- **Placement.** Backlog wave 2, G7. First raised in: engineering master plan.
- **Blocks 400 USD study.** No.

### FB-021 MG-965 amendment 003 wording
- **Finding.** Amendment 003 said studio.py stays byte-unchanged before MG-769; it changed afterwards (generated api
  block only).
- **Evidence.** baseline:35-39 (fa57165b3).
- **Change.** A wording note on MG-965.
- **Acceptance.** The note exists and names fa57165b3.
- **Status.** H-MG partial: MG-1082 reconciles MG-965's state (r8plan:371-373); the wording note itself is not
  confirmed.
- **Placement.** Backlog wave 4, G18. First raised in: engineering master plan.
- **Blocks 400 USD study.** No.

## 4. Metrics (REV-12, E41)

### FB-022 `rhythm.accent_alignment` velocity declaration
- **Finding.** The relation table declares accent_alignment near-invariant to velocity x0.82 (tolerance 0.05), but its
  formula scales with velocity, and X6 found 13 of 24 pieces moved more than 0.05.
- **Evidence.** rev12:100-102, :169-171, :445; `src/analysis/metric_relations_data.cpp:121`;
  experiments.md:115, :122-126; handoff.md:116-118.
- **Change.** Declare it a known change under velocity scaling (or normalise the formula), fix the card text, add a
  declaration check.
- **Acceptance.** Either at least 90% of the 24 X6 pieces change by at most 0.05, or the metric is declared
  velocity-dependent with its direction; a planted contradictory declaration is flagged.
- **Status.** H-MG: MG-1058 (r8plan:265-267), after the E41 run and its window.
- **Placement.** Backlog wave 3, G13. First raised in: engineering master plan.
- **Blocks 400 USD study.** No.

### FB-023 Review of the relation table against the formulas
- **Finding.** Key-relative invariance assumes the key and chord map move with the notes; most sub-beat and
  section-reorder cells are undeclared.
- **Evidence.** rev12:84-104, :445-447.
- **Change.** Review every cell against its formula before E41-style checks; state the chord-map condition.
- **Acceptance.** Every cell is declared or carries a reason for undeclared; key-relative cells name their condition.
- **Status.** H-MG partial: MG-1058's "relation declaration check" (r8plan:267). A full review is not named.
- **Placement.** Backlog wave 3, G13. First raised in: engineering master plan.
- **Blocks 400 USD study.** No.

### FB-024 Two melody-line rules
- **Finding.** Baseline, interval and song metrics use the MG-617 line; form, development and expressive use "Lead
  track, else highest mean pitch".
- **Evidence.** rev12:139, :347, :448-450.
- **Change.** One melody-line function for all families, or a recorded rule per metric plus a divergence measure.
- **Acceptance.** On the dev set, report the share of songs where the lines differ and the metric deltas; after the
  change all families read the same line.
- **Status.** NH.
- **Placement.** Backlog (F13 metrics group) or later. First raised in: engineering master plan.
- **Blocks 400 USD study.** No.

### FB-025 Metric inputs lost in SMF
- **Finding.** Chord-map, motif, planned-energy and role metrics lose or change their input after SMF re-import.
  Planned energy and tension come back as the default 0.5, not as unknown.
- **Evidence.** rev12:52-80 (table; `include/midigenesis/core/score.h:73-74`, `src/midi/smf.cpp:438-450`), :442-444.
- **Change.** Mark such metrics not_estimable after import, and add a per-metric "input survives SMF" field.
- **Acceptance.** A per-metric before/after-SMF table on dev fixtures with roles held fixed; energy-arc metrics
  return unknown on a re-imported file.
- **Status.** NH. E64 (MG-818) treats the first crossing as described format loss only.
- **Placement.** Backlog (F13 metrics group) or later. First raised in: engineering master plan.
- **Blocks 400 USD study.** No (the study scores notes through the oracle).

### FB-026 Metric cards: construct, confidence and evidence status
- **Finding.** The construct field restates the formula; confidence is a sample-size ramp, not reliability; about 116
  of 124 metrics have no construct-sensitivity evidence.
- **Evidence.** rev12:33-39, :437-438, :453-454.
- **Change.** Cards state what confidence means, carry per-metric seed reliability (E09) and the evidence source or
  "none".
- **Acceptance.** Every card shows evidence status and a reliability source or "none".
- **Status.** H-MG partial: MG-807 (first raised during the experiment work, pending; it waits on E41, E43, E44, and E43 is sealed).
- **Placement.** MG-807 after the RC1 runs.
- **Blocks 400 USD study.** No.

### FB-027 Metric-validity study scope
- **Finding.** No metric has outside reference material, a strong-optimiser gaming test, listener evidence or graded
  construct sensitivity (E43 is not run).
- **Evidence.** rev12:437-441, :451-452, :455-456; rev18-reconciliation.md:236 (priority 7-5).
- **Change.** A study design item, not a code change. The blind listening packet is MG-1045.
- **Acceptance.** The candidate-study register states whether each gap is in or out of the 400 USD study.
- **Status.** OD (study scope, G6).
- **Placement.** Candidate-study register (REV-14).
- **Blocks 400 USD study.** No.

## 5. Product findings from E57, E31 and X2

### FB-028 Minor-key plan realised with a raised third (E57, P001, seed 2026)
- **Finding.** Arms A1 and A2 declare D minor but sound F# above F; the raised third enters in the plan-to-MGL
  realisation (`viaMgl`), not in refinement.
- **Evidence.** v2/deviation-log.md:36; `specs/889-.../trace.md:17-22`; queue:9-24.
- **Change.** The realisation keeps the declared mode; the raised degree only where the plan asks for it.
- **Acceptance.** `cli.r6_lab_arm_minor_mode`: A1 and A2 for P001 seed 2026 have F# below 1% of duration, and stored
  and notes-only keys read D minor.
- **Status.** H-NR. Traced by MG-889 (pass); deferred by the PM to the platform and tooling work (queue:158-159); MG-1108, recorded pass.
- **Placement.** A new backlog id after X06.
- **Blocks 400 USD study.** No.

### FB-029 Notes-only key estimate on third-poor material
- **Finding.** With almost no third, the notes-only estimate picks D major on D-minor-consistent notes (margin 0.066),
  so E57 overcounts mode misses.
- **Evidence.** `specs/889-.../trace.md:23-27`; queue:26-41, :160-161.
- **Change.** Report tied or undecided when the third degrees carry less than a stated share.
- **Acceptance.** A D/A drone with 2% F returns undecided with tonic D; MG-736 fixtures keep their verdicts.
- **Status.** H-NR. Deferred by the PM (must not land before the freeze); no backlog row. FB-004's K4 case tests the
  same edge in the oracle.
- **Placement.** A new backlog id after X06.
- **Blocks 400 USD study.** No.

### FB-030 Album motif links and album record (E31)
- **Finding.** No command measures cross-track motif links against chance and `studio auto album` writes no album
  record, so E31's primary is not_estimable; arms B and C are identical by construction.
- **Evidence.** rev10:82; queue:75-90, :167.
- **Change.** `studio album links` with a stated null, and an album record from `auto album`.
- **Acceptance.** On dev fixtures, link rate, chance rate and difference are reported, byte-identical on repeat.
- **Status.** H-NR. Deferred by the PM to the platform and tooling work; no backlog row.
- **Placement.** Feature backlog, later (album work is secondary, rev18 priority 7-7).
- **Blocks 400 USD study.** No.

### FB-031 Verified third key profile (`as`) and estimator accuracy
- **Finding.** E52 measures estimator accuracy without the `as` arm, and the study's key scope check needs a third
  profile for a strong R2 case.
- **Evidence.** mismatches:211-213; MG-876 "blocked" (origin/main ledger); handoff:186-196.
- **Change.** Verify the `as` profile values against its source, or accept the weaker R2 case.
- **Acceptance.** Published worked examples (G21/K5) reproduce; or the protocol states the weaker R2 case.
- **Status.** OD (owner: "Defer past Round 6").
- **Placement.** Owner, before P06.
- **Blocks 400 USD study.** Cond.: only if the protocol requires the strong R2 case for the key check.

### FB-032 Prose genre followed or announced (X2)
- **Finding.** 18 of 24 prose briefs naming a genre silently became progressive_trance.
- **Evidence.** handoff.md:92-96.
- **Change.** Follow the requested genre, or print a fallback notice naming requested and used presets.
- **Acceptance.** On the X2 prose briefs at seeds 1-3, the requested preset in at least 66 of 72; 0 silent fallbacks.
- **Status.** H-NR. The key and tempo part is fixed (1fe09d72, FB-063). The genre part is not traced to a row; E65
  (MG-819) measures silent substitution.
- **Placement.** Check the E65 result, then a new id if still silent.
- **Blocks 400 USD study.** No.

## 6. Release package (REV-15)

### FB-033 W3C licence line for `xml.xsd`
- **Finding.** `tests/fixtures/musicxml/xsd-4.0/xml.xsd` is under the W3C Software and Document License (2023), but
  `SOURCE.md` does not say so.
- **Evidence.** rev15:170-184, :194.
- **Change.** Add the licence name, URL and W3C short notice to `SOURCE.md`; ship the line in any package.
- **Acceptance.** `SOURCE.md` carries the line; the package manifest lists it.
- **Status.** NH. MG-1094 ("license rerun", r8plan:425-427) may cover it but does not name it.
- **Placement.** Engineering chore or MG-1094.
- **Blocks 400 USD study.** Release.

### FB-034 Note on the synthetic Qt documentation stubs
- **Finding.** `tests/repo_check/r6-281/qt-docs` holds project-written stand-ins; no FDL notice is needed, but nothing
  says they are synthetic.
- **Evidence.** rev15:154-168, :195.
- **Change.** Optional one-line README in that folder.
- **Acceptance.** The README exists and says the pages are synthetic stand-ins.
- **Status.** NH (optional).
- **Placement.** Engineering chore.
- **Blocks 400 USD study.** Release (optional).

### FB-035 Owner handle in repository URLs
- **Finding.** 59 lines in 24 files carry the owner's GitHub handle; fine for an open package, not for double-blind.
- **Evidence.** rev15:134-138, :192-193.
- **Change.** Anonymize only if the study is submitted double-blind.
- **Acceptance.** The owner's choice is recorded in the study's release plan.
- **Status.** OD. Not needed for the internal RC1 paper (never submitted).
- **Placement.** Owner, at the study's release.
- **Blocks 400 USD study.** Release.

### FB-036 Machine paths in docs/lab
- **Finding.** 1389 `C:/GIT/...` lines in 136 files (and 23 `C:\GIT\...` lines) show the folder layout and private
  folder names.
- **Evidence.** rev15:98-123, :188-191.
- **Change.** Rewrite to repository-relative paths at copy time, or leave the files out.
- **Acceptance.** The package has 0 such lines (copy-time rules in `paper-package-manifest.md`, c758d0b28).
- **Status.** RO (docs/lab is research-owned; tests hold 3 synthetic lines only).
- **Placement.** Research, at packaging.
- **Blocks 400 USD study.** Release.

## 7. Research-owned and owner items from the sources

### FB-037 Tool use in the RC1 tools arms
- **Finding.** E56, E57 and paid arm B record `tool_calls` per cell, but no registered metric reports it; the label
  means tools were offered, not used.
- **Evidence.** rev10:136-137, :155, :184-187.
- **Change.** A descriptive, unregistered count per cell (rev10 RC1-2, RC1-3), labelled as such.
- **Acceptance.** The internal paper reports the share of tools cells with at least one call, or a disclosure line.
- **Status.** RO.
- **Placement.** Research, closeout.
- **Blocks 400 USD study.** No.

### FB-038 E57 claude-tools has no seed-2026 cells
- **Finding.** After X38 the claude-tools arm exists at seed 7 only, so the seed-2026 primary has no tools cells and
  arm denominators differ.
- **Evidence.** rev10:137; v2/deviation-log.md:101; rev04-x8-disclosure.md:196.
- **Change.** Disclosure only.
- **Acceptance.** The E57 fill sheet states it.
- **Status.** RO.
- **Placement.** Research, REV-11 fill.
- **Blocks 400 USD study.** No.

### FB-039 Directness of two uncounted links
- **Finding.** RetryBench (C12-R3) is marked direct in the JSON but is indirect by REV-02's rule; MOODS (C07-R3) leans
  indirect. No count changes.
- **Evidence.** directness-disagreements.md:29-31, :45.
- **Change.** Set both to indirect with a `directness_scope` note.
- **Acceptance.** Register still 392 counted links, 317 works, 196 indirect.
- **Status.** RO.
- **Placement.** Research, optional tidy-up.
- **Blocks 400 USD study.** No.

### FB-040 Empty `neto2026.pdf` in MG-doc
- **Finding.** The private PDF copy of one source is empty.
- **Evidence.** rev18-reconciliation.md:49 (REV-01 row), :263.
- **Change.** The file is marked unavailable and is not replaced.
- **Acceptance.** No record or paper text cites it.
- **Status.** Done: owner decision of 2026-12-12, about 13:05 EST (RP-757).
- **Placement.** Owner.
- **Blocks 400 USD study.** No.

### FB-041 Narrowed literature-audit scope
- **Finding.** The full-text audit covers counted and contrary links, not all 807 PDFs; that scope needs owner
  acceptance.
- **Evidence.** rev18-reconciliation.md:224 (10.5-6), :252.
- **Change.** Owner accepts the narrower scope or restarts the REV work.
- **Acceptance.** A recorded owner decision.
- **Status.** OD (pending).
- **Placement.** Owner, through the PM.
- **Blocks 400 USD study.** No.

## 8. Closed findings

Each was handed and is fixed on main, recorded pass, or settled. "m" = mismatches item; "H" = handoff.md proposal.
Merged duplicates are listed in one row.

| Id | Finding | Evidence | Change made | Acceptance (test or record) | Status | Placement |
|---|---|---|---|---|---|---|
| FB-042 | Locked chord symbols cannot be checked from SMF (no chord map in the file) (S-12) | rev10:222-224, :339; handoff:386-418 | Owner chose option B: no export change; the locked-chord count stays product-only, labelled "not independently checked" | Decision text, handoff:443-445 (1ca16744c) | C (OD made) | Study protocol |
| FB-043 | Album palette and signature stored but never checked; one arc template; no duplication screen (m1) | mismatches:10-15 | Album checks, arc baseline, selectable templates, duplication screen | MG-695 pass | C | MG-644 onward |
| FB-044 | Uncertain requests resent (5xx, timeouts), also below the application layer (m2, m26) | mismatches:16-25, :245-252 | Send once and hold; one-shot upload body | dde52f17; 185e8261b (test with a 401 control) | C | MG-612 onward |
| FB-045 | Connect picks the newest Opus; no requested-vs-served check (m3) | mismatches:26-32 | Optional pinned model, `connect.pinned_unavailable`, `requested_model` in audit | dde52f17 | C | MG-612 onward |
| FB-046 | Default audit stores hashes, not text (m4) | mismatches:33-41 | Field lists in `audit.h` and the privacy guide | `docs.audit_fields` (791e516d) | C | MG-612..643 |
| FB-047 | Genre tempo ranges hard in the specialist (m5) | mismatches:42-50 | Soft ranges everywhere (`gen::softRangePenalty`) | 4f7b94c6; MG-215 spec wording left, moot once specs/ folders go (MG-1086) | C | MG-612..643 |
| FB-048 | Ranking is score-first; composite hides the trade-off set (m6, H8) | mismatches:51-60; handoff.md:125-128 | Docs and `kRankingOrder`; one unknown policy, Chebyshev ranker | 6bb94756; MG-647 pass | C | MG-612 onward |
| FB-049 | Section locks checked metadata, not notes; whole-score edits passed; no false-refusal measure (m7, m20, H7) | mismatches:61-67, :173-179; handoff.md:119-124 | `lockViolations` checks notes, CCs, chords in locked bars | 027ec269 (exit 7, `ws.service.locked`); E06 and E60 measure refusals | C | MG-612..643 |
| FB-050 | Engine version per workspace, not per revision; originality screen library-only, no threshold or detector id (m8) | mismatches:68-75 | Schema 9 `engine_version` per revision; `studio screen` with detector, version, threshold, provenance label | 99d77469; MG-669 pass | C | MG-612 onward |
| FB-051 | Tool results not redacted; track names leak; no loopback-bind check (m9, m21) | mismatches:76-82, :180-187 | `SongScopedProvider` aliasing and caps; bind-address check | 6a3fe843; MG-660 pass | C | MG-612 onward |
| FB-052 | MusicXML drops tempo and key changes; SMF v2 rewrites overlaps silently; decompile drops overlaps; engines emit overlaps (m10, m25, H2) | mismatches:83-93, :239-243; handoff.md:97-102 | Exports and reports what they cannot write; overlap report; overflow lanes | 99d77469; 2894e557; f75e3cb3 (X8 rerun lost 0) | C | MG-612 onward |
| FB-053 | Adherence reachable only from tests; scored declared key; estimator reads the chord map; plan TEMPO/METER replace the brief (m11, m22) | mismatches:97-108, :191-213 | `midigenesis adherence`, `evaluate.adherence`; `KeyEvidence::NotesOnly`; announced divergence | b95cdac8; c6c4fc05 (accuracy: E52; `as` profile: FB-031) | C | MG-612..643 |
| FB-054 | Revision loop is seeded regeneration; critic ignores constraints; no product route (m12) | mismatches:109-120 | Docs; `midigenesis_ws compose` route | 184cb886; c6c4fc05 (the reviser stays seeded regeneration, a stated limitation) | C | MG-612..643 |
| FB-055 | `analyze` reported 39 metrics; `campaign` unguarded; four unknown-value rules (m13, H3) | mismatches:121-126; handoff.md:103-106 | `analyze --all`; campaign guards; one unknown policy | c68c9b4d; MG-671 pass; MG-647 pass | C | MG-612 onward |
| FB-056 | TENSION and CADENCE stored but not realised (m14) | mismatches:127-135 | Engines realise both | `mgl_tension_cadence_check` (5189a7a7); c9b11ec8 | C | MG-612..643 |
| FB-057 | `density` silently truncated; energy dead zone 0-0.5; untyped parameters (m15, H4, H5) | mismatches:136-139; handoff.md:107-115 | `mgl.sem.param_truncated` warning; parameter integrity; section ENERGY velocity ramp | c68c9b4d; MG-653 pass; MG-894 pass (E03 measures the response) | C | MG-612 onward |
| FB-058 | Artifact manifest had no compiler version (m16) | mismatches:140-144 | The RC1 freeze records MSVC 19.51.36260.0 | baseline:114-121 (historical X1-X8 stays "not recorded", a manuscript note) | C | RC1 freeze |
| FB-059 | MG-612..643 code merged but not gated (m17) | mismatches:145-147 | MG-612..643 recorded 32/32 | Ledger (CLAUDE.md scope line) | C | MG-612..643 |
| FB-060 | No per-call latency record (m18) | mismatches:151-165 | Audit format 2: `latency_ms`, `stop_reason_raw` | 791e516d | C | MG-612..643 |
| FB-061 | "Empirical probes" not shipped (m19) | mismatches:166-172 | Capability checks labelled declared, never probed | dde52f17 | C | MG-612 onward |
| FB-062 | No single grammar of MGL; reference missed BPM, CLEAR, LOCK, TENSION (m23) | mismatches:214-232 | `docs/mgl/grammar.md` for 53 keywords; generated reference completed | `docs.mgl_grammar_complete` (a68a277c); c68c9b4d | C | MG-612..643 |
| FB-063 | Offline parser read 18 of 30 keys; few tempo phrasings; silent defaults (m24) | mismatches:233-238 | Keys 30/30, tempi read, defaults announced | 1fe09d72 | C | MG-612..643 |
| FB-064 | Fixture hashes failed on CRLF checkouts; X1 kept booleans (m27) | mismatches:254-260 | `.gitattributes` eol=lf; `regression.x1_census` with a negative test | abe6b4e4 | C | MG-644 onward |
| FB-065 | Gaussian sampler and chaotic engines used the C math library (m28) | mismatches:262-266 | Portable sin, cos, log, Box-Muller | `core.portable_math` (b9fd5893); remainder is FB-017 | C | MG-644 onward |
| FB-066 | Raw MG-286, MG-375, MG-642 and MG-201 corpus missing on disk | 5a561c6e2 (reported to PM and lead) | Owner: regenerate (X38, a new sample); MG-201 restored from fixture | v2/deviation-log.md:58, :101 | C (OD made) | RC1 window |
| FB-067 | LLM arms blocked without a cap (H9) | handoff.md:129-133 | Owner caps; X38, E56, E57, RP-031 and the paid supplement in the RC1 window; the 400 USD study follows | Owner budgets 2026-12-07; OD-R8-8 | C (OD made) | RC1, then the 400 USD study |

## 9. Findings not yet handed to engineering

FB-011 (seeded arm order), FB-014 (record fields), FB-015 (index re-check), FB-016 (independent-host
reproduction), FB-017 (remaining C math calls), FB-024 (melody-line rules), FB-025 (SMF-lost metric inputs),
FB-033 (xml.xsd licence line), FB-034 (qt-docs note). FB-011 blocks the 400 USD study; FB-033 and FB-034 are needed
for its release package.

Handed but with no current row (re-hand at the next amendment window): FB-019, FB-028, FB-029, FB-030, FB-032.

## 10. Updates after this draft (research lead, 2026-12-09 evening)

- **FB-039 is closed.** RetryBench and MOODS were set to indirect, and 45 uncounted links were rated, with no count
  change (7e01158d3).
- **FB-031 is partly settled.** The `as` profile in theory_reference.py matches Albrecht-Shanahan (2013) in all 24
  weights, checked against two independent code reproductions that cite the paper. The paper's own table was not
  reachable. The computed G21d case gives D minor under AS and D major under KK (g21d-key-profile.md, 06a54d5ad).
  Marking the profile verified is engineering's call.
- **FB-033 was handed** to engineering through the PM (xml.xsd W3C notice). Its status is H-NR until a row or chore
  names it.
- **FB-068 (new, H-NR, handed through the PM).** The notes-only key verdict passes C major on empty or flat input:
  key_estimate.cpp:113-127 returns the legacy C major with confidence 0, and brief_adherence.cpp:717-739 emits it
  with no `defined` check. It feeds 8 RC1 primaries and CS-1's key scope check. Change: verdicts read `defined` and
  report undefined, never met. Acceptance: an empty song with a C major target gives key_met null. RP-031 has a
  pre-analysis sensitivity row (dd710290c). Blocks the 400 USD study: Yes, via the key scope check.
- **FB-069 (new, H-NR, handed through the PM).** Two different "composites": E09 and E11's 4-metric fitness mean
  versus E10 and E59's weight-profile composite. Three of the four fitness metrics were found gameable in MG-287/X6.
  The weight-profile composite shifts meaning on SMF input. See rev12-construct-checks.md. Disclose in the RC1 fills.
- **The S-9 and S-11 protocol clauses** are written (1daa3f7c2). FB-008 stays an owner decision.
- **REV-12 placements (owner, PM session, 2026-12-09 evening, verbatim: "Add all three (Recommended)").**
  - FB-068 goes to MG-1054 (an undefined key verdict is never met; the modal tonic is checked), with the matching
    oracle case in MG-1049.
  - FB-069 goes to the new MG-1104 (distinct composite names, the old name refused with a pointer, and a planted gaming
    case).
  - FB-025 goes to the new MG-1105 (unknown units reported; energy_arc_fit and role_separation become undefined with a
    reason).
  - The E41 velocity and zero-weight syncopation items go to MG-1058.
  - The independent baseline-metric port goes to the new MG-1106 (G11, under R1-R7). Research supplies its rules and
    goldens.
  - The RC1 disclosures stay with research.
- **Backlog placements (PM, 2026-12-09 evening; owner approved the two new ids, verbatim: "Add both (Recommended)").**
  - FB-011 → MG-1043 and MG-1044, pulled forward. MG-1043's bench mode records and enforces the seeded interleaved
    order. MG-1044's fidelity checker gets the planted-swap failure.
  - FB-014 → MG-1012. FB-015 → MG-1044. FB-016 → MG-1097. FB-017 → MG-1094. FB-019 → MG-1009. FB-025 → MG-1105.
    FB-029 → MG-1054 and MG-1049. FB-034 → MG-1094.
  - FB-024 → the new MG-1107 (one melody-line rule).
  - FB-028 → the new MG-1108 (viaMgl keeps the mode; after X06).
  - FB-030 stays in the backlog for later work. FB-032 waits for the E65 result.
  - Round 8 then had 109 ids.
- **MG-1106 input fixed (PM, 2026-12-09 evening).** 3c4062bd6 is the specify input: 73 goldens and 73 planted rows,
  with research's tolerances. The doc-versus-code decisions are owned as follows, each settled at that feature's
  clarify step with research reviewing:
  - MG-1105 takes D1, D2, D3, D4, D7, D8 and D9. D2 also informs MG-1107. MG-1105 moves the C_W weights into a
    typed source outside the code, to meet R5.
  - MG-1054, with the MG-1049 oracle case, takes D5 and D6.
  - The R7 rulings are confirmed at MG-1106's review.
  - Value changes visible in RC1 land only at X06, with a version bump where goldens change.

## 11. Findings of 2026-12-09 night (research lead)

Sources, all committed on research/paper under `docs/lab/research-review-audit/`: t4-refusal-code-check.md (f7dbb4411),
design-gap-routes.md (d00a009aa, aligned in f7dbb4411), option3-400-redteam.md (git history, 315f27e97) and its dispositions in
option3-400-proposal.md (a75175bcc), rc1-supplement-spend-plan.md (943095e2f), rc1-disclosure-register.md
(12cb97f8d), r14-brief-authoring.md and r14-example-validation.md (ff1444ba3), rc1-fill-fixes.md (80cbdef5a),
discordance-yield.md (4af3bc467), study400-funding-triggers.md (aa9786350) and its amendment 001 (35c4038c3).
Backlog rows first raised in the Round 8 plan are cited from round8/integ at e8fadff6d ("r8plan e8f:line"; fold register "fold e8f:line").

"Relayed 2026-12-09" marks a placement already sent to the PM tonight. The others are still to relay, at the next
amendment window.

### FB-070 Typed `refusal_code` in the attempt record (T4)
- **Finding.** MG-1044's planned attempt record has only a free `reason` field, not a typed refusal code. The funding
  trigger T4 needs the code the workspace returned with each first S attempt. Without it, T4 is unknown, which counts
  as not met. The MCP path also renames the code, so a route through MCP would not show `ws.service.locked`.
- **Evidence.** t4-refusal-code-check.md:16-19, :23-46; r8plan e8f:209-211 (MG-1044 scope and acceptance name no
  refusal code); study400-funding-triggers.md:114-122 (T4 and its unknown rule); `src/cli/studio_plan.cpp:283`
  (plan path refuses with `ws.service.locked`); `src/mcp/authoring_tools.cpp:156` (renames it `mcp.compile.locked`);
  `src/evolution/comparative_benchmark.cpp:824` (bench cells keep only a free `error` string).
- **Change.** MG-1044 adds a typed `refusal_code` field beside `reason`. It holds the workspace code verbatim (for a
  lock refusal `ws.service.locked`, never the MCP rename) and is empty unless `status` is `refused`. The fidelity
  checker fails `refusal_code_missing` when a refused S, S-nolock or D attempt has no code, and `field_missing` when the
  field is absent. MG-1109 writes the code from the plan-path result. The proposed fold text is
  t4-refusal-code-check.md:75-85.
- **Acceptance.** Planted records on mock transport (zero paid calls): (1) an S lock refusal with
  `refusal_code` = `ws.service.locked` passes; (2) the same record without the field fails `field_missing`; (3) status
  `refused` with an empty code fails `refusal_code_missing`; (4) a compile failure is not recorded as a lock refusal.
  The bench route stays byte-unchanged.
- **Status.** NH. Proposed for the next amendment window (t4-refusal-code-check.md:71). Relayed 2026-12-09 (PM passed it to the lead).
- **Placement.** Amendment to MG-1044 (record and checker), with MG-1109 as the writer.
- **Blocks 400 USD study.** Cond. Without the field, T4 is unknown, S-nolock and H3 are not run, and only H2 is
  funded.

### FB-071 No paid scoped route; one builder with S, W and S-nolock modes
- **Finding.** No product route sends a scoped paid request. The only paid route is the whole-song bench. Arms S, W
  and S-nolock need one shared scoped request builder, with S, W (scope `whole`) and S-nolock (the S bytes with no
  lock) as modes. The bench route must stay byte-unchanged so RC1 records still replay. The arm-D planner path is a
  further mode, held until the A5 pilot.
- **Evidence.** design-gap-routes.md:24-50 (what exists; no r8plan row named a scoped request), :53-119 (shared
  builder), :251-345 (route B, S-nolock), :363-555 (route C, W); `src/evolution/comparative_benchmark.cpp:425`,
  `:441`; r8plan e8f:509-511 (MG-1109 allocated); fold e8f:86-111.
- **Change.** As design-gap-routes.md sections 2, 4 and 6: the scoped request shape, templates T_S and T_W,
  `scope_stripped_request_sha256` for S, and W's first-request hash checked equal to it (`request_differs`, in
  MG-1044). The S and D lines that kept the base on refusal were aligned to the one no-output rule (f7dbb4411).
- **Acceptance.** The mock and zero-transport tests of design-gap-routes.md 4.4 and 6.6 (transport spy count 0); the
  bench route byte-unchanged in behaviour.
- **Status.** H-MG: MG-1109 (r8plan e8f:509-511), relayed 2026-12-09 (owner "i agree, as you recommneded", fold
  e8f:88). Arm D (no id yet; MG-1110 went to the overlap-audit tool, owner 2026-12-09 "Add MG-1110 (Recommended)") is held with no id until A5. The dependency error is FB-073.
- **Placement.** MG-1109, group G10, start X06; split at specify under cycle-time rule 7 (fold e8f:110).
- **Blocks 400 USD study.** Yes (T5 needs MG-1109 recorded pass).

### FB-072 Study cap is hard-coded to the RC1 window (RT-04)
- **Finding.** The cap code is not a 400 USD study cap. It hard-codes the combined cap (1000 USD), the shares
  (research 500, engineering 400, reserve 100), the stop date (2026-12-12 23:59 EST) and an opening balance outside the
  cap. `--cap` is clamped to the share. MG-1079's row has no study-cap item. What keeps spend under a cap is the
  per-request guard and a reservation at or above the charge, not a block margin.
- **Evidence.** `tests/tools/real_validation.h:21-23`; `tests/tools/real_validation.cpp:35-41` (guard at :413-420,
  cross-process lock at :33-34); option3-400-redteam.md:110-136; option3-400-proposal.md:167-169, :423, :464;
  r8plan e8f:365-367 (MG-1079 acceptance R8F39-AC02, AC03, AC05 only).
- **Change.** MG-1079 makes the ring cap, shares, sub-caps and end date configurable for the study: a 400 USD cap
  counted over every key and process, no opening balance outside it, the study's own deadline. The study uses
  dedicated keys whose provider console limits sum to at most 400. Replicates run in blocks of 10 under the same start
  rule.
- **Acceptance.** A dry-run proof that `--cap 390` refuses the request that would cross it; a two-process mock run
  cannot pass the check twice; a planted opening balance is counted inside the cap; a call after the study's end date
  is refused before send.
- **Status.** H-NR, relayed 2026-12-09 (revised option 3 proposal, a75175bcc). The MG-1079 row does not yet carry the
  items.
- **Placement.** Amendment to MG-1079 (new acceptance items), next amendment window.
- **Blocks 400 USD study.** Yes.

### FB-073 MG-1109 dependencies and paid-path hours (RT-07)
- **Finding.** MG-1109's row lists only MG-1044 as its dependency (MG-1043 as a draft predecessor). The routes run
  only in `mg_real_run` (MG-1081), need the leak scan of `base_plan` (MG-1080) and the paid guards (MG-1078, MG-1079).
  S, W and S-nolock do not use scoped regeneration, so MG-1059 is not a dependency. The paid-path work is about 13.5 h
  for the F2 routes and 21 h with arm D, all after X06. The split assumes O02 picks the one-shot route; `aisong`
  voids it.
- **Evidence.** option3-400-redteam.md:172-192; option3-400-proposal.md:424, :467; design-gap-routes.md:345, :554
  (MG-1059 not extended); r8plan e8f:511 (dependency MG-1044 only).
- **Change.** MG-1109 depends on MG-1043, MG-1044, MG-1078, MG-1079, MG-1080 and MG-1081. The schedule carries the
  post-X06 hours. The O02 assumption is stated in the row.
- **Acceptance.** The r8plan MG-1109 row and the pending ledger list the six dependencies; `mg_ledger validate` passes
  on round8/integ; no MG-1109 test calls a paid route outside `mg_real_run`.
- **Status.** H-MG (partial: the row exists, its dependencies are short), relayed 2026-12-09 (a75175bcc).
- **Placement.** MG-1109 dependency edit at the next amendment window (lead, round8/integ).
- **Blocks 400 USD study.** Yes.

### FB-074 The 100 USD reserve is unselectable on the frozen build
- **Finding.** On the frozen build the 100 USD reserve share is "owner-only and never selectable", so at most 900 of
  the 1000 USD can be spent. Opening it needs a build change, which the freeze forbids.
- **Evidence.** `tests/tools/real_validation.h:18-23`; `tests/tools/real_validation.cpp:35-41`;
  rc1-supplement-spend-plan.md:31-36, :199-215.
- **Change.** No change to the frozen build. Owner decisions via the PM: the RC1 supplement leaves the reserve unspent
  ("Full ranked package (Recommended)"); the reserve may be spent on a separate unfrozen build for the MIDI lane only
  ("spend the extra 100 on an unfrozen build if required"). Research's provenance conditions for that build are in
  rc1-disclosure-register.md (12cb97f8d): the binary lives outside the frozen bin-root; every RC1 operator line records
  the binary sha256 it ran; its spend starts only after research's last evidence line, unless a mock or dry run first
  shows the frozen guard's accounting and replay checks unchanged; the one-stream process lock applies.
- **Acceptance.** Every RC1 operator line records a binary hash that matches the frozen bin-root manifest cddd8b152;
  the unfrozen build's spend lines are labelled "MIDI lane, owner reallocation, not evidence".
- **Status.** OD (made), relayed 2026-12-09. The lasting fix is FB-072 (a configurable cap).
- **Placement.** Lead, if the unfrozen build is made; RC1 disclosure by research.
- **Blocks 400 USD study.** No.

### FB-075 Track-name events on export and `REGISTER` bounds (R14 D11)
- **Finding.** The brief kit matches tracks by name (S11-19) and builds RANGE checks that fail on the base by
  construction. Both rest on two product facts that nobody has confirmed: the export writes each MGL track name as the
  SMF track-name event, and every engine note stays inside its track's `REGISTER`.
- **Evidence.** r14-brief-authoring.md:46 (A8: the name becomes the SMF track name), :183, :232, :470 (D11);
  r14-example-validation.md:38 (the worked example's fails-on-base claim rests on D11); fold e8f:23 (the oracle tuple
  keys on the track-name meta text).
- **Change.** Engineering confirms both at the MG-1059 and MG-1050 specify step, and adds a test for each. If an
  engine can leave `REGISTER`, the spec says which and the RANGE rule is restated.
- **Acceptance.** On the R14 worked example (A9), the exported SMF has one track-name event per track, equal to
  KEYS, BASS, PAD, LEAD and DRUMS; over a fixed set of seeds, every pitched note of every engine lies within its
  track's `REGISTER`; a planted out-of-register note is reported.
- **Status.** NH. Relayed 2026-12-09.
- **Placement.** Clarify item for MG-1059 and MG-1050 (amendment note), engineering.
- **Blocks 400 USD study.** Yes (track matching and the scope checks).

### FB-076 Home of the brief overlap-audit tool (R14 D9)
- **Finding.** The custodian's overlap audit (text measures A1 and A10, plan and motif measures A9) must be a
  deterministic offline C++ program. No row holds it. Until it exists the custodian lints briefs but seals nothing.
- **Evidence.** r14-brief-authoring.md:355-360 (3.6 Tool), :468 (D9); goldens OA-1..OA-7 in section 3.2;
  r14-example-validation.md:81 (M2 makes no fingerprint for themes split by rests into runs under 5 tokens; left to
  the audit rules file).
- **Change.** A small Qt-free `mg_evidence` command, reading a rules file by sha256 and reporting counts only (no brief
  text). Goldens: OA-1..OA-7 and the planted motif pairs (a transposed copy is flagged; a one-note change in a 6-note
  theme is not; a scale run is exempt).
- **Acceptance.** OA-1..OA-7 give the written values; the three planted motif pairs give the stated verdicts; the
  report names the rules-file sha256 and the tool version; the output holds no brief text.
- **Status.** H-MG: MG-1110, owner 2026-12-09 via the PM ("Add MG-1110 (Recommended)").
- **Placement.** New backlog id for the lead to allocate (G10 or G11); research supplies the rules file and goldens.
- **Blocks 400 USD study.** Yes (no brief is sealed without it; T5 needs at least 130 sealed briefs).

### FB-077 Holm fill step uses `studio stats adjust`
- **Finding.** The RC1 fill sheets now have a Holm step over the 17 primaries (m = 17). It needs the
  `studio stats adjust` command with `"correction": "holm"` on the frozen WS binary, its method id and output sha256,
  and a cross-check against the R6-242 family table.
- **Evidence.** rc1-fill-fixes.md:52-60; `src/cli/studio_stats.cpp:681` (MG-902), `:804` (the p-list example with
  `"correction": "holm"`); docs/lab/engineering/reports/feature-evidence.md:933 (MG-902 pass).
- **Change.** None for engineering. The command exists and is recorded pass before the freeze. Research runs the step.
- **Acceptance.** The adjusted p values equal the R6-242 family table; any mismatch stops the fill (FS step 1.7).
- **Status.** RO. No hand-off needed.
- **Placement.** Research, RC1 fills.
- **Blocks 400 USD study.** No.

### FB-078 Engineering inputs of the sealed funding-trigger rule (discordance yield, T1-T6)
- **Finding.** The owner adopted the outcome-blind trigger rule T1-T6 ("Approve both (Recommended)"), with the
  pilot plus retest cap raised to 28 USD (amendment 001). Discordance yield shows the paid family's power rests on the
  net gap and the split, not on the discordant count; D vs S is mostly noise and stays descriptive. The rule needs
  four engineering inputs:
  1. T3: the engineering lead scores the two S samples with the MG-1102 oracle and a script that reports exactly two
     numbers (discordant briefs and n_pairs). No per-brief value and no count of acceptable exports is shown.
  2. T4: a typed refusal code (FB-070).
  3. T5: MG-1078, MG-1079 and MG-1109 recorded pass on the qualified release.
  4. T6: if A5 picks the continuity primary, the continuity oracle (proposed MG-1111, held) with CO-1..CO-8 passing
     and 12 planted wrong values detected.
- **Evidence.** study400-funding-triggers.md:100-112 (T3), :114-122 (T4), :124-135 (T5), :136-148 (T6), :213-220
  (pilot after X06); study400-funding-triggers-amendment-001.md; discordance-yield.md:151-167 (net gap, D vs S),
  :187-203 (the triggers).
- **Change.** A blind pair-count mode on the MG-1102 oracle (or a kit operation) that prints only the two numbers.
  Items 2-4 are covered by FB-070, FB-071 to FB-073 and the held continuity oracle.
- **Acceptance.** On planted S1 and S2 indicator files, the mode prints only `discordant` and `n_pairs`; a pair with
  a missing end state is left out of n_pairs; no per-brief line is written to stdout, stderr or a log.
- **Status.** NH for the blind mode. The rule itself was relayed 2026-12-09 and adopted by the owner.
- **Placement.** Amendment to MG-1102 (blind pair-count mode), lead's choice of a kit operation instead.
- **Blocks 400 USD study.** Yes (T3 is unknown without it, and only H2 is funded).

New entries in this section: 9 (FB-070..FB-078). By status: H-MG 2 (FB-071, FB-073 partial), H-NR 1 (FB-072),
OD 1 (FB-074), NH 4 (FB-070, FB-075, FB-076, FB-078), RO 1 (FB-077). Blocks the 400 USD study: 6 Yes, 1 Cond.
(FB-070), 2 No.

## 12. RP-190 placements of the six pilot-blocking entries (research, 2026-12-10 EST)

The six "Yes" entries of section 11 were raised against the option-3 design (arms S, W, S-nolock, D) and its trigger
rule T1-T6. The 400 USD study is now GEN vs P+ (F16), design v6.6 (0f22c0c34). Placement against v6.6 (details and
design notes DN-3..DN-5 in `specs/rp-190-400-usd-study-design/lock-readiness.md` section 5 and `design-notes.md`):

| FB | v6.6 section | Placement |
|---|---|---|
| FB-071 | none (GEN and P+ are whole-song workflows, §2, §5) | Not applicable to GEN vs P+; MG-1109 keeps it for the legacy arms only |
| FB-072 | §13, §13.1, §20 (MG-1079 journal) | Applies: MG-1079 study-cap amendment (cap over every key and process, no opening balance outside, study end date); DN-3 |
| FB-073 | none for MG-1109; paid guards in §20 and the §21 GO receipts | Not applicable as written (MG-1109 is not on the GEN vs P+ path) |
| FB-075 | §4 F16 table, §6.1 Q8 | Applies: MG-1059 and MG-1050 clarify items (track-name event per track, notes in role range); DN-4 |
| FB-076 | §3.1 copying check, §8 9c overlap alarm | Applies: MG-1110; DN-5 |
| FB-078 | none (funding is the owner floor and B1, not T1-T6) | Not applicable to GEN vs P+ (legacy trigger rule, kept unactivated) |

The commit that adds this section is the placement commit for all six.

## 13. Rejected and superseded ideas (RP-777, research, 2026-12-12 EST)

Check this list before proposing a study, feature or rule. An idea listed here is not proposed again unless the named
authority changes its decision. Sources were read at `f91f77541`; the locators of each idea are in the RP-777 findings of
[ledger.json](ledger.json) under the alias in the second column ("+n" means n more aliases of the same idea).

States: **rejected**, **superseded** (something else replaced it), **parked** (kept for later, not dropped), **done
later**, **open: owner** (the owner has not decided) and **open: new item** (research proposes to open it again). Where the
source gives no reason, the Reason column says so. "Owner rule" without a date means a standing rule in CLAUDE.md.
Row 117 repeats row 46 and is left out.

| # | Alias | Idea | Reason | Authority | State |
|---|---|---|---|---|---|
| 1 | i30703 (+4) | Plan-first vs direct-notes study (CS-3) with a fair direct arm | reason not stated in the row (counterarguments.md:4 gives none; known case i7487); candidate-studies.md:563 later says not in the 400 USD study, no second paid study | owner budget ruling 2026-12-09 (candidate-studies.md:563) | rejected |
| 2 | i30767 (+1) | Tool-grounding study (CS-6) | reason not stated in the row; candidate-studies.md:564 later says not in the 400 USD study | owner budget ruling 2026-12-09 (candidate-studies.md:564) | rejected |
| 3 | i20315 (+2) | Compare plan+engine with fine-tuned symbolic LLMs or a learned realiser | out of scope: no specialised neural music models | owner rule, CLAUDE.md "No specialized neural music models, training ..." (MG-138) | rejected |
| 4 | i22434 | Build preference data from rule checks and align the LLM (DPO/KTO) | out of scope: no training | owner rule, CLAUDE.md "No specialized neural music models, training ..." (MG-138) | rejected |
| 5 | i22406 | Embedding Frechet distance metric (FMD) beside hand-crafted metrics | reason not stated; the review only notes all metrics are hand-crafted. Proposed reason: FMD needs a learned music embedding, outside the no-neural-models scope | none named in the source | rejected |
| 6 | i21102 (+4) | Validate metrics per piece against listeners | needs listener ratings | owner rule: no participant study (owner memory note; docs/lab/reference/root/README.md:73) | rejected |
| 7 | i42253 (+6) | People studies (usability, retention opt-in, draft branches, stop-reason notice, rated revision quality) | people studies | owner rule: no participant study (owner memory note; docs/lab/reference/root/README.md:73) | rejected |
| 8 | i41907 | Make resend safe by status query or idempotency key | providers expose neither a status query nor an idempotency key | owner rule, CLAUDE.md "no automatic resend of uncertain requests" | rejected |
| 9 | i41908 | Merge concurrent edits (OT/CRDT) instead of refusing stale revisions | workspace keeps stale-revision refusal by design | owner rule, CLAUDE.md Cycle 3 rules ("stale revision refusal") | rejected |
| 10 | i22547 | Role agents agree harness-checked interface commitments | reason not stated in the row; row 75 says the same idea is carried by MG-674 | none named; MG-674 | rejected |
| 11 | i22027 | Size studies from pilot variance | reason not stated; review-round15-stats.json:151 only says pilot variance informs n. n is now set by the sealed T1 rule | owner adoption of the T1-T6 trigger rule, 2026-12-09 (findings-backlog.md:762-782) | rejected |
| 12 | i31308 (+1) | Consolidate scripts into four Python entry points | replaced by the C++/CMake tooling rule; the Python-entry-point plan was withdrawn | owner 2026-12-04 (CLAUDE.md, C++/CMake tooling rule); scripts-consolidation-plan.md:28 | rejected |
| 13 | i31315 (+3) | DOCMOD-05 C++ mg_docs tool, CMake doc targets, GitHub Pages and PDF volumes | replaced by the narrow docs-Python rule (docs never a CMake target); docs system parked | owner 2026-12-09 and 2026-12-10 (CLAUDE.md hard rules) | parked |
| 14 | i6485 | Documentation modernization plan | parked until after the next release candidate | owner 2026-12-10 18:11 EST (CLAUDE.md hard rules) | parked |
| 15 | i6508 | Research works in one session with no subagents | owner resumed 6-8 agents | owner 2026-12-09 ~17:10 EST (CLAUDE.md, Freeze transition) | superseded |
| 16 | i6515 (+3) | Certificates A/B and steering 2B for MG-769 | freeze runs became exploratory; certificate B replaced by a baseline-readiness note | owner "Lighter check" 2026-12-09 (round7/baseline-readiness-note.md:1-9) | superseded |
| 17 | i6531 (+1) | Steering 9B no merge into main, and CI proposals via PM | Cycle 8 consolidation into main beside the runs | owner amendment 2026-12-10 ~13:20 EST (CLAUDE.md, Freeze transition) | superseded |
| 18 | i6487 | Speed-ups the owner rejected: per-feature recording despite failures, paid CI runners, batched owner cleanups, one combined binary | each was rejected by the owner with its basis | owner speed-up rulings, Dec 3-5 (build-engineer.md:13-15) | rejected |
| 19 | i6484 | Leave the D08 steering codes unmapped | the option text of the D08 codes was never recovered | owner 2026-12-08 16:52 EST (agents/README.md:45-48) | rejected |
| 20 | codex-wave-020:74 (+1) | study400 design drafts v7.0 and v7.1 | drafts superseded by the registered design; their rules bind only a later registered study; prerequisites ledgered (MG-1079 etc.) | research (draft history); Codex wave rows not open to research | superseded |
| 21 | codex-wave-020:58 | MusicXML F1 secondary measure dropped before the freeze | no MusicXML reader on main | logged pre-freeze deviation RP-169 U1 (REV-11 register) | rejected |
| 22 | codex-wave-020:69 (+2) | Study400 design drafts v6.5, v6.7 and prereg rev 2 | superseded by design v7.x; prerequisites ledgered (MG-1079/1101/1127/1133/1141) | research (draft history); Codex wave rows not open to research | superseded |
| 23 | i43637 | Bundle FluidSynth with the product | rights to bundle are unstudied; deferred to a rights study after X06 | research steering review s6 (steer13), 2026-12-10 | superseded: the release must not bundle it (MG-1449, pending); licence entries are done (MG-1738) |
| 24 | i43944 | Collapse cycle 8 integration branches and merge in staged subsystem gates | reason not stated in the row (s7-process-governance.md:30-51 states the problem only); overtaken by the consolidation amendment | owner amendment 2026-12-10 ~13:20 EST (CLAUDE.md, Freeze transition) | superseded |
| 25 | i44253 | One Sphinx docs-Python policy across plan and CLAUDE.md | documentation system parked until after the next release candidate | owner 2026-12-10 18:11 EST (CLAUDE.md hard rules) | parked |
| 26 | i42322 | Seed-2026 comparisons with the claude-tools arm | X38 regenerated the claude-tools arm at seed 7 only; seed 2026 was not regenerated | X38 regeneration under the owner cap of 2026-12-08 (rc1-disclosure-register.md:83) | rejected |
| 27 | i42339 (+1) | Cycle 8 merges into main only after an experiments-done verdict (five conditions) | consolidation now runs beside the paid runs | owner amendment 2026-12-10 ~13:20 EST (CLAUDE.md, Freeze transition) | superseded |
| 28 | i42527 (+1) | Replicate the study pairs at 0 USD on local Qwen as a labelled side table | arms became GEN vs P+; the side table sits outside the 400, H1 and the primary; "the owner may restore it" | owner arm choice 2026-12-10 17:50 (part-1-design-v6.5.md:593-595) | parked: local Qwen in later paid studies is RP-346; the study is parked (RP-190) |
| 29 | i42731 | Registration-draft consistency review listing six contradictions | reason not stated in the row; b141 section 14 lists the contradictions but no resolution | research (registration drafts) | parked: with the study (RP-190) |
| 30 | i42850 | Two later methods papers (paid-experiment governance; metric construct validity) | no results yet to justify separate papers; a separate publication decision | research input to the owner (b70 section 7), 2026-12-10 | parked: owner, no publication planning until after the 400 USD study (RP-487) |
| 31 | i42855 | Compact Spec Kit artifact pilot | not requested; any Spec Kit output change needs a dated owner amendment | owner amendment 2026-12-09 (CLAUDE.md Spec Kit section; MG-1179) | rejected |
| 32 | i8077 (+2) | Write chord symbols as SMF text meta events for locked-chord checks | owner chose option B: no export change; locked-chord count labelled "not independently checked" | owner 2026-12-09 (candidate-studies.md:135; rev10-round8-handoff.md:443) | rejected |
| 33 | i11956 | Chord-only scoped edit kind needing an independent chord labeller | exported MIDI carries no chord symbols, so a chord-only brief cannot be scored | owner S-12 option B, 2026-12-09; study400-owner-packet-1.md:131-134 | rejected |
| 34 | i8086 (+2) | Listener-agreement study for metrics, or a listener panel in a later study | metrics stay diagnostic; a listener panel breaks the no-participant rule | owner rule: no participant study (owner memory note; docs/lab/reference/root/README.md:73); b42 item 23 recommends B | rejected |
| 35 | i10512 | Sample study briefs from a balanced attribute grid with form-ladder shrinking | reason not stated in the row; replaced by the b14 brief-set protocol | research (study design) | superseded |
| 36 | i11946 | Procedurally generated briefs from a grammar seeded by a public drand cycle | reason not stated in the row; the owner later chose brief-source option (e) (row 118) | owner choice of option (e) (study400-brief-source-options.md) | superseded |
| 37 | i11947 | Brief sources from public-domain corpus melodies, tuning prompts plus variants, or local-Qwen paraphrases | rejected among the brief-source options; the owner chose option (e) | owner choice of option (e) (study400-brief-source-options.md:259-340) | rejected |
| 38 | i10600 | Two-way static and dynamic zero-overlap check between offered tools and guard metrics | superseded with study design v2 | research (b19 design v2), 2026-12-10 | superseded |
| 39 | i10601 | Earlier study primaries (first-attempt 8-bar window share over arms P, P+, T, or binary acceptable song) | superseded with design v2; arms later GEN vs P+ | research (b19); owner arm choice 2026-12-10 17:50 | superseded |
| 40 | i10604 | Copy-guard overlap filter watch item (periodic arpeggio padded past the filter) | a watch item only: "no rule change" | research (q9r calibration prep, b169 N2) | rejected |
| 41 | i11117 | Owner-chosen uniform fallback making the copy-overlap check descriptive for every cell | reason not stated; the fallback record is a template with "state: open" | owner choice named in the row; q9-fallback-record.md:1 is still open | parked: with the study (RP-190) |
| 42 | i11121 | Under Q11 variant B keep a Q10 clause accepting only answers with an intact wire request | reason not stated in the row; replaced by the Q11 variant record | research (RP-199; b108 Q11-2) | superseded |
| 43 | i11311 | Converter from structured brief fields to an MGL base plan | authors write MGL by hand from the template; a converter needs a new row and changes every brief | research (r14-brief-authoring.md:471, D1) | rejected |
| 44 | i1122 (+4) | Record/replay cassette stack and hash-keyed cassette mode (c6-106..112, E33) | stored wire logs hold metadata, not reply bodies; ReplayProvider already refuses a hash mismatch | lead decision D4, 2026-12-03 (Cycle 6 plan rework); a3_replay_toolsafety.py:6 | rejected |
| 45 | i1123 (+2) | Offscreen GUI driver for CLI-GUI parity (c6-207/208) | both routes call one Song Workspace Service; the seam check plus golden hashes tests the same property | lead decision D4, 2026-12-03 (Cycle 6 plan rework); prompts.md:5147 | rejected |
| 46 | i2125 (+2), NA-0843 | Host CPU-load sampling and nvidia-smi GPU probing in performance and campaign runners | needs OS APIs under the portable rule; dropped in the cmake -P port | MG-864 scope (cmake/build_timing.cmake:14) | rejected |
| 47 | i63 (+3) | Study S1 plan-first (MGL) vs direct LLM notes vs engines only, and operator plans vs model note lists (c6-227, E61) | reason not stated in the row; Cycle 7 draft not activated; CS-3 not in the 400 USD study | owner budget ruling 2026-12-09 (candidate-studies.md:563) | rejected |
| 48 | i65 (+1) | Study S3: no tools vs facts in prompt vs read-only tools on planted faults | reason not stated in the row; CS-6 not in the 400 USD study | owner budget ruling 2026-12-09 (candidate-studies.md:564) | rejected |
| 49 | i67 (+1) | Study S5: located repair vs best-of-N at equal budget vs no revision | reason not stated in the row; CS-5 not in the 400 USD study; best-of-N at equal budget exists in E29 (MG-933 pass) | owner budget ruling 2026-12-09 (candidate-studies.md:564) | rejected |
| 50 | i71 | Size cycle 7 studies from pilot variance with c7-min/core/precision cost options | reason not stated in the row; n is now set by the sealed T1 rule and a second paid study is rejected | owner 2026-12-09 (candidate-studies.md:571-578) | rejected |
| 51 | i28 (+1) | Certificate B on the exact candidate SHA | certificate B replaced by a baseline-readiness note for exploratory runs | owner "Lighter check" 2026-12-09 (baseline-readiness-note.md:1-9) | superseded |
| 52 | i29 (+1) | Cycle 7 schedule: 4 h certificate B, rename the post-run milestone, separate red-team/RP-031/Track B lines | the runs became exploratory; no such milestone in round7-plan.md | owner 2026-12-09 (baseline-readiness-note.md:3-4) | superseded |
| 53 | i31 | studio lab repair-trace (E29) and do --batch with refusal classes (E06) | E29 and E06 became C++ entries instead (MG-933, MG-931 pass) | engineering, Cycle 7 (tools/evidence/entries) | superseded |
| 54 | i34 | Keep stats.py as the one reviewed statistics module rather than port it | the owner chose the C++ port (MG-898..905 pass) | owner, "Yes, amend both" (round8/inventory-review.md:29) | superseded |
| 55 | i12 (+1) | Move plan-generator data literals to JSON and paper v1 stats.py onto studio stats | reason not stated in the row; Cycle 8 retires both files instead of porting them | Cycle 8 planning, F35 Python inventory (rows 33 and 67) | superseded |
| 56 | i53 (+1) | Compare realised SMF of recorded E57 class I cells before the freeze | declined before the freeze; E57 equivalence rests on P and S and stays a stated limitation | research, 2026-12-08 (equivalence-review-2026-12-08.md:71-72) | rejected |
| 57 | i1120 (+1) | E12, E16, E18-E22 mock arms, E20 diagnosis and self-critique arms, E21, E30 | no recorded responses exist; a mock cannot speak to diagnosis; contrasts moved to E31/E02/E29 | lead decision D4, 2026-12-03 (Cycle 6 plan rework); r6_experiments.py:5 | rejected |
| 58 | i1121 (+1) | MusicXML re-import arm with note F1 in E07 | no MusicXML reader on main; logged pre-freeze deviation RP-169 U1 | research and lead, Cycle 6 plan (prompts.md:2346) | rejected |
| 59 | i5270 (+1) | Studio CLI self-measurement entries E23-E25 and pipeline entries E27/E28 | self-measurements are CTest acceptance tests, not preregistered entries | lead decision D4, 2026-12-03 (Cycle 6 plan rework); a0_studio_cli.py:5 | rejected |
| 60 | i2122 | Finish prompt tempo parser branch fix/c5-prompt-tempo-parser | red-phase branch with failing tests; later done as MG-886 (pass) | Cycle 6 plan (prompts.md:14229) | superseded |
| 61 | i2126 | MSXML6/.NET MusicXML validation variant | replaced by a libxml2 C++ validator (MG-860 pass) | Cycle 6 tooling, R6-285 | superseded |
| 62 | i3235 (+1) | 56 single-feature batches for about 6 agents | one feature per agent cut throughput; groups of about 5 | owner lesson 2026-12-05 (CLAUDE.md "Feature groups per agent") | superseded |
| 63 | i4167 | Cite cycle 5 behaviour as merged but not gated until recorded | reason not stated in the row; Cycle 5 was later gated 32/32, so the caveat lapsed | CLAUDE.md scope line (Cycle 5 complete 32/32) | superseded |
| 64 | i4170 | Key-estimate 'as' profile with verified values (MG-876) | deferred, not rejected: "Defer past Cycle 6" | owner, amendment window 2026-12-06b (paper-code-mismatches.md:211-213) | parked: MG-876 is blocked; `as` stays refused (RP-452) |
| 65 | i4178 (+2) | Flat Python experiment layout, stdlib Python runner and the RP-182 path map | experiment logic moved into C++ behind studio and mg_evidence | owner amendment 2026-12-06 (CLAUDE.md, Python rule) | superseded |
| 66 | i5259 (+2) | Executable red-team battery (E37) and joint-entailment analysis (E38) | each case becomes a secondary of the entry owning its data | lead decision D4, 2026-12-03 (Cycle 6 plan rework); a4_redteam_stats.py:9 | rejected |
| 67 | i5262 (+1) | Cost/token model, run forecast, latency model and E45 calibration | forecasting about 300 recorded calls answers no paper question; a descriptive table goes to E13 | lead decision D4, 2026-12-03 (Cycle 6 plan rework); a6_cost_critique.py:4 | rejected |
| 68 | i5263 (+1) | CI performance budgets (c6-152) | shared CI runners make performance budgets flaky | Cycle 6 plan (a6_cost_critique.py:7) | rejected |
| 69 | i5264 (+2) | Safety guard for desktop operator sessions (c6-186/191/194, E54) | no guard; trust comes from recording, freezing and replay | owner decision 2026-12-03 (a9_agent_session_harness.py:9) | rejected |
| 70 | i5265 (+3) | Operator dry-run planner, headless MCP route, evidence check, pinned env, E53, E55 | folded into R6-196 acceptance tests | lead decision D4, 2026-12-03 (Cycle 6 plan rework) (T30); a9_agent_session_harness.py:13-16 | rejected |
| 71 | i5272 | Evidence dashboard and automatic paper update proposals (c6-084/085) | merged into the R6-082 claim table | Cycle 6 plan (a1_evidence_pipeline.py:18) | superseded |
| 72 | i5279 | Album templates, model announcement, originality caller, loopback bind, CLI U1-U7 as separate features | folded into existing features instead of new ones | Cycle 6 plan (a11_claims_alignment.py:5) | superseded |
| 73 | i5280 (+5) | Cycle 6 optional extensions (paid arms, live Qwen, third-party MIDI reader download, OS packet capture) | outside the Cycle 6 batches; recorded cells and in-house methods used; no downloads | Cycle 6 build proposal (build_proposal.py:1031-1042) | rejected |
| 74 | i5314 | Research commands or analyze --all alias on the legacy midigenesis binary | the legacy command keeps its output so existing scripts do not change | Cycle 6 plan (r6_features.py:250) | rejected |
| 75 | i5322 | Ablate FOLLOW HARMONY and engine dependencies in the E02 suite | FOLLOW HARMONY occurs in 0 of 183 recorded plans, so its n would be 0 | Cycle 6 registration (r6_experiments.py:141) | rejected |
| 76 | i40810 (+2) | Structured cross-role commitments screened by the workspace | covered by MG-674 | re-read audit RP-176 (reread-C04.json:2045-2055) | superseded |
| 77 | i40900 (+2) | Crash-point enumeration test for workspace commits | covered by MG-789 and MG-356 | re-read audit RP-176 (reread-C09.json:1067) | superseded |
| 78 | i40901 (+2) | Draft branch as filterable command list over a frozen base | covered by MG-655 | re-read audit RP-176 (reread-C09.json:1078) | superseded |
| 79 | i40902 (+2) | Machine-readable table descriptor (RO-Crate style) in the archive | covered by MG-353 and MG-676 | re-read audit RP-176 (reread-C09.json:1093) | superseded |
| 80 | i40911 (+2) | Several prompt variants per cell in matched provider runs | covered by MG-713 | re-read audit RP-176 (reread-C11.json:1275) | superseded |
| 81 | i30329 (+2) | Tempo-conditioned swing ranges and an explicit velocity/microtiming layer | covered by MG-653 and MG-050 | re-read audit RP-176 (reread-summary.md:463-465) | superseded |
| 82 | i30337 (+1) | Strip embedded timestamps from exports | covered by MG-791 | re-read audit RP-176 (reread-summary.md:476) | superseded |
| 83 | i41120 | Wording that recorded model aliases are not fixed versions | reason not stated; systems.json marks it "already_answered", proposed answer "defend" | paper review wave 1 (systems-11) | rejected |
| 84 | i12027 (+3) | Per-piece metric validation or a listening study for quality claims | quality claims need listeners; construct checks MG-800/MG-815 instead | owner rule: no participant study (owner memory note; docs/lab/reference/root/README.md:73) | rejected |
| 85 | i30609 (+2) | Export chord symbols (S-12 option A) to check locked chords independently | owner chose option B: no export change | owner 2026-12-09 (candidate-studies.md:135; reviews.md:243-245) | rejected |
| 86 | i30619 (+1) | Plan-first vs direct LLM note writing study with a direct arm | not in the 400 USD study; second paid study rejected | owner budget ruling 2026-12-09 (candidate-studies.md:341-363) | rejected |
| 87 | i30623 (+1) | Coordinated role agents vs one agent at matched budget | rejected as confirmatory (over the cap); precision study only | research and owner cap (candidate-studies.md:434) | rejected |
| 88 | i31007 | SMF export carrying chord map, motif, energy and role plan | SMF loses chord, motif, energy and role input; owner kept export unchanged (S-12 B) | REV-10 (reviews.md:265); owner 2026-12-09 | rejected |
| 89 | i7018 (+1) | Submission tasks and author decisions (venue, AI statement, authors, URL) | venue, authors and AI statement are not decided ("not filled") | paper scope (scope.md:47-55; reviews.md:1137-1148) | parked: owner, no publication planning until after the 400 USD study (RP-487) |
| 90 | i7083 | Blind pair-count mode printing only discordant count and n_pairs | superseded by MG-1102, but the study-400 funding text still asks for it | findings-backlog.md:762-782 (FB-078) | superseded: the trigger rule that needed it is not used (section 12, FB-078) |
| 91 | i7133 | Guard on the pilot's T3 retest against an expensive cell | replaced by the T3 rule and the repeat-run guard | owner decision 2026-12-09 (candidate-studies.md:895) | rejected |
| 92 | i7231 | Fresh isolated briefs (at least 60) for a confirmatory study | replaced by the P2 brief-writing rules | research (rc1-limitations-draft.md:118-120) | superseded |
| 93 | i7232 (+1) | One frozen build and one funded key per study, every row funded at worst case | parked pending an owner funding decision for a confirmatory study | research (rc1-limitations-draft.md:140-141, 171-173) | parked: with the study (RP-190) |
| 94 | i7242 | '(exploratory, not evidence)' on every Methods 4.x heading | rejected in the methods draft check (check 3) | research (rc1-methods-draft-check.md:53-57) | rejected |
| 95 | i7286 | Use the sealed prompts in place of the tuning prompts | those prompts stay sealed; more briefs add power, not money | research and owner rule (paid-supplement-draft.md:16) | rejected |
| 96 | i7409 | Compare plan-plus-compiler with fine-tuned symbolic LLMs or music-trained realisers | out of scope: no neural music models | owner rule, CLAUDE.md "No specialized neural music models, training ..." (MG-138) | rejected |
| 97 | i7612 | Pooling RC1, choosing questions by RC1 p values, reusing RC1 units, metrics or LLM judge as primary, confirmatory listening | rejected with reasons in the REV-14 register, section 3 | REV-14 (reviews.md:294-296) | rejected |
| 98 | i7614 | Write new reasons to replace five background-only reasons | four reasons per claim; grades frozen | owner rule (reviews.md:200-201) | rejected |
| 99 | i7615 (+1) | REV-02 proposed engineering tasks for C12-R3, C10-R1, C03-R4 | C12-R3 already fixed at 185e8261b; C10-R1 covered by E15; C03-R4 is a wording fix | REV-02 (reviews.md:108-110) | rejected |
| 100 | i7616 | Optional C05/C20 edits (J.3 contrary list, I.3 tool sentence) | optional; the existing wording already covers them | paper review (reviews.md:488-490) | rejected |
| 101 | i7631 | CLEAN-10 concise venue manuscript plus supplement | marked "Later", not done; a venue manuscript waits on the venue decision | CLEAN plan (reviews.md:808) | parked: owner, no publication planning until after the 400 USD study (RP-487) |
| 102 | i7634 | Group loose root notes into a folder | each note is named by 6 to 66 other files | paper cleanup review (reviews.md:866); owner lab-archive ruling 2026-12-07 (memory note) | rejected |
| 103 | i7737 | Re-read audit as next audit | superseded by the 2026-12-07 full-text audit plan | research (reread-audit/README.md:15) | superseded |
| 104 | eng:RS-072 | Novice choice overload vs expert bulk curation study | needs participants | owner rule: no participant study (owner memory note; docs/lab/reference/root/README.md:73) | rejected |
| 105 | xe:311 | Minor-mode realisation fix deferred past the freeze (ruling) | deferred past the freeze; later fixed as MG-1108 | research ruling (redteam-verification.md:867-869) | done later |
| 106 | i43208 | Sentence variant Dafter (snap after reuse) | 12 runs gave bar-copy share 0.77 and a longest repeat of 31 bars | research measurement (mg621-sentence/results.json:260-289) | rejected |
| 107 | i40502 (+1) | Real Claude or local Qwen from the command line | remote providers stay GUI-only (provider.unavailable_in_cli) | CLI parity map, "divergent" (parity-map.json:116-135) | done later in part: song batches through Claude Code (MG-3656), critique on local Qwen (MG-1459); other `studio` commands still refuse |
| 108 | i31514 (+1) | Calibrate bands on an external reference set and fit preferences from human comparisons | no participant study and no admissible external set | owner rule: no participant study (owner memory note; docs/lab/reference/root/README.md:73); calibration.md:57-59 | rejected |
| 109 | i31518 (+1) | Hypervolume ranking and epsilon-dominance archives | cost and extra parameters | metrics ranking doc (ranking.md:95-96) | rejected |
| 110 | i6148 | Windows-only target refusing other platforms | Linux and macOS added as development platforms | owner amendments 2026-12-06 and 2026-12-07 (CLAUDE.md platforms) | superseded |
| 111 | i6188 | Specialized neural music models and tokenizer | removed scope; legacy names route to the algorithmic fallback | owner rule, CLAUDE.md "No specialized neural music models, training ..." (MG-138) | rejected |
| 112 | i6201 | FluidSynth rendering from the CLI | the CLI is core-only and uses the oscillator synth | Qt-free core rule (instrument-preview.md:53) | rejected |
| 113 | i6329 | Video encoding of the audiovisual output | no video encoder is bundled or downloaded | offline, no-download rule (CLAUDE.md); visual-bridge.md:14 | rejected |
| 114 | i6412 | MCP -32002 for unknown resources (legacy SHOULD) | deliberate deviation: -32602 in both eras, which the 2026-07-28 spec requires | MCP protocol doc (protocol.md:401-402) | rejected |
| 115 | i6458 | Listening study of musical quality | no listening study run or claimed | owner rule: no participant study (owner memory note; docs/lab/reference/root/README.md:73) | rejected |
| 116 | w9:463 | Passphrase-portable transcripts | DPAPI transcripts stay out of the portable archive | MG-355 decision (S774) | parked |
| 118 | codex-wave-020:70 (+2) | study400 design drafts v6.6, v6.8 and v6.9 | superseded or unlocked drafts; rules bind only a later registered study | research (draft history); Codex wave rows not open to research | superseded |
| 119 | codex-wave-020:88 | study400 brief-source options (a)-(d) and amendment 005 | kept as record, not used | owner chose brief-source option (e) (study400-brief-source-options.md) | rejected |

## Merged from docs/lab/paper/handoff.md (RP-223 wave 2, 2026-12-10)

This section holds the full text of `docs/lab/paper/handoff.md` as it stood before RP-223 wave 2; that file now only points here. Headings are moved two levels down and relative links are rewritten for this folder; nothing else changed.

### Paper handoff (RP-037), 2026-12-03

Branch `research/paper`, source pinned at f30c9b8d. Paper docs only; no product file was changed.

#### 1. Status
- **Manuscript:** [manuscript.md](manuscript.md), titled "A Deterministic, Transactional Substrate for LLM-Planned Symbolic
  Composition: The MidiGenesis System and Seven Offline Tests".
  - It is a complete draft, revised after a hostile review ([adversarial-review.md](adversarial-review.md): weak reject,
    8 must-fix) and audited ([final-audit.md](reviews.md#merged-from-docslabpaperfinal-auditmd-rp-223-wave-2-2026-12-10)).
  - All 8 must-fix items are done or narrowed and disclosed. 11 of 14 should-fix items are done; 3 are disclosed as
    future work.
  - Update 2026-12-03 (later): the manuscript was then aligned to the 20 argument nodes
    ([argument-nodes/](argument-nodes/), audit [manuscript-node-audit.md](reviews.md#merged-from-docslabpapermanuscript-node-auditmd-rp-223-wave-2-2026-12-10): 52 locations, 16 ok,
    20 narrowed, 16 concessions added). The combined thesis in [argument-map.md](argument-map.md) is a scoped draft
    until C13 closes: on the deterministic offline path the substrate can make explicit targets checkable, refuse stale
    or locked edits at the checked granularity, re-execute from a recorded plan and seed on one machine and build, and
    make cost and network boundaries explicit by design; no comparative, quality or listening claim.
- **Research ledger** ([ledger.json](ledger.json), 2026-12-03): all features done except RP-086..089, RP-130 and
  RP-150 (C13, waiting on an OpenAlex search rerun) and RP-031 (blocked: no provider cap).
- **Engineering Round 5** (MG-612..643): 29 of 32 pass on `origin/main` b7fdcf55 (MG-638, MG-639, MG-643 pending).
  A gate pass is not an evaluation in this paper.
- **Not ready to submit until authors decide:**
  - C13 (symbolic metrics are diagnostics) is open, so the combined thesis stays a draft;
  - the AI-assistance statement;
  - authors, the repository URL and the venue;
  - whether to keep Allmendinger et al. 2022, which is cited for the point it supports although it is listed as
    contrary evidence;
  - checks of SeraEdit and M6(GPT)3 against their published versions.
- **Scope:** no human participants, listening or ratings; no provider spend; no LM Studio use.

#### 2. Literature (verified counts, regenerated register of 2026-12-03)
Source files: [validation-report.md](validation-report.md), [claim-evidence-matrix.csv](claim-evidence-matrix.csv),
[bibliography.bib](bibliography.bib), [counterarguments.md](counterarguments.md) and [novelty-matrix.md](novelty-matrix.md).
- **Outline:** 20 claims × 4 reasons = 80 reasons.
- **Verified links:** 366 of 460 proposed links counted, against a target of 240. A link counts only if its identity
  is checked, it was read in full text, its locator was read, its finding is accurate, it supports the reason, and an
  independent re-review agreed. The 366 links come from 292 distinct works.
- **Directness:** 158 of the 366 are indirect (transactions, code agents, reproducibility, privacy), not music studies.
- **Coverage:** 80 of 80 reasons have at least 2 counted links and 76 have at least 3; no reason is blocked. 8 reasons
  have no counted direct link.
- **Not counted:** 92 proposed links were judged partial; 2 are unreviewed.
- **Reviews:** repeated independent review rounds per claim and a blind opposing literature red team per claim; claim
  wording was narrowed where the evidence was weaker (Claim (final) in each node). Earlier figures in this file (201
  counted, 151 works, C04-R4 blocked) were superseded on 2026-12-03.
- **Closest work:** 16 systems compared; SeraEdit was read from the author's Zenodo deposit (R1, not the published
  version).
  - Two of the original novelty points no longer hold. Stale refusal is prior art (SeraEdit), and so is an LLM plan
    expanded by non-neural engines (M6(GPT)3).
  - What remains, worded "not found among the 16 examined", is mostly design-level: a typed plan language with tested
    seeded replay of the offline path (LLM authorship untested; LLM outputs recorded, not reproducible), persistent
    workspace locks (design only), the integration, and self-tests of the metrics as diagnostics of selected
    constructs (C13 open). <!-- node: C01, C07, C13 (open), C20 -->

#### 3. Experiments actually run (offline, pinned build, 24 held-out briefs; none includes an LLM)
| | Result |
|---|---|
| X1 determinism | 72/72 `generate` and 60/60 `mgl compile` pairs byte-identical (one machine, one build) |
| X2 prose vs structured | Preregistered constraints (tempo, key, metre, duration) met in both arms: ceiling. Post hoc: requested genre in 6/24 prose vs 24/24 structured (McNemar p ≈ 7.6e-6); 18 prose briefs fell back to progressive_trance |
| X3 parameter control | `density` (integer 1-4) is a clean 4-level control when sampled properly (ρ 0.97-0.98); the preregistered mapping truncated levels. `energy` changes output only above 0.5 and does not control velocity |
| X4 edit safety | 240/240 stale, locked and invalid edits refused, 80/80 controls accepted; cluster bound over 8 workspaces 0.68-1.00; single CLI principal, no AI actor, false refusals untested |
| X5 roundtrip | MGL fixtures 19/20 identical; generated projects 2/24; all 2,521 lost events are same-pitch overlaps, each reported by a counted decompiler warning |
| X6 metric validity | 5 of 5 testable pitch metrics behave as predicted; 2 were misassigned in the preregistration; `interval.gap_fill` not exposed by the CLI; accent alignment not velocity-invariant (13/24 moved > 0.05) |
| X7 Pareto vs composite | 0.68 of non-dominated candidates lie outside the composite top 3, the same as a random ranking (null 0.70, P = 0.15) |

Prior negative results are reported: MG-286 (A1 vs A0 opposite to H2) and MG-287 (11 validity failures). The P1a
provider runs (Qwen Q1-Q4, Claude C1-C2) are reported as exploratory, one run per cell.

**Blocked arms**, each needing a new owner-approved provider cap and, for some, harness work:
- RQ01: plan language vs direct note writing by an LLM.
- RQ04: roles vs a single generalist.
- RQ05: tool-grounded diagnosis.
- RQ11: matched Claude vs Qwen.
- RQ18: album plans (the offline arms no longer need a product change: an album layer was merged after the pinned
  build, MG-629/630, pass at the batch gate on main ef73eb90, 2026-12-03, not evaluated; only an LLM-planned arm needs a cap).
- RQ09, RQ10 and RQ19 are deferred.

#### 4. Main limitations
- One machine and one build.
- Template briefs, which caused the X2 ceiling.
- Material dominated by one genre (19/24 progressive_trance).
- The system is tested with its own metrics and briefs.
- No LLM in any confirmatory test.
- The preregistration is internal, committed 10.5 minutes before the first run.
- The X4 harness was committed after the run.
- 360 `analyze` runs were not logged.
- Literature support is often indirect (158 of 366 counted links; 8 reasons have no counted direct link), and no
  cited study tests MidiGenesis itself.

#### 5. Engineering research proposals (backlog; the owner decides the round)
Each comes from a measured result above. Numbers refer to the paper's run outputs and scripts in `exp/`.

1. **Offline prose genre recognition (X2 post hoc).**
   - *Rationale:* 18 of 24 prose briefs naming a genre silently became progressive_trance. The offline path should
     follow, or announce that it did not follow, the requested genre.
   - *Accept:* on `exp/briefs.json` prose at seeds 1-3, the requested preset is produced in ≥ 66 of 72. Every other
     case prints an explicit fallback notice naming the requested and the used preset (0 silent fallbacks).
2. **Engines should not emit same-pitch overlaps (X5).**
   - *Rationale:* every X5 roundtrip loss is a same-pitch overlap that MIDI cannot represent. The decompiler drops these
     notes, with a warning.
   - *Accept:* across 24 briefs × 3 seeds, generated projects contain 0 same-pitch overlaps on a track (or they are
     shortened at generation). The X5 roundtrip of the 24 generated projects is event-identical in ≥ 22 of 24.
     Decompiler losses appear in machine-readable JSON with counts per category.
3. **Expose every metric through `analyze` (X6, deviation 5).**
   - *Rationale:* the CLI reports 39 of 110 metrics, so `interval.gap_fill` could not be tested.
   - *Accept:* `analyze --all` (or the default output) lists all registered metrics with their direction. The metric
     count equals the catalog count.
4. **Typed parameters (X3).**
   - *Rationale:* `density` is an integer, but the catalog does not say so, and `preview` truncates fractional values
     silently.
   - *Accept:* the catalog prints the type and step. `preview --param density=2.2` is either refused or echoes the
     effective value 2.
5. **Make `energy` a real control (X3).**
   - *Rationale:* values 0-0.5 give identical output; changes are 1-19% and velocity does not follow.
   - *Accept:* on the 6 drum strategies, at ≥ 5 levels over the full range, ρ ≥ 0.8 for both notes per bar and mean
     velocity, and the change from lowest to highest level is ≥ 15%.
6. **Velocity invariance of `rhythm.accent_alignment` (X6).**
   - *Accept:* under velocity ×0.82, ≥ 90% of the 24 X6 pieces change ≤ 0.05. Alternatively, document the metric as
     velocity-dependent, with its direction.
7. **Persistent workspace locks and a false-refusal measure (X4, SeraEdit comparison).**
   - *Rationale:* in X4 the lock was a flag in the submitted score. Prior art measures false refusals; we do not.
   - *Accept:* an extended X4 run with these results:
     - a submitted score that clears a lock flag is refused 100% of the time;
     - an MCP or provider actor gets the same refusals as the CLI;
     - of ≥ 80 valid edits made after locks exist, the number wrongly refused is reported, with a target of 0.
8. **Ranking: show the trade-off set (X7).**
   - *Rationale:* the composite top 3 is no better than a random ranking at covering the non-dominated set.
   - *Accept:* candidate views show the non-dominated set and the objective values. Any composite reports its profile
     and weights, and flags profile mismatches with the brief's genre.
9. **Run the blocked LLM arms (needs a new owner cap).**
   - *What:* RQ01 (MGL plan vs direct notes), RQ04 (roles vs generalist), RQ11 (matched Claude vs Qwen).
   - *Design:* use the frozen briefs and the paired, clustered statistics in `exp/stats.py`, with free-form prose briefs
     to avoid the X2 ceiling.
   - *Accept:* a preregistration frozen and committed externally before the first run; the spend stays within the cap.

#### 6. Where everything is
- Ledger: [ledger.json](ledger.json).
- Preregistration and deviations: [preregistration.json](preregistration.json), [deviations.md](deviations.md) (16).
- Experiments: [experiments.md](experiments.md), plus scripts in `exp/`.
- Raw outputs: `out/paper-exp/run1/` (gitignored, hashes in [artifact-manifest.json](artifact-manifest.json)).
- Literature: `evidence/literature/` plus the generated register files.
