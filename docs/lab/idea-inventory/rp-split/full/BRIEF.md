# rp-split full run: lane brief (research, 2026-12-12)

Owner decisions (12-12, via the PM):
- Every actionable finding becomes part of a research-ledger item, with no other file on main.
- Rejected ideas all go into ONE sweeping item, P-REJ.
- Measured results become several study items, one per result question or topic.
- Every other information-only (c-none) row is dropped as `dropped:owner-2026-12-12`.

Codex conditions (11.7.164, 11.7.168, 11.7.172):
- Each item states its rationale, action and acceptance once, and merges equivalent findings while keeping their aliases.
- Qualifiers are kept: outcomes, denominators, contradictions, owner decisions.
- Nothing is silently truncated.
- Every measured result keeps its denominator and locator.
- No actionable row is dropped.

## Read first
- `../pilot/pilot-report.md` for the form and the reasons behind it.
- `../pilot/work/auth-RP-250.json`, `auth-RP-252.json` and `auth-cnone.json`: these are the examples to copy.

## Your rows
Run `python -I lanerows.py <LANE> [first last]` from this folder. It prints one line per row:
`i|ref|code|source:lines|subtype|summary|W:would_change_if`.
The subtype is `research` (actionable), `theme-residual` (actionable) or `none` (information only).
The rows already in the pilot are excluded. Read every row. Open the cited source when a summary is unclear or a measured result needs its denominator.

## What you write
Write `work/auth-<LANE>.json`: one JSON list of items, created at the start and rewritten at least every 100 rows.

Every row of your lane must appear exactly once, in one of these:

1. **Research items** for actionable rows (research and theme-residual). Use pilot-style grouping: one item per concrete question, usually 3-15 findings each.
   - Fields: `{"id":"<LANE>-NNN","parent":"RP-NNN","t":title,"q":question,"act":"study|decide|rule|mg|archive","acc":checkable acceptance,"f":[[refs,claim],...]}`.
   - `refs` are row references from column 2, joined with `|`. A range `252#1203-1210` is allowed only when every row in it belongs to that finding.
   - Equivalent rows go into one finding with all their refs.
   - The claim is at most about 150 characters, in plain English, written from the row and its source. Keep numbers, denominators, contradictions and owner rulings.
   - Use `act:"archive"` (claim text `""`) only for pure re-read or inventory rows with nothing to do, as the pilot did with the screening re-reads.
   - `parent` is the RP the rows come from. Never mix parents in one item.
2. **P-REJ**: information-only rows that record a rejected or superseded idea. Add them as findings of an item with id `"P-REJ"`, giving the idea and why it was rejected or superseded, with the authority if stated. Every lane uses the same id, and the assembler merges them into one item. Set its `parent` to the RPs you used, joined with `|`.
3. **Measured-result items**: information-only rows that report a measured result.
   - Group them by result question into study items with id `"<LANE>-M01"`, `"<LANE>-M02"`, ... and `"meas":true`.
   - Each claim must state the result with its denominator (k of N, n=, the count it was measured on). If the source gives none, write "denominator not stated in source".
4. **DROP**: every other information-only row, listed in `{"id":"DROP","f":[[refs,""],...]}`. Only rows whose subtype is `none` may go here.

## Check before you finish
Run `python -I assemble.py`. It reports the pilot plus every lane together.
- Your lane must show no errors that name your refs or items.
- The "missing" count must drop by your lane's row count.
- Fix every error naming your file.
- Report the "measured findings with a denominator" REVIEW list for your items, and fix it where the source gives a number.

## Rules
- Hand-written grouping and claims only: no keyword or script triage. Scripts may only list rows and check.
- Edit only `work/auth-<LANE>.json`. Run no git writes, so the research lead commits.
- Never open out/r6-holdout, the holdout backup, MidiGenesis-out/holdout or prompts/holdout.json; prune "holdout" in every search.
- Never open steer.md, codex-wave or codex-exchange TSVs, or docs/lab/owner/**.
- No builds, no sub-agents, no attribution.
- Final report under 120 words: rows, items, P-REJ findings, measured items, dropped, bytes of your file and the assemble result.

## Amendment 1 (owner via PM, 12-12 ~12:20): no archive items
Every research-ledger item must be actionable, so `act:"archive"` is no longer allowed and the assembler rejects it. Rows that would have gone to an archive item go to one of these instead:
- **FOLD**, for an exact or near duplicate of a row held elsewhere, for example a second reading of the same table. Add it to `{"id":"FOLD","f":[[refs, target], ...]}`.
  - If the target is a row ref such as `"252#300"`, the duplicate joins the finding that holds that row as a merged alias, with its locator kept.
  - If the target is an item id such as `"L1-014"` or pilot `"P-029"`, the duplicate becomes one extra finding on that item. A third element gives its claim, for example "second reading of the C13 screening table".
  - The target may be in another lane.
- **INFO**, for an actionable row (research or theme-residual) that has truly nothing left to do. Add it to `{"id":"INFO","f":[[refs, reason], ...]}`. These rows are kept apart for a ruling and are never dropped. Use INFO sparingly, and say why in at most 80 characters.
- **Information-only rows** (subtype none) keep the four routes: research item, P-REJ, measured, DROP.

## Amendment 2 (12-12 speed-up): lanes are halved
`lanerows.py <LANE>` now lists only the first half of the lane, and `<LANE>b` lists the second half. A new agent takes each `b` half and writes `work/auth-<LANE>b.json`, with item ids `<LANE>b-NNN` and `<LANE>b-M01`. If you already wrote items for rows in the other half, keep them and tell the research lead; the other agent will skip those rows. FOLD targets may point into any lane.
