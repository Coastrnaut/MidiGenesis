# H1 staging: runbook for the H1 step of design v7.1, version 3

Writer: research (doc-only runbook writer; this session wrote neither runbook v1 or v2, nor their red team or checks).
**Status: staged.** Written 2026-12-10/11 (EST), doc-only, outcome-blind. LF line ends, UTF-8.

**Version 3** replaces `h1-staging/h1-runbook-v2.md` (blob `62d0af2ea9e50b9589b2ecd9d0d31c264c5bc228`), which stays as a
record. It fixes all 21 items of the non-writer check `h1-staging/check-h1-runbook-v2.md` (blob
`ac13d180ed41f468e9c029c9f1de572610d9148f`: 4 blockers B-1..B-4, 6 majors M-a..M-f, 11 minors 1-11) and applies rulings
§143, §144 and §145 (`docs/lab/research-review-audit/rulings-2026-12-10.md`, blob
`792624b3f19d3f2291edb43a94c12c695ea688a8`). Section 12 gives the disposition of each of the 21 items. The dispositions
of the 31 red-team findings in v2 section 11 carry over unchanged except where section 12 names a change (B1, B3, M10,
m10). The companion is `h1-staging/dry-run-checklist-v3.md`.

**Governing texts.** Design `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` (blob
`46374fafe68b6c83a46a948d3bb824d74992b3fe`, pre-lock hash
`66d1fc940532b7a9045b173ea8f155d199cbb349198bcf4a4fabf37e95508b08`), `b195-h1-registration-v8.md`,
`b197-v7.1-readiness.md` (notes N-a, N-b, N-c), `b178/h1-lock-values-v2.md`, and rulings §134-§145. Where this runbook
and the design differ, the design governs and the step stops.

**Engineering scripts.** `scripts/experiments/study400/` on `run/study400-prep`, read here at the branch tip
`77e2c7ff7a37f5b14c04456600772f0357cc19e0` (2026-12-10 23:13:48 EST) with `git show`, not run. Section 10 describes the
interface at that tip. Items the rulings or this runbook need that the tip does not yet have are marked **"pending
engineering sha"**: EL names the commit that adds each one in the script record (step 3a), and RT checks it (4d).

**Binding rules.** Every rule here is binding. A change needs a research ruling dated before the step it changes, and
the step's record cites it.

## 0. Ground rules for the whole step

- **Order.** Steps 1-9 run in order. A step's records are committed before any later step that reads them starts.
  Times are EST. In Git Bash: `TZ=EST5EDT date "+%Y-%m-%d %H:%M:%S EST"` (never `TZ=America/New_York`).
- **Actors** (design §26): PM; EL engineering lead; RT red team; ST statistics reviewer (fresh session); CU custodian
  (fresh session); research (grammar writer, design writer and H1 committer). RT never checks anything it wrote.
- **Record folder:** `docs/lab/research-review-audit/agents-1210b/h1-record/` on research/paper. **The first line of
  every record names its writer** (`Writer: <actor>`). A session that may not commit on research/paper hands its file
  to research, which commits it unchanged and names the writer in the commit message. One shared git identity means
  the author field does not tell sessions apart (design §25, b194-N1); the writer line and the logs carry that.
- **Shells (fixes M-f).** Every command in this runbook names its shell. **All hashing, counting and byte-comparing
  commands run in Git Bash** (`C:\Program Files\Git\bin\bash.exe`). They are never run in Windows PowerShell: a
  PowerShell pipe or `>` of a native program's output re-encodes it as text and can add CR bytes, so the hash would be
  taken over different bytes, and `sha256sum`, `wc`, `head`, `tail` and `awk` are not PowerShell commands. A person
  working in PowerShell starts Git Bash first, or runs one command through it:
  `& 'C:\Program Files\Git\bin\bash.exe' -lc '<command>'`. The only PowerShell commands are the seed draw (step 8)
  and, as an option, `Get-FileHash -Algorithm SHA256 <file>` on a saved file outside git (step 5). Both hash a file
  directly on its raw bytes and pipe no bytes.
- **Hashing (rulings §142 B2).** Every hash of a file that git tracks is the lowercase hex sha256 of its **git blob
  bytes**, in Git Bash: `git cat-file blob <commit>:<path> | sha256sum` for a committed file, or
  `git cat-file blob <blob id> | sha256sum` for a **fill blob** (below). A hash of a working-tree file is never used,
  never recorded and never compared. Files outside git (the seed, the saved models page) are hashed over their raw
  bytes (`sha256sum <file>` in Git Bash, or `Get-FileHash` in PowerShell on the file itself). CR counts, line counts and
  byte counts are taken on the same blob bytes. Temporary files are made with `mktemp`, never a fixed name.
- **Fill blobs instead of the index (fixes M-c).** From step 6 to step 9a the filled design is **never staged**. Each
  version of it is written into the object store with
  `git hash-object -w --path=<design path> <design path>` (Git Bash), which prints its **fill blob id**. RT and PM
  read that exact version with `git cat-file blob <fill blob id>` from any worktree of this repository (worktrees share
  one object store; another worktree's index is not visible, a blob id is). The same is done for
  `h1-record/st-review-and-dispositions.md` (row 10). Nothing is `git add`ed for these two paths until step 9a.
- **Interim commits (fixes M-c).** Every commit on research/paper from the start of step 6 until the H1 commit names
  its paths: `git commit -m "<message>" -- <path> [<path> ...]` (Git Bash). Git then commits only those paths, even if
  something else is staged. After each such commit, `git show --stat --format= HEAD` must list only the named paths;
  if it lists the design file, that commit is a stop (it would publish lock values before H1; it is not pushed, and
  the PM reports to the owner). `git commit -a` and `git commit` without paths are not used in steps 6-9.
- **Pre-lock commit.** `<PRELOCK>` means any research/paper commit whose design blob is
  `46374fafe68b6c83a46a948d3bb824d74992b3fe`. Every check compares blobs, not commit ids, so a record commit that lands
  in between changes nothing.
- **Private folders.** First copy: `C:/MG-private/h1/`. Second copy: `C:/MG-private-2/h1/`. Both are outside every git
  repository (check: `git -C <folder> rev-parse` must fail) and outside any synced folder. They hold the seed (two
  copies) and the saved models page (first folder only). Disclosed limit, stated in the H1 record: every session on
  this Windows account can read these folders.
- **Hard limits.** No person reads the record content of any RC1 request file in this step (paths, sizes, commit times
  and sha256 only). Two script reads are allowed and disclosed: the roots script reads only the `utc` field of request
  lines in the outside-entry folders `evidence/MG-286`, `evidence/MG-375` and `evidence/MG-642`, to apply §144's
  "only if their own records predate the freeze"; and nothing reads request content for the profile before H1 (the
  extraction runs only after H1). No paid call, no build. No person lists or searches a path containing "holdout":
  every listing a person makes is per lane folder (`git ls-tree -r --name-only <PIN> -- <folder>`), never the whole
  tree. The scripts' whole-tree name listing is an in-memory step that skips holdout folders by name and prints no
  holdout path; RT records it under the standing safety rule (minor 5). The H1 commit comes before the F0b-4 price
  receipt and before the first input of the evaluation writer and of DW.
- **Lane logs.** The PM extracts from each key's lane log only the lane names, their record folders and their end
  times, into `h1-record/pm-lane-list.md`. RT and EL read that list, never the lane logs. Design §25 Timing asks RT to
  list the lanes "of each key's lane log"; RT reads that as the PM's extract and states the reading in 4a (minor 8).
- **No push of the H1 commit before PASS.** From the moment research makes the H1 commit until RT's recompute on that
  commit (step 9d) is PASS, nobody pushes research/paper. Pushes of record commits made before the H1 commit are
  allowed; they never contain the design file (interim-commit rule above).
- **Global stop.** Any stop condition halts the whole step. The PM records the stop (time, step, reason) in
  `h1-record/h1-stop-log.md` and reports to the owner. Nothing after the stop runs until the cause is fixed and the
  failed step is re-run from its start. A restart never re-runs the seed draw (step 8) and never re-reads the model id
  after the draw; see step 8 for when a seed is void.

## Preconditions (checked by the PM before step 1, logged in `h1-record/pm-h1-log.md`)

All commands in this table are Git Bash.

| # | Check | Pass |
|---|---|---|
| P1 | Owner's go word recorded verbatim with EST time | line in `pm-h1-log.md` |
| P2 | Owner-words record unchanged: the last commit touching `b136-h1-literals.md` is `0da9bbdac93c5c72815257733042b18239bcd638` (2026-12-10 18:49:23 EST) | `git log -1 --format=%H -- <path>` equals it; else research re-reads the five OS lines from the new commit and RT re-checks them |
| P3 | Design blob of `part-1-design-v7.1.md` at research/paper HEAD = `46374fafe68b6c83a46a948d3bb824d74992b3fe` | `git rev-parse HEAD:<path>` |
| P4 | No F0b-4 price receipt, no evaluation-writer input and no DW input exists | PM states it from the lane and receipt indexes (no content read) |
| P5 | Dry-run checklist `h1-staging/dry-run-checklist-v3.md` done for EL and RT | each item marked done with its record path |
| P6 | Grammar and F16 table at the RT-checked bytes: blob of `h1-staging/grammar-v3.md` = `df56416bf5e74da89c139774f736e0f7cc2a4300` (sha256 `6ae567c4efb322a88501e477e8ad2abf241af090e38b4fba807fdd59ad0feafb`); blob of `h1-staging/f16-table-v2.md` = `2ea9a5bc82a1a1e1a21ada596f401d9ded508bac` (sha256 `749355c4c15761bdc2ef7699451767ada394848c43f6948e1cbcad5fc0b05a35`) | `git rev-parse HEAD:<path>` for both; a difference means a new RT grammar check in step 4c |
| P7 | **Script commit reachable from origin/main** (rulings §144 precondition): the commit EL will cite (`<SCRIPTS>`) holds every item section 10 marks "pending engineering sha", and `git fetch origin main` then `git merge-base --is-ancestor <SCRIPTS> origin/main` exits 0. On 2026-12-10 23:20 EST the tip `77e2c7ff7` was not an ancestor of origin/main (the lead's gate merge is pending; minor 2) | EL states `<SCRIPTS>`; PM runs both commands and logs the exit code |
| P8 | `.gitattributes` at `<SCRIPTS>` holds both lines `scripts/experiments/study400/** text eol=lf` (present at `77e2c7ff7`, line 188) and `docs/lab/research-review-audit/agents-1210b/h1-record/** text eol=lf` (**pending engineering sha**, fixes M-b and minor 11); the second line must also be in research/paper's `.gitattributes` before any file is committed in `h1-record/` | `git show <SCRIPTS>:.gitattributes \| grep -c -F -x '<line>'` prints 1 for each line; the same for `git show HEAD:.gitattributes` on research/paper for the second line |
| P9 | §144 outside rule in force: `rc1_lanes.json` at `<SCRIPTS>` gives `evidence/MG-286`, `evidence/MG-375` and `evidence/MG-642` an `only_if_records_before` time and an `else_lane` of class (d) (present at `14cd83d53`; instant `2026-12-09T16:05:58-05:00`, the freeze record's start) | `git show <SCRIPTS>:scripts/experiments/study400/rc1_lanes.json` shows both keys in that outside entry |
| P10 | The §143 trace is in git: `h1-staging/wall_ms-trace.md`, blob `d821240ab4f2253799d3ed8424923b021fafbbfd`, committed at `27a11e749` | `git rev-parse HEAD:<path>` equals it |

## Step 1. PM starts the ST and custodian sessions

Unchanged from v2 step 1 (1a-1e, pass and stop), with two edits. (i) Every sha256 in step 1 is taken in Git Bash on
the committed blob, or on the raw file of a received copy. (ii) In 1e, the final version of
`h1-record/st-review-and-dispositions.md` is not staged; step 6 makes its fill blob. For reference, the ST start
message template is the three lines below, UTF-8, each ending with one LF; its sha256 with the placeholder kept is
`4a1c4e66c325961e1190b6203bba990c2c145269025e58157622edd7624726c3`.

```
Design: docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md at commit <PRELOCK>
Sections: §9, §13, §14, §14.1; §3, §3.1; §4-§8; §16-§18; §12, §21
Comparison files at the same commit: docs/lab/research-review-audit/agents-1210b/b103/dstar_r12.py; docs/lab/research-review-audit/agents-1210b/b113/st_check.py
```

## Step 2. Lanes ended and committed, T_cut, and the pinned MidiGenesis-out commit

- **2a. Lanes ended and their records committed (rulings §142 B5; fixes M-a).** The PM records in `pm-h1-log.md`, from
  `pm-lane-list.md`, the EST end time of lane P1, lane P2 and every lane of the frozen ring (key 3, then key 5), by
  name. Then, for every folder in `pm-lane-list.md`, the PM runs in Git Bash, in its MidiGenesis-out clone, after
  `git fetch --all --no-tags`:
  `git log -1 --format=%cI origin/<branch> -- ":(glob)<folder>/**/wire.jsonl" ":(glob)<folder>/**/wire-*.jsonl"`
  and logs each folder's newest request-record commit time (commit times only; no file is opened). The lane's driver
  or EL confirms in the log that the lane's last record commit is pushed. Step 2b does not start until every lane has
  ended and every lane's last record commit is pushed. A lane that has not ended is a wait, not a stop.
- **2b. T_cut. Actor:** research. **Rule:** T_cut = the start of the minute in which research writes
  `h1-record/t-cut-note.md`, written in exactly one string form: ISO 8601 with the EST offset,
  `YYYY-MM-DDTHH:MM:00-05:00` (for example `2026-12-11T03:00:00-05:00`). That string is used verbatim in the note, in
  every `--t-cut` argument and in the lock field. Research reads no listing of RC1 files before writing the note.
  Research commits the note at once (path-limited commit). **Pass:** T_cut < note commit time; T_cut later than every
  end time and every newest request-record commit time of 2a.
- **2c. Pin. Actor:** EL. After the note commit, EL runs `git fetch --all --no-tags` in its MidiGenesis-out clone (Git
  Bash; minor 4) and takes the commit id at the tip of the branch that holds the lane records: `<PIN>` (40 hex). EL
  writes `h1-record/el-pin-record.md`: `Writer: EL`; `<PIN>`; the EST time it was taken; the branch name; and four checks,
  all Git Bash:
  1. pin taken after T_cut and after every end time of 2a (wall clock);
  2. every lane branch named in `pm-lane-list.md` is an ancestor of `<PIN>` (`git merge-base --is-ancestor`);
  3. no commit with committer time before T_cut sits outside `<PIN>`'s history:
     `git rev-list --all --before=<T_cut> --not <PIN> | wc -l` prints 0 (commit ids only);
  4. **no late lane record (fixes M-a):** for every folder of `pm-lane-list.md`, the newest request-record commit time
     at `<PIN>` (the 2a command with `<PIN>` in place of `origin/<branch>`) is before T_cut.
  `<PIN>` is never moved afterwards. Steps 3, 4 and the later extraction read `<PIN>` only.
- **Stop and restart:** check 1, 2 or 3 fails; or a ring lane, P1 or P2 restarts after its recorded end. **Check 4
  fails (a late record commit):** the step returns to 2a. Research then writes a new T_cut note under the same rule,
  once every lane's records are in. The first note stays committed, and the H1 record lists it with the reason. A
  restart is mechanical, because T_cut is set by the clock and research sees only the fact that a folder has a later
  commit time, never a file.

## Step 3. EL's script record, roots record and manifest

- **Actor:** EL. **Inputs:** `pm-lane-list.md`, `rc1_lanes.json` at `<SCRIPTS>`, `<PIN>`, T_cut.
- **Where scripts run (minor 6).** EL runs every script with its full path from a clean, detached worktree at
  `<SCRIPTS>` (Git Bash): `git worktree add --detach C:/GIT/MidiGenesis/.claude/worktrees/study400-run <SCRIPTS>`, then
  `git -C C:/GIT/MidiGenesis/.claude/worktrees/study400-run status --porcelain` prints nothing. Commands below write
  `$W` for `C:/GIT/MidiGenesis/.claude/worktrees/study400-run/scripts/experiments/study400`. Each script refuses to run
  when its file differs from its blob at that worktree's HEAD.
- **3a. Script record:** `h1-record/el-script-record.md`, first line `Writer: EL`. It holds:
  1. for `manifest.py`, `extract_profile.py`, `roots_record.py`, `models_page.py` and `rc1_lanes.json`: path,
     `<SCRIPTS>`, git blob id and the sha256 of the blob (Git Bash);
  2. the eol check: `git ls-files --eol -- scripts/experiments/study400/` at the run worktree shows `i/lf`, `w/lf` and
     `attr/text eol=lf` for each file, and the sha256 of each working file equals the sha256 of its blob;
  3. for every item section 10 marks "pending engineering sha": the commit that added it, at or before `<SCRIPTS>`;
  4. **binary-to-source table (for 4f):** every binary sha256 cited in the roots record's class lines, and for each,
     the source commit it was built from and the build record that says so (for example the reserve-build folder name
     and its `bin-manifest.sha256`), or "source not recorded";
  5. the fixture-test result of `fixture_test.py` at `<SCRIPTS>` and the records of dry runs E1-E9.
- **3b. Roots record (rulings §137, §139-§141, §144 O-R3; fixes B-1).** Git Bash:
  `python -I $W/roots_record.py --repo <MidiGenesis-out clone> --rev <PIN> --lanes $W/rc1_lanes.json --t-cut <T_cut> --out <research worktree>/docs/lab/research-review-audit/agents-1210b/h1-record/el-roots-record.txt`.
  EL commits the output unchanged as `h1-record/el-roots-record.txt` (path-limited commit; `eol=lf` per P8). Content,
  as the script writes it:
  1. line 1 names EL as writer: `Writer: EL` (**pending engineering sha**; the tip writes
     `manifest roots (EL roots record, ...)`);
  2. one class line per (class, lane name) pair, `(<class>) <name>: <folder>; <folder>; ...`, in the order (a)-(d) by
     §140 and §141, every run folder listed (N-b), `none` for a class with no counted file;
  3. one blank line, then the basis (T_cut verbatim, the output repository and `<PIN>`, the file-time source "committer
     time of the first commit that added the path", the counts), the class (a) rule, the lanes and the lane records
     that name their folders, the outside list and each outside-entry note, the run-record field cited for each run
     folder, and every `flag:` and `problem:` line;
  4. every request-record file under a lane folder whose first-add time is at or after T_cut is listed by path in a
     `flag: LATE <path> (first added <time>)` line, not only counted (**pending engineering sha**; the tip counts them
     only; lead's item "lane records committed after T_cut flagged, not dropped").
  **The roots record is copied byte for byte into the lock block** (row 1, §144 O-R3). Its committed blob sha256 is
  stated beside the copy in the H1 record. EL also records in the script record: the record's blob id, its sha256, and
  `L` = its line count (`git cat-file blob <commit>:<path> | wc -l`, Git Bash). The script's printout "record sha256
  (equals its git blob once committed under eol=lf)" is not used; the blob is hashed (minor 11).
- **3c. Copy-safety of the roots record (fixes B-1).** Because the record's bytes go inside the lock block's code
  fence, EL checks on the committed blob (Git Bash, line tests with `grep -c -F`, no patterns) and records:
  1. 0 CR bytes (`tr -cd '\r' | wc -c`); valid UTF-8; the last byte is one LF and the byte before it is not LF;
  2. 0 lines that begin with three backticks; 0 lines equal to `## Appendix Z (not hashed)`; 0 occurrences of `⟨LOCK⟩`;
  3. 0 lines that begin with the name of a lock-block field followed by `: ` (the 23 names of design §23a, from
     `manifest roots` to `H1 timestamp (EST)`);
  4. 0 occurrences, ignoring case, of any needle string of design §25's literal counts (the list RT uses in 7c).
  A failure of 1-3 goes back to EL (script change, new `<SCRIPTS>`, steps 3-4 again). A failure of 4 goes back to EL
  for a wording change in `rc1_lanes.json` or the script, which is not hashed in H1 unless the manifest or extraction
  script changes.
- **3d. Flags.** `BINARY NOT RECORDED` and `KEY NOT RECORDED` are accepted under §139 when the line lists the files
  searched. `lane name <X>, frozen binary` is accepted under §141. `OUTSIDE ENTRY NOT SHOWN BEFORE THE FREEZE` is
  accepted under §144 (the run is then class (d)). `UNLISTED LANE` stops step 3: EL names the lane in `rc1_lanes.json`,
  commits that, and re-runs 3b. `LATE` stops step 3 and returns to step 2a (step 2c check 4 should already have caught
  it). Every remaining flag line gets a disposition in RT's 4a record.
- **3e. Manifest (fixes M-d).** Git Bash:
  `python -I $W/manifest.py --repo <MidiGenesis-out clone> --rev <PIN> --roots-repo <research worktree> --roots <roots commit>:docs/lab/research-review-audit/agents-1210b/h1-record/el-roots-record.txt --t-cut <T_cut> --out <research worktree>/docs/lab/research-review-audit/agents-1210b/h1-record/manifest-pre-h1.txt`.
  EL commits the output unchanged as `h1-record/manifest-pre-h1.txt` (path-limited commit). Format as section 10. EL runs
  it twice; the two outputs are byte-equal. **Exit codes:** 0 pass; 1 INVALID or a failed self-check (stop, back to EL;
  read the printed message: until the pending exit-code fix, a "differs from its committed blob" or "needs a UTC
  offset" message with exit 1 is a usage error, minor 3); 2 usage error (fix the command and run again; not a stop).
  EL records the manifest's committed blob sha256 in the script record.
- **3f.** The extraction script is not run on real data before H1. Its hash is in H1 before it runs.
- **Pass:** script, roots and manifest records committed before step 4; 3c all zero; every class has a line; both
  manifest runs byte-equal; exit 0; no `UNLISTED LANE` or `LATE` flag; the manifest header's late count is 0.
- **Stop:** a lane cannot be put in exactly one class; a lane's records cannot be found from `pm-lane-list.md` and lane
  records alone; a script reads anything beyond paths, commit times, the run-record binary and key fields, the `utc`
  field of outside-entry request lines, and bytes for hashing; any script reads a working-tree file of MidiGenesis-out.

## Step 4. RT checks (all dated before H1)

- **Actor:** RT, who wrote none of the roots record, the scripts, the grammar, the F16 table or the trace.
- **4a. Roots completeness** (design §21 item 1, §25 Timing b194-C1). **Input:** `pm-lane-list.md`, the 7A key mapping,
  the committed `el-roots-record.txt`, `<PIN>`. RT lists per lane folder only (Git Bash,
  `git ls-tree -r --name-only <PIN> -- <folder>`). **Output:** `h1-record/rt-roots-completeness.md` with:
  1. every RC1 lane found, its class, and three counts: lanes with no class, lanes with more than one class, committed
     request-record files with first-add time < T_cut outside their class's root;
  2. the file-time source and `<PIN>`, equal to EL's (N-c), and the reading of "each key's lane log" as the PM's
     extract (minor 8);
  3. every committed file name under each lane folder at `<PIN>` (names only), and a statement that no other file is a
     provider request log, or a flag naming it;
  4. **outside list (fixes minor 1; §144 precondition):** `x38` with its newest commit date (before the freeze). For
     `evidence/MG-286`, `MG-375` and `MG-642`: the roots record's outside note or flag line for each run (the newest
     record `utc` the script found, or the reason it did not stay outside), and as a cross-check the newest commit date
     of each folder (`git log -1 --format=%cI <PIN> -- <folder>`). A run stays outside only if the script's note shows
     every record line before `2026-12-09T16:05:58-05:00`. A commit date after the freeze with a note showing earlier
     records is consistent (records committed later), and RT states it. A run whose records do not predate the freeze
     must appear in class (d);
  5. a disposition for every flag line of 3d.
  **Pass iff** the three counts are 0; classes in order (a)-(d); root "none" only where the count is 0; every flag has a
  disposition; no unexplained request-log name; every outside run shown before the freeze.
- **4b. Manifest** (b183-G5). **Output:** `h1-record/rt-manifest-script-check.md`. **Pass iff** RT's own listing under
  the roots at `<PIN>` with first-add committer time < T_cut equals `manifest-pre-h1.txt` in path, sha256 and time; the
  header's pinned commit, T_cut string and roots-record blob sha256 equal EL's records; the header's late count is 0;
  the script holds no hand-picked path or exclusion list other than the holdout name skip (recorded as the standing
  safety rule); and the script's blob sha256 equals the script record.
- **4c. Grammar** (b183-G1). Unchanged from v2 4c: subject `h1-staging/grammar-v3.md`, the §138 C4 two-list test; if
  both blobs equal P6, RT cites the existing PASS `h1-staging/rt-grammar-check.md` (commit `9b52cb69d`) in
  `h1-record/rt-grammar-check-h1.md` with the two blob recomputes, the nine cited source blobs at the candidate SHA,
  O-1..O-3 closed or accepted, and O-4 noted under §136.
- **4d. Extraction source** (rulings §142 B3, §143, §144 O-R1 and O-R2, §145; fixes B-2, B-3). **Output:**
  `h1-record/rt-extraction-source-check.md`. RT reads the extraction script blob at `<SCRIPTS>` and lists every field
  it reads, why, and every value it publishes. **Pass iff**:
  1. fields read are exactly these, each used only as stated:
     - selection only, never published or computed with (§144 O-R1): `event`, `id`, `model`;
     - time cut only (§144 O-R2): `utc`;
     - latency exclusion only, on result rows, never published (§145): `failed_before_sending`, `failure_kind`;
     - values: `output_tokens`, `effort`, and `wall_ms` of `event:"result"` rows only, as `latency_ms` (§143);
  2. no other field is read; no Q, lane or arm field; no status field other than the two §145 names;
  3. the time cut uses each line's own `utc`: lines after T_cut are left out; a line with no readable timestamp leaves
     out itself and every later line of its file; a `utc` without a UTC offset counts as unreadable (**pending
     engineering sha**: at `77e2c7ff7` such a line makes the comparison fail with an uncaught error); the T_cut used is
     the manifest header's, and an explicit `--t-cut` argument must equal it (**pending engineering sha**, lead's item
     "per-line --t-cut on utc");
  4. published values are exactly: n; p50/p90/p99 of `output_tokens` and of `latency_ms` (nearest rank), or "absent";
     the count per effort value with "absent" counted; the timeout-and-cancel count beside them, and the labels
     "lower bound (timeouts excluded)" on p99 when that count is more than 1% of the latency rows and on p90 when more
     than 10% (§145); the fallback flag and fallback values only at n = 0. A JSON `null` effort is counted as "absent"
     (**pending engineering sha**, minor 7: the tip counts it as "None");
  5. the run log beside the profile (not published values) holds the script blob sha256, the manifest blob sha256, the
     model id, the fields read, the T_cut, the lines left out and the files affected, the latency mapping with its
     source and definition, and `<PIN>` (**pending engineering sha**: the tip logs no pin);
  6. the manifest is read and hashed as blob bytes: either `--manifest <commit>:<path>` read with `git cat-file`, or a
     working file under the P8 `eol=lf` line, which E7 shows gives blob-equal bytes under `core.autocrlf=true`
     (**pending engineering sha**, fixes M-b);
  7. the latency source and definition it prints name every source commit that 4f shows (**pending engineering sha**:
     the tip names only `3190b5597`).
  RT states one reading in the record. Design §21's "0 status, Q, lane or arm fields read" and "no ... outcome filter"
  are applied as §144 O-R1 and §145 rule: selection, time-cut and latency-exclusion reads are not "fields read" in the
  §21 sense, because none of them enters a published value or removes a request from n. The H1 record repeats this
  reading.
- **4e. Script blobs** (rulings §142 B2). In the same record as 4b, RT repeats the eol check of 3a item 2 with its own
  commands (Git Bash).
- **4f. wall_ms source lines (rulings §143, §145; fixes B-4).** **Output:** `h1-record/rt-wall-ms-source-check.md`.
  **Inputs:** the committed trace `h1-staging/wall_ms-trace.md` (blob `d821240ab4f2253799d3ed8424923b021fafbbfd`), the
  binary-to-source table of 3a item 4, and the source files at each source commit, read with `git show <commit>:<path>`.
  RT also records the sha256 of the lead's out-of-git trace (`C:/GIT/MidiGenesis-tmp/study400/wall_ms-trace.md`) and of
  the committed blob, and whether they are equal. For **every source commit in the table**, RT shows in the source at
  that commit, with path:line:
  1. the timer: the start time taken just before `inner_.send(req)` and the end just after, and the line that writes
     `o["wall_ms"]` into the wire result row;
  2. the chain: `o.innerGuard` installs WireGuard around the bare adapter, and key ring, consent, budget, failover,
     privacy, audit and validation wrappers sit outside it (`src/qt/provider_factory.cpp`), and the key ring makes one
     call per send (`src/ai/key_ring.cpp`);
  3. no streaming: `cc.stream = false`; no retries: `maxRateLimitRetries = 0`;
  4. one request: `ClaudeMessagesProvider::send` makes one `guardedPostJson` call (`src/qt/claude.cpp`), which follows
     no redirect, never resends the body and waits for `finished` before `readAll()` (`src/qt/llm.cpp`).
  At `3190b5597` these are the trace's lines (real_validation.cpp:472-474 and :517). For orientation only, this writer
  found with read-only `git show` that the `o["wall_ms"]` write sits at real_validation.cpp:609 at `65bcd68d7` and
  `0a05f7f21` and at :533 at `8555d5e46`, and that `git diff --stat 3190b5597 <commit>` over `src/qt/llm.cpp`,
  `src/qt/claude.cpp`, `src/qt/provider_factory.cpp` and `src/ai/budget.cpp` is empty for all three, while
  `tests/tools/real_validation.cpp` and (for `65bcd68d7` and `0a05f7f21`) `src/ai/key_ring.cpp` differ. RT re-finds
  every line itself.
  **Pass iff** points 1-4 hold at every source commit, and no binary of a class whose files are in the manifest has
  "source not recorded". **Fallback (§143):** if any commit fails, or any listed binary's source is not recorded, the
  line "cannot be shown" for those rows. latency_ms is then "absent", and F2 follows design §11 without G1 latency data.
  Because the extraction script's hash locks at H1, this needs a script that publishes latency as "absent" in that
  case. That is a stop: EL adds it (new `<SCRIPTS>`; steps 3-4 again), unless research rules a narrower scope before
  step 6.
- **Stop:** any FAIL. 4a, 4b, 4d, 4e and 4f FAILs go back to EL, 4c FAIL to research; the item is fixed and RT checks it
  again, all before H1. A second FAIL on the same item stops the step for the PM to report.

## Step 5. EL reads the model id (fixes M-e)

- **Actor:** EL (not RT, not PM; design §23 L6, b183-G6). **Command (Git Bash, full path; minor 6):**
  `python -I $W/models_page.py --out-dir C:/MG-private/h1/el` (exit 0 saved and logged; 1 request failed, nothing
  logged as a read; 2 usage error). The script saves `models-overview-<stamp>-EST.html` and appends to
  `model-id-read.log`. EL then sets the saved page read-only.
- **Output:** `h1-record/el-model-id-read.md`, first line `Writer: EL`: URL, final URL after redirects, EST read time,
  saved file name, sha256 of the saved raw bytes, the newest Opus id on the page and where on the page it appears.
- **One read, before the draw.** The read is made after step 4 passes and before step 6. At the seed draw (step 8) the
  read must be at most 3 hours old; if it is older, EL reads again **before** the draw and steps 6-7 re-run for rows 7
  and 8. **After the draw the model id and the page are never read again, for any reason, including a restart of
  step 9.** If a re-read after the draw becomes unavoidable (the saved page is lost or unreadable in both checks), that
  re-read voids seed 1 and uses the one replacement draw (step 8). A second such case parks H1.
- **Pass:** RT and PM each open the saved file, recompute its sha256 (Git Bash `sha256sum <file>`, or PowerShell
  `Get-FileHash -Algorithm SHA256 <file>`; equal), and find the same newest Opus id.
- **Stop:** page unreachable; the page names no single newest Opus id; RT or PM read a different id.

## Step 6. Research fills 22 values into a fill blob

- **Actor:** research. Research copies; it chooses nothing (T_cut was fixed by rule in 2b).
- **Starting bytes.** Research builds the filled file from the pre-lock blob, not from the working file (Git Bash):
  `f=docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md; t=$(mktemp); git cat-file blob <PRELOCK>:$f > "$t"`.
- **Row 1, the byte copy (fixes B-1; §144 O-R3).** The 10 bytes `⟨LOCK⟩` of the line `manifest roots: ⟨LOCK⟩` are
  replaced by the whole roots-record blob, without its final LF; the LF that closed the placeholder line closes the
  record's last line. The record's line 1 therefore sits on the field line after `manifest roots: `, and its other
  `L - 1` lines follow, byte for byte, inside the lock block. Git Bash:

```
v=$(mktemp); git cat-file blob <roots commit>:docs/lab/research-review-audit/agents-1210b/h1-record/el-roots-record.txt > "$v"
n=$(grep -n -F -x 'manifest roots: ⟨LOCK⟩' "$t" | cut -d: -f1)    # must be exactly one number (818 on PRELOCK)
o=$(mktemp); { head -n $((n-1)) "$t"; printf 'manifest roots: '; cat "$v"; tail -n +$((n+1)) "$t"; } > "$o"; mv "$o" "$t"
```

- **Rows 2-5 and 7-23.** Research replaces each other `⟨LOCK⟩` in `$t` with its value (table below) in a text editor
  that keeps LF line ends, then copies `$t` over the working file (`cp "$t" "$f"`) and runs
  `git hash-object -w --path="$f" "$f"`. The printed id is **fill blob 6**. Research also makes the fill blob of the
  final `h1-record/st-review-and-dispositions.md` the same way (**ST fill blob**). Neither file is staged.
- **Output:** `h1-record/h1-fill-worksheet.md` (path-limited commit): fill blob 6 and the ST fill blob ids; each value,
  its source path and commit (or "ST fill blob" for row 10), and the exact bytes copied; for row 1, the roots record's
  commit, blob id, sha256 and `L`.

| # | Lock-block field | Source (only) | Rendering | Checked by |
|---|---|---|---|---|
| 1 | manifest roots | blob of `h1-record/el-roots-record.txt` at its commit (§144 O-R3) | the whole blob, byte for byte, after `manifest roots: `, without its final LF (above); its blob sha256 goes beside it in the H1 record, not in the lock block | RT (7b), PM |
| 2 | T_cut | `t-cut-note.md` | the T_cut string, verbatim | RT (equal to the note, the roots record basis and the manifest header; < H1 timestamp), PM |
| 3 | manifest-script hash | blob at `<SCRIPTS>` (`el-script-record.md`) | 64 lowercase hex | RT recompute, PM |
| 4 | extraction-script hash | as row 3 | 64 lowercase hex | RT recompute, PM |
| 5 | grammar hash | blob of `h1-staging/grammar-v3.md` (P6) | 64 lowercase hex | RT recompute, PM |
| 6 | dev seed commitment hash | step 8 only | 64 lowercase hex | RT; PM made it; CU checks at H2 |
| 7 | model id | `el-model-id-read.md` | the id exactly as on the page | RT and PM against the saved page |
| 8 | models-overview page hash and EST time | `el-model-id-read.md` | `sha256 <64 hex>, read <YYYY-MM-DD HH:MM:SS> EST` | RT and PM recompute |
| 9 | statistics reviewer session id | `pm-session-starts.md` and ST's own first line | the id exactly as logged | RT compares the two sources |
| 10 | statistics review file hash | ST fill blob | 64 lowercase hex | RT recompute on the ST fill blob, then on the H1 commit; PM |
| 11 | custodian session id | `pm-session-starts.md` and CU's own first line | the id exactly as logged | RT compares the two sources |
| 12-17 | q9-rule .. q11-cases hashes | the six `q9-q11/` files, as v2 rows 12-17 (values `473dfbe7…`, `c0aea65e…`, `01ad3410…`, `fdf8cb3a…`, `e11ad88b…`, `3d8f29c9…`, full hex in v2) | 64 lowercase hex each | RT, PM |
| 18-22 | OS-5 .. OS-9 owner words | the line of `b136-h1-literals.md` at `0da9bbdac` beginning `OS-n =` (lines 69-73) | the whole line, byte for byte | RT, PM |
| 23 | owner-words record (path and commit) | `docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md` at `0da9bbdac93c5c72815257733042b18239bcd638` | `<path> at <40-hex>` | RT, PM (commit time < H1 timestamp) |
| 24 | H1 timestamp (EST) | step 9 only | `YYYY-MM-DD HH:MM:SS EST` | RT, PM (commit-time rule, step 9) |

- **How §25 F17 is read.** "manifest = output of the H1-hashed manifest script over the ⟨LOCK⟩ roots" is checked as:
  the manifest header names the roots record whose blob sha256 equals the sha256 of the row 1 bytes plus one LF (7b).
- **Pass:** 22 values filled in fill blob 6; every value traces to one row of the worksheet.
- **Stop:** a source missing or not committed; a source changed since its check (re-run that check); any value would
  need research's judgement.

## Step 7. RT recomputes, PM checks, on fill blob 6

- **Actors:** RT, then PM. **Input:** fill blob 6 and the ST fill blob (read by id), the worksheet, every source.
- **Output:** `h1-record/rt-h1-recompute.md` part 1 and `h1-record/pm-h1-check.md` part 1 (each value the PM did not
  make: all filled rows except 9 and 11).
- **7a. Lock-fill check (Git Bash; fixes B-1 counts).** `L` is the roots record's line count from 3b.

```
f=docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md
p=$(mktemp); s=$(mktemp); git cat-file blob <PRELOCK>:$f > "$p"; git cat-file blob <fill blob id> > "$s"
tr -cd '\r' < "$s" | wc -c                                              # CR bytes: 0
grep -c -F -x '## Appendix Z (not hashed)' "$s"                         # 1
pa=$(grep -n -F -x 'manifest roots: ⟨LOCK⟩' "$p" | cut -d: -f1)         # 818
pb=$(grep -n -F -x 'H1 timestamp (EST): ⟨LOCK⟩' "$p" | cut -d: -f1)     # 840
sa=$(awk 'index($0,"manifest roots: ")==1 {print NR}' "$s")             # must print one number
sb=$(awk 'index($0,"H1 timestamp (EST): ")==1 {print NR}' "$s")         # must print one number
zp=$(grep -n -F -x '## Appendix Z (not hashed)' "$p" | cut -d: -f1); zs=$(grep -n -F -x '## Appendix Z (not hashed)' "$s" | cut -d: -f1)
head -n $((pa-1)) "$p" | sha256sum; head -n $((sa-1)) "$s" | sha256sum                         # (1) equal
sed -n "$((pb+1)),$((zp-1))p" "$p" | sha256sum; sed -n "$((sb+1)),$((zs-1))p" "$s" | sha256sum  # (2) equal
sed -n "${sa},$((sa+L-1))p" "$s" | tail -c +17 | sha256sum                                     # (3) = roots record blob sha256
a=$(mktemp); b=$(mktemp); sed -n "$((pa+1)),${pb}p" "$p" > "$a"; sed -n "$((sa+L)),${sb}p" "$s" > "$b"
wc -l < "$a"; wc -l < "$b"                                                                     # (4) both 22
awk 'NR==FNR {x[FNR]=$0; next} x[FNR]!=$0 {c++} END {print c+0}' "$a" "$b"                     # (5) lines changed
awk 'NR==FNR {x[FNR]=$0; next} x[FNR]!=$0 && index(x[FNR],"⟨LOCK⟩")==0 {c++} END {print c+0}' "$a" "$b"   # (6) 0
grep -o -F '⟨LOCK⟩' "$b" | wc -l                                         # (7) placeholders left in the block
head -n $((sa-1)) "$s" | grep -o -F '⟨LOCK⟩' | wc -l; sed -n "$((sb+1)),$((zs-1))p" "$s" | grep -o -F '⟨LOCK⟩' | wc -l   # (8) sum 22
rm -f "$p" "$s" "$a" "$b"
```

  `tail -c +17` drops the 16 bytes `manifest roots: `. **Expected on fill blob 6:** CR 0; Appendix Z 1; (1) and (2)
  equal; (3) equals the roots record's blob sha256; (4) 22 and 22; (5) 20 (the 22 lines after the roots field, less
  the seed line and the H1 timestamp line); (6) 0; (7) 2; (8) 22. The lock block therefore changes 21 placeholder lines
  (the roots line and 20 others; rows 7 and 8 share one line) and gains `L - 1` lines.
- **7b. Values.** RT recomputes all 22 values from their sources (22 of 22 equal), including row 1 by (3) above. RT also
  checks the ST fill blob's sha256 against row 10.
- **7c. §25 literal counts not disturbed (new; follows from the byte copy).** The fill puts the roots record, the model
  id and the owner words into the scanned part that §25's literal counts run over. RT runs every literal count of the
  §25 table (banned words, `freeze record`, `second pilot only`, `(v6.4:`, `v6.3's`, the seven money figures,
  `disclosed-context note`, `realized`, the `⟨LOCK⟩` field-name rule, the ST-4 note strings and the others the table
  lists) on the scanned part of the `<PRELOCK>` blob and of fill blob 6 (Git Bash, `grep -o -F`, `-i` where §25 says
  case-insensitive). **Pass iff** every count is equal on both, except the `⟨LOCK⟩` counts of 7a. A changed count is a
  stop: if the roots record causes it, back to EL (3c item 4); if owner words or the model id cause it, the PM reports
  to the owner.
- **Pass:** 7a-7c as stated; PM all its values equal.
- **Stop:** any mismatch (back to step 6 for that value, then step 7 again).

## Step 8. PM draws the dev seed, last (rulings §142; fixes M-e)

- **When:** only after steps 4, 5 and 7 have passed, with the model-id read at most 3 hours old (step 5), so every other
  lock value is fixed in fill blob 6. This is the last value made before the H1 timestamp.
- **Actor:** PM. **Command (PowerShell, one line):** unchanged from v2 step 8 (folder checks before any random bytes;
  32 bytes; two copies; `Get-FileHash` on each file; prints the time, size, commitment and copy check, never the
  bytes). Outputs `C:/MG-private/h1/dev-seed-1.bin`, `C:/MG-private-2/h1/dev-seed-1.bin` and
  `h1-record/pm-seed-log-1.md` (`Writer: PM`, the printed line, both paths; path-limited commit). The commitment is the
  sha256 over the 32 raw bytes, never over hex text (b194-N2).
- **Fill:** research writes the commitment into row 6 of the working file and runs `git hash-object -w --path="$f"
  "$f"` (Git Bash): **fill blob 8**. RT and PM run 7a on fill blob 8 (expected as 7a except (5) 21 and (7) 1) and check
  that fill blob 6 and fill blob 8 differ in exactly the seed line (7a's line-pair count over the two whole blobs = 1).
  They append to their step 7 records. The worksheet records fill blob 8.
- **Pass:** log 1 has exactly 1 draw entry; size 32 bytes; commitment 64 lowercase hex; "copies equal: True"; seed log
  committed before H1.
- **Void and replacement (b194-N3; N-a; one replacement only).** Seed 1 is void on: any second run that creates seed
  bytes; a loss of both copies; any byte change to `grammar-v3.md` or `f16-table-v2.md` after the draw; or **any change
  to another lock value after the draw** (fixes M-e; this includes a model-id re-read, step 5). On a void the PM renames
  both copies to `dev-seed-1.VOID.bin` and logs it, records the void in log 1, and makes **one** replacement draw with
  the same command, paths `dev-seed-2.bin`, in `h1-record/pm-seed-log-2.md`, after the changed value is fixed and
  re-checked in step 7. Research re-fills row 6 (new fill blob 8), and RT and PM re-check it. All voided entries go into
  the H1 record.
- **Not a void:** loss of one copy while the other is intact (the PM restores it, checks the sha256 and logs it).
- **Restarts never re-run the draw.** Only a void leads to a new draw.
- **Stop:** a second void overall **parks H1** (no third draw; the PM reports to the owner); the command threw; the file
  is not 32 bytes; the copies differ; the command printed the bytes.
- **Disclosed limit (N-a):** draws not logged are not detectable.

## Step 9. The H1 commit, its hash, and the H1 record

- **Actor:** research (H1 committer, b183-G4).
- **9a. Stage, check, commit (Git Bash; fixes B-1 counts, M-c).** Research writes the EST time into field 24 of the
  working file, then runs `git add` on exactly the design file and `h1-record/st-review-and-dispositions.md`. Checks on
  the index (all must pass before the commit):
  1. `git rev-parse :<ST review path>` equals the ST fill blob checked in step 7;
  2. `git diff --cached --name-only` prints exactly those two paths;
  3. 7a on the index blob (`git rev-parse :$f` as the fill blob id): CR 0, Appendix Z 1, (1)-(3) as before, (5) 22,
     (6) 0, (7) 0, (8) 22;
  4. the index blob and fill blob 8 differ in exactly one line pair, and it is the line beginning
     `H1 timestamp (EST): `;
  5. 9b prints the H1 hash of the index blob.
  Then `git commit -m "<message, no AI attribution>" -- <design path> <ST review path>`. **Commit-time rule:** field 24
  <= the commit's committer time <= field 24 + 15 minutes. If a check fails, nothing is committed: research runs
  `git restore --staged <both paths>`, fixes, and re-runs from the failing step.
- **9b. Hash rule (design §23a byte rule; Git Bash).** `r` is a blob id, `:<path>` for the index, or `<commit>:<path>`:

```
f=docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md; r=<blob id, or ":$f", or "<commit>:$f">
t=$(mktemp); git cat-file blob "$r" > "$t"
tr -cd '\r' < "$t" | wc -c                               # CR bytes: must print 0
grep -c -F -x '## Appendix Z (not hashed)' "$t"           # must print 1
n=$(grep -n -F -x '## Appendix Z (not hashed)' "$t" | cut -d: -f1)
head -n $((n-1)) "$t" | wc -c                             # hashed byte count (dry-run control: 135481)
head -n $((n-1)) "$t" | sha256sum
rm -f "$t"
```

  Dry-run control on `<PRELOCK>`: 0, 1, 135481 and
  `66d1fc940532b7a9045b173ea8f155d199cbb349198bcf4a4fabf37e95508b08`.
- **9c. Same bytes.** `git rev-parse <H1 commit>:$f` equals the index blob id hashed in 9a, and
  `git show --stat --format= <H1 commit>` lists exactly the two paths.
- **9d. RT recompute on the commit (no push before PASS).** RT recomputes the hash with its own commands on
  `<H1 commit>:$f`, re-runs 7a and the row 1 check on that blob, re-checks rows 10 and 12-17 on that commit's blobs and
  row 24 against the commit-time rule, and appends PASS or FAIL to `rt-h1-recompute.md`. The PM checks the log line
  against the §23a template. Nobody pushes research/paper until this is PASS.
- **9e. H1 record (fixes M10 additions, minor 10).** After 9d PASS, research writes `h1-record/h1-record.md` (first line
  `Writer: research`) and commits it in the next commit. It holds:
  - the log line, exactly
    `H1 = sha256(git cat-file blob <commit>:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md, bytes [0, start of line "## Appendix Z (not hashed)")) = <64 lowercase hex>`;
  - the H1 commit id and committer time;
  - **beside the "manifest roots" copy (§144 O-R3):** the roots record's path, commit, blob id and blob sha256, and `L`;
    RT's 7a (3) result shows the copy and the blob agree;
  - the F16 table blob sha256 (rulings §136), the manifest blob sha256, and `<SCRIPTS>`;
  - `<PIN>`, the time it was taken, the lane end times and newest request-record commit times of 2a, and every earlier
    T_cut note with its reason (step 2 restart);
  - the file-time source (N-c): first-add committer time in `<PIN>`'s history;
  - the flag dispositions of 3d and 4a, the outside-list result of 4a item 4, and EL's N-b resolution if any;
  - the design-commit author list (b194-N1), the claim "the PM wrote no design text", and the shared-identity limit;
  - any voided seed draws with times and commitments, and limit N-a; the b178 §3 note N1;
  - **the latency mapping (§143, §145):** `latency_ms := wall_ms` of wire `event:"result"` rows only; the source path:line
    at each source commit from RT's 4f record; the definition "one non-streamed HTTP POST, timed from just before the
    adapter call to the last body byte, with no retries, failover, waits or redirects inside the timer"; and the caveat:
    client-side end to end, including DNS, TLS and JSON work, not server time and not time to first token. Or, under
    the §143 fallback, "latency_ms absent" with the reason;
  - **the reading of §21's field rule (4d):** selection (`event`, `id`, `model`), time-cut (`utc`) and latency-exclusion
    (`failed_before_sending`, `failure_kind`) reads are not published, enter no computed value, and remove no request
    from n (§144 O-R1, §145);
  - **the per-line time cut (§144 O-R2):** the rule (lines after T_cut left out; no-timestamp lines cut the file there);
    at H1, the count of listed files with any commit at or after T_cut at `<PIN>` (commit times only; expected 0 after
    step 2c check 4). A request dispatched at or before T_cut whose result line is later counts in n and effort but
    gives no output_tokens or latency value;
  - **disclosed limits:** the seed and page folders are readable by every session on this Windows account; the roots
    record inside the lock block carries local absolute paths (`C:/GIT/...`) as the script writes them; the roots
    script reads the `utc` field of outside-entry request lines (§144 precondition);
  - **post-H1 checks owed, recorded as a dated addendum to this record when EL runs the extraction, and carried into
    H2:** the extraction's `--model` equals row 7; its script blob sha256 equals row 4; its manifest sha256, `<PIN>` and
    T_cut equal this record; the lines left out and files affected by the time cut (§144 O-R2); the timeout-and-cancel
    count beside n and p50/p90/p99, and which percentiles are labelled "lower bound (timeouts excluded)" (§145). These
    counts are reported. F2 stays as design §11 fixes it.
- **Pass:** 9a-9d PASS; the H1 commit time is before the F0b-4 price receipt and before both writers' first inputs; the
  PM records "H1 done" with EST time in `pm-h1-log.md`. Then research/paper may be pushed.
- **Stop (H1 is not done):** CR byte present or Appendix Z line count not 1; RT's hash differs; any file other than the
  two named is in the H1 commit; any value differs from its source; an F0b-4 receipt or a writer input is found dated
  before the H1 commit. A change to any H1 cell after the H1 commit is a new design, never a fix.
- **Restart after a failed 9d.** A commit that fails 9d has no H1 log line, so it is not H1. It is not pushed. Research
  commits a restore of the placeholders (a new pre-lock commit whose design blob is `46374faf…` again) and re-runs steps
  6-9 from the same sources. The seed is not re-drawn and the model id is not re-read: rows 6, 7 and 8 are refilled from
  the same logs. The failed commit is listed in the H1 record.
- **After H1.** A seed void after H1 is not an H1 stop: per design §3.1 it is a deviation-log entry (§23b), the voided
  seed is never used for a dev brief, the §25 dev seed check is FAIL, and H1 stays done.

## 10. Script interface (fixes M-d): at `77e2c7ff7`, and what is pending

Common to all three: run with `python -I <full path>` from the detached worktree at `<SCRIPTS>` (step 3); each refuses
to run when its file differs from its blob at that worktree's HEAD, and its own hash is the blob's sha256; holdout
folders are skipped by name; MidiGenesis-out is read only at `<PIN>` through git, never a working tree.

| Item | At `77e2c7ff7` | Required | Status |
|---|---|---|---|
| Roots arguments | `--repo DIR --rev SHA --lanes FILE --t-cut T --out FILE` | same | matches |
| Roots line 1 | `manifest roots (EL roots record, ...)` | `Writer: EL` | **pending engineering sha** |
| Roots late files | counted in the basis line only | each listed, `flag: LATE <path> (first added <time>)` | **pending engineering sha** |
| Roots outside MG folders | `only_if_records_before` from record `utc` lines, else class (d) with a flag (§144) | same | matches (`14cd83d53`) |
| Roots docstring | says the lock field holds the sha256 | the byte copy (§144 O-R3) | wording only; this runbook governs; fix optional |
| Manifest arguments | `--repo DIR --rev SHA --roots-repo DIR --roots REV:PATH --t-cut T --out FILE` | same | matches |
| Manifest header | line 1 `Writer: EL. G1 profile manifest ...` (plus ` INVALID` on a problem); script blob sha256; roots `REV:PATH`, local repository path and blob sha256; output repository path and pinned commit; file-time source; T_cut; roots; listed, late and problem counts | same (script path and commit are tied to the blob sha256 by row 3 and the script record) | matches |
| Manifest rows | `<sha256>  <first-add time, UTC, YYYY-MM-DDTHH:MM:SSZ>  <path>`, sorted by path | same | matches |
| Manifest late files | counted only | listed by path (as roots) | **pending engineering sha** |
| Extraction arguments | `--repo DIR --manifest FILE --model ID --out FILE`; pin and T_cut taken from the manifest header | plus `--t-cut T` that must equal the header (lead's item) | **pending engineering sha** |
| Extraction manifest read | working file opened and hashed | blob bytes (`REV:PATH`), or working file under the `h1-record/** eol=lf` line | **pending engineering sha** (M-b) |
| Extraction time cut | per line on `utc`; no-timestamp cut; counts logged | same, and a `utc` without offset counts as unreadable | **pending engineering sha** (no-offset case only) |
| Extraction fields | as 4d item 1 | same | matches |
| Extraction latency | `latency_ms := wall_ms` of result rows, §145 exclusions, timeout-and-cancel count and labels | same; source line listed for every 4f commit | **pending engineering sha** (source list) |
| Extraction effort null | counted as `None` | counted as `absent` | **pending engineering sha** (minor 7) |
| Extraction log | script sha, manifest sha, model, fields, time cut, mapping | plus `<PIN>` | **pending engineering sha** |
| Exit codes, all three | self-check and bad `--t-cut` exit with 1 via a message | 2 (usage) | **pending engineering sha** (minor 3; until then read the message, 3e) |
| `.gitattributes` | `scripts/experiments/study400/** text eol=lf` | plus `docs/lab/research-review-audit/agents-1210b/h1-record/** text eol=lf` | **pending engineering sha** (P8) |
| Reachable from main | `77e2c7ff7` not an ancestor of origin/main | ancestor (P7) | **pending** (lead's gate merge) |

## 11. Open items for research

None is open from v2: O-R1 is ruled by §144 O-R1 and §145, O-R2 by §144 O-R2, O-R3 by §144 O-R3, and P9/P10 of v2 by §144
and §143-§145. Two choices stay with research and have conservative defaults that apply unless research rules before
the step named: (1) a partial latency scope if 4f fails for one source commit (default: latency "absent", 4f); (2)
whether "more than 1% of the latency rows" (§145) counts the timeout and cancel rows in the denominator. The tip divides
by kept rows plus those rows, and its fixture names "1 timeout of 22 latency rows"; the H1 record states this reading
(default: as the tip, before step 4d).

## 12. Disposition of the 21 items of `check-h1-runbook-v2.md`

| Item | Sev. | Disposition | Where |
|---|---|---|---|
| B-1 §144 O-R3 not applied | B | Fixed: row 1 = the whole roots-record blob, byte for byte, after `manifest roots: `, without its final LF; its blob sha256 beside it in the H1 record; copy-safety checks; counts re-derived with `L`; RT checks both | 3b, 3c, row 1, 7a (3), 7a counts, 8, 9a, 9e; E4, R4 |
| B-2 no per-line T_cut | B | Fixed: per-line filter on `utc` and no-timestamp cut are in code (`14cd83d53`), T_cut from the manifest header; `--t-cut` cross-check and the no-offset case pending engineering sha; counts in the H1 record addendum | 4d item 3, §10, 9e; E3 |
| B-3 status fields read | B | Resolved by §145: `failed_before_sending` and `failure_kind` read on result rows only for the latency exclusions, never published; 4d names every allowed field and its use; the §21 reading is stated | 4d items 1-2, 9e; E3, R10 |
| B-4 §143 not applied | B | Fixed: RT check 4f before H1 at every source commit of a listed binary; trace committed (P10); mapping, path:line, definition and caveat in 9e; fallback stated | P10, 3a item 4, 4f, 9e; E9, R12 |
| M-a late lane records | M | Fixed: lanes' last record commits logged before T_cut; pin check 4; late files flagged (pending) and a stop with a mechanical T_cut restart | 2a, 2b, 2c, 3b item 4, 3d, 4b; E8 |
| M-b manifest working file | M | Fixed by requirement: blob read or `h1-record/** eol=lf` before any record commit (pending engineering sha); CRLF case in dry runs | P8, 4d item 6, §10; E3, E7 |
| M-c design staged across commits | M | Fixed: fill blobs via `git hash-object -w`, nothing staged until 9a; interim commits path-limited and checked | §0, 6, 7, 8, 9a; R13 |
| M-d interface mismatch | M | Fixed: §10 matches `77e2c7ff7` item by item; differences marked pending engineering sha | §10, 3b, 3e, 4d |
| M-e seed not strictly last | M | Fixed: model id read once, before the draw, at most 3 h old at the draw; no re-read after the draw; any post-draw value change voids seed 1 | 5, 8, 9 restart |
| M-f shell not named | M | Fixed: every command names its shell; hashing only in Git Bash; PowerShell only for the seed draw | §0, every step |
| 1 P9 record date | m | Fixed: §144 rule in `rc1_lanes.json` (P9); RT 4a item 4 uses the script's record-date note, with commit date as cross-check | P9, 4a item 4; R1 |
| 2 P7 fails today | m | Kept as a precondition; noted as failing at `77e2c7ff7` pending the lead's merge | P7 |
| 3 exit codes | m | Pending engineering sha; until then the message decides (3e) | 3e, §10 |
| 4 rev-list sees local refs | m | Fixed: `git fetch --all --no-tags` before 2a and 2c | 2a, 2c |
| 5 whole-tree ls-tree | m | Recorded: in-memory name listing with holdout skip, no holdout path printed, under the standing rule; people list per folder | §0, 4b |
| 6 relative script path | m | Fixed: detached worktree at `<SCRIPTS>`, full paths | 3, 5 |
| 7 effort null | m | Pending engineering sha: null counted as "absent" | 4d item 4, §10; E3 |
| 8 lane-log reading | m | Fixed: RT's 4a record states the reading (PM's extract) | §0, 4a item 2 |
| 9 checklist stale | m | Fixed in `dry-run-checklist-v3.md` (E3, E4, R4, R10 rewritten; E9, R12, R13 added) | checklist v3 |
| 10 9e missing §143/§144 items | m | Fixed: mapping, caveat, field reading, time-cut rule and counts, timeout counts | 9e |
| 11 roots printout eol claim | m | Fixed: the printout is not used; the blob is hashed; `h1-record/** eol=lf` required (pending) | 3b, P8 |

Counts: 21 of 21 dispositioned (B 4, M 6, m 11). Fixed or resolved by runbook text: 15. Fixed with engineering changes
marked pending engineering sha, checked by P7 and 4d: 4 (M-b, minors 3, 7, 11; B-2 partly). Kept as a precondition that
fails until the lead's merge: 1 (minor 2). Recorded under the standing rule: 1 (minor 5).
