// MG-1330 (CAP-0044, AC-1, US1): with cachePrefix the Claude body marks the stable prefix (the system block and the last
// tool) with an ephemeral cache breakpoint and nothing else; without it the body is byte-identical to the earlier
// format; an empty prefix marks nothing; the local (OpenAI-compatible) body sends nothing for it. Bodies are built
// offline: no request is sent.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"

namespace {
mg::ai::StructuredRequest request(bool cache) {
    mg::ai::StructuredRequest r;
    r.model = "claude-test-model";
    r.system = "You are the arranger. Stable instructions.";
    r.turns = {{"user", "Write bar 1.", {}, {}}};
    mg::Json schema(mg::JsonObject{{"type", mg::Json("object")}});
    r.tools = {{"song_summary", "Summary of the song", schema, true}, {"song_notes", "Notes of bars", schema, true}};
    r.maxTokens = 256;
    r.cachePrefix = cache;
    return r;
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
};

MG_QTEST_GUILESS_MAIN(test_cache_prefix_body, TestCachePrefixBody)
#include "test_cache_prefix_body.moc"
