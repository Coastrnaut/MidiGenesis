# B40: A-D reuse classification per experiment, and the lesson -> requirement -> next-study crosswalk

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. It answers the two items research accepted in
b29 §1 (R19-09 and R19-18 seeds; RP-A and RP-B in b29 §3). Merge target: T10 (lessons) and T2 (closeout), per b1.
The MG-1099 merge map deletes this note after its content merges.

Nothing was built, run, sent, committed or edited except this new file. No holdout path was opened, listed or searched.
**Outcome-blind.** This note states no RC1 outcome, adherence value, rank, rate or interval. It uses process facts
and rulings only. Where a source holds a result (rulings §29, §36 item 3, t1-report.md), it is cited by section only.

## 0. Sources and keys

- **RUL** = `rulings-2026-12-10.md` §1-§43 (as present; §6-§16 are not in the file).
- **b9** fullsong hand-off (R1-R16, C1-C10, FS-A..FS-C). **b15** red team (F1-F25). **b19** design v2 (2.1-2.12,
  rows FS-B+, FS-D, NE5', NE6', NR1'-NR5', ST-M10). **b20** offline integrity (E08, E03, E31, E52). **b22** post-run
  backlog (PB-01..PB-61, PB-F01..F20). **b29** 13.R3 response. **b6** plan-token failures. **b13** T6 tracker.
  **a4** = agents-1210/a4-offline-and-closeout-tracker.md.
- **MAT** = `docs/lab/round7/run-readiness-matrix-2026-12-08.md`. **REG** = `docs/lab/round6/experiments-r6.md`
  (42 entries, read for the list only). **SPLAN** = `rc1-supplement-spend-plan.md`. **BLK** =
  `rc1-supplement-block-checks.md`.
- **v2** = the next study, the 400 USD tools study, design v2 (b19).

## 1. Classes

| Class | Meaning |
|---|---|
| A | Reusable as is: design, tooling and record can be cited or rerun in a later study without change. |
| B | Reusable with a stated fix: the fix is named, with its id or "unallocated". |
| C | Redesign: the entry or line cannot answer its question on the current route or data; a new design is needed. |
| D | Drop: kept only as a record; nothing in it is reused. |

Rules used:
- The class concerns reuse of the design and tooling, never the result. It says nothing about what an entry found.
- Entries not yet run are classed from their registration and readiness conditions only. They are marked **(prov.)**.
  Their class is final only after T6 (earliest Sun 12-13, b13 §2), when R19-09's per-entry review can read every
  final status. A run that fails changes the class.
- "Run status" is the process status at the time of the sources (b13 §2, a4, RUL §19, §37, §38).

## 2. RC1 offline entries (42 registered)

| Entry | Run id | Run status (process) | Class | Reason | Source |
|---|---|---|---|---|---|
| E01 | MG-772 | queued | A (prov.) | Identity check across configurations; needs core-release and fp-fast-probe configs, present in the evidence build. | MAT row E01 |
| E02 | MG-783 | queued | A (prov.) | Paired brief design; floor condition stated before the run. | MAT; FZ-15 |
| E03 | MG-784 | ran, complete | A | Integrity PASS on every check. Song files live only in the rc1-exec2 worktree; copy before cleanup (custody, not design). | b20 §2 E03, §3 item 2 |
| E04 | MG-770 | queued (normal driver) | B (prov.) | Source c is not_estimable because the MG-286 corpus is absent; the regen source list has no item. Fix: name the corpus source (PB-44, unallocated). | RUL §19; b22 PB-44 |
| E05 | MG-771 | queued | A (prov.) | Cross-drive harness fix e8e9bd6cf already in the gate. | MAT row E05 |
| E06 | MG-775 | queued, quiet window | A (prov.) | runner_slim serial comparison passed; needs a quiet host (run condition, not a fix). | MAT; RUL §37 |
| E07 | MG-774 | queued | A (prov.) | No condition beyond MG-769. | MAT |
| E08 | MG-773 | ran, complete | A | Integrity PASS on every check; kill moments are design timeouts, not exclusions. | b20 §2 E08 |
| E09 | MG-780 | queued | A (prov.) | No condition beyond MG-769. | MAT |
| E10 | MG-781 | queued | A (prov.) | Paired binary uses exact McNemar, not the mislabelled Newcombe function. | MAT; RUL §38 "§36 update" |
| E11 | MG-782 | queued | B (prov.) | Pools are engine seeds of one plan (weight census). Fix: pools from independent plans for any reuse (unallocated). | MAT row E11 |
| E13 | MG-778 | queued | B (prov.) | Reads the regenerated X38 corpus; its census was known before analysis. Reuse needs an unseen corpus (unallocated). | MAT row E13 |
| E14 | MG-777 | queued | A (prov.) | Mock provider, zero transport. | MAT |
| E15 | MG-779 | 3 failed attempts; attempt 4 in the quiet window | B (prov.) | Attempts 1-2 refused (wrong_build, dirty_tree); attempt 3 runner timeout under load; bundle needs zip64. Fix: runner isolation (SWEEP item 2, no MG id) and bundle split route (PB-18, unallocated). | a4 rows E15; RUL §5 (a); b22 PB-18, PB-45 |
| E17 | MG-785 | queued | A (prov.) | Transition variants already labelled exploratory. | MAT |
| E26 | MG-825 | queued (last) | B (prov.) | Census of all bundles; bundles over 100 MB need a split route before push. Fix: PB-18 (unallocated). | MAT; b20 §3 item 1; b22 PB-18 |
| E29 | MG-787 | queued, quiet window | A (prov.) | Tied-pairs rule stated; quiet host needed. | MAT; RUL §37 |
| E31 | MG-788 | ran, complete | C | Primary has no source on this build (`album links` missing); B equals C by construction (material deviation); arm A's `auto log` exit 5 unanticipated; briefs share songs, so units are not independent. Needs a new album design. | RUL §42; b20 §2 E31; MAT row E31 |
| E32 | MG-792 | not_run (analysis_error) | B | Code fault, not design: a non-finite value refused by the canonical writer. Fix: writer fix (round8/e32-nonfinite c268946b9) and the album-route fix MG-1111. Part 2 stays not run. | RUL §22, §25, §28, §29; b22 PB-08, PB-34 |
| E34 | MG-793 | queued | A (prov.) | Constructed corpus, scripted mock. | MAT |
| E35 | MG-794 | queued | A (prov.) | No condition beyond MG-769. | MAT |
| E36 | MG-797 | queued | A (prov.) | No condition beyond MG-769. | MAT |
| E39 | MG-822 | queued (after primaries) | B (prov.) | Only part of the primaries are representable in frozen M-2. Fix: representability in the multiverse spec (unallocated). | MAT row E39; FZ-12 |
| E41 | MG-798 | queued, quiet window | A (prov.) | 3600 s TIMEOUT bound per call is registered; quiet host needed. | MAT change log; RUL §37 |
| E42 | MG-799 | queued | A (prov.) | Step list calls `--step set` only. | MAT; FZ-07 |
| E43 | MG-800 | not_run, holdout_sealed | A | Not consumed; kept under OD-R8-15 ("keep"). Reuse needs MG-776 unseal by the authorized operator. | MAT; RUL §21 (a7) |
| E44 | MG-801 | queued | A (prov.) | Engine families named before output. | MAT |
| E46 | MG-802 | queued, quiet window | A (prov.) | Timing entry on a quiet host. | MAT; RUL §37 |
| E47 | MG-803 | queued | B (prov.) | Two registered pairs were scored and printed by a product test (row 31; fixed in 94c17b899). Fix for reuse: fresh pairs never exposed (unallocated). | MAT row E47 |
| E48 | MG-804 | queued | A (prov.) | n frozen at registration. | MAT |
| E49 | MG-805 | queued, quiet window | A (prov.) | SEED_SHIFT guard refuses non-registered seeds; quiet host. | MAT |
| E50 | MG-806 | queued | A (prov.) | Exact McNemar for the paired binary. | MAT; RUL §38 "§36 update" |
| E51 | MG-808 | queued | B (prov.) | Disclosed disagreement on reference limits stays. Fix: agreed limits (unallocated). | MAT row E51 |
| E52 | MG-809 | not_run (method guard, exit 7) | C | The registered validity guard stopped it: fewer clusters than the method's validated minimum. A redesign with enough clusters is needed; no re-analysis. | RUL §38; b20 §2 E52; b22 PB-09, PB-F20 |
| E56 | MG-811 | queued | B (prov.) | Reanalysis of the regenerated corpus; statuses known before analysis. Reuse as description only, with the limit stated (unallocated). | MAT row E56 |
| E57 | MG-812 | queued | B (prov.) | As E56. | MAT |
| E58 | MG-813 | queued | B (prov.) | As E56; n is the regenerated corpus count. | MAT |
| E59 | MG-815 | queued | A (prov.) | Controls condition stated before the run. | MAT; FZ-15 |
| E60 | MG-816 | queued | A (prov.) | by_construction refusal property. | MAT |
| E63 | MG-817 | not_run, holdout_sealed | B | Not consumed (OD-R8-15 "keep"). Fix before any use: `tost_paired` waits for the exact HL interval (PB-39, unallocated; MG-1048 area). | MAT; RUL §21 (a5); b22 PB-39 |
| E64 | MG-818 | queued | A (prov.) | Fixed pre-cell rule. | MAT |
| E65 | MG-819 | queued | A (prov.) | Census of a frozen set. | MAT |

## 3. RC1 paid lines (RP-031 and the supplement)

| Line | What it is | Run status (process) | Class | Reason | Source |
|---|---|---|---|---|---|
| RP-031 stage 1 | Arms A-D on the tuning prompts, frozen build | ended 12-09 | B | Held reservations from uncertain pre-stage-1 requests cannot be traced to a request. Fix: per-request reservation journal (PB-36, unallocated). Arm B loop-limit stops at `--tool-iterations 2` recorded. | RUL §20.4, §24; SPLAN §2.4 |
| RP-031 stage 2 | P001-P030 on A, B, C, D (k = 10) | PASS (block end) | B | Plan refusals counted 0 under ITT; the cell rule for route failures was ruled mid-lane (§20.6). Fix: plan limit MG-1128; classification rule frozen before the run. | RUL §20.1, §20.6, §23 |
| R-1 (B2-B4) | Arm B, claude-tools, `--tool-iterations 2`, seeds 2-4 | PASS (T3) | C | RUL §20.7 rules arm B's per-protocol row not estimable. The tool bound and final turn need a new design (v2: N = 3 with MG-1101 inside N). | RUL §20.1, §20.7; b19 2.2 |
| R-2 (A-low, A-high) | Arm A effort ablation, bench | PASS (T3) | B | Low and high ran after medium, so drift is confounded with effort. Fix: interleave effort levels in one order file (unallocated; v2 NE6' rotation). | SPLAN §2.3 disclosure; RUL §20.1 |
| R-3 (C3) | Arm C extra samples, aisong medium | PASS (T3) | B | Ran in three segments after a false stop (process check matched a Round 8 test binary); K07 amended for a 503 reserve; cell rule ruled mid-lane. Fix: own-PID lane checks; rules frozen first. | RUL §20.1, §20.6, §20.8, §43 |
| R-4 (C-low, C-high) | Arm C effort ablation | PASS (T3) | B | Plan refusals at low effort are described only; plan-limit class fixed by MG-1128. Order alternated by brief (S4), which is reusable. | RUL §4, §20.1; BLK S4 |
| R-5 (D2) + D1 rank | Arm D retest draw, offline rank | PASS (T3); D1 PASS | B | Five rank attempts wrote the same folders; earlier outputs were overwritten. Fix: each attempt writes its own folder (lane rule, no id). | RUL §3b, §23 |
| R-6 (C4) | Arm C, P001-P015 | PASS (T3) | A | Clean end check; sentinel and standing GO worked as designed. | RUL §2, §2b |

## 4. Post-RC1 lines (exploratory, not evidence)

| Line | What it is | Run status (process) | Class | Reason | Source |
|---|---|---|---|---|---|
| T1 | Bench tools at limit 6, frozen build | done; re-reported | B | The interval was computed with method 8 under the method-10 label. Fix: MG-1129 (method 10 with goldens, method 8 relabelled). Re-report under §36 item 3 (values not stated here). | RUL §36, §40 N1; t1-report.md |
| T1b | tools@6 vs tools@12, seeds 4-5, high replicate | L1 ended; further lines pending | B | Driver pin replaced after the protocol froze (t1brun.sh 0bbd9eb2 for f41514a8, credit gate). Interval must be true method 10. Fix: drivers pinned by hash with a written amendment path (unallocated); MG-1129. | RUL §4b, §23, §27, §40 N2 |
| T2 | Role tokens x role turns, reserve build | running; rows 3-24 rerun | B | ks.sh missed the credit refusal; driver ran on row by row; two driver replacements; reduced-cap rule corrected before reading; several fields not recorded. Fix: MG-1128 observability; driver stop rule and mocked-400 test (PB-37, unallocated). | RUL §30, §31, §32, §35, §41 |
| RR | Replication of T1 (RR-1..RR-5) | wrapper accepted; pending | B | The protocol's T1 interval line is method 8; the replication is read on true method 10. Fix: MG-1129 and the §40 N3 reading. | RUL §22.1, §34 RR, §40 N3 |
| O (F vs O) | Optimised settings vs frozen, MIDI lane | pre-GO | C | O changes several settings at once, so it cannot isolate a factor. Use only as design input (PB-59). v2 splits the bundle instead (P, P+, T). | RUL §27, §43; b15 F2; b22 PB-59 |
| O-min (T0) | Tools-off pilot on development briefs | pre-GO | B | Song context in role turns can differ between arms. Fix: matched prompts checked by request hash (v2 C7/FS-D). | RUL §39, §42 |
| E32 line 1 | Frozen not_run (analysis_error) | recorded | D | Kept as the registered record only. Nothing in it is reused. | RUL §25, §29 |
| E32 line 2 | Corrected-build re-analysis (E32-r3-analysis, deviation item 46) | recorded, verified | B | Reusable as a method once the writer fix passes a Round 8 gate (c268946b9 on round8/e32-nonfinite). Result not stated here. | RUL §28, §29 |
| E32 line 3 | Exploratory rerun after MG-1111 | planned | B | Needs MG-1111 and a dated note fixing every constant before the run; labelled exploratory. | RUL §25 (ii), §29 correction; b22 PB-08 |
| plan16k (M6a, M6b) | Plan limit 16000 on the frozen build | queued | B | Never pooled; per-song bound raised to 75.00 because W exceeded 47.00. Feeds the MG-1128 limit (1.25 x longest completed plan). | RUL §1, §1c, §27; b6 §8 |
| M0-M4 (F) | Frozen-build MIDI production | done / running | B | Plan-token stops share one failure class recorded under two codes. Fix: MG-1128. | b6 §1, §8; RUL §34 O-c |

## 5. Counts

| Group | A | B | C | D | Total |
|---|---:|---:|---:|---:|---:|
| RC1 offline entries | 27 (24 prov.) | 13 (11 prov.) | 2 | 0 | 42 |
| RC1 paid lines | 1 | 6 | 1 | 0 | 8 |
| Post-RC1 lines | 0 | 9 | 1 | 1 | 11 |
| **All** | **28** | **28** | **4** | **1** | **61** |

Offline A: E01, E02, E03, E05, E06, E07, E08, E09, E10, E14, E17, E29, E34, E35, E36, E41, E42, E43, E44, E46, E48,
E49, E50, E59, E60, E64, E65 (27; final: E03, E08, E43). Offline B: E04, E11, E13, E15, E26, E32, E39, E47, E51, E56,
E57, E58, E63 (13; final: E32, E63). Offline C: E31, E52.

## 6. Crosswalk: lesson -> requirement -> use in v2

Columns: **Lesson** is a process fact with its source. **Requirement** is an engineering MG id, a named design row
(b9 FS-*, b19 NE*/NR*/ST-M10), a standing rule, or "unallocated". **v2 use** names where design v2 uses it.
**Flag** marks lessons with no requirement at all (no MG id, no named row, no standing rule).

### 6.1 Route and spend safety

| # | Lesson (source) | Requirement | v2 use | Flag |
|---|---|---|---|---|
| L01 | `fullsong --dry-run yes` is ignored and sends (b9 R1; deviation item 25). | MG-1078 (sweep item 1) | 2.10 blocking row; 0 USD pre-pilot uses a real no-send path | |
| L02 | `fullsong --mock yes` builds the real adapter (b9 R3). | FS-A (b9 C2), id unallocated | 2.10 FS-A; NE7 qualification on mock | |
| L03 | No per-song cap and no worst case W on fullsong (b9 R4, R5). | FS-A (C1, C3); MG-1079 | 2.2 per-song safety cap from the pilot; 2.11 T1'' | |
| L04 | At the full form, T's worst case W cannot serve as a cap (b9 §5). | FS-B (C5), id unallocated | 2.3 F16 form; N = 3 calls per attempt | |
| L05 | Fullsong takes no brief; it always writes the fixed reference (b9 R6). | FS-B (C4) and FS-B+, ids unallocated | 2.6 grid-generated briefs reach the route | |
| L06 | The tool-loop bound is not an option (b9 R8). | FS-B (C5) | 2.2 N = 3 in P+ and T | |
| L07 | Resume does not check settings (b9 R9). | FS-C (C6), id unallocated | 2.10 FS-C | |
| L08 | No song file is kept; result.json lacks process fields (b9 R13, R14). | FS-C (C8) | 2.8 descriptive outputs; kept .mid; cache tokens | |
| L09 | Options fall back silently on bad values (b9 R15). | FS-A (C9) | 2.2 one frozen command list | |
| L10 | Exit 0 does not mean the song is whole (b9 R16). | NE5' acceptance oracle, id unallocated | 2.4 Y and S2 are defined by the oracle | |
| L11 | Plan limit is tied to the run's cumulative output limit; raising one moves both (RUL §1). | MG-1128 | Frozen max tokens in 2.2; plan-token class fixed before the study (b22 PB-53) | |
| L12 | plan16k could not run under its first fixed bound; the bound was raised mid-lane (RUL §27). | MG-1128 (W uses the plan limit) | 2.2 cap set from the pilot, not from W (b15 F10) | |
| L13 | One provider stop is recorded under two failure codes (b6 §8 item 5). | MG-1128 | NE5' provider-side classifier | |
| L14 | Arm B at `--tool-iterations 2` has no per-protocol row (RUL §20.7); loop-limit stops recorded in stage 1 (SPLAN §2.4). | MG-1101 (final turn without tools) | 2.2 MG-1101 counted inside N; pinned on or off | |
| L15 | Route failure after a plan needed a classification rule mid-lane (RUL §20.6). | NE5' classifier; research rule | 2.4 attempt-1 ITT sensitivity; classifier frozen before the pilot | |

### 6.2 Keys, billing and drivers

| # | Lesson (source) | Requirement | v2 use | Flag |
|---|---|---|---|---|
| L16 | The key-switch matcher missed "credit balance is too low" (RUL §31). | ks.sh fix (lane script); mocked-400 driver test PB-37, unallocated | D-6 rerun once; NE6' rerun-once rule | |
| L17 | The driver went on row by row after 0-token refusals (RUL §31 driver lesson). | PB-37, unallocated | NE6' triple driver stop rule | |
| L18 | A cell refused before any token is rerun as the same cell; uncertain requests are never resent (RUL §32 update 2). | Standing owner rule (CLAUDE.md "Paid key switching") | b29 C6; D-6 | |
| L19 | Held reservations from uncertain pre-stage-1 requests cannot be traced to a request (RUL §24). | PB-36 reservation journal, unallocated | 2.9 40 USD reserve covers in-flight holds | |
| L20 | Ring and share book worst cases differently; ring spent understates billing; the credit gate must use the share (RUL §20.5). | Research ruling RUL §20.5 (no id) | Pilot credit gate; 2.8 cost from wire logs | |
| L21 | Booked-not-billed amounts differ from wire-log cost (RUL §31 (c); §34 G5). | Reporting rule RUL §34 G5 (no id) | 2.8 cost per song from wire logs, booked beside | |
| L22 | Driver pins were replaced after protocols froze (T1b, T2) (RUL §23, §30, §32). | unallocated | NE6' driver pinned by hash; changes by dated amendment only | Flag |
| L23 | A lane process check matched another slot's binary and stopped a block (RUL §20.8, §43). | Own-PID rule (standing lesson, agents kill own PIDs) | NE6' driver watches its own PIDs only | |
| L24 | An empty spend read ended T2's driver as if the study were over (RUL §30). | Lane script fix (t2run.sh d4c04da9) | NE6' empty read stops, never ends | |
| L25 | Rank attempts overwrote the same output folders (RUL §23). | Lane rule: one folder per attempt | NE6' attempt suffix folders (as `-a2`) | |

### 6.3 Statistics and analysis

| # | Lesson (source) | Requirement | v2 use | Flag |
|---|---|---|---|---|
| L26 | Repo code and the Round 8 oracle compute method 8 under the method-10 label (RUL §36, §38 "§36 update"). | MG-1129 | 2.8 S2 interval; ST-M10 blocks the analysis | |
| L27 | Wilson endpoints at k = 0 and k = n carry a tiny residue (RUL §21 PD-01). | MG-1048 area (PB-39) | Goldens for the Wilson margins inside method 10 | |
| L28 | The canonical writer refuses non-finite values; one registered analysis failed on it (RUL §25). | Writer fix c268946b9 (Round 8 gate); MG-1111 | NE5' and analysis outputs write null with a status | |
| L29 | A registered validity guard stopped an under-clustered entry (RUL §38). | none as a general check (PB-09 and PB-F20 cover E52 only) | Check each method's validated minimum against n before sealing (2.9) | Flag |
| L30 | `spearman_halfwidth` clamp was an unstated contract rule (RUL §18). | MG-903/MG-721 contract sentence | None in v2 | |
| L31 | `tost_paired` lacks the exact HL interval (RUL §21 a5). | PB-39, unallocated | None in v2 (HL dropped, b19 F19) | |
| L32 | Interval level must be a tested parameter (RUL §21 N2). | PB-43 / R26, unallocated | 2.8 95% level with a planted 0.90 test | |
| L33 | Field maps and counting rules were settled during the runs; one rule was corrected before reading (RUL §35, §41). | MG-1128 (observability) | NE5' field list frozen before the pilot | |
| L34 | Turns per role loop, role per send and a budget-tokens counter are not recorded (RUL §35). | MG-1128 | 2.8 per-window tokens and check calls per arm | |

### 6.4 Design and confounds

| # | Lesson (source) | Requirement | v2 use | Flag |
|---|---|---|---|---|
| L35 | O changes several settings at once and cannot isolate a cause (RUL §27). | b19 2.1 decomposition (P, P+, T) | 2.1 arms; S1 decomposition | |
| L36 | Effort levels ran after the medium cells, so drift is confounded with effort (SPLAN §2.3). | NE6' order file with rotation, unallocated | 2.2 one effort; NE6' Latin rotation | |
| L37 | Role-turn context can differ between arms even with identical system prompts (RUL §39 caveat). | FS-D (C7 hash test), unallocated | 2.2 only tool definitions differ | |
| L38 | Album briefs built from shared songs are not independent units (RUL §42 note 1). | NR1' grid (b19 row) | 2.6 independent grid briefs | |
| L39 | A registered arm pair can be equal by construction on the build (RUL §42 note 3). | unallocated (PB-44 sweep item 13 asks the question only) | T5'' readiness: every primary source exists and arms differ on the build | Flag |
| L40 | A primary can lack its command on the frozen build (`album links`) (RUL §42). | unallocated | NE7 qualification runs every arm end to end before the pilot | Flag |
| L41 | `auto log` could not find the run id from `auto album` (RUL §42; lead facts owed). | unallocated | None in v2 | Flag |
| L42 | Registered pairs were scored and printed by a product test (MAT row E47). | Fixed in 94c17b899; no rule | b14 custody: the analyst never sees brief text | |
| L43 | Corpus censuses were known before analysis (MAT rows E13, E56-E58). | none | 2.6 sealed briefs; 2.11 triggers show no per-arm mean | Flag |
| L44 | An entry's source can vanish from the checkout (MG-286 corpus) (RUL §19). | Regen source-list item, unallocated (PB-44) | None in v2 | |

### 6.5 Custody, records and process

| # | Lesson (source) | Requirement | v2 use | Flag |
|---|---|---|---|---|
| L45 | Bundles above 100 MB need a split route and a sha256 sidecar (b20 §3 item 1; a4 E15 zip64). | PB-18, unallocated | PB-43 E19 output path in MidiGenesis-out | |
| L46 | Entry songs lived only in a worktree, not in the out-repo (b20 §3 item 2). | none (lead copy done, RUL §42) | v2 song keeping in MidiGenesis-out (PB-43 E19) | Flag |
| L47 | The operator log prints result fields next to process fields (b20 §3 item 4). | none | 2.11 trigger scripts print no per-arm mean | Flag |
| L48 | The operator log's concurrency field was stale; the paid line was logged at start only (b20 §3 item 3; RUL §24). | Rule B in offline-run3.sh (lane script) | None in v2 | |
| L49 | The driver started against the wrong build and a dirty tree; the refusals held (a4 E15 attempts 1-2). | none (guard worked) | T5'' readiness before the first send | Flag |
| L50 | A runner timeout under load is an environment failure (RUL §5 (a)). | SWEEP item 2 (runner_slim), no MG id | Offline oracle runs outside loaded windows | |
| L51 | Git pathspec excludes leak holdout names on this Git build (RUL §37 updates). | Research rule: filter by name after git | b14 custodian listings | |
| L52 | Deviation numbers were reserved before append; amendment places multiplied (b22 PB-52). | PB-52 proposal, unallocated | One amendment place for v2 (NR5') | |
| L53 | Listening packet defaults were set only after the design (RUL §34; b5). | Listening tool PB-35, unallocated | 2.8 optional listening, same defaults | |

### 6.6 Crosswalk counts

| Requirement type | n | Lessons |
|---|---:|---|
| Allocated MG id | 12 | L01, L03, L11, L12, L13, L14, L26, L27, L28, L30, L33, L34 (MG-1078, 1079, 1101, 1111, 1128, 1129, 1048 area, 903/721) |
| Named design row, no id yet | 13 | L02, L04-L10, L15, L35-L38 (FS-A/B/B+/C/D, NE5', NE6', NR1', b19 2.1) |
| Standing rule, ruling, lane-script fix or landed commit | 10 | L16, L18, L20, L21, L23, L24, L25, L42, L48, L51 |
| Backlog item without an id | 9 | L17, L19, L31, L32, L44, L45, L50, L52, L53 |
| **No requirement (flagged)** | **9** | L22, L29, L39, L40, L41, L43, L46, L47, L49 |
| Total | 53 | |

No research RP id is allocated yet: the RP features of b29 §3 (RP-A..RP-H) are placeholders until the lead allocates
them. Lessons used by v2: 48 of 53. Not used by v2: L30, L31, L41, L44, L48.

**Flagged (no requirement):**
- L22 driver pins replaced after a protocol froze.
- L29 no general check of each method's validated minimum against the planned n.
- L39 a registered arm pair equal by construction on the build.
- L40 a primary's command missing on the frozen build.
- L41 `auto log` cannot find the `auto album` run id (lead facts owed).
- L43 corpus censuses known before analysis.
- L46 entry songs kept outside the out-repo.
- L47 result fields printed in the operator log.
- L49 preflight refusals held, but v2 has no written preflight check (may close as "no change").

Research proposes each flagged lesson as a line in the v2 readiness checklist (R19-32) or a new Round 8 id (lead
allocation).

## 7. Open points for the lead

1. Allocate ids for FS-A, FS-B, FS-B+, FS-C, FS-D, NE5', NE6' (b19 2.10) so that 13 lessons get an MG id.
2. Decide whether L22, L39, L40 and L47 become one Round 8 "study readiness" id or rows in R19-32.
3. L41 needs the lead's facts (RUL §42) before any requirement can be written.
4. Final classes for the 35 provisional offline rows and the pending post-RC1 lines after T6 (R19-09).
