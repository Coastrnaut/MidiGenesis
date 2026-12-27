// Two-order pairwise LLM judge (MG-631). See the header and
// specs/631-mg-631-two-order-llm-judge/contracts/pairwise-judge.md.
#include "midigenesis/orchestration/pairwise_judge.h"

#include <algorithm>
#include <chrono>
#include <map>
#include <set>
#include <utility>

#include "midigenesis/core/hash.h"
#include "midigenesis/core/project.h"

namespace mg::orch {

namespace {

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

Error mapTxError(const Error& e) {
    if (e.code == "ws.store.read_only") return fail("ws.service.read_only", e.message);
    return e;
}

// Clips at a UTF-8 boundary.
std::string clip(std::string_view s, std::size_t max) {
    if (s.size() <= max) return std::string(s);
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0) == 0x80) --n;
    return std::string(s.substr(0, n));
}

std::string trimmed(std::string_view s) {
    std::size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n')) --b;
    return std::string(s.substr(a, b - a));
}

std::uint64_t fnv1a(std::string_view s, std::uint64_t h = kMgFnvBasis) { return fnv1a64Update(h, s); }  // MG-1026

bool validPairId(std::string_view s) {
    if (s.empty() || s.size() > 64) return false;
    for (char c : s)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '.' || c == '-')) return false;
    return true;
}

bool boundedString(const Json& j, std::size_t minBytes, std::size_t maxBytes) {
    return j.isString() && j.asString().size() >= minBytes && j.asString().size() <= maxBytes;
}

// Label alphabet: letters C..Z (24) x digits 1..9 (9) = 216 tags.
std::string labelAt(std::uint64_t i) {
    i %= 216;
    std::string s;
    s += static_cast<char>('C' + static_cast<int>(i / 9));
    s += static_cast<char>('1' + static_cast<int>(i % 9));
    return s;
}

JudgeLabels labelsFor(std::string_view pairId, std::uint64_t seed, int round) {
    std::uint64_t h = fnv1a(pairId, fnv1a("mg631-labels", kMgFnvBasis ^ seed));
    h = fnv1a(std::to_string(round), h);
    const std::uint64_t i = h % 216;
    const std::uint64_t j = (i + 1 + (h >> 20) % 215) % 216;  // never equal to i
    return JudgeLabels{labelAt(i), labelAt(j)};
}

}  // namespace

// ---------------- set ----------------

Result<JudgeSet> judgeSetFromJson(const Json& j) {
    if (!j.isObject()) return fail("orch.judge.set.schema", "the judge set must be a JSON object");
    if (j["schema"].asString() != kJudgeSetSchema) return fail("orch.judge.set.schema", std::string("schema must be ") + kJudgeSetSchema);
    JudgeSet s;
    if (!boundedString(j["name"], 1, 64)) return fail("orch.judge.set.field", "name must be 1..64 bytes");
    s.name = j["name"].asString();
    if (!j["synthetic"].isBool()) return fail("orch.judge.set.field", "synthetic must be present (true for fixture sets)");
    s.synthetic = j["synthetic"].asBool();
    if (!j["pairs"].isArray()) return fail("orch.judge.set.field", "pairs must be an array");
    const auto& arr = j["pairs"].asArray();
    if (arr.empty()) return fail("orch.judge.set.empty", "the set has no pairs");
    if (arr.size() > kMaxJudgePairs) return fail("orch.judge.set.too_many", "at most " + std::to_string(kMaxJudgePairs) + " pairs");
    std::set<std::string> ids;
    for (std::size_t i = 0; i < arr.size(); ++i) {
        const Json& p = arr[i];
        const std::string where = "pairs[" + std::to_string(i) + "]";
        if (!p.isObject() || !p["id"].isString() || !validPairId(p["id"].asString()))
            return fail("orch.judge.set.field", where + ".id must match [A-Za-z0-9_.-]{1,64}");
        if (!boundedString(p["brief"], 1, kMaxJudgeBriefBytes)) return fail("orch.judge.set.field", where + ".brief must be 1..300 bytes");
        JudgePair pair;
        pair.id = p["id"].asString();
        pair.brief = p["brief"].asString();
        for (const char* side : {"a", "b"}) {
            const Json& c = p[side];
            if (!c.isObject() || !boundedString(c["id"], 1, 64) || !boundedString(c["facts"], 1, kMaxJudgeFactsBytes))
                return fail("orch.judge.set.field", where + "." + side + " needs id (1..64 bytes) and facts (1..8192 bytes)");
            JudgeCandidate& cand = std::string_view(side) == "a" ? pair.a : pair.b;
            cand.id = c["id"].asString();
            cand.facts = c["facts"].asString();
        }
        if (pair.a.id == pair.b.id) return fail("orch.judge.set.same_candidate", where + " compares a candidate with itself");
        if (!ids.insert(pair.id).second) return fail("orch.judge.set.duplicate_pair", "duplicate pair id '" + pair.id + "'");
        s.pairs.push_back(std::move(pair));
    }
    return s;
}

Result<JudgeSet> parseJudgeSet(std::string_view text) {
    auto j = Json::parse(text);
    if (!j.ok()) return fail("orch.judge.set.parse", j.error().message);
    return judgeSetFromJson(j.value());
}

// ---------------- names ----------------

std::string_view judgeOrderName(JudgeOrder o) { return o == JudgeOrder::AFirst ? "a_first" : "b_first"; }
std::optional<JudgeOrder> judgeOrderFromName(std::string_view s) {
    if (s == "a_first") return JudgeOrder::AFirst;
    if (s == "b_first") return JudgeOrder::BFirst;
    return std::nullopt;
}
std::string_view judgePickName(JudgePick p) {
    switch (p) {
        case JudgePick::A: return "a";
        case JudgePick::B: return "b";
        case JudgePick::Tie: return "tie";
        case JudgePick::Invalid: return "invalid";
    }
    return "invalid";
}
std::optional<JudgePick> pickFromName(std::string_view s) {
    if (s == "a") return JudgePick::A;
    if (s == "b") return JudgePick::B;
    if (s == "tie") return JudgePick::Tie;
    if (s == "invalid") return JudgePick::Invalid;
    return std::nullopt;
}
std::string_view disagreementPolicyName(DisagreementPolicy p) { return p == DisagreementPolicy::Escalate ? "escalate" : "tie"; }
std::string_view pairOutcomeName(PairOutcome o) {
    switch (o) {
        case PairOutcome::WinnerA: return "winner_a";
        case PairOutcome::WinnerB: return "winner_b";
        case PairOutcome::Tie: return "tie";
        case PairOutcome::Escalate: return "escalate";
        case PairOutcome::ProviderFailed: return "provider_failed";
        case PairOutcome::Uncertain: return "uncertain";
        case PairOutcome::Abandoned: return "abandoned";
    }
    return "uncertain";
}
std::optional<PairOutcome> pairOutcomeFromName(std::string_view s) {
    for (auto o : {PairOutcome::WinnerA, PairOutcome::WinnerB, PairOutcome::Tie, PairOutcome::Escalate, PairOutcome::ProviderFailed, PairOutcome::Uncertain,
                   PairOutcome::Abandoned})
        if (pairOutcomeName(o) == s) return o;
    return std::nullopt;
}

// ---------------- labels and request ----------------

JudgeLabels judgeLabels(std::string_view pairId, JudgeOrder order, std::uint64_t seed) {
    const JudgeLabels a = labelsFor(pairId, seed, 0);
    if (order == JudgeOrder::AFirst) return a;
    for (int round = 1;; ++round) {
        JudgeLabels b = labelsFor(pairId, seed, round);
        if (b.first != a.first && b.first != a.second && b.second != a.first && b.second != a.second) return b;
    }
}

ai::StructuredRequest judgeRequest(const JudgePair& pair, JudgeOrder order, const JudgeLabels& labels, std::string model, int maxTokens) {
    ai::StructuredRequest r;
    r.model = std::move(model);
    r.maxTokens = maxTokens;
    r.system = std::string(
                   "You compare two versions of the same original song from measured facts. You have not heard them and must not claim to. "
                   "First list evidence for each version, then give a verdict. Answer with one JSON object matching the contract and nothing "
                   "else. Version labels are arbitrary; their order means nothing.\n"
                   "Judge, in this order: the hook (repetition in every chorus, distinctiveness, chorus peak), melody-chord fit, melodic shape "
                   "bands, section contrast, register clarity. Metric values inside their bands are equally good; do not prefer a version for "
                   "being further inside a band.\n"
                   "Contract ") +
               kJudgeVerdictSchema +
               ": {\"schema\": \"" + kJudgeVerdictSchema +
               "\", \"evidence\": {\"<label1>\": [1..5 strings of at most 120 characters], \"<label2>\": [same]}, \"verdict\": \"<label1>\" | "
               "\"<label2>\" | \"tie\", \"confidence\": \"low\" | \"medium\" | \"high\", \"decisive_fact\": string of at most 120 characters}. "
               "Evidence may cite only facts given in the input.";
    const JudgeCandidate& first = order == JudgeOrder::AFirst ? pair.a : pair.b;
    const JudgeCandidate& second = order == JudgeOrder::AFirst ? pair.b : pair.a;
    std::string user = "Brief: " + pair.brief + "\n";
    user += "Version " + labels.first + ":\n" + first.facts + "\n";
    user += "Version " + labels.second + ":\n" + second.facts + "\n";
    user += "Reply with the verdict JSON only.";
    r.turns.push_back(ai::ChatTurn{"user", user, {}, {}});
    return r;
}

// ---------------- reply check ----------------

OrderVerdict checkJudgeReply(std::string_view reply, JudgeOrder order, const JudgeLabels& labels) {
    OrderVerdict v;
    v.order = order;
    v.labels = labels;
    v.replyHash = sha256Hex(std::string(reply));
    auto invalid = [&](std::string code) {
        v.pick = JudgePick::Invalid;
        v.pickedFirstShown = false;
        v.confidence.clear();
        v.decisiveFact.clear();
        v.invalidCode = std::move(code);
        return v;
    };
    if (reply.size() > kMaxJudgeReplyBytes) return invalid("orch.judge.reply.too_large");
    std::string body = trimmed(reply);
    if (body.empty()) return invalid("orch.judge.reply.empty");
    // One optional fenced block: ```json ... ``` or ``` ... ```
    if (body.rfind("```", 0) == 0) {
        const auto nl = body.find('\n');
        const auto close = body.rfind("```");
        if (nl == std::string::npos || close == std::string::npos || close <= nl) return invalid("orch.judge.reply.not_json");
        const std::string tag = trimmed(std::string_view(body).substr(3, nl - 3));
        if (!tag.empty() && tag != "json") return invalid("orch.judge.reply.not_json");
        body = trimmed(std::string_view(body).substr(nl + 1, close - nl - 1));
    }
    Json::Limits limits;
    limits.maxBytes = kMaxJudgeReplyBytes;
    limits.maxDepth = 16;
    limits.maxElements = 4096;
    auto j = Json::parse(body, limits);
    if (!j.ok()) return invalid("orch.judge.reply.not_json");
    const Json& o = j.value();
    if (!o.isObject() || o["schema"].asString() != kJudgeVerdictSchema) return invalid("orch.judge.reply.schema");
    const std::string verdict = o["verdict"].isString() ? o["verdict"].asString() : std::string();
    if (verdict != labels.first && verdict != labels.second && verdict != "tie") return invalid("orch.judge.reply.verdict");
    const std::string conf = o["confidence"].isString() ? o["confidence"].asString() : std::string();
    if (conf != "low" && conf != "medium" && conf != "high") return invalid("orch.judge.reply.confidence");
    const Json& ev = o["evidence"];
    if (!ev.isObject() || ev.size() != 2) return invalid("orch.judge.reply.evidence");
    for (const std::string& l : {labels.first, labels.second}) {
        const Json& items = ev[l];
        if (!items.isArray() || items.size() < 1 || items.size() > kMaxJudgeEvidenceItems) return invalid("orch.judge.reply.evidence");
        for (const auto& it : items.asArray())
            if (!boundedString(it, 1, kMaxJudgeStringBytes)) return invalid("orch.judge.reply.evidence");
    }
    if (!boundedString(o["decisive_fact"], 0, kMaxJudgeStringBytes)) return invalid("orch.judge.reply.decisive_fact");
    v.confidence = conf;
    v.decisiveFact = o["decisive_fact"].asString();
    if (verdict == "tie") {
        v.pick = JudgePick::Tie;
        return v;
    }
    const bool first = verdict == labels.first;
    v.pickedFirstShown = first;
    const bool isA = (order == JudgeOrder::AFirst) == first;
    v.pick = isA ? JudgePick::A : JudgePick::B;
    return v;
}

// ---------------- decision ----------------

namespace {

Json verdictToJson(const OrderVerdict& v) {
    Json j = Json::object();
    j["order"] = Json(judgeOrderName(v.order));
    Json l = Json::array();
    l.push(Json(v.labels.first));
    l.push(Json(v.labels.second));
    j["labels"] = l;
    j["pick"] = Json(judgePickName(v.pick));
    j["picked_first_shown"] = Json(v.pickedFirstShown);
    j["confidence"] = Json(v.confidence);
    j["decisive_fact"] = Json(v.decisiveFact);
    j["invalid_code"] = Json(v.invalidCode);
    j["reply_hash"] = Json(v.replyHash);
    return j;
}

std::optional<OrderVerdict> verdictFromJson(const Json& j) {
    if (!j.isObject()) return std::nullopt;
    auto order = judgeOrderFromName(j["order"].asString());
    auto pick = pickFromName(j["pick"].asString());
    if (!order || !pick || !j["labels"].isArray() || j["labels"].size() != 2) return std::nullopt;
    OrderVerdict v;
    v.order = *order;
    v.labels = JudgeLabels{j["labels"].asArray()[0].asString(), j["labels"].asArray()[1].asString()};
    v.pick = *pick;
    v.pickedFirstShown = j["picked_first_shown"].asBool();
    v.confidence = j["confidence"].asString();
    v.decisiveFact = j["decisive_fact"].asString();
    v.invalidCode = j["invalid_code"].asString();
    v.replyHash = j["reply_hash"].asString();
    return v;
}

PairOutcome disagreementOutcome(const JudgePolicy& p) { return p.onDisagreement == DisagreementPolicy::Escalate ? PairOutcome::Escalate : PairOutcome::Tie; }

Json labelToJson(const PlanProviderLabel& w) {
    Json j = Json::object();
    j["provider"] = Json(w.provider);
    j["providerKind"] = Json(w.providerKind);
    j["model"] = Json(w.model);
    j["mock"] = Json(w.mock);
    return j;
}

PlanProviderLabel labelFromJson(const Json& j) {
    return PlanProviderLabel{j["provider"].asString(), j["providerKind"].asString(), j["model"].asString(), j["mock"].asBool()};
}

std::optional<PairDecision> decisionFromJson(const Json& j) {
    if (!j.isObject()) return std::nullopt;
    auto outcome = pairOutcomeFromName(j["outcome"].asString());
    if (!outcome) return std::nullopt;
    PairDecision d;
    d.pair = j["pair"].asString();
    d.attempt = j["attempt"].asString();
    d.outcome = *outcome;
    d.consistent = j["consistent"].asBool();
    d.flipped = j["flipped"].asBool();
    d.invalid = j["invalid"].asBool();
    if (j["verdicts"].isArray())
        for (const auto& v : j["verdicts"].asArray())
            if (auto ov = verdictFromJson(v)) d.verdicts.push_back(*ov);
    d.escalateTo = j["escalate_to"].asString();
    d.who = labelFromJson(j["who"]);
    d.failureKind = j["failure"]["kind"].asString();
    d.failureCode = j["failure"]["code"].asString();
    d.inputTokens = j["usage"]["input_tokens"].asInt();
    d.outputTokens = j["usage"]["output_tokens"].asInt();
    d.usageReported = j["usage"]["reported"].asBool();
    return d;
}

}  // namespace

Json PairDecision::toJson() const {
    Json j = Json::object();
    j["pair"] = Json(pair);
    j["attempt"] = Json(attempt);
    j["outcome"] = Json(pairOutcomeName(outcome));
    j["consistent"] = Json(consistent);
    j["flipped"] = Json(flipped);
    j["invalid"] = Json(invalid);
    Json vs = Json::array();
    for (const auto& v : verdicts) vs.push(verdictToJson(v));
    j["verdicts"] = vs;
    j["escalate_to"] = Json(escalateTo);
    j["who"] = labelToJson(who);
    Json f = Json::object();
    f["kind"] = Json(failureKind);
    f["code"] = Json(failureCode);
    j["failure"] = f;
    Json u = Json::object();
    u["input_tokens"] = Json(inputTokens);
    u["output_tokens"] = Json(outputTokens);
    u["reported"] = Json(usageReported);
    j["usage"] = u;
    return j;
}

PairDecision decidePair(std::string pairId, OrderVerdict first, OrderVerdict second, const JudgePolicy& policy) {
    PairDecision d;
    d.pair = std::move(pairId);
    if (first.order == JudgeOrder::BFirst && second.order == JudgeOrder::AFirst) std::swap(first, second);
    const bool anyInvalid = first.pick == JudgePick::Invalid || second.pick == JudgePick::Invalid;
    d.invalid = anyInvalid;
    if (anyInvalid) {
        d.outcome = disagreementOutcome(policy);
    } else if (first.pick == second.pick) {
        d.consistent = true;
        d.outcome = first.pick == JudgePick::A ? PairOutcome::WinnerA : first.pick == JudgePick::B ? PairOutcome::WinnerB : PairOutcome::Tie;
    } else {
        d.flipped = true;
        d.outcome = disagreementOutcome(policy);
    }
    if (d.outcome == PairOutcome::Escalate) d.escalateTo = policy.escalateTo;
    d.verdicts.push_back(std::move(first));
    d.verdicts.push_back(std::move(second));
    return d;
}

namespace {
std::string pickWords(JudgePick p) {
    switch (p) {
        case JudgePick::A: return "A";
        case JudgePick::B: return "B";
        case JudgePick::Tie: return "tie";
        case JudgePick::Invalid: break;
    }
    return "an invalid reply";
}
std::string orderWords(JudgeOrder o) { return o == JudgeOrder::AFirst ? "A shown first" : "B shown first"; }
std::string ordersWords(const PairDecision& d) {
    std::string t;
    for (const OrderVerdict& v : d.verdicts) {
        if (!t.empty()) t += "; ";
        t += orderWords(v.order) + ": " + (v.pick == JudgePick::Tie ? std::string("answered tie") : "picked " + pickWords(v.pick));
    }
    return t;
}
}  // namespace

std::string judgeDecisionText(const PairDecision* d, std::string_view loadedPair) {
    if (d == nullptr) return "Judge: no reading loaded for this pair.";
    if (!loadedPair.empty() && d->pair != loadedPair)
        return "Judge: the loaded reading is for pair " + d->pair + ", not this one; no verdict shown.";
    if (d->invalid) {
        std::string which;
        for (const OrderVerdict& v : d->verdicts)
            if (v.pick == JudgePick::Invalid) {
                if (!which.empty()) which += " and ";
                which += orderWords(v.order) + (v.invalidCode.empty() ? std::string() : " (" + v.invalidCode + ")");
            }
        return "Judge: no verdict. The reply for " + (which.empty() ? std::string("one order") : which) + " was invalid.";
    }
    switch (d->outcome) {
        case PairOutcome::ProviderFailed:
        case PairOutcome::Uncertain:
        case PairOutcome::Abandoned: return "Judge: no verdict (" + std::string(pairOutcomeName(d->outcome)) + ").";
        default: break;
    }
    const std::string orders = d->verdicts.empty() ? std::string() : " (" + ordersWords(*d) + ")";
    if (d->flipped) {
        const std::string head = d->outcome == PairOutcome::Escalate ? "Judge: tie (sent for a further reading)." : "Judge: tie.";
        return head + " The two orders disagree" + orders + ".";
    }
    switch (d->outcome) {
        case PairOutcome::WinnerA: return "Judge: A (the original). Both orders agree" + orders + ".";
        case PairOutcome::WinnerB: return "Judge: B (the candidate). Both orders agree" + orders + ".";
        default: return "Judge: tie. Both orders agree" + orders + ".";
    }
}

// ---------------- statistics ----------------

Json FlipStats::toJson() const {
    Json j = Json::object();
    j["provider"] = Json(provider);
    j["mock"] = Json(mock);
    j["nondeterministic"] = Json(!mock);
    j["pairs"] = Json(pairs);
    j["valid"] = Json(valid);
    j["consistent"] = Json(consistent);
    j["flips"] = Json(flips);
    j["ties"] = Json(ties);
    j["escalations"] = Json(escalations);
    j["winners"] = Json(winners);
    j["invalid"] = Json(invalid);
    j["provider_failed"] = Json(providerFailed);
    j["uncertain"] = Json(uncertain);
    j["decisive_verdicts"] = Json(decisiveVerdicts);
    j["first_position_wins"] = Json(firstPositionWins);
    j["flip_rate"] = flipRate ? Json(*flipRate) : Json(nullptr);
    j["first_position_rate"] = firstPositionRate ? Json(*firstPositionRate) : Json(nullptr);
    j["usable"] = Json(usable);
    return j;
}

std::vector<FlipStats> flipStatsByProvider(const std::vector<PairDecision>& decisions, double threshold) {
    std::vector<FlipStats> out;
    std::map<std::string, std::size_t> index;
    for (const auto& d : decisions) {
        if (d.outcome == PairOutcome::Abandoned) continue;  // the person withdrew it: no judgement
        auto it = index.find(d.who.provider);
        if (it == index.end()) {
            index.emplace(d.who.provider, out.size());
            out.push_back(FlipStats{});
            out.back().provider = d.who.provider;
            out.back().mock = d.who.mock;
            it = index.find(d.who.provider);
        }
        FlipStats& s = out[it->second];
        s.mock = s.mock && d.who.mock;  // one non-mock decision makes the row non-mock (never upgrades a mock to real)
        s.pairs += 1;
        switch (d.outcome) {
            case PairOutcome::ProviderFailed: s.providerFailed += 1; break;
            case PairOutcome::Uncertain: s.uncertain += 1; break;
            case PairOutcome::Tie: s.ties += 1; break;
            case PairOutcome::Escalate: s.escalations += 1; break;
            case PairOutcome::WinnerA:
            case PairOutcome::WinnerB: s.winners += 1; break;
            case PairOutcome::Abandoned: break;
        }
        if (d.outcome == PairOutcome::ProviderFailed || d.outcome == PairOutcome::Uncertain) continue;
        if (d.invalid) s.invalid += 1;
        else {
            s.valid += 1;
            if (d.consistent) s.consistent += 1;
            if (d.flipped) s.flips += 1;
        }
        for (const auto& v : d.verdicts)
            if (v.pick == JudgePick::A || v.pick == JudgePick::B) {
                s.decisiveVerdicts += 1;
                if (v.pickedFirstShown) s.firstPositionWins += 1;
            }
    }
    for (auto& s : out) {
        if (s.valid > 0) s.flipRate = static_cast<double>(s.flips) / s.valid;
        if (s.decisiveVerdicts > 0) s.firstPositionRate = static_cast<double>(s.firstPositionWins) / s.decisiveVerdicts;
        s.usable = s.flipRate && *s.flipRate <= threshold;
    }
    return out;
}

Json flipReportJson(const JudgeSet& set, const std::vector<FlipStats>& stats, const std::vector<PairDecision>& decisions, double threshold,
                    const JudgePolicy& policy) {
    Json j = Json::object();
    j["schema"] = Json(kJudgeFlipSchema);
    j["set"] = Json(set.name);
    j["synthetic_set"] = Json(set.synthetic);
    j["pairs_in_set"] = Json(static_cast<std::int64_t>(set.pairs.size()));
    j["policy"] = Json(disagreementPolicyName(policy.onDisagreement));
    j["escalate_to"] = Json(policy.escalateTo);
    j["threshold"] = Json(threshold);
    j["note"] = Json(
        "Every pair is judged in both orders with fresh labels; disagreement becomes a tie or an escalation. Rows with mock=true are "
        "deterministic test judges or synthetic recordings, not model results; rows with mock=false are nondeterministic provider output. "
        "flip_rate is null when no pair had two valid replies.");
    Json ps = Json::array();
    for (const auto& s : stats) ps.push(s.toJson());
    j["providers"] = ps;
    Json ds = Json::array();
    for (const auto& d : decisions) ds.push(d.toJson());
    j["decisions"] = ds;
    return j;
}

// ---------------- recorded verdicts ----------------

Result<std::vector<RecordedVerdict>> parseRecordedVerdicts(std::string_view jsonl) {
    std::vector<RecordedVerdict> out;
    std::size_t lineNo = 0;
    std::size_t pos = 0;
    while (pos <= jsonl.size()) {
        const std::size_t nl = jsonl.find('\n', pos);
        const std::string_view line = jsonl.substr(pos, nl == std::string_view::npos ? std::string_view::npos : nl - pos);
        pos = nl == std::string_view::npos ? jsonl.size() + 1 : nl + 1;
        ++lineNo;
        const std::string t = trimmed(line);
        if (t.empty()) continue;
        const std::string where = "line " + std::to_string(lineNo);
        if (t.size() > kMaxJudgeReplyBytes * 2) return fail("orch.judge.verdicts.too_large", where + " is too large");
        auto j = Json::parse(t);
        if (!j.ok()) return fail("orch.judge.verdicts.parse", where + ": " + j.error().message);
        const Json& o = j.value();
        if (!o.isObject() || o["schema"].asString() != kJudgeVerdictsFileSchema)
            return fail("orch.judge.verdicts.schema", where + ": schema must be " + kJudgeVerdictsFileSchema);
        RecordedVerdict r;
        if (!boundedString(o["provider"], 1, 64)) return fail("orch.judge.verdicts.field", where + ": provider must be 1..64 bytes");
        if (!o["mock"].isBool()) return fail("orch.judge.verdicts.field", where + ": mock must be present (true for mocks and synthetic recordings)");
        if (!o["pair"].isString() || !validPairId(o["pair"].asString())) return fail("orch.judge.verdicts.field", where + ": bad pair id");
        auto order = judgeOrderFromName(o["order"].asString());
        if (!order) return fail("orch.judge.verdicts.field", where + ": order must be a_first or b_first");
        const Json& l = o["labels"];
        if (!l.isArray() || l.size() != 2 || !boundedString(l.asArray()[0], 1, 16) || !boundedString(l.asArray()[1], 1, 16) ||
            l.asArray()[0].asString() == l.asArray()[1].asString() || l.asArray()[0].asString() == "tie" || l.asArray()[1].asString() == "tie")
            return fail("orch.judge.verdicts.field", where + ": labels must be two distinct labels");
        if (!o["reply"].isString()) return fail("orch.judge.verdicts.field", where + ": reply must be a string");
        if (o["reply"].asString().size() > kMaxJudgeReplyBytes) return fail("orch.judge.verdicts.too_large", where + ": reply over 16 KiB");
        r.provider = o["provider"].asString();
        r.mock = o["mock"].asBool();
        r.pair = o["pair"].asString();
        r.order = *order;
        r.labels = JudgeLabels{l.asArray()[0].asString(), l.asArray()[1].asString()};
        r.reply = o["reply"].asString();
        out.push_back(std::move(r));
    }
    return out;
}

Result<std::vector<PairDecision>> decisionsFromRecorded(const JudgeSet& set, const std::vector<RecordedVerdict>& records, const JudgePolicy& policy) {
    std::set<std::string> known;
    for (const auto& p : set.pairs) known.insert(p.id);
    struct Slot {
        PlanProviderLabel who;
        std::optional<OrderVerdict> a, b;
    };
    std::vector<std::pair<std::string, std::string>> order;  // (provider, pair) in first-appearance order
    std::map<std::pair<std::string, std::string>, Slot> slots;
    for (const auto& r : records) {
        if (!known.count(r.pair)) return fail("orch.judge.verdicts.unknown_pair", "pair '" + r.pair + "' is not in set '" + set.name + "'");
        const auto key = std::make_pair(r.provider, r.pair);
        auto it = slots.find(key);
        if (it == slots.end()) {
            order.push_back(key);
            it = slots.emplace(key, Slot{PlanProviderLabel{r.provider, "recorded", "", r.mock}, std::nullopt, std::nullopt}).first;
        }
        it->second.who.mock = it->second.who.mock && r.mock;
        auto& dst = r.order == JudgeOrder::AFirst ? it->second.a : it->second.b;
        if (dst) return fail("orch.judge.verdicts.duplicate", "two recorded replies for provider '" + r.provider + "', pair '" + r.pair + "', order " +
                                                                  std::string(judgeOrderName(r.order)));
        dst = checkJudgeReply(r.reply, r.order, r.labels);
    }
    std::vector<PairDecision> out;
    for (const auto& key : order) {
        const Slot& s = slots.at(key);
        PairDecision d;
        if (s.a && s.b) d = decidePair(key.second, *s.a, *s.b, policy);
        else {
            d.pair = key.second;
            d.outcome = PairOutcome::Uncertain;
            if (s.a) d.verdicts.push_back(*s.a);
            if (s.b) d.verdicts.push_back(*s.b);
        }
        d.who = s.who;
        out.push_back(std::move(d));
    }
    return out;
}

// ---------------- mock judges ----------------

std::string_view mockJudgeKindName(MockJudgeKind k) {
    switch (k) {
        case MockJudgeKind::Consistent: return "consistent";
        case MockJudgeKind::FirstPosition: return "first_position";
        case MockJudgeKind::SecondPosition: return "second_position";
        case MockJudgeKind::Mixed: return "mixed";
        case MockJudgeKind::Malformed: return "malformed";
    }
    return "consistent";
}
std::optional<MockJudgeKind> mockJudgeKindFromName(std::string_view s) {
    for (auto k : allMockJudgeKinds())
        if (mockJudgeKindName(k) == s) return k;
    return std::nullopt;
}
const std::vector<MockJudgeKind>& allMockJudgeKinds() {
    static const std::vector<MockJudgeKind> kinds{MockJudgeKind::Consistent, MockJudgeKind::FirstPosition, MockJudgeKind::SecondPosition,
                                                  MockJudgeKind::Mixed, MockJudgeKind::Malformed};
    return kinds;
}

namespace {

// Reads "Version <L>:\n<facts>\n" blocks from the judge request's user turn.
struct ShownVersion {
    std::string label, facts;
};
std::vector<ShownVersion> shownVersions(const std::string& user) {
    std::vector<ShownVersion> out;
    std::size_t pos = 0;
    while (true) {
        const std::size_t at = user.find("Version ", pos);
        if (at == std::string::npos) break;
        const std::size_t colon = user.find(":\n", at);
        if (colon == std::string::npos) break;
        ShownVersion v;
        v.label = user.substr(at + 8, colon - at - 8);
        const std::size_t start = colon + 2;
        std::size_t end = user.find("\nVersion ", start);
        const std::size_t tail = user.find("\nReply with the verdict JSON only.", start);
        if (end == std::string::npos || (tail != std::string::npos && tail < end)) end = tail;
        v.facts = user.substr(start, end == std::string::npos ? std::string::npos : end - start);
        out.push_back(std::move(v));
        pos = end == std::string::npos ? user.size() : end + 1;
    }
    return out;
}

class MockJudge final : public ai::ModelProvider {
public:
    explicit MockJudge(MockJudgeKind k) : kind_(k) {}
    std::string name() const override { return "mock-judge-" + std::string(mockJudgeKindName(kind_)); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        ai::ProviderCapabilities c;
        c.kind = ai::ProviderKind::Mock;
        c.systemPrompt = true;
        c.structuredOutput = true;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++calls_;
        ai::StructuredResponse r;
        r.providerName = name();
        r.providerKind = ai::ProviderKind::Mock;
        r.isMock = true;
        r.model = req.model.empty() ? "mock-judge" : req.model;
        if (auto f = ai::validateRequest(req, capabilities())) {
            r.failure = *f;
            return r;
        }
        const auto shown = req.turns.empty() ? std::vector<ShownVersion>{} : shownVersions(req.turns.front().text);
        r.ok = true;
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        if (kind_ == MockJudgeKind::Malformed || shown.size() != 2) {
            r.text = "Version one is clearly better overall.";  // not the verdict JSON (mock)
            return r;
        }
        const long pairIndex = (calls_ - 1) / 2;
        bool firstWins = false;
        switch (kind_) {
            case MockJudgeKind::FirstPosition: firstWins = true; break;
            case MockJudgeKind::SecondPosition: firstWins = false; break;
            case MockJudgeKind::Mixed:
                if (pairIndex % 2 == 0) {
                    firstWins = true;
                    break;
                }
                [[fallthrough]];
            case MockJudgeKind::Consistent:
            case MockJudgeKind::Malformed: firstWins = fnv1a(shown[0].facts) > fnv1a(shown[1].facts); break;
        }
        Json ev = Json::object();
        Json e1 = Json::array();
        e1.push(Json("mock evidence: facts of the first version"));
        Json e2 = Json::array();
        e2.push(Json("mock evidence: facts of the second version"));
        ev[shown[0].label] = e1;
        ev[shown[1].label] = e2;
        Json j = Json::object();
        j["schema"] = Json(kJudgeVerdictSchema);
        j["evidence"] = ev;
        j["verdict"] = Json(firstWins ? shown[0].label : shown[1].label);
        j["confidence"] = Json("low");
        j["decisive_fact"] = Json("mock judge (deterministic), not a model");
        r.text = j.dump();
        return r;
    }

private:
    MockJudgeKind kind_;
    long calls_ = 0;
};

}  // namespace

std::unique_ptr<ai::ModelProvider> makeMockJudge(MockJudgeKind kind) { return std::make_unique<MockJudge>(kind); }

// ---------------- durable judge ----------------

PairwiseJudge::PairwiseJudge(ws::WorkspaceService& song, ws::IdGenerator& ids, Clock clock) : song_(&song), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime PairwiseJudge::now() const {
    if (clock_) return clock_();
    return ws::UtcTime{std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()};
}

Result<JudgeAsk> PairwiseJudge::begin(const JudgePair& pair, JudgeOrder order, const PlanProviderLabel& who, const JudgePolicy& policy, std::string attempt) {
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only; nothing was sent");
    const auto content = ai::SongContent::askedIn(song_->privateMarksSource());  // MG-4338
    if (auto no = ai::privateRefusal(content)) return *no;
    JudgeAsk ask;
    ask.pair = pair.id;
    ask.order = order;
    ask.labels = judgeLabels(pair.id, order, policy.labelSeed);
    ask.request = judgeRequest(pair, order, ask.labels, policy.model.empty() ? who.model : policy.model, policy.maxTokens);
    ask.request.content = content;
    ask.digest = llmPlanRequestDigest(ask.request);
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    ask.attempt = attempt.empty() ? eid.value().str() : std::move(attempt);
    Json p = Json::object();
    p["schema"] = Json(kJudgeEventSchema);
    p["attempt"] = Json(ask.attempt);
    p["pair"] = Json(pair.id);
    p["order"] = Json(judgeOrderName(order));
    Json l = Json::array();
    l.push(Json(ask.labels.first));
    l.push(Json(ask.labels.second));
    p["labels"] = l;
    p["requestDigest"] = Json(ask.digest);
    p["who"] = labelToJson(PlanProviderLabel{clip(who.provider, 64), clip(who.providerKind, 64), clip(who.model, 64), who.mock});
    auto tx = song_->store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kJudgeRequestEvent, song_->info().id.str(), p.dump(), now()}); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return mapTxError(s.error());
    return ask;
}

Result<PairDecision> PairwiseJudge::storeResult(PairDecision d) {
    if (song_->readOnly()) return fail("ws.service.read_only", "the workspace is open read-only");
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    Json p = Json::object();
    p["schema"] = Json(kJudgeEventSchema);
    p["attempt"] = Json(d.attempt);
    p["decision"] = d.toJson();
    auto tx = song_->store().write();
    if (!tx.ok()) return mapTxError(tx.error());
    auto& w = *tx.value();
    if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kJudgeResultEvent, song_->info().id.str(), p.dump(), now()}); !s.ok()) return s.error();
    if (auto s = w.commit(); !s.ok()) return mapTxError(s.error());
    return d;
}

Result<std::set<std::string>> PairwiseJudge::uncertainPairs() {
    auto h = history();
    if (!h.ok()) return h.error();
    std::set<std::string> out;
    for (const auto& a : h.value())
        if (!a.decision) out.insert(a.pair);
    return out;
}

Result<PairDecision> PairwiseJudge::run(ai::ModelProvider& provider, const JudgePair& pair, const JudgePolicy& policy) {
    auto unc = uncertainPairs();
    if (!unc.ok()) return unc.error();
    return runChecked(provider, pair, policy, unc.value());
}

Result<PairDecision> PairwiseJudge::runChecked(ai::ModelProvider& provider, const JudgePair& pair, const JudgePolicy& policy,
                                               const std::set<std::string>& uncertain) {
    if (uncertain.count(pair.id))
        return fail("orch.judge.uncertain", "pair '" + pair.id + "' has a request without a recorded result; it is never resent automatically - abandon it first");
    const PlanProviderLabel who = labelOf(provider, policy.model);
    PairDecision d;
    d.pair = pair.id;
    d.who = who;
    d.usageReported = true;
    std::optional<OrderVerdict> verdicts[2];
    std::string attempt;
    for (int i = 0; i < 2; ++i) {
        const JudgeOrder order = i == 0 ? JudgeOrder::AFirst : JudgeOrder::BFirst;
        auto ask = begin(pair, order, who, policy, attempt);
        if (!ask.ok()) return ask.error();  // not recorded, so not sent; after the first order the attempt stays uncertain
        attempt = ask.value().attempt;
        d.attempt = attempt;
        const ai::StructuredResponse reply = provider.send(ask.value().request);
        if (reply.usage.reported) {
            d.inputTokens += reply.usage.inputTokens;
            d.outputTokens += reply.usage.outputTokens;
        } else {
            d.usageReported = false;
        }
        if (!reply.ok) {
            d.outcome = PairOutcome::ProviderFailed;
            d.failureKind = ai::failureKindName(reply.failure.kind);
            d.failureCode = clip(reply.failure.code, 64);
            for (auto& v : verdicts)
                if (v) d.verdicts.push_back(*v);
            return storeResult(std::move(d));
        }
        verdicts[i] = checkJudgeReply(reply.text, order, ask.value().labels);
    }
    PairDecision decided = decidePair(pair.id, *verdicts[0], *verdicts[1], policy);
    decided.attempt = d.attempt;
    decided.who = d.who;
    decided.inputTokens = d.inputTokens;
    decided.outputTokens = d.outputTokens;
    decided.usageReported = d.usageReported;
    return storeResult(std::move(decided));
}

Result<std::vector<PairDecision>> PairwiseJudge::runSet(ai::ModelProvider& provider, const JudgeSet& set, const JudgePolicy& policy) {
    // One history read for the whole set: the set's own runs never leave an attempt uncertain (each either stores
    // its result or returns an error, which stops the set).
    auto unc = uncertainPairs();
    if (!unc.ok()) return unc.error();
    std::vector<PairDecision> out;
    for (const auto& p : set.pairs) {
        auto d = runChecked(provider, p, policy, unc.value());
        if (!d.ok()) return d.error();
        out.push_back(std::move(d).take());
    }
    return out;
}

Result<std::vector<JudgeAttemptView>> PairwiseJudge::history() {
    auto rd = song_->store().read();
    if (!rd.ok()) return rd.error();
    auto& r = *rd.value();
    auto evs = r.eventsFor(song_->info().id.str());
    if (!evs.ok()) return evs.error();
    std::vector<JudgeAttemptView> out;
    std::map<std::string, std::size_t> index;
    for (const auto& e : evs.value()) {
        if (e.kind != kJudgeRequestEvent && e.kind != kJudgeResultEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kJudgeEventSchema) continue;
        const Json& p = j.value();
        const std::string attempt = p["attempt"].asString();
        if (attempt.empty()) continue;
        auto it = index.find(attempt);
        if (it == index.end()) {
            index.emplace(attempt, out.size());
            out.push_back(JudgeAttemptView{});
            out.back().attempt = attempt;
            it = index.find(attempt);
        }
        JudgeAttemptView& v = out[it->second];
        v.at = e.createdAt;
        if (e.kind == kJudgeRequestEvent) {
            v.requests += 1;
            if (v.pair.empty()) v.pair = p["pair"].asString();
            if (v.who.provider.empty()) v.who = labelFromJson(p["who"]);
            v.requestDigests.push_back(p["requestDigest"].asString());
        } else {
            auto d = decisionFromJson(p["decision"]);
            if (d) {
                if (v.pair.empty()) v.pair = d->pair;
                v.decision = std::move(*d);
            }
        }
    }
    return out;
}

Status PairwiseJudge::abandon(std::string_view attempt) {
    auto h = history();
    if (!h.ok()) return h.error();
    for (const auto& a : h.value()) {
        if (a.attempt != attempt) continue;
        if (a.decision) return Status::fail("orch.judge.not_uncertain", "attempt " + a.attempt + " already has a recorded result");
        PairDecision d;
        d.pair = a.pair;
        d.attempt = a.attempt;
        d.outcome = PairOutcome::Abandoned;
        d.who = a.who;
        auto s = storeResult(std::move(d));
        if (!s.ok()) return s.error();
        return okStatus();
    }
    return Status::fail("orch.judge.unknown", "no judge attempt '" + std::string(attempt) + "'");
}

}  // namespace mg::orch
