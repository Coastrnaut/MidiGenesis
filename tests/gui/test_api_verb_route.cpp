// MG-3655 the Claude API verb route (offscreen). The provider is the scripted mock only; nothing reaches a real model or
// the network. Rows: Create through the API route asks the song's consent once (model, key, cap named), sends exactly one
// request after the person's confirm and applies the new chart song; a declined consent sends nothing; the "cli" route
// chosen but not connected never falls to the API even when the API is chosen and available; with only the API chosen,
// the API transport is the current one, labelled with the model and key.
#include "mg_test_main.h"
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <fstream>
#include <sstream>

#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "api_verb_transport.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

using namespace mg;
using namespace mg::gui;
namespace v = mg::ai::verbs;
namespace ar = mg::ai::apiroute;

namespace {
std::string fixture(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::shared_ptr<ai::ScriptedModelProvider> provider(const std::string& reply) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = reply;
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "req-mock-1";
    r.usage.reported = true;
    r.usage.inputTokens = 10;
    r.usage.outputTokens = 20;
    return std::make_shared<ai::ScriptedModelProvider>("api-mock", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
}

std::shared_ptr<ar::ApiVerbRoute> route(std::shared_ptr<ai::ModelProvider> p, const QString& folder) {
    ar::Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = std::filesystem::path(folder.toStdWString());
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    return ar::ApiVerbRoute::create(std::move(p), std::move(o)).value();
}

class StubTransport : public VerbTransport {
public:
    QString label() const override { return QStringLiteral("stub"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const v::VerbRequest&) override { return {}; }
    void cancel() override {}
};

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    Song() { svc.emplace(ws::WorkspaceService::create(store, "api-route-gui").take()); }
};
}  // namespace

class TestApiVerbRoute : public QObject {
    Q_OBJECT
private slots:
    void createThroughApiRoute() {
        QTemporaryDir dir;
        Song s;
        auto p = provider(fixture("replies/create_valid.txt"));
        int asked = 0;
        ar::Preview seen;
        auto t = std::make_shared<ApiRouteVerbTransport>(route(p, dir.path()), [&](const ar::Preview& pv, const QString&) {
            ++asked;
            seen = pv;
            return true;
        });
        QVERIFY(t->label().contains("Claude API claude-test-model (key studio)") && t->label().contains("mock"));
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(t);
        panel.setVerb(v::Verb::Create);
        panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
        QVERIFY(panel.prepare());
        QCOMPARE(p->calls(), 0);  // nothing before the person's confirm
        QVERIFY(panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy() && panel.preview()->applyEnabled(), 10000);
        QCOMPARE(asked, 1);
        QCOMPARE(seen.model, std::string("claude-test-model"));
        QCOMPARE(seen.capMicros, std::int64_t{5'000'000});
        QCOMPARE(p->calls(), 1);
        QCOMPARE(p->lastRequest().turns.size(), std::size_t{1});
        QVERIFY(p->lastRequest().tools.empty());
        QSignalSpy created(&panel, &AiVerbPanel::createApplied);
        QVERIFY2(panel.applyResult(), qPrintable(panel.statusText()));
        QCOMPARE(created.count(), 1);
        QVERIFY(ar::openCalls(std::filesystem::path(dir.path().toStdWString())).empty());  // the record was closed
    }

    void declinedConsentSendsNothing() {
        QTemporaryDir dir;
        Song s;
        auto p = provider(fixture("replies/create_valid.txt"));
        auto t = std::make_shared<ApiRouteVerbTransport>(route(p, dir.path()), [](const ar::Preview&, const QString&) { return false; });
        AiVerbPanel panel(*s.svc, "main");
        panel.setTransport(t);
        panel.setVerb(v::Verb::Create);
        panel.setSentence("a funk song");
        QVERIFY(panel.prepare() && panel.confirmSend());
        QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
        QCOMPARE(p->calls(), 0);
        QVERIFY(!panel.preview()->applyEnabled());
    }

    void chosenCliNeverFallsToApi() {
        QTemporaryDir dir;
        auto p = provider("x");
        auto r = route(p, dir.path());
        installApiVerbTransport([] { return true; }, [r] { return r; }, [] {});
        // Only the API chosen: its transport is current.
        auto cur = currentVerbTransport();
        QVERIFY(cur && cur->label().startsWith("Claude API"));
        QCOMPARE(QString::fromStdString(chosenVerbRoute()), QString("api"));
        // Claude Code chosen but not connected: no transport, never the API in its place.
        VerbRoute cli;
        cli.chosen = [] { return true; };
        cli.transport = []() -> std::shared_ptr<VerbTransport> { return nullptr; };
        setVerbRoute("cli", cli);
        QVERIFY(!currentVerbTransport());
        QVERIFY(verbBackendChosen());
        QCOMPARE(QString::fromStdString(chosenVerbRoute()), QString("cli"));
        // Claude Code chosen and connected: the CLI transport.
        auto stub = std::make_shared<StubTransport>();
        cli.transport = [stub]() -> std::shared_ptr<VerbTransport> { return stub; };
        setVerbRoute("cli", cli);
        QCOMPARE(currentVerbTransport(), std::shared_ptr<VerbTransport>(stub));
        clearVerbRoute("cli");
        clearVerbRoute("api");
        QVERIFY(!currentVerbTransport() && !verbBackendChosen());
        QCOMPARE(p->calls(), 0);
    }
};

MG_QTEST_MAIN(test_api_verb_route, TestApiVerbRoute)
#include "test_api_verb_route.moc"
