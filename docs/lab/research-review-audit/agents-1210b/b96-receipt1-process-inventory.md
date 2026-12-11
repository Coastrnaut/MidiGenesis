# B96: closeout receipt 1, process-only inventory of every evidence and exploratory line (2026-12-10, 13:00 EST)

Doc-only research agent, closeout lane. Written on `research/paper` at e306c2a0b. Disk snapshot of
C:/GIT/MidiGenesis-out taken 12:57-12:59 EST (plain `date`); out-repo HEAD at the time f7d57f79a (12:46 EST backup),
with newer untracked files on disk.

**What this is.** Receipt 1 of b85r6 part 1-2 §1.2 ("Record (inventory)"), first stage only: one row per evidence or
exploratory line with its process facts. Every row gives the registered protocol or deviation item, the build, the
run folder (relative to MidiGenesis-out), whether the expected files exist (by name only), the folder's file count
and size, whether a sha256 manifest file exists (by name), where the status comes from (an operator.log line number
or a rulings §, cited and not read for outcomes), the process class from b70 part 2 as corrected by rulings §72, and
the manuscript destination (slot ids from agents-1210b/b51).

**What this is not.** It is not a results table, a hash verification or a T6 input on its own. No `result`,
`result_outcome`, cells.jsonl `status`, role-result token, result.json, result.md, analysis output, wire log body or
status file (`Exx[-rN].txt`) was opened, and rulings §55 was not read. operator.log lines that carry a result field
(lines 10, 12-13, 19, 22-23, 31, 33, 35, 37-39, 42, 44, 46, 48-50, 52, 54, 56, 59, 62, 64) were skipped; only their
line numbers, times and entry ids are cited. File counts and sizes are of bytes on disk, not a check against any
manifest (that is b80 D3 / XC-10). No holdout path was opened, listed or searched; every listing pruned it. Nothing
was built, run, spent, committed or edited outside this new file. Unknown values are **U**.

## Keys

- **Build.** F = frozen 3190b5597 (bin-root manifest cddd8b152; offline run root 3b30d4a9b). Other builds are named.
- **Expected files (by name).** Offline: `<folder>/E-xx/`, `bundle-manifest.json`, `bundle.zip` or `bundle.zip.part-*`,
  `summary.json`, `run.log` and the sidecar `<folder>.txt`. Bench folder: `cells.jsonl`, `wire.jsonl`, `result.json`.
  Aisong folder: `checkpoint.jsonl`, `wire.jsonl`, `result.json`. MIDI batch: `<batch>-run.log` and `songs/index.csv`.
  Shown as folders meeting the list / folders.
- **Files / size.** Recursive file count and total bytes of the listed folders and sidecar files (MB = 10^6 bytes).
- **Sha256 file.** A file by name: `bundle-manifest.json`, `bundle.zip.sha256`, `bundle.zip.parts.sha256`,
  `*.sha256`, `songs/index.csv` (sha256 index) or a `*manifest*` file.
- **Class.** b70 part 2 (§2.2, §3, §4) evidence disposition A-D, final or (prov.), with rulings §72 (E44 frozen D
  final; E32 axes). "nc" = not classed (not started).
- **Destination.** b51 slots: A abstract (R-1..R-6 named apart, §60 U-10); C Table R1 run inventory (every RC1 row);
  D Table R2 checks/censuses/by_construction; E Table R3 contrasts; F Table R4 reanalyses; G Tables R5-R7 paid; H Table
  R8 not run / not estimable; K Section 6.4 post-RC1 (b51 §6.x, never in an RC1 table, §60 U-6); L 6.7 listening.
- **OL:n** = C:/GIT/MidiGenesis-out/rc1/offline/operator.log line n. **RL** = rc1-supp/room.log. **DEV n** =
  docs/lab/paper/deviations.md item n. **§n** = rulings-2026-12-10.md.

## 1. RC1 paid evidence lines (8)

| Id | Protocol / deviation | Build | Run folder(s) | Expected files | Files / size | Sha256 file | Status (source) | Class | Destination |
|---|---|---|---|---|---|---|---|---|---|
| RP-031 stage 1 | rp031-protocol.md; DEV 32-35 | F | rp031/stage1/ (8 run folders: 02-ab, 03-d, 04-c-P001..P006; plus dry, preflight, connect) | bench 2/2; aisong 6/6 | 161 / 4.38 MB | yes: 05-window-manifest.txt, songs/index.csv | ended 12-09 18:14:50 EST, PASS (b62 §2 XC-02a; §20.1, §20.4, §24; b28) | B (prov.) | G (Table R5, b51 §5.1); C |
| RP-031 stage 2 | rp031-protocol.md; DEV 32-35 | F | rp031/stage2/ (b2..b5 ab/d, var-a, c-P007..P030, c2-P001..P030, songs) | bench 9/9; aisong 54/54 | 1,376 / 38.51 MB | yes: songs/index.csv | ended 12-09 22:18:02 EST, PASS (rp031/stage2/room.log:254; §20.1, §20.6) | A (prov.) | G (Tables R5, R6, b51 §5.2); C |
| R-1 (B2-B4) | rc1-supplement-spend-plan.md 943095e2f; DEV 36 | F | rc1-supp/R1-B2B4, R1-B2B4-seg1-copy, R1-*.txt/json | bench 1/1 (R1-B2B4) | 17 / 0.86 MB | partial: R1-resume-hashes-before.txt; songs index shared (rc1-supp/songs/index.csv) | ended, PASS; lock free 22:54:05 EST 12-09 (RL:10; b62 §2; §65) | B (prov.) | G (Table R7, b51 §5.3); A named apart; C |
| R-2 (A-low, A-high) | as R-1; DEV 36 | F | rc1-supp/R2-A-low, R2-A-high-n6, R2-A-high, R2-E1-* | bench 3/3 | 63 / 0.54 MB | shared index only | ended, PASS; lock free 23:24:13 EST 12-09 (RL:31; b62 §2) | C (prov.) | G (R7); A; C |
| R-3 (C3) | as R-1; DEV 36 | F | rc1-supp/R3-C3-P001..P030 (+ -work) | aisong 30/30 | 418 / 17.60 MB | shared index only | ended, PASS; lock free 00:24:44 EST 12-10 (RL:136; §65 tally ruling) | A (prov.) | G (R7); A; C |
| R-4 (C-low, C-high) | as R-1; DEV 36 | F | rc1-supp/R4-Clow-*, R4-Chigh-* (+ -work), R4-E1-* | aisong 60/60 | 837 / 34.17 MB | shared index only | ended, PASS; lock free 04:15:10 EST 12-10 (RL:340; §4) | A (prov.) | G (R7); A; C |
| R-5 (D2) + D1 rank | as R-1; DEV 36 | F | rc1-supp/R5-D2, R5-D2-rank, R5-*.txt/json | bench 1/1 (R5-D2) | 149 / 1.57 MB | shared index only | ended, PASS; lock free 05:59:05 EST 12-10 (RL:347); D1 audited (§3b); D1 command line open (REG open 2) | A (prov.) | G (R7); A; C |
| R-6 (C4) | as R-1; DEV 36, 37 | F | rc1-supp/R6-C4-P001..P015 (+ -work) | aisong 15/15 | 209 / 8.75 MB | shared index only | ended 06:23:03 EST 12-10, PASS (RL:396-398; §2b) | A (prov.) | G (R7); A; C |

Shared supplement files (room.log, endcheck-summary.txt, songs/, runner/, keytest/, operator-binary.log): 334 files /
1.88 MB; rc1-supp/songs/index.csv present. The paid-folder hash check already passed 1,541/1,541 (§59, b80 A6).

## 2. RC1 offline entries (42 = 40 + E43, E63)

Process status at 12:17 EST is from b80 "State"; later entries are cited by their withheld OL line only. "Ended, U"
means the driver wrote the entry's status line and moved on, but that line was not read here, so ran / not_run is U.

| Id | Protocol / deviation | Build | Run folder(s) | Expected files | Files / size | Sha256 file | Status (source) | Class | Destination |
|---|---|---|---|---|---|---|---|---|---|
| E01 | experiments-r6.md registration | F | none | - | 0 | no | queued, normal driver (b80 State; B14) | B (prov.) | D; C |
| E02 | reg.; DEV 42 (corpus) | F | rc1/offline/E02-r2 | 1/1 | 2,351 / 21.22 MB | yes: bundle-manifest.json | ran, complete (b80 State; OL:46) | A (prov.) | E; C |
| E03 | reg. | F | E03 (attempt 1, wrong_build), E03-r2 | 2/2 | 10,798 / 2,553.15 MB | yes: bundle-manifest.json, bundle.zip.sha256, bundle.zip.parts.sha256 (r2) | ran, complete (b80 State; OL:33) | A (prov.) | E; C |
| E04 | reg.; DEV 28, 42 | F | E04 (attempt 1, wrong_build) only | 1/1 (attempt 1) | 15 / 0.05 MB | yes: bundle-manifest.json | queued, normal driver; condition (d) lifted (OL:30; §19, §37) | B (prov.) | E; C |
| E05 | reg. | F | E05-r2 | 1/1 | 2,420 / 12.58 MB | yes: bundle-manifest.json | ended, U (OL:55 pre 12:35:00; OL:56 not read) | B (prov.) | E; C |
| E06 | reg. | F | none | - | 0 | no | queued, quiet window (§37) | A (prov.) | E; C |
| E07 | reg.; DEV 42 | F | none | - | 0 | no | queued, normal driver (b80 State) | B (prov.) | D; C |
| E08 | reg. | F | E08 (attempt 1), E08-r2 | 2/2 | 16,207 / 2,018.98 MB | yes: bundle-manifest.json, bundle.zip.sha256, parts list (r2) | ran, complete (b80 State; OL:31) | B (prov.) | E; C |
| E09 | reg. | F | none | - | 0 | no | queued, normal driver | B (prov.) | D; C |
| E10 | reg. | F | E10-r2 | 1/1 | 900 / 14.56 MB | yes: bundle-manifest.json | ended, U (OL:63 pre 12:41:10; OL:64 not read; OL:66 E13 next) | C (prov.) | E; C |
| E11 | reg. | F | none | - | 0 | no | queued, normal driver | A (prov.) | D; C |
| E13 | reg.; DEV 42 | F | none | - | 0 | no | waiting for wall-go 12:42:10 (OL:65-66; §71 addendum: after E44-r2-analysis) | B (prov.) | D; C |
| E14 | reg. | F | none | - | 0 | no | queued, normal driver | B (prov.) | D; C |
| E15 | reg. | F | E15 (attempt 1), E15-r2 (attempt 2), E15-r3 (attempt 3) | 2/3 (E15-r3 has no bundle file by name) | 44,953 / 76.30 MB | yes for attempts 1-2: bundle-manifest.json; none in E15-r3 | 3 failed attempts; attempt 4 queued, quiet window, last (§37; OL:16-17) | B (prov.) | D; C |
| E17 | reg. | F | E17 (attempt 1), E17-r2 | 2/2 | 1,954 / 109.46 MB | yes: bundle-manifest.json | ran, complete (b80 State; OL:42) | A (prov.) | E; C |
| E26 | reg. | F | none | - | 0 | no | queued, normal driver, last | B (prov.) | D; C |
| E29 | reg.; DEV 42 | F | none | - | 0 | no | queued, quiet window (§37) | A (prov.) | E; C |
| E31 | reg.; DEV 30 | F | E31 (attempt 1), E31-r2 | 2/2 | 3,131 / 30.71 MB | yes: bundle-manifest.json | ran, complete; primary without source (b80 State; §42, §46, §49; OL:35) | D (final) | E (NE), H; C |
| E32 (frozen line 1) | reg.; DEV 27, 29, 30, 46 | F | E32 (attempt 1), E32-r2 | 2/2 | 3,712 / 1,125.45 MB | yes: bundle-manifest.json, bundle.zip.sha256, parts list (r2) | recorded not_run, analysis_error (OL:24; §25; §68.1) | D (final) | E (p = 1), H; C |
| E34 | reg. | F | none | - | 0 | no | queued, normal driver | B (prov.) | D; C |
| E35 | reg. | F | none | - | 0 | no | queued, normal driver | B (prov.) | D; C |
| E36 | reg. | F | none | - | 0 | no | queued, normal driver | B (prov.) | D; C |
| E39 | reg. | F | none | - | 0 | no | queued, after its primaries | C (prov.) | D; C |
| E41 | reg. | F | none | - | 0 | no | queued, quiet window (§37) | B (prov.) | D; C |
| E42 | reg. | F | E42-r2 | 1/1 | 832 / 6.45 MB | yes: bundle-manifest.json | ran, complete (b80 State; OL:44) | B (prov.) | D; C |
| E43 | reg.; OD-R8-1 | F | none | - | 0 | no | **not run, sealed by design** (registered disposition; b70 §2.1) | D (final) | E, H; C |
| E44 (frozen) | reg.; DEV 42, 49 | F | E44-r2 | 1/1 | 500 / 22.03 MB | yes: bundle-manifest.json | recorded not_run, analysis_error, runner exit 7 (OL:49 12:03:33 HALT, OL:50 12:11:51 lead line, both cited only; §69) | D (final) (§72) | D, H; C |
| E46 | reg. | F | none | - | 0 | no | queued, quiet window (§37) | B (prov.) | D; C |
| E47 | reg.; DEV 31 | F | none | - | 0 | no | queued, normal driver | B (prov.) | E; C |
| E48 | reg.; DEV 42 | F | E48-r2 | 1/1 | 1,411 / 11.39 MB | yes: bundle-manifest.json | ended, U (OL:57 pre 12:37:48; OL:59 not read) | B (prov.) | D; C |
| E49 | reg. | F | none | - | 0 | no | queued, quiet window (§37) | B (prov.) | D; C |
| E50 | reg. | F | E50-r2 | 1/1 | 9,598 / 41.29 MB | yes: bundle-manifest.json | ended, U (OL:53 pre 12:22:33; OL:54 not read) | A (prov.) | E; C |
| E51 | reg. | F | E51-r2 | 0/1 (no bundle file by name) | 50,434 / 86.57 MB | no bundle manifest by name | ended, U (OL:51 pre 12:11:52; OL:52 not read; E50 pre follows) | B (prov.) | D; C |
| E52 | reg. | F | E52 (attempt 1), E52-r2 | 2/2 | 24,519 / 382.90 MB | yes: bundle-manifest.json, bundle.zip.sha256, parts list (r2) | recorded not_run, method_not_validated (OL:38 cited only; OL:41; §38) | D (final) | E, H; C |
| E56 | reg.; DEV 42 | F | none | - | 0 | no | queued, normal driver | C (prov.) | F; C |
| E57 | reg.; DEV 42 | F | E57-r2 | 1/1 | 16 / 0.07 MB | yes: bundle-manifest.json | ended, U (OL:60-61 pre 12:41:05; OL:62 not read) | C (prov.) | F; C |
| E58 | reg.; DEV 42 | F | none | - | 0 | no | queued, normal driver | B (prov.) | F; C |
| E59 | reg.; DEV 42 | F | none | - | 0 | no | queued, normal driver | C (prov.) | E; C |
| E60 | reg. | F | none | - | 0 | no | queued, normal driver | B (prov.) | D; C |
| E63 | reg.; OD-R8-1 | F | none | - | 0 | no | **not run, sealed by design** (registered disposition; §21) | D (final) | E, H; C |
| E64 | reg. | F | none | - | 0 | no | queued, normal driver | B (prov.) | D; C |
| E65 | reg. | F | none | - | 0 | no | queued, normal driver | B (prov.) | D; C |

Shared offline files (exec2-experiments/, _env/, operator.log, operator-binary.log): 12,430 files / 92.62 MB. Folders
without a `-r2` suffix dated 12-09 21:09 are attempt 1 (wrong_build, b70 §2.1); they are listed, never counted as runs.
E51-r2 and E15-r3 hold no `bundle*` file by name on disk (E15-r3 "would need zip64", b80 B13); whether a bundle exists
elsewhere is U.

## 3. E32 and E44 extra lines (4)

| Id | Protocol / deviation | Build | Run folder | Expected files | Files / size | Sha256 file | Status (source) | Class | Destination |
|---|---|---|---|---|---|---|---|---|---|
| E32 line 2 (E32-r3-analysis) | DEV 46; §25, §28, §29 | corrected analysis build c268946b9 (reserve-build/e32-analysis-c268946b9, bin-manifest.sha256 present) | rc1/offline/E32-r3-analysis | 1/1 (run.log, outputs.sha256) | 3,768 / 373.66 MB | yes: E32-r3-input-copy.sha256, fixtures-3190b5597.sha256, outputs.sha256 | ended, recorded and verified (§28, §29; one rc 5 missing-fixture attempt disclosed) | C (final), evidence axis (§72) | K (b51 §6.9); never an RC1 table |
| E32 line 3 | §25 (ii), §29 correction; b35 protocol | U (after MG-1111) | none | - | 0 | no | planned, not started (b70 §4) | nc | K (§6.9) |
| E32 part 2 | DEV 29; §68.4 | F | none (inside E32's registered entry) | - | 0 | no | **declared not run** before the freeze (DEV 29) | evidence: inside E32 D (final); reuse: B (prov.) (§72) | H; C |
| E44-r2-analysis | DEV 49; §69, §71 + addendum | F mg_evidence copy (reserve-build/e44-analysis-3190b5597, 1 file, 8.82 MB, copied 12:14; script 5a6d767b) | rc1/offline/E44-r2-analysis | folder absent | 0 | no | approved, not yet run at 12:59 EST (folder absent); runs at the E13 wall-go boundary (§71 addendum; OL:66) | nc (§72: B (prov.) if rc 0 within 900 s, D final otherwise) | K beside E44, never in its place; H line |

## 4. MIDI lane production (M-lines, 8)

All "MIDI lane, not evidence" (DEV 37). Attempt counts from steer13/s2-midi-lane.md (attempts only).

| Id | Protocol / deviation | Build | Run folder(s) | Expected files | Files / size | Sha256 file | Status (source) | Class | Destination |
|---|---|---|---|---|---|---|---|---|---|
| M0 | DEV 37; s2 | F | midi/M0, M0-run.log | yes | 31 / 1.23 MB | yes: songs/index.csv | ended, 2 attempts (s2) | B (final) | K (b51 §6.10) |
| M1 + M1c-1..10 | DEV 37; s2 | F | midi/M1, M1c-1..M1c-10 (+ run logs) | yes (M1; 9 of 10 M1c index files found by name) | 27 / 1.48 MB + 354 / 17.97 MB | yes: songs/index.csv | ended, 30 attempts (s2) | B (final) | K (§6.10) |
| M2 | DEV 37; s2 | F | midi/M2, M2-run.log | yes | 271 / 15.60 MB | yes: songs/index.csv | ended, 24 attempts (s2) | B (final) | K (§6.10) |
| M3 | DEV 37; s2 | F | midi/M3, M3-run.log | yes | 451 / 25.67 MB | yes: songs/index.csv | ended, 40 attempts (s2); also O's F baseline (DEV 48) | B (final) | K (§6.10, §6.6 baseline) |
| M4 | DEV 37; s2 | F | midi/M4, M4-run.log | yes | 448 / 25.25 MB | yes: songs/index.csv | ended, 40 attempts (s2) | B (final) | K (§6.10) |
| M5a (plan16k) | §1, §1b, §1c, §27 | F | midi/M5a, M5a-run.log | run log yes; no songs index (nothing sent) | 5 / 0.01 MB | no | stopped: refused at dry run, nothing sent (§27) | D (final) | K (§6.8 / §6.10) |
| M6a (plan16k) | §27 (mw7 5af71ffb, mrun7 328b78ed) | F | midi/M6a, M6a-run.log | yes | 16 / 0.65 MB | yes: songs/index.csv | ended, U (last write 11:53; b62 cites M6a/after-lofi-1-s8.json) | B (prov.) | K (§6.8, descriptive only, §60 U-5) |
| M6b (plan16k) | §27 | F | midi/M6b, M6b-run.log | yes | 229 / 13.32 MB | yes: songs/index.csv | ended about 12:38, U (last write 12:37; §73: t1b-after-m6.sh ran 12:38) | B (prov.) | K (§6.8) |

## 5. MIDI lane studies T1, T1b, T2 (6)

| Id | Protocol / deviation | Build | Run folder(s) | Expected files | Files / size | Sha256 file | Status (source) | Class | Destination |
|---|---|---|---|---|---|---|---|---|---|
| T1 | midi-lane-studies-protocol.md §2; DEV 37 (no T1-only item found: U) | F (bench 379ee276) | midi/T1-dry, T1-s2, T1-s3, T1-s2/-s3-dry2 and seg/before/after files, T1-run.log | bench 2/2 | 294 / 3.06 MB | yes: T1-s2/songs/index.csv, T1-s3/songs/index.csv | done; re-reported under method 10 (§36, §40 N1) | A (final) (F4 condition, b85r6 §2.3) | K (b51 §6.1) |
| T1b L1 | t1b-protocol.md (cc00354b1); DEV 44; mw5.2 | F | midi/T1b-L1 (+ dry2, seg1, before/after, done) | bench 1/1 | 84 / 0.96 MB | yes: T1b-L1/songs/index.csv | ended 10:13:30 EST, rc 0 (§27) | A (prov.) | K (§6.2) |
| T1b L2 seg1 | DEV 44, 50; §74, §76, §77; mw5.3 c14bdabc, t1bseg.sh | F | none for sends; midi/T1b-L2-dry2 (whole-line dry run refused 12:38:34, §74), T1b-L2-dry-seg1.txt (12:50) | - | 3 / 0.01 MB (dry files) | no | seg1 dry run logged; no send folder by 12:59 (GO for dry run, §76) | A (prov.) (with T1b) | K (§6.2, segments pooled as one line) |
| T1b L2 seg2 | DEV 50; §74, §76 | F | none | - | 0 | no | not started (needs own dry run and share check, §76) | A (prov.) (with T1b) | K (§6.2) |
| T1b L2 seg3 | DEV 50; §74, §76 | F | none | - | 0 | no | not started | A (prov.) (with T1b) | K (§6.2) |
| T2 | midi-lane-studies-protocol.md §3 (9c4900dd); DEV 43 | reserve 8555d5e46 (mg_qt_tests 44d35cd1) | midi/T2, T2-run.log | run log and songs index yes | 487 / 26.98 MB | yes: T2/songs/index.csv | closed at 6 of 24 blocks (24 of 96 rows), range set at launch (§56) | C (final) | K (§6.3) |

T1b shared files (T1b-S0.txt, T1b-run.log): 2 files, last write 12:52.

## 6. RR post-RC1 replication (8)

| Id | Protocol / deviation | Build | Run folder(s) | Expected files | Files / size | Sha256 file | Status (source) | Class | Destination |
|---|---|---|---|---|---|---|---|---|---|
| RR gap test | DEV 45, 47; §52 | F | rc1-supp/RR-gap-*, RR/gap-dry-RR-1 | n/a | 4 / 0.03 MB | no | ended 11:50:11, nothing sent; RR-1 split by seed (§52; DEV 47) | not a line (process record) | K (§6.4 process fact) |
| RR-1a attempt 1 | DEV 47; §75 | F | rc1-supp/RR/RR-1a-attempt1-1240 | n/a | 8 / 0.02 MB | no | stopped 12:40 before any send, spend unchanged (§75) | process record | K (§6.4 process fact) |
| RR-1a (attempt 2) | DEV 45, 47; §58, §75; rr.sh 508048a9 | F (bench 379ee276) | rc1-supp/RR/RR-1a, RR-1a.txt, dry-RR-1a, RR-1a-spend-before.* | bench 0/1 (no result.json yet) | 27 / 0.28 MB | no | running (last write 12:58; GO §75) | A (prov.) (b70 RR row) | K (b51 §6.4) |
| RR-1b | DEV 47; §58 | F | none | - | 0 | no | not started (after RR-1a clean, §58) | A (prov.) (RR row) | K (§6.4) |
| RR-2 | DEV 45; b45 | F | none | - | 0 | no | not started | A (prov.) (RR row; sub-line class U) | K (§6.5) |
| RR-3 | DEV 45; §62 folder rule | F | none | - | 0 | no | not started | A (prov.) (RR row; sub-line class U) | K (§6.5) |
| RR-4 | DEV 45 | F | none | - | 0 | no | not started | A (prov.) (RR row; sub-line class U) | K (§6.5) |
| RR-5 | DEV 45; §62 folder rule | F | none | - | 0 | no | not started | A (prov.) (RR row; sub-line class U) | K (§6.5) |

RR shared files (RR-run.log, S0.json, S0.txt): included in the 42 files / 0.34 MB under rc1-supp/RR.

## 7. Protocol O (2)

| Id | Protocol / deviation | Build | Run folder(s) | Expected files | Files / size | Sha256 file | Status (source) | Class | Destination |
|---|---|---|---|---|---|---|---|---|---|
| O | protocol O febea772 (O1-O8); DEV 48; §43, §61, §63, §64; o-wrap 56c45c59, o-run 480fd08e, order rows 6411c6e3 | reserve v2-tools-off 65bcd68d7 | midi/O/p*_O (5 row folders at 12:58), songs-O, before/after/joint/dry files, O-run.log | aisong 4/5 (one row in progress) | lane total 117 / 6.54 MB (O rows 18 / 0.37 MB) | yes: songs-O/index.csv | running, parallel on key-5 (§64; last write 12:58) | C (prov.) | K (b51 §6.6) |
| O-min (T0) | as O; §39, §42, §61 cap priority | reserve 65bcd68d7 (`--role-tools off`) | midi/O/p*_Omin (4 row folders), songs-Omin | aisong 4/4 | 16 / 0.12 MB (in the lane total) | yes: songs-Omin/index.csv | running with O (§64; last write 12:53) | C (prov.) | K (§6.6) |

## 8. Listening packet and reproduction legs (4)

| Id | Protocol / deviation | Build | Run folder | Expected files | Files / size | Sha256 file | Status (source) | Class | Destination |
|---|---|---|---|---|---|---|---|---|---|
| Listening packet (O4 owner listening) | b5 Rev 3; b64 runbook; §44, §66, §67 | hash-pinned round8 build of MG-1140 (U: not built) | none | - | 0 | no | not started: tool absent (§66 G1); MG-1140 specs paused after plan (§71 correction) | U (b70 gives none) | L (b51 §6.7); optional for RC1 (b85r6 §1.3) |
| Reproduction step W (Windows) | DEV 40; rev13-reproduction-plan.md | F bin-root cddd8b152 | none | - | 0 | no | not started; after T6 (b80 E13) | U (Rep dimension only) | technical report reproduction section; XC-19 |
| Reproduction Track A (Linux WSL2) | DEV 38, 40 | F source, Linux preset, unpatched | none | - | 0 | no | not started; after step W (DEV 40) | U | as above; XC-17 |
| Reproduction A-ind (macOS arm64) | DEV 39, 40 | F source, macos-appleclang-release, unpatched | none | - | 0 | no | not started; after Linux (DEV 40) | U | as above; XC-32 |

## 9. Row counts by status (82 rows)

| Status | Rows | Ids |
|---|---:|---|
| Ended, recorded | 23 | RP-031 stage 1, stage 2, R-1..R-6 (8); E02, E03, E08, E17, E31, E42 (6); E32 line 2; M0, M1, M2, M3, M4 (5); T1; T1b L1; RR gap test |
| Closed early by ruling | 1 | T2 (6 of 24 blocks, §56) |
| Recorded not_run of record | 3 | E32 (frozen), E52, E44 (frozen) |
| Not run by design / declared | 3 | E43, E63 (sealed by design); E32 part 2 (DEV 29) |
| Stopped before any send | 2 | M5a; RR-1a attempt 1 |
| Ended, final process status U (status line not read) | 8 | E05, E10, E48, E50, E51, E57; M6a, M6b |
| Running at 12:59 EST | 3 | RR-1a (attempt 2), O, O-min |
| Queued or not started | 39 | offline normal driver 19 (E01, E04, E07, E09, E11, E13, E14, E26, E34, E35, E36, E39, E47, E56, E58, E59, E60, E64, E65); quiet window 6 (E06, E29, E41, E46, E49, E15 attempt 4); E32 line 3; E44-r2-analysis; T1b L2 seg1-3 (3); RR-1b, RR-2..RR-5 (5); listening packet; reproduction W, A, A-ind (3) |

By group: paid 8 (8 ended); offline 42 (6 ran, 3 not_run, 2 sealed, 6 ended U, 19 normal queue, 6 quiet window: 6 + 3
+ 2 + 6 + 19 + 6 = 42); extra lines 4; M-lines 8; T studies 6; RR 8; O 2; listening and reproduction 4. Offline T6
item 1 by this snapshot: 9 of 40 final as in b80, plus 6 ended whose status line is still to be read (b80 B7), so at
most 15 of 40.

## 10. Unknowns (U) to close

1. The six offline entries ended after 12:17 (E05, E10, E48, E50, E51, E57): their process status (ran / not_run,
   runner exit) needs b80 B7's process-field read of the status file.
2. E51-r2 and E15-r3: no bundle file by name on disk. Whether the bundle is elsewhere (the sidecar's second copy) is
   for the lead (b80 B13 for E15).
3. M6a and M6b end status and M6b's end time: the lead's lane-end report (b80 B12).
4. T1's own deviation item: none found in DEV 32-50; protocol is midi-lane-studies-protocol.md §2 under DEV 37.
5. RR-2..RR-5 sub-line classes: b70 classes RR as one row.
6. Listening packet and the three reproduction legs: no class in b70 part 2; the build for the packet is not yet built.
7. Sizes are on-disk bytes at 12:57-12:59 EST and will change for running lines; none is a hash check.
