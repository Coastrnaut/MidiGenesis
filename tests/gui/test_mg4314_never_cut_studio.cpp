// MG-4314, the person's way (offscreen): a text for an AI goes out whole, or the studio says why nothing was sent.
//   - AI verbs over the Claude API: a request over the limit is refused after the person's Send, before the consent
//     question; no request, no consent file, no call record; the panel shows the reason;
//   - Compose with AI: a plan request over the limit is not sent and the step panel shows the reason;
//   - AI Regenerate, AI Vary and AI Revise: two bars with 480 notes give a text of more than 20000 bytes that reaches the
//     adapter whole; two bars with 4200 notes give more than 400000 bytes, which the studio's own chain refuses: the
//     adapter is not asked, no request is counted, and the dialog says why.
// Every provider here is a scripted MOCK; no network, no spend.
#include "mg_test_main.h"
#include <QComboBox>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
#include <filesystem>
#include <map>
#include <memory>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/mock_http_server.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_song_flow.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "api_verb_transport.h"
#include "brief_panel.h"
#include "composer_tabs.h"
#include "connect_claude_dialog.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "pianoroll_raster.h"  // LayeredRollWidget
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;
using mgtest::MockHttpServer;
namespace ar = mg::ai::apiroute;

namespace {
const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-mg4314-key-000000000000000");
const QString kWhy = QStringLiteral("the text is too long to send");

class MemoryStore : public qt::CredentialStore {
public:
    std::map<QString, QString> items;
    std::optional<QString> read(const QString& t) const override {
        auto it = items.find(t);
        return it == items.end() ? std::nullopt : std::optional<QString>(it->second);
    }
    Result<bool> write(const QString& t, const QString& s) override {
        items[t] = s;
        return true;
    }
    Result<bool> remove(const QString& t) override { return items.erase(t) > 0; }
    QString backendName() const override { return "memory (test)"; }
};

MainWindow::Options opts(QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("never-cut.mgworkspace");
    o.credentialStore = std::make_shared<MemoryStore>();
    return o;
}

struct MockModels : ai::ClaudeModelsPort {  // scripted MOCK model list: never a real connection
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        return {ai::ProviderFailure{},
                R"({"data":[{"id":"claude-opus-mock-8","display_name":"Claude Opus Mock 8","created_at":"2026-11-20T00:00:00Z","line":"opus",)"
                R"("lifecycle":"active","max_input_tokens":200000,"max_tokens":64000}],"has_more":false,"last_id":null})"};
    }
    bool isMock() const override { return true; }
};

// The real privacy step with a small limit over a scripted MOCK that must not be reached.
struct SmallLimit {
    explicit SmallLimit(std::size_t limit) : filter(mock, policy(limit)) {}
    static ai::PrivacyPolicy policy(std::size_t limit) {
        ai::PrivacyPolicy p;
        p.maxTurnChars = limit;
        return p;
    }
    static std::shared_ptr<ai::ModelProvider> provider(const std::shared_ptr<SmallLimit>& s) {
        return std::shared_ptr<ai::ModelProvider>(s, &s->filter);
    }
    ai::ScriptedModelProvider mock{"never-cut-mock", ai::localCompatibleCapabilities(false), {}};
    ai::PrivacyFilteredProvider filter;
};

// A MOCK adapter that keeps the longest text it was given; it answers with one note.
struct Adapter {
    std::atomic<int> calls{0};
    std::string longest;  // read only after the request has ended
};
class AdapterProvider : public ai::ModelProvider {
public:
    explicit AdapterProvider(std::shared_ptr<Adapter> a) : a_(std::move(a)) {}
    std::string name() const override { return "scripted-claude-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        ++a_->calls;
        for (const auto& t : r.turns)
            if (t.text.size() > a_->longest.size()) a_->longest = t.text;
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = r.model;
        NotePatch p;
        p.add = {NoteAdd{"Bass", 70, 4 * mgtest::kModeBar + mgtest::kModeBar / 2, mgtest::kModeBar / 4, 90}};
        out.ok = true;
        out.text = roleResultDocument("scripted mock answer", {}, p).dump();
        out.stopReason = ai::StopReason::EndTurn;
        out.usage.inputTokens = 400;
        out.usage.outputTokens = 60;
        out.usage.reported = true;
        return out;
    }
    void cancel() override {}

private:
    std::shared_ptr<Adapter> a_;
};

template <class T>
T* waitForChild(QObject* root) {
    T* found = nullptr;
    for (int i = 0; i < 300 && !found; ++i) {
        for (auto* c : root->findChildren<T*>())
            if (c->isVisible()) found = c;
        if (!found) QTest::qWait(20);
    }
    return found;
}

QWidget* tab(MainWindow& w, const char* id) {
    auto* tabs = w.findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
    for (int i = 0; i < tabs->count(); ++i)
        if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(id)) return tabs->widget(i);
    return nullptr;
}
}  // namespace

class TestMg4314NeverCutStudio : public QObject {
    Q_OBJECT
private slots:
    void aiVerbSaysWhy();
    void composeWithAiSaysWhy();
    void regenerateSendsWholeAndSaysWhy() { regionAction(ContextActionKind::Regenerate); }
    void varySendsWholeAndSaysWhy() { regionAction(ContextActionKind::Vary); }
    void reviseSendsWholeAndSaysWhy() { regionAction(ContextActionKind::Revise); }

private:
    void regionAction(ContextActionKind kind);
};

void TestMg4314NeverCutStudio::aiVerbSaysWhy() {
    QTemporaryDir dir;
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "never-cut-verb").take();
    auto small = std::make_shared<SmallLimit>(300);
    ar::Options o;
    o.model = "claude-test-model";
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = std::filesystem::path(dir.path().toStdWString());
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    std::shared_ptr<ar::ApiVerbRoute> route = ar::ApiVerbRoute::create(SmallLimit::provider(small), std::move(o)).value();
    int asked = 0;
    auto transport = std::make_shared<ApiRouteVerbTransport>(route, [&asked](const ar::Preview&, const QString&) {
        ++asked;
        return true;
    });
    AiVerbPanel panel(svc, "main");
    panel.setTransport(transport);
    panel.setVerb(ai::verbs::Verb::Create);
    panel.setSentence("an industrial metal song at 140 BPM with a half-time bridge");
    QVERIFY(panel.prepare());
    QVERIFY(panel.confirmSend());
    QTRY_VERIFY_WITH_TIMEOUT(!panel.busy(), 10000);
    QVERIFY2(panel.statusText().contains(kWhy) && panel.statusText().contains("privacy.text_too_long") &&
                 panel.statusText().contains("nothing was sent"),
             qPrintable(panel.statusText()));
    QCOMPARE(asked, 0);  // no question about a request that cannot be sent
    QCOMPARE(small->mock.calls(), 0);
    QVERIFY(!panel.preview()->applyEnabled());
    int files = 0;
    std::error_code ec;
    for (const auto& e : std::filesystem::recursive_directory_iterator(std::filesystem::path(dir.path().toStdWString()), ec)) {
        const std::string name = e.path().filename().string();
        files += name == "consent.json" || name == "calls.jsonl" ? 1 : 0;
    }
    QCOMPARE(files, 0);  // no consent and no call was recorded
}

void TestMg4314NeverCutStudio::composeWithAiSaysWhy() {
    QTemporaryDir d;
    MainWindow w(opts(d));
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    AiSongFlow* flow = w.studioShell()->aiSongFlow();
    QVERIFY(flow);
    auto small = std::make_shared<SmallLimit>(300);
    flow->setProviderSource([small] { return AiSongFlow::Connection{SmallLimit::provider(small), {}, {}}; });
    QVERIFY(w.composeWithAi());
    auto* briefTab = qobject_cast<BriefPanel*>(tab(w, "brief"));
    auto* panel = qobject_cast<AiSongFlowPanel*>(tab(w, "ai_song"));
    QVERIFY(briefTab && panel);
    composer::SongBrief brief;
    brief.prompt = "A warm evening song with a walking bass line and soft keys.";
    briefTab->setBrief(brief);
    QVERIFY(panel->triggerPrimary());
    QTRY_VERIFY_WITH_TIMEOUT(!flow->isBusy(), 20000);
    QTRY_VERIFY2(panel->statusLabel()->text().contains(kWhy), qPrintable(panel->statusLabel()->text()));
    QVERIFY(panel->statusLabel()->text().contains("privacy.text_too_long"));
    QCOMPARE(small->mock.calls(), 0);
    QVERIFY(!flow->proposal().has_value());
}

void TestMg4314NeverCutStudio::regionAction(ContextActionKind kind) {
    QTemporaryDir d;
    MockHttpServer noLocalModel;
    noLocalModel.status = 404;
    noLocalModel.reason = "Not Found";
    noLocalModel.body = "{}";
    auto models = std::make_shared<MockModels>();
    auto adapter = std::make_shared<Adapter>();
    MainWindow w(opts(d));
    StudioAiConnection* conn = findStudioAiConnection(&w);
    QVERIFY(conn);
    conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
    conn->setDetectPorts({static_cast<int>(noLocalModel.port())});
    conn->setModelsPortFactory([models] { return models; });
    w.providerFactory().setAdapterBuilder([adapter](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
        return std::make_unique<AdapterProvider>(adapter);
    });
    w.setConsentPrompter([](const qt::ConsentRequest&) { return qt::ConsentScope::Session; });
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    Composition song = mgtest::modeSong();
    std::vector<StableId> dense, tooDense;  // a few notes of each region: every note in their bars is part of the text
    const auto add = [&song](Tick start, int pitch) {
        Note n;
        n.id = song.allocateId();
        n.start = start;
        n.duration = 4;
        n.pitch = pitch;
        song.tracks[0].notes.push_back(n);
        return n.id;
    };
    for (int i = 0; i < 480; ++i) {  // bars 5-6: more than 20000 bytes
        const StableId id = add(4 * mgtest::kModeBar + i * 8, 48 + i % 12);
        if (i == 0 || i == 479) dense.push_back(id);
    }
    for (int i = 0; i < 4200; ++i) {  // bars 9-10: more than 400000 bytes
        const StableId id = add(8 * mgtest::kModeBar + i % (2 * mgtest::kModeBar), (i < 2 * mgtest::kModeBar ? 48 : 88) + i % 40);
        if (i == 0 || i == 2 * mgtest::kModeBar - 1) tooDense.push_back(id);
    }
    w.document()->setComposition(song, QStringLiteral("seed"));
    QString why;
    QVERIFY2(w.document()->flushAutosave(&why), qPrintable(why));

    StartScreenDialog* s = w.studioShell()->openStartScreen();
    QVERIFY(s);
    s->composeAiButton()->click();
    auto* connect = waitForChild<ConnectClaudeDialog>(&w);
    QVERIFY(connect);
    connect->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    connect->startConnect();
    QTRY_VERIFY_WITH_TIMEOUT(!s->isVisible(), 10000);
    auto* acts = w.findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(acts && acts->providerAvailable());

    for (const bool over : {false, true}) {
        QVERIFY(w.studioShell()->selection().setNotes(over ? tooDense : dense));
        ContextActionDialog* dlg = acts->openAction(w.studioShell()->layeredRoll(), kind, ContextTargetKind::Selection);
        QVERIFY(dlg);
        dlg->routeBox()->setCurrentIndex(1);
        if (dlg->countBox()->isEnabled()) dlg->countBox()->setValue(1);
        dlg->wordsBox()->setPlainText(QStringLiteral("a busier bass"));
        QVERIFY2(dlg->createButton()->isEnabled() && dlg->preview(), qPrintable(dlg->statusText()));
        const std::string shown = dlg->preview()->payload;
        const bool made = dlg->createCandidates();
        const QString status = dlg->statusText();
        SessionService sessions(w.document()->workspaceService()->store());
        const auto listed = ContextActionService(*w.document()->workspaceService(), sessions).list();
        QVERIFY(listed.ok() && !listed.value().empty());
        if (over) {
            QVERIFY2(shown.size() > 400000, qPrintable(QString::number(shown.size())));
            QVERIFY(!made);
            QVERIFY2(status.contains(kWhy) && status.contains("the limit is 400000") && status.contains("nothing was sent"), qPrintable(status));
            QCOMPARE(listed.value().back().code, std::string("privacy.text_too_long"));
            QCOMPARE(listed.value().back().requests, std::int64_t(0));
            QCOMPARE(adapter->calls.load(), 1);  // only the request before this one
        } else {
            QVERIFY2(made, qPrintable(status));
            QVERIFY2(adapter->longest.size() > 20001, qPrintable(QString::number(adapter->longest.size())));
            const auto sent = Json::parse(adapter->longest), before = Json::parse(shown);
            QVERIFY2(sent.ok() && before.ok(), "the text that arrived is complete JSON");
            const Json& notes = sent.value()["region"]["context"]["notes"];
            QVERIFY(notes.isArray() && notes.asArray().size() >= 480);
            QVERIFY(notes.dump() == before.value()["region"]["context"]["notes"].dump());  // every note, to the last one
            QCOMPARE(sent.value()["action"].asString(), std::string(contextActionName(kind)));
            QCOMPARE(adapter->calls.load(), 1);
        }
        dlg->close();
    }
}

MG_QTEST_MAIN(test_mg4314_never_cut_studio, TestMg4314NeverCutStudio)
#include "test_mg4314_never_cut_studio.moc"
