# Disclosure addendum items 35 and later (draft, 2026-12-10)

Status: draft by a doc-only research agent, 2026-12-10 (written about 11:50 EST). It continues
`agents-1210b/b8-disclosure-addendum-merged.md` (items 7-34), which predates rulings §34-§39. Nothing in
`rc1-disclosure-register.md`, b8, the rulings file or any frozen file was edited. The research lead merges this text
with b8 in a later commit.

Basis:
- `rulings-2026-12-10.md` §34 (with its listening-packet, O-c and O-g lines), §35, §36 (and the §36 update under §38),
  §37 (and the §35 update under it), §38 (and its §35 note) and §39.
- `agents-1210b/b28-rp031-stage1-wire-sum.md` (RP-031 stage 1 wire sum).
- `agents-1210b/b20-offline-entries-integrity.md` (E08, E03, E31, E52 integrity pass).
- Rulings commit times (EST, 2026-12-10): §34 fc202eee4 11:27; §34 packet defaults f2af53f74 11:27; §34 O-c 653410dde
  11:28; §34 O-g df7eb9823 11:29; §35 336942f6a 11:29; §36 ae0957488 11:30; §37 66fc190a9 11:31; §35 update and §38
  78344a10e 11:32; §36 update 1ce3c3877 11:35; §35 note a1034bb4b 11:35; §39 c21390feb 11:38.

Reading rules: as b8. Times are EST. "Effect on evidence" is **none**, **missing** or **changed run**. No RC1 outcome,
adherence value, rank, metric or score is stated. Where a ruling records a result or an interval, this file names the
ruling only. These are run-notes disclosures, not deviation rows, unless an item names a deviation item.

Numbering continues b8. RC1 items are 35-41. Post-RC1 exploratory items are 42-48.

---

## Proposed text (paste after item 34)

### Addendum 2026-12-10, part A continued: RC1 (items 35-41)

35. **Newcombe method 8 labelled "method 10" in the stats code; no RC1 registered entry uses it.**
    - **What happened:** research checked Newcombe 1998 (Statistics in Medicine 17:2635-2650, p. 2639). Method 10 is
      method 8 with a continuity-corrected numerator of phi. The repo function `paired_risk_difference`
      (scripts/experiments/stats.py:558-578) and its C++ port (src/analysis/experiment_stats_proportion.cpp:220-242)
      compute method 8 (plain phi) under the label "method 10". Their test (tests/r6/stats/test_effects.py:122-133)
      uses the same plain formula, so it could not catch this. The corrected numerator reproduces 17 of 18 method-10
      rows of Newcombe's Table III; plain phi reproduces 7. `tost_paired_proportions` (stats.py:784-790) and
      `studio stats proportion` paired (studio_stats.cpp:344) inherit the label. The Round 8 stats oracle
      (round8/integ-next, tests/oracles/stats_methods/proportion.cpp:145-176, goldens newcombe_paired_score.json)
      repeats the plain formula under the method-10 label.
    - **RC1 scope (b18):** no RC1 registered analysis calls the function. It is listed as not validated for entries
      (validated_methods.json:332-334; stats.py:1931-1936), and the paired-binary entries (E10, E29, E32, E50, E52) use
      exact McNemar. Paper v1's post hoc Newcombe intervals (docs/lab/paper/exp/posthoc_genre.py:22-40) are true
      method 10 and need no change.
    - **Disclosure line:** "The stats library's paired risk-difference interval computes Newcombe method 8 but is
      labelled method 10. No RC1 registered entry uses it. The one reported interval it affected is the post-RC1 T1
      MIDI study, re-reported under method 10 (item 42)."
    - **When:** found and ruled 11:30-11:35 EST, 2026-12-10.
    - **Effect on evidence:** none for RC1.
    - **Ruling:** rulings §36 rulings 1 and 4; §36 update (under §38). Fix is MG-1129 (post-run sweep): keep the
      existing function's numbers (frozen parity), relabel it method 8, add a separate method-10 function in Python and
      C++ with the §36 goldens, and replace the Round 8 oracle goldens. No frozen binary or registered script is
      touched.
    - **Status:** closed for RC1. Text corrections owed: rev-redteam-fix-log-b.md:29, r8-oracle-protocol-review-2.md:15
      and :97, scripts/experiments/README.md:153. The 400 USD study's oracle row stays blocked until the oracle is
      fixed.

36. **E52-r2: not_run by the registered validity guard; no rerun, no re-analysis.**
    - **What happened:** E52-r2 exited 7 at 11:29 EST after 46 minutes. summary.json gives result_outcome not_run,
      reason "method_not_validated: cluster_bootstrap_ci below 12 clusters". Selfcheck and preflight passed; the
      manifest's extra `cluster_count` check is `fail`. The lead reviewed it as a registered method guard, not an
      infrastructure fault (operator log lines 38-39). Outputs are kept in MidiGenesis-out/rc1/offline/E52-r2
      (manifest 74c70124…, plan 52f271e7…, registry b70ad7ab…).
    - **Why it is not treated like E32 (item 21):** E32 failed on a code fault in a registered method, so a corrected
      build could compute the registered analysis. E52 was stopped by the registered guard working as designed: the
      data have fewer clusters than the method's validated minimum. Any re-analysis would be a new, unregistered
      analysis.
    - **Disclosure line:** "E52 is not_run: its registered validity guard refused the cluster bootstrap because the
      data have fewer clusters than the method's validated minimum. This is a design finding (the entry was
      under-clustered for its registered method). No estimate is reported."
    - **When:** run 09:52:58 to 11:29:54 EST, 2026-12-10 (the bundle stage took about 51 min after the run ended at
      10:38:55); ruled 11:32 EST.
    - **Effect on evidence:** missing (E52 estimate, by registered rule).
    - **Ruling:** rulings §38.
    - **Status:** closed. Reported with its reason and cluster count only. A redesigned entry with enough clusters is
      listed in the post-run backlog as a candidate for a later study.

37. **Quiet window: six entries, a no-rerun failure rule; E04 moved to the normal queue.**
    - **What happened:**
      - The quiet window holds 6 entries: E06, E29, E41, E46, E49, then E15 attempt 4.
      - E04's "HELD (quiet window)" line was not a load hold. The operator log at 08:54:41 shows the hold was the
        corpus condition (d), lifted by deviation item 42 (item 20). E04 therefore runs in the normal driver queue,
        not in the quiet window.
      - A quiet-window entry that fails is recorded not_run with its failure reason and log. It counts as recorded for
        T6 and is not rerun inside the window. A later exploratory rerun needs its own deviation entry.
      - The 15-minute MidiGenesis-out backup pauses for the quiet window and resumes after T5.
    - **When:** ruled 11:31 EST, 2026-12-10, before the window opens.
    - **Effect on evidence:** none (rule fixed before any quiet-window entry runs). A quiet-window failure, if any,
      would be missing under this rule.
    - **Ruling:** rulings §37; deviation item 42; rulings §5, §19.
    - **Status:** rule fixed. E04's placement is settled. E15 attempt 4 is still to run.

38. **RP-031 stage 1: share rise equals the wire sum, 9.235848 USD; no gap growth.**
    - **What happened:** the stage 1 wire-log sum over its eight run folders (02-ab, 03-d, 04-c-P001..P006) is
      9.235848 USD. The research share rose 59.320934 -> 68.556782, delta 9.235848, difference 0.000000 in every folder.
      The ring rose 59.097536 -> 68.333384 by the same amount, so the share-vs-ring gap stayed 0.223398 through stage 1.
      228 dispatched, 228 results, 228 ok; 0 without result, 0 uncertain not resent, 0 refused by cap. No truncated
      answer of the item 10 class and no failed-after-send request occurred. 17 results stopped at max_tokens but were
      ok with usage reported, charged at reported usage and booked by the ring, so they are not in item 10's class.
      Two runs sent no paid request: 01-connect (rc 3, keyfile.path_empty; its one transport attempt was the loopback LM
      Studio probe) and 04-c-P001 attempt 1 (rc 2 before dispatch). Both left share spent unchanged. Ring reserved stayed
      0.130600 (the pre-stage-1 hold, item 11). Key-1 was active throughout; no switch.
    - **When:** wire span 17:34:37-18:14:50 EST, 2026-12-09; reconciled 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** K06; rulings §20.4, §20.5, §24; agents-1210b/b28.
    - **Status:** closed. It confirms that item 10's gap growth starts at stage 2. The XC-08 stage 1 line is filled;
      T6 item 3 no longer names stage 1 as open.

39. **Offline entries E08, E03, E31 and E52: process integrity pass.**
    - **What happened:** a read-only check (hashes and file reads, no binary run) covered the four entries' records.
      All four ran on the frozen bin-root (46 of 46 files match the cddd8b152 manifest by sha256 and size), from the
      clean run root 3b30d4a9b, with the frozen entry text, fixture set (manifest b9cc8ccd…, set e274c2e7), evidence
      registry (b70ad7ab), multiplicity registry (7b3c1117) and claim-table rules (4c3d727d). The driver binary hash
      equals the frozen value on every operator-binary line. Selfcheck build identity reads sourceCommit 3190b5597,
      Release. The outbound probe shows no endpoints and no violations; manifests carry `mock: false`, `mode:
      registered`, `of_record: true`. In each folder the journal is complete (8 records, every checksum recomputes),
      every journal output hash matches disk, the bundle agrees with disk (the one difference is the journal itself,
      whose bundled copy is a verified prefix), and the recorded-inputs index matches the manifest. The E03 and E31
      song indexes match disk with no unindexed file. E08, E03 and E31 ended rc 0, process outcome complete. E52 is a
      consistent record of a refused run (item 36).
    - **Notes, not failures:** the run-root diff against 3190b5597 is 3 provenance files only
      (evidence-build.json, freeze-env.json, qt-listing.txt). E08's 595 call timeouts are the entry's designed kill
      moments, not exclusions. E31's `deviations.md` holds 4 pre-written deviation and method notes that research
      still has to rule on. Two path corrections: the frozen entry text is docs/lab/round6/experiments-r6.md and the
      entry hashes are in scripts/experiments/frozen.json.
    - **When:** entries ran 08:51:35-11:29:54 EST, 2026-12-10; checked about 11:45 EST.
    - **Effect on evidence:** none.
    - **Ruling:** none needed (check only); agents-1210b/b20.
    - **Status:** closed, except E31's 4 deviation notes (research ruling owed) and item 40.

40. **E52 bundle, and E03/E31 song files, not yet stored in the run repository.**
    - **What happened:** the 11:25 MidiGenesis-out backup (78434d178) ran before E52 ended. E52-r2's bundle.zip
      (147.6 MB, sha256 473bea03…) and bundle-manifest.json are untracked; E52-r2.txt and journal.jsonl are modified.
      The bundle is over GitHub's 100 MB file limit and has no split parts or sha256 sidecar, unlike E08 and E03, whose
      bundles are split with tracked parts. Separately, the E03 and E31 song files (9,216 and 1,296 indexed files) exist
      only under the worktree rc1-exec2/out/experiments/; only their index hash is in the summary and in the
      repository. Removing that worktree would lose them.
    - **When:** found about 11:45 EST, 2026-12-10.
    - **Effect on evidence:** none on any result. It bears on "experiments done" item 2 (every record saved to
      MidiGenesis-out with its sha256 index), as item 23 does for E32-r2.
    - **Ruling:** none yet.
    - **Status:** open. E52's bundle needs the same split and sidecar as E08 and E03. The E03 and E31 songs need a copy
      or backup before any worktree cleanup.

41. **Operator-log concurrency field repeated; operator log carries result values.**
    - **What happened:** every operator-log line since attempt 2 (21:37, 2026-12-09) reads "concurrent paid line:
      room.log:21:29:37 var-a start | Round 8 agents active: 6". The E08-E52 lines (31-37) repeat it unchanged, so it
      likely does not show the load at run time. The same lines also print each entry's result field next to the
      process fields.
    - **Disclosure line:** "The operator log's concurrency field repeats one start-time value for entries run on
      2026-12-10. The paid lines that ran during each entry are taken from room.log and the MIDI run logs, not from that
      field."
    - **When:** 2026-12-09 21:37 onward.
    - **Effect on evidence:** none. No integrity check uses the field.
    - **Ruling:** Rule B (register); rulings §24 (item 22).
    - **Status:** open, joined to item 22's owed per-entry overlap list, which now also covers E08-E52. Reader rule:
      outcome-blind readers use the `Exx.txt` process fields, not operator-log lines 31-37.

### Addendum 2026-12-10, part B continued: post-RC1 exploratory studies (items 42-48)

None of these lines is an RC1 entry or evidence of record. Each is labelled exploratory and never pooled with RC1.

42. **T1 MIDI study interval re-reported under true Newcombe method 10.**
    - **What happened:** T1's published interval named method 10 (midi-lane-studies-protocol.md:39-40;
      t1-report.md:28) but was computed with plain phi, which is method 8 (item 35). Research recomputed T1 under method
      10 at 90%. The method-8 limits also carried a double rounding in the lower limit.
    - **Disclosure line:** "T1's interval was first reported under method 8 labelled method 10. It is re-reported under
      method 10 (rulings §36 ruling 3). The T1 verdicts are unchanged."
    - **When:** ruled 11:30 EST, 2026-12-10.
    - **Effect on evidence:** changed run (re-analysis of the same T1 data; nothing re-sent). Not RC1.
    - **Ruling:** rulings §36 rulings 2-3; §36 update. All post-RC1 analyses (T1b, RR, O, the 400 USD study) use true
      method 10, with method 8 beside it as a sensitivity row. The O driver computes no intervals, so no paid tooling
      depends on MG-1129.
    - **Status:** closed. The method-10 and method-8 limits are in §36 ruling 3 and are not restated here.

43. **Pre-outcome analysis rulings for T1b, T2, RR and O.**
    - **What happened:** before any T1b, T2, RR or O outcome was read, research adopted b4's defaults, with G1 settled
      by §36:
      - **General:** a cell's outcome is its last attempt that reached the model, deduped on (line, arm, prompt or
        brief, seed) (G2). "Provider-refused" means refused before any answer and not successfully rerun; failures
        after an answer are outcomes (G3). A cap or budget refusal mid-cell is operational missingness, excluded from
        the primary and counted failed in a sensitivity row; T2's `budget.tokens` refusals stay outcomes under A4 (G4).
        Cost is billed wire-log USD, with booked-not-billed beside it (G5).
      - **T1b:** the 5% threshold rounds down (as T1's A2). Scope is all run medium cells, with a complete-pairs row;
        0 accepted cells at a limit is "not estimable" and fails (c).
      - **T2:** blocks with 0 role loops count for the tokens estimand only; a complete block has all 4 rows with an
        analysable final attempt; a route failure after tokens is a failed outcome; tolerance floor(2n/24); bootstrap
        with Python `random.Random(20261209)`, `choices` over blocks, nearest-rank percentiles, and [0, 0] does not
        exclude 0; rows 3-24 are read from their "-a2" folders.
      - **RR:** RR-1's verdict is the replication criterion only. Pooled T1 + RR-1 is reported with a method-10
        interval and no verdict. The sample map is fixed (A 6-7 = RR-1 direct, B 6-7 = RR-2, C4 = RR-3, C5 = RR-5,
        D3 = RR-4).
      - **O:** the T0/T2 line is written before the first O send (O-a; item 48). A transport failure after tokens is
        "not complete", with a sensitivity row excluding those pairs (O-b). Complete means rc 0, a committed song and an
        indexed .mid (O-d). §33 yields and key-5 stops are missing reasons, not failures (O-e). Pairs are numbered 1-40
        in fixed brief order, seed 4 before seed 5; odd pairs run O first, even pairs O-min first, and the pinned order
        file must match (O-f). Listening seeds are fixed (O-h; item 45).
    - **Disclosure line:** "Before these rulings research had seen only the two aggregates already disclosed in §27 and
      O1 (b4)."
    - **When:** recorded 11:27 EST, 2026-12-10 (fc202eee4).
    - **Effect on evidence:** none (rules fixed before outcomes).
    - **Ruling:** rulings §34 (G1 by §36).
    - **Status:** fixed. These rules settle how item 30's attempt-2 cells are analysed (G2, T2-7).

44. **T2 field mapping fixed before any T2 row was read; a later commit-count glimpse.**
    - **What happened:** from the lead's map of real_validation.cpp at 8555d5e46, research fixed: role loops =
      `generation.tool_loops` (the lead then confirmed `generation.tool_loops_durable` is a subset, so the denominator is
      `tool_loops` alone); failed loops = entries in `generation.tool_loop_failures[]` with code `response.tool_input`,
      `response.truncated`, `tool.loop_limit` or `budget.tokens`, each counted once; h = count of `tool.loop_limit`
      entries; approved proposals = `generation.proposals.approved`; completed song = `final.committed` true; USD =
      `wire_log_totals.charged_usd`; plan validity = `plan.status` and `plan.real_path`. Reduced caps are not in
      result.json: they are counted from wire-log dispatch lines whose `max_tokens` is below the cell's
      `role_max_tokens` (plan call excluded), added to the numerator with f capped at 1 (primary), and left out in a
      sensitivity row. Not recorded and so not reported: turns per role loop, a successful loop's outcome, role per send
      and a budget.tokens counter.
    - **Commit-count glimpse:** at about 11:35 EST a song-keeping check (b23) read `final.committed` on T2 rows while T2
      was running, so research learned per-attempt commit counts, a T2 secondary. The T2 rules (§34, §35) were fixed
      before this and none was changed after it.
    - **Disclosure line:** "During T2, a song-keeping check read the per-row commit flag, so research saw per-attempt
      commit counts (a T2 secondary) before the analysis. All T2 analysis rules had been fixed earlier and none changed."
    - **When:** map ruled 11:29 EST; denominator settled 11:31-11:32 EST; glimpse note 11:35 EST, 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 T2-4, §35, §35 update (under §37), §35 note (under §38). The five unrecorded fields and
      `--plan-max-tokens` in result.json go to MG-1128.
    - **Status:** closed.

45. **Listening packet defaults (protocol O amendment O4).**
    - **What happened:** research confirmed b5's packet defaults. The draw seed is 20261210 and the A/B order seed is
      20261211. Part B's garbage-screen pool leaves out O comparison and O-min songs. Loudness is matched by RMS (-23
      dBFS, -1 dBFS peak ceiling), not LUFS. Short material is padded with silence; the excerpt start is never moved
      earlier. The renderer is FluidSynth with FluidR3_GM; the oscillator is used only by a dated ruling and only for a
      whole packet. MG-500 A/B alignment and MG-632's inferential ranking are not used.
    - **When:** 11:27 EST, 2026-12-10, before any listening packet was built.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 O-h and packet-defaults line; protocol O §5 amendment O4 (item 32).
    - **Status:** fixed. Packet tooling is an engineering hand-off (b5).

46. **Protocol O form guard: stated-form rules fixed from the brief texts.**
    - **What happened:** no code implements the form guard; it exists only in protocol O's wording and only reports.
      Before any O song is read, research fixed a per-brief stated-form table from the brief texts
      (m-batch-briefs-v1.txt, sha256 76e4d18c…6994; table in b12) and three rules: (1) the five ambiguous rows keep
      their ranges (pop-1 8-9, latin-1 5-6, jazz-1 3-4, chiptune-1 4 or more, gospel-1 4-5), and a count inside the
      range is "within"; (2) length uses the run option `--duration 180` with ±20% (144-216 s), measured to the last
      note end; (3) sections are scored by count only, not label or order. Key, tempo and metre are checked exactly as
      stated; trap-1's "half-time feel" is 4/4.
    - **When:** 11:29 EST, 2026-12-10, before any O send.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 O-g and its form-guard line.
    - **Status:** fixed.

47. **O-c: no 0-token billing refusal among the M3 (F arm) cells.**
    - **What happened:** the lead scanned M3-run.log (95 lines) and all 40 M3 result.json files. None holds a credit,
      usage-limit or billing refusal. The only failure codes are provider.max_tokens and response.truncated. The 11
      rc 3 stops are plan refusals or max-token stops after tokens were produced. No F cell becomes operational
      missingness under O-c.
    - **When:** 11:28 EST, 2026-12-10.
    - **Effect on evidence:** none.
    - **Ruling:** rulings §34 O-c result. The plan-token fix is Round 8 MG-1128 (citing 7c01540bd).
    - **Status:** closed.

48. **O-min = T0 (`--role-tools off`) on binary 65bcd68d7, recorded before any O send.**
    - **What happened:** research reviewed branch chore/reserve-role-tools-off, head 65bcd68d7 on a5e6992e2 (one commit,
      two files), reading the full real_validation.cpp diff. With tools off, each role asks in one plain request with
      no tool loop. Invalid values, off combined with role tool turns, use on any command but aisong, and a resume with
      the other value all exit 2 with nothing written or sent. Off records `role_tools: "off"` and role_tool_turns 0.
      O6's three conditions held: (a) identity report 63/63 files identical between a5e6992e2 and 65bcd68d7, and the
      copied-out mg_qt_tests.exe has sha256 128b46a9…1dfa (MidiGenesis-out/reserve-build/v2-tools-off-65bcd68d7/release);
      (b) `TestRealValidationConnect::reserveRoleToolsOff` passes, and the targeted ctest ran 358/358 passed; (c)
      research GO.
    - **Condition:** O and O-min both run this one copied-out binary. If the base-build check adds commits to
      a5e6992e2, the merged binary needs a new identity report and copy-out and a research re-check before the first O
      send; if that check fails, O-min falls back to T2 under O6, recorded before any send. The choice never switches
      once O has started.
    - **Report caveat:** each role's user turn can differ between arms because the songs develop differently; system
      prompts are byte-identical up to the tool guidance. The contrast is "tools offered (with loops) vs one plain turn
      per role". The O-min line keeps the label "exploratory tool-turn pilot" (as O5), and calls per song are reported
      beside it.
    - **When:** 11:38 EST, 2026-12-10 (c21390feb), before any O send.
    - **Effect on evidence:** none (before any O send).
    - **Ruling:** rulings §39; protocol O §5 amendment O6; rulings §34 O-a.
    - **Status:** closed, unless the base-build check changes the binary.

---

## b8 items whose text the new rulings change

| b8 item | What changes | Source |
|---|---|---|
| 10 | Stage 1 had no gap growth (0.223398 unchanged; 228/228 ok). Growth starts at stage 2, as item 10 implies. Add a stage 1 pointer to item 38. | b28 |
| 18 | Block spend lists stage 2 (61.840040) but not stage 1. Add "Stage 1 9.235848 (share 59.320934 -> 68.556782, = wire sum)". | b28 |
| 19 (E15) | The quiet window holds 6 entries, E15 attempt 4 last. If attempt 4 fails it is recorded not_run with reason and log, counts as recorded for T6, and is not rerun in the window. | §37 |
| 20 (E04) | Status settled: the hold was the corpus condition (operator log 08:54:41), not load. E04 runs in the normal queue. Replace "If load is the reason … if not …" with this. | §37 |
| 22 (Rule B) | The overlap list owed now also covers E08-E52, whose concurrency field repeats the 21:29:37 start value (item 41). | b20 |
| 23 | Same storage problem now also for E52-r2's bundle.zip, and the E03/E31 songs sit only in the rc1-exec2 worktree (item 40). | b20 |
| 28, 30 | Analysis of the rerun rows is now fixed: last attempt that reached the model counts (G2); rows 3-24 read from "-a2" folders (T2-7); billed wire USD with booked-not-billed beside (G5). | §34 |
| 32 | "Randomised with a recorded seed" becomes the fixed seeds 20261210 (draw) and 20261211 (A/B order); packet defaults per item 45. | §34 O-h, packet line |
| 33 | Status "item 1 amended by O6" now resolved: O-min is T0 (item 48). The O vs O-min pair order is fixed by O-f. | §34 O-f, §39 |
| 34 | Status closes: O-min = T0. The T0 label "exploratory tools-off pilot on development briefs" is replaced in the report by "exploratory tool-turn pilot" with calls per song beside it (§39 caveat). Research should confirm which label the report uses, since O6 and §39 differ. | §39 |

## b8 "still open" list: what these rulings close

| b8 open item | State now |
|---|---|
| 1. Stage-2 truncated answers' run# and request ids | Still open (b28 covers stage 1 only; stage 1 has none of this class). |
| 2. D1 exact command line per run | Still open. |
| 3. Per-entry overlap list (pre-E04-pass entries) | Still open, and widened to E08-E52 (item 41). |
| 4. E32-r2 bundle sha256 and storage | Still open; E52-r2 bundle and E03/E31 songs added (item 40). |
| 5. E04 placement reason and E15 attempt 4 | E04 part **closed** by §37 (normal queue, corpus condition). E15 attempt 4 still open (runs last in the quiet window). |
| 6. O-min variant choice line | **Closed** by §39 (T0, binary 65bcd68d7). |
| 7. T2 rows 3-24 refusal times | Still open. |

## New open items from this draft

1. E31's 4 pre-written deviation and method notes need a research ruling (item 39).
2. E52 bundle split and sidecar; E03/E31 song copies before any worktree cleanup (item 40).
3. Text corrections for the method mislabel at the three files named in item 35.
4. Label check for the O-min line: O6's T0 label versus §39's "exploratory tool-turn pilot" (b8 item 34 row above).

## Not done here

- No register text, rulings line, protocol, deviation log, b8 or frozen file was edited.
- No outcome, adherence value, rank, metric, score or interval value was stated. T1's limits, E52's cluster count and
  T2's commit counts are left in their source rulings.
