# Contract: budget journal API (Qt-free core)

Header `include/midigenesis/ai/budget_journal.h`, namespace `mg::ai`. Every call returns `mg::Status` or
`mg::Result<T>`; it never throws. Every mutating call takes the journal lock (30 s bound), replays the file, checks,
appends one line and flushes it to the device before returning success. A refused check appends nothing. After an I/O
failure the caller sends nothing, and what is on disk is counted on the safe side: a failed open or write leaves no line,
a short write leaves a partial line that is quarantined (its readable amount counted as held), and a failed flush may
leave the complete line, which then stays counted as reserved (never under-counted) until it is settled or released.

| call | success | failures |
|---|---|---|
| `BudgetJournal::create(path, header, openings)` | journal file with header and `opening` lines | `journal.exists`, `journal.header_invalid`, io codes |
| `BudgetJournal::open(path)` | handle; `quarantined()` count from the replay | `journal.not_found`, `journal.header_invalid`, io codes |
| `openOrCreate(path, header, openings)` | existing journal (header kept) or a new one | as above |
| `reserveRequest(pot, worstMicros, priceStamp)` | id | `journal.over_pot`, `journal.over_global`, `journal.overflow`, `journal.invalid`, lock and io codes |
| `reserveAndDispatch(pot, worstMicros, priceStamp)` | id | as reserveRequest; the reserve and dispatch lines go under one lock in one flushed append (a torn append keeps the request counted) |
| `reserveBlock(pot, blockId, blockKind, amountMicros, verifiedHeadroomMicros, priceStamp)` | id | as above plus `journal.headroom` |
| `dispatch(id, worstMicros, parentBlockId)` | — | `journal.unknown_id`, `journal.over_pot` (more than the block's R), lock and io codes |
| `settle(id, outcome, costMicros)` | — | `journal.unknown_id`, `journal.already_settled`, lock and io codes; the line is written but not flushed (a lost settlement stays held at its worst case; the next flushed reservation persists it) |
| `releaseRemainder(blockId)` | released micros | `journal.unknown_id`, lock and io codes |
| `readOut()` | per-pot and global S, H, R, cap, holds | lock and io codes |

Helpers: `ceilCostMicros(tokens, Rational)` (checked, rounds up), `Rational parseRational("n/d")`.

Test-only options (`JournalOptions`, no product caller sets them): plant `failAt` = open | write | short_write | flush
| disk_full on the next append.
