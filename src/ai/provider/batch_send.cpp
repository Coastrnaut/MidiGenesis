// MG-1330: batch offer and sender (see batch_send.h).
#include "midigenesis/ai/batch_send.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iterator>
#include <set>
#include <string_view>
#include <utility>

#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/key_ring.h"  // MG-5240: keyRingCostWithoutUsage
#include "midigenesis/ai/model_names.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::ai {

namespace {
std::string money(double v, const std::string& currency) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.6f", v);
    return std::string(buf) + (currency.empty() ? "" : " " + currency);
}

constexpr const char* kUnsavedText = "the record of an earlier batch is not saved yet; nothing was sent";  // MG-4948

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

// What requests count together at their worst case; the cost is known only when every one is.
struct Worst {
    std::int64_t inputTokens = 0, outputTokens = 0;
    CostEstimate cost, uncached;
};
void add(CostEstimate& total, const CostEstimate& c) {
    total.known = total.known && c.known;
    total.amount += c.amount;
    total.currency = c.currency;
    total.reason = c.reason;
}
Worst worstOf(const std::vector<BatchRequestRecord>& requests) {
    Worst w;
    w.cost.known = w.uncached.known = true;
    for (const auto& r : requests) {
        w.inputTokens += r.inputTokens;
        w.outputTokens += r.outputTokens;
        add(w.cost, r.cost);
        add(w.uncached, r.uncached);
    }
    return w;
}

bool isHex(const std::string& s, std::size_t digits) {
    return s.size() == digits && std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

std::string utcNow(std::chrono::system_clock::time_point now) {
    const std::tm t = platform::utcCalendar(std::chrono::system_clock::to_time_t(now));
    char buf[80];
    std::snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02dZ", t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
    return buf;
}

// YYYY-MM-DDTHH:MM:SSZ
bool isUtcTime(const std::string& s) {
    constexpr std::string_view form = "0000-00-00T00:00:00Z";
    if (s.size() != form.size()) return false;
    for (std::size_t i = 0; i < form.size(); ++i)
        if (form[i] == '0' ? s[i] < '0' || s[i] > '9' : s[i] != form[i]) return false;
    return true;
}

Json amountJson(const CostEstimate& c) { return c.known ? Json(c.amount) : Json(); }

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
    for (const auto& r : requests) {
        JsonObject o{{"cost", amountJson(r.cost)},
                     {"currency", Json(r.cost.currency)},
                     {"fingerprint", Json(r.fingerprint)},
                     {"input_tokens", Json(r.inputTokens)},
                     {"name", Json(r.name)},
                     {"output_tokens", Json(r.outputTokens)},
                     {"structured", Json(r.structured)},
                     {"uncached_cost", amountJson(r.uncached)}};
        if (r.outcome) o["outcome"] = Json(*r.outcome);  // MG-3847: stopped batches only
        if (r.servedModel) o["served_model"] = Json(*r.servedModel);  // MG-1329: another model, or none, answered
        list.push_back(Json(std::move(o)));
    }
    JsonObject record{{"batch_id", Json(batchId)},
                      {"created", Json(created)},
                      {"destination", Json(destination)},
                      {"key", Json(key)},
                      {"model", Json(model)},
                      {"requests", Json(std::move(list))},
                      {"schema", Json(kBatchRecordSchema)},
                      {"state", Json(batchStateName(state))}};
    if (!stopAccepted.empty()) record["stop_accepted"] = Json(stopAccepted);  // MG-4316: only while a stop is under way
    return Json(std::move(record));
}

Result<BatchRecord> BatchRecord::fromJson(const Json& j) {
    auto bad = [](const std::string& why) { return Result<BatchRecord>::fail(kBatchRecordInvalidCode, "not a batch record: " + why); };
    if (!j.isObject() || j["schema"].asString() != kBatchRecordSchema) return bad("schema");
    BatchRecord out;
    for (auto [field, target] : {std::pair{"key", &out.key}, {"created", &out.created}, {"batch_id", &out.batchId}, {"destination", &out.destination}, {"model", &out.model}}) {
        if (!j[field].isString()) return bad(field);
        *target = j[field].asString();
    }
    if (!isHex(out.key, 32)) return bad("key");
    if (out.created.size() != 20 || out.created.back() != 'Z') return bad("created");
    if (out.destination.empty()) return bad("destination");
    if (out.model.empty()) return bad("model");
    bool known = false;
    for (const BatchState s : {BatchState::Saved, BatchState::Submitted, BatchState::Refused, BatchState::Uncertain, BatchState::Finished, BatchState::Cancelled})
        if (j["state"].asString() == batchStateName(s)) {
            out.state = s;
            known = true;
        }
    if (!known) return bad("state");
    if (out.batchId.empty() && (out.state == BatchState::Submitted || out.state == BatchState::Finished || out.state == BatchState::Cancelled)) return bad("batch_id");
    if (j.contains("stop_accepted")) {  // MG-4316
        out.stopAccepted = j["stop_accepted"].isString() ? j["stop_accepted"].asString() : std::string();
        if (!isUtcTime(out.stopAccepted) || out.state != BatchState::Submitted) return bad("stop_accepted");
    }
    if (!j["requests"].isArray() || j["requests"].asArray().empty() || j["requests"].asArray().size() > kMaxBatchRequests) return bad("requests");
    std::set<std::string> names;
    for (const Json& r : j["requests"].asArray()) {
        BatchRequestRecord q;
        q.name = r["name"].asString();
        q.fingerprint = r["fingerprint"].asString();
        if (!validName(q.name) || !names.insert(q.name).second) return bad("request name");
        if (!isHex(q.fingerprint, 64)) return bad("fingerprint");
        const auto input = r["input_tokens"].asIntExact(), output = r["output_tokens"].asIntExact();
        if (!input.ok() || !output.ok() || input.value() < 0 || output.value() < 0) return bad("tokens");
        q.inputTokens = input.value();
        q.outputTokens = output.value();
        if (!r["currency"].isString() || !r["structured"].isBool()) return bad("currency or structured");
        for (auto [field, cost] : {std::pair{"cost", &q.cost}, {"uncached_cost", &q.uncached}}) {
            const Json& v = r[field];
            if (!r.contains(field) || !(v.isNull() || (v.isNumber() && v.asDouble() >= 0))) return bad(field);
            cost->known = !v.isNull();
            cost->amount = v.asDouble();
            cost->currency = r["currency"].asString();
            cost->reason = cost->known ? "worst case kept with the batch" : "the price was unknown when the batch was sent";
        }
        q.structured = r["structured"].asBool();
        if (r.contains("outcome")) {  // MG-3847
            const std::string v = r["outcome"].isString() ? r["outcome"].asString() : std::string();
            if (v != "answered" && v != "cancelled") return bad("outcome");
            q.outcome = v;
        }
        if (r.contains("served_model")) {  // MG-1329
            if (!r["served_model"].isString() || r["served_model"].asString().size() > kModelNameMaxBytes) return bad("served_model");
            q.servedModel = r["served_model"].asString();
        }
        out.requests.push_back(std::move(q));
    }
    return out;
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
    const Worst w = worstOf(requestsFor(items));
    in.estimate.inputTokens = w.inputTokens;
    in.estimate.outputTokens = w.outputTokens;
    in.estimate.cost = w.cost;
    in.uncachedAdds = w.uncached;
    // Submitted batches that are not booked yet count at their worst case.
    const BudgetTotals waiting = openWorst();
    addTotals(in.spent, waiting);
    in.open = waiting;
    for (const auto& [id, o] : open_) addUncachedEquivalent(in.uncachedBooked, worstOf(o.record.requests).uncached);
    return in;
}

std::vector<BatchRequestRecord> BatchSender::requestsFor(const std::vector<BatchItem>& items) const {
    std::vector<BatchRequestRecord> out;
    for (const auto& i : items) {
        const PreflightEstimate e = preflightEstimate(i.request, prices_, i.request.model);
        BatchRequestRecord r;
        r.name = i.name;
        r.fingerprint = batchFingerprint(i.request);
        r.inputTokens = e.inputTokens;
        r.outputTokens = e.outputTokens;
        r.cost = e.cost;
        r.uncached = uncachedEquivalentCost(e.inputTokens, e.outputTokens, prices_, i.request.model);
        r.structured = i.request.outputSchema.has_value();
        out.push_back(std::move(r));
    }
    return out;
}

BudgetTotals BatchSender::openWorst() const {
    BudgetTotals t;
    for (const auto& [id, o] : open_) {
        const Worst w = worstOf(o.record.requests);
        t.requestsSent += static_cast<int>(o.record.requests.size());
        t.inputTokens += w.inputTokens;
        t.outputTokens += w.outputTokens;
        if (w.cost.known) t.knownCost += w.cost.amount;
        else ++t.unknownCostAttempts;
    }
    return t;
}

std::vector<std::string> BatchSender::openBatches() const {
    std::vector<std::string> out;
    for (const auto& [id, o] : open_) out.push_back(id);
    return out;
}

std::string BatchSender::recordKey(const std::string& batchId) const {
    const auto it = open_.find(batchId);
    return it == open_.end() ? std::string() : it->second.record.key;
}

std::string BatchSender::stopAccepted(const std::string& batchId) const {
    const auto it = open_.find(batchId);
    return it == open_.end() ? std::string() : it->second.record.stopAccepted;
}

BatchState BatchSender::resume(const BatchRecord& record) {
    if (!keys_.insert(record.key).second) return record.state;
    if (record.state == BatchState::Submitted) {
        if (open_.count(record.batchId) == 0) open_[record.batchId].record = record;
        return record.state;
    }
    if (record.state != BatchState::Saved) return record.state;
    BatchRecord uncertain = record;
    uncertain.state = BatchState::Uncertain;
    for (const auto& r : uncertain.requests) book(uncertain.model, r, nullptr);
    if (save_) (void)save_(uncertain);  // when this fails, the next session finds "saved" and comes to the same answer
    return uncertain.state;
}

bool BatchSender::keep(const BatchRecord& record) {
    if (save_(record).ok()) {
        unsaved_.erase(record.key);
        return true;
    }
    unsaved_[record.key] = record;
    return false;
}

bool BatchSender::saveAgain() {
    for (auto it = unsaved_.begin(); it != unsaved_.end();) it = save_(it->second).ok() ? unsaved_.erase(it) : std::next(it);
    return unsaved_.empty();
}

std::vector<std::string> BatchSender::unsavedRecords() const {
    std::vector<std::string> out;
    for (const auto& [key, record] : unsaved_) out.push_back(key);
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
    for (const auto& i : items)  // MG-4338: before the person is asked anything
        if (const auto no = privateRefusal(i.request.content)) {
            o.code = no->code;
            o.message = "request " + i.name + ": " + no->message;
            return o;
        }
    if (!saveAgain()) {  // MG-4948
        o.code = kBatchRecordUnsavedCode;
        o.message = kUnsavedText;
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
    if (!saveAgain()) return refuse(kBatchRecordUnsavedCode, kUnsavedText);  // MG-4948
    Open open;
    if (const BatchRouteDecision d = decideBatchRoute(inputFor(items)); !d.allowed) return refuse(d.code, d.message);
    std::vector<BatchItem> filtered;
    for (const auto& i : items) {
        if (const auto no = privateRefusal(i.request.content)) return refuse(no->code, "request " + i.name + ": " + no->message);  // MG-4338
        Holder holder;
        PrivacyFilteredProvider filter(holder, policy_);
        const StructuredResponse r = filter.send(i.request);
        if (!holder.filtered) return refuse(kBatchPrivacyRefusedCode, "request " + i.name + ": " + r.failure.message + "; nothing was sent");
        filtered.push_back({i.name, *holder.filtered});
    }
    const auto now = std::chrono::system_clock::now();
    open.record.created = utcNow(now);
    open.record.destination = route_.destination();
    open.record.model = items.front().request.model;
    open.record.requests = requestsFor(items);
    open.record.key = sha256Hex(std::to_string(now.time_since_epoch().count()) + "/" + std::to_string(offerId) + open.record.toJson().dump()).substr(0, 32);
    keys_.insert(open.record.key);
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
    // When this second save fails the stored record still says "saved", which a reader treats as an unknown outcome. MG-4948:
    // it is tried again, because it holds the provider's name for the batch.
    const bool updated = keep(open.record);
    out.record = open.record;
    if (open.record.state == BatchState::Refused) return refuse(kBatchRefusedCode, "the batch was refused: " + reply.message);
    if (open.record.state == BatchState::Uncertain) {
        offered.uncertain = true;
        for (const auto& r : open.record.requests) book(open.record.model, r, nullptr);
        return refuse(kBatchUncertainCode, "it is not known whether the provider took the batch; it is booked at its worst case and will not be sent again" +
                                              (reply.message.empty() ? std::string() : ". Reason: " + reply.message));
    }
    open.items = items;
    open_[reply.batchId] = std::move(open);
    out.ok = true;
    out.message = updated ? "the batch was submitted" : "the batch was submitted, but its record could not be updated";
    return out;
}

void BatchSender::book(const std::string& model, const BatchRequestRecord& worst, const StructuredResponse* response) {
    AttemptRecord a;
    a.sent = true;
    a.model = model;
    if (response != nullptr && response->usage.reported) {
        const TokenUsage& u = response->usage;
        a.usage = u;
        a.usageReported = true;
        a.chargedInput = u.inputTokens + u.cacheCreationInputTokens + u.cacheReadInputTokens;
        a.chargedOutput = u.outputTokens;
        a.cost = bookedCostOf(u, prices_, a.model);  // full prices: a batch discount is never assumed
        const std::string billed = billedModel(prices_, a.model, response->model);
        const CostEstimate served = estimateCost(u, prices_, billed);
        const bool tooLong = served.reason == kLongPromptReason;  // MG-4842
        if (response->model.empty() || tooLong || (billed != a.model && !served.known)) {  // MG-4969: the cost can't be known: the worst case stays booked
            if (worst.cost.known && (!a.cost.known || worst.cost.amount > a.cost.amount)) a.cost = worst.cost;
            a.cost.reason = "cost unknown: " + (response->model.empty() ? std::string("the answer named no model") : tooLong ? std::string(kLongPromptReason) :
                                                "no price for " + clipModelName(billed) + ", which answered") +
                            "; worst case counted; " + a.cost.reason;
        } else if (billed != a.model) {  // MG-1329 FR-013: the provider bills the model that answered
            if (!a.cost.known || served.amount > a.cost.amount) a.cost = served;
            a.cost.reason += "; another model answered, the higher price is booked";
        }
    } else if (response != nullptr && !response->ok && response->failure.httpStatus >= 400 && !namesTokens(response->usage) &&
               (response->failure.knownFree || keyRingCostWithoutUsage(response->failure) == KeyRingCost::Release)) {
        // MG-5240: Claude's documentation (Message Batches) says that a failed request of a batch isn't billed; the route marks it
        // at Claude's own address, whatever its error. Elsewhere the status decides, as for a single request.
        a.cost = {true, 0, {}, "error result without usage; assumed not billed"};
    } else {
        PreflightEstimate e;
        e.inputTokens = worst.inputTokens;
        e.outputTokens = worst.outputTokens;
        e.cost = worst.cost;
        a.cost.reason = "usage not reported; worst case counted; " + worst.cost.reason;
        if (response != nullptr) {  // MG-5240, MG-5268: one good count can be above its part, and a dearer model can have answered
            const AnswerWorstCase counted = worstCaseOfAnswer(e, response->usage, prices_, a.model, response->model);
            e = counted.estimate;
            a.cost.reason = worstCaseReason(counted, response->model, worst.cost.reason);
        }
        a.chargedInput = e.inputTokens;
        a.chargedOutput = e.outputTokens;
        e.cost.reason = a.cost.reason;
        a.cost = e.cost;
    }
    if (response == nullptr) a.failureCode = "batch.no_result";
    else if (!response->ok) a.failureCode = response->failure.code;
    ledger_.record(std::move(a));
}

BatchCollected BatchSender::collect(const std::string& batchId) { return close(batchId); }

BatchCollected BatchSender::cancel(const std::string& batchId) {
    const auto it = open_.find(batchId);
    if (it == open_.end() || it->second.record.destination != route_.destination()) return close(batchId);  // says why
    const BatchStopReply stop = route_.cancel(batchId);
    bool unsaved = false;
    BatchRecord& record = it->second.record;
    if (stop.outcome == BatchStopReply::Outcome::Accepted && record.stopAccepted.empty()) {
        record.stopAccepted = utcNow(std::chrono::system_clock::now());
        unsaved = !keep(record);  // MG-4948: an older unsaved state must not be written over the mark
    }
    // MG-4316: a stop is refused, for example, because the batch has ended: its answers are shown at once.
    BatchCollected out = close(batchId);
    out.stop = stop;
    if (!out.closed && unsaved && unsaved_.count(record.key) != 0) {  // close() may have saved it at its second try
        out.recordUnsaved = true;
        out.unsavedRecord = record.key;
    }
    return out;
}

BatchCollected BatchSender::close(const std::string& batchId) {
    BatchCollected out;
    const auto it = open_.find(batchId);
    if (it == open_.end()) {
        out.code = kBatchUnknownCode;
        out.message = "no open batch has this name";
        return out;
    }
    Open& open = it->second;
    out.model = open.record.model;
    if (open.record.destination != route_.destination()) {
        out.pending = true;
        out.code = kBatchOtherDestinationCode;
        out.message = "the batch was sent to " + open.record.destination + ", but the provider address is now " + route_.destination() + "; nothing was contacted";
        return out;
    }
    (void)saveAgain();  // MG-4948: records of other batches; it holds up nothing here
    const BatchResultsReply reply = route_.results(batchId);
    out.notFound = reply.notFound;
    out.stopAccepted = open.record.stopAccepted;
    if (!reply.ok || !reply.finished) {
        out.ok = reply.ok;
        out.pending = true;
        out.message = reply.message;
        return out;
    }
    std::map<std::string, const StructuredResponse*> byName;
    for (const auto& r : open.record.requests) byName[r.name] = nullptr;
    bool matches = true;
    for (const auto& r : reply.results) {
        const auto slot = byName.find(r.name);
        if (slot == byName.end() || slot->second != nullptr) matches = false;
        else slot->second = &r.response;
    }
    if (!matches) {
        out.code = kBatchResultsMismatchCode;
        out.message = "the results name a request that was not sent, or one twice; none of them is used";
        return out;  // still open: its worst case keeps counting
    }
    const bool cancelled = !open.record.stopAccepted.empty() || reply.stopBegun;  // MG-4316: what the provider said, not the button
    for (std::size_t n = 0; n < open.record.requests.size(); ++n) {
        BatchRequestRecord& r = open.record.requests[n];
        BatchItemOutcome o;
        o.name = r.name;
        const StructuredResponse* got = byName[r.name];
        // MG-3847: what a stopped batch did with each request, kept in its record.
        if (cancelled) r.outcome = got == nullptr || (!got->ok && (got->failure.kind == FailureKind::Cancelled || sentButNotProcessed(got->failure.code))) ? "cancelled" : "answered";
        if (got != nullptr && got->ok && got->model != open.record.model) r.servedModel = clipModelName(got->model);
        o.servedModel = r.servedModel;
        book(open.record.model, r, got);
        o.missing = got == nullptr;
        if (got != nullptr) {
            StructuredRequest request;
            if (!open.items.empty()) {
                request = open.items[n].request;
                Holder holder;
                holder.reply = *got;
                PrivacyFilteredProvider filter(holder, policy_);
                o.response = filter.send(request);  // gives withheld track names back, as for a normal request
            } else {  // MG-3802: the text is not kept. An empty request offers no tool, so an answer with a tool call is refused.
                request.model = open.record.model;
                if (r.structured) request.outputSchema = Json::object();
                o.response = *got;
            }
            if (o.response.ok) {
                std::optional<ProviderFailure> bad = validateToolCalls(o.response.toolCalls);
                if (!bad) bad = isolateResponse(request, o.response);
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
    out.ok = true;
    open.record.state = cancelled ? BatchState::Cancelled : BatchState::Finished;
    open.record.stopAccepted.clear();  // before it is kept: only an open batch has the mark
    out.stopAccepted.clear();
    out.closed = open.record.state;
    if (!keep(open.record)) {
        out.recordUnsaved = true;
        out.unsavedRecord = open.record.key;
        out.message += out.message.empty() ? "the batch record could not be updated" : "; the batch record could not be updated";
    }
    open_.erase(it);
    return out;
}

}  // namespace mg::ai
