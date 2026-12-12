# Claude idea inventory: final packet (2026-12-11, ~17:35 EST)

Pin f91f77541. Branch research/paper only (never merged to main; synced to review/discovery). Built with `bash docs/lab/idea-inventory/merge.sh`.

## Four counts

| Count | Rows |
|---|---|
| Raw ideas | 7,637 (7,612 unique: w3-s14 restates 25 earlier ids) |
| New feature proposals (crosswalk `b:new`) | 1,318 |
| Amendments to a named MG/RP item (`b:<id>`) | 1,589 |
| Other dispositions | 4,730 = 2,851 verified coverage (`a:<id>`, scope and acceptance read) + 1,879 no destination yet (`c`) |

Status of the raw ideas: 2,446 ledgered, 2,057 implemented, 1,824 partly done, 1,097 missing, 213 rejected or superseded. 621 rows carry a `propose:` decision record (no ledger record exists for the decision).

## How it was read
- W1-W4, re-read rr-s01..s22 (394 files), direct-read dr-s01..s31 (123 exception files), deferred dd-s32..s43 (110 outcome-bearing files, read after the closeout fill bd38525d0).
- Direct-read rule: every line 1..end at the pin, in consecutive ranges; readers that counted, collapsed, filtered or relied on pre-reset reads were sent back and re-read (dr-s09, s10, s15, s17, s08).
- Crosswalk: every finding keyed by path+lines+part, exactly one of a/b/c; `a` only when one item's scope AND acceptance cover the whole finding (multi-item rows downgraded to `b:<primary id>` in xw-11 and xw-16). Ledger source: origin/main 69bdf1c16 (Round 8 ids included).

## Checks (all pass)
- 105 slice manifests, 984 paths: every path has a coverage row in its own part (0 missing). The 109 old "deferred: outcome" coverage rows are superseded by the dd parts.
- 0 ideas without a crosswalk, 0 unrecognised crosswalk values, every merged row 11 columns.
- Holdout: receipts scanned; "holdout" appears only as a feature name, never as content. Briefs now add a name filter after git grep (rulings-2026-12-10.md section 38: pathspec excludes can leak).

## Caveats
- Most `a` calls were judged from ledger scope and acceptance; spec folders were opened only for Round 8 ids and a few others.
- Theme rows (T1-T34) spread over several items are `b` or `c`, not `a`.
- Line ranges are at the pin; some decision records cite origin/main lines (backlog.md, CLAUDE.md).

## Open points closed on 2026-12-12 (RP-763)
- **Coverage.** `merged/coverage.tsv` names 1,537 files. 1,517 have a row that says read in full. The other 20 are the
  binary `.mid` files under `ep-pilot/midi`, `songs/midi` and `songs2/midi`, which hold no text. No text file has an
  unread range.
- **R-IDEA-5313 (accept a plan value).** Two parts, both with a destination: the studio screen is MG-1280 and the
  command line flag is MG-1279 (`docs/lab/engineering/backlog/pg-allocation.tsv`, PG-57 and PG-56). FOLLOW HARMONY is documented and
  realised (MG-620), so it is not a gap.
- **R-IDEA-4158 (budget check before multi-call steps).** The status "partly done" stands, but a later code read (RP-763
  finding w25:46; not repeated here) found the check in `budget.h:204-230` with a test. Missing is a product flow that calls it.
- **Still open.** 1,879 ideas had no destination when this packet was built. Most went into later RP and MG items, but no
  single table shows that every one of them has a home, so RP-763 stays open for that part.

## For the owner (decisions the inventory cannot make)
1. Budget in prompts: R-IDEA-41655 (tell the model its remaining budget) contradicts R-IDEA-42711 / 42711-family (never tell the model time or budget).
2. Rounding rule: half-even (b51 and the table writer) vs half away from zero (RP-207 note) (R-IDEA-44245).
3. R-IDEA-41124: whether the first-person practice account counts as human evidence.
4. R-IDEA-7682: one finding needs homes in both MG-1185 (B27) and MG-1195 (B26); left `b:MG-1185`.

## Files
merged/ideas.tsv, merged/coverage.tsv, merged/missing.md (per-part missing and partly-done lists), parts/<part>/ (receipts and checkpoints).
