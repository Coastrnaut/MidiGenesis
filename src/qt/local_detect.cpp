// MG-589 local model auto-detect. Contract: specs/589-mg-589-local-model-auto-detect/contracts/local-detect.md.
// Loopback only: every request goes to http://127.0.0.1:<port>/... through guardedPostJson() (llm.cpp) in local-only
// network mode, so the MG-139 policy refuses anything else before a network object exists. This file creates no
// network objects itself. LM Studio facts: S1040 (REST v1 list models), S1041 (REST v0).
#include "midigenesis/qt/local_detect.h"

#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>

#include "midigenesis/ai/local_server_log.h"
#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/localserver.h"

namespace mg::qt {

QString probeTriggerName(ProbeTrigger t) {
    switch (t) {
        case ProbeTrigger::PlainLaunch: return QStringLiteral("plain_launch");
        case ProbeTrigger::AiAccepted: return QStringLiteral("ai_accepted");
        case ProbeTrigger::AiSettingsOpened: return QStringLiteral("ai_settings_opened");
    }
    return QStringLiteral("plain_launch");
}

bool probeAllowed(ProbeTrigger t, const AiAcceptanceGate& accepted) {
    switch (t) {
        case ProbeTrigger::PlainLaunch: return false;
        case ProbeTrigger::AiSettingsOpened: return true;
        case ProbeTrigger::AiAccepted: return accepted && accepted();
    }
    return false;
}

QString listSourceName(ListSource s) {
    switch (s) {
        case ListSource::NativeV1: return QStringLiteral("native_v1");
        case ListSource::NativeV0: return QStringLiteral("native_v0");
        case ListSource::OpenAiCompatible: return QStringLiteral("openai_compatible");
    }
    return QStringLiteral("openai_compatible");
}

DerivedLocalParameters interimDeriveLocalParameters(const LocalModelFacts& m) {
    DerivedLocalParameters p;
    const int ctx = (m.loadedContextTokens > 0 && m.loadedContextTokens <= kMaxLocalContextTokens) ? m.loadedContextTokens : 0;
    p.contextTokens = ctx;
    if (ctx > 0) {
        int out = std::clamp(ctx / 4, 1024, 16384);
        if (out >= ctx) out = std::max(1, ctx / 2);  // leave room for input in very small contexts
        p.maxOutputTokens = out;
    } else {
        p.maxOutputTokens = 2048;
    }
    p.timeoutSeconds = 300;  // the MG-178 LM Studio preset (first-token latency of a large local model)
    p.supportsTools = m.toolUse.value_or(true);
    p.supportsStructuredOutput = true;
    p.origin = QStringLiteral("interim");
    return p;
}

DerivedLocalParameters deriveLocalParameters(const LocalModelFacts& m) {
    // Round 4 integration: the MG-588 derivation is MG-589's parameter seam (one rule for Claude and local models).
    const int ctx = (m.loadedContextTokens > 0 && m.loadedContextTokens <= kMaxLocalContextTokens) ? m.loadedContextTokens : 0;
    const auto d = mg::ai::deriveParameters(mg::ai::metadataFromLocalModel(m.id.toStdString(), ctx, m.toolUse, std::nullopt, m.reasoning));
    if (!d.ok()) {
        // A context too small to leave room for input: unknown context with the interim output limit (always valid).
        LocalModelFacts unknown = m;
        unknown.loadedContextTokens = 0;
        return interimDeriveLocalParameters(unknown);
    }
    const auto& p = d.value();
    DerivedLocalParameters out;
    out.contextTokens = static_cast<int>(std::clamp<std::int64_t>(p.contextTokens.value, 0, kMaxLocalContextTokens));
    out.maxOutputTokens = std::clamp(p.requestOutputTokens.value, 1, 64000);
    out.timeoutSeconds = std::clamp(p.timeoutSeconds.value, 1, kMaxLocalTimeoutSeconds);
    out.supportsTools = p.toolUse.value;
    out.supportsStructuredOutput = p.structuredOutput.value;
    out.origin = QStringLiteral("mg-588");
    return out;
}

QString detectStateName(DetectState s) {
    switch (s) {
        case DetectState::NotAllowed: return QStringLiteral("not_allowed");
        case DetectState::ConsentRequired: return QStringLiteral("consent_required");
        case DetectState::Cancelled: return QStringLiteral("cancelled");
        case DetectState::NoServer: return QStringLiteral("no_server");
        case DetectState::TokenRequired: return QStringLiteral("token_required");
        case DetectState::Malformed: return QStringLiteral("malformed");
        case DetectState::NoChatModel: return QStringLiteral("no_chat_model");
        case DetectState::SeveralModels: return QStringLiteral("several_models");
        case DetectState::Found: return QStringLiteral("found");
        case DetectState::Offline: return QStringLiteral("offline");
    }
    return QStringLiteral("no_server");
}

QString detectStateText(DetectState s) {
    switch (s) {
        case DetectState::NotAllowed: return QStringLiteral("Local model detection runs only after you accept AI or open the AI settings; nothing was contacted.");
        case DetectState::ConsentRequired: return QStringLiteral("Allow servers on this computer in the AI settings first; nothing was contacted.");
        case DetectState::Cancelled: return QStringLiteral("Local model detection was cancelled.");
        case DetectState::NoServer: return QStringLiteral("No local model server was found on this computer. Start LM Studio's server or continue offline.");
        case DetectState::TokenRequired: return QStringLiteral("The local server requires a token.");
        case DetectState::Malformed: return QStringLiteral("A program answered on the local port, but not as an LM Studio compatible server.");
        case DetectState::NoChatModel: return QStringLiteral("The local server has no chat model loaded. Load one in LM Studio and detect again.");
        case DetectState::SeveralModels:
            return QStringLiteral("The local server lists several chat models. Choose one in the AI settings. ") +
                   QString::fromStdString(mg::ai::localServerLogNotice());
        case DetectState::Found: return QStringLiteral("A local model was found on this computer. ") + QString::fromStdString(mg::ai::localServerLogNotice());
        case DetectState::Offline:
            return QStringLiteral("The network mode is Offline, so nothing was contacted. To look for a local model, choose another mode in "
                                  "Models > Network mode, then press Detect.");
    }
    return {};
}

QString detectBaseUrl(int port) { return QStringLiteral("http://%1:%2/v1").arg(QLatin1String(kDetectHost)).arg(port); }

std::vector<int> detectPorts(const QString& configuredEndpoint) {
    std::vector<int> ports{kLmStudioDefaultPort};
    const QString trimmed = configuredEndpoint.trimmed();
    if (trimmed.isEmpty() || !endpointIsLoopback(trimmed)) return ports;
    const QUrl u(trimmed);
    const int p = u.port(-1);
    if (p > 0 && p <= 65535 && p != kLmStudioDefaultPort) ports.push_back(p);
    return ports;
}

namespace {

constexpr int kMaxIdLength = 256;

QString cleanId(const QString& s) { return s.trimmed().left(kMaxIdLength); }

int contextOrUnknown(const QJsonValue& v) {
    if (!v.isDouble()) return 0;
    const double d = v.toDouble();
    if (d < 1 || d > kMaxLocalContextTokens) return 0;
    return static_cast<int>(d);
}

void classify(LocalModelFacts& m) {
    const bool embedType = m.type.contains(QStringLiteral("embed"), Qt::CaseInsensitive);
    const bool decision = m.type.compare(QStringLiteral("decision"), Qt::CaseInsensitive) == 0;
    if (embedType || m.id.contains(QStringLiteral("embed"), Qt::CaseInsensitive)) {
        m.chat = false;
        m.note = QStringLiteral("embedding model (not usable for chat)");
    } else if (decision) {
        m.chat = false;
        m.note = QStringLiteral("decision model (not usable for chat)");
    } else if (m.loadedKnown && !m.loaded) {
        m.note = QStringLiteral("not loaded");
    }
}

Result<std::vector<LocalModelFacts>> malformed(const char* what) {
    return Result<std::vector<LocalModelFacts>>::fail("detect.malformed", what);
}

}  // namespace

Result<std::vector<LocalModelFacts>> parseNativeV1Models(const QByteArray& body, const QString& baseUrl) {
    QJsonParseError pe;
    const auto doc = QJsonDocument::fromJson(body, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject() || !doc.object().value("models").isArray())
        return malformed("not the LM Studio v1 model list shape");
    std::vector<LocalModelFacts> out;
    for (const auto& v : doc.object().value("models").toArray()) {
        if (static_cast<int>(out.size()) >= kMaxListedModels) break;
        const auto o = v.toObject();
        LocalModelFacts m;
        m.source = ListSource::NativeV1;
        m.baseUrl = baseUrl;
        m.type = o.value("type").toString().left(32);
        const QString key = cleanId(o.value("key").toString());
        const auto instances = o.value("loaded_instances").toArray();
        m.loadedKnown = true;
        m.loaded = !instances.isEmpty();
        QString instanceId;
        if (m.loaded) {
            const auto first = instances.at(0).toObject();
            instanceId = cleanId(first.value("id").toString());
            m.loadedContextTokens = contextOrUnknown(first.value("config").toObject().value("context_length"));
        }
        m.id = instanceId.isEmpty() ? key : instanceId;
        if (m.id.isEmpty()) continue;
        const QString display = o.value("display_name").toString().trimmed().left(kMaxIdLength);
        m.displayName = display.isEmpty() ? m.id : display;
        m.maxContextTokens = contextOrUnknown(o.value("max_context_length"));
        const auto caps = o.value("capabilities").toObject();
        if (caps.value("trained_for_tool_use").isBool()) m.toolUse = caps.value("trained_for_tool_use").toBool();
        // A reasoning (thinking) model: reported as a bool or as an options object; absent = not reported.
        if (caps.value("reasoning").isBool()) m.reasoning = caps.value("reasoning").toBool();
        else if (caps.value("reasoning").isObject()) m.reasoning = true;
        classify(m);
        out.push_back(std::move(m));
    }
    return out;
}

Result<std::vector<LocalModelFacts>> parseNativeV0Models(const QByteArray& body, const QString& baseUrl) {
    QJsonParseError pe;
    const auto doc = QJsonDocument::fromJson(body, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject() || !doc.object().value("data").isArray())
        return malformed("not the LM Studio v0 model list shape");
    const auto data = doc.object().value("data").toArray();
    // The v0 list carries a "state" per model; an OpenAI-style list without it is not the v0 shape.
    for (const auto& v : data)
        if (!v.toObject().value("state").isString()) return malformed("model entries without a state");
    std::vector<LocalModelFacts> out;
    for (const auto& v : data) {
        if (static_cast<int>(out.size()) >= kMaxListedModels) break;
        const auto o = v.toObject();
        LocalModelFacts m;
        m.source = ListSource::NativeV0;
        m.baseUrl = baseUrl;
        m.id = cleanId(o.value("id").toString());
        if (m.id.isEmpty()) continue;
        m.displayName = m.id;
        m.type = o.value("type").toString().left(32);
        m.loadedKnown = true;
        m.loaded = o.value("state").toString() == QLatin1String("loaded");
        if (m.loaded) m.loadedContextTokens = contextOrUnknown(o.value("loaded_context_length"));
        m.maxContextTokens = contextOrUnknown(o.value("max_context_length"));
        classify(m);
        out.push_back(std::move(m));
    }
    return out;
}

Result<std::vector<LocalModelFacts>> parseCompatibleModels(const QByteArray& body, const QString& baseUrl) {
    QJsonParseError pe;
    const auto doc = QJsonDocument::fromJson(body, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject() || !doc.object().value("data").isArray())
        return malformed("not the OpenAI-compatible model list shape");
    std::vector<LocalModelFacts> out;
    for (const auto& v : doc.object().value("data").toArray()) {
        if (static_cast<int>(out.size()) >= kMaxListedModels) break;
        const auto o = v.toObject();
        LocalModelFacts m;
        m.source = ListSource::OpenAiCompatible;
        m.baseUrl = baseUrl;
        m.id = cleanId(o.value("id").toString());
        if (m.id.isEmpty()) continue;
        m.displayName = m.id;
        m.type = o.value("type").toString().left(32);
        m.loadedKnown = false;
        classify(m);
        out.push_back(std::move(m));
    }
    return out;
}

QString offerLabel(const LocalModelFacts& m) { return QStringLiteral("Use local model %1").arg(m.displayName.isEmpty() ? m.id : m.displayName); }

namespace {
bool offerable(const LocalModelFacts& m) { return m.chat && validateModelId(m.id).ok(); }

LocalModelOffer makeOffer(const LocalModelFacts& m, const LocalParameterDeriver& deriver) {
    LocalModelOffer o;
    o.model = m;
    o.params = deriver ? deriver(m) : deriveLocalParameters(m);
    o.label = offerLabel(m);
    return o;
}
}  // namespace

std::optional<LocalModelOffer> chooseOffer(const std::vector<LocalModelFacts>& models, const LocalParameterDeriver& deriver) {
    for (const auto& m : models)
        if (offerable(m) && m.loadedKnown && m.loaded) return makeOffer(m, deriver);
    // Only an OpenAI-compatible list (no loaded state): offer the single chat model, never guess among several.
    std::vector<const LocalModelFacts*> unknown;
    for (const auto& m : models)
        if (offerable(m) && !m.loadedKnown) unknown.push_back(&m);
    if (unknown.size() == 1) return makeOffer(*unknown.front(), deriver);
    return std::nullopt;
}

namespace {

enum class PortOutcome { Unreachable, Token, Malformed, Listed, Offline };

// MG-5361: why the person's network mode forbids a look now; empty when it does not.
QString offlineReason(const LocalDetectOptions& o) {
    if (!o.liveNetwork) return {};
    const auto now = o.liveNetwork();
    if (!now || now->modeLost) return QStringLiteral("Nothing was contacted: %1.").arg(networkModeLostText());
    return now->mode == NetworkMode::Offline ? detectStateText(DetectState::Offline) : QString();
}

struct Probe {
    const LocalDetectOptions& o;
    const std::atomic<bool>& cancel;
    LocalDetectResult& r;
    int timeoutMs;

    GuardedHttpResult get(const QString& url, const std::optional<QString>& token) {
        GuardedHttpRequest hr;
        hr.url = url;
        hr.method = "GET";
        hr.network.mode = NetworkMode::LocalOnly;
        hr.liveNetwork = o.liveNetwork;  // MG-5361: Offline chosen while the request runs ends it
        hr.timeoutMs = timeoutMs;
        hr.maxResponseBytes = kDetectMaxResponseBytes;
        if (token) hr.headers.push_back({"authorization", "Bearer " + token->toUtf8()});
        r.probed.push_back(url);
        ++r.requests;
        auto res = guardedPostJson(hr, cancel);
        hr.headers.clear();
        return res;
    }

    PortOutcome port(int p, std::vector<LocalModelFacts>& models) {
        const QString origin = QStringLiteral("http://%1:%2").arg(QLatin1String(kDetectHost)).arg(p);
        const QString base = detectBaseUrl(p);
        if (!offlineReason(o).isEmpty()) return PortOutcome::Offline;  // before the key is read
        std::optional<QString> token;
        if (o.tokenFor && !o.pickedServer.isEmpty() && o.pickedServer == base) {  // MG-4734: never in a first look
            if (auto src = o.tokenFor(base)) {
                if (auto t = src(); t && !t->trimmed().isEmpty()) token = t->trimmed();
            }
        }
        using Parser = Result<std::vector<LocalModelFacts>> (*)(const QByteArray&, const QString&);
        const std::pair<const char*, Parser> endpoints[] = {
            {"/api/v1/models", &parseNativeV1Models},
            {"/api/v0/models", &parseNativeV0Models},
            {"/v1/models", &parseCompatibleModels},
        };
        bool sawMalformed = false;
        for (const auto& [path, parse] : endpoints) {
            if (cancel.load()) return PortOutcome::Unreachable;
            if (!offlineReason(o).isEmpty()) return PortOutcome::Offline;
            const auto res = get(origin + QLatin1String(path), token);
            if (res.liveRefusal || res.decision.code == QLatin1String("net.offline")) return PortOutcome::Offline;
            if (!res.decision.allowed) return PortOutcome::Unreachable;  // never expected: loopback in local-only mode
            // An HTTP status means a server answered (Qt also flags 4xx/5xx as network errors); none means unreachable.
            if (res.timedOut || res.cancelled || res.status == 0) return PortOutcome::Unreachable;
            if (res.status == 401 || res.status == 403) {
                r.detail = redactSecrets(QStringLiteral("the server at %1 answered %2").arg(origin).arg(res.status),
                                         token ? QStringList{*token} : QStringList{});
                r.keyNeeded.push_back(base);
                return PortOutcome::Token;
            }
            if (res.status >= 200 && res.status < 300 && !res.tooLarge) {
                auto parsed = parse(res.body, base);
                if (parsed.ok()) {
                    auto list = parsed.value();
                    models.insert(models.end(), list.begin(), list.end());
                    return PortOutcome::Listed;
                }
            }
            sawMalformed = true;  // 404/405, another status or an unexpected shape: try the next list
        }
        return sawMalformed ? PortOutcome::Malformed : PortOutcome::Unreachable;
    }
};

}  // namespace

LocalDetectResult detectLocalModels(const LocalDetectOptions& o, const std::atomic<bool>& cancel) {
    LocalDetectResult r;
    r.trigger = o.trigger;
    QElapsedTimer timer;
    timer.start();
    auto done = [&](DetectState s) {
        r.state = s;
        r.elapsedMs = timer.elapsed();
        if (r.detail.isEmpty()) r.detail = detectStateText(s);
        return r;
    };
    // 1. The gate (MG-585 seam): nothing at a plain launch, nothing before acceptance.
    if (!probeAllowed(o.trigger, o.accepted)) return done(DetectState::NotAllowed);
    // MG-5361: Offline means no connection, not even to this computer.
    if (const QString why = offlineReason(o); !why.isEmpty()) {
        r.detail = why;
        return done(DetectState::Offline);
    }
    // 2. MG-486: model listing is a status action with no exemption; loopback needs consent only under "require".
    if (mg::ai::consentRequired(mg::ai::ProviderKind::LocalCompatible, false, o.consentPolicy, mg::ai::ProviderAction::ModelList) &&
        (!o.consent || !o.consent()))
        return done(DetectState::ConsentRequired);
    if (cancel.load()) return done(DetectState::Cancelled);

    std::vector<int> ports = o.ports.empty() ? detectPorts(o.configuredEndpoint) : o.ports;
    if (!o.pickedServer.isEmpty()) {  // MG-4734: the picked server only, and only in the form a first look reports
        const int p = QUrl(o.pickedServer).port(-1);
        if (p <= 0 || p > 65535 || o.pickedServer != detectBaseUrl(p)) return done(DetectState::NotAllowed);
        ports = {p};
    }
    std::vector<int> unique;
    for (int p : ports)
        if (p > 0 && p <= 65535 && std::find(unique.begin(), unique.end(), p) == unique.end()) unique.push_back(p);
    Probe probe{o, cancel, r, std::clamp(o.requestTimeoutMs, 100, 2000)};
    bool token = false, bad = false, listed = false;
    for (int p : unique) {
        if (cancel.load()) return done(DetectState::Cancelled);
        std::vector<LocalModelFacts> models;
        switch (probe.port(p, models)) {
            case PortOutcome::Unreachable: break;
            case PortOutcome::Token: token = true; break;
            case PortOutcome::Malformed: bad = true; break;
            case PortOutcome::Listed: listed = true; break;
            case PortOutcome::Offline:
                r.keyNeeded.clear();  // no server can be picked now
                r.detail = r.requests > 0 ? QStringLiteral("The network mode is now Offline, so the look for a local model was stopped.") : offlineReason(o);
                return done(DetectState::Offline);
        }
        r.models.insert(r.models.end(), models.begin(), models.end());
        if (auto offer = chooseOffer(r.models, o.deriver); offer && (offer->model.loadedKnown)) {
            r.offer = std::move(offer);
            return done(DetectState::Found);  // the first loaded chat model wins; later ports are not asked
        }
    }
    if (cancel.load()) return done(DetectState::Cancelled);
    if (auto offer = chooseOffer(r.models, o.deriver)) {
        r.offer = std::move(offer);
        return done(DetectState::Found);
    }
    if (listed) {
        int unknownChat = 0;
        for (const auto& m : r.models)
            if (m.chat && !m.loadedKnown) ++unknownChat;
        return done(unknownChat > 1 ? DetectState::SeveralModels : DetectState::NoChatModel);
    }
    if (token) return done(DetectState::TokenRequired);
    if (bad) return done(DetectState::Malformed);
    return done(DetectState::NoServer);
}

ProviderSettings applyLocalOffer(ProviderSettings base, const LocalModelOffer& offer) {
    base.provider = ProviderChoice::LocalCompatible;
    base.localModel = offer.model.id;
    if (base.localEndpoint.trimmed() != offer.model.baseUrl) base.local.supportsGrammar = false;  // MG-1254: stated about the old server
    base.localEndpoint = offer.model.baseUrl;
    base.limits.maxOutputTokens = offer.params.maxOutputTokens;
    base.local.contextTokens = offer.params.contextTokens;
    base.local.timeoutSeconds = offer.params.timeoutSeconds;
    base.local.supportsTools = offer.params.supportsTools;
    base.local.supportsStructuredOutput = offer.params.supportsStructuredOutput;
    return base;
}

LocalDetectService::LocalDetectService(QObject* parent, Runner runner) : QObject(parent), runner_(std::move(runner)) {
    qRegisterMetaType<mg::qt::LocalDetectResult>();
}

LocalDetectService::~LocalDetectService() {
    if (cancel_) cancel_->store(true);
    if (watcher_) watcher_->waitForFinished();
}

bool LocalDetectService::start(const LocalDetectOptions& o) {
    if (running()) return false;
    const bool allowed = probeAllowed(o.trigger, o.accepted);
    const QString offline = allowed ? offlineReason(o) : QString();  // MG-5361
    if (!allowed || !offline.isEmpty()) {
        LocalDetectResult r;
        r.state = allowed ? DetectState::Offline : DetectState::NotAllowed;
        r.trigger = o.trigger;
        r.detail = allowed ? offline : detectStateText(r.state);
        last_ = r;
        emit finished(r);
        return false;
    }
    cancel_ = std::make_shared<std::atomic<bool>>(false);
    if (!watcher_) {
        watcher_ = new QFutureWatcher<LocalDetectResult>(this);
        connect(watcher_, &QFutureWatcher<LocalDetectResult>::finished, this, [this] {
            last_ = watcher_->result();
            running_ = false;
            emit finished(*last_);
        });
    }
    Runner run = runner_ ? runner_ : Runner(&detectLocalModels);
    auto flag = cancel_;
    running_ = true;
    watcher_->setFuture(QtConcurrent::run([run, o, flag] { return run(o, *flag); }));
    emit started();
    return true;
}

void LocalDetectService::cancel() {
    if (cancel_) cancel_->store(true);
}

bool LocalDetectService::running() const { return running_; }

}  // namespace mg::qt
