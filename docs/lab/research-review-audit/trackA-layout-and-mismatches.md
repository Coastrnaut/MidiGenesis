# XC-17: record layout and mismatches in trackA-commands.md

Engineering to research, 2026-12-12, for review and ruling. Nothing here changes `trackA-commands.md`.
Checked against: `trackA-commands.md` at 4b1009bb1 (DRAFT rev 2), the 3190b5597 clone, MidiGenesis-out at 2dcf0545b
and the `rc1-exec2` worktree, all read only. Protected paths were left out of every listing. No leg, test or recompute
was run.

- `{REPRO}` = `/home/<user>/repro/A-L/20261212T193500Z` in the WSL distro `Ubuntu-24.04`; `{SRC}` = `{REPRO}/src`.
- "Tested" means the corrected command was run. "Proposed" means it was not.

## 1. Corrected record layout (section 0.9 and the O7 table)

- "Real folder" is relative to `MidiGenesis-out/rc1/offline/` and is the latest attempt.
- `X` = `C:/GIT/MidiGenesis/.claude/worktrees/rc1-exec2/out/experiments` (not in any git repository).
- `C` = `MidiGenesis-out/rc1/offline/exec2-experiments` (in git).
- Files: result = result.json, manifest = manifest.json, attempts = attempts.jsonl, steps = steps.json,
  recorded = recorded/index.jsonl, raw = raw.json, bundle = bundle.zip one level up.
- Song counts are `songs.count` in manifest.json. index.csv can hold more rows, because it also lists source files.

| Entry | Real folder | Earlier attempts | Holds | Songs | Note |
|---|---|---|---|---|---|
| E01 | `E01-r2/E-01` | - | result, manifest, attempts, steps, recorded, bundle | 1350 songs, `X/E-01/20261210T182115Z/songs` |  |
| E02 | `E02-r2/E-02` | - | result, manifest, attempts, steps, recorded, raw, bundle | 600 songs, `X/E-02/20261210T163744Z/songs`, copy in `C/E-02/20261210T163744Z/songs` | the MidiGenesis-out song copy is incomplete (mismatch 8) |
| E03 | `E03-r2/E-03` | E03 | result, manifest, attempts, steps, recorded, bundle | 4608 songs, `X/E-03/20261210T141332Z/songs`, copy in `C/E-03/20261210T141332Z/songs` | bundle.zip is kept outside git; parts are beside it |
| E04 | `E04-r2/E-04` | E04 | result, manifest, attempts, steps, recorded, bundle | 0 songs, `X/E-04/20261211T142212Z/songs` | 3 analyze lines; W-2 takes the last |
| E05 | `E05-r2/E-05` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E06 | `E06-r2/E-06` | - | result, manifest, attempts, steps, recorded, bundle | none | bundle.zip is kept outside git; parts are beside it |
| E07 | `E07-r2/E-07` | - | result, manifest, attempts, steps, recorded, bundle | 50 songs, `X/E-07/20261210T183528Z/songs` |  |
| E08 | `E08-r2/E-08` | E08 | result, manifest, attempts, steps, recorded, bundle | none |  |
| E09 | `E09-r2/E-09` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E10 | `E10-r2/E-10` | - | result, manifest, attempts, steps, recorded, raw, bundle | 288 songs, `X/E-10/20261210T174111Z/songs` |  |
| E11 | `E11-r2/E-11` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E13 | `E13-r2/E-13` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E14 | `E14-r2/E-14` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E15 | `E15-r4/E-15` | E15, E15-r2, E15-r3 | attempts, steps, recorded | none | not run in the record: no result.json, no manifest.json, no bundle |
| E17 | `E17-r2/E-17` | E17 | result, manifest, attempts, steps, recorded, raw, bundle | 480 songs, `X/E-17/20261210T163023Z/songs`, copy in `C/E-17/20261210T163023Z/songs` |  |
| E26 | none | - | nothing | - | never ran: no folder |
| E29 | `E29-r2/E-29` | - | result, manifest, attempts, steps, recorded, raw, bundle | 3864 songs, `X/E-29/20261212T084108Z/songs` |  |
| E31 | `E31-r2/E-31` | E31 | result, manifest, attempts, steps, recorded, bundle | 1296 songs, `X/E-31/20261210T144304Z/songs`, copy in `C/E-31/20261210T144304Z/songs` |  |
| E32 | `E32-r2/E-32` | E32 | result, manifest, attempts, steps, recorded, bundle | 0 songs, `X/E-32/20261210T060029Z/songs`, copy in `C/E-32/20261210T060029Z/songs` | result is not_run (analysis_error). Last analyze line exits 1; the last one with exit 0 is `--stage route` only. `E32-r3-analysis` is a later, separate analysis |
| E34 | `E34-r2/E-34` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E35 | `E35-r2/E-35` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E36 | `E36-r2/E-36` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E39 | `E39-r3` | E39-r2 | result, manifest, attempts, steps | none | files sit directly in the folder, no `E-39`; no recorded/index.jsonl. E39-r2 holds only sub-runs. Ran on a root with staged results |
| E41 | `E41-r2/E-41` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E42 | `E42-r2/E-42` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E44 | `E44-r2/E-44` | - | result, manifest, attempts, steps, recorded, bundle | none | result is not_run. Its only analyze line ended in a timeout. `E44-r2-analysis` is a later, separate analysis |
| E46 | `E46-r2/E-46` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E47 | `E47-r2/E-47` | - | result, manifest, attempts, steps, recorded, raw, bundle | none |  |
| E48 | `E48-r2/E-48` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E49 | `E49-r2/E-49` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E50 | `E50-r2/E-50` | - | result, manifest, attempts, steps, recorded, raw, bundle | none | 271 analyze lines; W-2 takes the last |
| E51 | `E51-r2/E-51` | - | result, manifest, attempts, steps, recorded | none | run-all rc 3: no bundle.zip, no bundle-manifest.json |
| E52 | `E52-r2/E-52` | E52 | result, manifest, attempts, steps, recorded, bundle | none | result is not_run (method_not_validated) |
| E56 | `E56-r2/E-56` | - | result, manifest, attempts, steps, bundle | none | analyze line has `--stage plan`; no recorded/index.jsonl |
| E57 | `E57-r2/E-57` | - | result, manifest, attempts, steps, bundle | none | no recorded/index.jsonl |
| E58 | `E58-r2/E-58` | - | result, manifest, attempts, steps, bundle | none | analyze line has `--stage plan`; no recorded/index.jsonl |
| E59 | `E59-r2/E-59` | - | result, manifest, attempts, steps, recorded, bundle | 240 songs, `X/E-59/20261210T183005Z/songs` |  |
| E60 | `E60-r2/E-60` | - | result, manifest, attempts, steps, recorded, bundle | none |  |
| E64 | `E64-r2/E-64` | - | result, manifest, attempts, steps, recorded, bundle | 288 songs, `X/E-64/20261210T182704Z/songs` |  |
| E65 | `E65-r2/E-65` | - | result, manifest, attempts, steps, recorded, bundle | 1369 songs, `X/E-65/20261210T183610Z/songs` |  |

Totals: 39 entries have a folder, 38 have a result.json, 11 have songs (14,433). E04 and E32 have a songs folder with
count 0. For all 13 songs folders in `X`, the index.csv sha256 equals `songs.index_sha256` in manifest.json.

**Paid folders.** The folder names of the O7 table exist: `rp031/stage1`, `rp031/stage2`, `rc1-supp/R1-B2B4`,
`R2-A-low`, `R2-A-high-n6`, `R2-A-high`, 30 each of `R3-C3`, `R4-Clow` and `R4-Chigh`, `R5-D2`, `R5-D2-rank`, 15 of
`R6-C4`, and `songs`.
- The stage 1 run id is `stage1`. The wire log is `wire.jsonl` in the three run folders looked at.
- `R1-B2B4-seg1-copy`, `RR`, `RRX`, the dry folders and `keytest` are not in the table.
- `{RPA}` (the RP-031 analysis folder): no folder with "analysis" in its name is at the top level of `rp031` or
  `rc1-supp`. Research must name it.

## 2. The 14 mismatches

### Status

**1. The document is not frozen.** It says "DRAFT. Not frozen." O1 to O4 and O6 are open, and XC-19 is open.
Needed: XC-19 done and reviewed, corrections ruled on, document frozen, then the first leg.

### Commands that fail as written

**2. I-S2, clone (tested).** The bundle holds only `refs/repro/3190b5597`. `git clone` does not fetch that name, so it
makes an empty repository and the checkout fails. Add one line after the clone and its config line:

```
git -C {SRC} fetch {REPRO}/src.bundle refs/repro/3190b5597:refs/repro/3190b5597
```

With it, HEAD and the tree hash equal I-S3. The same fault affects `{RESROOT}` (W-8, A2-7), Windows and the Mac.

**3. I-S2, `git bundle verify` (tested).** It stops with "need a repository to verify a bundle". Run it after the clone:

```
git -C {SRC} bundle verify {REPRO}/src.bundle
```

**4. I-S5, line endings (tested).** "0 lines" is impossible: 145 files have `eol=crlf` in .gitattributes, so they are
LF in the index and CRLF in the work tree on purpose. The command also reads the protected files. Replace with:

```
git -C {SRC} ls-files --eol -- . ':(exclude,icase)*holdout*' > {REPRO}/eol.txt
grep -v 'attr/text eol=crlf' {REPRO}/eol.txt > {REPRO}/eol-checked.txt
{PY} {TS}/ta_files.py eol {REPRO}/eol-checked.txt                              (must print ok)
grep 'attr/text eol=crlf' {REPRO}/eol.txt | awk '{print $1,$2}' | sort | uniq -c  (145 i/lf w/crlf, 1 i/none w/none)
```

Result on the clone: ok for 21,624 files, plus the 146 above. 76 protected paths are left out. To rule: whether I-S4's
`status` and `diff` need the same exclusion; I used it.

**5. I-L3 and I-L4, Qt (configure tested).** Qt is in the user's home, which CMake does not search. The document also
names no distro; the default one has no compiler. Use `wsl.exe -d Ubuntu-24.04` and:

```
env -i HOME=$HOME PATH=/usr/local/bin:/usr/bin:/bin LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen \
  CMAKE_PREFIX_PATH=$HOME/Qt/6.8.3/gcc_64 cmake --preset linux-gcc
(same env) nice -n 10 cmake --build --preset linux-gcc-release -j 6
$HOME/Qt/6.8.3/gcc_64/bin/qtpaths6 --qt-version                                (in I-L4)
```

`env -i` also keeps the Windows PATH out of the build.

### The record is laid out differently

**6. H-2 and H-3 cannot run (proposed).** No `MANIFEST.sha256` was found in the offline folders (searched to depth 4)
or in the two paid folders looked at. The column "MANIFEST sha256" in experiments.md section 5 holds the manifest.json
hash (checked on E01 and E39). Hashes in `bundle-manifest.json` cannot replace it directly: the bundle stores a
canonical copy (times and paths removed, numbers cut to 12 digits), so result.json differs from its bundle entry in 15
entries. That is the bundle's design (tools/evidence/bundle.h) and not by itself damage. Proposal:

```
H-2  sha256 of each result.json and manifest.json = the two columns of experiments.md section 5
H-3  GIT_OPTIONAL_LOCKS=0 git -C {OUTREPO} diff --quiet {OUTCOMMIT} -- <f>                (exit 0)
     GIT_OPTIONAL_LOCKS=0 git -C {OUTREPO} ls-files --others -- <f>                      (only the two large bundle.zip)
H-3b mg_evidence bundle verify <bundle>                                                  (36 folders that have one)
```

After packing, TRACKA-INDEX.sha256 inside the tar protects the bytes. Without a bundle: E15-r4, E39-r3, E51-r2.

**7. Folder names.** O7 gives `out/experiments/E-NN/<run-id>/`; the real form is `rc1/offline/Exx-r2/E-NN`. O7 names
-r2 for seven entries only and E15-r3; section 1 gives the latest attempt for each. To rule: E15-r3 or E15-r4.

**8. Songs are not all in MidiGenesis-out.** `H-4`, `A3-2` and `A3-5` need them.
- E01, E07, E10, E29, E59, E64 and E65: only in `X`. No tracked MidiGenesis-out path carries their run stamp. I did
  not look for them inside the bundles; the bundle manifests list no `/songs/` path.
- **New finding, E02:** the copy in `C` is incomplete. It has 345 of 600 songs, and its index.csv hash differs from
  manifest.json. Its README gives the copy time as 11:41 EST, while E02 ran from 11:37:44 to 11:43:57 EST. `X` has all 600.
- E03, E17, E31 and E32: the index.csv in `C` matches manifest.json.

Proposal: the lead copies the complete songs folders for those eight entries from `X` into a new MidiGenesis-out folder,
checks each index.csv against `songs.index_sha256`, then checks every file with
`{PY} {TS}/ta_files.py songs <folder> <folder>`. Until then `rc1-exec2` holds the only copy I found and must not be
removed. The incomplete E02 copy stays, marked as incomplete.

**9. `results/` and `evidence-release/` are not in `{DATA}`.** On main, `results/` last changed on 2026-12-06. The
filled versions are on the branch `closeout/records`, commit 4a638e5a2 (154 files differ from main in the two folders).
That branch is in the local repository; `git ls-remote` found no such branch on GitHub. Proposal: name commit
and path in O7, push or merge the branch, and fill `{RESROOT}` with:

```
git -C C:/GIT/MidiGenesis archive --format=tar 4a638e5a2 docs/lab/engineering/rounds/round6/results \
    docs/lab/engineering/rounds/round6/evidence-release > {REPRO}/records.tar
```

Before use, check the archive's names for protected paths, as T-1 does. I did not list them.

### A-L3 comparisons that cannot match the record

**10. E01.** `run --dev-bin` uses one folder for all three configurations (tools/evidence/run.cpp:380-387). The
"fp-fast-probe" arm would then be the normal build. The record's was a separate `/fp:fast` build. `core-release` was
also a separate Qt-free build. No option gives `--dev-bin` three folders, and `--bin-root` refuses a GCC build. To rule:
compare only the release, release-repeat and perturbation arms, and label the other two "not reproduced (no such
build)"; or label all of E01 that way.

**11. E39.** The analysis reads `results/E-NN` under `--root`. The record used a root with staged records
(`E39-r3-staging.log`). With plain `{SRC}` its primaries are `not_run`. **This also affects A-L2 and step W**, where
W-2 passes `--root {SRC}`. Proposal, E39 only: make a third clone `{E39ROOT}`, copy in the files the staging log names,
check both hashes in the log, and pass `--root {E39ROOT}` in W-2, A2-2 and A3-1. To rule: whether staging differs from
`{RESROOT}` enough to need its own root.

**12. Entries without a comparable result.** These are separate from E43 and E63.

| Entry | Record | Effect on A-L2 | Effect on A-L3 |
|---|---|---|---|
| E15 | no result.json | nothing to compare | nothing to compare; 2.7 h on Windows |
| E26 | never ran | nothing to compare; W-7 and A2-6 have no input | already excluded |
| E32 | not_run, analysis_error | W-2 picks the `--stage route` line, which is not the final analysis | record is an error result |
| E44 | not_run, analysis timeout (900 s) | no analyze line with exit 0 | Linux may finish in time, which counts as a mismatch |
| E52 | not_run, method_not_validated | can be recomputed | a not_run result to compare |

So A-L2 has at most **36** recomputable entries: ALL40 less E15, E26, E32 and E44. Proposal: label E15 and E26 "not run
in the record; nothing to reproduce", and rule on E32, E44 and E52 before any output.

### Other

**13. A-L1 also selects E43 and E63 tests.** `^(evidence|research)\.` matches them. Source comments at 3190b5597
(tests/r6/e43/e43.cmake, tests/r6/e63/e63.cmake) say both use planted or synthetic stand-ins and never the real
holdout. I did not run them. If
they should be left out, add `-E "^research\.(r6|r7_equiv)_e(43|63)"` to both A1-0a and A1-0b.

**14. Python version.** Linux has 3.12.3, the record used 3.12.10. No command change: section 0.5 already gives such a
difference the label `toolchain_version`, which never makes a value pass.

## 3. Corrections to my first report

- E39-r3 does have an analyze line with exit 0.
- The E02 songs are not safely copied, as the first report implied: see mismatch 8.
