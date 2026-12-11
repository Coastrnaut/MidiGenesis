# B20: Process-level integrity check of the RC1 offline entries E08, E03, E31 and E52 (2026-12-10, about 11:45 EST)

Doc-only research agent. No binary was run, nothing was built, spent, committed or edited except this file. Every check
reads files or hashes them. No outcome value is stated. Where a file holds an outcome or result field, this note only
says the field exists and gives its type. No path naming the holdout was opened, listed, searched or hashed.

## 0. Scope and sources

- Entries: E08, E03, E31 (summary outcome `complete`) and E52. E52 has finished: its summary was written at 11:29 EST
  with process outcome `run_failed` and runner exit 7.
- Run folders (from B13 section 1 and OPLOG): `C:/GIT/MidiGenesis-out/rc1/offline/Exx-r2/`, summaries `Exx-r2.txt`.
- OPLOG = `C:/GIT/MidiGenesis-out/rc1/offline/operator.log`. BINLOG = `.../operator-binary.log`.
- BINROOT = `C:/GIT/MidiGenesis/out/r6-evidence/3190b5597e03c27e7654af6060f7b9c455e4675c/` (`record.json`, `release/`).
- BRM = the frozen bin-root manifest, `docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt` at cddd8b152
  (identical on main).
- Run root = worktree `rc1-exec2` at 3b30d4a9b (clean: `git status --porcelain` is empty).
- Two path corrections to the brief:
  - The frozen entry text is `docs/lab/round6/experiments-r6.md`, not `docs/lab/paper/experiments-r6.md`
    (`scripts/experiments/freeze.py:44`).
  - The entry hashes are in `scripts/experiments/frozen.json`. There is no `docs/lab/round6/frozen.json`.
- Run root versus freeze commit: `git diff --name-only 3190b5597 3b30d4a9b` lists 3 files only (`evidence-build.json`,
  `freeze-env.json`, `qt-listing.txt` in `docs/lab/engineering/rounds/round6/`). frozen.json, evidence_registry.json,
  multiplicity_registry.json, experiments-r6.md, the fixture manifest, the claim-table rules and the
  e03/e08/e31/e52 scripts are byte-identical between the two commits.

## 1. Checks that hold for all four entries

| # | Check | Result | Evidence |
|---|---|---|---|
| A1 | Driver binary sha256 = frozen value | PASS | BINLOG lines 13-16: `binary_sha256=07c1b190...1c20` = `expected`, `manifest=cddd8b152`. BINROOT `record.json:574` (`mg_evidence`) and BRM line 22 give the same hash |
| A2 | Bin-root folder = frozen manifest | PASS | All 46 files in `BINROOT/release` match BRM by sha256 and size. 46 files on disk, none newer than `record.json` |
| A3 | Product CLIs = record | PASS | Disk sha256 of `midigenesis`, `midigenesis_studio_core`, `midigenesis_ws`, `midigenesis_ws_mcp` = `record.json:578-581`. Each run manifest lists the same values as `binary_sha256_informational` |
| A4 | Build identity seen at run time | PASS | `selfcheck-probe.json` and `selfcheck.json` `evidence_build`: sourceCommit 3190b5597, Release, MSVC 19.51.36260.0, fp precise, Qt true, for all four CLIs. The four `selfcheck.json` files are identical apart from durations |
| A5 | Record hash and freeze-env | PASS | OPLOG lines 28, 32, 34, 36 ("pre"): run-root HEAD 3b30d4a9b, record folded 43dd397e. `sha256(BINROOT/record.json)` = 43dd397e. `_env/fe-E08`, `fe-E03`, `fe-E31` and `fe-E52.json` are byte-identical to `_env/freeze-env-2205.json`: evidence_build_sha256 43dd397e, root_head 3190b5597, Python 3.12.10 with interpreter sha256 4d6f5f81 |
| A6 | Fixture manifest | PASS | `tests/fixtures/r6/manifest.json` sha256 b9cc8ccd... in rc1-exec2, at 3b30d4a9b and at 3190b5597. Set hash e274c2e7. Same as `record.json` fixture_set and each run manifest's `fixture_manifest_sha256` and `fixture_set_sha256`. Selfcheck `fixture_manifest` is pass |
| A7 | Registry and rules hashes | PASS | Summary `registry_sha256` b70ad7ab = LF-folded sha256 of `scripts/experiments/evidence_registry.json` (`tools/evidence/runall.cpp:343`, `experiments.h:17`). Multiplicity registry 7b3c1117 and claim-table rules 4c3d727d (LF-folded) = frozen.json and each manifest's checks |
| A8 | Offline and outbound | PASS | Probe `endpoints: []`, `violations: []`. Selfcheck `outbound_probe` reports 0 violations. Manifests have `mock: false`, `mode: registered`, `of_record: true`, `driving_clean: true` |
| A9 | Plan | PASS | Each `plan.json` has decision `run`, reason "no committed result", 42 registry entries, `only` = the entry. Summary `plan_sha256` = sha256 of the `plan.json` on disk |
| A10 | Summary = .txt copy | PASS | `cmp Exx-r2.txt Exx-r2/summary.json` gives identical bytes for all four |

## 2. Per-entry checks

`ok` means every listed file matched. "Journal" is the runner's `journal.jsonl` (`tools/evidence/journal.cpp`). Each
record carries a sha256 of its own canonical JSON (lines 64-69, 176). It is a per-record checksum, not a chain linking
records. No operator-session chain file and no `replay-verify` output exists in these folders, so none was read.

### E08 (MG-773), folder `E08-r2`

| Check | Result | Evidence |
|---|---|---|
| Entry text hash | PASS | Recomputed over `## E08` in experiments-r6.md (line 270), LF, trailing newlines stripped: 814c6f18... = frozen.json at 3190b5597 line 14 = index row = manifest `entry_sha256` and `entry_index_sha256` = deviation report line |
| Seeds | PASS | Manifest `seeds` is the 10-value 20261203 family, as the entry's "Seeds and pinning" field requires (line 291). Recorded argv seeds come from that base plus per-history offsets (`scripts/experiments/e08/steps.py` line 39 uses `row["seed"] + i`). 1000 history folders match the entry's n = 1000 |
| Journal | PASS | 8 records (plan, E08, summary, bundle; each start and done). seq 1-8 with no gaps. 8 of 8 checksums recompute. The last line ends with a newline |
| Outputs vs journal | PASS | 16,178 output hashes in the journal match disk (0 differ, 0 missing), bundle.zip included |
| Outputs vs bundle manifest | PASS | 13,114 of 13,115 `environment/raw` entries match disk. The one difference is `journal.jsonl`: the bundle holds a 1,631,757-byte prefix, and the disk file is that prefix plus the final `bundle done` record (prefix hash matches). The other 3,064 files match the `content` part. Every disk file is covered except the bundle artifacts |
| Recorded inputs | PASS | `recorded/index.jsonl` sha256 fd584cc1 = manifest. 12,084 lines = `studio_calls` = `recorded_inputs.count`. Every call is `midigenesis_ws`, config release |
| Bundle | PASS | bundle.zip 63f2304c = `bundle.zip.sha256` = journal. All 8 parts match `bundle.zip.parts.sha256`. The concatenated parts equal the whole |
| Times | PASS | OPLOG line 31 08:51:35-09:13:31 EST. run.log 13:51:35Z-14:13:06Z. Manifest 13:51:36Z-14:12:58Z. These nest in order |
| Exit | PASS | Wrapper rc 0, runner_exit 0, manifest exit_code 0, status ran, summary outcome `complete`, selfcheck pass with all 8 checks pass |
| Warnings | PASS (note) | The runner.log stderr section is empty, and run.log and runner.log have no "warn". `deviations.md` says "none". Exclusions 0. Note: 595 recorded calls end `timeout` and 83 end with exit 7. The E08 script implements each kill moment as a call timeout (`e08/steps.py` lines 3-4, 89), so these are design calls, not exclusions. Not interpreted further |
| Outcome fields | exist | Manifest `outcome` (string). Summary `result_outcome` (string). runner.log and OPLOG line 31 also carry the result |

### E03 (MG-784), folder `E03-r2`

| Check | Result | Evidence |
|---|---|---|
| Entry text hash | PASS | Recomputed at line 130: af5c7f5c... = frozen.json line 9 = index = manifest = deviation report |
| Seeds | PASS | Manifest lists the 10-value family. Recorded argv uses 20261203, 20261204 and 20261205, 1,536 calls each, which fits "3 seeds per parameter" (entry line 142) |
| Journal | PASS | 8 records, seq 1-8, 8 of 8 checksums, closed last line |
| Outputs vs journal | PASS | 10,767 of 10,767 match disk |
| Outputs vs bundle manifest | PASS | 10,763 of 10,764 raw entries match. `journal.jsonl` is a verified prefix, as for E08. The 4 content-only files match |
| Recorded inputs | PASS | index sha256 7666e3b1 = manifest. 10,753 lines = `studio_calls`. Every exit is 0 |
| Songs | PASS | Summary `songs.index_sha256` 90ac2269 = sha256 of `rc1-exec2/out/experiments/E-03/20261210T141332Z/songs/index.csv`. 9,216 rows (4,608 midi + 4,608 source) all match disk. No file is unindexed. The midi count equals the summary count of 4,608 |
| Bundle | PASS | bundle.zip 22ae05ad = sidecar = journal. All 10 parts match. The concatenated parts equal the whole |
| Times | PASS | OPLOG line 33 09:13:31-09:43:01. run.log 14:13:32Z-14:42:35Z. Manifest 14:13:32Z-14:42:22Z |
| Exit | PASS | rc 0, runner_exit 0, exit_code 0, status ran, outcome `complete`, selfcheck pass |
| Warnings | PASS | stderr is empty and no "warn" appears. `deviations.md` says "none". Exclusions 0 |
| Outcome fields | exist | Manifest `outcome` (string). Summary `result_outcome` (string). `reason` is a non-null string |

### E31 (MG-788), folder `E31-r2`

| Check | Result | Evidence |
|---|---|---|
| Entry text hash | PASS | Recomputed at line 550: ceabaae6... = frozen.json line 24 = index = manifest = deviation report |
| Seeds | PASS | Manifest lists the 10-value family. Recorded argv uses 20261203-20261205, 24 calls each, which fits "3 seeds" (entry line 562) |
| Journal | PASS | 8 records, seq 1-8, 8 of 8 checksums, closed last line |
| Outputs vs journal | PASS | 3,112 of 3,112 match disk |
| Outputs vs bundle manifest | PASS | 3,108 of 3,109 raw entries match. `journal.jsonl` is a verified prefix. The 4 content-only files match |
| Recorded inputs | PASS | index sha256 16aff6b3 = manifest. 3,096 lines = `studio_calls`. Exits: 2,808 were 0, 216 were 2 (equal to the 216 `setup` attempt records) and 72 were 5. Exclusions 0. Not interpreted |
| Songs | PASS | index sha256 5ae75b9c = summary. All 1,296 midi rows match disk. No file is unindexed |
| Bundle | PASS | bundle.zip 734eb597 (16 MB) = journal. It is tracked in MidiGenesis-out |
| Times | PASS | OPLOG line 35 09:43:02-09:52:57. run.log 14:43:03Z-14:52:56Z. Manifest 14:43:04Z-14:52:54Z |
| Exit | PASS | rc 0, runner_exit 0, status ran, outcome `complete`, selfcheck pass |
| Warnings | PASS (note) | stderr is empty. `deviations.md` lists 4 pre-written deviation and method notes, and its generated report says "none". These are for research to rule on and are not judged here |
| Outcome fields | exist | Manifest `outcome` (string). Summary `result_outcome` (string). `reason` is a non-null string |

### E52 (MG-809), folder `E52-r2`

| Check | Result | Evidence |
|---|---|---|
| Entry text hash | PASS | Recomputed at line 998: 2d4cbe11... = frozen.json line 40 = index = manifest = deviation report |
| Seeds | PASS | Manifest lists the 10-value family. The entry declares 10 seeds (line 1010). The recorded argv has no `--seed` flag, so per-call use could not be read from argv |
| Journal | PASS | 8 records, seq 1-8, 8 of 8 checksums, closed last line |
| Outputs vs journal | PASS | 24,496 of 24,496 match disk |
| Outputs vs bundle manifest | PASS | 19,595 of 19,596 raw entries match. `journal.jsonl` is a verified prefix. The 4,901 content files match |
| Recorded inputs | PASS | index sha256 35c0f14c = manifest. 19,586 lines = `studio_calls`. One call exited 2 |
| Bundle | PASS | bundle.zip 473bea03 (147.6 MB) = journal |
| Times | PASS (note) | OPLOG line 37 09:52:58-11:29:54. run.log 14:52:59Z-15:38:55Z (10:38:55 EST). Manifest 14:53:00Z-15:38:44Z. The bundle stage then ran about 51 min (bundle.zip mtime 11:29) |
| Exit | PASS (recorded refusal) | Wrapper rc 0. runner_exit 7, manifest exit_code 7, run.log "exit 7 status failed", summary outcome `run_failed`, status `failed`. The pre-checks all passed, and the extra manifest check `cluster_count` is `fail`. OPLOG lines 38-39: the driver halted, the lead reviewed it as a registered method guard, not an infrastructure fault, and left it for research's ruling. The records agree with each other |
| Warnings | PASS | stderr is empty. `deviations.md` records the withheld result and its reason |
| Outcome fields | exist | Manifest `outcome` (string). Summary `result_outcome` (string) |

## 3. Process findings (not failures of the run records)

1. **E52 custody gap (open).** The 11:25 MidiGenesis-out backup (78434d178) came before E52 ended. `git status` shows
   `E52-r2/bundle.zip` and `bundle-manifest.json` untracked and `E52-r2.txt` and `journal.jsonl` modified.
   `bundle.zip` is 147.6 MB, over GitHub's 100 MB limit. It has no `.part-*` files or `.sha256` sidecar, unlike E08
   and E03 (whose `bundle.zip` is in `.git/info/exclude` lines 8-9 with tracked parts). It needs the same split before
   "experiments done" item 2 can hold.
2. **Songs outside MidiGenesis-out.** The E03 and E31 song files (9,216 and 1,296 indexed files) live only under the
   worktree `rc1-exec2/out/experiments/`. They are not in the bundles, and `git ls-files` in MidiGenesis-out finds none
   for those run ids. Only the index hash travels in the summary. This follows the keep-in-out policy, but removing
   rc1-exec2 would lose them. Suggest a copy or backup before any worktree cleanup.
3. **OPLOG concurrency field looks stale.** Every line since attempt 2 (21:37) says "concurrent paid line:
   room.log:21:29:37 var-a start | Round 8 agents active: 6". The E08-E52 lines (31-37) repeat it unchanged. It
   probably does not reflect the load at run time. Worth a lead note. It is not used by any integrity check.
4. **OPLOG carries result values.** Lines 31-37 print the result field next to the process fields. Readers who must
   stay outcome-blind should read the `Exx.txt` process fields, not the OPLOG lines.
5. **Bundle content versus raw.** The bundle's `content/` part is a normalised copy whose hashes differ from the disk
   files for the JSON and log outputs. The `environment/raw/` part is the byte-exact copy. Verification must use
   `environment/raw/`, as was done here.

## 4. Verdicts

| Entry | Process outcome | Integrity verdict |
|---|---|---|
| E08 | complete | **PASS** on every check |
| E03 | complete | **PASS** on every check |
| E31 | complete | **PASS** on every check (its 4 written deviation notes are for research to rule on) |
| E52 | run_failed (runner exit 7, method guard) | **PASS** as an internally consistent record of a refused run. Custody is open (finding 1) |

All four ran on the frozen bin-root (BRM, 46 of 46 files), from the clean run root 3b30d4a9b. Each used the frozen
entry text, fixture set, registry and rules. Each has a journal whose checksums, output hashes and bundle agree with
the disk.
