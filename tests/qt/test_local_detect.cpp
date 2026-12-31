// MG-589 local model auto-detect. Every server here is a SCRIPTED LOOPBACK MOCK (tests/support/mock_http_server.h) on
// a random 127.0.0.1 port: no LM Studio installation, no model, no remote connection, and never port 1234 (the host's
// real LM Studio may be running there and must not be contacted by tests; every detectLocalModels call below sets the
// `ports` override). Response bodies are synthetic fixtures shaped after LM Studio's documented model lists (S1040,
// S1041); the owner-shaped fixture uses the owner's model name and its reported 66048-token loaded context. A mock reply
// is never a real model result.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QTcpServer>
#include <QThread>
#include <QtTest>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/live_call_guard.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/providersettings.h"

using namespace mg;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const char* kFakeToken = "lmstudio-token-fake-000000000";

// LM Studio REST v1 shape (S1040): the owner's model loaded with 66048 tokens, a loaded embedding model, an unloaded LLM.
const QByteArray kOwnerV1 = R"({"models":[
 {"type":"embedding","publisher":"nomic-ai","key":"text-embedding-nomic-embed-text-v1.5","display_name":"Nomic Embed Text v1.5",
  "loaded_instances":[{"id":"text-embedding-nomic-embed-text-v1.5","config":{"context_length":2048}}],"max_context_length":2048,"format":"gguf"},
 {"type":"llm","publisher":"qwen","key":"qwen/qwen3.8-27b","display_name":"Qwen3.8 27B","architecture":"qwen",
  "loaded_instances":[{"id":"qwen/qwen3.8-27b","config":{"context_length":66048,"parallel":1}}],"max_context_length":262144,
  "format":"gguf","capabilities":{"vision":false,"trained_for_tool_use":true}},
 {"type":"llm","publisher":"test","key":"test-model-unloaded","display_name":"Test Unloaded","loaded_instances":[],"max_context_length":32768}
]})";
// LM Studio REST v0 shape (S1041) with the owner-reported loaded_context_length; the embedding model is listed first.
const QByteArray kOwnerV0 = R"({"object":"list","data":[
 {"id":"text-embedding-nomic-embed-text-v1.5","object":"model","type":"embeddings","state":"loaded","max_context_length":2048,"loaded_context_length":2048},
 {"id":"qwen/qwen3.8-27b","object":"model","type":"llm","publisher":"qwen","state":"loaded","max_context_length":262144,"loaded_context_length":66048},
 {"id":"test-model-other","object":"model","type":"vlm","state":"not-loaded","max_context_length":8192}
]})";
const QByteArray kCompatOne = R"({"object":"list","data":[{"id":"test-model-a","object":"model"},{"id":"text-embedding-test","object":"model"}]})";
const QByteArray kCompatTwo = R"({"object":"list","data":[{"id":"test-model-a","object":"model"},{"id":"test-model-b","object":"model"}]})";

MockHttpServer::Reply reply(int status, const QByteArray& body = "{}") {
    MockHttpServer::Reply r;
    r.status = status;
    r.reason = status == 200 ? "OK" : (status == 404 ? "Not Found" : "Error");
    r.body = body;
    return r;
}
quint16 unusedPort() {
    QTcpServer s;
    s.listen(QHostAddress::LocalHost, 0);
    const quint16 p = s.serverPort();
    s.close();
    mg::ai::registerPlantedStandInPort(p);  // MG-3774: a planted (refusing) stand-in, not a live model
    return p;
}
// Every detection in this suite goes through here: the ports override is always set (never 1234).
LocalDetectOptions opts(std::vector<int> ports, ProbeTrigger t = ProbeTrigger::AiSettingsOpened) {
    LocalDetectOptions o;
    o.trigger = t;
    o.ports = std::move(ports);
    o.requestTimeoutMs = 1500;
    return o;
}
int port(const MockHttpServer& s) { return static_cast<int>(s.server.serverPort()); }
QByteArray requestLine(const QByteArray& raw) { return raw.left(raw.indexOf("\r\n")); }
}  // namespace

class TestLocalDetect : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { QVERIFY2(mg::ai::noLiveCalls(), "run this test through CTest: MG_NO_LIVE_CALLS=1 is not set"); }
    void detectPortsRule();
    void probeGateRule();
    void plainLaunchMakesNoConnection();
    void acceptedGateProbes();
    void ownerQwenV1();
    void ownerQwenV0Fallback();
    void compatibleFallback();
    void severalCompatibleModelsNeedAChoice();
    void embeddingsNeverOffered();
    void everyRequestIsLoopback();
    void redirectIsNeverFollowed();
    void noServerIsTyped();
    void silentServerTimesOut();
    void tokenRequiredIsRedacted();
    void firstLookNeverReadsTheToken();
    void pickedServerGetsItsToken();
    void pickedLookKeepsTheRules();
    void noChatModelLoaded();
    void malformedAnswers();
    void consentRequiredUnderRequirePolicy();
    void cancelledBeforeRequest();
    void secondPortIsProbed();
    void interimDerivationValidates();
    void sharedDerivationValidates();
    void reasoningCapabilityParsed();
    void injectedDeriverUsed();
    void applyOfferSetsOnlyLocalFields();
    void serviceRunsOffThreadAndRefusesPlainLaunch();
    void offlineMakesNoConnection();
    void offlineChosenWhileLooking();
    void otherModesLookAsBefore();
};

void TestLocalDetect::detectPortsRule() {
    QCOMPARE(detectPorts(""), (std::vector<int>{1234}));
    QCOMPARE(detectPorts("http://127.0.0.1:1234/v1"), (std::vector<int>{1234}));
    QCOMPARE(detectPorts("http://127.0.0.1:5678/v1"), (std::vector<int>{1234, 5678}));
    QCOMPARE(detectPorts("http://localhost:5679/v1"), (std::vector<int>{1234, 5679}));
    QCOMPARE(detectPorts("http://[::1]:5680/v1"), (std::vector<int>{1234, 5680}));
    QCOMPARE(detectPorts("http://127.0.0.1/v1"), (std::vector<int>{1234}));        // no port: no second probe
    QCOMPARE(detectPorts("http://192.168.1.20:5678/v1"), (std::vector<int>{1234}));  // not loopback: never probed
    QCOMPARE(detectPorts("https://api.example.com/v1"), (std::vector<int>{1234}));
    QCOMPARE(detectPorts("not a url"), (std::vector<int>{1234}));
    QCOMPARE(detectBaseUrl(5678), QString("http://127.0.0.1:5678/v1"));
}

void TestLocalDetect::probeGateRule() {
    QVERIFY(!probeAllowed(ProbeTrigger::PlainLaunch, [] { return true; }));
    QVERIFY(!probeAllowed(ProbeTrigger::AiAccepted, {}));
    QVERIFY(!probeAllowed(ProbeTrigger::AiAccepted, [] { return false; }));
    QVERIFY(probeAllowed(ProbeTrigger::AiAccepted, [] { return true; }));
    QVERIFY(probeAllowed(ProbeTrigger::AiSettingsOpened, {}));
    QCOMPARE(probeTriggerName(ProbeTrigger::PlainLaunch), QString("plain_launch"));
}

void TestLocalDetect::plainLaunchMakesNoConnection() {
    MockHttpServer srv;
    srv.body = kOwnerV1;
    std::atomic<bool> cancel{false};
    for (auto t : {ProbeTrigger::PlainLaunch, ProbeTrigger::AiAccepted}) {
        auto o = opts({port(srv)}, t);
        o.accepted = [] { return false; };
        const auto r = detectLocalModels(o, cancel);
        QCOMPARE(r.state, DetectState::NotAllowed);
        QCOMPARE(r.requests, 0);
        QVERIFY(r.probed.empty());
        QVERIFY(!r.offer);
    }
    auto o = opts({port(srv)}, ProbeTrigger::PlainLaunch);
    o.accepted = [] { return true; };  // even an accepted gate never makes a plain launch probe
    QCOMPARE(detectLocalModels(o, cancel).state, DetectState::NotAllowed);
    QTest::qWait(50);
    QCOMPARE(srv.connections, 0);
}

void TestLocalDetect::acceptedGateProbes() {
    MockHttpServer srv;
    srv.body = kOwnerV1;
    std::atomic<bool> cancel{false};
    auto o = opts({port(srv)}, ProbeTrigger::AiAccepted);
    o.accepted = [] { return true; };
    const auto r = detectLocalModels(o, cancel);
    QCOMPARE(r.state, DetectState::Found);
    QCOMPARE(r.trigger, ProbeTrigger::AiAccepted);
    QVERIFY(srv.connections >= 1);
}

void TestLocalDetect::ownerQwenV1() {
    MockHttpServer srv;
    srv.body = kOwnerV1;
    std::atomic<bool> cancel{false};
    const auto r = detectLocalModels(opts({port(srv)}), cancel);
    QCOMPARE(r.state, DetectState::Found);
    QCOMPARE(r.requests, 1);
    QVERIFY(requestLine(srv.requests.value(0)).startsWith("GET /api/v1/models "));
    QVERIFY(r.offer.has_value());
    QCOMPARE(r.offer->model.id, QString("qwen/qwen3.8-27b"));
    QCOMPARE(r.offer->model.displayName, QString("Qwen3.8 27B"));
    QCOMPARE(r.offer->model.loadedContextTokens, 66048);
    QCOMPARE(r.offer->model.maxContextTokens, 262144);
    QCOMPARE(r.offer->model.source, ListSource::NativeV1);
    QCOMPARE(r.offer->model.baseUrl, detectBaseUrl(port(srv)));
    QCOMPARE(r.offer->label, QString("Use local model Qwen3.8 27B"));
    QCOMPARE(r.offer->params.contextTokens, 66048);
    // the AI-first plan integration: the MG-588 derivation is the default (modest 4096-token cap, context / 4 bound).
    QCOMPARE(r.offer->params.maxOutputTokens, 16512);  // owner follow-up: min(max(context/4, 8192), 32768)
    QCOMPARE(r.offer->params.timeoutSeconds, 472);     // 60 s + output / 40 tokens per second
    QVERIFY(r.offer->params.supportsTools);
    QCOMPARE(r.offer->params.origin, QString("mg-588"));
    QCOMPARE(r.models.size(), std::size_t(3));
    QVERIFY(!r.models[0].chat);        // embedding
    QVERIFY(!r.models[2].loaded);      // unloaded llm
    QVERIFY(r.models[2].loadedKnown);
}

void TestLocalDetect::ownerQwenV0Fallback() {
    MockHttpServer srv;
    srv.script = {reply(404, R"({"error":"Unexpected endpoint or method."})"), reply(200, kOwnerV0)};
    std::atomic<bool> cancel{false};
    const auto r = detectLocalModels(opts({port(srv)}), cancel);
    QCOMPARE(r.state, DetectState::Found);
    QCOMPARE(r.requests, 2);
    QVERIFY(requestLine(srv.requests.value(1)).startsWith("GET /api/v0/models "));
    QCOMPARE(r.offer->model.id, QString("qwen/qwen3.8-27b"));
    QCOMPARE(r.offer->model.loadedContextTokens, 66048);
    QCOMPARE(r.offer->model.source, ListSource::NativeV0);
    QCOMPARE(r.offer->params.contextTokens, 66048);
    QCOMPARE(r.offer->label, QString("Use local model qwen/qwen3.8-27b"));
}

void TestLocalDetect::compatibleFallback() {
    MockHttpServer srv;
    srv.script = {reply(404), reply(404), reply(200, kCompatOne)};
    std::atomic<bool> cancel{false};
    const auto r = detectLocalModels(opts({port(srv)}), cancel);
    QCOMPARE(r.state, DetectState::Found);
    QCOMPARE(r.requests, 3);
    QVERIFY(requestLine(srv.requests.value(2)).startsWith("GET /v1/models "));
    QCOMPARE(r.offer->model.id, QString("test-model-a"));
    QVERIFY(!r.offer->model.loadedKnown);
    QCOMPARE(r.offer->params.contextTokens, 0);       // context unknown
    QCOMPARE(r.offer->params.maxOutputTokens, 8192);  // MG-588 local default (context unknown)
}

void TestLocalDetect::severalCompatibleModelsNeedAChoice() {
    MockHttpServer srv;
    srv.script = {reply(404), reply(404), reply(200, kCompatTwo)};
    std::atomic<bool> cancel{false};
    const auto r = detectLocalModels(opts({port(srv)}), cancel);
    QCOMPARE(r.state, DetectState::SeveralModels);
    QVERIFY(!r.offer);
    QCOMPARE(r.models.size(), std::size_t(2));
}

void TestLocalDetect::embeddingsNeverOffered() {
    const QString base = detectBaseUrl(4321);
    const auto v1 = parseNativeV1Models(R"({"models":[{"type":"embedding","key":"text-embedding-a","loaded_instances":[{"id":"text-embedding-a","config":{"context_length":2048}}]},
        {"type":"llm","key":"nomic-embed-chat-like","loaded_instances":[{"id":"nomic-embed-chat-like","config":{"context_length":4096}}]},
        {"type":"decision","key":"test-decision","loaded_instances":[{"id":"test-decision","config":{}}]}]})", base);
    QVERIFY(v1.ok());
    for (const auto& m : v1.value()) QVERIFY2(!m.chat, qPrintable(m.id));
    QVERIFY(!chooseOffer(v1.value(), {}));
    const auto v0 = parseNativeV0Models(R"({"data":[{"id":"bge-small","type":"embeddings","state":"loaded","loaded_context_length":512}]})", base);
    QVERIFY(v0.ok());
    QVERIFY(!v0.value()[0].chat);
    QVERIFY(!chooseOffer(v0.value(), {}));
    const auto c = parseCompatibleModels(R"({"data":[{"id":"text-embedding-x"}]})", base);
    QVERIFY(c.ok());
    QVERIFY(!chooseOffer(c.value(), {}));
}

void TestLocalDetect::everyRequestIsLoopback() {
    MockHttpServer a, b;
    a.script = {reply(404), reply(404), reply(200, R"({"data":[]})")};
    b.body = kOwnerV1;
    std::atomic<bool> cancel{false};
    const auto r = detectLocalModels(opts({port(a), port(b)}), cancel);
    QCOMPARE(r.state, DetectState::Found);
    QCOMPARE(int(r.probed.size()), r.requests);
    for (const auto& u : r.probed) QVERIFY2(u.startsWith("http://127.0.0.1:"), qPrintable(u));
    for (const auto& raw : a.requests + b.requests)
        QVERIFY2(mgtest::hostHeader(raw).startsWith("127.0.0.1:"), raw.left(300).constData());
}

// MG-4227 (lead decision 23-12): the search for a model on this computer refuses a redirect off this computer and never
// follows one, not even to another loopback server that has a model. 203.0.113.5 is a documentation address (never contacted).
void TestLocalDetect::redirectIsNeverFollowed() {
    MockHttpServer target;  // a loopback server with a model: reached only if a redirect were followed
    target.body = kOwnerV1;
    for (const QByteArray& to : {QByteArray("http://203.0.113.5/api/v1/models"),
                                 QByteArray("http://127.0.0.1:") + QByteArray::number(port(target)) + "/api/v1/models"}) {
        MockHttpServer a;
        a.status = 302;
        a.reason = "Found";
        a.extraHeaders = "Location: " + to + "\r\n";
        std::atomic<bool> cancel{false};
        const auto r = detectLocalModels(opts({port(a)}), cancel);
        QVERIFY2(r.state != DetectState::Found, to.constData());
        QVERIFY(!r.offer);
        QCOMPARE(int(a.requests.size()), r.requests);  // every request went to the probed loopback port
        for (const auto& u : r.probed) QVERIFY2(u.startsWith("http://127.0.0.1:"), qPrintable(u));
    }
    QCOMPARE(int(target.requests.size()), 0);  // no redirect was followed
}

void TestLocalDetect::noServerIsTyped() {
    std::atomic<bool> cancel{false};
    const auto r = detectLocalModels(opts({int(unusedPort())}), cancel);
    QCOMPARE(r.state, DetectState::NoServer);
    QCOMPARE(r.requests, 1);  // a refused connection ends that port
    QVERIFY(!detectStateText(r.state).isEmpty());
}

void TestLocalDetect::silentServerTimesOut() {
    MockHttpServer srv;
    srv.silent = true;
    std::atomic<bool> cancel{false};
    auto o = opts({port(srv)});
    o.requestTimeoutMs = 300;
    const auto r = detectLocalModels(o, cancel);
    QCOMPARE(r.state, DetectState::NoServer);
    QCOMPARE(r.requests, 1);
}

void TestLocalDetect::tokenRequiredIsRedacted() {
    MockHttpServer srv;
    srv.script = {reply(401, QByteArray(R"({"error":"invalid token )") + kFakeToken + "\"}")};
    std::atomic<bool> cancel{false};
    auto o = opts({port(srv)});
    o.pickedServer = detectBaseUrl(port(srv));  // MG-4734: a wrong token of the picked server
    o.tokenFor = [](const QString&) -> SecretSource { return [] { return std::optional<QString>(kFakeToken); }; };
    const auto r = detectLocalModels(o, cancel);
    QVERIFY(srv.lastRequest.contains(kFakeToken));
    QCOMPARE(r.keyNeeded, (std::vector<QString>{detectBaseUrl(port(srv))}));
    QCOMPARE(r.state, DetectState::TokenRequired);
    QCOMPARE(r.requests, 1);
    QVERIFY(!r.detail.contains(kFakeToken));
    for (const auto& u : r.probed) QVERIFY(!u.contains(kFakeToken));
}

// MG-4734: a first look neither asks for nor sends a stored token, also when a caller hands over a source; a server that needs
// one is named.
void TestLocalDetect::firstLookNeverReadsTheToken() {
    MockHttpServer open, closed;
    open.body = kOwnerV1;
    closed.script = {reply(401)};
    std::atomic<bool> cancel{false};
    int asked = 0;
    for (auto t : {ProbeTrigger::AiSettingsOpened, ProbeTrigger::AiAccepted}) {
        closed.script = {reply(401)};
        auto o = opts({port(closed), port(open)}, t);
        o.accepted = [] { return true; };
        o.tokenFor = [&asked](const QString&) -> SecretSource {
            ++asked;
            return [&asked] { return ++asked, std::optional<QString>(kFakeToken); };
        };
        const auto r = detectLocalModels(o, cancel);
        QCOMPARE(r.state, DetectState::Found);
        QCOMPARE(r.keyNeeded, (std::vector<QString>{detectBaseUrl(port(closed))}));
    }
    QCOMPARE(asked, 0);
    QCOMPARE(int(open.requests.size() + closed.requests.size()), 4);
    for (const auto& all : {open.requests, closed.requests})
        for (const QByteArray& raw : all) QVERIFY(!raw.toLower().contains("authorization") && !raw.contains(kFakeToken));
}

void TestLocalDetect::pickedServerGetsItsToken() {
    MockHttpServer srv, other;
    srv.body = other.body = kOwnerV1;
    std::atomic<bool> cancel{false};
    auto o = opts({port(other), port(srv)});
    o.pickedServer = detectBaseUrl(port(srv));
    QStringList askedFor;
    o.tokenFor = [&askedFor](const QString& base) -> SecretSource {
        askedFor << base;
        return [] { return std::optional<QString>(kFakeToken); };
    };
    QCOMPARE(detectLocalModels(o, cancel).state, DetectState::Found);
    QCOMPARE(askedFor, QStringList{detectBaseUrl(port(srv))});
    QVERIFY(srv.lastRequest.toLower().contains(QByteArray("authorization: bearer ") + QByteArray(kFakeToken).toLower()));
    QCOMPARE(other.connections, 0);  // only the picked address is asked
}

// The gates of MG-589 hold for a picked look, and any address that is not http://127.0.0.1:<port>/v1 is refused unsent.
void TestLocalDetect::pickedLookKeepsTheRules() {
    MockHttpServer srv;
    srv.body = kOwnerV1;
    std::atomic<bool> cancel{false};
    int asked = 0;
    auto o = opts({port(srv)});
    o.tokenFor = [&asked](const QString&) -> SecretSource {
        ++asked;
        return [] { return std::optional<QString>(kFakeToken); };
    };
    const QString p = QString::number(port(srv));
    for (const QString& bad : {QStringLiteral("http://localhost:%1/v1").arg(p), QStringLiteral("https://127.0.0.1:%1/v1").arg(p),
                               QStringLiteral("http://192.0.2.1:%1/v1").arg(p), QStringLiteral("http://127.0.0.1:%1").arg(p),
                               QStringLiteral("http://x@127.0.0.1:%1/v1").arg(p), QStringLiteral("nonsense")}) {
        o.pickedServer = bad;
        QCOMPARE(detectLocalModels(o, cancel).state, DetectState::NotAllowed);
    }
    o.pickedServer = detectBaseUrl(port(srv));
    o.trigger = ProbeTrigger::PlainLaunch;
    QCOMPARE(detectLocalModels(o, cancel).state, DetectState::NotAllowed);
    o.trigger = ProbeTrigger::AiSettingsOpened;
    o.consentPolicy.loopback = mg::ai::LoopbackConsent::Require;
    QCOMPARE(detectLocalModels(o, cancel).state, DetectState::ConsentRequired);
    QCOMPARE(asked, 0);
    QCOMPARE(srv.connections, 0);
}

void TestLocalDetect::noChatModelLoaded() {
    MockHttpServer srv;
    srv.body = R"({"models":[{"type":"embedding","key":"text-embedding-a","loaded_instances":[{"id":"text-embedding-a","config":{"context_length":2048}}]},
        {"type":"llm","key":"test-model-unloaded","loaded_instances":[],"max_context_length":32768}]})";
    std::atomic<bool> cancel{false};
    const auto r = detectLocalModels(opts({port(srv)}), cancel);
    QCOMPARE(r.state, DetectState::NoChatModel);
    QVERIFY(!r.offer);
    QCOMPARE(r.models.size(), std::size_t(2));
}

void TestLocalDetect::malformedAnswers() {
    MockHttpServer srv;
    srv.body = "this is not json";
    std::atomic<bool> cancel{false};
    const auto r = detectLocalModels(opts({port(srv)}), cancel);
    QCOMPARE(r.state, DetectState::Malformed);
    QCOMPARE(r.requests, 3);
    QVERIFY(!parseNativeV1Models(R"({"data":[]})", "x").ok());
    QVERIFY(!parseNativeV0Models(R"({"data":[{"id":"a"}]})", "x").ok());  // no state: not the v0 shape
    QVERIFY(!parseCompatibleModels(R"([1,2])", "x").ok());
    // Out-of-range context lengths read as unknown.
    const auto big = parseNativeV1Models(R"({"models":[{"type":"llm","key":"m","loaded_instances":[{"id":"m","config":{"context_length":999999999}}]}]})", "x");
    QVERIFY(big.ok());
    QCOMPARE(big.value()[0].loadedContextTokens, 0);
}

void TestLocalDetect::consentRequiredUnderRequirePolicy() {
    MockHttpServer srv;
    srv.body = kOwnerV1;
    std::atomic<bool> cancel{false};
    auto o = opts({port(srv)});
    o.consentPolicy.loopback = mg::ai::LoopbackConsent::Require;
    QCOMPARE(detectLocalModels(o, cancel).state, DetectState::ConsentRequired);
    o.consent = [] { return false; };
    QCOMPARE(detectLocalModels(o, cancel).state, DetectState::ConsentRequired);
    QTest::qWait(30);
    QCOMPARE(srv.connections, 0);
    o.consent = [] { return true; };
    QCOMPARE(detectLocalModels(o, cancel).state, DetectState::Found);
}

void TestLocalDetect::cancelledBeforeRequest() {
    MockHttpServer srv;
    srv.body = kOwnerV1;
    std::atomic<bool> cancel{true};
    const auto r = detectLocalModels(opts({port(srv)}), cancel);
    QCOMPARE(r.state, DetectState::Cancelled);
    QCOMPARE(r.requests, 0);
    QTest::qWait(30);
    QCOMPARE(srv.connections, 0);
}

void TestLocalDetect::secondPortIsProbed() {
    MockHttpServer srv;
    srv.body = kOwnerV1;
    std::atomic<bool> cancel{false};
    // The first port has no server; the configured one answers.
    const auto r = detectLocalModels(opts({int(unusedPort()), port(srv)}), cancel);
    QCOMPARE(r.state, DetectState::Found);
    QCOMPARE(r.requests, 2);
    QCOMPARE(r.offer->model.baseUrl, detectBaseUrl(port(srv)));
}

void TestLocalDetect::interimDerivationValidates() {
    struct Case { int ctx; int out; };
    for (const auto& c : {Case{66048, 16384}, Case{8192, 2048}, Case{2048, 1024}, Case{1500, 1024}, Case{1000, 500}, Case{0, 2048},
                          Case{kMaxLocalContextTokens, 16384}}) {
        LocalModelFacts m;
        m.loadedContextTokens = c.ctx;
        const auto p = interimDeriveLocalParameters(m);
        QCOMPARE(p.contextTokens, c.ctx);
        QCOMPARE(p.maxOutputTokens, c.out);
        ProviderLimits l;
        l.maxOutputTokens = p.maxOutputTokens;
        l.timeoutSeconds = p.timeoutSeconds;
        QVERIFY(validateLimits(l).ok());
        LocalModelSettings s;
        s.contextTokens = p.contextTokens;
        s.timeoutSeconds = p.timeoutSeconds;
        QVERIFY2(validateLocalModelSettings(s, p.maxOutputTokens).ok(), qPrintable(QString::number(c.ctx)));
    }
    LocalModelFacts noTools;
    noTools.toolUse = false;
    QVERIFY(!interimDeriveLocalParameters(noTools).supportsTools);
}

// the AI-first plan integration: deriveLocalParameters is mg::ai::metadataFromLocalModel + mg::ai::deriveParameters (MG-588) and
// always yields values the provider settings accept (falling back to the interim rule only where MG-588 refuses).
void TestLocalDetect::sharedDerivationValidates() {
    struct Case { int ctx; int out; int ctxOut; const char* origin; };
    for (const auto& c : {Case{66048, 16512, 66048, "mg-588"}, Case{8192, 6144, 8192, "mg-588"}, Case{2048, 1024, 2048, "mg-588"},
                          Case{1000, 500, 1000, "mg-588"}, Case{0, 8192, 0, "mg-588"}, Case{kMaxLocalContextTokens, 32768, kMaxLocalContextTokens, "mg-588"},
                          Case{kMaxLocalContextTokens + 1, 8192, 0, "mg-588"}, Case{1, 2048, 0, "interim"}}) {
        LocalModelFacts m;
        m.id = "test-model";
        m.loadedContextTokens = c.ctx;
        const auto p = deriveLocalParameters(m);
        QVERIFY2(p.origin == QLatin1String(c.origin), qPrintable(QString::number(c.ctx) + " " + p.origin));
        if (QLatin1String(c.origin) == QLatin1String("mg-588")) {
            QCOMPARE(p.contextTokens, c.ctxOut);
            QCOMPARE(p.maxOutputTokens, c.out);
            QVERIFY(p.timeoutSeconds >= 300 && p.timeoutSeconds <= kMaxLocalTimeoutSeconds);
        }
        ProviderLimits l;
        l.maxOutputTokens = p.maxOutputTokens;
        l.timeoutSeconds = std::min(p.timeoutSeconds, 600);
        QVERIFY(validateLimits(l).ok());
        LocalModelSettings s;
        s.contextTokens = p.contextTokens;
        s.timeoutSeconds = p.timeoutSeconds;
        QVERIFY2(validateLocalModelSettings(s, p.maxOutputTokens).ok(), qPrintable(QString::number(c.ctx)));
    }
    LocalModelFacts noTools;
    noTools.id = "test-model";
    noTools.toolUse = false;
    QVERIFY(!deriveLocalParameters(noTools).supportsTools);
    QVERIFY(deriveLocalParameters(noTools).supportsStructuredOutput);
    // A reasoning model at the owner's 66048 tokens: context/2 capped at 32768, with a quarter left for the input.
    LocalModelFacts reasoning;
    reasoning.id = "test-reasoning-model";
    reasoning.loadedContextTokens = 66048;
    reasoning.reasoning = true;
    const auto rp = deriveLocalParameters(reasoning);
    QCOMPARE(rp.maxOutputTokens, 32768);
    QCOMPARE(rp.timeoutSeconds, 879);
    QVERIFY(rp.maxOutputTokens + 66048 / 4 <= 66048);
    LocalModelSettings rs;
    rs.contextTokens = rp.contextTokens;
    rs.timeoutSeconds = rp.timeoutSeconds;
    QVERIFY(validateLocalModelSettings(rs, rp.maxOutputTokens).ok());
}

// LM Studio REST v1: a reported reasoning capability reaches the facts (bool or an object such as {"allowed_options": ...}).
void TestLocalDetect::reasoningCapabilityParsed() {
    const QByteArray body = R"({"models":[
 {"type":"llm","key":"test/reasoner","display_name":"Test Reasoner","loaded_instances":[{"id":"test/reasoner","config":{"context_length":66048}}],
  "capabilities":{"trained_for_tool_use":true,"reasoning":{"allowed_options":["off","on"],"default":"on"}}},
 {"type":"llm","key":"test/plain","loaded_instances":[],"capabilities":{"reasoning":false}},
 {"type":"llm","key":"test/silent","loaded_instances":[]}
]})";
    const auto r = parseNativeV1Models(body, detectBaseUrl(5555));
    QVERIFY(r.ok());
    QCOMPARE(r.value().size(), std::size_t(3));
    QCOMPARE(r.value()[0].reasoning, std::optional<bool>(true));
    QCOMPARE(r.value()[1].reasoning, std::optional<bool>(false));
    QVERIFY(!r.value()[2].reasoning.has_value());
    const auto offer = chooseOffer(r.value(), {});
    QVERIFY(offer.has_value());
    QCOMPARE(offer->params.maxOutputTokens, 32768);
}

void TestLocalDetect::injectedDeriverUsed() {
    MockHttpServer srv;
    srv.body = kOwnerV1;
    std::atomic<bool> cancel{false};
    auto o = opts({port(srv)});
    o.deriver = [](const LocalModelFacts& m) {
        DerivedLocalParameters p;
        p.contextTokens = m.loadedContextTokens;
        p.maxOutputTokens = 4000;
        p.origin = "mg-588-test-deriver";
        return p;
    };
    const auto r = detectLocalModels(o, cancel);
    QCOMPARE(r.offer->params.origin, QString("mg-588-test-deriver"));
    QCOMPARE(r.offer->params.maxOutputTokens, 4000);
}

void TestLocalDetect::applyOfferSetsOnlyLocalFields() {
    const auto parsed = parseNativeV1Models(kOwnerV1, detectBaseUrl(5555));
    QVERIFY(parsed.ok());
    const auto offer = chooseOffer(parsed.value(), {});
    QVERIFY(offer.has_value());
    ProviderSettings base;
    base.claudeModel = "test-claude-model";
    base.keyFilePath = "keys/test-keys.txt";
    base.selectedAccount = "credential-manager";
    base.loopbackConsent = mg::ai::LoopbackConsent::Require;
    const auto s = applyLocalOffer(base, *offer);
    QCOMPARE(s.provider, ProviderChoice::LocalCompatible);
    QCOMPARE(s.localModel, QString("qwen/qwen3.8-27b"));
    QCOMPARE(s.localEndpoint, QString("http://127.0.0.1:5555/v1"));
    QCOMPARE(s.limits.maxOutputTokens, 16512);  // MG-588 derivation (owner follow-up 2026-12-02)
    QCOMPARE(s.local.contextTokens, 66048);
    QCOMPARE(s.local.timeoutSeconds, 472);
    QVERIFY(s.local.supportsTools);
    QVERIFY(s.local.supportsStructuredOutput);
    QCOMPARE(s.claudeModel, base.claudeModel);
    QCOMPARE(s.keyFilePath, base.keyFilePath);
    QCOMPARE(s.selectedAccount, base.selectedAccount);
    QCOMPARE(s.loopbackConsent, mg::ai::LoopbackConsent::Require);
    QVERIFY(validateModelId(s.localModel).ok());
    QVERIFY(validateLocalModelSettings(s.local, s.limits.maxOutputTokens).ok());
}

void TestLocalDetect::serviceRunsOffThreadAndRefusesPlainLaunch() {
    std::atomic<int> calls{0};
    std::atomic<QThread*> ranOn{nullptr};
    LocalDetectService svc(nullptr, [&](const LocalDetectOptions& o, const std::atomic<bool>&) {
        ++calls;
        ranOn = QThread::currentThread();
        LocalDetectResult r;
        r.state = DetectState::NoServer;
        r.trigger = o.trigger;
        return r;
    });
    QSignalSpy spy(&svc, &LocalDetectService::finished);
    QVERIFY(!svc.start(opts({}, ProbeTrigger::PlainLaunch)));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).value<LocalDetectResult>().state, DetectState::NotAllowed);
    QCOMPARE(calls.load(), 0);
    QVERIFY(svc.start(opts({}, ProbeTrigger::AiSettingsOpened)));
    QVERIFY(svc.running());
    QVERIFY(!svc.start(opts({}, ProbeTrigger::AiSettingsOpened)));  // one run at a time
    QVERIFY(spy.wait(5000));
    QCOMPARE(spy.count(), 2);
    QCOMPARE(calls.load(), 1);
    QVERIFY(ranOn.load() != QThread::currentThread());
    QVERIFY(!svc.running());
    QVERIFY(svc.last().has_value());
    QCOMPARE(svc.last()->state, DetectState::NoServer);
}

// MG-5361: while the person's network mode is Offline (or lost) a look makes no connection, also to this computer, and reads no key.
void TestLocalDetect::offlineMakesNoConnection() {
    MockHttpServer srv;
    srv.body = kOwnerV1;
    std::atomic<bool> cancel{false};
    int keyReads = 0;
    std::atomic<int> runs{0};
    LocalDetectService svc(nullptr, [&runs](const LocalDetectOptions&, const std::atomic<bool>&) { return ++runs, LocalDetectResult{}; });
    QSignalSpy spy(&svc, &LocalDetectService::finished);
    for (const bool lost : {false, true}) {
        for (const bool picked : {false, true}) {
            auto o = opts({port(srv)});
            o.liveNetwork = [lost] { return lost ? std::optional<NetworkSettings>() : std::optional<NetworkSettings>(NetworkSettings{}); };
            if (picked) o.pickedServer = detectBaseUrl(port(srv));
            o.tokenFor = [&keyReads](const QString&) -> SecretSource {
                ++keyReads;
                return [] { return std::optional<QString>(kFakeToken); };
            };
            const auto r = detectLocalModels(o, cancel);
            QCOMPARE(r.state, DetectState::Offline);
            QCOMPARE(detectStateName(r.state), QString("offline"));
            QCOMPARE(r.requests, 0);
            QVERIFY(r.probed.empty() && r.keyNeeded.empty() && !r.offer);
            QVERIFY2(r.detail.contains(QStringLiteral("othing was contacted")) && r.detail.contains(QStringLiteral("Models > Network mode")), qPrintable(r.detail));
            QCOMPARE(r.detail.contains(networkModeLostText()), lost);
            spy.clear();
            QVERIFY(!svc.start(o));  // answered at once: no thread, no look
            QCOMPARE(spy.count(), 1);
            QCOMPARE(spy.at(0).at(0).value<LocalDetectResult>().state, DetectState::Offline);
            QCOMPARE(spy.at(0).at(0).value<LocalDetectResult>().detail, r.detail);
            QVERIFY(!svc.running());
        }
    }
    // "Ask before contacting servers on this computer" is on as well: Offline is the reason that is named.
    auto o = opts({port(srv)});
    o.consentPolicy.loopback = mg::ai::LoopbackConsent::Require;
    o.liveNetwork = [] { return std::optional<NetworkSettings>(NetworkSettings{}); };
    QCOMPARE(detectLocalModels(o, cancel).state, DetectState::Offline);
    QTest::qWait(50);
    QCOMPARE(srv.connections, 0);
    QCOMPARE(keyReads, 0);
    QCOMPARE(runs.load(), 0);
}

// MG-5361: Offline chosen while a look runs: no further request, and the text doesn't say that nothing was contacted.
void TestLocalDetect::offlineChosenWhileLooking() {
    std::atomic<bool> cancel{false};
    for (const int status : {404, 401, 0}) {  // the next address would be asked; the server needs its key; no answer at all
        MockHttpServer srv, next;
        next.body = kOwnerV1;
        srv.script = {reply(status == 0 ? 200 : status)};
        srv.silent = status == 0;
        auto o = opts({port(srv), port(next)});
        o.requestTimeoutMs = 2000;
        o.liveNetwork = [&srv]() -> std::optional<NetworkSettings> {
            NetworkSettings n;
            if (srv.connections == 0) n.mode = NetworkMode::LocalOnly;
            return n;
        };
        const auto r = detectLocalModels(o, cancel);
        QCOMPARE(r.state, DetectState::Offline);
        QCOMPARE(r.requests, 1);
        QCOMPARE(srv.connections, 1);
        QCOMPARE(next.connections, 0);
        QVERIFY(!r.offer && r.keyNeeded.empty());
        QVERIFY2(r.detail.contains(QStringLiteral("stopped")) && !r.detail.contains(QStringLiteral("othing was contacted")), qPrintable(r.detail));
    }
}

void TestLocalDetect::otherModesLookAsBefore() {
    std::atomic<bool> cancel{false};
    for (const auto mode : {NetworkMode::LocalOnly, NetworkMode::ApprovedRemote}) {
        MockHttpServer srv;
        srv.script = {reply(404), reply(200, kOwnerV0)};
        auto o = opts({port(srv)});
        o.liveNetwork = [mode] {
            NetworkSettings n;
            n.mode = mode;
            return std::optional<NetworkSettings>(n);
        };
        const auto r = detectLocalModels(o, cancel);
        QCOMPARE(r.state, DetectState::Found);
        QCOMPARE(r.requests, 2);
        QVERIFY(requestLine(srv.requests.value(0)).startsWith("GET /api/v1/models "));
        QVERIFY(requestLine(srv.requests.value(1)).startsWith("GET /api/v0/models "));
    }
}

MG_QTEST_GUILESS_MAIN(test_local_detect, TestLocalDetect)
#include "test_local_detect.moc"
