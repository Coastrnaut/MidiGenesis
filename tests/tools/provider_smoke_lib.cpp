// MG-181 real provider smoke (see provider_smoke_lib.h).
#include "provider_smoke_lib.h"
#include "real_validation.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QTemporaryDir>
#include <functional>
#include <memory>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/audit.h"
#include "midigenesis/ai/authorization.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/qt/auditstore.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/keyfile.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"

namespace mgsmoke {

namespace {

using mg::Result;
using mg::Status;

// MG-482: the smoke tool's provider chains come from the shared factory like every studio path.
mg::qt::ProviderFactory& smokeFactory() {
    static mg::qt::ProviderFactory f;
    return f;
}
using mg::ai::FailureKind;

QString q(const std::string& s) { return QString::fromStdString(s); }
QString sha256(const QByteArray& b) { return QString::fromLatin1(QCryptographicHash::hash(b, QCryptographicHash::Sha256).toHex()); }

// Never consulted: the smoke uses the key-file account only (no silent fallback to another key source).
class NoCredentialStore : public mg::qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return Result<bool>::fail("cred.disabled", "not used by the smoke"); }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "none"; }
};

// Text redaction for anything that might echo provider error text: keys, key-like tokens and e-mail addresses.
struct Redactor {
    mg::ai::PrivacyPolicy policy;
    QString operator()(const QString& text) const { return q(mg::ai::redactText(text.toStdString(), policy)); }
};

// Records every plan request: payload preview hash (MG-179), wall time, ids, usage and stop reason. The answer is
// hashed, never stored; reasoning text never reaches this layer (the adapters ignore it).
class SmokeRecorder : public mg::ai::ModelProvider {
public:
    using Preview = std::function<mg::qt::PayloadPreview(const mg::ai::StructuredRequest&)>;
    SmokeRecorder(mg::ai::ModelProvider& inner, Preview preview, Redactor redact, std::function<bool(const QString&)> modelApproved)
        : inner_(inner), preview_(std::move(preview)), redact_(std::move(redact)), approved_(std::move(modelApproved)) {}
    std::string name() const override { return inner_.name(); }
    bool isMock() const override { return inner_.isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return inner_.capabilities(); }
    void cancel() override { inner_.cancel(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override {
        SendRecord s;
        s.index = static_cast<int>(sends.size()) + 1;
        const auto pv = preview_(req);
        s.payloadSha256 = sha256(pv.body);
        s.payloadBytes = pv.body.size();
        s.redactions = pv.report.total();
        QElapsedTimer t;
        t.start();
        auto r = inner_.send(req);
        s.wallMs = t.elapsed();
        s.ok = r.ok;
        s.responseModel = q(r.model);
        s.responseModelApproved = !s.responseModel.isEmpty() && approved_(s.responseModel);
        s.requestId = redact_(q(r.requestId));
        s.stopReasonRaw = q(r.stopReasonRaw);
        s.stopReason = q(mg::ai::stopReasonName(r.stopReason));
        s.usageReported = r.usage.reported;
        s.inputTokens = r.usage.inputTokens;
        s.outputTokens = r.usage.outputTokens;
        s.cacheCreationTokens = r.usage.cacheCreationInputTokens;
        s.cacheReadTokens = r.usage.cacheReadInputTokens;
        s.reasoningTokens = r.usage.reasoningTokens;
        // A zero cannot be told apart from an absent count (the Claude Messages API reports no separate reasoning count).
        s.reasoningReported = r.usage.reasoningTokens > 0;
        if (!r.ok) {
            s.failureKind = q(mg::ai::failureKindName(r.failure.kind));
            s.failureCode = redact_(q(r.failure.code));
            s.failureStatus = r.failure.httpStatus;
            s.failure = redact_(q(mg::ai::describeFailure(r.failure)));
        } else {
            const QByteArray content = QByteArray::fromStdString(r.text);
            s.contentSha256 = sha256(content);
            s.contentBytes = content.size();
        }
        const auto cost = mg::ai::estimateCost(r.usage, prices, r.model);
        s.cost = cost.known ? q(mg::ai::formatCost(cost)) : QString("price not configured");
        sends.push_back(s);
        return r;
    }
    std::vector<SendRecord> sends;
    mg::ai::PriceTable prices;  // empty: the owner has not entered prices

private:
    mg::ai::ModelProvider& inner_;
    Preview preview_;
    Redactor redact_;
    std::function<bool(const QString&)> approved_;
};

Status writeBytes(const QString& path, const QByteArray& bytes) {
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return Status::fail("smoke.io", "cannot write " + QFileInfo(path).fileName().toStdString());
    f.write(bytes);
    if (!f.commit()) return Status::fail("smoke.io", "cannot commit " + QFileInfo(path).fileName().toStdString());
    return mg::okStatus();
}

bool containsSecret(const QByteArray& bytes, const QStringList& secrets) {
    for (const auto& s : secrets)
        if (s.size() >= 6 && bytes.contains(s.toUtf8())) return true;
    return bytes.contains("sk-ant-");
}

// Shared tail of both provider sections: structured plan through the recorder, then composition and audit.
void runPlan(ProviderSection& sec, SmokeRecorder& rec, mg::ai::SessionAudit& audit, const mghybrid::Brief& b, const QString& armName,
             const QString& runDir, const QStringList& secrets, const Redactor& redact) {
    mg::ai::StructuredOptions opts;
    opts.maxAttempts = kMaxPlanRequests;
    mg::ai::FallbackReport rep;
    auto plan = mg::ai::planWithStructuredFallback(&rec, b.text.toStdString(), b.seed, &rep, opts);
    sec.sends = rec.sends;
    sec.attempts = rep.retries.attempts;
    sec.repairNeeded = rep.retries.attempts > 1;
    for (const auto& f : rep.retries.failures) sec.attemptFailures << redact(q(f));
    for (const auto& s : sec.sends) {
        sec.totalInputTokens += s.inputTokens;
        sec.totalOutputTokens += s.outputTokens;
        sec.totalCacheCreationTokens += s.cacheCreationTokens;
        sec.totalCacheReadTokens += s.cacheReadTokens;
        sec.totalReasoningTokens += s.reasoningTokens;
    }
    sec.cost = "price not configured";
    if (!plan) {
        sec.outcome = "cancelled";
        sec.fallbackReason = redact(q(plan.error().code + ": " + plan.error().message));
        return;
    }
    sec.outcome = rep.usedProvider ? "accepted" : "fallback";
    if (!rep.usedProvider) sec.fallbackReason = redact(q(rep.note));
    sec.arm = mghybrid::composeArm(armName, plan.value(), b, runDir);
    sec.arm.accepted = rep.usedProvider;
    sec.arm.note = redact(q(rep.note));
    sec.outputValidated = rep.usedProvider && sec.arm.error.isEmpty() && sec.arm.notes > 0 && !sec.arm.midiSha256.isEmpty();

    // MG-180: offline replay of the recorded answers must reproduce the accepted score byte-for-byte.
    if (rep.usedProvider) {
        mg::ai::markAccepted(audit, sec.arm.midiSha256.toStdString());
        mg::ai::ReplayProvider replay(audit);
        mg::ai::FallbackReport rrep;
        auto rplan = mg::ai::planWithStructuredFallback(&replay, b.text.toStdString(), b.seed, &rrep, opts);
        sec.replayChecked = true;
        if (rplan && rrep.usedProvider) {
            const auto arm = mghybrid::composeArm(armName + "-replay", rplan.value(), b, QString());
            sec.replayReproduced = arm.midiSha256 == sec.arm.midiSha256;
            sec.replayNote = sec.replayReproduced ? "offline replay of the recorded answers reproduced the MIDI byte-for-byte"
                                                  : "offline replay produced a different MIDI";
        } else {
            sec.replayNote = "offline replay did not reach an accepted plan: " + redact(q(rrep.note));
        }
    }
    // Plain audit without transcript into the evidence (hashes, ids, usage, stop reasons; no prompt text).
    mg::ai::SessionAudit plain = audit;
    plain.transcriptIncluded = false;
    for (auto& r : plain.records) r.transcript.reset();
    sec.auditRecords = static_cast<int>(plain.records.size());
    auto bytes = mg::qt::encodeAuditFile(plain, false);
    if (bytes && !containsSecret(bytes.value(), secrets)) {
        sec.auditFile = sec.provider + "-audit.mgaudit";
        if (writeBytes(QDir(runDir).filePath(sec.auditFile), bytes.value())) sec.auditSha256 = sha256(bytes.value());
        else sec.auditFile.clear();
    }
}

mg::ai::SessionAudit newAudit(const QString& id) {
    mg::ai::SessionAudit a;
    a.sessionId = id.toStdString();
    a.appVersion = "provider_smoke";
    a.createdUtc = QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toStdString();
    return a;
}

// MG-4538: the record this run was started with (checkApproval has accepted it), never an older approval.
QString approvalLine(const SmokeConfig& cfg) {
    QFile f(cfg.authorizationFile);
    const QByteArray bytes = f.open(QIODevice::ReadOnly) ? f.read(static_cast<qint64>(mg::ai::kAuthMaxBytes) + 1) : QByteArray();
    const auto rec = mg::ai::parseAuthorization(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    return rec ? "Approval record: " + QString::fromStdString(rec.value().authorizationId) : QString("Approval record: no longer readable");
}

void runClaudeSection(const SmokeConfig& cfg, const QString& usedMarker, const QString& runDir, ProviderSection& sec, QStringList& secrets) {
    sec.provider = "claude";
    sec.run = true;
    sec.endpoint = cfg.claudeBase;
    // Approved-remote mode with only the official host allowlisted (loopback mocks are admitted by the policy too).
    const auto net = claudeNetworkSettings();
    sec.networkMode = mg::qt::networkModeName(net.mode);
    sec.account = "account 1";
    sec.approvals = {approvalLine(cfg),
                     "Scope: first key-file account, Claude Opus 5.5, one plan request plus at most one repair turn, 2048 output tokens per "
                     "turn, one model listing; nothing else to the Claude API host"};
    sec.maxOutputTokens = cfg.claudeMaxOutputTokens;
    sec.effort = cfg.claudeEffort;
    sec.timeoutMs = cfg.claudeTimeoutSeconds * 1000;
    sec.outcome = "not-run";

    // Key file: only through the app's loader; account 1 only; keys are registered for redaction and never stored.
    auto kf = mg::qt::loadKeyFile(cfg.keyFilePath);
    if (!kf) {
        sec.status = "blocked";
        sec.blockedReason = "key file: " + q(kf.error().code);
        return;
    }
    auto accounts = kf.value().accounts;
    for (const auto& a : accounts) {
        mg::ai::registerSessionSecret(a.key);
        secrets << q(a.key) << q(a.email);
    }
    if (accounts.empty()) {
        QStringList codes;
        for (const auto& i : kf.value().issues) codes << q(i.code);
        sec.status = "blocked";
        sec.blockedReason = "key file has no usable account" + (codes.isEmpty() ? QString() : " (" + codes.join(", ") + ")");
        return;
    }
    // MG-4538: the tool books no spend, so an approval is good for one start. The marker is made before the first request, and
    // without it nothing is sent.
    QFile used(usedMarker);
    if (!used.open(QIODevice::WriteOnly | QIODevice::NewOnly) || used.write(QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toUtf8() + '\n') < 0 ||
        !used.flush()) {
        sec.status = "blocked";
        sec.blockedReason = "auth.used_folder: the approval could not be marked as used; nothing was sent";
        return;
    }
    Redactor redact;
    for (const auto& s : secrets) redact.policy.secrets.push_back(s.toStdString());
    auto pool = std::make_shared<mg::ai::AccountPool>();
    pool->setAccounts(std::move(accounts));
    pool->selectIndex(0);
    auto credential = mg::qt::makeAccountCredentialSource(pool, std::make_shared<NoCredentialStore>(), mg::qt::CredentialPolicy{});

    ScopeGuard guard;
    std::atomic<bool> cancel{false};
    {
        auto key = credential();
        const ModelListing ml = listClaudeModels(cfg.claudeBase, net, key ? *key : QString(), guard, cancel);
        if (key) key->fill(QChar('x'));
        sec.listingAttempted = ml.attempted;
        sec.listingOk = ml.ok;
        sec.listingStatus = ml.status;
        sec.listingRequestId = redact(ml.requestId);
        sec.listingHasMore = ml.hasMore;
        sec.listingMs = ml.elapsedMs;
        sec.listedIds = ml.ids;
        sec.listingFailure = redact(ml.failure);
        sec.listingsSent = ml.attempted ? 1 : 0;
        if (!ml.ok) {
            sec.status = "blocked";
            sec.blockedReason = "model listing failed: " + redact(ml.failure);
            guard.close();
            return;
        }
    }
    // MG-4538: exactly the model of the approval record; a dated snapshot of it needs a record of its own.
    const QString model = sec.listedIds.contains(cfg.claudeModel) ? cfg.claudeModel : QString();
    if (model.isEmpty()) {
        sec.status = "blocked";
        sec.blockedReason = QString("the approved model (%1) is not listed by the provider; no other model is substituted").arg(kApprovedClaudeModel);
        guard.close();
        return;
    }
    sec.model = model;

    // Provider settings (MG-172), consent (MG-171) for exactly this destination, provider and model, this session only.
    mg::qt::ProviderSettings ps;
    ps.provider = mg::qt::ProviderChoice::Claude;
    ps.claudeModel = model;
    ps.claudeEndpoint = cfg.claudeBase;
    ps.limits.maxOutputTokens = cfg.claudeMaxOutputTokens;
    ps.limits.timeoutSeconds = cfg.claudeTimeoutSeconds;
    ps.limits.maxRequestsPerSession = kMaxPlanRequests;
    QTemporaryDir consentDir;
    mg::qt::ConsentStore consent(consentDir.isValid() ? consentDir.filePath("consent.ini") : QString());
    const auto consentRequest = mg::qt::consentRequestFor(ps);
    consent.grant(consentRequest, mg::qt::ConsentScope::Session);
    auto cc = mg::qt::claudeConfigFrom(ps, net, credential, mg::qt::consentCheckFor(consent, consentRequest));
    cc.baseUrl = cfg.claudeBase;
    cc.maxTokens = cfg.claudeMaxOutputTokens;
    cc.effort = cfg.claudeEffort;
    cc.stream = false;

    // Chain (MG-482 shared factory), outermost first: recorder -> validation -> audit (MG-180) -> privacy (MG-179) ->
    // budget (MG-176) -> consent gate (MG-171) -> scope guard -> Claude adapter (MG-168; endpoint policy MG-170 inside
    // the transport).
    mg::ai::BudgetLimits limits;
    limits.maxRequests = kMaxPlanRequests;
    limits.maxOutputTokens = static_cast<std::int64_t>(kMaxPlanRequests) * cfg.claudeMaxOutputTokens;
    limits.maxRateLimitRetries = 0;
    const auto policy = mg::qt::defaultPrivacyPolicy();
    auto audit = newAudit("mg181-claude-" + QDateTime::currentDateTimeUtc().toString("yyyyMMddHHmmss"));
    mg::qt::ProviderChainOptions o;
    o.entry = mg::qt::ProviderEntryPoint::SmokeTool;
    o.claude = cc;
    o.consentStore = &consent;
    o.consentRequest = consentRequest;
    o.privacy = policy;
    o.budget = limits;
    o.audit = &audit;
    o.auditTranscript = true;
    const int cap = cfg.claudeMaxOutputTokens;
    o.innerGuard = [&guard, cap](mg::ai::ModelProvider& adapter) -> std::unique_ptr<mg::ai::ModelProvider> {
        return std::make_unique<ScopedProvider>(adapter, guard, cap);
    };
    auto built = smokeFactory().build(std::move(o));
    if (!built) {
        sec.status = "blocked";
        sec.blockedReason = q("provider chain refused: " + built.error().message);
        return;
    }
    mg::qt::ProviderChain& chain = *built.value();
    chain.stateContent(mg::ai::SongContent::noSong());  // briefs of the plan file
    SmokeRecorder rec(
        chain, [cc, policy](const mg::ai::StructuredRequest& r) { return mg::qt::previewClaudePayload(cc, r, policy); }, redact,
        [](const QString& id) { return isApprovedClaudeModelId(id); });
    sec.status = "completed";
    runPlan(sec, rec, audit, cfg.brief, "claude", runDir, secrets, redact);
    guard.close();  // hard stop: nothing else may reach the Claude host
    sec.planRequestsSent = guard.planRequests();
    sec.scopeRefusals = guard.refusals();
    sec.budgetSummary = q(chain.budgetLedger().summary());
}

void runLocalSection(const SmokeConfig& cfg, const QString& runDir, ProviderSection& sec, const QStringList& secrets) {
    sec.provider = "local";
    sec.run = true;
    sec.endpoint = cfg.localEndpoint;
    sec.account = "none (loopback)";
    sec.approvals = {approvalLine(cfg),
                     QString("Model %1 in LM Studio, loopback only").arg(kApprovedLocalModel)};
    sec.license = "apache-2.0 (official Hugging Face model card Qwen/Qwen3.8-27B, as stated by the owner)";
    sec.maxOutputTokens = cfg.localMaxOutputTokens;
    sec.outcome = "not-run";
    mg::qt::NetworkSettings net;
    net.mode = mg::qt::NetworkMode::LocalOnly;
    sec.networkMode = mg::qt::networkModeName(net.mode);
    Redactor redact;
    for (const auto& s : secrets) redact.policy.secrets.push_back(s.toStdString());

    auto preset = mg::qt::lmStudioPreset();
    preset.baseUrl = cfg.localEndpoint;
    auto listCfg = mg::qt::configFromPreset(preset);
    listCfg.network = net;
    std::atomic<bool> cancel{false};
    const auto listing = mg::qt::listCompatibleModels(listCfg, cancel);
    sec.listingAttempted = true;
    sec.listingsSent = 1;
    sec.listingOk = listing.ok;
    sec.listingMs = listing.elapsedMs;
    for (const auto& m : listing.models) sec.listedIds << m;
    if (!listing.ok) {
        sec.listingFailure = redact(q(mg::ai::describeFailure(listing.failure)));
        sec.status = "blocked";
        sec.blockedReason = "the local server could not be listed: " + sec.listingFailure;
        return;
    }
    bool listedChat = false;
    for (const auto& m : listing.chatModels) listedChat = listedChat || m == cfg.localModel;
    if (!listedChat) {
        sec.status = "blocked";
        sec.blockedReason = QString("the approved local model (%1) is not listed as a chat model").arg(cfg.localModel);
        return;
    }
    sec.model = cfg.localModel;

    mg::qt::ProviderSettings ps;
    ps.provider = mg::qt::ProviderChoice::LocalCompatible;
    ps.localModel = cfg.localModel;
    ps.localEndpoint = cfg.localEndpoint;
    ps.limits.maxOutputTokens = cfg.localMaxOutputTokens;
    ps.limits.timeoutSeconds = std::min(cfg.localTimeoutSeconds, 600);
    ps.local.timeoutSeconds = cfg.localTimeoutSeconds;
    const auto llmCfg = mg::qt::localConfigFrom(ps, net, mg::qt::ConsentCheck{});
    sec.timeoutMs = llmCfg.timeoutMs;
    const auto policy = mg::qt::defaultPrivacyPolicy();
    auto audit = newAudit("mg181-local-" + QDateTime::currentDateTimeUtc().toString("yyyyMMddHHmmss"));
    // MG-482 shared factory: validation -> audit -> privacy -> budget (ledger only, no retries) -> adapter. A
    // non-loopback endpoint would need consent and is refused by the factory (no consent source is given).
    mg::qt::ProviderChainOptions o;
    o.entry = mg::qt::ProviderEntryPoint::SmokeTool;
    o.local = llmCfg;
    o.privacy = policy;
    o.audit = &audit;
    o.auditTranscript = true;
    auto built = smokeFactory().build(std::move(o));
    if (!built) {
        sec.status = "blocked";
        sec.blockedReason = "the endpoint would require consent; only loopback endpoints are used";
        return;
    }
    mg::qt::ProviderChain& chain = *built.value();
    chain.stateContent(mg::ai::SongContent::noSong());  // briefs of the plan file
    const QString approvedLocal = cfg.localModel;
    SmokeRecorder rec(
        chain, [llmCfg, policy](const mg::ai::StructuredRequest& r) { return mg::qt::previewCompatiblePayload(llmCfg, r, policy); }, redact,
        [approvedLocal](const QString& id) { return id == approvedLocal; });
    sec.status = "completed";
    runPlan(sec, rec, audit, cfg.brief, "local", runDir, secrets, redact);
    sec.planRequestsSent = static_cast<int>(sec.sends.size());
}

// ---- JSON ----
QJsonArray strings(const QStringList& l) { return QJsonArray::fromStringList(l); }

QJsonObject sendJson(const SendRecord& s) {
    return QJsonObject{{"index", s.index},
                       {"wall_ms", s.wallMs},
                       {"ok", s.ok},
                       {"response_model", s.responseModel},
                       {"response_model_approved", s.responseModelApproved},
                       {"request_id", s.requestId},
                       {"stop_reason_raw", s.stopReasonRaw},
                       {"stop_reason", s.stopReason},
                       {"usage_reported", s.usageReported},
                       {"input_tokens", s.inputTokens},
                       {"output_tokens", s.outputTokens},
                       {"cache_creation_input_tokens", s.cacheCreationTokens},
                       {"cache_read_input_tokens", s.cacheReadTokens},
                       {"reasoning_tokens", s.reasoningTokens},
                       {"reasoning_tokens_reported", s.reasoningReported},
                       {"failure_kind", s.failureKind},
                       {"failure_code", s.failureCode},
                       {"failure_status", s.failureStatus},
                       {"failure", s.failure},
                       {"content_sha256", s.contentSha256},
                       {"content_bytes", s.contentBytes},
                       {"payload_preview_sha256", s.payloadSha256},
                       {"payload_bytes", s.payloadBytes},
                       {"redactions", s.redactions},
                       {"cost", s.cost}};
}

QJsonObject sectionJson(const ProviderSection& p) {
    QJsonArray sends;
    for (const auto& s : p.sends) sends.append(sendJson(s));
    return QJsonObject{{"provider", p.provider},
                       {"run", p.run},
                       {"endpoint", p.endpoint},
                       {"network_mode", p.networkMode},
                       {"account", p.account},
                       {"approvals", strings(p.approvals)},
                       {"license", p.license},
                       {"listing", QJsonObject{{"attempted", p.listingAttempted},
                                               {"ok", p.listingOk},
                                               {"status", p.listingStatus},
                                               {"request_id", p.listingRequestId},
                                               {"has_more", p.listingHasMore},
                                               {"elapsed_ms", p.listingMs},
                                               {"ids", strings(p.listedIds)},
                                               {"failure", p.listingFailure}}},
                       {"model", p.model},
                       {"max_output_tokens", p.maxOutputTokens},
                       {"effort", p.effort},
                       {"timeout_ms", p.timeoutMs},
                       {"status", p.status},
                       {"blocked_reason", p.blockedReason},
                       {"sends", sends},
                       {"attempts", p.attempts},
                       {"repair_needed", p.repairNeeded},
                       {"attempt_failures", strings(p.attemptFailures)},
                       {"outcome", p.outcome},
                       {"fallback_reason", p.fallbackReason},
                       {"output_validated", p.outputValidated},
                       {"arm", p.arm.arm.isEmpty() ? QJsonObject{} : mghybrid::armToJson(p.arm)},
                       {"requests_sent", QJsonObject{{"model_listings", p.listingsSent}, {"plan_requests", p.planRequestsSent}, {"scope_refusals", p.scopeRefusals}}},
                       {"budget_summary", p.budgetSummary},
                       {"usage_totals", QJsonObject{{"input_tokens", p.totalInputTokens},
                                                    {"output_tokens", p.totalOutputTokens},
                                                    {"cache_creation_input_tokens", p.totalCacheCreationTokens},
                                                    {"cache_read_input_tokens", p.totalCacheReadTokens},
                                                    {"reasoning_tokens", p.totalReasoningTokens}}},
                       {"cost", p.cost},
                       {"audit", QJsonObject{{"file", p.auditFile},
                                             {"sha256", p.auditSha256},
                                             {"records", p.auditRecords},
                                             {"transcript_included", false},
                                             {"replay_checked", p.replayChecked},
                                             {"replay_reproduced", p.replayReproduced},
                                             {"replay_note", p.replayNote}}}};
}

QString fmt(double v, int prec = 2) { return QString::number(v, 'f', prec); }

QString armRow(const QString& label, const mghybrid::ArmResult& a) {
    if (a.arm.isEmpty()) return QString("| %1 | not run | | | | | | | | | |").arg(label);
    return QString("| %1 | %2 | %3 | %4 | %5 | %6 | %7 | %8 | %9 | %10 | `%11` |")
        .arg(label, fmt(a.tempo, 1), a.key, a.meter)
        .arg(a.bars)
        .arg(fmt(a.durationSeconds, 1))
        .arg(a.tracks)
        .arg(a.notes)
        .arg(fmt(a.promptAdherence) + (a.promptHardViolations ? " (hard violation)" : ""), fmt(a.structureAdherence), a.midiSha256.left(16));
}

void sectionMarkdown(QStringList& md, const QString& title, const ProviderSection& p) {
    md << "## " + title << "";
    if (!p.run) {
        md << "- Not run (" + p.status + ")" << "";
        return;
    }
    md << "- Endpoint: " + p.endpoint + " (network mode " + p.networkMode + "), account: " + p.account;
    for (const auto& a : p.approvals) md << "- " + a;
    if (!p.license.isEmpty()) md << "- License: " + p.license;
    md << "- Model listing: " +
              (p.listingOk ? QString("ok, %1 ms, request id `%2`, ids: `%3`%4")
                                 .arg(p.listingMs)
                                 .arg(p.listingRequestId.isEmpty() ? "-" : p.listingRequestId, p.listedIds.join("`, `"), p.listingHasMore ? " (more pages not read)" : "")
                           : "failed: " + p.listingFailure)
       << "- Model used (verbatim from the listing): `" + p.model + "`"
       << "- Limits: max output tokens " + QString::number(p.maxOutputTokens) + (p.effort.isEmpty() ? QString() : ", effort " + p.effort) +
              ", timeout " + QString::number(p.timeoutMs) + " ms"
       << "- Status: " + p.status + (p.blockedReason.isEmpty() ? QString() : " (" + p.blockedReason + ")")
       << "- Requests sent: " + QString::number(p.listingsSent) + " listing, " + QString::number(p.planRequestsSent) + " plan request(s)"
       << "- Outcome: " + p.outcome + (p.fallbackReason.isEmpty() ? QString() : " (" + p.fallbackReason + ")") +
              ", output validated: " + (p.outputValidated ? "yes" : "no")
       << "- Cost: " + p.cost
       << "- Audit: " + (p.auditFile.isEmpty() ? QString("not written") : "`" + p.auditFile + "` sha256 `" + p.auditSha256 + "`, " + QString::number(p.auditRecords) + " record(s), no transcript") +
              (p.replayChecked ? "; " + p.replayNote : QString())
       << "";
    if (!p.sends.empty()) {
        md << "| # | ms | Response model | Request id | Stop | Input | Output | Cache write | Cache read | Reasoning | Failure | Cost |"
           << "|---|---|---|---|---|---|---|---|---|---|---|---|";
        for (const auto& s : p.sends)
            md << QString("| %1 | %2 | `%3` | `%4` | %5 | %6 | %7 | %8 | %9 | %10 | %11 | %12 |")
                      .arg(s.index)
                      .arg(s.wallMs)
                      .arg(s.responseModel, s.requestId, s.stopReasonRaw.isEmpty() ? "-" : s.stopReasonRaw)
                      .arg(s.inputTokens)
                      .arg(s.outputTokens)
                      .arg(s.cacheCreationTokens)
                      .arg(s.cacheReadTokens)
                      .arg(s.reasoningReported ? QString::number(s.reasoningTokens) : QString("not reported"))
                      .arg(s.failure.isEmpty() ? "-" : s.failure, s.cost);
        md << "";
    }
}

}  // namespace

mghybrid::Brief smokeBrief() { return {"uplifting-orchestral-c-major", "uplifting orchestral cue in C major, 90 seconds", 181001}; }

bool isApprovedClaudeModelId(const QString& id) {
    static const QRegularExpression re(QStringLiteral(R"(\Aclaude-opus-5-5(-\d{8})?\z)"));
    return re.match(id).hasMatch();
}

Result<QUrl> validateClaudeBase(const QString& base, bool allowLoopbackMock) {
    using R = Result<QUrl>;
    const QUrl u(base, QUrl::StrictMode);
    if (!u.isValid() || base.trimmed() != base || base.isEmpty()) return R::fail("smoke.endpoint", "invalid Claude base URL");
    const bool pathOk = u.path().isEmpty() || u.path() == "/";
    if (!pathOk || u.hasQuery() || u.hasFragment() || !u.userInfo().isEmpty()) return R::fail("smoke.endpoint", "the Claude base URL must be a bare origin");
    if (allowLoopbackMock && u.scheme() == "http" && u.host() == "127.0.0.1" && u.port() > 0) return u;
    if (u.scheme() != "https") return R::fail("smoke.endpoint", "only HTTPS is allowed for the Claude API");
    if (u.host() != kClaudeApiHost) return R::fail("smoke.endpoint", "only the official Claude API host is allowed");
    if (u.port() != -1 && u.port() != 443) return R::fail("smoke.endpoint", "only port 443 is allowed");
    return u;
}

mg::qt::NetworkSettings claudeNetworkSettings() {
    mg::qt::NetworkSettings n;
    n.mode = mg::qt::NetworkMode::ApprovedRemote;
    for (const auto& e : mg::qt::knownProviderEntries())
        if (e.host == kClaudeApiHost && e.port == 443) n.allowlist.push_back(e);
    if (n.allowlist.empty()) n.allowlist.push_back({kClaudeApiHost, 443, "Claude API", true});
    return n;
}

bool ScopeGuard::takeListing() {
    if (closed_ || listings_ >= kMaxModelListings) {
        ++refusals_;
        return false;
    }
    ++listings_;
    return true;
}

bool ScopeGuard::takePlanRequest() {
    if (closed_ || plans_ >= kMaxPlanRequests) {
        ++refusals_;
        return false;
    }
    ++plans_;
    return true;
}

mg::ai::StructuredResponse ScopedProvider::send(const mg::ai::StructuredRequest& req) {
    if (req.maxTokens > cap_)
        return mg::ai::failedResponse(*this, mg::ai::makeFailure(FailureKind::LimitExceeded, "smoke.output_cap",
                                                                 "the request asks for more output tokens than the approved cap; nothing was sent"));
    if (!guard_.takePlanRequest())
        return mg::ai::failedResponse(*this, mg::ai::makeFailure(FailureKind::LimitExceeded, "smoke.scope_exhausted",
                                                                 "the approved request budget is used up; nothing was sent"));
    return inner_.send(req);
}

ModelListing listClaudeModels(const QString& base, const mg::qt::NetworkSettings& net, const QString& key, ScopeGuard& guard,
                              const std::atomic<bool>& cancel) {
    ModelListing out;
    if (key.trimmed().isEmpty()) {
        out.failureCode = "claude.credential_missing";
        out.failure = "no API key is available; nothing was sent";
        return out;
    }
    if (!guard.takeListing()) {
        out.failureCode = "smoke.scope_exhausted";
        out.failure = "the approved model listing was already used; nothing was sent";
        return out;
    }
    QString b = base;
    while (b.endsWith('/')) b.chop(1);
    mg::qt::GuardedHttpRequest hr;
    hr.url = b + "/v1/models?limit=100";
    hr.method = "GET";
    hr.network = net;
    hr.timeoutMs = 30000;
    hr.maxResponseBytes = 1024 * 1024;
    hr.headers = {{"anthropic-version", QByteArray(mg::qt::kAnthropicApiVersion)}, {"authorization", "Bearer " + key.trimmed().toUtf8()}};
    const auto res = mg::qt::guardedPostJson(hr, cancel);
    hr.headers.clear();
    out.attempted = res.decision.allowed;
    out.status = res.status;
    out.elapsedMs = res.elapsedMs;
    if (auto it = res.headers.find("request-id"); it != res.headers.end()) out.requestId = QString::fromLatin1(it->second);
    auto redact = [&key](const QString& t) { return mg::qt::redactSecrets(t, {key.trimmed()}); };
    auto fail = [&](const mg::ai::ProviderFailure& f) {
        out.failureKind = q(mg::ai::failureKindName(f.kind));
        out.failureCode = redact(q(f.code));
        out.failure = redact(q(mg::ai::describeFailure(f)));
        out.requestId = redact(out.requestId);
        return out;
    };
    if (auto f = mg::qt::transportFailure(res)) return fail(*f);
    if (res.status >= 400) {
        auto header = [&](const char* n) { auto it = res.headers.find(n); return it == res.headers.end() ? QByteArray() : it->second; };
        std::string rid;
        auto f = mg::qt::parseMessagesError(res.status, res.body, header("retry-after"), header("x-should-retry"), &rid);
        if (out.requestId.isEmpty()) out.requestId = q(rid);
        return fail(f);
    }
    const auto doc = QJsonDocument::fromJson(res.body);
    if (!doc.isObject() || !doc.object()["data"].isArray())
        return fail(mg::ai::makeFailure(FailureKind::MalformedResponse, "models.malformed", "the model list is not {\"data\": [...]}", res.status));
    for (const auto& v : doc.object()["data"].toArray()) {
        const QString id = v.toObject()["id"].toString();
        if (!id.isEmpty() && out.ids.size() < 1000) out.ids << id;
    }
    out.hasMore = doc.object()["has_more"].toBool();
    out.requestId = redact(out.requestId);
    out.ok = true;
    return out;
}

QStringList scanForSecrets(const QString& dir, const QStringList& secrets) {
    QStringList hits;
    QDirIterator it(dir, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly)) continue;
        if (containsSecret(f.readAll(), secrets)) hits << QDir(dir).relativeFilePath(path);
    }
    hits.sort();
    return hits;
}

QJsonObject toJson(const SmokeEvidence& e) {
    return QJsonObject{{"format_version", e.formatVersion},
                       {"feature", "MG-181"},
                       {"timestamp_utc", e.timestampUtc},
                       {"revision", e.revision},
                       {"brief_id", e.briefId},
                       {"brief", e.brief},
                       {"seed", QString::number(e.seed)},
                       {"parsed_constraints", e.parsedConstraints},
                       {"claude", sectionJson(e.claude)},
                       {"local", sectionJson(e.local)},
                       {"baseline", e.baseline.arm.isEmpty() ? QJsonObject{} : mghybrid::armToJson(e.baseline)},
                       {"reasoning_text_stored", false},
                       {"prompt_text_stored", false},
                       {"key_material_scan", e.keyMaterialScan}};
}

QString summaryMarkdown(const SmokeEvidence& e) {
    QStringList md;
    md << "# MG-181 real provider smoke" << ""
       << "- Timestamp (UTC): " + e.timestampUtc << "- Source revision: " + e.revision
       << "- Brief (fixed, original): \"" + e.brief + "\" (id " + e.briefId + ", seed " + QString::number(e.seed) + ")"
       << "- Parsed constraints: " + e.parsedConstraints
       << "- Stored: no prompt text beyond the brief, no reasoning text, no key, no e-mail; key-material scan: " + e.keyMaterialScan << "";
    sectionMarkdown(md, "Claude", e.claude);
    sectionMarkdown(md, "Local model", e.local);
    md << "## Conformance (no quality claim)" << ""
       << "| Arm | Tempo | Key | Meter | Bars | Duration s | Tracks | Notes | Prompt adherence | Structure adherence | MIDI SHA-256 |"
       << "|---|---|---|---|---|---|---|---|---|---|---|" << armRow("claude" + QString(e.claude.outputValidated ? "" : " (not validated)"), e.claude.arm)
       << armRow("local" + QString(e.local.outputValidated ? "" : " (not validated)"), e.local.arm) << armRow("baseline (algorithmic)", e.baseline) << ""
       << "Prompt adherence is MG-084 against the constraints compiled from the brief; structure adherence is MG-271 against each arm's own "
          "plan. Both are conformance metrics, not judgements of musical quality.";
    return md.join('\n') + '\n';
}

Status writeEvidence(const SmokeEvidence& e, const QString& dir, const QStringList& secrets) {
    const QByteArray json = QJsonDocument(toJson(e)).toJson(QJsonDocument::Indented);
    const QByteArray md = summaryMarkdown(e).toUtf8();
    if (containsSecret(json, secrets) || containsSecret(md, secrets))
        return Status::fail("smoke.secret_in_evidence", "the evidence would contain key material or an account e-mail; nothing was written");
    auto st = writeBytes(QDir(dir).filePath("evidence.json"), json);
    if (!st) return st;
    return writeBytes(QDir(dir).filePath("summary.md"), md);
}

namespace {
// MG-4538: the check real_validation makes (src/ai/authorization.cpp), for the provider and model this run uses. The local model
// is covered by the paid record of a run that asks both, as in real_validation production.
// Gives the file that marks a paid record as used; empty when Claude is not asked.
Result<QString> checkApproval(const SmokeConfig& cfg) {
    using R = Result<QString>;
    if (!cfg.runClaude && !cfg.runLocal) return QString();
    if (cfg.authorizationFile.isEmpty())
        return R::fail("auth.missing", "this run needs --authorization FILE (mg.auth/1); nothing was sent");
    QFile f(cfg.authorizationFile);
    if (!f.open(QIODevice::ReadOnly)) return R::fail("auth.malformed", "the approval record could not be read; nothing was sent");
    const QByteArray bytes = f.read(static_cast<qint64>(mg::ai::kAuthMaxBytes) + 1);
    const auto rec = mg::ai::parseAuthorization(std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())));
    if (!rec) return rec.error();
    mg::ai::AuthorizationRequest q;
    q.mode = cfg.runClaude ? "paid" : "local_model";
    q.provider = cfg.runClaude ? "claude" : "local";
    q.model = (cfg.runClaude ? cfg.claudeModel : cfg.localModel).toStdString();
    q.share = cfg.runClaude ? cfg.share.toStdString() : "none";
    q.command = kSmokeCommand;
    const double shareCap = q.share == "research" ? mgrv::kShareResearchUsd : q.share == "engineering" ? mgrv::kShareEngineeringUsd : 0.0;
    const auto v = mg::ai::checkAuthorization(rec.value(), q, QDateTime::currentMSecsSinceEpoch(), static_cast<std::int64_t>(shareCap * 1e6));
    if (!v.ok) return R::fail(v.code, (v.field.empty() ? "" : v.field + ": ") + v.message + "; nothing was sent");
    if (cfg.runClaude && rec.value().capMicros < kSmokeMinCapMicros)
        return R::fail("auth.cap_too_low", "cap_usd: this run can cost up to 0.50 USD; nothing was sent");
    if (!cfg.runClaude) return QString();
    if (cfg.usedDir.isEmpty() || !QDir().mkpath(cfg.usedDir))
        return R::fail("auth.used_folder", "the folder that remembers used approvals is not available; nothing was sent");
    const QString marker = QDir(cfg.usedDir).filePath(QString::fromStdString(rec.value().authorizationId) + ".used");
    if (QFileInfo::exists(marker))
        return R::fail("auth.already_used", "this approval was used for an earlier start; nothing was sent");
    return marker;
}
}  // namespace

Result<SmokeOutput> runSmoke(const SmokeConfig& cfg, const QString& outRoot) {
    using R = Result<SmokeOutput>;
    const auto approved = checkApproval(cfg);
    if (!approved.ok()) return approved.error();
    // Refusals before any directory or request.
    if (cfg.runClaude) {
        if (auto u = validateClaudeBase(cfg.claudeBase, cfg.allowLoopbackClaudeForTests); !u) return u.error();
        if (!isApprovedClaudeModelId(cfg.claudeModel)) return R::fail("smoke.model_scope", "only the approved Claude Opus 5.5 model may be used");
        if (cfg.claudeMaxOutputTokens < 1 || cfg.claudeMaxOutputTokens > kMaxOutputTokensPerRequest)
            return R::fail("smoke.output_cap", "the output cap must be 1..2048 tokens per request");
        if (!cfg.claudeEffort.isEmpty())
            if (auto v = mg::qt::validateEffort(cfg.claudeEffort); !v) return R::fail("smoke.effort", v.error().message);
    }
    if (cfg.runLocal) {
        if (auto u = mg::qt::validateLoopbackUrl(cfg.localEndpoint); !u) return R::fail("smoke.endpoint", "the local endpoint must be loopback: " + u.error().message);
        if (cfg.localModel != kApprovedLocalModel) return R::fail("smoke.model_scope", "only the approved local model may be used");
    }

    SmokeOutput out;
    SmokeEvidence& e = out.evidence;
    const QDateTime now = QDateTime::currentDateTimeUtc();
    e.timestampUtc = now.toString(Qt::ISODate);
    e.revision = cfg.revision;
    e.briefId = cfg.brief.id;
    e.brief = cfg.brief.text;
    e.seed = cfg.brief.seed;
    e.parsedConstraints = mghybrid::parsedConstraintsFor(cfg.brief.text);
    out.runDir = QDir(outRoot).filePath(now.toString("yyyyMMdd'T'HHmmss'Z'"));
    if (!QDir().mkpath(out.runDir)) return R::fail("smoke.io", "cannot create the run directory");

    QStringList secrets;
    e.claude.provider = "claude";
    e.claude.status = "skipped";
    e.claude.outcome = "not-run";
    e.local.provider = "local";
    e.local.status = "skipped";
    e.local.outcome = "not-run";

    // Algorithmic baseline: the offline planner for the same brief and seed (no provider).
    {
        mg::ai::StructuredOptions opts;
        mg::ai::FallbackReport rep;
        auto plan = mg::ai::planWithStructuredFallback(nullptr, cfg.brief.text.toStdString(), cfg.brief.seed, &rep, opts);
        if (plan) {
            e.baseline = mghybrid::composeArm("baseline", plan.value(), cfg.brief, out.runDir);
            e.baseline.note = q(rep.note);
        } else {
            e.baseline.arm = "baseline";
            e.baseline.error = q(plan.error().code + ": " + plan.error().message);
        }
    }
    if (cfg.runClaude) runClaudeSection(cfg, approved.value(), out.runDir, e.claude, secrets);
    if (auto st = writeEvidence(e, out.runDir, secrets); !st) return st.error();
    if (cfg.runLocal) runLocalSection(cfg, out.runDir, e.local, secrets);

    const auto hits = scanForSecrets(out.runDir, secrets);
    e.keyMaterialScan = hits.isEmpty() ? QString("clean") : "found in: " + hits.join(", ");
    if (auto st = writeEvidence(e, out.runDir, secrets); !st) return st.error();
    if (!hits.isEmpty()) return R::fail("smoke.secret_in_evidence", "key material found in evidence files: " + hits.join(", ").toStdString());
    if (!scanForSecrets(out.runDir, secrets).isEmpty()) return R::fail("smoke.secret_in_evidence", "key material found after writing the evidence");
    return out;
}

}  // namespace mgsmoke
