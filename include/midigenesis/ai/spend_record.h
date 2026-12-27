// MG-1337: one cost record per paid request (`mg.spend_record/1`), its JSON-lines file, the per-task summary
// (`mg.spend_summary/1`) and the shared worst case and charge rule in whole micro-USD
// (specs/1337-mg-1337-privacy-provider-spend-ledger-operator-persist/contracts/spend-record.md). Prices come from MG-1336's
// fixed-point tariff (spend_tariff.h, classMicros); no floating point enters a record amount. A count that is not known
// stays absent ("missing"), never 0. Records hold labels, counts, codes, hashes and amounts only: no prompt, answer, key,
// credential, e-mail or path. Qt-free, network-free; the only I/O is the record file.
#pragma once

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/spend_tariff.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::ai {

class PriceTable;
struct KeyRingLedger;

inline constexpr const char* kSpendRecordSchema = "mg.spend_record/1";
inline constexpr const char* kSpendSummarySchema = "mg.spend_summary/1";
// Refusal codes (contract "Refusal codes").
inline constexpr const char* kSpendRecordsPathOutsideRunCode = "spend_records.path_outside_run";
inline constexpr const char* kSpendRecordsExistsCode = "spend_records.exists";
inline constexpr const char* kSpendRecordsCliBackendCode = "spend_records.cli_backend";
inline constexpr const char* kSpendRecordsWriteFailedCode = "spend_records.write_failed";
inline constexpr const char* kSpendRecordOverflowCode = "spend_record.overflow";
inline constexpr const char* kSpendRecordNegativeCountCode = "spend_record.negative_count";
inline constexpr const char* kSpendRecordParseCode = "spend_record.parse";
inline constexpr const char* kSpendTariffNotExactCode = "spend_tariff.not_exact";

// ---------------- token counts ----------------
enum class TokenOrigin { Reported, Estimated, Missing };
std::string tokenOriginName(TokenOrigin o);  // reported | estimated | missing
std::optional<TokenOrigin> tokenOriginFromName(std::string_view n);

// `value` is absent when `origin` is Missing; never 0 in place of absent. Reported only for values read from the
// endpoint's usage (TokenUsage::reported); preflight figures are Estimated.
struct TokenCount {
    std::optional<std::int64_t> value;
    TokenOrigin origin = TokenOrigin::Missing;
    bool operator==(const TokenCount&) const = default;
};

// The record's classes in file order: input, cache_read, cache_write_5m, cache_write_1h, output, reasoning.
const std::vector<std::string>& spendTokenClasses();

// ---------------- outcomes ----------------
enum class SpendOutcome { ChargedReported, ChargedWorst, HeldUnresolved, Released, Unpriced, RefusedUnsent };
// charged_reported | charged_worst | held_unresolved | released | unpriced | refused_unsent
std::string spendOutcomeName(SpendOutcome o);
std::optional<SpendOutcome> spendOutcomeFromName(std::string_view n);

// ---------------- the record ----------------
struct SpendRecord {
    std::string request;  // <run>-<n>, n from 1 in send order; unique in a file
    std::string task;     // the driver's task label (1..96 printable characters)
    std::string role;     // StructuredRequest::role (0..32 characters)
    std::string key;      // key-ring label ("" without a ring or when nothing was sent)
    std::string lane;     // the driver's share name
    int attempt = 1;      // the budget's retry index + 1
    std::string model;
    bool mock = false;    // a mock inner provider: every amount is 0
    SpendOutcome outcome = SpendOutcome::RefusedUnsent;
    bool truncated = false;  // stop reason max_tokens, or failure response.truncated
    std::map<std::string, TokenCount> tokens;  // every class of spendTokenClasses()
    // Amounts in whole micro-USD. worst and booked are absent only when the tariff cannot price the request's worst case
    // (no exact price for the model); billed is absent unless every count is reported and priced; uncached-equivalent is
    // absent when a needed count or rate is missing.
    std::optional<std::int64_t> worstMicros;
    std::optional<std::int64_t> bookedMicros;
    std::optional<std::int64_t> billedMicros;
    std::optional<std::int64_t> uncachedEquivalentMicros;
    std::string tariffSha256;  // "" when no tariff could be made from the prices
    std::string failure;       // failure code or ""; never a message
    bool operator==(const SpendRecord&) const = default;
};

// The first line of a record file: the lane, the tariff and each key's spent and reserved amounts at the start of the run.
struct SpendOpeningKey {
    std::string label;
    std::int64_t spentMicros = 0;
    std::int64_t reservedMicros = 0;
    bool operator==(const SpendOpeningKey&) const = default;
};
struct SpendOpening {
    std::string lane;
    std::string tariffSha256;
    std::vector<SpendOpeningKey> keys;
    bool operator==(const SpendOpening&) const = default;
};
SpendOpening spendOpeningFromLedger(const KeyRingLedger& ledger, std::string lane, std::string tariffSha256);

// ---------------- tariff, worst case and charge ----------------
// The fixed-point tariff of one model from the person's decimal prices (USD per million tokens). Each price times 10^6 must
// lie within 10^-6 of a whole number (at most six fraction digits), else spend_tariff.not_exact naming the price. A price
// the table does not hold is left out of `rates` (that class is then unpriced, never 0); the 1-hour cache-write class has
// no price of its own in a PriceTable and stays unpriced. spend_tariff.no_price when the table has no entry for `model`.
Result<SpendTariff> spendTariffFromPrices(const PriceTable& prices, const std::string& model);
// sha256 (64 lowercase hex) of the tariff's canonical `mg.spend_tariff/1` JSON.
std::string spendTariffSha256(const SpendTariff& tariff);
// The rate of a class, or nullopt when the tariff does not price it.
std::optional<std::int64_t> spendRate(const SpendTariff& tariff, const std::string& usageClass);

// The reserved worst case: classMicros(bound, max(input rate, cache_write_5m rate if cachePrefix)) + classMicros(maxTokens,
// output rate), where bound is the preflight's input bound (estimateInputTokensUpperBound). nullopt when a needed rate is
// missing (a cachePrefix request needs the cache-read and cache-write rates too) or on overflow.
std::optional<std::int64_t> spendWorstCaseMicros(const StructuredRequest& req, const SpendTariff& tariff);

// The outcome of a sent request and what it books (contract "Charge rule"; the MG-871 amendment 001 table of
// keyRingCostWithoutUsage, except that response.truncated is charged as answered). `micros` is absent when the worst case
// is needed and unknown. Never RefusedUnsent: the recorder decides that from "not sent".
struct SpendCharge {
    SpendOutcome kind = SpendOutcome::ChargedWorst;
    std::optional<std::int64_t> micros;
};
SpendCharge spendCharge(const StructuredResponse& response, std::optional<std::int64_t> worstMicros, const SpendTariff& tariff);

// ---------------- making records ----------------
// What the budget saw of one attempt (BudgetedProvider::recordResult). Pointers are valid during the recorder call only.
struct SpendObservation {
    const StructuredRequest* request = nullptr;
    const StructuredResponse* response = nullptr;
    std::string model;
    int retryIndex = 0;
    bool sent = false;
    bool mock = false;
    std::optional<SpendTariff> tariff;       // absent when the prices give no exact tariff for the model
    std::optional<std::int64_t> worstMicros;  // spendWorstCaseMicros under `tariff`
    bool priceUnknown = false;  // MG-4969: another model answered, without a price here or without a name: the worst case is booked
};
// The driver's labels of one record.
struct SpendContext {
    std::string request;
    std::string task;
    std::string key;
    std::string lane;
};
// One record from an observation. A label that is too long or holds a control character is cut or replaced, never
// refused. Errors: spend_record.negative_count (a reported count below 0, or a 1-hour share above the cache-write count),
// spend_record.overflow (an amount beyond 64-bit micro-USD).
Result<SpendRecord> makeSpendRecord(const SpendObservation& obs, const SpendContext& ctx);

Json spendRecordJson(const SpendRecord& r);
Json spendOpeningJson(const SpendOpening& o);
// Strict readers (closed objects, known values only). spend_record.parse naming the field.
Result<SpendRecord> spendRecordFromJson(const Json& j);
Result<SpendOpening> spendOpeningFromJson(const Json& j);

struct SpendRecordSet {
    SpendOpening opening;
    std::vector<SpendRecord> records;
};
// A whole file's text: the first line is the opening, every other line a request; refuses an unknown schema, a duplicate
// request, a missing opening line or an unknown field value with the line number (spend_record.parse, "line N: ...").
Result<SpendRecordSet> parseSpendRecords(std::string_view text);
Result<SpendRecordSet> readSpendRecords(const std::filesystem::path& path);

// ---------------- the record file ----------------
// JSON lines, "\n", each line flushed to the device before append returns. Thread-safe.
class SpendRecordFile {
public:
    // Refuses an existing file (spend_records.exists); writes and flushes the opening line (spend_records.write_failed).
    static Result<std::shared_ptr<SpendRecordFile>> open(const std::filesystem::path& path, const SpendOpening& opening);
    // One line, flushed; spend_records.write_failed on a failure (the message names no path).
    Status append(const SpendRecord& r);
    const std::filesystem::path& path() const { return path_; }
    std::vector<SpendRecord> records() const;
    // The next request number of this file, from 1. Every recorder on the file shares it, so no request id repeats.
    std::int64_t nextRequestNumber() { return ++lastRequestNumber_; }
    // Writes `<path>.summary.json` (mg.spend_summary/1: spendByTask of the records written, the records file's sha256 and
    // `keys` null until the per-key reconciliation exists). Errors: spend_records.summary_failed.
    Status writeSummary() const;

private:
    explicit SpendRecordFile(std::filesystem::path p) : path_(std::move(p)) {}
    std::filesystem::path path_;
    mutable std::mutex m_;
    std::vector<SpendRecord> records_;
    std::atomic<std::int64_t> lastRequestNumber_{0};
};

// The sink BudgetedProvider calls once per attempt. An error stops the budget's next send (spend_records.write_failed).
using SpendRecorder = std::function<Status(const SpendObservation&)>;
// A recorder that numbers requests `<run>-<n>` (n counts over the whole file, whatever recorder writes), asks `context` for the labels, makes the record and appends it to `file`.
SpendRecorder fileSpendRecorder(std::shared_ptr<SpendRecordFile> file, std::string run,
                                std::function<SpendContext(const SpendObservation&)> context);

// ---------------- per-task summary ----------------
// A run figure divided by the number of attempted tasks: the integer total, the denominator and the quotient rounded half
// up (0 when the denominator is 0).
struct SpendPerTask {
    std::int64_t total = 0;
    std::int64_t denominator = 0;
    std::int64_t quotientHalfUp = 0;
};
struct SpendTaskLine {
    std::string task;
    int calls = 0;
    int refusedCalls = 0;                       // refused_unsent and released records
    std::map<std::string, std::int64_t> tokens;  // class -> sum of the values present
    std::map<std::string, int> missing;          // class -> records without a value
    std::int64_t bookedMicros = 0;
    int bookedMissing = 0;
    std::optional<std::int64_t> billedMicros;  // absent when any call's billed is absent
    int billedMissing = 0;
};
struct SpendTaskSummary {
    std::vector<SpendTaskLine> tasks;  // every task with at least one record, in first-seen order
    std::int64_t attemptedTasks = 0;
    std::map<std::string, SpendPerTask> perTask;  // booked_micros, billed_micros (when every record has one),
                                                  // uncached_equivalent_micros (likewise), input_tokens, output_tokens
};
// spend_record.overflow on a sum beyond 64 bits.
Result<SpendTaskSummary> spendByTask(const std::vector<SpendRecord>& records);
Json spendTaskSummaryJson(const SpendTaskSummary& s);
// {schema, records_sha256, tasks, keys: null}
Json spendSummaryJson(const SpendTaskSummary& s, const std::string& recordsSha256);

}  // namespace mg::ai
