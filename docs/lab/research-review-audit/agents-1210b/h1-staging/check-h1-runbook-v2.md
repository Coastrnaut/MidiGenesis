Writer: non-writer reviewer (doc-only). This session wrote none of the subject files, the red team, the design, the
rulings or engineering's scripts.

# Check of H1 runbook v2 and dry-run checklist v2

Written 2026-12-10/11 (EST), doc-only, outcome-blind. Nothing was run except read-only git commands (no script, no
build, no paid call). Not read: cells files, MidiGenesis-out, lane logs, run outputs, prompts.md, results, any holdout
path. Rulings were read only from "## 134." to "## 144.".

**Subjects (research/paper HEAD `21efd823c`):** `h1-staging/h1-runbook-v2.md`, `h1-staging/dry-run-checklist-v2.md`.
**Checked against:** `h1-staging/redteam-h1-runbook.md` (blob `adbfb7ef…`), design `b105/part-1-design-v7.1.md` (blob
`46374faf…`; §21 item 1, §25 Timing, glossary), rulings §134-§144, and engineering's scripts at the tip of
`run/study400-prep` (`00b1c65eb`, read with `git show`): `roots_record.py`, `manifest.py`, `extract_profile.py`,
`models_page.py`, `rc1_lanes.json`, and `.gitattributes`.

## Verdict: NOT READY (4 B, 6 major, 11 minor)

The runbook was written against rulings §134-§142 (its header, line 14-15: "rulings §134-§142") and was committed in
the same commit as ruling §144, after §143. It applies neither. §144 O-R3 reverses the row-1 rendering, §144 O-R2
changes what the extraction must do, and §143 adds a pre-H1 RT check. The extraction script at the branch tip also
reads two status fields. The 31 red-team dispositions are otherwise sound, and every number I recomputed matches.

**Recomputed here (all equal to the runbook):**
- Design blob `46374fafe68b6c83a46a948d3bb824d74992b3fe`. The H1 byte range is 135481 bytes, sha256 `66d1fc94…08b08`.
- grammar-v3 blob is `df56416b…`, f16-table-v2 blob is `2ea9a5bc…`, runbook v1 blob is `956fe9bd…`, red-team blob is `adbfb7ef…`.
- ST template sha256 is `4a1c4e66…726c3`.
- The six q9-q11 sha256 prefixes match rows 12-17.
- The last commit touching b136 is `0da9bbdac…`, at 18:49:23 -0500.
- `.gitattributes` at `00b1c65eb` holds `scripts/experiments/study400/** text eol=lf`.

## Blockers

**B-1. §144 O-R3 is not applied (row 1, 3b, step 6, step 7, 9a, E4, R4, O-R3).**
- §144 O-R3 reads: "the lock-block field 'manifest roots' holds the roots record copied byte for byte. The sha256 of
  the committed roots-record blob is stated beside it in the H1 record". The design glossary says the same: "copied
  byte for byte into the lock-block field".
- The runbook still does the opposite:
  - Row 1 rendering: "`<64 hex> (sha256 of git blob …el-roots-record.txt at <40-hex commit>)`".
  - 3b: "There is no one-line form. The lock value is the sha256 of this file's committed blob".
  - Step 6 has a "Reading of design §25 b194-C1 under §142 B1", and O-R3 is still listed as open.
- Knock-on: `roots_record.py` writes a multi-line file. It has class lines, a blank line, "Basis" (with absolute local
  paths), lane lists, per-run citations and flags. A byte copy therefore changes:
  - the lock-block line counts in step 7 ("changes exactly 21 lock-block lines") and in 9a ("exactly the 23 lock-block
    lines");
  - checklist R4 (21/22/23 lines);
  - checklist E4 ("rendered as runbook row 1, fits one line").
- **Fix:**
  - Row 1 = the committed roots-record blob bytes, copied verbatim.
  - State exactly which bytes are copied (the whole file, or only the class lines) and how they sit after
    `manifest roots: `.
  - Recount every line and `⟨LOCK⟩` check from a dry-run fill.
  - Put the blob sha256 beside the copy in the 9e record. RT checks both.
  - Close O-R3 as ruled.

**B-2. §144 O-R2 is not applied, and the extraction script has no per-line T_cut filter.**
- §144: "The extraction uses only lines whose own timestamp is at or before T_cut, and the H1 record states the number
  of lines excluded and the number of files affected", with a rule for lines that have no timestamp.
- The runbook says the opposite:
  - 9e still discloses "listed whole … including requests written after T_cut".
  - O-R2 still offers the "last commit before T_cut" alternative.
  - §10 and E3 define the extraction without the filter.
- `extract_profile.py` at `00b1c65eb` has no `--t-cut`, reads no timestamp, and counts no excluded lines.
- Wire lines carry `utc` on both dispatch and result rows (`tests/tools/real_validation.cpp` at `3190b5597`, lines 467
  and 526), so the filter can be built.
- The script hash locks at H1, so this must be fixed before H1.
- **Fix:**
  - The script gets `--t-cut`, reads `utc` for selection only, applies the no-timestamp rule, and logs the
    excluded-line and affected-file counts.
  - §10, 4d, E3 and 9e are updated to match.

**B-3. The extraction reads status fields outside §21 and §144 O-R1.**
- `extract_profile.py` reads `failed_before_sending` and `failure_kind` and drops `timeout` and `cancelled` result rows
  from latency.
- §144 O-R1 allows only `event`, `id` and `model`, and only to select requests.
- Design §21 RT PASS needs "0 status, Q, lane or arm fields read" and forbids any "status … or outcome filter".
- Runbook 4d ("no status … field is read") would FAIL on this source. A post-H1 FAIL cannot be fixed.
- §143 requires only that the source line *shows* that wall_ms covers one request with no retries. It does not
  authorise filtering on failure fields.
- **Fix:** EL removes the two fields and the exclusion, or research rules on them before step 4d. Then 4d and E3 name
  the allowed selection fields exactly: `event`, `id`, `model`, plus `utc` from B-2.

**B-3 is the same issue as engineering's own §143 latency exclusions, so it may need a research ruling rather than a
code change.**

**B-4. §143 is not applied in the runbook.**
- §143 requires three things:
  - RT checks, before H1, the source line that writes `wall_ms` (send to last byte, one request, no retries);
  - the mapping, its path:line and its definition are printed in the extraction log;
  - the same are stated in the H1/H2 record. The fallback is "absent".
- The runbook has no step for this RT check. 9e omits the mapping. P10 and O-R1 still treat `wall_ms` as unruled.
- The script cites `tests/tools/real_validation.cpp:472-474,517 at 3190b5597` and a trace at
  `C:/GIT/MidiGenesis-tmp/study400/wall_ms-trace.md`. That trace is outside git, so RT cannot check committed bytes.
- RC1 lanes ran on more than one binary (frozen, P1's own build, reserve builds). The runbook does not say which
  source commit or commits the line must be shown for.
- **Fix:**
  - Add RT check 4f: the line at the source commit of each binary class that wrote the listed wire logs, or a
    statement that one commit covers all of them.
  - The trace is committed.
  - 9e states the mapping, its path:line and its definition.
  - P10 and O-R1 are replaced by citations of §143 and §144.

## Majors

**M-a. Late-committed lane records drop out silently.**
- File time is the first-add *committer* time (§142 B5). The runbook orders things as: lane end times < T_cut, then
  the note, then the pin.
- No step requires that each lane's records were *committed* before T_cut. A last lane whose records reach
  MidiGenesis-out after T_cut gets file time >= T_cut. Both scripts then count it only as "late", and RT 4a, which
  counts files < T_cut outside a root, does not catch it.
- **Fix:** 2b passes only if every lane's last record commit at `<PIN>` is < T_cut. Also, the manifest's "at or after
  T_cut" count must be 0, or each late file is listed and explained in 4a.

**M-b. The extraction hashes and parses the manifest's working file.**
- `extract_profile.py` uses `open(a.manifest, "rb")` and hashes those bytes.
- This repository has `core.autocrlf=true`, and `h1-record/` has no `eol=lf` attribute (`git check-attr` returns
  none). A CRLF checkout gives a manifest sha256 different from the blob sha256 in the H1 record. It also breaks the
  `…([0-9a-f]{40})$` header regex, because of the `\r` before the line end.
- This is a B2 gap.
- **Fix:** read the manifest as a git blob (`--manifest REV:PATH`), or add `eol=lf` for `h1-record/**` before any
  record is committed. Add a CRLF case to E3 and E7.

**M-c. The filled design sits staged in the index across steps 6-9 while record commits are made.**
- The seed log, the recompute records and other research commits all land in the same period.
- A plain `git commit` in that worktree would commit the filled lock block, seed commitment included, before H1. §0
  allows pushes of pre-H1 record commits.
- **Fix:**
  - Do the fill in a dedicated worktree, or make every interim commit with `git commit --only -- <path>` after
    `git diff --cached --name-only` shows only that path.
  - RT and PM read the staged copy by blob id (`git rev-parse :<path>`, then `git cat-file blob <id>`), because
    another worktree's index is not visible.

**M-d. The runbook's script interface does not match the scripts at the tip.** The runbook claims "Section 10 lists
that interface", and 3a requires EL to show each item, so step 3 would fail as written:

| Item | Runbook says | `00b1c65eb` has |
|---|---|---|
| manifest roots argument | `--roots <committed roots record>` | `--roots-repo DIR --roots REV:PATH` |
| manifest header | script path, commit and blob sha256 | blob sha256 only; adds absolute local repository paths |
| extraction arguments | `--repo --rev <PIN> --manifest --model --out` | no `--rev` (the pin is read from the manifest header); no `--t-cut` |
| extraction run record | script sha, manifest sha, `<PIN>`, T_cut, `--model` | script sha, manifest sha, model, fields read, latency mapping; no `<PIN>` or T_cut |
| roots record line 1 | "names EL as writer" (`Writer: EL`, §0) | `manifest roots (EL roots record, …)` |
| roots script docstring | (§144) byte copy | "the H1 lock-block field … holds the sha256" (stale) |

- **Fix:** align §10, 3b, 3d, 4b and 4d with the scripts, or EL changes the scripts. Either way this is done before
  3a.

**M-e. The seed is not strictly last.**
- Step 5 freshness and step 8's "Not a void" clause allow rows 7 and 8 (model id and page) to change *after* the draw
  ("does not void the seed").
- §142: "the seed is drawn only after every other lock value is fixed".
- **Fix:** either a re-read after the draw voids the seed (one replacement, under N-a), or a research ruling allows the
  exception. As written it is a departure from §142.

**M-f. The shell is not named for the hashing pipelines.**
- These commands are Git Bash only:
  - §0 (`git cat-file blob … | sha256sum`);
  - 2c (`git rev-list … | wc -l`);
  - 3a's equality check.
- 9b is labelled Git Bash, but §0, 2c and 3a are not.
- In Windows PowerShell 5.1, a native pipe or `>` re-encodes the output as text and adds CRLF, so the hash would be
  taken over different bytes. `sha256sum` and `wc` are also not PowerShell commands.
- Only the step 8 seed command is PowerShell, and it is correct (it uses `Get-FileHash` on raw bytes and checks the
  folders before `GetBytes`).
- **Fix:** label every command with its shell. Forbid PowerShell pipes or redirects of blob bytes, or give a
  PowerShell form (for example `git cat-file blob <c>:<p> | sha256sum` run through `bash -c`).

## Minors

1. P9 is now ruled by §144. MG-286, MG-375 and MG-642 stay outside only if their own records predate the freeze;
   otherwise they are class (d). `rc1_lanes.json` lists them outside ("ran 2026-12-08"). 4a item 4 checks the newest
   *commit* date, so it should state that this is the record date that §144 means, or read each record's date.
2. P7 fails today: `00b1c65eb` is not an ancestor of `origin/main` (expected, because the lead's merge is pending).
3. Exit codes: `sys.exit("<text>")` in the self-blob check and the bad `--t-cut` check returns 1, not 2 as the
   docstrings and runbook 3d say. A blob mismatch then reads as "INVALID, stop", which is safe but mislabelled.
4. 2c check 3 (`git rev-list --all --before=…`) sees only local refs. Add `git fetch --all` (no tags pushed) first.
5. Both scripts run `git ls-tree -r <rev>` over the whole output tree and skip holdout by name in memory. §0 says
   "No path containing 'holdout' is listed". Record that this is accepted under the M12 standing rule, or list per
   root.
6. Step 5 command uses a relative script path. Give the full path at the script commit.
7. `str(line["effort"])` turns a JSON null into "None", not "absent". State how a null is counted.
8. Design §25 Timing has RT list the lanes "of each key's lane log". The runbook (m11) uses the PM's extract instead.
   RT's 4a record should state this reading.
9. Checklist v2 E3, E4 and R4 are stale under §143 and §144 (see B-1, B-2, B-4). R10 should name §144 O-R1's
   selection fields.
10. M10 disposition: 9e should add the §143 mapping and the §144 excluded-line and affected-file counts.
11. The roots script's printout says the record's sha256 "equals its git blob once committed under eol=lf", but
    `h1-record/` has no eol=lf (see M-b).

## Item results

1. **The 31 findings against the disposition table.** These close as claimed:
   - B4: row 5 reads "blob of `h1-staging/grammar-v3.md` (P6: `df56416b…`…)", and 4c applies "§138 C4".
   - M1, M3-M9 and M11-M12. For M11, P7 states the check, and P7 currently fails, as expected.
   - m1-m9 and m11-m14. For m14, see the roots first line in M-d.

   These do not close as claimed:
   - B1 is reversed by §144 O-R3 (B-1).
   - B2 is partial (M-b).
   - B3 is not met by the script (B-3) and is superseded by §144 O-R1 and §143 (B-4).
   - B5 is closed apart from the late-commit gap (M-a).
   - M2's interface is mismatched (M-d).
   - M10 lacks the §143 and §144 items.
   - m10 is superseded again by §144 O-R2 (B-2).
2. **§143 and §144 applied:** no. See B-1, B-2, B-3, B-4 and minor 1. "Script commit reachable from main" is applied
   (P7).
3. **Seed:**
   - Drawn after steps 4c, 5 and 7: yes.
   - Two copies, checked equal: yes.
   - Void handling: yes (`.VOID.bin`, one replacement, a second void parks H1).
   - Nothing chosen after a value is seen: T_cut is fixed by rule and research chooses nothing.
   - Exception: the post-draw model-id re-read (M-e).
4. **Stops and push:**
   - No push before 9d: yes.
   - The 9a check-before-commit and the restart rule are clean.
   - Exception: the staged design during interim commits (M-c).
5. **Commands:**
   - Blob-byte hashing is specified everywhere except the extraction's manifest read (M-b).
   - The PowerShell seed command is correct.
   - The shell is not named for the other pipelines (M-f).
6. **Interfaces:** mismatches are listed in M-d. B-2 and B-3 are mismatches with the rulings that the scripts at the
   tip must fix before H1.
