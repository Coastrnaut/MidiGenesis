# Merge log: audit files into `docs/lab/paper/reviews.md`

Research, 2026-12-09 (EST). Rule: [consolidation-map-addendum.md](consolidation-map-addendum.md), rows whose
destination is `reviews.md`. Pin: research/paper 741f97b05. No source file was deleted; the cut comes later.

Disposition counts: F = fixed (with commit), D = deferred (with id or item), R = rejected (with reason),
O = open, N = checked, no change needed.

## Merged (15)

| File (commit) | Section in reviews.md | Findings | F | D | R | O | N | Notes |
|---|---|---:|---:|---:|---:|---:|---:|---|
| `rev06-manuscript-edits.md` (687eda93a) | REV-06, merged detail | 40 | 39 | 0 | 1 | 0 | 0 | 35 edits (E01-E22, R01-R11, L01-L02) plus 5 not-done items; 4 of those fixed later; Section 6 left unchanged on purpose |
| `rev09-narrowings.md` (ce69d9197) | REV-09, merged detail | 21 | 21 | 0 | 0 | 0 | 0 | 12 reasons, the C12 claim, 8 nodes. Commit says "14 reasons": the two lists share C07-R3 and C09-R1 |
| `rev16-split-map.md` (a20ebd4bc) | REV-16, merged detail | 8 | 7 | 0 | 0 | 1 | 0 | The map and its 7 lead decisions applied in febaab8dd, 354e86c4b; full review-wave merge open |
| `technical-report-assembly.md` (a60297e8e) | REV-16, merged detail | 12 | 9 | 0 | 0 | 1 | 2 | Choice 9 found nothing; choice 10 is empty slots by design; choice 12 open (open item 22) |
| `rev17-delta-check.md` (8b0f62aa0) | REV-17, merged detail | 14 | 12 | 0 | 0 | 2 | 0 | 11 fixes (738e97a45) plus 3 notes: plan fixed (cd15d9e4d), item-after-35 recheck open, study name open |
| `rev17-leftovers.md` (1cb810f3d) | REV-17, merged detail | 5 | 4 | 0 | 0 | 1 | 0 | Items a-c fixed; SCoRe/Tan/Angermeir fixed later (6ebfbb92d); rerun open (XR-23) |
| `rev17-leftover-fixes.md` (687eda93a) | REV-17, merged detail | 6 | 2 | 0 | 0 | 1 | 3 | Fixes 1-3 verified; fix 4 (687eda93a), fix 5 (7e01158d3); RP-001 read open (open item 21) |
| `rev17-remaining-checks.md` (d97e22a0e) | REV-17, merged detail | 7 | 7 | 0 | 0 | 0 | 0 | 3 sources checked; 7 record fixes in 6ebfbb92d |
| `directness-disagreements.md` (d4fd298fd) | 4.1 | 5 | 3 | 0 | 2 | 0 | 0 | RetryBench, MOODS, side-note and 40 unrated links fixed in 7e01158d3; SeraEdit and the 8 per-reason differences rejected as errors |
| `uncounted-direct-ratings.md` (7e01158d3) | 4.2 | 45 | 10 | 0 | 0 | 0 | 35 | 3 borderline rows and the one-reader limit kept as caveats |
| `track-c1-record-check.md` (c094637f9) | 4.3 | 3 | 2 | 0 | 0 | 1 | 0 | 4 records pass; gaps 2-3 fixed (32c168faf); gap 1 open as a stated limit |
| `songwriter-guide-review.md` (2eaf3e6a8) | 4.4 | 24 | 24 | 0 | 0 | 0 | 0 | Fixed in 344a6282a |
| `songwriter-guide-edits.md` (344a6282a) | 4.4 | 24 | 24 | 0 | 0 | 0 | 0 | 23 by the agent, S11 by the lead with corrected text |
| `c05-c20-manuscript-edits.md` (9a074da35) | 4.5 | 12 | 9 | 0 | 3 | 0 | 0 | Edits 1-8 and edit 9 fixed (738e97a45); 3 optional items not taken (wording already matches) |
| `manuscript-fix-pass-2026-12-09.md` (738e97a45) | 4.6 | 29 | 29 | 0 | 0 | 0 | 0 | 0 skipped; 2 optional items not taken (counted under 4.5) |

## Not merged

| File | Reason |
|---|---|
| `consolidation-map-addendum.md` | Still in use: merges "once the cut is done" |
| `doc-cut-decision-packet.md` | Merge last: owner decisions 1-7 still open |
| `x06-research-closeout-checklist.md` | Merge last (live until the X06 closeout); destination README |
| `goldens-second-pass.md` | Hand-off first (engineering); its one line in section 4 waits for that |
| `rev04-x8-disclosure.md` | Main destination TR §6; REV-04 in reviews.md already covers it |
| `experiments-discrepancies.md` | Main destination `experiments.md` through the inventory draft, not yet merged; its X4 item is in 4.6 |

## Findings with no disposition

None. Every finding in the 15 files has fixed, rejected, open or no-change-needed. Items left open are listed in
the reviews.md sections and, where they block work, as open items 4, 7, 21 and 22.
