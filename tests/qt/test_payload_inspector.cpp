// MG-487 payload inspector: the preview comes from the very chain that sends, shows the exact minimized wire payload
// after redaction (masked credentials, digest), and an approval binds the SHA-256 of the exact body bytes plus the
// destination URL: what is sent equals what was previewed, a changed, unapproved or reused approval sends nothing.
// All traffic goes to 127.0.0.1 mock servers with fake keys; never a real model.
#include "mg_test_main.h"
#include <QCryptographicHash>
#include <QtTest>
#include <memory>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/provider_factory.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {

const char* kKey = "sk-ant-api03-fake-payload-inspector-0000000000-AA01";
const char* kToken = "local-token-fake-123456789";
const char* kRegistered = "registered-secret-fake-777";

const QByteArray kClaudeOk =
    R"({"type":"message","role":"assistant","model":"claude-test-model","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn"})";
const QByteArray kChatOk =
    R"({"id":"x","model":"local-model","choices":[{"index":0,"message":{"role":"assistant","content":"ok"},"finish_reason":"stop"}],"usage":{"prompt_tokens":3,"completion_tokens":1}})";

ClaudeConfig claudeFor(const MockHttpServer& s) {
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
    c.model = "claude-test-model";
    c.timeoutMs = 3000;
    c.maxTokens = 64;
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [] { return std::optional<QString>(QString(kKey)); };
    c.consent = [] { return true; };
    return c;
}
LlmEndpointConfig localFor(const MockHttpServer& s) {
    LlmEndpointConfig c;
    c.baseUrl = s.url();
    c.model = "local-model";
    c.timeoutMs = 3000;
    c.maxTokens = 64;
    c.network.mode = NetworkMode::LocalOnly;
    c.apiToken = [] { return std::optional<QString>(QString(kToken)); };
    return c;
}
PrivacyPolicy policy() {
    PrivacyPolicy p;
    p.secrets = {kRegistered};
    return p;
}
// The e-mail address is assembled at run time (no address literal in sources, repository hygiene rule).
std::string mail() { return std::string("someone") + "@" + "example.com"; }
StructuredRequest request(const std::string& text = "a calm intro in C major") {
    StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.system = "You are a composer.";
    r.turns = {{"user", text + " (see D:\\Music\\drafts\\song.mid, mail me at " + mail() + ", key " + kKey + ", " + kRegistered + ")", {}, {}}};
    r.maxTokens = 32;
    return r;
}
std::unique_ptr<ProviderChain> chainFor(ProviderChainOptions o) {
    ProviderFactory f;
    auto c = f.build(std::move(o));
    if (!c) qFatal("chain build failed: %s", c.error().message.c_str());
    return std::move(c).take();
}
bool noSecrets(const QString& text) {
    return !text.contains(kKey) && !text.contains(kToken) && !text.contains(kRegistered) && !text.contains(QString::fromStdString(mail())) &&
           !text.contains("D:\\Music");
}

}  // namespace

class PayloadInspectorTest : public QObject {
    Q_OBJECT
private slots:
    void approvedPayloadIsSentByteForByte() {
        MockHttpServer srv;
        srv.body = kChatOk;
        auto approval = std::make_shared<PayloadApproval>();
        ProviderChainOptions o;
        o.local = localFor(srv);
        o.privacy = policy();
        o.payloadApproval = approval;
        auto chain = chainFor(std::move(o));
        const auto pv = chain->previewPayload(request());
        QVERIFY(pv.decision.allowed);
        QCOMPARE(pv.bodySha256, payloadDigest(pv.body));
        QCOMPARE(pv.bodySha256.size(), 64);
        QCOMPARE(pv.bodySha256, pv.bodySha256.toLower());
        QVERIFY(approval->approve(pv));
        QVERIFY(approval->armed());
        const auto r = chain->send(request());
        QVERIFY2(r.ok, describeFailure(r.failure).c_str());
        QCOMPARE(srv.connections, 1);
        QCOMPARE(srv.lastBody(), pv.body);
        QCOMPARE(QString::fromLatin1(QCryptographicHash::hash(srv.lastBody(), QCryptographicHash::Sha256).toHex()), pv.bodySha256);
        QVERIFY(!approval->armed());  // single use
        // Reuse: a second send needs a new approval.
        const auto again = chain->send(request());
        QCOMPARE(QString::fromStdString(again.failure.code), QString("payload.not_approved"));
        QCOMPARE(srv.connections, 1);
    }

    void claudeStreamingPreviewIsTheSentBody() {
        MockHttpServer srv;
        srv.chunks = {"event: message_start\ndata: {\"type\":\"message_start\",\"message\":{\"id\":\"m\",\"model\":\"claude-test-model\",\"usage\":{\"input_tokens\":1,\"output_tokens\":0}}}\n\n",
                      "event: content_block_start\ndata: {\"type\":\"content_block_start\",\"index\":0,\"content_block\":{\"type\":\"text\",\"text\":\"\"}}\n\n",
                      "event: content_block_delta\ndata: {\"type\":\"content_block_delta\",\"index\":0,\"delta\":{\"type\":\"text_delta\",\"text\":\"ok\"}}\n\n",
                      "event: content_block_stop\ndata: {\"type\":\"content_block_stop\",\"index\":0}\n\n",
                      "event: message_delta\ndata: {\"type\":\"message_delta\",\"delta\":{\"stop_reason\":\"end_turn\"},\"usage\":{\"output_tokens\":1}}\n\n",
                      "event: message_stop\ndata: {\"type\":\"message_stop\"}\n\n"};
        srv.contentType = "text/event-stream";
        auto approval = std::make_shared<PayloadApproval>();
        ProviderChainOptions o;
        o.claude = claudeFor(srv);
        o.claude->stream = true;
        o.privacy = policy();
        o.payloadApproval = approval;
        auto chain = chainFor(std::move(o));
        const auto pv = chain->previewPayload(request());
        QVERIFY(pv.streaming);
        QVERIFY(pv.body.contains("\"stream\":true"));
        QVERIFY(approval->approve(pv));
        const auto r = chain->send(request());
        QVERIFY2(r.ok, describeFailure(r.failure).c_str());
        QCOMPARE(srv.lastBody(), pv.body);
    }

    void changedPayloadIsRefused() {
        MockHttpServer srv;
        srv.body = kClaudeOk;
        auto approval = std::make_shared<PayloadApproval>();
        ProviderChainOptions o;
        o.claude = claudeFor(srv);
        o.privacy = policy();
        o.payloadApproval = approval;
        auto chain = chainFor(std::move(o));
        QVERIFY(approval->approve(chain->previewPayload(request("a calm intro"))));
        const auto r = chain->send(request("a loud outro"));  // different text after approval
        QCOMPARE(QString::fromStdString(r.failure.code), QString("payload.mismatch"));
        QCOMPARE(int(r.failure.kind), int(FailureKind::PolicyRefused));
        QVERIFY(!r.failure.retryable);
        QCOMPARE(srv.connections, 0);
        QVERIFY(!approval->armed());  // a mismatch disarms
        QVERIFY(noSecrets(QString::fromStdString(r.failure.message)));
        // A destination change is a mismatch too, even with identical bytes.
        const auto pv = chain->previewPayload(request());
        QVERIFY(approval->approve(pv));
        QVERIFY(approval->consume(pv.body, pv.url + "x").has_value());
    }

    void unapprovedSendsNothing() {
        MockHttpServer srv;
        srv.body = kChatOk;
        ProviderChainOptions o;
        o.local = localFor(srv);
        o.payloadApproval = std::make_shared<PayloadApproval>();
        std::vector<ChainRecord> recs;
        ProviderFactory f;
        f.setObserver([&](const ChainRecord& r) { recs.push_back(r); });
        auto chain = std::move(f.build(std::move(o))).take();
        QVERIFY(recs.back().payloadBound);
        const auto r = chain->send(request());
        QCOMPARE(QString::fromStdString(r.failure.code), QString("payload.not_approved"));
        QCOMPARE(srv.connections, 0);
        // Without an approval object the chain is unchanged (NFR-002).
        ProviderChainOptions plain;
        plain.local = localFor(srv);
        auto c2 = std::move(f.build(std::move(plain))).take();
        QVERIFY(!recs.back().payloadBound);
        QVERIFY(c2->send(request()).ok);
        QCOMPARE(srv.connections, 1);
    }

    // Convergence T015: an approval covers one transmission; a budget-layer rate-limit retry is refused, not resent.
    void retryAfterConsumedApprovalIsRefused() {
        MockHttpServer srv;
        srv.script = {MockHttpServer::Reply{429, "Too Many Requests",
                                            R"({"error":{"message":"rate limited","type":"rate_limit_error"}})", "retry-after: 0\r\n"},
                      MockHttpServer::Reply{200, "OK", kChatOk, {}}};
        auto approval = std::make_shared<PayloadApproval>();
        ProviderChainOptions o;
        o.local = localFor(srv);
        o.privacy = policy();
        BudgetLimits lim;
        lim.maxRateLimitRetries = 1;
        o.budget = lim;
        o.payloadApproval = approval;
        auto chain = chainFor(std::move(o));
        QVERIFY(approval->approve(chain->previewPayload(request())));
        const auto r = chain->send(request());
        QVERIFY(!r.ok);
        QCOMPARE(srv.requests.size(), 1);  // the retry never reached the server
        QCOMPARE(QString::fromStdString(r.failure.code), QString("payload.not_approved"));
    }

    void policyRefusedPreviewCannotBeApproved() {
        ClaudeConfig remote;  // official endpoint in local-only mode: refused by policy, never contacted
        remote.model = "claude-test-model";
        remote.network.mode = NetworkMode::LocalOnly;
        remote.consent = [] { return true; };
        ProviderChainOptions o;
        o.claude = remote;
        auto chain = chainFor(std::move(o));
        const auto pv = chain->previewPayload(request());
        QVERIFY(!pv.decision.allowed);
        PayloadApproval a;
        auto res = a.approve(pv);
        QVERIFY(!res);
        QCOMPARE(QString::fromStdString(res.error().code), QString("payload.policy_refused"));
        QVERIFY(!a.armed());
        PayloadPreview empty;
        empty.decision.allowed = true;
        QCOMPARE(QString::fromStdString(a.approve(empty).error().code), QString("payload.empty"));
    }

    void chainPreviewMatchesStandalonePreviewAndHidesSecrets() {
        MockHttpServer srv;
        int reads = 0;
        ClaudeConfig cfg = claudeFor(srv);
        cfg.credential = [&reads] {
            ++reads;
            return std::optional<QString>(QString(kKey));
        };
        ProviderChainOptions o;
        o.claude = cfg;
        o.privacy = policy();
        auto chain = chainFor(std::move(o));
        const auto pv = chain->previewPayload(request());
        QCOMPARE(reads, 0);  // no credential read for a preview
        QCOMPARE(srv.connections, 0);  // no I/O
        QCOMPARE(pv.body, previewClaudePayload(cfg, request(), policy()).body);
        QVERIFY(pv.url.endsWith("/v1/messages"));
        const QString text = renderPayloadPreview(pv);
        QVERIFY(noSecrets(text));
        QVERIFY(noSecrets(QString::fromUtf8(pv.body)));
        for (const auto& [n, v] : pv.headers) QVERIFY(noSecrets(QString::fromUtf8(v)));
        QVERIFY(text.contains("[REDACTED]"));
        QVERIFY(text.contains(pv.bodySha256));
        QVERIFY(text.contains(pv.destination));
        QVERIFY(text.contains("[path]") && text.contains("[email]") && text.contains("[secret]"));
        // The local preview masks the optional bearer token as well.
        const auto lp = previewCompatiblePayload(localFor(srv), request(), policy());
        QVERIFY(noSecrets(renderPayloadPreview(lp)));
    }
};

MG_QTEST_GUILESS_MAIN(test_payload_inspector, PayloadInspectorTest)
#include "test_payload_inspector.moc"
