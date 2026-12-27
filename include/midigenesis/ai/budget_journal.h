// MG-1079 amendment 003: one durable budget journal (specs/1079-mg-1079-share-cap-durable-reserve/amendments/003).
//
// One append-only JSON-lines file (`mg.budget_journal/1`) holds every reservation, dispatch, settlement and release of
// its pots. Every mutating call takes one lock per canonical journal path (at most 30 s wait), replays the whole file,
// checks, appends one line and flushes it to the device before it returns success; on any failure nothing new is
// counted and the caller sends nothing. Qt-free, offline, never throws.
//
// Per pot: S settled spend, H held (sent or possibly sent, at worst case), R reserved not yet dispatched. kappa (a
// rational >= 1) is fixed in the header. A reservation of m is granted iff, under the lock,
//   pot:    Cap_p - [kappa(S_p + H_p) + R_p] >= m
//   global: Cap_g - [kappa(S + H) + R]       >= m          (sums over all pots)
//   block:  verified headroom >= m + kappa * H             (blocks only; H over all pots)
#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <string_view>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

struct Rational {
    std::int64_t num = 1;
    std::int64_t den = 1;
    std::string str() const { return std::to_string(num) + "/" + std::to_string(den); }
};
// "n/d" with n >= 0 and d > 0 (journal.invalid otherwise).
Result<Rational> parseRational(std::string_view text);
// ceil(tokens * price) in micro-USD, price in micro-USD per token; checked (journal.overflow, journal.invalid).
Result<std::int64_t> ceilCostMicros(std::int64_t tokens, const Rational& microsPerToken);

struct JournalHeader {
    Rational kappa{1, 1};
    std::int64_t globalCapMicros = 0;
    std::map<std::string, std::int64_t> pots;  // name -> cap micros
};

struct PriceStamp {
    std::string tableDate;    // e.g. 2026-12-01
    std::string tableSha256;  // hash of the dated price table
    std::map<std::string, Rational> prices;  // name -> micro-USD per token
};

enum class SettleOutcome { Charged, Uncertain, RateLimited, SpendRefused, NotSent };
std::string settleOutcomeName(SettleOutcome o);

struct JournalTotals {
    std::int64_t settled = 0;   // S
    std::int64_t held = 0;      // H
    std::int64_t reserved = 0;  // R
    std::int64_t cap = 0;
    bool holds = true;  // kappa(S + H) + R <= cap
};
// What the journal books for one named request (MG-1134 FR-021).
struct JournalRequest {
    std::int64_t micros = 0;  // reserved, held or charged, and the amounts added by bookMore
    bool refused = false;     // the provider refused it for its rate or its credit: booked at 0
};
struct JournalReadOut {
    std::map<std::string, JournalTotals> pots;
    JournalTotals global;
    int quarantined = 0;   // lines quarantined in this replay
    int keysRefused = 0;   // settlements with outcome spend_refused
    int uncertain = 0;     // dispatched requests whose cost is not known
    std::map<std::string, JournalRequest> requests;  // by the caller's name; amounts without a name are only in the sums
};

struct JournalOptions {
    // Test switch only (no product caller sets it): the next append fails at this step.
    platform::AppendFault failNextAppend = platform::AppendFault::None;
    std::chrono::milliseconds lockWait{30000};
};

struct BlockState {
    std::int64_t reserved = 0;
    std::int64_t held = 0;
    bool released = false;
    std::vector<std::string> heldRequests;
};

class BudgetJournal {
public:
    // journal.exists, journal.header_invalid, journal.lock_timeout, journal.io_*.
    static Result<BudgetJournal> create(const std::filesystem::path& path, const JournalHeader& header,
                                        const std::map<std::string, std::int64_t>& openings = {},
                                        const JournalOptions& options = {});
    // journal.not_found, journal.header_invalid, journal.lock_timeout, journal.io_*. Corrupt lines are quarantined
    // to `<path>.quarantine` and counted in quarantinedAtOpen().
    static Result<BudgetJournal> open(const std::filesystem::path& path, const JournalOptions& options = {});
    // Opens an existing journal (its header is kept) or creates it with `header` and `openings`.
    static Result<BudgetJournal> openOrCreate(const std::filesystem::path& path, const JournalHeader& header,
                                              const std::map<std::string, std::int64_t>& openings = {},
                                              const JournalOptions& options = {});

    // MG-4833: a damaged line counts with any amount it still names, once per request. When no amount can be read, every reserve* is
    // refused with journal.amount_unknown until a person decides.
    // A request's worst case; returns the reservation id. journal.over_pot, journal.over_global, journal.overflow,
    // journal.invalid (unknown pot, negative amount), lock and io codes.
    // `potCapMicros`, when given, is the caller's current cap for this pot; the stricter of it and the header cap
    // applies (the validation tool's cumulative --cap can differ between runs on one journal).
    Result<std::string> reserveRequest(const std::string& pot, std::int64_t worstMicros, const PriceStamp& stamp,
                                       std::optional<std::int64_t> potCapMicros = std::nullopt);
    // reserveRequest and dispatch in one call: both lines under one lock in one flushed append (a torn append keeps
    // the reservation counted, the safe side). Same codes as reserveRequest. `request` is the caller's own name of the
    // request, kept on the reservation line when it is not empty.
    Result<std::string> reserveAndDispatch(const std::string& pot, std::int64_t worstMicros, const PriceStamp& stamp,
                                           std::optional<std::int64_t> potCapMicros = std::nullopt, const std::string& request = {});
    // A whole block's amount (MG-1150); as above plus journal.headroom.
    Result<std::string> reserveBlock(const std::string& pot, const std::string& blockId, const std::string& blockKind,
                                     std::int64_t amountMicros, std::int64_t verifiedHeadroomMicros,
                                     const PriceStamp& stamp);
    // Moves a request reservation's whole amount from R to H (before the send).
    Status dispatch(const std::string& requestId);
    // Moves `worstMicros` of a block's R to H as a new request inside the block; returns its id. journal.over_pot when
    // the block has less R left.
    Result<std::string> dispatchInBlock(const std::string& blockReservationId, std::int64_t worstMicros);
    // Settles a request once (uncertain keeps it in H and may be followed by one final settlement).
    // journal.unknown_id, journal.already_settled, journal.invalid. MG-4833: with `request` the reservation must name that request, or
    // it is refused (journal.unknown_id): a new journal gives the old reservation names again.
    Status settle(const std::string& requestId, SettleOutcome outcome, std::int64_t costMicros = 0, const std::string& request = {});
    // A correction a person asked for (MG-1134 FR-024): one more `opening` line adds `micros` to the settled amount of the
    // pot, for the named request when `request` is not empty. Nothing is lowered or rewritten. journal.invalid, io codes.
    Status bookMore(const std::string& pot, std::int64_t micros, const std::string& request = {});
    // Releases a block's unspent R; returns the released micros.
    Result<std::int64_t> releaseRemainder(const std::string& blockReservationId);
    Result<JournalReadOut> readOut();
    // MG-4716: the totals of the journal at `path` by the same replay as open() + readOut(), without taking the journal lock,
    // writing a quarantine copy or creating the file (a corrupt line's readable worst case still counts as held).
    // journal.not_found when the file is missing, journal.header_invalid, journal.io_open, journal.invalid, journal.overflow.
    static Result<JournalReadOut> readTotalsNoWrite(const std::filesystem::path& path);
    // The replayed state of one block reservation: its unspent remainder, whether it was released, and its dispatched,
    // unsettled requests (the holds a restart must keep; MG-1151 resume).
    Result<BlockState> blockState(const std::string& blockReservationId);

    const std::filesystem::path& path() const { return path_; }
    int quarantinedAtOpen() const { return quarantinedAtOpen_; }
    JournalHeader header() const { return header_; }
    void setOptions(const JournalOptions& options) { options_ = options; }

private:
    BudgetJournal() = default;
    std::filesystem::path path_;
    std::string lockName_;
    JournalHeader header_;
    JournalOptions options_;
    int quarantinedAtOpen_ = 0;
    friend struct JournalAccess;
};

// MG-4833. Pure: whether a journal with these bytes can be counted on. `problem` is "" when it can, else in plain words.
struct JournalLook {
    std::string problem;
    std::int64_t bookedMicros = 0;  // spent, held and reserved, as far as it can be read
    int damagedLines = 0;
    int requests = 0;        // reservations with a readable amount
    int unknownAmounts = 0;  // amounts that can't be read
    bool counted = true;     // false: nothing in it can be read, so bookedMicros says nothing
    bool kappaIsOne = true;  // MG-4716: only then spent + held + reserved is what the journal itself counts
    std::map<std::string, std::string> booked;  // reservation id -> the request that it names ("" when it names none)
    int unnamedLines = 0;                       // damaged lines that name an amount and no reservation
};
JournalLook lookAtJournal(std::string_view bytes);

// The lock name for a journal path: `mgjournal-` + 32 hex of sha256 of the canonical, lower-cased path.
std::string journalLockName(const std::filesystem::path& path);

// MG-1336: every reservation of a journal with its state, amounts and times, read from the journal's bytes.
// Request states: reserved (never dispatched, not settled), dispatched (held, no settlement), uncertain (held, last
// settled uncertain), charged, rate_limited, spend_refused, not_sent (the final settlement). A block is reserved while
// it has an unspent remainder and released once the whole remainder is released.
enum class JournalRequestState { Reserved, Dispatched, Charged, Uncertain, RateLimited, SpendRefused, NotSent, Released };
std::string journalRequestStateName(JournalRequestState s);

struct JournalRequestDetail {
    std::string id;       // the journal's reservation id
    std::string request;  // the caller's name of the request (empty = unnamed)
    std::string pot;      // the lane
    std::string kind;     // request | block
    std::string parent;   // the block a request was dispatched in (empty for an own request)
    JournalRequestState state = JournalRequestState::Reserved;
    bool dispatched = false;            // a dispatch line moved it to H (or it was dispatched inside a block)
    std::int64_t worstMicros = 0;       // the reserved worst case (a block: its whole amount)
    std::int64_t heldMicros = 0;        // dispatched and not finally settled
    std::int64_t reservedMicros = 0;    // still in R (a block: its unspent remainder)
    std::int64_t costMicros = 0;        // the charged cost (0 unless charged)
    std::int64_t bookedMoreMicros = 0;  // person corrections naming this request's name (the total for the name)
    std::string reservedUtc;            // the reserve line's utc (an in-block request: its dispatch line's utc)
    std::string settledUtc;             // the last settle (or release) line's utc; "" when none
};

struct JournalDetails {
    JournalHeader header;
    std::vector<JournalRequestDetail> requests;       // by reservation id order
    std::map<std::string, std::int64_t> bookedMore;  // person corrections per request name
    int quarantined = 0;                              // lines that would be quarantined
    bool damaged = false;                             // quarantined > 0
};

// Pure: reads the journal from `bytes` with the same rules as the journal's own replay. It takes no lock, reads and
// writes no file (a damaged line is only counted, never copied to the quarantine file). journal.header_invalid,
// journal.invalid (too large), journal.overflow.
Result<JournalDetails> journalRequestDetails(std::string_view bytes);

}  // namespace mg::ai
