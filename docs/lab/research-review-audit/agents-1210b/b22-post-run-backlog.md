# B22: consolidated post-run backlog for research and its engineering hand-offs (2026-12-10, about 12:30 EST)

Doc-only research agent, research/paper. Planning only. Nothing was built, run, sent or committed, and no existing file
was edited. This file states no RC1 outcome or adherence value. Where a source gives one, the item cites the section
only.

Purpose: one list, so that nothing deferred on 12-10 is lost after the paid window closes (Sat 2026-12-12 23:59 EST),
the Sunday quiet window and T6.

## Sources read

- `rulings-2026-12-10.md` (RUL), every section present: §1-§5, §17, §18, §3b, §1b, §2b, §4b, §1c, "T1b records",
  §19-§38 and their updates. (§6-§16 are not in this file.)
- `agents-1210/` a1-a9 and `agents-1210b/` b1-b17 (b14 included; b16, b17 untracked at the time of reading).
- `steer13/r2-research-answers.md` (R2) and `steer13/s13-claude-opening.md` (S13).
- Post-run sweep lists: `docs/lab/engineering/rounds/post-experiments-sweep.md` (SWEEP; items 1-17),
  `docs/lab/paper/findings-backlog.md:285`, `rc1-corpus-entries-ruling-draft.md:128`, and the RUL lines that send
  items "to the post-run sweep" (§31, §32 update 3, §36, §37, §38).
- For the MG-1127 id only: `docs/lab/engineering/steer.md` §13.R2a (main 91af73e51, lines 675-676).

## Conventions

- **Owner** is who acts: research, lead (engineering), PM, or owner. "Research + lead" means both act.
- **Trigger** is when the item may start. "Now" means it is zero-cost doc work that may run before Saturday, outside
  any quiet window. "After Sat" means after Sat 2026-12-12 23:59 EST. "After QW" means after Sunday's quiet window.
  "After T6" means after research's "experiments done" verdict. "After R8 merge" means after Round 8 has merged
  into main through batch gates (CLAUDE.md, owner 2026-12-09 ~20:45 EST).
- **Size**: S under about 2 h, M about 2-6 h, L over about 6 h.
- **Cost**: "no" means 0 USD. "yes" means a provider send that needs an owner-approved cap.
- Status words: open, partial, done. Done items are listed only where a later step still depends on them.

---

## (A) Analyses owed

| ID | What | Source | Owner | Trigger | Depends on | Size | Cost |
|---|---|---|---|---|---|---|---|
| PB-01 | Method-10 golden check. Research's own method-10 computation must reproduce the §36 goldens ((20,12,2,16), (35,14,0,1), (1,98,0,1), (27,0,0,27), margin-zero (54,0,0,0) and (0,30,0,0), negative phi (2,97,1,0)) at 90% and 95%, before any T1b, RR or O interval is reported. | RUL §21 N1/N2, §34 G1, §36; b11 | research | now | none | S | no |
| PB-02 | T1 re-report under true method 10, with method 8 shown beside it. Compile the list of RC1 entries that call the mislabelled function; their results are reported as computed, with the method named "Newcombe method 8 (plain phi), labelled method 10 in the code". | RUL §36 rulings 1-3 | research | list now; text after T6 | PB-01 | S | no |
| PB-03 | T1b analysis (tools@6 vs tools@12; medium seeds 4-5 plus the high replicate). Rules: 5% threshold rounds down; scope all run medium cells with a complete-pairs row; 0 accepted cells at a limit gives "not estimable"; attempt-2 dedupe key (line, arm, prompt, seed). | RUL §4b, §34 G2-G5 and T1b; b4 Part 1 | research | after the last T1b line ends (no start after Sat 22:30) | PB-01; T1b lines | M | no |
| PB-04 | T2 analysis (role tokens x role turns, reserve build 8555d5e46). f uses `generation.tool_loops` only (§37 update); reduced caps from wire-log dispatch lines (primary with, sensitivity without); rows 3-24 read from their "-a2" folders; bootstrap `random.Random(20261209)` over blocks; tolerance floor(2n/24); cost = wire-log USD with booked-not-billed beside it. | RUL §34 T2-1..T2-7, §35, §37; b4 Part 2 | research | after T2 block 6 ends | T2 reruns complete | M | no |
| PB-05 | RR analysis. RR-1 gives the replication verdict only; pooled T1 + RR-1 is reported with a method-10 interval and no verdict; cut rule as T1; sample map A 6-7 = RR-1, B 6-7 = RR-2, C4 = RR-3, C5 = RR-5, D3 = RR-4. | RUL §22.1, §34 RR; b4 Part 3 | research | after the last RR line ends | PB-01 | M | no |
| PB-06 | O analysis: F vs O paired completion (primary, 90% method 10), O vs O-min pilot, and O production in a separate table (never a comparison). Rules O-b..O-h of §34 apply; O-c is settled (none found); O-g form guard table is done (b12). | RUL §33, §34 O-a..O-h; R2 Q3; b4 Part 4 | research | after O ends | PB-01; PB-07a | M | no |
| PB-07a | O-a: the dated O-min variant line (tools off or 2 turns) must exist in the rulings file before the first O send. Still listed open in b8. | RUL §34 O-a; b8 "Still open" 6 | lead writes, research checks | before the first O send | `--role-tools off` review | S | no |
| PB-07 | plan16k report (M6a, M6b): labelled plan16k, never pooled with M1-M4, not evidence. Update b6 with the plan length each hot brief needed, so the Round 8 plan limit can be set at 1.25 x the longest completed plan. | RUL §1, §1b, §1c, §27; b6 §6-§8 | research | after M6b ends | M6b run | S | no |
| PB-08 | E32 third line: the exploratory rerun after the Round 8 album-route fix. Before it runs, a dated research note records the build sha, the one changed step with its diff, and that every constant (REUSE_RATE 0.05, MU 0.8, AUC limit, seeds, folds, fixtures) is unchanged. Offline, copied-out binary, new folder, outside any quiet window. Part 2 stays not run unless the owner decides otherwise. The first two lines (frozen not_run; corrected-build re-analysis, deviation item 46) are recorded. | RUL §25 (ii), §29 and its correction; R2 Q1 | research note; lead runs | after MG-1111 passes on a Round 8 build | PB-34 (MG-1111) | S | no |
| PB-09 | E52 disclosure: registered not_run stands, reported with its reason and the cluster count only, as a design finding. A redesigned entry with enough clusters is a candidate for a later study. | RUL §38 | research | disclosure at the register merge; redesign after the 400 USD design settles | PB-16 | S (disclosure); M (redesign) | no |
| PB-10 | Owner-only blind listening session, at most 60 minutes: 20 blind F vs O pairs of 45 s excerpts, then a 10-excerpt garbage screen. Draw seed 20261210, A/B order seed 20261211. RMS -23 dBFS, -1 dBFS peak ceiling; FluidSynth with FluidR3_GM; part B leaves out O comparison and O-min songs. Counts only, own table, never pooled, never primary. Research builds the packet with the tool of PB-35, runs `listening-check`, holds the key outside the folder, unblinds after the sheet is locked. | R2 G9; RUL §34 O-h and listening defaults; b5; protocol O amendment O4 (63de26bfd) | research + owner | after O ends, after QW, once PB-35 exists | PB-35; PB-06 | M | no |
| PB-11 | RC1 analysis fills: RPT supplement table layout for R-1..R-6 (S1, S2, S4, S5); RPT §4 filled from `stage2/room.log` (attempts.md stops at #7); RPT §7 cost per cell; the RPT offline steps P6-P17 (lead runs, research writes), S1-S7, Z1-Z2. | a1 F1, F6, §6; a4 §6.2 | research (lead runs P-steps) | after T6 | T6 | L | no |
| PB-12 | Lead checks owed for the analysis record: (a) list any RC1 raw Wilson bound within 1e-15 of 0 or 1 (reported, not altered); (b) list any registered or Round 8 call of `spearman_halfwidth` with \|rho\| >= 0.999999 (research expects none). | RUL §21 (a5 PD-01), §18 | lead | now | none | S | no |

## (B) Disclosures, register merge and closeout records

| ID | What | Source | Owner | Trigger | Depends on | Size | Cost |
|---|---|---|---|---|---|---|---|
| PB-13 | Write the block-status table into rc1-supplement-block-checks.md's record (XC-02a stage 2 with the reserved-amount exception, XC-02b fit log, XC-02c R-1..R-6 status lines), citing RUL §20.1, §20.3, §20.4, §24. | RUL §19 "status records still owed"; a1 §6 items 1-2; b13 §5 item 1 | research | now | none | S | no |
| PB-14 | XC-03 message record: room at R-6 end; the last evidence line (R-6) ended 06:23 EST 12-10; RR, T1b, T2 and O are not evidence lines. Also the XC-08 / T6-3 spend snapshot with per-line wire sums, RR and MIDI kept apart. | b13 §3.2 XC-03, §3.1 T6-3; a1 F7 | research | now | none | S | no |
| PB-15 | XC-38: fix BLK K14 and the X06 quiet-window rows to "Sunday; E06, E29, E41, E46, E49, then E15 attempt 4". Add a run note that deviation item 41's order ("the quiet window, then MIDI") is superseded by the owner's "Move it after Sat". Correct a1/a4's "7 in the quiet window" to 6 (E04 runs in the normal queue). | a1 F9; b13 §4 risks, §5 item 12; RUL §37 | research | now | none | S | no |
| PB-16 | Merge b8 (items 7-34) into `rc1-disclosure-register.md`, leaving open items marked. Add items for what b8 does not yet carry: the method-8 mislabel and the T1 re-report (§36), the quiet-window failure rule (§37), E52 not_run as a design finding (§38). | RUL §20.8; b8; b13 D1 | research | merge now with open marks; final after QW | PB-17 for the open facts | M | no |
| PB-17 | Lead facts owed for the register: (1) run# and request ids of the 6 stage-2 truncated answers; (2) D1 exact command line per run; (3) per-entry paid-line overlap list for offline entries before the E04 pass; (4) E32-r2 bundle.zip sha256 and storage place; (5) E15 attempt 4 result; (6) request times of the T2 rows 3-24 refusals. (The 0.130600/0.137250 origin is closed by §24's wording; E04's placement reason is logged at 08:54:41.) | b8 "Still open"; RUL §20.9; a3 "Records not found" | lead | now ((5) after QW) | none | S | no |
| PB-18 | E32-r2 bundle.zip (358 MB) route: sha256 in the index, file kept on disk outside git, place named, and research's exclusion note. Check that E15 attempt 4 and E26 bundles will not need zip64 or block a push. | a4 §5.3; b13 T6-2b and §4 risks; b8 item 23 | lead + research ruling | before the final out-repo backup push | none | S | no |
| PB-19 | Rule B wording in the register: entries run before the E04 pass log the paid line at entry start only (offline-run3.sh b5d44dce adds the end line from E04 on). | RUL §24; b8 item 22 | research | at the register merge | PB-17 (3) | S | no |
| PB-20 | Register and analysis labels from the spend rulings: the gap class is "failed results charged to the share, not booked by the ring"; cite key_ring.cpp:638-647; add one run-note line so no reader takes the ring's 0.130600 for the share's figure; T2's booked-not-billed amount is shown beside wire-log cost. | RUL §20.5, §31 (c); a2 §5 Q1, Q7 | research | at the register merge | none | S | no |
| PB-21 | Correction note for `docs/lab/paper/v2/reproduction-rules.md:75` (calls the file sha256 a "blob sha256"). Registered path: not edited. The note goes in TR T12 or the closeout record, and T12's stale `rev13-reproduction-plan.md:90` citation is dropped or reworded. | a4 §6.2 item 17 | research | after T6 (may follow) | none | S | no |
| PB-22 | E04 operator-log line citing deviation item 42 as the release of the nine corpus entries. Confirm it exists. | RUL §19 | lead | now | none | S | no |
| PB-23 | Write the MG-1031 secret-sweep script now (`python -I`, read only, counts and paths only, never a matched value). Use the §26 pathspec form; the pass rule needs a non-zero scanned-file count equal to an independent `git ls-files` count. Test on a planted placeholder in a scratch folder. | RUL §19 sweep brief, §26 tool note, §37; b13 §5 item 7 | research | write now; run after the final backup push (after QW) | PB-24 | S | no |
| PB-24 | T6 chain: XC-01 "research quiet" at lock free (all research agents stopped); quiet window W3; T5 acknowledgement; lead's final backup push (B1); MG-1031 sweep run (S1; on any match the lead removes it and the owner rotates the key); hash snapshots for bin-root (46/46, XC-06/T6-4a) and every run folder against its index (XC-10/T6-4b; paid folders may be hashed now); all-40 status check; XC-04 merge of main and re-read of deviation items 32-46; XC-05 governance/docs ctest through the test token in try mode (rc 2 = not run); T6 verdict on a research/paper SHA. | b13 §3-§4; a4 §6; RUL §19, §37 | research + lead | after Sat, then QW | PB-13..PB-23 | L | no |
| PB-25 | Remaining X06 rows after T6: XC-07, XC-09, XC-11..XC-15; XC-19 step W, then XC-17 Linux and XC-32 macOS (lead or Mac session runs, research reviews); XC-20..XC-23 slot fills and disclosure lines (E15 attempt count, E32, L43 first-attempt refusals, quiet-window line); XC-24..XC-27, XC-28 owner packet relay (literature-scope question, options 1-3, 1 recommended), XC-29 sign-off, XC-30..XC-31 doc cut. | a4 §6.2 items 15-22 | research, PM, owner | after T6 | PB-24 | L | no |

## (C) Engineering items

### C1. Ids already allocated or proposed

| ID | What | Source | Owner | Trigger | Depends on | Size | Cost |
|---|---|---|---|---|---|---|---|
| PB-26 | **MG-1128**: plan-token failure class. Separate plan output limit checked on its own (removes the §1 pair rule); limit set from M6b (at least 1.25 x the longest completed plan); one bounded continuation turn on a max_tokens stop (reserved, logged, never auto-resent); one failure code per stop reason with `stop_reason` recorded first; validator repair count as a setting. Also the five observability items: turns per role loop, a successful loop's outcome, role on each send, a `budget.tokens` counter, `--plan-max-tokens` in result.json. Acceptance b6 §9 A1-A4 offline. | RUL §34 O-c result, §35, §37 update; b6 §8-§9; S13 §2 | lead | after R8 merge (Round 8) | PB-07 | M-L | no (offline); see PB-27 |
| PB-27 | MG-1128 live check L1/L2 (five hot briefs x 3 seeds; other 15 briefs x 1 seed), reported apart from M0-M4 and plan16k. Do not rerun gospel-1 or funk-1 at 8192 meanwhile. | b6 §8 item 6, §9 L1-L2 | lead runs, research rules | after PB-26 passes | PB-26; owner cap | S | yes |
| PB-28 | **MG-1129**: a true Newcombe method-10 function in Python and C++ with the §36 goldens as tests; the existing function keeps its numbers (frozen parity) and is relabelled method 8. No frozen binary or registered script is touched. The "method relabel" ask is this item. | RUL §36 ruling 4, §37 update | lead | post-run sweep (after Sat) | PB-01 goldens | S-M | no |
| PB-29 | **MG-1127** (proposed in steer §13.R2a): MG-375 fullsong variants `plan_only` and `tool_use` on the key ring; the route for the 400 USD tools question. | steer.md §13.R2a; R2 G8 | lead | Round 8, after R8 merge | PB-30, PB-31 | M-L | no |
| PB-30 | **MG-1078 / MG-1079**: real no-send dry run for fullsong with a transport spy (also SWEEP item 1, deviation item 25), unknown keys refused; cumulative share cap, durable reserve, no resend of uncertain requests. Put b9 C1 (fullsong W cells) here or in FS-A. | b9 §3, §4; SWEEP item 1 | lead | Round 8 G18 (start X06) | none | M | no |
| PB-31 | **MG-1101**: final turn without tools at the loop limit (converged on round8/integ). Must be qualified before any 400 USD send; research pins on or off for the study build. | b9 §3, §6; steer §13 G8 | lead; research pins | Round 8 | none | S | no |
| PB-32 | **FS-A** (ids to allocate): fullsong safe spend path (b9 C1 W cells, C2 real mock path and no `--key-file`, C3 per-song cap and share accounting, C9 strict options and no-send refusal tests). Nothing paid runs on fullsong before FS-A passes. About 4-5 h. | b9 §2, §4 | lead | after MG-1078/1079 | PB-30 | M | no |
| PB-33 | **FS-B** and **FS-C** (ids to allocate). FS-B: study inputs (C4 brief and seed input via a ComposeRequest, C5 form size and tool-turn bound, C7 matched prompts where only tool definitions differ; split `--context` out if over 3 h). FS-C: records and resume (C6 checkpoint, settings check, no resend; C8 result.json aligned with aisong, MIDI kept); C10 qualification runs at the end. About 7-10 h together. | b9 §2, §4 | lead | after FS-A | PB-32 | M-L | no |
| PB-34 | **MG-1111**: album-route fix for E32, with its own spec, tests and gate; E39's frozen record and oracle parity untouched (OD-R8-15 keeps E32 "keep, then migrate"). Also gate the non-finite writer fix on round8/e32-nonfinite (c268946b9, `k_status` "infinite"/"not_a_number") through Round 8. | RUL §25 (ii), §28, §29 correction | lead | Round 8 | none | M | no |
| PB-35 | Owner listening packet tool (b5): `studio listen packet` and `studio listen unblind` in `mg_studio_cli`, `mg_evidence listening-check`, small `blind_listening` extensions with MG-284 output byte-identical; planted-fixture tests (b5 §13). Runs on a copied-out Round 8 binary, never in the quiet window. Default placement: a Round 8 item. | b5 §12-§13; RUL §34 listening defaults | lead | Round 8 or sweep | none | M | no |

### C2. Asks with no id yet

| ID | What | Source | Owner | Trigger | Depends on | Size | Cost |
|---|---|---|---|---|---|---|---|
| PB-36 | Per-request reservation journal (so held reservations can be traced to a request). | RUL §24 | lead | Round 8 backlog | none | M | no |
| PB-37 | Driver lessons: stop a driver after a run of consecutive 0-token rc 3 results; a driver-level mocked-400 test of the key switch. | RUL §31 "driver lesson", §32 update 3 | lead | post-run sweep | none | S | no |
| PB-38 | Not used (the listening packet tool is PB-35). | - | - | - | - | - | - |
| PB-39 | Statistics positions (a5): PD-01 Wilson exact boundary values and PD-01b (k = n) fixed in product and stats.py together, no tolerance widened; PD-02 binomial p at n = 0 is null "no trials", McNemar b + c = 0 → 1 written beside it; dated amendment for `mg.stats.indices/1` with its four conditions; TOST conventions written as contract, `tost_paired` waits for the exact HL interval before E63 or any primary use; MG-1109 FR-005 wording note; MG-1046 `unit`, `attempts`, `attempts_affected`, arms never pooled; product rank-biserial field; MG-1083j clusters_1 recheck (research gets 3.3e-13 relative); MG-903/MG-721 contract sentence on the `spearman_halfwidth` clamp. | RUL §18, §21 a5; a5 Summary | lead | after Sat (Round 8, round8/* branches) | none | M | no |
| PB-40 | MG-1102 / MG-1103 / MG-1083h positions (a6): PL-01 new field with the S-6 meaning; PL-02..PL-04 product defects; PL-05 by the S-6 G17 contract; `round_trip_ok` split (`reimport_equal`); a MG-1045 amendment under a new id so a named product component computes N_base, N_scope and scope verdicts (needed before S11-8); G21d as a computed KK case; MG-1103 fixture texts committed as handed over; MG-1083h native SQLite oracle after its three conditions; fault oracle redesigned as a native judge under a new id. Open a6 §5 points 2-7 go with it. | RUL §23; a6 §1-§5 | lead; research answers a6 §5 | Round 8 | none | L | no |
| PB-41 | Round 8 misc positions (a7): MG-1054..1057 spec and task wording fixes before their gate (D1 edge case at spec.md:117-118, D2 wording plus a new id to refuse repeated `--brief`/`--prompt`, D3 T009, D4 wording note plus the [2,2,2] → 1.0 fixture); D1 import map to backlog; MG-1059 FR-009 sentinel rule; MG-1068 recipe description text and a new id for the rock/lofi_hiphop/rnb role-pairing failures; the 12 guide-path replacements and the parity-map path diff in the same commit as the file moves; OD-R8-15 rows (24 migrate, 8 keep-then-migrate, 2 keep). | RUL §21 a7; a7 Summary | lead | Round 8 | none | M | no |
| PB-42 | MG-1099 reader moves that must land before the files merge: `mg_evidence reproduce` gets a pinned commit-and-sha source for `v2/reproduction-rules.md`; the `tools/integrate.py` counting rule moves with Round 8's C++ citations work; `v2/equivalence-checklist.md` goes to the engineering testing volume with its ~20 citing comments repointed; `SOURCES.md` → `sources.md` as a two-step `git mv` with `citations.py` and `test_citations.py` updated together. | RUL §26 items 4, 5, 7, 9; a9 §5 | lead | Round 8 | none | M | no |
| PB-43 | 400 USD study engineering rows not covered above: NE5 song-level acceptability oracle with goldens and planted failures (tool-blind guard list, PB-49); NE6 order file and pair driver (MG-1043/1044 area); NE7 qualification on mock and local Qwen (0 USD) including the loop-limit fix; E18 remainder (BCa and the percentile fallback below 20 non-zero differences via MG-1048, Wilcoxon with Pratt zeros, HL-zeros wording, S3 goldens); R26 exact HL interval at 0.95 with a planted test that a call at the 0.90 default is caught; E19 output path pattern in MidiGenesis-out. | b2 §7; a8 §1.1, §1.4; RUL §21 R26 | lead | Round 8 | PB-29..PB-33 | L | no |
| PB-44 | SWEEP items that need a research ruling first: item 7 (MG-642 album-bible stage output limit 4096; research and owner ruling, since it changes a recorded experiment's stage table); item 13 (E31 B = C: should it give a not_estimable B-C secondary?). Also the missing regen source-list item for the regenerated corpus (no sweep or Round 8 row names it). | SWEEP items 7, 13; rc1-corpus-entries-ruling-draft.md:128 | research ruling, then lead | after Sat | none | S each | no |
| PB-45 | Other SWEEP items, engineering only, listed so they stay visible: 2 runner_slim flake (also findings-backlog FB-019 placement), 3 oracle warning flags, 4 MG-962 D16/D18, 5 pin_manifest on macOS, 6 MG-965 follow-up, 8 MG-896, 9 Round 8 Python to C++, 10 linux-ci glibc record step, 11 macOS branch retirement (deletion needs a separate owner confirmation), 12, 14, 15 redaction bound, 16 fixture shrink (research's two conditions apply), 17 freeze-env refusal. | SWEEP; findings-backlog.md:285 | lead | after Sat | per SWEEP | per SWEEP | no |

## (D) Paper and docs

| ID | What | Source | Owner | Trigger | Depends on | Size | Cost |
|---|---|---|---|---|---|---|---|
| PB-46 | Apply b7's manuscript proposals M1-M36 (exploratory framing, items 42-46, E32 in three lines, new §6.4 for later exploratory studies and owner listening, §7.2 C05/C13, §8.2, §9 items 21-24, §10.3). E32 and protocol O deviation numbers are placeholders filled only from verified files. The manuscript on research/paper has items only up to 41, so it needs main merged first. | b7; R2; RUL §29 | research | after XC-04 merge of main | PB-24 (XC-04) | M | no |
| PB-47 | C05 wording P1-P7 and the CSyMR and ScoreSpeak claim-JSON entries (b17), plus b3's candidate SOURCES rows. Then rerun `integrate.py` and `build_sources.py --offline`, and run governance/docs ctest through the build token before asking for a merge (governed outputs). Give CSyMR's numbers, not "significantly". | b17 §2-§4; b3 "Candidate rows", follow-ups | research | now (outside the quiet window) | none | M | no |
| PB-48 | Reads owed before citing: ScoreSpeak full text (needs the owner or library access; automated fetches refused); Kerby 2014 (rank-biserial form); SMF 1.0 EOT and chunk-length text (PL-05); a5's unverified page details (Schuirmann, Bonett-Wright, Newcombe, Wellek, A&S equation numbers; R and SciPy at n = 0); a8 S3 anchors still unverified (HWC pages for rows 4b-5, Cohen 1960, Schuirmann 1987, Efron-Tibshirani 1993); MCPMark and LiveMCPBench full text. Each is marked verified or dropped. | RUL §21, §23; a5 Summary; a6 §5 item 8; a8 §4 step 1; b3; b17 §4 | research (owner for ScoreSpeak access) | now | none | M | possibly (paywalled access) |
| PB-49 | Songwriter guide section "How to make the best MIDI files (exploratory)": fill each open row from plan16k, T1b, T2, O, O-min, RR and the O4 listening counts; replace guesses with O3 item 3 facts; keep the "exploratory, MIDI lane, not evidence of record" label; keep "effort high vs medium" open unless a direct comparison runs; reconcile the dry-run overstatement figure (about 20x in s6 vs about 67x in s2/b6). | b10 notes | research | after PB-03..PB-07, PB-10 | those analyses | S | no |
| PB-50 | MG-1099 merge execution: paper-side map (a9: 562 files, 527 into topic files, 7 records, 28 deleted) and the outside map (b1: research ends at 19 = 11 topics + 8 records, after the listed holds). AssertionOutline kept whole (20 claims, 80 reasons). Live files (this rulings file, doc-cut packet, X06 checklist, a4, study400-readiness.md, open REV and steering files) merge last, at X06. No registration, frozen or pinned file is edited. | RUL §26; a9; b1 §3-§6 | research | after the experiments end; live files at X06 | PB-42; owner answers PB-F09..F12 | L | no |
| PB-51 | Research ledger and Spec Kit design: b16 recommends Option C (research ledger plus mirrored ids), all eight skills unchanged for RP features. Migration steps b16 §5 after the owner decides. | b16 §4, §5, §8; R2 "accepted without change" | research | after the owner's D1-D3 answer and after R8 merge | PB-F08 | M | no |
| PB-52 | Process proposals from S13 §5 and §7: number deviation entries when appended, not when reserved; one amendment place per study; fixed wording for "RC1 exploratory" vs "post-RC1 exploratory study"; a shorter rulings format. | S13 §5, §7 | research + PM | after T6 | none | S | no |

## (E) The 400 USD study path

| ID | What | Source | Owner | Trigger | Depends on | Size | Cost |
|---|---|---|---|---|---|---|---|
| PB-53 | Settle the single primary question. Research's candidate: tools vs plan-only on full songs, same model, briefs, budget and seeds, loop-limit failure class fixed and qualified first. Any change to a sealed primary is a prospective amendment before any outcome or spend. | R2 G8; S13 §8; b2 | owner (research proposes) | now | none | S | no |
| PB-54 | Revise the b2 design to v2 and write a dispositions record for all 25 b15 findings (fixed, deferred with an id, or rejected with a reason; no blocker or major left open). Blockers: F1 the T arm is handed the primary's own judge (tool-blind guards with a published zero-overlap check, or a P+ validator-feedback arm); F2 "tools" bundles four treatments (P+ control, matched turns and tokens); F3 the all-windows conjunction sits at floor or ceiling (window acceptance share per song as primary, whole-song acceptability as key secondary); F4 the route cannot take a brief (NE3/FS-B). Majors F5-F11, F14, F15, F20-F22, F24 and minors F12, F13, F16-F19, F23, F25 also need a line each. | b15 (4 blockers, 13 majors, 8 minors), §7, §8; b2 | research | now | PB-53 | M | no |
| PB-55 | Brief set (NR1) per b14: about 230 drafts written by fresh no-context sessions under a custodian; seal at least 215; seeded pilot split of 10; at least 205 withheld; grid of genre, mode, tonic, metre, tempo, length, sections, tracks, difficulty; MG-1110 overlap audit against every earlier set (0 open, 0 hard, 0 exact, 0 attribute duplicates); salt drawn and committed by hash before the seal; format `mg.study400t.brief/1` matching NE3. The research lead never sees brief text before the main block ends. About 35-60 agent hours. | b14 §0-§9 | custodian session + PM; research rules | after FS-B's input contract is fixed and MG-1110 is usable | PB-33; BQ answers (PB-F07) | L | no |
| PB-56 | Research rows that transfer from a8: R08 novelty text naming the closest alternative (b3 gap sentence, cautious form); R12 protocol assembly as one frozen file (no `<P06>` left; analysis names the oracle commit; R26 closed; O16 proposed as moot; O07 removed); R13 gates readiness note; R19-R21 inclusion, list freeze and re-check on the new set; R24 command list; R25 hand goldens (all-ties, 19/20 non-zero edge, HL [0, 0]); N1 method-10 wording by number only with a row where 8 and 10 differ; N2 level as a tested parameter; N3 per-arm SD named in a dated note in the funding-triggers companion record before it is read. | a8 §1.2, §1.5, §4; b2 §7; RUL §21 | research | now (R08, R24, R25, N1-N3); rest after PB-54 | PB-54 | L | no |
| PB-57 | New research rows: NR2 guard list and bands (tool-blind, published overlap check); NR3 form ladder (full 160 bars, then 3 sections and 64 bars, then 4 tracks) and the tool-turn bound N, frozen from FS-A's dry-run W before the pilot; NR4 route ruling (fullsong, or aisong T0 only if NE1-NE7 cannot pass); b9 §6 decisions (information asymmetry or `--context chords` for both arms; T-only check-draft sentence, neutral per b15 F6; critique rounds 0; MG-1101 on or off; cap rule; T-only options with `plan_only` refused or ignored). | b2 §7; b9 §6; b15 F1, F6 | research | after FS-A dry run exists | PB-32, PB-54 | M | no |
| PB-58 | Amendments. A (expected 005): release of the F2 family, arm D and the 80 USD reserve as "not run (re-scoped)", F1 "not run" or a 0 USD side study; B (expected 006): protocol 400-T with T1' cost, T2' technical validity, T3' noise, T4' pooled share in [0.10, 0.90] shown without direction, T5' sealed briefs and NE1-NE7 passed. The old R22 amendment 005 (T1e, floor 60, three arms) becomes obsolete under the re-scope; which text takes number 005 depends on O19. A prospective amendment also removes O07 (volunteers), and O4-style listening rules apply to the study. | b2 §8; a8 §1.2 R22, §1.3 O19; R2 Q7, G9 | research drafts; owner approves with quoted words and time | before any pilot send | PB-53, PB-54, PB-F01 | M | no |
| PB-59 | O and O-min results as design input only: O-min (tools off or 2 turns vs O's 32) informs the turn budget and the plan-only arm, never the sealed primary's direction. | steer §13 G8; b7 F5-F6 | research | after PB-06 | PB-06 | S | no |
| PB-60 | Preregistration (P06): all b2 §9 checklist rows ticked (amendments sealed, route and settings frozen, per-song cap from W, primary and guards and goldens frozen, analysis method 10 at 95%, brief set sealed with seed draw and order file hashed, owner Q1-Q3 answered, venue and reviewer named, listening plan frozen if used). | a8 §4 step 9; b2 §9 | research; owner names venue and reviewer | after PB-54..PB-58 and the R8 engineering rows | PB-43, PB-55..PB-58, PB-F02..F03 | M | no |
| PB-61 | Paid pilot on the qualified release, then T1'-T5' recorded and n fixed before the withheld set opens. New keys are needed after the Dec 13 expiry. | b2 §8-§9; a8 §4 "after P06" | lead runs; research reads triggers; owner activates keys | after PB-60 and owner key activation | PB-60; PB-F02 | M | yes |

## (F) Owner questions pending

Quoted as questions. "Rec." is research's or the source's recommendation.

| ID | Question | Source | Blocks |
|---|---|---|---|
| PB-F01 | "When is the 400 USD paid part funded, and do you seal amendment 005 now?" (O19; Rec. approve the amendment now, decide money at the funding decision. Under the re-scope, which text takes number 005 also needs the answer.) | a8 §1.3; a4 §6.2 item 20; S13 §8 decision (2) | PB-58 |
| PB-F02 | "Which keys and budget do you activate for the 400 USD study, after the Dec 13 expiry, and which terms version applies per key?" (O17, O21) | a8 §1.3; b2 §7 Q2 | PB-61 |
| PB-F03 | "Is the study labelled exploratory or confirmatory, where is it preregistered (private timestamped commit or public registry), and who is the independent research and statistical reviewer?" (b2 Q1, O08, O09) | b2 §7; a8 §1.3; S13 §8 decision (3) | PB-60 |
| PB-F04 | "What is the single primary question: do the MCP tools improve full MIDI songs (tools vs plan-only), with scoped editing as a secondary or later study?" (G8) | R2 G8; S13 §8 | PB-53 |
| PB-F05 | "Which model and effort are pinned, and are oracle or product values primary?" (O06, O12) | a8 §1.3 | PB-60 |
| PB-F06 | "Do you confirm that O07 (volunteers and consent) is removed by a prospective amendment, and that the study's listening is owner-only, at most 60 minutes, counts only?" | R2 Q7, G9; a8 §1.3 O07, O20 | PB-58 |
| PB-F07 | "Who is the brief custodian, is the PM the salt holder, and do we keep about 215 sealed briefs if n stays under 150?" (BQ1-BQ3; Rec. a fresh PM-started session with you as fallback; yes; yes) | b14 §11 | PB-55 |
| PB-F08 | "Research ledger: option C, A or B; the ledger file in `.autonomy/` or `docs/lab/paper/`; do new research specs follow OD-R8-5; and does 'specs' in CLAUDE.md's research section mean MG specs only?" (b16 D1-D3 and wording; Rec. C, `.autonomy/`, yes, yes) | b16 §8 | PB-51 |
| PB-F09 | "During the 400 USD study, do the five funding-trigger files retire once the protocol quotes them verbatim (research stays at 19), or stay as files until the study ends (24)?" (Rec. retire) | b1 §6 Q1 | PB-50 |
| PB-F10 | "Does rulings §26 item 3 (bytes at a named commit plus a locator row) cover the five deviation-pinned protocols: rc1-supplement-spend-plan.md, midi-lane-studies-protocol.md, t2-order.txt, t1b-protocol.md, rr-replication-protocol.md?" | b1 §6 Q2 | PB-50 |
| PB-F11 | "Where do the 167 hand-off files outside the research set go (reference/ 67, cycles/ 32 the largest)?" (engineering and PM decide; affects the 39-file cap) | b1 §6 Q3 | PB-50 |
| PB-F12 | "Is trackA-commands.md frozen before Track A runs?" (if so it joins the pinned set until the Track A record exists) | b1 §6 Q5 | PB-50 |
| PB-F13 | "What is O's no-go time, and where does its money go if v2 is late?" (Rec. no-go Fri 18:00, money back to frozen-lane production) | S13 §3, §8 decision (1) | O lane |
| PB-F14 | "Do you give the words for the REAPER Lua exception in the lead session, so CLAUDE.md can carry it?" | S13 §6, §8 decision (4) | DAW automation work |
| PB-F15 | "Should E32's part 2 stay not run?" (stays not run unless you decide otherwise) | RUL §25 (ii) | PB-08 |
| PB-F16 | "For MG-642's album-bible stage limit of 4096, do you approve a change to a recorded experiment's stage table?" (research ruling first) | SWEEP item 7 | PB-44 |
| PB-F17 | "Can you or someone with library access supply the ScoreSpeak full text?" | b17 §4 | PB-48 |
| PB-F18 | "Which literature-scope option do you choose for the XC-28 packet (options 1-3, 1 recommended), and the other XC-28 items (skipped entries, Track C1 ledger gap, parked CUT decisions, reviews.md open items)?" | a4 §6.2 item 21 | PB-25 |
| PB-F19 | "Should a live re-check of the plan-token fix (five hot briefs x 3 seeds, 15 others x 1) get a cap?" | b6 §9 L1-L2 | PB-27 |
| PB-F20 | "Is a redesigned E52 entry with enough clusters wanted in a later study?" | RUL §38 | PB-09 redesign |

Answered on 12-10 and therefore not pending: O4 owner-only blind listening ("Yes, limited evidence", 11:01 EST); the
60-minute listening limit (~10:59 EST); O-min "Fold into O" and "Tools off if ready, else 2" (11:04, 11:08 EST); key
switching through keys 4-5 (§32 updates); E32 "go with whats receommneded" and deviation item 46; MG-1099 "Count
them", "dont lose the assertion outline", "Count after fixing" (§26).

---

## Critical path to the 400 USD study's first paid send, in order

1. **T6 and X06 closeout** (PB-24, PB-25 core rows, J01). Round 8 merges into main only after the experiments end, and
   the study needs Round 8 on main.
2. **Owner fixes the primary question** (PB-F04 → PB-53).
3. **Design v2 with every b15 blocker and major disposed** (PB-54), including the tool-blind guard rule and the P+
   decision.
4. **Round 8 merge into main, then MG-1078/1079 and MG-1101** (PB-30, PB-31), the route's spend and loop-limit base.
5. **MG-1127, FS-A, FS-B, FS-C** (PB-29, PB-32, PB-33): the fullsong `plan_only` / `tool_use` route on the key ring
   with a real no-send dry run, brief and seed input, tool-turn bound, records and resume. MG-1128 (PB-26) lands in the
   same wave so the plan-token failure class is fixed first.
6. **FS-A dry-run W → NR2, NR3, NR4 and the per-song cap** (PB-57), then **brief set written and sealed** (PB-55, after
   the custodian and salt answers PB-F07).
7. **Study tooling and statistics**: NE5 oracle, NE6 pair driver, E18 remainder, R26 exact HL, MG-1129 method 10 with
   goldens (PB-43, PB-28), then NE7 qualification on mock and local Qwen at 0 USD.
8. **Amendments A (005) and B (006) sealed** with the owner's quoted words (PB-F01, PB-F06 → PB-58).
9. **Owner packet and preregistration**: model and effort, venue, reviewer, label (PB-F03, PB-F05), then R12 protocol
   assembly and R13 gates readiness, then P06 freeze (PB-56, PB-60).
10. **Keys activated and the paid pilot's first send** on the qualified release (PB-F02 → PB-61).

## Counts

| Group | Items |
|---|---:|
| (A) Analyses owed | 13 (PB-01..PB-12, with PB-07a) |
| (B) Disclosures, register merge, closeout records | 13 (PB-13..PB-25) |
| (C) Engineering: allocated or proposed ids | 10 (PB-26..PB-35) |
| (C) Engineering: asks with no id | 9 (PB-36, PB-37, PB-39..PB-45; PB-38 unused) |
| (D) Paper and docs | 7 (PB-46..PB-52) |
| (E) 400 USD study path | 9 (PB-53..PB-61) |
| (F) Owner questions pending | 20 (PB-F01..PB-F20) |
| Total work items (A-E) | 61 |
| Items that cost money | 3 (PB-27, PB-61; PB-48 possibly) |
