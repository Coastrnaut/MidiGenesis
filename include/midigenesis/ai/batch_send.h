#pragma once
// MG-1330 (CAP-0044, AC-1): offers a batch of independent requests and sends it once, through a route the caller gives.
//   offer   checks opt-in, consent, every limit and the uncached-equivalent allowance for all requests together
//   accept  the person's explicit yes to that offer
//   send    checks again, applies the privacy filter, saves the record, then submits at most once per offer
//   collect matches the results by name, checks each reply like a normal one and books it
// A submitted batch that is not booked yet counts at its worst case in every later check. An unknown submission outcome is
// booked at the worst case and never sent again. A record from an earlier session can be taken back (MG-3802): it is
// counted and collected, never sent. No refusal picks another route. The live route is qt::ClaudeBatchRoute
// (MG-3801). Pure C++20, Qt-free; the route is the only thing that can reach a provider.
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/ai/batch_route.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/response_isolation.h"

namespace mg::ai {

inline constexpr std::size_t kMaxBatchRequests = 100;
inline constexpr const char* kBatchInvalidCode = "batch.invalid";
inline constexpr const char* kBatchNotAcceptedCode = "batch.not_accepted";
inline constexpr const char* kBatchOfferUsedCode = "batch.offer_used";
inline constexpr const char* kBatchOfferChangedCode = "batch.offer_changed";
inline constexpr const char* kBatchPrivacyRefusedCode = "batch.privacy_refused";
inline constexpr const char* kBatchNotSavedCode = "batch.not_saved";
inline constexpr const char* kBatchRefusedCode = "batch.refused";
inline constexpr const char* kBatchUncertainCode = "batch.uncertain";
inline constexpr const char* kBatchResultsMismatchCode = "batch.results_mismatch";
inline constexpr const char* kBatchUnknownCode = "batch.unknown";
inline constexpr const char* kBatchRetentionMissingCode = "batch.retention_missing";    // MG-3801
inline constexpr const char* kBatchOtherDestinationCode = "batch.other_destination";  // MG-3801
inline constexpr const char* kBatchRecordSchema = "mg.ai.batch/2";
inline constexpr const char* kBatchRecordInvalidCode = "batch.record_invalid";  // MG-3802
inline constexpr const char* kBatchRecordUnsavedCode = "batch.record_unsaved";  // MG-4948

struct BatchItem {
    std::string name;  // 1 to 64 letters, digits, '-', '_'; unique in the batch
    StructuredRequest request;
};

// The person's settings and what was spent, read fresh at the offer and again at the send.
struct BatchConditions {
    bool optedIn = false;
    bool consentRecorded = false;  // for the route's destination and the batch's model
    BudgetLimits limits;
    BudgetTotals spent;
    UncachedEquivalent uncached;
};
using BatchConditionSource = std::function<BatchConditions(const std::string& model)>;

struct BatchOffer {
    int id = 0;  // names the offer for accept and send; 0 = refused, nothing to accept
    bool allowed = false;
    std::string code, message;  // of the refusal
    BatchRouteInput checked;    // the amounts the decision saw
    std::optional<double> allowanceLeft;  // after this batch; empty without a cost limit
    RetentionDisclosure retention;        // MG-3801: how long the provider keeps the batch, the source and the check date
    std::string text() const;             // what the person is asked to accept
};

struct BatchSubmitReply {
    enum class Outcome { Accepted, Refused, Unknown } outcome = Outcome::Unknown;
    std::string batchId;  // the provider's name of an accepted batch
    std::string message;
};
struct BatchResult {
    std::string name;
    StructuredResponse response;
};
struct BatchResultsReply {
    bool ok = false;        // false: the results could not be read (try again later; nothing is resubmitted)
    bool finished = false;  // false: the provider is still working
    std::vector<BatchResult> results;
    std::string message;
    bool stopBegun = false;  // MG-4316: the provider says that a stop of this batch was begun
    bool notFound = false;   // MG-4316: the provider does not know this batch
};
// MG-4316: what became of a request to stop. Only Accepted means that the provider stops the batch; it may still finish
// and charge what it had begun.
struct BatchStopReply {
    enum class Outcome { Accepted, Refused, NotSent, Unknown } outcome = Outcome::Unknown;
    std::string reason;  // empty when accepted
};
class BatchRoute {
public:
    virtual ~BatchRoute() = default;
    // MG-3801: where a batch goes (scheme://host:port), and how long the provider keeps it. An offer needs the summary, the
    // source and the check date; a route that states none gets no offer accepted.
    virtual std::string destination() const { return {}; }
    virtual RetentionDisclosure retention() const { return {}; }
    virtual BatchSubmitReply submit(const std::vector<BatchItem>& items) = 0;
    virtual BatchResultsReply results(const std::string& batchId) = 0;
    virtual BatchStopReply cancel(const std::string& batchId) = 0;
};

enum class BatchState { Saved, Submitted, Refused, Uncertain, Finished, Cancelled };
std::string batchStateName(BatchState s);
// MG-3802: one request of a kept batch: never its text or its reply. The amounts are the worst case at the time of sending.
struct BatchRequestRecord {
    std::string name, fingerprint;
    std::int64_t inputTokens = 0, outputTokens = 0;
    CostEstimate cost, uncached;
    bool structured = false;  // a structured answer was asked for
    // MG-3847: on a stopped batch only (state cancelled): "answered" (the provider returned a result other than its
    // cancelled one) or "cancelled" (also one that expired before it was processed, MG-2354). Absent everywhere else, so other records keep their bytes.
    std::optional<std::string> outcome;
    // MG-1329 FR-012: the model that answered, only when it is not the batch's model; "" = the answer named none. The
    // paid answer is kept and used all the same. Absent everywhere else, so other records keep their bytes.
    std::optional<std::string> servedModel;
};
// Everything a later session needs to count and collect the batch
// (specs/3802-mg-3802-batch-resume-after-restart/data-model.md).
struct BatchRecord {
    std::string key;      // the record's own name: 32 hex digits
    std::string created;  // UTC, YYYY-MM-DDTHH:MM:SSZ
    BatchState state = BatchState::Saved;
    std::string batchId;      // the provider's name; empty until it answered
    std::string destination;  // MG-3801: a batch is collected only where it was sent
    std::string model;
    std::vector<BatchRequestRecord> requests;
    // MG-4316: when the provider accepted a stop (form as `created`), only while the batch is still submitted. "" and absent
    // everywhere else, so other records keep their bytes.
    std::string stopAccepted;
    Json toJson() const;
    static Result<BatchRecord> fromJson(const Json& j);  // batch.record_invalid when a rule of the data model is broken
};
using BatchSave = std::function<Status(const BatchRecord&)>;

struct BatchSendResult {
    bool ok = false;
    std::string code, message;
    BatchRecord record;
};
struct BatchItemOutcome {
    std::string name;
    bool missing = false;  // the provider gave no result for this request
    StructuredResponse response;
    std::optional<std::string> servedModel;  // MG-1329 FR-012: as BatchRequestRecord::servedModel
};
struct BatchCollected {
    bool ok = false;
    bool pending = false;
    std::string code, message;
    std::string model;                    // the model the batch asked for ("" when no open batch has the name)
    // MG-4316
    std::optional<BatchState> closed;     // Finished, or Cancelled when a stop was begun; empty: the batch is still open
    std::optional<BatchStopReply> stop;   // of cancel(), when the route was asked to stop
    std::string stopAccepted;             // while it is open: when the provider accepted a stop, now or earlier
    bool notFound = false;                // the provider does not know this batch
    bool recordUnsaved = false;           // what is said here is not in the stored record
    std::vector<BatchItemOutcome> items;  // in the order of the batch; empty unless ok and not pending
    std::string unsavedRecord;            // MG-4948: with recordUnsaved the record's key, else empty
};

// The complete content of a request, as a SHA-256 (the audit fingerprint leaves out tool calls and results).
std::string batchFingerprint(const StructuredRequest& r);

class BatchSender {
public:
    BatchSender(BatchRoute& route, BatchConditionSource conditions, PriceTable prices, PrivacyPolicy policy, BatchSave save, BudgetLedger& ledger);
    BatchOffer offer(const std::vector<BatchItem>& items);
    bool accept(int offerId);  // false for an unknown, refused or already sent offer
    BatchSendResult send(int offerId, const std::vector<BatchItem>& items);
    BatchCollected collect(const std::string& batchId);
    // Asks the route once to stop, then once for the state (MG-4316). Only a batch that the provider has ended is closed: every
    // answer is kept, the rest is booked at the worst case. Else it stays open and keeps counting, whatever the stop did.
    BatchCollected cancel(const std::string& batchId);
    // MG-3801: the batches that are submitted and not booked, and what they count at their worst case.
    std::vector<std::string> openBatches() const;
    BudgetTotals openWorst() const;
    // MG-3802: takes back a record of an earlier session and returns its state now. Submitted: open again. Saved: whether
    // it was sent is not known, so it is booked at its worst case, marked uncertain and saved. Other states and records
    // that are already known: nothing. Contacts nothing and never sends.
    BatchState resume(const BatchRecord& record);
    std::string recordKey(const std::string& batchId) const;  // of an open batch; "" when unknown
    // MG-4948: the records whose newest state could not be written. saveAgain() writes each once and returns whether none is
    // left; it contacts and books nothing. offer(), send(), collect() and cancel() call it first; offer() and send() refuse
    // while one is left.
    bool saveAgain();
    std::vector<std::string> unsavedRecords() const;
    std::string stopAccepted(const std::string& batchId) const;  // MG-4316: of an open batch; "" when no stop was accepted
    // MG-3801: later offers, checks and bookings use these. What an open batch counts was fixed when it was sent.
    void setRules(PriceTable prices, PrivacyPolicy policy);

private:
    struct Offered {
        std::vector<std::pair<std::string, std::string>> fingerprints;
        bool accepted = false, used = false, uncertain = false;
    };
    struct Open {
        BatchRecord record;            // every counted and booked amount comes from here
        std::vector<BatchItem> items;  // empty after resume: the text is not kept
    };
    BatchRouteInput inputFor(const std::vector<BatchItem>& items) const;
    BatchCollected close(const std::string& batchId);  // when the provider has ended it
    std::vector<BatchRequestRecord> requestsFor(const std::vector<BatchItem>& items) const;
    void book(const std::string& model, const BatchRequestRecord& request, const StructuredResponse* response);
    bool keep(const BatchRecord& record);  // MG-4948: saves it, or keeps it for saveAgain()

    BatchRoute& route_;
    BatchConditionSource conditions_;
    PriceTable prices_;
    PrivacyPolicy policy_;
    BatchSave save_;
    BudgetLedger& ledger_;
    std::map<int, Offered> offers_;
    std::map<std::string, Open> open_;
    std::map<std::string, BatchRecord> unsaved_;  // MG-4948: by key
    std::set<std::string> keys_;  // every record of this session and every one taken back
    int lastOffer_ = 0;
};

}  // namespace mg::ai
