// MG-3801: the batch route to Claude (see claude_batch.h). No network object is created here.
#include "midigenesis/qt/claude_batch.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>

#include <algorithm>
#include <optional>
#include <utility>

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/llm.h"

namespace mg::qt {

using mg::ai::BatchSubmitReply;
using mg::ai::FailureKind;
using mg::ai::makeFailure;

namespace {
QString trimmedBase(QString base) {
    base = base.trimmed();
    while (base.endsWith('/')) base.chop(1);
    return base;
}

// The name becomes part of an address, so only these characters are taken.
bool usableBatchName(const QString& id) {
    return !id.isEmpty() && id.size() <= 128 && std::all_of(id.begin(), id.end(), [](QChar c) {
        return (c >= u'a' && c <= u'z') || (c >= u'A' && c <= u'Z') || (c >= u'0' && c <= u'9') || c == u'-' || c == u'_';
    });
}

QJsonObject batchObject(const QByteArray& body) {
    const QJsonObject o = QJsonDocument::fromJson(body).object();
    return o["type"].toString() == "message_batch" && usableBatchName(o["id"].toString()) ? o : QJsonObject();
}

// MG-4316: the description names the time at which a stop was begun, also after the batch has ended.
bool stopBegun(const QJsonObject& batch) { return batch["processing_status"].toString() == "canceling" || !batch["cancel_initiated_at"].toString().isEmpty(); }

// Of a stop: only a request error is a definite no. After any other end the provider may have done what was asked.
bool definiteNo(int status) { return status >= 400 && status < 500 && status != 408; }

// The documented status of an error type, so that a failed request reads and books like a failed normal request.
int statusOfErrorType(const QString& type) {
    static const std::pair<const char*, int> known[] = {{"invalid_request_error", 400}, {"authentication_error", 401}, {"billing_error", 402},
                                                        {"permission_error", 403},      {"not_found_error", 404},      {"request_too_large", 413},
                                                        {"rate_limit_error", 429},      {"timeout_error", 504},        {"overloaded_error", 529}};
    for (const auto& [name, status] : known)
        if (type == QLatin1String(name)) return status;
    return 500;
}

mg::ai::StructuredResponse failed(mg::ai::ProviderFailure f) {
    mg::ai::StructuredResponse r;
    r.usage = f.usage;
    r.failure = std::move(f);
    return r;
}

}  // namespace

bool batchNotTaken(bool left, const std::optional<mg::ai::ProviderFailure>& failure) {
    return !left || (failure && failure->httpStatus >= 400 && mg::ai::keyRingCostWithoutUsage(*failure) == mg::ai::KeyRingCost::Release);
}

mg::ai::StructuredResponse batchItemResponse(const QJsonObject& result, const QString& url) {
    const QString type = result["type"].toString();
    if (type == "succeeded")
        return mg::ai::normalizeResponse(parseMessagesResponse(QJsonDocument(result["message"].toObject()).toJson(QJsonDocument::Compact)));
    if (type == "errored") {
        QJsonObject error = result["error"].toObject();
        if (!error["error"].isObject()) error = QJsonObject{{"type", "error"}, {"error", error}};
        auto f = parseMessagesError(statusOfErrorType(error["error"].toObject()["type"].toString()), QJsonDocument(error).toJson(QJsonDocument::Compact), {}, {});
        markKnownFree(f, url);
        if (isClaudeAddress(url)) f.knownFree = true;  // Claude doesn't bill the failed requests of a batch, whatever the error
        return failed(std::move(f));
    }
    if (type == "canceled") return failed(makeFailure(FailureKind::Cancelled, "batch.canceled", "the batch was stopped before this request was processed"));
    if (type == "expired") return failed(makeFailure(FailureKind::Timeout, "batch.expired", "the batch expired before this request was processed"));
    return failed(makeFailure(FailureKind::MalformedResponse, "batch.result_type", "the result has a type this program does not know"));
}

QString batchSubmitUrl(const QString& baseUrl) { return trimmedBase(baseUrl) + "/v1/messages/batches"; }

QByteArray buildBatchBody(const std::vector<mg::ai::BatchItem>& items, const ClaudeConfig& cfg) {
    QJsonArray requests;
    for (const auto& i : items)
        requests.append(QJsonObject{{"custom_id", QString::fromStdString(i.name)},
                                    {"params", QJsonDocument::fromJson(buildMessagesBody(i.request, cfg.model.trimmed(), false, cfg.effort)).object()}});
    return QJsonDocument(QJsonObject{{"requests", requests}}).toJson(QJsonDocument::Compact);
}

QString addressOrigin(const QString& url) {
    const QUrl u(url.trimmed(), QUrl::StrictMode);
    const QString scheme = u.scheme().toLower();
    if (!u.isValid() || u.host().isEmpty() || !u.userInfo().isEmpty() || (scheme != "http" && scheme != "https")) return {};
    return scheme + "://" + u.host().toLower() + ":" + QString::number(u.port(scheme == "https" ? 443 : 80));
}

ClaudeBatchRoute::ClaudeBatchRoute(ClaudeConfig cfg, qint64 maxResultsBytes) : cfg_(std::move(cfg)), maxResultsBytes_(maxResultsBytes) {}

ClaudeBatchRoute::Answer ClaudeBatchRoute::call(const QByteArray& method, const QString& url, const QByteArray& body, qint64 maxBytes, bool useGate) {
    Answer a;
    auto stop = [&a](const std::string& code, const std::string& why) {
        a.problem = code + ": " + why;
        return a;
    };
    const PolicyDecision decision = evaluateEndpoint(url, cfg_.network);
    if (!decision.allowed) return stop(decision.code.toStdString(), decision.reason.toStdString());
    QByteArray workspace;
    if (!cfg_.workspaceId.trimmed().isEmpty()) {
        const auto w = validateWorkspaceId(cfg_.workspaceId);
        if (!w) return stop("claude.workspace_invalid", w.error().message);
        workspace = w.value().toLatin1();
    }
    if (!cfg_.consent || !cfg_.consent()) return stop("consent.required", "allow network use for this destination and model first");
    const std::optional<QString> key = cfg_.credential ? cfg_.credential() : std::nullopt;
    const QString secret = key ? key->trimmed() : QString();
    if (secret.isEmpty()) return stop("claude.credential_missing", "no Claude API key is available");

    GuardedHttpRequest hr;
    hr.url = url;
    hr.method = method;
    hr.network = cfg_.network;
    hr.liveNetwork = cfg_.liveNetwork;  // MG-2335
    hr.timeoutMs = cfg_.timeoutMs;
    hr.maxResponseBytes = maxBytes;
    hr.body = body;
    hr.shouldCancel = cfg_.cancelRequested;
    hr.headers = {{"anthropic-version", cfg_.apiVersion.toUtf8()}, {"authorization", "Bearer " + secret.toUtf8()}, {"content-type", "application/json"}};
    if (!workspace.isEmpty()) hr.headers.push_back({"anthropic-workspace-id", workspace});
    if (useGate && cfg_.payloadGate)
        if (const auto f = cfg_.payloadGate(hr.body, hr.url)) return stop(f->code, f->message);
    const GuardedHttpResult res = guardedPostJson(hr, cancelled_);
    hr.headers.clear();
    a.left = requestLeft(res);
    std::optional<mg::ai::ProviderFailure> f = transportFailure(res);
    if (!f && res.status >= 400) f = parseMessagesError(res.status, res.body, {}, {});
    if (!f && (res.status < 200 || res.status >= 300)) f = makeFailure(FailureKind::MalformedResponse, "batch.status", "unexpected HTTP status", res.status);
    if (f) {
        markKnownFree(*f, url);
        a.failure = *f;
        a.failure->message.clear();  // may hold what the server echoed
    }
    if (f) return stop(redactSecrets(QString::fromStdString(f->code), {secret}).toStdString(), scrubFailureMessage(f->message, {secret}));
    a.body = res.body;
    a.body.replace(secret.toUtf8(), "[REDACTED]");  // whatever the server echoes, the key is not kept
    return a;
}

BatchSubmitReply ClaudeBatchRoute::submit(const std::vector<mg::ai::BatchItem>& items) {
    using Outcome = BatchSubmitReply::Outcome;
    const std::string model = cfg_.model.trimmed().toStdString();
    for (const auto& i : items)
        if (model.empty() || i.request.model != model) return {Outcome::Refused, "", "claude.model_missing: request " + i.name + " does not name the selected Claude model"};
    if (!cfg_.effort.isEmpty())
        if (const auto e = validateEffort(cfg_.effort); !e) return {Outcome::Refused, "", "claude.effort_invalid: " + e.error().message};
    const Answer a = call("POST", batchSubmitUrl(cfg_.baseUrl), buildBatchBody(items, cfg_), kMaxBatchStatusBytes, true);
    if (!a.problem.empty()) {
        // Only a refusal that costs nothing is a definite no. After any other end the provider may have taken the batch.
        return {batchNotTaken(a.left, a.failure) ? Outcome::Refused : Outcome::Unknown, "", a.problem};
    }
    const QJsonObject batch = batchObject(a.body);
    if (batch.isEmpty()) return {Outcome::Unknown, "", "batch.answer: the provider's answer names no batch"};
    return {Outcome::Accepted, batch["id"].toString().toStdString(), ""};
}

mg::ai::BatchResultsReply ClaudeBatchRoute::results(const std::string& batchId) {
    mg::ai::BatchResultsReply out;
    auto stop = [&out](std::string why) {
        out.results.clear();
        out.ok = out.finished = false;
        out.message = std::move(why) + "; no result was used";
        return out;
    };
    const QString id = QString::fromStdString(batchId);
    if (!usableBatchName(id)) return stop("batch.name: the batch has no usable name");
    const QString address = batchSubmitUrl(cfg_.baseUrl) + "/" + id;
    const Answer status = call("GET", address, {}, kMaxBatchStatusBytes, false);
    out.notFound = status.failure && status.failure->httpStatus == 404;
    if (!status.problem.empty()) return stop(status.problem);
    const QJsonObject batch = batchObject(status.body);
    if (batch["id"].toString() != id) return stop("batch.answer: the provider's answer does not describe this batch");
    out.stopBegun = stopBegun(batch);
    if (batch["processing_status"].toString() != "ended") {
        out.ok = true;
        out.message = "the provider is still working on the batch";
        return out;
    }
    const QString origin = addressOrigin(batch["results_url"].toString());
    if (origin.isEmpty() || origin != addressOrigin(cfg_.baseUrl))
        return stop("batch.results_address: the provider names another address for the results; it was not contacted");
    const Answer answer = call("GET", address + "/results", {}, maxResultsBytes_, false);
    if (!answer.problem.empty()) return stop(answer.problem);
    for (const QByteArray& line : answer.body.split('\n')) {
        if (line.trimmed().isEmpty()) continue;
        if (out.results.size() == mg::ai::kMaxBatchRequests) return stop("batch.results: more results than a batch can hold");
        const QJsonObject o = QJsonDocument::fromJson(line).object();
        if (!o["custom_id"].isString() || !o["result"].isObject()) return stop("batch.results: a result line cannot be read");
        mg::ai::StructuredResponse r = batchItemResponse(o["result"].toObject(), address);
        r.providerName = "claude@" + hostAndPort(cfg_.baseUrl).toStdString();
        r.providerKind = mg::ai::ProviderKind::Claude;
        r.isMock = false;
        r.failure.message = scrubFailureMessage(r.failure.message);
        out.results.push_back({o["custom_id"].toString().toStdString(), std::move(r)});
    }
    out.ok = out.finished = true;
    return out;
}

mg::ai::BatchStopReply ClaudeBatchRoute::cancel(const std::string& batchId) {
    using Outcome = mg::ai::BatchStopReply::Outcome;
    const QString id = QString::fromStdString(batchId);
    if (!usableBatchName(id)) return {Outcome::NotSent, "batch.name: the batch has no usable name"};
    const Answer a = call("POST", batchSubmitUrl(cfg_.baseUrl) + "/" + id + "/cancel", "{}", kMaxBatchStatusBytes, false);
    if (!a.problem.empty()) return {!a.left ? Outcome::NotSent : a.failure && definiteNo(a.failure->httpStatus) ? Outcome::Refused : Outcome::Unknown, a.problem};
    const QJsonObject batch = batchObject(a.body);
    if (batch["id"].toString() != id) return {Outcome::Unknown, "batch.answer: the provider's answer does not describe this batch"};
    if (stopBegun(batch)) return {Outcome::Accepted, ""};
    if (batch["processing_status"].toString() == "ended") return {Outcome::Refused, "the batch had already ended"};
    return {Outcome::Unknown, "batch.answer: the provider's answer does not say that a stop was begun"};
}

}  // namespace mg::qt
