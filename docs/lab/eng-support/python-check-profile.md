# Python check profile (RP-172)

> Note 2026-12-05: the Python scripts named here were current when this was written. The Round 6 tooling work (MG-836..869) has since replaced most of them with `mg_repo_check`, `mg_ledger` or `cmake -P` under the same CTest names; `docs/lab/process/cpp-tooling-renames.md` maps the old names to the current tools.

Research study for engineering, 2026-12-03/04. This is read-only measurement. No product file, test, CMake file or
script was changed. The fixes below are backlog for engineering. Follow-up to RP-166
([gate-time-profile.md](gate-time-profile.md), P1).

## 1. Scope and method

- **Checks (21)**: the top 15 of the RP-166 MG-638 top-30 table, the remaining `*_negative` self-tests of RP-166
  section 3, and governance.owner_scripts. All of them were run with the exact CTest command lines from
  `tests/CMakeLists.txt`, `tests/round3_guides.cmake`, `tests/round3_ux.cmake` and `tests/round5_handoff.cmake`.
- **Tree**: the research worktree. Its HEAD moved from 8bb745cb to ccf15607 during the run, but no profiled script
  changed (`git diff --stat 8bb745cb ccf15607`). The shared checkout C:\GIT\MidiGenesis was only read: one directory
  walk and `git ls-files`.
- **Tools** (`docs/lab/eng-support/tools/`):
  - `rp172_run.py`: plain run. It records wall time, exit code, and the CPU seconds and process count of the whole
    process tree through a Windows job object.
  - `rp172_trace.py`: in-process run under cProfile, with an audit hook that counts file opens, subprocess launches
    and directory listings. Unittest modules run serially in one process.
  - `rp172_hygiene_probe.py`: counts the entries per top-level directory and times one `rglob("CMakeLists.txt")`.
  - `rp172_report.py`: writes `summary.txt`.
- **Outputs**: all raw outputs are under `out/eng-support/rp172/` (gitignored): `plain.json`, `<check>.prof`,
  `<check>.trace.json`, `summary.txt`, `tree_probe.json` and `ci/*.log`.
- **Contention**: an engineering gate and up to 5 agent builds ran at the same time. Every process ran at
  BelowNormal priority with at most 2 checks at once. Wall times are therefore inflated and noisy. A first run
  (`run1-aborted.log`) was stopped after the hygiene check had used 14 s of CPU in 17 min. The **CPU seconds** of
  the process tree are the robust measure. Traced runs carry cProfile overhead of 1.5-5x.
- **Regenerate**: `python -I docs/lab/eng-support/tools/rp172_run.py --mode both --jobs 2`, then
  `rp172_hygiene_probe.py` and `rp172_report.py` (see specs/rp-172-python-check-profile/quickstart.md).

## 2. Summary

| check | MG-638 s | worktree wall / CPU s, processes | root cause (evidence) | fix | saving s |
|---|---|---|---|---|---|
| governance.threat_model | 204.1 | 30.7 / 8.3, 1 | Walks the whole root twice (A) | A | 190 |
| policy.repo_hygiene | 181.8 | 94.6 / 19.3, 2 | Recursive globs walk the whole root (A); cmake reads all 15,984 tracked files | A + `git grep` | 165 |
| governance.architecture | 165.0 | 71.8 / 26.0, 1 | Strips each file 6.5x (C); walks the whole root (A) | C + A | 145 |
| docs.guide_facts_negative | 150.9 | 5.8 / 4.1, 1 | Walks the whole root (A) | A | 140 |
| docs.guide_developer_architecture | 150.2 | 11.8 / 2.8, 1 | Walks the whole root (A) | A | 145 |
| docs.guide_privacy_security | 149.9 | 14.5 / 3.5, 1 | Walks the whole root (A) | A | 145 |
| docs.guide_ai_composer | 149.9 | 6.1 / 2.9, 1 | Walks the whole root (A) | A | 145 |
| governance.baseline_negative | 139.9 | 367.1 / 83.2, 15 | Copies all of .autonomy 13 times (E) | E | 115 |
| governance.quality_gate | 119.8 | 145.6 / 22.9, 6 | Reads every tracked file twice and runs regexes line by line (D) | D | 105 |
| governance.ledger_extend_round5_negative | 110.8 | 926.8 / 545.3, 9529 | `ledger.py validate` launches git per record (B) | B | 80 |
| governance.ledger_extend_negative | 104.1 | 821.4 / 489.7, 8285 | Same as above (B) | B | 75 |
| governance.quality_gate_negative | 88.5 | 123.3 / 202.4, 75 | Rescans the whole repo 12 times (D) | D | 75 |
| governance.final_reconcile_round3_negative | 76.3 | 118.5 / 144.5, 822 | Copies the fixture repo per case, plus git commits (F) | F | 30 |
| governance.round4_migration_negative | 69.4 | 203.1 / 411.1, 6121 | Same as ledger_extend (B) | B | 50 |
| governance.round2_audit | 69.2 | 389.6 / 540.1, 9371 | 16 child `ledger.py validate` runs (B) | B | 55 |
| governance.final_reconcile_round5_negative | 52.7 | 127.9 / 29.4, 208 | Same as final_reconcile_round3 (F) | F | 20 |
| governance.final_reconcile_round4_negative | 46.2 | 180.4 / 31.0, 185 | Same as final_reconcile_round3 (F) | F | 15 |
| governance.final_reconcile_negative | 45.1 | 151.6 / 84.4, 445 | 56 `final_reconcile.py` subprocesses (F) | F | 20 |
| governance.round5_migration_negative | 41.9 | 191.0 / 202.8, 2821 | Same as ledger_extend (B) | B | 25 |
| ux.capability_map_negative | 38.4 | 84.0 / 14.0, 1 | Copies src/gui per case and opens the fresh copies (G) | G | 30 |
| governance.owner_scripts | (passes) | 11.7 / 4.5, 9 | Not slow. The CI failures were an environment problem, now fixed (section 4) | none | 0 |

Sources: `plain.json` for the worktree times, RP-166 Appendix A for the MG-638 times, `summary.txt` for the
evidence. A saving is the MG-638 time minus the projected time, rounded to 5 s (spec Clarifications).

## 3. Root causes

**A. Whole-root walks over the agent slots (5 checks, about 1,075 s).**
`threat_check.registered_tests` calls `root.rglob("CMakeLists.txt")` twice. `arch_check.link_edges` and
`guide_facts_check.Repo.tests` call it once each. `repo_hygiene_test.cmake` uses
`file(GLOB_RECURSE "${ROOT}/CMakeLists.txt" ...)`. All of them filter `build/`, `.claude/` and `out/` only after the
walk has finished.

- **Worktree traces**: the walk takes 79% of threat_model (47.1 of 59.5 s, 67,145 scandir calls, 52,376 of them in
  build/) and 96% of each guide check (24.2 of 25.2 s, 33,656 scandir calls).
- **Shared checkout** (`tree_probe.json`): 875,707 entries, of which 855,786 (97.7%) are under the excluded
  directories. The 8 warm slots under `.claude/worktrees` hold 756,201 entries, and build/ holds another 90,531.
  One `rglob("CMakeLists.txt")` took 120.0 s, and 116.8 s of that was spent in the excluded directories.
- **Match with the gate**: two walks explain threat_model's 204 s and one walk the guides' 150 s.
- **Timeline**: the warm slots arrived in commit 75200652 (2026-12-03 02:35Z). MG-610 (03:38Z, threat_model 27 s)
  probably came before the slots had build trees (inferred, not measured), and MG-641 (16:27Z, 195 s) came after. This answers RP-166's open
  question about the 6-7x jump.

**B. `ledger.validate` launches one git process per query (5 checks).**
`ledger._prefetch_git` runs `cat-file`, `merge-base` and `diff --name-only` once per passed Round 2+ record. That is
503 records but only 39 distinct revisions, so about 580 launches per validate. The 503 diffs make up most of
them; the run cited below logged 475 of them.

- validate also re-hashes every cited log: configure.log, for example, was opened 650 times in one run.
- ledger_extend_round5_negative: 7,872 processes and 62,404 opens. `validate` takes 137 s cumulative, of which
  `_git_run` is 118 s.
- round2_audit: 9,371 processes from 16 child validate runs.
- round5_migration_negative: the trace logged 475 `git diff --name-only` launches.

**C. architecture strips the same file 6.5 times.** `strip_code` ran 8,134 times on 1,248 unique files. That is
116.4 s of the 153.4 s trace (76%), with 128.6 million `str.startswith` calls. Each include and construct rule
re-reads and re-strips every file under its paths. The quadratic `"".join(res)` at every `"` adds to the cost.

**D. quality_gate reads 185 MB twice and searches line by line.**
`scan_wording` and `scan_secrets` each call `tracked_files` and `read_text` on all 15,997 files: 31,988 opens and
13.4 million `Pattern.search` calls (14.3 s of the 36.2 s trace). quality_gate_negative repeats this full
recomputation in 12 `quality_gate.py check` subprocesses (211.8 s of a 211.9 s trace). The fresh report is the
same in every case, because the cases only tamper with the report file.

**E. baseline_negative copies 5,836 files (120 MB) 13 times.** That is 75,868 `CopyFile2` calls (134.0 s) and
75,870 unlinks (37.5 s), 78% of the trace. baseline_check reads only the ledger, the digest and 173 cited files
(about 1 MB).

**F. Fixture repositories.** The final_reconcile suites copy a git template of about 600 spec folders per case
(final_reconcile_round3 `setUp`: 86.6 s, 65,293 listings), commit with git, and start `final_reconcile.py`
(verify/write) as a new interpreter per assertion: 56 starts in final_reconcile_negative. CPU is low compared
with wall time (29-31 CPU s against 128-180 s wall for round4/5), so file-system work dominates.

**G. ux.capability_map_negative** copies src/gui (277 files) in every one of its 20 cases. Opening the fresh copies
cost 125.2 s of a 205.7 s trace, 43 ms per open. That points to real-time scanning of new temp files. In 17 of
the 20 cases only the two docs change.

## 4. governance.owner_scripts in CI

12 failed windows-ci logs were read (`ci/*.log`). The 4 oldest (2026-12-02) do not mention the check. It failed
in 6 runs and passed in the 2 newest. The 6 failures took 8.3-11.2 s, far below the 600 s TIMEOUT, so a timeout
is ruled out.

- **47120137735** (head 003c40b3): "The term 'Get-FileHash' is not recognized", from `hyperv-clean-vm.ps1:287`
  (`Get-OwnerSha256`).
- **47014296250** (head d68f42ae): CommandNotFoundException for `ConvertTo-SecureString`.
- **47024623669** (head 47b09270): the same Get-FileHash failure.

**Cause: the environment, specifically Windows PowerShell 5.1 started from PowerShell 7.** The CI test step runs
under pwsh. `powershell.exe` inherited the PowerShell 7 PSModulePath, so module autoloading found the Core-only
Utility and Security modules, and the 5.1 cmdlets were missing.

Fix commit 47579a21 (2026-12-03 13:12Z) drops PSModulePath for Windows PowerShell children and hashes with .NET.
The failing heads above do not contain it. Runs 47209348567 and 47223470819 have heads that contain 47579a21, and
there governance.owner_scripts **passed** (9.81 s; those runs failed for other tests). Locally the check passes in
11.7 s. Nothing further is needed. Optionally, add a self-test that starts the check under pwsh.

## 5. Fixes and acceptance tests

Every acceptance test requires the same verdict as now on the current tree, and every negative test must still
detect all of its seeded defects. The ceilings below are lead-gate times: the projected time plus 50%.

- **A. Pruned walk or `git ls-files`.**
  - Change: one helper, either `os.walk` with `dirnames[:] = [d for d in dirnames if d not in {"build", ".claude", "out", ".git"}]`
    or `git ls-files '*CMakeLists.txt' 'tests/*.cmake'`. Use it in `threat_check.registered_tests` (it also merges
    the two walks), `arch_check.link_edges` and `guide_facts_check.Repo.tests`.
  - In `repo_hygiene_test.cmake`, glob only `src/`, `include/`, `scripts/`, `cmake/` and the top-level `tests/`
    files, and do the secret scan with a single `git grep -n -I -E "sk-ant-..."`.
  - Acceptance: the same registered-test set as before; in the shared checkout with 8 slots, threat_model
    25 s or less, each guide 10 s or less, guide_facts_negative 15 s or less, repo_hygiene 25 s or less;
    `policy.secret_scan_negative` still passes.
- **B. Batch ledger git queries.**
  - Change: one `git cat-file --batch-check` for all revisions, one `git rev-list HEAD` set for the ancestry test,
    and one `git diff --name-only <rev> HEAD` per distinct revision filtered in Python. That makes about 41
    launches instead of about 580. Optionally cache them in `$TMP/mg-ledger-git-<HEAD>.json`, since the results
    are fixed for a given (rev, HEAD) pair.
  - Cache `log_sha256` checks by (path, size, mtime) within one process.
  - Acceptance: validate output identical on the real ledger and the round2_audit fixtures; one validate makes 50
    or fewer git launches; ledger_extend(_round5)_negative 45 s or less, round4_migration_negative 30 s or less,
    round2_audit 25 s or less, round5_migration_negative 25 s or less.
- **C. architecture.** Change: memoise the stripped lines per file in `arch_check.main`, so each file is read and
  stripped once, and replace the per-character loop with a regex tokenizer. Acceptance: the same problem list on
  the current tree and on the arch negative fixtures; at most 1,248 `strip_code` calls; 30 s or less.
- **D. quality_gate.**
  - Change: read each tracked file once for both scans. Search the whole text with one alternation and locate
    lines only on a hit. Cache the per-file results by blob sha from `git ls-files -s`.
  - In test_quality_gate.py, compute the fresh report once in setUpClass and pass it with a test-only `--fresh`
    file. An alternative is the blob cache.
  - Acceptance: an identical report JSON; governance.quality_gate 25 s or less; quality_gate_negative 25 s or less
    with all 13 cases.
- **E. baseline_negative.** Change: copy only ledger.json, `baseline/round1-records.json` and the 173 cited files
  (`baseline_check.evidence_items`) per case. Acceptance: all 12 cases still pass; 40 s or less.
- **F. final_reconcile suites.**
  - Change: build the MG-582..643 ledger layout once in setUpClass. Reset per case with `git checkout -f && git clean -fdq`
    instead of copytree. Call `final_reconcile.main()` in process for verify/write.
  - Acceptance: same assertions; final_reconcile_round3 70 s or less, round5 55 s or less, round4 45 s or less,
    final_reconcile_negative 40 s or less.
- **G. capability_map.** Change: copy src/gui once per class and copy only the two docs per case (the 3 gui-mutation
  cases copy the one file they edit). Acceptance: all 20 defects detected; 15 s or less.

## 6. Total expected saving

**About 1,770 s of serial test time**. That is 82% of the 2,154 s these 20 checks took in MG-638 and 48% of the
suite's 3,683 s serial sum.

- **Lead gate**: the RP-166 lower bound for test-release falls from 736 s to about 625 s
  (540 RUN_SERIAL + (1,913 - 540)/16). The longest parallel test drops from 204 s to about 50 s. Expect test-release
  to go from 884 s to about 700 s: about 3 min per gate, or about 20 min per day at 7 gates.
- **CI** (`-j 4`): about 7 min per Test Release.
- **Priority**: A alone gives about 1,075 s and touches one helper plus a cmake file. B (about 285 s) is next and
  also speeds up `ledger.py validate` for the lead.

## 7. Limitations

- The worktree times were measured under heavy contention. The projections scale the profile shares to the
  MG-638 times, and they are estimates.
- The worktree has no nested `.claude/worktrees`, so the size of cause A in the gate rests on the shared-checkout
  probe, not on a run of the checks there.
- `mg_core_tests` is not built in the worktree, so the one quality_gate_negative case that needs `MG_BUILD_DIR`
  (test_recorded_run_missing_registered_test) was skipped: 12 of 13 cases ran.
- The audit hook sees only its own process. Grandchild launches are counted only by the job object.
## 8. Status on main

- 2026-12-04 (UTC), change A (with E's copy scope) landed at 9d81e182 (`scripts/repo_files.py`, file listing from
  `git ls-files`). In-suite times as engineering reported them, against the section 5 ceilings:

| check | MG-638 s | after 9d81e182 s | ceiling s | met |
|---|---|---|---|---|
| governance.threat_model | 204.1 | 6 | 25 | yes |
| docs.guide_* (4 checks) | 150 | 4-7 each | 10 (facts_negative 15) | yes |
| policy.repo_hygiene | 181.8 | 13 | 25 | yes |
| governance.baseline_negative | 139.9 | 18 | 40 | yes |
| governance.architecture | 165.0 | 11 | none for A alone (C pending) | - |

- The longest tests are now the ledger_extend*_negative, round2_audit and final_reconcile/migration negatives
  (ledger CPU and subprocess launches). That is what changes B, D and F target (chore/python-check-speedups, in
  progress).
- Gate-level check pending: re-time test-release from the first gate log on a commit that has 9d81e182, against
  section 6's projection (884 s to about 700 s once A-F have all landed).
