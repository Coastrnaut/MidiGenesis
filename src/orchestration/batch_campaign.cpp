// MG-633 provider batch campaigns. Contract: specs/633-mg-633-provider-batch-campaigns/contracts/batch-campaign.md.
#include "midigenesis/orchestration/batch_campaign.h"

#include <algorithm>
#include <chrono>
#include <set>
#include <utility>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/content_hash.h"

namespace mg::orch {

namespace {

constexpr const char* kPrefix = "campaign.";

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

Error mapTxError(const Error& e) {
    if (e.code == "ws.store.read_only") return fail("ws.service.read_only", e.message);
    return e;
}

std::string clip(std::string_view s, std::size_t max) {
    if (s.size() <= max) return std::string(s);
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return std::string(s.substr(0, n));
}

bool matches(std::string_view s, std::size_t minLen, std::size_t maxLen, std::string_view extra, bool upper) {
    if (s.size() < minLen || s.size() > maxLen) return false;
    for (char ch : s) {
        const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || (upper && ch >= 'A' && ch <= 'Z') ||
                        extra.find(ch) != std::string_view::npos;
        if (!ok) return false;
    }
    return true;
}

std::string stepKey(const std::string& brief, const std::string& stage, int turn) { return brief + "/" + stage + "/" + std::to_string(turn); }

Json limitsJson(const ws::BudgetLimitValues& l) {
    Json j = Json::object();
    j["maxRequests"] = Json(l.maxRequests);
    j["maxInputTokens"] = Json(l.maxInputTokens);
    j["maxOutputTokens"] = Json(l.maxOutputTokens);
    j["maxCostMicros"] = Json(l.maxCostMicros);
    j["currency"] = Json(l.currency);
    return j;
}
ws::BudgetLimitValues limitsFrom(const Json& j) {
    ws::BudgetLimitValues l;
    l.maxRequests = j["maxRequests"].asInt();
    l.maxInputTokens = j["maxInputTokens"].asInt();
    l.maxOutputTokens = j["maxOutputTokens"].asInt();
    l.maxCostMicros = j["maxCostMicros"].asInt();
    l.currency = j["currency"].asString("USD");
    return l;
}

Json usageJson(const ws::BudgetUsage& u) {
    Json j = Json::object();
    j["requests"] = Json(u.requests);
    j["inputTokens"] = Json(u.inputTokens);
    j["outputTokens"] = Json(u.outputTokens);
    j["knownCostMicros"] = Json(u.knownCostMicros);
    j["unknownCostAttempts"] = Json(u.unknownCostAttempts);
    j["attempts"] = Json(u.attempts);
    j["openAttempts"] = Json(u.openAttempts);
    j["uncertainAttempts"] = Json(u.uncertainAttempts);
    j["overruns"] = Json(u.overruns);
    j["currency"] = Json(u.currency);
    return j;
}

// ---------------- folded campaign state ----------------

struct Header {
    std::string id, label, budget;
    std::vector<CampaignStage> stages;
    std::vector<std::pair<std::string, std::string>> briefs;  // id, blob hash
    ws::BudgetLimitValues limits;
};
struct ReqRec {
    std::string id, brief, stage, step, attempt, lane, model, retryOf;
    int turn = 1;
    bool mock = false;
};
struct ResRec {
    std::string request, step, status, outputHash, failureCode;
    std::vector<std::string> reasons;
};
struct Fold {
    Header hdr;
    std::map<std::string, std::vector<ReqRec>> requestsByStep;
    std::map<std::string, ReqRec> requests;
    std::set<std::string> released;
    std::map<std::string, ResRec> results;    // by request id, or "offline:<step>"
    std::map<std::string, std::string> decisions;  // same keys
    std::map<std::string, std::string> resolved;   // request id -> choice
    std::map<std::string, ws::ProviderAttemptRecord> attempts;  // ledger rows of the campaign budget
    bool mock = false;
};

std::string offlineKey(const std::string& step) { return "offline:" + step; }

Result<Header> parseHeader(const std::string& id, const Json& p) {
    Header h;
    h.id = id;
    h.label = p["label"].asString();
    h.budget = p["budget"].asString();
    h.limits = limitsFrom(p["limits"]);
    if (!p["stages"].isArray() || !p["briefs"].isArray()) return fail("orch.campaign.unknown", "the campaign record is damaged");
    for (const auto& s : p["stages"].asArray()) {
        CampaignStage st;
        st.key = s["key"].asString();
        st.title = s["title"].asString();
        auto lane = campaignLaneFromName(s["lane"].asString());
        if (!lane) return fail("orch.campaign.unknown", "the campaign record names an unknown lane");
        st.lane = *lane;
        st.maxOutputTokens = static_cast<int>(s["maxOutputTokens"].asInt(2048));
        st.repairTurns = static_cast<int>(s["repairTurns"].asInt(0));
        h.stages.push_back(std::move(st));
    }
    for (const auto& b : p["briefs"].asArray()) h.briefs.emplace_back(b["id"].asString(), b["hash"].asString());
    return h;
}

// MG-5313: `whole`: were the campaign's entries read to their end?
Result<Fold> fold(ws::WorkspaceService& song, std::string_view campaign, Status* whole = nullptr) {
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto& r = *rd.value();
    auto evs = r.eventsFor(song.info().id.str());
    if (!evs.ok()) return evs.error();
    Fold f;
    bool found = false;
    for (const auto& e : evs.value()) {
        if (e.kind.rfind(kPrefix, 0) != 0) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kCampaignEventSchema) continue;
        const Json& p = j.value();
        if (p["campaign"].asString() != campaign) continue;
        if (e.kind == kCampaignCreatedEvent) {
            auto h = parseHeader(std::string(campaign), p);
            if (!h.ok()) return h.error();
            f.hdr = std::move(h).take();
            found = true;
        } else if (e.kind == kCampaignRequestEvent) {
            ReqRec q;
            q.id = p["request"].asString();
            q.brief = p["brief"].asString();
            q.stage = p["stage"].asString();
            q.turn = static_cast<int>(p["turn"].asInt(1));
            q.step = stepKey(q.brief, q.stage, q.turn);
            q.attempt = p["providerAttempt"].asString();
            q.lane = p["lane"].asString();
            q.model = p["model"].asString();
            q.retryOf = p["retryOf"].asString();
            q.mock = p["mock"].asBool();
            f.mock = f.mock || q.mock;
            f.requestsByStep[q.step].push_back(q);
            f.requests[q.id] = q;
        } else if (e.kind == kCampaignReleasedEvent) {
            f.released.insert(p["request"].asString());
        } else if (e.kind == kCampaignResultEvent) {
            ResRec s;
            s.request = p["request"].asString();
            s.step = stepKey(p["brief"].asString(), p["stage"].asString(), static_cast<int>(p["turn"].asInt(1)));
            s.status = p["status"].asString();
            s.outputHash = p["outputHash"].asString();
            s.failureCode = p["failureCode"].asString();
            if (p["reasons"].isArray())
                for (const auto& x : p["reasons"].asArray()) s.reasons.push_back(x.asString());
            f.results[s.request.empty() ? offlineKey(s.step) : s.request] = s;
        } else if (e.kind == kCampaignDecisionEvent) {
            const std::string req = p["request"].asString();
            const std::string step = stepKey(p["brief"].asString(), p["stage"].asString(), static_cast<int>(p["turn"].asInt(1)));
            f.decisions[req.empty() ? offlineKey(step) : req] = p["decision"].asString();
        } else if (e.kind == kCampaignResolvedEvent) {
            f.resolved[p["request"].asString()] = p["choice"].asString();
        }
    }
    if (whole) *whole = r.whole();
    if (!found) return fail("orch.campaign.unknown", "no campaign '" + clip(campaign, 64) + "' in this song");
    auto session = r.sessionBudget(f.hdr.budget);
    if (!session.ok()) return session.error();
    if (session.value()) {
        auto rows = r.providerAttempts(session.value()->id);
        if (!rows.ok()) return rows.error();
        if (whole) *whole = r.whole();
        for (auto& a : rows.value()) f.attempts[a.id.str()] = a;
    }
    return f;
}

// ---------------- the walk of one brief (pure) ----------------

enum class ActKind { None, Send, Offline, DecideStored, Release };
struct NextAction {
    ActKind kind = ActKind::None;
    std::size_t stage = 0;
    int turn = 1;
    std::string request;  // DecideStored / Release: the request (or offline key); Send: retryOf
    std::vector<std::string> repairReasons;
};
struct BriefWalk {
    CampaignBriefView view;
    std::optional<CampaignPendingDecision> pending;
    bool uncertain = false;
    NextAction next;
    std::map<std::string, std::string> outputHashes;  // accepted outputs by stage key
};

bool billableAttempt(const ws::ProviderAttemptRecord* a) { return !a || !a->reservedCostMicros || *a->reservedCostMicros > 0; }

CampaignPendingDecision pendingFor(const ReqRec& q, const ws::ProviderAttemptRecord* a, bool providerFailed) {
    CampaignPendingDecision d;
    d.request = q.id;
    d.brief = q.brief;
    d.stage = q.stage;
    d.step = q.step;
    d.turn = q.turn;
    d.providerAttempt = q.attempt;
    d.reason = providerFailed ? "provider_failed" : "uncertain";
    d.dispatched = a ? a->dispatched : true;
    d.billable = billableAttempt(a);
    d.acknowledgementRequired = !providerFailed && d.dispatched && d.billable;
    d.choices = {CampaignChoice::Retry, CampaignChoice::Abandon};
    if (providerFailed) {
        d.explanation = "The provider answered with a failure; it was stored and is never resent automatically. Retry sends one new request; abandon stops this brief.";
    } else if (!d.dispatched) {
        d.explanation = "The request was never sent (its reservation was not marked dispatched), but startup recovery already charged the reservation. Retry sends it once; abandon stops this brief.";
    } else {
        d.explanation = std::string("The request may have reached the provider but no result was stored") +
                        (d.billable ? "; a charge may already have occurred, so a retry can be charged twice." : "; the lane is not billable.") +
                        " It is never resent automatically. Retry needs your choice; abandon stops this brief.";
    }
    return d;
}

std::string decisionFor(const ResRec& r, const CampaignStage& st, int turn) {
    if (r.status == "accepted" || r.status == "offline_done") return "advance";
    if (r.status == "refused") return turn <= st.repairTurns ? "repair" : "brief_failed";
    if (r.status == "provider_failed") return "brief_held";
    return "brief_failed";
}

BriefWalk walkBrief(const Fold& f, const std::string& brief) {
    BriefWalk w;
    w.view.id = brief;
    bool started = false;
    const auto finish = [&](std::string state) { w.view.state = std::move(state); return w; };
    for (std::size_t si = 0; si < f.hdr.stages.size(); ++si) {
        const CampaignStage& st = f.hdr.stages[si];
        CampaignStepView sv;
        sv.stage = st.key;
        std::vector<std::string> reasons;
        for (int turn = 1;; ++turn) {
            const std::string step = stepKey(brief, st.key, turn);
            sv.turns = turn;
            const auto pushView = [&](std::string state) {
                sv.state = std::move(state);
                w.view.steps.push_back(sv);
            };
            if (st.lane == CampaignLane::Offline) {
                const std::string ok = offlineKey(step);
                auto res = f.results.find(ok);
                if (res == f.results.end()) {
                    w.next = NextAction{ActKind::Offline, si, turn, {}, {}};
                    pushView("pending");
                    return finish(started ? "running" : "pending");
                }
                started = true;
                auto d = f.decisions.find(ok);
                if (d == f.decisions.end()) {
                    w.next = NextAction{ActKind::DecideStored, si, turn, ok, {}};
                    pushView("stored");
                    return finish("running");
                }
                sv.decision = d->second;
                if (d->second == "advance") {
                    w.outputHashes[st.key] = res->second.outputHash;
                    pushView("decided");
                    break;
                }
                pushView("failed");
                return finish("failed");
            }
            auto reqs = f.requestsByStep.find(step);
            if (reqs == f.requestsByStep.end() || reqs->second.empty()) {
                w.next = NextAction{ActKind::Send, si, turn, {}, reasons};
                pushView("pending");
                return finish(started ? "running" : "pending");
            }
            started = true;
            const ReqRec& last = reqs->second.back();
            if (f.released.count(last.id)) {
                w.next = NextAction{ActKind::Send, si, turn, {}, reasons};
                pushView("released");
                return finish("running");
            }
            auto attIt = f.attempts.find(last.attempt);
            const ws::ProviderAttemptRecord* att = attIt == f.attempts.end() ? nullptr : &attIt->second;
            auto res = f.results.find(last.id);
            auto resolution = f.resolved.find(last.id);
            if (res != f.results.end()) {
                auto d = f.decisions.find(last.id);
                if (d == f.decisions.end()) {
                    w.next = NextAction{ActKind::DecideStored, si, turn, last.id, {}};
                    pushView("stored");
                    return finish("running");
                }
                sv.decision = d->second;
                if (d->second == "advance") {
                    w.outputHashes[st.key] = res->second.outputHash;
                    pushView("decided");
                    break;
                }
                if (d->second == "repair") {
                    reasons = res->second.reasons;
                    continue;
                }
                if (d->second == "brief_failed") {
                    pushView("failed");
                    return finish("failed");
                }
                // brief_held: a stored provider failure.
                if (resolution != f.resolved.end()) {
                    if (resolution->second == "abandon") {
                        pushView("abandoned");
                        return finish("abandoned");
                    }
                    w.next = NextAction{ActKind::Send, si, turn, last.id, reasons};
                    pushView("pending");
                    return finish("running");
                }
                w.pending = pendingFor(last, att, true);
                pushView("held");
                return finish("held");
            }
            // A request without a stored result.
            if (att && att->state == ws::AttemptState::Reserved && !att->dispatched) {
                w.next = NextAction{ActKind::Release, si, turn, last.id, {}};
                pushView("never_sent");
                return finish("running");
            }
            if (resolution != f.resolved.end()) {
                if (resolution->second == "abandon") {
                    pushView("abandoned");
                    return finish("abandoned");
                }
                w.next = NextAction{ActKind::Send, si, turn, last.id, reasons};
                pushView("pending");
                return finish("running");
            }
            w.pending = pendingFor(last, att, false);
            w.uncertain = true;
            pushView("uncertain");
            return finish("held");
        }
    }
    return finish("done");
}

Result<std::string> readBlob(ws::WorkspaceStore& store, const std::string& hash) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    return rd.value()->blobs().get(hash, ws::BlobKind::Brief);
}

}  // namespace

// ---------------- names and stages ----------------

std::string_view campaignLaneName(CampaignLane l) {
    switch (l) {
        case CampaignLane::Claude: return "claude";
        case CampaignLane::Qwen: return "qwen";
        case CampaignLane::Offline: return "offline";
    }
    return "offline";
}
std::optional<CampaignLane> campaignLaneFromName(std::string_view n) {
    if (n == "claude") return CampaignLane::Claude;
    if (n == "qwen") return CampaignLane::Qwen;
    if (n == "offline") return CampaignLane::Offline;
    return std::nullopt;
}
std::string_view campaignPointName(CampaignPoint p) {
    switch (p) {
        case CampaignPoint::BeforeSend: return "before_send";
        case CampaignPoint::AfterSend: return "after_send";
        case CampaignPoint::AfterResult: return "after_result";
    }
    return "before_send";
}
std::string_view campaignChoiceName(CampaignChoice c) { return c == CampaignChoice::Retry ? "retry" : "abandon"; }

std::vector<CampaignStage> defaultSongStages() {
    using L = CampaignLane;
    return {
        {"S0", "Brief to song spec", L::Claude, 2048, 1},
        {"S1", "Plan with hook (MGL)", L::Claude, 8192, 1},
        {"S1.5", "Offline plan lint", L::Offline, 2048, 0},
        {"S2", "Alternative hooks", L::Qwen, 4096, 0},
        {"S3", "Compile seeds", L::Offline, 2048, 0},
        {"S4", "Measure", L::Offline, 2048, 0},
        {"S5a", "First critique (tool facts)", L::Qwen, 4096, 0},
        {"S5b", "Final critique as an MGL diff", L::Claude, 4096, 1},
        {"S6", "Revise (bounded)", L::Offline, 2048, 0},
        {"S7", "Select (two-order judge)", L::Qwen, 2048, 0},
        {"S8", "Export", L::Offline, 2048, 0},
    };
}

Status validateCampaignSpec(const CampaignSpec& s) {
    const auto bad = [](std::string m) { return Status::fail("orch.campaign.spec", std::move(m)); };
    if (!matches(s.label, 1, 40, "-", false)) return bad("the campaign label must be 1..40 of a-z, 0-9 and '-'");
    if (s.briefs.empty() || s.briefs.size() > kMaxCampaignBriefs) return bad("a campaign has 1..64 briefs");
    std::set<std::string> ids;
    for (const auto& b : s.briefs) {
        if (!matches(b.id, 1, 32, "_-", false)) return bad("a brief id must be 1..32 of a-z, 0-9, '_' and '-'");
        if (!ids.insert(b.id).second) return bad("brief ids must be unique");
        if (b.text.empty() || b.text.size() > kMaxCampaignBriefBytes) return bad("a brief text must be 1..16384 bytes");
    }
    if (s.stages.empty() || s.stages.size() > kMaxCampaignStages) return bad("a campaign has 1..32 stages");
    std::set<std::string> keys;
    for (const auto& st : s.stages) {
        if (!matches(st.key, 1, 16, "._-", true)) return bad("a stage key must be 1..16 of A-Z, a-z, 0-9, '.', '_' and '-'");
        if (!keys.insert(st.key).second) return bad("stage keys must be unique");
        if (st.title.size() > 64) return bad("a stage title is at most 64 bytes");
        if (st.maxOutputTokens < 1 || st.maxOutputTokens > kMaxCampaignOutputTokens) return bad("maxOutputTokens must be 1..32768");
        if (st.repairTurns < 0 || st.repairTurns > kMaxCampaignRepairTurns) return bad("repairTurns must be 0 or 1");
    }
    return okStatus();
}

CampaignLaneBinding laneFromBudgetLayer(ai::ModelProvider& top, ws::PersistentBudgetProvider& layer) {
    CampaignLaneBinding b;
    b.provider = &top;
    b.reservationFor = [&layer](const ai::StructuredRequest& req) -> Result<ws::ReservationRequest> { return layer.reservationFor(req); };
    b.adoptReservation = [&layer](const ws::ProviderAttemptId& id) { return layer.adoptReservation(id); };
    b.settlePending = [&layer] { return layer.settlePending(); };
    return b;
}

Json CampaignRunReport::toJson() const {
    Json j = Json::object();
    j["stop"] = Json(stop);
    j["stopDetail"] = Json(stopDetail);
    j["sent"] = Json(static_cast<std::int64_t>(sent));
    j["released"] = Json(static_cast<std::int64_t>(released));
    j["finishedFromStored"] = Json(static_cast<std::int64_t>(finishedFromStored));
    j["offlineSteps"] = Json(static_cast<std::int64_t>(offlineSteps));
    j["repairs"] = Json(static_cast<std::int64_t>(repairs));
    j["briefsDone"] = Json(static_cast<std::int64_t>(briefsDone));
    j["briefsHeld"] = Json(static_cast<std::int64_t>(briefsHeld));
    j["briefsFailed"] = Json(static_cast<std::int64_t>(briefsFailed));
    j["briefsAbandoned"] = Json(static_cast<std::int64_t>(briefsAbandoned));
    j["uncertain"] = Json(static_cast<std::int64_t>(uncertain));
    return j;
}

Json CampaignView::toJson() const {
    Json j = Json::object();
    j["campaign"] = Json(campaign);
    j["label"] = Json(label);
    j["budget"] = Json(budget);
    j["mock"] = Json(mock);
    if (mock) j["mockStatement"] = Json(kCampaignMockStatement);
    j["limits"] = limitsJson(limits);
    j["session"] = usageJson(session);
    j["claude"] = usageJson(claude);
    j["qwen"] = usageJson(qwen);
    Json bs = Json::array();
    for (const auto& b : briefs) {
        Json bj = Json::object();
        bj["id"] = Json(b.id);
        bj["state"] = Json(b.state);
        Json steps = Json::array();
        for (const auto& s : b.steps) {
            Json sj = Json::object();
            sj["stage"] = Json(s.stage);
            sj["state"] = Json(s.state);
            sj["turns"] = Json(s.turns);
            if (!s.decision.empty()) sj["decision"] = Json(s.decision);
            steps.push(std::move(sj));
        }
        bj["steps"] = std::move(steps);
        bs.push(std::move(bj));
    }
    j["briefs"] = std::move(bs);
    Json rs = Json::array();
    for (const auto& r : reservations) {
        Json rj = Json::object();
        rj["providerAttempt"] = Json(r.providerAttempt);
        rj["request"] = Json(r.request);
        rj["brief"] = Json(r.brief);
        rj["stage"] = Json(r.stage);
        rj["turn"] = Json(r.turn);
        rj["lane"] = Json(r.lane);
        rj["model"] = Json(r.model);
        rj["state"] = Json(r.state);
        rj["dispatched"] = Json(r.dispatched);
        rj["reservedInputTokens"] = Json(r.reservedInputTokens);
        rj["reservedOutputTokens"] = Json(r.reservedOutputTokens);
        rj["reservedCostMicros"] = r.reservedCostMicros ? Json(*r.reservedCostMicros) : Json();
        Json c = Json::object();
        c["requests"] = Json(r.charged.requests);
        c["inputTokens"] = Json(r.charged.inputTokens);
        c["outputTokens"] = Json(r.charged.outputTokens);
        c["costMicros"] = r.charged.costMicros ? Json(*r.charged.costMicros) : Json();
        rj["charged"] = std::move(c);
        rs.push(std::move(rj));
    }
    j["reservations"] = std::move(rs);
    Json ps = Json::array();
    for (const auto& p : pending) {
        Json pj = Json::object();
        pj["request"] = Json(p.request);
        pj["step"] = Json(p.step);
        pj["reason"] = Json(p.reason);
        pj["providerAttempt"] = Json(p.providerAttempt);
        pj["dispatched"] = Json(p.dispatched);
        pj["billable"] = Json(p.billable);
        pj["acknowledgementRequired"] = Json(p.acknowledgementRequired);
        pj["explanation"] = Json(p.explanation);
        ps.push(std::move(pj));
    }
    j["pending"] = std::move(ps);
    return j;
}

// ---------------- BatchCampaign ----------------

BatchCampaign::BatchCampaign(ws::WorkspaceService& song, ws::ProviderBudgetPort& port, ws::IdGenerator& ids, Clock clock)
    : song_(&song), port_(&port), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime BatchCampaign::now() const {
    if (clock_) return clock_();
    return ws::UtcTime{std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()};
}

namespace {

// One campaign event in its own transaction; optional blobs written in the same transaction. Returns the event id.
Result<std::string> appendEvent(ws::WorkspaceService& song, ws::IdGenerator& ids, ws::UtcTime at, const char* kind, Json payload,
                                const std::vector<std::string>& blobs = {}, std::vector<std::string>* hashes = nullptr) {
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is open read-only");
    auto eid = ids.next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    payload["schema"] = Json(kCampaignEventSchema);
    if (std::string(kind) == kCampaignRequestEvent || std::string(kind) == kCampaignCreatedEvent) {
        if (!payload.contains("request") && std::string(kind) == kCampaignRequestEvent) payload["request"] = Json(eid.value().str());
        if (std::string(kind) == kCampaignCreatedEvent) payload["campaign"] = Json(eid.value().str());
    }
    auto tx = song.store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    for (const auto& b : blobs) {
        auto put = w.writeBlobs().put(ws::BlobKind::Brief, b);
        if (!put.ok()) return put.error();
        if (hashes) hashes->push_back(put.value().ref.hash);
    }
    if (hashes && std::string(kind) == kCampaignCreatedEvent) {
        // Brief hashes are filled by the caller's layout: briefs[i].hash = hashes[i].
        Json& bs = payload["briefs"];
        std::size_t i = 0;
        Json fixed = Json::array();
        for (const auto& b : bs.asArray()) {
            Json c = b;
            c["hash"] = Json(i < hashes->size() ? (*hashes)[i] : std::string());
            fixed.push(std::move(c));
            ++i;
        }
        bs = std::move(fixed);
    }
    if (hashes && std::string(kind) == kCampaignResultEvent && !hashes->empty()) payload["outputHash"] = Json(hashes->front());
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kind, song.info().id.str(), payload.dump(), at}); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return mapTxError(s.error());
    return eid.value().str();
}

}  // namespace

Result<std::string> BatchCampaign::create(const CampaignSpec& spec) {
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; no campaign was created");
    if (auto v = validateCampaignSpec(spec); !v.ok()) return v.error();
    const std::string budget = std::string(kCampaignBudgetPrefix) + spec.label;
    ws::ProviderBudgetLedger ledger(song_->store(), *ids_, [this] { return now(); });
    auto existing = ledger.sessionBudget(budget);
    if (!existing.ok()) return existing.error();
    if (existing.value()) return fail("orch.campaign.exists", "a campaign budget '" + budget + "' already exists");
    if (auto s = ledger.openSession(budget, spec.limits); !s.ok()) return s.error();
    if (spec.claudeLimits)
        if (auto s = ledger.setRoleBudget(budget, "claude", *spec.claudeLimits); !s.ok()) return s.error();
    if (spec.qwenLimits)
        if (auto s = ledger.setRoleBudget(budget, "qwen", *spec.qwenLimits); !s.ok()) return s.error();
    Json p = Json::object();
    p["label"] = Json(spec.label);
    p["budget"] = Json(budget);
    p["limits"] = limitsJson(spec.limits);
    if (spec.claudeLimits) p["claudeLimits"] = limitsJson(*spec.claudeLimits);
    if (spec.qwenLimits) p["qwenLimits"] = limitsJson(*spec.qwenLimits);
    Json st = Json::array();
    for (const auto& s : spec.stages) {
        Json sj = Json::object();
        sj["key"] = Json(s.key);
        sj["title"] = Json(s.title);
        sj["lane"] = Json(std::string(campaignLaneName(s.lane)));
        sj["maxOutputTokens"] = Json(s.maxOutputTokens);
        sj["repairTurns"] = Json(s.repairTurns);
        st.push(std::move(sj));
    }
    p["stages"] = std::move(st);
    Json bs = Json::array();
    std::vector<std::string> texts;
    for (const auto& b : spec.briefs) {
        Json bj = Json::object();
        bj["id"] = Json(b.id);
        bs.push(std::move(bj));
        texts.push_back(b.text);
    }
    p["briefs"] = std::move(bs);
    std::vector<std::string> hashes;
    return appendEvent(*song_, *ids_, now(), kCampaignCreatedEvent, std::move(p), texts, &hashes);
}

Result<CampaignRunReport> BatchCampaign::run(std::string_view campaign, CampaignLanes& lanes, const CampaignStageHandler& handler,
                                             const CampaignStopHook& stop) {
    Status whole = okStatus();
    auto f0 = fold(*song_, campaign, &whole);
    if (!f0.ok()) return f0.error();
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was sent");
    const Header hdr = f0.value().hdr;
    bool needProvider = false, needOffline = false;
    for (const auto& st : hdr.stages) {
        if (st.lane == CampaignLane::Offline) {
            needOffline = true;
            continue;
        }
        needProvider = true;
        const auto& lane = st.lane == CampaignLane::Claude ? lanes.claude : lanes.qwen;
        if (!lane || !lane->provider || !lane->reservationFor || !lane->adoptReservation)
            return fail("orch.campaign.lane_missing", "stage " + st.key + " needs the " + std::string(campaignLaneName(st.lane)) +
                                                          " lane, which is not connected; nothing was sent (no fallback to another provider)");
    }
    if ((needProvider && (!handler.request || !handler.check)) || (needOffline && !handler.offline))
        return fail("orch.campaign.handler", "the stage handler lacks a request, check or offline step this campaign needs");

    CampaignRunReport rep;
    const auto stopHere = [&](CampaignPoint p, const std::string& key) {
        if (stop && stop(p, key)) {
            rep.stop = "interrupted";
            rep.stopDetail = std::string(campaignPointName(p)) + " " + key;
            return true;
        }
        return false;
    };
    // A crash between a reservation and its write-ahead request event leaves a reservation no event names; it was
    // never dispatched (the chain marks dispatch only after adopting it), so it is released at no charge.
    if (whole.ok()) {  // MG-5313: else its event may only be unread
        std::set<std::string> named;
        for (const auto& [rid, q] : f0.value().requests) named.insert(q.attempt);
        for (const auto& [aid, att] : f0.value().attempts) {
            if (att.state != ws::AttemptState::Reserved || att.dispatched || named.count(aid)) continue;
            auto s = port_->settle(att.id, ws::Settlement{ws::SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, kCampaignReleasedCode});
            if (!s.ok()) return s.error();
            Json p = Json::object();
            p["campaign"] = Json(std::string(campaign));
            p["request"] = Json("");
            p["providerAttempt"] = Json(aid);
            p["reason"] = Json("unreferenced_reservation");
            auto ev = appendEvent(*song_, *ids_, now(), kCampaignReleasedEvent, std::move(p));
            if (!ev.ok()) return ev.error();
            ++rep.released;
        }
    }
    std::map<std::string, std::string> briefTexts;
    for (const auto& [id, hash] : hdr.briefs) {
        auto t = readBlob(song_->store(), hash);
        if (!t.ok()) return t.error();
        briefTexts[id] = t.value();
    }

    for (const auto& briefEntry : hdr.briefs) {
        const std::string& brief = briefEntry.first;
        for (int guard = 0; guard < 10000; ++guard) {
            auto fr = fold(*song_, campaign, &whole);
            if (!fr.ok()) return fr.error();
            const Fold& f = fr.value();
            BriefWalk w = walkBrief(f, brief);
            if (w.view.state == "done" || w.view.state == "failed" || w.view.state == "abandoned" || w.view.state == "held") break;
            const NextAction& a = w.next;
            const CampaignStage& st = hdr.stages[a.stage];
            // MG-5313: this step's request may stand in the part that can't be read. An answer that is there is still used.
            if (!whole.ok() && st.lane != CampaignLane::Offline && a.kind != ActKind::DecideStored) return whole.error();
            const std::string key = stepKey(brief, st.key, a.turn);
            CampaignStepContext ctx;
            ctx.campaign = std::string(campaign);
            ctx.brief = CampaignBrief{brief, briefTexts[brief]};
            ctx.stage = st;
            ctx.turn = a.turn;
            ctx.repairReasons = a.repairReasons;
            for (const auto& [k, h] : w.outputHashes) {
                auto o = readBlob(song_->store(), h);
                if (!o.ok()) return o.error();
                ctx.outputs[k] = o.value();
            }
            const auto decisionPayload = [&](const std::string& request, const std::string& decision) {
                Json p = Json::object();
                p["campaign"] = Json(std::string(campaign));
                p["request"] = Json(request);
                p["brief"] = Json(brief);
                p["stage"] = Json(st.key);
                p["turn"] = Json(a.turn);
                p["decision"] = Json(decision);
                return p;
            };
            const auto persistenceStop = [&](const Error& e) {
                rep.stop = "persistence";
                rep.stopDetail = e.code;
            };
            if (a.kind == ActKind::DecideStored) {
                const ResRec& r = f.results.at(a.request);
                const std::string d = decisionFor(r, st, a.turn);
                auto ev = appendEvent(*song_, *ids_, now(), kCampaignDecisionEvent,
                                      decisionPayload(a.request.rfind("offline:", 0) == 0 ? std::string() : a.request, d));
                if (!ev.ok()) {
                    if (ev.error().code == "ws.service.read_only") return ev.error();
                    persistenceStop(ev.error());
                    break;
                }
                ++rep.finishedFromStored;
                if (d == "repair") ++rep.repairs;
                continue;
            }
            if (a.kind == ActKind::Release) {
                const ReqRec& q = f.requests.at(a.request);
                auto pid = ws::ProviderAttemptId::parse(q.attempt);
                if (!pid.ok()) return pid.error();
                auto s = port_->settle(pid.value(), ws::Settlement{ws::SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, kCampaignReleasedCode});
                if (!s.ok()) return s.error();
                Json p = Json::object();
                p["campaign"] = Json(std::string(campaign));
                p["request"] = Json(q.id);
                p["providerAttempt"] = Json(q.attempt);
                p["reason"] = Json("never_dispatched");
                auto ev = appendEvent(*song_, *ids_, now(), kCampaignReleasedEvent, std::move(p));
                if (!ev.ok()) {
                    persistenceStop(ev.error());
                    break;
                }
                ++rep.released;
                continue;
            }
            if (a.kind == ActKind::Offline) {
                auto out = handler.offline(ctx);
                Json p = Json::object();
                p["campaign"] = Json(std::string(campaign));
                p["request"] = Json("");
                p["brief"] = Json(brief);
                p["stage"] = Json(st.key);
                p["turn"] = Json(a.turn);
                std::vector<std::string> blobs;
                if (out.ok() && out.value().size() <= kMaxCampaignOutputBytes) {
                    p["status"] = Json("offline_done");
                    blobs.push_back(out.value());
                } else {
                    p["status"] = Json("offline_failed");
                    p["failureCode"] = Json(clip(out.ok() ? "orch.campaign.output_size" : out.error().code, 64));
                }
                std::vector<std::string> hashes;
                auto ev = appendEvent(*song_, *ids_, now(), kCampaignResultEvent, std::move(p), blobs, &hashes);
                if (!ev.ok()) {
                    persistenceStop(ev.error());
                    break;
                }
                ++rep.offlineSteps;
                ResRec r;
                r.status = out.ok() && out.value().size() <= kMaxCampaignOutputBytes ? "offline_done" : "offline_failed";
                auto dv = appendEvent(*song_, *ids_, now(), kCampaignDecisionEvent, decisionPayload("", decisionFor(r, st, a.turn)));
                if (!dv.ok()) {
                    persistenceStop(dv.error());
                    break;
                }
                continue;
            }
            // ---- provider send ----
            CampaignLaneBinding& lane = *(st.lane == CampaignLane::Claude ? lanes.claude : lanes.qwen);
            const std::string laneName(campaignLaneName(st.lane));
            // MG-1134: an answer of either lane whose cost is not recorded stops the run, before and right after a send.
            const auto unrecordedCost = [&] {
                for (const auto* l : {&lanes.claude, &lanes.qwen}) {
                    if (!*l || !(*l)->settlePending) continue;
                    if (const Status s = (*l)->settlePending(); !s.ok()) {
                        rep.stop = "persistence";
                        rep.stopDetail = s.error().code + ": " + s.error().message;
                        return true;
                    }
                }
                return false;
            };
            if (unrecordedCost()) break;
            ai::StructuredRequest req = handler.request(ctx);
            req.maxTokens = st.maxOutputTokens;
            // MG-4314: a text that is too long stops the run before anything is reserved, recorded or sent.
            if (const auto refusal = lane.provider->refusalBeforeSend(req); refusal && refusal->code == ai::kPrivacyTextTooLong) {
                rep.stop = "text_too_long";
                rep.stopDetail = refusal->code + ": " + refusal->message;
                break;
            }
            auto rr = lane.reservationFor(req);
            if (!rr.ok()) return rr.error();
            if (rr.value().sessionLabel != hdr.budget || rr.value().role != laneName)
                return fail("orch.campaign.binding", "the " + laneName + " lane's provider chain is bound to another budget or role; nothing was sent");
            auto reserved = port_->reserve(rr.value());
            if (!reserved.ok()) {
                const auto& code = reserved.error().code;
                if (code == "ws.budget.exceeded" || code == "ws.budget.cost_unknown") {
                    rep.stop = "budget";
                    rep.stopDetail = "the campaign budget refused the reservation for " + key + " (" + code + "); nothing was sent";
                    break;
                }
                return reserved.error();
            }
            const ws::ProviderAttemptId attempt = reserved.value().id;
            Json p = Json::object();
            p["campaign"] = Json(std::string(campaign));
            p["brief"] = Json(brief);
            p["stage"] = Json(st.key);
            p["turn"] = Json(a.turn);
            p["lane"] = Json(laneName);
            p["providerAttempt"] = Json(attempt.str());
            p["requestDigest"] = Json(sha256Hex(req.system + "\n" + (req.turns.empty() ? std::string() : req.turns.front().text) + "\n" +
                                                std::to_string(req.maxTokens)));
            p["provider"] = Json(clip(lane.provider->name(), 64));
            p["providerKind"] = Json(ai::providerKindName(lane.provider->capabilities().kind));
            p["model"] = Json(clip(reserved.value().model, 64));
            p["mock"] = Json(lane.provider->isMock());
            if (!a.request.empty()) p["retryOf"] = Json(a.request);
            auto reqEv = appendEvent(*song_, *ids_, now(), kCampaignRequestEvent, std::move(p));
            if (!reqEv.ok()) {
                // Not sent: a failed release only keeps too much reserved.
                (void)port_->settle(attempt, ws::Settlement{ws::SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "campaign.persistence"});
                if (reqEv.error().code == "ws.service.read_only") return reqEv.error();
                persistenceStop(reqEv.error());
                break;
            }
            if (stopHere(CampaignPoint::BeforeSend, key)) return rep;
            if (auto s = lane.adoptReservation(attempt); !s.ok()) {
                // Not sent: a failed release only keeps too much reserved.
                (void)port_->settle(attempt, ws::Settlement{ws::SettleOutcome::FailedUnsent, false, 0, 0, std::nullopt, "campaign.adopt"});
                return s.error();
            }
            ai::StructuredResponse resp = lane.provider->send(req);
            ++rep.sent;
            if (stopHere(CampaignPoint::AfterSend, key)) return rep;
            Json rp = Json::object();
            rp["campaign"] = Json(std::string(campaign));
            rp["request"] = Json(reqEv.value());
            rp["brief"] = Json(brief);
            rp["stage"] = Json(st.key);
            rp["turn"] = Json(a.turn);
            rp["usageReported"] = Json(resp.usage.reported);
            rp["inputTokens"] = Json(resp.usage.inputTokens);
            rp["outputTokens"] = Json(resp.usage.outputTokens);
            std::vector<std::string> blobs;
            ResRec r;
            if (!resp.ok) {
                r.status = "provider_failed";
                rp["failureCode"] = Json(clip(resp.failure.code, 64));
                rp["failureKind"] = Json(clip(resp.failure.code.empty() ? "unknown" : resp.failure.code, 64));
            } else {
                StageCheck chk = handler.check(ctx, resp.text);
                if (chk.ok && chk.output.size() > kMaxCampaignOutputBytes) {
                    chk.ok = false;
                    chk.reasons = {"orch.campaign.output_size: the stage output exceeds 64 KiB"};
                }
                r.status = chk.ok ? "accepted" : "refused";
                if (chk.ok) blobs.push_back(chk.output);
                Json rs = Json::array();
                for (std::size_t i = 0; i < chk.reasons.size() && i < kMaxCampaignReasons; ++i) rs.push(Json(clip(chk.reasons[i], kMaxCampaignReasonBytes)));
                if (!chk.ok) rp["reasons"] = std::move(rs);
            }
            rp["status"] = Json(r.status);
            std::vector<std::string> hashes;
            auto resEv = appendEvent(*song_, *ids_, now(), kCampaignResultEvent, std::move(rp), blobs, &hashes);
            if (!resEv.ok()) {
                persistenceStop(resEv.error());  // the request stays without a result: uncertain on resume, never resent
                break;
            }
            if (stopHere(CampaignPoint::AfterResult, key)) return rep;
            const std::string d = decisionFor(r, st, a.turn);
            auto dv = appendEvent(*song_, *ids_, now(), kCampaignDecisionEvent, decisionPayload(reqEv.value(), d));
            if (!dv.ok()) {
                persistenceStop(dv.error());
                break;
            }
            if (d == "repair") ++rep.repairs;
            if (unrecordedCost()) break;  // the answer and its result are kept
        }
        if (!rep.stop.empty()) break;
    }

    // Final tally.
    auto ff = fold(*song_, campaign);
    if (!ff.ok()) return ff.error();
    for (const auto& b : hdr.briefs) {
        BriefWalk w = walkBrief(ff.value(), b.first);
        if (w.view.state == "done") ++rep.briefsDone;
        else if (w.view.state == "held") ++rep.briefsHeld;
        else if (w.view.state == "failed") ++rep.briefsFailed;
        else if (w.view.state == "abandoned") ++rep.briefsAbandoned;
        if (w.uncertain) ++rep.uncertain;
    }
    if (rep.stop.empty()) rep.stop = "completed";
    return rep;
}

Result<CampaignView> BatchCampaign::view(std::string_view campaign) {
    auto fr = fold(*song_, campaign);
    if (!fr.ok()) return fr.error();
    const Fold& f = fr.value();
    CampaignView v;
    v.campaign = std::string(campaign);
    v.label = f.hdr.label;
    v.budget = f.hdr.budget;
    v.mock = f.mock;
    v.limits = f.hdr.limits;
    for (const auto& b : f.hdr.briefs) {
        BriefWalk w = walkBrief(f, b.first);
        v.briefs.push_back(w.view);
        if (w.pending) v.pending.push_back(*w.pending);
    }
    std::map<std::string, const ReqRec*> byAttempt;
    for (const auto& [id, q] : f.requests) byAttempt[q.attempt] = &q;
    std::vector<ws::ProviderAttemptRecord> rows;
    for (const auto& [id, a] : f.attempts) rows.push_back(a);
    std::sort(rows.begin(), rows.end(), [](const auto& x, const auto& y) {
        return x.createdAt.ms != y.createdAt.ms ? x.createdAt.ms < y.createdAt.ms : x.id.str() < y.id.str();
    });
    for (const auto& a : rows) {
        CampaignReservation r;
        r.providerAttempt = a.id.str();
        r.lane = a.role;
        r.model = a.model;
        r.state = a.failureCode == kCampaignReleasedCode ? std::string("released") : std::string(ws::attemptStateName(a.state));
        r.dispatched = a.dispatched;
        r.reservedInputTokens = a.reservedInputTokens;
        r.reservedOutputTokens = a.reservedOutputTokens;
        r.reservedCostMicros = a.reservedCostMicros;
        r.charged = ws::attemptCharge(a);
        if (auto it = byAttempt.find(r.providerAttempt); it != byAttempt.end()) {
            r.request = it->second->id;
            r.brief = it->second->brief;
            r.stage = it->second->stage;
            r.turn = it->second->turn;
        }
        v.reservations.push_back(std::move(r));
    }
    ws::ProviderBudgetLedger ledger(song_->store(), *ids_);
    auto s = ledger.usage(f.hdr.budget);
    if (!s.ok()) return s.error();
    v.session = s.value();
    auto c = ledger.usage(f.hdr.budget, "claude");
    if (!c.ok()) return c.error();
    v.claude = c.value();
    auto q = ledger.usage(f.hdr.budget, "qwen");
    if (!q.ok()) return q.error();
    v.qwen = q.value();
    return v;
}

Result<std::vector<CampaignPendingDecision>> BatchCampaign::pending(std::string_view campaign) {
    auto fr = fold(*song_, campaign);
    if (!fr.ok()) return fr.error();
    std::vector<CampaignPendingDecision> out;
    for (const auto& b : fr.value().hdr.briefs) {
        BriefWalk w = walkBrief(fr.value(), b.first);
        if (w.pending) out.push_back(*w.pending);
    }
    return out;
}

Status BatchCampaign::resolve(std::string_view campaign, std::string_view request, CampaignChoice choice, const ws::Actor& actor,
                              bool acknowledgePossibleDuplicateCharge) {
    if (actor.kind != ws::ActorKind::User)
        return Status::fail("orch.campaign.not_permitted", "only the person decides about an uncertain or failed campaign request");
    auto p = pending(campaign);
    if (!p.ok()) return p.error();
    const CampaignPendingDecision* d = nullptr;
    for (const auto& x : p.value())
        if (x.request == request) d = &x;
    if (!d) return Status::fail("orch.campaign.not_pending", "the request is not waiting for a decision");
    if (choice == CampaignChoice::Retry && d->acknowledgementRequired && !acknowledgePossibleDuplicateCharge)
        return Status::fail("orch.campaign.confirmation",
                            "the request may already have been charged; acknowledge a possible duplicate charge to retry it");
    Json pj = Json::object();
    pj["campaign"] = Json(std::string(campaign));
    pj["request"] = Json(std::string(request));
    pj["choice"] = Json(std::string(campaignChoiceName(choice)));
    pj["actor"] = Json(actor.label());
    pj["acknowledged"] = Json(acknowledgePossibleDuplicateCharge);
    auto ev = appendEvent(*song_, *ids_, now(), kCampaignResolvedEvent, std::move(pj));
    if (!ev.ok()) return ev.error();
    return okStatus();
}

}  // namespace mg::orch
