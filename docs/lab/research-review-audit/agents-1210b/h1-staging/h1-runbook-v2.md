# H1 staging: runbook for the H1 step of design v7.1, version 2

Writer: research (doc-only runbook writer; this session wrote neither version 1 of this runbook nor its red team).
**Status: staged.** Written 2026-12-10/11 (EST), doc-only, outcome-blind. LF line ends, UTF-8.

**Version 2** replaces `h1-staging/h1-runbook.md` (version 1, blob `956fe9bd0043400c3d4a0473f4eb5c65e8943ea2`), which
stays as a record. It fixes all 31 findings of the red team `h1-staging/redteam-h1-runbook.md` (blob
`adbfb7eff4fc410cbe8223707b2ff188b6cd66eb`: 5 blockers B1-B5, 12 majors M1-M12, 14 minors m1-m14) as ruled in
`docs/lab/research-review-audit/rulings-2026-12-10.md` §142 (blob `fb7c05f98e229f4cdc85982a821d476ff35d33a9`). Section 11
gives the disposition of each finding. The companion is `h1-staging/dry-run-checklist-v2.md`.

**Governing texts.** Design `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` (blob
`46374fafe68b6c83a46a948d3bb824d74992b3fe`, pre-lock hash `66d1fc940532b7a9045b173ea8f155d199cbb349198bcf4a4fabf37e95508b08`),
`b195-h1-registration-v8.md`, `b197-v7.1-readiness.md` (notes N-a, N-b, N-c), `b178/h1-lock-values-v2.md`, and rulings
§134-§142. Where this runbook and the design differ, the design governs and the step stops.

**Engineering scripts.** `scripts/experiments/study400/` on `run/study400-prep` (read here at `ed5dc5b4e`, not run).
Rulings §142 B1, B2, B3 and B5 change them. This runbook describes the interface **as §142 requires it**, not the code
read at `ed5dc5b4e`. Section 10 lists that interface; EL's script record (step 3) must show each item before step 4.

**Binding rules (fixes M9).** Version 1 let an actor change any "staging default". Version 2 has no staging defaults.
Every rule here is binding. A change needs a research ruling dated before the step it changes, and the step's record
cites it.

## 0. Ground rules for the whole step

- **Order.** Steps 1-9 run in order. A step's records are committed before any later step that reads them starts.
  Times are EST. In Git Bash: `TZ=EST5EDT date "+%Y-%m-%d %H:%M:%S EST"` (never `TZ=America/New_York`).
- **Actors** (design §26): PM; EL engineering lead; RT red team; ST statistics reviewer (fresh session); CU custodian
  (fresh session); research (grammar writer, design writer and H1 committer). RT never checks anything it wrote.
- **Record folder:** `docs/lab/research-review-audit/agents-1210b/h1-record/` on research/paper. **The first line of every
  record names its writer** (`Writer: <actor>`). A session that may not commit on research/paper hands its file to
  research, which commits it unchanged and names the writer in the commit message. One shared git identity means the
  author field does not tell sessions apart (design §25, b194-N1); the writer line and the logs carry that.
- **Hashing (fixes B2, M8; rulings §142 B2).** Every hash of a file that git tracks is the lowercase hex sha256 of its
  **git blob bytes**: `git cat-file blob <commit>:<path> | sha256sum` for a committed file, or
  `git cat-file blob :<path> | sha256sum` for the **staged copy** (the file's entry in the git index after `git add`).
  A hash of a working-tree file is never used, never recorded and never compared. Files outside git (the seed, the
  saved models page) are hashed over their raw bytes. CR counts, line counts and byte counts are taken on the same
  blob bytes. Temporary files are made with `mktemp`, never a fixed name.
- **Pre-lock commit (fixes m5).** `<PRELOCK>` means any research/paper commit whose design blob is
  `46374fafe68b6c83a46a948d3bb824d74992b3fe`. Every check compares blobs, not commit ids, so a record commit that lands
  in between changes nothing.
- **Private folders (fixes M6, m8).** First copy: `C:/MG-private/h1/`. Second copy: `C:/MG-private-2/h1/`. Both are
  outside every git repository (check: `git -C <folder> rev-parse` must fail) and outside any synced folder. They hold
  the seed (two copies) and the saved models page (first folder only). Disclosed limit, stated in the H1 record: every
  session on this Windows account can read these folders; no access control beyond the account is applied.
- **Hard limits.** Nobody reads the record content of any RC1 request file in this step (paths, sizes, commit times and
  sha256 only). No paid call, no build. No path containing "holdout" is listed or searched: every listing is per lane
  folder (`git ls-tree -r --name-only <pin> -- <folder>`), never the whole tree. The H1 commit comes before the F0b-4
  price receipt and before the first input of the evaluation writer and of DW.
- **Lane logs (fixes m11).** The PM extracts from each key's lane log only the list of lane names, their record folders
  and their end times, into `h1-record/pm-lane-list.md`. RT and EL read that list, never the lane logs.
- **No push of the H1 commit before PASS (rulings §142).** From the moment research makes the H1 commit until RT's
  recompute on that commit (step 9d) is PASS, nobody pushes research/paper. Pushes of record commits made before the
  H1 commit are allowed.
- **Global stop.** Any stop condition halts the whole step. The PM records the stop (time, step, reason) in
  `h1-record/h1-stop-log.md` and reports to the owner. Nothing after the stop runs until the cause is fixed and the
  failed step is re-run from its start. A restart never re-runs the seed draw (step 8); see step 8 for when a seed is
  void.

## Preconditions (checked by the PM before step 1, logged in `h1-record/pm-h1-log.md`)

| # | Check | Pass |
|---|---|---|
| P1 | Owner's go word recorded verbatim with EST time | line in `pm-h1-log.md` |
| P2 | Owner-words record unchanged: the last commit touching `b136-h1-literals.md` is `0da9bbdac93c5c72815257733042b18239bcd638` (2026-12-10 18:49:23 EST) | `git log -1 --format=%H -- <path>` equals it; else research re-reads the five OS lines from the new commit and RT re-checks them |
| P3 | Design blob of `part-1-design-v7.1.md` at research/paper HEAD = `46374fafe68b6c83a46a948d3bb824d74992b3fe` | `git rev-parse HEAD:<path>` |
| P4 | No F0b-4 price receipt, no evaluation-writer input and no DW input exists | PM states it from the lane and receipt indexes (no content read) |
| P5 | Dry-run checklist `h1-staging/dry-run-checklist-v2.md` done for EL and RT | each item marked done with its record path |
| P6 | Grammar and F16 table at the RT-checked bytes: blob of `h1-staging/grammar-v3.md` = `df56416bf5e74da89c139774f736e0f7cc2a4300` (sha256 `6ae567c4efb322a88501e477e8ad2abf241af090e38b4fba807fdd59ad0feafb`); blob of `h1-staging/f16-table-v2.md` = `2ea9a5bc82a1a1e1a21ada596f401d9ded508bac` (sha256 `749355c4c15761bdc2ef7699451767ada394848c43f6948e1cbcad5fc0b05a35`) | `git rev-parse HEAD:<path>` for both; a difference means a new RT grammar check in step 4c |
| P7 | Engineering's script changes for §142 B1, B2, B3 and B5 are committed, and the commit EL will cite is reachable from main (fixes M11): `git merge-base --is-ancestor <script commit> origin/main` succeeds | EL states the commit; PM runs the check |
| P8 | `.gitattributes` in that commit's tree has the line `scripts/experiments/study400/** text eol=lf` (fixes B2) | `git show <script commit>:.gitattributes` contains the line (fixed-string search) |
| P9 | The outside list of `rc1_lanes.json` is settled (fixes M3 ii): either a research ruling dated before step 3 extends §137 item 4 to `evidence/MG-286`, `evidence/MG-375` and `evidence/MG-642`, or EL has removed those three folders from the outside list (they are then classed by the §140 order) | PM cites the ruling or the commit |
| P10 | Extraction field list settled (B3; see open item O-R1 in section 12): a research ruling dated before step 4d states which line fields the extraction may read to find "every request of the study's model id" and whether the wire field `wall_ms` is read as `latency_ms`; without such a ruling the extraction reads only the three §21 names, and a quantity the wire logs lack is published as "absent" (§142 B3, §139 item 4) | PM cites the ruling, or logs "no ruling: §21 names only" |

## Step 1. PM starts the ST and custodian sessions

- **Actor:** PM. **Input:** a `<PRELOCK>` commit id (any research/paper commit whose design blob is `46374faf…`).
- **1a. ST start message, exact template.** The message holds only the design path at `<PRELOCK>`, the §22 section
  list and the b103 and b113 comparison file paths (design §22, b183-G2). The PM adds nothing else. Bytes = the three
  lines below, UTF-8, each ending with one LF, with `<PRELOCK>` replaced by the 40-character commit id:

```
Design: docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md at commit <PRELOCK>
Sections: §9, §13, §14, §14.1; §3, §3.1; §4-§8; §16-§18; §12, §21
Comparison files at the same commit: docs/lab/research-review-audit/agents-1210b/b103/dstar_r12.py; docs/lab/research-review-audit/agents-1210b/b113/st_check.py
```

  sha256 of the unfilled template bytes (placeholder kept; dry run only):
  `4a1c4e66c325961e1190b6203bba990c2c145269025e58157622edd7624726c3` (3 lines, each ending LF; recomputed for this
  version). The PM saves the filled message as `h1-record/st-start-message.txt`, commits it, and takes its sha256 from
  the committed blob. The PM sends exactly those bytes as ST's first message and logs in ST's access log and in
  `h1-record/pm-session-starts.md`: EST start time, ST session id, message sha256.
- **1b. ST's own copy (fixes m4).** ST saves its first message as it received it, as the first file of its session,
  and logs its sha256 there. **Match rule:** ST's bytes equal the PM's committed bytes, or equal them after adding one
  final LF. Any other difference is a stop.
- **1c. Session ids from two sources (fixes m3).** ST and CU each write their own session id as the first line of their
  first file (`Session id: <id>`). RT later compares that line with the id the PM logged in `pm-session-starts.md`.
- **1d. Custodian.** The PM starts a fresh custodian session for this job only (design §23 L3) and logs its EST start
  time and session id in `pm-session-starts.md`. The design fixes no start-message text for CU; the PM logs the sha256
  of what it sends.
- **1e. ST review.** ST reads the design at `<PRELOCK>` and writes comments; research writes one disposition per
  comment; the PM passes files both ways (no design writer contacts ST). Output:
  `h1-record/st-review-and-dispositions.md`, committed only in the H1 commit (step 9). **Loss guard (fixes m9):** on
  every receipt of a version of this file the PM saves a copy in `C:/MG-private/h1/st/` and logs its sha256 (raw
  bytes of the file as received) in `pm-h1-log.md`.
- **Pass:** ST start time > 2026-12-10 18:49:23 EST (owner-words commit); message sha256 logged by PM and by ST and
  matching under 1b; message blob has 3 lines and 0 CR bytes; ST session is not any session that wrote design text,
  b113 or b126 (OS-3); every ST comment has a disposition.
- **Stop:** a disposition changes design text (design §22: a new draft before H1, so a new path, pre-lock hash and
  non-writer check; this runbook restarts from step 1 on the new path); ST is not fresh; the message differs from the
  template beyond `<PRELOCK>`; either session cannot be started (CU: owner fallback is a deviation entry, OS-4).

## Step 2. T_cut and the pinned MidiGenesis-out commit

- **2a. Lanes ended (rulings §142 B5).** The PM records in `pm-h1-log.md`, from `pm-lane-list.md`, the EST end time of
  lane P1, lane P2 and every lane of the frozen ring (key 3, then key 5). The ring's lanes are listed by name. Step 2b
  does not start until all of them have ended. A lane that has not ended is a wait, not a stop.
- **2b. T_cut (fixes M9). Actor:** research. **Rule (binding):** T_cut = the start of the minute in which research
  writes `h1-record/t-cut-note.md`, written in exactly one string form: ISO 8601 with the EST offset,
  `YYYY-MM-DDTHH:MM:00-05:00` (for example `2026-12-11T03:00:00-05:00`). That string is used verbatim in the note, in
  every `--t-cut` argument and in the lock field. Research reads no listing of RC1 files before writing the note.
  Research commits the note at once. **Pass:** T_cut < note commit time; T_cut later than every end time of 2a.
- **2c. Pin. Actor:** EL. After the note commit, EL takes the commit id at the tip of the MidiGenesis-out branch that
  holds the lane records: `<PIN>` (40 hex). EL writes `h1-record/el-pin-record.md`: `Writer: EL`; `<PIN>`; the
  EST wall-clock time at which it was taken; the branch name; and three checks:
  1. pin taken after T_cut and after every end time of 2a (wall clock);
  2. every lane branch named in `pm-lane-list.md` is an ancestor of `<PIN>` (`git merge-base --is-ancestor`); and
  3. no commit with committer time before T_cut sits outside `<PIN>`'s history: `git rev-list --all --before=<T_cut>
     --not <PIN> | wc -l` prints 0 (commit ids only; no paths are listed).
  `<PIN>` is never moved afterwards. Steps 3, 4 and the later extraction read `<PIN>` only.
- **Stop:** any of the three checks fails; a ring lane, P1 or P2 restarts after its recorded end (new pin after it ends
  again, and a new T_cut note if T_cut is then earlier than that end).

## Step 3. EL's script record, roots record and manifest

- **Actor:** EL. **Inputs:** `pm-lane-list.md`, `rc1_lanes.json`, `<PIN>`, T_cut, the scripts at the script commit of P7.
- **3a. Script record:** `h1-record/el-script-record.md`, first line `Writer: EL`. It holds, for the manifest script,
  the extraction script and the roots script: path, script commit (reachable from main, P7), git blob id and sha256 of
  the blob. It also holds the eol check (fixes B2): `git ls-files --eol -- scripts/experiments/study400/` shows `i/lf`
  and `w/lf` and attribute `text eol=lf` for each script, and for each script the sha256 of the file that will run
  equals the sha256 of `git cat-file blob <script commit>:<path>`. It cites the fixture-test results of dry runs E1,
  E3, E4 and E7 at the same commit.
- **3b. Roots record (fixes B1, M4; rulings §142 B1, §137, §139-§141):** EL runs the roots script against `<PIN>` and
  commits its output as `h1-record/el-roots-record.txt`. Its first line names EL as writer. It holds:
  1. one line per class, in the order (a) frozen-binary class, (b) lane O, (c) lane P1, (d) each further lane, by the
     §140 order (first match wins) and §141 (the binary decides (a) outside lanes O and P1);
  2. for each class, every run folder with its committed request-record file count (N-b: never a parent folder), and
     the run-record field cited for its binary and key;
  3. "none" for a class with no file;
  4. the basis: `<PIN>`, T_cut verbatim, file-time source = "committer time of the first commit that added the path,
     in the history of `<PIN>`" (§135 N-c, §142 B5);
  5. every flag line (`UNLISTED LANE`, `BINARY NOT RECORDED`, `KEY NOT RECORDED`, `lane name <X>, frozen binary`).
  There is no one-line form. The lock value is the sha256 of this file's committed blob (row 1, step 6).
- **3c. Flags (fixes M4).** `BINARY NOT RECORDED` and `KEY NOT RECORDED` are accepted under §139 when the record lists the
  files searched. `lane name <X>, frozen binary` is accepted under §141. `UNLISTED LANE` stops step 3: EL names the lane
  in `rc1_lanes.json` (not H1-hashed), commits that, and re-runs 3b. Every remaining flag line gets a disposition in
  RT's 4a record.
- **3d. Manifest (fixes B1, B5, M2, m14):** EL runs the manifest script with `--rev <PIN>`, `--roots` = the committed
  `el-roots-record.txt`, `--t-cut` = the T_cut string, and commits the output as `h1-record/manifest-pre-h1.txt`. Format
  (section 10): `#` header lines (writer EL; script path, commit and blob sha256; `<PIN>`; file-time source; T_cut
  verbatim; roots record path, commit and blob sha256; counts), then one row per file, `<sha256>  <time>  <path>`,
  sorted by path, where sha256 is over the blob bytes at `<PIN>` and time is the first-add committer time. EL runs it
  twice. **Exit codes:** 0 = pass; 1 = INVALID (stop, back to EL); 2 = usage error (fix the command and run again; not a
  stop). EL records the manifest's committed blob sha256 in the script record.
- **3e.** The extraction script is not run on real data before H1. Its hash is in H1 before it runs.
- **Pass:** script, roots and manifest records committed before step 4; every class has one line; both manifest runs
  with the same `--rev` are byte-equal; exit 0; no `UNLISTED LANE` flag.
- **Stop:** a lane cannot be put in exactly one class; a lane's records cannot be found from `pm-lane-list.md` and lane
  records alone (no content reading allowed); a script reads anything but paths, commit times, run-record binary and
  key fields, and bytes for hashing; any script reads a working-tree file of MidiGenesis-out.

## Step 4. RT checks (all dated before H1)

- **Actor:** RT, who wrote none of the roots record, the scripts, the grammar or the F16 table.
- **4a. Roots completeness** (design §21 item 1, §25 Timing b194-C1). **Input:** `pm-lane-list.md`, the 7A key mapping,
  `el-roots-record.txt`, `<PIN>`. RT lists per lane folder only (`git ls-tree -r --name-only <PIN> -- <folder>`).
  **Output:** `h1-record/rt-roots-completeness.md` with:
  1. every RC1 lane found, its class, and three counts: lanes with no class, lanes with more than one class, committed
     request-record files with file time < T_cut outside their class's root;
  2. the file-time source and `<PIN>`, equal to EL's (N-c);
  3. **file names (fixes M3 i):** every committed file name under each lane folder at `<PIN>` (names only, no content),
     and a statement that no other file is a provider request log, or a flag naming it;
  4. **outside list (fixes M3 ii):** each outside folder with its count of request-record files and its newest commit
     date, each date before the freeze, and the P9 ruling or commit;
  5. a disposition for every flag line of 3c.
  **Pass iff** the three counts are 0; classes in order (a)-(d); root "none" only where the count is 0; every flag has a
  disposition; no unexplained request-log name; every outside date is before the freeze.
- **4b. Manifest** (b183-G5). **Output:** `h1-record/rt-manifest-script-check.md`. **Pass iff** RT's own listing under
  the roots at `<PIN>` with first-add committer time < T_cut equals `manifest-pre-h1.txt` in path, sha256 and time;
  the header's `<PIN>`, T_cut string and roots-record sha256 equal EL's records; the script holds no hand-picked path
  or exclusion list; and the script blob sha256 equals the script record. **Holdout note (fixes M12):** the scripts'
  skip of folders named `holdout` or `r6-holdout` is the standing safety rule of the project, not a hand selection;
  RT records it as such and checks it is the only skip.
- **4c. Grammar** (b183-G1; fixes B4). **Subject:** `h1-staging/grammar-v3.md`, not version 1. **Test (rulings §138
  C4):** the grammar's input log has two lists. The content list (F16 table, originality rules, design §4) is tested
  literally against "lists only the F16 table, the originality rules and §4". RT confirms that no process record adds
  an allowed value. **Record:** if the blobs of grammar-v3 and f16-table-v2 equal P6, RT cites the existing PASS record
  `h1-staging/rt-grammar-check.md` (commit `9b52cb69df90d80f84707b69e306ccc2262b65bd`, 2026-12-10 22:58 EST, PASS on
  `6ae567c4…` and `749355c4…`) in `h1-record/rt-grammar-check-h1.md`, with the two blob recomputes. If either blob
  differs, RT re-runs the full check into that file. The record also states: the nine cited source blobs of the F16
  table are equal at the candidate SHA (rulings §136 "candidate source"), O-1..O-3 closed or accepted in writing, and
  **O-4 noted under §136** (a disclosed glimpse of design text; no effect).
- **4d. Extraction source** (fixes B3; rulings §142 B3). **Output:** `h1-record/rt-extraction-source-check.md`. RT reads
  the extraction script blob at the script commit and lists every field it reads and every value it publishes.
  **Pass iff** fields read = {`output_tokens`, `latency_ms`, `effort`} plus only the request-finding fields a P10
  research ruling names; published values = n, p50/p90/p99 of `output_tokens` and of `latency_ms`, the count per effort
  value with "absent" counted, and the fallback only at n = 0; no other published value (no extra counts, no manifest
  header); a §21 quantity the wire logs lack is published as "absent"; no status, Q, lane or arm field is read. The run
  record the script writes beside the profile (script blob sha256, manifest blob sha256, `<PIN>`, T_cut, `--model`) is
  allowed: §25 Timing needs those to check the run.
- **4e. Script blobs** (fixes B2). In the same record as 4b, RT repeats the eol check of 3a with its own commands.
- **Stop:** any FAIL. 4a, 4b, 4d and 4e FAILs go back to EL, 4c FAIL to research; the item is fixed and RT checks it
  again, all before H1. A second FAIL on the same item stops the step for the PM to report.

## Step 5. EL reads the model id (fixes m1)

- **Actor:** EL (not RT, not PM; design §23 L6, b183-G6). **Command:** `python -I models_page.py --out-dir
  C:/MG-private/h1/el` (exit 0 saved and logged; 1 request failed, nothing logged as a read; 2 usage error). The script
  saves `models-overview-<stamp>-EST.html` and appends to `model-id-read.log`. EL then sets the saved page read-only.
- **Output:** `h1-record/el-model-id-read.md`, first line `Writer: EL`: URL, final URL after redirects, EST read time,
  saved file name, sha256 of the saved raw bytes, the newest Opus id on the page and where on the page it appears.
- **Freshness:** if more than 3 hours pass between the read time and the H1 commit, or if step 9 restarts, EL reads
  again and steps 6-7 re-run for rows 7 and 8 (the seed is not re-drawn; see step 8).
- **Pass:** RT and PM each open the saved file, recompute its sha256 (equal), and find the same newest Opus id.
- **Stop:** page unreachable; the page names no single newest Opus id; RT or PM read a different id.

## Step 6. Research fills 22 values into the staged copy

- **Actor:** research. Research copies; it chooses nothing (T_cut was fixed by rule in 2b).
- **What is filled now:** every row below except row 6 (seed, step 8) and row 24 (H1 timestamp, step 9). Research also
  stages `h1-record/st-review-and-dispositions.md` (final version) with `git add`, so row 10 is read from its index blob.
- **Then** `git add` the design file. The **staged copy** is now `git cat-file blob :<design path>`.
- **Output:** `h1-record/h1-fill-worksheet.md`: each value, its source path and commit (or "index blob" for row 10), and
  the exact bytes copied.

**Renderings (fixes m2).** Each value replaces the `⟨LOCK⟩` of its field and nothing else on the line changes.

| # | Lock-block field | Source (only) | Rendering | Checked by |
|---|---|---|---|---|
| 1 | manifest roots | blob of `h1-record/el-roots-record.txt` at its commit (§142 B1) | `<64 hex> (sha256 of git blob docs/lab/research-review-audit/agents-1210b/h1-record/el-roots-record.txt at <40-hex commit>)` | RT, PM recompute |
| 2 | T_cut | `t-cut-note.md` | the T_cut string, verbatim (`YYYY-MM-DDTHH:MM:00-05:00`) | RT (equal to the note and to both script headers; < H1 timestamp), PM |
| 3 | manifest-script hash | blob at the script commit (`el-script-record.md`) | 64 lowercase hex | RT recompute, PM |
| 4 | extraction-script hash | as row 3 | 64 lowercase hex | RT recompute, PM |
| 5 | grammar hash | blob of `h1-staging/grammar-v3.md` (P6: `df56416b…`; sha256 `6ae567c4efb322a88501e477e8ad2abf241af090e38b4fba807fdd59ad0feafb`) (fixes B4) | 64 lowercase hex | RT recompute, PM |
| 6 | dev seed commitment hash | step 8 only | 64 lowercase hex | RT; PM made it; CU checks at H2 |
| 7 | model id | `el-model-id-read.md` | the id exactly as on the page | RT and PM against the saved page |
| 8 | models-overview page hash and EST time | `el-model-id-read.md` | `sha256 <64 hex>, read <YYYY-MM-DD HH:MM:SS> EST` | RT and PM recompute |
| 9 | statistics reviewer session id | `pm-session-starts.md` and ST's own first line (1c) | the id exactly as logged | RT compares the two sources |
| 10 | statistics review file hash | index blob of `st-review-and-dispositions.md` (fixes M8) | 64 lowercase hex | RT recompute on the index blob, then on the H1 commit; PM |
| 11 | custodian session id | `pm-session-starts.md` and CU's own first line (1c) | the id exactly as logged | RT compares the two sources |
| 12 | q9-rule hash | blob of `q9-q11/q9-rule-v3.md` (staged value `473dfbe7a8e62ef252178e310012cee71a9fe051f857a3b504c3ad64f4c559e1`) | 64 lowercase hex | RT, PM |
| 13 | q9-cases hash | `q9-q11/q9-cases-v3.md` (`c0aea65edc92352080a52e90148402dfce2847aa35ed958142d98dbe1cb3d1fe`) | 64 lowercase hex | RT, PM |
| 14 | q10-rule hash | `q9-q11/q10-rule-v2.md` (`01ad3410ab8058f9ff618e9e42df12848422c3bb3e2080fc192f0a021609cdf3`) | 64 lowercase hex | RT, PM |
| 15 | q10-cases hash | `q9-q11/q10-cases-v2.md` (`fdf8cb3a5a8de0cf87eca7506318e5df2fbd14e90db223363e20ce2da8107263`) | 64 lowercase hex | RT, PM |
| 16 | q11-rule hash | `q9-q11/q11-rule-v2.md` (`e11ad88baadd4e4548de24c03c923ef649cb4e0a7f51dbd7328e43658b8e15a5`) | 64 lowercase hex | RT, PM |
| 17 | q11-cases hash | `q9-q11/q11-cases-v2.md` (`3d8f29c9d6364c46ac1d249bfa8e1a868e4a54038b6f9e311cbe0a97bbd0b827`) | 64 lowercase hex | RT, PM |
| 18 | OS-5 owner words | the line of `b136-h1-literals.md` at the record commit that begins `OS-5 =` (line 69 at `0da9bbdac`) | the whole line, starting `OS-5 =`, byte for byte | RT, PM |
| 19 | OS-6 owner words | line beginning `OS-6 =` (line 70) | whole line, starting `OS-6 =` | RT, PM |
| 20 | OS-7 owner words | line beginning `OS-7 =` (line 71) | whole line, starting `OS-7 =` | RT, PM |
| 21 | OS-8 owner words | line beginning `OS-8 =` (line 72) | whole line, starting `OS-8 =` | RT, PM |
| 22 | OS-9 owner words | line beginning `OS-9 =` (line 73) | whole line, starting `OS-9 =` | RT, PM |
| 23 | owner-words record (path and commit) | `docs/lab/research-review-audit/agents-1210b/b136-h1-literals.md` at the last commit touching it (`0da9bbdac93c5c72815257733042b18239bcd638`) | `<path> at <40-hex>` | RT, PM (commit time < H1 timestamp) |
| 24 | H1 timestamp (EST) | step 9 only | `YYYY-MM-DD HH:MM:SS EST` | RT, PM (commit-time rule, step 9) |

The six rule-file hashes (rows 12-17) are `b178/h1-lock-values-v2.md` §1 values; they were recomputed on blobs at
research/paper `0fcdcbd5a` for this version and are recomputed again on the H1 commit.

**Reading of design §25 b194-C1 under §142 B1.** The design asks that the lock field "manifest roots" be byte-equal to
the roots record. Ruling §142 B1 makes the field the sha256 of the committed roots record (no design text changes). RT
therefore checks byte-equality of the file whose blob hash is in row 1, and §25 F17 ("manifest = output of the
H1-hashed manifest script over the ⟨LOCK⟩ roots") is checked as: the manifest header names the roots record whose blob
sha256 equals row 1's hex.

- **Pass:** 22 values filled in the staged copy; every value traces to one row of the worksheet.
- **Stop:** a source missing or not committed; a source changed since its check (re-run that check); any value would
  need research's judgement.

## Step 7. RT recomputes, PM checks, on the staged copy (fixes M7, M8)

- **Actors:** RT, then PM. **Input:** the staged copy (`git cat-file blob :<design path>` written to a `mktemp` file),
  the worksheet, every source.
- **Output:** `h1-record/rt-h1-recompute.md` part 1 (22 of 22 recomputed from sources) and `h1-record/pm-h1-check.md`
  part 1 (each value the PM did not make: all filled rows except 9 and 11).
- **Pass:** RT 22/22 equal; PM all its values equal; the staged blob has 0 CR bytes, exactly one line
  `## Appendix Z (not hashed)`, exactly 2 `⟨LOCK⟩` inside the lock block (rows 6 and 24) and 22 elsewhere; the diff of
  the `<PRELOCK>` blob against the staged blob above Appendix Z changes exactly 21 lock-block lines (all but the seed
  line and the H1 timestamp line; rows 7 and 8 share one line).
- **Stop:** any mismatch (back to step 6 for that value, then step 7 again).

## Step 8. PM draws the dev seed, last (fixes M5, M6; rulings §142)

- **When:** only after steps 4c and 5 have passed and step 7 is PASS, so that every other lock value is fixed in the
  staged copy. This is the last value made before the H1 timestamp.
- **Actor:** PM. **Input:** none (the operating system's cryptographic random source).
- **Before the command:** both folders exist and are outside git; neither seed path exists. The command checks this
  itself before any random bytes are made (fixes M6 ii).
- **Command (PowerShell, one line; prints only the time, the commitment and the copy check, never the bytes):**

```
$p='C:\MG-private\h1\dev-seed-1.bin'; $q='C:\MG-private-2\h1\dev-seed-1.bin'; foreach ($d in @((Split-Path $p),(Split-Path $q))) { if (-not (Test-Path $d)) { throw "no folder $d : stop" }; git -C $d rev-parse 2>$null; if ($LASTEXITCODE -eq 0) { throw "folder $d is inside git: stop" } }; if ((Test-Path $p) -or (Test-Path $q)) { throw 'seed file exists: stop' }; $b=New-Object byte[] 32; [System.Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($b); [System.IO.File]::WriteAllBytes($p,$b); Copy-Item $p $q; $h1=(Get-FileHash -Algorithm SHA256 $p).Hash.ToLower(); $h2=(Get-FileHash -Algorithm SHA256 $q).Hash.ToLower(); $t=[System.TimeZoneInfo]::ConvertTimeBySystemTimeZoneId([DateTime]::UtcNow,'Eastern Standard Time').ToString('yyyy-MM-dd HH:mm:ss'); "draw 1 | $t EST | size $((Get-Item $p).Length) bytes | sha256(raw bytes) $h1 | copy 2 sha256 $h2 | copies equal: $($h1 -eq $h2)"
```

- **Output:** two seed copies (`C:/MG-private/h1/dev-seed-1.bin`, `C:/MG-private-2/h1/dev-seed-1.bin`), shown to nobody
  before DW starts (design §3.1); and `h1-record/pm-seed-log-1.md`: `Writer: PM`, the printed line copied as printed,
  and both paths (never the bytes). The commitment is the sha256 over the 32 raw bytes. A hash of hex text is never
  used (b194-N2). A copy is not a draw.
- **Fill:** research writes the commitment into row 6 of the working file, `git add`s it, and records it in the
  worksheet. RT and PM check row 6 against the seed log on the staged blob and append to their step 7 records; the
  staged blob now has 1 `⟨LOCK⟩` in the block and the diff against `<PRELOCK>` changes 22 lock-block lines.
- **Pass:** log 1 has exactly 1 draw entry; size 32 bytes; commitment 64 lowercase hex; "copies equal: True"; seed log
  committed before H1.
- **Void and replacement (b194-N3; N-a; one replacement only).** Any second run that creates seed bytes, for any reason
  (including a lost or unreadable seed in both copies), voids seed 1. So does any byte change to `grammar-v3.md` or
  `f16-table-v2.md` after the draw (the seed fixes DW's choices through the grammar). On a void the PM: renames both
  copies to `dev-seed-1.VOID.bin` and logs the renames (fixes M6 iii); records the void in log 1 (draw time and
  commitment); makes **one** replacement draw with the same command, paths `dev-seed-2.bin`, in a new log
  `h1-record/pm-seed-log-2.md`, still after every other value is fixed. Research re-fills row 6 and RT and PM re-check it.
  All voided entries go into the H1 record.
- **Not a void:** loss of one copy while the other is intact (the PM restores it from the other copy, checks the
  sha256, and logs the restore). A change of another lock value after the draw (for example a model-id re-read under
  step 5) does not void the seed and never re-runs the draw: the changed value is re-checked in step 7 and the H1
  record lists it as "changed after the seed draw".
- **Restarts never re-run the draw.** Only a void leads to a new draw.
- **Stop:** a void in log 2 (a second void overall) **parks H1**: no third draw; the PM reports to the owner. Also stop
  if the command threw, the file is not 32 bytes, the copies differ, or the command printed the bytes.
- **Disclosed limit (N-a), stated in the H1 record:** draws not logged are not detectable; the log makes logged draws
  visible and voids them.

## Step 9. The H1 commit, its hash, and the H1 record

- **Actor:** research (H1 committer, b183-G4).
- **9a. Checks on the staged copy, then commit (fixes M7).** Research runs one Git Bash command line that: writes the
  EST time into field 24 of the working file; `git add`s the design file; runs the 9b checks on the index blob (CR bytes
  0, Appendix Z line count 1, `⟨LOCK⟩` count 0 in the block and 22 elsewhere, diff against `<PRELOCK>` above Appendix Z
  = exactly the 23 lock-block lines, and diff against the RT-checked staged blob of step 8 = exactly the field-24 line);
  prints the H1 hash of the index blob; and only if every check passes, runs `git commit` with exactly two paths staged
  (the design file and `h1-record/st-review-and-dispositions.md`), with no AI attribution. **Commit-time rule:** field 24
  <= the commit's committer time <= field 24 + 15 minutes. If a check fails, nothing is committed: research unstages,
  fixes and re-runs from the failing step.
- **9b. Hash rule (design §23a byte rule).** Bytes = the git blob of the design path, from byte 0 up to and excluding
  the first byte of the line `## Appendix Z (not hashed)`. Git Bash, for the index blob (`r=:`) or a commit (`r=<commit>:`):

```
r=<":" for the staged copy, or "<commit>:" for a commit>; f=docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md
t=$(mktemp); git cat-file blob "$r$f" > "$t"
tr -cd '\r' < "$t" | wc -c                               # CR bytes: must print 0
grep -c -F -x '## Appendix Z (not hashed)' "$t"           # must print 1
n=$(grep -n -F -x '## Appendix Z (not hashed)' "$t" | cut -d: -f1)
head -n $((n-1)) "$t" | wc -c                             # hashed byte count (dry-run control: 135481)
head -n $((n-1)) "$t" | sha256sum
rm -f "$t"
```

  Dry-run control: on `<PRELOCK>` this prints 0, 1, 135481 and
  `66d1fc940532b7a9045b173ea8f155d199cbb349198bcf4a4fabf37e95508b08`.
- **9c. Same bytes.** After the commit, research confirms `git rev-parse <H1 commit>:<design path>` equals the index
  blob id it hashed in 9a, and that `git show --stat` lists exactly the two paths.
- **9d. RT recompute on the commit (no push before PASS).** RT recomputes the hash with its own commands on
  `<H1 commit>:<design path>`, re-checks rows 10 and 12-17 on that commit's blobs and row 24 against the commit-time
  rule, and appends PASS or FAIL to `rt-h1-recompute.md`. The PM checks the log line string against the §23a template.
  Nobody pushes research/paper until this is PASS.
- **9e. H1 record (fixes M10, m8, m10, m13).** After 9d PASS, research writes `h1-record/h1-record.md` (first line
  `Writer: research`) and commits it in the next commit. It holds:
  - the log line, exactly
    `H1 = sha256(git cat-file blob <commit>:docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md, bytes [0, start of line "## Appendix Z (not hashed)")) = <64 lowercase hex>`;
  - the H1 commit id and committer time;
  - the **F16 table** sha256 (`h1-staging/f16-table-v2.md` blob at the H1 commit; rulings §136);
  - the **manifest** file's blob sha256 (`h1-record/manifest-pre-h1.txt`) and the roots record's blob sha256;
  - the **pinned MidiGenesis-out commit** `<PIN>`, the time it was taken and the lane end times of 2a (rulings §142 B5);
  - the file-time source (N-c): first-add committer time in `<PIN>`'s history, so no working-tree time is read;
  - the flag dispositions of 3c and 4a, and EL's N-b resolution if any;
  - the list of every commit from v6 to the H1 commit touching `b105/part-1-design-v*.md`, with id, author, committer and
    first-parent membership of research/paper, the claim "the PM wrote no design text" against that list and ST's
    access log, and the shared-git-identity limit (b194-N1);
  - any voided seed draws with times and commitments, any value changed after the seed draw, and limit N-a;
  - the b178 §3 note N1 (q9 files say "design v6.8", read as the design that names them);
  - **disclosed limits:** the seed and page folders are readable by every session on this Windows account (m8); a
    request-record file first added before T_cut but appended in a later commit up to `<PIN>` is listed whole, at its
    `<PIN>` bytes, including requests written after T_cut (the first-add rule of §142 B5; the count of such files is
    stated: listed files with any commit touching them at or after T_cut, from `git log <PIN> -- <path>` commit times
    only) (m10, see O-R2);
  - **post-H1 checks owed:** the extraction run's `--model` equals row 7 (m13); its script blob sha256 equals row 4;
    its manifest sha256 and T_cut equal this record; it reads `<PIN>` only.
- **Pass:** 9a-9d PASS; the H1 commit time is before the F0b-4 price receipt and before both writers' first inputs; the
  PM records "H1 done" with EST time in `pm-h1-log.md`. Then research/paper may be pushed.
- **Stop (H1 is not done):** CR byte present or Appendix Z line count not 1; RT's hash differs; any file other than the
  two named is in the H1 commit; any value differs from its source; an F0b-4 receipt or a writer input is found dated
  before the H1 commit. A change to any H1 cell after the H1 commit is a new design, never a fix.
- **Restart after a failed 9d (fixes M7).** A commit that fails 9d has no H1 log line, so it is not H1 (design header:
  H1 status is "given only by the H1 log line of §23a"). It is not pushed. Research commits a restore of the
  placeholders, making a new pre-lock commit whose design blob is `46374faf…` again, and re-runs steps 6-9. The seed is
  not re-drawn: row 6 is refilled from the same seed log entry. The failed commit is listed in the H1 record.
- **After H1 (fixes m6).** A seed void after H1 is not an H1 stop: per design §3.1 it is a deviation-log entry (§23b),
  the voided seed is never used for a dev brief, the §25 dev seed check is FAIL, and H1 stays done.

## 10. Script interface required by rulings §142 (EL shows each item in the script record)

This lists what the scripts must do. It is not the code at `ed5dc5b4e`, which §142 changes.

- **All three scripts.** Committed with `text eol=lf` (P8); the commit is reachable from main (P7). No script reads a
  working-tree file of MidiGenesis-out; each reads only `<PIN>` through git (`--rev <PIN>`). A script never hashes its
  own working file (`__file__`); any script hash in any output is the sha256 of `git cat-file blob <script commit>:<path>`.
  Holdout folders (`holdout`, `r6-holdout`) are skipped by name, the project's standing safety rule. Exit codes 0 pass,
  1 INVALID or failed check, 2 usage error.
- **Roots script (B1, B5).** `--repo DIR --rev <PIN> --lanes rc1_lanes.json --t-cut <T_cut string> --out FILE`. File
  time = committer time of the first commit that added the path, in `<PIN>`'s history. Class lines in order (a)-(d) by
  §140 and §141, every run folder listed (N-b), flags as in step 3c. First line names EL. No one-line lock form.
- **Manifest script (B1, B5, M2, m14).** `--repo DIR --rev <PIN> --roots <committed roots record> --t-cut <T_cut string>
  --out FILE`. Reads every class from the roots record file itself (all four classes survive, shown by fixture E4).
  Lists every committed `wire.jsonl` or `wire-*.jsonl` under a root at `<PIN>` whose first-add committer time < T_cut.
  sha256 over the blob bytes at `<PIN>`. Header facts: writer EL; script path, commit and blob sha256; `<PIN>`;
  file-time source; T_cut verbatim; roots record path, commit and blob sha256; listed count and count at or after
  T_cut. Rows `<sha256>  <time>  <path>`, sorted by path. Two runs with the same `--rev` are byte-equal. There is no
  blob-against-checkout comparison and no mtime read (§142 B5).
- **Extraction script (B3, B5).** `--repo DIR --rev <PIN> --manifest FILE --model <row 7 id> --out FILE`. Checks each
  listed blob's sha256 at `<PIN>` against the manifest (else exit 1, nothing published). Reads only the fields §21
  names (plus any request-finding field a P10 research ruling names). Publishes only n, p50/p90/p99 of `output_tokens`
  and `latency_ms`, the count per effort value ("absent" counted, never inferred, §139 item 4), and the fallback only at
  n = 0 (output 3000, latency p99 120,000 ms). A §21 quantity the wire logs lack is published as "absent". Beside the
  profile it writes a run record with the script blob sha256, the manifest blob sha256, `<PIN>`, T_cut and `--model`.

## 11. Disposition of the 31 red-team findings

"Fixed" means fixed in this runbook or the v2 checklist; "Eng" means the fix also needs the engineering change §142
names, checked by the runbook item given.

| Finding | Severity | Disposition | Where |
|---|---|---|---|
| B1 one-line roots form | B | Fixed per §142 B1 (not the red team's joined separator line): lock value = sha256 of the committed roots record; manifest reads every class from the file; fixture with 4 classes and >= 2 (d) lanes. Eng | 3b, 3d, row 1, §10; dry run E4 |
| B2 working-file hashes under autocrlf | B | Fixed per §142 B2: blob-byte hashing everywhere; `eol=lf` for the study folder; eol and blob-equality checks; fixture under core.autocrlf=true. Eng | §0 Hashing, P8, 3a, 4e, §10; E7, R11 |
| B3 extraction fails §21 criteria | B | Fixed per §142 B3: only §21 fields read, only §21 values published, "absent" where the logs lack a quantity; RT checks the source before H1. Locator fields and `wall_ms` go to research as O-R1. Eng | P10, 4d, §10; E3, R10 |
| B4 wrong grammar file and test | B | Fixed: row 5 = grammar-v3 blob; 4c applies the §138 two-list test; cites the existing PASS if blobs unchanged; O-4 noted | P6, 4c, row 5; R7 |
| B5 no pinned MidiGenesis-out revision | B | Fixed per §142 B5: `<PIN>` taken after P1, P2 and the ring ended and after T_cut; scripts read `<PIN>` only; file time = first-add commit time; pin in the H1 record. Eng | 2a, 2c, 3, 4, §10, 9e; E2, E8 |
| M1 file-time source | M | Superseded by §142 B5: first-add committer time in `<PIN>`'s history, used by EL, RT and the extraction; no working-tree time; E2 rewritten | 2c, 3b, 4a, §10; E2 |
| M2 manifest format | M | Fixed: real name `manifest-pre-h1.txt`, `#` header plus `<sha256>  <time>  <path>` rows; RT compares path, sha256, time and header; exit codes 0/1/2 | 3d, 4b, §10 |
| M3 completeness assumptions | M | Fixed: (i) RT lists file names per lane folder; (ii) P9 ruling or removal, and RT lists outside counts and newest dates | P9, 4a items 3-4; R1 |
| M4 flags do not stop | M | Fixed: flags handled by kind; UNLISTED LANE stops until named and re-run; every flag disposed in 4a | 3c, 4a item 5; E5 |
| M5 seed drawn too early | M | Fixed per §142: draw after 4c, 5 and 7 pass, every other value fixed in the staged copy; grammar or table byte change after the draw voids; restarts never re-draw | step 8 |
| M6 one seed copy, gap, voided file | M | Fixed: two copies outside git, checked equal; folder checks before random bytes; voided files renamed `.VOID.bin` | §0, step 8 |
| M7 field 24 and post-commit checks | M | Fixed: 22 values then seed then field 24; all checks on the staged copy before the commit; no push before 9d PASS; restart rule written | steps 6-9 |
| M8 hashes from working files | M | Fixed: row 10, CR and Appendix Z counts from the index blob | §0, row 10, 7, 9a |
| M9 T_cut form and binding | M | Fixed per §142: one string form `YYYY-MM-DDTHH:MM:00-05:00`; T_cut rule binding; no staging defaults | intro, 2b, row 2 |
| M10 H1 record missing items | M | Fixed: F16 table sha256, manifest sha256, `<PIN>`, flag dispositions in the H1 record | 9e |
| M11 script commit reachability | M | Fixed: script commit reachable from main before H1; script record cites it | P7, 3a |
| M12 holdout skip and whole-tree listing | M | Fixed: the skip is recorded as the standing safety rule; RT lists per lane folder only | §0, 4a, 4b |
| m1 model-id read details | m | Fixed: script name, command, exit codes, read-only, 3-hour freshness rule | step 5 |
| m2 renderings | m | Fixed: rendering column for every row | step 6 table |
| m3 session ids from one source | m | Fixed: ST and CU write their own id; RT compares | 1c, rows 9 and 11 |
| m4 start-message transport | m | Fixed: ST saves and hashes what it received; match rule | 1b |
| m5 moving `<PRELOCK>` | m | Fixed: any commit with design blob `46374faf…`; blob comparisons | §0 |
| m6 seed void after H1 | m | Fixed: moved out of the stop list into "After H1" | 9, end |
| m7 fixed temp file, no byte count | m | Fixed: `mktemp` and the byte count printed | 9b; R3 |
| m8 seed readable by all sessions | m | Fixed by disclosure in the H1 record (no ACL change) | §0, 9e |
| m9 ST review file loss | m | Fixed: PM keeps a private copy and logs sha256 on receipt | 1e |
| m10 whole files drop out | m | Superseded by §142 B5: no file drops out; the opposite effect (appended requests after T_cut included) is disclosed with a count; see O-R2 | 9e |
| m11 lane logs may hold results | m | Fixed: PM extracts lane names, folders and end times; RT reads only that list | §0, 4a |
| m12 scripts treat changed files differently | m | Fixed by §142 B5: both read `<PIN>` blobs and the same file-time source; no checkout comparison | §10 |
| m13 extraction model not tied | m | Fixed: post-H1 check `--model` = row 7 in the H1 record | 9e, §10 |
| m14 writer lines | m | Fixed: every record and script output names its writer in its first line | §0, 3b, 3d, §10 |

Counts: 31 of 31 dispositioned (B 5, M 12, m 14). Fixed by runbook or checklist text: 25 (B4, M2-M12, m1-m9,
m11-m14; m12 rests on the B5 script change). Fixed with the §142 engineering change, checked by the runbook: 4 (B1, B2,
B3, B5). Superseded by §142 B5, with the remaining gap handled: 2 (M1, m10). Open: 0 findings; 3 research items
(section 12) that the rulings leave to research.

## 12. Open items for research (none is decided here)

- **O-R1 (from B3).** §142 B3 says the extraction reads only the fields §21 names. Finding a request of the study's model
  id in a wire log may need line fields other than the three names (the red team names `event`, `id` and `model`), and the
  wire logs name latency `wall_ms`, not `latency_ms`. Without a research ruling (P10), RT's 4d check allows none of
  these, and latency would be published as "absent". A ruling is owed before step 4d either way.
- **O-R2 (from §142 B5).** With file time = first-add committer time, a request-record file first added before T_cut
  and appended later is listed whole at its `<PIN>` bytes. The H1 record discloses the count (9e). Research may rule
  instead that such a file is read at the last commit before T_cut; that would change the manifest interface and needs
  a ruling before step 3.
- **O-R3 (from §142 B1).** Design §25 b194-C1 says the field "manifest roots" is "byte-equal to" the roots record; §142
  B1 makes it the record's sha256. Step 6 states how RT reads the check. RT may confirm that reading in 4a.
