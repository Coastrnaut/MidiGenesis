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

Recount command (Git Bash, worktree root; prints one line per heading and a total):

```sh
git show HEAD:docs/lab/paper/v2/rp031-report.md | awk -F'|' '/^#/{h=$0} /^\|/{ if($0 ~ /---/){next} n=0; for(i=2;i<NF;i++){ if($i ~ /^ *$/) n++ } if(n>0) c[h]+=n } END{t=0; for(k in c){print c[k]"\t"k; t+=c[k]} print t"\tTOTAL"}'
```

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
| | | | | | |

Fill order: §5 steps 1-17 as registered; then the report status line changes from "SKELETON, no results" to "filled
<date EST>, trace in docs/lab/research-review-audit/rp-031/fill-record.md" (FR-013). The registered sections (§1, §2,
§5, §8-§10) keep their bytes (SC-007: `git diff` shows only table cells and the status line).

Checks at the end of the fill: method-8 pins recompute equal (§3); recount TOTAL 0 (§2); no pooled statement with any
lane, supplement block outside §5 or RC1 entry (FR-007); every paired interval labelled method 8 (FR-006).

## 5. Non-writer review sheet (after the fill; empty)

| Field | Value |
|---|---|
| Reviewer (agent or session id; wrote no part of the fill) | |
| Time EST | |
| Items re-traced | all numbers in T3, T4 and §7; every third filled T7 cell from P001 |
| Findings (slot, issue, citation) | |
| Re-check of fixed items | |
| Verdict (PASS / FAIL) | |
