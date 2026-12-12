# Record trace: RP-419 and RP-300 (2026-12-12)

Read at MidiGenesis-out 2dcf0545b, main c1101c723 (closing records, deviations) and this branch (register, fill sheets).
Table: [record-trace.tsv](record-trace.tsv), 35 entries, made by [record_trace.py](record_trace.py).
Re-derived numbers: [record_rederive.py](record_rederive.py).

**Verdicts. RP-419: not met as written. RP-300: not met as written.** No stored value was found wrong. The open points are
files missing from the results repository (RP-419) and fill-sheet sentences that say more than the run shows (RP-300).

## 1. Gaps that change a claim, first

1. **E08 fill sheet.** It says "0 over 1,000 of 1,000 kills". The histories file shows 595 real kills; in the other 405
   the work ended first. On 595 the raw p is 0.0025, not 0.000043. Suggested line: "0 accepted revisions lost in 1,000
   histories, 595 of them with a process really killed; on those 595 alone the raw p is 0.0025."
2. **E04 fill sheet.** The filled sentence gives recall only. Suggested line: "670 of 670 accepted plantings were flagged
   (672 tried, 2 refused; counted as misses: 0.997 [0.990, 1.0]). The same setting also flagged 102 of 166 unrelated songs
   (61%) and 146 of 168 engine-made songs (87%); AUC 0.81." (rulings §184)
3. **E50 fill sheet.** It leaves out how little changed. Suggested line: "The whole difference comes from 3 of 83 codes;
   the registered falsifier is also met, and the registered check that the tree outside the span is unchanged was not
   measured." (rulings §181)
4. **E02 fill sheet.** Suggested line: "The flat arm can only score 0; 14 of 24 briefs score above it."
5. **E47 fill sheet.** Suggested line: "58% of the planted places were already flagged in the unfaulted song."
6. **E05 fill sheet.** Suggested line: "Of the 600 refusals, 33 (all bad_meter) came from an internal error, not from a
   named check."

The figures in 1 to 3 and 6, and the 14 of 24 in 4, were re-derived here. The 58% in 5 is from
[support-validity-review.md](support-validity-review.md), not recomputed.

## 2. RP-419, clause by clause

| Clause | Result | Evidence |
|---|---|---|
| Bin-root stored by sha256 | **Partly met** | Manifest f3557d99… lists 46 files; all 46 on disk match. Apart from `mg_evidence.exe`, the programs themselves and the two other build folders E01 used are not in the results repository. Those two folders were not re-hashed; the hashes E01 recorded for them match the build record |
| Build record stored by sha256 | **Met, one copy to add** | 43dd397e… is in the log before every one of the 35 runs and matches. It sits in this repository, not in MidiGenesis-out |
| Driver script stored by sha256 | **Partly met** | Inner driver `me2.sh` ba8af076… is stored and matches its list; it checked the program hash before all 35 runs. The outer scripts are not stored, see 2.1 |
| Protocol command file stored by sha256 | **Not met** | Offline: there is no such file; the command is a log line and the registered text matches its frozen hash in all 35. Paid: `rp031-stage1-commands.md` exists, but no recorded hash of it was found |
| Every analyze run logged | **Met for the 35; not met for X6 and X7** | Each of the 35 has its analyze call in `attempts.jsonl`. 360 X6/X7 analyze runs were not logged (deviation 9) |
| Five segment settings | **Not met** | Model id and effort are recorded. 71 of 184 paid lines have no per-process log, so no program hash for each call. The key of the early lines is known only from sums and times (rulings §175). Driver versions are incomplete |
| Serving settings | **Not checkable here** | Paid logs hold model, token limit and effort. No local-model run is among the 35, and older local runs were not opened |
| A sampled number re-derived | **Met** | Section 3 |

For all 35, result.json and manifest.json match `experiments.md` and, for result.json, the fill sheets; manifest.json also
matches the operator log. Every indexed recorded call matches its hash. Of the 184 paid lines, 183 result files and 182
request logs match [xc07-provenance.tsv](xc07-provenance.tsv); the rest have no such file or no hash.

### 2.1 Files to store

- **Songs of eight entries. Do this before any worktree clean-up.** E01, E07, E10, E29, E59, E64 and E65 (7,449 songs) have
  no copy in MidiGenesis-out. The E02 copy is partial: it was made at 11:41 EST while the run went on until 11:43. The
  song lists in the `rc1-exec2` worktree match the recorded hashes, so that is where the full sets are.
- **Outer scripts**, now only in `C:/GIT/MidiGenesis-tmp`: `offline-run2.sh` 8afefb77…, `offline-run3.sh` b5d44dce…,
  `qw-offline5.sh` bf40c12c…. The quiet-window runs name their script in the log. For the other 29 the script is inferred
  from the form of the log lines. The scripts that ran RP-031 stages 1 and 2 are still not identified.
- The release files (45 of 46; `mg_evidence.exe` is already there under `reserve-build/e44-analysis-3190b5597`), `evidence-build.json` and `freeze-env.json` (the per-run copies of the last are stored).
- `E51-r2` has no bundle file. The result registry on main still shows all 42 entries as not run (rulings §175).

Suggested line if the files are not added: "The record lets the authors re-execute each run; it is not yet enough for an
outsider."

## 3. Numbers re-derived from stored files

Every comparison below is equal to the stored result.

| Family | Entry | Derived |
|---|---|---|
| C02-R1 | E02 | shift 0.5, p 0.000061 |
| C04-R3 | E47 | shift 0.1024, p 0.000139 |
| C05-R2 | E05 | 0 of 600, p 4.3e-14 |
| C05-R3 | E50 | 0.0361 (3 of 83 codes), p 0.0416 |
| C07-R3 | E06 | 0 of 300, p 1.9e-14 |
| C09-R1 | E08 | 0 of 1,000, p 0.000043; 0 of 595 real kills |
| C13-R1 | E59 | AUC chord 0.0, arpeggio 0.0, random 0.869, from 240 recorded scores |
| C13-R3 | E10 | 3 of 24 songs differ, p 0.125 |
| C15-R2 | E04 | 670 of 670; 102 of 166; 146 of 168; AUC 0.807 |
| C16-R1 | E03 | smallest median 0.9930; 60 swing dead zones |
| C17-R3 | E17 | 0 of 24 songs differ, p 1.0 |

Also equal: E01 (150 of 150; 66 of 150 for the fast-math build), E07 (68,580 notes), E41 (817 held), E42 (0.971), E49
(40,010 cases in the grammar and byte arms), and RP-031 cost 9.235848 + 61.840040 = 71.075888 USD against the closing
record. The 17-contrast Holm column in fill sheet 7.4 was recomputed by hand and agrees.

**Depth.** E59 and E01 start from recorded scores and file hashes. The others start from the per-song, per-item or
per-history table the run wrote, so an error made before that table would not show here.

**Not derived:**

- C06-R1 (E29) has no estimate: 0 of 24 songs differ, which the stored file confirms. C18-R2 (E31) has none either.
- C18-R4 (E32), C01-R4 (E52) and C01-R3 (E63) were not run. The E43 half of C13-R1 was not run.
- Bootstrap intervals: they need the tool's own random generator. E03's raw p was not tried.
- RP-031 arm comparisons and the supplement results: only the cost was re-derived.

## 4. RP-300, clause by clause

| Clause | Result |
|---|---|
| Each entry lists caveats, sources, a limitation sentence and a flip rating | **Met**, 42 of 42; E10, E15 and E59 are rated Yes |
| Fill sheets match the caveat codes | **Met**, 42 of 42; flip ratings match too |
| Every value has a verified result file | **Not met as written.** All 35 result files match their hashes. A number-by-number search found the sheet values in them; the few not found are section numbers, log times or products such as 24 x 12. The search does not prove that a number sits in the right field. The paid sheets are still empty |

Gaps and suggested lines, besides section 1:

- **Guard for E10 and E59:** rated Yes, but the guard check was not computed. The sheets say so and give no direction. The
  register should add: "Guard check not computed in this run; no direction is read from this result."
- **E49:** the sheet's pre-run sentence says the entry "may stop at its time limit". Use the register's sentence: "E49
  bounds each analysis call at 3600 s; a call that times out is counted and listed as an exclusion."
- **E15, E26, E31, E32, E41, E43, E60, E63:** the sentence differs from the register only by the neutral wording logged in
  [rc1-fill-fixes.md](rc1-fill-fixes.md). Now that the runs are over, use the register's sentence.
- **E46:** add the cause: "All 35 stage timings at 16 tracks failed with mgl.arr.too_many_tracks." (rulings §172)
- **E52:** the sheet cites no deviation. Add item 67. **E15:** add item 69, the corrected log reason.
- **E44:** add "The cause of the time-out is not established." (rulings §180)
- **E06, E07, E09, E11, E39, E42, E48, E65:** add the "narrow claim" line from support-validity-review.md. For E07 the
  important one is that the first export was never compared with the composition.
- **Registry hash in fill sheet 7.1:** 99c3e76d… is the hash with Windows line ends. Cite the committed form, 7b3c1117….
- **Paid sheets (7.6):** still "awaiting closing record", although the closing records are now on main.
- **Register section 3:** it has no entry written after the runs. Add the lines above.

## 5. Not checked

- The paid driver copies against their hashes, except `me2.sh`, `rv.sh` and `rv2.sh`, which match.
- The song files one by one. Only the song lists were hashed.
- Whether the outer scripts on disk today are byte for byte the ones that ran on 10 December.
