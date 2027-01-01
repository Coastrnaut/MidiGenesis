// Role commands (MG-688, R6-065): studio role list|show|run. Contract:
// specs/688-mg-688-role-task-and-proposal-commands/contracts/studio-roles.md.
// `role list|show` read the 20 existing role profiles and their curated tool sets (MG-361/MG-611; unchanged). `role run`
// binds the role's workspace tool set (read, analyze and the propose tool song.propose, which stores a candidate on a new
// draft branch and never touches main) to the opened song and runs ONE MG-174 tool loop on the in-process mock or replay
// provider named with --provider (MG-685). Offline is the default: without a mock or replay provider the run is refused
// (studio.role.provider_required, 7), never silently. A provider failure exits 10 and is never resent or switched; a
// model call the loop refuses (a tool outside the subset, an invalid input, the turn limit) exits 7
// (studio.role.tool_refused). Every staged candidate becomes a proposal record (studio_proposal_records.h); only
// `proposals accept` commits one. --events writes each tool-loop event as one JSON line on standard error. MG-4150:
// --branch NAME binds the tools to that branch (MG-1955), every answer names `read` {branch, revision}, tool events carry
// the `read_from` of their result, an unknown branch is refused before any provider call (studio.usage.role_branch, 2)
// and a proposing role on a draft says first that it can stage nothing (draft_note). Lives in
// src/mcp/studio because it includes tool-service headers (rule cli-core-only).
#include <algorithm>
#include <map>
#include <ostream>
#include <string>
#include <vector>

#include "studio_audit_file.h"
#include "studio_core.h"
#include "studio_proposal_records.h"
#include "studio_provider.h"

#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/ceiling_verdict.h"
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/workspace/provider_budget.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

constexpr int kDefaultMaxTurns = 4;
constexpr int kMinMaxTurns = 2;
constexpr int kMaxMaxTurns = 8;

std::string argWord(const Json& params, std::size_t i) {
    const Json& a = params["args"];
    if (!a.isArray() || a.size() <= i || !a.asArray()[i].isString()) return {};
    return a.asArray()[i].asString();
}

Result<const orch::RoleProfile*> roleOf(const Json& params) {
    const std::string id = argWord(params, 0);
    const auto* p = orch::findRoleProfile(id);
    if (!p) return Result<const orch::RoleProfile*>::fail("studio.usage.role", "unknown role '" + id + "'; list the 20 roles with: studio role list");
    return p;
}

Json toolsJson(const std::string& role) {
    Json tools = Json::array();
    for (const auto& e : orch::roleToolEntries(role, orch::ToolBinding::Workspace)) {
        Json t = Json::object();
        t["name"] = e.tool;
        t["class"] = std::string(orch::toolClassName(e.cls));
        tools.push(t);
    }
    return tools;
}

// ---------------- list / show ----------------
R cmdRoleList(Invocation&) {
    Json roles = Json::array();
    for (const auto& p : orch::builtinRoleProfiles()) {
        Json r = Json::object();
        r["id"] = p.id;
        r["name"] = p.title;
        r["tools"] = Json(static_cast<std::uint64_t>(orch::roleToolEntries(p.id, orch::ToolBinding::Workspace).size()));
        roles.push(r);
    }
    Json out = Json::object();
    out["count"] = Json(static_cast<std::uint64_t>(roles.size()));
    out["roles"] = roles;
    return out;
}

R cmdRoleShow(Invocation& inv) {
    auto p = roleOf(inv.params);
    if (!p.ok()) return p.error();
    const auto* profile = p.value();
    Json out = Json::object();
    out["id"] = profile->id;
    out["name"] = profile->title;
    const auto kind = orch::roleToolKind(profile->id);
    out["kind"] = kind ? std::string(orch::roleToolKindName(*kind)) : std::string();
    out["proposes_changes"] = profile->proposesChanges;
    out["tools"] = toolsJson(profile->id);
    return out;
}

// ---------------- run ----------------
// The provider code of a loop failure, as MG-685 maps a single provider call.
std::string providerCode(const ai::ProviderFailure& f) {
    if (f.code == "mock.uncertain_delivery") return "studio.provider.uncertain_delivery";
    if (f.code.rfind("replay.", 0) == 0) return "studio.provider.replay_" + f.code.substr(7);
    return "studio.provider." + ai::failureKindName(f.kind);
}

std::string systemText(const orch::RoleProfile& p) {
    std::string s = "You are the " + p.title + " of a MidiGenesis song (role " + p.id + ").";
    if (!p.responsibilities.empty()) {
        s += " Responsibilities:";
        for (const auto& r : p.responsibilities) s += " " + r + ";";
    }
    s += " Use only the offered tools. Every change you make is a staged proposal for the person's approval; you never change the song "
         "directly. End with a short summary.";
    return s;
}

// MG-1260: a charged role run. Mock and replay answers are priced at the request's model (0 USD) and every ledger
// attempt of the run is collected for the proposals it stages.
class RequestModelLabel final : public ai::ModelProvider {
public:
    explicit RequestModelLabel(ai::ModelProvider& inner) : inner_(inner) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredResponse r = inner_.send(req);
        r.model = req.model;
        return r;
    }

private:
    ai::ModelProvider& inner_;
};

class AttemptCollector final : public ai::ModelProvider {
public:
    explicit AttemptCollector(ws::PersistentBudgetProvider& inner) : inner_(inner) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredResponse r = inner_.send(req);
        if (const auto& a = inner_.lastAttempt(); a && (attempts.empty() || attempts.back() != a->str())) attempts.push_back(a->str());
        return r;
    }
    std::vector<std::string> attempts;

private:
    ws::PersistentBudgetProvider& inner_;
};

// MG-1319: counts what reaches the provider, so a dry run reports a count and not a promise.
class SendCounter final : public ai::ModelProvider {
public:
    explicit SendCounter(ai::ModelProvider& inner) : inner_(inner) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ++sends;
        return inner_.send(req);
    }
    std::int64_t sends = 0;

private:
    ai::ModelProvider& inner_;
};

// MG-4822: MG-1363's check of the call limit. `atProvider` was counted below every other layer. A last request that was refused on
// this computer never left, so it is taken off the run's own count (the loop's own refusals, "tool.", end it without a request).
Json callLimitBlock(ai::ToolLoopResult loop, const ai::ToolLoopOptions& opts, std::int64_t atProvider, int reserved) {
    if (!loop.ok && loop.providerCalls > 0 && loop.failure.code.rfind("tool.", 0) != 0 && ai::failedBeforeSending(loop.failure)) --loop.providerCalls;
    const ai::CeilingVerdict v = ai::verifyCeiling(loop, opts, static_cast<int>(atProvider), reserved);
    Json out = Json::object();
    out["ok"] = v.pass;
    out["limit"] = Json(static_cast<std::int64_t>(opts.maxIterations));
    out["at_provider"] = Json(static_cast<std::int64_t>(v.transportCalls));
    out["counted"] = Json(static_cast<std::int64_t>(v.loopCalls));
    out["reserved"] = Json(static_cast<std::int64_t>(v.reservedRequests));
    Json reasons = Json::array();
    for (const auto& r : v.reasons) reasons.push(Json(r));
    out["reasons"] = reasons;
    return out;
}

std::string callLimitWarning(const Json& check) {
    std::string codes;
    for (const auto& r : check["reasons"].asArray()) codes += (codes.empty() ? "" : ", ") + r.asString();
    const auto n = [&check](const char* key) { return std::to_string(check[key].asInt()); };
    return "the call-limit check failed (" + codes + "): " + n("at_provider") + " requests reached the provider, the run counted " + n("counted") + ", " +
           n("reserved") + " were reserved, the limit is " + n("limit") + " plus one final request";
}

double usdOf(std::int64_t micros) { return static_cast<double>(micros) / 1e6; }

// MG-1319: the prices of a role run: the person's (they must price the model the run requests) or 0 USD for mock and replay.
Result<ai::PriceTable> rolePrices(const Json& given) {
    if (given.isNull()) {
        ai::PriceTable zero;
        (void)zero.set(ai::ModelPrice{kDefaultRequestModel, 0.0, 0.0, 0.0, 0.0, "USD"});
        return zero;
    }
    auto prices = readPrices(given);
    if (!prices.ok()) return prices;
    const auto p = prices->find(kDefaultRequestModel);
    if (!p || !p->inputPerMTok || !p->outputPerMTok)
        return Result<ai::PriceTable>::fail("studio.usage.prices", std::string("--prices needs input_per_mtok and output_per_mtok for the model '") +
                                                                       kDefaultRequestModel + "' this command requests; nothing was sent or staged");
    return prices;
}

// MG-1348: the fixed sentence kept with every worst case (contracts/worst-case.md).
constexpr const char* kRoleRunUpperBound =
    "Upper bound: output tokens and the output part of the cost (calls x maximum output). Estimate only: input tokens and the "
    "input part of the cost; later turns add tool results.";

// MG-1348: the worst case of the whole role run from its own limits: max turns + 1 calls (the final turn without tools),
// each with the first call's reservation. With a session's limits and use, `covered` says whether what remains holds it, in
// MG-1319's dimension names (advice only; the per-call admission is unchanged). Reads only.
Json worstCaseBlock(const ws::ReservationRequest& r, int maxTurns, const ws::BudgetLimitValues* l, const ws::BudgetUsage* used) {
    const std::int64_t calls = static_cast<std::int64_t>(maxTurns) + 1;
    Json w = Json::object();
    w["calls"] = Json(calls);
    w["input_tokens"] = Json(calls * r.inputTokens);
    w["output_tokens"] = Json(calls * r.outputTokens);
    w["cost_usd"] = r.costMicros ? Json(usdOf(calls * *r.costMicros)) : Json();
    w["upper_bound"] = kRoleRunUpperBound;
    w["covered"] = Json();
    w["dimension"] = Json();
    if (!l || !used) return w;
    const auto short_ = [](std::int64_t limit, std::int64_t spent, std::int64_t need) { return limit > 0 && limit - spent < need; };
    const char* dimension = nullptr;
    if (short_(l->maxRequests, used->requests, calls)) dimension = "requests";
    else if (short_(l->maxInputTokens, used->inputTokens, calls * r.inputTokens)) dimension = "input_tokens";
    else if (short_(l->maxOutputTokens, used->outputTokens, calls * r.outputTokens)) dimension = "output_tokens";
    else if (l->maxCostMicros > 0 && (!r.costMicros || used->unknownCostAttempts > 0 ||
                                      short_(l->maxCostMicros, used->knownCostMicros, calls * *r.costMicros)))
        dimension = "cost";
    w["covered"] = dimension == nullptr;
    if (dimension) w["dimension"] = dimension;
    return w;
}

// MG-1319: the price of one provider call and, with a session, the ledger's own verdict on it. Reads only.
R priceBlock(Invocation& inv, const ws::ReservationRequest& r, int maxTurns) {
    Json p = Json::object();
    p["input_tokens"] = Json(r.inputTokens);
    p["output_tokens"] = Json(r.outputTokens);
    p["cost_usd"] = r.costMicros ? Json(usdOf(*r.costMicros)) : Json();
    p["estimate_label"] = ai::kPreflightEstimateLabel;
    p["session"] = p["limits"] = p["used"] = p["dimension"] = p["budget"] = p["reason"] = Json();
    p["admission"] = "no_session";
    p["worst_case"] = worstCaseBlock(r, maxTurns, nullptr, nullptr);  // MG-1348
    if (r.sessionLabel.empty()) return p;
    ws::ProviderBudgetLedger ledger(inv.service.store());
    auto budget = ledger.sessionBudget(r.sessionLabel);
    if (!budget.ok()) return budget.error();
    if (!budget.value()) return R::fail("studio.budget.no_session", "no budget session '" + r.sessionLabel + "'");
    auto used = ledger.usage(r.sessionLabel);
    if (!used.ok()) return used.error();
    auto verdict = ledger.check(r);
    if (!verdict.ok()) return verdict.error();
    p["session"] = r.sessionLabel;
    const auto& l = budget.value()->limits;
    Json limits = Json::object();
    limits["max_requests"] = Json(l.maxRequests);
    limits["max_input_tokens"] = Json(l.maxInputTokens);
    limits["max_output_tokens"] = Json(l.maxOutputTokens);
    limits["max_cost_usd"] = Json(usdOf(l.maxCostMicros));
    p["limits"] = limits;
    Json u = Json::object();
    u["requests"] = Json(used->requests);
    u["input_tokens"] = Json(used->inputTokens);
    u["output_tokens"] = Json(used->outputTokens);
    u["cost_usd"] = Json(usdOf(used->knownCostMicros));
    p["used"] = u;
    p["admission"] = verdict->admitted ? "would_admit" : "would_refuse";
    p["worst_case"] = worstCaseBlock(r, maxTurns, &l, &used.value());  // MG-1348
    if (!verdict->admitted) {
        p["dimension"] = verdict->dimension;
        p["budget"] = verdict->budget;
        p["reason"] = verdict->message;
    }
    return p;
}

R cmdRoleRun(Invocation& inv) {
    auto p = roleOf(inv.params);
    if (!p.ok()) return p.error();
    const orch::RoleProfile& profile = *p.value();
    const std::string task = inv.params["task"].isString() ? inv.params["task"].asString() : std::string();
    if (task.empty()) return R::fail("studio.usage.task", "give the role's task with --task TEXT");
    if (task.size() > kMaxTaskBytes) return R::fail("studio.usage.task", "--task is longer than 2000 bytes");
    const std::string spec = inv.params["provider"].isString() ? inv.params["provider"].asString() : std::string();
    if (spec.empty() || spec == "offline")
        return R::fail("studio.role.provider_required",
                       "a role run needs a provider and offline is the default: name the in-process mock or a recorded replay with --provider "
                       "mock:<script> or --provider replay:<audit>; nothing was sent or staged");
    auto resolved = resolveProvider(spec);
    if (!resolved.ok()) return resolved.error();
    ResolvedProvider& provider = resolved.value();
    if (!provider.provider) return R::fail("studio.role.provider_required", "the offline provider cannot run a role task; nothing was sent or staged");
    if (auto no = refusedAsPrivate(inv, task)) return *no;  // MG-4338
    // MG-1260: --session charges every provider call of the run to that budget session (it must exist).
    const std::string session = inv.params["session"].isString() ? inv.params["session"].asString() : std::string();
    if (!session.empty()) {
        ws::ProviderBudgetLedger ledger(inv.service.store());
        auto b = ledger.sessionBudget(session);
        if (!b.ok()) return b.error();
        if (!b.value())
            return R::fail("studio.budget.no_session", "no budget session '" + session + "'; open one with studio budget set. Nothing was sent or staged");
    }

    auto prices = rolePrices(inv.params["prices"]);  // MG-1319
    if (!prices.ok()) return prices.error();

    int maxTurns = kDefaultMaxTurns;
    if (inv.params.contains("max_turns")) {
        if (!inv.params["max_turns"].isInt()) return R::fail("studio.usage.max_turns", "--max-turns must be an integer from 2 to 8");
        maxTurns = static_cast<int>(inv.params["max_turns"].asInt());
        if (maxTurns < kMinMaxTurns || maxTurns > kMaxMaxTurns) return R::fail("studio.usage.max_turns", "--max-turns must be an integer from 2 to 8");
    }
    // MG-1365 FR-004: an output budget for the whole role run (0 = off, as before) and the smallest budget a tool call needs.
    long long outputBudget = 0, minToolTokens = 128;
    if (inv.params.contains("output_budget")) {
        const Json& v = inv.params["output_budget"];
        if (!v.isInt() || v.asInt() < 0 || v.asInt() > 65536)
            return R::fail("studio.usage.output_budget", "--output-budget must be 0 or an integer from 1 to 65536; nothing was sent");
        outputBudget = v.asInt();
    }
    if (inv.params.contains("min_tool_tokens")) {
        const Json& v = inv.params["min_tool_tokens"];
        if (!v.isInt() || v.asInt() < 1 || v.asInt() > 65536)
            return R::fail("studio.usage.min_tool_tokens", "--min-tool-tokens must be an integer from 1 to 65536; nothing was sent");
        minToolTokens = v.asInt();
    }

    // MG-1227: content scope (default literal notes, as before); refused before anything is built or sent.
    orch::ContentScope scope = orch::ContentScope::LiteralNotes;
    if (inv.params.contains("content_scope")) {
        const Json& v = inv.params["content_scope"];
        const std::string name = v.isString() ? v.asString() : std::string();
        const bool cliSpelling = name == "literal-notes" || name == "statistics-only";
        auto parsed = cliSpelling ? orch::contentScopeFromName(name) : std::nullopt;
        if (!parsed)
            return R::fail("studio.usage.content_scope", "--content-scope must be literal-notes or statistics-only; nothing was sent or staged");
        scope = *parsed;
    }

    // MG-4150: --branch NAME binds the role's tools to that branch (MG-1955; default main, unchanged). An unknown branch is
    // refused here, before any provider call: no tool is built and nothing is sent or staged.
    const std::string branch = inv.branch();
    const auto registry = mcp::inAppRegistry();
    mcp::RoleToolRun run;
    auto tools = mcp::buildRoleClientTools(registry, profile.id, inv.service, run, scope, mcp::RoleToolBinding{branch});
    if (!tools.ok() && tools.error().code == "mcp.roletools.branch")
        return R::fail("studio.usage.role_branch", "the song has no branch '" + branch.substr(0, 128) +
                                                       "'; give a branch of the song with --branch (default main); nothing was sent or staged");
    if (!tools.ok()) return R::fail("studio.validation.role_tools", "the role's tool set does not validate: " + tools.error().message);
    if (tools.value().empty())
        return R::fail("studio.usage.role", "role '" + profile.id + "' never consults a provider and offers no tools; nothing was sent");
    auto before = inv.service.snapshot("main");
    if (!before.ok()) return before.error();

    Json out = Json::object();
    out["role"] = profile.id;
    out["task"] = task;
    out["provider_class"] = provider.providerClass;
    out["provider"] = provider.name;
    out["is_mock"] = true;
    out["live"] = false;
    out["cost_usd"] = Json(0);
    out["max_turns"] = Json(static_cast<std::int64_t>(maxTurns));
    out["tools_offered"] = Json(static_cast<std::uint64_t>(tools.value().size()));
    out["content_scope"] = std::string(orch::contentScopeName(scope));  // MG-1227
    // MG-4150: what the role's tools read: the bound branch and its head when the tools were built (main included).
    Json read = Json::object();
    read["branch"] = run.boundBranch;
    read["revision"] = run.readRevision;
    out["read"] = read;
    // MG-4150: proposals are made against main's head, so a proposing role on a draft can stage none; said before sending.
    if (profile.proposesChanges && run.boundBranch != "main") {
        const std::string note = "proposing is not possible on a draft: proposals are made against main's head, so this run on '" +
                                 run.boundBranch.substr(0, 128) + "' can stage none";
        out["draft_note"] = note;
        inv.warnings.push_back(note);
    }
    ai::StructuredRequest req;
    req.model = kDefaultRequestModel;
    req.system = systemText(profile);
    if (scope == orch::ContentScope::StatisticsOnly)  // MG-1227: no change can be stored without the full score
        req.system += " " + orch::statisticsOnlyGuidance(false, profile.proposesChanges);
    req.turns = {{"user", task, {}, {}}};
    req.maxTokens = kDefaultMaxTokens;
    req.role = profile.id;
    ws::IdGenerator fallbackIds;
    ws::DirectBudgetPort port(inv.service.store(), inv.ids ? *inv.ids : fallbackIds);
    SendCounter counted(*provider.provider);
    RequestModelLabel labelled(counted);
    ws::PersistentBudgetProvider charged(labelled, port, ws::BudgetBinding{session, profile.id, "cli-" + provider.providerClass, kDefaultRequestModel},
                                         prices.value());
    if (inv.dryRun) {
        // MG-1319: the first request of the tool loop, priced by the reservation the real run makes for it, not sent.
        auto price = priceBlock(inv, charged.reservationFor(ai::toolLoopRequest(req, tools.value())), maxTurns);
        if (!price.ok()) return price.error();
        out["price"] = price.value();
        out["outcome"] = "would_run";
        out["provider_calls"] = Json(counted.sends);
        out["tool_calls"] = Json(0);
        out["proposals"] = Json::array();
        out["main_head"] = before->revision.id.str();
        return out;
    }
    // MG-1375: the input limit saved for the role holds here too; one that can't be read stops the run before a send.
    const auto saved = orch::RoleConfigService(inv.service.store()).current(profile.id);
    if (!saved.ok()) return R::fail(saved.error().code, saved.error().message + "; nothing was sent");
    ai::ToolLoopOptions opts;
    if (saved.value()) opts.maxInputMultiple = orch::roleProviderBudget(saved.value()->config).maxLoopInputMultiple;
    opts.maxIterations = maxTurns;
    opts.correlationId = "studio-role-run";
    opts.finalTurnWithoutTools = true;  // MG-1101 (lead decision): studio role tasks answer once without tools at the limit
    if (outputBudget > 0) {  // MG-1365 FR-004: every request's limit is capped to what is left; tools withheld below the minimum
        opts.outputBudgetTokens = outputBudget;
        opts.minToolCallTokens = minToolTokens;
    }
    std::vector<std::string> attempts;
    ai::ToolLoopResult loop;
    if (session.empty()) {
        if (!inv.params["prices"].isNull())  // MG-1319
            inv.warnings.push_back("--prices changed nothing: without --session no provider call of this run is reserved or charged");
        loop = ai::runToolLoop(counted, req, tools.value(), opts);  // one loop, never re-run
    } else {
        AttemptCollector collected(charged);
        loop = ai::runToolLoop(collected, req, tools.value(), opts);  // one loop, never re-run
        attempts = collected.attempts;
        out["session"] = session;
        Json ids = Json::array();
        for (const auto& a : attempts) ids.push(Json(a));
        out["provider_attempts"] = ids;
        if (!attempts.empty()) {  // MG-1319: what the first call reserved, to compare with a dry run's price
            auto all = ws::ProviderBudgetLedger(inv.service.store()).attempts(session);
            if (all.ok())
                for (const auto& a : all.value())
                    if (a.id.str() == attempts.front()) {
                        Json f = Json::object();
                        f["attempt"] = a.id.str();
                        f["input_tokens"] = Json(a.reservedInputTokens);
                        f["output_tokens"] = Json(a.reservedOutputTokens);
                        f["cost_usd"] = a.reservedCostMicros ? Json(usdOf(*a.reservedCostMicros)) : Json();
                        f["estimate_label"] = ai::kPreflightEstimateLabel;
                        out["first_reservation"] = f;
                    }
            if (!all.ok()) inv.warnings.push_back("the first reservation could not be read back (" + all.error().code + ")");
        }
        if (const auto& u = charged.unsettledAttempt()) {  // MG-1134
            out["unsettled_attempt"] = u->id.str();
            out["unsettled_code"] = u->code;
            inv.warnings.push_back("the cost of provider attempt " + u->id.str() + " could not be recorded in the workspace (" + u->code +
                                   "); it stays booked at its worst case");
        }
    }

    // MG-4150: the version a tool result names (`read_from`, draft bindings), by tool-use id, for the --events lines.
    std::map<std::string, Json> readFrom;
    for (const auto& turn : loop.transcript)
        for (const auto& tr : turn.toolResults) {
            auto parsed = Json::parse(tr.content);
            if (!tr.isError && parsed.ok() && parsed.value().isObject() && parsed.value().contains("read_from"))
                readFrom[tr.toolUseId] = parsed.value()["read_from"];
        }
    if (inv.params["events"].asBool(false) && inv.err)
        for (const auto& e : loop.log) {
            Json line = Json::object();
            line["event"] = "tool_loop";
            line["iteration"] = Json(static_cast<std::int64_t>(e.iteration));
            line["tool"] = e.tool;
            line["executed"] = e.executed;
            line["is_error"] = e.isError;
            line["note"] = e.note.substr(0, 200);
            if (auto it = readFrom.find(e.toolUseId); it != readFrom.end()) line["read_from"] = it->second;  // MG-4150
            if (e.shortenedFrom > 0) line["shortened_from_bytes"] = Json(static_cast<std::int64_t>(e.shortenedFrom));  // MG-4314
            *inv.err << line.dump() << "\n";
        }
    if (inv.params["events"].asBool(false) && inv.err && loop.limitReached) {
        // MG-1101: the tools-withheld final turn at the limit.
        static const char* kFinal[] = {"none", "answered", "invalid", "refused", "not_sent"};
        Json line = Json::object();
        line["event"] = "final_turn";
        line["iteration"] = Json(static_cast<std::int64_t>(loop.iterations));
        line["outcome"] = kFinal[static_cast<int>(loop.finalTurn)];
        line["reason"] = loop.finalTurnReason;
        *inv.err << line.dump() << "\n";
    }

    // MG-4822: shown only; the outcome, the proposals and the exit code do not depend on it, and nothing is sent.
    const int reserved = session.empty() ? opts.maxIterations + 1 : static_cast<int>(attempts.size());
    const Json callLimit = callLimitBlock(loop, opts, counted.sends, reserved);
    out["call_limit"] = callLimit;
    if (!callLimit["ok"].asBool()) {
        inv.warnings.push_back(callLimitWarning(callLimit));
        if (inv.params["events"].asBool(false) && inv.err) {
            Json line = callLimit;
            line["event"] = "call_limit";
            *inv.err << line.dump() << "\n";
        }
    }

    Json proposals = Json::array();
    for (const auto& s : run.proposals) {
        ProposalRecord r;
        r.id = s.candidateRevision;
        r.role = profile.id;
        r.task = task;
        r.baseRevision = before->revision.id.str();
        r.candidateBranch = s.candidateBranch;
        r.candidateHash = s.candidateHash;
        r.tool = s.tool;
        r.budgetSession = session;  // MG-1260
        r.providerAttempts = attempts;
        if (auto st = appendProposalEvent(inv, kProposalStagedEvent, r); !st.ok())
            inv.warnings.push_back("proposal " + r.id + " is staged on its draft branch but its record could not be written: " + st.error().code);
        auto listed = loadProposals(inv.service);
        if (listed.ok())
            for (const auto& x : listed.value())
                if (x.id == r.id) r.at = x.at;
        proposals.push(proposalJson(r));
    }
    auto after = inv.service.snapshot("main");
    if (!after.ok()) return after.error();
    out["provider_calls"] = Json(static_cast<std::int64_t>(loop.providerCalls));
    out["tool_calls"] = Json(static_cast<std::int64_t>(loop.toolCallsExecuted));
    out["iterations"] = Json(static_cast<std::int64_t>(loop.iterations));
    out["proposals"] = proposals;
    out["main_head"] = after->revision.id.str();
    out["main_unchanged"] = after->revision.id == before->revision.id;
    out["outcome"] = proposals.size() > 0 ? "staged" : "no_proposal";
    if (!loop.ok) {
        out["outcome"] = "failed";
        out["failure"] = loop.failure.code;
        inv.errorResult = out;
        if (loop.failure.code == ai::kInputGrowthCode)  // MG-1375: the person's limit, not the model's fault
            return R::fail("studio.role.tool_refused", "role " + profile.title + ": " + loop.failure.message + ". The limit is saved with the role in this song");
        if (loop.failure.code.rfind("tool.", 0) == 0)
            return R::fail("studio.role.tool_refused", "the tool loop refused the model's request (" + loop.failure.code + ": " + loop.failure.message +
                                                           "); nothing was committed and nothing is resent");
        // MG-4170 FR-008: a replay's own message names the record and the cause of a divergence.
        const std::string cause = loop.failure.code.rfind("replay.", 0) == 0 ? ": " + loop.failure.message : std::string();
        return R::fail(providerCode(loop.failure), "the provider call failed (" + loop.failure.code + cause +
                                                       "); it is not retried, resent or sent to another provider; nothing was committed");
    }
    return out;
}

Json schemaOf(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

constexpr const char* kRoleArgs =
    R"J("args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 64},
        "description": "the role id (studio role list)"})J";

std::string closed(const std::string& props, const char* required = nullptr) {
    std::string s = R"J({"type": "object", "additionalProperties": false, )J";
    if (required) s += std::string(R"J("required": [)J") + required + "], ";
    return s + R"J("properties": {)J" + props + "}}";
}

CommandRow row(std::string name, std::string summary, std::vector<int> codes, Handler h, const std::string& params, const std::string& output,
               const char* side, std::vector<std::string> outcomes, std::vector<CatalogExample> examples) {
    CommandRow r;
    r.name = std::move(name);
    r.summary = std::move(summary);
    r.exitCodes = std::move(codes);
    r.handler = std::move(h);
    r.catalog.params = schemaOf(params);
    r.catalog.output = schemaOf(output);
    r.catalog.sideEffect = side;
    r.catalog.outcomes = std::move(outcomes);
    r.catalog.baseRevision = "none";
    r.catalog.examples = std::move(examples);
    return r;
}

}  // namespace

void addRoleCommands(Registry& r) {
    auto list = row("role list", "the 20 role profiles with their curated tool counts (no new role)", {0, 1, 2}, cmdRoleList, closed(""),
                    R"J({"type": "object", "required": ["count", "roles"], "properties": {"count": {"type": "integer"}, "roles": {"type": "array",
                        "items": {"type": "object", "required": ["id", "name", "tools"], "properties": {"id": {"type": "string"}, "name": {"type": "string"},
                        "tools": {"type": "integer"}}}}}})J",
                    "read", {}, {{{"studio", "role", "list", "--json"}, 0, "the 20 role profiles"}});
    list.songOptional = true;
    r.add(std::move(list));
    auto show = row("role show", "one role: its curated propose-only tool subset (at most 20 strict tools) with each tool's class", {0, 1, 2}, cmdRoleShow,
                    closed(kRoleArgs, "\"args\""),
                    R"J({"type": "object", "required": ["id", "name", "kind", "proposes_changes", "tools"], "properties": {"id": {"type": "string"},
                        "name": {"type": "string"}, "kind": {"type": "string"}, "proposes_changes": {"type": "boolean"}, "tools": {"type": "array",
                        "items": {"type": "object", "required": ["name", "class"], "properties": {"name": {"type": "string"},
                        "class": {"type": "string", "enum": ["read", "analyze", "propose"]}}}}}})J",
                    "read", {},
                    {{{"studio", "role", "show", "bass_specialist", "--json"}, 0, "the bass specialist's tools"},
                     {{"studio", "role", "show", "nosuch", "--json"}, 2, "an unknown role is a usage error (studio.usage.role)"}});
    show.songOptional = true;
    r.add(std::move(show));
    auto run = row(
        "role run",
        "run one role task (--task TEXT) on the in-process mock or replay provider (--provider); every change is a staged proposal, main never changes",
        {0, 1, 2, 3, 4, 5, 7, 9, 10}, cmdRoleRun,
        closed(std::string(kRoleArgs) +
                   R"J(, "task": {"type": "string", "minLength": 1, "maxLength": 2000, "description": "the role's task text"},
                   "provider": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "mock:<mock script> or replay:<session audit>; required (offline is the default)"},
                   "events": {"type": "boolean", "description": "print each tool-loop event as one JSON line on standard error"},
                   "max_turns": {"type": "integer", "minimum": 2, "maximum": 8, "description": "provider calls in the tool loop (default 4)"},
                   "output_budget": {"type": "integer", "minimum": 0, "maximum": 65536, "description": "output tokens for the whole role run (0 = no budget, the default); each request asks for at most what is left"},
                   "min_tool_tokens": {"type": "integer", "minimum": 1, "maximum": 65536, "description": "with --output-budget: below this many output tokens left, the request goes without tools (default 128)"},
                   "session": {"type": "string", "minLength": 1, "maxLength": 64, "description": "budget session to charge every provider call to (it must exist, else exit 9)"},
                   "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "the branch the role's tools read (default main); an unknown branch is refused before any provider call (studio.usage.role_branch, 2); a proposing role on a draft can stage nothing and says so first (draft_note)"},
                   "content_scope": {"type": "string", "enum": ["literal-notes", "statistics-only"], "description": "what the role's tools may share: literal-notes (default) or statistics-only (song.notes, song.plan, song.motifs, song.propose and song.read's include_score are not offered, so no change is staged)"},
                   "prices": {"type": "array", "minItems": 1, "maxItems": 256, "description": "your prices per million tokens for the dry run's price and for what --session books; the model studio-cli needs an input and an output price; without them the price is 0 USD. A price never makes the mock a real model",
                   "items": {"type": "object", "additionalProperties": false, "required": ["model"], "properties": {"model": {"type": "string", "minLength": 1, "maxLength": 256},
                   "input_per_mtok": {"type": "number", "minimum": 0}, "output_per_mtok": {"type": "number", "minimum": 0},
                   "cache_write_per_mtok": {"type": "number", "minimum": 0}, "cache_read_per_mtok": {"type": "number", "minimum": 0}}}})J",
               "\"args\", \"task\""),
        R"J({"type": "object", "required": ["role", "task", "provider_class", "is_mock", "provider_calls", "tool_calls", "proposals", "main_head", "outcome"],
            "properties": {"role": {"type": "string"}, "task": {"type": "string"}, "provider_class": {"type": "string"}, "provider": {"type": "string"},
            "is_mock": {"type": "boolean"}, "live": {"type": "boolean"}, "cost_usd": {"type": "number"}, "max_turns": {"type": "integer"},
            "tools_offered": {"type": "integer"}, "provider_calls": {"type": "integer"}, "tool_calls": {"type": "integer"}, "iterations": {"type": "integer"},
            "proposals": {"type": "array", "items": {"type": "object"}}, "main_head": {"type": "string"}, "main_unchanged": {"type": "boolean"},
            "outcome": {"type": "string", "enum": ["staged", "no_proposal", "would_run", "failed"]}, "failure": {"type": "string"},
            "session": {"type": "string"}, "provider_attempts": {"type": "array", "items": {"type": "string"}},
            "read": {"type": "object", "required": ["branch", "revision"], "properties": {"branch": {"type": "string"}, "revision": {"type": "string"}}},
            "draft_note": {"type": "string"},
            "content_scope": {"type": "string", "enum": ["literal_notes", "statistics_only"]},
            "call_limit": {"type": "object", "description": "not in a dry run: requests counted at the provider against the run's own count, the reserved requests and the limit (max turns plus one final request without tools); reasons holds a code for each mismatch, and a failed check changes nothing else",
            "required": ["ok", "limit", "at_provider", "counted", "reserved", "reasons"], "properties": {"ok": {"type": "boolean"}, "limit": {"type": "integer"},
            "at_provider": {"type": "integer"}, "counted": {"type": "integer"}, "reserved": {"type": "integer"}, "reasons": {"type": "array", "items": {"type": "string"}}}},
            "price": {"type": "object", "description": "dry run only: what the first provider call would reserve (cost_usd is null when unknown) and whether the session's or the role's budget admits it; session, limits, used, dimension, budget and reason are null when they do not apply",
            "required": ["input_tokens", "output_tokens", "estimate_label", "admission", "worst_case"], "properties": {"input_tokens": {"type": "integer"},
            "output_tokens": {"type": "integer"}, "estimate_label": {"type": "string"},
            "admission": {"type": "string", "enum": ["would_admit", "would_refuse", "no_session"]},
            "worst_case": {"type": "object", "description": "the whole run at its limits: max turns + 1 calls (the final turn without tools), each with the first call's reservation; covered and dimension are null without a session (advice only, the admission is unchanged)",
            "required": ["calls", "input_tokens", "output_tokens", "upper_bound"], "properties": {"calls": {"type": "integer"}, "input_tokens": {"type": "integer"},
            "output_tokens": {"type": "integer"}, "upper_bound": {"type": "string"}}}}},
            "first_reservation": {"type": "object", "description": "a run charged to --session: what its first provider call reserved (cost_usd is null when unknown)",
            "required": ["attempt", "input_tokens", "output_tokens", "estimate_label"], "properties": {"attempt": {"type": "string"}, "input_tokens": {"type": "integer"},
            "output_tokens": {"type": "integer"}, "estimate_label": {"type": "string"}}}}})J",
        "propose", {"staged", "no_proposal", "would_run"},
        {{{"studio", "role", "run", "bass_specialist", "--task", "tighten the bass", "--input", "{song}", "--json"}, 7,
          "without --provider the run is refused (offline default, studio.role.provider_required); nothing is sent or staged"}});
    run.writes = [](const Json&) { return true; };  // staged candidates and proposal records (never main)
    r.add(std::move(run));
}

}  // namespace mg::studio
