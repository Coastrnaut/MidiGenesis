# H1 staging: runbook for the H1 step of design v7.1

**Status: staged.** Doc-only, 2026-12-10 (EST), outcome-blind. This runbook adds no design rule: where a step needs a
choice the design does not make, it is marked **(staging default)** and the actor may change it, saying so in its
record. The design governs: `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` (blob
`46374fafe68b6c83a46a948d3bb824d74992b3fe`, pre-lock hash `66d1fc940532b7a9045b173ea8f155d199cbb349198bcf4a4fabf37e95508b08`),
with `b195-h1-registration-v8.md`, `b197-v7.1-readiness.md` (notes N-a, N-b, N-c) and `b178/h1-lock-values-v2.md`.

Inputs read (git blobs at research/paper `63619cf774c4ca6fdbbeebdabdb85696f0f8b87d`; sha256 over the blob bytes):

| Path (under `docs/lab/research-review-audit/agents-1210b/`) | git blob id | sha256 |
|---|---|---|
| `b105/part-1-design-v7.1.md` | `46374fafe68b6c83a46a948d3bb824d74992b3fe` | `4e378387e3a878bd21c35b83691baa3332775a2b2d4b592cc8352683f47b57c6` |
| `b105/part-1-v7.1-changes.md` | `a731e5b2b153a6eb6c990dc509298918bc91a776` | `46a8d0dc3116264282c9e0dfb1ad75c11f02c220d2b79b485144adc28a81ef0a` |
| `b195-h1-registration-v8.md` | `47247cbe539d997db7f761c9c96974c145fbf620` | `eefdb751562ce5307ff967c47486e8ef19a2b3f25ba4d8c93f1443ddcbab8eb9` |
| `b197-v7.1-readiness.md` | `660bc87b8409d8fbc17b314735521e4611811a9e` | `02e936a276b239db523930bcd257d820f4a596dc9494009418c602ea8df7cdbd` |
| `b178/h1-lock-values-v2.md` | `41904de2ace0680825e2a88c514fa64bbbedd52d` | `bfa6e03a07c51f42790abc9cb97de94cc972d1698ef18579c9a5c6f30b3d5996` |

## 0. Ground rules for the whole step

- **Single session.** The step runs in one sitting after the owner's word, steps 1-8 in order. A step's records are
  committed before the next step that depends on them starts. Times are EST (`TZ=EST5EDT date "+%Y-%m-%d %H:%M:%S EST"`
  in Git Bash; never `TZ=America/New_York`).
- **Actors** (design §26): PM; EL engineering lead; RT red team; ST statistics reviewer (a fresh session); CU custodian
  (a fresh session); research (grammar writer, design writer and H1 committer). RT never checks anything it wrote.
- **Record folder (staging default):** `docs/lab/research-review-audit/agents-1210b/h1-record/` on research/paper. Each
  record names its writer in its first line. A session that may not commit on research/paper hands its file to
  research, which commits it unchanged and names the writer in the commit message. One shared git identity means the
  author field does not tell sessions apart (design §25, b194-N1); the writer line and the logs carry that.
- **Private folder (staging default):** `C:/MG-private/h1/`, outside every git repository (check: `git -C
  C:/MG-private/h1 rev-parse` must fail) and outside any synced folder. It holds the seed and the saved models page.
- **Hard limits:** no record content of any RC1 request file is read by anyone in this step (paths, sizes, times and
  sha256 only); no paid call; no build; no path containing "holdout" is listed or searched; the H1 commit happens
  before the F0b-4 price receipt and before the first input of the evaluation writer and of DW.
- **Global stop:** any step's stop condition halts the whole step. The PM records the stop (time, step, reason) in
  `h1-record/h1-stop-log.md` and reports to the owner. Nothing after the stop runs until the cause is fixed and the
  failed step is re-run from its start.

## Preconditions (checked by the PM before step 1)

| # | Check | Pass |
|---|---|---|
| P1 | Owner's word to start H1 recorded verbatim with EST time | line in `h1-record/pm-h1-log.md` |
| P2 | Owner-words record unchanged: last commit touching `b136-h1-literals.md` is `0da9bbdac93c5c72815257733042b18239bcd638` (2026-12-10 18:49:23 EST) | `git log -1 --format=%H -- <path>` equals it; else research re-reads the five OS lines from the new commit |
| P3 | Design blob for `part-1-design-v7.1.md` at research/paper HEAD = `46374faf...` | `git rev-parse HEAD:<path>` |
| P4 | No F0b-4 price receipt, no evaluation-writer input and no DW input exists | PM states it in `pm-h1-log.md` from the lane and receipt indexes (no content read) |
| P5 | Dry-run checklist `h1-staging/dry-run-checklist.md` done for EL and RT | each item marked done with its record path |
| P6 | Grammar open item O-1 closed (frozen F16 table path and hash in the grammar's input log) | grammar §0 lists it; else stop before step 4c |

## Step 1. PM starts the ST and custodian sessions

- **Actor:** PM. **Input:** the last pre-lock commit id on research/paper whose design blob is `46374faf...` (call it
  `<PRELOCK>`).
- **1a. ST start message, exact template.** The message holds only the design path at `<PRELOCK>`, the §22 section
  list and the b103 and b113 comparison file paths (design §22, b183-G2). The PM adds nothing else. Bytes = the three
  lines below, UTF-8, each ending with one LF, with `<PRELOCK>` replaced by the 40-character commit id:

```
Design: docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md at commit <PRELOCK>
Sections: §9, §13, §14, §14.1; §3, §3.1; §4-§8; §16-§18; §12, §21
Comparison files at the same commit: docs/lab/research-review-audit/agents-1210b/b103/dstar_r12.py; docs/lab/research-review-audit/agents-1210b/b113/st_check.py
```

  sha256 of the unfilled template bytes (placeholder kept, for the dry run only): `4a1c4e66c325961e1190b6203bba990c2c145269025e58157622edd7624726c3` (3 lines, each ending LF).
  The PM saves the filled message as `h1-record/st-start-message.txt` (LF, no other bytes), computes its sha256
  (`sha256sum h1-record/st-start-message.txt`), sends exactly those bytes as ST's first message, and logs in ST's access
  log and in `h1-record/pm-session-starts.md`: EST start time, ST session id, message sha256.
- **1b. Custodian.** The PM starts a fresh custodian session for this job only (design §23 L3) and logs its EST start
  time and session id in `pm-session-starts.md`. The design fixes no start-message text for CU; the PM logs the sha256
  of whatever it sends.
- **1c. ST review.** ST reads the design at `<PRELOCK>` and writes comments; research writes one disposition per
  comment; the PM passes files both ways (no design writer contacts ST). Output: `h1-record/st-review-and-dispositions.md`,
  committed only in the H1 commit (step 8).
- **Pass:** ST start time > 2026-12-10 18:49:23 EST (owner-words commit); message sha256 logged; message file has 3
  lines and no CR; ST session is not any session that wrote design text, b113 or b126 (OS-3); every ST comment has a
  disposition.
- **Stop:** a disposition changes design text (design §22: a new draft before H1, so a new path, pre-lock hash and
  non-writer check; this runbook restarts from step 1 on the new path); ST is not fresh; the PM's message differs from
  the template beyond `<PRELOCK>`; either session cannot be started (CU: owner fallback is a deviation entry, OS-4).

## Step 2. PM draws the dev seed

- **Actor:** PM. **Input:** none (the operating system's cryptographic random source).
- **Command (PowerShell, one line; prints only the time and the commitment, never the bytes):**

```
$p='C:\MG-private\h1\dev-seed-1.bin'; if (Test-Path $p) { throw 'seed file exists: stop' }; $b=New-Object byte[] 32; [System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($b); [System.IO.File]::WriteAllBytes($p,$b); $t=[System.TimeZoneInfo]::ConvertTimeBySystemTimeZoneId([DateTime]::UtcNow,'Eastern Standard Time').ToString('yyyy-MM-dd HH:mm:ss'); "draw 1 | $t EST | size $((Get-Item $p).Length) bytes | sha256(raw bytes) $((Get-FileHash -Algorithm SHA256 $p).Hash.ToLower())"
```

- **Output:** the seed file `C:/MG-private/h1/dev-seed-1.bin` (outside git, shown to nobody before DW starts, design
  §3.1) and the seed log `h1-record/pm-seed-log-1.md` holding exactly one entry: the printed line, copied as printed.
  The commitment is the sha256 over the 32 raw bytes (Get-FileHash reads the file bytes); a hash of hex text is never
  used (b194-N2).
- **Pass:** log 1 has exactly 1 draw entry; size 32 bytes; commitment is 64 lowercase hex; log committed before H1.
- **Void and replacement (b194-N3; b197 N-a; one replacement only):** any second run that creates seed bytes, for any
  reason (including a lost or unreadable seed file), voids seed 1. The PM records the void in log 1 (both draw times and
  commitments), then makes **one** replacement draw with the same command, path `dev-seed-2.bin`, label `draw 1`, in a
  new log `h1-record/pm-seed-log-2.md`. Both voided entries go into the H1 record (step 8).
- **Stop:** a void in log 2 (a second void overall) **parks H1**: no third draw; the PM reports to the owner. Also stop
  if the folder is inside a git repository, the file is not 32 bytes, or the command printed the bytes.
- **Disclosed limit (N-a), stated in the H1 record:** draws not logged are not detectable; the log makes logged draws
  visible and voids them.

## Step 3. T_cut, EL's roots record and the manifest script run

- **3a. T_cut. Actor:** research. Research fixes T_cut, an EST time already past, in `h1-record/t-cut-note.md` and
  commits it before EL starts 3b. Research reads no listing of RC1 files before choosing (staging default: T_cut = the
  start of the minute in which research writes the note). **Pass:** T_cut < note commit time.
- **3b. Time source (N-c). Actor:** EL. Git stores no file times, and a fresh checkout gives every file the checkout
  time, which would put every file after T_cut. EL declares one file-time source in the roots record and uses it in the
  manifest script; RT and the later extraction use the same one. Staging default: the committer time of the commit
  that first added the file at its path on the lane's branch (`git log --diff-filter=A --format=%cI -- <path>`, the
  oldest entry). If EL uses filesystem modified times instead, the record names the checkout path, its HEAD commit and
  states the files were written there and never re-checked-out.
- **3c. Roots record. Actor:** EL. **Input:** design §21 item 1 roots rule; the 7A key mapping; each key's lane log
  (lane names and record directories only). **Output:** `h1-record/el-roots-record.md`, containing:
  1. one row per class in the order (a) key ring's lane, (b) lane O, (c) lane P1, (d) every further exploratory lane
     under 7A, one class per lane (each with its same-cell reruns);
  2. for each class, the lane record that names its directory, and **every directory on that lane's branch that holds
     committed request-record files of the class with file time < T_cut**, with file counts (N-b);
  3. the class's root: the one directory if there is one; if there are several, EL's stated resolution (N-b; one
     example is the lowest common directory, valid only if it holds no other lane's records); "none" if no file;
  4. the declared file-time source (3b);
  5. one line headed `Lock value:` holding the list of (class, root) pairs in the order (a)-(d) on a single line; this
     line is what research copies byte for byte.
- **3d. Manifest script run. Actor:** EL. **Input:** the committed manifest script (its record
  `h1-record/el-script-record.md` names EL as writer, the script path, commit and sha256, and the extraction script's
  path, commit and sha256), the roots, T_cut. **Output:** `h1-record/manifest-pre-h1.tsv` (path, size, sha256, file
  time; sorted by path) and its sha256 in the script record. The extraction script is **not** run on real data before
  H1 (its hash is in H1 before it runs).
- **Pass:** roots record and script record committed before step 4; every class (a)-(d) has one row; the `Lock value:`
  line is one line; two manifest runs give byte-equal output.
- **Stop:** a lane cannot be put in exactly one class; a lane's records cannot be located from lane records alone
  (no content reading allowed); the manifest script reads anything but paths, sizes, bytes for hashing and the declared
  file time.

## Step 4. RT checks (all dated before H1)

- **Actor:** RT, who wrote none of: the roots record, the manifest script, the extraction script, the grammar.
- **4a. Roots completeness** (design §21 item 1, §25 Timing b194-C1). **Input:** the 7A key mapping, each key's lane log,
  the roots record, the branches (paths and counts only). **Output:** `h1-record/rt-roots-completeness.md`: every RC1
  lane found, its class, and three counts. **Pass iff** lanes with no class = 0, lanes with more than one class = 0,
  committed request-record files with file time < T_cut outside their class's root = 0; the record names the file-time
  source and the checkout or commit used for it, equal to EL's (N-c); classes in order (a)-(d); root "none" only where
  the count is 0.
- **4b. Manifest script** (b183-G5). **Output:** `h1-record/rt-manifest-script-check.md`. **Pass iff** RT's own listing
  of every file under the roots with file time < T_cut equals `manifest-pre-h1.tsv` (same paths, same sha256), the
  script holds no hand-picked path or exclusion list, and its sha256 equals the script record.
- **4c. Grammar** (b183-G1). **Input:** `h1-staging/grammar.md` (final version), design §3.1, §4, the frozen F16 table.
  **Output:** `h1-record/rt-grammar-check.md`. **Pass iff** the grammar's input log names research as writer and lists
  only the F16 table, the originality rules and §4 (0 unlisted inputs; RT rules on the grammar's exposure note), every
  rule traces to §4, the F16 table or the originality rules, the grammar adds no hard requirement, its test vector
  recomputes, and its open items O-1..O-3 are closed or accepted in writing by RT.
- **Stop:** any FAIL. 4a and 4b FAIL go back to EL, 4c FAIL to research; the item is fixed and RT checks it again,
  all before H1. A second FAIL on the same item stops the step for the PM to report.

## Step 5. EL reads the model id

- **Actor:** EL (not RT, not PM; design §23 L6, b183-G6). **Input:** the provider's published models overview page.
- **Output:** saved page `C:/MG-private/h1/el/models-overview.html` (raw bytes as received, read-only afterwards) and
  `h1-record/el-model-id-read.md`: URL, EST read time, sha256 of the saved file, the newest Opus id on the page and
  where on the page it appears. Done as close to the H1 commit as the remaining steps allow.
- **Pass:** RT and PM each open the saved file, recompute its sha256 (equal), and find the same newest Opus id.
- **Stop:** page unreachable; the page names no single newest Opus id; RT or PM read a different id. The H1 commit is
  not made on a guessed id.

## Step 6. Research fills the lock block, each value from its named source only

- **Actor:** research. **Input:** the sources below. **Output:** a filled working copy of the design (not committed
  until step 8) and `h1-record/h1-fill-worksheet.md` listing each value with its source path, commit and the exact
  bytes copied. Research copies; it chooses nothing except T_cut (already fixed in 3a).

| # | Lock-block field | Source (only) | Filled by | Checked by |
|---|---|---|---|---|
| 1 | manifest roots | `el-roots-record.md` `Lock value:` line, byte for byte | research | RT (byte-equal), PM |
| 2 | T_cut | `t-cut-note.md` | research | RT (T_cut < H1 timestamp, equal to manifest log), PM |
| 3 | manifest-script hash | sha256 of the manifest script's git blob, path and commit from `el-script-record.md` | research | RT recompute, PM |
| 4 | extraction-script hash | sha256 of the extraction script's git blob, as above | research | RT recompute, PM |
| 5 | grammar hash | sha256 of the git blob of `h1-staging/grammar.md` (version RT passed in 4c) | research | RT recompute, PM |
| 6 | dev seed commitment hash | the one draw entry of the seed log in use (log 1, or log 2 after a void) | research | RT (PM made it; CU checks at H2) |
| 7 | model id | `el-model-id-read.md` | research | RT and PM against the saved page |
| 8 | models-overview page hash and EST time | `el-model-id-read.md` | research | RT and PM recompute the sha256 |
| 9 | statistics reviewer session id | ST access log / `pm-session-starts.md` | research | RT (PM started it) |
| 10 | statistics review file hash | sha256 of the git blob of `st-review-and-dispositions.md` in the H1 commit | research | RT recompute, PM |
| 11 | custodian session id | `pm-session-starts.md` | research | RT (PM started it) |
| 12 | q9-rule hash | sha256 of git blob `q9-q11/q9-rule-v3.md` at the H1 commit (staged: `473dfbe7a8e62ef252178e310012cee71a9fe051f857a3b504c3ad64f4c559e1`) | research | RT, PM |
| 13 | q9-cases hash | `q9-q11/q9-cases-v3.md` (staged: `c0aea65edc92352080a52e90148402dfce2847aa35ed958142d98dbe1cb3d1fe`) | research | RT, PM |
| 14 | q10-rule hash | `q9-q11/q10-rule-v2.md` (staged: `01ad3410ab8058f9ff618e9e42df12848422c3bb3e2080fc192f0a021609cdf3`) | research | RT, PM |
| 15 | q10-cases hash | `q9-q11/q10-cases-v2.md` (staged: `fdf8cb3a5a8de0cf87eca7506318e5df2fbd14e90db223363e20ce2da8107263`) | research | RT, PM |
| 16 | q11-rule hash | `q9-q11/q11-rule-v2.md` (staged: `e11ad88baadd4e4548de24c03c923ef649cb4e0a7f51dbd7328e43658b8e15a5`) | research | RT, PM |
| 17 | q11-cases hash | `q9-q11/q11-cases-v2.md` (staged: `3d8f29c9d6364c46ac1d249bfa8e1a868e4a54038b6f9e311cbe0a97bbd0b827`) | research | RT, PM |
| 18 | OS-5 owner words | the line of `b136-h1-literals.md` at the record commit that begins `OS-5 =` (staged at line 69) | research | RT, PM (whole line, byte-equal) |
| 19 | OS-6 owner words | line beginning `OS-6 =` (line 70) | research | RT, PM |
| 20 | OS-7 owner words | line beginning `OS-7 =` (line 71) | research | RT, PM |
| 21 | OS-8 owner words | line beginning `OS-8 =` (line 72) | research | RT, PM |
| 22 | OS-9 owner words | line beginning `OS-9 =` (line 73) | research | RT, PM |
| 23 | owner-words record (path and commit) | `docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md` at the last commit touching it (staged: `0da9bbdac93c5c72815257733042b18239bcd638`) | research | RT, PM (commit time < H1 timestamp) |
| 24 | H1 timestamp (EST) | the EST time research writes just before the H1 commit (step 8) | research | RT, PM (commit time rule, step 8) |

The full staged hashes for rows 12-17 are in `b178/h1-lock-values-v2.md` §1 and were recomputed at `63619cf77`; they
are recomputed again on the H1 commit.

- **Pass:** 24 values filled; every value traces to one row of the worksheet; nothing outside the 23 lock-block lines
  changed in the working copy.
- **Stop:** a source is missing or not committed; a source changed since its check (re-run that check); any value
  would need research's judgement.

## Step 7. RT recomputes, PM checks

- **Actors:** RT, then PM. **Input:** the filled working copy, the worksheet, every source.
- **Output:** `h1-record/rt-h1-recompute.md` (24 of 24 recomputed from sources, b183-G4) and `h1-record/pm-h1-check.md`
  (each value the PM did not make: all except rows 6, 9 and 11).
- **Pass:** RT 24/24 equal; PM all checked values equal; working copy has 0 CR bytes, exactly one line
  `## Appendix Z (not hashed)`, 0 `⟨LOCK⟩` inside the lock block and 22 `⟨LOCK⟩` elsewhere (46 before the fill, 24 in
  the block); diff against `<PRELOCK>` above Appendix Z changes exactly the 23 lock-block lines.
- **Stop:** any mismatch (back to step 6 for that value, then step 7 again).

## Step 8. The H1 commit, its hash, and the H1 record

- **Actor:** research (H1 committer, b183-G4).
- **8a. Commit.** Research writes the EST time into field 24, then at once commits the design file and
  `h1-record/st-review-and-dispositions.md`, and nothing else, with no AI attribution. **Commit-time rule (staging
  default):** field 24 <= the commit's committer time <= field 24 + 15 minutes; research writes field 24 and runs `git commit` in one command line, so the gap is seconds.
  If the rule fails anyway, stop: the PM records it and decides the restart, and the failed commit is listed in the H1 record.
- **8b. Hash rule (design §23a byte rule).** Bytes = the git blob of the design path at the H1 commit, from byte 0 up to
  and excluding the first byte of the line `## Appendix Z (not hashed)`. Git Bash:

```
c=<H1 commit>; f=docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md
git cat-file blob "$c:$f" > /tmp/h1.blob
tr -cd '\r' < /tmp/h1.blob | wc -c                 # CR bytes: must print 0
grep -c -F -x '## Appendix Z (not hashed)' /tmp/h1.blob   # must print 1
n=$(grep -n -F -x '## Appendix Z (not hashed)' /tmp/h1.blob | cut -d: -f1)
head -n $((n-1)) /tmp/h1.blob | sha256sum
```

  Dry-run control: on `<PRELOCK>` this prints `66d1fc940532b7a9045b173ea8f155d199cbb349198bcf4a4fabf37e95508b08`
  (135,481 bytes).
- **8c. H1 record.** Research writes `h1-record/h1-record.md` and commits it in the next commit. It holds: the log line,
  exactly
  `H1 = sha256(git cat-file blob <commit>:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md, bytes [0, start of line "## Appendix Z (not hashed)")) = <64 lowercase hex>`;
  the commit id and committer time; the list of every commit from v6 to the H1 commit touching
  `b105/part-1-design-v*.md` with id, author, committer and first-parent membership of research/paper, and the claim
  "the PM wrote no design text" against that list and ST's access log, with the shared-git-identity limit (b194-N1);
  any voided seed draws with times and commitments and the N-a limit; EL's N-b resolution if any; the N-c file-time
  source; the b178 §3 note N1 (q9 files say "design v6.8", read as the design that names them).
- **8d. Recompute.** RT recomputes the hash independently (own commands) and appends PASS or FAIL to
  `rt-h1-recompute.md`; the PM checks the log line string against the §23a template.
- **Pass:** RT's hash equals the log line; the H1 commit time is before the F0b-4 price receipt and before both writers'
  first inputs; the PM records "H1 done" with EST time in `pm-h1-log.md`.
- **Stop (and H1 is not done):** CR byte present or Appendix Z line count not 1; RT's hash differs; any file other than
  the two named is in the H1 commit; any value differs from its source; an F0b-4 receipt or a writer input is found
  dated before the H1 commit; a seed void after this point (then it is a deviation-log entry and the §25 dev seed check
  is FAIL, design §3.1). A change to any H1 cell after the commit is a new design, never a fix.
