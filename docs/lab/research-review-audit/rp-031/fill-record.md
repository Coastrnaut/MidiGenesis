# RP-031 fill record: RC1 stage 2 registered analysis and report (rescoped 2026-12-10)

Written 2026-12-10 ~19:30 EST by a research agent, outcome blind: no run folder, MidiGenesis-out content, cells file,
lane-log result field or rulings-2026-12-10.md was read; no holdout path was searched or opened. 0 USD; no build, binary
run, token or send. Spec: `specs/rp-031-rc1-stage2-report/`. Status: **prepared** (sections 1-3 and the empty sections
4-5). Sections 4-5 are filled only after T6 (spec FR-004, FR-008).

Hash rule: every repository file is hashed as its git blob (`git show <rev>:<path> | sha256sum`), because the Windows
worktree may hold CRLF copies whose sha256 differs from the committed bytes.

## 1. Pins (research/paper, 2026-12-10)

| File | Last commit | sha256 (git blob at HEAD) | Role |
|---|---|---|---|
| `docs/lab/paper/v2/rp031-report.md` | 80cbdef5a | `3f1b638f50cbd42c8ebe5d200991db7023031c3586d696184bd1d82f21145682` | skeleton to fill (the inventory below is counted on this blob) |
| `docs/lab/paper/v2/rp031-protocol.md` | fe59cd5bf | `f84834c571e35f10b14fccb6f9ede7e549fdb60eb8f540718ebd0c3b01ddd80c` | registered text (matches the registered prefix f84834c5 in the report's §2) |
| `docs/lab/paper/v2/paid-supplement-draft.md` | 3f8fe9f98 | `cbab5b650109fbd698444259269b3ab53cec83192a3435de0a36e3321a57138b` | registered text (matches prefix cbab5b65) |
| `docs/lab/paper/v2/rp031-stage1-commands.md` | 7d4e65853 | `855b28945dde40f51c7fb82e22b8dbf8d764619877c8fb4e9e24c9e007953991` | pre-analysis rulings (R0-R10 of the report's §8) |

If the skeleton blob differs at fill time (a later ruling edit), the inventory in §2 is recounted on the new blob
before any slot is filled (spec edge case).

## 2. Slot inventory (empty cells of the skeleton)

Counting rule (research D3): an empty slot is an empty cell in a data row of a result table; header rows, separator
rows and the column-definition tables are excluded; a cell pre-filled by design (T1 arm R cost "0 (design ...)", the
"—" Holm cells of T4's PP rows) counts as filled. "unknown (reason)" and "n/a (reason)" count as filled after T6.

To recount by hand, open the report and go through its result tables one by one. In every data row, count the cells that
have nothing between their two vertical bars. Add the counts of the rows under each heading, then add the headings for
the total. The numbers below are for the empty skeleton pinned in section 1; no command is needed.

| Table | Empty cells in skeleton | Shape at fill | §5 step that fills it | Source type to cite |
|---|---|---|---|---|
| §3 Provenance and C2 | 16 (one template row) | 16 per paid command line | 3 | each line's result.json, redacted wire log, checkpoint, index.csv; out-repo commit |
| §4 Attempt ledger | 11 (one template row) | 11 per attempt, plus the totals row (5 items) | 1, 4 | operator log, run notes, `RV spend-total` output |
| T1 Cost per arm | 69 | fixed (7 arms x 10, R cost pre-filled) | 16 | wire logs per cell |
| T2 Validity per arm | 56 | fixed (7 x 8) | 5, 8 | cell map, validate and compile outputs |
| T3 Adherence | 36 | fixed (5 x 6 + 1 sensitivity row x 6) | 9, 10 | lab attributes outputs per realised song |
| T3b Undefined key | 25 | fixed (5 x 5) | 9 | lab attributes outputs (realised key confidence 0) |
| T4 Comparisons | 45 | fixed (6 rows; Holm cell only on ITT rows) | 11, 12, 13 | stats describe, paired and adjust outputs; diffs JSON |
| T5 C2 block | 4 | fixed | 14 | cell values of C and C2 |
| T6 Variance block | 4 | fixed | 15 | arm A and var-A cell values |
| T7 Per-brief | 10 (one template row "P001 ... P030") | 30 rows x 10 = 300 | 5, 9, 14, 15 | cell values; truncation counts from result.json |
| §7 Cost per cell | 12 | fixed (4 x 3) | 16 | wire logs per cell |
| **Skeleton total** | **288** (recount above, 2026-12-10) | fixed tables 251; template rows expand at fill | | |

T8 (Qwen stratum) has no empty cell: it stays "not part of this release (ruling 50ee0f937)". §9 limitation 3 carries
the one stage 1 fact already reported in the command file. Acceptance (SC-002): the recount gives TOTAL 0 on the filled
report.

## 3. Method-8 pins (spec FR-003, FR-012)

Method 8 stays the RC1 method: paired intervals printed by the RC1 code are Newcombe's method 8 (plain phi), whatever
label the output carries (steer.md 844e3741f §8; b106 F-01). The report adds no method-10 number (RP-208, MG-1129).

| Item | Reference | sha256 | Recompute |
|---|---|---|---|
| `scripts/experiments/stats.py` | freeze commit 3190b5597 | `b037dabbfcbae259f52f1dd23c9884ac3c4c1f91af43d53a8f5a68f851d5fe59` | `git show 3190b5597:scripts/experiments/stats.py \| sha256sum` |
| `src/analysis/experiment_stats_proportion.cpp` | freeze commit 3190b5597 | `01b08b876fe2558f06302f6dfa79ac4da8ced6d9ed34947ae8789820cb9bcf1e` | `git show 3190b5597:src/analysis/experiment_stats_proportion.cpp \| sha256sum` |
| `midigenesis_ws.exe` (runs `studio stats`) | bin-root manifest cddd8b152 (`docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt` line 28) | `5d935f57bd2d9e8b8a1bfbce4ee79f7b82c4966816fbfd5c1d920af3d38bef77` (16901120 bytes) | `grep midigenesis_ws.exe` on the manifest; the frozen binary is re-hashed by the lead, not by research |

Note: both source files differ on the current research/paper HEAD (later, post-freeze work). HEAD is not the reference;
only the three values above are. A mismatch at fill time stops the fill and is reported to the lead (FR-012).

## 4. Trace table (after T6; empty)

One row per filled number. Only files released at or after T6 count (spec FR-004).

| Slot id (table.row.column) | Value | File (repo-relative) | Out-repo commit | sha256 | §5 step |
|---|---|---|---|---|---|
| §4 attempts, rows 1-73 | 73 rows | `rp031/stage1/attempts.md`; `rp031/stage2/room.log`; each line's `wire.jsonl` | 685c6d3fe9 | 67dd246e...f45; b219b433...721; wire logs per line in xc07-provenance.tsv | 4 |
| §4 totals, share before and after | 59.320934; 130.396822 | `rp031/stage1/00-spend-total.txt`; `rp031/stage2/close-spend-total.txt` | 685c6d3fe9 | ae237bb3...2a0; bc1003d8...cf0 | 1 |
| T1, all rows but R | 6 rows | `wire.jsonl` of every stage 1 and stage 2 line; repairs from `cells.jsonl` and `result.json` | 685c6d3fe9 | per line in xc07-provenance.tsv; cells files below | 10, 16 |
| T2, T2b, T4b, T5, T6: recorded counts and zeros | as printed | `cells.jsonl` (`status`, `error`): `stage1/02-ab`, `stage1/03-d`, `stage2/b5-ab`, `stage2/b5-d`, `stage2/var-a`; `result.json` (`plan.status`, `plan.reasons`) of the C and C2 folders | 685c6d3fe9 | dcc5c49f...7af; f6172ae2...8e8; f4fc6891...937; 9ddca0b3...3b5; f83082e8...d6d; C and C2 in xc07-provenance.tsv | 5, 8 |
| T3, T3b: arm A median 0.000, arm B row, range minimum 0.000; T4: n pairs, C vs B PP row | as printed | follows from the failed cells above and the registered rule that a failed cell is 0 | 685c6d3fe9 | as T2 | 9, 12 |
| T7 adherence cells, and T3 to T6 which follow from them (added 2026-12-23) | as printed | `rc1/round-level/xc13/score-*/ARM/stdout/BRIEF_sPLAN-eSONG.txt` (arm R: `BRIEF.txt`) | 211edc707 | per file in `XC13-FILES.sha256` (66366852...4c12) | 9, 12 |
| T7: zeros, truncated counts, notes | 30 rows | as T2; truncated counts from the role results in each C and C2 `wire.jsonl` | 685c6d3fe9 | as T1 and T2 | 5, 9 |

Partial fill, 2026-12-12 EST (XC-13). Values computed by `docs/lab/research-review-audit/xc13_tables.py`; file paths are
relative to MidiGenesis-out; hashes shown as first 8 and last 3 characters. Before the first edit the skeleton's LF sha256
was 9f65d7524fa9ee6be18ab203e6f3832f9577f2d6e7ccddccd5c3ee56e24f5eb7, equal to deviation 003. The method-8 pins of
section 3 recompute equal for both source files; the exe was not re-hashed. Sections 1-3, 5 and 7-10 of the report are
byte-identical. Outside the table cells, the title's status words, the status paragraph, the heading of section 6 and the
totals line of section 4 changed. The values-first-seen line was not written before the files were read; they were read on
2026-12-12, after the verdict of rulings section 175. Cells reading "pending" get their rows after the lead's offline step.

Fill order: §5 steps 1-17 as registered; then the report status line changes from "SKELETON, no results" to "filled
<date EST>, trace in docs/lab/research-review-audit/rp-031/fill-record.md" (FR-013). The registered sections (§1, §2,
§5, §8-§10) keep their bytes (SC-007: `git diff` shows only table cells and the status line).

Checks at the end of the fill: method-8 pins recompute equal (§3); recount TOTAL 0 (§2); no pooled statement with any
lane, supplement block outside §5 or RC1 entry (FR-007); every paired interval labelled method 8 (FR-006).

## 5. Non-writer review sheet (after the fill; empty)

| Field | Value |
|---|---|
| Reviewer (agent or session id; wrote no part of the fill) | R115, wrote no part of the fill |
| Time EST | 2026-12-23, 12:11 EST |
| Items re-traced | all numbers in T3, T4 and §7; every third filled T7 cell from P001 |
| Findings (slot, issue, citation) | one sentence on P021 was wrong (report section on limits); no number was. All of T3 to T7 were counted again, not only the sample above |
| Re-check of fixed items | the P021 sentence is corrected in the report and the manuscript; the research lead read the stored keys: G major in R-3 and R-4 low, D major in every RP-031 song |
| Verdict (PASS / FAIL) | PASS (request-log figures of arms C and C2 not checked, see `p1-items-to-the-end-1223.md`) |
