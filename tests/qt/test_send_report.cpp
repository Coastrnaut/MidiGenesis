// MG-3799 (R8-350, AC-3 and AC-4): the input limit holds before each request on the Claude and the local route, and the
// send report keeps, per route, the replaced texts, the bind check and the started network requests apart, with the
// requests refused for a text that is too long (MG-4314) per model. Stand-in servers on 127.0.0.1 or scripted answers only.
#include "mg_test_main.h"
#include <QtTest>
#include <atomic>
#include <thread>

#include "../support/mock_http_server.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/send_report.h"
#include "midigenesis/qt/provider_factory.h"

using namespace mg;
using namespace mg::qt;
using mgtest::MockHttpServer;

namespace {
const QByteArray kClaudeAnswer = R"({"id":"m","type":"message","role":"assistant","model":"test-model","content":[{"type":"text","text":"OK"}],)"
                                 R"("stop_reason":"end_turn","usage":{"input_tokens":300,"output_tokens":5}})";
const QByteArray kLocalAnswer = R"({"model":"test-model","choices":[{"message":{"role":"assistant","content":"OK"},"finish_reason":"stop"}],)"
                                R"("usage":{"prompt_tokens":300,"completion_tokens":5}})";

enum class Kind { Claude, Local, ClaudeCode };

ProviderChainOptions options(Kind kind, const QString& baseUrl) {
    NetworkSettings net;
    net.mode = NetworkMode::LocalOnly;
    ProviderChainOptions o;
    if (kind == Kind::Claude) {
        ClaudeConfig c;
        c.baseUrl = baseUrl;
        c.model = "test-model";
        c.timeoutMs = 10000;
        c.network = net;
        c.credential = [] { return std::optional<QString>("test-key-not-real-0000"); };
        c.consent = [] { return true; };
        o.claude = c;
    } else if (kind == Kind::Local) {
        LlmEndpointConfig c;
        c.baseUrl = baseUrl + "/v1";
        c.model = "test-model";
        c.timeoutMs = 10000;
        c.network = net;
        c.consent = [] { return true; };
        o.local = c;
    } else {
        ClaudeCodeCliConfig c;
        c.model = "claude-test-model";
        c.support.helpNotAsked = true;  // MG-4116: no help is asked in this test
        c.fake = true;
        c.consent = [] { return true; };
        o.claudeCli = c;
        o.entry = ProviderEntryPoint::ExperimentCli;
    }
    return o;
}

QString urlOf(const MockHttpServer& s) { return QString("http://127.0.0.1:%1").arg(s.port()); }

ai::StructuredRequest request(const std::string& text, const std::string& model = "test-model") {
    ai::StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = model;
    r.turns = {{"user", text, {}, {}}};
    r.maxTokens = 16;
    return r;
}

std::string words(std::size_t length) {
    std::string s;
    while (s.size() < length) s += "la la ";
    s.resize(length);
    return s;
}

// A scripted answer inside the program: no network request is started.
void answerInside(ProviderFactory& f) {
    f.setAdapterBuilder([](const AdapterSpec& spec) -> std::unique_ptr<ai::ModelProvider> {
        ai::StructuredResponse ok;
        ok.ok = true;
        ok.text = "OK";
        ok.stopReason = ai::StopReason::EndTurn;
        ok.usage.reported = true;
        const auto caps = spec.kind == ai::ProviderKind::LocalCompatible ? ai::localCompatibleCapabilities(false) : ai::claudeCapabilities();
        return std::make_unique<ai::ScriptedModelProvider>("inside", caps, std::vector<ai::StructuredResponse>(8, ok));
    });
}

Json routeOf(const ProviderFactory& f, const std::string& id) {
    const Json report = f.sendReport().toJson();
    for (const auto& r : report["routes"].asArray())
        if (r["route"].asString() == id) return r;
    return Json();
}
}  // namespace

class TestSendReport : public QObject {
    Q_OBJECT
private slots:
    // US2 scenarios 1 and 2. One request is estimated at 432 input units and the stand-in reports 300 for each.
    void inputLimitHoldsBeforeEachRequest() {
        const std::string text = words(800);
        for (Kind kind : {Kind::Claude, Kind::Local}) {
            MockHttpServer server;
            server.body = kind == Kind::Claude ? kClaudeAnswer : kLocalAnswer;
            ProviderFactory f;
            auto o = options(kind, urlOf(server));
            ai::BudgetLimits limits;
            limits.maxInputTokens = 800;
            o.budget = limits;
            auto chain = f.build(std::move(o));
            QVERIFY2(chain.ok(), chain ? "" : chain.error().message.c_str());
            for (int i = 0; i < 2; ++i) {
                const auto r = chain.value()->send(request(text));
                QVERIFY2(r.ok, r.failure.message.c_str());
            }
            const auto third = chain.value()->send(request(text));
            QVERIFY(!third.ok);
            QCOMPARE(third.failure.code, std::string("budget.input_tokens"));
            QVERIFY2(third.failure.message.find("limit 800") != std::string::npos, third.failure.message.c_str());
            QCOMPARE(server.requests.size(), 2);

            MockHttpServer untouched;
            auto small = options(kind, urlOf(untouched));
            limits.maxInputTokens = 100;
            small.budget = limits;
            auto strict = f.build(std::move(small));
            QVERIFY(strict.ok());
            QCOMPARE(strict.value()->send(request(text)).failure.code, std::string("budget.input_tokens"));
            QTest::qWait(50);
            QCOMPARE(untouched.connections, 0);
        }
    }

    // US2 scenarios 3 and 4.
    void refusedRequestsAreCountedPerModel() {
        ProviderFactory f;
        answerInside(f);
        auto o = options(Kind::Claude, "http://127.0.0.1:1");
        ai::PrivacyPolicy policy;
        policy.maxTurnChars = 100;
        o.privacy = policy;
        auto chain = f.build(std::move(o));
        QVERIFY(chain.ok());
        const std::string longText = words(500);
        QVERIFY(chain.value()->send(request("short", "a")).ok);
        const auto tooLong = chain.value()->send(request(longText, "a"));  // MG-4314: refused, never cut
        QVERIFY(!tooLong.ok);
        QCOMPARE(tooLong.failure.code, std::string("privacy.text_too_long"));
        QVERIFY(chain.value()->send(request("short", "a")).ok);
        QVERIFY(chain.value()->send(request("short", "b")).ok);
        const Json route = routeOf(f, "claude_api");
        QCOMPARE(route["models"].dump(), std::string(R"([{"model":"a","prepared":2,"too_long":1},{"model":"b","prepared":1,"too_long":0}])"));
        for (const char* total : {"too_long", "prepared", "total"}) QVERIFY2(!route.contains(total), total);
        QVERIFY(f.sendReport().text().find("Not sent because a text was too long: a 1 request.") != std::string::npos);
        QVERIFY(f.sendReport().text().find("cut") == std::string::npos);

        auto limited = options(Kind::Claude, "http://127.0.0.1:1");
        limited.privacy = policy;
        ai::BudgetLimits limits;
        limits.maxInputTokens = 10;
        limited.budget = limits;
        auto refused = f.build(std::move(limited));
        QVERIFY(refused.ok());
        QVERIFY(!refused.value()->send(request(longText, "c")).ok);
        const Json after = routeOf(f, "claude_api");
        QCOMPARE(after["models"].asArray().at(2).dump(), std::string(R"({"model":"c","prepared":0,"too_long":1})"));
        QCOMPARE(after["network_requests"].asInt(-1), std::int64_t(0));
    }

    // US3 scenarios 1 and 2, and the content of the report.
    void figuresStayApart() {
        MockHttpServer claude, local;
        claude.body = kClaudeAnswer;
        local.body = kLocalAnswer;
        ProviderFactory f;
        QCOMPARE(f.sendReport().text(), std::string("No request has been prepared since the program started."));
        auto a = f.build(options(Kind::Claude, urlOf(claude)));
        auto b = f.build(options(Kind::Local, urlOf(local)));
        QVERIFY(a.ok() && b.ok());
        QVERIFY(a.value()->send(request("write to someone@example.com")).ok);
        QVERIFY(b.value()->send(request("hello")).ok);
        const Json c = routeOf(f, "claude_api"), l = routeOf(f, "local_server");
        QCOMPARE(c["input_replacements"].asInt(-1), std::int64_t(1));
        QCOMPARE(l["input_replacements"].asInt(-1), std::int64_t(0));
        QCOMPARE(c["network_requests"].asInt(-1), std::int64_t(1));
        QCOMPARE(l["network_requests"].asInt(-1), std::int64_t(1));
        QVERIFY(routeOf(f, "claude_code").isNull());

        auto o = options(Kind::Claude, urlOf(claude));
        o.claude->consent = {};
        ProviderFactory other;
        auto refused = other.build(std::move(o));
        if (refused.ok()) {
            QVERIFY(!refused.value()->send(request("hello")).ok);
            QCOMPARE(routeOf(other, "claude_api")["network_requests"].asInt(-1), std::int64_t(0));
        }
        auto limited = options(Kind::Claude, urlOf(claude));
        ai::BudgetLimits limits;
        limits.maxInputTokens = 1;
        limited.budget = limits;
        auto over = other.build(std::move(limited));
        QVERIFY(over.ok());
        QVERIFY(!over.value()->send(request("hello")).ok);
        QCOMPARE(routeOf(other, "claude_api")["network_requests"].asInt(-1), std::int64_t(0));
        QCOMPARE(claude.requests.size(), 1);

        const std::string all = f.sendReport().toJson().dump() + f.sendReport().text();
        for (const char* secret : {"example.com", "hello", "127.0.0.1", "test-key"}) QVERIFY2(all.find(secret) == std::string::npos, secret);
    }

    // US3 scenario 3: never 0, always with the reason.
    void claudeCodeIsNotCounted() {
        ProviderFactory f;
        answerInside(f);
        auto chain = f.build(options(Kind::ClaudeCode, {}));
        QVERIFY2(chain.ok(), chain ? "" : chain.error().message.c_str());
        QVERIFY(chain.value()->send(request("hello", "claude-test-model")).ok);
        const Json r = routeOf(f, "claude_code");
        QVERIFY(r.contains("network_requests") && r["network_requests"].isNull());
        QCOMPARE(r["network_requests_note"].asString(), std::string("the Claude Code program makes its own connections"));
        QVERIFY(f.sendReport().text().find("network requests not counted (the Claude Code program makes its own connections)") != std::string::npos);
    }

    // US3 scenario 4; the worse finding stays; an answer from inside the program starts nothing.
    void bindCheckPerRoute() {
        ProviderFactory f;
        answerInside(f);
        auto sendTo = [&](Kind kind, const char* url) {
            auto o = options(kind, url);
            if (o.local) {
                o.local->network.mode = NetworkMode::ApprovedRemote;
                o.unpricedApproved = true;
            }
            auto chain = f.build(std::move(o));
            return chain.ok() && chain.value()->send(request("hello")).ok;
        };
        QVERIFY(sendTo(Kind::Claude, "http://127.0.0.1:1"));
        QCOMPARE(routeOf(f, "claude_api")["bind_check"].asString(), std::string("not_applicable"));
        QVERIFY(sendTo(Kind::Local, "http://127.0.0.1:1"));
        QCOMPARE(routeOf(f, "local_server")["bind_check"].asString(), std::string("this_computer"));
        QVERIFY(f.sendReport().text().find("address used: this computer only") != std::string::npos);
        QVERIFY(sendTo(Kind::Local, "http://192.168.1.20:1234"));
        QVERIFY(sendTo(Kind::Local, "http://127.0.0.1:1"));
        const Json l = routeOf(f, "local_server");
        QCOMPARE(l["bind_check"].asString(), std::string("not_this_computer"));
        QCOMPARE(l["network_requests"].asInt(-1), std::int64_t(0));
    }

    // Edge case: one prepared request, two started ones.
    void repeatAfterRateLimit() {
        MockHttpServer server;
        server.script = {{429, "Too Many Requests", R"({"type":"error","error":{"type":"rate_limit_error","message":"wait"}})", "retry-after: 0\r\n"},
                         {200, "OK", kClaudeAnswer, {}}};
        ProviderFactory f;
        auto o = options(Kind::Claude, urlOf(server));
        ai::BudgetLimits limits;
        limits.maxRateLimitRetries = 1;
        o.budget = limits;
        auto chain = f.build(std::move(o));
        QVERIFY(chain.ok());
        const auto r = chain.value()->send(request("hello"));
        QVERIFY2(r.ok, r.failure.message.c_str());
        const Json c = routeOf(f, "claude_api");
        QCOMPARE(c["models"].dump(), std::string(R"([{"model":"test-model","prepared":1,"too_long":0}])"));
        QCOMPARE(c["network_requests"].asInt(-1), std::int64_t(2));
    }

    // Edge case: two routes at the same moment.
    void twoRoutesAtOnce() {
        MockHttpServer claude, local;
        claude.body = kClaudeAnswer;
        local.body = kLocalAnswer;
        ProviderFactory f;
        auto a = f.build(options(Kind::Claude, urlOf(claude)));
        auto b = f.build(options(Kind::Local, urlOf(local)));
        QVERIFY(a.ok() && b.ok());
        std::atomic<int> done{0}, good{0};
        auto work = [&](ProviderChain& c, int times) {
            for (int i = 0; i < times; ++i) good += c.send(request("hello")).ok ? 1 : 0;
            ++done;
        };
        std::thread ta([&] { work(*a.value(), 5); }), tb([&] { work(*b.value(), 3); });
        const bool finished = QTest::qWaitFor([&] { return done == 2; }, 60000);
        ta.join();
        tb.join();
        QVERIFY(finished);
        QCOMPARE(good.load(), 8);
        QCOMPARE(routeOf(f, "claude_api")["network_requests"].asInt(-1), std::int64_t(5));
        QCOMPARE(routeOf(f, "local_server")["network_requests"].asInt(-1), std::int64_t(3));
    }
};

MG_QTEST_MAIN(test_send_report, TestSendReport)
#include "test_send_report.moc"
