# Red team: trackA-commands.md (commit 67d725136) before freeze

Reviewer: independent red team, 2026-12-09. Object: `docs/lab/research-review-audit/trackA-commands.md` at 67d725136
(cited below as `TA:<line>`). Code was read with `git show 3190b5597:<path>` and `git grep ... 3190b5597`. No project
binary, build or test was run. No path under out/, the holdout, its backup or MidiGenesis-out was opened, listed or
searched. Deviation items 38-40 were read from `git show origin/main:docs/lab/paper/deviations.md` (lines 245-251).
trackA-commands.md was not edited.

Counts: **2 blockers, 13 majors, 15 minors.** Section 4 gives a proposed ruling for each of the four named gaps.

## 1. Blockers

### B1. `--exclude mode` hides real musical differences (check 9)

- Evidence: TA:256-257 adds `of_record`, `mode` and `evidence_source_commit` to A3-2 with `--exclude`. The tool drops
  an excluded name at **every depth** of result.json and raw.json, not only at the top level
  (`tools/evidence/equiv_compare.cpp:108`, `if (excluded_.count(k))` inside the recursive walk).
- `mode` is a real output field in several analyses: the key mode of the key estimate
  (`src/analysis/key_estimate.cpp:41`, `:166`), the E63-rule mode verdict (`tools/evidence/entries/e63.cpp:102`),
  E02 (`e02.cpp:187`), E49 findings (`e49.cpp:137`), brief targets (`src/analysis/brief_adherence.cpp:1112`, `:1203`).
- Effect: a major/minor key flip or a failed mode verdict on Linux or the Mac would be silently skipped and the entry
  could read "reproduced".
- Fix: do not pass `--exclude mode`. Before A3-2, make scratch copies of both result.json files with only the
  top-level keys `$.mode` and `$.of_record` removed, by a pinned script frozen in this file (see M12). Compare those
  copies with no `--exclude` for these names. Assert separately that `$.mode` is `registered` / `dry` and `$.of_record`
  is true / false as expected. For `evidence_source_commit` see M7: assert it, never exclude it.

### B2. W and A-L2 do not compare the recomputed result (checks 8, 9)

- Evidence: `entry analyze` returns the analysis only in its stdout envelope (`tools/evidence/entries/entry.cpp:140-185`).
  Into the run folder it writes raw.json and nothing else (`entry.cpp:419-421`; same pattern in e31, e43, e47, e50).
  result.json and manifest.json in the scratch copy are the record's own bytes.
- So W-5 (TA:171-172) and A2-4 (TA:230) compare result.json, manifest.json and the songs of a copy with its source.
  They are identical by construction. Only raw.json is really recomputed, and only for entries that write it.
- W-3 (TA:166-168) is the only real check. Its fallback W-4 (TA:169-170) compares "the analysis object of each" but
  names no extraction rule. result.json is the runner's document: the analysis plus runner fields
  (`tools/evidence/run.cpp:600-620`, `addOrder`). A2-3 (TA:229) only canonicalises; it compares nothing.
- Effect: W cannot show exact equality of the reported numbers, and A-L2 has no tool comparison of them at all.
  "Reproduced" could be reported from trivially equal files.
- Fix: freeze one extraction rule now. Example: candidate = `analyze.json` `.result.result`; reference = record
  result.json minus the 12 `addOrder` keys of run.cpp:619-620 and any key `finish()` adds. Prove the rule on W first:
  it must give byte-equal canonical JSON for all 40 entries. Then on Linux and the Mac put each pair into two folders
  as `result.json` and run `equiv compare` on those folders. Report `fields_compared` per file, and treat a verdict
  with 0 fields compared as a failure, not as identical.

## 2. Majors

### M1. Tool `within_tolerance` is looser than the frozen table (checks 3, 11)

- Evidence: `tools/evidence/equiv_classes.h:52-60`. Statistic keys (`p`, `estimate`, `lo`, `hi`, `hl`, `mde`, ...)
  get **absolute** 1e-8 or 1e-6. Any pair with both values in [0, 1] gets absolute 1e-9, whatever the key. Classes come
  from key substrings: `exp` also matches `expected`, `explain`, `experiment` (`logExpKey`, line 45).
- The frozen row for derived statistics is "1e-12 relative" (TA:335). For p = 1e-6 that is 1e-18. The tool allows 1e-8.
- TA:386-388 maps `within_tolerance` straight to "reproduced within tolerance". TA:348-350 admits the gap but the
  mapping does not.
- Fix: in section 8, write: a tool `within_tolerance` is necessary, never sufficient. Every non-identical float is
  re-classed under the table row (7.1 or 7.2) by research. Unresolved = `unexplained`.

### M2. `equiv compare` shows only the first difference per file (checks 3, 11)

- Evidence: `equiv_compare.cpp:89` stores `fr.first` once; output has `first_difference` and counts only (`:441-442`).
- TA:285 ("re-classes every reported float difference") and TA:403-405 (hand checks of 4 ULP and 1e-12 rows) need the
  full list. The tool cannot give it. A tolerated first difference can also hide the path of a later "different" one.
- Fix: freeze a short pinned script (text and sha256 in this file) that walks both canonical JSON files and lists
  every differing leaf with path, both values, ULP distance and relative difference. Use it for every non-identical
  file.

### M3. `fp_contract` band contradicts the frozen build and the owner row (checks 3, 11)

- Evidence: at 3190b5597 every first-party GCC/Clang target is built with `-ffp-contract=off`
  (`cmake/MidiGenesisCompilerFlags.cmake:55-60`, MG-983, CTest `governance.r7_fp_flags`).
  First-party code therefore has no contraction on the Mac.
- TA:363-365 gives `fp_contract` a pass band of 10x the row tolerance. TA:286-288 says it is assigned only after an
  owner row adds it. Item 39 (deviations.md:248) names no such cause. So 7.2 grants a band that the frozen rules do not
  have.
- Fix: delete the `fp_contract` band and label from 7.2 and section 8. Add to I-L6: `fpMode` must be "precise"
  (`src/core/build_provenance.cpp`, `MG_FP_CONTRACT_OFF`). An FMA-looking difference in first-party code is then a
  build finding. One in CPython, libm or Qt falls under the 4 ULP row or `toolchain_version`.

### M4. The 7.2 log/exp row loosens 7.1 for large values, unstated (check 3)

- Evidence: TA:359 replaces absolute 1e-7 with relative 1e-9 and a floor of 1e-12. For |x| > 100 the relative bound is
  larger than 1e-7 (|x| = 5000 gives 5e-6). The rows for ratios and correlations become tighter. Only this row loosens.
- No discrete comparison is loosened (TA:367-368 is correct).
- Fix: state the loosening and its magnitude in 7.2, or cap the bound: pass if |a-b| <= min(1e-7, max(1e-9 x
  max(|a|,|b|), 1e-12)) for this row. Freeze the choice before the first M output.

### M5. `{RESROOT}` is unpinned and is read as code input, not only as data (check 5)

- Evidence: TA:40 says `{RESROOT}` "is data only". But `claims holm`, `claims table` and `tables render` read
  `docs/lab/round6/experiments-r6.md`, `scripts/experiments/frozen.json` and `docs/lab/round6/inventory.md` under
  `--root` (`tools/evidence/claims.cpp:77-82`, `:150-156`; `experiments.h:16`; `claims.h:17`). `results check` reads
  `evidence_registry.json`.
- Today these four blobs are equal on origin/main and 3190b5597 (blob ids checked). Round 8 plans to delete and move
  docs, so a later `{RESCOMMIT}` can differ.
- Fix: pin `{RESCOMMIT}` in this file now. Add a step before W-8 and A2-6: `git rev-parse {RESCOMMIT}:<p>` equals
  `git rev-parse 3190b5597:<p>` for each file the tool reads under `--root`. Better: build `{RESROOT}` as a 3190b5597
  checkout plus only `docs/lab/engineering/rounds/round6/results/` and `evidence-release/` from `{RESCOMMIT}`.

### M6. W has no source identity check, and Windows CRLF breaks byte comparisons (checks 5, 7)

- Evidence: TA:28 says `{SRC}` is "a fresh detached checkout" and also "the frozen worktree freeze-mg769". I-L1/I-L2
  exist only for Linux and the Mac (TA:72-73). W-2 and the fallbacks read `{SRC}` with no check.
- This host has `core.autocrlf=true`. `.gitattributes` at 3190b5597 leaves `results/E-NN/result.json`,
  `evidence-release/*.md`, `scripts/experiments/frozen.json` and `smf.py` unspecified (`git check-attr`). A Windows
  working tree holds them with CRLF; a Linux or Mac checkout holds LF.
- Effects: W-11 (TA:187-189) compares LF output with a CRLF working-tree file and fails. Any input hashed over raw
  working-tree bytes differs between hosts and looks like `input_drift`.
- Fix: add I-W0: `git -C {SRC} rev-parse HEAD`, `status --porcelain`, `diff --quiet`, and `git ls-files --eol`
  saved to `{REPRO}`. Run the same `ls-files --eol` on Linux and the Mac and diff the `w/` column for every file a leg
  reads. Compare W-11 and A2-9 against `git show {RESCOMMIT}:<path>` bytes, never the working tree. Pick one `{SRC}`
  wording for W.

### M7. Build identity cannot be shown as written (checks 5, 9)

- Evidence: `mg_evidence --version --json` returns only `tool` and `version` ("mg_evidence/1 (MG-906)")
  (`tools/evidence/cli.cpp:144-150`, `cli.h:30`). I-W4 and I-L6 (TA:62-63, 84-85) expect `sourceCommit` and a compiler.
- In dry mode the manifest's `evidence_source_commit` is the binary's own `sourceCommit` (`run.cpp:500`). That is the
  one in-band proof that `{LBIN}`/`{MBIN}` were built from 3190b5597. TA:256-257 excludes it.
- Fix: take `sourceCommit`, `compiler`, `fpMode` from `{MG} --version --json` (`src/cli/version_cli.cpp:3`) and the other
  Qt CLIs. For mg_evidence, keep the build log and the `bin-manifest.txt` timestamp order. Assert
  `evidence_source_commit == 3190b5597e03c27e7654af6060f7b9c455e4675c` in every A3/M3 manifest; do not exclude it.

### M8. A3 songs land outside the compared folder (checks 8, 9)

- Evidence: `mg_evidence run` writes songs to `<root>/out/experiments/E-NN/<stamp>/songs` (`run.cpp:32`, `:389`),
  not under `--out`. `equiv compare` looks for `songs/index.csv` under the folder it is given
  (`equiv_compare.cpp:394`). `equiv run` copies the songs in for this reason (`equiv_run.cpp:209`); A3 has no such step.
- Also, a file absent on both sides is skipped silently (`equiv_compare.cpp:317`). If `{REC}/E-NN` does not hold
  result.json or raw.json, nothing is compared and the verdict is still "identical". The layout of `{REC}/E-NN` is
  assumed but not cited (experiments.md:453 lists MANIFEST.sha256, attempts.jsonl, journals, index.csv only).
- Fix: after A3-1, copy the folder named by `manifest.json` `songs.folder` into `{REPRO}/A-L3/E-NN/songs`. Before the
  leg, write the file list of `{REC}/E-NN` (names only, from MANIFEST.sha256) into the part log and name which folder
  holds result.json, raw.json and manifest.json. Require `fields_compared > 0` for result.json in every compare.

### M9. E26 cannot reach a clean-room step in A3 (check 11)

- Evidence: "A dry run runs no arm" (`scripts/experiments/e26/analysis.py:10-11`; `tools/evidence/entries/e26.cpp:346`).
  `--dev-bin` makes the run dry (`run.cpp:318`). Arms A and A_repeat also call `run-all --bin-root`
  (`e26/analysis.py:36-37`), which gives `wrong_build` on a GCC build (TA:259-260).
- TA:261-264 expects a clean-room refusal. That never happens; the dry run returns without arms.
- Fix: see ruling G2 in section 4.

### M10. Network-off method breaks loopback (check 4)

- Evidence: a new network namespace from `unshare --net` has `lo` down. N-L1/N-L2 (TA:95-98) never bring it up.
  E15 measures the process endpoints, loopback included (`scripts/experiments/e15/analysis.py:3-5`), and its test binds
  127.0.0.1 (`tests/r6/e15/test_e15.py:32-39`). The Mac profile `(deny network-outbound (remote ip "*:*"))` (TA:103)
  also denies loopback.
- Effects: false A1-0 failures, a changed E15 result, or a lead who drops the sandbox to make tests pass.
- Also: N-L1 passes the real `{HOME}`. Studio settings and any provider consent there are read.
- Fix: Linux: first line of leg.sh `ip link set lo up`, then log `ip -o addr`. Mac: add
  `(allow network-outbound (remote ip "localhost:*"))` after the deny and log a loopback probe. Use an empty
  `HOME={REPRO}/home` on both. Pre-declare E15's expected endpoint set under the namespace.

### M11. The spend check cannot see a Linux or Mac call and will collide with paid streams (check 4)

- Evidence: `spend-total` reads only `%LOCALAPPDATA%\MidiGenesis\MidiGenesis Studio\keyring-ledger.json` and the share
  files beside it (`tests/tools/real_validation.cpp:4658-4661`, `:4733-4740`). A call made from WSL or the Mac never
  touches that ledger. The MIDI lane (item 37) and RC1 streams write the same ledger until Dec 12 23:59 EST.
- Also `spend-total` exits 3 when the ledger is unreadable (`:4818`); two identical "unreadable" outputs pass S-5.
- Fix: keep S-1..S-5 as custody checks of the Windows ledger, and say so. Add host checks on Linux and the Mac: no key
  in the environment, empty HOME, no credential-store entry for MidiGenesis, no provider enabled in settings. Require
  exit 0 from S-1 and S-3. Run each leg only when no paid stream is active, or after the key-ring hard stop.

### M12. Fallback scripts are not pinned (check 10)

- Evidence: P-1 and P-2 (TA:296-300) are new code that does not exist at 3190b5597. Their text is written into the
  report after the run (TA:406). A3-3 (TA:249-250) contains "..." and is not written out.
- P-1 says `charged_usd` is a "decimal string". It is a JSON number (`real_validation.cpp:518`). `wireLogTotals` sums
  it as a double, in file order, over `event == "result"` lines only (`real_validation.cpp:566-600`). A Decimal sum
  can differ from the stored value in the last digit, so the exact rule fails or gets loosened.
- `smf.notes()` ignores tempo and metre maps (`scripts/experiments/smf.py:70-89`). On Windows `python3` can be the
  Microsoft Store alias, which may try a download.
- Fix: put the full text of every fallback script in this file now, with its sha256, before any output. P-1: float
  sum in line order over `result` events, compared by `repr`. A3-3: compare `notes()`, `tempo_map()` and `metre_map()`.
  Use the Python named in the freeze-env record (`--python` path), never the `python3` alias.

### M13. Transport by `git clone` needs a credential and brings holdout trees (check 6)

- Evidence: TA:136-139 clones MidiGenesis-out with `--filter=blob:none --no-checkout`. A private repository needs a
  GitHub credential on the Linux and Mac host, which contradicts "No key travels with it". A blobless clone still
  fetches every commit and tree, so every path name in the repository arrives. Any later `git show`, `log -p` or
  `diff` on a holdout path fetches the blob on demand.
- Fix: on Windows run `git -C {OUTREPO} archive {OUTCOMMIT} -- <f1> <f2> ...` for the named folders only (no holdout
  path in the list), record its sha256, and move the archive by local copy. No clone and no token on the other hosts.
  H-1/H-2 then read the archive's own MANIFEST.sha256 files.

## 3. Minors

1. **Wrong line citation; failure rules paraphrased (check 2).** The table rows TA:324-339 are a byte-exact copy of
   rev13 lines 237-252 at 44ec59b40 (checked with `cmp`; file sha256 2d81d5ba... matches). But the heading is at rev13
   line 235, not 195 (TA:15-16, TA:320), and lost its `###`. The failure rules are at 254-263, not 214-223. TA:341-346
   paraphrase them and drop "No patched build is run", the `library_unspecified` examples and "or with Track A". Fix
   the line numbers and copy the rules verbatim.
2. **I-W1 cannot list 46 files (TA:56-57).** `{WBIN}/*` does not recurse, and 15 of the 46 manifest files are in
   subfolders (`generic/`, `imageformats/`, `sqldrivers/`, ...). cmd does not expand `*`. The manifest lines are
   `sha256 size path`, cmake prints `sha256  path`. Fix: hash each path listed in the manifest and compare as a set of
   (sha256, path). Run I-W1 again after W.
3. **I-W3 path (TA:60).** It names `{SRC}/.../evidence-build.json`, which TA:66-67 says is not in 3190b5597. Use the
   `{REPRO}` copy in the command itself.
4. **Windows shell traps (check 7).** cmd treats `/` in a relative program path as a switch: use an absolute `{EV}`.
   From Git Bash, `cmd /c` is path-converted: use `cmd //c` or `MSYS_NO_PATHCONV=1`. Single-quoted JSON in P-9..P-11
   (TA:307-309) is not quoted by cmd. P-7 prompt text passes the console code page. H-3 manifest lines may carry the
   `*` binary marker. A2-3 writes to a relative `analyze.canon.json` (TA:229). W-4 (TA:169) saves no output file.
5. **ucrtbase rule contradicts W (TA:58-59 vs TA:156-159).** Ruling: W stays exact. A changed ucrtbase is logged and
   every difference is still a W finding, never re-classed under §2a.
6. **W-3 "the analysis line" is ambiguous.** Every mg_evidence call in a run, `entry step` included, is logged as
   `kind: analysis` (`tools/evidence/run_steps.cpp:562`). Use the line whose args start `entry analyze`.
7. **E41/E49 `--max-seconds` does not exist at 3190b5597** (`git grep` finds nothing in scripts/experiments, src/cli
   or entries). The bound is a per-call `TIMEOUT` that turns a slow call into an exclusion and `not_estimable`
   (`scripts/experiments/e41/analysis.py:20`, `:51`). Pre-declare how a timeout the record did not have is labelled.
8. **E43/E63 by name in every loop.** experiments.md:450 says all 42 entries are offline, so "RC1 offline entries only"
   (TA:243) includes E43 and E63. Write the 40 ids into A3-1 and M3. Name `scripts/experiments/holdout_attributes.json`
   (it sits beside `prompt_attributes.json` at 3190b5597) as never passed to P-8.
9. **P-7 needs tuning.json.** rp031-report.md step 7 reads prompt text from tuning.json. It is not in the 0.5 transport
   list. The prompt text on argv also lands in shell history and part logs.
10. **N-L2 and the Windows key check.** `grep -c` exits 1 when it prints 0, which stops `leg.sh` under `set -e`. On
    Windows the key is in the credential store, not the environment; TA:105-107 proves nothing about it. Say so.
11. **A1-0 pass-set comparison (TA:205-206).** Windows-only tests are not registered on Linux or the Mac. Freeze the
    expected test list per OS before the leg.
12. **P-9 uses the stored diffs file (TA:307).** That skips the chain P-8 -> cell value -> diff. Rebuild the diffs from
    P-8 output and also compare them with the stored file.
13. **Python version.** Entry analyses partly run in host CPython (`run_experiment.py` docstring lines 16-19). Log the
    version against the freeze-env record; a different version is `toolchain_version`, named per entry.
14. **A1-1 side effects.** It runs on Windows outside any namespace, calls `python` (`equiv_run.cpp:156`) and adds two
    worktrees to the shared `.git` (`:173`). State its network rule (W rules) and run `git worktree prune` after.
15. **`{WIRELOGS}` and `{DATA}` lists.** "Every wire.jsonl of the RC1 paid folders" (TA:121-122) and "the custody
    folders" (TA:37) are not enumerated. If the lead builds them by searching out/, the search walks the holdout. Write
    both lists from committed indexes into this file, and forbid `find`/glob under out/.

## 4. The four named gaps: proposed rulings

- **G1. E42's A-L1 class, and A-L1 inputs in general (M-level).** `equiv run --input` is only checked for refused paths
  and copied into run.json (`equiv_run.cpp:101-102`, `:255-260`). It is never passed to the runner, whose argv is fixed
  (`:185-188`). `--inputs` only sets the class label. So A1-1/A1-2 run `run_experiment.py Exx --dry-run --dev-bin` on
  the checkout's own inputs, not on `{DEVIN_Exx}`. The dev, synthetic and planted inputs of each entry live in its
  `research.r7_equiv_eNN` harness (`tests/evidence/entries/CMakeLists.txt:21-31`, `:55-63`), which A1-0 runs.
  Ruling: (a) S and P count as CI dev fixtures, because they are exactly the CI test inputs (rev13 B1: "the CI fixture
  set"). (b) A-L1a = A1-0 for all 40 entries, E42 included (`research.r7_equiv_e42` and `_failing_verdict`). (c) Drop
  `--input` and the D/S/P selection from A1-1/A1-2, or keep them only as a labelled "dry run on the checkout's default
  inputs with `{DEVSEEDS}`", after research checks that those inputs are not registered or holdout data.
- **G2. E26 clean-room step.** The premise is wrong (M9): a dry run runs no arm. Ruling: do not run A3-1/M3 for E26.
  Label "not reproduced (registered-only pipeline: dry run runs no arm; arms need --bin-root)". Keep A-L2/M-L2 recompute
  and `bundle verify` for E26. No patch, no `windows-msvc` configure on Linux or the Mac.
- **G3. 4 ULP and 1e-12 relative rows by hand.** The tool cannot apply them (M1) and shows one difference per file
  (M2). The erfc/exp/log/lgamma values are inside the statistics module and are not output fields. Ruling: (a) the
  pinned full-diff script of M2 lists every differing leaf with ULP distance and relative difference; (b) a p value or
  other direct output of erfc/exp/log/lgamma passes at <= 4 ULP; every other derived statistic passes at <= 1e-12
  relative and within 10x its largest input tolerance; (c) where the input of the call cannot be named from
  `stats_calls`, the value is `unexplained`; (d) the script text and sha256 are frozen here before any output.
- **G4. fp_contract.** Ruling: remove it (M3). The frozen build compiles without contraction. Differences go to
  `float_order` within the 7.2 row, `library_unspecified` or `toolchain_version` from the closed list, else
  `unexplained`. If research wants to show a mechanism, it may use a separate diagnostic build that never sets a
  verdict. Any new cause needs an owner row appended before the first M output.

## 5. Checked and found sound

- Every `mg_evidence` command and option in sections 1-6 exists at 3190b5597 (`build/canon/claims/tables/bundle/
  entry/equiv/result/results/run/freeze-env` registrations; options checked against `valueOptions`).
- `studio mgl validate --mgl`, `mgl compile --out --seed`, `studio lab rank|arm|attributes`, `studio stats
  paired|adjust|bootstrap|describe` exist with the flags used. `real_validation spend-total` is read-only and writes
  nothing without `--out`.
- `--causes` accepts only `library_unspecified`, `toolchain_version`, `input_drift` (`equiv_classes.h:30-33`), as TA says.
- `equiv run` refuses registered seeds and `--bin-root` runner args, so registered mode cannot be reached from A-L1.
- The build fetches nothing (`tests/cmake/repo_hygiene_test.cmake:3`). `linux-gcc`, `macos-appleclang` and their
  `-release` build and test presets exist.
- The 7.2 table keeps every discrete output exact (TA:367-368).

Process note: to read the three preset conditions the reviewer ran `python -I -c` on the output of `git show`
(standard library JSON parse only). No project binary was run.
