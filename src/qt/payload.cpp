// MG-179 payload preview: same builders and same sanitising as the real request; no network, no credential read.
#include "midigenesis/qt/payload.h"

#include <QHostAddress>
#include <QSysInfo>
#include <QUrl>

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
    for (const QString& v : {qEnvironmentVariable("USERNAME"), qEnvironmentVariable("COMPUTERNAME"), QSysInfo::machineHostName()}) {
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
    pv.provider = "claude@" + QUrl(c.baseUrl).authority();
    pv.model = c.model.trimmed();
    const auto sanitized = mg::ai::sanitizeRequest(req, p, &pv.report);
    pv.headers = {{"anthropic-version", c.apiVersion.toUtf8()}, {"authorization", "Bearer [REDACTED]"}, {"content-type", "application/json"}};
    pv.body = buildMessagesBody(sanitized, pv.model, false, c.effort);
    pv.retention = mg::ai::retentionDisclosure(mg::ai::ProviderKind::Claude, true);
    return pv;
}

PayloadPreview previewCompatiblePayload(const LlmEndpointConfig& c, const mg::ai::StructuredRequest& req, const mg::ai::PrivacyPolicy& p) {
    PayloadPreview pv;
    pv.decision = evaluateEndpoint(c.baseUrl, c.network);
    QUrl url = pv.decision.allowed ? pv.decision.url : QUrl(c.baseUrl);
    url.setPath(url.path().endsWith('/') ? url.path() + "chat/completions" : url.path() + "/chat/completions");
    describeDestination(pv, url.toString());
    pv.provider = "openai-compatible@" + QUrl(c.baseUrl).authority();
    pv.model = req.model.empty() ? c.model.trimmed() : QString::fromStdString(req.model);
    const auto sanitized = mg::ai::sanitizeRequest(req, p, &pv.report);
    pv.headers = {{"content-type", "application/json"}};
    if (c.apiToken) pv.headers.push_back({"authorization", "Bearer [REDACTED]"});  // the token itself is not read
    pv.body = buildChatCompletionsBody(sanitized, pv.model, c.temperature, c.topP);
    pv.retention = mg::ai::retentionDisclosure(mg::ai::ProviderKind::LocalCompatible, pv.leavesComputer);
    return pv;
}

}  // namespace mg::qt
