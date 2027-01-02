// MG-178 local OpenAI-compatible servers: preset, configuration checks, model discovery and token source. The HTTP
// exchange goes through guardedPostJson() in llm.cpp; this file creates no network objects.
#include "midigenesis/qt/localserver.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <algorithm>

#include "midigenesis/ai/privacy.h"

namespace mg::qt {

using mg::ai::FailureKind;
using mg::ai::makeFailure;

LocalServerPreset lmStudioPreset() {
    LocalServerPreset p;
    p.name = "LM Studio";
    p.baseUrl = "http://127.0.0.1:1234/v1";
    p.timeoutMs = kLocalDefaultTimeoutMs;
    p.notes = "Start the LM Studio server, load a model of your choice and select it from the model list; adjust the port if you changed it.";
    return p;
}

LlmEndpointConfig configFromPreset(const LocalServerPreset& p) {
    LlmEndpointConfig c;
    c.baseUrl = p.baseUrl;
    c.timeoutMs = p.timeoutMs;
    c.network.mode = NetworkMode::LocalOnly;
    return c;
}

Result<bool> validateEndpointConfig(const LlmEndpointConfig& c) {
    if (c.timeoutMs < kMinEndpointTimeoutMs || c.timeoutMs > kMaxEndpointTimeoutMs)
        return Result<bool>::fail("endpoint.timeout", "the request timeout must be between 1 second and 15 minutes");
    if (c.maxTokens <= 0) return Result<bool>::fail("endpoint.max_tokens", "the output limit must be positive");
    if (c.contextTokens < 0) return Result<bool>::fail("endpoint.context", "the context length must be 0 (unknown) or positive");
    if (c.contextTokens > 0 && c.maxTokens >= c.contextTokens)
        return Result<bool>::fail("endpoint.context", "the output limit must leave room for input within the context length");
    return true;
}

ModelListResult listCompatibleModels(const LlmEndpointConfig& c, const std::atomic<bool>& cancel) {
    ModelListResult out;
    auto fail = [&](mg::ai::ProviderFailure f) {
        out.ok = false;
        out.models.clear();
        out.chatModels.clear();
        out.entries.clear();
        out.failure = std::move(f);
        return out;
    };
    // Same order of checks as chat: policy first (offline makes no connection), then consent (MG-486 policy).
    const auto decision = evaluateEndpoint(c.baseUrl, c.network);
    if (!decision.allowed)
        return fail(makeFailure(decision.code == "net.offline" ? FailureKind::Offline : FailureKind::PolicyRefused, decision.code.toStdString(),
                                decision.reason.toStdString()));
    // MG-486: model listing is a status action and gets no exemption: the same rule as a chat request.
    if (mg::ai::consentRequired(mg::ai::ProviderKind::LocalCompatible, !endpointIsLoopback(c.baseUrl), c.consentPolicy, mg::ai::ProviderAction::ModelList) &&
        (!c.consent || !c.consent()))
        return fail(makeFailure(FailureKind::ConsentRequired, "consent.required", "allow network use for this destination first; nothing was sent"));
    if (cancel.load()) return fail(makeFailure(FailureKind::Cancelled, "provider.cancelled", "cancelled before request"));
    QUrl url = decision.url;
    url.setPath(url.path().endsWith('/') ? url.path() + "models" : url.path() + "/models");
    GuardedHttpRequest hr;
    hr.url = url.toString();
    hr.method = "GET";
    hr.network = c.network;
    hr.liveNetwork = c.liveNetwork;  // MG-2335
    hr.checkedOrigin = c.checkedOrigin;  // MG-2334
    hr.timeoutMs = std::min(c.timeoutMs > 0 ? c.timeoutMs : kModelListTimeoutMs, kModelListTimeoutMs);
    hr.maxResponseBytes = 1024 * 1024;
    hr.resolver = c.resolver;
    std::optional<QString> token = c.apiToken ? c.apiToken() : std::nullopt;
    if (token && !token->trimmed().isEmpty()) hr.headers.push_back({"authorization", "Bearer " + token->trimmed().toUtf8()});
    else token.reset();
    const auto res = guardedPostJson(hr, cancel);
    hr.headers.clear();
    out.elapsedMs = res.elapsedMs;
    if (auto f = compatibleFailure(res)) {
        if (token) f->message = redactSecrets(QString::fromStdString(f->message), {token->trimmed()}).toStdString();
        return fail(*f);
    }
    QJsonParseError pe;
    const auto doc = QJsonDocument::fromJson(res.body, &pe);
    if (pe.error != QJsonParseError::NoError || !doc.isObject() || !doc.object()["data"].isArray())
        return fail(makeFailure(FailureKind::MalformedResponse, "models.malformed", "the model list is not in the expected shape", res.status));
    for (const auto& v : doc.object()["data"].toArray()) {
        const auto o = v.toObject();
        const QString id = o["id"].toString().trimmed().left(256);
        if (id.isEmpty()) continue;
        if (static_cast<int>(out.models.size()) >= kMaxListedModels) {
            out.truncated = true;
            break;
        }
        out.models.push_back(id);
        // The OpenAI list shape has no model type; some servers add "type" (e.g. "embeddings"). Embedding models
        // are labeled by type or by "embed" in the id and kept out of chat selection.
        ListedModel m{id, true, {}};
        if (o["type"].toString().contains("embed", Qt::CaseInsensitive) || id.contains("embed", Qt::CaseInsensitive)) {
            m.chat = false;
            m.note = "embedding model (not usable for chat)";
        }
        if (m.chat) out.chatModels.push_back(id);
        out.entries.push_back(m);
    }
    out.ok = true;
    return out;
}

QString compatibleTokenTarget(const QString& baseUrl) {
    const QUrl u(baseUrl);
    const int port = u.port(u.scheme().compare("https", Qt::CaseInsensitive) == 0 ? 443 : 80);
    return QLatin1String(kCompatibleTokenPrefix) + QString("%1:%2").arg(u.host().toLower()).arg(port);
}

QStringList compatibleTokenTargets(const QString& baseUrl) {
    QStringList targets{compatibleTokenTarget(baseUrl)};
    const QStringList here{QStringLiteral("127.0.0.1"), QStringLiteral("localhost"), QStringLiteral("::1")};
    QUrl u(baseUrl);
    if (!here.contains(u.host().toLower())) return targets;
    for (const QString& host : here) {
        u.setHost(host);
        const QString target = compatibleTokenTarget(u.toString());
        if (!targets.contains(target)) targets.append(target);
    }
    return targets;
}

SecretSource makeCompatibleTokenSource(std::shared_ptr<CredentialStore> store, QString target) {
    return [store = std::move(store), target = std::move(target)]() -> std::optional<QString> {
        if (!store) return std::nullopt;
        auto v = store->read(target);
        if (!v || v->trimmed().isEmpty()) return std::nullopt;
        mg::ai::registerSessionSecret(v->trimmed().toStdString());  // MG-4613: masked wherever it could show
        return v->trimmed();
    };
}

Result<bool> writeCompatibleToken(CredentialStore& store, const QString& baseUrl, const QString& token) {
    const auto v = validateCompatibleToken(token);
    if (!v.ok()) return Result<bool>::fail(v.error().code, v.error().message);
    const QString t = v.value();
    const QUrl u(baseUrl);
    if (u.scheme().compare("https", Qt::CaseInsensitive) != 0 && !endpointIsLoopback(baseUrl))
        return Result<bool>::fail("cred.token_needs_tls", "a token for a server on another computer needs an https address");
    mg::ai::registerSessionSecret(t.toStdString());
    const QString target = compatibleTokenTarget(baseUrl);
    auto w = store.write(target, t);
    if (!w) return Result<bool>::fail(w.error().code, redactSecrets(QString::fromStdString(w.error().message), {t}).toStdString());
    if (store.read(target) != std::optional<QString>(t))
        return Result<bool>::fail("cred.write_failed", "the token is not in the credential store after it was written");
    return true;
}

}  // namespace mg::qt
