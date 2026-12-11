# b52: MG-1031 final secret sweep script (T6 condition S1)

This is the read-only script that the MG-1031 sweep needs. Brief: rulings 2026-12-10 §19. Pass rule: §37 and its two
path-filter updates. Steps: b21 §4. Tracker: b13 S1 and §5 item 7, b22 PB-23. Snapshot b49 item 11 found no script on
research/paper. The script was written 2026-12-10 and tested only on planted fixtures. It has not been run against
MidiGenesis-out, MidiGenesis-tmp or any repository. Per §19 it runs after Sat 2026-12-12 23:59 EST, after T5 and after
the lead's final backup push. Research runs nothing in the quiet window.

## Files

- `sweep.py`: the sweep. Python standard library only; run it with `python -I -B`.
- `test_sweep.sh`: a POSIX sh test. It builds `fixtures/` (a `git init` repository and a plain folder), runs 11 cases,
  then deletes `fixtures/`. Set `KEEP=1` to keep the folder. The fake key values are put together at run time, so no
  file in this folder matches a sweep pattern (a self-scan, `sweep.py dir b52`, gives 0 matches).

sha256 at writing: sweep.py b323e43cf2efa242177cc9dfa27ef146c314fbc4cc0e33c6dfcc5f01a39d4831;
test_sweep.sh 13320a8f1e1c645cec925be484ccd366282f8f911811cbd0e715bcca06be4ea5.

## What it does

1. **Listing.** In `git` mode it runs `git ls-files -z --full-name` with the positive pathspec only (tracked; untracked
   with `--others --exclude-standard`; ignored and excluded with `--others --ignored --exclude-standard`). It uses
   `GIT_OPTIONAL_LOCKS=0`, so git does not write the index. In `dir` mode it walks the folder and removes any
   holdout-named folder before descending into it.
2. **Name filter after listing** (§37 update 2: pathspec excludes are not trusted). Any path with `holdout` in it, in
   any case, is dropped. Such paths are counted as "holdout-named excluded", never printed and never opened. Zip
   members are filtered the same way.
3. **Guard.** The script counts holdout names in the kept list. If the count is not 0, it refuses before scanning
   anything.
4. **Independent count.** A second, separately parsed listing filtered by name. For `git` this is a plain `git
   ls-files` call with line output and quoted paths. For `dir` it is a separate `os.scandir` walk. `--expect N` adds an
   external count, given once per list, which the operator takes from the shell (see below).
5. **Scan.** Each kept file is opened read-only and the whole file is read. A `.zip` is scanned by member only, so the
   bytes of an excluded member are never matched. These are the §19 patterns:
   - `sk-ant-` followed by 20 or more key characters;
   - an `x-api-key` header with a value;
   - an `Authorization` header `Bearer` with a value;
   - `ANTHROPIC_API_KEY` assigned a non-empty value;
   - a JSON `"api_key"` with a non-empty string;
   - with `--key-sha256 HEX`, any 16 to 128 character token whose sha256 equals HEX. Use this for the OpenAlex key.
     Pass the hash, never the key.
6. **Report.** For each list it prints: listed, holdout-named excluded, guard, independent count, scanned, zip members
   scanned or excluded, then one line per path with a match count. It prints paths and counts only, never a matched
   value. In git mode it also prints HEAD and the number of tracked changes. With `--require-clean`, a dirty tracked tree
   is refused.

Exit codes:

| Code | Meaning |
|---|---|
| 0 | PASS: every list was scanned with a count above 0, all counts are equal, the guard is 0, and there are 0 matches outside placeholders |
| 1 | Usage error or git error (git's stderr is not shown, because it may name paths) |
| 2 | Refused: a 0 count, a count mismatch (scanned, listed, independent or `--expect`), a guard above 0, or `--require-clean` on a dirty tree. The sweep counts as not run: fix the cause and run again |
| 3 | FAIL: a match outside the placeholders. Send the printed paths to the lead, who removes them from history; the owner rotates the key |

Placeholders are listed with `--placeholder RELPATH=COUNT`, where RELPATH is relative to the repository top or the
folder. A path counts as a placeholder only if its match count equals COUNT exactly. Any other count is a MATCH, so a
stale placeholder list cannot hide a new key.

## Usage for the S1 run (b21 §4 steps; times in EST)

Run each command from a folder outside the targets, and redirect output to a file outside the targets, because the
script never writes to a target and neither should the operator.

```sh
S="python -I -B <research-paper>/docs/lab/research-review-audit/agents-1210b/b52/sweep.py"
# independent shell counts (filter by name after git, as in rulings §37 update 2)
git -C C:/GIT/MidiGenesis-out ls-files | grep -iv holdout | wc -l
git -C C:/GIT/MidiGenesis-out ls-files --others --exclude-standard | grep -iv holdout | wc -l
git -C C:/GIT/MidiGenesis-out ls-files --others --ignored --exclude-standard | grep -iv holdout | wc -l
# steps 2 and 5: out repo, three lists (O = the HEAD it prints; check it equals origin/main first)
$S git C:/GIT/MidiGenesis-out --lists tracked,untracked,ignored --require-clean \
   --expect N1 --expect N2 --expect N3 --key-sha256 <openalex-sha256> [--placeholder path=count ...]
# step 3: research/paper docs/lab (P = the HEAD it prints)
git -C <research-paper> ls-files -- docs/lab/ | grep -iv holdout | wc -l
$S git <research-paper> --pathspec docs/lab/ --require-clean --expect N4 --key-sha256 <openalex-sha256>
# step 4: MidiGenesis-tmp
find C:/GIT/MidiGenesis-tmp -iname '*holdout*' -prune -o -type f -print | wc -l
$S dir C:/GIT/MidiGenesis-tmp --expect N5 --key-sha256 <openalex-sha256>
```

Notes:

- Every list must have a non-zero count (b21 pass rule). If the out repo really has no untracked files, leave
  `untracked` out of `--lists` and record why. Do not accept a 0.
- The tracked list is scanned from the working tree. `--require-clean` makes that equal to HEAD. Check HEAD against
  `origin/main` before the run.
- Files are read whole. The E32-r2 bundle (about 358 MB) is opened as a zip and read one member at a time.
- The sweep record (b21 §4, "Output record") takes from the output: O, P, the MidiGenesis-tmp time, the four or five
  scanned counts, their independent and `--expect` counts, the guard counts, the placeholder lines, the match count, the
  sha256 of `sweep.py`, and PASS or FAIL.
- Holdout-named paths appear in the output only as a count.

## Test result (2026-12-10, Git 2.55.0.windows.3, Python 3.12.10)

`sh test_sweep.sh` gave passed 11, failed 0. Every case also checks that the output contains neither the fake value nor
any planted holdout name.

| Case | Expect | Result |
|---|---|---|
| T1 whole fixture repo, placeholders listed, `--expect` = shell count 5 | 0 | 0. Planted holdout-named file: excluded 1, guard 0. Zip: 1 member scanned, 1 holdout-named member excluded |
| T2 same, no placeholders | 3 | 3, `MATCH` lines with paths only |
| T3 pathspec matching nothing | 2 | 2 (0 files scanned) |
| T4 `--expect 99` | 2 | 2 (count mismatch) |
| T5 test hook `--test-skip-name-filter` puts the excluded name back | 2 | 2 (guard 1, nothing scanned) |
| T6 untracked + ignored lists, ignored file as placeholder | 0 | 0 |
| T7 tracked file missing on disk | 2 | 2 (scanned 4, listed 5) |
| T8 `--require-clean` on a dirty tree | 2 | 2 |
| T9 `dir` mode, holdout-named folder pruned, `--expect` from `find -prune` | 0 | 0 (excluded 1) |
| T10 `--key-sha256` on a clean subset | 0 | 0 |
| T11 `--key-sha256` with the key in a file | 3 | 3 |

`--test-skip-name-filter` exists only for T5. Never use it on a real target.
