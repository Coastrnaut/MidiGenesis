// Provider, consent and budget commands (MG-685, R6-063); see studio_provider.h and docs/cli/README.md.
// Qt-free and network-free: the only providers are the in-process mock (fault-injection decorator over the scripted
// mock) and replay of a session audit. Consent lives in the one per-user consent store shared with the studio window
// (MG-896, midigenesis/workspace/consent_store.h: song grants bound to the song's project id and consent anchor);
// budgets in the workspace provider budget ledger (MG-485). Exit codes from the one R6-061 table.
#include "studio_provider.h"

#include <algorithm>
#include <filesystem>
#include <optional>
#include <ostream>
#include <set>
#include <tuple>
#include <vector>
#include <string_view>

#include "studio_audit_file.h"
#include "studio_proposal_records.h"

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/fault_injection_provider.h"
#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/provider_handoff.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/song_layers.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/estimate_overrun.h"
#include "midigenesis/workspace/role_budget_diagnostics.h"
#include "midigenesis/workspace/spend_split.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::studio {

namespace {

constexpr std::size_t kMaxProviderFileBytes = 64u * 1024u * 1024u;
constexpr const char* kSystemText =
    "MidiGenesis studio CLI request. Answer with one JSON object.";  // fixed: part of the replay request hash

using R = Result<Json>;

R failJ(const std::string& code, const std::string& message) { return R::fail(code, message); }

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }

std::string argWord(const Json& params, std::size_t i) {
    const Json& a = params["args"];
    if (!a.isArray() || a.size() <= i || !a.asArray()[i].isString()) return {};
    return a.asArray()[i].asString();
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

// ---------------- provider classes ----------------
struct ClassInfo {
    const char* cls;
    bool available;
    bool isDefault;
    bool isMock;
    bool remote;
    bool free;  // 0 USD
    const char* consentScope;  // nullptr: none
    const char* select;
    std::vector<const char*> rules;
};

const std::vector<ClassInfo>& classes() {
    static const std::vector<ClassInfo> c = {
        {"offline", true, true, false, false, true, nullptr, "(no --provider) or --provider offline",
         {"the default: no provider is built or contacted", "needs no consent and no budget"}},
        {"mock", true, false, true, false, true, "mock", "--provider mock:<mock script file>",
         {"in-process scripted mock with an optional fault schedule (mg.mock_script v1)", "labelled mock: is_mock true, live false, 0 USD",
          "needs consent for scope mock and an open budget session", "at most one call per command; a failure exits 10, never retried"}},
        {"replay", true, false, true, false, true, "replay", "--provider replay:<session audit file>",
         {"serves the answers of a recorded session audit with transcript", "labelled replay: is_mock true, live false, 0 USD",
          "a request that differs from the recorded one exits 10 (studio.provider.replay_diverged)",
          "needs consent for scope replay and an open budget session"}},
        {"local", false, false, false, false, false, "local", "not available in the studio CLI",
         {"exits 7 with studio.provider.unavailable_in_cli; the studio library has no network code"}},
        {"cloud", false, false, false, true, false, "cloud", "not available in the studio CLI",
         {"exits 7 with studio.provider.unavailable_in_cli; the studio library has no network code"}},
    };
    return c;
}

Json classJson(const ClassInfo& c) {
    Json j = Json::object();
    j["class"] = c.cls;
    j["available"] = c.available;
    j["default"] = c.isDefault;
    j["is_mock"] = c.isMock;
    j["live"] = false;
    j["remote"] = c.remote;
    j["cost_usd"] = c.free ? Json(0) : Json();
    j["consent_scope"] = c.consentScope ? Json(c.consentScope) : Json();
    j["select"] = c.select;
    return j;
}

Result<std::string> readProviderFile(const std::string& path) {
    auto t = readText(path, kMaxProviderFileBytes + 1);
    if (!t.ok()) return Result<std::string>::fail("studio.io.provider_file", "cannot read the provider file: " + t.error().message);
    if (t->size() > kMaxProviderFileBytes) return Result<std::string>::fail("studio.io.provider_file", "the provider file is larger than 64 MiB");
    return t;
}

Result<ResolvedProvider> resolveMock(const std::string& path) {
    using RP = Result<ResolvedProvider>;
    auto text = readProviderFile(path);
    if (!text.ok()) return text.error();
    auto parseFail = [](const std::string& m) { return RP::fail("studio.parse.provider_file", "mock script: " + m); };
    auto j = Json::parse(text.value());
    if (!j.ok()) return parseFail("not valid JSON");
    const Json& d = j.value();
    if (!d.isObject() || d["format"].asString() != kMockScriptFormat || !d["version"].isInt() || d["version"].asInt() != 1)
        return parseFail(std::string("expected {\"format\":\"") + kMockScriptFormat + "\",\"version\":1,\"replies\":{...},\"faults\"?:{...}}");
    static const std::set<std::string> keys = {"format", "version", "name", "replies", "faults"};
    for (const auto& [k, v] : d.asObject())
        if (!keys.count(k)) return parseFail("unknown key '" + k + "'");
    std::string name = "mock-script";
    if (d.contains("name")) {
        if (!d["name"].isString() || d["name"].asString().empty() || d["name"].asString().size() > 64)
            return parseFail("name must be a string of 1 to 64 characters");
        name = d["name"].asString();
    }
    auto replies = ai::authoredRepliesFromJson(d["replies"]);
    if (!replies.ok()) return parseFail(replies.error().message);
    if (replies->empty()) return parseFail("at least one authored reply is needed");
    ai::FaultSchedule schedule;
    schedule.id = "none";
    if (d.contains("faults")) {
        auto s = ai::faultScheduleFromJson(d["faults"]);
        if (!s.ok()) return parseFail(s.error().message);
        schedule = std::move(s).take();
    }
    ai::ProviderCapabilities caps;
    caps.kind = ai::ProviderKind::Mock;
    caps.toolUse = true;  // MG-688: authored replies may call tools (role run); a plain send offers none
    caps.systemPrompt = true;
    caps.maxOutputTokens = orch::planTokensForLayers(orch::kMaxSongLayers);  // the largest request a command makes: a plan of 32 layers
    ResolvedProvider r;
    r.providerClass = "mock";
    r.name = name;
    r.fileSha256 = sha256Hex(text.value());
    r.callsAvailable = static_cast<int>(replies->size());
    auto inner = std::make_unique<ai::ScriptedModelProvider>(name, caps, std::move(replies).take());
    r.provider = std::make_unique<ai::FaultInjectionProvider>(std::move(inner), std::move(schedule));
    return r;
}

Result<ResolvedProvider> resolveReplay(const std::string& path) {
    auto text = readProviderFile(path);
    if (!text.ok()) return text.error();
    auto audit = readAuditFile(path);
    if (!audit.ok()) return audit.error();
    ResolvedProvider r;
    r.providerClass = "replay";
    r.replay = true;
    r.fileSha256 = sha256Hex(text.value());
    r.callsAvailable = static_cast<int>(audit->records.size());
    r.provider = std::make_unique<ai::ReplayProvider>(std::move(audit).take());
    r.name = r.provider->name();
    return r;
}

// ---------------- consent ----------------
// MG-896: the store error as a studio consent code (exit 8): ws.consent.store_damaged -> studio.consent.store_damaged.
Error consentStoreError(const Error& e) {
    if (e.code.rfind("ws.consent.", 0) == 0) return Error{"studio.consent." + e.code.substr(std::string_view("ws.consent.").size()), e.message};
    return e;
}

// MG-896: the song grant from the one consent store (a version 1 row of an older build is imported once; not in a dry
// run). A damaged or busy store is not consent (fail closed): the caller gets the error.
// MG-4218: the grant must also be for this song's place (its --project folder and database file); `note` names why a
// grant of the same song elsewhere does not count (moved or copy).
Result<std::optional<Json>> consentRecord(Invocation& inv, const std::string& scope, std::string* note = nullptr) {
    using RC = Result<std::optional<Json>>;
    auto place = ws::songPlaceOf(inv.projectDir);
    if (!place.ok()) return RC(consentStoreError(place.error()));
    ws::ConsentStoreFile store(ws::resolveConsentStorePath());
    auto g = ws::findSongConsent(store, inv.service, scope, !inv.dryRun && !inv.service.readOnly(), inv.now ? inv.now() : ws::utcNow(),
                                 place.value(), note);
    if (!g.ok()) return RC(consentStoreError(g.error()));
    if (!g.value()) return std::optional<Json>{};
    Json j = Json::object();
    j["scope"] = scope;
    j["flag"] = "--i-agree";
    j["actor"] = g.value()->actor;
    j["recorded_at"] = g.value()->recordedAt;
    return std::optional<Json>(j);
}

// ---------------- budget ----------------
std::string sessionOf(const Json& params) {
    const Json& s = params["session"];
    return s.isString() && !s.asString().empty() ? s.asString() : std::string(kDefaultBudgetSession);
}

ws::ProviderBudgetLedger ledgerFor(Invocation& inv) {
    ws::ProviderBudgetLedger::Clock clock;
    if (inv.now) clock = inv.now;
    return inv.ids ? ws::ProviderBudgetLedger(inv.service.store(), *inv.ids, clock) : ws::ProviderBudgetLedger(inv.service.store());
}

// `retained`: the tokens of the context that the provider keeps for this conversation (--retained-tokens, MG-2529).
ws::ReservationRequest reservationFor(const ai::StructuredRequest& req, const std::string& session, const std::string& cls, std::int64_t retained) {
    ws::ReservationRequest r;
    r.sessionLabel = session;
    r.role = "studio";
    r.providerProfile = "cli-" + cls;
    r.model = req.model.substr(0, 128);
    r.inputTokens = ai::estimateInputTokensUpperBound(req);
    r.outputTokens = req.maxTokens;
    r.retainedContextTokens = retained;
    r.costMicros = 0;  // mock and replay: 0 USD
    return r;
}

// --retained-tokens: 0 when the option isn't given. A value that is no whole number is refused, never read as 0.
Result<std::int64_t> retainedTokensOf(const Json& params) {
    const Json& n = params["retained_tokens"];
    if (n.isNull()) return std::int64_t{0};
    return n.asIntExact();
}

struct Admission {
    std::string outcome;  // admitted | refused | no_session
    std::string dimension;
    std::string message;
    ws::PlanEligibility eligibility;
};

// MG-2529: the ledger's own rule, read-only (budget check, dry runs and the pre-send check), so the CLI and the ledger
// cannot drift. calls = 1 is reserve()'s verdict; a larger plan reports how many calls fit.
Result<Admission> admission(ws::ProviderBudgetLedger& ledger, const ws::ReservationRequest& r, int calls = 1) {
    using RA = Result<Admission>;
    auto e = ledger.eligibility(r, calls);
    if (!e.ok()) {
        if (e.error().code == "ws.budget.no_session")
            return Admission{"no_session", "", "no budget session '" + r.sessionLabel + "'; open one with studio budget set", {}};
        return RA(e.error());
    }
    Admission a;
    a.eligibility = e.value();
    // The verdict of the first call is the single-call admission; the plan's answer is in eligibility.
    if (e->callsThatFit == 0) {
        a.outcome = "refused";
        a.dimension = e->bindingLimit;
        a.message = "budget session '" + r.sessionLabel + "' " + e->bindingLimit + ": " + e->message;
    } else {
        a.outcome = "admitted";
    }
    return a;
}

double usd(std::int64_t micros) { return static_cast<double>(micros) / 1e6; }

Json limitsJson(const ws::BudgetLimitValues& l) {
    Json j = Json::object();
    j["max_requests"] = Json(l.maxRequests);
    j["max_input_tokens"] = Json(l.maxInputTokens);
    j["max_output_tokens"] = Json(l.maxOutputTokens);
    j["max_cost_usd"] = Json(usd(l.maxCostMicros));
    return j;
}

// ---------------- failure classification ----------------
std::string providerErrorCode(const ai::StructuredResponse& r) {
    if (r.failure.code == "mock.uncertain_delivery") return "studio.provider.uncertain_delivery";
    if (startsWith(r.failure.code, "replay.")) return "studio.provider.replay_" + r.failure.code.substr(7);
    return "studio.provider." + ai::failureKindName(r.failure.kind);
}

bool isJsonObjectText(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() && j.value().isObject();
}

// MG-4205: the inner text of a reply that is exactly one code fence around a JSON object: after trimming, a first line of
// three backticks (optionally one word of letters, digits, - or _), a last line of exactly three backticks, no other line
// starting with three backticks, and a JSON object between. Anything else gives nothing.
std::optional<std::string> oneFenceInner(const std::string& text) {
    auto isSpace = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    std::size_t b = 0, e = text.size();
    while (b < e && isSpace(text[b])) ++b;
    while (e > b && isSpace(text[e - 1])) --e;
    const std::string t = text.substr(b, e - b);
    std::vector<std::string> lines;
    std::size_t at = 0;
    while (at <= t.size()) {
        const std::size_t nl = t.find('\n', at);
        std::string line = t.substr(at, nl == std::string::npos ? std::string::npos : nl - at);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(line);
        if (nl == std::string::npos) break;
        at = nl + 1;
    }
    if (lines.size() < 3 || lines.back() != "```" || lines.front().rfind("```", 0) != 0) return std::nullopt;
    const std::string word = lines.front().substr(3);
    for (char c : word)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) return std::nullopt;
    std::string inner;
    for (std::size_t i = 1; i + 1 < lines.size(); ++i) {
        if (lines[i].rfind("```", 0) == 0) return std::nullopt;
        inner += lines[i];
        inner += '\n';
    }
    if (!isJsonObjectText(inner)) return std::nullopt;
    return inner;
}

Json baseManifest(const ResolvedProvider& p, const std::string& session, const std::string& requestHash) {
    Json m = Json::object();
    m["format"] = kProviderRunFormat;
    m["version"] = 1;
    m["provider_class"] = p.providerClass;
    m["provider"] = p.name;
    m["is_mock"] = p.provider ? p.provider->isMock() : false;
    m["live"] = false;
    m["cost_usd"] = 0;
    m["file_sha256"] = p.fileSha256.empty() ? Json() : Json(p.fileSha256);
    m["consent_scope"] = p.provider ? Json(p.providerClass) : Json();
    m["budget_session"] = p.provider ? Json(session) : Json();
    m["attempt"] = Json();
    m["delivery"] = "not_sent";
    m["provider_calls"] = 0;
    m["resent"] = false;
    m["switched"] = false;
    m["fallback"] = false;
    m["request_hash"] = requestHash;
    m["response_hash"] = Json();
    m["redaction_altered"] = p.redactionAltered();
    m["outcome"] = "offline";
    m["error_code"] = Json();
    m["exit"] = 0;
    return m;
}

void markError(Json& m, const char* outcome, const std::string& code) {
    m["outcome"] = outcome;
    m["error_code"] = code;
    m["exit"] = exitCodeFor(code);
}

}  // namespace

bool ResolvedProvider::redactionAltered() const {
    if (!replay || !provider) return false;
    const auto* rp = dynamic_cast<const ai::ReplayProvider*>(provider.get());
    return rp && rp->redactionAltered();
}

ai::StructuredRequest providerRequest(const std::string& prompt, const std::string& model, int maxTokens) {
    ai::StructuredRequest r;
    r.model = model;
    r.system = kSystemText;
    r.maxTokens = maxTokens;
    ai::ChatTurn t;
    t.role = "user";
    t.text = prompt;
    r.turns.push_back(std::move(t));
    return r;
}

std::optional<Error> refusedAsPrivate(Invocation& inv, std::string_view text) {
    const PrivateMarks present = inv.service.presentPrivateMarks().marks;
    if (auto no = ai::privateRefusal(present)) return no;
    if (auto no = ai::privateRefusal(ai::SongContent::ofText(text))) return no;
    sayPrivateState(inv, present);
    return std::nullopt;
}

void sayPrivateState(Invocation& inv, const PrivateMarks& marks) {
    if (!inv.err || inv.dryRun || inv.privateStateSaid) return;
    inv.privateStateSaid = true;
    const std::string line = ai::privateSendLine(marks);
    if (inv.params["events"].asBool()) {
        Json j = Json::object();
        j["private_parts"] = line;
        *inv.err << j.dump() << "\n" << std::flush;
    } else *inv.err << "private_parts: " << line << "\n" << std::flush;
}

Result<ResolvedProvider> resolveProvider(const std::string& spec) {
    using RP = Result<ResolvedProvider>;
    if (spec.empty() || spec == "offline") return ResolvedProvider{};
    for (const char* c : {"claude", "cloud", "local"})
        if (spec == c || startsWith(spec, std::string(c) + ":"))
            return RP::fail("studio.provider.unavailable_in_cli",
                            "the '" + std::string(c) + "' provider is not available in the studio CLI (no network code); nothing was contacted");
    if (startsWith(spec, "mock:") && spec.size() > 5) return resolveMock(spec.substr(5));
    if (startsWith(spec, "replay:") && spec.size() > 7) return resolveReplay(spec.substr(7));
    return RP::fail("studio.usage.provider", "--provider must be offline, mock:<mock script file> or replay:<session audit file>");
}

namespace {

Json categoryEntry(const char* category, const std::string& text) {
    Json e = Json::object();
    e["category"] = category;
    e["text"] = text;
    return e;
}

}  // namespace

Json payloadCategories(const ai::StructuredRequest& req) {
    Json out = Json::array();
    auto add = [&](const char* c, const std::string& text) {
        if (!text.empty()) out.push(categoryEntry(c, text));
    };
    add("system", req.system);
    for (const auto& t : req.turns) {
        if (t.role == "assistant") {
            add("assistant_text", t.text);
            for (const auto& c : t.toolCalls) add("tool_calls", c.name + " " + c.input.dump());
        } else {
            add("user_text", t.text);
            for (const auto& r : t.toolResults) add("tool_results", r.content);
        }
    }
    for (const auto& d : req.tools) add("tool_definitions", d.name + ": " + d.description);
    if (req.outputSchema) add("output_schema", req.outputSchema->dump());
    return out;
}

void categoryReport(Json& m) {
    std::set<std::string> payload, declared;
    for (const auto& e : m["payload_categories"].asArray()) payload.insert(e["category"].asString());
    for (const auto& d : m["declared_categories"].asArray()) declared.insert(d.asString());
    Json undeclared = Json::array(), absent = Json::array();
    for (const auto& c : payload)
        if (!declared.count(c)) undeclared.push(Json(c));
    if (!payload.empty())
        for (const auto& c : declared)
            if (!payload.count(c)) absent.push(Json(c));
    m["undeclared_categories"] = undeclared;
    m["absent_categories"] = absent;
}

bool replyIsCut(const ai::StructuredResponse& r) {
    return r.ok ? r.stopReason == ai::StopReason::MaxTokens : r.failure.code == "response.truncated";
}

Json receivedReply(const Json& manifest, const std::string& text, int turn) {
    if (manifest["outcome"].asString() != "cut" || !manifest["received_sha256"].isString()) return Json();
    Json r = Json::object();
    r["text"] = text;
    r["bytes"] = manifest["received_bytes"];
    r["sha256"] = manifest["received_sha256"];
    r["stop_reason"] = manifest["stop_reason"];
    r["turn"] = turn;
    return r;
}

std::string cutReplyNote(const Json& received) {
    if (!received.isObject()) return ". The provider returned no text of the cut reply";
    return ". The received text is returned once with this error (as received.text with --json, else between two marker lines) and is not kept in "
           "the song; to keep it, save this output to a file of your choice";
}

// The one check behind launchRefusal and dispatchProvider: `reservation` is what would be reserved, kept context included.
static std::optional<LaunchRefusal> refusalOf(Invocation& inv, ResolvedProvider& p, const ws::ReservationRequest& reservation) {
    if (!p.provider) return std::nullopt;
    auto refused = [](const char* outcome, const std::string& code, const std::string& message) {
        return std::optional<LaunchRefusal>(LaunchRefusal{outcome, Error{code, message}});
    };
    // 1. consent for the class scope
    std::string note;  // MG-4218
    auto consent = consentRecord(inv, p.providerClass, &note);
    if (!consent.ok()) return refused("consent_required", consent.error().code, consent.error().message);
    if (!consent.value())
        return refused("consent_required", "studio.consent.required",
                       "no consent is recorded for scope '" + p.providerClass + "'" + (note.empty() ? "" : " (" + ws::consentNoteSentence(note) + ")") +
                           "; record it with: studio consent record --scope " + p.providerClass + " --i-agree. Nothing was sent or reserved");
    // 2. budget admission (read-only: the ledger's own rule)
    auto ledger = ledgerFor(inv);
    auto adm = admission(ledger, reservation);
    if (!adm.ok()) return refused("budget_refused", adm.error().code, adm.error().message);
    if (adm->outcome == "no_session") return refused("budget_refused", "studio.budget.no_session", adm->message + ". Nothing was sent");
    if (adm->outcome == "refused") return refused("budget_refused", "studio.budget.exhausted", adm->message + "; nothing was sent");
    return std::nullopt;
}

std::optional<LaunchRefusal> launchRefusal(Invocation& inv, ResolvedProvider& p, const ai::StructuredRequest& req, const std::string& session,
                                           std::int64_t retainedTokens) {
    return refusalOf(inv, p, reservationFor(req, session, p.providerClass, retainedTokens));
}

Result<DispatchResult> dispatchProvider(Invocation& inv, ResolvedProvider& p, const ai::StructuredRequest& req, const std::string& session,
                                        Json* manifestOnError, const std::vector<std::string>& declaredCategories, std::string* receivedOnError,
                                        std::int64_t retainedTokens) {
    using RD = Result<DispatchResult>;
    DispatchResult out;
    Json& m = out.manifest;
    m = baseManifest(p, session, ai::requestHash(req));
    m["transport_attempts"] = 0;
    m["network_objects"] = 0;
    m["transport_source"] = kTransportSource;
    if (p.provider) {
        if (retainedTokens > 0) m["retained_context_tokens"] = retainedTokens;
        Json declared = Json::array();
        for (const auto& d : declaredCategories) declared.push(Json(d));
        m["declared_categories"] = declared;
        m["payload_categories"] = Json::array();
        categoryReport(m);
    }
    auto fail = [&](const char* outcome, const std::string& code, const std::string& message) {
        markError(m, outcome, code);
        if (manifestOnError) *manifestOnError = m;
        return RD::fail(code, message);
    };
    if (!p.provider) {  // offline: nothing is built, contacted, consented or reserved
        m["outcome"] = "offline";
        return out;
    }
    if (auto no = refusedAsPrivate(inv, req.turns.empty() ? std::string_view() : std::string_view(req.turns.front().text)))
        return fail("private", no->code, no->message);  // MG-4338
    // 1. consent for the class scope, 2. budget admission (MG-1379: one read-only check, shared with studio song create)
    // One reservation for the check and for reserve(), so that both count the same input, the kept context included (MG-2529).
    const auto reservation = reservationFor(req, session, p.providerClass, retainedTokens);
    if (auto no = refusalOf(inv, p, reservation)) return fail(no->outcome.c_str(), no->error.code, no->error.message);
    auto ledger = ledgerFor(inv);
    if (inv.dryRun) {
        m["outcome"] = "would_send";
        return out;
    }
    auto reserved = ledger.reserve(reservation);
    if (!reserved.ok()) {
        const auto& code = reserved.error().code;
        if (code == "ws.budget.exceeded" || code == "ws.budget.cost_unknown" || code == "ws.budget.cost_policy" || code == "ws.budget.breaker_open")
            return fail("budget_refused", "studio.budget.exhausted", reserved.error().message + "; nothing was sent");
        if (code == "ws.budget.no_session") return fail("budget_refused", "studio.budget.no_session", reserved.error().message + "; nothing was sent");
        return fail("budget_refused", code, reserved.error().message + "; nothing was sent");
    }
    const ws::ProviderAttemptId attemptId = reserved->id;
    Json attempt = Json::object();
    attempt["id"] = attemptId.str();
    attempt["state"] = "reserved";
    m["attempt"] = attempt;
    if (auto d = ledger.markDispatched(attemptId); !d.ok()) {
        ws::Settlement s;
        s.outcome = ws::SettleOutcome::FailedUnsent;
        (void)ledger.settle(attemptId, s);  // not sent: a failed release only keeps too much reserved
        m["attempt"]["state"] = "failed_unsent";
        return fail("budget_refused", d.error().code, d.error().message + "; nothing was sent");
    }
    // 3. exactly one call: never retried, resent or sent to another provider
    // MG-1281: the payload categories are read from `req`, the very object passed to the provider's send below.
    m["payload_categories"] = payloadCategories(req);
    categoryReport(m);
    const ai::StructuredResponse r = p.provider->send(req);
    // MG-4363: from here on the delivered reply is held by the runner, before anything else can fail or throw.
    if (r.ok && inv.arrived && inv.arrived->on) inv.arrived->add(r.text, ai::stopReasonName(r.stopReason), replyIsCut(r) ? "cut" : "whole");
    // MG-4260: what came of a refused or broken answer (refusedText) is held too, as a cut one: shown, never used.
    if (!r.ok && !r.refusedText.empty() && inv.arrived && inv.arrived->on) inv.arrived->add(r.refusedText, ai::stopReasonName(r.stopReason), "cut");
    m["provider_calls"] = 1;
    const bool replayRefused = !r.ok && startsWith(r.failure.code, "replay.");
    const bool uncertain = !r.ok && r.failure.code == "mock.uncertain_delivery";
    m["delivery"] = r.ok ? "delivered" : uncertain ? "uncertain" : replayRefused ? "not_sent" : "failed";
    if (r.ok) m["response_hash"] = ai::responseHash(r);
    // MG-4205: the stop reason of a delivered reply is named; a reply stopped at the output limit is cut.
    const bool cut = replyIsCut(r);
    if (r.ok) {
        m["stop_reason"] = ai::stopReasonName(r.stopReason);
        m["stop_reason_raw"] = r.stopReasonRaw;
    }
    if (r.ok || cut) m["cut"] = cut;
    // MG-4363: said before the attempt is settled, which can fail: a reply that is not a JSON object is not usable.
    if (r.ok && !cut && inv.arrived && inv.arrived->on && !isJsonObjectText(r.text) && !oneFenceInner(r.text)) inv.arrived->replies.back().kind = "prose";
    m["redaction_altered"] = p.redactionAltered();
    ws::Settlement s;
    if (r.ok) {
        s.outcome = ws::SettleOutcome::Completed;
        s.usageKnown = r.usage.reported;
        if (s.usageKnown) {
            s.inputTokens = r.usage.inputTokens + r.usage.cacheCreationInputTokens + r.usage.cacheReadInputTokens;
            s.outputTokens = r.usage.outputTokens;
            s.costMicros = 0;
        }
    } else {
        s.outcome = replayRefused ? ws::SettleOutcome::FailedUnsent : ws::SettleOutcome::FailedSent;
        s.failureCode = r.failure.code.substr(0, 64);
    }
    auto settled = ledger.settle(attemptId, s);
    m["attempt"]["state"] = settled.ok() ? std::string(ws::attemptStateName(settled->state)) : std::string("dispatched");
    if (!settled.ok()) inv.warnings.push_back("the budget attempt could not be settled (" + settled.error().code + "); it stays charged at its reservation");
    const std::string terminal = "attempt " + m["attempt"]["state"].asString() + ", delivery " + m["delivery"].asString() +
                                 ", 1 provider call; no other provider was tried and nothing was resent";
    // MG-4205: a delivered reply that is refused keeps its size and SHA-256 in the manifest; its text goes to the caller.
    auto keepReceived = [&]() {
        m["received_bytes"] = static_cast<std::int64_t>(r.text.size());
        m["received_sha256"] = sha256Hex(r.text);
        if (receivedOnError) *receivedOnError = r.text;
    };
    if (cut) {  // checked before anything else about the text: a cut reply is never a finished one
        if (r.ok) keepReceived();
        const std::string why = r.ok ? "stop reason " + ai::stopReasonName(r.stopReason) + ", " + std::to_string(r.text.size()) + " bytes received"
                                     : "provider failure " + ai::describeFailure(r.failure);
        return fail("cut", "studio.provider.reply_cut", "the reply was cut at the output limit (" + why + ") and was not used; " + terminal);
    }
    if (!r.ok) {
        const std::string code = providerErrorCode(r);
        return fail("provider_failure", code, "provider failure " + ai::describeFailure(r.failure) + "; " + terminal);
    }
    std::string text = r.text;
    bool fenceRemoved = false;
    if (!isJsonObjectText(text))
        if (auto inner = oneFenceInner(text)) {
            text = std::move(*inner);
            fenceRemoved = true;
        }
    m["fence_removed"] = fenceRemoved;
    if (!isJsonObjectText(text)) {
        keepReceived();
        return fail("provider_failure", "studio.provider.malformed_reply", "the reply is not a JSON object and was not used; " + terminal);
    }
    m["outcome"] = "sent";
    out.reply = std::move(text);
    return out;
}

namespace {

// ---------------- handlers ----------------
R cmdProviderList(Invocation&) {
    Json arr = Json::array();
    for (const auto& c : classes()) arr.push(classJson(c));
    Json j = Json::object();
    j["providers"] = arr;
    j["default"] = "offline";
    return j;
}

R cmdProviderShow(Invocation& inv) {
    const std::string cls = argWord(inv.params, 0);
    for (const auto& c : classes()) {
        if (cls != c.cls) continue;
        Json j = classJson(c);
        Json rules = Json::array();
        for (const char* r : c.rules) rules.push(r);
        j["rules"] = rules;
        return j;
    }
    return failJ("studio.usage.provider_class", "unknown provider class '" + cls + "'; use offline, mock, replay, local or cloud");
}

R cmdProviderSelect(Invocation& inv) {
    auto p = resolveProvider(inv.params["provider"].asString());
    if (!p.ok()) return R(p.error());
    Json j = Json::object();
    j["outcome"] = "selected";
    j["stored"] = false;
    j["provider_class"] = p->providerClass;
    j["provider"] = p->name;
    j["is_mock"] = p->provider ? p->provider->isMock() : false;
    j["live"] = false;
    j["cost_usd"] = 0;
    j["file_sha256"] = p->fileSha256.empty() ? Json() : Json(p->fileSha256);
    j["calls_available"] = p->callsAvailable;
    if (p->provider) {
        j["consent_scope"] = p->providerClass;
        auto c = consentRecord(inv, p->providerClass);
        if (!c.ok()) return R(c.error());
        j["consent_recorded"] = c.value().has_value();
    } else {
        j["consent_scope"] = Json();
        j["consent_recorded"] = Json();
    }
    return j;
}

R cmdProviderSend(Invocation& inv) {
    if (inv.arrived) inv.arrived->on = true;  // MG-4363
    const std::string session = sessionOf(inv.params);
    const std::string model = inv.params["model"].isString() ? inv.params["model"].asString() : std::string(kDefaultRequestModel);
    const int maxTokens = inv.params["max_tokens"].isInt() ? static_cast<int>(inv.params["max_tokens"].asInt()) : kDefaultMaxTokens;
    const Json& out = inv.params["out"];
    // An existing manifest file is refused before anything else happens.
    if (out.isString() && !inv.params["overwrite"].asBool()) {
        std::error_code ec;
        if (std::filesystem::exists(pathFromUtf8(out.asString()), ec))
            return failJ("studio.output.exists", "the output file already exists and was not changed; pass --overwrite to replace it. Nothing was sent");
    }
    auto p = resolveProvider(inv.params["provider"].asString());
    if (!p.ok()) return R(p.error());
    // MG-4363: the place of the run file is checked before anything is reserved or sent, a probe file included.
    OutputSave save;
    if (inv.host) save.failAt = inv.host->exportFaults.manifestSave;  // test switch
    if (out.isString())
        if (auto place = inv.checkOutputPlace(out.asString(), true, &save); !place.ok())
            return R(Error{place.error().code, place.error().message + ". Nothing was sent"});
    const auto req = providerRequest(inv.params["prompt"].asString(), model, maxTokens);
    const auto retained = retainedTokensOf(inv.params);
    if (!retained.ok()) return R(retained.error());
    Json manifestOnError;
    std::string received;
    auto d = dispatchProvider(inv, p.value(), req, session, &manifestOnError, {"system", "user_text"}, &received,
                              retained.value());
    auto writeManifest = [&](const Json& m) -> Result<Json> {
        if (!out.isString()) return Json();
        return inv.writeOutput(out.asString(), m.dump(1) + "\n", "json", &save);
    };
    const auto whyNot = [&](const Error& e) { return save.cause ? save.cause->message : e.message; };  // the file is named beside it
    if (!d.ok()) {
        // MG-4363 FR-007: when a reply arrived (cut or prose), a run file that could not be written wins: the error names
        // the file and the reason and ends with exit 3; the reply is still shown and the provider's error follows.
        const bool replyArrived = inv.arrived && !inv.arrived->replies.empty();
        std::optional<Error> runFileFailed;
        if (auto w = writeManifest(manifestOnError); !w.ok()) {
            if (replyArrived) runFileFailed = Error{w.error().code, "the run file " + out.asString() + " was not written (" + whyNot(w.error()) + "); "};
            else inv.warnings.push_back("the run manifest was not written: " + w.error().code);
        }
        const auto failWith = [&](const std::string& note) {
            if (runFileFailed) return R(Error{runFileFailed->code, runFileFailed->message + d.error().code + ": " + d.error().message + note});
            return R(Error{d.error().code, d.error().message + note});
        };
        // MG-4205: a cut reply is named and its text kept in the error result (never in the run file).
        if (manifestOnError["outcome"].asString() == "cut") {
            Json er = Json::object();
            er["cut"] = true;
            er["stop_reason"] = manifestOnError["stop_reason"].isString() ? manifestOnError["stop_reason"] : Json();
            const Json reply = receivedReply(manifestOnError, received, 0);
            if (reply.isObject()) er["received"] = reply;  // the runner adds usable (MG-4363)
            inv.errorResult = er;
            return failWith(cutReplyNote(reply));
        }
        // MG-4363: a reply that is not a JSON object is returned too (as received, marked not usable).
        if (d.error().code == "studio.provider.malformed_reply" && replyArrived) return failWith(cutReplyNote(Json::object()));
        if (runFileFailed) return failWith("");
        return R(d.error());
    }
    Json j = d->manifest;
    j["sent"] = j["outcome"].asString() == "sent";
    if (j["sent"].asBool()) j["reply"] = d->reply;
    auto w = writeManifest(d->manifest);
    if (!w.ok())  // MG-4363: the reply is not in a result yet, so the runner returns it with this error
        return R(Error{w.error().code, "the run file " + out.asString() + " was not written (" + whyNot(w.error()) +
                                           "); the reply is returned with this error and nothing was resent"});
    if (j["sent"].asBool() && inv.arrived) inv.arrived->markInResult();
    if (out.isString()) j["output"] = w.value();
    return j;
}

// MG-1290: the import source of the song's head ("" = the person's own material), read from the song, never from a flag.
Result<std::string> importOriginOf(Invocation& inv) {
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<std::string>(snap.error());
    return ai::sendrights::materialOf(&snap->envelope.score).origin;
}

// MG-1290: the rights answer apart from the send consent. It is read from its own record only.
Result<Json> rightsJson(Invocation& inv, const ws::ConsentStoreFile& store) {
    auto origin = importOriginOf(inv);
    if (!origin.ok()) return R(origin.error());
    std::optional<ws::RightsAnswer> a;
    if (!origin->empty()) {
        auto found = ws::findRightsAnswer(store, inv.service, origin.value());
        if (!found.ok()) return R(consentStoreError(found.error()));
        a = found.value();
    }
    Json j = Json::object();
    j["imported"] = !origin->empty();
    j["origin"] = origin->empty() ? Json() : Json(origin.value());
    j["answer"] = origin->empty() ? Json() : Json(!a ? "not_answered" : a->yes ? "yes" : "no");
    j["statement"] = a ? Json(a->statement) : Json();
    j["actor"] = a ? Json(a->actor) : Json();
    j["recorded_at"] = a ? Json(a->recordedAt) : Json();
    j["note"] = "A rights answer is not permission to send; send consent is listed under consents and provider_grants.";
    return j;
}

R cmdConsentRights(Invocation& inv) {
    const bool clear = inv.params["clear"].isBool() && inv.params["clear"].asBool();
    const std::string answer = inv.params["answer"].asString();
    if (clear == !answer.empty()) return failJ("studio.usage.params", "give either --answer yes|no or --clear; nothing was recorded");
    auto origin = importOriginOf(inv);
    if (!origin.ok()) return R(origin.error());
    if (origin->empty())
        return failJ("studio.rights.not_imported", "this song was not read from a MIDI file or a song text: there is no rights question; nothing was recorded");
    const ws::UtcTime at = inv.now ? inv.now() : ws::utcNow();
    if (!inv.dryRun) {
        ws::ConsentStoreFile store(ws::resolveConsentStorePath());
        auto s = clear ? ws::clearRightsAnswer(store, inv.service, origin.value())
                       : ws::recordRightsAnswer(store, inv.service, origin.value(), answer == "yes", "cli", at);
        if (!s.ok()) return R(consentStoreError(s.error()));
    }
    Json j = Json::object();
    j["outcome"] = std::string(inv.dryRun ? "would_" : "") + (inv.dryRun ? (clear ? "clear" : "record") : (clear ? "cleared" : "recorded"));
    j["origin"] = origin.value();
    j["answer"] = clear ? Json() : Json(answer);
    j["statement"] = clear ? Json() : Json(ws::kConsentRightsStatement);
    j["actor"] = "cli";
    j["recorded_at"] = clear ? Json() : Json(ws::formatUtc(at));
    return j;
}

R cmdConsentShow(Invocation& inv) {
    Json arr = Json::array();
    for (const char* scope : {"mock", "replay"}) {
        std::string note;  // MG-4218
        auto c = consentRecord(inv, scope, &note);
        if (!c.ok()) return R(c.error());
        Json e = Json::object();
        e["scope"] = scope;
        e["recorded"] = c.value().has_value();
        if (!note.empty()) {
            e["note"] = note;
            e["note_text"] = ws::consentNoteSentence(note);
        }
        e["flag"] = c.value() ? Json((*c.value())["flag"].asString()) : Json();
        e["actor"] = c.value() ? Json((*c.value())["actor"].asString()) : Json();
        e["recorded_at"] = c.value() ? Json((*c.value())["recorded_at"].asString()) : Json();
        arr.push(e);
    }
    Json grants = Json::array();
    ws::ConsentStoreFile store(ws::resolveConsentStorePath());
    auto pg = store.providerGrants();
    if (!pg.ok()) return R(consentStoreError(pg.error()));
    for (const auto& g : pg.value()) {
        Json e = Json::object();
        e["provider"] = g.provider;
        e["destination"] = g.destination;
        e["model"] = g.model;
        e["actor"] = g.actor;
        e["recorded_at"] = g.recordedAt;
        grants.push(e);
    }
    auto rights = rightsJson(inv, store);
    if (!rights.ok()) return rights;
    Json j = Json::object();
    j["consents"] = arr;
    j["provider_grants"] = grants;
    j["rights"] = rights.value();  // MG-1290
    // MG-4218: the file system gives no creation time for the song's database file (some Linux file systems), so its
    // consents are matched on the folder and the device and inode number only.
    if (auto place = ws::songPlaceOf(inv.projectDir); place.ok() && place.value().known() && !place.value().fileKnown) {
        j["place_file"] = "unknown";
        j["place_file_text"] = "file unknown: this file system gives no creation time, so the song is recognised by its folder and file number only";
    }
    return j;
}

R cmdConsentRecord(Invocation& inv) {
    const std::string scope = inv.params["scope"].asString();
    if (scope == "local" || scope == "cloud" || scope == "claude")
        return failJ("studio.provider.unavailable_in_cli", "consent for '" + scope + "' cannot be recorded: that provider is not available in the studio CLI");
    if (scope != "mock" && scope != "replay") return failJ("studio.usage.scope", "--scope must be mock or replay");
    // The schema already requires i_agree = true; this guard keeps the rule if the schema is ever relaxed.
    if (!inv.params["i_agree"].isBool() || !inv.params["i_agree"].asBool())
        return failJ("studio.usage.params", "consent is recorded only with --i-agree; nothing was recorded");
    const ws::UtcTime at = inv.now ? inv.now() : ws::utcNow();
    // MG-4218: and to its place; a place that cannot be read records nothing.
    auto place = ws::songPlaceOf(inv.projectDir);
    if (!place.ok()) return R(consentStoreError(place.error()));
    if (!inv.dryRun) {  // MG-896: the one per-user consent store, bound to this song (project id and consent anchor)
        ws::ConsentStoreFile store(ws::resolveConsentStorePath());
        if (auto s = ws::recordSongConsent(store, inv.service, scope, "cli", at, place.value()); !s.ok()) return R(consentStoreError(s.error()));
    }
    Json j = Json::object();
    j["outcome"] = "recorded";
    j["scope"] = scope;
    j["flag"] = "--i-agree";
    j["actor"] = "cli";
    j["recorded_at"] = ws::formatUtc(at);
    return j;
}

using WhenHeld = ws::ConsentStoreFile::WhenHeld;

// MG-4365: what `studio consent withdraw` found of one kind; count: nothing when it can't be known.
struct WithdrawnKind {
    const char* kind;
    std::optional<int> count;
    std::string words;  // for the sentence, with its number when known
};

std::string songsFor(std::optional<int> n, const char* what) {
    if (!n) return std::string("the songs for ") + what;
    return std::to_string(*n) + (*n == 1 ? " song for " : " songs for ") + what;
}

// The kinds of consents that count in this consent place, before a withdrawal. The approvals of song batches lie in the
// folders of the batches and can't be counted from here.
std::vector<WithdrawnKind> consentsThatCount(const ws::ConsentStoreFile& store, WhenHeld held) {
    std::optional<int> providers, songs;
    if (const auto s = store.load(held); s.ok()) {
        providers = songs = 0;
        for (const auto& g : s.value().grants) ++*(g.kind == "provider" ? providers : songs);
    }
    std::optional<int> verbs = 0, code = 0;
    const auto add = [](std::optional<int>& sum, std::optional<int> n) { sum = sum && n ? std::optional<int>(*sum + *n) : std::nullopt; };
    std::set<std::filesystem::path> folders{store.path().parent_path().lexically_normal()};
    if (!ws::consentPlaceIsGiven()) folders.insert(ws::studioDataFolder().lexically_normal());  // a given place stands alone
    for (const auto& f : folders) {
        add(verbs, ai::apiroute::countConsents(f / "claude-api", store.path()));
        add(code, ws::countClaudeCodeConsents(f / "claude-cli" / "cli-route.json", store.path()));
    }
    const auto number = [](std::optional<int> n) { return n ? std::to_string(*n) + " " : std::string("those "); };
    std::vector<WithdrawnKind> all{{"provider", providers, number(providers) + "for AI providers"},
                                   {"mock_replay", songs, number(songs) + "for mock and replay"},
                                   {"ai_verbs", verbs, songsFor(verbs, "the AI verbs")},
                                   {"claude_code", code, songsFor(code, "Claude Code")}};
    std::erase_if(all, [](const WithdrawnKind& k) { return k.count == 0; });
    return all;
}

R cmdConsentWithdraw(Invocation& inv) {
    ws::ConsentStoreFile store(ws::resolveConsentStorePath());
    // Counting comes first, so it doesn't wait: another program that has the file in use must not delay the withdrawal.
    const auto kinds = consentsThatCount(store, inv.dryRun ? WhenHeld::Wait : WhenHeld::GiveUp);
    ws::ConsentStoreFile::Withdrawn done;
    if (!inv.dryRun) done = store.withdraw(ws::Withdrawal::all("cli"));
    if (!done.stored.ok())
        return failJ("studio.consent.withdrawal_not_stored",
                     "The withdrawal was not stored: " + done.stored.error().message +
                         (done.cleared.ok() ? ". The consents for AI providers and for mock and replay were removed; those for the AI verbs, for Claude "
                                              "Code and for song batches still count."
                                            : ". Your consents still count.") +
                         " When the cause is gone, run the command again.");
    std::string list;
    Json found = Json::array();
    for (const auto& k : kinds) {
        list += k.words + ", ";
        Json e = Json::object();
        e["kind"] = k.kind;
        if (k.count) e["count"] = Json(static_cast<std::int64_t>(*k.count));
        found.push(e);
    }
    Json batch = Json::object();
    batch["kind"] = "song_batch";
    found.push(batch);
    std::string text;
    if (inv.dryRun)
        text = "Nothing was withdrawn (dry run). The command would take back: " + list + "and every approved song batch.";
    else if (kinds.empty())
        text = "There was no consent to withdraw. Approvals of song batches, if there are any, no longer count.";
    else
        text = "All consents were withdrawn: " + list + "and every approved song batch. The next request asks again. A request that is already on "
               "its way in another program is not stopped.";
    Json notStored = Json::array();
    if (!done.cleared.ok()) {
        const std::string reason = std::string(ws::kConsentStoreFileName) + ": " + done.cleared.error().message;
        const auto stayed = store.loadWithoutWithdrawals(WhenHeld::GiveUp);
        const auto has = [&](const char* kind) {
            return !stayed.ok() || std::any_of(stayed.value().grants.begin(), stayed.value().grants.end(), [&](const ws::ConsentGrant& g) { return g.kind == kind; });
        };
        for (const auto& [kind, what, words] : {std::tuple("provider", "provider", "AI providers"), std::tuple("song", "mock_replay", "mock and replay")}) {
            if (!has(kind)) continue;
            Json e = Json::object();
            e["what"] = what;
            e["reason"] = reason;
            notStored.push(e);
            text += std::string(" Old entries for ") + words + " could not be removed: " + reason +
                    ". This version no longer uses them; an older version of MidiGenesis might.";
        }
    }
    Json j = Json::object();
    j["withdrawn"] = !inv.dryRun;
    j["kinds"] = found;
    j["not_stored"] = notStored;
    j["text"] = text;
    return j;
}

// MG-1260: one line per proposal charged to this session whose latest decision is a stale or locked refusal, with the
// spend of its staging run's attempts, and a session total that counts each attempt once.
Json refusedLines(const std::vector<RefusedProposal>& refused, const std::vector<ws::ProviderAttemptRecord>& atts, const std::string& label,
                  Json& total) {
    auto pick = [&](const std::set<std::string>& ids) {
        std::vector<ws::ProviderAttemptRecord> out;
        for (const auto& a : atts)
            if (ids.count(a.id.str())) out.push_back(a);
        return ws::sumUsage(out);
    };
    Json lines = Json::array();
    std::set<std::string> all;
    std::int64_t proposals = 0;
    for (const auto& r : refused) {
        if (r.record.budgetSession != label) continue;
        const std::set<std::string> ids(r.record.providerAttempts.begin(), r.record.providerAttempts.end());
        all.insert(ids.begin(), ids.end());
        const ws::BudgetUsage u = pick(ids);
        Json x = Json::object();
        x["proposal"] = r.record.id;
        x["role"] = r.record.role;
        x["refusal"] = r.refusal;
        x["refusals"] = Json(static_cast<std::int64_t>(r.refusals));
        x["requests"] = Json(u.requests);
        x["input_tokens"] = Json(u.inputTokens);
        x["output_tokens"] = Json(u.outputTokens);
        x["cost_usd"] = Json(usd(u.knownCostMicros));
        x["unknown_cost_attempts"] = u.unknownCostAttempts;
        lines.push(x);
        ++proposals;
    }
    const ws::BudgetUsage u = pick(all);
    total = Json::object();
    total["proposals"] = Json(proposals);
    total["requests"] = Json(u.requests);
    total["input_tokens"] = Json(u.inputTokens);
    total["output_tokens"] = Json(u.outputTokens);
    total["cost_usd"] = Json(usd(u.knownCostMicros));
    total["unknown_cost_attempts"] = u.unknownCostAttempts;
    return lines;
}

// MG-1338: role budgets that are one role written in two ways. A name that looks like a key isn't printed.
Json duplicateRolesJson(const std::vector<ws::DuplicateRoleGroup>& groups) {
    const auto shown = [](const std::string& role) { return ai::validateKeyTerms(ws::foldRoleKey(role), "role").ok() ? role : std::string("(not shown)"); };
    Json out = Json::array();
    for (const auto& g : groups) {
        Json roles = Json::array();
        std::vector<std::string> names;
        for (const auto& role : g.roles) {
            names.push_back(shown(role));
            roles.push(Json(names.back()));
        }
        Json d = Json::object();
        d["code"] = ws::kDuplicateRoleCode;
        d["session"] = g.session;
        d["key"] = shown(g.key);
        d["roles"] = roles;
        d["message"] = ws::duplicateRoleText(g.session, names);
        out.push(d);
    }
    return out;
}

R sessionJson(ws::ProviderBudgetLedger& ledger, const ws::ProviderBudgetRecord& b, const std::vector<RefusedProposal>& refused) {
    auto u = ledger.usage(b.sessionLabel);
    if (!u.ok()) return R(u.error());
    auto atts = ledger.attempts(b.sessionLabel);
    if (!atts.ok()) return R(atts.error());
    auto roleBudgets = ledger.roleBudgets(b.sessionLabel);
    if (!roleBudgets.ok()) return R(roleBudgets.error());
    Json j = Json::object();
    j["label"] = b.sessionLabel;
    j["limits"] = limitsJson(b.limits);
    Json usage = Json::object();
    usage["requests"] = Json(u->requests);
    usage["input_tokens"] = Json(u->inputTokens);
    usage["output_tokens"] = Json(u->outputTokens);
    usage["known_cost_usd"] = Json(usd(u->knownCostMicros));
    usage["unknown_cost_attempts"] = u->unknownCostAttempts;
    // MG-1314: what was billed from reported usage and what is only booked at its worst-case reservation, apart.
    const ws::SpendSplit split = ws::spendSplit(atts.value());
    Json billed = Json::object();
    billed["attempts"] = split.billed.attempts;
    billed["cost_usd"] = Json(usd(split.billed.knownCostMicros));
    billed["unknown_cost_attempts"] = split.billed.unknownCostAttempts;
    usage["billed"] = billed;
    Json booked = Json::object();
    booked["attempts"] = split.booked.attempts;
    booked["worst_case_usd"] = Json(usd(split.booked.knownCostMicros));
    booked["unknown_cost_attempts"] = split.booked.unknownCostAttempts;
    usage["booked"] = booked;
    j["usage"] = usage;
    Json states = Json::object();
    for (const auto& a : atts.value()) {
        const std::string n(ws::attemptStateName(a.state));
        states[n] = Json(states[n].asInt() + 1);
    }
    j["attempts"] = states;
    j["open_attempts"] = u->openAttempts;
    Json total;
    j["refused_proposals"] = refusedLines(refused, atts.value(), b.sessionLabel, total);  // MG-1260
    j["refused_proposals_total"] = total;
    j["diagnostics"] = duplicateRolesJson(ws::duplicateRoleBudgets(b.sessionLabel, roleBudgets.value()));  // MG-1338
    return j;
}

R cmdBudgetShow(Invocation& inv) {
    auto ledger = ledgerFor(inv);
    auto refusedR = loadRefusedProposals(inv.service);
    if (!refusedR.ok()) return R(refusedR.error());
    const std::vector<RefusedProposal> refused = std::move(refusedR).take();
    Json arr = Json::array();
    if (inv.params["session"].isString()) {
        auto b = ledger.sessionBudget(inv.params["session"].asString());
        if (!b.ok()) return R(b.error());
        if (!b.value()) return failJ("studio.budget.no_session", "no budget session '" + inv.params["session"].asString() + "'");
        auto s = sessionJson(ledger, *b.value(), refused);
        if (!s.ok()) return s;
        arr.push(s.value());
    } else {
        // Copy the rows and release the read transaction first: sessionJson
        // reads usage and attempts through the ledger, which opens its own.
        std::vector<ws::ProviderBudgetRecord> budgets;
        {
            auto rd = inv.service.store().read();
            if (!rd.ok()) return R(rd.error());
            auto all = rd.value()->sessionBudgets();
            if (!all.ok()) return R(all.error());
            budgets = all.value();
        }
        for (const auto& b : budgets) {
            auto s = sessionJson(ledger, b, refused);
            if (!s.ok()) return s;
            arr.push(s.value());
        }
    }
    Json j = Json::object();
    j["sessions"] = arr;
    return j;
}

// MG-1375 (CAP-0089 AC-3): how often and by how much reported usage passed the preflight estimate, input and output apart.
// Reads only; contacts no provider.
R cmdBudgetOverruns(Invocation& inv) {
    if (!inv.params["session"].isString()) return failJ("studio.usage.session", "budget overruns needs --session <label>; nothing was read");
    const std::string label = inv.params["session"].asString();
    auto ledger = ledgerFor(inv);
    auto rep = ws::estimateOverruns(ledger, label);
    if (!rep.ok()) {
        if (rep.error().code == "ws.budget.no_session") return failJ("studio.budget.no_session", "no budget session '" + label + "'");
        return R(rep.error());
    }
    return ws::overrunReportJson(rep.value());
}

R cmdBudgetCheck(Invocation& inv) {
    const std::string session = sessionOf(inv.params);
    std::string cls = "mock";
    if (inv.params["provider"].isString()) {
        auto p = resolveProvider(inv.params["provider"].asString());
        if (!p.ok()) return R(p.error());
        cls = p->providerClass;
    }
    const std::string model = inv.params["model"].isString() ? inv.params["model"].asString() : std::string(kDefaultRequestModel);
    const int maxTokens = inv.params["max_tokens"].isInt() ? static_cast<int>(inv.params["max_tokens"].asInt()) : kDefaultMaxTokens;
    const auto req = providerRequest(inv.params["prompt"].asString(), model, maxTokens);
    const auto retained = retainedTokensOf(inv.params);
    if (!retained.ok()) return R(retained.error());
    const auto reservation = reservationFor(req, session, cls, retained.value());
    auto ledger = ledgerFor(inv);
    const int calls = inv.params["calls"].isInt() ? static_cast<int>(inv.params["calls"].asInt()) : 1;
    if (calls < 1 || calls > ws::kMaxPlanCalls) return failJ("studio.usage.limits", "--calls must be between 1 and 10000");
    auto a = admission(ledger, reservation, calls);
    if (!a.ok()) return R(a.error());
    Json j = Json::object();
    j["outcome"] = a->outcome;
    j["session"] = session;
    Json res = Json::object();
    res["input_tokens"] = Json(reservation.inputTokens);
    if (reservation.retainedContextTokens > 0) res["retained_context_tokens"] = Json(reservation.retainedContextTokens);
    res["output_tokens"] = Json(reservation.outputTokens);
    res["cost_usd"] = 0;
    j["reservation"] = res;
    j["dimension"] = a->dimension.empty() ? Json() : Json(a->dimension);
    if (a->outcome != "no_session") {  // MG-2529
        Json el = Json::object();
        el["eligible"] = a->eligibility.eligible;
        el["calls"] = static_cast<std::int64_t>(a->eligibility.callsRequested);
        el["calls_that_fit"] = static_cast<std::int64_t>(a->eligibility.callsThatFit);
        el["binding_limit"] = a->eligibility.bindingLimit.empty() ? Json() : Json(a->eligibility.bindingLimit);
        j["eligibility"] = el;
    }
    return j;
}

// MG-2529: the session's attempts grouped as uncertain, retained, completed without a result, failed, cancelled and
// open, with each group's charge. Reads stored state only; sends nothing.
R cmdBudgetUncertainty(Invocation& inv) {
    const std::string session = sessionOf(inv.params);
    auto ledger = ledgerFor(inv);
    auto v = ledger.uncertaintyView(session);
    if (!v.ok()) {
        if (v.error().code == "ws.budget.no_session") return failJ("studio.budget.no_session", "no budget session '" + session + "'");
        return R(v.error());
    }
    Json groups = Json::object();
    for (const auto& [name, g] : v->groups) {
        Json arr = Json::array();
        for (const auto& a : g.attempts) {
            Json e = Json::object();
            e["id"] = a.id.str();
            e["role"] = a.role;
            e["model"] = a.model;
            e["is_mock"] = a.mock;
            arr.push(e);
        }
        Json c = Json::object();
        c["requests"] = Json(g.charge.requests);
        c["input_tokens"] = Json(g.charge.inputTokens);
        c["output_tokens"] = Json(g.charge.outputTokens);
        c["cost_usd"] = g.charge.costMicros ? Json(usd(*g.charge.costMicros)) : Json();
        Json gj = Json::object();
        gj["count"] = static_cast<std::int64_t>(g.attempts.size());
        gj["attempts"] = arr;
        gj["charge"] = c;
        groups[name] = gj;
    }
    Json j = Json::object();
    j["session"] = session;
    j["groups"] = groups;
    return j;
}

// MG-2725: the person checks the session's uncertain calls against stored proof (request-journal receipts and intents
// that were never dispatched). Reconciles only with proof; the rest is held. Sends nothing.
R cmdBudgetVerify(Invocation& inv) {
    const std::string session = inv.params["session"].asString();
    auto ledger = ledgerFor(inv);
    auto b = ledger.sessionBudget(session);
    if (!b.ok()) return R(b.error());
    if (!b.value()) return failJ("studio.budget.no_session", "no budget session '" + session + "'");
    Json reconciled = Json::array();
    Json held = Json::array();
    if (!inv.dryRun) {
        auto rep = ledger.verifyUncertain(session, ws::hostActor(ws::Host::Cli));
        if (!rep.ok()) return R(rep.error());
        for (const auto& [list, to, proof] : {std::tuple{&rep->reconciledCompleted, "completed", "receipt"},
                                              std::tuple{&rep->reconciledUnsent, "failed_unsent", "never_dispatched"}})
            for (const auto& id : *list) {
                Json e = Json::object();
                e["attempt"] = id.str();
                e["to"] = to;
                e["proof"] = proof;
                reconciled.push(e);
            }
        for (const auto& h : rep->held) {
            Json e = Json::object();
            e["attempt"] = h.attempt.str();
            e["reason"] = h.reason;
            e["mock"] = h.mock;
            held.push(e);
        }
    }
    Json j = Json::object();
    j["session"] = session;
    j["reconciled"] = reconciled;
    j["held"] = held;
    j["sent"] = 0;
    return j;
}

// MG-2518: the approved handoffs of a session (orch.handoff.applied records), oldest first. Reads only; sends nothing.
R cmdHandoffShow(Invocation& inv) {
    auto sid = ws::SessionId::parse(inv.params["session"].asString());
    if (!sid.ok()) return failJ("studio.usage.session", "--session must be a session id (ses_...)");
    {
        auto rd = inv.service.store().read();
        if (!rd.ok()) return R(rd.error());
        auto s = rd.value()->session(sid.value());
        if (!s.ok()) return R(s.error());
        if (!s.value()) return failJ("orch.session.not_found", "no session " + sid.value().str());
    }
    auto approvals = orch::handoffApprovals(inv.service.store(), sid.value());
    if (!approvals.ok()) return R(approvals.error());
    Json list = Json::array();
    // FR-012: every stored result of each moved task, with its provenance (the handoff block when it carries one).
    Json results = Json::array();
    for (const auto& a : approvals.value()) {
        list.push(orch::handoffApprovalToJson(a));
        for (const auto& m : a.moved) {
            auto stored = orch::listCandidates(inv.service, m.task);
            if (!stored.ok()) return R(stored.error());
            for (const auto& c : stored.value()) {
                Json row = Json::object();
                row["approval"] = a.approval;
                row["task"] = m.task.str();
                row["key"] = m.key;
                row["record_hash"] = c.recordHash;
                row["provenance"] = orch::candidateRecordToJson(c.record)["provenance"];
                results.push(row);
            }
        }
    }
    Json j = Json::object();
    j["session"] = sid.value().str();
    j["approvals"] = list;
    j["results"] = results;
    return j;
}

// MG-2529: the person closes the session's call breaker; recorded as budget.breaker_reset. Sends nothing.
R cmdBudgetBreakerReset(Invocation& inv) {
    const std::string session = inv.params["session"].asString();
    auto ledger = ledgerFor(inv);
    auto b = ledger.sessionBudget(session);
    if (!b.ok()) return R(b.error());
    if (!b.value()) return failJ("studio.budget.no_session", "no budget session '" + session + "'");
    if (!inv.dryRun)
        if (auto st = ledger.resetBreaker(session, ws::hostActor(ws::Host::Cli)); !st.ok()) return R(st.error());
    Json j = Json::object();
    j["outcome"] = "reset";
    j["session"] = session;
    return j;
}

R cmdBudgetSet(Invocation& inv) {
    const std::string session = inv.params["session"].asString();
    ws::BudgetLimitValues l;
    l.maxRequests = inv.params["max_requests"].asInt(0);
    l.maxInputTokens = inv.params["max_input_tokens"].asInt(0);
    l.maxOutputTokens = inv.params["max_output_tokens"].asInt(0);
    const double cost = inv.params["max_cost_usd"].asDouble(0);
    if (cost < 0 || cost > 1e6) return failJ("studio.usage.limits", "--max-cost-usd must be between 0 and 1000000");
    l.maxCostMicros = static_cast<std::int64_t>(cost * 1e6 + 0.5);
    // MG-2529: the session's guards (person only); on an existing session they are the only change allowed.
    const bool guards = inv.params["max_call_cost_micros"].isInt() || inv.params["breaker_threshold"].isInt();
    const bool limitsGiven = inv.params["max_requests"].isInt() || inv.params["max_input_tokens"].isInt() ||
                             inv.params["max_output_tokens"].isInt() || inv.params["max_cost_usd"].isNumber();
    auto ledger = ledgerFor(inv);
    auto existing = ledger.sessionBudget(session);
    if (!existing.ok()) return R(existing.error());
    if (existing.value() && (!guards || limitsGiven))
        return failJ("ws.service.exists", "budget session '" + session + "' already exists and keeps its limits; use another --session label");
    const std::int64_t callCeiling = inv.params["max_call_cost_micros"].asInt(existing.value() ? existing.value()->maxCallCostMicros.value_or(0) : 0);
    const std::int64_t breaker = inv.params["breaker_threshold"].asInt(existing.value() ? existing.value()->breakerThreshold.value_or(0) : 0);
    if (callCeiling < 0 || callCeiling > ws::kMaxCostMicros || breaker < 0 || breaker > ws::kMaxBreakerThreshold)
        return failJ("studio.usage.limits", "--max-call-cost-micros must be 0 or more and --breaker-threshold 0..1000");
    if (!inv.dryRun) {
        if (!existing.value()) {
            auto opened = ledger.openSession(session, l);
            if (!opened.ok()) {
                if (opened.error().code == "ws.budget.limits" || opened.error().code == "ws.budget.label")
                    return failJ("studio.usage.limits", opened.error().message);
                return R(opened.error());
            }
        }
        if (guards) {
            auto set = ledger.setGuards(session, callCeiling, static_cast<int>(breaker), ws::hostActor(ws::Host::Cli));
            if (!set.ok()) {
                if (set.error().code == "ws.budget.limits") return failJ("studio.usage.limits", set.error().message);
                return R(set.error());
            }
        }
    }
    Json j = Json::object();
    j["outcome"] = existing.value() ? "guards_set" : "opened";
    j["session"] = session;
    j["limits"] = limitsJson(existing.value() ? existing.value()->limits : l);
    if (guards) {
        Json g = Json::object();
        g["max_call_cost_micros"] = callCeiling;
        g["breaker_threshold"] = breaker;
        j["guards"] = g;
    }
    return j;
}

// ---------------- catalog records ----------------
const char* kManifestProps = R"js("format": {"type": "string"}, "version": {"type": "integer"},
    "provider_class": {"type": "string", "enum": ["offline", "mock", "replay"]}, "provider": {"type": "string"},
    "is_mock": {"type": "boolean"}, "live": {"type": "boolean", "enum": [false]}, "cost_usd": {"type": "number"},
    "provider_calls": {"type": "integer", "minimum": 0, "maximum": 1}, "resent": {"type": "boolean", "enum": [false]},
    "switched": {"type": "boolean", "enum": [false]}, "fallback": {"type": "boolean", "enum": [false]},
    "delivery": {"type": "string", "enum": ["delivered", "failed", "uncertain", "not_sent"]},
    "outcome": {"type": "string", "enum": ["sent", "offline", "would_send"]}, "request_hash": {"type": "string"},
    "redaction_altered": {"type": "boolean"}, "sent": {"type": "boolean"}, "reply": {"type": "string"},
    "exit": {"type": "integer"},
    "stop_reason": {"type": "string", "description": "MG-4205: the stop reason of the delivered reply (end_turn, max_tokens, none, unknown, ...)"},
    "stop_reason_raw": {"type": "string", "description": "the provider's own stop reason value"},
    "cut": {"type": "boolean", "description": "MG-4205: the reply stopped at the output limit; a cut reply is refused (studio.provider.reply_cut)"},
    "fence_removed": {"type": "boolean", "description": "MG-4205: one code fence around the JSON object was taken off"},
    "received_bytes": {"type": "integer", "minimum": 0, "description": "MG-4205: size of a refused reply's text (the text itself is never in the run file)"},
    "received_sha256": {"type": "string", "description": "MG-4205: SHA-256 of a refused reply's text"},
    "retained_context_tokens": {"type": "integer", "minimum": 1, "description": "the kept context that was counted as input; only with --retained-tokens"})js";

CatalogInfo info(const char* params, const std::string& output, const char* side, std::vector<CatalogExample> examples,
                 std::vector<std::string> outcomes = {}) {
    CatalogInfo c;
    c.params = schemaOf(params);
    c.output = schemaOf(output.c_str());
    c.sideEffect = side;
    c.baseRevision = "none";
    c.examples = std::move(examples);
    c.outcomes = std::move(outcomes);
    return c;
}

const char* kClassItem = R"({"type": "object", "required": ["class", "available", "default", "is_mock", "live", "remote", "select"],
    "properties": {"class": {"type": "string"}, "available": {"type": "boolean"}, "default": {"type": "boolean"},
    "is_mock": {"type": "boolean"}, "live": {"type": "boolean"}, "remote": {"type": "boolean"}, "select": {"type": "string"}}})";

CommandRow row(std::string name, std::string summary, bool writes, bool persistent, std::vector<int> codes, Handler h, CatalogInfo c,
               bool songOptional = false) {
    CommandRow r;
    r.name = std::move(name);
    r.summary = std::move(summary);
    if (writes) r.writes = [](const Json&) { return true; };
    r.needsPersistentStore = persistent;
    r.exitCodes = std::move(codes);
    r.handler = std::move(h);
    r.catalog = std::move(c);
    r.songOptional = songOptional;
    return r;
}

}  // namespace

void addProviderCommands(Registry& r) {
    const std::vector<int> readCodes = {0, 1, 2, 3, 4, 5, 7};
    r.add(row("provider list", "provider classes: offline (default), mock and replay (in-process); local and cloud are not available in the CLI",
              false, false, readCodes, cmdProviderList,
              info(R"({"type": "object", "additionalProperties": false, "properties": {}})",
                   std::string(R"({"type": "object", "required": ["providers", "default"], "properties": {"default": {"type": "string"},
                       "providers": {"type": "array", "items": )") + kClassItem + "}}}",
                   "read", {{{"studio", "provider", "list", "--json"}, 0, "list the provider classes and their labels"}}),
              true));
    r.add(row("provider show", "one provider class with its labels, consent scope and rules (studio provider show <class>)", false, false,
              readCodes, cmdProviderShow,
              info(R"({"type": "object", "additionalProperties": false, "required": ["args"], "properties": {
                       "args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 16},
                                "description": "the provider class: offline, mock, replay, local or cloud"}}})",
                   R"({"type": "object", "required": ["class", "available", "is_mock", "live", "rules"], "properties": {
                       "class": {"type": "string"}, "available": {"type": "boolean"}, "is_mock": {"type": "boolean"},
                       "live": {"type": "boolean"}, "rules": {"type": "array", "items": {"type": "string"}}}})",
                   "read",
                   {{{"studio", "provider", "show", "mock", "--json"}, 0, "describe the mock provider class"},
                    {{"studio", "provider", "show", "nosuch", "--json"}, 2, "an unknown class is refused with studio.usage.provider_class"}}),
              true));
    r.add(row("provider select", "check and describe a --provider selection (offline, mock:<script>, replay:<audit>); never stored", false, false,
              readCodes, cmdProviderSelect,
              info(R"({"type": "object", "additionalProperties": false, "required": ["provider"], "properties": {
                       "provider": {"type": "string", "minLength": 1, "maxLength": 4100, "description": "offline, mock:<mock script file> or replay:<session audit file>"}}})",
                   R"({"type": "object", "required": ["outcome", "stored", "provider_class", "provider", "is_mock", "live", "cost_usd", "calls_available"],
                       "properties": {"outcome": {"type": "string", "enum": ["selected"]}, "stored": {"type": "boolean", "enum": [false]},
                       "provider_class": {"type": "string", "enum": ["offline", "mock", "replay"]}, "provider": {"type": "string"},
                       "is_mock": {"type": "boolean"}, "live": {"type": "boolean", "enum": [false]}, "cost_usd": {"type": "number"},
                       "calls_available": {"type": "integer", "minimum": 0}}})",
                   "read",
                   {{{"studio", "provider", "select", "--provider", "offline", "--input", "{song}", "--json"}, 0, "the offline default"},
                    {{"studio", "provider", "select", "--provider", "mock:{outdir}/missing.mock.json", "--input", "{song}", "--json"}, 3,
                     "a mock script that does not exist is refused with studio.io.provider_file"},
                    {{"studio", "provider", "select", "--provider", "local:qwen", "--input", "{song}", "--json"}, 7,
                     "local and cloud providers are refused with studio.provider.unavailable_in_cli"}},
                   {"selected"})));
    {
        CatalogInfo c = info(R"({"type": "object", "additionalProperties": false, "required": ["prompt"], "properties": {
                       "prompt": {"type": "string", "minLength": 1, "maxLength": 16384, "description": "the user turn of the request"},
                       "provider": {"type": "string", "minLength": 1, "maxLength": 4100, "description": "offline (default), mock:<mock script file> or replay:<session audit file>"},
                       "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "budget session label, default studio"},
                       "model": {"type": "string", "minLength": 1, "maxLength": 128, "description": "model label of the request, default studio-cli"},
                       "max_tokens": {"type": "integer", "minimum": 1, "maximum": 4096, "description": "maximum output tokens, default 256"},
                       "retained_tokens": {"type": "integer", "minimum": 0, "maximum": 1000000000000, "description": "tokens of the conversation that the provider keeps; they count as input, default 0"},
                       "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "run manifest file outside the project"},
                       "overwrite": {"type": "boolean", "description": "replace an existing manifest file"}}})",
                             std::string(R"({"type": "object", "required": ["format", "version", "provider_class", "provider", "is_mock", "live",
                                 "cost_usd", "provider_calls", "resent", "switched", "fallback", "delivery", "outcome", "sent", "request_hash"],
                                 "properties": {)") + kManifestProps + "}}",
                             "provider",
                             {{{"studio", "provider", "send", "--project", "{project}", "--prompt", "hello", "--json"}, 0,
                               "offline default: nothing is contacted, outcome offline"},
                              {{"studio", "provider", "send", "--project", "{project}", "--prompt", "hello", "--provider", "local:qwen", "--json"}, 7,
                               "a local or cloud provider is refused with studio.provider.unavailable_in_cli"}},
                             {"sent", "offline", "would_send"});
        c.needsConsent = true;
        c.needsBudget = true;
        CommandRow send = row("provider send",
                              "send one request through the consent gate and a budget reservation to the selected provider (at most one call; "
                              "--out FILE writes the run manifest)",
                              false, true, {0, 1, 2, 3, 4, 5, 7, 8, 9, 10}, cmdProviderSend, std::move(c));
        send.writes = [](const Json& p) { return p["provider"].isString() && p["provider"].asString() != "offline"; };
        r.add(std::move(send));
    }
    r.add(row("consent show", "the consent records of the song for the provider scopes mock and replay, the provider grants of the per-user consent store and, apart from them, the rights answer about imported material", false, false, readCodes, cmdConsentShow,
              info(R"({"type": "object", "additionalProperties": false, "properties": {}})",
                   R"({"type": "object", "required": ["consents", "provider_grants", "rights"], "properties": {"rights": {"type": "object",
                       "required": ["imported", "note"], "description": "also origin and answer, each a text or null", "properties": {"imported": {"type": "boolean"},
                       "note": {"type": "string"}}}, "place_file": {"type": "string", "enum": ["unknown"]},
                       "place_file_text": {"type": "string"}, "consents": {"type": "array", "items": {"type": "object",
                       "required": ["scope", "recorded"], "properties": {"scope": {"type": "string"}, "recorded": {"type": "boolean"},
                       "note": {"type": "string", "enum": ["moved", "copy"]}, "note_text": {"type": "string"}}}},
                       "provider_grants": {"type": "array", "items": {"type": "object", "required": ["provider", "destination", "model", "actor", "recorded_at"],
                       "properties": {"provider": {"type": "string"}, "destination": {"type": "string"}, "model": {"type": "string"},
                       "actor": {"type": "string"}, "recorded_at": {"type": "string"}}}}}})",
                   "read", {{{"studio", "consent", "show", "--input", "{song}", "--json"}, 0, "list the consent records (none in a new song)"}})));
    r.add(row("consent record", "record consent for one provider scope; only with --i-agree (non-interactive, stored in the per-user consent store for this song)", true, true,
              readCodes, cmdConsentRecord,
              info(R"({"type": "object", "additionalProperties": false, "required": ["scope", "i_agree"], "properties": {
                       "scope": {"type": "string", "minLength": 1, "maxLength": 16, "description": "mock or replay"},
                       "i_agree": {"type": "boolean", "enum": [true], "description": "--i-agree: the explicit agreement; without it nothing is recorded"}}})",
                   R"({"type": "object", "required": ["outcome", "scope", "flag", "actor", "recorded_at"], "properties": {
                       "outcome": {"type": "string", "enum": ["recorded"]}, "scope": {"type": "string"}, "flag": {"type": "string"},
                       "actor": {"type": "string"}, "recorded_at": {"type": "string"}}})",
                   "write",
                   {{{"studio", "consent", "record", "--project", "{project}", "--scope", "mock", "--i-agree", "--json"}, 0,
                     "record consent for the mock provider"},
                    {{"studio", "consent", "record", "--project", "{project}", "--scope", "mock", "--json"}, 2,
                     "without --i-agree nothing is recorded (studio.usage.params)"}},
                   {"recorded"})));
    r.add(row("consent rights", "record (--answer yes|no) or remove (--clear) your answer to whether you may use and send this song's imported material; it never allows a send", true, true,
              readCodes, cmdConsentRights,
              info(R"({"type": "object", "additionalProperties": false, "properties": {
                       "answer": {"type": "string", "enum": ["yes", "no"], "description": "your answer"},
                       "clear": {"type": "boolean", "description": "remove the recorded answer"}}})",
                   R"({"type": "object", "required": ["outcome", "origin", "actor"], "description": "also answer, statement and recorded_at, each a text or null", "properties": {
                       "outcome": {"type": "string", "enum": ["recorded", "cleared", "would_record", "would_clear"]}, "origin": {"type": "string"},
                       "actor": {"type": "string"}}})",
                   "write",
                   {{{"studio", "consent", "rights", "--project", "{project}", "--answer", "no", "--json"}, 7,
                     "a song of your own has no rights question (studio.rights.not_imported)"},
                    {{"studio", "consent", "rights", "--project", "{project}", "--json"}, 2, "without --answer or --clear nothing is recorded"}},
                   {"recorded", "cleared"})));
    CommandRow withdraw = row("consent withdraw", "take back every consent of this consent place, the same as Revoke all in the window: AI providers, mock and replay, "
              "the songs' consents for the AI verbs and for Claude Code, and every approved song batch; asks nothing, needs no song and contacts nobody", false, false,
              {0, 1, 2, 8}, cmdConsentWithdraw,
              info(R"({"type": "object", "additionalProperties": false, "properties": {}})",
                   R"({"type": "object", "required": ["withdrawn", "kinds", "not_stored", "text"], "properties": {
                       "withdrawn": {"type": "boolean", "description": "true only when the withdrawal is safely stored"},
                       "kinds": {"type": "array", "items": {"type": "object", "required": ["kind"], "properties": {
                         "kind": {"type": "string", "enum": ["provider", "mock_replay", "ai_verbs", "claude_code", "song_batch"]},
                         "count": {"type": "integer", "description": "missing where it can't be known"}}}},
                       "not_stored": {"type": "array", "items": {"type": "object", "required": ["what", "reason"], "properties": {
                         "what": {"type": "string"}, "reason": {"type": "string"}}}},
                       "text": {"type": "string"}}})",
                   "write", {{{"studio", "consent", "withdraw", "--dry-run", "--json"}, 0, "show what would be withdrawn; without --dry-run it is withdrawn"}}), true);
    withdraw.printsText = true;
    withdraw.details = "A window that was started with a settings file of its own has its own consent place; use Revoke all in that window. The approvals of song "
                       "batches can't be counted from here. A request that is already on its way in another program is not stopped.";
    r.add(std::move(withdraw));
    r.add(row("budget show", "budget sessions of the song with limits, usage and attempts by state", false, false, {0, 1, 2, 3, 4, 5, 7, 9},
              cmdBudgetShow,
              info(R"({"type": "object", "additionalProperties": false, "properties": {
                       "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "one budget session label"}}})",
                   R"({"type": "object", "required": ["sessions"], "properties": {"sessions": {"type": "array", "items": {"type": "object",
                       "required": ["label", "limits", "usage", "attempts", "open_attempts"], "properties": {"label": {"type": "string"},
                       "limits": {"type": "object"}, "usage": {"type": "object", "properties": {
                         "billed": {"type": "object", "description": "MG-1314: attempts, cost_usd (reported tokens times your prices, not the provider's bill), unknown_cost_attempts"},
                         "booked": {"type": "object", "description": "MG-1314: attempts held at their worst-case reservation: attempts, worst_case_usd, unknown_cost_attempts"}}},
                       "attempts": {"type": "object"},
                       "open_attempts": {"type": "integer", "minimum": 0},
                       "refused_proposals": {"type": "array", "items": {"type": "object", "required": ["proposal", "role", "refusal", "refusals",
                         "requests", "input_tokens", "output_tokens", "cost_usd", "unknown_cost_attempts"], "properties": {
                         "proposal": {"type": "string"}, "role": {"type": "string"}, "refusal": {"type": "string"}, "refusals": {"type": "integer"},
                         "requests": {"type": "integer"}, "input_tokens": {"type": "integer"}, "output_tokens": {"type": "integer"},
                         "cost_usd": {"type": "number"}, "unknown_cost_attempts": {"type": "integer"}}}},
                       "refused_proposals_total": {"type": "object", "required": ["proposals", "requests", "input_tokens", "output_tokens",
                         "cost_usd", "unknown_cost_attempts"], "properties": {"proposals": {"type": "integer"}, "requests": {"type": "integer"},
                         "input_tokens": {"type": "integer"}, "output_tokens": {"type": "integer"}, "cost_usd": {"type": "number"},
                         "unknown_cost_attempts": {"type": "integer"}}},
                       "diagnostics": {"type": "array", "description": "MG-1338: role budgets that differ only in upper and lower case or in spaces around the name",
                         "items": {"type": "object", "required": ["code", "session", "key", "roles", "message"], "properties": {"code": {"type": "string"},
                         "session": {"type": "string"}, "key": {"type": "string"}, "roles": {"type": "array", "items": {"type": "string"}},
                         "message": {"type": "string"}}}}}}}}})",
                   "read", {{{"studio", "budget", "show", "--input", "{song}", "--json"}, 0, "list the budget sessions (none in a new song)"}})));
    r.add(row("budget overruns", "how often and by how much reported usage passed the preflight estimate of a budget session (input and output apart; reads only)",
              false, false, {0, 1, 2, 3, 4, 5, 7, 9}, cmdBudgetOverruns,
              info(R"({"type": "object", "additionalProperties": false, "required": ["session"], "properties": {
                       "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "the budget session label"}}})",
                   R"({"type": "object", "required": ["schema", "session", "input", "output", "not_comparable"], "properties": {
                       "schema": {"type": "string", "enum": ["mg.budget.overruns/1"]}, "session": {"type": "string"},
                       "input": {"type": "object", "required": ["comparable", "overruns", "frequency", "sizes"], "properties": {
                         "comparable": {"type": "integer"}, "overruns": {"type": "integer"}, "frequency": {"type": "object"},
                         "sizes": {"type": "array", "items": {"type": "integer"}}}, "description": "also largest, median, p95 (nearest rank) and mean: null when there are no overruns"},
                       "output": {"type": "object", "required": ["comparable", "overruns", "frequency", "sizes"], "properties": {
                         "comparable": {"type": "integer"}, "overruns": {"type": "integer"}, "frequency": {"type": "object"},
                         "sizes": {"type": "array", "items": {"type": "integer"}}}, "description": "also largest, median, p95 (nearest rank) and mean: null when there are no overruns"},
                       "not_comparable": {"type": "integer", "minimum": 0}}})",
                   "read", {{{"studio", "budget", "overruns", "--input", "{song}", "--json"}, 2, "--session is required (studio.usage.session)"}})));
    r.add(row("budget check", "would a request be admitted by a budget session? (verdict in result.outcome; reserves nothing)", false, false,
              readCodes, cmdBudgetCheck,
              info(R"({"type": "object", "additionalProperties": false, "required": ["prompt"], "properties": {
                       "prompt": {"type": "string", "minLength": 1, "maxLength": 16384, "description": "the user turn of the request"},
                       "provider": {"type": "string", "minLength": 1, "maxLength": 4100, "description": "mock:<file> or replay:<file>; default mock"},
                       "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "budget session label, default studio"},
                       "model": {"type": "string", "minLength": 1, "maxLength": 128},
                       "max_tokens": {"type": "integer", "minimum": 1, "maximum": 4096},
                       "calls": {"type": "integer", "minimum": 1, "maximum": 10000, "description": "planned calls of this shape, default 1; read-only eligibility"},
                       "retained_tokens": {"type": "integer", "minimum": 0, "maximum": 1000000000000, "description": "tokens of the conversation that the provider keeps; they count as input, default 0"}}})",
                   R"({"type": "object", "required": ["outcome", "session", "reservation"], "properties": {
                       "outcome": {"type": "string", "enum": ["admitted", "refused", "no_session"]}, "session": {"type": "string"},
                       "reservation": {"type": "object"},
                       "eligibility": {"type": "object", "required": ["eligible", "calls", "calls_that_fit"], "description": "also binding_limit, a text, or null when nothing binds", "properties": {
                         "eligible": {"type": "boolean"}, "calls": {"type": "integer"}, "calls_that_fit": {"type": "integer"}}}}})",
                   "read",
                   {{{"studio", "budget", "check", "--input", "{song}", "--prompt", "hello", "--json"}, 0,
                     "a song without a budget session reports no_session"}},
                   {"admitted", "refused", "no_session"})));
    r.add(row("budget set", "open a named budget session with explicit limits (0 = unlimited); an existing session keeps its limits", true, true,
              readCodes, cmdBudgetSet,
              info(R"({"type": "object", "additionalProperties": false, "required": ["session"], "properties": {
                       "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "budget session label"},
                       "max_requests": {"type": "integer", "minimum": 0, "maximum": 1000000000},
                       "max_input_tokens": {"type": "integer", "minimum": 0, "maximum": 1000000000000},
                       "max_output_tokens": {"type": "integer", "minimum": 0, "maximum": 1000000000000},
                       "max_cost_usd": {"type": "number", "minimum": 0, "maximum": 1000000},
                       "max_call_cost_micros": {"type": "integer", "minimum": 0, "maximum": 1000000000000000, "description": "per-call worst-case cost ceiling in micro-units, 0 = none"},
                       "breaker_threshold": {"type": "integer", "minimum": 0, "maximum": 1000, "description": "stop after this many consecutive failed or uncertain calls, 0 = none"}}})",
                   R"({"type": "object", "required": ["outcome", "session", "limits"], "properties": {
                       "outcome": {"type": "string", "enum": ["opened", "guards_set"]}, "session": {"type": "string"}, "limits": {"type": "object"},
                       "guards": {"type": "object", "required": ["max_call_cost_micros", "breaker_threshold"], "properties": {
                         "max_call_cost_micros": {"type": "integer"}, "breaker_threshold": {"type": "integer"}}}}})",
                   "write",
                   {{{"studio", "budget", "set", "--project", "{project}", "--session", "studio", "--max-requests", "10", "--json"}, 0,
                     "open the default budget session with at most 10 requests"}},
                   {"opened", "guards_set"})));
    r.add(row("budget uncertainty", "a budget session's attempts grouped as uncertain, retained, completed without a result, failed, cancelled and open, with each group's charge (reads only; sends nothing)",
              false, false, {0, 1, 2, 3, 4, 5, 7, 9}, cmdBudgetUncertainty,
              info(R"({"type": "object", "additionalProperties": false, "properties": {
                       "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "budget session label, default studio"}}})",
                   R"({"type": "object", "required": ["session", "groups"], "properties": {"session": {"type": "string"},
                       "groups": {"type": "object", "description": "one object per group name: count, attempts [{id, role, model, is_mock}] and charge {requests, input_tokens, output_tokens, cost_usd (number, or null)}"}}})",
                   "read",
                   {{{"studio", "budget", "uncertainty", "--input", "{song}", "--json"}, 9,
                     "a song without a budget session is refused with studio.budget.no_session"}})));
    r.add(row("budget verify", "check a budget session's uncertain calls against stored proof: a stored receipt completes a call, a request never dispatched releases it, the rest is held (sends nothing)",
              true, true, {0, 1, 2, 3, 4, 5, 7, 9}, cmdBudgetVerify,
              info(R"({"type": "object", "additionalProperties": false, "required": ["session"], "properties": {
                       "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "budget session label"}}})",
                   R"({"type": "object", "required": ["session", "reconciled", "held", "sent"], "properties": {"session": {"type": "string"},
                       "reconciled": {"type": "array", "items": {"type": "object", "required": ["attempt", "to", "proof"], "properties": {
                         "attempt": {"type": "string"}, "to": {"type": "string", "enum": ["completed", "failed_unsent"]},
                         "proof": {"type": "string", "enum": ["receipt", "never_dispatched"]}}}},
                       "held": {"type": "array", "items": {"type": "object", "required": ["attempt", "reason", "mock"], "properties": {
                         "attempt": {"type": "string"}, "reason": {"type": "string"}, "mock": {"type": "boolean"}}}},
                       "sent": {"type": "integer", "enum": [0]}}})",
                   "write",
                   {{{"studio", "budget", "verify", "--project", "{project}", "--session", "nosuch", "--json"}, 9,
                     "a session that does not exist is refused with studio.budget.no_session"}})));
    r.add(row("budget breaker-reset", "the person closes a budget session's call breaker (recorded as budget.breaker_reset; sends nothing)", true, true,
              {0, 1, 2, 3, 4, 5, 7, 9}, cmdBudgetBreakerReset,
              info(R"({"type": "object", "additionalProperties": false, "required": ["session"], "properties": {
                       "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "budget session label"}}})",
                   R"({"type": "object", "required": ["outcome", "session"], "properties": {
                       "outcome": {"type": "string", "enum": ["reset"]}, "session": {"type": "string"}}})",
                   "write",
                   {{{"studio", "budget", "breaker-reset", "--project", "{project}", "--session", "nosuch", "--json"}, 9,
                     "a session that does not exist is refused with studio.budget.no_session"}},
                   {"reset"})));
    r.add(row("handoff show", "the handoffs the person approved in a session with the moved tasks and scope hash, and the stored results of each moved task with their provenance; reads only, sends nothing", false, true,
              {0, 1, 2, 3, 4, 5, 7}, cmdHandoffShow,
              info(R"({"type": "object", "additionalProperties": false, "required": ["session"], "properties": {
                       "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "session id: ses_ and a UUID"}}})",
                   R"({"type": "object", "required": ["session", "approvals", "results"], "properties": {"session": {"type": "string"},
                       "results": {"type": "array", "items": {"type": "object", "required": ["approval", "task", "key", "record_hash", "provenance"],
                         "properties": {"approval": {"type": "string"}, "task": {"type": "string"}, "key": {"type": "string"},
                         "record_hash": {"type": "string"}, "provenance": {"type": "object"}}}},
                       "approvals": {"type": "array", "items": {"type": "object", "required": ["schema", "approval", "actor", "at", "scope", "scope_sha256"],
                         "properties": {"schema": {"type": "string", "enum": ["mg.handoff.approval/1"]}, "approval": {"type": "string"},
                         "actor": {"type": "string", "enum": ["user"]}, "at": {"type": "integer"}, "scope": {"type": "object"},
                         "scope_sha256": {"type": "string"}}}}}})",
                   "read",
                   {{{"studio", "handoff", "show", "--project", "{project}", "--session", "nosuch", "--json"}, 2,
                     "a value that is not a session id is refused with studio.usage.session"}})));
}

}  // namespace mg::studio
