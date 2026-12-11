# H1 runbook v3, note 003 (2026-12-11, research lead, before H1)

This note closes items N-1 to N-8 of `h1-staging/rt-recheck-0b56d5abd.md` (RT, check 6 FAIL as a documentation gap).
It is written against engineering commit `0b56d5abd` (the five study400 scripts, changed in `f653b1103`) and
`9d531ae33` (the `mg_evidence sha256` and `lane-files` commands, `tools/evidence/hash_commands.cpp`), read only with
`git show`. `9d531ae33` is an ancestor of `0b56d5abd`.

**Precedence.** Notes 001, 002 and 003 supersede `h1-runbook-v3.md` where they differ; this note supersedes note 002's
last paragraph and `rt-command-pack.md` §0.6 and §4 item 5. Where a note and a ruling differ, the ruling governs. This
note changes no threshold, no lock field, no count and no design rule. It only corrects command lines, names, exit-code
readings and the record items that go with them.

**Names used below.** `<SCRIPTS>` is the script commit EL cites (P7). `<EVSRC>` is the commit the mg_evidence binary
was built from. `$EV` is the full path of the copied mg_evidence program that every script run uses (N-2). `$W` is as
in runbook step 3. `$RUN` is `C:/GIT/MidiGenesis/.claude/worktrees/study400-run`. All commands are Git Bash, as runbook
§0 requires.

## Summary

| Item | Closed by | Runbook / pack places amended | Blocking before |
|---|---|---|---|
| N-1 | `MG_EVIDENCE=$EV` in front of every script command | 3a item 5, 3b, 3e, 3f (extraction after H1), 5 | step 3 |
| N-2 | new precondition P11 and script-record item 3a.6 | §0 Hard limits, Preconditions, 3a, 9e (H1 record) | step 3 |
| N-3 | new exit-code table | 3e, 5, §10 row "Exit codes" | step 3 |
| N-4 | clean-worktree guard before each roots and models-page run | step 3 "Where scripts run", §10 "Common to all three" | step 3 |
| N-5 | 4b reads the holdout list in the C++ file | 4b, rt-command-pack 4b | step 4 |
| N-6 | real `mg_evidence` forms; interface commit named | rt-command-pack §0.6 and §4 item 5, note 002 last paragraph | step 4 |
| N-7 | pending markers closed for `0b56d5abd` | 3b items 1 and 4, 3d, §10 rows, 4d items 3-7 | step 4 |
| N-8 | a saved page counts as a read | step 5 | step 5 |

Engineering follow-ups that are not blockers: F-1 (holdout match is case-sensitive, under N-5) and F-2 (self-check in
`roots_record.py` and `models_page.py`, under N-4). The fixture's loss of an independent hash check is handled for RT
under N-6.

## N-1. `MG_EVIDENCE` is required in every script command (blocking)

**What changed at `0b56d5abd`.** Every script reads the environment variable `MG_EVIDENCE`, which names the mg_evidence
program or the folder that holds `mg_evidence.exe`. Without it `manifest.py`, `extract_profile.py`, `roots_record.py`
and `models_page.py` print "set MG_EVIDENCE to the mg_evidence program or its folder" and exit 2; `fixture_test.py`
prints the same message and exits 1. `models_page.py` checks this before it sends anything.

**Corrected command lines** (Git Bash; one line each; `$EV` from N-2):

- 3a item 5 (fixture test, EL):
  `MG_EVIDENCE="$EV" python -I $W/fixture_test.py --root C:/GIT/MidiGenesis-tmp/study400/fixture`
- 3b (roots record):
  `MG_EVIDENCE="$EV" python -I $W/roots_record.py --repo <MidiGenesis-out clone> --rev <PIN> --lanes $W/rc1_lanes.json --t-cut <T_cut> --out <research worktree>/docs/lab/research-review-audit/agents-1210b/h1-record/el-roots-record.txt`
- 3e (manifest, run twice):
  `MG_EVIDENCE="$EV" python -I $W/manifest.py --repo <MidiGenesis-out clone> --rev <PIN> --roots-repo <research worktree> --roots <roots commit>:docs/lab/research-review-audit/agents-1210b/h1-record/el-roots-record.txt --t-cut <T_cut> --out <research worktree>/docs/lab/research-review-audit/agents-1210b/h1-record/manifest-pre-h1.txt`
- 5 (model id read):
  `MG_EVIDENCE="$EV" python -I $W/models_page.py --out-dir C:/MG-private/h1/el`
- 3f, extraction after H1 only (the interface at `0b56d5abd`; it replaces the `--manifest FILE` form of §10):
  `MG_EVIDENCE="$EV" python -I $W/extract_profile.py --repo <MidiGenesis-out clone> --manifest-repo <research worktree> --manifest <manifest commit>:docs/lab/research-review-audit/agents-1210b/h1-record/manifest-pre-h1.txt --t-cut <T_cut> --model <lock-field model id> --out <file>`

The `$EV` used in all five is the same file, the one recorded in 3a item 6 (N-2).

**PASS / FAIL reading.** A run of 3b, 3e or 5 that prints the "set MG_EVIDENCE" message and exits 2 is a usage error:
nothing was read or sent; fix the command and run again; not a stop. A dry run or real run that used a different
mg_evidence file from the one in 3a item 6 is not valid for the record (re-run with the recorded `$EV`).

## N-2. Which mg_evidence binary, and how it is recorded (blocking)

Only a build that contains `9d531ae33` has `sha256` and `lane-files`. The frozen bin-root and the reserve builds do not
and are never used for this step.

**New precondition P11** (PM checks before step 1, logged in `h1-record/pm-h1-log.md`):

1. Engineering builds mg_evidence from `<EVSRC>` before step 1, outside the H1 step. The preferred `<EVSRC>` is
   `<SCRIPTS>` itself. No build happens inside steps 1-9, so the runbook's hard limit "no build" (`h1-runbook-v3.md`
   §0) stands as written: the binary is an input to the step, like `<PIN>`.
2. `<EVSRC>` contains `9d531ae33`: `git merge-base --is-ancestor 9d531ae33 <EVSRC>` exits 0.
3. If `<EVSRC>` is not `<SCRIPTS>`, the hashing and listing sources are the same at both. Each of these prints two
   equal blob ids:
   `for p in tools/evidence/hash_commands.cpp tools/evidence/files.cpp tools/evidence/refusals.cpp src/platform/platform_windows.cpp; do echo "$p $(git rev-parse <EVSRC>:$p) $(git rev-parse <SCRIPTS>:$p)"; done`
4. The program is copied out of the build folder before use, to a folder that is not a gate worktree, not an active
   slot build and not the frozen bin-root or a reserve-build folder (standing rule: never run a binary from a gate
   worktree or an active slot). Suggested: `C:/GIT/MidiGenesis-tmp/study400/mg_evidence/mg_evidence.exe`. That full path
   is `$EV`. EL then sets the copy read-only.
5. `sha256sum "$EV"` (raw file bytes; a file outside git, runbook §0 Hashing) is taken once by EL and once by the PM;
   the two values are equal.

**New script-record item 3a.6** (`h1-record/el-script-record.md`): a line
`mg_evidence: path <$EV>; sha256 <64 hex>; source commit <EVSRC full sha>; contains 9d531ae33: yes; build record <who built it, preset, EST time, build folder it was copied from>`,
plus, when `<EVSRC>` is not `<SCRIPTS>`, the four equal blob-id pairs of P11 item 3.

**H1 record (step 9e) addition**, one sentence: "The script hashes, the manifest rows and the roots-record listing were
computed by mg_evidence <sha256 of $EV>, built from <EVSRC>; the four study400 scripts depend on that program for every
hash and listing. RT's PASS values were computed independently with git and sha256sum."

**PASS / FAIL reading.** P11 PASS iff items 2-5 hold (item 3 only when `<EVSRC>` differs). Any failure is a stop before
step 1, back to engineering for a new build; nothing runs with an unrecorded or unchecked binary.

## N-3. Exit codes (replaces the 3e parenthetical, step 5's list and §10 row "Exit codes")

The 3e text "until the pending exit-code fix, a 'differs from its committed blob' or 'needs a UTC offset' message with
exit 1 is a usage error" is stale and is withdrawn. At `0b56d5abd` these are the readings:

| What EL sees | Scripts | Reading |
|---|---|---|
| exit 0 | all | pass (manifest written, record written and valid, page saved and logged, profile written) |
| exit 1, no traceback, an INVALID line or "the manifest is marked INVALID" or "does not match" | roots, manifest, extract | stop, back to EL (as runbook 3e "1 INVALID") |
| exit 1, no traceback, "read failed: ..." | models_page | the GET failed; no page was saved; nothing counts as a read; run again later |
| exit 1, no traceback, a message from `fixture_test.py` | fixture_test | a fixture check failed (or `MG_EVIDENCE` unset): 3a item 5 is not PASS |
| exit 2, a printed message (usage, `--t-cut` form or mismatch, "differs from its committed blob", "set MG_EVIDENCE") | roots, manifest, extract, models_page | usage error: fix the command or restore the clean worktree (N-4) and run again; not a stop; nothing was written as a record |
| **any Python traceback**, whatever the exit code (normally 1; it includes `subprocess.CalledProcessError` from git or mg_evidence) | all | **stop**, back to EL. A traceback is never read as INVALID and never as a usage error. EL records the failed command and the return code shown in the traceback (mg_evidence: 2 usage, 3 io, 7 refused) |

A traceback that shows mg_evidence return code 7 (holdout refused) is a stop that the PM reports to the owner, because
a root or path reached the holdout guard. For `models_page.py`, a traceback after the page file was saved is read under
N-8.

**PASS / FAIL reading.** Runbook 3e "Pass ... exit 0" and "both manifest runs byte-equal" are unchanged. The §10 row
"Exit codes, all three" is closed as matching at `0b56d5abd` (2 for usage and self-check).

## N-4. Self-check gap in `roots_record.py` and `models_page.py`

Runbook step 3 says "Each script refuses to run when its file differs from its blob at that worktree's HEAD". At
`0b56d5abd` this holds for `manifest.py` and `extract_profile.py` only. `roots_record.py` and `models_page.py` have no
self-check (none at `a858e8716` either).

**Corrected runbook text** (step 3 "Where scripts run" and §10 "Common to all three"): "`manifest.py` and
`extract_profile.py` refuse to run (exit 2) when their file differs from its blob at that worktree's HEAD. For
`roots_record.py` and `models_page.py` the guard is EL's clean-worktree check, run immediately before each run of those
two scripts and logged in the script record with its EST time."

**Guard commands** (Git Bash, immediately before 3b and before step 5; each run):

- `git -C "$RUN" status --porcelain` prints nothing;
- `git -C "$RUN" rev-parse HEAD` prints `<SCRIPTS>`;
- `git -C "$RUN" cat-file blob HEAD:scripts/experiments/study400/roots_record.py | cmp - "$W/roots_record.py" && echo SAME`
  prints `SAME` (and the same for `models_page.py` before step 5).

**PASS / FAIL reading.** If any guard line differs, the script is not run; EL restores the worktree (`git -C "$RUN"
checkout -- .` or a new detached worktree at `<SCRIPTS>`) and repeats the guard. A roots or models-page output made
without a logged guard is not used; the step is re-run. 4e (RT, eol and blob equality of every working file) stays as
written and also covers these two files.

**Engineering follow-up F-2 (not a blocker):** add the same `committed_self_hash` refusal to `roots_record.py` and
`models_page.py`. If it lands, it is a new `<SCRIPTS>` and steps 3-4 run again; the guard above stays in any case.

## N-5. Holdout names now live in C++ (4b)

4b's condition "the script holds no hand-picked path or exclusion list other than the holdout name skip" is now checked
in the C++ file at `<SCRIPTS>`, because the Python no longer holds any holdout name.

**Corrected 4b commands** (rt-command-pack 4b, replacing the last command of its block; Git Bash, content search of a
committed file, no holdout path is listed or opened):

```
git cat-file blob "$SCRIPTS:$S/manifest.py" | grep -n -F -e holdout -e MidiGenesis-out -e '"midi' -e '"rc1' -e '"evidence' -e '"reserve' -e '"x38'
git show "$SCRIPTS:tools/evidence/hash_commands.cpp" | grep -n -F -e kHoldoutFolders -e '"holdout"'
```

Expected at `0b56d5abd`: the first command prints only docstring lines (rule 5 and the `lane-files` description), no
name list and no exclude. The second shows one list (line 49) holding exactly `holdout`, `r6-holdout` and
`MidiGenesis-holdout-backup`, and its uses: the pathspec excludes (:186-190), the first-add `git log` excludes (:197),
the refusal of a holdout `--root` (:245-250) and the second guard (:302-304).

**PASS / FAIL reading.** 4b PASS on this item iff the only exclusion list anywhere in the manifest path is that
three-name list in `hash_commands.cpp`, and `manifest.py` holds no folder list. RT records it as the standing safety rule
(minor 5). The record line of 4b becomes: `... ; holdout name skip only, list in tools/evidence/hash_commands.cpp:49 at
<SCRIPTS> (holdout, r6-holdout, MidiGenesis-holdout-backup; standing safety rule)`.

**Engineering follow-up F-1 (not a blocker):** the pathspec match is case-sensitive, so a folder spelled with other
capitals (for example `Holdout/`) would not be excluded by the first guard; the second guard catches other-case
`r6-holdout` and `midigenesis-holdout-backup` only. This is not a blocker because the holdout folder name is fixed and
lowercase (`out/r6-holdout`), and the old Python had the same case rule. Engineering may add case-insensitive matching
and a planted other-case folder to `evidence.r7_sha256_lane_files`; that is a later change, not an H1 precondition.

## N-6. Real `mg_evidence` interface (replaces rt-command-pack §0.6 placeholders)

The interface commit is `0b56d5abd` (commands added in `9d531ae33`). Real forms, from the header comment and usage
strings of `tools/evidence/hash_commands.cpp`:

```
mg_evidence sha256 <file>...                          # one lowercase sha256 line per file, raw file bytes
mg_evidence sha256 --stdin                            # one line: sha256 of the bytes read from stdin
mg_evidence sha256 --git-blob <repo> <rev>:<path>...  # one line per blob: sha256 of the raw blob bytes (no eol change)
mg_evidence lane-files --repo <repo> --rev <PIN> --root <dir>... [--name <glob>]... [--first-add] [--sha256] [--json]
```

Differences from the placeholders: `--root`, not `--folder`; no `--t-cut` (the T_cut filter stays in the scripts);
first-add is the committer time in Unix seconds, or `-` (text) / null (JSON) when there is none; text lines are
`[<sha256>  ][<first-add seconds or ->  ]<path>`. Exit codes: 0 done, 2 usage, 3 io, 7 refused (holdout path or root).

Note 002's last paragraph ("stay placeholders until engineering's final sha arrives") is closed: the final interface is
at `0b56d5abd`. rt-command-pack §4 item 5 is closed the same way.

**RT's PASS basis is unchanged:** RT's own git commands and `sha256sum` (rt-command-pack 4a, 4b, 4e, 7, 9d). RT may run
`"$EV" sha256 --git-blob ...` or `"$EV" lane-files ...` as a second value and records "equal" or "differs" beside its
own; a difference is a FAIL of that check.

**Independent cross-check for the fixture (RT recheck m-2).** `fixture_test.py` now takes its expected hashes from
`mg_evidence sha256 --stdin`, the same program the scripts use, so its PASS (3a item 5) no longer checks hashing
independently. It is recorded as EL's tool check only. The independent checks are `hash.cmake` (CTest
`evidence.r7_sha256_lane_files`, oracle `cmake -E sha256sum`) and RT's own commands. RT adds this cross-check to 4e,
for each of the six study400 files at `<SCRIPTS>` (Git Bash; `mktemp` file; raw bytes, no text pipe through PowerShell):

```
b=$(git rev-parse "$SCRIPTS:$S/<file>")
git cat-file -p "$b" | sha256sum | cut -c1-64
t=$(mktemp); git cat-file blob "$b" > "$t"; certutil -hashfile "$(cygpath -w "$t")" SHA256 | sed -n 2p | tr -d ' \r'; rm -f "$t"
```

**PASS / FAIL reading.** PASS iff, for each file, the `sha256sum` value, the `certutil` value and the script-record
value (3a item 1) are equal, and, where RT runs it, `"$EV" sha256 --git-blob "$R" "$SCRIPTS:$S/<file>"` is equal too.
Any difference is a 4e FAIL. RT may also apply the first two commands to any blob of the fixture repository under
`C:/GIT/MidiGenesis-tmp/study400/fixture` that the fixture's manifest lists, and compare with that manifest row.

## N-7. Pending-engineering markers closed for `0b56d5abd`

These runbook markers are closed at `0b56d5abd`; EL's 3a item 3 cites `f653b1103` (merged in `0b56d5abd`) as the
commit that added them, and RT confirms each at `<SCRIPTS>`:

| Runbook place | Required | At `0b56d5abd` |
|---|---|---|
| 3b item 1, §10 "Roots line 1" | line 1 names EL | line 1 begins `Writer: EL.` (`roots_record.py:275`) |
| 3b item 4, §10 "Roots late files" | each late file listed by path | `flag: COMMITTED AFTER T_cut, listed and not counted: <path> (first added <time>)` (`:225`), accepted by note 002 item 1 |
| §10 "Manifest late files" | listed by path | `# committed after T_cut, not listed: <path>` (`manifest.py:143`) |
| 4d items 3-7, §10 extraction rows | `--t-cut` must equal the header; no-offset `utc` unreadable; null effort as "absent"; `<PIN>` in the log; manifest read as blob `REV:PATH`; source per 4f build | present in the tip and unchanged by this commit (`extract_profile.py:124, 145, 147, 154-155, 186, 208, 217-220`) |

3d reads with note 002 item 1: the `COMMITTED AFTER T_cut` flag is the `LATE` flag; it stops step 3 and returns to step
2a, as runbook 3d says for `LATE`. RT 4b's search for `# committed after T_cut, not listed: ` (expected count 0) is
unchanged.

The §10 rows ".gitattributes" (P8) and "Reachable from main" (P7) are not closed by this note: the PM checks P7 and P8
on the cited `<SCRIPTS>` as written.

**PASS / FAIL reading.** Closing a marker removes "pending" from the runbook text only. It does not pass any check:
RT 4d still lists every field and published value at `<SCRIPTS>` and fails any item 1-7 that does not hold there (in
particular item 4 for null effort and item 7 for the source list, which RT reads in the log's `source_by_build`).

## N-8. Models page: exit 1 after the page was saved

If `mg_evidence sha256` fails after the page is written (`models_page.py:60-63`), the script stops with a traceback
(exit 1), the `models-overview-<stamp>-EST.html` file exists, and no line is written to `model-id-read.log`.

**Corrected step 5 text** (replacing "1 request failed, nothing logged as a read"): "exit 1 with `read failed: ...`
and no new `models-overview-*.html` file in the out-dir: no read. Any run that left a new `models-overview-*.html` file
counts as a read for the 'one read, before the draw' rule, whatever its exit code or log."

**What EL does after such a run** (EL checks the out-dir by name only: `ls C:/MG-private/h1/el`):

- Before the draw: the saved file is recorded in `el-model-id-read.md` as an incomplete read (file name, `sha256sum`
  of its raw bytes, the EST time of the run, "log line missing; script stopped after saving; final URL not recorded").
  It cannot fill rows 7 and 8 because the final URL is missing. EL fixes the cause (normally `$EV`, N-2) and reads
  again before the draw, which step 5 already allows; that second read is the one used for rows 7 and 8, and both are
  listed. Steps 6-7 re-run for rows 7 and 8 if they had been filled.
- After the draw: such a run is a re-read after the draw and is read under step 5 and step 8 as written (it voids seed
  1; a second case parks H1).

**PASS / FAIL reading.** Step 5 PASS is unchanged (RT and PM recompute the sha256 of the used saved file and find the
same newest Opus id). An unlisted `models-overview-*.html` file in the out-dir, beyond those in `el-model-id-read.md`,
is a step 5 FAIL.

## Effect on the RT re-check

With this note issued, the eight items of `rt-recheck-0b56d5abd.md` check 6 are answered as documentation: N-1
and N-2 by the corrected commands, P11 and 3a.6; N-3 to N-8 by the text above. RT's checks 1-5 PASS stand. The note
needs no script change; F-1 and F-2 are optional engineering follow-ups. RT confirms this note against
`<SCRIPTS>` in its step 4 records.
