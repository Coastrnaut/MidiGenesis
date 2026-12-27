// MG-488 through the shared pipeline: every MG-482 chain's privacy layer refuses raw audio or file content before the
// adapter (zero adapter calls), a scoped context passes and is exactly what the payload preview (MG-487) shows. Mock
// adapters and an offline-mode real adapter only; nothing is contacted.
#include "mg_test_main.h"
#include <QtTest>
#include <memory>

#include "midigenesis/ai/context_scope.h"
#include "midigenesis/qt/provider_factory.h"

using namespace mg;
using namespace mg::ai;
using namespace mg::qt;

namespace {
Composition song() {
    Composition c;
    c.title = "Chain Title Marker";
    c.metadata["author"] = "Chain Author Marker";
    Track t;
    t.id = 7;
    t.name = "Chain Track Marker";
    t.role = TrackRole::Bass;
    for (int bar = 0; bar < 8; ++bar) t.notes.push_back(Note{static_cast<StableId>(100 + bar), bar * 1920, 480, 40, 90});
    c.tracks.push_back(t);
    return c;
}
StructuredRequest withText(const std::string& text) {
    StructuredRequest r;
    r.content = mg::ai::SongContent::noSong();
    r.system = "You are a bass specialist.";
    r.turns = {{"user", text, {}, {}}};
    r.maxTokens = 16;
    return r;
}
}  // namespace

class ContextChainTest : public QObject {
    Q_OBJECT
private slots:
    void rawMediaRefusedBeforeTheAdapter() {
        ProviderFactory f;
        ScriptedModelProvider* mock = nullptr;
        f.setAdapterBuilder([&mock](const AdapterSpec&) -> std::unique_ptr<ModelProvider> {
            StructuredResponse ok;
            ok.ok = true;
            ok.text = "ok";
            auto p = std::make_unique<ScriptedModelProvider>("mock", localCompatibleCapabilities(false), std::vector<StructuredResponse>{ok});
            mock = p.get();
            return p;
        });
        ProviderChainOptions o;
        o.local = LlmEndpointConfig{};
        o.local->baseUrl = "http://127.0.0.1:9/v1";
        o.local->model = "m";
        auto chain = std::move(f.build(std::move(o))).take();
        for (const std::string& bad : {std::string("data:audio/wav;base64,UklGRiQAAABXQVZF"), std::string("see file:///D:/stems/bass.wav"),
                                       std::string(400, 'Q'), std::string("MThd\x00\x00\x00\x06", 8)}) {
            const auto r = chain->send(withText(bad));
            QCOMPARE(QString::fromStdString(r.failure.code), QString("privacy.raw_media"));
        }
        QCOMPARE(mock->calls(), 0);
        ContextScope scope;
        scope.tracks = {7};
        const auto ctx = buildScopedContext(song(), scope, PrivacyPolicy{}).value();
        QVERIFY(chain->send(withText("Rework this bass line: " + ctx.text)).ok);
        QCOMPARE(mock->calls(), 1);
        const std::string sent = mock->lastRequest().turns.front().text;
        for (const char* marker : {"Chain Title Marker", "Chain Author Marker", "Chain Track Marker"})
            QVERIFY2(sent.find(marker) == std::string::npos, marker);
    }

    void previewShowsTheScopedContext() {
        ProviderChainOptions o;
        o.local = LlmEndpointConfig{};  // offline network mode: the real adapter never connects
        o.local->baseUrl = "http://127.0.0.1:9/v1";
        o.local->model = "m";
        PrivacyPolicy p;
        o.privacy = p;
        auto chain = std::move(ProviderFactory().build(std::move(o))).take();
        ContextScope scope;
        scope.tracks = {7};
        scope.startBar = 2;
        scope.bars = 2;
        const auto ctx = buildScopedContext(song(), scope, p).value();
        const auto pv = chain->previewPayload(withText(ctx.text));
        QCOMPARE(ctx.sharedNotes, 2);
        QVERIFY(pv.body.contains("\\\"tracks\\\""));  // the JSON context travels as an escaped JSON string
        QVERIFY(!pv.body.contains("Chain Title Marker"));
        QVERIFY(!pv.body.contains("Chain Author Marker"));
    }
};

MG_QTEST_GUILESS_MAIN(test_context_chain, ContextChainTest)
#include "test_context_chain.moc"
