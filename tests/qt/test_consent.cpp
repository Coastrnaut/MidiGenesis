// MG-171 network consent: no outbound request before an affirmative opt-in; revoking cancels the request in
// flight and every queued request. All traffic goes to 127.0.0.1 mock servers with a fake key.
#include "mg_test_main.h"
#include <QFile>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/llm.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
ClaudeConfig claudeFor(const MockHttpServer& s, int timeoutMs = 3000) {
    ClaudeConfig c;
    c.baseUrl = QString("http://127.0.0.1:%1").arg(s.port());
    c.model = "claude-test-model";
    c.timeoutMs = timeoutMs;
    c.network.mode = NetworkMode::LocalOnly;
    c.credential = [] { return std::optional<QString>(QStringLiteral("test-key-not-real-0000")); };
    c.consent = [] { return true; };  // the ConsentGatedProvider under test supplies the gate
    return c;
}
ConsentRequest consentFor(const ClaudeMessagesProvider& p, const MockHttpServer& s) {
    ConsentRequest r;
    r.providerName = QString::fromStdString(p.name());
    r.destination = QString("http://127.0.0.1:%1").arg(s.port());
    r.dataCategories = defaultDataCategories();
    r.model = "claude-test-model";
    r.maxOutputTokensPerRequest = 256;
    r.maxRequestsPerSession = 5;
    r.costNote = "Billed by the provider per token; no estimate available";
    return r;
}
StructuredRequest req(int maxTokens = 64) {
    StructuredRequest r;
    r.turns = {{"user", "hello"}};
    r.maxTokens = maxTokens;
    return r;
}
const QByteArray kOk = R"({"type":"message","role":"assistant","model":"claude-test-model","content":[{"type":"text","text":"ok"}],"stop_reason":"end_turn"})";
}  // namespace

class TestConsent : public QObject {
    Q_OBJECT
private slots:
    void noRequestBeforeOptIn();
    void directProviderRequiresConsent();
    void sessionGrantIsNotPersisted();
    void persistentGrantSurvivesAndRevokes();
    void oldStateBringsNoConsentBack();
    void undoOfAConnectionIsNoWithdrawal();
    void listenersMayLetGoWhenTheWithdrawalIsOver();
    void consentIsPerDestinationAndModel();
    void limitsAreEnforced();
    void revokeCancelsInFlightAndQueuedWork();
    void localProvidersNeedNoConsent();
    void descriptionShowsEverything();
};

void TestConsent::noRequestBeforeOptIn() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = kOk;
    ClaudeMessagesProvider claude(claudeFor(srv));
    ConsentStore store(d.filePath("s.ini"));
    ConsentGatedProvider gated(claude, store, consentFor(claude, srv));
    auto r = gated.send(req());
    QVERIFY(!r.ok);
    QCOMPARE(r.failure.kind, FailureKind::ConsentRequired);
    QVERIFY(!r.failure.retryable);
    QTest::qWait(150);
    QCOMPARE(srv.connections, 0);
    store.grant(gated.request(), ConsentScope::Session);
    QVERIFY(gated.send(req()).ok);
    QCOMPARE(srv.connections, 1);
}

// Without the gate wrapper, the adapters themselves refuse remote use until consent exists.
void TestConsent::directProviderRequiresConsent() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = kOk;
    ConsentStore store(d.filePath("s.ini"));
    ClaudeConfig cfg = claudeFor(srv);
    cfg.consent = nullptr;  // no consent source at all
    {
        ClaudeMessagesProvider none(cfg);
        auto r = none.send(req());
        QCOMPARE(r.failure.kind, FailureKind::ConsentRequired);
        QCOMPARE(r.failure.code, std::string("consent.required"));
    }
    ClaudeMessagesProvider probe(cfg);
    const auto cr = consentFor(probe, srv);
    cfg.consent = consentCheckFor(store, cr);
    ClaudeMessagesProvider bound(cfg);
    QCOMPARE(bound.send(req()).failure.kind, FailureKind::ConsentRequired);
    QTest::qWait(150);
    QCOMPARE(srv.connections, 0);
    store.grant(cr, ConsentScope::Session);
    auto ok = bound.send(req());
    QVERIFY2(ok.ok, describeFailure(ok.failure).c_str());
    QCOMPARE(srv.connections, 1);
    store.revoke(cr);
    QCOMPARE(bound.send(req()).failure.kind, FailureKind::ConsentRequired);
    QCOMPARE(srv.connections, 1);
    // A remote OpenAI-compatible endpoint is gated the same way; loopback endpoints are not.
    LlmEndpointConfig remote;
    remote.baseUrl = "https://llm.example.org/v1";
    remote.model = "m";
    remote.network.mode = NetworkMode::ApprovedRemote;
    remote.network.allowlist.push_back({"llm.example.org", 443, "compatible", false});
    OpenAiCompatibleProvider compat(remote);
    QCOMPARE(compat.send(req()).failure.kind, FailureKind::ConsentRequired);
    LlmEndpointConfig local;
    local.baseUrl = srv.url();
    local.model = "m";
    local.network.mode = NetworkMode::LocalOnly;
    OpenAiCompatibleProvider loop(local);
    QVERIFY(loop.send(req()).failure.kind != FailureKind::ConsentRequired);
}

void TestConsent::sessionGrantIsNotPersisted() {
    QTemporaryDir d;
    MockHttpServer srv;
    ClaudeMessagesProvider claude(claudeFor(srv));
    const auto cr = consentFor(claude, srv);
    {
        ConsentStore s(d.filePath("s.ini"));
        s.grant(cr, ConsentScope::Session);
        QCOMPARE(s.grantFor(cr), ConsentScope::Session);
    }
    ConsentStore again(d.filePath("s.ini"));  // a new session
    QCOMPARE(again.grantFor(cr), ConsentScope::None);
}

void TestConsent::persistentGrantSurvivesAndRevokes() {
    QTemporaryDir d;
    MockHttpServer srv;
    ClaudeMessagesProvider claude(claudeFor(srv));
    const auto cr = consentFor(claude, srv);
    {
        ConsentStore s(d.filePath("s.ini"));
        s.grant(cr, ConsentScope::Persistent);
    }
    ConsentStore again(d.filePath("s.ini"));
    QCOMPARE(again.grantFor(cr), ConsentScope::Persistent);
    QFile f(again.storePath());  // MG-896: persistent grants live in the shared consent store beside the settings file
    QVERIFY(f.open(QIODevice::ReadOnly));
    QVERIFY(!f.readAll().contains("test-key-not-real"));  // consent records hold no secrets
    f.close();  // a reader holding the store open would block the atomic replace on Windows
    again.revoke(cr);
    QCOMPARE(again.grantFor(cr), ConsentScope::None);
    ConsentStore third(d.filePath("s.ini"));
    QCOMPARE(third.grantFor(cr), ConsentScope::None);
    third.grant(cr, ConsentScope::Persistent);
    third.revokeAll();
    QCOMPARE(ConsentStore(d.filePath("s.ini")).grantFor(cr), ConsentScope::None);
}

// MG-4365 US1: another program writes back what it had read before the withdrawal. The consent stays withdrawn, in this window
// and after a restart; only a new yes counts, and it notes the withdrawal.
void TestConsent::oldStateBringsNoConsentBack() {
    QTemporaryDir d;
    MockHttpServer srv;
    ClaudeMessagesProvider claude(claudeFor(srv));
    const auto cr = consentFor(claude, srv);
    ConsentStore window(d.filePath("s.ini"));
    window.grant(cr, ConsentScope::Persistent);
    const auto bytes = [&] {
        QFile f(window.storePath());
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    };
    const QByteArray old = bytes();
    QVERIFY(!old.contains("after"));
    const WithdrawalResult w = window.revoke(cr);
    QVERIFY(!w.notStored && w.leftover.isEmpty() && w.hadConsent);
    {
        QFile f(window.storePath());
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(old) == old.size());
    }
    QCOMPARE(window.grantFor(cr), ConsentScope::None);
    ConsentStore restarted(d.filePath("s.ini"));
    QCOMPARE(restarted.grantFor(cr), ConsentScope::None);
    ConsentGatedProvider gated(claude, restarted, cr);
    QCOMPARE(gated.send(req()).failure.kind, FailureKind::ConsentRequired);
    QCOMPARE(srv.connections, 0);
    restarted.grant(cr, ConsentScope::Persistent);
    QCOMPARE(window.grantFor(cr), ConsentScope::Persistent);
    QVERIFY(bytes().contains("\"after\": 1"));
}

// MG-4365 T010: a failed connection takes its own consent back. That is no withdrawal by the person: no entry is written, and a
// consent that builds on the same model stays.
void TestConsent::undoOfAConnectionIsNoWithdrawal() {
    QTemporaryDir d;
    MockHttpServer srv;
    ClaudeMessagesProvider claude(claudeFor(srv));
    const auto cr = consentFor(claude, srv);
    ConsentStore store(d.filePath("s.ini"));
    auto other = cr;
    other.model = "another-model";
    store.grant(other, ConsentScope::Persistent);
    for (const ConsentScope scope : {ConsentScope::Persistent, ConsentScope::Session}) {
        store.grant(cr, scope);
        store.undoGrant(cr);
        QCOMPARE(store.grantFor(cr), ConsentScope::None);
    }
    QCOMPARE(store.grantFor(other), ConsentScope::Persistent);
    QVERIFY(!QFile::exists(d.filePath("consent-withdrawals")));
    // Another window gave the same consent meanwhile: that one is the person's own and stays.
    store.grant(cr, ConsentScope::Persistent);
    QTest::qWait(20);
    ConsentStore window(d.filePath("s.ini"));
    window.grant(cr, ConsentScope::Persistent);
    store.undoGrant(cr);
    QCOMPARE(window.grantFor(cr), ConsentScope::Persistent);
}

// MG-4353 T003: the listener for "the withdrawal is over" comes once, after all others, and may let go of a provider that listens
// itself. A listener that is removed meanwhile is not called any more.
void TestConsent::listenersMayLetGoWhenTheWithdrawalIsOver() {
    QTemporaryDir d;
    MockHttpServer srv;
    ClaudeMessagesProvider claude(claudeFor(srv));
    const auto cr = consentFor(claude, srv);
    ConsentStore store(d.filePath("s.ini"));
    auto other = cr;
    other.model = "another-model";
    QStringList heard;
    int second = 0;
    auto gated = std::make_unique<ConsentGatedProvider>(claude, store, cr);
    store.addWithdrawalOverListener([&] {
        heard << "over";
        gated.reset();
    });
    store.addRevocationListener([&](const QString&) {
        heard << "first";
        store.removeRevocationListener(second);
    });
    second = store.addRevocationListener([&](const QString&) { heard << "removed"; });
    store.addRevocationListener([&](const QString&) { heard << "last"; });
    store.grant(cr, ConsentScope::Session);
    QVERIFY(store.revoke(cr).hadConsent);
    QCOMPARE(heard, (QStringList{"first", "last", "over"}));
    QVERIFY(!gated);
    // Several consents are taken back at once: still one end.
    store.grant(cr, ConsentScope::Session);
    store.grant(other, ConsentScope::Persistent);
    heard.clear();
    QVERIFY(store.revokeAll().hadConsent);
    QCOMPARE(heard.count("over"), 1);
    QCOMPARE(heard.last(), QString("over"));
    QVERIFY(heard.count("last") >= 2 && !heard.contains("removed"));
}

void TestConsent::consentIsPerDestinationAndModel() {
    QTemporaryDir d;
    MockHttpServer srv;
    ClaudeMessagesProvider claude(claudeFor(srv));
    ConsentStore store(d.filePath("s.ini"));
    auto cr = consentFor(claude, srv);
    store.grant(cr, ConsentScope::Session);
    auto otherModel = cr;
    otherModel.model = "another-model";
    QCOMPARE(store.grantFor(otherModel), ConsentScope::None);
    auto otherHost = cr;
    otherHost.destination = "https://llm.example.org:443";
    QCOMPARE(store.grantFor(otherHost), ConsentScope::None);
}

void TestConsent::limitsAreEnforced() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.body = kOk;
    ClaudeMessagesProvider claude(claudeFor(srv));
    ConsentStore store(d.filePath("s.ini"));
    auto cr = consentFor(claude, srv);
    cr.maxRequestsPerSession = 2;
    ConsentGatedProvider gated(claude, store, cr);
    store.grant(cr, ConsentScope::Session);
    QCOMPARE(gated.send(req(1000)).failure.kind, FailureKind::LimitExceeded);  // above 256 consented tokens
    QVERIFY(gated.send(req()).ok);
    QVERIFY(gated.send(req()).ok);
    QCOMPARE(gated.send(req()).failure.kind, FailureKind::LimitExceeded);
    QCOMPARE(srv.connections, 2);

    // MG-4735: a request that a layer further in refused never left, so it uses up nothing of the limit.
    ConsentStore later(d.filePath("later.ini"));
    ConsentGatedProvider inner(claude, later, cr);
    ConsentGatedProvider outer(inner, store, cr);
    for (int i = 0; i < 3; ++i) QCOMPARE(outer.send(req()).failure.kind, FailureKind::ConsentRequired);
    later.grant(cr, ConsentScope::Session);
    QVERIFY(outer.send(req()).ok);
    QVERIFY(outer.send(req()).ok);
    QCOMPARE(outer.send(req()).failure.code, std::string("consent.max_requests"));
    QCOMPARE(srv.connections, 4);
}

void TestConsent::revokeCancelsInFlightAndQueuedWork() {
    QTemporaryDir d;
    MockHttpServer srv;
    srv.silent = true;  // the first request stays in flight until it is cancelled
    ClaudeMessagesProvider claude(claudeFor(srv, 20000));
    ConsentStore store(d.filePath("s.ini"));
    ConsentGatedProvider gated(claude, store, consentFor(claude, srv));
    store.grant(gated.request(), ConsentScope::Persistent);
    ProviderWorkQueue queue(gated);
    std::vector<StructuredResponse> results;
    for (int i = 0; i < 3; ++i) queue.enqueue(req(), [&](const StructuredResponse& r) { results.push_back(r); });
    QCOMPARE(queue.pending(), 3);
    // The revocation comes once the whole request is at the server, which never answers it. It writes to the disk on this same
    // thread, so the 2 s of SC-002 start when it is done: `late` fires only if the request is still running then. A cancel that
    // is noticed in time is due first, also on a machine that stands still for a while (Qt runs due timers in their order).
    bool tooLate = false;
    QTimer late, asked;
    late.setSingleShot(true);
    QObject::connect(&late, &QTimer::timeout, [&] { tooLate = true; });
    QObject::connect(&asked, &QTimer::timeout, [&] {
        if (srv.requests.isEmpty()) return;
        asked.stop();
        store.revoke(gated.request());
        late.start(2000);
    });
    asked.start(10);
    queue.runAll();
    QVERIFY2(!asked.isActive(), "the request ended before the consent was revoked");
    QVERIFY2(!tooLate, "2 s after the revocation the request was still running");
    QCOMPARE(results.size(), std::size_t(3));
    QCOMPARE(results[0].failure.kind, FailureKind::Cancelled);
    QCOMPARE(results[1].failure.kind, FailureKind::ConsentRequired);
    QCOMPARE(results[2].failure.kind, FailureKind::ConsentRequired);
    QCOMPARE(results[1].failure.code, std::string("consent.revoked"));
    QCOMPARE(srv.connections, 1);
    QCOMPARE(srv.requests.size(), 1);
    QCOMPARE(store.grantFor(gated.request()), ConsentScope::None);
    QVERIFY(gated.revoked());
}

void TestConsent::localProvidersNeedNoConsent() {
    QTemporaryDir d;
    ConsentStore store(d.filePath("s.ini"));
    ScriptedModelProvider local("local-mock", localCompatibleCapabilities(false), {});
    ConsentRequest cr;
    cr.providerName = "local-mock";
    cr.destination = "http://127.0.0.1:1234";
    ConsentGatedProvider gated(local, store, cr);
    // Not refused for consent (the empty script makes it a malformed mock reply instead).
    QCOMPARE(gated.send(req()).failure.kind, FailureKind::MalformedResponse);
    ScriptedModelProvider remoteMock("claude-mock", claudeCapabilities(), {});
    ConsentGatedProvider gatedRemote(remoteMock, store, cr);
    QCOMPARE(gatedRemote.send(req()).failure.kind, FailureKind::ConsentRequired);
    QCOMPARE(remoteMock.calls(), 0);
}

void TestConsent::descriptionShowsEverything() {
    ConsentRequest cr;
    cr.providerName = "claude@api.anthropic.com";
    cr.destination = "https://api.anthropic.com:443";
    cr.dataCategories = defaultDataCategories();
    cr.model = "user-selected-model";
    cr.maxOutputTokensPerRequest = 2048;
    cr.maxRequestsPerSession = 20;
    cr.costNote = "Billed per token by the provider";
    const QString s = describeConsentRequest(cr);
    for (const QString& part : {QString("https://api.anthropic.com:443"), QString("user-selected-model"), QString("2048"), QString("20 requests"),
                                QString("Billed per token"), defaultDataCategories().front()})
        QVERIFY2(s.contains(part), qPrintable(part));
    QVERIFY(defaultDataCategories().join(" ").contains("no audio"));
}

MG_QTEST_GUILESS_MAIN(test_consent, TestConsent)
#include "test_consent.moc"
