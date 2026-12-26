// MG-3655: the Claude API route for the AI verbs, against a scripted mock provider only (no network, no real model).
// Cases: send (one call, one user turn, no tools, reservation and open record before the call, closed after); consent
// (missing, other model, other cap); budget over cap; unpriced; key ring refused; no cap; spend refusal stops the route;
// a 429 does not stop it; cancel; a failed close stays open and is reported; a planted open record is reported and never
// resent; a re-entrant send is refused busy; the reply is stored nowhere by the route, only returned (MG-3939); CLI and API
// records never pool; MG-4105: a retired route refuses every later send route.api.retired and a retire during a send cancels
// it (MG-4227: a complete answer is kept, and a stop by the network mode keeps its own words). Every refusal reaches the
// provider 0 times.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/budget_journal.h"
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
    std::string name() const override { return "mock-claude"; }
    bool isMock() const override { return true; }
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
        auto j = BudgetJournal::open(d / "budget-journal.jsonl");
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
    EXPECT(ls.size() == 2);
    if (ls.size() == 2) {
        EXPECT(ls[0]["route"].asString() == "api" && ls[0]["key_label"].asString() == "studio" && ls[0]["mock"].asBool(false));
        EXPECT(ls[0]["sheet"].asString() == "create-v1" && ls[0]["request_sha256"].asString().size() == 64);
        EXPECT(ls[1]["event"].asString() == "close" && ls[1]["outcome"].asString() == "ok" && ls[1]["input_tokens"].asInt() == 100 &&
               ls[1]["output_tokens"].asInt() == 200 && ls[1]["cost_micros"].asInt() == 11000 && ls[1]["request_id"].asString() == "req_mock_1");
    }
    const std::string all = readAll(d / "projects" / projectKey(kProject) / "calls.jsonl");
    EXPECT(all.find("funk song") == std::string::npos && all.find("CHART v1") == std::string::npos && all.find(kKeyText) == std::string::npos);
    auto j = BudgetJournal::open(d / "budget-journal.jsonl");
    EXPECT(j.ok());
    if (j.ok()) {
        auto ro = j.value().readOut();
        EXPECT(ro.ok() && ro.value().pots.at("create").settled == 11000 && ro.value().pots.at("create").held == 0);
    }
    EXPECT(openCalls(d).empty());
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
    EXPECT(r->send(kProject, kText, mg::ai::SongContent::noSong()).ok && p->seen.size() == 1);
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
    auto j = BudgetJournal::open(d / "budget-journal.jsonl");
    EXPECT(j.ok() && j.value().readOut().ok() && j.value().readOut().value().keysRefused == 1);
    const auto ls = lines(d / "projects" / projectKey(kProject) / "calls.jsonl");
    EXPECT(ls.size() == 4 && ls[3]["outcome"].asString() == "spend_refused" && ls[2]["key_label"].asString() == "studio");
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
    EXPECT(b.ok && b.reply == privateText && !onDisk(d, "someone") && !onDisk(d, "sk-ant") && !onDisk(d, "[email]"));

    SendOutcome c = r->send(kProject, kText, mg::ai::SongContent::noSong());  // a failed call that brought text
    EXPECT(!c.ok && c.failureCode == "http.500" && c.reply == "half a chart");

    SendOutcome e = r->send(kProject, kText, mg::ai::SongContent::noSong());  // no text
    EXPECT(e.reply.empty());

    SendOutcome f = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(f.ok && f.outcome == "ok" && f.reply == "CHART v2" && f.costMicros.has_value());
    EXPECT(onDisk(d, f.callRecordId) && !onDisk(d, "CHART v") && !onDisk(d, "half a chart") && !fs::exists(replies));  // the call records only

    SendOutcome g = r->send(kProject, kText, mg::ai::SongContent::noSong());  // the person sees it; the record gets the code and not the words
    EXPECT(!g.ok && g.failureCode == "response.encoding" && g.reply == refused.refusedText);
    EXPECT(onDisk(d, "response.encoding") && !onDisk(d, "words that were refused"));
    EXPECT(p->seen.size() == 6 && openCalls(d).empty());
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
    p->script = {okReply("first"), okReply("again"), okReply("answered")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    const fs::path calls = d / "projects" / projectKey(kProject) / "calls.jsonl";
    r->failNextCloseForTest();  // the first call stays open: uncertain
    const SendOutcome first = r->send(kProject, kText, mg::ai::SongContent::noSong());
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
    // An open line written before this feature (no resend_key) is never resendable by key.
    std::ofstream(calls, std::ios::binary | std::ios::app)
        << R"({"at":1,"call":77,"event":"open","id":"api-call-77","key_label":"studio","model":"claude-test-model","project":"x","schema":"mg.studio_api_call/1"})"
        << "\n";
    const SendOutcome old = r->resend(kProject, "api-call-77", key, kText, mg::ai::SongContent::noSong());
    EXPECT(old.failureCode == "route.api.resend_no_key" && p->seen.size() == 2);
}

// MG-4833 (S-1, S-6): the cost record is gone or can't be read: nothing is sent until the person decides; the decision is recorded and
// the earlier calls count in the new record. Planted fault: a new record at 0 (today's code).
void costRecordCase() {
    for (const std::string how : {"gone", "damaged", "amount"}) {
        const fs::path d = freshDir("cost_record_" + how);
        const fs::path journal = d / "budget-journal.jsonl";
        auto p = std::make_shared<ScriptProvider>();
        p->script = {okReply("a"), failReply(FailureKind::ServerError, "http.500", 500), okReply("c"), okReply("d")};
        auto r = make(p, options(d));
        EXPECT(!r->costRecordProblem());  // a first start
        EXPECT(r->grantConsent(kProject).ok());
        const SendOutcome a = r->send(kProject, kText, mg::ai::SongContent::noSong());
        const SendOutcome b = r->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(a.ok && !b.ok && p->seen.size() == 2 && a.costMicros && !r->costRecordProblem());
        std::string text = readAll(journal);
        if (how == "gone") fs::remove(journal);
        if (how == "damaged") text = "#" + text;
        if (how == "amount") text += R"({"amount_micros":"4#0","event":"opening","pot":"create"})" "\n";
        if (how != "gone") std::ofstream(journal, std::ios::binary) << text;

        auto next = make(p, options(d));  // the next start of the studio
        const SendOutcome no = next->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(no.failureCode == "route.api.cost_record" && !no.providerCalled && p->seen.size() == 2);
        EXPECT(no.failureText.find("budget-journal.jsonl") != std::string::npos && no.failureText.find("start a new cost record") != std::string::npos);
        EXPECT(how == "gone" ? !fs::exists(journal) : readAll(journal) == text);

        EXPECT(next->startNewCostRecord().ok() && !next->costRecordProblem());
        const std::string decisions = readAll(d / "budget-journal.jsonl.decisions.jsonl");
        EXPECT(decisions.find("start_new_cost_record") != std::string::npos);
        EXPECT(how == "gone" || readAll(d / "budget-journal.jsonl.unreadable-1") == text);
        // The answered call counts at its cost, the failed one at its worst case.
        const std::int64_t worst = next->preview(kText).value().worstMicros;
        auto j = BudgetJournal::open(journal);
        EXPECT(j.ok() && j.value().readOut().value().pots[kPot].settled == *a.costMicros + worst);
        // Against the cap: no room for one more worst case, then the send that fits.
        auto tight = make(p, options(d, *a.costMicros + 2 * worst - 1));
        EXPECT(tight->grantConsent(kProject).ok());
        EXPECT(tight->send(kProject, kText, mg::ai::SongContent::noSong()).failureCode == "journal.over_pot" && p->seen.size() == 2);
        auto wide = make(p, options(d, *a.costMicros + 2 * worst));
        EXPECT(wide->grantConsent(kProject).ok());
        const SendOutcome c = wide->send(kProject, kText, mg::ai::SongContent::noSong());
        EXPECT(c.ok && p->seen.size() == 3 && c.callRecordId == "api-call-3");
    }
}

// MG-4833: a damaged line of the song's call list may say that the call was already resent: no resend, and no call number twice.
void damagedCallListCase() {
    const fs::path d = freshDir("damaged_calls");
    auto p = std::make_shared<ScriptProvider>();
    p->script = {okReply("first"), okReply("again"), okReply("never"), okReply("new")};
    auto r = make(p, options(d));
    EXPECT(r->grantConsent(kProject).ok());
    const fs::path calls = d / "projects" / projectKey(kProject) / "calls.jsonl";
    r->failNextCloseForTest();
    const SendOutcome first = r->send(kProject, kText, mg::ai::SongContent::noSong());
    const std::string key = lines(calls).at(0)["resend_key"].asString();
    const SendOutcome again = r->resend(kProject, first.callRecordId, key, kText, mg::ai::SongContent::noSong());
    EXPECT(again.ok && p->seen.size() == 2);
    std::string text = readAll(calls);
    const auto at = text.find("\"event\":\"resend\"");
    EXPECT(at != std::string::npos);
    if (at != std::string::npos) text[at] = '#';
    { std::ofstream(calls, std::ios::binary) << text; }
    const SendOutcome second = r->resend(kProject, first.callRecordId, key, kText, mg::ai::SongContent::noSong());
    EXPECT(second.failureCode == "route.api.calls_unreadable" && !second.providerCalled && p->seen.size() == 2);
    EXPECT(second.failureText.find("calls.jsonl") != std::string::npos && second.failureText.find("1 line is damaged") != std::string::npos);
    EXPECT(readAll(calls) == text);
    // A new request goes, under a number of its own, also when no line names the last number any more.
    { std::ofstream(calls, std::ios::binary) << "#\n"; }
    const SendOutcome fresh = r->send(kProject, kText, mg::ai::SongContent::noSong());
    EXPECT(fresh.providerCalled && fresh.callRecordId == "api-call-3");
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

}  // namespace

MG_TEST_MAIN_ARGS(api_verb_route_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "all";
    if (which == "all") {
        sendCase();
        consentCase();
        consentTextCase();
        refusalCases();
        spendCase();
        uncertainCases();
        busyCase();
        replyIsNotStoredCase();
        retireCase();
        poolCase();
        costRecordCase();
        damagedCallListCase();
    } else if (which == "keyed_resend") {
        keyedResendCase();
    } else {
        std::printf("usage: api_verb_route_check all|keyed_resend\n");
        return 2;
    }
    if (g_fail) return 1;
    std::printf("api_verb_route_check: OK (%s)\n", which.c_str());
    return 0;
}
