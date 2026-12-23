// MG-1330 (CAP-0044, AC-1, US1): with cachePrefix the Claude body marks the stable prefix (the system block and the last
// tool) with an ephemeral cache breakpoint and nothing else; without it the body is byte-identical to the earlier
// format; an empty prefix marks nothing; the local (OpenAI-compatible) body sends nothing for it. Bodies are built
// offline: no request is sent.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
#include <QSettings>
#include <QTemporaryDir>
#include "midigenesis/ai/audit.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"

namespace {
mg::ai::StructuredRequest request(bool cache) {
    mg::ai::StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = "claude-test-model";
    r.system = "You are the arranger. Stable instructions.";
    r.turns = {{"user", "Write bar 1.", {}, {}}};
    mg::Json schema(mg::JsonObject{{"type", mg::Json("object")}});
    r.tools = {{"song_summary", "Summary of the song", schema, true}, {"song_notes", "Notes of bars", schema, true}};
    r.maxTokens = 256;
    r.cachePrefix = cache;
    return r;
}

// Keeps what the chain hands to the adapter; nothing is sent.
class Kept : public mg::ai::ModelProvider {
public:
    explicit Kept(std::vector<mg::ai::StructuredRequest>* got) : got_(got) {}
    std::string name() const override { return "kept"; }
    bool isMock() const override { return true; }
    mg::ai::ProviderCapabilities capabilities() const override { return mg::ai::claudeCapabilities(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& r) override {
        got_->push_back(r);
        mg::ai::StructuredResponse ok;
        ok.ok = true;
        ok.model = r.model;
        ok.text = "OK";
        ok.usage.reported = true;
        return ok;
    }
private:
    std::vector<mg::ai::StructuredRequest>* got_;
};

std::unique_ptr<mg::qt::ProviderChain> chain(std::vector<mg::ai::StructuredRequest>* got, bool caching, bool local = false) {
    mg::qt::ProviderFactory f;
    f.setAdapterBuilder([got](const mg::qt::AdapterSpec&) -> std::unique_ptr<mg::ai::ModelProvider> { return std::make_unique<Kept>(got); });
    mg::qt::ProviderChainOptions o;
    if (local) {
        mg::qt::LlmEndpointConfig c;
        c.baseUrl = "http://127.0.0.1:1/v1";
        c.model = "claude-test-model";
        c.network.mode = mg::qt::NetworkMode::LocalOnly;
        c.consent = [] { return true; };
        o.local = c;
    } else {
        mg::qt::ProviderSettings s;
        s.claudeModel = "claude-test-model";
        s.claudeEndpoint = "http://127.0.0.1:1";
        s.cachePrompts = caching;
        mg::qt::NetworkSettings net;
        net.mode = mg::qt::NetworkMode::LocalOnly;
        o.claude = mg::qt::claudeConfigFrom(s, net, {}, [] { return true; });
    }
    auto built = f.build(o);
    return built.ok() ? std::move(built.value()) : nullptr;
}
}  // namespace

class TestCachePrefixBody : public QObject {
    Q_OBJECT
private slots:
    void marksSystemAndLastToolOnly() {
        const auto doc = QJsonDocument::fromJson(mg::qt::buildMessagesBody(request(true), "claude-test-model")).object();
        const auto system = doc["system"].toArray();
        QCOMPARE(system.size(), 1);
        QCOMPARE(system[0].toObject()["type"].toString(), QString("text"));
        QCOMPARE(system[0].toObject()["text"].toString(), QString("You are the arranger. Stable instructions."));
        QCOMPARE(system[0].toObject()["cache_control"].toObject()["type"].toString(), QString("ephemeral"));
        const auto tools = doc["tools"].toArray();
        QCOMPARE(tools.size(), 2);
        QVERIFY(!tools[0].toObject().contains("cache_control"));
        QCOMPARE(tools[1].toObject()["cache_control"].toObject()["type"].toString(), QString("ephemeral"));
        const QByteArray raw = mg::qt::buildMessagesBody(request(true), "claude-test-model");
        QCOMPARE(raw.count("cache_control"), 2);
    }
    void optionOffKeepsEarlierBytes() {
        auto off = request(false);
        const QByteArray body = mg::qt::buildMessagesBody(off, "claude-test-model");
        QVERIFY(!body.contains("cache_control"));
        const auto doc = QJsonDocument::fromJson(body).object();
        QVERIFY(doc["system"].isString());
        // The earlier format, rebuilt by hand.
        QJsonArray tools;
        for (const auto& t : off.tools)
            tools.append(QJsonObject{{"name", QString::fromStdString(t.name)}, {"description", QString::fromStdString(t.description)},
                                     {"input_schema", QJsonObject{{"type", "object"}}}, {"strict", true}});
        QJsonObject want{{"model", "claude-test-model"}, {"max_tokens", 256},
                         {"messages", QJsonArray{QJsonObject{{"role", "user"}, {"content", QJsonArray{QJsonObject{{"type", "text"}, {"text", "Write bar 1."}}}}}}},
                         {"system", "You are the arranger. Stable instructions."}, {"tools", tools}};
        QCOMPARE(body, QJsonDocument(want).toJson(QJsonDocument::Compact));
    }
    void emptyPrefixMarksNothing() {
        auto r = request(true);
        r.system.clear();
        r.tools.clear();
        auto off = r;
        off.cachePrefix = false;
        QCOMPARE(mg::qt::buildMessagesBody(r, "claude-test-model"), mg::qt::buildMessagesBody(off, "claude-test-model"));
    }
    void localRouteSendsNothingForIt() {
        auto off = request(false);
        QCOMPARE(mg::qt::buildChatCompletionsBody(request(true), "local-model", 0.7, 0.9),
                 mg::qt::buildChatCompletionsBody(off, "local-model", 0.7, 0.9));
        QVERIFY(!mg::qt::buildChatCompletionsBody(request(true), "local-model", 0.7, 0.9).contains("cache"));
    }
    // Scenarios 1 and 2: off in a new installation, kept when turned on; any other stored text is off.
    void settingIsOffAndKept() {
        QTemporaryDir d;
        QSettings s(d.filePath("s.ini"), QSettings::IniFormat);
        auto p = mg::qt::loadProviderSettings(s);
        QVERIFY(!p.cachePrompts && !p.batchOptIn);
        p.cachePrompts = p.batchOptIn = true;
        mg::qt::saveProviderSettings(s, p);
        p = mg::qt::loadProviderSettings(s);
        QVERIFY(p.cachePrompts && p.batchOptIn);
        s.setValue("providers/claude/cachePrompts", "yes");
        QVERIFY(!mg::qt::loadProviderSettings(s).cachePrompts);
    }
    // Scenarios 3 to 6 through the normal route.
    void theSettingReachesEveryClaudeRequest() {
        std::vector<mg::ai::StructuredRequest> on, off, local;
        auto with = chain(&on, true), without = chain(&off, false), other = chain(&local, true, true);
        QVERIFY(with && without && other);
        QVERIFY(with->send(request(false)).ok);
        QVERIFY(without->send(request(false)).ok);
        QVERIFY(on.size() == 1 && on[0].cachePrefix);
        QVERIFY(off.size() == 1 && !off[0].cachePrefix);
        QCOMPARE(mg::ai::requestHash(off[0]), mg::ai::requestHash(request(false)));
        QVERIFY(mg::ai::requestHash(on[0]) != mg::ai::requestHash(off[0]));
        const auto marked = with->previewPayload(request(false)), plain = without->previewPayload(request(false));
        QCOMPARE(marked.body, mg::qt::buildMessagesBody(on[0], "claude-test-model"));
        QCOMPARE(plain.body, mg::qt::buildMessagesBody(off[0], "claude-test-model"));
        QCOMPARE(marked.body.count("cache_control"), 2);
        QVERIFY(!plain.body.contains("cache_control"));
        (void)other->send(request(false));
        QVERIFY(local.empty() || !local[0].cachePrefix);
        QVERIFY(!other->previewPayload(request(false)).body.contains("cache"));
    }
};

MG_QTEST_GUILESS_MAIN(test_cache_prefix_body, TestCachePrefixBody)
#include "test_cache_prefix_body.moc"
