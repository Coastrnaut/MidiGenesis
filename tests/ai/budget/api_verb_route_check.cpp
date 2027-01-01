// MG-3655: the Claude API route for the AI verbs, against a scripted mock provider only (no network, no real model).
// Cases: send (one call, one user turn, no tools, reservation and open record before the call, closed after); consent
// (missing, other model, other cap); budget over cap; unpriced; key ring refused; no cap; spend refusal stops the route;
// a 429 does not stop it; cancel; a failed close stays open and is reported; a planted open record is reported and never
// resent; a re-entrant send is refused busy; the reply is stored in its own file beside the record (MG-5231, replacing MG-3939); CLI and API
// records never pool; MG-4105: a retired route refuses every later send route.api.retired and a retire during a send cancels
// it (MG-4227: a complete answer is kept, and a stop by the network mode keeps its own words). Every refusal reaches the
// provider 0 times.
// MG-4337: a consent counts for one account and key; an account that changes between the check and the send gets nothing.
#include "mg_test_main.h"
#include "../../support/short_path.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <future>
#include <chrono>
#include <functional>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/core/project.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ai;
using namespace mg::ai::apiroute;

namespace {

int g_fail = 0;
#define EXPECT(cond)                                                                   \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                \
            ++g_fail;                                                                  \
        }                                                                              \
    } while (0)

const char* kKeyText = "sk-ant-test-NEVER-WRITTEN";  // the test's stand-in for a key: must never appear in a record

class ScriptProvider : public ModelProvider {
public:
    std::vector<StructuredResponse> script;
    std::vector<StructuredRequest> seen;
    std::function<void()> during;  // runs inside send (re-entrant and cancel cases)
    bool mock = true;  // false: stands in for a real connection, still in process
    std::string name() const override { return "mock-claude"; }
    bool isMock() const override { return mock; }
    ProviderCapabilities capabilities() const override {
        ProviderCapabilities c;
        c.kind = ProviderKind::Claude;
        return c;
    }
    StructuredResponse send(const StructuredRequest& req) override {
        seen.push_back(req);
        if (during) during();
        StructuredResponse r = script.empty() ? StructuredResponse{} : script.front();
        if (!script.empty()) script.erase(script.begin());
        return r;
    }
};

StructuredResponse okReply(const std::string& text) {
    StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.usage.reported = true;
    r.usage.inputTokens = 100;
    r.usage.outputTokens = 200;
    r.requestId = "req_mock_1";
    r.isMock = true;
    return r;
}
StructuredResponse failReply(FailureKind k, const std::string& code, int http) {
    StructuredResponse r;
    r.ok = false;
    r.failure = makeFailure(k, code, "mock failure", http);
    return r;
}

fs::path freshDir(const std::string& name) {
    const fs::path d = fs::temp_directory_path() / ("mg_api_verb_route_" + name);
    std::error_code ec;
    fs::remove_all(d, ec);
    fs::create_directories(d, ec);
    return d;
}

Options options(const fs::path& folder, std::int64_t capMicros = 5'000'000) {
    Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = capMicros;
    o.maxOutputTokens = 1000;
    o.folder = folder;
    ModelPrice p;
    p.model = o.model;
    p.inputPerMTok = 10.0;
    p.outputPerMTok = 50.0;
    (void)o.prices.set(p);
    return o;
}

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::vector<Json> lines(const fs::path& p) {
    std::vector<Json> out;
    std::istringstream in(readAll(p));
    std::string l;
    while (std::getline(in, l))
        if (!l.empty()) out.push_back(Json::parse(l).value());
    return out;
}

std::shared_ptr<ApiVerbRoute> make(std::shared_ptr<ScriptProvider> p, Options o) {
    auto r = ApiVerbRoute::create(p, std::move(o));
    EXPECT(r.ok());
    return r.ok() ? r.value() : nullptr;
}

const std::string kProject = "project-A";
const std::string kText = "Create a funk song.\nBEGIN CHART..END CHART";

void sendCase() {
    const fs::path d = freshDir("send");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("CHART v1 ...")};
    auto r = make(p, options(d));
    // The open record and the reservation exist before the provider is called.
    bool openBefore = false, reservedBefore = false;
    p->during = [&] {
        const auto ls = lines(d / "projects" / projectKey(kProject) / "calls.jsonl");
        openBefore = ls.size() == 1 && ls[0]["event"].asString() == "open";
        EXPECT(!fs::exists(d / "budget-journal.jsonl"));  // MG-4716 T033: no send writes the shared journal
        auto j = BudgetJournal::open(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");  // MG-4716: the project journal (J4716 H9: was the shared d / "budget-journal.jsonl")
        if (j.ok()) {
            auto ro = j.value().readOut();
            reservedBefore = ro.ok() && ro.value().pots.at("create").held > 0;
        }
    };
    EXPECT(!r->consentCovers(kProject));
    EXPECT(r->grantConsent(kProject).ok());
    EXPECT(r->consentCovers(kProject));
    auto pv = r->preview(kText);
    EXPECT(pv.ok() && pv.value().worstMicros > 0 && pv.value().armLabel == "api/create-v1/claude-test-model");
    const SendOutcome o = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(o.ok && o.outcome == "ok" && o.reply == "CHART v1 ..." && o.callRecordId == "api-call-1");
    EXPECT(p->seen.size() == 1);
    EXPECT(p->seen[0].turns.size() == 1 && p->seen[0].turns[0].role == "user" && p->seen[0].turns[0].text == kText);
    EXPECT(p->seen[0].tools.empty() && p->seen[0].system.empty() && p->seen[0].model == "claude-test-model");
    EXPECT(openBefore && reservedBefore);
    const auto ls = lines(d / "projects" / projectKey(kProject) / "calls.jsonl");
    EXPECT(ls.size() == 3);  // MG-5231: open, answer, close
    if (ls.size() == 3) {
        EXPECT(ls[0]["route"].asString() == "api" && ls[0]["key_label"].asString() == "studio" && ls[0]["mock"].asBool(false));
        EXPECT(ls[0]["sheet"].asString() == "create-v1" && ls[0]["request_sha256"].asString().size() == 64);
        EXPECT(ls[1]["event"].asString() == "answer" && ls[1]["state"].asString() == "whole" && ls[1]["stored"].asBool(false));
        EXPECT(ls[2]["event"].asString() == "close" && ls[2]["outcome"].asString() == "ok" && ls[2]["input_tokens"].asInt() == 100 &&
               ls[2]["output_tokens"].asInt() == 200 && ls[2]["cost_micros"].asInt() == 11000 && ls[2]["request_id"].asString() == "req_mock_1");
    }
    const std::string all = readAll(d / "projects" / projectKey(kProject) / "calls.jsonl");
    EXPECT(all.find("funk song") == std::string::npos && all.find("CHART v1") == std::string::npos && all.find(kKeyText) == std::string::npos);
    EXPECT(!fs::exists(d / "budget-journal.jsonl"));  // MG-4716 T033: no send writes the shared journal
    auto j = BudgetJournal::open(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");  // MG-4716: the project journal (J4716 H9: was the shared d / "budget-journal.jsonl")
    EXPECT(j.ok());
    if (j.ok()) {
        auto ro = j.value().readOut();
        EXPECT(ro.ok() && ro.value().pots.at("create").settled == 11000 && ro.value().pots.at("create").held == 0);
    }
    EXPECT(openCalls(d).empty());
}

// MG-4969: the answer of another model than the pinned one was paid for: its text comes back and its cost is booked as spent.
void otherModelCase() {
    const fs::path d = freshDir("other_model");
    auto p = std::make_shared<ScriptProvider>();
    auto reply = failReply(FailureKind::PolicyRefused, kPinMismatchCode, 200);
    reply.refusedText = "CHART v1 ...";
    reply.usage = okReply("").usage;
    reply.model = "claude-dearer";
    auto noPrice = reply, noName = reply, dated = reply;
    dated.model = options(d).model + "-20261201";  // the pinned model's own name with its date: the pinned model's price
    noPrice.model = "claude-without-a-price";
    noName.model.clear();
    p->script = {reply, failReply(FailureKind::PolicyRefused, kPinMismatchCode, 0), noPrice, noName, dated};
    auto o4969 = options(d);
    ModelPrice dearer;
    dearer.model = reply.model;
    dearer.inputPerMTok = 20.0;
    dearer.outputPerMTok = 100.0;
    (void)o4969.prices.set(dearer);
    auto r = make(p, o4969);
    EXPECT(r->grantConsent(kProject).ok());
    const SendOutcome o = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!o.ok && o.failureCode == kPinMismatchCode && o.reply == "CHART v1 ...");
    const fs::path record = d / "projects" / projectKey(kProject) / "budget-journal.jsonl";  // MG-4776: the song's own
    const auto spent = [&] {
        auto j = BudgetJournal::open(record);
        if (!j.ok() || !j.value().readOut().ok()) return std::int64_t(-1);
        const auto pots = j.value().readOut().value().pots;
        return pots.at("create").held == 0 ? pots.at("create").settled : std::int64_t(-1);
    };
    EXPECT(spent() == 22000);  // the price of the model that answered, twice the pinned one's
    (void)r->send(kProject, kText, mg::ai::SongContent::noSong());  // the same code before a request left: costs nothing
    EXPECT(spent() == 22000);
    // No price for the model that answered, or no name: the cost isn't known, so the whole reservation stays.
    std::int64_t held = 0;
    for (int i = 0; i < 2; ++i) {
        const SendOutcome u = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(u.reply == "CHART v1 ..." && !u.costMicros);
        auto j = BudgetJournal::open(record);
        EXPECT(j.ok() && j.value().readOut().ok());
        if (!j.ok() || !j.value().readOut().ok()) return;
        const auto pots = j.value().readOut().value().pots;
        EXPECT(pots.at("create").settled == 22000 && pots.at("create").held > held);
        held = pots.at("create").held;
    }
    const SendOutcome own = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!own.ok && own.costMicros == std::int64_t(11000));
}

// MG-4969, ruling 454: the name in the answer decides its cost, whether a model was pinned or not (no pin check stands here), and
// also when the answer failed for another reason after it arrived.
void costByTheNameCase() {
    struct Case {
        const char* what;
        std::string served;
        bool mock;
        std::int64_t cost;  // 0: not known, the reservation stays
    };
    const std::string asked = options({}).model;
    for (const char* code : {"", "provider.malformed", "response.schema"}) {
        for (const Case& c : {Case{"the model asked for", asked, false, 11000}, Case{"a dearer model", "claude-dearer", false, 22000},
                              Case{"with its date", asked + "-20261201", false, 11000}, Case{"no price", "claude-without-a-price", false, 0},
                              Case{"no name", "", false, 0}, Case{"no name from a mock", "", true, 11000}}) {
            const fs::path d = freshDir("cost_by_name");
            auto p = std::make_shared<ScriptProvider>();
            p->mock = c.mock;
            auto reply = okReply("CHART v1 ...");
            if (*code) {
                reply.ok = false;
                reply.failure = makeFailure(FailureKind::MalformedResponse, code, "mock failure", 200);
            }
            reply.model = c.served;
            p->script = {reply};
            auto o = options(d);
            ModelPrice dearer;
            dearer.model = "claude-dearer";
            dearer.inputPerMTok = 20.0;
            dearer.outputPerMTok = 100.0;
            (void)o.prices.set(dearer);
            auto r = make(p, o);
            EXPECT(r->grantConsent(kProject).ok());
            const SendOutcome out = r->send(kProject, kText, mg::ai::SongContent::noSong());
            auto j = BudgetJournal::open(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");
            const auto read = j.ok() ? j.value().readOut() : decltype(j.value().readOut())::fail("test", "no journal");
            const auto close = lines(d / "projects" / projectKey(kProject) / "calls.jsonl").back();
            const bool right = out.ok == !*code && out.reply == "CHART v1 ..." && read.ok() && close["event"].asString() == "close" &&
                               (c.cost > 0 ? out.costMicros == c.cost && close["cost_micros"].asInt() == c.cost && read.value().pots.at("create").settled == c.cost &&
                                                 read.value().pots.at("create").held == 0
                                           : !out.costMicros && close["cost_micros"].isNull() && read.value().pots.at("create").settled == 0 &&
                                                 read.value().pots.at("create").held > 50000);
            if (!right)
                std::printf("FAIL verb route: %s%s%s: cost %lld, settled %lld, held %lld, expected %lld\n", c.what, *code ? ", " : "", code,
                            static_cast<long long>(out.costMicros.value_or(-1)), read.ok() ? static_cast<long long>(read.value().pots.at("create").settled) : -1LL,
                            read.ok() ? static_cast<long long>(read.value().pots.at("create").held) : -1LL, static_cast<long long>(c.cost));
            EXPECT(right);
        }
    }
}

// Ruling 455: the cost isn't known, and the reported usage costs more than the reservation even at the price asked for.
void costAboveTheReservationCase() {
    for (const char* code : {"", "provider.malformed"}) {
        for (const char* served : {"claude-without-a-price", ""}) {
            const fs::path d = freshDir("cost_above_reservation");
            auto p = std::make_shared<ScriptProvider>();
            p->mock = false;
            auto reply = okReply("CHART v1 ...");
            if (*code) {
                reply.ok = false;
                reply.failure = makeFailure(FailureKind::MalformedResponse, code, "mock failure", 200);
            }
            reply.model = served;
            reply.usage.outputTokens = 2000;  // the reservation holds 1000
            p->script = {reply};
            auto r = make(p, options(d));
            EXPECT(r->grantConsent(kProject).ok());
            const auto worst = r->preview(kText).value().worstMicros;
            const SendOutcome out = r->send(kProject, kText, mg::ai::SongContent::noSong());
            auto j = BudgetJournal::open(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");
            const auto close = lines(d / "projects" / projectKey(kProject) / "calls.jsonl").back();
            EXPECT(worst < 101000 && j.ok() && !out.costMicros);
            if (!j.ok()) continue;
            const auto read = j.value().readOut();
            if (read.ok()) std::printf("verb route, above the reservation %s: settled %lld, expected 101000\n", code, static_cast<long long>(read.value().pots.at("create").settled));
            EXPECT(read.ok() && read.value().pots.at("create").settled == 101000 && read.value().pots.at("create").held == 0);
            EXPECT(close["cost_micros"].asInt() == 101000 && close["cost_unknown"].asBool(false));
        }
    }
}

// MG-4969: the usage came with an answer that isn't used. What it cost counts when it is more than the reservation, and never less than
// the reservation: the person pressed Cancel and the whole answer came all the same, Claude refused, or the context was used up.
// A limit of the chain that stopped an answer after it arrived (usage came with it) counts too.
void costOfAnAnswerNotUsedCase() {
    struct Case {
        const char* what;
        FailureKind kind;
        const char* code;  // "": a whole answer, and Cancel
    };
    for (const Case& c : {Case{"Cancel", FailureKind::Cancelled, ""}, Case{"refusal", FailureKind::Refusal, "claude.refusal"},
                          Case{"context used up", FailureKind::ContextExhausted, "context.exhausted"}, Case{"a limit after the answer", FailureKind::LimitExceeded, "limits.output"}}) {
        for (const auto& [served, tokens, cost] : {std::tuple{"claude-dearer", 1000, 102000}, std::tuple{"claude-dearer", 200, 0}, std::tuple{"", 2000, 101000}, std::tuple{"", 200, 0}}) {
            const fs::path d = freshDir("answer_not_used");
            auto p = std::make_shared<ScriptProvider>();
            p->mock = false;
            auto reply = okReply("CHART v1 ...");
            if (*c.code) {
                reply.ok = false;
                reply.failure = makeFailure(c.kind, c.code, "mock failure", 0);
            }
            reply.model = served;
            reply.usage.outputTokens = tokens;  // the reservation holds 1000
            p->script = {reply};
            auto o = options(d);
            ModelPrice dearer;
            dearer.model = "claude-dearer";
            dearer.inputPerMTok = 20.0;
            dearer.outputPerMTok = 100.0;
            (void)o.prices.set(dearer);
            auto r = make(p, o);
            EXPECT(r->grantConsent(kProject).ok());
            const auto worst = r->preview(kText).value().worstMicros;
            if (!*c.code) p->during = [&] { r->cancel(); };
            const SendOutcome out = r->send(kProject, kText, mg::ai::SongContent::noSong());
            auto j = BudgetJournal::open(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");
            const auto read = j.ok() ? j.value().readOut() : decltype(j.value().readOut())::fail("test", "no journal");
            EXPECT(!out.ok && out.cancelled == !*c.code && p->seen.size() == 1 && read.ok() && worst > 50000 && worst < 101000);
            if (!read.ok()) continue;
            const auto& pot = read.value().pots.at("create");
            // MG-4842 FR-008: an answer that the AI declined is booked at its known cost, also below the reservation (100 in x 20 + 200 out x 100).
            const int want = c.kind == FailureKind::Refusal && *served && cost == 0 ? 22000 : cost;
            const bool right = want > 0 ? pot.settled == want && pot.held == 0 : pot.settled == 0 && pot.held == worst;
            if (!right)
                std::printf("FAIL verb route, answer not used: %s, model \"%s\", %d tokens: settled %lld, held %lld, expected %d\n", c.what, served, tokens,
                            static_cast<long long>(pot.settled), static_cast<long long>(pot.held), want > 0 ? want : static_cast<int>(worst));
            EXPECT(right);
        }
    }
}

void consentCase() {
    const fs::path d = freshDir("consent");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("x")};
    auto r = make(p, options(d));
    SendOutcome o = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!o.ok && o.failureCode == "route.api.consent_required" && !o.providerCalled);
    EXPECT(r->grantConsent(kProject).ok());
    auto other = options(d);
    other.model = "claude-other";
    ModelPrice mp;
    mp.model = "claude-other";
    mp.inputPerMTok = 1.0;
    mp.outputPerMTok = 1.0;
    (void)other.prices.set(mp);
    auto r2 = make(p, other);
    EXPECT(!r2->consentCovers(kProject));
    EXPECT(r2->send(kProject, kText, mg::ai::SongContent::noSong()).failureCode == "route.api.consent_required");
    auto r3 = make(p, options(d, 9'000'000));
    EXPECT(!r3->consentCovers(kProject));
    EXPECT(r3->send(kProject, kText, mg::ai::SongContent::noSong()).failureCode == "route.api.consent_required");
    EXPECT(p->seen.empty());
}

// MG-4437: the yes counts for the text that was shown. The amount of the single request and the song's name differ from send to send.
void consentTextCase() {
    const fs::path d = freshDir("consent_text");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("x")};
    auto r = make(p, options(d));
    auto pv = r->preview(kText);
    EXPECT(pv.ok());
    if (!pv.ok()) return;
    const std::string text = consentText(pv.value(), "Night Train");
    for (const std::string& part : {std::string("\"Night Train\""), "Model: " + r->options().model, "Key: " + r->options().keyLabel})
        EXPECT(text.find(part) != std::string::npos);

    EXPECT(r->grantConsent(kProject).ok());
    const fs::path file = d / "projects" / projectKey(kProject) / "consent.json";
    auto stored = Json::parse(readAll(file));
    EXPECT(stored.ok() && stored.value()["wording_sha256"].asString().size() == 64);
    if (!stored.ok()) return;
    EXPECT(readAll(file).find("Night Train") == std::string::npos);
    EXPECT(r->preview(std::string(kText) + " and much more of it").value().worstMicros != pv.value().worstMicros);
    EXPECT(r->consentCovers(kProject) && make(p, options(d))->consentCovers(kProject));  // another amount, another start: no change

    const auto put = [&](const Json& j) { std::ofstream(file, std::ios::binary | std::ios::trunc) << j.dump() << "\n"; };
    Json other = stored.value();
    other["wording_sha256"] = sha256Hex("another text");
    Json without = stored.value();
    without.mutObject().erase("wording_sha256");
    for (const Json& j : {other, without}) {
        put(j);
        EXPECT(!r->consentCovers(kProject));
        EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).failureCode == "route.api.consent_required");
        EXPECT(p->seen.empty());
    }
    put(stored.value());
    // MG-4740: refused at the last question: no request, no reservation, no call record.
    const SendOutcome locked = r->send(kProject, kText, mg::ai::SongContent::noSong(), true, [] { return mg::Status::fail("ai.verb.locked", "track 'Lead' is locked"); });
    EXPECT(!locked.ok && locked.failureCode == "ai.verb.locked" && locked.failureText == "track 'Lead' is locked");
    EXPECT(!locked.providerCalled && locked.callRecordId.empty() && p->seen.empty());
    EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong(), true, [] { return mg::okStatus(); }).ok && p->seen.size() == 1);
}

void refusalCases() {
    const fs::path d = freshDir("refusals");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("x")};
    // Budget over the cap: the worst case (1000 output tokens at 50/MTok = 0.05 USD + input) is above a 0.01 USD cap.
    auto small = make(p, options(d, 10'000));
    EXPECT(small->grantConsent(kProject).ok());
    SendOutcome o = small->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!o.ok && o.failureCode.rfind("journal.over", 0) == 0 && !o.providerCalled);
    // Unpriced model.
    auto unpriced = options(d);
    unpriced.prices = PriceTable{};
    auto u = make(p, unpriced);
    EXPECT(u->grantConsent(kProject).ok());
    EXPECT(u->send(kProject, kText, mg::ai::SongContent::noSong()).failureCode == "route.api.unpriced");
    // Key ring and no cap are refused at creation.
    auto ring = options(d);
    ring.chainLayers = {"adapter", "key_ring", "budget"};
    auto rr = ApiVerbRoute::create(p, ring);
    EXPECT(!rr.ok() && rr.error().code == "route.api.key_ring");
    auto nc = ApiVerbRoute::create(p, options(d, 0));
    EXPECT(!nc.ok() && nc.error().code == "route.api.no_cap");
    EXPECT(p->seen.empty());
}

void spendCase() {
    const fs::path d = freshDir("spend");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {failReply(FailureKind::RateLimited, "http.429", 429), failReply(FailureKind::SpendLimit, "claude.billing", 400), okReply("never")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    SendOutcome a = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!a.ok && a.outcome == "failed" && a.failureCode == "http.429" && !r->stopped());
    SendOutcome b = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!b.ok && b.outcome == "spend_refused" && r->stopped());
    SendOutcome c = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!c.ok && c.failureCode == "route.api.stopped" && !c.providerCalled);
    EXPECT(p->seen.size() == 2);
    EXPECT(!fs::exists(d / "budget-journal.jsonl"));  // MG-4716 T033: no send writes the shared journal
    auto j = BudgetJournal::open(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");  // MG-4716: the project journal (J4716 H9: was the shared d / "budget-journal.jsonl")
    EXPECT(j.ok() && j.value().readOut().ok() && j.value().readOut().value().keysRefused == 1);
    const auto ls = lines(d / "projects" / projectKey(kProject) / "calls.jsonl");
    EXPECT(ls.size() == 4 && ls[3]["outcome"].asString() == "spend_refused" && ls[2]["key_label"].asString() == "studio");
}

// MG-5240: what the journal holds after an error without usage, and that the words and the stop after a spend error stay. A rate or
// billing error inside an answer that had started has no error status (ai::MessageStreamAccumulator).
void costWithoutUsageCase() {
    struct Case {
        const char* what;
        FailureKind kind;
        const char* code;
        int status;
        bool knownFree, held;
        const char* outcome;
    };
    for (const Case& c : {Case{"billing", FailureKind::SpendLimit, "claude.billing_error", 402, false, false, "spend_refused"},
                          Case{"billing inside the answer", FailureKind::SpendLimit, "claude.billing_error", 0, false, true, "spend_refused"},
                          Case{"billing with a server's status", FailureKind::SpendLimit, "claude.billing_error", 500, false, true, "spend_refused"},
                          Case{"the key ring's own refusal", FailureKind::SpendLimit, "keyring.cap", 0, false, false, "spend_refused"},
                          Case{"rate limit", FailureKind::RateLimited, "claude.rate_limit_error", 429, false, false, "failed"},
                          Case{"rate limit inside the answer", FailureKind::RateLimited, "claude.rate_limit_error", 0, false, true, "failed"},
                          Case{"credential inside the answer", FailureKind::Authentication, "claude.authentication_error", 0, false, true, "failed"},
                          Case{"too long, 400", FailureKind::ContextExhausted, "claude.invalid_request_error", 400, true, false, "failed"},
                          Case{"too long, 413", FailureKind::ContextExhausted, "claude.request_too_large", 413, false, false, "failed"},
                          Case{"an unclear 400", FailureKind::InvalidRequest, "http.400", 400, false, true, "failed"},
                          Case{"422", FailureKind::InvalidRequest, "http.422", 422, false, true, "failed"}}) {
        const fs::path d = freshDir("cost_without_usage");
        auto p = std::make_shared<ScriptProvider>();
        auto reply = failReply(c.kind, c.code, c.status);
        reply.failure.knownFree = c.knownFree;
        p->script = {reply, okReply("next")};
        const std::int64_t worst = make(p, options(d))->preview(kText).value().worstMicros;
        auto r = make(p, options(d, worst * 3 / 2));  // room for one worst case, not for two
        EXPECT(r->grantConsent(kProject).ok());
        const SendOutcome out = r->send(kProject, kText, mg::ai::SongContent::noSong());
        const bool stops = std::string(c.outcome) == "spend_refused";
        const auto totals = BudgetJournal::readTotalsNoWrite(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");
        const std::int64_t held = totals.ok() ? totals.value().pots.at(kPot).held : -1, settled = totals.ok() ? totals.value().pots.at(kPot).settled : -1;
        const bool right = !out.ok && out.outcome == c.outcome && out.failureCode == c.code && out.failureText == "mock failure" && r->stopped() == stops &&
                           held == (c.held ? worst : 0) && settled == 0;
        if (!right)
            std::printf("FAIL verb route, no usage: %s: outcome %s, held %lld, settled %lld, expected %lld\n", c.what, out.outcome.c_str(), static_cast<long long>(held),
                        static_cast<long long>(settled), static_cast<long long>(c.held ? worst : 0));
        EXPECT(right);
        // The next verb: free room after an error that costs nothing, the limit's own words after one that keeps the worst case.
        auto later = make(p, options(d, worst * 3 / 2));
        EXPECT(later->grantConsent(kProject).ok());
        const SendOutcome next = later->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(next.ok == !c.held && (next.ok || next.failureCode.rfind("journal.over", 0) == 0) && p->seen.size() == (c.held ? 1u : 2u));
    }
}


// MG-4842: 10,000 input tokens in the estimate and at most 8,192 output tokens at 4 and 20 USD: 0.20384 USD are set aside.
Options pricedAt(const fs::path& d, double in, double out) {
    Options o = options(d);
    o.maxOutputTokens = 8192;
    ModelPrice p;
    p.model = o.model;
    p.inputPerMTok = in;
    p.outputPerMTok = out;
    (void)o.prices.set(p);
    return o;
}
// A text whose estimated input is exactly 10,000 tokens.
std::string tenThousandTokens(const Options& o) {
    StructuredRequest r;
    r.model = o.model;
    r.turns.push_back(ChatTurn{"user", "", {}, {}, {}});
    std::string text(1, 'a');
    r.turns[0].text = text;
    const auto one = estimateInputTokensUpperBound(r);
    text.assign(static_cast<std::size_t>((10000 - one) * 2) + 1, 'a');
    r.turns[0].text = text;
    EXPECT(estimateInputTokensUpperBound(r) == 10000);
    return text;
}
std::int64_t settledIn(const fs::path& d, bool held) {
    auto j = BudgetJournal::readTotalsNoWrite(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");
    if (!j.ok()) return -1;
    const auto& pot = j.value().pots.at(kPot);
    return held ? pot.held : pot.settled + pot.held;
}

// MG-4842: a declined answer is booked at its cost; without a reported use it keeps the amount.
void declinedAnswerCase() {
    for (const bool reported : {true, false}) {
        const fs::path d = freshDir(reported ? "declined" : "declined_unknown");
        auto p = std::make_shared<ScriptProvider>();
        StructuredResponse f = failReply(FailureKind::Refusal, "claude.refusal", 200);
        f.usage.reported = reported;
        f.usage.inputTokens = reported ? 10000 : 0;
        f.usage.outputTokens = reported ? 50 : 0;
        p->script = {f};
        const Options o = pricedAt(d, 4, 20);
        auto r = make(p, o);
        EXPECT(r->grantConsent(kProject).ok());
        const SendOutcome out = r->send(kProject, tenThousandTokens(o), mg::ai::SongContent::noSong());
        EXPECT(!out.ok && out.outcome == "failed" && out.failureCode == "claude.refusal");
        EXPECT(settledIn(d, false) == (reported ? 41000 : 203840));
        if (reported) EXPECT(settledIn(d, true) == 0);
    }
}

// MG-4842: Claude Haiku 5.5 has a higher price above 100,000 prompt tokens. At the limit the entered price is used; above it the
// request is refused. The estimate of a request without a text is measured first.
void longPromptCase() {
    const std::string model = "claude-haiku-5-5";
    for (const bool haiku : {true, false}) {
        const fs::path d = freshDir(haiku ? "long_haiku" : "long_other");
        auto p = std::make_shared<ScriptProvider>();
        auto o = options(d);
        if (haiku) o.model = model;
        ModelPrice price;
        price.model = o.model;
        price.inputPerMTok = 1.0;  // one millionth of a USD per token, so the amount shows the estimate
        price.outputPerMTok = 0.0;
        if (haiku) price.maxPromptTokens = kHaikuPromptLimit;  // ruling 610: the limit comes from the configured price row
        o.prices = PriceTable{};
        EXPECT(o.prices.set(price).ok());
        auto r = make(p, o);
        const auto worst = [&](std::size_t letters) { return r->preview(std::string(letters, 'a')); };
        // Two letters count as one token.
        const auto small = worst(1000);
        EXPECT(small.ok());
        if (!small.ok()) return;
        const std::size_t atLimit = 1000 + 2 * static_cast<std::size_t>(100000 - small.value().worstMicros);
        const auto at = worst(atLimit);
        EXPECT(at.ok() && at.value().worstMicros == 100000);
        const auto above = worst(atLimit + 2);
        if (!haiku) {
            EXPECT(above.ok() && above.value().worstMicros == 100001);
            continue;
        }
        EXPECT(!above.ok() && above.error().code == "route.api.unpriced");
        if (above.ok()) return;
        EXPECT(above.error().message.find("nothing was sent") != std::string::npos);  // the words with the reason wait for the owner (wording 5)
        EXPECT(r->grantConsent(kProject).ok());
        const auto sent = p->seen.size();
        EXPECT(r->send(kProject, std::string(atLimit + 2, 'a'), mg::ai::SongContent::noSong()).failureCode == "route.api.unpriced");
        EXPECT(p->seen.size() == sent);
        // The answer counts more than the estimate, and is above the limit: its counts at the higher price are booked, five times the
        // stored one. The person sees that the cost isn't known.
        p->script = {okReply("x")};
        p->script.front().usage.inputTokens = 100001;
        p->script.front().model = model;
        const auto longer = r->send(kProject, std::string(1000, 'a'), mg::ai::SongContent::noSong());
        EXPECT(longer.ok && !longer.costMicros);
        EXPECT(settledIn(d, false) == 500005);
    }
}

// MG-4842: the question names the currency of the price; the text for USD is the one that stored consents were given for.
void currencyCase() {
    const fs::path d = freshDir("currency");
    auto p = std::make_shared<ScriptProvider>();
    Options euro = options(d);
    ModelPrice mp = *euro.prices.find(euro.model);
    mp.currency = "EUR";
    (void)euro.prices.set(mp);
    auto dollars = make(p, options(d));
    auto euros = make(p, euro);
    const std::string inDollars = consentText(dollars->preview(kText).value(), "Night Train");
    const std::string inEuros = consentText(euros->preview(kText).value(), "Night Train");
    EXPECT(inDollars.find("Cost limit: 5.0000 USD\nWorst case of this request: ") != std::string::npos && inDollars.find("EUR") == std::string::npos);
    EXPECT(inEuros.find("Cost limit: 5.0000 EUR\nWorst case of this request: ") != std::string::npos && inEuros.find("USD") == std::string::npos);
    EXPECT(dollars->grantConsent(kProject).ok() && dollars->consentCovers(kProject));
    // The text before MG-4842, written out: a consent given for it stays valid.
    const std::string before = "Allow the Claude API for the song \"\"?\n\nModel: claude-test-model\nKey: studio\nCost limit: 5.0000 USD\nWorst case of this request: "
                               "0.0000 USD\n\nEach request is shown before it is sent. Nothing is sent again by itself. A song with a part marked private is never sent.";
    const auto stored = Json::parse(readAll(d / "projects" / projectKey(kProject) / "consent.json"));
    EXPECT(stored.ok() && stored.value()["wording_sha256"].asString() == sha256Hex(before));
    EXPECT(!euros->consentCovers(kProject));  // other amounts: asked again
}

void uncertainCases() {
    const fs::path d = freshDir("uncertain");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("a"), failReply(FailureKind::ServerError, "http.500", 500), okReply("c")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    // Cancel during the send: closes cancelled, held as uncertain, nothing resent.
    p->during = [&] { r->cancel(); };
    SendOutcome a = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(a.cancelled && a.outcome == "cancelled" && p->seen.size() == 1);
    p->during = nullptr;
    // A provider failure closes failed with one call.
    SendOutcome b = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!b.ok && b.outcome == "failed" && b.failureCode == "http.500" && p->seen.size() == 2);
    // A failed close write stays open and is reported; the route never resends it.
    r->failNextCloseForTest();
    SendOutcome c = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(c.ok && p->seen.size() == 3);
    auto open = openCalls(d);
    EXPECT(open.size() == 1 && open[0].id == c.callRecordId && open[0].keyLabel == "studio");
    // MG-4716 T027: openCalls reads the same fields as openCallsOf.
    EXPECT(open.size() == 1 && open[0].worstMicros > 0 && open[0].mock && open[0].journal == "project");
    EXPECT(!fs::exists(d / "budget-journal.jsonl"));  // MG-4716 T033: no send writes the shared journal
    // A planted open record from a crash in another project is reported too, and a new route sends nothing by itself.
    const fs::path other = d / "projects" / projectKey("project-B");
    fs::create_directories(other);
    std::ofstream(other / "calls.jsonl", std::ios::binary)
        << R"({"at":1,"call":99,"event":"open","id":"api-call-99","key_label":"studio","model":"claude-test-model","project":"x","schema":"mg.studio_api_call/1"})"
        << "\n";
    auto fresh = make(p, options(d));
    (void)fresh;
    EXPECT(openCalls(d).size() == 2 && p->seen.size() == 3);
}

void busyCase() {
    const fs::path d = freshDir("busy");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("a"), okReply("b")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    SendOutcome inner;
    bool fired = false;  // not p->during = nullptr: that destroys this closure while it runs
    p->during = [&] {
        if (fired) return;
        fired = true;
        inner = r->send(kProject, kText, mg::ai::SongContent::noSong());
    };
    SendOutcome outer = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(outer.ok && inner.failureCode == "route.api.busy" && !inner.providerCalled && p->seen.size() == 1);
}

// MG-4260 FR-010 (before: MG-3939 saved each reply): the whole text is in the answer, and nothing of it is on disk.
// Planted fault: the route writes the reply to a file.
bool onDisk(const fs::path& folder, const std::string& part) {
    for (const auto& e : fs::recursive_directory_iterator(folder))
        if (e.is_regular_file() && readAll(e.path()).find(part) != std::string::npos) return true;
    return false;
}
void replyIsNotStoredCase() {
    const fs::path d = freshDir("reply_not_stored");
    auto p = std::make_shared<ScriptProvider>();
    StructuredResponse broken = failReply(FailureKind::ServerError, "http.500", 500);
    broken.text = "half a chart";
    const std::string privateText = "CHART v1\nmail someone@example.com key sk-" "ant-api03-abcdefghijklmnopqrstuvwxyz path C:\\Users\\someone\\song.txt\n";
    StructuredResponse refused = failReply(FailureKind::MalformedResponse, "response.encoding", 0);  // as the chain refuses it
    refused.refusedText = "words that were refused";
    p->script = {okReply("CHART v1\nEND"), okReply(privateText), broken, okReply(""), okReply("CHART v2"), refused};
    auto r = make(p, options(d));
    const fs::path replies = d / "projects" / projectKey(kProject) / "replies";
    EXPECT(!r->send(kProject, kText, mg::ai::SongContent::noSong()).ok && p->seen.empty());  // refused before the send (no consent)
    EXPECT(r->grantConsent(kProject).ok());

    SendOutcome a = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(a.ok && a.reply == "CHART v1\nEND");

    SendOutcome b = r->send(kProject, kText, mg::ai::SongContent::noSong());  // whole in the answer
    // MG-5231: the answer file holds the answer as it came; the record holds none of it.
    EXPECT(b.ok && b.reply == privateText && b.answerStored && readAll(pathFromUtf8(b.answerFile)) == privateText);
    EXPECT(readAll(d / "projects" / projectKey(kProject) / "calls.jsonl").find("someone") == std::string::npos);

    SendOutcome c = r->send(kProject, kText, mg::ai::SongContent::noSong());  // a failed call that brought text
    EXPECT(!c.ok && c.failureCode == "http.500" && c.reply == "half a chart");

    SendOutcome e = r->send(kProject, kText, mg::ai::SongContent::noSong());  // no text
    EXPECT(e.reply.empty());

    SendOutcome f = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(f.ok && f.outcome == "ok" && f.reply == "CHART v2" && f.costMicros.has_value());
    // MG-5231 (replaces MG-3939's "stored nowhere"): every text that came back is in its own file in `replies`, and nowhere else.
    EXPECT(onDisk(d, f.callRecordId) && onDisk(replies, "CHART v2") && onDisk(replies, "half a chart") && !onDisk(d, "CHART v2\n"));
    const fs::path calls = d / "projects" / projectKey(kProject) / "calls.jsonl";
    EXPECT(readAll(calls).find("CHART v") == std::string::npos && readAll(calls).find("half a chart") == std::string::npos);
    EXPECT(readAll(calls).find("replies") == std::string::npos && readAll(calls).find("someone") == std::string::npos);

    SendOutcome g = r->send(kProject, kText, mg::ai::SongContent::noSong());  // the person sees it; the record gets the code and not the words
    EXPECT(!g.ok && g.failureCode == "response.encoding" && g.reply == refused.refusedText);
    EXPECT(onDisk(d, "response.encoding") && readAll(calls).find("words that were refused") == std::string::npos);
    EXPECT(onDisk(replies, "words that were refused"));  // MG-5231: stored as `refused`, never in the record
    EXPECT(p->seen.size() == 6 && openCalls(d).empty());
}

// MG-5231: the answer is in a file beside the call record, and an `answer` line says that it arrived, before the settle, the
// closing line and the return. Nothing that is already there is replaced; a failed write changes nothing else.
std::vector<Json> callLines(const fs::path& d) { return lines(d / "projects" / projectKey(kProject) / "calls.jsonl"); }
const Json* answerLine(const std::vector<Json>& ls, const std::string& id) {
    for (const auto& l : ls)
        if (l["event"].asString() == "answer" && l["id"].asString() == id) return &l;
    return nullptr;
}
bool hasClose(const std::vector<Json>& ls, const std::string& id) {
    for (const auto& l : ls)
        if (l["event"].asString() == "close" && l["id"].asString() == id) return true;
    return false;
}

void answerStoredFirstCase() {
    const fs::path d = freshDir("answer_stored_first");
    const fs::path replies = d / "projects" / projectKey(kProject) / "replies";
    auto p = std::make_shared<ScriptProvider>();
    StructuredResponse cut = okReply("half of it");
    cut.stopReason = StopReason::MaxTokens;
    StructuredResponse refused = failReply(FailureKind::MalformedResponse, "response.encoding", 0);
    refused.refusedText = "refused words";
    StructuredResponse failedText = failReply(FailureKind::ServerError, "http.500", 500);
    failedText.text = "broken off";
    p->script = {okReply("CHART one\r\nwith \xc3\xbc"), okReply("second"), cut, refused, failedText,
                 failReply(FailureKind::ServerError, "http.503", 503), okReply(""), okReply("not writable"), okReply("cancelled text")};
    Options o = options(d);
    bool seamRan = false;
    std::string seen;
    o.afterAnswerStoredForTest = [&] {  // (a) the file and the answer line are there, the closing line is not
        seamRan = true;
        const auto ls = callLines(d);
        const Json* a = answerLine(ls, "api-call-1");
        EXPECT(a != nullptr && !hasClose(ls, "api-call-1"));
        seen = readAll(replies / "api-call-1.txt");
    };
    auto r = make(p, o);
    EXPECT(r->grantConsent(kProject).ok());
    r->failNextCloseForTest();  // the answer line alone must say that it arrived
    const SendOutcome one = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(seamRan && seen == "CHART one\r\nwith \xc3\xbc");
    EXPECT(one.answerStored && pathFromUtf8(one.answerFile) == replies / "api-call-1.txt");
    {
        const auto ls = callLines(d);
        const Json* a = answerLine(ls, "api-call-1");
        EXPECT(a != nullptr && !hasClose(ls, "api-call-1"));
        if (a) {
            EXPECT((*a)["state"].asString() == "whole" && (*a)["stored"].asBool(false));
            EXPECT((*a)["sha256"].asString() == sha256Hex("CHART one\r\nwith \xc3\xbc") && (*a)["bytes"].asInt() == 18);
            EXPECT((*a)["call"].asInt() == 1 && a->dump().find("CHART") == std::string::npos && a->dump().find("replies") == std::string::npos);
        }
        std::string key;
        for (const auto& l : ls)
            if (l["event"].asString() == "open" && l["id"].asString() == "api-call-1") key = l["resend_key"].asString();
        const std::size_t before = p->seen.size();
        const SendOutcome again = r->resend(kProject, "api-call-1", key, kText, mg::ai::SongContent::noSong());
        EXPECT(!again.providerCalled && p->seen.size() == before);  // F1: an answer arrived, so it is never sent again
    }
    o.afterAnswerStoredForTest = nullptr;
    // (b) a file that is there is never replaced: the answer takes the next free name
    fs::create_directories(replies);
    { std::ofstream(replies / "api-call-2.txt", std::ios::binary) << "planted"; }
    r = make(p, options(d));
    const SendOutcome two = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(two.callRecordId == "api-call-2" && readAll(replies / "api-call-2.txt") == "planted");
    EXPECT(two.answerStored && pathFromUtf8(two.answerFile) == replies / "api-call-2-2.txt" && readAll(replies / "api-call-2-2.txt") == "second");
    // (c) the states; a failure with text is stored; a 5xx and an empty reply store nothing and write no answer line
    const SendOutcome three = r->send(kProject, kText, mg::ai::SongContent::noSong());
    const SendOutcome four = r->send(kProject, kText, mg::ai::SongContent::noSong());
    const SendOutcome five = r->send(kProject, kText, mg::ai::SongContent::noSong());
    const SendOutcome six = r->send(kProject, kText, mg::ai::SongContent::noSong());
    const SendOutcome seven = r->send(kProject, kText, mg::ai::SongContent::noSong());
    {
        const auto ls = callLines(d);
        const Json* a3 = answerLine(ls, three.callRecordId);
        const Json* a4 = answerLine(ls, four.callRecordId);
        const Json* a5 = answerLine(ls, five.callRecordId);
        EXPECT(a3 && (*a3)["state"].asString() == "cut_off" && readAll(replies / (three.callRecordId + ".txt")) == "half of it");
        EXPECT(a4 && (*a4)["state"].asString() == "refused" && readAll(replies / (four.callRecordId + ".txt")) == "refused words");
        EXPECT(a5 && (*a5)["state"].asString() == "cut_off" && readAll(replies / (five.callRecordId + ".txt")) == "broken off");
        EXPECT(!answerLine(ls, six.callRecordId) && !fs::exists(replies / (six.callRecordId + ".txt")) && !six.answerStored);
        EXPECT(!answerLine(ls, seven.callRecordId) && !fs::exists(replies / (seven.callRecordId + ".txt")) && seven.answerFile.empty());
    }
    // (d) ruling 467: a `replies` that can't be made before the send: nothing is sent, said truly
    fs::remove_all(replies);
    { std::ofstream(replies, std::ios::binary) << "a file in the folder's place"; }
    const std::size_t sentBefore = p->seen.size();
    const SendOutcome blocked = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!blocked.providerCalled && p->seen.size() == sentBefore && blocked.failureCode == "route.api.answer_folder_unwritable");
    EXPECT(blocked.failureText.find("nothing was sent") != std::string::npos && blocked.failureText.find(pathToUtf8(replies)) != std::string::npos);
    fs::remove(replies);
    // a write that fails after the answer came: the outcome, the booking and the closing line as before; the answer line says so
    r->failNextAnswerWriteForTest();
    const SendOutcome eight = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(eight.ok && eight.reply == "not writable" && !eight.answerStored && eight.answerFile.empty() && eight.costMicros.has_value());
    {
        const auto ls = callLines(d);
        const Json* a = answerLine(ls, eight.callRecordId);
        EXPECT(a && !(*a)["stored"].asBool(true) && hasClose(ls, eight.callRecordId));
    }
    // the person pressed Cancel, and the answer came whole all the same: stored as whole, so it is not called incomplete later
    p->during = [&] { r->cancel(); };
    const SendOutcome nine = r->send(kProject, kText, mg::ai::SongContent::noSong());
    p->during = nullptr;
    {
        // T026: the lines stay alive while `a` points into them (red2's SegFault: a pointer into a vector already destroyed)
        const auto ls = callLines(d);
        const Json* a = answerLine(ls, nine.callRecordId);
        EXPECT(nine.cancelled && nine.answerStored && a && (*a)["state"].asString() == "whole");
    }
    // (f) the unused answers, newest first; a used one is skipped; nothing is written
    const auto before = unusedAnswers(d, kProject);
    EXPECT(!before.empty() && before.front().callId == nine.callRecordId && before.front().text == "cancelled text");
    // (e) markAnswerUsed renames only an answer of this route
    const fs::path nineFile = pathFromUtf8(nine.answerFile);
    EXPECT(pathFromUtf8(usedAnswerFile(nine.answerFile)) == replies / (nine.callRecordId + ".used.txt"));
    EXPECT(markAnswerUsed(nine.answerFile) && !fs::exists(nineFile) && fs::exists(replies / (nine.callRecordId + ".used.txt")));
    EXPECT(unusedAnswers(d, kProject).size() + 1 == before.size());
    fs::create_directories(replies);
    { std::ofstream(replies / "call-1.txt", std::ios::binary) << "Claude Code"; }
    EXPECT(!markAnswerUsed(pathToUtf8(replies / "call-1.txt")) && fs::exists(replies / "call-1.txt"));
    { std::ofstream(d / "api-call-1.txt", std::ios::binary) << "outside"; }
    EXPECT(!markAnswerUsed(pathToUtf8(d / "api-call-1.txt")) && fs::exists(d / "api-call-1.txt"));
    // (g) forgetAnswers removes only this song's answers
    const fs::path otherReplies = d / "projects" / projectKey("project-B") / "replies";
    fs::create_directories(otherReplies);
    { std::ofstream(otherReplies / "api-call-9.txt", std::ios::binary) << "other song"; }
    forgetAnswers(d, kProject);
    EXPECT(fs::exists(replies / "call-1.txt") && !fs::exists(replies / (nine.callRecordId + ".used.txt")) && fs::exists(otherReplies / "api-call-9.txt") && fs::exists(d / "projects" / projectKey(kProject) / "calls.jsonl"));  // only api-call-* go
    EXPECT(unusedAnswers(d, kProject).empty());
}

// MG-5231 FR-015 (outside reading, fault 3): a kill between the answer file and its answer line leaves the call open with its
// paid answer on disk. The keyed resend check finds the file and refuses; a `replies` that can't be looked at refuses too.
void resendAfterAnswerFileCase() {
    const fs::path d = freshDir("resend_after_answer_file");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {failReply(FailureKind::Cancelled, "cancelled", 0), okReply("never")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    r->failNextCloseForTest();
    p->during = [&] { r->cancel(); };
    const SendOutcome first = r->send(kProject, kText, mg::ai::SongContent::noSong());
    p->during = nullptr;
    const fs::path project = d / "projects" / projectKey(kProject);
    std::string key;
    for (const auto& l : lines(project / "calls.jsonl"))
        if (l["event"].asString() == "open" && l["id"].asString() == first.callRecordId) key = l["resend_key"].asString();
    EXPECT(!key.empty() && !answerLine(lines(project / "calls.jsonl"), first.callRecordId));
    fs::create_directories(project / "replies");
    { std::ofstream(project / "replies" / (first.callRecordId + ".used.txt"), std::ios::binary) << "paid answer"; }
    const SendOutcome no = r->resend(kProject, first.callRecordId, key, kText, mg::ai::SongContent::noSong());
    EXPECT(!no.providerCalled && p->seen.size() == 1 && no.failureCode == "route.api.resend_answered");
    EXPECT(no.failureText.find("nothing was sent") != std::string::npos);
    // a `replies` that can't be looked at: a refusal too
    fs::remove_all(project / "replies");
    { std::ofstream(project / "replies", std::ios::binary) << "a file in the folder's place"; }
    const SendOutcome unsure = r->resend(kProject, first.callRecordId, key, kText, mg::ai::SongContent::noSong());
    EXPECT(!unsure.providerCalled && p->seen.size() == 1 && unsure.failureCode == "route.api.resend_answers_unreadable");
}

// MG-5231 FR-005 (second look a and the probe gap): an application data folder with a letter outside ASCII ("Müller") works; a
// `replies` folder that exists but where no file can be made (a folder in the probe's place) refuses before anything is sent.
// Letters outside the Windows ANSI code page (CJK on a Western system) still stop the route elsewhere (journal and record
// names use narrow paths): a known limit outside this feature, named in the report.
void answerFolderProbeCase() {
    const fs::path d = pathFromUtf8(pathToUtf8(freshDir("answer_folder_probe")) + "/M\xc3\xbcller");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("answer in a named folder"), okReply("never")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    const SendOutcome one = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(one.ok && one.providerCalled && one.answerStored);
    EXPECT(one.answerStored && readAll(pathFromUtf8(one.answerFile)) == "answer in a named folder");
    const fs::path replies = d / "projects" / projectKey(kProject) / "replies";
    EXPECT(fs::is_directory(replies) && !fs::exists(replies / ".write-check"));  // the probe is gone again
    fs::create_directories(replies / ".write-check" / "inside");  // the folder is there, the probe can't be made
    const SendOutcome two = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!two.providerCalled && p->seen.size() == 1 && two.failureCode == "route.api.answer_folder_unwritable");
    EXPECT(two.failureText.find("nothing was sent") != std::string::npos);
}

// MG-5231 FR-016 (fault 4): the newest applicable answer comes first; a newer refused or cut-off text never hides it.
void unusedAnswersOrderCase() {
    const fs::path d = freshDir("unused_answers_order");
    auto p = std::make_shared<ScriptProvider>();
    StructuredResponse refused = failReply(FailureKind::MalformedResponse, "response.encoding", 0);
    refused.refusedText = "refused words";
    StructuredResponse cut = okReply("half");
    cut.stopReason = StopReason::MaxTokens;
    p->script = {okReply("whole answer"), refused, cut};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    for (int i = 0; i < 3; ++i) (void)r->send(kProject, kText, mg::ai::SongContent::noSong());
    const auto u = unusedAnswers(d, kProject);
    EXPECT(u.size() == 3);
    if (u.size() == 3) {
        EXPECT(u[0].text == "whole answer" && u[0].applicable && u[0].state == "whole");
        EXPECT(u[1].callId == "api-call-3" && !u[1].applicable && u[1].state == "cut_off");
        EXPECT(u[2].callId == "api-call-2" && !u[2].applicable && u[2].state == "refused");
    }
    // a file without an answer line (a kill between the two) can't be told: after the whole one, before refused or cut off,
    // never applicable (second look c)
    const fs::path replies = d / "projects" / projectKey(kProject) / "replies";
    { std::ofstream(replies / "api-call-9.txt", std::ios::binary) << "unknown state"; }
    const auto v = unusedAnswers(d, kProject);
    EXPECT(v.size() == 4);
    if (v.size() == 4) {
        EXPECT(v[0].text == "whole answer" && v[0].applicable);
        EXPECT(v[1].callId == "api-call-9" && !v[1].applicable && v[1].state.empty());
        EXPECT(v[2].callId == "api-call-3" && v[3].callId == "api-call-2");
    }
    // FR-017: a used mark taken back after a failed apply; never over a file that is there
    const std::string nine = pathToUtf8(replies / "api-call-9.txt");
    EXPECT(markAnswerUsed(nine) && unmarkAnswerUsed(usedAnswerFile(nine)) && fs::exists(replies / "api-call-9.txt"));
    EXPECT(markAnswerUsed(nine));
    { std::ofstream(replies / "api-call-9.txt", std::ios::binary) << "another"; }
    EXPECT(!unmarkAnswerUsed(usedAnswerFile(nine)) && !unmarkAnswerUsed(nine));
    // forgetting removes only this route's answer files
    { std::ofstream(replies / "notes.txt", std::ios::binary) << "not an answer"; }
    forgetAnswers(d, kProject);
    EXPECT(fs::exists(replies / "notes.txt") && unusedAnswers(d, kProject).empty());
}

// MG-5231 with MG-5239 and MG-5268: an answer of another, dearer model is refused, and its text is stored exactly as it came, as
// `refused`, before anything is booked. Then the dearer price is booked, with the tokens it reported and also without them.
void otherModelsAnswerStoredCase() {
    for (const bool reported : {true, false}) {
        const fs::path d = freshDir("other_models_answer_stored");
        const fs::path project = d / "projects" / projectKey(kProject);
        const std::string text = "CHART of another model\r\nwith \xc3\xbc \n";
        auto answer = failReply(FailureKind::PolicyRefused, kPinMismatchCode, 200);
        answer.refusedText = text;
        answer.model = "claude-dearer";
        if (reported) answer.usage = okReply("").usage;
        auto p = std::make_shared<ScriptProvider>();
        p->script = {answer};
        Options o = options(d);
        ModelPrice dearer;
        dearer.model = answer.model;
        dearer.inputPerMTok = 20.0;
        dearer.outputPerMTok = 100.0;
        (void)o.prices.set(dearer);
        const auto spent = [&] {
            const auto j = BudgetJournal::readTotalsNoWrite(project / "budget-journal.jsonl");
            EXPECT(j.ok() && j.value().pots.count(kPot) == 1);
            return j.ok() && j.value().pots.count(kPot) == 1 ? j.value().pots.at(kPot).settled : std::int64_t(-1);
        };
        std::string onDiskFirst;
        std::int64_t spentThen = -1;
        o.afterAnswerStoredForTest = [&] {
            onDiskFirst = readAll(project / "replies" / "api-call-1.txt");
            spentThen = spent();
            EXPECT(answerLine(callLines(d), "api-call-1") && !hasClose(callLines(d), "api-call-1"));
        };
        auto r = make(p, o);
        EXPECT(r->grantConsent(kProject).ok());
        const std::int64_t worst = r->preview(kText).value().worstMicros;
        const SendOutcome out = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(onDiskFirst == text && spentThen == 0);
        EXPECT(!out.ok && out.failureCode == kPinMismatchCode && out.reply == text && out.answerStored);
        const auto ls = callLines(d);
        const Json* a = answerLine(ls, "api-call-1");
        EXPECT(a && (*a)["state"].asString() == "refused" && (*a)["sha256"].asString() == sha256Hex(text));
        EXPECT(reported ? spent() == 22000 : spent() > worst);
        const auto waiting = unusedAnswers(d, kProject);
        EXPECT(waiting.size() == 1 && waiting[0].text == text && !waiting[0].applicable);
    }
}

// MG-4105: the studio retires a route session dropped after a network change; a kept preview or Proof E transport that
// still holds it can never send through it again.
void retireCase() {
    const fs::path d = freshDir("retire");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("a"), okReply("b")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    EXPECT(!r->retired());
    EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).ok && p->seen.size() == 1);
    r->retire();
    EXPECT(r->retired());
    for (int i = 0; i < 2; ++i) {  // every later send, not only the next one (a cancel is cleared at each send)
        const SendOutcome o = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(!o.ok && o.outcome == "refused" && o.failureCode == "route.api.retired" && !o.providerCalled);
    }
    EXPECT(p->seen.size() == 1);

    const fs::path d2 = freshDir("retire_during");
    auto p2 = std::make_shared<ScriptProvider>();
    p2->script = {okReply("a"), okReply("b")};
    auto r2 = make(p2, options(d2));
    EXPECT(r2->grantConsent(kProject).ok());
    p2->during = [&] { r2->retire(); };
    const SendOutcome during = r2->send(kProject, kText, mg::ai::SongContent::noSong());  // the answer was complete all the same: paid for, so kept
    EXPECT(during.ok && !during.cancelled && during.reply == "a" && during.outcome == "ok" && p2->seen.size() == 1);
    const SendOutcome after = r2->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(after.failureCode == "route.api.retired" && !after.providerCalled && p2->seen.size() == 1);

    // MG-4227 FR-008: Offline ended the call after it had left: its own words reach the person. Any other end stays a cancel.
    for (const bool byNetworkMode : {true, false}) {
        auto p3 = std::make_shared<ScriptProvider>();
        p3->script = {byNetworkMode ? failReply(FailureKind::Network, "net.uncertain_delivery", 0)
                                    : failReply(FailureKind::Cancelled, "provider.cancelled", 0)};
        auto r3 = make(p3, options(freshDir(byNetworkMode ? "retire_offline" : "retire_cancelled")));
        EXPECT(r3->grantConsent(kProject).ok());
        p3->during = [&] { r3->retire(); };
        const SendOutcome o = r3->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(!o.ok && p3->seen.size() == 1);
        if (byNetworkMode) EXPECT(!o.cancelled && o.failureCode == "net.uncertain_delivery" && !o.failureText.empty());
        else EXPECT(o.cancelled && o.failureCode == "route.api.cancelled");
    }

    // MG-4260 (reader AA 8): retired by a setting, with its reason: the cancelled call is named as that setting, never resent.
    auto p4 = std::make_shared<ScriptProvider>();
    p4->script = {failReply(FailureKind::Cancelled, "provider.cancelled", 0)};
    auto r4 = make(p4, options(freshDir("retire_why")));
    EXPECT(r4->grantConsent(kProject).ok());
    p4->during = [&] { r4->retire("the AI connection was set to Offline"); };
    const SendOutcome stopped = r4->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(stopped.cancelled && stopped.outcome == "cancelled" && stopped.failureCode == "route.api.stopped_by_settings" &&
           stopped.failureText == "the AI connection was set to Offline" && p4->seen.size() == 1);
    EXPECT(r4->send(kProject, kText, mg::ai::SongContent::noSong()).failureCode == "route.api.retired" && p4->seen.size() == 1);

    // MG-4260 FR-032 with MG-4227's watch (converge T065): retired with its reason, and the call ends as a network failure of
    // its own: the setting is named, the transport's words follow, nothing is sent again.
    // [planted: the reason is asked only for a cancelled call -> net.uncertain_delivery]
    auto p6 = std::make_shared<ScriptProvider>();
    p6->script = {failReply(FailureKind::Network, "net.uncertain_delivery", 0)};
    auto r6 = make(p6, options(freshDir("retire_why_network")));
    EXPECT(r6->grantConsent(kProject).ok());
    p6->during = [&] { r6->retire("the AI connection was set to Offline"); };
    const SendOutcome named = r6->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(named.cancelled && named.failureCode == "route.api.stopped_by_settings" &&
           named.failureText.rfind("the AI connection was set to Offline (net.uncertain_delivery", 0) == 0 && p6->seen.size() == 1);
    EXPECT(r6->send(kProject, kText, mg::ai::SongContent::noSong()).failureCode == "route.api.retired" && p6->seen.size() == 1);

    // Merge of MG-4227 and MG-4260 ("Meaning" 1): a changed cap only refuses new sends; the person's Cancel after it, with an
    // answer that came whole, is still a Cancel.
    auto p5 = std::make_shared<ScriptProvider>();
    p5->script = {okReply("whole")};
    auto r5 = make(p5, options(freshDir("cap_then_cancel")));
    EXPECT(r5->grantConsent(kProject).ok());
    p5->during = [&] {
        r5->refuseNewSends();
        r5->cancel();
    };
    const SendOutcome capThenCancel = r5->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(capThenCancel.cancelled && capThenCancel.failureCode == "route.api.cancelled" && p5->seen.size() == 1);
}

// MG-1364 (backlog.cap_0078.ac01): an uncertain call is resent only with its saved key, only while its record is open, and
// only once; each refusal sends nothing; a resend passes consent and the reservation like a first send and is a new call.
void keyedResendCase() {
    const fs::path d = freshDir("keyed_resend");
    auto p = std::make_shared<ScriptProvider>();
    // MG-5231: the first call brings no text (a text would be stored and its answer line would refuse the resend).
    p->script = {failReply(FailureKind::Cancelled, "cancelled", 0), okReply("again"), okReply("answered"), okReply("lost line")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    const fs::path calls = d / "projects" / projectKey(kProject) / "calls.jsonl";
    // The first call stays open and uncertain: cancelled during the send (the cost record holds it as uncertain) and its
    // closing line fails. Reader 5: an answered call whose closing line failed is not uncertain (see below).
    r->failNextCloseForTest();
    p->during = [&] { r->cancel(); };
    const SendOutcome first = r->send(kProject, kText, mg::ai::SongContent::noSong());
    p->during = nullptr;
    EXPECT(first.providerCalled && p->seen.size() == 1);
    std::string key;
    for (const auto& l : lines(calls))
        if (l["event"].asString() == "open" && l["id"].asString() == first.callRecordId) key = l["resend_key"].asString();
    EXPECT(key.size() == 32 && key.find_first_not_of("0123456789abcdef") == std::string::npos);
    EXPECT(readAll(calls).find(key) != std::string::npos && p->seen[0].turns.front().text.find(key) == std::string::npos);
    // No key, a wrong key: refused, nothing sent.
    const SendOutcome noKey = r->resend(kProject, first.callRecordId, "", kText, mg::ai::SongContent::noSong());
    EXPECT(noKey.failureCode == "route.api.resend_no_key" && !noKey.providerCalled && p->seen.size() == 1);
    const SendOutcome wrong = r->resend(kProject, first.callRecordId, std::string(32, '0'), kText, mg::ai::SongContent::noSong());
    EXPECT(wrong.failureCode == "route.api.resend_no_key" && p->seen.size() == 1);
    // A resend without consent gets the consent refusal and keeps the key unused.
    auto other = make(p, options(d, 4'000'000));  // another cap: the song's consent does not cover it
    const SendOutcome noConsent = other->resend(kProject, first.callRecordId, key, kText, mg::ai::SongContent::noSong());
    EXPECT(noConsent.failureCode == "route.api.consent_required" && p->seen.size() == 1);
    // The keyed resend: one request, a resend line before a new open line that names resend_of.
    const SendOutcome again = r->resend(kProject, first.callRecordId, key, kText, mg::ai::SongContent::noSong());
    EXPECT(again.ok && again.providerCalled && p->seen.size() == 2 && again.callRecordId != first.callRecordId);
    int resendAt = -1, openAt = -1, i = 0;
    for (const auto& l : lines(calls)) {
        if (l["event"].asString() == "resend" && l["resend_of"].asString() == first.callRecordId) resendAt = i;
        if (l["event"].asString() == "open" && l["id"].asString() == again.callRecordId && l["resend_of"].asString() == first.callRecordId) openAt = i;
        ++i;
    }
    EXPECT(resendAt >= 0 && openAt == resendAt + 1);
    // The same key again: refused, nothing sent.
    const SendOutcome twice = r->resend(kProject, first.callRecordId, key, kText, mg::ai::SongContent::noSong());
    EXPECT(twice.failureCode == "route.api.resend_used" && !twice.providerCalled && p->seen.size() == 2);
    // A closed (answered) call and an unknown call: not uncertain, nothing sent.
    std::string againKey;
    for (const auto& l : lines(calls))
        if (l["event"].asString() == "open" && l["id"].asString() == again.callRecordId) againKey = l["resend_key"].asString();
    const SendOutcome closed = r->resend(kProject, again.callRecordId, againKey, kText, mg::ai::SongContent::noSong());
    EXPECT(closed.failureCode == "route.api.resend_not_uncertain" && p->seen.size() == 2);
    const SendOutcome unknown = r->resend(kProject, "api-call-999", key, kText, mg::ai::SongContent::noSong());
    EXPECT(unknown.failureCode == "route.api.resend_not_uncertain" && p->seen.size() == 2);
    // Reader 5 (MG-4776 FR-004): an answered call whose closing line failed stays open in calls.jsonl, but the record of its
    // costs shows it charged: no resend, nothing sent.
    {
        const fs::path d5 = freshDir("keyed_resend_answered");
        auto p5 = std::make_shared<ScriptProvider>();
        p5->script = {okReply("answered"), okReply("never")};
        auto r5 = make(p5, options(d5));
        EXPECT(r5->grantConsent(kProject).ok());
        r5->failNextCloseForTest();
        const SendOutcome paid = r5->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(paid.ok && p5->seen.size() == 1);
        // MG-5231: an older copy of calls.jsonl without the answer line, and no answer file: only the cost record shows the end.
        const fs::path calls5 = d5 / "projects" / projectKey(kProject) / "calls.jsonl";
        {
            std::string kept;
            for (const auto& l : lines(calls5))
                if (l["event"].asString() != "answer") kept += l.dump() + "\n";
            std::ofstream(calls5, std::ios::binary | std::ios::trunc) << kept;
            std::error_code ec;
            fs::remove_all(d5 / "projects" / projectKey(kProject) / "replies", ec);
        }
        std::string paidKey;
        for (const auto& l : lines(calls5))
            if (l["event"].asString() == "open" && l["id"].asString() == paid.callRecordId) paidKey = l["resend_key"].asString();
        const SendOutcome no = r5->resend(kProject, paid.callRecordId, paidKey, kText, mg::ai::SongContent::noSong());
        std::printf("resend of an answered call: %s %s\n", no.failureCode.c_str(), no.failureText.c_str());
        EXPECT(!no.ok && !no.providerCalled && no.failureCode == "route.api.resend_not_uncertain" && p5->seen.size() == 1);
        EXPECT(no.failureText.find("the record of this song's costs shows that call " + paid.callRecordId + " ended") != std::string::npos);
    }
    // An open line written before this feature (no resend_key) is never resendable by key.
    const std::string beforeOld = readAll(calls);
    const std::string planted =
        R"({"at":1,"call":77,"event":"open","id":"api-call-77","key_label":"studio","model":"claude-test-model","project":"x","schema":"mg.studio_api_call/1"})"
        "\n";
    std::ofstream(calls, std::ios::binary | std::ios::app) << planted;
    const SendOutcome old = r->resend(kProject, "api-call-77", key, kText, mg::ai::SongContent::noSong());
    EXPECT(old.failureCode == "route.api.resend_no_key" && p->seen.size() == 2);
    EXPECT(readAll(calls) == beforeOld + planted);  // the refused resend wrote nothing
    // The planted line has no `journal`, so it names a call of the shared cost record of earlier versions, which this folder never
    // had: every later send would be refused as limit_unreadable (MG-4833 FR-007). It goes again before the next part.
    std::ofstream(calls, std::ios::binary | std::ios::trunc) << beforeOld;
    // MG-4803 FR-007: answered and booked, but its closing line is lost: not uncertain, so its key pays for nothing again.
    const SendOutcome third = r->send(kProject, kText, mg::ai::SongContent::noSong());
    r->failNextCloseForTest();
    const SendOutcome paid = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(third.ok && paid.providerCalled && p->seen.size() == 4);
    std::string paidKey;
    bool paidClosed = false;
    for (const auto& l : lines(calls)) {
        if (l["id"].asString() != paid.callRecordId) continue;
        if (l["event"].asString() == "open") paidKey = l["resend_key"].asString();
        if (l["event"].asString() == "close") paidClosed = true;
    }
    EXPECT(paidKey.size() == 32 && !paidClosed);
    const SendOutcome paidAgain = r->resend(kProject, paid.callRecordId, paidKey, kText, mg::ai::SongContent::noSong());
    EXPECT(paidAgain.failureCode == "route.api.resend_not_uncertain" && !paidAgain.providerCalled && p->seen.size() == 4);
}

// Lines and files that several cases below plant or count.
void plantJournal(const fs::path& file, std::int64_t micros, bool charged);
void writeLines(const fs::path& file, const std::vector<std::string>& ls, bool tornLast = false) {
    fs::create_directories(file.parent_path());
    std::ofstream out(file, std::ios::binary);
    for (std::size_t i = 0; i < ls.size(); ++i) out << ls[i] << (tornLast && i + 1 == ls.size() ? "" : "\n");
}
std::string openLine(std::int64_t call, std::int64_t at, const std::string& extra = R"(,"worst_micros":11000)") {
    return R"({"schema":"mg.studio_api_call/1","event":"open","call":)" + std::to_string(call) + R"(,"id":"api-call-)" + std::to_string(call) +
           R"(","model":"claude-test-model","key_label":"studio","project":"p","at":)" + std::to_string(at) + extra + "}";
}
std::string closeLine(std::int64_t call) {
    return R"({"schema":"mg.studio_api_call/1","event":"close","call":)" + std::to_string(call) + R"(,"id":"api-call-)" + std::to_string(call) +
           R"(","outcome":"ok"})";
}
std::size_t fileCount(const fs::path& d) {
    std::size_t n = 0;
    std::error_code ec;
    if (fs::exists(d, ec))
        for (auto it = fs::recursive_directory_iterator(d, ec); it != fs::recursive_directory_iterator(); it.increment(ec)) ++n;
    return n;
}

// MG-4776: a damaged line is never passed over: it is named, the next record starts on a line of its own, no call number comes
// twice, and a resend is refused while the line could be about the same call.
void damagedRecordCase() {
    std::printf("case damaged_record\n");
    auto p = std::make_shared<ScriptProvider>();
    const auto start = [&](const std::string& name) {
        const fs::path d = freshDir(name);
        p->script = {okReply("a"), okReply("b"), okReply("c")};
        p->seen.clear();
        return d;
    };
    const auto file = [](const fs::path& d) { return d / "projects" / projectKey(kProject) / "calls.jsonl"; };
    const auto add = [&](const fs::path& d, const std::string& text) { std::ofstream(file(d), std::ios::binary | std::ios::app) << text; };
    const auto held = [](const fs::path& d) {
        auto t = BudgetJournal::readTotalsNoWrite(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");
        return t.ok() ? t.value().global.held + t.value().global.reserved : INT64_C(-1);
    };
    // One open (uncertain) call and its key; the resend that is recorded for it.
    std::string id, key;
    const auto openOne = [&](const std::shared_ptr<ApiVerbRoute>& r, const fs::path& d) {
        // Uncertain in both records: cancelled during the send (the cost record holds it as uncertain), its closing line fails.
        r->failNextCloseForTest();
        // MG-5231: no text came (a text that came is stored and answered, so it could never be resent)
        if (!p->script.empty()) p->script.front() = failReply(FailureKind::Cancelled, "cancelled", 0);
        p->during = [&] { r->cancel(); };
        id = r->send(kProject, kText, mg::ai::SongContent::noSong()).callRecordId;
        p->during = nullptr;
        std::istringstream in(readAll(file(d)));
        for (std::string line; std::getline(in, line);)
            if (auto l = Json::parse(line); l.ok() && l.value()["event"].asString() == "open" && l.value()["id"].asString() == id)
                key = l.value()["resend_key"].asString();
        return key.size() == 32;
    };
    const auto resendLine = [&] {
        return R"({"at":5000,"call":2,"event":"resend","id":"api-call-2","resend_of":")" + id + R"(","schema":"mg.studio_api_call/1"})";
    };
    {
        // The resend line cut off at every byte: named, refused, nothing sent. The whole line without its end counts as a resend.
        const fs::path d = start("damaged_resend");
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok() && openOne(r, d));
        const std::string before = readAll(file(d)), line = resendLine();
        const std::int64_t heldBefore = held(d);
        for (std::size_t n = 1; n <= line.size(); ++n) {
            std::ofstream(file(d), std::ios::binary | std::ios::trunc) << before << line.substr(0, n);
            const SendOutcome o = r->resend(kProject, id, key, kText, mg::ai::SongContent::noSong());
            EXPECT(!o.providerCalled && o.failureCode == (n == line.size() ? "route.api.resend_used" : "route.api.resend_record_damaged"));
            const OpenCallsRead read = openCallsOf(d, kProject);
            EXPECT(read.calls.size() == 1 && read.answersNotKept.empty() && read.damagedLines == (n == line.size() ? std::vector<std::size_t>{} : std::vector<std::size_t>{2}));
        }
        EXPECT(p->seen.size() == 1 && held(d) == heldBefore);  // nothing more sent or held
        // A new send after the half line: its records can be read, the half line stays, and its number isn't taken again.
        const std::string half = line.substr(0, line.size() - 5);
        std::ofstream(file(d), std::ios::binary | std::ios::trunc) << before << half;
        const SendOutcome next = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(next.ok && next.callRecordId == "api-call-3");
        const std::string whole = readAll(file(d));
        EXPECT(whole.rfind(before + half + "\n{", 0) == 0);
        const std::size_t files = fileCount(d);
        const OpenCallsRead read = openCallsOf(d, kProject);
        EXPECT(readAll(file(d)) == whole && fileCount(d) == files);  // reading changes and creates nothing
        // Join of gate 13: the answer of api-call-3 is in its file (MG-5231), so it isn't named as not kept.
        EXPECT(read.calls.size() == 1 && read.calls[0].id == id && read.answersNotKept.empty() && read.damagedLines == std::vector<std::size_t>{2});
        EXPECT(reopenNoticeText(read).find("Line 2 of this song's record of Claude API requests is damaged. Requests may be missing here.") != std::string::npos);
        // The damaged line is no longer the last one: the resend is still refused, and the message names the line.
        const SendOutcome still = r->resend(kProject, id, key, kText, mg::ai::SongContent::noSong());
        EXPECT(still.failureCode == "route.api.resend_record_damaged" && still.failureText.find("line 2 ") != std::string::npos && p->seen.size() == 2);
    }
    {
        // Damage before the call's open line can't be about it: the resend goes. The damaged open line of a call: refused.
        const fs::path d = start("damaged_before");
        p->script.push_back(okReply("d"));  // four sends below
        plantJournal(d / "budget-journal.jsonl", 1000, true);  // call 41 was booked by an earlier version; without its record MG-4833 asks
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        add(d, openLine(41, 1000).substr(0, 70) + "\n");
        EXPECT(openOne(r, d) && id == "api-call-42");
        const SendOutcome lost = r->resend(kProject, "api-call-41", key, kText, mg::ai::SongContent::noSong());
        EXPECT(lost.failureCode == "route.api.resend_record_damaged" && p->seen.size() == 1);
        EXPECT(r->resend(kProject, id, key, kText, mg::ai::SongContent::noSong()).ok && p->seen.size() == 2);
        // A whole line of another kind is damage too: it can't be told what it was.
        add(d, "{}\n[1]\n");
        EXPECT(openCallsOf(d, kProject).damagedLines.size() == 3);
        // An event word or a schema number that this version doesn't know comes from a newer version: no damage, named on its own.
        // It may still be about this call, so the resend is refused.
        EXPECT(openOne(r, d));
        std::string odd = resendLine();
        odd.replace(odd.find("\"resend\""), 8, "\"resent\"");
        add(d, odd + "\n");
        const std::size_t sent = p->seen.size();
        const SendOutcome no = r->resend(kProject, id, key, kText, mg::ai::SongContent::noSong());
        EXPECT(no.failureCode == "route.api.resend_record_newer" && p->seen.size() == sent);
        EXPECT(no.failureText.find("was written by a newer version of the studio") != std::string::npos);
        add(d, R"({"call":3,"event":"open","schema":"mg.studio_api_call/2"})" "\n");
        const OpenCallsRead newer = openCallsOf(d, kProject);
        EXPECT(newer.damagedLines.size() == 3 && newer.newerLines.size() == 2);
        // The notice and the refusal hold no key, no folder and no word of the request.
        for (const std::string& text : {reopenNoticeText(openCallsOf(d, kProject)), damagedLinesText({2}), no.failureText})
            for (const std::string& secret : {key, std::string(kKeyText), std::string(kText), d.filename().string(), std::string("resent")})
                EXPECT(!secret.empty() && text.find(secret) == std::string::npos);
        EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).ok);  // a damaged line never stops a new send
    }
    {
        // Unreadable record (ruling 294): a folder stands in the record's place, of this song and then of another one. A new send
        // is refused, nothing is reserved or sent, and nothing there is changed; when it can be read again, the send goes.
        const fs::path d = start("unreadable_record");
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok() && r->send(kProject, kText, mg::ai::SongContent::noSong()).ok);
        const std::int64_t before = held(d);
        std::error_code ec;
        for (const bool own : {true, false}) {
            const fs::path record = own ? file(d) : d / "projects" / projectKey("old-project") / "calls.jsonl", aside = d / "aside.jsonl";
            if (own) fs::rename(record, aside, ec);
            else plantJournal(record.parent_path() / "budget-journal.jsonl", 1000, true);  // its costs are there: only the list can't be read
            fs::create_directories(record, ec);
            noteSongTitle(d, own ? std::string(kProject) : "old-project", own ? "Night Train" : "My old song");
            const std::size_t sent = p->seen.size();
            EXPECT(!r->costRecordProblem(kProject));  // MG-4833: every cost record counts, so nobody is asked to start a new one
            const SendOutcome no = r->send(kProject, kText, mg::ai::SongContent::noSong());
            EXPECT(!no.ok && !no.providerCalled && no.failureCode == "route.api.record_unreadable" && p->seen.size() == sent);
            // The message names the song and the file, and says what the person can do.
            EXPECT(no.failureText.find(own ? "of this song (\"Night Train\") can't be read" : "of the song \"My old song\" can't be read") != std::string::npos);
            EXPECT(no.failureText.find(mg::pathToUtf8(record)) != std::string::npos && no.failureText.find("move the file to another folder") != std::string::npos);
            EXPECT(no.failureText.find(kKeyText) == std::string::npos && no.failureText.find(kText) == std::string::npos);
            EXPECT(held(d) == before && fs::is_directory(record, ec));
            if (!own) {  // a song of an earlier version, whose name isn't known
                fs::remove(record.parent_path() / "song.json", ec);
                const SendOutcome unnamed = r->send(kProject, kText, mg::ai::SongContent::noSong());
                EXPECT(!unnamed.providerCalled && unnamed.failureText.find("of another song (its name isn't recorded) can't be read") != std::string::npos);
                EXPECT(unnamed.failureText.find(mg::pathToUtf8(record)) != std::string::npos);
            }
            fs::remove(record, ec);  // the way on that the message names: the file is moved away
            if (own) fs::rename(aside, record, ec);
            p->script = {okReply("c")};
            EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).ok);
        }
    }
    {
        // Ruling 367: the record is gone, but the budget journal holds a charge or a reservation: named, nothing sent or reserved.
        for (const bool uncertain : {false, true}) {
            const fs::path d = start(uncertain ? "record_missing_uncertain" : "record_missing_charged");
            if (uncertain) p->script = {failReply(FailureKind::ServerError, "http.500", 500), okReply("b")};
            auto r = make(p, options(d));
            EXPECT(r->grantConsent(kProject).ok());
            EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).ok != uncertain);
            const std::string costs = readAll(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");
            std::error_code ec;
            fs::remove(file(d), ec);
            const std::size_t files = fileCount(d);
            const SendOutcome no = r->send(kProject, kText, mg::ai::SongContent::noSong());
            EXPECT(!no.ok && !no.providerCalled && no.failureCode == "route.api.record_missing" && p->seen.size() == 1);
            EXPECT(no.failureText.find(mg::pathToUtf8(file(d))) != std::string::npos && no.failureText.find("make an empty file with this name") != std::string::npos);
            EXPECT(reopenNoticeText(openCallsOf(d, kProject)).find(no.failureText) != std::string::npos);
            EXPECT(fileCount(d) == files && readAll(d / "projects" / projectKey(kProject) / "budget-journal.jsonl") == costs);
            // Another song goes on; this one after the person's decision.
            EXPECT(r->grantConsent("project-B").ok() && openCallsOf(d, "project-B").missingRecord.empty());
            std::ofstream(file(d), std::ios::binary);
            EXPECT(openCallsOf(d, kProject).missingRecord.empty());
            // RECHECK f 5: the number the cost record names is never given again.
            const SendOutcome next = r->send(kProject, kText, mg::ai::SongContent::noSong());
            EXPECT(next.ok && p->seen.size() == 2 && next.callRecordId == "api-call-2");
        }
        // RECHECK c 3: the record is gone and the budget journal is unreadable ("{}") or its reserve line is cut in half:
        // the notice says so and nothing is sent.
        for (const bool cut : {false, true}) {
            const fs::path d = start(cut ? "record_missing_cut_line" : "record_missing_bad_costs");
            p->script = {okReply("a"), okReply("b")};
            auto r = make(p, options(d));
            EXPECT(r->grantConsent(kProject).ok() && r->send(kProject, kText, mg::ai::SongContent::noSong()).ok);
            const std::size_t sent = p->seen.size();
            const fs::path journal = d / "projects" / projectKey(kProject) / "budget-journal.jsonl";
            std::error_code ec;
            fs::remove(file(d), ec);
            if (cut) {
                const std::string all = readAll(journal);
                const std::size_t at = all.find("\n");
                std::ofstream(journal, std::ios::binary | std::ios::trunc) << all.substr(0, at == std::string::npos ? all.size() / 2 : at + 1 + (all.size() - at - 1) / 2);
            } else {
                std::ofstream(journal, std::ios::binary | std::ios::trunc) << "{}";
            }
            const std::string notice = reopenNoticeText(openCallsOf(d, kProject));
            std::printf("missing record, %s: %s\n", cut ? "cut line" : "bad costs", notice.c_str());
            EXPECT(notice.find("the record of its costs is damaged or can't be read, so earlier requests can't be checked.") != std::string::npos);
            const SendOutcome no = r->send(kProject, kText, mg::ai::SongContent::noSong());
            EXPECT(!no.ok && !no.providerCalled && no.failureCode == "route.api.record_missing" && p->seen.size() == sent);
            EXPECT(no.failureText.find("if it can't be read, put it back from a backup too. An older copy leaves out later costs; compare it with your Claude account. Once it can be read, the studio can send again") != std::string::npos);
        }
        // Ruling 451 (MG-4776 FR-016): the record is emptied, not removed, and the cost record has a cut line: an empty file
        // alone doesn't let the song send; the notice and the refusal say the cost record must be put back.
        {
            const fs::path d = start("record_empty_cut_line");
            p->script = {okReply("a"), okReply("b")};
            auto r = make(p, options(d));
            EXPECT(r->grantConsent(kProject).ok() && r->send(kProject, kText, mg::ai::SongContent::noSong()).ok);
            const std::size_t sent = p->seen.size();
            const fs::path journal = d / "projects" / projectKey(kProject) / "budget-journal.jsonl";
            std::ofstream(file(d), std::ios::binary | std::ios::trunc).flush();
            const std::string all = readAll(journal);
            const std::size_t at = all.find("\n");
            std::ofstream(journal, std::ios::binary | std::ios::trunc) << all.substr(0, at == std::string::npos ? all.size() / 2 : at + 1 + (all.size() - at - 1) / 2);
            const OpenCallsRead er = openCallsOf(d, kProject);
            std::printf("empty record, cut line: %s\n", reopenNoticeText(er).c_str());
            EXPECT(er.missingRecordEmpty && er.missingRecordCostUnreadable);
            EXPECT(reopenNoticeText(er).find("This song's record of Claude API requests is empty, and the record of its costs is damaged or can't be read") != std::string::npos);
            const SendOutcome no = r->send(kProject, kText, mg::ai::SongContent::noSong());
            EXPECT(!no.ok && !no.providerCalled && no.failureCode == "route.api.record_missing" && p->seen.size() == sent);
            EXPECT(no.failureText.find("Once it can be read, the studio can send again.") != std::string::npos &&
                   no.failureText.find("make an empty one") == std::string::npos);
        }
        // A first send: the record is there before the reservation is made.
        const fs::path d = start("record_before_reservation");
        auto o = options(d);
        bool there = false;
        o.afterReservationForTest = [&] { there = fs::exists(file(d)); };
        auto r = make(p, o);
        EXPECT(r->grantConsent(kProject).ok() && r->send(kProject, kText, mg::ai::SongContent::noSong()).ok && there);
    }
    {
        // The title beside a record: never one that looks like an access key, and gone when the record is gone or on request.
        const fs::path d = start("song_title"), projects = d / "projects";
        const auto title = [&](const std::string& project) { return readAll(projects / projectKey(project) / "song.json"); };
        noteSongTitle(d, "one", "Night Train");
        EXPECT(title("one").find("Night Train") != std::string::npos);
        std::ofstream(projects / projectKey("one") / "calls.jsonl", std::ios::binary) << "{}\n";
        noteSongTitle(d, "two", "sk-ant-" + std::string("api03-") + "INVENTEDinvented0123456789");
        EXPECT(title("two").empty() && !title("one").empty());
        noteSongTitle(d, "one", "sk-ant-" + std::string("api03-") + "INVENTEDinvented0123456789");  // a title is changed to a key
        EXPECT(title("one").empty());
        noteSongTitle(d, "one", "Night Train");
        std::error_code ec;
        fs::remove(projects / projectKey("one") / "calls.jsonl", ec);
        noteSongTitle(d, "two", "Second song");
        EXPECT(title("one").empty() && title("two").find("Second song") != std::string::npos);
        forgetSongTitle(d, "two");
        EXPECT(title("two").empty());
    }
    {
        // MG-4803's answer line is a record like the others: a healthy song isn't called damaged, and an answered call isn't resent.
        const fs::path d = start("answer_line");
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok() && openOne(r, d));
        add(d, R"({"at":5000,"call":)" + id.substr(9) + R"(,"event":"answer","id":")" + id + R"(","schema":"mg.studio_api_call/1","way":"in_song"})" "\n");
        const OpenCallsRead read = openCallsOf(d, kProject);
        // Join of gate 13: the line says how the answer was kept; the call stays listed until its closing line (MG-5231), its
        // amount still held.
        EXPECT(read.damagedLines.empty() && read.newerLines.empty() && read.calls.size() == 1 && read.answersNotKept.empty());
        const std::size_t sent = p->seen.size();
        EXPECT(r->resend(kProject, id, key, kText, mg::ai::SongContent::noSong()).failureCode == "route.api.resend_not_uncertain" && p->seen.size() == sent);
    }
    {
        // Written before this feature: a second open line right behind a cut-off one. One damaged line, two requests hidden.
        const fs::path d = start("two_in_one_line");
        const std::string cut = openLine(41, 1000);
        plantJournal(d / "budget-journal.jsonl", 1000, true);  // the record that these requests were booked in (MG-4833)
        writeLines(file(d), {cut.substr(0, cut.size() - 9) + openLine(42, 2000)});
        const OpenCallsRead read = openCallsOf(d, kProject);
        EXPECT(read.calls.empty() && read.damagedLines == std::vector<std::size_t>{1});
        EXPECT(reopenNoticeText(read).find("is damaged. Requests may be missing here. Check your Claude account") != std::string::npos);
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        for (const char* lost : {"api-call-41", "api-call-42"})
            EXPECT(r->resend(kProject, lost, "k", kText, mg::ai::SongContent::noSong()).failureCode == "route.api.resend_record_damaged");
        const SendOutcome next = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(next.ok && next.callRecordId == "api-call-43");
    }
    {
        // Another window uses the key between this window's first check and its record: refused, the reservation let go.
        const fs::path d = start("resend_elsewhere");
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok() && openOne(r, d));
        const std::int64_t heldBefore = held(d);
        auto o = options(d);
        o.afterLimitSumForTest = [&] { add(d, resendLine() + "\n"); };
        const SendOutcome late = make(p, o)->resend(kProject, id, key, kText, mg::ai::SongContent::noSong());
        EXPECT(late.failureCode == "route.api.resend_used" && !late.providerCalled && p->seen.size() == 1 && held(d) == heldBefore);
    }
    {
        // The limit lock is held until the open line is written: while the record is in use elsewhere, no other window gets in.
        const fs::path d = start("lock_until_open_line");
        auto o = options(d);
        std::atomic<int> stage{0};
        bool freeWhileWaiting = true;
        std::thread holder;
        o.afterReservationForTest = [&] {
            holder = std::thread([&] {
                platform::NamedProcessLock log(mg::recordLockName(file(d)));
                stage = log.acquire(true) ? 1 : 2;
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                platform::NamedProcessLock limit(limitLockName(d));
                freeWhileWaiting = limit.acquire(false);
            });
            while (stage == 0) std::this_thread::sleep_for(std::chrono::milliseconds(2));
        };
        auto r = make(p, o);
        EXPECT(r->grantConsent(kProject).ok());
        EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).ok);
        if (holder.joinable()) holder.join();
        EXPECT(stage == 1 && !freeWhileWaiting);
    }
}

// MG-4337 T003, T006: whose consent counts, and whose key goes with the request. The accounts and keys are invented.
// MG-5429: by what a page and a song recognise the account that pays.
void accountMarkCase() {
    const PayingAccount ana{"ana@example.com", "invented-key-one"}, bob{"bob@example.com", "invented-key-one"}, newKey{"ana@example.com", "invented-key-two"};
    const ShownAccount shown = shownAccount(ana);
    EXPECT(shown.name == ana.name && shown.mark.size() == 97);
    EXPECT(shown.mark.find(ana.key) == std::string::npos && shown.mark.find("ana") == std::string::npos);
    EXPECT(sameAccount(shown.mark, ana) && !sameAccount(shown.mark, bob) && !sameAccount(shown.mark, newKey));
    EXPECT(shownAccount(ana).mark != shown.mark);  // a salt of its own each time
    const PayingAccount none{"ana@example.com", ""};
    EXPECT(shownAccount(none).mark.empty() && !sameAccount("", ana) && !sameAccount("", none) && !sameAccount(shown.mark, none));
}

void accountCase() {
    accountMarkCase();
    const fs::path d = freshDir("account");
    const fs::path file = d / "projects" / projectKey(kProject) / "consent.json";
    const auto stored = [&] { return Json::parse(readAll(file)).value(); };
    const auto store = [&](const Json& c) { std::ofstream(file, std::ios::binary | std::ios::trunc) << c.dump(); };
    const PayingAccount ana{"ana@example.com", std::string("invented-key-") + std::string(20, 'A')};
    const PayingAccount bob{"bob@example.com", std::string("invented-key-") + std::string(20, 'B')};
    PayingAccount now = ana;
    std::function<void()> afterRead;  // runs once, after the account was read
    auto held = std::make_shared<SendKey>();
    auto o = options(d);
    o.sendKey = held;
    o.account = [&] {
        const PayingAccount a = now;
        if (const auto f = std::exchange(afterRead, {})) f();
        return a;
    };
    auto p = std::make_shared<ScriptProvider>();
    std::vector<std::string> keys;
    p->during = [&] { keys.push_back(held->key().value_or("none")); };
    p->script = std::vector<StructuredResponse>(9, okReply("x"));
    auto r = make(p, o);
    const auto send = [&] { return r->send(kProject, kText, SongContent::noSong()); };

    EXPECT(send().failureCode == "route.api.consent_required");
    EXPECT(r->grantConsent(kProject).ok() && r->consentCovers(kProject));
    EXPECT(send().ok && keys == std::vector<std::string>{ana.key} && !held->key());
    const Json yes = stored();
    EXPECT(yes["account_salt"].asString().size() == 32 && yes["account_sha256"].asString().size() == 64);
    EXPECT(yes["key_label"].asString() == "studio");
    for (const PayingAccount& other : {bob, PayingAccount{ana.name, bob.key}, PayingAccount{bob.name, ana.key}}) {
        now = other;
        EXPECT(!r->consentCovers(kProject) && send().failureCode == "route.api.consent_required");
    }
    now = ana;
    EXPECT(r->consentCovers(kProject) && make(p, o)->consentCovers(kProject));

    // MG-4440: the song was stored under another id: the yes goes with it, with its account, and the first id has none.
    // Planted faults: the consent is copied; the account fields are left out.
    EXPECT(moveConsent(d, {}, kProject, "stored-song").ok());
    EXPECT(r->consentCovers("stored-song") && !r->consentCovers(kProject));
    now = bob;
    EXPECT(!r->consentCovers("stored-song"));
    now = ana;
    EXPECT(moveConsent(d, {}, kProject, "second-song").ok() && !r->consentCovers("second-song"));  // nothing is left to move
    EXPECT(moveConsent(d, {}, "stored-song", kProject).ok() && r->consentCovers(kProject));
    {  // A5: another program holds the file (on Windows it can't be moved or removed then): the window's next song asks all the same
        std::ifstream holds(file, std::ios::binary);
        const bool moved = moveConsent(d, {}, kProject, "held-song").ok();
#ifdef _WIN32
        EXPECT(!moved && fs::exists(file));
#endif
        EXPECT(!r->consentCovers(kProject) && !make(p, o)->consentCovers(kProject) && r->consentCovers("held-song") == moved);
        EXPECT(send().failureCode == "route.api.consent_required" && countConsents(d, {}) == std::optional<int>(moved ? 1 : 0));
    }
    EXPECT(r->grantConsent(kProject).ok() && r->consentCovers(kProject));  // a new yes counts

    // One field alone, or none: no consent for a real key. A stand-in without a key counts only a consent without an account.
    for (const char* missing : {"account_salt", "account_sha256"}) {
        Json c = Json::object();
        for (const auto& [k, v] : yes.asObject())
            if (k != missing) c[k] = v;
        store(c);
        // MG-4337: an earlier consent is asked again. It is only read: its bytes stay, and no file is added, changed or removed.
        const fs::path common = d.parent_path() / "consent-store.json";
        const std::string bytes = readAll(file), general = readAll(common);
        const std::size_t files = fileCount(d);
        EXPECT(!r->consentCovers(kProject) && !make(p, options(d))->consentCovers(kProject));
        EXPECT(send().failureCode == "route.api.consent_required");
        EXPECT(readAll(file) == bytes && readAll(common) == general && fileCount(d) == files);
    }
    store(yes);
    EXPECT(!make(p, options(d))->consentCovers(kProject));
    auto standIn = make(p, options(d));
    EXPECT(standIn->grantConsent(kProject).ok() && standIn->consentCovers(kProject));
    EXPECT(stored()["account_salt"].isNull() && stored()["account_sha256"].isNull());
    EXPECT(!r->consentCovers(kProject));

    // A new yes has a new salt, so equal accounts don't show.
    EXPECT(r->grantConsent(kProject).ok());
    EXPECT(stored()["account_salt"].asString() != yes["account_salt"].asString() && stored()["account_sha256"].asString() != yes["account_sha256"].asString());

    // The account changes between the check and the send, or it isn't the one that was asked about: nothing goes out or is noted.
    const std::size_t sent = p->seen.size();
    const std::string calls = readAll(file.parent_path() / "calls.jsonl"), journal = readAll(file.parent_path() / "budget-journal.jsonl");
    EXPECT(!calls.empty() && !journal.empty());
    afterRead = [&] { now = bob; };
    const SendOutcome changed = send();
    EXPECT(changed.failureCode == "route.api.account_changed" && !changed.providerCalled && changed.callRecordId.empty());
    now = bob;
    EXPECT(r->grantConsent(kProject, bob).ok());
    EXPECT(r->send(kProject, kText, SongContent::noSong(), Payer{ana}).failureCode == "route.api.account_changed");
    now = PayingAccount{};
    EXPECT(send().failureCode == "claude.credential_missing" && !r->grantConsent(kProject).ok());
    EXPECT(p->seen.size() == sent && !held->key());
    EXPECT(readAll(file.parent_path() / "calls.jsonl") == calls && readAll(file.parent_path() / "budget-journal.jsonl") == journal);

    // The key that was compared is the one that goes, also when the choice changes in the last moment.
    now = bob;
    p->during = [&] {
        now = ana;
        keys.push_back(held->key().value_or("none"));
    };
    EXPECT(send().ok && keys.back() == bob.key && !held->key());

    // Only the question names the account. No file holds a name or a key.
    Preview shown = r->preview(kText).value();
    const std::string before = consentText(shown, "s");
    shown.accountName = ana.name;
    std::string expected = before;
    const std::string label = "Key: studio\n";
    EXPECT(expected.find(label) != std::string::npos);
    expected.replace(expected.find(label), label.size(), "Key: " + ana.name + "\n");
    EXPECT(consentText(shown, "s") == expected);
    for (const auto& e : fs::recursive_directory_iterator(d)) {
        if (!e.is_regular_file()) continue;
        const std::string text = readAll(e.path());
        for (const auto& a : {ana, bob}) EXPECT(text.find(a.name) == std::string::npos && text.find(a.key) == std::string::npos);
    }
}

void poolCase() {
    Json api = Json::object();
    api["schema"] = kCallSchema;
    api["arm"] = "api/create-v1/claude-test-model";
    Json api2 = api;
    Json cli = Json::object();
    cli["schema"] = "mg.studio_cli_call/1";
    auto mixed = checkArmsNotPooled({api, cli});
    EXPECT(!mixed.ok() && mixed.error().code == "gen.arms_mixed");
    EXPECT(checkArmsNotPooled({api, api2}).ok());
    EXPECT(checkArmsNotPooled({}).ok());
    EXPECT(armLabel("cli", "create-v1", "m") != armLabel("api", "create-v1", "m"));
}

// ---- MG-4716: open paid calls shown at reopen, per-project journals, the limit over every journal -------------------

void openCallsOfCase() {
    std::printf("case open_calls_of\n");
    const fs::path d = freshDir("open_calls_of");
    // 2026-12-25 06:40 UTC = 1798180800000 ms
    const std::int64_t t0 = INT64_C(1798180800000);
    writeLines(d / "projects" / projectKey(kProject) / "calls.jsonl",
               {openLine(3, t0 + 60000, R"(,"worst_micros":250000,"mock":true,"journal":"project")"), openLine(1, t0), closeLine(1), openLine(2, t0, ""),
                R"({"schema":"mg.studio_api_call/1","event":"op)"},
               true);
    writeLines(d / "projects" / projectKey("project-B") / "calls.jsonl", {openLine(9, t0 - 1)});
    const std::size_t files = fileCount(d);
    const OpenCallsRead r = openCallsOf(d, kProject);
    EXPECT(r.calls.size() == 2 && r.damagedLines == std::vector<std::size_t>{5} && !r.folderUnreadable);
    if (r.calls.size() == 2) {
        EXPECT(r.calls[0].call == 2 && r.calls[0].worstMicros == -1 && !r.calls[0].mock && r.calls[0].journal.empty());
        EXPECT(r.calls[1].call == 3 && r.calls[1].worstMicros == 250000 && r.calls[1].mock && r.calls[1].journal == "project");
        EXPECT(r.calls[0].model == "claude-test-model" && r.calls[0].keyLabel == "studio" && r.calls[0].at == t0);
    }
    EXPECT(fileCount(d) == files);  // nothing written or created
    // A missing folder: empty, and no folder is made.
    const fs::path none = d / "no-such-claude-api";
    const OpenCallsRead e = openCallsOf(none, kProject);
    EXPECT(e.calls.empty() && e.damagedLines.empty() && !e.folderUnreadable && !fs::exists(none));
    EXPECT(reopenNoticeText(e).empty());
    // 25 open lines: all returned oldest first (the notice lists 20).
    const fs::path many = freshDir("open_calls_of_many");
    std::vector<std::string> ls;
    for (int i = 25; i >= 1; --i) ls.push_back(openLine(i, t0 + i * 60000));
    writeLines(many / "projects" / projectKey(kProject) / "calls.jsonl", ls);
    const OpenCallsRead m = openCallsOf(many, kProject);
    EXPECT(m.calls.size() == 25 && m.calls.front().call == 1 && m.calls.back().call == 25);
    // A calls.jsonl that cannot be read as a file: the folder is reported unreadable.
    const fs::path bad = freshDir("open_calls_of_unreadable");
    fs::create_directories(bad / "projects" / projectKey(kProject) / "calls.jsonl");
    EXPECT(openCallsOf(bad, kProject).folderUnreadable);
}

const std::string kTitle = "Claude API requests whose record wasn't closed";  // ruling 329
// Ruling 377 (fourth revision): one held sentence for every window.
const std::string kHeldFirst = "These requests for this song were started, and nothing shows how they ended. The studio may have stopped while they were being sent, they may still be running in this or another window, or their end couldn't be saved.";
const std::string kHeldHead =
    kHeldFirst + " They may have been charged. Their reserved amount still counts against your cost limit. The studio did not "
    "send them again and will not send them again by itself.";
const std::string kHeldHeadMock =
    kHeldFirst + " Their reserved amount still counts against your cost limit. The studio did not send them again and will not "
    "send them again by itself.";
const std::string kUnknownHead =
    "These requests ended with no known outcome, and their record was not closed. They may have been charged. Their reserved "
    "amount still counts against your cost limit. The studio did not send them again and will not send them again by itself.";
const std::string kBookedHeadMock = "These requests were answered and booked, but their record was not closed. No amount is held for them.";
const std::string kBookedHead = kBookedHeadMock + " Their cost counts against your cost limit.";  // RECHECK c 11
const std::string kNoChargeHead = "These requests ended without a charge, but their record was not closed. No amount is held for them.";
const std::string kNoticeHead = kTitle + "\n\n" + kHeldHead;
// MG-4716 ruling 329 (third revision): another window holds the song; a reservation in no journal; a journal that can't be read.
const std::string kNotInRecordHead =
    "These requests are not in the spending record. They may have been charged. The spending record has no entry of their own for "
    "them, so their cost may not count against your cost limit. The studio did not send them again and will not send them again by itself.";
const std::string kRecordUnreadableHead =
    "The spending record can't be read. No request is sent through the Claude API from the AI verbs until it can. Close other "
    "programs that use it, or put it back from a backup. An older copy leaves out later costs; compare it with your Claude account. They may have been charged. The studio did not send them again and will not send them again by itself.";
// RECHECK small 1: an entry beside a damaged line of the spending record.
const std::string kEntryDamagedHead =
    "These requests' entries in the spending record can't be read. They may have been charged. An amount may still count against "
    "your cost limit. The studio did not send them again and will not send them again by itself.";

void reopenNoticeTextCase() {
    std::printf("case reopen_notice_text\n");
    const std::int64_t t0 = INT64_C(1798180800000);  // 2026-12-25 06:40 UTC
    OpenCallsRead one;
    one.calls.push_back(OpenCall{"api-call-1", 1, "p", "claude-test-model", "studio", t0, 11000, false, ""});
    EXPECT(reopenNoticeText(one) == kNoticeHead + "\n\n2026-12-25 06:40 UTC - claude-test-model (key studio), reserved 0.0110 USD");
    OpenCallsRead mock;
    mock.calls.push_back(OpenCall{"api-call-2", 2, "p", "claude-test-model", "studio", t0 + 59999, 250000, true, "project"});
    EXPECT(reopenNoticeText(mock) == kTitle + "\n\n" + kHeldHeadMock + "\n\n2026-12-25 06:40 UTC - claude-test-model (key studio), reserved 0.2500 USD, mock, never charged");
    OpenCallsRead unknown;
    unknown.calls.push_back(OpenCall{"api-call-3", 3, "p", "claude-test-model", "studio", t0, -1, false, ""});
    EXPECT(reopenNoticeText(unknown) == kNoticeHead + "\n\n2026-12-25 06:40 UTC - claude-test-model (key studio), reserved amount unknown");
    OpenCallsRead many;
    for (int i = 0; i < 25; ++i) many.calls.push_back(OpenCall{"api-call", i + 1, "p", "m", "studio", t0 + i * 60000, 1000000, false, ""});
    const std::string t = reopenNoticeText(many);
    std::size_t listed = 0;
    for (std::size_t at = t.find(" UTC - "); at != std::string::npos; at = t.find(" UTC - ", at + 1)) ++listed;
    EXPECT(listed == 20);
    // RECHECK c 4: the newest 20, newest first, then the group's older count.
    EXPECT(t.find("2026-12-25 07:04 UTC - m (key studio), reserved 1.0000 USD\n2026-12-25 07:03 UTC") != std::string::npos);
    EXPECT(t.find("2026-12-25 06:45 UTC") != std::string::npos && t.find("2026-12-25 06:44 UTC") == std::string::npos);
    EXPECT(t.size() >= 17 && t.substr(t.size() - 17) == "\nand 5 older ones");
    OpenCallsRead torn = one;
    torn.damagedLines = {4};
    const std::string rest = " Requests may be missing here. Check your Claude account before you send anything again.";
    const std::string oneDamaged = "Line 4 of this song's record of Claude API requests is damaged." + rest;
    EXPECT(reopenNoticeText(torn) == reopenNoticeText(one) + "\n\n" + oneDamaged);
    OpenCallsRead onlyTorn;
    onlyTorn.damagedLines = {4, 9};
    EXPECT(reopenNoticeText(onlyTorn) == kTitle + "\n\nLines 4 and 9 of this song's record of Claude API requests are damaged." + rest);
    EXPECT(damagedLinesText({}).empty() && damagedLinesText({1, 2, 3}).rfind("Lines 1, 2 and 3 of", 0) == 0);
    EXPECT(damagedLinesText({1, 2, 3, 4, 5, 6, 7}).rfind("Lines 1, 2, 3, 4, 5 and 2 more of", 0) == 0);
    OpenCallsRead newer;
    newer.newerLines = {4};
    EXPECT(reopenNoticeText(newer) == kTitle + "\n\nLine 4 of this song's record of Claude API requests was written by a newer version of the studio."
                                               " This version can't show it; open the song in the newer version to see the whole record.");
    newer.damagedLines = {2};
    newer.newerLines = {4, 9};
    EXPECT(reopenNoticeText(newer) == kTitle + "\n\nLine 2 of this song's record of Claude API requests is damaged." + rest + "\n" + newerLinesText({4, 9}));
    EXPECT(newerLinesText({}).empty() && newerLinesText({4, 9}).rfind("Lines 4 and 9 of this song's record of Claude API requests were written", 0) == 0);
    OpenCallsRead folder;
    folder.folderUnreadable = true;
    EXPECT(reopenNoticeText(folder) == kTitle + "\n\nThe record of earlier Claude API requests can't be read.");
    EXPECT(reopenNoticeText(OpenCallsRead{}).empty());
    // MG-4716 J4716b: four groups in order, each worded for its state; a resent call keeps its group and amount.
    const auto call = [&](int n, std::int64_t at, OpenCallGroup g, bool isMock = false, std::int64_t resent = -1) {
        OpenCall c{"api-call-" + std::to_string(n), n, "p", "m", "studio", at, 11000, isMock, "project"};
        c.group = g;
        c.resentAt = resent;
        return c;
    };
    OpenCallsRead groups;
    groups.calls = {call(1, t0 + 60000, OpenCallGroup::NoCharge), call(2, t0, OpenCallGroup::Booked, true), call(3, t0, OpenCallGroup::NoKnownOutcome),
                    call(4, t0 + 120000, OpenCallGroup::Held, false, t0 + 180000), call(5, t0, OpenCallGroup::Held, true)};
    const std::string g = reopenNoticeText(groups);
    std::printf("four-group notice:\n%s\n", g.c_str());  // shown in the log for the reviewer
    EXPECT(g == kTitle + "\n\n" + kHeldHead +
                    "\n\n2026-12-25 06:42 UTC - m (key studio), reserved 0.0110 USD, sent again by you 2026-12-25 06:43 UTC"
                    "\n2026-12-25 06:40 UTC - m (key studio), reserved 0.0110 USD, mock, never charged"
                    "\n\n" + kUnknownHead + "\n\n2026-12-25 06:40 UTC - m (key studio), reserved 0.0110 USD"
                    "\n\n" + kBookedHeadMock + "\n\n2026-12-25 06:40 UTC - m (key studio), mock, never charged"
                    "\n\n" + kNoChargeHead + "\n\n2026-12-25 06:41 UTC - m (key studio)");
    EXPECT(unknownOutcomeCount(groups) == 3);
    // RECHECK c 4: 25 calls over two groups: the 20 newest (all 15 held, the 5 newest of no known outcome); that group says
    // "and 5 older ones". A group none of whose calls are among the 20 newest is still named with its count.
    OpenCallsRead order;
    for (int i = 0; i < 10; ++i) order.calls.push_back(call(100 + i, t0 + i * 60000, OpenCallGroup::NoKnownOutcome));
    for (int i = 0; i < 15; ++i) order.calls.push_back(call(200 + i, t0 + (30 + i) * 60000, OpenCallGroup::Held));
    const std::string o = reopenNoticeText(order);
    EXPECT(o.find("2026-12-25 07:24 UTC") != std::string::npos && o.find("2026-12-25 06:45 UTC") != std::string::npos &&
           o.find("2026-12-25 06:44 UTC") == std::string::npos);
    EXPECT(o.size() >= 17 && o.substr(o.size() - 17) == "\nand 5 older ones");
    OpenCallsRead hidden;
    for (int i = 0; i < 20; ++i) hidden.calls.push_back(call(300 + i, t0 + (60 + i) * 60000, OpenCallGroup::Held));
    for (int i = 0; i < 5; ++i) hidden.calls.push_back(call(400 + i, t0 + i * 60000, OpenCallGroup::NotInRecord));
    const std::string h = reopenNoticeText(hidden);
    EXPECT(h.find(kNotInRecordHead) != std::string::npos && h.find("\nand 5 older ones") != std::string::npos);
    EXPECT(h.find("2026-12-25 06:40 UTC") == std::string::npos);
    // Ruling 329 (T046, T048): another window holds the song; only a booked call; not in the record; record unreadable.
    OpenCallsRead held;
    held.calls = {call(1, t0, OpenCallGroup::Held)};
    const std::string heldText = reopenNoticeText(held);  // ruling 377: one sentence, no window flag
    EXPECT(heldText == kTitle + "\n\n" + kHeldHead + "\n\n2026-12-25 06:40 UTC - m (key studio), reserved 0.0110 USD");
    EXPECT(heldText.find("The studio closed") == std::string::npos);
    OpenCallsRead booked;
    booked.calls = {call(1, t0, OpenCallGroup::Booked)};
    EXPECT(reopenNoticeText(booked) == kTitle + "\n\n" + kBookedHead + "\n\n2026-12-25 06:40 UTC - m (key studio)");
    EXPECT(reopenNoticeText(booked).find("no known outcome") == std::string::npos);
    OpenCallsRead six;
    six.calls = {call(1, t0, OpenCallGroup::RecordUnreadable), call(2, t0, OpenCallGroup::NotInRecord), call(3, t0, OpenCallGroup::Booked),
                 call(4, t0, OpenCallGroup::Held)};
    const std::string s6 = reopenNoticeText(six);
    std::printf("six-group notice:\n%s\n", s6.c_str());
    EXPECT(s6 == kTitle + "\n\n" + kHeldHead + "\n\n2026-12-25 06:40 UTC - m (key studio), reserved 0.0110 USD"
                     "\n\n" + kNotInRecordHead + "\n\n2026-12-25 06:40 UTC - m (key studio), highest possible cost 0.0110 USD"
                     "\n\n" + kRecordUnreadableHead + "\n\n2026-12-25 06:40 UTC - m (key studio), highest possible cost 0.0110 USD"
                     "\n\n" + kBookedHead + "\n\n2026-12-25 06:40 UTC - m (key studio)");
    EXPECT(unknownOutcomeCount(six) == 3);
    OpenCallsRead damaged;
    damaged.calls = {call(1, t0, OpenCallGroup::EntryDamaged)};
    EXPECT(reopenNoticeText(damaged) == kTitle + "\n\n" + kEntryDamagedHead + "\n\n2026-12-25 06:40 UTC - m (key studio), highest possible cost 0.0110 USD");
    EXPECT(unknownOutcomeCount(damaged) == 1);
}

// A shared journal of an earlier version: one settled and one held reservation.
void plantSharedJournal(const fs::path& d, std::int64_t settled, std::int64_t held) {
    JournalHeader h;
    h.globalCapMicros = INT64_C(1000000000000000);
    h.pots[kPot] = INT64_C(1000000000000000);
    auto j = BudgetJournal::create(d / "budget-journal.jsonl", h);
    EXPECT(j.ok());
    if (!j.ok()) return;
    PriceStamp st;
    st.tableDate = "studio";
    st.tableSha256 = std::string(64, 'a');
    auto a = j.value().reserveAndDispatch(kPot, settled, st, std::nullopt, "api-call-1");
    EXPECT(a.ok() && j.value().settle(a.value(), SettleOutcome::Charged, settled).ok());
    auto b = j.value().reserveAndDispatch(kPot, held, st, std::nullopt, "api-call-2");
    EXPECT(b.ok() && j.value().settle(b.value(), SettleOutcome::Uncertain).ok());
}

void projectJournalCase() {
    std::printf("case project_journal\n");
    const fs::path d = freshDir("project_journal");
    plantSharedJournal(d, 100000, 200000);
    const std::string sharedBefore = readAll(d / "budget-journal.jsonl");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("a"), okReply("b")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok() && r->grantConsent("project-B").ok());
    const SendOutcome a = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(a.ok && p->seen.size() == 1);
    const fs::path ja = d / "projects" / projectKey(kProject) / "budget-journal.jsonl";
    const fs::path jb = d / "projects" / projectKey("project-B") / "budget-journal.jsonl";
    EXPECT(fs::exists(ja));
    const auto ls = lines(d / "projects" / projectKey(kProject) / "calls.jsonl");
    EXPECT(!ls.empty() && ls[0]["journal"].asString() == "project");
    EXPECT(readAll(d / "budget-journal.jsonl") == sharedBefore);
    EXPECT(!fs::exists(d / "budget-journal.jsonl.quarantine"));
    const SendOutcome b = r->send("project-B", kText, mg::ai::SongContent::noSong());
    EXPECT(b.ok && p->seen.size() == 2);
    auto ra = BudgetJournal::readTotalsNoWrite(ja);
    auto rb = BudgetJournal::readTotalsNoWrite(jb);
    EXPECT(ra.ok() && rb.ok());
    if (ra.ok() && rb.ok()) {
        EXPECT(ra.value().requests.size() == 1 && ra.value().requests.count("api-call-1") == 1);
        EXPECT(rb.value().requests.size() == 1 && rb.value().requests.count("api-call-2") == 1);
        EXPECT(ra.value().pots.at(kPot).settled == 11000 && rb.value().pots.at(kPot).settled == 11000);
    }
    EXPECT(readAll(d / "budget-journal.jsonl") == sharedBefore);
    EXPECT(!fs::exists(d / "budget-journal.jsonl.quarantine"));
}

void limitOverAllJournalsCase() {
    std::printf("case limit_over_all_journals\n");
    // The worst case of one request here: ceil(input upper bound * 10 + 1000 * 50) micros, read from preview.
    const fs::path probe = freshDir("limit_probe");
    auto pp = std::make_shared<ScriptProvider>();
    const std::int64_t worst = make(pp, options(probe))->preview(kText).value().worstMicros;
    // Cap = held shared + settled shared + worst - 1: fits without the held shared amount, not with it.
    const fs::path d = freshDir("limit_all");
    plantSharedJournal(d, 100000, 200000);
    const std::string sharedBefore = readAll(d / "budget-journal.jsonl");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("never")};
    auto r = make(p, options(d, 100000 + 200000 + worst - 1));
    EXPECT(r->grantConsent(kProject).ok());
    const SendOutcome o = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!o.ok && o.failureCode == "journal.over_pot" && !o.providerCalled && p->seen.empty());
    EXPECT(!fs::exists(d / "projects" / projectKey(kProject) / "calls.jsonl"));
    EXPECT(!fs::exists(d / "projects" / projectKey(kProject) / "budget-journal.jsonl"));  // converge T043: no journal made for a refused send
    EXPECT(readAll(d / "budget-journal.jsonl") == sharedBefore);
    // Another project's journal counts too.
    const fs::path d2 = freshDir("limit_other_project");
    auto p2 = std::make_shared<ScriptProvider>();
    p2->script = {okReply("a"), okReply("never")};
    auto r2 = make(p2, options(d2, 11000 + worst - 1));
    EXPECT(r2->grantConsent("project-B").ok() && r2->grantConsent(kProject).ok());
    EXPECT(r2->send("project-B", kText, mg::ai::SongContent::noSong()).ok);
    const SendOutcome o2 = r2->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!o2.ok && o2.failureCode == "journal.over_pot" && p2->seen.size() == 1);
    // An unreadable other journal refuses before the open line, nothing sent.
    const fs::path d3 = freshDir("limit_unreadable");
    writeLines(d3 / "projects" / projectKey("project-B") / "budget-journal.jsonl", {"{}"});
    auto p3 = std::make_shared<ScriptProvider>();
    p3->script = {okReply("never")};
    auto r3 = make(p3, options(d3));
    EXPECT(r3->grantConsent(kProject).ok());
    const SendOutcome o3 = r3->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!o3.ok && o3.failureCode == "route.api.limit_unreadable" && !o3.providerCalled && p3->seen.empty());
    EXPECT(!fs::exists(d3 / "projects" / projectKey(kProject) / "calls.jsonl"));
    // converge T044: another journal with a kappa other than 1 is not summed as if it had 1: refused, nothing sent.
    const fs::path d5 = freshDir("limit_other_kappa");
    {
        JournalHeader h;
        h.kappa = mg::ai::Rational{2, 1};
        h.globalCapMicros = INT64_C(1000000000000000);
        h.pots[kPot] = INT64_C(1000000000000000);
        fs::create_directories(d5 / "projects" / projectKey("project-B"));
        EXPECT(BudgetJournal::create(d5 / "projects" / projectKey("project-B") / "budget-journal.jsonl", h).ok());
    }
    auto p5 = std::make_shared<ScriptProvider>();
    p5->script = {okReply("never")};
    auto r5 = make(p5, options(d5));
    EXPECT(r5->grantConsent(kProject).ok());
    const SendOutcome o5 = r5->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!o5.ok && o5.failureCode == "route.api.limit_unreadable" && !o5.providerCalled && p5->seen.empty());
    EXPECT(!fs::exists(d5 / "projects" / projectKey(kProject) / "calls.jsonl"));
    // journalPathFor: project, shared (no field), none (another value).
    Json line = Json::object();
    line["project"] = projectKey(kProject);
    EXPECT(journalPathFor(d, line) == std::optional<fs::path>(d / "budget-journal.jsonl"));
    line["journal"] = "project";
    EXPECT(journalPathFor(d, line) == std::optional<fs::path>(d / "projects" / projectKey(kProject) / "budget-journal.jsonl"));
    line["journal"] = "elsewhere";
    EXPECT(!journalPathFor(d, line).has_value());
}

// MG-4716 J4716b N1: each open line's group comes from its reservation's state in its journal (never from a settle line
// alone): a close that failed to append after an answer, a cancel, an HTTP 500 and a 429.
void openCallStatesCase() {
    std::printf("case open_call_states\n");
    const fs::path d = freshDir("open_call_states");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("a"), okReply("b"), failReply(FailureKind::ServerError, "http.500", 500), failReply(FailureKind::RateLimited, "http.429", 429)};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    std::map<std::string, OpenCallGroup> want;
    r->failNextCloseForTest();
    r->failNextAnswerWriteForTest();  // join of gate 13: an answer whose file was written (MG-5231) is offered again, not named here
    const std::string answered = r->send(kProject, kText, mg::ai::SongContent::noSong()).callRecordId;  // booked; MG-4803: named as an answer, not as open
    r->failNextCloseForTest();
    p->during = [&] { r->cancel(); };
    want[r->send(kProject, kText, mg::ai::SongContent::noSong()).callRecordId] = OpenCallGroup::NoKnownOutcome;  // cancelled: held
    p->during = nullptr;
    r->failNextCloseForTest();
    want[r->send(kProject, kText, mg::ai::SongContent::noSong()).callRecordId] = OpenCallGroup::NoKnownOutcome;  // HTTP 500: held
    r->failNextCloseForTest();
    want[r->send(kProject, kText, mg::ai::SongContent::noSong()).callRecordId] = OpenCallGroup::NoCharge;  // 429: released
    const std::string before = readAll(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");
    const std::size_t files = fileCount(d);
    const OpenCallsRead got = openCallsOf(d, kProject);
    EXPECT(got.calls.size() == 3 && got.answersNotKept.size() == 1 && got.answersNotKept[0].id == answered && !got.folderUnreadable);
    for (const OpenCall& c : got.calls) EXPECT(want.count(c.id) == 1 && c.group == want[c.id] && c.resentAt == -1);
    EXPECT(unknownOutcomeCount(got) == 2);
    const std::string text = reopenNoticeText(got);
    EXPECT(text.find(kHeldHead) == std::string::npos && text.find(kUnknownHead) == std::string::npos);  // all mock: no charge sentence
    EXPECT(text.find("These requests ended with no known outcome") < text.find(kNoChargeHead) && text.find(kNoChargeHead) != std::string::npos && text.find(kBookedHead) == std::string::npos);
    EXPECT(readAll(d / "projects" / projectKey(kProject) / "budget-journal.jsonl") == before && fileCount(d) == files);  // read only
    EXPECT(!fs::exists(d / "projects" / projectKey(kProject) / "budget-journal.jsonl.quarantine"));
    // Ruling 329 (T049): a resend line alone (its new open line never written) marks nothing; with the new call's open line
    // (`resend_of`) the call keeps its group (not in the record: no journal) and gets the resend's time.
    const fs::path d2 = freshDir("open_call_resent");
    const std::string resendLine = R"({"schema":"mg.studio_api_call/1","event":"resend","resend_of":"api-call-1","call":2,"id":"api-call-2","at":5000})";
    writeLines(d2 / "projects" / projectKey(kProject) / "calls.jsonl", {openLine(1, 1000), resendLine});
    const OpenCallsRead rs = openCallsOf(d2, kProject);
    EXPECT(rs.calls.size() == 1 && rs.calls[0].group == OpenCallGroup::NotInRecord && rs.calls[0].resentAt == -1);
    EXPECT(reopenNoticeText(rs).find("sent again by you") == std::string::npos);
    writeLines(d2 / "projects" / projectKey(kProject) / "calls.jsonl",
               {openLine(1, 1000), resendLine, openLine(2, 6000, R"(,"worst_micros":11000,"resend_of":"api-call-1")"), closeLine(2)});
    const OpenCallsRead rs2 = openCallsOf(d2, kProject);
    EXPECT(rs2.calls.size() == 1 && rs2.calls[0].group == OpenCallGroup::NotInRecord && rs2.calls[0].resentAt == 5000);
    // Ruling 329: a line whose journal cannot be read is in its own group; the record of the calls itself was read.
    const fs::path d3 = freshDir("open_call_bad_journal");
    writeLines(d3 / "projects" / projectKey(kProject) / "calls.jsonl", {R"({"schema":"mg.studio_api_call/1","event":"open","call":1,"id":"api-call-1","model":"m","key_label":"studio","at":1000,"worst_micros":11000,"journal":"project","reservation":"r1","project":")" +
                    projectKey(kProject) + "\"}"});
    writeLines(d3 / "projects" / projectKey(kProject) / "budget-journal.jsonl", {"{}"});
    const OpenCallsRead bj = openCallsOf(d3, kProject);
    EXPECT(bj.calls.size() == 1 && bj.calls[0].group == OpenCallGroup::RecordUnreadable && !bj.folderUnreadable);
    EXPECT(reopenNoticeText(bj).find("The spending record (projects/" + projectKey(kProject) + "/budget-journal.jsonl) can't be read. No request is sent through the Claude API from the AI verbs until it can.") != std::string::npos);
    EXPECT(reopenNoticeText(bj).find("still counts") == std::string::npos);
    // Ruling 329 (T047): a line whose journal file is missing (the reservation was never written) is not in the spending
    // record: possibly charged, not counted against the limit; the record is not called unreadable.
    const fs::path d4 = freshDir("open_call_no_journal");
    writeLines(d4 / "projects" / projectKey(kProject) / "calls.jsonl",
               {R"({"schema":"mg.studio_api_call/1","event":"open","call":1,"id":"api-call-1","model":"m","key_label":"studio","at":1000,"worst_micros":11000,"journal":"project","reservation":"r1","project":")" +
                projectKey(kProject) + "\"}"});
    const OpenCallsRead nj = openCallsOf(d4, kProject);
    EXPECT(nj.calls.size() == 1 && nj.calls[0].group == OpenCallGroup::NotInRecord && !nj.folderUnreadable && nj.damagedLines.empty());
    EXPECT(reopenNoticeText(nj).find("The spending record has no entry of their own for them, so their cost may not count against your cost limit.") != std::string::npos);
    EXPECT(reopenNoticeText(nj).find("still counts") == std::string::npos);
    EXPECT(!fs::exists(d4 / "projects" / projectKey(kProject) / "budget-journal.jsonl"));
    // J4716c: a reservation in the released state (a block's; the route never makes one) has no group of its own: held.
    const fs::path d5 = freshDir("open_call_released");
    const fs::path j5 = d5 / "projects" / projectKey(kProject) / "budget-journal.jsonl";
    fs::create_directories(j5.parent_path());
    std::string blockId;
    {
        JournalHeader h;
        h.globalCapMicros = INT64_C(1000000000000000);
        h.pots[kPot] = INT64_C(1000000000000000);
        auto j = BudgetJournal::create(j5, h);
        EXPECT(j.ok());
        if (j.ok()) {
            PriceStamp st;
            st.tableDate = "studio";
            st.tableSha256 = std::string(64, 'a');
            auto b = j.value().reserveBlock(kPot, "block-1", "batch", 5000, INT64_C(1000000000000), st);
            EXPECT(b.ok());
            if (b.ok()) {
                blockId = b.value();
                EXPECT(j.value().releaseRemainder(blockId).ok());
            }
        }
    }
    writeLines(d5 / "projects" / projectKey(kProject) / "calls.jsonl",
               {R"({"schema":"mg.studio_api_call/1","event":"open","call":1,"id":"api-call-1","model":"m","key_label":"studio","at":1000,"worst_micros":5000,"journal":"project","reservation":")" +
                blockId + R"(","project":")" + projectKey(kProject) + "\"}"});
    const OpenCallsRead rl = openCallsOf(d5, kProject);
    EXPECT(!blockId.empty() && rl.calls.size() == 1 && rl.calls[0].group == OpenCallGroup::Held && !rl.folderUnreadable);
    // Ruling 329 (T047): the journal exists but has no entry for the reservation: not in the spending record.
    const fs::path d6 = freshDir("open_call_no_entry");
    plantJournal(d6 / "projects" / projectKey(kProject) / "budget-journal.jsonl", 5000, true);
    writeLines(d6 / "projects" / projectKey(kProject) / "calls.jsonl",
               {R"({"schema":"mg.studio_api_call/1","event":"open","call":1,"id":"api-call-1","model":"m","key_label":"studio","at":1000,"worst_micros":11000,"journal":"project","reservation":"r-missing","project":")" +
                projectKey(kProject) + "\"}"});
    const OpenCallsRead ne = openCallsOf(d6, kProject);
    // RECHECK c 1: the journal's entry has the open line's reservation id but names another request (a new cost record
    // gives the ids again): it isn't this call's; the call is not in the spending record and still counts as unknown.
    {
        const fs::path d8 = freshDir("open_call_other_request");
        plantJournal(d8 / "projects" / projectKey(kProject) / "budget-journal.jsonl", 5000, true);  // request "api-call-1", charged
        const auto t8 = BudgetJournal::readTotalsNoWrite(d8 / "projects" / projectKey(kProject) / "budget-journal.jsonl");
        std::string rid;
        {
            std::ifstream jin(d8 / "projects" / projectKey(kProject) / "budget-journal.jsonl", std::ios::binary);
            std::stringstream b;
            b << jin.rdbuf();
            auto det = journalRequestDetails(b.str());
            if (det.ok() && !det.value().requests.empty()) rid = det.value().requests[0].id;
        }
        EXPECT(t8.ok() && !rid.empty());
        writeLines(d8 / "projects" / projectKey(kProject) / "calls.jsonl",
                   {R"({"schema":"mg.studio_api_call/1","event":"open","call":7,"id":"api-call-7","model":"m","key_label":"studio","at":1000,"worst_micros":11000,"journal":"project","reservation":")" +
                    rid + R"(","project":")" + projectKey(kProject) + "\"}"});
        const OpenCallsRead other = openCallsOf(d8, kProject);
        EXPECT(other.calls.size() == 1 && other.calls[0].group == OpenCallGroup::NotInRecord && unknownOutcomeCount(other) == 1);
    }
    // Ruling 450: a request sent for a song with no stored folder (the new-song window) is marked on its open line and listed
    // at the opening of every other song, with its own tag, while it stays open; one closed later is not listed; a stored
    // song's open call in another folder is never listed.
    {
        const fs::path d11 = freshDir("open_call_no_stored_song");
        auto p11 = std::make_shared<ScriptProvider>();
        p11->script = {okReply("a"), okReply("b")};
        auto r11 = make(p11, options(d11));
        EXPECT(r11->grantConsent("new-song-in-memory").ok() && r11->grantConsent("stored-song").ok());
        for (const auto& [song, stored] : {std::make_pair(std::string("new-song-in-memory"), false), std::make_pair(std::string("stored-song"), true)}) {
            r11->failNextCloseForTest();
            p11->during = [&] { r11->cancel(); };
            (void)r11->send(song, kText, mg::ai::SongContent::noSong(), stored);
            p11->during = nullptr;
        }
        EXPECT(readAll(d11 / "projects" / projectKey("new-song-in-memory") / "calls.jsonl").find("\"no_stored_song\":true") != std::string::npos);
        EXPECT(readAll(d11 / "projects" / projectKey("stored-song") / "calls.jsonl").find("no_stored_song") == std::string::npos);
        const OpenCallsRead ns = openCallsOf(d11, kProject);
        const std::string nsText = reopenNoticeText(ns);
        std::printf("no stored song: %s\n", nsText.c_str());
        EXPECT(ns.calls.size() == 1 && ns.calls[0].noStoredSong && ns.calls[0].group == OpenCallGroup::NoKnownOutcome && unknownOutcomeCount(ns) == 1);
        EXPECT(nsText.find(", for a new song that wasn't stored") != std::string::npos);
        EXPECT(p11->seen.size() == 2);  // listed, never sent again
        EXPECT(openCallsOf(d11, "another-song").calls.size() == 1);  // at every opening
        // Settled: a closing line for it, and it is listed no more.
        if (ns.calls.size() == 1)
        std::ofstream(d11 / "projects" / projectKey("new-song-in-memory") / "calls.jsonl", std::ios::binary | std::ios::app)
            << (R"({"schema":"mg.studio_api_call/1","event":"close","call":)" + std::to_string(ns.calls[0].call) + R"(,"id":")" + ns.calls[0].id +
                       R"(","outcome":"cancelled","at":2})") << "\n";
        EXPECT(ns.calls.size() == 1 && openCallsOf(d11, kProject).calls.empty());
    }
    // Reader 4: the journal's name comes from the paths alone: a folder whose real path can't be resolved (a name with "?"),
    // and a journal on another drive, give a name and never throw at the opening of a song.
    {
        const fs::path bad = fs::path(u8"C:/no?such|folder/claude-api");
        bool threw = false;
        std::string named;
        try {
            named = journalNameUnder(bad, bad / "projects" / "k" / "budget-journal.jsonl");
        } catch (...) {
            threw = true;
        }
        EXPECT(!threw && named == "projects/k/budget-journal.jsonl");
        EXPECT(journalNameUnder(fs::path("Q:/claude-api"), fs::path("C:/elsewhere/budget-journal.jsonl")) == "C:/elsewhere/budget-journal.jsonl");
        // A folder whose path is too long for the system (over 32,767 characters): asking the disk fails with an error that
        // isn't "not found", so a reader that resolved real paths would throw here; the name is still made from the paths.
        std::string longFolder = "C:/";
        while (longFolder.size() < 33000) longFolder += std::string(200, 'a') + "/";
        const fs::path tooLong = fs::path(longFolder) / "claude-api";
        threw = false;
        try {
            named = journalNameUnder(tooLong, tooLong / "projects" / "k" / "budget-journal.jsonl");
        } catch (...) {
            threw = true;
        }
        EXPECT(!threw && named == "projects/k/budget-journal.jsonl");
    }
    // RECHECK f 3, g 1: an open line whose `journal` value is unknown: where its entry is can't be told, so an amount may still count.
    {
        const fs::path d10 = freshDir("open_call_unknown_journal");
        writeLines(d10 / "projects" / projectKey(kProject) / "calls.jsonl",
                   {R"({"schema":"mg.studio_api_call/1","event":"open","call":1,"id":"api-call-1","model":"m","key_label":"studio","at":1000,"worst_micros":5000,"journal":"elsewhere","reservation":"x","project":")" +
                    projectKey(kProject) + "\"}"});
        const OpenCallsRead uj = openCallsOf(d10, kProject);
        EXPECT(uj.calls.size() == 1 && uj.calls[0].group == OpenCallGroup::EntryDamaged && unknownOutcomeCount(uj) == 1);
        EXPECT(reopenNoticeText(uj).find("An amount may still count against your cost limit.") != std::string::npos);
    }
    // T065 (RECHECK c 6): an older copy of calls.jsonl: the journal still holds an uncertain amount for api-call-1, which no
    // open line lists; the notice names it and it counts as unknown.
    {
        const fs::path d9 = freshDir("open_call_unlisted_held");
        plantJournal(d9 / "projects" / projectKey(kProject) / "budget-journal.jsonl", 5000, false);
        writeLines(d9 / "projects" / projectKey(kProject) / "calls.jsonl", {});
        const OpenCallsRead un = openCallsOf(d9, kProject);
        const std::string unText = reopenNoticeText(un);
        std::printf("unlisted held: %zu, notice: %s\n", un.unlistedHeld, unText.c_str());
        EXPECT(un.calls.empty() && un.unlistedHeld == 1 && unknownOutcomeCount(un) == 1);
        // T076 (judge 6a): another window writes the open line of api-call-1 after this reader read the record and before it
        // read the journal: the record is read again, so the request isn't named as unlisted.
        setOpenCallsAfterRecordReadForTest([&] {
            writeLines(d9 / "projects" / projectKey(kProject) / "calls.jsonl",
                       {R"({"schema":"mg.studio_api_call/1","event":"open","call":1,"id":"api-call-1","model":"m","key_label":"studio","at":1000,"worst_micros":5000,"journal":"project","reservation":"r","project":")" +
                        projectKey(kProject) + "\"}"});
        });
        const OpenCallsRead race = openCallsOf(d9, kProject);
        setOpenCallsAfterRecordReadForTest({});
        EXPECT(race.unlistedHeld == 0 && race.calls.empty());
        writeLines(d9 / "projects" / projectKey(kProject) / "calls.jsonl", {});  // back to the older copy for the checks below
        EXPECT(unText.find("The spending record holds an amount for 1 request that this song's record of Claude API requests doesn't list. It may have been sent, and its amount still counts against your cost limit. The studio will not send it again by itself. Check your Claude account.") != std::string::npos);
        // Listed by an open line: not counted twice.
        writeLines(d9 / "projects" / projectKey(kProject) / "calls.jsonl",
                   {R"({"schema":"mg.studio_api_call/1","event":"open","call":1,"id":"api-call-1","model":"m","key_label":"studio","at":1000,"worst_micros":5000,"journal":"project","reservation":"none","project":")" +
                    projectKey(kProject) + "\"}"});
        EXPECT(openCallsOf(d9, kProject).unlistedHeld == 0);
    }
    // RECHECK small 1: the same, beside a damaged line of that journal: its entry may be the damaged one.
    {
        const fs::path d7 = freshDir("open_call_damaged_entry");
        plantJournal(d7 / "projects" / projectKey(kProject) / "budget-journal.jsonl", 5000, true);
        std::ofstream(d7 / "projects" / projectKey(kProject) / "budget-journal.jsonl", std::ios::binary | std::ios::app) << "{damaged line\n";
        fs::copy_file(d6 / "projects" / projectKey(kProject) / "calls.jsonl", d7 / "projects" / projectKey(kProject) / "calls.jsonl");
        const OpenCallsRead de = openCallsOf(d7, kProject);
        std::printf("damaged entry: %zu calls, group %d, folderUnreadable %d\n", de.calls.size(), de.calls.empty() ? -1 : int(de.calls[0].group), int(de.folderUnreadable));
        EXPECT(de.calls.size() == 1 && de.calls[0].group == OpenCallGroup::EntryDamaged);
        EXPECT(reopenNoticeText(de).find("An amount may still count against your cost limit.") != std::string::npos);
    }
    EXPECT(ne.calls.size() == 1 && ne.calls[0].group == OpenCallGroup::NotInRecord && !ne.folderUnreadable);
}

// A journal at `file` holding one charged (settled) or one held (uncertain) reservation of `micros`.
void plantJournal(const fs::path& file, std::int64_t micros, bool charged) {
    fs::create_directories(file.parent_path());
    JournalHeader h;
    h.globalCapMicros = INT64_C(1000000000000000);
    h.pots[kPot] = INT64_C(1000000000000000);
    auto j = BudgetJournal::create(file, h);
    EXPECT(j.ok());
    if (!j.ok()) return;
    PriceStamp st;
    st.tableDate = "studio";
    st.tableSha256 = std::string(64, 'a');
    auto a = j.value().reserveAndDispatch(kPot, micros, st, std::nullopt, "api-call-1");
    EXPECT(a.ok() && j.value().settle(a.value(), charged ? SettleOutcome::Charged : SettleOutcome::Uncertain, charged ? micros : 0).ok());
}

// MG-4716 ruling 329 (T050, G-code 3): a journal whose existence check itself fails is unreadable, never zero. POSIX: another
// song's folder without any rights; Windows (and where that folder can still be read): the route's seam names the path.
void limitExistsErrorCase() {
    std::printf("case limit_exists_error\n");
    for (const bool seam : {false, true}) {
        const fs::path d = freshDir(seam ? "limit_exists_seam" : "limit_exists_rights");
        const fs::path other = d / "projects" / projectKey("project-B");
        plantJournal(other / "budget-journal.jsonl", 1000, true);
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("never")};
        auto o = options(d);
        bool locked = false;
        if (seam) {
            o.journalExistsErrorForTest = [other](const fs::path& path) { return path.parent_path() == other; };
        } else {
#ifdef _WIN32
            std::printf("limit_exists_error rights: SKIPPED on Windows (the seam case covers it)\n");
            continue;
#else
            std::error_code pe;
            fs::permissions(other, fs::perms::none, pe);
            std::error_code ee;
            (void)fs::exists(other / "budget-journal.jsonl", ee);
            locked = !pe && ee;
            if (!locked) {
                fs::permissions(other, fs::perms::owner_all, pe);
                std::printf("limit_exists_error rights: SKIPPED (the folder can still be read here)\n");
                continue;
            }
            auto t = BudgetJournal::readTotalsNoWrite(other / "budget-journal.jsonl");
            EXPECT(!t.ok() && t.error().code == "journal.unreadable");
#endif
        }
        auto r = make(p, o);
        EXPECT(r->grantConsent(kProject).ok());
        const SendOutcome s = r->send(kProject, kText, mg::ai::SongContent::noSong());
        if (locked) {
            std::error_code pe;
            fs::permissions(other, fs::perms::owner_all, pe);
        }
        EXPECT(!s.ok && s.failureCode == "route.api.limit_unreadable" && !s.providerCalled && p->seen.empty());
        EXPECT(!fs::exists(d / "projects" / projectKey(kProject) / "calls.jsonl"));
    }
}

// MG-4716 J4716b P2: another project's settled amount alone, and its held amount alone, each push A over the cap.
void limitOtherProjectPartsCase() {
    std::printf("case limit_other_project_parts\n");
    const fs::path probe = freshDir("limit_parts_probe");
    auto pp = std::make_shared<ScriptProvider>();
    const std::int64_t worst = make(pp, options(probe))->preview(kText).value().worstMicros;
    for (const bool charged : {true, false}) {
        const fs::path d = freshDir(charged ? "limit_parts_settled" : "limit_parts_held");
        plantJournal(d / "projects" / projectKey("project-B") / "budget-journal.jsonl", 300000, charged);
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("never")};
        auto r = make(p, options(d, 300000 + worst - 1));
        EXPECT(r->grantConsent(kProject).ok());
        const SendOutcome o = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(!o.ok && o.failureCode == "journal.over_pot" && !o.providerCalled && p->seen.empty());
        EXPECT(!fs::exists(d / "projects" / projectKey(kProject) / "calls.jsonl"));
    }
}

// MG-4716 J4716b N2, P3, P5: the limit lock is held from the sum until the reservation is written, and free during the send.
bool lockFreeFromAnotherThread(const fs::path& d) {
    bool free = false;
    std::thread t([&] {
        platform::NamedProcessLock other(limitLockName(d));
        free = other.acquire(false);
    });
    t.join();
    return free;
}

void limitLockScopeCase() {
    std::printf("case limit_lock_scope\n");
    const fs::path d = freshDir("limit_lock_scope");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("a")};
    auto o = options(d);
    int seam = 0;
    bool freeAtSeam = true;
    o.afterLimitSumForTest = [&] {
        ++seam;
        freeAtSeam = lockFreeFromAnotherThread(d);
    };
    int stored = 0;
    bool freeAtStored = true, reservationWritten = false;
    o.afterReservationForTest = [&] {
        ++stored;
        freeAtStored = lockFreeFromAnotherThread(d);
        auto t = BudgetJournal::readTotalsNoWrite(d / "projects" / projectKey(kProject) / "budget-journal.jsonl");
        reservationWritten = t.ok() && t.value().requests.size() == 1;
    };
    auto r = make(p, o);
    EXPECT(r->grantConsent(kProject).ok());
    bool freeDuringSend = false;
    p->during = [&] { freeDuringSend = lockFreeFromAnotherThread(d); };
    EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).ok);
    EXPECT(seam == 1 && !freeAtSeam);  // held between the sum and the reservation (P3)
    EXPECT(stored == 1 && !freeAtStored && reservationWritten);  // still held once the reservation is stored (J4716c: no release before it)
    EXPECT(freeDuringSend);            // released before the provider send (P5)
    // G-code 4 (T051): a second send of the same project starts in the seam after the first reservation; both calls get
    // different call numbers. MG-4776 owns the fix; this test stays here only while it passes on this branch.
    const fs::path d2 = freshDir("limit_lock_numbers");
    auto p2 = std::make_shared<ScriptProvider>();
    p2->script = {okReply("a")};
    auto p3 = std::make_shared<ScriptProvider>();
    p3->script = {okReply("b")};
    auto r3 = make(p3, options(d2));  // the second window's route
    EXPECT(r3->grantConsent(kProject).ok());
    auto o2 = options(d2);
    std::thread second;
    std::string secondId;
    o2.afterReservationForTest = [&] {
        if (second.joinable()) return;
        second = std::thread([&] { secondId = r3->send(kProject, kText, mg::ai::SongContent::noSong()).callRecordId; });
        std::this_thread::sleep_for(std::chrono::milliseconds(200));  // the second send waits on the limit lock
    };
    auto r2 = make(p2, o2);
    EXPECT(r2->grantConsent(kProject).ok());
    const std::string firstId = r2->send(kProject, kText, mg::ai::SongContent::noSong()).callRecordId;
    if (second.joinable()) second.join();
    std::printf("limit_lock_numbers: first %s, second %s\n", firstId.c_str(), secondId.c_str());
    EXPECT(!firstId.empty() && !secondId.empty() && firstId != secondId);
}

// MG-4716: the child of the studio's reopen test (tests/gui/test_api_verb_route.cpp): it books one send and writes its open
// line, then waits inside the scripted provider until the test kills the process (a studio stopped while a paid request was on
// its way). Nothing reaches a model; the provider is the scripted mock.
// songStored false (ruling 450): the request of a new song that has no stored folder.
// answered (MG-4803): the answer arrives, its file can't be written (MG-5231's store fails), and the program is killed before
// anything keeps it.
int holdOpenChild(const fs::path& folder, const std::string& projectId, bool songStored = true, bool answered = false) {
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("never kept")};
    const auto hold = [] {
        std::printf("holding\n");
        std::fflush(stdout);
        std::this_thread::sleep_for(std::chrono::minutes(10));
    };
    if (!answered) p->during = hold;
    auto r = make(p, options(folder));
    if (!r || !r->grantConsent(projectId).ok()) return 3;
    if (answered) r->failNextAnswerWriteForTest();
    (void)r->send(projectId, kText, mg::ai::SongContent::noSong(), songStored);
    if (answered) hold();
    return 4;  // only when nobody killed it
}

// MG-5231: a studio whose answer arrived is killed once the answer is stored, before the closing line and before it is shown.
int answerKillChild(const fs::path& folder, const std::string& projectId) {
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("CHART kept after a kill")};
    Options o = options(folder);
    o.afterAnswerStoredForTest = [] {
        std::printf("stored\n");
        std::fflush(stdout);
        std::this_thread::sleep_for(std::chrono::minutes(10));
    };
    auto r = make(p, o);
    if (!r || !r->grantConsent(projectId).ok()) return 3;
    (void)r->send(projectId, kText, mg::ai::SongContent::noSong());
    std::printf("returned\n");  // the answer was never stored first
    std::fflush(stdout);
    return 4;
}

// MG-4716 T025: a projects folder that cannot be listed never counts the other journals as zero. Windows: a deny-list ACE for
// Everyone; elsewhere: no permissions. Skipped (said so) where the folder can still be listed (for example as root).
bool denyListing(const fs::path& dir, bool deny) {
#ifdef _WIN32
    const std::string cmd = "icacls \"" + dir.string() + "\" " + (deny ? "/deny *S-1-1-0:(RD)" : "/remove:d *S-1-1-0") + " >NUL 2>&1";
    return std::system(cmd.c_str()) == 0;
#else
    std::error_code ec;
    fs::permissions(dir, deny ? fs::perms::owner_exec : fs::perms::owner_all, ec);
    return !ec;
#endif
}

void limitFolderUnlistableCase() {
    std::printf("case limit_folder_unlistable\n");
    const fs::path d = freshDir("limit_unlistable");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("never")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    writeLines(d / "projects" / projectKey("project-B") / "budget-journal.jsonl", {"{}"});
    if (!denyListing(d / "projects", true)) {
        std::printf("limit_folder_unlistable: SKIPPED (could not deny listing)\n");
        return;
    }
    std::error_code ec;
    fs::directory_iterator probe(d / "projects", ec);
    if (!ec) {
        (void)denyListing(d / "projects", false);
        std::printf("limit_folder_unlistable: SKIPPED (the folder can still be listed here)\n");
        return;
    }
    const SendOutcome o = r->send(kProject, kText, mg::ai::SongContent::noSong());
    (void)denyListing(d / "projects", false);
    EXPECT(!o.ok && o.failureCode == "route.api.limit_unreadable" && !o.providerCalled && p->seen.empty());
    EXPECT(o.failureText.find("projects") != std::string::npos && o.failureText.find("try again") != std::string::npos);
    EXPECT(!fs::exists(d / "projects" / projectKey(kProject) / "calls.jsonl"));
}

// MG-4716 T026: another studio holds the cost limit lock: the send waits limitLockWait, then refuses journal.lock_timeout.
void limitLockTimeoutCase() {
    std::printf("case limit_lock_timeout\n");
    const fs::path d = freshDir("limit_lock");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("never")};
    auto o = options(d);
    o.limitLockWait = std::chrono::milliseconds(300);
    auto r = make(p, o);
    EXPECT(r->grantConsent(kProject).ok());
    EXPECT(limitLockName(d).rfind("mg-claude-api-limit-", 0) == 0 && limitLockName(d).size() == 36);
    // T077 (judge 6e, RECHECK c 12): two spellings of one folder that differ only in letter case, or by "..", share
    // one lock; another folder doesn't.
    EXPECT(limitLockName(fs::path("C:/Songs/Claude-API")) == limitLockName(fs::path("c:/songs/claude-api")));
    EXPECT(limitLockName(fs::path("C:/Songs/Claude-API")) == limitLockName(fs::path("C:/Songs/x/../Claude-API")));
    EXPECT(limitLockName(fs::path("C:/Songs/Claude-API")) != limitLockName(fs::path("C:/Other/Claude-API")));
    // Short names: a person with a long user name gets D:/LONGNA~1/... from the temp folder, and the same song folder
    // in full from elsewhere. Two studios with the two spellings take one cost limit lock, or both could spend up to the limit.
    {
        const fs::path longName = d / "Songs with a long folder name";
        fs::create_directories(longName);
        const fs::path full = fs::weakly_canonical(longName);
        if (const auto shortForm = mgtest::shortFormOf(full)) {
            EXPECT(limitLockName(*shortForm) == limitLockName(full));
            EXPECT(limitLockName(*shortForm / "x" / "..") == limitLockName(full));
        } else {
            std::printf("no short names on this disk: the short-name spelling is not checked\n");
        }
        // A name that the computer's code page cannot write is still a lock name, not an error.
        EXPECT(limitLockName(d / fs::path(u8"Lieder \u266A")).rfind("mg-claude-api-limit-", 0) == 0);
    }
    std::atomic<int> stage{0};
    std::thread holder([&] {
        platform::NamedProcessLock other(limitLockName(d));
        stage = other.acquire(true) ? 1 : 3;
        while (stage == 1) std::this_thread::sleep_for(std::chrono::milliseconds(5));
    });
    while (stage == 0) std::this_thread::sleep_for(std::chrono::milliseconds(5));
    EXPECT(stage == 1);
    const SendOutcome s = r->send(kProject, kText, mg::ai::SongContent::noSong());
    stage = 2;
    holder.join();
    EXPECT(!s.ok && s.failureCode == "journal.lock_timeout" && !s.providerCalled && p->seen.empty());
    EXPECT(!fs::exists(d / "projects" / projectKey(kProject) / "calls.jsonl"));
    // Free again: the send goes.
    p->script = {okReply("now")};
    EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).ok && p->seen.size() == 1);
}

void mg4716Cases() {
    openCallsOfCase();
    reopenNoticeTextCase();
    projectJournalCase();
    limitOverAllJournalsCase();
    limitFolderUnlistableCase();
    limitLockTimeoutCase();
    openCallStatesCase();
    limitOtherProjectPartsCase();
    limitLockScopeCase();
    limitExistsErrorCase();
}

// MG-4833 (S-1, S-6, ruling 294): this song's cost record, another song's, or the shared one of earlier versions is gone or can't be
// read: nothing is sent until the person decides. The decision is about that one record: it is recorded, the old bytes are kept, and
// the calls that are still known count. Planted faults: that record left out of the look; a new record at 0.
void costRecordCase() {
    std::printf("case cost_record\n");
    for (const std::string which : {"own", "other", "shared"})
        for (const std::string how : {"gone", "damaged", "amount", "no file"}) {
            const fs::path d = freshDir("cost_record_" + which + "_" + how);
            const std::string sender = which == "other" ? "project-B" : kProject;
            const fs::path journal = (which == "shared" ? d : d / "projects" / projectKey(sender)) / "budget-journal.jsonl";
            auto p = std::make_shared<ScriptProvider>();
            auto r = make(p, options(d));
            EXPECT(!r->costRecordProblem(kProject));  // a first start
            EXPECT(r->grantConsent(kProject).ok() && r->grantConsent("project-B").ok());
            const std::int64_t worst = r->preview(kText).value().worstMicros;
            std::int64_t known = 300000;
            std::size_t sent = 0;
            if (which == "shared") {
                plantSharedJournal(d, 100000, 200000);
                writeLines(d / "projects" / projectKey("project-C") / "calls.jsonl",
                           {openLine(1, 1, R"(,"worst_micros":100000)"), R"({"schema":"mg.studio_api_call/1","event":"close","call":1,"id":"api-call-1","cost_micros":100000})",
                            openLine(2, 2, R"(,"worst_micros":200000)")});
            } else {
                p->script = {okReply("a"), failReply(FailureKind::ServerError, "http.500", 500)};
                const SendOutcome a = r->send(sender, kText, mg::ai::SongContent::noSong());
                EXPECT(a.ok && a.costMicros && !r->send(sender, kText, mg::ai::SongContent::noSong()).ok);
                known = a.costMicros.value_or(0) + worst;  // the answered call at its cost, the failed one at its worst case
                sent = 2;
            }
            EXPECT(p->seen.size() == sent && !r->costRecordProblem(kProject) && !r->costRecordProblem("never sent"));
            std::string text = readAll(journal);
            if (how == "damaged") text = "#" + text;
            if (how == "amount") text += R"({"amount_micros":"4#0","event":"opening","pot":"create"})" "\n";
            fs::remove(journal);
            if (how == "no file") fs::create_directory(journal);
            else if (how != "gone") std::ofstream(journal, std::ios::binary) << text;

            auto next = make(p, options(d));  // the next start of the studio
            const std::string code = which == "own" ? "route.api.cost_record" : "route.api.limit_unreadable";
            const SendOutcome no = next->send(kProject, kText, mg::ai::SongContent::noSong());
            EXPECT(no.failureCode == code && !no.providerCalled && p->seen.size() == sent);
            EXPECT(no.failureText.find("budget-journal.jsonl") != std::string::npos && no.failureText.find("start a new cost record") != std::string::npos);
            EXPECT((no.failureText.find("1 more call can't be read and no longer counts") != std::string::npos) == (how == "amount"));
            EXPECT(how == "gone" ? !fs::exists(journal) : how == "no file" ? fs::is_directory(journal) : readAll(journal) == text);
            const auto problem = next->costRecordProblem(kProject);
            EXPECT(problem && problem->file == journal && next->costRecordProblem("never sent"));
            if (!problem || how == "no file") continue;

            EXPECT(next->startNewCostRecord(problem->file).ok() && !next->costRecordProblem(kProject));
            EXPECT(readAll(fs::path(journal) += ".decisions.jsonl").find("start_new_cost_record") != std::string::npos);
            EXPECT(how == "gone" || readAll(fs::path(journal) += ".unreadable-1") == text);
            auto totals = BudgetJournal::readTotalsNoWrite(journal);
            EXPECT(totals.ok() && totals.value().pots.at(kPot).settled == known);
            // Against the cap: no room for one more worst case, then the send that fits.
            auto tight = make(p, options(d, known + worst - 1));
            EXPECT(tight->grantConsent(kProject).ok());
            EXPECT(tight->send(kProject, kText, mg::ai::SongContent::noSong()).failureCode == "journal.over_pot" && p->seen.size() == sent);
            p->script = {okReply("c")};
            auto wide = make(p, options(d, known + worst));
            EXPECT(wide->grantConsent(kProject).ok());
            EXPECT(wide->send(kProject, kText, mg::ai::SongContent::noSong()).ok && p->seen.size() == sent + 1);
            // The new record is lost too: the decision shows that it was there, and what it held still counts.
            fs::remove(journal);
            fs::remove(d / "projects" / projectKey(which == "shared" ? "project-C" : sender) / "calls.jsonl");
            const auto again = next->costRecordProblem(kProject);
            EXPECT(again && again->file == journal && next->startNewCostRecord(journal).ok());
            EXPECT(again && again->error.message.find("no longer count") != std::string::npos);  // the call after the decision is gone
            totals = BudgetJournal::readTotalsNoWrite(journal);
            EXPECT(totals.ok() && totals.value().pots.at(kPot).settled >= known);
        }
}

// MG-4833: a new cost record says what it can't count. Planted faults: 0 booked when only the first line is damaged; damaged lines of
// the call list skipped without a word.
void costRecordLostAmountsCase() {
    std::printf("case cost_record_lost_amounts\n");
    const auto textOf = [](const fs::path& d) {
        const auto problem = make(std::make_shared<ScriptProvider>(), options(d))->costRecordProblem(kProject);
        return problem ? problem->error.message : std::string();
    };
    const auto has = [](const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; };
    // Only the first line is damaged, and no call list is left: the amounts after it count.
    fs::path d = freshDir("lost_first_line");
    const fs::path song = fs::path("projects") / projectKey(kProject);
    plantJournal(d / song / "budget-journal.jsonl", 300000, true);
    const std::string text = "#" + readAll(d / song / "budget-journal.jsonl");
    { std::ofstream(d / song / "budget-journal.jsonl", std::ios::binary) << text; }
    EXPECT(has(textOf(d), "0.3000 USD") && !has(textOf(d), "no longer count"));
    // The record is gone; the call list names one call, holds one line with an amount and two without.
    d = freshDir("lost_call_lines");
    const std::string project = R"(,"worst_micros":11000,"journal":"project")";
    writeLines(d / song / "calls.jsonl", {openLine(1, 1, project), R"(#"event":"open","id":"api-call-2","journal":"project","worst_micros":20000})", "####", "#####"});
    EXPECT(has(textOf(d), "0.0310 USD") && has(textOf(d), "2 more calls can't be read and no longer count; check the Claude account"));
    // An earlier decision booked more than the whole call list shows: the calls since then may be missing, and the question says so.
    d = freshDir("lost_after_decision");
    writeLines(d / song / "calls.jsonl", {openLine(1, 1, project)});
    writeLines(d / song / "budget-journal.jsonl.decisions.jsonl", {R"({"at":5000,"decision":"start_new_cost_record","details":{"booked_micros":3000000}})"});
    EXPECT(has(textOf(d), "3.0000 USD") && has(textOf(d), "what else was booked can't be read"));
    // A call after that decision comes on top of it.
    writeLines(d / song / "calls.jsonl", {openLine(1, 1, project), openLine(2, 6000, project + R"(,"reservation":"create-3")")});
    EXPECT(has(textOf(d), "3.0110 USD"));
    // The decisions can't be read: they are named, and a healthy record is not used without them.
    d = freshDir("lost_decisions");
    plantJournal(d / song / "budget-journal.jsonl", 300000, true);
    EXPECT(textOf(d).empty());
    fs::create_directories(d / song / "budget-journal.jsonl.decisions.jsonl");
    {
        // No amount is named, nothing is asked, and a decision that comes anyway changes nothing.
        const fs::path journal = d / song / "budget-journal.jsonl";
        const std::string before = readAll(journal);
        auto r = make(std::make_shared<ScriptProvider>(), options(d));
        const auto problem = r->costRecordProblem(kProject);
        EXPECT(problem && problem->file.empty() && has(textOf(d), "budget-journal.jsonl.decisions.jsonl, can't be read ("));
        EXPECT(!has(textOf(d), " USD") && !has(textOf(d), "start a new cost record"));
        EXPECT(!r->startNewCostRecord(journal).ok() && readAll(journal) == before && !fs::exists(fs::path(journal) += ".unreadable-1"));
        // Another song meets the same record: the same words, no question.
        const auto other = r->costRecordProblem("project-Z");
        EXPECT(other && other->file.empty() && !has(other->error.message, " USD"));
    }
    // Only a copy of damaged lines is left: a record was there.
    d = freshDir("lost_all_but_quarantine");
    writeLines(d / song / "budget-journal.jsonl.quarantine", {"#"});
    EXPECT(has(textOf(d), "0.0000 USD") && has(textOf(d), "what else was booked can't be read"));
    // A copy from before the decision, or only the first line of the new record, holds less than the person decided on.
    for (const bool header : {false, true}) {
        d = freshDir(header ? "lost_opening" : "lost_copy_from_before_decision");
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("a"), okReply("b")};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        const fs::path journal = d / song / "budget-journal.jsonl";
        const auto put = [&](const std::string& bytes) { std::ofstream(journal, std::ios::binary) << bytes; };
        const SendOutcome a = r->send(kProject, kText, mg::ai::SongContent::noSong());
        const std::string early = readAll(journal);
        const SendOutcome b = r->send(kProject, kText, mg::ai::SongContent::noSong());
        const std::int64_t booked = a.costMicros.value_or(0) + b.costMicros.value_or(0);
        put("#" + readAll(journal));
        EXPECT(a.ok && b.ok && r->startNewCostRecord(journal).ok() && textOf(d).empty());
        const std::string fresh = readAll(journal);
        put(header ? fresh.substr(0, fresh.find('\n') + 1) : early);
        const SendOutcome no = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(no.failureCode == "route.api.cost_record" && !no.providerCalled && p->seen.size() == 2);
        EXPECT(has(no.failureText, "it holds less than the last decision about it booked"));
        EXPECT(r->startNewCostRecord(journal).ok() && textOf(d).empty());
        const auto totals = BudgetJournal::readTotalsNoWrite(journal);
        EXPECT(totals.ok() && booked > 0 && totals.value().pots.at(kPot).settled == booked);
    }
    // The first cost record of a new song meets a full disk: no record is left, nothing was booked, and the next send asks nothing.
    d = freshDir("lost_first_write");
    {
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("a")};
        Options o = options(d);
        o.failNewCostRecordForTest = mg::platform::AppendFault::ShortWrite;
        auto r = make(p, o);
        EXPECT(r->grantConsent(kProject).ok());
        const SendOutcome no = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(!no.ok && !no.providerCalled && no.failureCode.rfind("journal.", 0) == 0 && textOf(d).empty());
        EXPECT(!fs::exists(d / song / "budget-journal.jsonl") && !fs::exists(d / song / "budget-journal.jsonl.new"));
        EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).ok && p->seen.size() == 1);
    }
    // The record is damaged while a call runs, and a second window starts a new one and books its own call under the same reservation
    // name: the end of the first call never settles the booking of the second.
    d = freshDir("lost_while_sending");
    {
        const fs::path journal = d / song / "budget-journal.jsonl";
        plantJournal(journal, 5000, true);
        const std::string damaged = "#" + readAll(journal);  // read first: opening the file for writing empties it
        { std::ofstream(journal, std::ios::binary) << damaged; }
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("a")};
        auto r = make(p, options(d));
        auto window2 = make(std::make_shared<ScriptProvider>(), options(d));
        EXPECT(r->startNewCostRecord(journal).ok() && r->grantConsent(kProject).ok());
        const std::int64_t worst = r->preview(kText).value().worstMicros;
        std::string mineId, otherId;
        p->during = [&] {
            const auto now = journalRequestDetails(readAll(journal));
            if (now.ok() && !now.value().requests.empty()) mineId = now.value().requests.back().id;
            const std::string text = "#" + readAll(journal);
            { std::ofstream(journal, std::ios::binary) << text; }
            EXPECT(window2->startNewCostRecord(journal).ok());
            auto j = BudgetJournal::open(journal);
            PriceStamp st;
            st.tableDate = "studio";
            st.tableSha256 = std::string(64, 'a');
            auto b = j.ok() ? j.value().reserveAndDispatch(kPot, 7000, st, std::nullopt, "api-call-99") : Result<std::string>::fail("x", "x");
            if (b.ok()) otherId = b.value();
        };
        const SendOutcome a = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(a.ok && !mineId.empty() && mineId == otherId);  // the same name twice, or this case shows nothing
        const auto totals = BudgetJournal::readTotalsNoWrite(journal);
        EXPECT(totals.ok() && totals.value().pots.at(kPot).held == 7000);           // the second call stays held at its worst case
        EXPECT(totals.ok() && totals.value().pots.at(kPot).settled >= worst);        // the first one stays counted at its own
    }
    // A new record gives the old reservation names again: an old open call never takes the state of the new one.
    d = freshDir("lost_same_reservation");
    plantJournal(d / song / "budget-journal.jsonl", 5000, true);  // its request is api-call-1
    std::string reservation;
    if (const auto b = journalRequestDetails(readAll(d / song / "budget-journal.jsonl")); b.ok() && !b.value().requests.empty()) reservation = b.value().requests[0].id;
    const std::string mine = R"(,"worst_micros":11000,"journal":"project","reservation":")" + reservation + "\"";
    const auto groupOf = [&](int call) {
        std::string line = openLine(call, 1, mine);
        line.replace(line.find(R"("project":"p")"), 13, "\"project\":\"" + projectKey(kProject) + "\"");
        writeLines(d / song / "calls.jsonl", {line});
        const OpenCallsRead read = openCallsOf(d, kProject);
        return read.calls.size() == 1 ? read.calls[0].group : OpenCallGroup::Held;
    };
    EXPECT(!reservation.empty() && groupOf(1) == OpenCallGroup::Booked && groupOf(7) == OpenCallGroup::NotInRecord);
    // The record lost its last lines: the list names a call that the record doesn't hold. A copy from before that call is the same.
    for (const bool copy : {false, true}) {
        d = freshDir(copy ? "lost_older_copy" : "lost_last_lines");
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("a"), okReply("b"), okReply("c")};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        const fs::path journal = d / song / "budget-journal.jsonl";
        const SendOutcome a = r->send(kProject, kText, mg::ai::SongContent::noSong());
        std::string kept = readAll(journal);
        const SendOutcome b = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(a.ok && b.ok && textOf(d).empty());
        if (!copy) kept += readAll(journal).substr(kept.size(), 12);  // the next line was cut off
        { std::ofstream(journal, std::ios::binary) << kept; }
        const SendOutcome no = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(no.failureCode == "route.api.cost_record" && !no.providerCalled && p->seen.size() == 2 && readAll(journal) == kept);
        EXPECT(has(textOf(d), "it is damaged: 1 recorded call is missing in it") && !has(textOf(d), "no longer count"));
        EXPECT(r->startNewCostRecord(journal).ok() && textOf(d).empty());
        const auto totals = BudgetJournal::readTotalsNoWrite(journal);
        EXPECT(totals.ok() && totals.value().pots.at(kPot).settled == a.costMicros.value_or(0) + b.costMicros.value_or(0));
        EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).ok && textOf(d).empty());  // the calls from before the decision ask nothing
    }
    // MG-4833 FR-007: an unreadable list shows that the shared record of earlier versions existed only while its song has no record of
    // its own. That song's record is asked about first; the shared one counts as lost, or as never there, for the decision about it.
    for (const bool ownRecord : {false, true}) {
        d = freshDir(ownRecord ? "shared_no_sign" : "shared_lost_by_list");
        const fs::path old = d / "projects" / projectKey("old-song"), shared = d / "budget-journal.jsonl";
        fs::create_directories(old / "calls.jsonl");
        if (ownRecord) plantJournal(old / "budget-journal.jsonl", 1000, true);
        auto r = make(std::make_shared<ScriptProvider>(), options(d));
        const auto problem = r->costRecordProblem(kProject);
        EXPECT(problem.has_value() == !ownRecord);
        if (problem) EXPECT(problem->error.code == "route.api.limit_unreadable" && problem->file == old / "budget-journal.jsonl");
        EXPECT(r->startNewCostRecord(shared).ok() && fs::exists(shared) == !ownRecord);
        EXPECT(fs::exists(fs::path(shared) += ".decisions.jsonl") == !ownRecord);
    }
    // MG-4833 FR-004: the decision can't be recorded: nothing is changed, kept under another name or made, and nothing is sent.
    {
        d = freshDir("lost_decision_unsaved");
        const fs::path journal = d / song / "budget-journal.jsonl", decisions = fs::path(journal) += ".decisions.jsonl";
        plantJournal(journal, 300000, true);
        const std::string damaged = "#" + readAll(journal);
        { std::ofstream(journal, std::ios::binary) << damaged; }
        writeLines(decisions, {R"({"at":1,"decision":"start_new_cost_record","details":{"booked_micros":0}})"});
        const std::string before = readAll(decisions);
        fs::permissions(decisions, fs::perms::owner_read);
        const bool shut = !std::ofstream(decisions, std::ios::app).is_open();  // an administrator on Linux may write all the same
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("a")};
        auto r = make(p, options(d));
        const Status no = r->startNewCostRecord(journal);
        if (shut) {
            EXPECT(!no.ok() && no.error().code == "guard.decision_unsaved" && has(no.error().message, "nothing was changed"));
            EXPECT(readAll(journal) == damaged && readAll(decisions) == before && !fs::exists(fs::path(journal) += ".unreadable-1"));
            EXPECT(r->grantConsent(kProject).ok() && !r->send(kProject, kText, mg::ai::SongContent::noSong()).ok && p->seen.empty());
        } else std::printf("lost_decision_unsaved: SKIPPED, this user may write a read-only file\n");
        fs::permissions(decisions, fs::perms::owner_all);
    }
    // The call list can't be read at all.
    d = freshDir("lost_call_list");
    fs::create_directories(d / song / "calls.jsonl");
    EXPECT(has(textOf(d), "what else was booked can't be read and no longer counts; check the Claude account"));
    // A line that was cut off while it was written was never sent: no record, no question.
    d = freshDir("lost_nothing");
    writeLines(d / song / "calls.jsonl", {R"({"at":1,"call":1,"event":"op)"}, true);
    EXPECT(textOf(d).empty());
}

}  // namespace

namespace {
// MG-5240 US4, SC-012: the clock is set back by an hour between a call and the decision to start a new cost record. The decision
// holds that call, and every later call is dated after the decision, so none is taken for lost and none is left out.
void costRecordClockCase() {
    const fs::path d = freshDir("cost_record_clock"), song = d / "projects" / projectKey(kProject), journal = song / "budget-journal.jsonl";
    std::int64_t clock = 1'800'000'000'000;
    Options o = options(d);
    o.nowForTest = [&clock] { return clock; };
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("one"), okReply("two"), okReply("three")};
    auto r = make(p, o);
    EXPECT(r->grantConsent(kProject).ok());
    const auto send = [&] { return r->send(kProject, kText, mg::ai::SongContent::noSong()).ok; };
    const auto booked = [&] {
        const auto t = BudgetJournal::readTotalsNoWrite(journal);
        return t.ok() ? t.value().pots.at(kPot).settled + t.value().pots.at(kPot).held : -1;
    };
    const auto lastOpened = [&] {
        std::int64_t at = 0;
        for (const Json& l : lines(song / "calls.jsonl"))
            if (l["event"].asString() == "open") at = l["at"].asInt();
        return at;
    };
    EXPECT(send() && booked() == 11000 && lastOpened() == clock);

    clock -= 3'600'000;
    fs::remove(journal);
    EXPECT(r->costRecordProblem(kProject).has_value());
    EXPECT(r->startNewCostRecord(journal).ok());
    EXPECT(!r->costRecordProblem(kProject));  // the call before the decision is in what the record was started with
    EXPECT(booked() == 11000);
    const std::string started = readAll(journal);
    EXPECT(send() && p->seen.size() == 2 && booked() == 22000);
    EXPECT(lastOpened() > 1'800'000'000'000);

    // The record loses the call that was made after the decision: a copy from right after it is put back.
    writeTextAtomic(journal.string(), started, false);
    const auto lost = r->costRecordProblem(kProject);
    EXPECT(lost && lost->error.message.find("1 recorded call is missing") != std::string::npos);
    EXPECT(!send() && p->seen.size() == 2);
    EXPECT(r->startNewCostRecord(journal).ok() && !r->costRecordProblem(kProject) && booked() == 22000);

    // A decision right after that one, the clock still an hour back.
    fs::remove(journal);
    EXPECT(r->startNewCostRecord(journal).ok() && !r->costRecordProblem(kProject) && booked() == 22000);
    EXPECT(send() && p->seen.size() == 3 && booked() == 33000 && !r->costRecordProblem(kProject));
}
}  // namespace

// MG-4803: the closing line says whether an answer arrived; an answer line says that it was kept; the reader names the rest.
void answersCase() {
    std::printf("case answers\n");
    const fs::path d = freshDir("answers");
    const std::string key = projectKey(kProject);
    const fs::path file = d / "projects" / key / "calls.jsonl";
    auto p = std::make_shared<ScriptProvider>();
    StructuredResponse cut = okReply("half a chart");
    cut.stopReason = StopReason::MaxTokens;
    p->script = {okReply("CHART v1 text"), failReply(FailureKind::ServerError, "http.500", 500), cut, okReply("CHART v2 text"), okReply("CHART v3 text")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    // Join of gate 13: an answer whose file is written (MG-5231) is offered again when its song opens, never named as not kept;
    // here each file write fails, so only the record can tell.
    r->failNextAnswerWriteForTest();
    const SendOutcome whole = r->send(kProject, kText, mg::ai::SongContent::noSong());
    const SendOutcome none = r->send(kProject, kText, mg::ai::SongContent::noSong());
    r->failNextAnswerWriteForTest();
    const SendOutcome half = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(whole.ok && !none.ok && none.reply.empty() && half.failureCode == "route.api.reply_cut_off");
    OpenCallsRead read = openCallsOf(d, kProject);
    EXPECT(read.calls.empty() && unknownOutcomeCount(read) == 0 && read.answersNotKept.size() == 2);
    if (read.answersNotKept.size() == 2) {
        const AnswerNotKept& a = read.answersNotKept[0];
        EXPECT(a.id == whole.callRecordId && a.project == key && a.model == "claude-test-model" && a.keyLabel == "studio" && a.at > 0 && a.mock);
        EXPECT(a.costMicros && *a.costMicros == 11000 && read.answersNotKept[1].id == half.callRecordId);
    }
    EXPECT(openCallsOf(d, "another-song").answersNotKept.empty());
    EXPECT(newSongAnswersNotKept(d).answersNotKept.empty());  // this song has a folder
    // Answered and lost is not uncertain: the resend stays refused, nothing is sent (FR-007).
    std::string resendKey;
    for (const Json& l : lines(file))
        if (l["event"].asString() == "open" && l["id"].asString() == whole.callRecordId) resendKey = l["resend_key"].asString();
    EXPECT(r->resend(kProject, whole.callRecordId, resendKey, kText, mg::ai::SongContent::noSong()).failureCode == "route.api.resend_not_uncertain");
    EXPECT(p->seen.size() == 3);
    // Kept: the line, and no longer read as lost. The next call's number goes on after it.
    EXPECT(recordAnswer(d, key, whole.callRecordId, kInFile).ok());
    EXPECT(openCallsOf(d, kProject).answersNotKept.size() == 1);
    EXPECT(!recordAnswer(d, key, half.callRecordId, "somewhere").ok() && !recordAnswer(d, key, "call-1", kInSong).ok() && !recordAnswer(d, key, "api-call-", kInSong).ok());
    EXPECT(openCallsOf(d, kProject).answersNotKept.size() == 1);
    r->failNextAnswerWriteForTest();
    const SendOutcome memory = r->send(kProject, kText, mg::ai::SongContent::noSong(), false);
    EXPECT(memory.callRecordId == "api-call-4");
    const OpenCallsRead fresh = newSongAnswersNotKept(d);
    EXPECT(fresh.newSongs && fresh.answersNotKept.size() == 1 && fresh.answersNotKept.front().id == memory.callRecordId && fresh.answersNotKept.front().project == key);
    EXPECT(!onDisk(d, "CHART v") && !onDisk(d, "half a chart") && !onDisk(d, "funk song"));  // no text in the record
    // The line can't be written: an error, and the call is still named (FR-010).
    EXPECT(!recordAnswer(d, "no-such-project/deeper", half.callRecordId, kInSong).ok());
    EXPECT(openCallsOf(d, kProject).answersNotKept.size() == 2);
    // Join of gate 13: an answer whose file was written is not named, for a song with a folder or without one.
    const SendOutcome stored = r->send(kProject, kText, mg::ai::SongContent::noSong(), false);
    EXPECT(stored.ok && stored.answerStored && openCallsOf(d, kProject).answersNotKept.size() == 2 && newSongAnswersNotKept(d).answersNotKept.size() == 1);
    // New songs: a record that can't be read in full is counted, one of a song with a folder is not (that song says it itself).
    const fs::path part = freshDir("answers_part");
    EXPECT(newSongAnswersNotKept(part / "none").unreadableRecords == 0 && !fs::exists(part / "none"));
    writeLines(part / "projects" / "folder-song" / "calls.jsonl", {openLine(1, 5), closeLine(1), "{damaged"});
    EXPECT(newSongAnswersNotKept(part).unreadableRecords == 0);
    writeLines(part / "projects" / "new-song" / "calls.jsonl", {openLine(1, 5, R"(,"no_stored_song":true)"), closeLine(1), "{damaged"});
    writeLines(part / "projects" / "nothing-readable" / "calls.jsonl", {"{damaged", "{damaged too"});
    fs::create_directories(part / "projects" / "no-file" / "calls.jsonl");
    const OpenCallsRead partly = newSongAnswersNotKept(part);
    EXPECT(partly.unreadableRecords == 3 && partly.answersNotKept.empty() && reopenNoticeText(partly).empty());
    EXPECT(unreadableNewSongRecordsText(partly).rfind("3 records of Claude API requests can't be read in full", 0) == 0);
    // A closing line of an earlier version says nothing about an answer (FR-009).
    const fs::path old = freshDir("answers_old");
    writeLines(old / "projects" / key / "calls.jsonl", {openLine(1, 5), closeLine(1)});
    EXPECT(openCallsOf(old, kProject).answersNotKept.empty() && reopenNoticeText(openCallsOf(old, kProject)).empty());
}

// MG-4803-b: the closing line failed. An answer that was booked is named as an answer, once; then the person's kept, dropped or
// told line takes the call off the open list while its amount stays booked (ruling 498, FR-006/FR-011); an answer line alone
// doesn't end a call. A request of a new song without a closing line is named at each start; a line about a call never makes a
// record (ruling 367).
void answersWithoutClosingLineCase() {
    std::printf("case answers_without_closing_line\n");
    const std::string key = projectKey(kProject);
    const auto fileIn = [&](const fs::path& d) { return d / "projects" / key / "calls.jsonl"; };
    {
        const fs::path d = freshDir("answers_unclosed");
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("CHART v1"), okReply("CHART v2")};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        r->failNextCloseForTest();
        r->failNextAnswerWriteForTest();  // join of gate 13: with its file written it would stay a booked request (MG-5231)
        const std::string lost = r->send(kProject, kText, mg::ai::SongContent::noSong()).callRecordId;
        OpenCallsRead read = openCallsOf(d, kProject);
        EXPECT(read.calls.empty() && unknownOutcomeCount(read) == 0 && read.answersNotKept.size() == 1);
        if (read.answersNotKept.size() == 1) EXPECT(read.answersNotKept[0].id == lost && read.answersNotKept[0].project == key && !read.answersNotKept[0].costMicros && read.answersNotKept[0].mock);
        EXPECT(reopenNoticeText(read).rfind("Claude API answers with no record that they were kept\n", 0) == 0);
        EXPECT(newSongAnswersNotKept(d).answersNotKept.empty());
        EXPECT(recordAnswer(d, key, lost, kInSong).ok());  // kept: off the open list, its amount stays booked (ruling 498)
        read = openCallsOf(d, kProject);
        // The raw list of open lines without a closing line still holds it (its record was not closed, so the route never sends
        // it again); the notice's list doesn't (ruling 498).
        EXPECT(read.calls.empty() && read.answersNotKept.empty() && openCalls(d).size() == 1 && reopenNoticeText(read).empty());
    }
    {
        const fs::path d = freshDir("answers_unclosed_new");
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("CHART v1"), failReply(FailureKind::ServerError, "http.500", 500), failReply(FailureKind::RateLimited, "http.429", 429)};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        std::vector<std::string> ids;
        for (int i = 0; i < 3; ++i) {
            r->failNextCloseForTest();
            if (i == 0) r->failNextAnswerWriteForTest();  // join of gate 13: only an answer without its file is named as not kept
            ids.push_back(r->send(kProject, kText, mg::ai::SongContent::noSong(), false).callRecordId);
        }
        const OpenCallsRead read = newSongAnswersNotKept(d);
        EXPECT(read.answersNotKept.size() == 1 && read.answersNotKept[0].id == ids[0]);
        // Join of gate 13: the requests without a closing line are named at every opening of any song (ruling 450), not at the
        // start, in MG-4716's groups as for a stored song: the refused one cost nothing and is named as ended without a charge.
        EXPECT(read.calls.empty());
        const OpenCallsRead other = openCallsOf(d, "another-song");
        EXPECT(other.calls.size() == 2 && other.calls[0].id == ids[1] && other.calls[0].group == OpenCallGroup::NoKnownOutcome && other.calls[0].noStoredSong);
        if (other.calls.size() == 2) EXPECT(other.calls[1].id == ids[2] && other.calls[1].group == OpenCallGroup::NoCharge && other.calls[1].noStoredSong);
        EXPECT(other.answersNotKept.empty());  // the answer is named once, at the start
        const std::string text = reopenNoticeText(read);
        EXPECT(text.rfind("Claude API answers with no record that they were kept\n\nThese requests were made in the New song with AI window for a song that had no folder then. "
                          "They were answered", 0) == 0);
    }
    {
        const fs::path d = freshDir("answers_vanished");
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("CHART v1"), okReply("CHART v2")};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        const std::string id = r->send(kProject, kText, mg::ai::SongContent::noSong()).callRecordId;
        EXPECT(fs::remove(fileIn(d)));
        EXPECT(recordAnswer(d, key, id, kInFile).error().code == "route.api.record_missing" && !fs::exists(fileIn(d)));
        EXPECT(newSongAnswersNotKept(d).unreadableRecords == 1);  // it may have been a new song's: said at the start
        writeLines(fileIn(d), {closeLine(1)});  // a closing line without its opening line: missing in part
        EXPECT(newSongAnswersNotKept(d).unreadableRecords == 1);
        writeLines(fileIn(d), {openLine(9, 5)});  // a record without this call's opening line
        EXPECT(!recordAnswer(d, key, id, kInFile).ok() && lines(fileIn(d)).size() == 1);
        const fs::path d2 = freshDir("answers_vanished_during");
        auto r2 = make(p, options(d2));
        EXPECT(r2->grantConsent(kProject).ok());
        p->during = [&] { EXPECT(fs::remove(fileIn(d2))); };
        EXPECT(r2->send(kProject, kText, mg::ai::SongContent::noSong()).ok && !fs::exists(fileIn(d2)));  // the closing line makes none
    }
}

void answersNoticeCase() {
    std::printf("case answers_notice\n");
    OpenCallsRead read;
    for (int i = 0; i < 23; ++i) read.answersNotKept.push_back({"api-call-" + std::to_string(i), "k", "claude-test-model", "studio", INT64_C(1798180800000), {}, i == 0});
    read.answersNotKept[1].costMicros = 11000;
    const std::string alone = reopenNoticeText(read);
    EXPECT(alone.rfind("Claude API answers with no record that they were kept\n\nThese requests for this song were answered, but there is no record that the answer was kept", 0) == 0);
    EXPECT(alone.find("2026-12-25 06:40 UTC - claude-test-model (key studio), cost unknown, mock, never charged\n") != std::string::npos);
    EXPECT(alone.find("2026-12-25 06:40 UTC - claude-test-model (key studio), cost 0.0110 USD\n") != std::string::npos);
    EXPECT(alone.find("\nand 3 more answers, named the next time") != std::string::npos);
    EXPECT(alone.find("no known outcome") == std::string::npos);
    OpenCall c;
    c.model = "claude-open-model";
    read.calls.push_back(c);
    const std::string both = reopenNoticeText(read);
    EXPECT(both.rfind(kTitle + "\n", 0) == 0 && both.find("claude-open-model") < both.find("These requests for this song were answered, but there is"));
    // More open requests than fit: their count follows them, before the answers.
    for (int i = 0; i < 24; ++i) read.calls.push_back(c);
    const std::string more = reopenNoticeText(read);
    const auto count = more.find("\nand 5 older ones\n\nThese requests for this song were answered");
    EXPECT(count != std::string::npos && more.find("and 3 more answers") > count && more.find("and 3 more answers") != std::string::npos);
    // An answer beside a damaged or a newer line, or an unreadable folder: no request without a known outcome is claimed.
    read.calls.clear();
    for (int i = 0; i < 3; ++i) {
        OpenCallsRead part = read;
        if (i == 0) part.damagedLines = {4};
        if (i == 1) part.newerLines = {4};
        if (i == 2) part.folderUnreadable = true;
        const std::string said = reopenNoticeText(part);
        EXPECT(said.rfind("Claude API answers with no record that they were kept\n\nThese requests for this song were answered", 0) == 0);
        EXPECT(said.find("no known outcome") == std::string::npos && said.size() > alone.size());
    }
    // S1 of the g14 reading: an amount held for an unlisted request, or a missing record, may have been sent: MG-4716's title.
    for (int i = 0; i < 2; ++i) {
        OpenCallsRead part = read;
        if (i == 0) part.unlistedHeld = 1;
        if (i == 1) part.missingRecord = "gone/calls.jsonl";
        const std::string said = reopenNoticeText(part);
        EXPECT(said.rfind(kTitle + "\n", 0) == 0 && said.find("These requests for this song were answered") != std::string::npos);
    }
    read.newSongs = true;
    read.folder = "records-here";
    read.unreadableRecords = 1;
    const std::string fresh = reopenNoticeText(read);
    EXPECT(fresh.find("These requests were made in the New song with AI window for a song that had no folder then.") != std::string::npos);
    EXPECT(fresh.find("Look first in your recent songs, in a file that you saved, and in a New song with AI window that is still open.") != std::string::npos);
    EXPECT(fresh.find("without their text, is in records-here. Your Claude account shows what they cost.") != std::string::npos);
    for (auto& a : read.answersNotKept) a.mock = true;
    EXPECT(reopenNoticeText(read).find("Your Claude account shows") == std::string::npos);  // a stand-in costs nothing
    EXPECT(fresh.find("1 record of Claude API requests can't be read in full") != std::string::npos);
    EXPECT(alone.find("Look first in this song's candidates and draft lines, in a file that you saved, and in an AI window that is still open.") != std::string::npos);
    EXPECT(alone.find("records-here") == std::string::npos);
}

// Ruling 494 (task T040): MG-5231's answer line goes through lineOfCall as well (ruling 367): a record that is gone, or another
// one in its place, between the send and the answer is named, never begun anew. The answer stays in the window and in its file,
// and the record stays gone, so the next paid send of that song is refused (ruling 367) and nothing more is sent.
void answerRecordGoneCase() {
    std::printf("case answer_record_gone\n");
    const std::string key = projectKey(kProject);
    for (const bool replaced : {false, true}) {
        const fs::path d = freshDir(replaced ? "answer_record_replaced" : "answer_record_gone");
        const fs::path calls = d / "projects" / key / "calls.jsonl";
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("CHART kept in its file")};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        p->during = [&] {
            EXPECT(fs::remove(calls));
            if (replaced) writeLines(calls, {openLine(9, 5)});
        };
        const SendOutcome s = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(s.reply == "CHART kept in its file" && s.answerStored && readAll(pathFromUtf8(s.answerFile)) == "CHART kept in its file");
        if (replaced) EXPECT(lines(calls).size() == 1 && answerLine(lines(calls), s.callRecordId) == nullptr && !hasClose(lines(calls), s.callRecordId));
        else EXPECT(!fs::exists(calls));
        if (replaced) continue;
        p->during = {};
        p->script.push_back(okReply("must not be sent"));
        const SendOutcome next = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(!next.ok && next.failureCode == "route.api.record_missing" && !next.providerCalled && p->seen.size() == 1 && !fs::exists(calls));
    }
}

// MG-5228 FR-001 to FR-003: a line about a call that can't be saved is kept. Every later send of that folder is refused before it reads,
// asks or books anything, through any route object, until the lines are saved: in their order, each once.
void setWritable(const fs::path& file, bool on) {
    std::error_code ec;
    fs::permissions(file, on ? fs::perms::owner_read | fs::perms::owner_write : fs::perms::owner_read, ec);
    EXPECT(!ec);
}
std::vector<std::string> eventsOf(const std::vector<Json>& ls) {
    std::vector<std::string> out;
    for (const auto& l : ls) out.push_back(l["event"].asString() + " " + l["id"].asString());
    return out;
}
void keptClosingLineCase() {
    std::printf("case kept_closing_line\n");
    using Names = std::vector<std::string>;
    for (const bool answerToo : {false, true}) {  // the closing line alone, or the line about the answer before it as well
        const fs::path d = freshDir(answerToo ? "kept_both_lines" : "kept_closing_line");
        const fs::path project = d / "projects" / projectKey(kProject), calls = project / "calls.jsonl";
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("CHART one"), okReply("CHART two")};
        Options o = options(d);
        if (!answerToo) o.afterAnswerStoredForTest = [&] { setWritable(calls, false); };
        auto r = make(p, o);
        EXPECT(r->grantConsent(kProject).ok() && r->grantConsent("project-B").ok());
        if (answerToo) p->during = [&] { setWritable(calls, false); };
        const SendOutcome one = r->send(kProject, kText, mg::ai::SongContent::noSong());
        p->during = nullptr;
        EXPECT(one.ok && one.reply == "CHART one" && one.callRecordLost);
        EXPECT(!hasClose(callLines(d), one.callRecordId) && (answerLine(callLines(d), one.callRecordId) == nullptr) == answerToo);
        const std::string journal = readAll(project / "budget-journal.jsonl"), record = readAll(calls);
        auto second = make(p, options(d));  // a route made anew (new settings) holds too
        for (const auto& [route, song] : {std::pair{r, kProject}, std::pair{r, std::string("project-B")}, std::pair{second, kProject}}) {
            const SendOutcome no = route->send(song, kText, mg::ai::SongContent::noSong());
            EXPECT(!no.ok && no.failureCode == "route.api.record_unwritable" && !no.providerCalled);
            EXPECT(no.failureText.find(pathToUtf8(fs::path(project).make_preferred())) != std::string::npos);
        }
        EXPECT(p->seen.size() == 1 && readAll(project / "budget-journal.jsonl") == journal && readAll(calls) == record);
        EXPECT(!fs::exists(d / "projects" / projectKey("project-B") / "calls.jsonl"));
        setWritable(calls, true);
        const SendOutcome two = second->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(two.ok && !two.callRecordLost && p->seen.size() == 2);
        const std::string a = one.callRecordId, b = two.callRecordId;
        if (answerToo) EXPECT((eventsOf(callLines(d)) == Names{"open " + a, "answer " + a, "close " + a, "open " + b, "answer " + b, "close " + b}));
        EXPECT(hasClose(callLines(d), a) && hasClose(callLines(d), b));
        EXPECT(openCallsOf(d, kProject).calls.empty());
        EXPECT(!saveKeptRecordLines(d));  // nothing is left
    }
}

// MG-5228 FR-004: a kept line whose record is gone holds only that song, by the refusal of a lost record; a record begun anew, whose
// call of the same number is another one, never gets the old line.
void keptLineOfALostRecordCase() {
    std::printf("case kept_line_of_a_lost_record\n");
    const fs::path d = freshDir("kept_line_of_a_lost_record");
    const fs::path calls = d / "projects" / projectKey(kProject) / "calls.jsonl";
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("CHART one"), okReply("CHART other song")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok() && r->grantConsent("project-B").ok());
    p->during = [&] { setWritable(calls, false); };
    const SendOutcome one = r->send(kProject, kText, mg::ai::SongContent::noSong());
    p->during = nullptr;
    EXPECT(one.ok && one.callRecordLost);
    setWritable(calls, true);
    std::vector<Json> record = lines(calls);
    EXPECT(record.size() == 1 && fs::remove(calls));
    EXPECT(r->send("project-B", kText, mg::ai::SongContent::noSong()).ok && p->seen.size() == 2);
    const SendOutcome gone = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(!gone.ok && gone.failureCode == "route.api.record_missing" && p->seen.size() == 2 && !fs::exists(calls));
    if (record.empty()) return;
    record.front()["resend_key"] = Json("another call");
    writeLines(calls, {record.front().dump()});
    const std::string anew = readAll(calls);
    EXPECT(!saveKeptRecordLines(d) && readAll(calls) == anew);  // let go, not written
}

// MG-5277 in MG-4803 (FR-016, ruling 495): a reservation whose call never got its opening line was never sent. A song's opening
// gives it back once, by one settlement line in the budget journal, only when nothing leaves a doubt; in doubt it stays booked.
// The stops are real: a child of this runner ends itself at once (no destructor runs) at the planted point.
std::string g_self;  // this runner, for the children below
fs::path stopFlag(const fs::path& d) { return d / "stop-child.flag"; }
void waitForStop(const fs::path& d) {
    for (int i = 0; i < 600 && !fs::exists(stopFlag(d)); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
}
int reserveStopChild(const fs::path& folder, const std::string& projectId) {  // stopped between the reservation and the opening line
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("never sent")};
    Options o = options(folder);
    o.afterReservationForTest = [] { platform::terminateNow(9); };
    auto r = make(p, o);
    if (!r || !r->grantConsent(projectId).ok()) return 3;
    (void)r->send(projectId, kText, mg::ai::SongContent::noSong());
    return 4;
}
int sentStopChild(const fs::path& folder, const std::string& projectId) {  // stopped while the request is being sent
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("sent")};
    p->during = [] { platform::terminateNow(9); };
    auto r = make(p, options(folder));
    if (!r || !r->grantConsent(projectId).ok()) return 3;
    (void)r->send(projectId, kText, mg::ai::SongContent::noSong());
    return 4;
}
int reserveHoldChild(const fs::path& folder, const std::string& projectId) {  // another window, between its two writes until told
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("went on")};
    Options o = options(folder);
    o.afterReservationForTest = [folder] {
        std::ofstream(folder / "reserved.flag") << "1";
        waitForStop(folder);
    };
    auto r = make(p, o);
    if (!r || !r->grantConsent(projectId).ok()) return 3;
    return r->send(projectId, kText, mg::ai::SongContent::noSong()).ok ? 0 : 5;
}
// MG-5306: a studio whose send (and so its mark) ran on a thread that has ended since, as a pool thread does after 30 s idle.
int studioMarkedOnThreadChild(const fs::path& folder) {
    std::thread send([&] { markStudioRunning(folder); });
    send.join();
    std::ofstream(folder / "running.flag") << "1";
    waitForStop(folder);
    return 0;
}
// MG-5306 (F1): the holding thread couldn't start at the first mark: that studio stays unmarked, and the next mark tries again.
int markRetryChild(const fs::path& folder) {
    const auto runFiles = [&] {
        std::size_t n = 0;
        std::error_code ec;
        for (fs::directory_iterator it(folder / "running", ec), end; !ec && it != end; it.increment(ec)) ++n;
        return n;
    };
    failNextMarkThreadStartForTest();
    markStudioRunning(folder);
    if (runFiles() != 0) return 5;
    markStudioRunning(folder);
    return runFiles() == 1 ? 0 : 6;
}
int studioRunningChild(const fs::path& folder) {  // a studio that could still send, running until told
    markStudioRunning(folder);
    std::ofstream(folder / "running.flag") << "1";
    waitForStop(folder);
    return 0;
}
platform::BoundedResult runChild(std::vector<std::string> args) {
    platform::BoundedOptions o;
    o.timeoutSeconds = 120.0;
    args.insert(args.begin(), "api_verb_route_check");
    return platform::runBounded(g_self, args, o);
}
bool waitForFile(const fs::path& f) {
    for (int i = 0; i < 600 && !fs::exists(f); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(100));
    return fs::exists(f);
}

void reserveWithoutRecordCase() {
    std::printf("case reserve_without_record\n");
    EXPECT(!g_self.empty());
    if (g_self.empty()) return;
    const std::string key = projectKey(kProject);
    const auto journalOf = [&](const fs::path& d) { return d / "projects" / key / "budget-journal.jsonl"; };
    const auto callsOf = [&](const fs::path& d) { return d / "projects" / key / "calls.jsonl"; };
    const auto held = [&](const fs::path& d) {
        const auto details = journalRequestDetails(readAll(journalOf(d)));
        std::size_t n = 0;
        if (details.ok())
            for (const auto& r : details.value().requests) n += r.state == JournalRequestState::Dispatched ? 1 : 0;
        return n;
    };
    const auto lineCount = [](const fs::path& f) { const std::string s = readAll(f); return static_cast<std::size_t>(std::count(s.begin(), s.end(), '\n')); };
    const auto stopped = [&](const std::string& name) {  // a song whose only request stopped between its two writes
        const fs::path d = freshDir(name);
        const auto c = runChild({"reserve_stop", pathToUtf8(d), kProject});
        EXPECT(c.kind == platform::RunKind::Exited && c.exitCode == 9);
        EXPECT(held(d) == 1 && fs::exists(callsOf(d)) && lines(callsOf(d)).empty());
        return d;
    };
    const auto wait = std::chrono::milliseconds(300);
    {  // Join for gate 14: an opening that gives nothing back writes nothing, so the run file of an ended studio stays; it never
        // counts as running. A studio is told running by the named lock of its random token, never by a process number, so a number
        // used again can't make it look alive.
        const fs::path d = stopped("reserve_stale_run");
        const fs::path running = d / "running";
        const auto runFiles = [&] {
            std::size_t n = 0;
            std::error_code ec;
            for (fs::directory_iterator it(running, ec), end; !ec && it != end; it.increment(ec)) ++n;
            return n;
        };
        EXPECT(runFiles() == 1);  // the exited child's
        // A studio that still runs and started before the stopped request: another thread holds its lock (on Windows a named lock
        // belongs to the thread that took it, so not this one).
        const std::string token = "fedcba9876543210fedcba98";
        std::ofstream(running / ("1-" + token + ".run")).flush();
        std::promise<bool> taken;
        std::promise<void> release;
        std::thread holder([&] {
            platform::NamedProcessLock lock("mg-claude-api-run-" + sha256Hex(limitLockName(d) + "|" + token).substr(0, 16));
            taken.set_value(lock.acquire(false));
            release.get_future().wait();
        });
        EXPECT(taken.get_future().get());
        EXPECT(giveBackNeverSent(d, kProject, true, wait).empty() && held(d) == 1);  // nothing given back while it runs
        EXPECT(runFiles() == 2);  // and nothing written: the ended child's run file is still there
        release.set_value();
        holder.join();
        std::ofstream(running / "1-0123456789abcdef01234567.run").flush();  // a third, of a studio that has ended
        const std::vector<GivenBack> back = giveBackNeverSent(d, kProject, true, wait);
        EXPECT(back.size() == 1 && held(d) == 0);
        EXPECT(runFiles() == 0);  // all three removed, beside the settlement
    }
    {  // AC-1: named as never sent and given back once, by one settlement line; the call record isn't touched
        const fs::path d = stopped("reserve_stop");
        EXPECT(openCallsOf(d, kProject).unlistedHeld == 1);
        const std::size_t before = lineCount(journalOf(d));
        const std::string record = readAll(callsOf(d));
        const std::vector<GivenBack> back = giveBackNeverSent(d, kProject, true, wait);
        EXPECT(back.size() == 1 && held(d) == 0 && lineCount(journalOf(d)) == before + 1 && readAll(callsOf(d)) == record);
        if (back.size() == 1) EXPECT(back[0].call == "api-call-1" && back[0].worstMicros > 0 && !back[0].reservedUtc.empty());
        EXPECT(giveBackNeverSent(d, kProject, true, wait).empty() && lineCount(journalOf(d)) == before + 1);  // once
        EXPECT(openCallsOf(d, kProject).unlistedHeld == 0);
        OpenCallsRead read;
        read.givenBack = back;
        const std::string text = reopenNoticeText(read);
        EXPECT(text.rfind("Claude API amounts given back\n\n", 0) == 0);
        EXPECT(text.find("These requests were never sent: the studio stopped after it held an amount for them and before it recorded them.") != std::string::npos);
        EXPECT(text.find(" UTC - up to ") != std::string::npos && text.find("no longer counts against your cost limit") != std::string::npos);
    }
    // AC-2 and ruling 495: in doubt it stays booked, byte for byte.
    for (int k = 0; k < 7; ++k) {
        const fs::path d = stopped("reserve_doubt_" + std::to_string(k));
        const fs::path calls = callsOf(d), replies = d / "projects" / key / "replies";
        bool writes = true;
        if (k == 0) writes = false;  // a read-only window
        if (k == 1) EXPECT(fs::remove(calls));  // no call record
        if (k == 2) writeLines(calls, {"{damaged"});  // a line that could be the opening line
        if (k == 3) writeLines(calls, {R"({"call":1,"event":"open","schema":"mg.studio_api_call/2"})"});  // a newer version's line
        if (k == 4) writeLines(calls, {openLine(1, 5)});  // the opening line is there
        if (k == 5) {  // an answer file of that call
            fs::create_directories(replies);
            std::ofstream(replies / "api-call-1.txt") << "an answer";
        }
        if (k == 6) std::ofstream(journalOf(d), std::ios::app | std::ios::binary) << "{damaged\n";  // the cost record isn't readable in full
        const std::string journal = readAll(journalOf(d));
        EXPECT(giveBackNeverSent(d, kProject, writes, wait).empty() && readAll(journalOf(d)) == journal);
    }
    {  // AC-3: another window between its two writes holds the limit lock: its request isn't touched
        const fs::path d = freshDir("reserve_hold");
        platform::BoundedResult c;
        std::thread t([&] { c = runChild({"reserve_hold", pathToUtf8(d), kProject}); });
        EXPECT(waitForFile(d / "reserved.flag"));
        const std::string journal = readAll(journalOf(d));
        EXPECT(giveBackNeverSent(d, kProject, true, wait).empty() && readAll(journalOf(d)) == journal);
        std::ofstream(stopFlag(d)) << "1";
        t.join();
        EXPECT(c.kind == platform::RunKind::Exited && c.exitCode == 0 && held(d) == 0);  // it went on and was settled
        EXPECT(giveBackNeverSent(d, kProject, true, wait).empty());
    }
    {  // ruling 495: a running studio that started before the reservation keeps it booked; once that studio ended, it is given back
        const fs::path d = freshDir("reserve_running");
        platform::BoundedResult running;
        std::thread t([&] { running = runChild({"studio_running", pathToUtf8(d)}); });
        EXPECT(waitForFile(d / "running.flag"));
        const auto c = runChild({"reserve_stop", pathToUtf8(d), kProject});
        EXPECT(c.kind == platform::RunKind::Exited && c.exitCode == 9 && held(d) == 1);
        EXPECT(giveBackNeverSent(d, kProject, true, wait).empty() && held(d) == 1);
        std::ofstream(stopFlag(d)) << "1";
        t.join();
        EXPECT(running.kind == platform::RunKind::Exited && running.exitCode == 0);
        EXPECT(giveBackNeverSent(d, kProject, true, wait).size() == 1 && held(d) == 0);
    }
    {  // AC-4: a request that was sent is never given back (planted fault: the opening line isn't looked at)
        const fs::path d = freshDir("reserve_sent");
        const auto c = runChild({"sent_stop", pathToUtf8(d), kProject});
        EXPECT(c.kind == platform::RunKind::Exited && c.exitCode == 9 && held(d) == 1 && lines(callsOf(d)).size() == 1);
        EXPECT(giveBackNeverSent(d, kProject, true, wait).empty() && held(d) == 1);
    }
}

// g14 reading P1 (MG-4803 FR-005): the answer came, its file couldn't be written, and the studio stopped before the settlement.
// The record tells that it came (MG-5231's line, stored false), so the answer is named as not kept, once; its amount stays listed
// under MG-4716's title until its settlement, also after the person's `told` line.
int answerUnstoredStopChild(const fs::path& folder, const std::string& projectId) {
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("came, not kept")};
    Options o = options(folder);
    o.failAnswerWriteForTest = true;
    o.afterAnswerStoredForTest = [] { platform::terminateNow(9); };
    auto r = make(p, o);
    if (!r || !r->grantConsent(projectId).ok()) return 3;
    (void)r->send(projectId, kText, mg::ai::SongContent::noSong());
    return 4;
}
void answerStoppedBeforeSettleCase() {
    std::printf("case answer_stopped_before_settle\n");
    const fs::path d = freshDir("answer_unsettled");
    const auto c = runChild({"answer_unstored_stop", pathToUtf8(d), kProject});
    EXPECT(c.kind == platform::RunKind::Exited && c.exitCode == 9);
    OpenCallsRead read = openCallsOf(d, kProject);
    EXPECT(read.calls.size() == 1 && read.answersNotKept.size() == 1);
    if (read.calls.size() == 1 && read.answersNotKept.size() == 1) {
        EXPECT(read.calls[0].group == OpenCallGroup::Held && read.answersNotKept[0].id == read.calls[0].id);
        const std::string text = reopenNoticeText(read);
        EXPECT(text.rfind(kTitle + "\n", 0) == 0 && text.find("These requests for this song were answered") != std::string::npos);
        EXPECT(recordAnswer(d, projectKey(kProject), read.calls[0].id, kTold).ok());
    }
    read = openCallsOf(d, kProject);
    EXPECT(read.calls.size() == 1 && read.answersNotKept.empty());  // told once; the amount stays listed
}

// MG-5306: another studio's running mark, held on its own thread (on Windows a named lock is the thread's own) until the object
// goes away, also when a check fails first. The name is the route's: limitLockName(folder) and the token.
class HeldRunMark {
public:
    HeldRunMark(const fs::path& folder, const std::string& token) {
        std::promise<bool> taken;
        std::future<bool> got = taken.get_future();
        std::future<void> released = release_.get_future();
        const std::string name = "mg-claude-api-run-" + sha256Hex(limitLockName(folder) + "|" + token).substr(0, 16);
        thread_ = std::thread([name, &taken, released = std::move(released)]() mutable {
            platform::NamedProcessLock lock(name);
            taken.set_value(lock.acquire(false));
            released.wait();
        });
        held_ = got.get();
    }
    ~HeldRunMark() {
        release_.set_value();
        thread_.join();
    }
    HeldRunMark(const HeldRunMark&) = delete;
    HeldRunMark& operator=(const HeldRunMark&) = delete;
    bool held() const { return held_; }

private:
    std::promise<void> release_;
    std::thread thread_;
    bool held_ = false;
};

// MG-5306: a running studio stays marked as running for as long as it runs; stray files in running/ don't stop a give-back and
// stay; a studio that marks itself removes the run files of studios that have ended.
void runningMarkCase() {
    std::printf("case running_mark\n");
    EXPECT(!g_self.empty());
    if (g_self.empty()) return;
    const std::string key = projectKey(kProject);
    const auto held = [&](const fs::path& d) {
        const auto details = journalRequestDetails(readAll(d / "projects" / key / "budget-journal.jsonl"));
        std::size_t n = 0;
        if (details.ok())
            for (const auto& r : details.value().requests) n += r.state == JournalRequestState::Dispatched ? 1 : 0;
        return n;
    };
    const auto names = [](const fs::path& dir) {
        std::set<std::string> out;
        std::error_code ec;
        for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) out.insert(pathToUtf8(it->path().filename()));
        return out;
    };
    const auto wait = std::chrono::milliseconds(300);
    {  // US1 (FR-001, SC-001): the studio marked itself on a thread that has ended, and still runs; a reservation made after its start
        // stays booked while it runs, and is given back once after it ended. On Windows the old mark went with its thread.
        const fs::path d = freshDir("running_mark_thread");
        platform::BoundedResult running;
        std::thread t([&] { running = runChild({"studio_marked_on_thread", pathToUtf8(d)}); });
        EXPECT(waitForFile(d / "running.flag"));
        const auto c = runChild({"reserve_stop", pathToUtf8(d), kProject});
        EXPECT(c.kind == platform::RunKind::Exited && c.exitCode == 9 && held(d) == 1);
        const auto before = names(d / "running");
        EXPECT(giveBackNeverSent(d, kProject, true, wait).empty() && held(d) == 1);
        EXPECT(names(d / "running") == before);  // nothing written
        std::ofstream(stopFlag(d)) << "1";
        t.join();
        EXPECT(running.kind == platform::RunKind::Exited && running.exitCode == 0);
        EXPECT(giveBackNeverSent(d, kProject, true, wait).size() == 1 && held(d) == 0);
    }
    {  // US2 (FR-002, SC-002): stray names beside an ended studio's run file don't stop the give-back and are never removed
        const fs::path d = freshDir("running_mark_stray");
        const auto c = runChild({"reserve_stop", pathToUtf8(d), kProject});
        EXPECT(c.kind == platform::RunKind::Exited && c.exitCode == 9 && held(d) == 1);
        { std::ofstream(d / "running" / "notes.txt", std::ios::binary) << "a note"; }
        std::ofstream(d / "running" / "x.run").flush();
        EXPECT(giveBackNeverSent(d, kProject, true, wait).size() == 1 && held(d) == 0);
        const auto left = names(d / "running");
        EXPECT(left == (std::set<std::string>{"notes.txt", "x.run"}));  // the ended studio's file went beside the settlement
        EXPECT(readAll(d / "running" / "notes.txt") == "a note");
    }
    {  // US3 (FR-004, SC-004): a studio that marks itself removes an ended studio's run file and leaves a running one's and a stray file
        const fs::path d = freshDir("running_mark_tidy");
        fs::create_directories(d / "running");
        const std::string ended = "1-0123456789abcdef01234567.run", live = "2-fedcba9876543210fedcba98.run";
        std::ofstream(d / "running" / ended).flush();
        std::ofstream(d / "running" / live).flush();
        { std::ofstream(d / "running" / "notes.txt", std::ios::binary) << "a note"; }
        const HeldRunMark other(d, "fedcba9876543210fedcba98");
        EXPECT(other.held());
        markStudioRunning(d);  // this process, in a folder of its own
        const auto left = names(d / "running");
        EXPECT(left.count(ended) == 0 && left.count(live) == 1 && left.count("notes.txt") == 1 && left.size() == 3);  // and its own
    }
    {  // F1 (edge case): a holding thread that couldn't start is tried again at the next mark; in a child, whose first mark it is
        const fs::path d = freshDir("running_mark_retry");
        const auto c = runChild({"mark_retry", pathToUtf8(d)});
        EXPECT(c.kind == platform::RunKind::Exited && c.exitCode == 0);
    }
}

// MG-5284: a stored paid answer is offered again until the person uses or discards it. Route cases (Qt-free), written before the
// code: each goes red on the code before its task and green after it.
namespace m5284 {
const Json* openLineOf(const std::vector<Json>& ls, const std::string& id) {
    for (const auto& l : ls)
        if (l["event"].asString() == "open" && l["id"].asString() == id) return &l;
    return nullptr;
}
std::vector<std::string> strings(const Json& a) {
    std::vector<std::string> out;
    if (a.isArray())
        for (const auto& v : a.asArray()) out.push_back(v.asString());
    return out;
}
std::int64_t nowMsHere() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
}
const apiroute::UnusedAnswer* byCall(const std::vector<apiroute::UnusedAnswer>& v, const std::string& callId) {
    for (const auto& u : v)
        if (u.callId == callId) return &u;
    return nullptr;
}
// N9: a taken answer's file is `<call id>.<ms>.taken.txt`, the take time in the name; empty path when there is none.
fs::path takenFile(const fs::path& replies, const std::string& callId, std::int64_t* at = nullptr) {
    std::error_code ec;
    for (fs::directory_iterator it(replies, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename()), head = callId + ".", tail = ".taken.txt";
        if (name.rfind(head, 0) != 0 || name.size() <= head.size() + tail.size() || name.compare(name.size() - tail.size(), tail.size(), tail) != 0)
            continue;
        const std::string ms = name.substr(head.size(), name.size() - head.size() - tail.size());
        if (ms.empty() || ms.find_first_not_of("0123456789") != std::string::npos) continue;
        if (at) *at = std::stoll(ms);
        return it->path();
    }
    return {};
}
}  // namespace m5284

// T003 (FR-004, S5, M4): the opening line carries the request's facts, codes and numbers only; an older line without them reads as
// facts unknown.
void requestFactsCase() {
    std::printf("case request_facts\n");
    using namespace m5284;
    const fs::path d = freshDir("mg5284_request_facts");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("CHART create"), okReply("CHART section"), okReply("CHART global"), okReply("an answer"),
                 okReply("brief answer"), okReply("CHART old")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    const std::string typedName = "My Own Lead Guitar";  // a track name the person typed: never on the record
    const std::string text = "Change the part called " + typedName + ".\nBEGIN CHART..END CHART";
    RequestFacts create;
    create.verb = "create";
    create.branch = "main";
    create.dialect = "mgchart-1";
    RequestFacts section;
    section.verb = "section_edit";
    section.branch = "b-2";
    section.baseRevision = "r-17";
    section.occurrence = 2;
    section.lanes = {"bass", "drums"};
    section.ticks = std::make_pair(std::int64_t{960}, std::int64_t{1919});
    RequestFacts global;
    global.verb = "global_change";
    global.branch = "main";
    global.baseRevision = "r-18";
    global.fields = {"tempo", "key"};
    RequestFacts ask;
    ask.verb = "ask";
    RequestFacts brief;
    brief.verb = "brief";
    const SendOutcome c = r->send(kProject, text, mg::ai::SongContent::noSong(), true, {}, create);
    const SendOutcome s = r->send(kProject, text, mg::ai::SongContent::noSong(), true, {}, section);
    const SendOutcome g = r->send(kProject, text, mg::ai::SongContent::noSong(), true, {}, global);
    const SendOutcome a = r->send(kProject, text, mg::ai::SongContent::noSong(), true, {}, ask);
    const SendOutcome b = r->send(kProject, text, mg::ai::SongContent::noSong(), true, {}, brief);
    const SendOutcome old = r->send(kProject, text, mg::ai::SongContent::noSong());  // no facts given: as an older line
    EXPECT(c.ok && s.ok && g.ok && a.ok && b.ok && old.ok && p->seen.size() == 6);
    const auto ls = callLines(d);
    if (const Json* l = openLineOf(ls, c.callRecordId)) {
        EXPECT((*l)["verb"].asString() == "create" && (*l)["branch"].asString() == "main" && (*l)["dialect"].asString() == "mgchart-1");
        EXPECT(!l->contains("base_revision") && !l->contains("occurrence") && !l->contains("lanes") && !l->contains("fields"));
    } else {
        EXPECT(false);
    }
    if (const Json* l = openLineOf(ls, s.callRecordId)) {
        EXPECT((*l)["verb"].asString() == "section_edit" && (*l)["branch"].asString() == "b-2" && (*l)["base_revision"].asString() == "r-17");
        EXPECT((*l)["occurrence"].asInt() == 2 && strings((*l)["lanes"]) == (std::vector<std::string>{"bass", "drums"}));
        EXPECT((*l)["ticks"].isArray() && (*l)["ticks"].size() == 2);
        if ((*l)["ticks"].isArray() && (*l)["ticks"].size() == 2)
            EXPECT((*l)["ticks"].asArray()[0].asInt() == 960 && (*l)["ticks"].asArray()[1].asInt() == 1919);
    } else {
        EXPECT(false);
    }
    if (const Json* l = openLineOf(ls, g.callRecordId)) {
        EXPECT((*l)["verb"].asString() == "global_change" && (*l)["base_revision"].asString() == "r-18");
        EXPECT(strings((*l)["fields"]) == (std::vector<std::string>{"tempo", "key"}));
    } else {
        EXPECT(false);
    }
    if (const Json* l = openLineOf(ls, a.callRecordId)) EXPECT((*l)["verb"].asString() == "ask" && !l->contains("branch"));
    else EXPECT(false);
    if (const Json* l = openLineOf(ls, b.callRecordId)) EXPECT((*l)["verb"].asString() == "brief" && !l->contains("branch"));
    else EXPECT(false);
    if (const Json* l = openLineOf(ls, old.callRecordId)) EXPECT(!l->contains("verb"));
    else EXPECT(false);
    const std::string record = readAll(d / "projects" / projectKey(kProject) / "calls.jsonl");
    EXPECT(record.find(typedName) == std::string::npos && record.find("BEGIN CHART") == std::string::npos);
    EXPECT(record.find("replies") == std::string::npos && record.find(pathToUtf8(d)) == std::string::npos);  // no path
    // what unusedAnswers reads back
    const auto un = unusedAnswers(d, kProject);
    if (const apiroute::UnusedAnswer* u = byCall(un, s.callRecordId)) {
        EXPECT(u->factsKnown && u->facts.verb == "section_edit" && u->facts.branch == "b-2" && u->facts.baseRevision == "r-17");
        EXPECT(u->facts.occurrence == std::optional<std::int64_t>(2) && u->facts.lanes == (std::vector<std::string>{"bass", "drums"}));
        EXPECT(u->facts.ticks == std::make_optional(std::make_pair(std::int64_t{960}, std::int64_t{1919})));
        EXPECT(u->key == projectKey(kProject));
        // N7: the opening line's model, request sha256 and time come with it
        EXPECT(u->model == "claude-test-model" && u->requestSha256 == sha256Hex(text) && u->askedAtMs > 0);
    } else {
        EXPECT(false);
    }
    if (const apiroute::UnusedAnswer* u = byCall(un, c.callRecordId)) EXPECT(u->factsKnown && u->facts.verb == "create" && u->facts.dialect == "mgchart-1");
    else EXPECT(false);
    if (const apiroute::UnusedAnswer* u = byCall(un, old.callRecordId)) EXPECT(!u->factsKnown && u->facts.verb.empty());
    else EXPECT(false);
    {  // third reading, low point: a resend carries the facts of the first opening line of the call it resends
        const fs::path d2 = freshDir("mg5284_request_facts_resend");
        auto p2 = std::make_shared<ScriptProvider>();
        p2->script = {failReply(FailureKind::Cancelled, "cancelled", 0), okReply("CHART section again")};
        auto r2 = make(p2, options(d2));
        EXPECT(r2->grantConsent(kProject).ok());
        r2->failNextCloseForTest();
        p2->during = [&] { r2->cancel(); };
        const SendOutcome first = r2->send(kProject, text, mg::ai::SongContent::noSong(), true, {}, section);
        p2->during = nullptr;
        std::string resendKey;
        for (const auto& l : callLines(d2))
            if (l["event"].asString() == "open" && l["id"].asString() == first.callRecordId) resendKey = l["resend_key"].asString();
        const SendOutcome again = r2->resend(kProject, first.callRecordId, resendKey, text, mg::ai::SongContent::noSong());
        EXPECT(again.ok && again.answerStored && p2->seen.size() == 2);
        const auto ls2 = callLines(d2);
        if (const Json* l = openLineOf(ls2, again.callRecordId)) {
            EXPECT((*l)["resend_of"].asString() == first.callRecordId && (*l)["verb"].asString() == "section_edit");
            EXPECT((*l)["branch"].asString() == "b-2" && (*l)["base_revision"].asString() == "r-17" && (*l)["occurrence"].asInt() == 2);
            EXPECT(strings((*l)["lanes"]) == (std::vector<std::string>{"bass", "drums"}) && (*l)["ticks"].isArray());
        } else {
            EXPECT(false);
        }
        const auto un2 = unusedAnswers(d2, kProject);
        const apiroute::UnusedAnswer* u = byCall(un2, again.callRecordId);
        EXPECT(u && u->factsKnown && u->facts.verb == "section_edit" && u->facts.baseRevision == "r-17");
        const std::string record2 = readAll(d2 / "projects" / projectKey(kProject) / "calls.jsonl");
        EXPECT(record2.find(typedName) == std::string::npos);  // still no text
    }
    {  // third reading, low point: a fact its verb needs is missing: the facts read are given, but not known (never applied)
        const fs::path d3 = freshDir("mg5284_request_facts_partial");
        auto p3 = std::make_shared<ScriptProvider>();
        p3->script = {okReply("CHART create"), okReply("CHART section"), okReply("CHART global"), okReply("an answer")};
        auto r3 = make(p3, options(d3));
        EXPECT(r3->grantConsent(kProject).ok());
        RequestFacts noDialect = create;
        noDialect.dialect.clear();
        RequestFacts noTicks = section;
        noTicks.ticks.reset();
        RequestFacts noFields = global;
        noFields.fields.clear();
        const SendOutcome c3 = r3->send(kProject, text, mg::ai::SongContent::noSong(), true, {}, noDialect);
        const SendOutcome s3 = r3->send(kProject, text, mg::ai::SongContent::noSong(), true, {}, noTicks);
        const SendOutcome g3 = r3->send(kProject, text, mg::ai::SongContent::noSong(), true, {}, noFields);
        const SendOutcome a3 = r3->send(kProject, text, mg::ai::SongContent::noSong(), true, {}, ask);
        EXPECT(c3.answerStored && s3.answerStored && g3.answerStored && a3.answerStored && p3->seen.size() == 4);
        const auto un3 = unusedAnswers(d3, kProject);
        const apiroute::UnusedAnswer* uc = byCall(un3, c3.callRecordId);
        const apiroute::UnusedAnswer* us = byCall(un3, s3.callRecordId);
        const apiroute::UnusedAnswer* ug = byCall(un3, g3.callRecordId);
        const apiroute::UnusedAnswer* ua = byCall(un3, a3.callRecordId);
        EXPECT(uc && !uc->factsKnown && uc->facts.verb == "create");
        EXPECT(us && !us->factsKnown && us->facts.verb == "section_edit" && us->facts.occurrence == std::optional<std::int64_t>(2));
        EXPECT(ug && !ug->factsKnown && ug->facts.verb == "global_change");
        EXPECT(ua && ua->factsKnown && ua->facts.verb == "ask");  // a Question needs no facts; it is never applied (verb)
    }
}

// T004 (FR-001, FR-002, S1): unused -> taken -> used, and taken -> unused, by key and call; no record line, no journal change.
void takenStateCase() {
    std::printf("case taken_state\n");
    using namespace m5284;
    const fs::path d = freshDir("mg5284_taken_state");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("CHART one")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    const SendOutcome one = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(one.ok && one.answerStored);
    const std::string key = projectKey(kProject);
    const fs::path project = d / "projects" / key, replies = project / "replies";
    const std::string record = readAll(project / "calls.jsonl"), journal = readAll(project / "budget-journal.jsonl");
    const std::int64_t before = nowMsHere();
    std::int64_t mine = -1;  // M1: the take time this window got back
    EXPECT(takeAnswer(d, key, "api-call-1", &mine) == TakeResult::Taken);
    const std::int64_t after = nowMsHere();
    std::int64_t at = -1;
    const fs::path taken = takenFile(replies, "api-call-1", &at);
    EXPECT(!fs::exists(replies / "api-call-1.txt") && !taken.empty() && at >= before && at <= after && mine == at);  // N9: one rename, time in the name
    EXPECT(readAll(taken) == "CHART one");
    EXPECT(takeAnswer(d, key, "api-call-1") == TakeResult::NotUnused);  // not unused any more: another window has it
    EXPECT(takeAnswer(d, key, "api-call-7") == TakeResult::NotUnused);  // no such answer
    EXPECT(!settleTaken(d, key, "api-call-7", at) && !giveBackTaken(d, key, "api-call-7", at) && !giveBackFoundTaken(d, key, "api-call-7"));
    {
        const auto un = unusedAnswers(d, kProject);
        const apiroute::UnusedAnswer* u = byCall(un, "api-call-1");
        EXPECT(u && u->taken && u->key == key && u->takenAt == at && u->answer == "api-call-1");
    }
    EXPECT(!giveBackTaken(d, key, "api-call-1", at - 1) && !settleTaken(d, key, "api-call-1", at - 1));  // M1: only the file it made
    EXPECT(giveBackTaken(d, key, "api-call-1", at));  // the taker's own give-back, at once (N2)
    EXPECT(fs::exists(replies / "api-call-1.txt") && takenFile(replies, "api-call-1").empty());
    {
        const auto un = unusedAnswers(d, kProject);
        const apiroute::UnusedAnswer* u = byCall(un, "api-call-1");
        EXPECT(u && !u->taken);
    }
    failNextTakeRenameForTest();  // V4: the system refuses the rename of an unused file: not "another window has it"
    EXPECT(takeAnswer(d, key, "api-call-1") == TakeResult::NotRenamed);
    EXPECT(fs::exists(replies / "api-call-1.txt") && takenFile(replies, "api-call-1").empty());
    {  // M1: a late give-back of an earlier take never undoes a later take of the same answer
        std::int64_t second = -1;
        EXPECT(takeAnswer(d, key, "api-call-1", &second) == TakeResult::Taken && second > at);  // a second take gets another name
        EXPECT(!giveBackTaken(d, key, "api-call-1", at) && !settleTaken(d, key, "api-call-1", at));  // the first take's time
        std::int64_t still = -1;
        EXPECT(!fs::exists(replies / "api-call-1.txt") && !takenFile(replies, "api-call-1", &still).empty() && still == second);
        EXPECT(giveBackTaken(d, key, "api-call-1", second));
    }
    std::int64_t last = -1;
    EXPECT(takeAnswer(d, key, "api-call-1", &last) == TakeResult::Taken && settleTaken(d, key, "api-call-1", last));
    EXPECT(fs::exists(replies / "api-call-1.used.txt") && takenFile(replies, "api-call-1").empty());
    EXPECT(!settleTaken(d, key, "api-call-1", last) && !giveBackTaken(d, key, "api-call-1", last) && unusedAnswers(d, kProject).empty());
    EXPECT(readAll(project / "calls.jsonl") == record && readAll(project / "budget-journal.jsonl") == journal);
    EXPECT(p->seen.size() == 1);
    {  // N9: the mark is later than the clock: the name holds the mark's time, never the earlier clock
        const fs::path d9 = freshDir("mg5284_taken_state_clock");
        auto p9 = std::make_shared<ScriptProvider>();
        p9->script = {okReply("CHART clock")};
        auto r9 = make(p9, options(d9));
        EXPECT(r9->grantConsent(kProject).ok());
        EXPECT(r9->send(kProject, kText, mg::ai::SongContent::noSong()).answerStored);  // this process is marked in d9 now
        std::int64_t markedAt = -1;
        std::error_code ec;
        for (fs::directory_iterator it(d9 / "running", ec), end; !ec && it != end; it.increment(ec)) {
            const std::string name = pathToUtf8(it->path().filename());
            if (const auto dash = name.find('-'); dash != std::string::npos) markedAt = std::stoll(name.substr(0, dash));
        }
        EXPECT(markedAt > 1000);
        setTakeClockForTest(1000);  // a clock set far back
        std::int64_t at9 = -1;
        const TakeResult took = takeAnswer(d9, key, "api-call-1", &at9);
        setTakeClockForTest(0);
        EXPECT(took == TakeResult::Taken && at9 == markedAt);
        std::int64_t inName = -1;
        EXPECT(!takenFile(d9 / "projects" / key / "replies", "api-call-1", &inName).empty() && inName == markedAt);
    }
    if (!g_self.empty()) {  // N1: the studio can't mark itself as running: nothing is taken (a child, so the mark is its first)
        const fs::path dm = freshDir("mg5284_taken_state_not_marked");
        const auto made = runChild({"new_song_answer", pathToUtf8(dm)});
        EXPECT(made.kind == platform::RunKind::Exited && made.exitCode == 0);
        const std::string songKey = projectKey("new-song-give-back");
        const auto c = runChild({"take_not_marked", pathToUtf8(dm), songKey});
        EXPECT(c.kind == platform::RunKind::Exited && c.exitCode == 0);
        EXPECT(fs::exists(dm / "projects" / songKey / "replies" / "api-call-1.txt") && takenFile(dm / "projects" / songKey / "replies", "api-call-1").empty());
    } else {
        EXPECT(false);
    }
}

// T005 (FR-015, M2): a taken answer's name is known everywhere an answer's name is: privacy (Delete all records) and money (the
// disk checks before a resend, a give-back of amounts and a store).
void takenNameKnownCase() {
    std::printf("case taken_name_known\n");
    using namespace m5284;
    const std::string key = projectKey(kProject);
    {  // forgetAnswers removes a taken answer's text
        const fs::path d = freshDir("mg5284_taken_forget");
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("CHART private")};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).answerStored);
        EXPECT(takeAnswer(d, key, "api-call-1") == TakeResult::Taken);
        const fs::path replies = d / "projects" / key / "replies";
        EXPECT(!takenFile(replies, "api-call-1").empty());
        // V3: taken names whose take time can't be read are known too, so their text goes as well
        { std::ofstream(replies / "api-call-2.taken.txt", std::ios::binary) << "CHART private two"; }
        { std::ofstream(replies / "api-call-3-2.x17.taken.txt", std::ios::binary) << "CHART private three"; }
        {
            const auto un = unusedAnswers(d, kProject);
            const apiroute::UnusedAnswer* two = byCall(un, "api-call-2");
            const apiroute::UnusedAnswer* three = byCall(un, "api-call-3");
            EXPECT(two && two->taken && two->takenAt == -1 && two->answer == "api-call-2");
            EXPECT(three && three->taken && three->takenAt == -1 && three->answer == "api-call-3-2");
        }
        forgetAnswers(d, kProject);
        EXPECT(takenFile(replies, "api-call-1").empty());
        EXPECT(!fs::exists(replies / "api-call-2.taken.txt") && !fs::exists(replies / "api-call-3-2.x17.taken.txt"));
    }
    {  // a resend of an open call whose taken answer is on disk is refused
        const fs::path d = freshDir("mg5284_taken_resend");
        auto p = std::make_shared<ScriptProvider>();
        p->script = {failReply(FailureKind::Cancelled, "cancelled", 0), okReply("never")};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        r->failNextCloseForTest();
        p->during = [&] { r->cancel(); };
        const SendOutcome first = r->send(kProject, kText, mg::ai::SongContent::noSong());
        p->during = nullptr;
        const fs::path project = d / "projects" / key;
        std::string resendKey;
        for (const auto& l : lines(project / "calls.jsonl"))
            if (l["event"].asString() == "open" && l["id"].asString() == first.callRecordId) resendKey = l["resend_key"].asString();
        fs::create_directories(project / "replies");
        { std::ofstream(project / "replies" / (first.callRecordId + ".1700000000000.taken.txt"), std::ios::binary) << "paid answer"; }
        const SendOutcome no = r->resend(kProject, first.callRecordId, resendKey, kText, mg::ai::SongContent::noSong());
        EXPECT(!no.providerCalled && p->seen.size() == 1 && no.failureCode == "route.api.resend_answered");
    }
    {  // a store never takes the name of a taken answer
        const fs::path d = freshDir("mg5284_taken_store");
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("first"), okReply("second")};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).answerStored);
        const fs::path replies = d / "projects" / key / "replies";
        { std::ofstream(replies / "api-call-2.1700000000000.taken.txt", std::ios::binary) << "an older taken answer"; }
        const SendOutcome two = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(two.answerStored && pathFromUtf8(two.answerFile) == replies / "api-call-2-2.txt");
        EXPECT(readAll(replies / "api-call-2.1700000000000.taken.txt") == "an older taken answer");
    }
    {  // V2: an old api-call-2.txt from before a lost record beside the new api-call-2-2.txt; key and call don't name one file
        const fs::path d = freshDir("mg5284_taken_pair");
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("first"), okReply("CHART new")};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kProject).ok());
        EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).answerStored);
        const fs::path replies = d / "projects" / key / "replies";
        { std::ofstream(replies / "api-call-2.txt", std::ios::binary) << "CHART old"; }
        RequestFacts create;
        create.verb = "create";
        create.branch = "main";
        create.dialect = "mgchart-1";
        const SendOutcome two = r->send(kProject, kText, mg::ai::SongContent::noSong(), true, {}, create);
        EXPECT(two.answerStored && pathFromUtf8(two.answerFile) == replies / "api-call-2-2.txt");
        const apiroute::UnusedAnswer* oldOne = nullptr;
        const apiroute::UnusedAnswer* newOne = nullptr;
        const auto un = unusedAnswers(d, kProject);
        for (const auto& u : un) {
            if (u.answer == "api-call-2") oldOne = &u;
            if (u.answer == "api-call-2-2") newOne = &u;
        }
        EXPECT(newOne && newOne->state == "whole" && newOne->applicable && newOne->factsKnown && newOne->facts.verb == "create");
        EXPECT(oldOne && oldOne->state.empty() && !oldOne->applicable && !oldOne->factsKnown);  // its text isn't the answer line's
        std::int64_t at22 = -1;
        EXPECT(takeAnswer(d, key, "api-call-2-2", &at22) == TakeResult::Taken);  // the take names exactly one file
        EXPECT(fs::exists(replies / "api-call-2.txt") && !fs::exists(replies / "api-call-2-2.txt") && !takenFile(replies, "api-call-2-2").empty());
        EXPECT(takenFile(replies, "api-call-2").empty());
        EXPECT(giveBackTaken(d, key, "api-call-2-2", at22) && fs::exists(replies / "api-call-2-2.txt") && fs::exists(replies / "api-call-2.txt"));
    }
    if (!g_self.empty()) {  // an amount whose request has a taken answer on disk is not given back
        const fs::path d = freshDir("mg5284_taken_give_back_amount");
        const auto c = runChild({"reserve_stop", pathToUtf8(d), kProject});
        EXPECT(c.kind == platform::RunKind::Exited && c.exitCode == 9);
        fs::create_directories(d / "projects" / key / "replies");
        { std::ofstream(d / "projects" / key / "replies" / "api-call-1.1700000000000.taken.txt", std::ios::binary) << "paid answer"; }
        const std::string journal = readAll(d / "projects" / key / "budget-journal.jsonl");
        EXPECT(giveBackNeverSent(d, kProject, true, std::chrono::milliseconds(300)).empty());
        EXPECT(readAll(d / "projects" / key / "budget-journal.jsonl") == journal);
    } else {
        EXPECT(false);
    }
}

// T006 (FR-008, M1; built by MG-5231, a guard only): an answer that ended with the model's own end of turn is whole also after
// Cancel; one cut by the output limit stays cut off.
void wholeAfterCancelCase() {
    std::printf("case whole_after_cancel\n");
    const fs::path d = freshDir("mg5284_whole_after_cancel");
    auto p = std::make_shared<ScriptProvider>();
    StructuredResponse cut = okReply("half of it");
    cut.stopReason = StopReason::MaxTokens;
    p->script = {okReply("CHART whole"), cut};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    p->during = [&] { r->cancel(); };
    const SendOutcome whole = r->send(kProject, kText, mg::ai::SongContent::noSong());
    const SendOutcome half = r->send(kProject, kText, mg::ai::SongContent::noSong());
    p->during = nullptr;
    const auto ls = callLines(d);
    const Json* w = answerLine(ls, whole.callRecordId);
    const Json* h = answerLine(ls, half.callRecordId);
    EXPECT(whole.cancelled && whole.answerStored && w && (*w)["state"].asString() == "whole");
    EXPECT(half.answerStored && h && (*h)["state"].asString() == "cut_off");
}

// T007 (FR-009, S2): the answers of new songs that were never stored are listed until the song-stored mark is complete; songs
// without a workspace are never listed.
void newSongAnswersCase() {
    std::printf("case new_song_answers\n");
    using namespace m5284;
    const fs::path d = freshDir("mg5284_new_song_answers");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("CHART new one"), okReply("CHART new two"), okReply("shared song answer"), okReply("stored song answer")};
    auto r = make(p, options(d));
    const std::string first = "new-song-1", second = "new-song-2";
    EXPECT(r->grantConsent(first).ok() && r->grantConsent(second).ok() && r->grantConsent(kSharedSongKey).ok() && r->grantConsent(kProject).ok());
    RequestFacts create;
    create.verb = "create";
    create.branch = "main";
    create.dialect = "mgchart-1";
    const SendOutcome one = r->send(first, kText, mg::ai::SongContent::noSong(), false, {}, create);
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));  // the second is newer by its time
    const SendOutcome two = r->send(second, kText, mg::ai::SongContent::noSong(), false, {}, create);
    const SendOutcome shared = r->send(kSharedSongKey, kText, mg::ai::SongContent::noSong(), false);
    const SendOutcome stored = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(one.answerStored && two.answerStored && shared.answerStored && stored.answerStored);
    const std::string k1 = projectKey(first), k2 = projectKey(second);
    {
        const auto list = newSongAnswers(d);
        EXPECT(list.size() == 2);
        if (list.size() == 2) {
            EXPECT(list[0].key == k2 && list[1].key == k1 && list[0].newSong && list[1].newSong);  // newest first
            EXPECT(list[0].text == "CHART new two" && list[1].text == "CHART new one");
            EXPECT(list[0].answer == "api-call-2" && list[1].answer == "api-call-1" && list[0].factsKnown && list[1].factsKnown);
            EXPECT(list[0].storingIn.empty() && list[1].storingIn.empty());
        }
    }
    EXPECT(takeAnswer(d, k1, "api-call-1") == TakeResult::Taken);  // a taken answer of a new song is still listed, as taken
    {
        const auto list = newSongAnswers(d);
        EXPECT(list.size() == 2 && list[1].taken);
    }
    const fs::path mark = d / "projects" / k1 / "song-stored";
    // only a song id: an empty id, a path, a line break or a key that isn't one is refused, and nothing is written
    EXPECT(!markSongStoring(d, k1, "").ok() && !markSongStored(d, k1, "").ok());
    EXPECT(!markSongStoring(d, k1, "C:/Songs/song-0042").ok() && !markSongStoring(d, k1, "songs\\song-0042").ok());
    EXPECT(!markSongStoring(d, k1, "song-0042\nstored in song-0043").ok() && !markSongStoring(d, "../x", "song-0042").ok());
    EXPECT(!fs::exists(mark));
    EXPECT(markSongStoring(d, k1, "song-0042").ok());
    EXPECT(readAll(mark).find("being stored in song-0042") != std::string::npos);
    {
        const auto list = newSongAnswers(d);  // not complete yet: still a new song's, with the id it is being stored in
        EXPECT(list.size() == 2 && list[1].key == k1 && list[1].storingIn == "song-0042");
    }
    EXPECT(storedSongAnswers(d, "song-0042").empty());  // only a completed mark names a stored song
    // core reading section 2, gap 3: while k1 has a taken answer, its mark is never replaced with another song's id
    {
        const std::string before = readAll(mark);
        EXPECT(!markSongStoring(d, k1, "song-0099").ok() && !markSongStored(d, k1, "song-0099").ok());
        EXPECT(readAll(mark) == before);
        EXPECT(markSongStoring(d, k1, "song-0042").ok());  // the same id may be written again
    }
    {  // reader's finding 5: the caller names the answer it holds taken itself; only that one doesn't count
        EXPECT(!markSongStoring(d, k1, "song-0099", "api-call-2").ok());
        EXPECT(markSongStoring(d, k1, "song-0099", "api-call-1").ok());
        EXPECT(readAll(mark).find("being stored in song-0099") != std::string::npos);
        EXPECT(markSongStoring(d, k1, "song-0042", "api-call-1").ok());  // back to this case's song
    }
    EXPECT(markSongStored(d, k1, "song-0042").ok());
    const std::string done = readAll(mark);
    EXPECT(done.find("song-0042") != std::string::npos && done.find("being stored") == std::string::npos);
    EXPECT(done.find('/') == std::string::npos && done.find('\\') == std::string::npos);  // only the id, no path
    {
        const auto list = newSongAnswers(d);
        EXPECT(list.size() == 1 && list[0].key == k2);
    }
    {  // the stored song finds the answers of the new song it was through its mark
        const auto mine = storedSongAnswers(d, "song-0042");
        EXPECT(mine.size() == 1 && mine[0].key == k1 && mine[0].answer == "api-call-1" && mine[0].taken && !mine[0].newSong);
        EXPECT(storedSongAnswers(d, "song-9999").empty());
    }
    {  // V2: a file whose text isn't the one its answer line names gets neither the state nor the facts
        { std::ofstream(d / "projects" / k2 / "replies" / "api-call-2.txt", std::ios::binary | std::ios::trunc) << "CHART changed by hand"; }
        const auto list = newSongAnswers(d);
        EXPECT(list.size() == 1 && list[0].state.empty() && !list[0].factsKnown && !list[0].applicable);
    }
    {  // core reading, section 2: a new song's record is missing, or its opening line damaged: not offered, but named with count and folder
        const fs::path du = freshDir("mg5284_new_song_unread");
        auto pu = std::make_shared<ScriptProvider>();
        pu->script = {okReply("CHART lost one"), okReply("CHART lost two"), okReply("CHART kept"), okReply("song answer")};
        auto ru = make(pu, options(du));
        const std::string lost1 = "new-song-lost-1", lost2 = "new-song-lost-2", kept = "new-song-kept";
        EXPECT(ru->grantConsent(lost1).ok() && ru->grantConsent(lost2).ok() && ru->grantConsent(kept).ok() && ru->grantConsent(kProject).ok());
        EXPECT(ru->send(lost1, kText, mg::ai::SongContent::noSong(), false).answerStored);
        EXPECT(ru->send(lost2, kText, mg::ai::SongContent::noSong(), false).answerStored);
        EXPECT(ru->send(kept, kText, mg::ai::SongContent::noSong(), false).answerStored);
        EXPECT(ru->send(kProject, kText, mg::ai::SongContent::noSong()).answerStored);  // a song with a folder, record whole
        EXPECT(newSongAnswersUnread(du).count == 0);
        std::error_code ec;
        fs::remove(du / "projects" / projectKey(lost1) / "calls.jsonl", ec);
        { std::ofstream(du / "projects" / projectKey(lost2) / "calls.jsonl", std::ios::binary | std::ios::trunc) << "{\"event\":\"op\n"; }
        const auto list = newSongAnswers(du);
        EXPECT(list.size() == 1 && list[0].key == projectKey(kept));  // the two can't be told: never offered
        const UnreadAnswers unread = newSongAnswersUnread(du);
        EXPECT(unread.count == 2 && fs::path(pathFromUtf8(unread.folder)) == fs::path(du / "projects").make_preferred());
        // core reading section 2, gap 2: a song-stored mark that is there but can't be read is never "no mark": shown, Apply off
        const fs::path keptMark = du / "projects" / projectKey(kept) / "song-stored";
        { std::ofstream(keptMark, std::ios::binary) << "something else"; }
        {
            const auto marked = newSongAnswers(du);
            EXPECT(marked.size() == 1 && marked[0].markUnreadable && !marked[0].applicable && marked[0].storingIn.empty());
        }
        fs::remove(keptMark, ec);
        fs::create_directories(keptMark, ec);  // a folder in its place: it can't be read
        {
            const auto marked = newSongAnswers(du);
            EXPECT(marked.size() == 1 && marked[0].markUnreadable && !marked[0].applicable);
        }
        fs::remove_all(keptMark, ec);
        {
            const auto fresh = newSongAnswers(du);
            EXPECT(fresh.size() == 1 && !fresh[0].markUnreadable && fresh[0].applicable);  // no mark: offered as before
        }
    }
}

// T008 (FR-014, FR-016, S4, ruling 498, N6): a booked call whose answer file is stored and that has a kept line leaves the open
// list, its amount still booked; no closing line is written.
void keptLineOpenListCase() {
    std::printf("case kept_line_open_list\n");
    const fs::path d = freshDir("mg5284_kept_line_open_list");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("CHART kept")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    r->failNextCloseForTest();  // booked, answer stored, no closing line
    const SendOutcome one = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(one.answerStored && !hasClose(callLines(d), one.callRecordId));
    const std::string key = projectKey(kProject);
    const fs::path journalFile = d / "projects" / key / "budget-journal.jsonl";
    const std::string journal = readAll(journalFile);
    EXPECT(openCallsOf(d, kProject).calls.size() == 1);
    EXPECT(recordAnswer(d, key, one.callRecordId, kInSong).ok());
    EXPECT(openCallsOf(d, kProject).calls.empty());
    EXPECT(!hasClose(callLines(d), one.callRecordId));  // N6: the kept line alone takes it off the list
    EXPECT(readAll(journalFile) == journal);  // the amount stays booked
    EXPECT(p->seen.size() == 1);
}

// T009 children. A child that makes a new song's stored answer (api-call-1) and ends, so the checking program never marks itself
// running in that folder; a child that takes it and ends; a child that takes it and runs until told (N1); a child that finds it.
const char* const kGiveBackSong = "new-song-give-back";
int newSongAnswerChild(const fs::path& folder) {
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("CHART new")};
    auto r = make(p, options(folder));
    if (!r->grantConsent(kGiveBackSong).ok()) return 3;
    return r->send(kGiveBackSong, kText, mg::ai::SongContent::noSong(), false).answerStored ? 0 : 4;
}
int takeOnceChild(const fs::path& folder, const std::string& key) {
    return takeAnswer(folder, key, "api-call-1") == TakeResult::Taken ? 0 : 5;
}
int takeHoldChild(const fs::path& folder, const std::string& key) {
    if (takeAnswer(folder, key, "api-call-1") != TakeResult::Taken) return 5;
    std::ofstream(folder / "running.flag") << "1";
    waitForStop(folder);
    return 0;
}
int takeNotMarkedChild(const fs::path& folder, const std::string& key) {  // T004 (N1): the mark fails, so nothing is taken
    failNextMarkThreadStartForTest();
    return takeAnswer(folder, key, "api-call-1") == TakeResult::NotMarked ? 0 : 5;
}
const char* const kFolderSong = "song-with-a-folder";
int folderSongAnswerChild(const fs::path& folder) {  // a stored song's answer (its opening line says a song was stored)
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("CHART song")};
    auto r = make(p, options(folder));
    if (!r->grantConsent(kFolderSong).ok()) return 3;
    return r->send(kFolderSong, kText, mg::ai::SongContent::noSong(), true).answerStored ? 0 : 4;
}
int findTakenChild(const fs::path& folder, const std::string& key) {  // 0: given back; 1: it stays taken
    return giveBackFoundTaken(folder, key, "api-call-1") ? 0 : 1;
}

// T009 (FR-009, S3, ruling 508, V1, N1, N2, N9): a new song's answer found taken is given back only when every studio running at its
// take time has ended, this studio included; the finding is done by a new child, started after the others have ended. The taker gives
// it back at once; a studio that took it and never sent counts as running; when it can't be told, or the take time can't be read, it
// stays taken.
void takenGiveBackCase() {
    std::printf("case taken_give_back\n");
    using namespace m5284;
    EXPECT(!g_self.empty());
    if (g_self.empty()) return;
    const std::string key = projectKey(kGiveBackSong);
    const auto exitCode = [](const platform::BoundedResult& c) { return c.kind == platform::RunKind::Exited ? c.exitCode : -1; };
    const auto childAnswer = [&](const std::string& name) {  // made by a child that has ended
        const fs::path d = freshDir(name);
        EXPECT(exitCode(runChild({"new_song_answer", pathToUtf8(d)})) == 0);
        return d;
    };
    const auto found = [&](const fs::path& d) { return exitCode(runChild({"find_taken", pathToUtf8(d), key})); };
    {  // another studio was running when the answer was taken: it stays taken until that studio has ended
        const fs::path d = childAnswer("mg5284_taken_give_back");
        const fs::path replies = d / "projects" / key / "replies";
        platform::BoundedResult running;
        std::thread t([&] { running = runChild({"studio_running", pathToUtf8(d)}); });
        EXPECT(waitForFile(d / "running.flag"));
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        EXPECT(exitCode(runChild({"take_once", pathToUtf8(d), key})) == 0);
        EXPECT(!takenFile(replies, "api-call-1").empty());
        EXPECT(found(d) == 1 && !takenFile(replies, "api-call-1").empty());  // it still runs: stays taken
        std::ofstream(stopFlag(d)) << "1";
        t.join();
        EXPECT(exitCode(running) == 0);
        EXPECT(found(d) == 0 && fs::exists(replies / "api-call-1.txt") && takenFile(replies, "api-call-1").empty());
    }
    {  // N2: the taker gives it back at once, also while another studio runs
        const fs::path d = childAnswer("mg5284_taken_give_back_own");
        const fs::path replies = d / "projects" / key / "replies";
        platform::BoundedResult running;
        std::thread t([&] { running = runChild({"studio_running", pathToUtf8(d)}); });
        EXPECT(waitForFile(d / "running.flag"));
        std::int64_t own = -1;
        EXPECT(takeAnswer(d, key, "api-call-1", &own) == TakeResult::Taken);
        EXPECT(giveBackTaken(d, key, "api-call-1", own) && fs::exists(replies / "api-call-1.txt"));
        std::ofstream(stopFlag(d)) << "1";
        t.join();
    }
    {  // N1: a child studio takes it and never sends: it counts as running, so the answer stays taken while it runs
        const fs::path d = childAnswer("mg5284_taken_give_back_no_send");
        const fs::path replies = d / "projects" / key / "replies";
        platform::BoundedResult taker;
        std::thread t([&] { taker = runChild({"take_hold", pathToUtf8(d), key}); });
        EXPECT(waitForFile(d / "running.flag"));
        EXPECT(!takenFile(replies, "api-call-1").empty());
        EXPECT(found(d) == 1 && !takenFile(replies, "api-call-1").empty());
        std::ofstream(stopFlag(d)) << "1";
        t.join();
        EXPECT(exitCode(taker) == 0);
        EXPECT(found(d) == 0 && fs::exists(replies / "api-call-1.txt"));
    }
    {  // M2: the taker still runs and the record is gone, then damaged: it counts as a new song's, so it stays taken
        const fs::path d = childAnswer("mg5284_taken_give_back_record_gone");
        const fs::path replies = d / "projects" / key / "replies", calls = d / "projects" / key / "calls.jsonl";
        platform::BoundedResult taker;
        std::thread t([&] { taker = runChild({"take_hold", pathToUtf8(d), key}); });
        EXPECT(waitForFile(d / "running.flag"));
        std::error_code ec;
        fs::remove(calls, ec);
        EXPECT(!ec && !fs::exists(calls));
        EXPECT(found(d) == 1 && !takenFile(replies, "api-call-1").empty());  // missing record: a new song's
        { std::ofstream(calls, std::ios::binary) << "{\"schema\":\"mg.studio_api_call/1\",\"event\":\"op\n"; }
        EXPECT(found(d) == 1 && !takenFile(replies, "api-call-1").empty());  // damaged record: a new song's
        std::ofstream(stopFlag(d)) << "1";
        t.join();
        EXPECT(exitCode(taker) == 0);
        EXPECT(found(d) == 0 && fs::exists(replies / "api-call-1.txt"));  // the taker has ended: the new song's rule gives it back
    }
    {  // V1: taken by this studio, found by this studio (a second New song window of it): it stays taken
        const fs::path d = freshDir("mg5284_taken_give_back_same_studio");
        const fs::path replies = d / "projects" / key / "replies";
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("CHART new")};
        auto r = make(p, options(d));
        EXPECT(r->grantConsent(kGiveBackSong).ok());
        EXPECT(r->send(kGiveBackSong, kText, mg::ai::SongContent::noSong(), false).answerStored);
        EXPECT(takeAnswer(d, key, "api-call-1") == TakeResult::Taken);
        EXPECT(!giveBackFoundTaken(d, key, "api-call-1") && !takenFile(replies, "api-call-1").empty());
        EXPECT(found(d) == 1 && !takenFile(replies, "api-call-1").empty());  // this studio still runs: not for a child either
    }
    {  // a song with a folder is guarded by its lock: its answer found taken is given back although another studio runs; once its
       // record can't be read, it counts as a new song's and stays taken while that studio runs
        const fs::path d = freshDir("mg5284_taken_give_back_folder_song");
        EXPECT(exitCode(runChild({"folder_song_answer", pathToUtf8(d)})) == 0);
        const std::string songKey = projectKey(kFolderSong);
        const fs::path replies = d / "projects" / songKey / "replies", calls = d / "projects" / songKey / "calls.jsonl";
        platform::BoundedResult running;
        std::thread t([&] { running = runChild({"studio_running", pathToUtf8(d)}); });
        EXPECT(waitForFile(d / "running.flag"));
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        EXPECT(exitCode(runChild({"take_once", pathToUtf8(d), songKey})) == 0);
        EXPECT(exitCode(runChild({"find_taken", pathToUtf8(d), songKey})) == 0 && fs::exists(replies / "api-call-1.txt"));
        EXPECT(exitCode(runChild({"take_once", pathToUtf8(d), songKey})) == 0);
        std::error_code ec;
        fs::rename(calls, d / "calls-away.jsonl", ec);
        fs::create_directories(calls, ec);  // a folder in the record's place: it can't be read
        EXPECT(exitCode(runChild({"find_taken", pathToUtf8(d), songKey})) == 1 && !takenFile(replies, "api-call-1").empty());
        std::ofstream(stopFlag(d)) << "1";
        t.join();
        EXPECT(exitCode(running) == 0);
    }
    {  // which studios run can't be told: stays taken
        const fs::path d = childAnswer("mg5284_taken_give_back_unknown");
        EXPECT(exitCode(runChild({"take_once", pathToUtf8(d), key})) == 0);
        std::error_code ec;
        fs::remove_all(d / "running", ec);
        { std::ofstream(d / "running", std::ios::binary) << "a file in the folder's place"; }
        EXPECT(found(d) == 1 && !takenFile(d / "projects" / key / "replies", "api-call-1").empty());
    }
    {  // N9: a taken name without a readable time (as an older or broken name) stays taken; nobody else runs
        const fs::path d = childAnswer("mg5284_taken_give_back_no_time");
        const fs::path replies = d / "projects" / key / "replies";
        fs::rename(replies / "api-call-1.txt", replies / "api-call-1.taken.txt");
        EXPECT(found(d) == 1 && fs::exists(replies / "api-call-1.taken.txt"));
    }
}

MG_TEST_MAIN_ARGS(api_verb_route_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    if (argc > 0 && argv[0]) g_self = argv[0];  // MG-5277: the runner starts its own children
    if (which == "all") {
        sendCase();
        otherModelCase();
    costByTheNameCase();
    costAboveTheReservationCase();
    costOfAnAnswerNotUsedCase();
        consentCase();
        consentTextCase();
        refusalCases();
        spendCase();
        costWithoutUsageCase();
        declinedAnswerCase();
        currencyCase();
        longPromptCase();
        uncertainCases();
        busyCase();
        replyIsNotStoredCase();
        answerStoredFirstCase();
        resendAfterAnswerFileCase();
        unusedAnswersOrderCase();
        answerFolderProbeCase();
        otherModelsAnswerStoredCase();
        answerRecordGoneCase();
        retireCase();
        accountCase();
        poolCase();
        mg4716Cases();
        costRecordCase();
        costRecordLostAmountsCase();
        costRecordClockCase();
        answersCase();
        answersWithoutClosingLineCase();
        answersNoticeCase();
        damagedRecordCase();
        reserveWithoutRecordCase();
        answerStoppedBeforeSettleCase();
        runningMarkCase();
        requestFactsCase();  // MG-5284
        takenStateCase();
        takenNameKnownCase();
        wholeAfterCancelCase();
        newSongAnswersCase();
        keptLineOpenListCase();
        takenGiveBackCase();
        keptClosingLineCase();
        keptLineOfALostRecordCase();
    } else if (which == "kept_closing_line") {  // MG-5228
        keptClosingLineCase();
    } else if (which == "kept_line_of_a_lost_record") {
        keptLineOfALostRecordCase();
    } else if (which == "answer_stored_first") {
        answerStoredFirstCase();
        resendAfterAnswerFileCase();
        unusedAnswersOrderCase();
        answerFolderProbeCase();
        otherModelsAnswerStoredCase();
        answerRecordGoneCase();
    } else if (which == "reserve_without_record") {
        reserveWithoutRecordCase();
    } else if (which == "reserve_stop" && argc > 3) {  // MG-5277's children
        return reserveStopChild(fs::path(argv[2]), argv[3]);
    } else if (which == "sent_stop" && argc > 3) {
        return sentStopChild(fs::path(argv[2]), argv[3]);
    } else if (which == "reserve_hold" && argc > 3) {
        return reserveHoldChild(fs::path(argv[2]), argv[3]);
    } else if (which == "answer_unstored_stop" && argc > 3) {  // g14 P1's child
        return answerUnstoredStopChild(fs::path(argv[2]), argv[3]);
    } else if (which == "studio_running" && argc > 2) {
        return studioRunningChild(fs::path(argv[2]));
    } else if (which == "mark_retry" && argc > 2) {  // MG-5306 F1
        return markRetryChild(fs::path(argv[2]));
    } else if (which == "studio_marked_on_thread" && argc > 2) {  // MG-5306
        return studioMarkedOnThreadChild(fs::path(argv[2]));
    } else if (which == "running_mark") {
        runningMarkCase();
    } else if (which == "request_facts") {  // MG-5284
        requestFactsCase();
    } else if (which == "taken_state") {
        takenStateCase();
    } else if (which == "taken_name_known") {
        takenNameKnownCase();
    } else if (which == "whole_after_cancel") {
        wholeAfterCancelCase();
    } else if (which == "new_song_answers") {
        newSongAnswersCase();
    } else if (which == "kept_line_open_list") {
        keptLineOpenListCase();
    } else if (which == "taken_give_back") {
        takenGiveBackCase();
    } else if (which == "take_hold" && argc > 3) {  // MG-5284 T009's child (N1)
        return takeHoldChild(fs::path(argv[2]), argv[3]);
    } else if (which == "take_once" && argc > 3) {  // MG-5284 T009's children
        return takeOnceChild(fs::path(argv[2]), argv[3]);
    } else if (which == "find_taken" && argc > 3) {
        return findTakenChild(fs::path(argv[2]), argv[3]);
    } else if (which == "new_song_answer" && argc > 2) {
        return newSongAnswerChild(fs::path(argv[2]));
    } else if (which == "folder_song_answer" && argc > 2) {
        return folderSongAnswerChild(fs::path(argv[2]));
    } else if (which == "take_not_marked" && argc > 3) {
        return takeNotMarkedChild(fs::path(argv[2]), argv[3]);
    } else if (which == "answers") {
        answersCase();
        answersWithoutClosingLineCase();
        answersNoticeCase();
        answerStoppedBeforeSettleCase();
    } else if (which == "keyed_resend") {
        keyedResendCase();
    } else if (which == "damaged_record") {
        damagedRecordCase();
    } else if (which == "hold_open" && argc > 3) {
        return holdOpenChild(fs::path(argv[2]), argv[3]);
    } else if (which == "answer_kill" && argc > 3) {  // MG-5231
        return answerKillChild(fs::path(argv[2]), argv[3]);
    } else if (which == "hold_open_no_stored_song" && argc > 3) {  // ruling 450: a send of the new-song window, killed
        return holdOpenChild(fs::path(argv[2]), argv[3], false);
    } else if (which == "hold_answered" && argc > 3) {  // MG-4803
        return holdOpenChild(fs::path(argv[2]), argv[3], true, true);
    } else if (which == "mg4716") {
        mg4716Cases();
    } else if (which == "cost_record") {
        costRecordCase();
        costRecordLostAmountsCase();
    } else if (which == "cost_record_clock") {
        costRecordClockCase();
    } else if (which == "cost_without_usage") {
        costWithoutUsageCase();
    } else if (which == "open_calls_of") {
        openCallsOfCase();
    } else if (which == "reopen_notice_text") {
        reopenNoticeTextCase();
    } else if (which == "project_journal") {
        projectJournalCase();
    } else if (which == "limit_over_all_journals") {
        limitOverAllJournalsCase();
    } else if (which == "limit_folder_unlistable") {
        limitFolderUnlistableCase();
    } else if (which == "limit_lock_timeout") {
        limitLockTimeoutCase();
    } else if (which == "open_call_states") {
        openCallStatesCase();
    } else if (which == "limit_other_project_parts") {
        limitOtherProjectPartsCase();
    } else if (which == "limit_lock_scope") {
        limitLockScopeCase();
    } else if (which == "limit_exists_error") {
        limitExistsErrorCase();
    } else {
        std::printf("usage: api_verb_route_check all|kept_closing_line|kept_line_of_a_lost_record|answers|reserve_without_record|keyed_resend|damaged_record|mg4716|open_calls_of|reopen_notice_text|project_journal|limit_over_all_journals|limit_folder_unlistable|limit_lock_timeout|open_call_states|limit_other_project_parts|limit_lock_scope|cost_record_clock|cost_without_usage|hold_open <folder> <project>\n");
        return 2;
    }
    if (g_fail) return 1;
    std::printf("api_verb_route_check: OK (%s)\n", which.c_str());
    return 0;
}
