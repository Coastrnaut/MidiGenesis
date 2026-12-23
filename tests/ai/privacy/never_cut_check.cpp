// MG-4314: a text for an AI goes out whole or the request is refused before the send. Scripted answers inside this
// program only: no network, no real model, no spend. Modes (tests core.never_cut.*):
//   whole    20,001 bytes and more arrive with no byte missing, in each place of a request; the limit counts bytes
//   refused  one byte too many: privacy.text_too_long, the plain message, the inner provider is never called
//   verbs    the AI verbs over the Claude API: refused before the consent, the reservation and the call record
//   budgets  budgets in front of the privacy layer reserve and count nothing for a refused text
//   later    tool turns, repair turns, the tool loop's own limit and the song summary for a role, which says what it cut
//   records  the audit names no earlier attempt; the privacy summary says "refused"; the batch route
// Contract: specs/4314-mg-4314-never-cut-silently/contracts/refusal.md.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../../core_standalone/batch_send_cases.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/privacy_summary.h"
#include "midigenesis/ai/provider_profile.h"
#include "midigenesis/ai/secret_scan.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/orchestration/batch_campaign.h"
#include "midigenesis/orchestration/context_compression.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_output_budget.h"
#include "midigenesis/orchestration/routing.h"
#include "midigenesis/orchestration/session_locks.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/request_journal.h"
#include "midigenesis/workspace/retry_policy.h"
#include "midigenesis/workspace/service.h"

using namespace mg;
using namespace mg::ai;
namespace fs = std::filesystem;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

constexpr std::size_t kLimit = 400000;  // written out: the test must fail when the product's number changes
constexpr const char* kCode = "privacy.text_too_long";

// `bytes` bytes of plain words that end in `last`. No path, address or key is in it, so nothing is replaced.
std::string textOf(std::size_t bytes, const std::string& last = "") {
    std::string s;
    s.reserve(bytes);
    while (s.size() + last.size() < bytes) s += (s.size() % 6 == 5) ? ' ' : 'a';
    return s + last;
}

const std::string kTwo = "\xC3\xA4", kThree = "\xE2\x99\xAF", kFour = "\xF0\x9D\x84\x9E";  // a umlaut, sharp sign, G clef

// Keeps every request it gets and answers from the script (the last answer repeats).
class Keeper : public ModelProvider {
public:
    std::vector<StructuredRequest> seen;
    std::vector<StructuredResponse> script;
    std::string name() const override { return "keeper-mock"; }
    bool isMock() const override { return true; }
    ProviderCapabilities capabilities() const override { return claudeCapabilities(); }
    StructuredResponse send(const StructuredRequest& r) override {
        seen.push_back(r);
        StructuredResponse out;
        if (script.empty()) {
            out.ok = true;
            out.text = "OK";
            out.stopReason = StopReason::EndTurn;
            out.usage.reported = true;
            out.usage.inputTokens = 10;
            out.usage.outputTokens = 5;
        } else {
            out = script[std::min(seen.size(), script.size()) - 1];
        }
        out.isMock = true;
        out.providerName = name();
        return out;
    }
    void cancel() override {}
};

StructuredResponse answered(const std::string& text) {
    StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = StopReason::EndTurn;
    return r;
}

StructuredRequest requestOf(const std::string& text) {
    StructuredRequest r;
    r.model = "test-model";
    r.maxTokens = 16;
    r.turns.push_back({"user", text, {}, {}, {}});
    return r;
}

// A request with `text` as the instructions, as a message or as a tool answer.
enum class Place { Instructions, Message, ToolAnswer };
StructuredRequest requestWith(Place place, const std::string& text) {
    StructuredRequest r = requestOf("go");
    if (place == Place::Instructions) r.system = text;
    if (place == Place::Message) r.turns[0].text = text;
    if (place == Place::ToolAnswer) {
        r.turns.push_back({"assistant", "", {{"c1", "song_summary", Json::object()}}, {}, {}});
        r.turns.push_back({"user", "", {}, {{"c1", text, false}}, {}});
    }
    return r;
}
const std::string& textAt(Place place, const StructuredRequest& r) {
    return place == Place::Instructions ? r.system : place == Place::Message ? r.turns.at(0).text : r.turns.at(2).toolResults.at(0).content;
}
const std::vector<std::pair<Place, std::string>> kPlaces = {
    {Place::Instructions, "the instructions have"}, {Place::Message, "a message has"}, {Place::ToolAnswer, "a tool answer has"}};

PrivacyPolicy smallLimit(std::size_t bytes) {
    PrivacyPolicy p;
    p.maxTurnChars = bytes;
    return p;
}

int whole() {
    check(PrivacyPolicy{}.maxTurnChars == kLimit, "the limit is 400,000 bytes");
    for (const auto& [place, words] : kPlaces) {
        for (const std::string& last : {std::string("z"), kTwo, kThree, kFour}) {
            for (const std::size_t bytes : {std::size_t{20000}, std::size_t{20001}, std::size_t{20003}, std::size_t{60000}, kLimit}) {
                Keeper k;
                PrivacyFilteredProvider p(k, PrivacyPolicy{});
                const std::string text = textOf(bytes, last);
                check(text.size() == bytes, "the test text has the wanted size");
                const StructuredRequest r = requestWith(place, text);
                const std::string what = words + " " + std::to_string(bytes) + " bytes, last letter of " + std::to_string(last.size());
                check(!p.refusalBeforeSend(r), what + ": no refusal is announced");
                const StructuredResponse a = p.send(r);
                check(a.ok, what + ": sent (" + a.failure.message + ")");
                check(k.seen.size() == 1 && textAt(place, k.seen[0]) == text, what + ": arrives with no byte missing");
                check(!p.lastReport().tooLong(), what + ": the report does not say too long");
            }
        }
    }
    // Many messages, each at the limit: the limit is one for each message.
    Keeper k;
    PrivacyFilteredProvider p(k, PrivacyPolicy{});
    StructuredRequest many = requestOf(textOf(kLimit));
    many.turns.push_back({"assistant", "yes", {}, {}, {}});
    many.turns.push_back({"user", textOf(kLimit, kTwo), {}, {}, {}});
    check(p.send(many).ok && k.seen.size() == 1 && k.seen[0].turns[2].text == many.turns[2].text, "two messages at the limit go out whole");
    // The size counts after private data was replaced: 13 letters of an address become 7.
    PrivacyFilteredProvider small(k, smallLimit(20));
    check(small.send(requestOf("write to a@example.com")).ok && k.seen.back().turns[0].text == "write to [email]",
          "a text that fits after the replacement is sent");
    return failures;
}

int refused() {
    for (const auto& [place, words] : kPlaces) {
        for (const std::string& last : {std::string("z"), kTwo, kThree, kFour}) {
            Keeper k;
            PrivacyFilteredProvider p(k, PrivacyPolicy{});
            const std::string text = textOf(kLimit + 1, last);  // for a longer letter the limit lies in the middle of it
            const StructuredRequest r = requestWith(place, text);
            const auto asked = p.refusalBeforeSend(r);
            const StructuredResponse a = p.send(r);
            check(!a.ok && a.failure.code == kCode, words + " one byte too many: " + a.failure.code);
            check(a.failure.kind == FailureKind::PolicyRefused && a.failure.httpStatus == 0 && !a.failure.retryable, "refused, never repeated");
            check(failedBeforeSending(a.failure), "every booking layer reads it as not sent");
            check(k.seen.empty(), "0 requests");
            check(p.preparedCount() == 0, "not counted as prepared");
            check(asked && asked->code == a.failure.code && asked->message == a.failure.message, "the question before the send gives the same answer");
            check(a.failure.message == "the text is too long to send: " + words +
                                           " 400001 bytes, the limit is 400000; it was not cut and nothing was sent; choose fewer tracks or "
                                           "bars, or a shorter text",
                  "the message: " + a.failure.message);
        }
    }
    // The limit of one route: exactly at it, and one byte more.
    Keeper k;
    PrivacyFilteredProvider p(k, smallLimit(100));
    check(p.send(requestOf(textOf(100, kThree))).ok && k.seen.size() == 1, "exactly the limit is sent");
    check(p.send(requestOf(textOf(101, kThree))).failure.code == kCode && k.seen.size() == 1, "one byte more is not");
    // The longest text is named; no part of it is in the message.
    StructuredRequest two = requestOf(textOf(150));
    two.system = textOf(300, " secretword");
    const auto f = p.refusalBeforeSend(two);
    check(f && f->message.find("the instructions have 300 bytes") != std::string::npos, "the longest text is named");
    check(f && f->message.find("secretword") == std::string::npos, "no part of the text is in the message");
    // A text that cannot be checked for private data is not replaced by a remark any more.
    PrivacyFilteredProvider wide(k, smallLimit(std::size_t{1} << 26));
    const auto unchecked = wide.send(requestOf(textOf(secretscan::kMaxRedactBytes + 1)));
    check(unchecked.failure.code == kCode && k.seen.size() == 1, "over 8 MiB: refused");
    check(unchecked.failure.message == "the text is too long to send: it has more than 8388608 bytes and could not be checked for private data; "
                                       "it was not cut and nothing was sent; choose fewer tracks or bars, or a shorter text",
          "the message over 8 MiB: " + unchecked.failure.message);
    // Raw media keeps its own refusal, asked or sent.
    StructuredRequest media = requestOf("data:audio/wav;base64,AAAA" + textOf(200));
    check(p.refusalBeforeSend(media) && p.refusalBeforeSend(media)->code == "privacy.raw_media", "raw media is still refused first");
    // The song's track names are known to the question too: the name is longer than its alias here.
    Composition named60;
    Track bass;
    bass.name = textOf(60, "Q");
    bass.role = TrackRole::Bass;
    named60.tracks.push_back(bass);
    SongScopedProvider song(p, named60, [] { return PrivateMarks{}; });
    const std::string named = textOf(60, "Q") + " " + textOf(50);
    check(p.refusalBeforeSend(requestOf(named)).has_value(), "with the real name it is over the limit");
    check(!song.refusalBeforeSend(requestOf(named)) && song.send(requestOf(named)).ok, "with the alias it fits, asked and sent");
    return failures;
}

int verbs() {
    const fs::path folder = fs::temp_directory_path() / "mg4314_never_cut_verbs";
    std::error_code ec;
    fs::remove_all(folder, ec);
    apiroute::Options o;
    o.model = "test-model";
    o.keyLabel = "studio";
    o.capMicros = 50'000'000;
    o.folder = folder;
    ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    auto keeper = std::make_shared<Keeper>();
    struct Chain : PrivacyFilteredProvider {
        std::shared_ptr<Keeper> keeper;
        explicit Chain(std::shared_ptr<Keeper> k) : PrivacyFilteredProvider(*k, PrivacyPolicy{}), keeper(std::move(k)) {}
    };
    auto made = apiroute::ApiVerbRoute::create(std::make_shared<Chain>(keeper), o);
    check(made.ok(), "the route is made");
    if (!made.ok()) return failures;
    auto& route = *made.value();
    const std::string longText = textOf(kLimit + 1, kTwo);
    // Before the consent: the preview for the consent question already refuses.
    const auto pv = route.preview(longText);
    check(!pv.ok() && pv.error().code == kCode && pv.error().message.find("nothing was sent") != std::string::npos, "the preview refuses");
    const auto first = route.send("song", longText, SongContent::noSong());
    check(first.failureCode == kCode && !first.providerCalled && first.callRecordId.empty(), "refused before the consent: " + first.failureCode);
    check(!fs::exists(folder / "budget-journal.jsonl") && !fs::exists(folder / "projects"), "no reservation and no record without consent");
    // With consent: still no reservation and no call record.
    check(route.grantConsent("song").ok(), "consent");
    const auto second = route.send("song", longText, SongContent::noSong());
    check(second.failureCode == kCode && !second.providerCalled && second.outcome == "refused", "refused with consent");
    check(!fs::exists(folder / "budget-journal.jsonl"), "no reservation");
    check(!fs::exists(folder / "projects" / apiroute::projectKey("song") / "calls.jsonl"), "no call record");
    check(keeper->seen.empty(), "0 requests");
    // 20,001 bytes and exactly the limit go out whole.
    int n = 0;
    for (const std::string& text : {textOf(20001, kThree), textOf(kLimit, kFour)}) {
        const auto sent = route.send("song", text, SongContent::noSong());
        check(sent.ok && sent.providerCalled, "sent: " + sent.failureText);
        ++n;
        check(static_cast<int>(keeper->seen.size()) == n && keeper->seen.back().turns[0].text == text, "arrives with no byte missing");
    }
    fs::remove_all(folder, ec);
    return failures;
}

// ---- budgets ----
class CountingPort final : public ws::ProviderBudgetPort {
public:
    CountingPort(ws::MemoryWorkspaceStore& store, ws::IdGenerator& ids) : inner_(store, ids) {}
    Result<ws::ProviderAttemptRecord> reserve(const ws::ReservationRequest& r) override {
        ++reserved;
        return inner_.reserve(r);
    }
    Result<ws::ProviderAttemptRecord> markDispatched(const ws::ProviderAttemptId& id) override { return inner_.markDispatched(id); }
    Result<ws::ProviderAttemptRecord> settle(const ws::ProviderAttemptId& id, const ws::Settlement& s) override { return inner_.settle(id, s); }
    int reserved = 0;

private:
    ws::DirectBudgetPort inner_;
};

void campaignRefuses() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "mg4314-campaign", ids).take();
    CountingPort port(store, ids);
    PriceTable prices;
    ModelPrice price;
    price.model = "test-model";
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)prices.set(price);
    Keeper keeper;
    ws::PersistentBudgetProvider claude(keeper, port, ws::BudgetBinding{std::string(orch::kCampaignBudgetPrefix) + "long", "claude", "p", "test-model"}, prices);
    ws::PersistentBudgetProvider qwen(keeper, port, ws::BudgetBinding{std::string(orch::kCampaignBudgetPrefix) + "long", "qwen", "p", "test-model"}, prices);
    PrivacyFilteredProvider top(claude, PrivacyPolicy{});
    orch::CampaignLanes lanes;
    lanes.claude = orch::laneFromBudgetLayer(top, claude);
    lanes.qwen = orch::laneFromBudgetLayer(qwen, qwen);
    orch::CampaignSpec spec;
    spec.label = "long";
    spec.briefs.push_back({"b1", "Brief 1: a calm song in A minor"});
    spec.limits.maxCostMicros = 50'000'000;
    orch::BatchCampaign campaign(song, port, ids);
    auto id = campaign.create(spec);
    check(id.ok(), "the campaign is made");
    if (!id.ok()) return;
    orch::CampaignStageHandler h;
    h.request = [](const orch::CampaignStepContext&) { return requestOf(textOf(kLimit + 1)); };
    h.check = [](const orch::CampaignStepContext&, std::string_view) { return orch::StageCheck{}; };
    h.offline = [](const orch::CampaignStepContext& c) -> Result<std::string> { return "offline:" + c.stage.key; };
    auto rep = campaign.run(id.value(), lanes, h);
    check(rep.ok() && rep.value().stop == "text_too_long", "the campaign stops: " + (rep.ok() ? rep.value().stop : rep.error().message));
    check(rep.ok() && rep.value().stopDetail.find(kCode) != std::string::npos && rep.value().stopDetail.find("nothing was sent") != std::string::npos,
          "the campaign says why");
    check(rep.ok() && rep.value().sent == 0 && keeper.seen.empty(), "the campaign sends nothing");
    check(port.reserved == 0, "the campaign reserves nothing");
}

void repeatRefuses() {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator& g = ws::processIdGenerator();
    auto song = ws::WorkspaceService::create(store, "mg4314-repeat", g).take();
    auto head = song.snapshot("main").value();
    const ws::UtcTime t = ws::utcNow();
    ws::WorkspaceSessionRecord s{g.next<ws::IdKind::Session>().value(), head.branch.id, ws::SessionMode::Guided, std::nullopt, "{}",
                                 ws::SessionStatus::Active, t, t};
    ws::TaskRecord task;
    task.id = g.next<ws::IdKind::Task>().value();
    task.session = s.id;
    task.role = "melody";
    task.baseRevision = head.revision.id;
    task.providerProfile = "prof_claude_default";
    task.createdAt = task.updatedAt = t;
    {
        auto tx = std::move(store.write()).take();
        check(tx->insertSession(s).ok() && tx->insertTask(task).ok() && tx->commit().ok(), "session and task");
    }
    ws::RequestJournal journal(store);
    ws::RetryPolicy policy(journal);
    ws::IntentInput in;
    in.task = task.id;
    in.reserveMicros = 1000;
    in.requestDigest = std::string(64, 'a');
    in.billable = true;
    Keeper keeper;
    PrivacyFilteredProvider p(keeper, PrivacyPolicy{});
    auto run = ws::runWithRetryPolicy(policy, p, requestOf(textOf(kLimit + 1)), in);
    check(run.ok() && run.value().stoppedBy && run.value().stoppedBy->code == kCode, "the repeat policy stops with the code");
    check(run.ok() && run.value().attempts.empty() && run.value().requestsSent == 0 && keeper.seen.empty(), "no attempt and no request");
    check(journal.budgetUsage(s.id).value().countedMicros == 0, "the repeat policy reserves nothing");
}

int budgets() {
    const StructuredRequest tooLong = requestOf(textOf(kLimit + 1, kTwo));
    {
        Keeper k;
        PrivacyFilteredProvider p(k, PrivacyPolicy{});
        orch::SharedBudget budget;
        orch::SharedBudgetProvider shared(p, budget, 100);
        check(shared.refusalBeforeSend(tooLong).has_value(), "the shared budget passes the question on");
        check(shared.send(tooLong).failure.code == kCode && shared.sent() == 0 && k.seen.empty(), "shared budget: refused");
        const auto u = budget.usage();
        check(u.calls == 0 && u.tokens == 0 && u.reservedTokens == 0 && u.refused == 0, "shared budget: nothing reserved or counted");
        check(shared.send(requestOf(textOf(20001))).ok && budget.usage().calls == 1, "shared budget: a text under the limit is one call");
    }
    {
        Keeper k;
        PrivacyFilteredProvider p(k, PrivacyPolicy{});
        auto plan = orch::planRoleOutputBudget(100, {orch::RoleOutputRequest{"bass_specialist", 50, std::nullopt, true}});
        check(plan.ok(), "output plan");
        orch::RoleOutputBudgetProvider guard(p, plan.value());
        StructuredRequest r = tooLong;
        r.role = "bass_specialist";
        check(guard.refusalBeforeSend(r).has_value(), "the role output budget passes the question on");
        check(guard.send(r).failure.code == kCode && guard.sent() == 0 && guard.remaining("bass_specialist") == 50 && k.seen.empty(),
              "role output budget: nothing reserved");
    }
    {
        // The paragraph about locked music counts too: the question is answered for the text that would go out.
        Keeper k;
        PrivacyFilteredProvider p(k, smallLimit(1000));
        orch::LockNotedProvider noted(p, " locked");  // 7 bytes
        StructuredRequest r = requestOf("short");
        r.system = textOf(994);
        const auto asked = noted.refusalBeforeSend(r);
        check(asked && asked->message.find("1001 bytes") != std::string::npos, "the locked-music paragraph is measured with the instructions");
        check(noted.send(r).failure.code == kCode && k.seen.empty(), "and the send refuses the same");
        r.system = textOf(993);
        check(!noted.refusalBeforeSend(r) && noted.send(r).ok && k.seen.size() == 1, "one byte less goes out");
    }
    {
        Keeper k;
        PrivacyFilteredProvider p(k, smallLimit(1000));  // a role's own prompt limit is far below the default
        orch::Provenance prov;
        orch::ProviderBudget b;
        const auto a = orch::askProvider(p, requestOf(textOf(1001)), b, prov);
        check(!a.ok && a.failure.find(kCode) != std::string::npos, "the role's report names the code: " + a.failure);
        check(prov.calls == 0 && k.seen.empty(), "a refused text is not a call of the role");
        check(prov.source == orch::ProvenanceSource::Offline, "no model is named as the source");
        k.script = {answered(R"({"commentary":"mock"})")};
        check(orch::askProvider(p, requestOf(textOf(1000)), b, prov).ok && prov.calls == 1, "the next request is the first call");
    }
    {
        ProviderProfileRegistry reg;
        orch::RoutingTable table;
        auto profile = makeProviderProfile(ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", "test-model", ProfileCapabilities{});
        check(profile.ok() && reg.add(profile.value()).ok() &&
                  table.setRole("bass_specialist", orch::RouteTarget::profile(profile.value().id)).ok(),
              "routing fixture");
        Keeper k;
        PrivacyFilteredProvider p(k, PrivacyPolicy{});
        orch::RoutedDispatcher d(table, reg, [](const ProviderProfile&) { return orch::ProfileAvailability{true, {}}; },
                                 [&](const ProviderProfile&) -> ModelProvider* { return &p; });
        const auto r = d.dispatch("bass_specialist", "verse.bass", tooLong);
        check(!r.record.sent && r.record.failureCode == kCode && k.seen.empty(), "the router does not note a refused text as sent");
        check(d.dispatch("bass_specialist", "verse.bass", requestOf("hi")).record.sent, "the router notes a sent text");
    }
    campaignRefuses();
    repeatRefuses();
    return failures;
}

// ---- later requests ----
ClientTool toolThatAnswers(const std::string& content) {
    ClientTool t;
    t.definition.name = "song_summary";
    t.definition.description = "Reads the song.";
    t.definition.inputSchema = Json::parse(R"({"type":"object","properties":{},"required":[],"additionalProperties":false})").value();
    t.handler = [content](const Json&) { return ToolOutcome{true, content}; };
    return t;
}

StructuredResponse callsTheTool() {
    StructuredResponse r;
    r.ok = true;
    r.stopReason = StopReason::ToolUse;
    r.toolCalls = {{"c1", "song_summary", Json::object()}};
    return r;
}

int later() {
    ToolLoopOptions wide;
    wide.maxResultChars = 1000000;
    {
        Keeper k;
        k.script = {callsTheTool(), answered("done")};
        PrivacyFilteredProvider p(k, PrivacyPolicy{});
        const std::string content = textOf(20001, kThree);
        const auto r = runToolLoop(p, requestOf("go"), {toolThatAnswers(content)}, wide);
        check(r.ok && k.seen.size() == 2, "two requests: " + r.failure.message);
        check(k.seen.size() == 2 && k.seen[1].turns.back().toolResults.at(0).content == content, "a tool answer of 20,001 bytes arrives whole");
        check(r.log.size() == 1 && r.log[0].shortenedFrom == 0, "the record says it went out whole");
    }
    {
        Keeper k;
        k.script = {callsTheTool(), answered("done")};
        PrivacyFilteredProvider p(k, PrivacyPolicy{});
        const auto r = runToolLoop(p, requestOf("go"), {toolThatAnswers(textOf(kLimit + 1))}, wide);
        check(!r.ok && r.failure.code == kCode && k.seen.size() == 1, "the second request is refused, the first stays: " + r.failure.code);
        check(r.failure.message.find("a tool answer has 400001 bytes") != std::string::npos, "it names the tool answer");
    }
    {
        // The loop's own limit: the same bytes as before, and the full size in the record.
        Keeper k;
        k.script = {callsTheTool(), answered("done")};
        PrivacyFilteredProvider p(k, PrivacyPolicy{});
        const std::string content = textOf(16001);
        const auto r = runToolLoop(p, requestOf("go"), {toolThatAnswers(content)});
        check(r.ok && k.seen.size() == 2 && k.seen[1].turns.back().toolResults.at(0).content == content.substr(0, 16000) + "...",
              "the loop's own limit sends the same bytes as before");
        check(r.log.size() == 1 && r.log[0].shortenedFrom == 16001, "the record holds the full size");
    }
    {
        // The song summary for a role cuts a constraint over 120 bytes. The request that goes out says so, with the full size.
        orch::ContextOptions options;
        options.role = "lead_composer";  // needs the values of constraints
        const auto summary = orch::compressContext(
            orch::buildSnapshot(mgl::Project{}, {{"mood", orch::ConstraintKind::Mood, textOf(300), true, "user", ""},
                                                 {"style", orch::ConstraintKind::Mood, textOf(120), true, "user", ""}}, 1, 0), options);
        check(summary.ok(), "the summary is made: " + summary.error);
        Keeper k;
        PrivacyFilteredProvider p(k, PrivacyPolicy{});
        check(p.send(requestOf(summary.text)).ok && k.seen.size() == 1 && k.seen[0].turns.at(0).text == summary.text, "the summary goes out as it is");
        const Json sent = Json::parse(k.seen.empty() ? std::string("{}") : k.seen[0].turns.at(0).text).value();
        std::map<std::string, Json> by;
        for (const auto& x : sent["constraints"].asArray()) by[x["id"].asString()] = x;
        check(by["mood"]["value"].asString() == textOf(300).substr(0, 120) && by["mood"]["shortened_from_bytes"].asInt() == 300,
              "a constraint of 300 bytes is cut to 120 and says so");
        check(by["style"]["value"].asString() == textOf(120) && !by["style"].contains("shortened_from_bytes"), "one of 120 bytes is whole");
    }
    {
        // A repair turn repeats the first message: whole, and refused when the reason makes a message too long.
        const Json schema = Json::parse(R"({"type":"object","properties":{"n":{"type":"integer"}},"required":["n"],"additionalProperties":false})").value();
        const auto anything = [](const Json&) -> std::optional<std::string> { return std::nullopt; };
        Keeper k;
        k.script = {answered("no JSON here"), answered(R"({"n":1})")};
        PrivacyFilteredProvider p(k, PrivacyPolicy{});
        const std::string text = textOf(20001, kFour);
        const auto r = requestStructured(p, requestOf(text), schema, anything);
        check(r.ok && k.seen.size() == 2, "one repair: " + r.failure.message);
        check(k.seen.size() == 2 && k.seen[1].turns.at(0).text.find(text) != std::string::npos, "the repair turn holds the whole first message");
        Keeper k2;
        k2.script = {answered(textOf(900)), answered(R"({"n":1})")};
        PrivacyFilteredProvider p2(k2, smallLimit(300));
        const auto r2 = requestStructured(p2, requestOf(textOf(300)), schema, anything);
        check(!r2.ok && r2.failure.code == kCode && k2.seen.size() == 1, "a repair turn over the limit is refused: " + r2.failure.code);
    }
    return failures;
}

// ---- records ----
class KeepingAudit final : public ws::ProviderAuditPort {
public:
    Result<std::int64_t> append(const ws::ProviderAuditRecord& e) override {
        entries.push_back(e);
        return static_cast<std::int64_t>(entries.size());
    }
    std::vector<ws::ProviderAuditRecord> entries;
};

int records() {
    {
        ws::MemoryWorkspaceStore store;
        ws::IdGenerator ids;
        auto song = ws::WorkspaceService::create(store, "mg4314-audit", ids).take();
        ws::ProviderBudgetLedger ledger(store, ids);
        check(ledger.openSession("audit", ws::BudgetLimitValues{}).ok(), "budget row");
        CountingPort port(store, ids);
        PriceTable prices;
        ModelPrice price;
        price.model = "test-model";
        price.inputPerMTok = 1.0;
        price.outputPerMTok = 5.0;
        (void)prices.set(price);
        Keeper k;
        ws::PersistentBudgetProvider budget(k, port, ws::BudgetBinding{"audit", "melody", "p", "test-model"}, prices);
        PrivacyFilteredProvider privacy(budget, PrivacyPolicy{});
        KeepingAudit audit;
        ws::PersistentAuditProvider top(privacy, audit, ws::AuditBinding{"audit", "melody", "p"}, [&budget] { return budget.lastAttempt(); });
        check(top.send(requestOf("one")).ok, "the first request is sent");
        check(top.send(requestOf(textOf(kLimit + 1))).failure.code == kCode, "the second is refused");
        check(top.send(requestOf("three")).ok, "the third is sent");
        check(audit.entries.size() == 3, "three audit entries");
        if (audit.entries.size() == 3) {
            check(audit.entries[0].attempt.has_value() && audit.entries[2].attempt.has_value(), "a sent request names its attempt");
            check(!audit.entries[1].attempt && audit.entries[1].outcome == ws::AuditOutcome::Refused && audit.entries[1].failureCode == kCode,
                  "the refused request names no attempt");
            check(audit.entries[0].attempt != audit.entries[2].attempt, "two sent requests name two attempts");
        }
        check(port.reserved == 2, "two reservations for two sent requests");
    }
    {
        PrivacySummaryInput in;
        in.provider = ProviderKind::Claude;
        in.remote = true;
        std::string caps;
        const auto summary = describeWhatIsSent(in);
        for (const auto& s : summary.statements)
            if (s.id == "caps") caps = s.text;
        check(caps.find("400000 bytes") != std::string::npos && caps.find("refused") != std::string::npos &&
                  caps.find("never cut") != std::string::npos,
              "the privacy summary says what happens: " + caps);
    }
    {
        namespace b = mg::test::batch;
        b::MockRoute route;
        int saved = 0;
        BudgetLedger ledger;
        BatchConditions room = b::ready();  // a budget with room for the long text: only its length refuses it
        room.limits.maxInputTokens = 1000000;
        room.limits.maxTotalTokens = 1100000;
        room.limits.maxCost = 100.0;
        BatchSender sender(route, [&room](const std::string&) { return room; }, b::prices(), PrivacyPolicy{},
                           [&saved](const BatchRecord&) {
                               ++saved;
                               return okStatus();
                           },
                           ledger);
        const std::vector<BatchItem> items = {b::item("a", "short"), b::item("b", textOf(kLimit + 1))};
        const auto offer = sender.offer(items);
        check(offer.allowed && sender.accept(offer.id), "the offer is made and accepted: " + offer.message);
        const auto r = sender.send(offer.id, items);
        check(!r.ok && r.message.find("too long to send") != std::string::npos, "the batch is refused with the reason: " + r.message);
        check(route.submissions == 0 && saved == 0, "no batch is saved or submitted");
    }
    return failures;
}

}  // namespace

MG_TEST_MAIN_ARGS(never_cut_check, int argc, char** argv) {
    const std::map<std::string, std::function<int()>> modes = {{"whole", whole},     {"refused", refused}, {"verbs", verbs},
                                                               {"budgets", budgets}, {"later", later},     {"records", records}};
    const auto mode = modes.find(argc > 1 ? argv[1] : "");
    if (mode == modes.end()) {
        std::printf("usage: never_cut_check whole|refused|verbs|budgets|later|records\n");
        return 2;
    }
    if (mode->second() != 0) return 1;
    std::printf("never_cut_check %s: OK\n", mode->first.c_str());
    return 0;
}
