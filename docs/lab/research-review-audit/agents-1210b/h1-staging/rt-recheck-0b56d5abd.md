# RT re-check of engineering commit 0b56d5abd (run/study400-prep), 2026-12-11

Writer: RT (non-writer of the scripts, the runbook and its notes). Static reading only: `git show`, `git diff`,
`git cat-file`, `git rev-parse` and `git grep` on fetched commits. No build, no binary run, no script run, no paid call.
No path containing a holdout folder was opened, listed or searched. Rulings, steer13, cells, lane logs and run outputs
were not read.

Subject: `0b56d5abd` (merge of `9d531ae33`, which adds `mg_evidence sha256` and `lane-files`; scripts changed in
`f653b1103`). Base for the diffs: `a858e8716` (an ancestor of `0b56d5abd`). Changed paths (`git diff --name-only
a858e8716 0b56d5abd`): the five study400 `.py` files, `tools/evidence/hash_commands.cpp` (new),
`tools/evidence/commands.cpp`, `tools/evidence/CMakeLists.txt`, `tests/evidence/CMakeLists.txt`,
`tests/evidence/hash/hash.cmake` (new) and two deviation logs. `rc1_lanes.json` is unchanged since `a858e8716`.

Reference texts on research/paper HEAD: `h1-runbook-v3.md`, notes 001 and 002, `rt-command-pack.md`,
`rt-step-4f-wall_ms.md`, `wall_ms-trace.md`, `rt-grammar-check.md`.

## Summary

| # | Check | Verdict |
|---|---|---|
| 1 | Blob hashes match the reported prefixes | PASS |
| 2 | Fields read by each script; no new field | PASS |
| 3 | 4f latency allow-list (four builds, "absent" otherwise) | PASS |
| 4 | `lane-files` holdout skip, planted fixture, `sha256` raw blob bytes | PASS (two minor notes) |
| 5 | `models_page.py` runs only at the explicit model-id step | PASS |
| 6 | Runbook v3 + notes match the scripts' command lines, names and outputs | FAIL until notes N-1..N-8 below are issued |

## 1. Blob hashes: PASS

The runbook defines every script hash as the lowercase sha256 of the git blob bytes (`h1-runbook-v3.md:46-48`,
rulings §142 B2), not the git sha1 blob id. Recomputed with `git cat-file blob 0b56d5abd:<path> | sha256sum`:

| Path (scripts/experiments/study400/) | git blob id (sha1) | sha256 of blob bytes (prefix) | Reported | CR bytes |
|---|---|---|---|---|
| roots_record.py | debaa135663a368823084ac82a066071fdab5c69 | 1e85a939fd07f9e1 | 1e85a939 | 0 |
| manifest.py | 7ca400447dc3172c08ea001c3c5d3d59dc1e8281 | e0cae80e4877c804 | e0cae80e | 0 |
| extract_profile.py | 5c4711c2cbcd48e9e6a112cbe84e69fc233e1bb0 | dc675edeeb14f91a | dc675ede | 0 |
| fixture_test.py | 795032e04f8e27d302f6876aae60971aebaaaf9a | a273ea6ba59f3975 | a273ea6b | 0 |
| models_page.py | ce052e3a729e83e8a99dffaa80cea0c363620595 | a1e5fcec32281137 | a1e5fcec | 0 |
| rc1_lanes.json | f4407d030d5945df6c08ab859b09f767aa705935 | f70bc88d90aefe20 | f70bc88d | 0 |

All six reported prefixes are sha256-of-blob values and all match. The sha1 blob ids do not start with the reported
prefixes, as expected. `.gitattributes` at `0b56d5abd` lines 187-189 keep `scripts/experiments/study400/** text eol=lf`
and the `h1-record/**` line. The full 64-hex values go in EL's script record (3a item 1); RT recomputes them in 4e.

## 2. Fields read: PASS (no new field)

The diffs `a858e8716..0b56d5abd` for all five scripts change only where hashes and the file listing come from
(`hashlib` and `git ls-tree`/`git log` replaced by `mg_evidence`). No record field is added.

- **extract_profile.py** reads, from request-record lines: `utc` (:123, time cut), `event` and `model` (:184,
  selection), `effort` (:186, value), `id` (:188-189, selection), `output_tokens` (:190-191, value),
  `failed_before_sending` and `failure_kind` (:195-196, latency exclusion and the timeout/cancel count), `wall_ms`
  (:198-199, value as `latency_ms`, result rows only). This is exactly the 4d list (`h1-runbook-v3.md` step 4d item 1).
  `event`, `id`, `model`, `utc`, `failed_before_sending` and `failure_kind` are not published (:201-243). It also reads
  the roots record's class/citation lines for the build of each run folder (:106-116); that is a record line, not a
  request field, and is unchanged.
- **manifest.py** reads no record content: paths, `sha256` and `first_add` from `lane-files --json` (:86-93,
  :118-128), and the roots record's class lines (:75-83).
- **roots_record.py** reads: `utc` only, and only for runs under an outside entry that has `only_if_records_before`
  (:167-183, called at :232-234); the binary sha256 from `operator-binary.log` (`binary_sha256=` and `--out`, :99-111)
  or the lane's `binary_record` line (:115-122); the key from key snapshot files (`active ... key-N`, :157-164). These
  are the step 3 allowed reads ("paths, commit times, the run-record binary and key fields, the `utc` field of
  outside-entry request lines, and bytes for hashing", step 3 Stop line). Unchanged from `a858e8716`.
- **models_page.py** reads no record. **fixture_test.py** reads only its own planted fixture.

## 3. 4f allow-list: PASS

- `extract_profile.py:60` `LATENCY_BUILDS = ("3190b5597", "65bcd68d7", "0a05f7f21", "8555d5e46")`: exactly the four
  MAPPABLE builds of note 001 and `rt-step-4f-wall_ms.md`.
- `:192-194`: a result row of any other build (including "not recorded", :165) adds no latency and is counted per build
  in `result_rows_absent_by_build` (:221); `output_tokens` is still taken (:190-191, before the build test). When no row
  is mapped, `latency_ms` is "absent" (:231). This is the §146 reading of note 002 item 2 (absent, counted by build, not
  a stop).
- Build per run folder comes from the roots record (`roots_record.py:249-256`): the frozen binary gives
  `frozen_build_commit` 3190b5597; otherwise the lane's `binary_record.build_commit`. In `rc1_lanes.json` these are
  only 3190b5597, 65bcd68d7, 0a05f7f21 and 8555d5e46 (lines 13, 26, 40, 55, 69, 92, 115). No other build can enter the
  allow-list.
- Unchanged by this commit (the extract diff touches hashing only).

## 4. mg_evidence `lane-files` and `sha256` (C++ in 9d531ae33): PASS, two minor notes

Holdout skip before listing (`tools/evidence/hash_commands.cpp` at `0b56d5abd`):
- `:49` the only list of names: `holdout`, `r6-holdout`, `MidiGenesis-holdout-backup`.
- `:186-190` each becomes a pathspec exclude `:(exclude,glob)**/<name>/**`; `:267-276` they are passed to
  `git diff-tree -r -z <empty tree> <PIN> -- <includes> <excludes>`, so git leaves the folders out of the walk and no
  path under them reaches the program. `:197` the same excludes go to the first-add `git log`. `:302-304` a second guard
  throws if any listed path still has a holdout component.
- `:245-250` a `--root` naming a holdout folder is refused (exit 7); `:149` and `:162` `sha256` refuses a blob or file
  path with a holdout component (exit 7). `--sha256` hashes only the blob ids of the listed files (`:317-320`).
- The scripts now take every listing from it: `roots_record.py:96, 201, 204`, `manifest.py:86-93`. No holdout name is
  left in the Python (the old name tests at `a858e8716` roots_record.py:91, :213 are gone).

Planted fixture: CTest `evidence.r7_sha256_lane_files` (`tests/evidence/CMakeLists.txt:138-142`, script
`tests/evidence/hash/hash.cmake`). It plants `midi/M0/r6-holdout/sealed/wire.jsonl`, `midi/M0/holdout/wire.jsonl` and
top-level `r6-holdout/wire.jsonl` (:97-99) beside a near-name control `midi/M0/r6-holdoutx/` (:100), then checks, for
four listings (by name, whole tree, JSON with overlapping roots, plain), that neither `holdout/`, the planted content
nor the planted blobs' sha256 appear, while the control is listed (:136-143); a holdout root and a holdout blob are
refused with exit 7 and print nothing (:158-161). The fixture shows 0 holdout paths, 0 holdout contents and 0 holdout
hashes in every output. It observes outputs, not git's internal reads; with the pathspec exclude, nothing under those
folders is passed to the program. RT did not run this test (no builds); its pass on a built `0b56d5abd` is EL's to
record in 3a item 5.

Raw blob bytes for `sha256`:
- `hash_commands.cpp:96-120, 104`: blobs come from `git cat-file --batch` (no `--filters`, no `--textconv`, so no eol
  or attribute conversion); `:153` and `:320` hash those bytes.
- The pipe is read in binary mode: `src/platform/platform_windows.cpp:205` `_wpopen(..., L"rb")`;
  `--stdin` sets `_O_BINARY` (`hash_commands.cpp:78`); file mode hashes the raw file (`tools/evidence/files.cpp:82-86`
  `fileSha256`, not the `Lf` variant at :88).
- `hash.cmake:61-72`: a file committed under `core.autocrlf=true` and checked out with CRLF gives `--git-blob` equal to
  `cmake -E sha256sum` of the LF bytes, and different from the CRLF working copy. That oracle is independent of
  `mg_evidence`.

Minor notes (no FAIL):
- m-1. The pathspec match is case-sensitive. A folder spelled with other capitals (for example `Holdout/`) is not
  excluded; the second guard (`:302-304`, via `refusals.cpp:66-69`) catches other-case `r6-holdout` and
  `midigenesis-holdout-backup` only (it then stops with an internal error and prints nothing). The old Python had the
  same case rule. The fixture plants no `MidiGenesis-holdout-backup` folder and no other-case name.
- m-2. `fixture_test.py:39-44` now takes its expected hashes from `mg_evidence sha256 --stdin`, the same tool the
  scripts use, so it no longer checks hashing independently. The independent check is `hash.cmake` (above) plus RT's
  own `git cat-file blob | sha256sum` in 4b/4e, which stays the PASS basis (rt-command-pack 0.6).

## 5. models_page.py runs only at the explicit step: PASS

The step is runbook v3 step 5 (design §23 L6, b183-G6). `models_page.py:74-75` calls `main()` only under
`if __name__ == "__main__"`; module level only defines constants and functions. `git grep -n models_page 0b56d5abd`
outside docs finds only its own usage line (:13); `fixture_test.py` and the other scripts neither import nor start it.
`:46` checks `MG_EVIDENCE` before the one GET (:48-52), so a missing tool exits 2 with nothing sent.

## 6. Runbook v3 and notes against the scripts: FAIL until these notes are issued

The scripts' arguments, output files and output wording otherwise match runbook v3 step 3, 4 and 5 and notes 001-002.
Needed runbook notes (RT does not edit the runbook):

- **N-1 (blocking): `MG_EVIDENCE` is now required.** Without it the four run scripts exit 2 (`manifest.py:49-56`,
  `extract_profile.py:76-83`, `roots_record.py:84-91`, `models_page.py:28-37`) and `fixture_test.py:270-271` exits 1
  (`sys.exit` with a message). The
  commands in 3b, 3e, step 5 and the extraction after H1 need `MG_EVIDENCE=<mg_evidence>` in front.
- **N-2 (blocking): which mg_evidence binary.** Only a build containing `9d531ae33` has `sha256` and `lane-files`; the
  frozen bin-root and reserve builds do not. The runbook's hard limit "no build" (`h1-runbook-v3.md:74`) and the rule
  that scripts run from a clean worktree at `<SCRIPTS>` must say where this binary comes from (engineering build of
  `<SCRIPTS>` or later, never a gate worktree or an active slot), and 3a must record its path, its sha256, its source
  commit and its build record. The H1 record should state that the script hashes depend on that binary.
- **N-3: exit codes.** Usage errors, including "differs from its committed blob" and "needs a UTC offset", now exit 2
  (`fail()` at `manifest.py:39-42`); the 3e parenthetical about exit 1 ("until the pending exit-code fix") is stale.
  A refusal or error from `mg_evidence` (exit 2, 3 or 7) surfaces as an uncaught `CalledProcessError` traceback,
  Python exit 1 (`subprocess.run(..., check=True)` at `manifest.py:56`, `roots_record.py:91`,
  `extract_profile.py:83`). Treat any traceback as a stop, not as INVALID.
- **N-4: self-check gap.** Step 3 says each script refuses to run when its file differs from its blob. `manifest.py`
  (:64-72) and `extract_profile.py` (:91-99) do; `roots_record.py` and `models_page.py` do not (also absent at
  `a858e8716`, so not new). The runbook needs a note that EL's clean-worktree check (`git status --porcelain` empty)
  is the guard for those two, or engineering adds the check.
- **N-5: holdout names now live in C++.** 4b's "no hand-picked path or exclusion list other than the holdout name
  skip" must be checked in `tools/evidence/hash_commands.cpp:49, 186-190` at `<SCRIPTS>`, not in `manifest.py`. The
  list now also has `MidiGenesis-holdout-backup`.
- **N-6: rt-command-pack §0.6 placeholders differ from the real interface.** Real forms:
  `mg_evidence sha256 --git-blob <repo> <rev>:<path>...`, `mg_evidence sha256 <file>...`,
  `mg_evidence sha256 --stdin`, `mg_evidence lane-files --repo <repo> --rev <PIN> --root <dir>... [--name <glob>]...
  [--first-add] [--sha256] [--json]` (`--root`, not `--folder`; no `--t-cut`; first-add as Unix seconds or `-`). The
  note 002 sentence "stay placeholders until engineering's final sha arrives" can now name `0b56d5abd` as the
  interface commit; RT's own git commands stay the PASS basis.
- **N-7: items now done at the tip** (the "pending engineering sha" markers can be closed for this commit): 3b item 1,
  line 1 begins `Writer: EL.` (`roots_record.py:275`); 3b item 4, late files are listed by path as
  `flag: COMMITTED AFTER T_cut, listed and not counted: <path> (first added <time>)` (`:225`, accepted by note 002
  item 1); the manifest lists them as `# committed after T_cut, not listed:` (`manifest.py:143`). The pending items of
  4d (3, 4, 5, 6, 7) were not changed by this commit and are already present in the tip (`extract_profile.py:124, 145,
  154-155, 186, 208, 147, 217-220`); RT 4d confirms them at `<SCRIPTS>`.
- **N-8: models page exit 1 after a fetch.** If `mg_evidence sha256` fails after the page is saved
  (`models_page.py:60-63`), the script exits 1 with a traceback, the page file exists and no log line is written. Step
  5 calls exit 1 "request failed, nothing logged as a read". The note should say that any run that saved a
  `models-overview-*.html` file counts as a read for the "one read before the draw" rule.

## Verdict

Checks 1-5 PASS. Check 6 FAIL as a documentation gap only: the runbook commands would exit 2 as written (N-1), and the
mg_evidence binary needs a recorded source (N-2). No script change is required for checks 1-5. Notes N-1..N-8 go to the
research lead for runbook note 003; N-4 may instead go to EL as a script item.
