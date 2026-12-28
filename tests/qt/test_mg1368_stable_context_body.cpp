// MG-1368 (CAP-0082, US1): with prompt caching on, every request of a tool conversation marks the system block, the last
// tool and the last block of the song-context turn (the turn the tool loop was given), and no turn the conversation
// added. With caching off the bodies keep MG-1330's off bytes (no marker). Bodies are built offline from the requests a
// scripted tool conversation hands to the adapter: nothing is sent.
#include "mg_test_main.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
#include "midigenesis/ai/toolloop.h"
#include "midigenesis/qt/claude.h"

namespace {
// Keeps every request; answers with a tool call twice, then ends the turn.
class Kept : public mg::ai::ModelProvider {
public:
    explicit Kept(std::vector<mg::ai::StructuredRequest>* got) : got_(got) {}
    std::string name() const override { return "kept"; }
    bool isMock() const override { return true; }
    mg::ai::ProviderCapabilities capabilities() const override { return mg::ai::claudeCapabilities(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& r) override {
        got_->push_back(r);
        mg::ai::StructuredResponse out;
        out.ok = true;
        out.model = r.model;
        out.usage.reported = true;
        if (got_->size() < 3) {
            out.stopReason = mg::ai::StopReason::ToolUse;
            out.text = "Looking.";
            out.toolCalls.push_back({"toolu_" + std::to_string(got_->size()), "song_summary", mg::Json(mg::JsonObject{})});
        } else {
            out.stopReason = mg::ai::StopReason::EndTurn;
            out.text = "Done.";
        }
        return out;
    }

private:
    std::vector<mg::ai::StructuredRequest>* got_;
};

mg::ai::StructuredRequest request(bool cache) {
    mg::ai::StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.model = "claude-test-model";
    r.system = "You are the arranger. Stable instructions.";
    r.turns = {{"user", "Song context: 8 bars in D minor. Write bar 1.", {}, {}}};
    r.maxTokens = 256;
    r.cachePrefix = cache;
    return r;
}

// `songContext` false: the options every product caller uses today. `declared`: the caller's own declaration.
std::vector<mg::ai::StructuredRequest> conversation(bool cache, bool songContext = true, std::optional<std::size_t> declared = {}) {
    std::vector<mg::ai::StructuredRequest> got;
    Kept p(&got);
    mg::ai::ClientTool t;
    t.definition = {"song_summary", "Summary of the song", mg::Json(mg::JsonObject{{"type", mg::Json("object")}}), false};  // not strict: the markers are under test, not the schema
    t.handler = [](const mg::Json&) { return mg::ai::ToolOutcome{true, "8 bars"}; };
    mg::ai::ToolLoopOptions options;
    if (songContext) options.cacheSongContext = true;
    auto first = request(cache);
    if (declared) {  // two turns given; the caller names one of them
        first.turns.insert(first.turns.begin(), {{"user", "Song facts.", {}, {}}, {"assistant", "Noted.", {}, {}}});
        first.stableContextTurn = declared;
    }
    const auto res = mg::ai::runToolLoop(p, first, {t}, options);
    if (!res.ok) qWarning("tool loop failed: %s", res.failure.code.c_str());
    return got;
}

bool marked(const QJsonValue& v) { return v.toObject().contains("cache_control"); }

// The messages that carry a marker, as "message <i> block <j>".
QStringList markedMessages(const QJsonObject& body) {
    QStringList out;
    const auto msgs = body["messages"].toArray();
    for (qsizetype i = 0; i < msgs.size(); ++i) {
        const auto content = msgs[i].toObject()["content"].toArray();
        for (qsizetype j = 0; j < content.size(); ++j)
            if (marked(content[j])) out << QString("message %1 block %2").arg(i).arg(j);
    }
    return out;
}
}  // namespace

class TestMg1368StableContextBody : public QObject {
    Q_OBJECT
private slots:
    // AS-1, SC-001: 3 of 3 bodies carry exactly 3 markers (system, last tool, song-context turn) and 0 on added turns.
    void markedOnEveryCallOfTheConversation() {
        const auto got = conversation(true);
        QCOMPARE(got.size(), std::size_t(3));
        for (std::size_t k = 0; k < got.size(); ++k) {
            QVERIFY(got[k].stableContextTurn.has_value());
            QCOMPARE(*got[k].stableContextTurn, std::size_t(0));
            const QByteArray raw = mg::qt::buildMessagesBody(got[k], "claude-test-model");
            const auto body = QJsonDocument::fromJson(raw).object();
            QCOMPARE(body["messages"].toArray().size(), qsizetype(1 + 2 * k));
            const QStringList where = markedMessages(body);
            if (where != QStringList{"message 0 block 0"})
                QFAIL(qPrintable(QString("call %1: markers on %2, want only message 0 block 0").arg(k + 1).arg(where.join(", "))));
            QVERIFY(marked(body["system"].toArray()[0]));
            const auto tools = body["tools"].toArray();
            QVERIFY(marked(tools[tools.size() - 1]));
            QCOMPARE(raw.count("cache_control"), qsizetype(3));
        }
    }
    // The product's options mark no turn: the Models panel and the privacy guide say only instructions and tools are kept.
    void productOptionsKeepTheSongContextUnmarked() {
        const auto got = conversation(true, false);
        QCOMPARE(got.size(), std::size_t(3));
        for (const auto& r : got) {
            QVERIFY(!r.stableContextTurn.has_value());
            const QByteArray raw = mg::qt::buildMessagesBody(r, "claude-test-model");
            QCOMPARE(markedMessages(QJsonDocument::fromJson(raw).object()), QStringList{});
            QCOMPARE(raw.count("cache_control"), qsizetype(2));
        }
    }
    // FR-003: a caller's own declaration is kept, with the option on.
    void callersOwnDeclarationIsKept() {
        const auto got = conversation(true, true, 0);
        QCOMPARE(got.size(), std::size_t(3));
        for (const auto& r : got) {
            QCOMPARE(r.stableContextTurn.value_or(99), std::size_t(0));
            const auto body = QJsonDocument::fromJson(mg::qt::buildMessagesBody(r, "claude-test-model")).object();
            QCOMPARE(markedMessages(body), QStringList{"message 0 block 0"});
        }
    }
    // PF-1 (plant): a marker that moves to the newest turn is seen by the same check that passes above.
    void markerOnTheNewestTurnIsCaught() {
        const auto got = conversation(true);
        QCOMPARE(got.size(), std::size_t(3));
        for (std::size_t k = 1; k < got.size(); ++k) {
            auto planted = got[k];
            planted.stableContextTurn = planted.turns.size() - 1;
            const auto body = QJsonDocument::fromJson(mg::qt::buildMessagesBody(planted, "claude-test-model")).object();
            QVERIFY(markedMessages(body) != QStringList{"message 0 block 0"});
        }
    }
    // AS-2: caching off gives no marker and the bytes of a request with nothing declared (MG-1330's off body).
    void offKeepsTheBytes() {
        const auto got = conversation(false);
        QCOMPARE(got.size(), std::size_t(3));
        for (const auto& r : got) {
            auto undeclared = r;
            undeclared.stableContextTurn.reset();
            const QByteArray raw = mg::qt::buildMessagesBody(r, "claude-test-model");
            QVERIFY(!raw.contains("cache_control"));
            QCOMPARE(raw, mg::qt::buildMessagesBody(undeclared, "claude-test-model"));
        }
    }
    // Edge: a single call with one user turn declared marks that turn; nothing declared keeps MG-1330's two markers.
    void singleTurnDeclaredAndUndeclared() {
        auto r = request(true);
        r.tools = {{"song_summary", "Summary", mg::Json(mg::JsonObject{{"type", mg::Json("object")}}), true}};
        QCOMPARE(mg::qt::buildMessagesBody(r, "claude-test-model").count("cache_control"), qsizetype(2));
        r.stableContextTurn = 0;
        const auto body = QJsonDocument::fromJson(mg::qt::buildMessagesBody(r, "claude-test-model")).object();
        QCOMPARE(markedMessages(body), QStringList{"message 0 block 0"});
    }
};

MG_QTEST_GUILESS_MAIN(test_mg1368_stable_context_body, TestMg1368StableContextBody)
#include "test_mg1368_stable_context_body.moc"
