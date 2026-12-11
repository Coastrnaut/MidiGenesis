# Red team of the H1 runbook and the dry-run checklist

Writer: RT (non-writer red team). This session wrote none of the subject files, the design, the grammar, the F16 table
or engineering's scripts. Written 2026-12-10/11 (EST), doc-only, outcome-blind.

**Subjects:** `h1-staging/h1-runbook.md` and `h1-staging/dry-run-checklist.md` at research/paper `d39a5fc3f`.
**Checked against:** design `b105/part-1-design-v7.1.md` (blob `46374faf…`: header, lock block, §3.1, §21 item 1, §22,
§23 L2/L3/L6, §23a, §25 Guards and Timing, §26), rulings §134-§139, and engineering's staged scripts on
`run/study400-prep` (`a2ec6f5ad`), which were read with `git show` and not run: `manifest.py`, `roots_record.py`,
`extract_profile.py`, `models_page.py`, `rc1_lanes.json`, and the header of `fixture_test.py`.
**Not read:** cells files, run outputs, lane logs, prompt lists, results, MidiGenesis-out, any holdout path.

**Recomputed here (all equal to the runbook):**
- The H1 byte range at HEAD is 135,481 bytes.
- The blob is `46374fafe68b…`.
- `⟨LOCK⟩` occurs 46 times above Appendix Z: 24 inside the lock block (23 lines) and 22 elsewhere.
- The six q9-q11 sha256 values match the runbook's prefixes.
- OS-5..OS-9 are on b136 lines 69-73.
- The last commit touching b136 is `0da9bbdac`, at 18:49:23 -0500.

**Facts that drive several findings:**
- This repository has `core.autocrlf=true`.
- `.gitattributes` has no `eol=lf` line for `scripts/experiments/study400/**` or for the design path.

**Severity scale:**
- **B (blocker):** H1 must not be committed until this is fixed, because it would lock a value or script that a design
  check is certain or very likely to fail after H1, where no fix is allowed.
- **M (major):** fix before the owner's go word.
- **m (minor):** wording, a disclosure, or a fix for convenience.

## Blockers

**B1. The roots record has no single lock line, and the manifest script cannot read a one-line form correctly.**
(Task items 1 and 5.)
- **Problem:**
  - Runbook 3c item 5 and step 7 need one `Lock value:` line, and the lock field `manifest roots: ⟨LOCK⟩` is one line.
    Step 7 needs "exactly the 23 lock-block lines" changed.
  - `roots_record.py` writes no `Lock value:` line. It writes one line per class, as `(a) <name>: f1; f2`, and there is
    a variable number of (d) lines (P2, P5, the reserve builds, E44, T2, and any unlisted lane).
  - `manifest.py read_roots` takes every line that starts with `(`, splits it at the **last** `": "`, and splits the
    rest on `"; "`. Suppose research joins the class lines into one lock line and the manifest is then run over the
    lock value, as §25 F17 requires ("output of the H1-hashed manifest script over the ⟨LOCK⟩ roots"). Every class
    except the last would then be silently dropped.
- **Fix (before H1; the manifest script's hash is locked):**
  1. EL adds one rendering line to `roots_record.py`: `Lock value: ` followed by the (class, root) pairs in order
     (a)-(d), with a separator that never occurs in a folder or lane name (for example ` | ` between classes).
  2. EL makes `manifest.py` parse exactly that line: split on ` | ` first, then at the last `": "`.
  3. EL adds a fixture to `fixture_test.py` that has at least two (d) lanes and checks that a manifest run on the lock
     line equals a manifest run on the full record.
  4. Runbook 3d: run the manifest with `--roots` set to a file that holds only the copied lock line, so that the
     manifest is the script's output over the lock value itself.

**B2. The scripts hash their own working file, not the git blob, and `core.autocrlf=true` can make these differ.**
(Task item 4.)
- **Problem:**
  - Runbook rows 3 and 4 lock the sha256 of the scripts' **git blobs**.
  - `manifest.py` writes `sha256(__file__)` into the manifest header, and `extract_profile.py` writes the same into the
    profile. That is the sha256 of the working-tree file.
  - With `core.autocrlf=true` and no `eol=lf` attribute, a Windows checkout of these `.py` files can hold CRLF. The
    self-reported hash would then differ from the H1 value.
  - The §21 and §25 RT check "run script hash = H1 hash" happens after H1, and by then the script cannot change.
- **Fix:**
  1. Before the script commit that H1 cites, add `scripts/experiments/study400/** text eol=lf` to `.gitattributes`.
  2. Add a runbook check before 3d and before the extraction run: `git ls-files --eol` shows `i/lf w/lf` for each
     script, and the sha256 of the file that runs equals the sha256 of `git cat-file blob <commit>:<path>`.
  3. Add the same check to dry run E1.

**B3. As staged, the extraction script fails the design's own RT criteria.** (Task item 5.)
- **Problem:**
  - Design §21 item 1 and §25 Timing give two criteria:
    - fields read = {output_tokens, latency_ms, effort};
    - published values = n, p50/p90/p99 of the first two fields, and the count per effort value **only**.
  - `extract_profile.py` does three things against those criteria:
    - It reads `wall_ms` as latency.
    - It also reads `event`, `id` and `model`.
    - It publishes `requests_without_a_result_line`, a `count` for each field, and the whole `manifest_header`.
  - The script's hash is locked at H1 and the RT check runs after H1. A FAIL then is a no-go that cannot be fixed.
  - Dry run E3 ("reads only output_tokens, latency_ms and effort; publishes only …") would fail on this source today.
- **Fix (before H1), one of:**
  - **(a)** A research ruling, like §139, stating three things: `wall_ms` is the wire log's name for `latency_ms`;
    `event`, `id` and `model` are locator fields that §21 allows for "every request of the study's model id"; and the
    two extra counts and the header are allowed as published values. RT's post-H1 criteria then cite that ruling.
  - **(b)** EL removes the extra published values. The locator-field ruling is still needed.
- Either way, the runbook gets a precondition: RT checks the extraction source against the §21 RT criteria before
  H1.

**B4. Runbook row 5 and step 4c name the wrong grammar file and an out-of-date pass criterion.** (Task item 1.)
- **Problem:**
  - Row 5 locks the sha256 of `h1-staging/grammar.md`. That file is version 1, which the v3 header calls a record.
  - The grammar for H1 is `h1-staging/grammar-v3.md` (ruling §138; its own header says "this file replaces them … for
    H1").
  - Step 4c passes only if the input log "lists only the F16 table, the originality rules and §4". That contradicts
    §138 C4, under which the log has two lists: content inputs and process records.
  - An RT grammar check record already exists at `h1-staging/rt-grammar-check.md` (`9b52cb69d`, 22:58 EST, PASS on
    grammar-v3 `6ae567c4…` and f16-table-v2 `749355c4…`). The runbook expects a new one in `h1-record/`.
- **Fix:**
  1. Row 5 source = the git blob of `h1-staging/grammar-v3.md`, with its blob id.
  2. Step 4c applies §138: the content list is tested literally, and RT confirms that no process record adds an
     allowed value.
  3. Step 4c either cites the existing PASS record, provided grammar-v3's blob is unchanged at H1, or re-runs it into
     `h1-record/`.
  4. Add O-4 (§136) to the open items that 4c lists.

**B5. One MidiGenesis-out revision is not pinned, so step 3 and step 4 will see different trees while lanes run.**
(Task items 3 and 5.)
- **Problem:**
  - `roots_record.py`, `manifest.py` and RT's listings all use `HEAD` of the **live** checkout. Under N-c they must,
    because the mtime source is that checkout.
  - The paid lanes keep committing during H1, so HEAD moves between 3c, 3d, 4a and 4b. Three things follow:
    - A run folder whose files were written before T_cut but committed after 3c is missing from the roots. The
      manifest then omits it silently, and 4a fails.
    - The runbook's pass check "two manifest runs give byte-equal output" fails, because the header holds HEAD.
    - `manifest.py` checks blob equality **before** mtime. A committed `wire*.jsonl` that a running lane is still
      appending to (mtime ≥ T_cut, so it would be excluded anyway) is reported as a problem, and the manifest is
      marked INVALID with exit 1.
- **Fix:**
  1. Add `--rev <sha>` to both scripts, to replace HEAD for `ls-tree` and the blob checks.
  2. In `manifest.py`, test mtime before blob equality.
  3. EL records one pinned sha in the roots record. 3d, 4a and 4b use it, and every record states it.
  4. The runbook pass check becomes: the same `--rev` gives byte-equal manifests.
  - The alternative is that the PM holds MidiGenesis-out commits during 3c-4b. That conflicts with the rule that no
    paid key sits idle, so the `--rev` fix is preferred.

## Majors

**M1. File-time source: the runbook default contradicts the scripts.** (Item 5.)
- Runbook 3b and dry run E2 make the default "committer time of the commit that first added the path".
- Both scripts use the filesystem mtime of the named checkout. Design §21 also says "mtime".
- **Fix:**
  - Set the runbook default to filesystem mtime of the live checkout named in the script header, at the pinned
    revision (B5).
  - Rewrite E2 to prove that this checkout's mtimes predate the checkout's last `git checkout`, `reset` or `pull` of
    those paths. The alternative is to state that the mtimes are write times and cannot be proven.
  - RT 4a and 4b use the same source and name it, as N-c requires.

**M2. The manifest output format differs from the runbook.** (Item 5.)
- Runbook 3d says `manifest-pre-h1.tsv` with columns path, size, sha256, file time.
- The script writes `#` header lines, then `sha256␠␠mtime(UTC ISO)␠␠path` rows sorted by path. There is no size column
  and it is not TSV.
- **Fix:**
  - Runbook 3d and 4b use the script's real format and name (`manifest-pre-h1.txt`).
  - RT 4b compares (path, sha256, mtime) and the header's HEAD, T_cut and roots line.
  - Exit codes go into the runbook: 0 = pass; 1 = INVALID (stop, back to EL); 2 = usage error (fix the command; this
    is not a stop).

**M3. Two completeness assumptions in the roots and manifest rules are not checked.** (Items 3 and 5.)
- **(i) File names.** Only `wire.jsonl` and `wire-*.jsonl` count as request records. Nothing shows that every lane (for
  example rp031 stage 1 on the older binary, P1 on its own build) names its request log this way.
  - **Fix:** in 4a, RT lists every committed **file name** under each lane folder at the pinned revision (names only)
    and records that no other file is a provider request log, or flags it.
- **(ii) The outside list.** `rc1_lanes.json` puts `evidence/MG-286`, `evidence/MG-375` and `evidence/MG-642` outside
  every class. §137 item 4 names only x38, and §137 says "include rather than exclude". Outside folders are skipped
  silently, with no count.
  - **Fix:** either a research ruling extending §137 item 4 to those folders, or remove them from the outside list.
    RT 4a lists each outside folder's request-record count and its newest commit date, and checks that the date is
    before the freeze.

**M4. Script flags do not stop anything, and the runbook does not handle them.** (Items 3 and 5.)
- `roots_record.py` exits 0 even when it flags `UNLISTED LANE`, `BINARY NOT RECORDED` or `KEY NOT RECORDED`.
- An unlisted run is classed by its binary under the ring rule. That can put it in (a), and that move is not one
  "§139" rules on.
- **Fix:**
  - Step 3 passes only if every flag line is listed in RT 4a with its disposition.
  - `BINARY NOT RECORDED` and `KEY NOT RECORDED` are accepted under §139.
  - `UNLISTED LANE` stops step 3 until EL names the lane in `rc1_lanes.json` (not H1-hashed) and the record is
    re-run.

**M5. Seed order: the seed is drawn before the values it must not influence are fixed.** (Items 2 and 6.)
- The dev seed fixes DW's choices deterministically: grammar-v3 §3 maps (seed, k, label) to field indexes.
- Runbook step 2 draws the seed before step 4c, and 4c allows a grammar FAIL, fix and recheck. So the grammar could
  change after the seed exists. The holder could then, in principle, steer the dev briefs.
- The runbook also never says whether a restart re-runs step 2.
- **Fix:**
  - Move the draw to just before step 6, after 4c PASS and after step 5.
  - State that any byte change to the grammar or the F16 table after the draw voids the seed (§3.1 N3 path).
  - State that restarts of steps 1 and 3-7 never re-run the draw.

**M6. The seed has one copy, and the draw command has a gap before the draw.** (Items 3 and 6.)
- **(i) One copy.** After H1 a lost seed cannot be re-drawn (§3.1 "never re-drawn"). DW then cannot run, and the dev
  phase fails.
  - **Fix:** right after the draw, the PM copies the file to a second private location outside git and any synced
    folder, checks that both sha256 values are equal, and logs both paths (never the bytes). A copy is not a draw.
- **(ii) A crash after the bytes exist.** The command calls `GetBytes` before `WriteAllBytes`. If
  `C:\MG-private\h1` does not exist, the bytes are made and then lost, which is an unlogged draw.
  - **Fix:** run the folder check and the `git -C … rev-parse` failure check first. Add
    `if (-not (Test-Path (Split-Path $p))) { throw 'no folder: stop' }` before `GetBytes`.
- **(iii) The voided seed stays beside the replacement.** On a void, rename `dev-seed-1.bin` to
  `dev-seed-1.VOID.bin` and log the rename, so that DW cannot be handed the voided seed.

**M7. Field 24 and the post-commit checks leave half-committed states.** (Items 3 and 1.)
- **Problem:**
  - Steps 6 and 7 need "24 values filled", "24/24 recomputed" and "0 ⟨LOCK⟩ inside the lock block". But field 24 is
    written only in 8a, so steps 6 and 7 cannot pass as written.
  - Every check in 8b and 8d runs **after** the commit. A failure leaves a commit on research/paper with a filled
    lock block, and the regular-push rule could publish it.
- **Fix:**
  1. Steps 6 and 7 cover 23 values, with exactly 1 `⟨LOCK⟩` left in the block (field 24).
  2. In 8a: write field 24, `git add` the two files, and run the 8b checks and RT's recompute on the **index blob**
     (`git cat-file blob :<path>`). Commit only if they pass.
  3. Do not push research/paper until 8d passes.
  4. Restart rule: a commit that fails 8d has no H1 log line, so it is not H1 (design header: H1 status is "given only
     by the H1 log line of §23a"). Research then commits a restore of the placeholders, making a new pre-lock commit
     whose blob is `46374faf…`, and re-runs steps 6-8. Write this rule into the runbook.

**M8. Hashes and CR checks taken from working files can disagree with the blob under `core.autocrlf=true`.** (Item 4.)
- Row 10 (the sha256 of `st-review-and-dispositions.md`) is computed before the commit, from a file passed through the
  PM. Step 7's "working copy has 0 CR bytes" also tests the working file.
- **Fix:** compute row 10 and the CR and Appendix-Z counts from the index blob after `git add` (see M7).

**M9. T_cut has no fixed string form and is not binding.** (Items 2 and 5.)
- The runbook writes T_cut as "an EST time". Both scripts need ISO time with an offset, and the manifest header echoes
  the argument string.
- RT then checks "T_cut equal to the log" by string. The global note also lets an actor change any staging default,
  and that reopens the one value research chooses.
- **Fix:**
  - One form, for example `2026-12-11T03:00:00-05:00`, used verbatim in `t-cut-note.md`, in both `--t-cut` arguments
    and in the lock field.
  - Make the T_cut rule (start of the note's minute) binding. Research may not change it.

**M10. The H1 record misses three required items.** (Item 1.)
- Step 8c omits the F16 table sha256, which §136 requires ("The H1 record carries that sha").
- It also omits the manifest file's sha256 and the pinned MidiGenesis-out revision. The post-H1 RT checks "manifest hash
  … equal to the log" against these.
- **Fix:** add all three to 8c, together with the flag dispositions from M4.

**M11. The scripts' commit may not stay reachable.** (Item 5.)
- `run/study400-prep` is a working branch. The cap of 10 remote branches deletes branches after merge. If the branch
  were deleted unmerged, the cited script commit would be lost.
- **Fix:**
  - Before H1, merge the script commit into main, or record that the cited commit is reachable from main.
  - `el-script-record.md` cites that commit.

**M12. The holdout skip against the "no exclusion list" criterion, and RT's own listing.** (Items 4 and 5.)
- RT 4b passes only if "the script holds no hand-picked path or exclusion list". Literally, the holdout-by-name skip in
  both scripts fails that.
- `git ls-tree -r HEAD` over the whole output repository also enumerates holdout paths internally, if any are
  committed there.
- **Fix:**
  - Record the holdout skip as the standing safety rule, outside "hand-picked" (a research ruling or a runbook note).
  - RT lists per lane folder or root (`git ls-tree -r <rev> -- <folder>`), never the whole tree, so that no holdout
    path is listed.

## Minors

- **m1. Model-id read (step 5): the file name, the command and the time gap are not fixed.**
  - `models_page.py` saves `models-overview-<stamp>-EST.html` and `model-id-read.log`. The runbook says
    `models-overview.html`.
  - Name the command: `python -I models_page.py --out-dir C:/MG-private/h1/el`, exits 0/1/2. Set the file read-only
    afterwards.
  - Add a limit: re-read if more than 3 h pass before the H1 commit, or if steps 6-8 restart.
- **m2. Exact renderings are missing for several fields.** Give a template for:
  - row 8 (`sha256 <hex>, read <YYYY-MM-DD HH:MM:SS> EST`);
  - row 23 (`<path> at <40-hex>`);
  - row 24 (seconds, `EST` suffix);
  - the OS fields, which hold the whole b136 line, starting `OS-n =`;
  - the session ids.

  Without templates, research makes small choices.
- **m3. Rows 9 and 11 rest only on the PM's log.**
  - Have ST and CU each write their own session id in the first line of their first file. RT then compares two
    sources.
- **m4. The start-message transport may alter bytes.**
  - ST saves the first message as it received it and logs its sha256.
  - Define the match rule, for example: equal, or equal after adding the final LF.
- **m5. `<PRELOCK>` moves as record commits land.**
  - Define it as any research/paper commit whose design blob is `46374faf…`. Every check compares blobs.
- **m6. A seed void after H1 is listed under "H1 is not done" in step 8.**
  - Per §3.1, a void after H1 is a deviation-log entry, the §25 dev seed check is FAIL, and H1 stays done. Move it out
    of the 8 stop list.
- **m7. 8b uses a fixed `/tmp/h1.blob` and does not print the byte count.**
  - Use `mktemp`.
  - Add `head -n $((n-1)) "$t" | wc -c`, so that R3's 135,481 is actually printed.
- **m8. Every session on this Windows account can read the seed file.**
  - State this as a limit in the H1 record, or restrict the folder's ACL to the PM.
- **m9. The ST review file is uncommitted until H1, so it can be lost.**
  - The PM keeps a copy outside git and logs its sha256 on receipt in `pm-h1-log.md`.
- **m10. Whole files can drop out of the manifest.**
  - A `wire*.jsonl` file appended after T_cut drops out entirely, together with its pre-T_cut requests (the per-file
    mtime rule). Disclose this as a limit in the H1 record.
- **m11. RT reads lane logs only for lane names, but they may hold results.**
  - The PM extracts the lane-name list, or RT records only names and greps no other field.
- **m12. The two scripts treat changed files differently.**
  - `roots_record.py` counts files without the blob-equality check that `manifest.py` applies.
  - Align them, or note that 4b catches the gap.
- **m13. The model argument of the extraction run is not tied to the lock field.**
  - The post-H1 extraction `--model` must equal the lock field "model id". Its default example `claude-opus-5-5` is not
    the lock value. Add this to the H1 record's post-H1 checks.
- **m14. Writer lines are missing.**
  - The manifest's first line does not name EL. Wrap the output in `el-script-record.md`, or add a writer line, to
    meet runbook rule 0 ("each record names its writer in its first line").

## Item 7: what needs the owner beyond the go word

Nothing on the normal path. The owner is needed only on these contingent paths, which the runbook already reports:

- A second seed void parks H1.
- If CU cannot start, the owner acts as custodian, logged as a deviation entry (OS-4).
- A global stop is reported to the owner.

H1/H2 publication (OS-2) is a separate approval before the first pilot send. H1 does not need it. B3, B4, M3(ii) and
M12 need **research** rulings, not the owner.

## Counts

Blockers 5 (B1-B5), majors 12 (M1-M12), minors 14 (m1-m14).
- **Clean:** the 24 fields map one to one to the 24 `⟨LOCK⟩` values, with filler, source and a non-filling checker
  for each. The raw-byte seed hashing and the §23a hash commands are right. The q9-q11 and OS values recompute.
- **Not ready:** H1 is not ready as staged. B1-B3 and B5 need engineering script changes, and those scripts' hashes
  lock at H1. B4 is a runbook fix.
