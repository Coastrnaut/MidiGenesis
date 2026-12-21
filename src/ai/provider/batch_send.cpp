// MG-1330: batch offer and sender (see batch_send.h).
#include "midigenesis/ai/batch_send.h"

#include <algorithm>
#include <cstdio>
#include <set>
#include <utility>

#include "midigenesis/ai/audit.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {
std::string money(double v, const std::string& currency) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.6f", v);
    return std::string(buf) + (currency.empty() ? "" : " " + currency);
}

bool validName(const std::string& n) {
    if (n.empty() || n.size() > 64) return false;
    return std::all_of(n.begin(), n.end(), [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
    });
}

// Why the items cannot be one batch; "" when they can.
std::string problemOf(const std::vector<BatchItem>& items) {
    if (items.empty()) return "a batch needs at least one request";
    if (items.size() > kMaxBatchRequests) return "a batch has at most " + std::to_string(kMaxBatchRequests) + " requests";
    std::set<std::string> names;
    for (const auto& i : items) {
        if (!validName(i.name)) return "a request name has 1 to 64 letters, digits, '-' or '_'";
        if (!names.insert(i.name).second) return "the request name " + i.name + " is used twice";
        if (i.request.model.empty() || i.request.model != items.front().request.model) return "every request names the same model";
        // Kept thinking blocks are opaque and never hashed, so an offer could not name them.
        for (const auto& t : i.request.turns)
            if (!t.contentBlocks.empty()) return "request " + i.name + " continues an answer with kept thinking; send it as a normal request";
        if (auto f = validateRequest(i.request, claudeCapabilities())) return "request " + i.name + ": " + f->message;
    }
    return {};
}

std::vector<std::pair<std::string, std::string>> fingerprintsOf(const std::vector<BatchItem>& items) {
    std::vector<std::pair<std::string, std::string>> out;
    for (const auto& i : items) out.emplace_back(i.name, batchFingerprint(i.request));
    return out;
}

// The innermost provider of the privacy filter: keeps the filtered request and answers with a reply given beforehand.
// Nothing is sent.
class Holder : public ModelProvider {
public:
    std::string name() const override { return "batch"; }
    bool isMock() const override { return false; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    StructuredResponse send(const StructuredRequest& req) override {
        filtered = req;
        return reply;
    }
    std::optional<StructuredRequest> filtered;
    StructuredResponse reply;
};
}  // namespace

std::string batchFingerprint(const StructuredRequest& r) {
    JsonArray turns;
    for (const auto& t : r.turns) {
        JsonArray parts;
        for (const auto& c : t.toolCalls) parts.push_back(Json(JsonObject{{"id", Json(c.id)}, {"input", c.input}, {"name", Json(c.name)}}));
        for (const auto& o : t.toolResults)
            parts.push_back(Json(JsonObject{{"content", Json(o.content)}, {"error", Json(o.isError)}, {"for", Json(o.toolUseId)}}));
        turns.push_back(Json(std::move(parts)));
    }
    JsonArray descriptions;
    for (const auto& t : r.tools) descriptions.push_back(Json(t.description));
    return sha256Hex(Json(JsonObject{{"descriptions", Json(std::move(descriptions))}, {"request", Json(requestHash(r))}, {"turns", Json(std::move(turns))}}).dump());
}

std::string batchStateName(BatchState s) {
    switch (s) {
        case BatchState::Saved: return "saved";
        case BatchState::Submitted: return "submitted";
        case BatchState::Refused: return "refused";
        case BatchState::Uncertain: return "uncertain";
        case BatchState::Finished: return "finished";
        case BatchState::Cancelled: return "cancelled";
    }
    return "unknown";
}

Json BatchRecord::toJson() const {
    JsonArray list;
    for (const auto& [name, fingerprint] : requests) list.push_back(Json(JsonObject{{"fingerprint", Json(fingerprint)}, {"name", Json(name)}}));
    return Json(JsonObject{{"batch_id", Json(batchId)}, {"requests", Json(std::move(list))}, {"schema", Json(kBatchRecordSchema)}, {"state", Json(batchStateName(state))}});
}

std::string BatchOffer::text() const {
    if (!allowed) return message;
    const CostEstimate& cost = checked.estimate.cost;
    const CostEstimate& uncached = checked.uncachedAdds;
    std::string s = std::to_string(checked.requests) + (checked.requests == 1 ? " request" : " requests") + " in one batch: at most " +
                    (cost.known ? money(cost.amount, cost.currency) : "an unknown cost (" + cost.reason + ")") +
                    " at your prices, with no batch discount assumed. Counted as if nothing were cached: " +
                    (uncached.known ? money(uncached.amount, uncached.currency) : std::string("unknown")) + ".";
    if (allowanceLeft) s += " Left of the allowance after it: " + money(*allowanceLeft, cost.currency) + ".";
    s += " Results may take up to 24 hours. " + retention.summary;
    for (const auto& f : retention.facts) s += " " + f;
    return s + " Source: " + retention.sourceUrl + ", checked " + retention.checkedOn + ".";
}

BatchSender::BatchSender(BatchRoute& route, BatchConditionSource conditions, PriceTable prices, PrivacyPolicy policy, BatchSave save, BudgetLedger& ledger)
    : route_(route), conditions_(std::move(conditions)), prices_(std::move(prices)), policy_(std::move(policy)), save_(std::move(save)), ledger_(ledger) {}

BatchRouteInput BatchSender::inputFor(const std::vector<BatchItem>& items) const {
    const std::string& model = items.front().request.model;
    BatchRouteInput in;
    if (conditions_) {  // without a source nothing is opted in
        const BatchConditions c = conditions_(model);
        in.optedIn = c.optedIn;
        in.consentRecorded = c.consentRecorded;
        in.limits = c.limits;
        in.spent = c.spent;
        in.uncachedBooked = c.uncached;
    }
    in.requests = static_cast<int>(items.size());
    in.estimate.cost.known = true;
    for (const auto& i : items) {
        const PreflightEstimate e = preflightEstimate(i.request, prices_, model);
        in.estimate.inputTokens += e.inputTokens;
        in.estimate.outputTokens += e.outputTokens;
        in.estimate.cost.known = in.estimate.cost.known && e.cost.known;
        in.estimate.cost.amount += e.cost.amount;
        in.estimate.cost.currency = e.cost.currency;
        in.estimate.cost.reason = e.cost.reason;
    }
    in.uncachedAdds = uncachedEquivalentCost(in.estimate.inputTokens, in.estimate.outputTokens, prices_, model);
    // Submitted batches that are not booked yet count at their worst case.
    const BudgetTotals waiting = openWorst();
    in.spent.requestsSent += waiting.requestsSent;
    in.spent.inputTokens += waiting.inputTokens;
    in.spent.outputTokens += waiting.outputTokens;
    in.spent.knownCost += waiting.knownCost;
    in.spent.unknownCostAttempts += waiting.unknownCostAttempts;
    for (const auto& [id, o] : open_) addUncachedEquivalent(in.uncachedBooked, o.worst.uncachedAdds);
    return in;
}

BudgetTotals BatchSender::openWorst() const {
    BudgetTotals t;
    for (const auto& [id, o] : open_) {
        t.requestsSent += o.worst.requests;
        t.inputTokens += o.worst.estimate.inputTokens;
        t.outputTokens += o.worst.estimate.outputTokens;
        if (o.worst.estimate.cost.known) t.knownCost += o.worst.estimate.cost.amount;
        else ++t.unknownCostAttempts;
    }
    return t;
}

std::vector<std::string> BatchSender::openBatches() const {
    std::vector<std::string> out;
    for (const auto& [id, o] : open_) out.push_back(id);
    return out;
}

void BatchSender::setRules(PriceTable prices, PrivacyPolicy policy) {
    prices_ = std::move(prices);
    policy_ = std::move(policy);
}

BatchOffer BatchSender::offer(const std::vector<BatchItem>& items) {
    BatchOffer o;
    if (const std::string problem = problemOf(items); !problem.empty()) {
        o.code = kBatchInvalidCode;
        o.message = problem + "; nothing was sent";
        return o;
    }
    o.checked = inputFor(items);
    const BatchRouteDecision d = decideBatchRoute(o.checked);
    if (!d.allowed) {
        o.code = d.code;
        o.message = d.message;
        return o;
    }
    o.retention = route_.retention();
    if (o.retention.summary.empty() || o.retention.sourceUrl.empty() || o.retention.checkedOn.empty()) {
        o.code = kBatchRetentionMissingCode;
        o.message = "it is not known how long the provider keeps a batch, so it is not offered; nothing was sent";
        return o;
    }
    o.allowed = true;
    o.id = ++lastOffer_;
    if (o.checked.limits.maxCost > 0)
        o.allowanceLeft = o.checked.limits.maxCost - o.checked.uncachedBooked.amount - o.checked.uncachedAdds.amount;
    offers_[o.id].fingerprints = fingerprintsOf(items);
    return o;
}

bool BatchSender::accept(int offerId) {
    const auto it = offers_.find(offerId);
    if (it == offers_.end() || it->second.used) return false;
    it->second.accepted = true;
    return true;
}

BatchSendResult BatchSender::send(int offerId, const std::vector<BatchItem>& items) {
    BatchSendResult out;
    auto refuse = [&](std::string code, std::string message) {
        out.code = std::move(code);
        out.message = std::move(message);
        return out;
    };
    const auto it = offers_.find(offerId);
    if (it == offers_.end() || !it->second.accepted) return refuse(kBatchNotAcceptedCode, "the person did not accept this offer; nothing was sent");
    Offered& offered = it->second;
    if (offered.uncertain) return refuse(kBatchUncertainCode, "the outcome of this batch is unknown; it was not sent again");
    if (offered.used) return refuse(kBatchOfferUsedCode, "this offer was already sent once; it was not sent again");
    if (items.empty() || fingerprintsOf(items) != offered.fingerprints)
        return refuse(kBatchOfferChangedCode, "the requests differ from the accepted offer; nothing was sent");
    Open open;
    open.worst = inputFor(items);
    if (const BatchRouteDecision d = decideBatchRoute(open.worst); !d.allowed) return refuse(d.code, d.message);
    std::vector<BatchItem> filtered;
    for (const auto& i : items) {
        Holder holder;
        PrivacyFilteredProvider filter(holder, policy_);
        const StructuredResponse r = filter.send(i.request);
        if (!holder.filtered) return refuse(kBatchPrivacyRefusedCode, "request " + i.name + ": " + r.failure.message + "; nothing was sent");
        filtered.push_back({i.name, *holder.filtered});
    }
    open.record.requests = offered.fingerprints;
    open.destination = route_.destination();
    if (!save_ || !save_(open.record).ok()) return refuse(kBatchNotSavedCode, "the batch record could not be saved; nothing was sent");
    offered.used = true;  // from here this offer never leads to another submission
    BatchSubmitReply reply = route_.submit(filtered);
    // A batch without a usable name of its own can never be collected, so its outcome counts as unknown.
    if (reply.outcome == BatchSubmitReply::Outcome::Accepted && (reply.batchId.empty() || open_.count(reply.batchId) != 0))
        reply.outcome = BatchSubmitReply::Outcome::Unknown;
    open.record.batchId = reply.batchId;
    open.record.state = reply.outcome == BatchSubmitReply::Outcome::Accepted  ? BatchState::Submitted
                        : reply.outcome == BatchSubmitReply::Outcome::Refused ? BatchState::Refused
                                                                              : BatchState::Uncertain;
    // When this second save fails the stored record still says "saved", which a reader treats as an unknown outcome.
    const bool updated = save_(open.record).ok();
    out.record = open.record;
    if (open.record.state == BatchState::Refused) return refuse(kBatchRefusedCode, "the batch was refused: " + reply.message);
    if (open.record.state == BatchState::Uncertain) {
        offered.uncertain = true;
        for (const auto& i : items) book(i, nullptr);
        return refuse(kBatchUncertainCode, "it is not known whether the provider took the batch; it is booked at its worst case and will not be sent again" +
                                              (reply.message.empty() ? std::string() : ". Reason: " + reply.message));
    }
    open.items = items;
    open_[reply.batchId] = std::move(open);
    out.ok = true;
    out.message = updated ? "the batch was submitted" : "the batch was submitted, but its record could not be updated";
    return out;
}

void BatchSender::book(const BatchItem& item, const StructuredResponse* response) {
    AttemptRecord a;
    a.sent = true;
    a.model = item.request.model;
    const PreflightEstimate worst = preflightEstimate(item.request, prices_, a.model);
    if (response != nullptr && response->usage.reported) {
        const TokenUsage& u = response->usage;
        a.usage = u;
        a.usageReported = true;
        a.chargedInput = u.inputTokens + u.cacheCreationInputTokens + u.cacheReadInputTokens;
        a.chargedOutput = u.outputTokens;
        a.cost = estimateCost(u, prices_, a.model);  // full prices: a batch discount is never assumed
    } else if (response != nullptr && !response->ok && response->failure.httpStatus >= 400) {
        a.cost = {true, 0, {}, "error result without usage; assumed not billed"};
    } else {
        a.chargedInput = worst.inputTokens;
        a.chargedOutput = worst.outputTokens;
        a.cost = worst.cost;
        a.cost.reason = "usage not reported; worst case charged; " + worst.cost.reason;
    }
    if (response == nullptr) a.failureCode = "batch.no_result";
    else if (!response->ok) a.failureCode = response->failure.code;
    ledger_.record(std::move(a));
}

BatchCollected BatchSender::collect(const std::string& batchId) { return close(batchId, false); }

BatchCollected BatchSender::cancel(const std::string& batchId) {
    if (const auto it = open_.find(batchId); it != open_.end() && it->second.destination == route_.destination()) route_.cancel(batchId);
    return close(batchId, true);
}

BatchCollected BatchSender::close(const std::string& batchId, bool cancelled) {
    BatchCollected out;
    const auto it = open_.find(batchId);
    if (it == open_.end()) {
        out.code = kBatchUnknownCode;
        out.message = "no open batch has this name";
        return out;
    }
    Open& open = it->second;
    if (open.destination != route_.destination()) {
        out.pending = true;
        out.code = kBatchOtherDestinationCode;
        out.message = "the batch was sent to " + open.destination + ", but the provider address is now " + route_.destination() + "; nothing was contacted";
        return out;
    }
    const BatchResultsReply reply = route_.results(batchId);
    if (!cancelled && (!reply.ok || !reply.finished)) {
        out.ok = reply.ok;
        out.pending = true;
        out.message = reply.message;
        return out;
    }
    std::map<std::string, const StructuredResponse*> byName;
    for (const auto& i : open.items) byName[i.name] = nullptr;
    bool matches = true;
    for (const auto& r : reply.results) {
        const auto slot = byName.find(r.name);
        if (slot == byName.end() || slot->second != nullptr) matches = false;
        else slot->second = &r.response;
    }
    if (!matches) {
        out.code = kBatchResultsMismatchCode;
        out.message = "the results name a request that was not sent, or one twice; none of them is used";
        if (!cancelled) return out;  // still open: its worst case keeps counting
        for (auto& [name, response] : byName) response = nullptr;
    }
    for (const auto& i : open.items) {
        BatchItemOutcome o;
        o.name = i.name;
        const StructuredResponse* got = byName[i.name];
        book(i, got);
        o.missing = got == nullptr;
        if (got != nullptr) {
            Holder holder;
            holder.reply = *got;
            PrivacyFilteredProvider filter(holder, policy_);
            o.response = filter.send(i.request);  // gives withheld track names back, as for a normal request
            if (o.response.ok) {
                std::optional<ProviderFailure> bad = validateToolCalls(o.response.toolCalls);
                if (!bad) bad = isolateResponse(i.request, o.response);
                if (bad) {
                    StructuredResponse denied;
                    denied.failure = *bad;
                    denied.usage = o.response.usage;
                    denied.model = o.response.model;
                    o.response = std::move(denied);
                }
            }
        }
        out.items.push_back(std::move(o));
    }
    out.ok = matches;
    open.record.state = cancelled ? BatchState::Cancelled : BatchState::Finished;
    if (!save_(open.record).ok()) out.message += out.message.empty() ? "the batch record could not be updated" : "; the batch record could not be updated";
    open_.erase(it);
    return out;
}

}  // namespace mg::ai
