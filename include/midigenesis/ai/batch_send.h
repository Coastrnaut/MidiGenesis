#pragma once
// MG-1330 (CAP-0044, AC-1): offers a batch of independent requests and sends it once, through a route the caller gives.
//   offer   checks opt-in, consent, every limit and the uncached-equivalent allowance for all requests together
//   accept  the person's explicit yes to that offer
//   send    checks again, applies the privacy filter, saves the record, then submits at most once per offer
//   collect matches the results by name, checks each reply like a normal one and books it
// A submitted batch that is not booked yet counts at its worst case in every later check. An unknown submission outcome is
// booked at the worst case and never sent again. No refusal picks another route. The live route is qt::ClaudeBatchRoute
// (MG-3801). Pure C++20, Qt-free; the route is the only thing that can reach a provider.
#include <functional>
#include <map>
#include <optional>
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
inline constexpr const char* kBatchRecordSchema = "mg.ai.batch/1";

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
    virtual void cancel(const std::string& batchId) = 0;
};

enum class BatchState { Saved, Submitted, Refused, Uncertain, Finished, Cancelled };
std::string batchStateName(BatchState s);
struct BatchRecord {
    BatchState state = BatchState::Saved;
    std::string batchId;
    std::vector<std::pair<std::string, std::string>> requests;  // name, fingerprint; never request or reply text
    Json toJson() const;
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
};
struct BatchCollected {
    bool ok = false;
    bool pending = false;
    std::string code, message;
    std::vector<BatchItemOutcome> items;  // in the order of the batch; empty unless ok and not pending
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
    // Asks the route to stop and closes the batch: finished results are kept, the rest is booked at the worst case.
    BatchCollected cancel(const std::string& batchId);
    // MG-3801: the batches that are submitted and not booked, and what they count at their worst case.
    std::vector<std::string> openBatches() const;
    BudgetTotals openWorst() const;
    // MG-3801: later offers, checks and bookings use these. What an open batch counts was fixed when it was sent.
    void setRules(PriceTable prices, PrivacyPolicy policy);

private:
    struct Offered {
        std::vector<std::pair<std::string, std::string>> fingerprints;
        bool accepted = false, used = false, uncertain = false;
    };
    struct Open {
        BatchRecord record;
        std::vector<BatchItem> items;
        BatchRouteInput worst;
        std::string destination;  // MG-3801: a batch is collected only where it was sent
    };
    BatchRouteInput inputFor(const std::vector<BatchItem>& items) const;
    BatchCollected close(const std::string& batchId, bool cancelled);
    void book(const BatchItem& item, const StructuredResponse* response);

    BatchRoute& route_;
    BatchConditionSource conditions_;
    PriceTable prices_;
    PrivacyPolicy policy_;
    BatchSave save_;
    BudgetLedger& ledger_;
    std::map<int, Offered> offers_;
    std::map<std::string, Open> open_;
    int lastOffer_ = 0;
};

}  // namespace mg::ai
