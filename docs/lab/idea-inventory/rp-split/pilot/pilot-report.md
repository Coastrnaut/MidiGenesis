# rp-split pilot: compact in-ledger form, measured bytes

Brief: `docs/lab/idea-inventory/rp-split-pilot-brief.md` at b80cd665f, plus three owner refinements of 12-12 relayed
by the coordinator: (1) "just drop the informational findings"; (2) rejected ideas go into one item and measured
results into their own items; (3) "make research items for results on the reesearch ledger, combine all the rejected
ideas into one sweeping research item".

## Sample as run

- The sample for each record is the first 200 table rows whose subtype is c-research or c-theme-residual. That is 600
  rows. They end at table row 209 for RP-250, row 448 for RP-252 and row 344 for RP-257.
- The c-none rows inside table rows 1-200 were classified by reading them. There are 350: 9 in RP-250, 200 in RP-252
  and 141 in RP-257.
  - 44 are rejected ideas, all in the single item P-REJ.
  - 11 are measured results, in items P-M01 to P-M04.
  - 295 are dropped. They appear in the map with `dropped:owner-2026-12-12`.
- Files:
  - `pilot.json`: the form.
  - `pilot-map.tsv`: 950 rows, each exactly once. 240 are `claim`, 301 `merged`, 114 `archive` and 295 `dropped`.
  - `work/auth-*.json`: the hand-written grouping and claims.
  - `work/assemble.py`, `work/bytes.py` and `work/recover.py`. These do byte counting and also mechanical assembly:
    they expand aliases into locators, assign source keys by frequency and write the map. No claims or groupings come
    from code. This is more code than the brief's "byte counting only", and is stated here.
- Every item has `rev` f91f77541, the pin that the blob locators name.

## 1. Bytes (real serialized bytes of pilot.json)

The file is 67,853 bytes in compact JSON (UTF-8, `ensure_ascii=False`).

| Part | Items | Findings | Rows covered | Header bytes | Finding bytes |
|---|---|---|---|---|---|
| src dictionary (216 path keys plus a 221-byte alias legend) | - | - | - | 11,958 | - |
| c-research items (P-001..P-045) | 44 | 210 | 486 | 15,756 | 32,482 |
| archive items (P-027, P-046) | 2 | 2 | 114 | 260 | 1,401 |
| P-REJ (rejected ideas) | 1 | 19 | 44 | 374 | 2,880 |
| P-M01..P-M04 (measured results) | 4 | 11 | 11 | 1,175 | 1,498 |

The source dictionary is 17.6% of the file. Most paths are used by one locator only.

## 2. Bytes per row and projection

Per-record bytes count the record's own items plus the src entries those items use. Shared paths are counted once per
record, so these figures are slightly conservative.

| Record | Items | Bytes | Bytes per row (200 rows) |
|---|---|---|---|
| RP-250 (records) | 27 | 28,165 + 6,168 src | 171.7 |
| RP-252 (literature) | 12 | 15,171 + 1,520 src | 83.5 |
| RP-257 (agents and process) | 7 | 6,609 + 3,672 src | 51.4 |
| Pooled | 46 | - | 102.2 |

The rates differ by topic:
- The RP-257 sample is mostly second readings of RP-252's screening tables. Those 112 rows went to one archive item.
- RP-252 is mostly file-segment pointers that merge well: 20 search-log segments became one finding.
- RP-250 is content-dense product and record findings. It is the safest rate to plan with.

Projection on the coordinator's base of 3,742 kept findings (3,720 c-research plus 22 residual):

| | Pooled rate (102.2) | All at RP-250 rate (171.7) |
|---|---|---|
| ledger.json now | 366,638 | 366,638 |
| c-research findings, 3,742 rows | 382,432 | 642,501 |
| P-REJ: 44/350 of 2,054 c-none rows = 258 rows at 102.8 B | 26,531 | 26,531 |
| P-M items: 11/350 of 2,054 = 65 rows at 283.0 B | 18,269 | 18,269 |
| **Projected ledger total** | **793,870** | **1,053,939** |
| Headroom against 1,500,000 | 706,130 | 446,061 |

The c-none projection uses the sample's proportions: 12.6% rejected, 3.1% measured and 84.3% dropped. The dropped rows
cost 0 bytes.

Count notes:
- Reading the tables with a CSV parser gives 5,794 data rows for RP-239..258, against 5,796 in the brief.
- By subtype, that is 3,718 c-research, 22 c-theme-residual and 2,054 c-none. The coordinator's 3,742 is used above
  as instructed.
- The 223 addenda rows are outside the base. A CSV parse of `findings/*-addenda.tsv` finds 174. At the RP-250 rate,
  223 rows would add about 38,300 bytes, and the total stays under budget.

## 3. Recovery check (seed 1, 20 of the 600 sample rows, `random.Random(1).sample`)

Each row is found by its alias in a finding, or inside an alias range. The locator is decoded through `src`, and the
next decision is the item's `act` and `acc`. Every locator contains the row's own path and lines.

| # | Row (alias) | Item / finding | Result | Reason |
|---|---|---|---|---|
| 1 | RP-250 i44011 | P-001 f1 (merged) | pass | Missing result.json fields kept in the merged claim; act mg with a test acceptance. |
| 2 | RP-257 w28:30 | P-046 (archive) | pass | Duplicate segment of C13 screening; locator kept; item title points to P-029/P-030. |
| 3 | RP-250 c395 | P-026 f3 | pass | "Bibliographic integrity is not musical effectiveness" kept; rule acceptance. |
| 4 | RP-252 x27:68 | P-030 f7 | pass | C17 includes 92 and 96 and "49 marked irrelevant" kept. |
| 5 | RP-250 i43721 | P-005 f1 (merged) | pass | No album revision kept, plus E32 part 2 not run; acceptance names mg.album/1. |
| 6 | RP-257 w26:23 | P-043 f1 (merged) | pass | Segment lines 16681-17160 are in the locator; re-read study. |
| 7 | RP-257 w25:25 | P-041 f1 (merged) | pass | Inventory segment 1501-1700 is in the locator; spot-check study. |
| 8 | RP-257 w25:48 | P-042 f3 (merged) | pass | Idea and crosswalk table kept; destination rule. |
| 9 | RP-252 i20206 | P-033 f8 | pass | Validator revision vs resampling control kept with "no music study". |
| 10 | RP-252 x22:23 | P-028 f1 (merged) | pass | Search-log lines 910-983 are inside the range locator; rerun study. |
| 11 | RP-250 i43307 | P-005 f2 | pass | auto/run-N vs auto-album/run-N kept. |
| 12 | RP-257 w26:15 | P-043 f1 (merged) | pass | As in #6. |
| 13 | RP-250 c83 | P-023 f4 (merged) | pass | The row only said "technical report labels; no MG", which is kept. Little content to lose. |
| 14 | RP-252 i20311 | P-039 f4 | pass | Hard vs soft rules with violation counts kept. |
| 15 | RP-257 e1:43 | P-046 (archive) | pass | Second reading of C15 119-218, also held as RP-252 xr:41 in P-030. |
| 16 | RP-250 i44250 | P-019 f1 | pass | sha256 vs blob correction note kept with "do not edit". |
| 17 | RP-257 w25:21 | P-041 f1 (merged) | pass | As in #7. |
| 18 | RP-252 x27:79 | P-030 f8 (merged) | pass | "677-684 off-topic abstracts" kept. The listed abstract topics (seeded logs, wearables) are lost but are not decision-relevant. |
| 19 | RP-252 x24:45 | P-029 f2 (merged) | pass | C09 1-82 direct read is in the locator. |
| 20 | RP-250 i43328 | P-015 f3 | pass | Fixed working-tree path and the pinned commit+sha fix both kept. |

Result: 20 of 20 pass.

What a merged segment pointer keeps is its exact lines in the locator. Its one-line description of that segment is not
kept. For example, "C12-R3 to C13-R1" is recoverable only by opening the locator.

## 4. Deficit

None. Even with every row costed at the densest record's rate, the projected ledger total is 1,053,939 bytes, which is
446,061 under 1,500,000. Nothing was truncated.

Risks that could move the figure:
- The pooled rate benefits from RP-257's duplicate-heavy sample.
- The src dictionary grows with distinct paths, roughly linearly in this sample.
- Claims were held to about 150-200 characters. Some merged findings in P-030 run to about 220 characters because they
  list include row numbers.

## Classification notes for the c-none rows

- **Rejected (P-REJ, 19 findings over 44 rows).** These are the rows marked "superseded or rejected, kept as history",
  plus CS-0254, which was rejected by the owner rule against participant studies. Where the table gives no reason, the
  claim says "reason not stated". Reasons were added only where a standing rule plainly covers the idea: no
  participant study, no specialised neural music models or training, the C++ tooling rule, the narrow docs-Python rule
  and its parking, the exploratory freeze, and the 6-8 agent resumption.
- **Measured (P-M01..P-M04, 11 rows):**
  - X4 refusal split 56/80.
  - 360 unlogged analyze runs.
  - Census agreement.
  - CRLF hashes 0/20.
  - Fuzz stack overflow.
  - Literature effect sizes (10.8 and 14.8 points; 15% out of range; no failures).
  - Inventory counts (52 copies, 459 empty commits, 226/168/58 matches).
  - i40302 and i40304 are marked superseded, but they carry counts, so they went to measured.
- **Dropped (295 rows):** done or shipped records, process and role rules, owner decisions, coverage tables and file
  pointers. x25:44, the rejected register, is dropped as a c-none duplicate because its c-research twin w25:44 is kept in
  P-042 and points to P-REJ.

## 5. Measured-result check (Codex 11.7.172)

Every measured-result finding in the sample must keep its denominator (n, k of N, or the count it was measured on) and
its locator in its destination item. Each locator is decoded through `src` in pilot.json.

| Item | Alias | Locator | Denominator before | Fixed claim keeps |
|---|---|---|---|---|
| P-M01 | i21412 | yes (C19.json:2146) | yes (56 of 80) | unchanged |
| P-M01 | i21116 | yes (C14.json:1771) | yes (360 runs, the count measured on) | unchanged |
| P-M01 | i7351 | yes (manuscript.md:1268-1272) | **no** | 0 of the planned same-binary runs done; the source says none has run, so "said to agree" was also wrong |
| P-M02 | i22062 | yes (blob de814385c259:157) | yes (0 of 20) | unchanged |
| P-M02 | i30811 | yes (deviations.md:209-211, item 26 E15) | **no** | seen once on a development build, 0 release-build runs |
| P-M03 | i22222 | yes (blob c5c4a3a32e4d:70) | **no** | paired on 600 frozen failures, equal budgets, two model families |
| P-M03 | i22546 | yes (blob bd592006e669:58) | **no** | 85.11% in range on valid files only; 119 of 238 outputs invalid |
| P-M03 | i20617 | yes (C06.json:1832) | **no** | N=17 between subjects; 0 vs 6 failed validations |
| P-M04 | i40302 | yes (lab-inventory.csv:175) | **no** | 52 of 474 feature-map files |
| P-M04 | i40304 | yes (lab-inventory.csv:1920-2407) | **no** | 459 of 2,661 inventory rows |
| P-M04 | x25:41 | yes (c-ledger-proposal/missing.md:1-26) | **no** | 226 of 226 features (168 pass, 58 pending); 45 of 226 scope texts |

Result:
- Locator present: 11 of 11.
- Denominator present: 3 of 11 before the fix and 11 of 11 after. That is **8 fixes**.
- The denominators were read from the cited sources at the pin, or in the research worktree where the pinned line
  numbers have moved.
- The fixes raised the measured-result bytes from 2,461 to 3,113. The projection above is updated.
