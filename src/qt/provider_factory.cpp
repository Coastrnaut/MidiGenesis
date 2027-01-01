// Unified provider factory (MG-482): the only construction site of the Claude Messages and OpenAI-compatible
// adapters (ADR 0007). See include/midigenesis/qt/provider_factory.h for the chain order and the consent rules.
#include "midigenesis/qt/provider_factory.h"

#include <QElapsedTimer>

#include <algorithm>

#include "midigenesis/ai/budget.h"  // MG-4051: failedBeforeSending
#include "midigenesis/ai/provider_profile.h"  // MG-4650: chainProfileText
#include "midigenesis/ai/send_rights.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/transport_counters.h"

namespace mg::qt {

namespace {
using namespace mg::ai;

// Outermost layer: a request that is invalid for the chain's capabilities never reaches audit, budget, consent or
// the adapter; a response whose tool calls are malformed is reported as a malformed response; MG-489: every response
// is isolated as untrusted data (injection, malformed JSON, oversized content, unexpected tools and hidden
// characters are denied; no content reaches `text`, usage, model, request id and stop reason are kept). MG-4260: the words
// stand in `refusedText`, for showing them to the person only, and the reply still names its row in the song's record.
class ValidatingProvider : public ModelProvider {
public:
    ValidatingProvider(ModelProvider& inner, IsolationLimits limits) : inner_(inner), limits_(limits) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    void resetCancel() override { inner_.resetCancel(); }  // MG-832
    bool sharesTrackNames() const override { return inner_.sharesTrackNames(); }
    StructuredResponse send(const StructuredRequest& req) override {
        if (auto f = validateRequest(req, inner_.capabilities())) return failedResponse(inner_, *f);
        StructuredResponse r = inner_.send(req);
        if (r.ok) {
            std::optional<ProviderFailure> f;
            if (auto shape = validateToolCalls(r.toolCalls)) f = makeFailure(FailureKind::MalformedResponse, "provider.malformed", shape->message);
            else f = isolateResponse(req, r, limits_);
            if (f) {
                StructuredResponse bad = failedResponse(inner_, *f);
                bad.model = r.model;
                bad.usage = r.usage;
                bad.requestId = r.requestId;
                // MG-1141: a denied reply keeps its stop reason, so a structured answer cut at the output limit is
                // still known as truncated (it fails as malformed JSON here) and counted per role.
                bad.stopReason = r.stopReason;
                bad.stopReasonRaw = r.stopReasonRaw;
                bad.recordedExchange = r.recordedExchange;
                bad.refusedText = answerForThePerson(r);  // MG-5293: the tool calls too
                bad.isolationDenied = true;  // MG-4612: the record layers keep no part of it
                return bad;
            }
        }
        return r;
    }

private:
    ModelProvider& inner_;
    IsolationLimits limits_;
};

std::unique_ptr<ModelProvider> realAdapter(const AdapterSpec& s) {
    if (s.claude) return std::make_unique<ClaudeMessagesProvider>(*s.claude);
    if (s.local) return std::make_unique<OpenAiCompatibleProvider>(*s.local);
    if (s.claudeCli) return std::make_unique<ClaudeCodeCliProvider>(*s.claudeCli);  // MG-1208
    return nullptr;
}

Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

// MG-486: what an entry point does, for the consent rule (which never exempts any action) and diagnostics.
ProviderAction actionFor(ProviderEntryPoint e) {
    switch (e) {
        case ProviderEntryPoint::ProviderStudioCheck:
        case ProviderEntryPoint::ModelsConnectionTest: return ProviderAction::StatusCheck;
        default: return ProviderAction::Generate;
    }
}

}  // namespace

std::string entryPointName(ProviderEntryPoint e) {
    switch (e) {
        case ProviderEntryPoint::StudioComposeClaude: return "studio_compose_claude";
        case ProviderEntryPoint::StudioComposeLocal: return "studio_compose_local";
        case ProviderEntryPoint::ComposerSession: return "composer_session";
        case ProviderEntryPoint::ProviderStudioCheck: return "provider_studio_check";
        case ProviderEntryPoint::ModelsConnectionTest: return "models_connection_test";
        case ProviderEntryPoint::SmokeTool: return "smoke_tool";
        case ProviderEntryPoint::HybridRunTool: return "hybrid_run_tool";
        case ProviderEntryPoint::PairwiseJudge: return "pairwise_judge";
        case ProviderEntryPoint::Test: return "test";
        case ProviderEntryPoint::ExperimentCli: return "experiment_cli";
        case ProviderEntryPoint::StudioCliCritic: return "studio_cli_critic";
        case ProviderEntryPoint::StudioClaudeCli: return "studio_claude_cli";
        case ProviderEntryPoint::StudioVerbApi: return "studio_verb_api";
    }
    return "unknown";
}

std::string retryOwnerName(RetryOwner o) { return o == RetryOwner::DurablePolicy ? "durable_policy" : "pipeline"; }

// ---------------- ProviderChain ----------------
Status ProviderChain::adoptReservation(const mg::ws::ProviderAttemptId& id) {
    if (!persistentBudget_)
        return Status::fail("factory.no_persistent_budget", "this chain has no workspace provider budget; there is no reservation to adopt");
    return persistentBudget_->adoptReservation(id);
}

// MG-1330: with the caching setting on, every Claude request of this chain asks for a cached prefix. Set before the first
// layer, so the price check, the audit, the reservation and the payload preview all see what is sent.
mg::ai::StructuredRequest ProviderChain::withCaching(const mg::ai::StructuredRequest& req) const {
    mg::ai::StructuredRequest r = req;
    if (claudeCfg_ && claudeCfg_->cachePrefix) r.cachePrefix = true;
    return r;
}

Result<mg::ws::ReservationRequest> ProviderChain::reservationFor(const mg::ai::StructuredRequest& req) const {
    if (!persistentBudget_)
        return Result<mg::ws::ReservationRequest>::fail("factory.no_persistent_budget", "this chain has no workspace provider budget");
    return persistentBudget_->reservationFor(withCaching(req));
}

std::optional<mg::ws::UnsettledAttempt> ProviderChain::unsettledAttempt() const {
    return persistentBudget_ ? persistentBudget_->unsettledAttempt() : std::nullopt;
}

Status ProviderChain::settlePending() { return persistentBudget_ ? persistentBudget_->settlePending() : okStatus(); }

ProviderChain::~ProviderChain() {
    // Destroy outermost first: every decorator holds a reference to the layer inside it.
    while (!owned_.empty()) owned_.pop_back();
}
std::string ProviderChain::name() const { return top_->name(); }
bool ProviderChain::isMock() const { return top_->isMock(); }
mg::ai::ProviderCapabilities ProviderChain::capabilities() const { return top_->capabilities(); }
void ProviderChain::cancel() {
    cancelSeen_ = true;
    top_->cancel();
}
void ProviderChain::resetCancel() { top_->resetCancel(); }
std::int64_t ProviderChain::waitBeforeSendMs() const { return budget_ ? budget_->waitBeforeSendMs() : 0; }
std::int64_t ProviderChain::pauseBeforeNextMs() const { return budget_ ? budget_->pauseBeforeNextMs() : 0; }
std::optional<mg::ai::ProviderFailure> ProviderChain::refusalBeforeSend(const mg::ai::StructuredRequest& req) const {
    return privacy_->refusalBeforeSend(withCaching(req));
}

mg::ai::StructuredResponse ProviderChain::send(const mg::ai::StructuredRequest& req) {
    // MG-4036: the common send-rights check of every way, before any layer, observer or connection: imported material
    // passes only when the person confirmed its song in this run.
    if (auto rights = mg::ai::sendrights::checkRequest(req.material); !rights.ok())
        return mg::ai::failedResponse(*top_, mg::ai::makeFailure(mg::ai::FailureKind::ConsentRequired, rights.error().code, rights.error().message));
    // MG-590: the outcome observer (studio connection status) sees the start and the typed outcome; nothing else.
    ChainOutcome outcome;
    if (outcome_) {
        outcome.entry = entry_;
        outcome.kind = kind_;
        outcome.mockAdapter = mock_;
        outcome.model = req.model.empty() ? planModel_ : req.model;
        outcome_(outcome);
    }
    QElapsedTimer t;
    t.start();
    // MG-3799: the transport runs on this thread, so the difference is what this send started (repeats included).
    const std::int64_t preparedBefore = privacy_->preparedCount();
    const std::uint64_t startedBefore = networkRequestsOfThisThread();
    auto outgoing = withCaching(req);
    if (outgoing.content.kind() == mg::ai::SongContent::Kind::Unstated) outgoing.content = statedContent_;  // MG-4338
    if (!outgoing.lastCheck) outgoing.lastCheck = statedLastCheck_;  // MG-4883
    auto r = top_->send(outgoing);
    mg::ai::SendObservation seen;
    seen.route = cliCfg_ ? mg::ai::SendRoute::ClaudeCode : localCfg_ ? mg::ai::SendRoute::LocalServer : mg::ai::SendRoute::ClaudeApi;
    seen.model = req.model.empty() ? planModel_ : req.model;
    seen.prepared = privacy_->preparedCount() > preparedBefore;
    if (seen.prepared) {
        seen.replacements = privacy_->lastReport().total();
    } else {
        seen.tooLong = !r.ok && r.failure.code == mg::ai::kPrivacyTextTooLong;  // MG-4314: refused whole, never cut
    }
    if (localCfg_) seen.bind = endpointIsLoopback(localCfg_->baseUrl) ? mg::ai::BindCheck::ThisComputer : mg::ai::BindCheck::NotThisComputer;
    seen.networkRequests = networkRequestsOfThisThread() - startedBefore;
    sendReport_->add(seen);
    if (cancelSeen_.exchange(false)) top_->resetCancel();  // MG-832: the cancel stopped this request only
    lastWallMs_ = std::max<qint64>(0, t.elapsed() - r.credentialReadMs);  // MG-1356: the key lookup is not provider time
    if (outcome_) {
        outcome.finished = true;
        outcome.ok = r.ok;
        if (r.ok && !r.model.empty()) outcome.model = r.model;
        if (!r.ok) outcome.failure = r.failure;
        outcome.unsettled = unsettledAttempt();
        outcome_(outcome);
    }
    return r;
}

mg::ai::ProviderResponse ProviderChain::complete(const std::string& system, const std::string& user) {
    mg::ai::StructuredRequest req;
    req.model = planModel_;
    req.system = system;
    req.turns = {{"user", user, {}, {}}};
    req.maxTokens = planMaxTokens_ > 0 ? planMaxTokens_ : 1;
    req.reasoning = planReasoning_;
    const auto r = send(req);
    mg::ai::ProviderResponse out;
    out.ok = r.ok;
    out.text = r.text;
    out.model = r.ok ? r.model : planModel_;
    out.error = r.ok ? std::string() : mg::ai::describeFailure(r.failure);
    out.sent = r.ok || !mg::ai::failedBeforeSending(r.failure);  // MG-4051: a local refusal left nothing on the wire
    if (mg::ai::endsPlanWithoutFallback(r.failure.code)) {  // MG-4883, MG-4707
        out.locked = r.failure.message;
        out.lockedCode = r.failure.code;
    }
    return out;
}

const mg::ai::BudgetLedger& ProviderChain::budgetLedger() const { return budget_->ledger(); }

PayloadPreview ProviderChain::previewPayload(const mg::ai::StructuredRequest& req) const {
    if (cliCfg_) {  // MG-1208: no HTTP body; the command line is hashed into the cell record instead
        PayloadPreview p;
        p.destination = QStringLiteral("Claude Code CLI on this computer (it contacts Anthropic itself)");
        p.leavesComputer = true;
        p.provider = QStringLiteral("claude-code-cli");
        p.model = cliCfg_->model;
        p.decision.allowed = true;
        p.decision.code = QStringLiteral("cli.local_program");
        p.decision.reason = QStringLiteral("runs the Claude Code program; the request text goes on its standard input");
        (void)req;
        return p;
    }
    return claudeCfg_ ? previewClaudePayload(*claudeCfg_, withCaching(req), policy_) : previewCompatiblePayload(*localCfg_, req, policy_);
}

qint64 ProviderChain::adapterElapsedMs() const {
    if (auto* c = dynamic_cast<const OpenAiCompatibleProvider*>(adapter_)) return c->last().elapsedMs;
    return lastWallMs_;
}

// ---------------- ProviderFactory ----------------
void ProviderFactory::setAdapterBuilder(AdapterBuilder b) {
    std::lock_guard lock(m_);
    builder_ = std::move(b);
}
void ProviderFactory::setObserver(std::function<void(const ChainRecord&)> o) {
    std::lock_guard lock(m_);
    observer_ = std::move(o);
}
void ProviderFactory::setOutcomeObserver(ChainOutcomeObserver o) {
    std::lock_guard lock(m_);
    outcomeObserver_ = std::move(o);
}
void ProviderFactory::clearPinStops() {
    std::lock_guard<std::mutex> lock(m_);
    for (auto& [pin, stop] : pinStops_) stop->store(mg::ai::PinStopReason::None);
}

void ProviderFactory::setCallIdentityLog(std::shared_ptr<mg::ai::CallIdentityLog> log) {
    std::lock_guard lock(m_);
    identityLog_ = std::move(log);
}

namespace {
// MG-1228: what each route puts on the wire. The local route sends temperature and top_p from its settings; the Claude
// API route sends neither. No route knows its server's weights or runtime, so those fields say so.
mg::ai::CallIdentityResolver identityResolverFor(const ProviderChainOptions& o, std::string configuredModel) {
    const mg::ai::SamplerSettings sampler =
        o.local ? mg::ai::compatibleSampler(o.local->temperature, o.local->topP) : mg::ai::claudeSampler();
    // MG-1693: the local route records the context length its settings hold (detected from the loaded model or typed).
    const mg::ai::RuntimeIdentity runtime = o.local ? mg::ai::localRuntime(o.local->contextTokens) : mg::ai::cloudRuntime();
    const bool cli = o.claudeCli.has_value();
    const int cliLimit = cli ? o.claudeCli->maxTokens : 0;
    return [=](std::int64_t call, const ModelProvider& p, const mg::ai::StructuredRequest& req) {
        auto r = mg::ai::resolveCallIdentity(call, p, req, sampler, runtime);
        if (r.model.empty()) r.model = configuredModel;  // the adapters fall back to the configured model
        if (cli)  // the CLI gets the smaller of the configured and the requested limit, or none
            r.maxTokens = cliLimit <= 0 ? mg::ai::SamplerField::providerDefault()
                                        : mg::ai::SamplerField::sent(req.maxTokens > 0 ? std::min(cliLimit, req.maxTokens) : cliLimit);
        return r;
    };
}
}  // namespace

Result<std::unique_ptr<ProviderChain>> ProviderFactory::build(ProviderChainOptions o) const {
    using namespace mg::ai;
    if (int(o.claude.has_value()) + int(o.local.has_value()) + int(o.claudeCli.has_value()) != 1)
        return fail("factory.adapter_config", "exactly one adapter configuration (Claude, local or Claude Code CLI) is required");
    // MG-1208 (owner Q2): the CLI backend serves experiment lanes started with --backend cli; MG-3588 (owner amendment
    // 2026-12-13): also the studio's opt-in, announced route (studio_claude_cli). Every other entry point is refused.
    if (o.claudeCli && o.entry != ProviderEntryPoint::ExperimentCli && o.entry != ProviderEntryPoint::Test &&
        o.entry != ProviderEntryPoint::StudioClaudeCli)
        return fail("factory.cli_entry",
                    "the Claude Code CLI backend is only for experiment lanes (experiment_cli) and the studio's Claude Code route "
                    "(studio_claude_cli); nothing was built");
    if (o.claudeCli && (o.keyRing || o.accounts || o.payloadApproval))
        return fail("factory.cli_options", "key ring, key-file accounts and payload approval belong to the API path and cannot be used with the CLI backend");
    if ((o.consentStore == nullptr) != !o.consentRequest.has_value())
        return fail("factory.consent_incomplete", "a consent gate needs both the consent store and the consent request");
    // MG-2334: the consent names the address the provider will use; the transport then sends only there.
    if (o.consentStore && o.local) {
        if (!sameOrigin(o.consentRequest->destination, o.local->baseUrl))
            return fail("factory.consent_destination_mismatch",
                        "the consent was asked for another address than the provider would use; nothing was built");
        if (o.local->checkedOrigin.isEmpty()) o.local->checkedOrigin = o.consentRequest->destination;
    }
    if (o.accounts && o.local)
        return fail("factory.accounts_local", "key-file account failover applies to Claude only");
    if (o.keyRing && o.local) return fail("factory.key_ring_local", "the multi-key Claude key ring applies to Claude only");
    if (o.keyRing && o.accounts)
        return fail("factory.key_ring_with_accounts", "the key ring and key-file account failover cannot be combined; use one key source");
    if (o.persistentBudget && !o.persistentBudget->port)
        return fail("factory.persistent_budget", "a workspace provider budget binding needs its ledger port");
    if (o.persistentAudit && !o.persistentAudit->port)
        return fail("factory.persistent_audit", "a workspace audit binding needs its audit port");
    BudgetLimits limits;
    if (o.budget) {
        limits = *o.budget;
    } else {
        limits.maxRateLimitRetries = 0;  // no entry point gains automatic retries from the shared pipeline
    }
    // MG-494: one retry owner. Under the MG-372 durable policy the in-memory loop never retries (no doubled retries).
    if (o.retryOwner == RetryOwner::DurablePolicy) {
        if (limits.maxRateLimitRetries > 0)
            return fail("factory.retry_owner",
                        "the durable retry policy owns retries for this chain; in-pipeline automatic retries cannot be enabled as well");
        limits.maxRateLimitRetries = 0;
    }
    if (auto v = validateLimits(limits); !v) return v.error();
    const IsolationLimits isolation = o.isolation ? *o.isolation : IsolationLimits{};
    if (auto v = validateIsolationLimits(isolation); !v) return v.error();

    AdapterBuilder builder;
    ChainOutcomeObserver outcomeObserver;  // MG-590
    std::shared_ptr<CallIdentityLog> identityLog;  // MG-1228
    {
        std::lock_guard lock(m_);
        builder = builder_;
        outcomeObserver = outcomeObserver_;
        identityLog = identityLog_;
    }
    // MG-487: the payload binding is checked by the adapter itself, immediately before transmission.
    if (o.payloadApproval) {
        if (o.claude) o.claude->payloadGate = payloadGateFor(o.payloadApproval);
        else if (o.local) o.local->payloadGate = payloadGateFor(o.payloadApproval);
    }
    // MG-2335: the live network settings source reaches the adapter's transport.
    if (o.liveNetwork) {
        if (o.claude && !o.claude->liveNetwork) o.claude->liveNetwork = o.liveNetwork;
        else if (o.local && !o.local->liveNetwork) o.local->liveNetwork = o.liveNetwork;
    }
    AdapterSpec spec;
    spec.kind = o.local ? ProviderKind::LocalCompatible : ProviderKind::Claude;
    spec.claude = o.claude ? &*o.claude : nullptr;
    spec.local = o.local ? &*o.local : nullptr;
    spec.claudeCli = o.claudeCli ? &*o.claudeCli : nullptr;
    // Construction performs no I/O: the adapters only store their configuration.
    std::unique_ptr<ModelProvider> adapter = builder ? builder(spec) : realAdapter(spec);
    if (!adapter) return fail("factory.adapter_null", "the adapter builder returned no adapter");

    // MG-171/MG-486: one rule decides whether consent is required: the adapter's capabilities or, independently of the
    // adapter (a substituted adapter cannot weaken it), mg::ai::consentRequired under the configured consent policy.
    // Status checks get no exemption. A required consent needs a gate or an embedded consent check.
    const bool embedded = o.claude ? static_cast<bool>(o.claude->consent)
                          : o.local ? static_cast<bool>(o.local->consent)
                                    : static_cast<bool>(o.claudeCli->consent);
    const bool remote = o.local ? !endpointIsLoopback(o.local->baseUrl) : true;
    const mg::ai::ConsentPolicy consentPolicy = o.local ? o.local->consentPolicy : mg::ai::ConsentPolicy{};
    const bool consentRequired =
        adapter->capabilities().requiresConsent || mg::ai::consentRequired(spec.kind, remote, consentPolicy, actionFor(o.entry));
    if (consentRequired && !o.consentStore && !embedded)
        return fail("factory.consent_missing",
                    "this provider needs network consent for its destination and model, and no consent source was supplied; nothing was sent");

    std::unique_ptr<ProviderChain> chain(new ProviderChain());
    chain->entry_ = o.entry;
    if (o.claude) {
        chain->planModel_ = o.claude->model.toStdString();
        chain->planMaxTokens_ = o.claude->maxTokens;
    } else if (o.local) {
        chain->planModel_ = o.local->model.toStdString();
        chain->planMaxTokens_ = o.local->maxTokens;
        if (o.entry == ProviderEntryPoint::StudioComposeLocal && !remote) chain->planReasoning_ = mg::orch::kDefaultPlanReasoning;
    } else {
        chain->planModel_ = o.claudeCli->model.toStdString();
        chain->planMaxTokens_ = o.claudeCli->maxTokens;
    }
    const bool mockAdapter = adapter->isMock();
    chain->outcome_ = std::move(outcomeObserver);  // MG-590: reported around every send; no layer
    chain->kind_ = spec.kind;
    chain->mock_ = mockAdapter;
    std::vector<std::string> inner{"adapter"};  // innermost first while building
    ModelProvider* cur = adapter.get();
    chain->adapter_ = cur;
    chain->owned_.push_back(std::move(adapter));
    auto push = [&](std::unique_ptr<ModelProvider> layer, const char* name) {
        cur = layer.get();
        chain->owned_.push_back(std::move(layer));
        inner.push_back(name);
    };
    if (identityLog) {
        chain->identityLog_ = identityLog;
        push(std::make_unique<IdentityRecordingProvider>(*cur, *identityLog, identityResolverFor(o, chain->planModel_)), "call_identity");
    }
    // MG-4338: asked again directly before each attempt, because a retry can wait for minutes and a mark can come meanwhile.
    push(std::make_unique<PrivateGateProvider>(*cur, true), "private_check");
    if (o.innerGuard) {
        auto g = o.innerGuard(*cur);
        if (!g) return fail("factory.adapter_null", "the inner guard returned no provider");
        push(std::move(g), "inner_guard");
    }
    if (o.accounts) push(std::make_unique<AccountFailoverProvider>(*cur, *o.accounts, o.accountNotices), "account_failover");
    if (o.keyRing) push(std::make_unique<mg::ai::KeyRolloverProvider>(*cur, *o.keyRing, o.prices), "key_ring");  // MG-871
    if (o.consentStore) push(std::make_unique<ConsentGatedProvider>(*cur, *o.consentStore, *o.consentRequest, consentRequired), "consent_gate");
    // MG-4379: a limit that was lost stops every request that can cost money, also with a mock adapter in its place. A model
    // on this computer and the Claude Code subscription are not paid per request and go on.
    const bool paidDestination = o.claude ? !endpointIsLoopback(o.claude->baseUrl) : o.local ? remote : false;
    // MG-4969: a paid address names the model of each answer. Without the name, the budget layers keep the worst case booked.
    const bool pinnedRun = o.claude && !o.claude->pinnedModel.isEmpty() && o.claude->pinnedModel == o.claude->model;
    const bool namesModel = pinnedRun || ((o.claude || paidDestination) && !mockAdapter);
    mg::ws::PersistentBudgetProvider* persistentBudgetLayer = nullptr;
    if (o.persistentBudget) {
        mg::ws::BudgetBinding binding{o.persistentBudget->sessionLabel, o.persistentBudget->role, o.persistentBudget->providerProfile,
                                      chain->planModel_};
        if (paidDestination) {  // MG-4650
            binding.span = o.persistentBudget->span;
            binding.countFrom = o.persistentBudget->countFrom;  // FR-014: read again for every reservation
        }
        chain->persistentPort_ = o.persistentBudget->port;
        auto layer = std::make_unique<mg::ws::PersistentBudgetProvider>(*cur, *chain->persistentPort_, std::move(binding), o.prices);
        layer->expectNamedModel(namesModel);
        persistentBudgetLayer = layer.get();
        chain->persistentBudget_ = layer.get();
        push(std::move(layer), "persistent_budget");
    }
    if (o.failoverPolicy) {
        chain->pausePort_ = o.failoverPolicy->port;
        mg::ws::FailoverPolicyProvider::AttemptSource attempts;
        if (persistentBudgetLayer) attempts = [persistentBudgetLayer] { return persistentBudgetLayer->lastAttempt(); };
        mg::ws::FailoverPolicyProvider::KeyFileActive keyFile;
        if (o.accounts) {
            std::weak_ptr<AccountPool> pool = o.accounts;
            keyFile = [pool] {
                auto p = pool.lock();
                return p && p->activeIndex() >= 0;
            };
        }
        push(std::make_unique<mg::ws::FailoverPolicyProvider>(*cur, chain->pausePort_.get(), std::move(attempts), std::move(keyFile)),
             "failover_policy");
    }
    {
        if (!paidDestination) {
            limits.unconfirmed.clear();
            limits.songReadOnly.clear();  // MG-4650 (ruling 483): a model on this computer and Claude Code are not touched
        }
        auto b = std::make_unique<BudgetedProvider>(*cur, limits, std::move(o.prices), std::move(o.approver));
        b->setDefaultModel(chain->planModel_);
        b->expectNamedModel(namesModel);
        if (o.spendCount) b->shareCount(std::move(o.spendCount));  // MG-4354
        if (paidDestination && o.songReadOnlyNow) b->setSongReadOnlyNow(std::move(o.songReadOnlyNow));  // MG-4650 (finding 12)
        // RP-179 C12-R1: a real adapter at a non-loopback destination is billable; without a price it needs the
        // person's recorded approval (budget.price_missing otherwise, nothing sent).
        // MG-1208 (owner Q3): the CLI backend runs on the person's Claude Code subscription; not billable per token.
        b->setUnpricedAdmission({paidDestination && !mockAdapter, o.unpricedApproved});
        if (limits.paceFromHeaders) {  // MG-1369: every connection for the same address, key and model follows the same readings
            static const auto book = std::make_shared<mg::ai::RateLimitBook>();
            const ConsentCheck consent = o.claude && o.claude->consent ? o.claude->consent
                                         : o.local && o.local->consent ? o.local->consent
                                         : o.consentStore              ? consentCheckFor(*o.consentStore, *o.consentRequest)
                                                                       : ConsentCheck();
            const QString address = o.claude ? o.claude->baseUrl : o.local ? o.local->baseUrl : QString();
            const CredentialSource key = o.claude ? o.claude->credential : o.local ? o.local->apiToken : CredentialSource();
            const QString fixed = o.claude ? o.claude->model : QString();
            b->shareRateLimits(book, [=](const std::string& model) {
                // The key is read only when the request may be sent (MG-171). Claude Code has no address here and names no limits.
                if (address.isEmpty() || (consentRequired && !(consent && consent()))) return std::string();
                const auto read = key ? key() : std::nullopt;
                return rateLimitPlace(address, read.value_or(QString()), fixed.isEmpty() ? QString::fromStdString(model) : fixed);
            });
        }
        if (o.accountLabel) b->setAccountLabel(std::move(o.accountLabel));
        if (o.spendRecorder) b->setSpendRecorder(std::move(o.spendRecorder));  // MG-1337
        RetryPolicy retry = rateLimitOnlyPolicy(limits.maxRateLimitRetries, limits.maxRetryWaitMs);
        if (o.retryOwner == RetryOwner::DurablePolicy) {  // MG-177 loop disabled: one call per send
            retry.retryOn.clear();
            retry.maxRetries = 0;
        }
        retry.holdNextAfterRateLimit = o.holdNextAfterRateLimit;  // MG-4822: repeats nothing, whoever owns the retries
        b->setRetryPolicy(retry);
        chain->retryOwner_ = o.retryOwner;
        chain->budget_ = b.get();
        push(std::move(b), "budget");
    }
    const PrivacyPolicy policy = o.privacy ? *o.privacy : defaultPrivacyPolicy();
    chain->policy_ = policy;
    chain->claudeCfg_ = o.claude;
    chain->localCfg_ = o.local;
    chain->cliCfg_ = o.claudeCli;
    auto privacyLayer = std::make_unique<PrivacyFilteredProvider>(*cur, policy);
    chain->privacy_ = privacyLayer.get();
    chain->sendReport_ = sendReport_;
    push(std::move(privacyLayer), "privacy");
    push(std::make_unique<PrivateGateProvider>(*cur), "private_gate");  // MG-4338: before consent, cost and network
    // MG-4612: validation sits inside the record layers (persistent audit and audit), so a denied answer is recorded as the denial
    // and no kept transcript holds its text; the budget and every other layer stay below it.
    push(std::make_unique<ValidatingProvider>(*cur, isolation), "validation");
    if (o.persistentAudit) {
        chain->auditPort_ = o.persistentAudit->port;
        mg::ws::PersistentAuditProvider::AttemptSource attempts;
        if (persistentBudgetLayer) attempts = [persistentBudgetLayer] { return persistentBudgetLayer->lastAttempt(); };
        auto layer = std::make_unique<mg::ws::PersistentAuditProvider>(
            *cur, *chain->auditPort_,
            mg::ws::AuditBinding{o.persistentAudit->sessionLabel, o.persistentAudit->role, o.persistentAudit->providerProfile},
            std::move(attempts));
        if (o.persistentAudit->onRecorded)  // MG-4207
            layer->setRecordedHook([cb = o.persistentAudit->onRecorded, policy](std::int64_t seq, const StructuredRequest& req,
                                                                               const StructuredResponse& resp) { cb(seq, req, resp, policy); });
        chain->persistentAudit_ = layer.get();
        push(std::move(layer), "persistent_audit");
    }
    if (o.audit) {
        chain->audit_ = o.audit;
    } else {
        chain->ownAudit_ = std::make_unique<SessionAudit>();
        chain->ownAudit_->sessionId = entryPointName(o.entry);
        chain->audit_ = chain->ownAudit_.get();
    }
    chain->audit_->transcriptIncluded = chain->audit_->transcriptIncluded || o.auditTranscript;
    // MG-2357: the run setup records what this chain enforces and sends, not what a caller says about it.
    chain->audit_->declaredBudget = limits;
    // MG-1329: a chain for the pinned model is a pinned run: the audit layer keeps only answers that name that model.
    if (pinnedRun) {
        auto& sel = chain->audit_->modelSelection;
        sel.selection = mg::ai::SelectionReason::Pinned;
        sel.model = sel.pinnedModel = o.claude->pinnedModel.toStdString();
        std::lock_guard<std::mutex> lock(m_);
        auto& stop = pinStops_[sel.pinnedModel];
        if (!stop) stop = std::make_shared<mg::ai::PinStop>(mg::ai::PinStopReason::None);
        chain->audit_->pinStop = stop;
    }
    chain->audit_->declaredTemperature = o.local ? std::optional<double>(o.local->temperature) : std::nullopt;
    push(std::make_unique<RecordingProvider>(*cur, *chain->audit_, o.auditTranscript, policy), "audit");
    chain->top_ = cur;
    chain->layers_.assign(inner.rbegin(), inner.rend());

    ChainRecord rec;
    rec.entry = o.entry;
    rec.kind = spec.kind;
    rec.layers = chain->layers_;
    rec.mockAdapter = mockAdapter;
    rec.consentRequired = consentRequired;
    rec.payloadBound = static_cast<bool>(o.payloadApproval);
    rec.retryOwner = retryOwnerName(o.retryOwner);
    rec.consentSource = !consentRequired ? "none" : o.consentStore ? "gate" : "embedded";
    {
        std::lock_guard lock(m_);
        if (observer_) observer_(rec);
    }
    return Result<std::unique_ptr<ProviderChain>>(std::move(chain));
}

std::string chainProfileText(const ProviderChainOptions& o) {
    const auto kind = o.claude ? mg::ai::ProviderKind::Claude : mg::ai::ProviderKind::LocalCompatible;
    const std::string name = mg::ai::providerKindName(kind);
    const QString url = o.claude ? o.claude->baseUrl : o.local ? o.local->baseUrl : QString();
    const QString model = o.claude ? o.claude->model : o.local ? o.local->model : QString();
    if (model.trimmed().isEmpty()) return name;
    const auto origin = mg::ai::canonicalOrigin(url.toStdString());
    if (!origin.ok()) return name;
    return name + ":" + mg::ai::deriveProfileId(kind, origin.value(), model.trimmed().toStdString());
}

}  // namespace mg::qt
