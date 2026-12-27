// MG-179 payload preview: same builders and same sanitising as the real request; no network, no credential read.
#include "midigenesis/qt/payload.h"

#include <QCryptographicHash>
#include <QHostAddress>
#include <QJsonDocument>
#include <QSysInfo>
#include <QUrl>

#include "midigenesis/qt/claude_batch.h"
#include "midigenesis/qt/credentials.h"

namespace mg::qt {

namespace {
bool loopbackHost(const QString& host) {
    if (host.compare("localhost", Qt::CaseInsensitive) == 0) return true;
    QHostAddress a;
    return a.setAddress(host) && a.isLoopback();
}
void describeDestination(PayloadPreview& pv, const QString& url) {
    const QUrl u(url);
    const QString hostPort = u.host() + ":" + QString::number(u.port(u.scheme().compare("https", Qt::CaseInsensitive) == 0 ? 443 : 80));
    pv.leavesComputer = !loopbackHost(u.host());
    pv.destination = pv.leavesComputer ? hostPort : "this computer (" + hostPort + ")";
}
}  // namespace

mg::ai::PrivacyPolicy defaultPrivacyPolicy() {
    mg::ai::PrivacyPolicy p;
    // macOS and Linux keep the account name in USER or LOGNAME. A general account name there says nothing about the person
    // and is also a music or everyday word ("root" of a chord), so it is kept.
    const auto posixUser = [](const char* variable) {
        const QString name = qEnvironmentVariable(variable).trimmed();
        for (const char* general : {"root", "user", "admin", "guest"})
            if (name.compare(QLatin1String(general), Qt::CaseInsensitive) == 0) return QString();
        return name;
    };
    for (const QString& v : {qEnvironmentVariable("USERNAME"), posixUser("USER"), posixUser("LOGNAME"), qEnvironmentVariable("COMPUTERNAME"),
                             QSysInfo::machineHostName()}) {
        const QString t = v.trimmed();
        if (t.size() < 3) continue;
        bool dup = false;
        for (const auto& e : p.personalTerms) dup = dup || QString::fromStdString(e).compare(t, Qt::CaseInsensitive) == 0;
        if (!dup) p.personalTerms.push_back(t.toStdString());
    }
    return p;
}

PayloadPreview previewClaudePayload(const ClaudeConfig& c, const mg::ai::StructuredRequest& req, const mg::ai::PrivacyPolicy& p) {
    PayloadPreview pv;
    QString base = c.baseUrl;
    while (base.endsWith('/')) base.chop(1);
    const QString url = base + "/v1/messages";
    pv.decision = evaluateEndpoint(url, c.network);
    describeDestination(pv, url);
    pv.provider = "claude@" + hostAndPort(c.baseUrl);
    pv.model = c.model.trimmed();
    const auto sanitized = mg::ai::sanitizeRequest(req, p, &pv.report);
    pv.headers = {{"anthropic-version", c.apiVersion.toUtf8()}, {"authorization", "Bearer [REDACTED]"}, {"content-type", "application/json"}};
    if (c.stream) pv.headers.push_back({"accept", "text/event-stream"});
    pv.streaming = c.stream;  // MG-487: the streaming body is a different body; preview exactly what is sent
    pv.body = buildMessagesBody(sanitized, pv.model, c.stream, c.effort);
    pv.url = url;
    pv.bodySha256 = payloadDigest(pv.body);
    pv.retention = mg::ai::retentionDisclosure(mg::ai::ProviderKind::Claude, true);
    return pv;
}

PayloadPreview previewClaudeBatchPayload(const ClaudeConfig& c, const std::vector<mg::ai::BatchItem>& items, const mg::ai::PrivacyPolicy& p) {
    PayloadPreview pv;
    pv.url = batchSubmitUrl(c.baseUrl);
    pv.decision = evaluateEndpoint(pv.url, c.network);
    describeDestination(pv, pv.url);
    pv.provider = "claude@" + hostAndPort(c.baseUrl);
    pv.model = c.model.trimmed();
    pv.headers = {{"anthropic-version", c.apiVersion.toUtf8()}, {"authorization", "Bearer [REDACTED]"}, {"content-type", "application/json"}};
    std::vector<mg::ai::BatchItem> clean;
    for (const auto& i : items) clean.push_back({i.name, mg::ai::sanitizeRequest(i.request, p, &pv.report)});
    pv.body = buildBatchBody(clean, c);
    pv.bodySha256 = payloadDigest(pv.body);
    pv.retention = mg::ai::claudeBatchRetention();
    return pv;
}

PayloadPreview previewCompatiblePayload(const LlmEndpointConfig& c, const mg::ai::StructuredRequest& req, const mg::ai::PrivacyPolicy& p) {
    PayloadPreview pv;
    pv.decision = evaluateEndpoint(c.baseUrl, c.network);
    QUrl url = pv.decision.allowed ? pv.decision.url : QUrl(c.baseUrl);
    url.setPath(url.path().endsWith('/') ? url.path() + "chat/completions" : url.path() + "/chat/completions");
    describeDestination(pv, url.toString());
    pv.provider = "openai-compatible@" + hostAndPort(c.baseUrl);
    pv.model = req.model.empty() ? c.model.trimmed() : QString::fromStdString(req.model);
    const auto sanitized = mg::ai::sanitizeRequest(req, p, &pv.report);
    pv.headers = {{"content-type", "application/json"}};
    if (c.apiToken) pv.headers.push_back({"authorization", "Bearer [REDACTED]"});  // the token itself is not read
    pv.body = buildChatCompletionsBody(sanitized, pv.model, c.temperature, c.topP);
    pv.url = url.toString();
    pv.bodySha256 = payloadDigest(pv.body);
    pv.retention = mg::ai::retentionDisclosure(mg::ai::ProviderKind::LocalCompatible, pv.leavesComputer);
    return pv;
}

// ---------------- MG-487 ----------------
QString payloadDigest(const QByteArray& body) {
    return QString::fromLatin1(QCryptographicHash::hash(body, QCryptographicHash::Sha256).toHex());
}

QString renderPayloadPreview(const PayloadPreview& p) {
    QString s;
    s += QStringLiteral("Destination: %1%2\n").arg(p.destination, p.leavesComputer ? QStringLiteral(" (leaves this computer)") : QString());
    s += QStringLiteral("Provider: %1\nModel: %2\n").arg(p.provider, p.model.isEmpty() ? QStringLiteral("(none selected)") : p.model);
    s += p.decision.allowed ? QStringLiteral("Network policy: allowed\n")
                            : QStringLiteral("Network policy: refused (%1); nothing would be sent\n").arg(p.decision.reason);
    s += QStringLiteral("Request: POST %1%2\n").arg(p.url, p.streaming ? QStringLiteral(" (streaming)") : QString());
    s += QStringLiteral("Fingerprint (SHA-256 of the exact body): %1\n").arg(p.bodySha256);
    s += QStringLiteral("Redacted before sending: %1 path(s), %2 e-mail address(es), %3 secret(s), %4 personal term(s)%5\n")
             .arg(p.report.paths)
             .arg(p.report.emails)
             .arg(p.report.secrets)
             .arg(p.report.personal)
             .arg(!p.report.tooLong() ? QString()
                  : p.report.withheld ? QStringLiteral("; a text is too long to be checked: this request would be refused, not cut")
                                      : QStringLiteral("; a text has %1 bytes, over the limit of %2: this request would be refused, not cut")
                                            .arg(p.report.longestText)
                                            .arg(p.report.textLimit));  // MG-4314
    if (!p.retention.summary.empty()) s += QStringLiteral("Retention: %1\n").arg(QString::fromStdString(p.retention.summary));
    s += QStringLiteral("\nHeaders:\n");
    for (const auto& [name, value] : p.headers) {
        // Credentials are never part of a preview; mask defensively should a caller add one.
        const bool secret = name.compare("authorization", Qt::CaseInsensitive) == 0 || name.compare("x-api-key", Qt::CaseInsensitive) == 0;
        const QByteArray shown = secret && !value.contains("[REDACTED]") ? QByteArray("[REDACTED]") : value;
        s += QStringLiteral("  %1: %2\n").arg(QString::fromLatin1(name), QString::fromUtf8(shown));
    }
    s += QStringLiteral("\nBody:\n");
    QJsonParseError pe;
    const auto doc = QJsonDocument::fromJson(p.body, &pe);
    s += pe.error == QJsonParseError::NoError ? QString::fromUtf8(doc.toJson(QJsonDocument::Indented)) : QString::fromUtf8(p.body);
    return redactSecrets(s, {});  // belt and braces: key-like tokens and registered session secrets never shown
}

Result<bool> PayloadApproval::approve(const PayloadPreview& p) {
    if (!p.decision.allowed) return Result<bool>::fail("payload.policy_refused", "the network policy refuses this request; it cannot be approved");
    if (p.body.isEmpty()) return Result<bool>::fail("payload.empty", "there is no payload to approve");
    std::lock_guard lock(m_);
    armed_ = true;
    digest_ = payloadDigest(p.body);  // recomputed: the approval never trusts a digest field it did not compute
    url_ = p.url;
    return true;
}

void PayloadApproval::clear() {
    std::lock_guard lock(m_);
    armed_ = false;
    digest_.clear();
    url_.clear();
}

bool PayloadApproval::armed() const {
    std::lock_guard lock(m_);
    return armed_;
}

std::optional<mg::ai::ProviderFailure> PayloadApproval::consume(const QByteArray& body, const QString& url) {
    using mg::ai::FailureKind;
    std::lock_guard lock(m_);
    if (!armed_)
        return mg::ai::makeFailure(FailureKind::PolicyRefused, "payload.not_approved",
                                   "this request needs an approved payload preview first; nothing was sent");
    armed_ = false;  // single use, whatever the outcome
    if (payloadDigest(body) != digest_ || url != url_)
        return mg::ai::makeFailure(FailureKind::PolicyRefused, "payload.mismatch",
                                   "the request differs from the approved preview; nothing was sent");
    return std::nullopt;
}

PayloadGate payloadGateFor(std::shared_ptr<PayloadApproval> approval) {
    return [approval = std::move(approval)](const QByteArray& body, const QString& url) -> std::optional<mg::ai::ProviderFailure> {
        if (!approval) return mg::ai::makeFailure(mg::ai::FailureKind::PolicyRefused, "payload.not_approved", "no payload approval; nothing was sent");
        return approval->consume(body, url);
    };
}

}  // namespace mg::qt
