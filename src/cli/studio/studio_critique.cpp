// Critique commands (MG-731, R6-209): studio critique run|list|show. Contract:
// specs/731-mg-731-critique-commands/contracts/studio-critique.md.
// `critique run` runs the existing MG-216 independent critic on the score of the addressed revision with the studio's
// input (score only: the input of the reviewer dashboard and the MG-374 citation check) and the critic's default
// options, so its report equals the studio's critique of that revision and is byte-identical across runs. With
// `--critic role` the in-process mock or replay provider selected with --provider (MG-685) is passed as the role
// context: the critic's existing commentary request adds a short commentary (dropped when it claims listening); the
// findings stay the offline measured ones. Offline is the default: a role critic without a provider is refused
// (studio.critique.provider_required, 7), never silently. A provider failure exits 10 and is never resent or switched.
// Nothing is committed: every non-dry-run critique is one workspace event `studio.critique.recorded` (payload schema
// mg.studio.critique/1; a role critique has state `staged`); the report itself is a content-addressed blob (kind
// diagnostic) named by the record's report_hash, since an event payload holds at most 16 KiB. Records hold ids, hashes, labels, thresholds and the
// report; never transcripts, prompts or credentials. MG-1459: `--provider local:qwen` is the role critic on a loopback LM
// Studio model (contract specs/1459-mg-1459-critique-report-musician-create/contracts/critique-run-local.md): the recorded
// local consent grant first (exit 8 without it, no connection), a loopback endpoint (studio.provider.not_loopback, 7), the
// host's network code (studio.host.no_local_model, 7); the critic's one commentary request then goes through the host
// (Host::localModel). A server that cannot be reached (nothing sent) is refused as studio.provider.unavailable (7); nothing
// is recorded on any failure, nothing is retried, resent or sent to another provider. Later verbs of the group (check, counterfactual, consistency)
// are registered by other features in their own files. Qt-free, network-free.
#include <cstdio>
#include <ctime>
#include <string>
#include <vector>

#include "studio_core.h"
#include "studio_local_endpoint.h"
#include "studio_provider.h"

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/workspace/consent_store.h"

#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

constexpr const char* kCritiqueSchema = "mg.studio.critique/1";
constexpr const char* kCritiqueEvent = "studio.critique.recorded";
constexpr const char* kBasis = "diagnostic, not quality";
constexpr std::size_t kMaxEventsScanned = 100000;
constexpr const char* kLocalProvider = "local:qwen";             // MG-1459
constexpr const char* kLocalDefaultModel = "qwen/qwen3.8-27b";    // as critique s5a
constexpr const char* kLocalDefaultEndpoint = "http://127.0.0.1:1234";
constexpr int kLocalDefaultTimeoutSeconds = 300;
constexpr int kLocalMaxTimeoutSeconds = 900;

// MG-1459: the critic's provider for local:qwen. Every request goes to the host's loopback call; the last outcome is kept
// so the command can tell "nothing was sent" (unavailable) from a failure after sending. Never remote, never a mock.
class HostLocalCritic : public ai::ModelProvider {
public:
    HostLocalCritic(const Host& host, std::string endpoint, int timeoutSeconds, ai::SongContent content)
        : host_(host), endpoint_(std::move(endpoint)), timeout_(timeoutSeconds), content_(std::move(content)) {}
    std::string name() const override { return kLocalProvider; }
    bool isMock() const override { return false; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        LocalModelCall call;
        call.endpoint = endpoint_;
        call.timeoutSeconds = timeout_;
        call.request = req;
        call.request.content = content_;
        // MG-4036 send-rights: material: every request carries the song's material (imported: --send-rights-confirmed).
        if (material) call.request.material = material;  // MG-4036: the song's material travels with every request
        last_ = host_.localModel(call);
        ++sends_;
        ai::StructuredResponse r;
        r.providerName = name();
        r.providerKind = ai::ProviderKind::LocalCompatible;
        r.model = req.model;
        if (!last_->reply.ok()) {
            r.failure = ai::makeFailure(ai::FailureKind::Network, last_->reply.error().code, last_->reply.error().message);
            return r;
        }
        r.ok = true;
        r.text = last_->reply->text;
        r.stopReason = last_->reply->truncated ? ai::StopReason::MaxTokens : ai::StopReason::EndTurn;
        return r;
    }
    const std::optional<LocalModelOutcome>& last() const { return last_; }
    int sends() const { return sends_; }
    std::optional<ai::sendrights::Material> material;  // MG-4036: set for an imported song the person confirmed

private:
    const Host& host_;
    std::string endpoint_;
    int timeout_;
    ai::SongContent content_;
    std::optional<LocalModelOutcome> last_;
    int sends_ = 0;
};

std::string str(const Json& j, const char* k) { return j[k].isString() ? j[k].asString() : std::string(); }

std::string argWord(const Json& params, std::size_t i) {
    const Json& a = params["args"];
    if (!a.isArray() || a.size() <= i || !a.asArray()[i].isString()) return {};
    return a.asArray()[i].asString();
}

Json thresholdsJson(const orch::CriticOptions& o, const orch::CriticReport& r) {
    Json t = Json::object();
    t["flag_threshold"] = Json(o.flagThreshold);
    t["max_findings"] = Json(static_cast<std::uint64_t>(o.maxFindings));
    Json m = Json::array();
    for (const auto& id : r.metrics) m.push(id);
    t["metrics"] = m;
    return t;
}

// The provider-failure code of a commentary the critic could not get (askProvider's reason text), or empty when the
// commentary was simply not used (an answer-content reason such as a listening claim).
std::string providerFailureCode(const orch::Provenance& p) {
    const std::string& why = p.fallbackReason;
    const std::string prefix = "provider failed: ";
    if (why.rfind(prefix, 0) == 0) {
        std::string kind = why.substr(prefix.size());
        kind = kind.substr(0, kind.find(' '));
        return "studio.provider." + (kind.empty() ? std::string("failed") : kind);
    }
    if (why.rfind("cancelled in flight", 0) == 0) return "studio.provider.cancelled";
    return {};
}

// MG-4362 US2: what a record says about the role it asked. A record of before the fields says that it isn't known.
Json roleAnswer(const Json& record) {
    if (!record["spoke"].isBool() || !record["used"].isBool()) return Json("not known");
    if (record["used"].asBool()) return Json("used");
    return Json((record["spoke"].asBool() ? "not used: " : "did not speak: ") + str(record, "why_not"));
}

Result<std::vector<Json>> loadCritiques(ws::WorkspaceService& service, bool withReports) {
    using RV = Result<std::vector<Json>>;
    auto rd = service.store().read();
    if (!rd.ok()) return rd.error();
    auto evs = rd.value()->events(kMaxEventsScanned);  // newest first
    if (!evs.ok()) return evs.error();
    std::vector<Json> out;
    for (auto it = evs.value().rbegin(); it != evs.value().rend(); ++it) {  // oldest first
        if (it->kind != kCritiqueEvent) continue;
        auto j = Json::parse(it->payload);
        if (!j.ok() || !j.value().isObject() || str(j.value(), "schema") != kCritiqueSchema || str(j.value(), "id").empty()) continue;
        Json rec = j.value();
        if (withReports) {
            auto blob = rd.value()->blobs().get(str(rec, "report_hash"), ws::BlobKind::Diagnostic);
            if (!blob.ok()) return blob.error();
            auto report = Json::parse(blob.value());
            if (!report.ok()) return Result<std::vector<Json>>::fail("studio.parse.critique", "the stored report of critique " + str(rec, "id") + " does not parse");
            rec["report"] = report.value();
        }
        out.push_back(std::move(rec));
    }
    return RV(std::move(out));
}

// ---------------- run ----------------
R cmdCritiqueRun(Invocation& inv) {
    const std::string providerSpec = str(inv.params, "provider");
    const bool local = providerSpec == kLocalProvider;  // MG-1459: local:qwen selects the role critic
    const std::string critic = inv.params["critic"].isString() ? inv.params["critic"].asString() : std::string(local ? "role" : "independent");
    if (critic != "independent" && critic != "role")
        return R::fail("studio.usage.critic", "--critic must be independent or role (got '" + critic + "')");
    const bool roleGiven = inv.params["role"].isString();
    if (!local && (inv.params.contains("endpoint") || inv.params.contains("model") || inv.params.contains("timeout_s") ||
                   inv.params.contains("send_rights_confirmed")))
        return R::fail("studio.usage.local_option", "--endpoint, --model, --timeout-s and --send-rights-confirmed belong to --provider local:qwen only");
    if (critic == "independent" && (!providerSpec.empty() || roleGiven))
        return R::fail("studio.usage.critic", "the independent critic never consults a provider or a role; use --critic role with --provider and --role");
    std::string role = orch::kIndependentCriticRole;
    if (critic == "role" && roleGiven) {
        role = inv.params["role"].asString();
        if (!orch::findRoleProfile(role))
            return R::fail("studio.usage.role", "unknown role '" + role + "'; list the 20 roles with: studio role list");
    }

    // The addressed revision: --revision, else the head of --branch (default main).
    auto snap = inv.params["revision"].isString() ? inv.service.snapshotAt(inv.params["revision"].asString()) : inv.service.snapshot(inv.branch());
    if (!snap.ok()) {
        if (inv.params["revision"].isString() && (snap.error().code.rfind("ws.id.", 0) == 0 || snap.error().code == "ws.service.revision"))
            return R::fail("ws.service.revision", "no revision '" + inv.params["revision"].asString() + "' in this song (" + snap.error().message + ")");
        return snap.error();
    }

    // MG-4338: a critic behind a model gets no song with a private mark; the independent critic only measures on this computer.
    const auto content = ai::SongContent::of(snap->envelope.score, inv.service.privateMarksSource());
    if (critic == "role")
        if (auto no = ai::privateRefusal(content)) return *no;

    ResolvedProvider provider;
    std::unique_ptr<HostLocalCritic> localCritic;
    Json sendRights;  // MG-4036: the confirmation line (null when nothing needed confirming)
    Json localInfo;
    if (critic == "role" && local) {
        // MG-1459: endpoint, consent (no connection without it), loopback, the host's network code; in that order.
        const int timeout = inv.params["timeout_s"].isInt() ? static_cast<int>(inv.params["timeout_s"].asInt()) : kLocalDefaultTimeoutSeconds;
        if (timeout < 1 || timeout > kLocalMaxTimeoutSeconds) return R::fail("studio.usage.timeout", "--timeout-s must be 1 to 900 seconds");
        const std::string model = inv.params["model"].isString() ? inv.params["model"].asString() : std::string(kLocalDefaultModel);
        auto ep = parseLocalEndpoint(inv.params["endpoint"].isString() ? inv.params["endpoint"].asString() : std::string(kLocalDefaultEndpoint));
        if (!ep.ok()) return ep.error();
        {
            ws::ConsentStoreFile store(ws::resolveConsentStorePath());
            auto g = store.findProvider("openai-compatible@" + ep->authority, ep->origin, model, ws::kLocalConsentTextVersion);
            if (!g.ok() || !g.value())
                return R::fail("studio.consent.required",
                               "no consent is recorded for " + ep->origin + " and model " + model +
                                   " (allow this local server and model in the studio window and choose \"Always allow\"); the command line never "
                                   "asks; nothing was sent or recorded");
        }
        if (!loopbackHostName(ep->host))
            return R::fail("studio.provider.not_loopback", "the local critic reaches only a loopback server (127.0.0.1, ::1 or localhost); '" + ep->host +
                                                              "' was refused before any connection; nothing was sent or recorded");
        if (!inv.host || !inv.host->localModel)
            return R::fail("studio.host.no_local_model", (inv.host ? inv.host->program : std::string("this host")) +
                                                             " has no network code, so it cannot reach a local model; nothing was sent or recorded");
        localCritic = std::make_unique<HostLocalCritic>(*inv.host, ep->origin, timeout, content);
        // MG-4036: an imported song leaves the machine only with the person's --send-rights-confirmed for this command.
        const Composition& score = snap->envelope.score;
        const auto material = ai::sendrights::materialOf(&score, edit::canonicalEventHash(score), inv.service.info().id.str());
        if (material.imported()) {
            if (!inv.params["send_rights_confirmed"].asBool(false))
                return R::fail("studio.consent.send_rights_unconfirmed",
                               "this song was imported from a file; give --send-rights-confirmed to confirm you may send it to the local "
                               "model; nothing was sent or recorded");
            if (!inv.dryRun) {
                const std::int64_t at = static_cast<std::int64_t>(std::time(nullptr));
                // MG-4616: the send-rights record is kept durably before the grant and the send; a failed write refuses (nothing is sent)
                if (auto kept = ai::sendrights::appendSongRecord(ws::resolveConsentStorePath().parent_path(), material, kLocalProvider, at); !kept.ok())
                    return kept.error();
                sendRights = ai::sendrights::songRecordLine(material, kLocalProvider, at);
                std::fprintf(stderr, "send-rights: %s\n", sendRights.dump().c_str());
                ai::sendrights::rightsBook().grant(material, kLocalProvider, at);
                localCritic->material = material;
            }
        }
        localInfo = Json::object();
        localInfo["endpoint"] = ep->origin;
        localInfo["model"] = model;
        provider.providerClass = "local";
        provider.name = kLocalProvider;
    } else if (critic == "role") {
        if (providerSpec.empty() || providerSpec == "offline")
            return R::fail("studio.critique.provider_required",
                           "a role critic needs a provider and offline is the default: name the in-process mock, a recorded replay or the local model with "
                           "--provider mock:<script>, --provider replay:<audit> or --provider local:qwen; nothing was sent or recorded");
        auto resolved = resolveProvider(providerSpec);
        if (!resolved.ok()) return resolved.error();
        provider = std::move(resolved).take();
        if (!provider.provider)
            return R::fail("studio.critique.provider_required", "the offline provider cannot run a role critic; nothing was sent or recorded");
    }

    const auto headBefore = inv.service.snapshot("main");
    orch::CriticInput input;
    input.score = snap->envelope.score;  // the studio's input: score only, no constraints, no context
    const orch::CriticOptions options;   // the critic's defaults (flag threshold 0.15, at most 64 findings)
    orch::RoleContext ctx;
    if (critic == "role" && !inv.dryRun) {
        sayPrivateState(inv, content.marksNow());
        ctx.provider = localCritic ? static_cast<ai::ModelProvider*>(localCritic.get()) : provider.provider.get();
        ctx.model = localCritic ? localInfo["model"].asString() : std::string(kDefaultRequestModel);
    }
    const orch::CriticReport report = orch::critique(input, options, ctx);  // at most one commentary call (budget maxCalls 1)

    Json prov = Json::object();
    prov["source"] = critic == "role" ? (inv.dryRun ? std::string("offline") : provider.providerClass) : std::string("offline");
    prov["provider_class"] = critic == "role" ? provider.providerClass : std::string("offline");
    prov["is_mock"] = critic == "role" && !localCritic;
    const bool localSent = localCritic && localCritic->last() && localCritic->last()->requestSent;
    prov["live"] = localSent;
    if (localCritic) {  // MG-1459: the local model on this computer, 0 USD, never remote
        prov["remote"] = false;
        prov["endpoint"] = localInfo["endpoint"];
        prov["model"] = localInfo["model"];
        prov["sent"] = localSent;
        if (!sendRights.isNull()) prov["send_rights"] = sendRights;  // MG-4036
    }
    prov["cost_usd"] = Json(0);
    prov["calls"] = Json(static_cast<std::int64_t>(report.provenance.calls));
    prov["fallback_reason"] = report.provenance.fallbackReason;

    Json out = Json::object();
    out["id"] = "";
    out["critic"] = critic;
    out["role"] = role;
    if (critic == "role") {  // MG-4362: the role that was asked is not always one that answered, or whose answer is in the record
        const bool used = !report.commentary.empty();
        const bool spoke = used || (report.provenance.calls > 0 && providerFailureCode(report.provenance).empty());
        out["spoke"] = spoke;
        out["used"] = used;
        out["why_not"] = used ? std::string() : inv.dryRun ? std::string("dry run: nothing was asked")
                              : report.provenance.fallbackReason.empty() ? std::string("the answer was empty") : report.provenance.fallbackReason;
    }
    out["revision"] = snap->revision.id.str();
    out["content_hash"] = snap->revision.envelopeHash;
    out["state"] = critic == "role" ? "staged" : "recorded";
    out["basis"] = kBasis;
    out["thresholds"] = thresholdsJson(options, report);
    out["findings"] = Json(static_cast<std::uint64_t>(report.findings.size()));
    out["report"] = orch::criticReportToJson(report);
    out["provenance"] = prov;
    if (report.commentaryCheck.state == "checked") {  // MG-747: the guard counts of the commentary (the audit of the critique)
        const auto& n = report.commentaryCheck.check.counts;
        Json cc = Json::object();
        cc["supported"] = static_cast<std::int64_t>(n.supported);
        cc["contradicted"] = static_cast<std::int64_t>(n.contradicted);
        cc["unsupported"] = static_cast<std::int64_t>(n.unsupported);
        cc["not_checkable"] = static_cast<std::int64_t>(n.notCheckable);
        out["commentary_check"] = cc;
    }

    if (localCritic && !inv.dryRun && localCritic->last() && !localCritic->last()->reply.ok()) {
        // MG-1459: the host's own code; a connection that failed before sending anything is "unavailable" (7).
        const auto& o = *localCritic->last();
        std::string code = o.reply.error().code;
        if (code.rfind("studio.provider.", 0) != 0) code = "studio.provider.failed";
        if (!o.requestSent && code == "studio.provider.failed") code = "studio.provider.unavailable";
        out["recorded"] = false;
        inv.errorResult = out;
        return R::fail(code, std::string(code == "studio.provider.unavailable" ? "no local model is reachable at " + localInfo["endpoint"].asString() + " (" +
                                                                                       o.reply.error().message + ")"
                                                                                 : o.reply.error().message) +
                                 "; it is not retried, resent or sent to another provider; nothing was recorded");
    }
    if (critic == "role" && !inv.dryRun) {
        if (const std::string code = providerFailureCode(report.provenance); !code.empty()) {
            out["recorded"] = false;
            inv.errorResult = out;
            return R::fail(code, "the provider call failed (" + report.provenance.fallbackReason +
                                     "); it is not retried, resent or sent to another provider; nothing was recorded");
        }
    }

    if (!inv.dryRun) {
        const ws::UtcTime at = inv.now ? inv.now() : ws::utcNow();
        ws::IdGenerator fallback;
        ws::IdGenerator& ids = inv.ids ? *inv.ids : fallback;
        auto eid = ids.next<ws::IdKind::Event>();
        if (!eid.ok()) return eid.error();
        out["id"] = eid.value().str();
        Json payload = Json::object();
        for (const auto& [k, v] : out.asObject())
            if (k != "report") payload[k] = v;
        payload["schema"] = kCritiqueSchema;
        payload["at"] = ws::formatUtc(at);
        auto tx = inv.service.store().write();
        if (!tx.ok()) return tx.error();
        auto& w = *tx.value();
        // The report goes to a content-addressed blob (kind diagnostic): an event payload holds at most 16 KiB.
        auto put = w.writeBlobs().put(ws::BlobKind::Diagnostic, out["report"].dump());
        if (!put.ok()) return put.error();
        payload["report_hash"] = put.value().ref.hash;
        out["report_hash"] = put.value().ref.hash;
        if (auto s = w.appendEvent(ws::EventRecord{eid.value(), kCritiqueEvent, snap->revision.id.str(), payload.dump(), at}); !s.ok()) return s.error();
        if (auto s = w.commit(); !s.ok()) return s.error();
        out["at"] = payload["at"];
    }
    out["recorded"] = !inv.dryRun;
    const auto headAfter = inv.service.snapshot("main");
    if (headAfter.ok()) out["main_head"] = headAfter->revision.id.str();
    out["main_unchanged"] = headBefore.ok() && headAfter.ok() && headBefore->revision.id == headAfter->revision.id;
    return out;
}

// ---------------- list / show ----------------
R cmdCritiqueList(Invocation& inv) {
    const std::string critic = str(inv.params, "critic");
    if (!critic.empty() && critic != "independent" && critic != "role")
        return R::fail("studio.usage.critic", "--critic must be independent or role (got '" + critic + "')");
    auto all = loadCritiques(inv.service, false);
    if (!all.ok()) return all.error();
    Json list = Json::array();
    for (const auto& c : all.value()) {
        if (!critic.empty() && str(c, "critic") != critic) continue;
        Json o = Json::object();
        for (const char* k : {"id", "critic", "role", "revision", "state", "findings", "at"}) o[k] = c[k];
        if (str(c, "critic") == "role") o["role_answer"] = roleAnswer(c);
        list.push(o);
    }
    Json out = Json::object();
    out["count"] = Json(static_cast<std::uint64_t>(list.size()));
    out["critiques"] = list;
    return out;
}

R cmdCritiqueShow(Invocation& inv) {
    const std::string id = argWord(inv.params, 0);
    auto all = loadCritiques(inv.service, true);
    if (!all.ok()) return all.error();
    for (const auto& c : all.value()) {
        if (str(c, "id") != id) continue;
        Json shown = c;
        if (str(c, "critic") == "role") shown["role_answer"] = roleAnswer(c);
        return shown;
    }
    return R::fail("studio.usage.critique", "no critique '" + id + "' in this song; list them with: studio critique list");
}

Json schemaOf(const std::string& text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

std::string closed(const std::string& props, const char* required = nullptr) {
    std::string s = R"J({"type": "object", "additionalProperties": false, )J";
    if (required) s += std::string(R"J("required": [)J") + required + "], ";
    return s + R"J("properties": {)J" + props + "}}";
}

CommandRow row(std::string name, std::string summary, std::vector<int> codes, Handler h, const std::string& params, const std::string& output,
               std::vector<std::string> outcomes, std::vector<CatalogExample> examples) {
    CommandRow r;
    r.name = std::move(name);
    r.summary = std::move(summary);
    r.exitCodes = std::move(codes);
    r.handler = std::move(h);
    r.catalog.params = schemaOf(params);
    r.catalog.output = schemaOf(output);
    r.catalog.sideEffect = "read";
    r.catalog.outcomes = std::move(outcomes);
    r.catalog.baseRevision = "none";
    r.catalog.examples = std::move(examples);
    return r;
}

constexpr const char* kCriticProp =
    R"J("critic": {"type": "string", "enum": ["independent", "role"], "description": "independent (default, offline) or role (mock or replay provider)"})J";

constexpr const char* kRecord =
    R"J({"type": "object", "required": ["id", "critic", "role", "revision", "content_hash", "state", "basis", "thresholds", "findings", "report", "provenance"],
        "properties": {"id": {"type": "string"}, "critic": {"type": "string", "enum": ["independent", "role"]}, "role": {"type": "string"},
        "revision": {"type": "string"}, "content_hash": {"type": "string"}, "state": {"type": "string", "enum": ["recorded", "staged"]},
        "basis": {"type": "string"}, "thresholds": {"type": "object", "required": ["flag_threshold", "max_findings", "metrics"],
        "properties": {"flag_threshold": {"type": "number"}, "max_findings": {"type": "integer"}, "metrics": {"type": "array", "items": {"type": "string"}}}},
        "findings": {"type": "integer"}, "report": {"type": "object"}, "provenance": {"type": "object"}, "at": {"type": "string"},
        "schema": {"type": "string"}, "report_hash": {"type": "string"}, "recorded": {"type": "boolean"}, "main_head": {"type": "string"}, "main_unchanged": {"type": "boolean"},
        "spoke": {"type": "boolean"}, "used": {"type": "boolean"}, "why_not": {"type": "string"}, "role_answer": {"type": "string"},
        "commentary_check": {"type": "object", "required": ["supported", "contradicted", "unsupported", "not_checkable"], "properties": {
        "supported": {"type": "integer"}, "contradicted": {"type": "integer"}, "unsupported": {"type": "integer"}, "not_checkable": {"type": "integer"}}}}})J";

}  // namespace

void addCritiqueCommands(Registry& r) {
    auto run = row(
        "critique run",
        "the studio's critique of a revision (--revision, else the head of --branch): the independent critic, or --critic role on the mock or replay "
        "provider or, with --provider local:qwen, on a loopback LM Studio model (consent recorded first; unreachable is refused with exit 7 and "
        "never sent elsewhere) (a staged critique); diagnostic, not quality; never commits",
        {0, 1, 2, 3, 4, 5, 7, 8, 10}, cmdCritiqueRun,
        closed(std::string(kCriticProp) +
               R"J(, "branch": {"type": "string", "minLength": 1, "maxLength": 128}, "revision": {"type": "string", "minLength": 1, "maxLength": 256},
               "role": {"type": "string", "minLength": 1, "maxLength": 64, "description": "role critic: one of the 20 role ids (default independent_critic)"},
               "provider": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "role critic: mock:<mock script>, replay:<session audit> or local:qwen"},
               "endpoint": {"type": "string", "minLength": 1, "maxLength": 2048, "description": "local:qwen only: the loopback server (default http://127.0.0.1:1234)"},
               "model": {"type": "string", "minLength": 1, "maxLength": 256, "description": "local:qwen only: the local model (default qwen/qwen3.8-27b)"},
               "timeout_s": {"type": "integer", "minimum": 1, "maximum": 900, "description": "local:qwen only: default 300"},
               "send_rights_confirmed": {"type": "boolean", "description": "local:qwen only: you confirm you may send this imported song (MG-4036)"})J"),
        kRecord, {},
        {{{"studio", "critique", "run", "--input", "{song}", "--json"}, 0, "the independent critic's report of the head of main"},
         {{"studio", "critique", "run", "--critic", "role", "--input", "{song}", "--json"}, 7,
          "a role critic without --provider is refused (offline default, studio.critique.provider_required)"},
         {{"studio", "critique", "run", "--critic", "role", "--provider", "claude", "--input", "{song}", "--json"}, 7,
          "a cloud provider is refused before anything is sent (studio.provider.unavailable_in_cli); local:qwen also needs the consent recorded in the studio window (exit 8 without it)"}});
    run.catalog.sideEffect = "write";            // one critique record event (never a revision)
    run.writes = [](const Json&) { return true; };
    r.add(std::move(run));
    auto list = row("critique list", "the critiques recorded in the song, oldest first (--critic independent|role filters)", {0, 1, 2, 3, 4}, cmdCritiqueList,
                    closed(kCriticProp),
                    R"J({"type": "object", "required": ["count", "critiques"], "properties": {"count": {"type": "integer"}, "critiques": {"type": "array",
                        "items": {"type": "object", "required": ["id", "critic", "role", "revision", "state", "findings"], "properties": {"id": {"type": "string"},
                        "critic": {"type": "string"}, "role": {"type": "string"}, "revision": {"type": "string"}, "state": {"type": "string"},
                        "findings": {"type": "integer"}, "at": {"type": "string"}, "role_answer": {"type": "string"}}}}}})J",
                    {}, {{{"studio", "critique", "list", "--input", "{song}", "--json"}, 0, "no critiques in a fresh song"}});
    r.add(std::move(list));
    auto show = row("critique show", "one recorded critique by id, with its report", {0, 1, 2, 3, 4}, cmdCritiqueShow,
                    closed(R"J("args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 64},
                           "description": "the critique id (studio critique list)"})J",
                           "\"args\""),
                    kRecord, {}, {{{"studio", "critique", "show", "evt_unknown", "--input", "{song}", "--json"}, 2, "an unknown id is a usage error (studio.usage.critique)"}});
    r.add(std::move(show));
}

}  // namespace mg::studio
