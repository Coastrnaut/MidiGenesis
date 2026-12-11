# a-recheck: all 2,851 research `a` rows, re-judged one at a time (2026-12-11)

The rule (PM 11.7.57): a row is `a` only when one item's scope and acceptance cover the whole finding. A row is graded on two separate verdicts: `scope` and `impl`.

| Result | Rows |
|---|---|
| kept `a` | 2,252 (79%) |
| moved to `b:<id>` | 598 (21%) |
| moved to `b:new` | 1 (R-IDEA-41759, research ledger hygiene) |

| impl | Rows |
|---|---|
| yes | 1,657 |
| partial | 165 |
| no (pending, or blocked) | 1,029 |

| Shard | kept | to b |
|---|---|---|
| 00 | 435 | 64 |
| 01 | 404 | 90 |
| 02 | 421 | 90 |
| 03 | 384 | 148 + 1 new |
| 04 | 308 | 95 |
| 05 | 300 | 111 |

**Reading:**
- Most moves are bundled findings that span several items, or that need a second named item.
- 21% moved, below the 35% that the 40-row blind sample found.
- More than a third of the remaining `a` rows (and of all rows) point to items that are not yet implemented. Specified scope is not implementation.

**New overall research counts:** a 2,252, b 598 + 1 new, c 1,879.
Before this pass, a was 2,851. The 1,879 c rows are subtyped in c-subtypes.md.

## Kept a-rows by implementation (PM ask)

| Class | Rows |
|---|---|
| a(i+ii): covered and implemented (impl yes) | 1,402 |
| a(i only): specified, not delivered | 850 (no-pending 837, partial 9, no-blocked 4) |

## Ask-vs-record pass (Codex 11.7.77 item 1, retrospective on all 2,252 kept a-rows)

| Shard | Rows | ask (stays a) | record | record with an inference line |
|---|---|---|---|---|
| 0 | 751 | 647 | 104 | 104 |
| 1 | 751 | 560 | 191 | 161 |
| 2 | 750 | 580 | 170 | 162 |
| **total** | **2,252** | **1,787** | **465** | **427** |

- **Records:** a record is never "covered". It stays with its RP or folder record.
- **Inference lines:** where a record supports a testable improvement, the inference line (askrec-out-N.tsv) names the item to amend or create and a counterexample that would refute it.
- **Borderline rules:**
  - ADR decisions and mixed passages that pair a fact with an explicit fix or ask count as ask.
  - Verified code facts and literature claims count as record.
  - Shard 0 classed 328 feature-brief headings (round6 prompts.md and ledger-proposal.json) as ask after opening only the cited line.
- **Cited lines that don't support the summary:** about 25 rows are listed in the shard reports. They are candidates for anchor corrections.

**New research counts:**

| Class | Rows |
|---|---|
| a (ask, single item) | 1,787 |
| record | 465 |
| b | 598 + 1 new |
| c | 1,879 |
