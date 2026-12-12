# Record trace: RP-419 and RP-300 (2026-12-12)

First read at MidiGenesis-out 2dcf0545b; read again about 15:45 EST at 7f0a854c2b, after the missing files were stored and
RP-031 was scored. Tables: [record-trace.tsv](record-trace.tsv), 35 offline entries, and
[record-trace-rp031.tsv](record-trace-rp031.tsv), 13 steps of the paid study, both made by [record_trace.py](record_trace.py).
Re-derived numbers: [record_rederive.py](record_rederive.py). `main` means c1101c723.

**Verdicts. RP-419: met for the 35 offline entries; partly met for the paid lines. RP-300: met, with one table still
missing.** No stored value was found wrong.

## 1. Fill-sheet sentences that said too much (all corrected)

E02, E04, E05, E08, E47 and E50 were corrected in the sheets at 0e935a62a. The figures behind E02, E04, E05, E08 and E50
were re-derived here. The 58% of E47 is from [support-validity-review.md](support-validity-review.md), not recomputed.

## 2. RP-419, clause by clause

| Clause | Result | Evidence |
|---|---|---|
| Bin-root stored by sha256 | **Met** | `rc1/frozen-build-3190b5597`: all 46 files are stored and equal the manifest f3557d99. The two other build folders E01 used are not stored; the hashes E01 recorded for them match the build record |
| Build record stored by sha256 | **Met** | 43dd397e, stored beside the release files; it is in the log before every one of the 35 runs |
| Driver script stored by sha256 | **Met offline, partly met for paid lines** | `me2.sh` and the three outer scripts are stored and match their lists. Both RP-031 stage 2 scripts are stored. Not stored: see 2.1 |
| Protocol command file stored by sha256 | **Met** | Offline: the command is a log line and the registered text matches its frozen hash in all 35. Paid: `rp031-stage1-commands.md` is sha256 `855b28945dde40f51c7fb82e22b8dbf8d764619877c8fb4e9e24c9e007953991` at 7d4e65853, its last commit; it names the folder of every line |
| Every analyze run logged | **Met for the 35 and for RP-031; not met for X6 and X7** | RP-031: each of the 3,769 recorded scoring calls has its argument list, exit code and program hash, and the statistics have a run log of 7 calls. 360 X6/X7 analyze runs were not logged (deviation 9) and cannot be added later |
| Five segment settings | **Not met for 71 lines** | Model id and effort are recorded for every paid line. The 71 lines of RP-031 that sent a request have no program hash, key label or time limit per call. The program is known from a fixed path and from equal 46-file checks before and after; the 600 s limit from the scripts and the command file. From R-1 on, every line has the program hash |
| Serving settings | **Not met for local models** | Hosted calls: model, token limit and effort are logged. No local-model run is among these results. For local runs the product does not keep sampling settings, a checksum of the weights or the server version (technical report section 2.4) |
| A sampled number re-derived | **Met** | Section 3, RP-031 included |

For all 35, result.json and manifest.json match `experiments.md` and, for result.json, the fill sheets; manifest.json also
matches the operator log. Every indexed recorded call matches its hash. Every song of the 11 entries that kept songs is
stored and matches its index. All 143 result and request-log files of RP-031 match
[xc07-provenance.tsv](xc07-provenance.tsv), and all 15,982 scoring files match their list.

### 2.1 Files still to store (asked of the engineering lead)

- `rp031-c-loop.sh` (fbdb9ba0) and `rp031-c-loop2.sh` (13e58bae): they ran the stage 1 arm C lines P002 to P006;
  `attempts.md` line 21 names them. They are only in `C:/GIT/MidiGenesis-tmp`. The other stage 1 lines have no known script.
- `xc12/custody.py` (66329998) and `xc12/xc12.py` (a01adf2a): `xc13.py` uses the first to run and log each call. It was
  changed once while the scoring ran, to start calls at normal priority (`xc13/PRIORITY-CHANGE.txt`). No copy of the
  first version was found. The change touches no argument.
- `E51-r2` has no bundle file. Its folder is stored.

### 2.2 What is still not recorded

- For 29 offline entries the outer script is inferred from the form of the log lines. The log does not name it.
- The scripts are stored as they are now. No hash of an outer script was written at run time.

Line for the paper: "The record lets the authors re-execute each run; it is not yet enough for an outsider." An outsider
also has no access: the results repository is private and has no persistent identifier.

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

**RP-031, from the stored score files of the four arms** (a third count, written here; it shares no code with the two before):

| Comparison | Briefs that differ | W+ | Shift | Raw p |
|---|---|---|---|---|
| C against A | 18 of 30 | 157 | 0.5 | 0.000317 |
| C against B | 26 of 30 | 351 | 1.0 | 0.0000000149 |
| C against D | 10 of 30 | 40.5 | 0.0 | 0.1172 |

All six values equal the stored statistics. The medians with failed cells at 0 are 0, 0, 1 and 1 for A, B, C and D.

**Depth.** E59 and E01 start from recorded scores and file hashes. The others start from the per-song, per-item or
per-history table the run wrote, so an error made before that table would not show here.

**Not derived:**

- C06-R1 (E29) has no estimate: 0 of 24 songs differ, which the stored file confirms. C18-R2 (E31) has none either.
- C18-R4 (E32), C01-R4 (E52) and C01-R3 (E63) were not run. The E43 half of C13-R1 was not run.
- Bootstrap intervals: they need the tool's own random generator. E03's raw p was not tried.
- RP-031: the bootstrap intervals and the detectable difference. The supplement R-2 to R-6: scores are stored, no table exists.

## 4. RP-300, clause by clause

| Clause | Result |
|---|---|
| Each entry lists caveats, sources, a limitation sentence and a flip rating | **Met**, 42 of 42; E10, E15 and E59 are rated Yes |
| Fill sheets match the caveat codes | **Met**, 42 of 42; flip ratings match too |
| Every value has a verified result file | **Met.** All 35 result files match their hashes. A number-by-number search found the sheet values in them; the few not found are section numbers, log times or products such as 24 x 12. The search does not prove that a number sits in the right field. The three paid sheets are now filled from files that match their hashes |

Done on 2026-12-12 (second pass): the lines listed in register section 7 were added to 22 sheets; E15, E44 and E52 now cite
items 69, 71 and 67; the registry hash in sheet 7.1 is the committed form; the paid sheets and 7.6 are filled.

Open: the adherence scores of the supplement blocks R-2 to R-6 are stored, but no table of them exists, so their sheet gives
counts and cost only. The guard check of E10 and E59 was never computed; by the rule in register section 6 no direction is
read from them.

## 5. Not checked

- The paid driver copies against their hashes, except `me2.sh`, `rv.sh`, `rv2.sh` and the two stage 2 scripts, which match.
- Whether the outer scripts are byte for byte the ones that ran on 10 December.
- The supplement lines R-1 to R-6 again at 7f0a854c2b; they were checked at 2dcf0545b (183 result files and 182 request
  logs of all 184 paid lines matched, the rest have no such file or no hash).
