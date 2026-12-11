# Contract: budget journal API (Qt-free core)

Header `include/midigenesis/ai/budget_journal.h`, namespace `mg::ai`. Every call returns `mg::Status` or
`mg::Result<T>`; it never throws. Every mutating call takes the journal lock (30 s bound), replays the file, checks,
appends one line and flushes it to the device before returning success; on any failure nothing is appended.

| call | success | failures |
|---|---|---|
| `BudgetJournal::create(path, header, openings)` | journal file with header and `opening` lines | `journal.exists`, `journal.header_invalid`, io codes |
| `BudgetJournal::open(path)` | handle; `quarantined()` count from the replay | `journal.not_found`, `journal.header_invalid`, io codes |
| `openOrCreate(path, header, openings)` | existing journal (header kept) or a new one | as above |
| `reserveRequest(pot, worstMicros, priceStamp)` | id | `journal.over_pot`, `journal.over_global`, `journal.overflow`, `journal.invalid`, lock and io codes |
| `reserveBlock(pot, blockId, blockKind, amountMicros, verifiedHeadroomMicros, priceStamp)` | id | as above plus `journal.headroom` |
| `dispatch(id, worstMicros, parentBlockId)` | — | `journal.unknown_id`, `journal.over_pot` (more than the block's R), lock and io codes |
| `settle(id, outcome, costMicros)` | — | `journal.unknown_id`, `journal.already_settled`, lock and io codes |
| `releaseRemainder(blockId)` | released micros | `journal.unknown_id`, lock and io codes |
| `readOut()` | per-pot and global S, H, R, cap, holds | lock and io codes |

Helpers: `ceilCostMicros(tokens, Rational)` (checked, rounds up), `Rational parseRational("n/d")`.

Test-only options (`JournalOptions`, no product caller sets them): plant `failAt` = open | write | short_write | flush
| disk_full on the next append.
