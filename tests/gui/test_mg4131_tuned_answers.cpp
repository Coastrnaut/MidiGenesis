// MG-4131, the person's way: an offscreen Studio 2.0 window over a real song folder, connected to Claude through the start
// screen (a scripted MOCK models list and a scripted MOCK adapter behind the real chain: consent, budget, audit, privacy). The
// song has a guitar and the person chooses Drop C in the window.
//   tunedNotesAccepted   Vary and Regenerate with AI answer with notes 36 to 39: every answer waits in Approvals
//   refusedAnswerKept    note 35: the dialog names guitar, bar, beat, note and range; AI activity lists the answer with its
//                        note, also in a new window on the same folder; one request in all
//   refusedRevision      the revision panel says the same for a scripted MOCK sender
// Every provider here is a MOCK, labelled as such; no network, no spend.
#include "mg_test_main.h"
#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStatusBar>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTreeWidget>
#include <QtTest>
#include <atomic>
#include <map>
#include <memory>

#include "../core_standalone/tuned_answer_fixture.h"
#include "../support/mock_http_server.h"
#include "ai_activity_view.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "connect_claude_dialog.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/qt/providersettings.h"
#include "pianoroll_raster.h"  // LayeredRollWidget
#include "revision_request_panel.h"
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;
using mgtest::MockHttpServer;
using tuned::kModeBar;

namespace {

const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-mg4131-key-000000000000000");
const QString kWhy = QStringLiteral("Guitar, bar 5, beat 3: pitch 35 (B1) is outside drop c guitar C2..E6 (36..88)");
const QString kPlace = QStringLiteral("AI activity, Refused AI answers. Nothing was sent again.");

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

MainWindow::Options opts(QTemporaryDir& d, std::shared_ptr<qt::CredentialStore> store) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.extensionDir = d.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = d.filePath("tuned.mgworkspace");
    o.credentialStore = std::move(store);
    return o;
}

QByteArray claudeList() {  // scripted MOCK model list: one MOCK Opus
    return R"({"data":[{"id":"claude-opus-mock-8","display_name":"Claude Opus Mock 8","created_at":"2026-11-20T00:00:00Z","line":"opus",)"
           R"("lifecycle":"active","max_input_tokens":200000,"max_tokens":64000}],"has_more":false,"last_id":null})";
}
struct MockModels : ai::ClaudeModelsPort {  // scripted MOCK: never a real connection
    std::atomic<int> calls{0};
    ai::ModelsPageResponse fetchPage(const std::string&, const std::string&, const std::atomic<bool>&) override {
        ++calls;
        return {ai::ProviderFailure{}, claudeList().toStdString()};
    }
    bool isMock() const override { return true; }
};

// Scripted MOCK Claude adapter: one guitar note per answer, in the order of `pitches`.
class GuitarMock : public ai::ModelProvider {
public:
    explicit GuitarMock(std::vector<int> p) : pitches(std::move(p)) {}
    std::string name() const override { return "scripted-claude-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        const std::size_t n = static_cast<std::size_t>(calls++);
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = n == otherAt ? "claude-other-mock-9" : r.model;
        if (n >= pitches.size()) {
            out.failure = ai::makeFailure(ai::FailureKind::InvalidRequest, "mock.unscripted", "no scripted reply (mock)");
            return out;
        }
        out.ok = true;
        out.text = tuned::answer(tuned::guitarNote(pitches[n], tuned::kFree + static_cast<Tick>(n) * 120)).dump();
        out.stopReason = ai::StopReason::EndTurn;
        out.usage.inputTokens = 500;
        out.usage.outputTokens = 80;
        out.usage.reported = true;
        return out;
    }
    void cancel() override {}
    const std::vector<int> pitches;
    std::size_t otherAt = static_cast<std::size_t>(-1);  // MG-4969: this answer (from 0) names another model
    std::atomic<int> calls{0};
};
class Forwarder : public ai::ModelProvider {
public:
    explicit Forwarder(std::shared_ptr<ai::ModelProvider> p) : p_(std::move(p)) {}
    std::string name() const override { return p_->name(); }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return p_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override { return p_->send(r); }
    void cancel() override { p_->cancel(); }

private:
    std::shared_ptr<ai::ModelProvider> p_;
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

// The studio with the person's song: a guitar part, Drop C chosen in the window, Claude (MOCK) connected.
struct Studio {
    QTemporaryDir dir;
    std::shared_ptr<MemoryStore> keys = std::make_shared<MemoryStore>();
    MockHttpServer noLocal;  // MOCK loopback port without a model server (the local probe finds nothing)
    std::shared_ptr<MockModels> models = std::make_shared<MockModels>();
    std::shared_ptr<GuitarMock> adapter;
    std::unique_ptr<MainWindow> w;

    explicit Studio(std::vector<int> pitches) : adapter(std::make_shared<GuitarMock>(std::move(pitches))) {
        noLocal.status = 404;
        noLocal.reason = "Not Found";
        noLocal.body = "{}";
    }
    void open() {
        w.reset();
        w = std::make_unique<MainWindow>(opts(dir, keys));
        if (StudioAiConnection* conn = findStudioAiConnection(w.get())) {  // before the window is shown: only MOCK ports are asked
            conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
            conn->setDetectPorts({static_cast<int>(noLocal.server.serverPort())});
            conn->setModelsPortFactory([m = models] { return m; });
        }
        w->providerFactory().setAdapterBuilder([a = adapter](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<Forwarder>(a);
        });
        w->show();
        QVERIFY(QTest::qWaitForWindowExposed(w.get()));
    }
    ws::WorkspaceService* song() const { return w->document()->workspaceService(); }
    void start() {
        open();
        QVERIFY(findStudioAiConnection(w.get()));
        w->document()->setComposition(tuned::songWithGuitar(nullptr), QStringLiteral("seed"));
        QVERIFY(w->setSongTuning("drop_c"));
        QString why;
        QVERIFY2(w->document()->flushAutosave(&why), qPrintable(why));
        StartScreenDialog* s = w->studioShell()->openStartScreen();
        QVERIFY(s);
        s->composeAiButton()->click();
        auto* connect = waitForChild<ConnectClaudeDialog>(w.get());
        QVERIFY(connect);
        connect->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
        connect->startConnect();
        QTRY_VERIFY_WITH_TIMEOUT(!s->isVisible(), 10000);
        QCOMPARE(adapter->calls.load(), 0);
    }
    // Selects the guitar notes of bars 5-6, opens the action, chooses the AI and creates; returns the status text.
    QString act(ContextActionKind kind, int count, bool* created) {
        auto* acts = w->findChild<ContextAiActions*>("contextAiActions");
        if (!acts || !acts->providerAvailable()) return QStringLiteral("no provider");
        std::vector<StableId> notes;
        for (const auto& t : song()->snapshot("main").value().envelope.score.tracks)
            if (t.name == "Guitar")
                for (const auto& n : t.notes)
                    if (n.start >= 4 * kModeBar && n.start < 6 * kModeBar) notes.push_back(n.id);
        *created = false;
        (void)w->studioShell()->selection().setNotes(notes);  // false when they are selected already
        ContextActionDialog* dlg = acts->openAction(w->studioShell()->layeredRoll(), kind, ContextTargetKind::Selection);
        if (!dlg) return QStringLiteral("no dialog");
        dlg->routeBox()->setCurrentIndex(1);
        if (kind == ContextActionKind::Vary) dlg->countBox()->setValue(count);
        dlg->wordsBox()->setPlainText(QStringLiteral("a lower guitar"));
        *created = dlg->createCandidates();
        const QString text = dlg->statusText();
        dlg->close();
        return text;
    }
    std::size_t waiting() const {
        SessionService sessions(song()->store());
        auto inbox = buildApprovalInbox(*song(), sessions);
        std::size_t n = 0;
        if (inbox.ok())
            for (const auto& i : inbox.value().items) n += i.kind == InboxItemKind::Patch ? 1 : 0;
        return n;
    }
    // Opens AI activity with the button of the status bar.
    AiActivityView* activity() const {
        if (auto* button = w->statusBar()->findChild<QToolButton*>(QStringLiteral("aiActivityButton"))) button->click();
        return w->findChild<AiActivityView*>(QStringLiteral("aiActivityView"));
    }
};

QTreeWidgetItem* refusedRow(AiActivityView* view, int index) {
    for (int i = 0; i < view->tree()->topLevelItemCount(); ++i)
        if (auto* s = view->tree()->topLevelItem(i); s->text(0).startsWith(QStringLiteral("Refused AI answers"))) return s->child(index);
    return nullptr;
}

}  // namespace

class TestMg4131TunedAnswers : public QObject {
    Q_OBJECT
private slots:
    void tunedNotesAccepted() {
        Studio s({36, 37, 38, 39});
        s.start();
        bool created = false;
        QString text = s.act(ContextActionKind::Vary, 3, &created);
        QVERIFY2(created, qPrintable(text));
        QVERIFY2(text.contains(QStringLiteral("3 candidate")) && !text.contains(QStringLiteral("efused")), qPrintable(text));
        text = s.act(ContextActionKind::Regenerate, 1, &created);
        QVERIFY2(created, qPrintable(text));
        QCOMPARE(s.waiting(), std::size_t(4));
        QCOMPARE(s.adapter->calls.load(), 4);
        QCOMPARE(refusedAnswers(s.song()->store()).value().answers.size(), std::size_t(0));
    }

    void refusedAnswerKept() {
        Studio s({35, 36, 35});
        s.start();
        bool created = false;
        // One of two is refused: the stored one waits, the other is named with its reason and place.
        QString text = s.act(ContextActionKind::Vary, 2, &created);
        QVERIFY2(created, qPrintable(text));
        QVERIFY2(text.contains(kWhy) && text.contains(kPlace), qPrintable(text));
        QCOMPARE(s.waiting(), std::size_t(1));
        // The only answer is refused.
        text = s.act(ContextActionKind::Regenerate, 1, &created);
        QVERIFY(!created);
        QVERIFY2(text.contains(QStringLiteral("pitch 35 (B1) is outside drop c guitar C2..E6 (36..88)")) && text.contains(kPlace), qPrintable(text));
        QCOMPARE(s.adapter->calls.load(), 3);

        for (int round = 0; round < 2; ++round) {
            AiActivityView* view = s.activity();
            QVERIFY(view);
            QVERIFY(view->refresh());
            QVERIFY2(view->detailText().contains(QStringLiteral("Refused AI answers (2)")) && view->detailText().contains(kWhy), qPrintable(view->detailText()));
            QTreeWidgetItem* newest = refusedRow(view, 0);
            QTreeWidgetItem* older = refusedRow(view, 1);
            QVERIFY(newest && older && newest->childCount() == 1 && older->childCount() == 1);
            QVERIFY2(older->child(0)->text(0).contains(QStringLiteral("B1 (35)")), qPrintable(older->child(0)->text(0)));
            QVERIFY(newest->isExpanded() && !older->isExpanded());
            // What the person opened or closed stays so when the view refreshes itself.
            newest->setExpanded(false);
            older->setExpanded(true);
            QVERIFY(view->refresh());
            QVERIFY(!refusedRow(view, 0)->isExpanded() && refusedRow(view, 1)->isExpanded());
            if (round == 0) s.open();  // a new window on the same folder
            QVERIFY(s.song());
        }
        QTest::qWait(200);
        QCOMPARE(s.adapter->calls.load(), 3);  // nothing was sent again
    }

    // MG-4969: the second of three answers comes from another model than the pinned one. The first stays a candidate, the second is
    // listed as refused with its note and both model names, the third isn't asked for, and nothing is sent afterwards.
    void otherModelKept() {
        Studio s({36, 37, 38});
        s.adapter->otherAt = 1;
        {
            QSettings stored(s.dir.filePath("settings.ini"), QSettings::IniFormat);
            auto p = qt::loadProviderSettings(stored);
            p.claudePinnedModel = "claude-opus-mock-8";
            qt::saveProviderSettings(stored, p);
        }
        s.start();
        bool created = false;
        const QString text = s.act(ContextActionKind::Vary, 3, &created);
        QVERIFY2(created && text.contains(QStringLiteral("claude-other-mock-9")), qPrintable(text));
        QCOMPARE(s.adapter->calls.load(), 2);
        QCOMPARE(s.waiting(), std::size_t(1));
        for (int round = 0; round < 2; ++round) {
            AiActivityView* view = s.activity();
            QVERIFY(view && view->refresh());
            QVERIFY2(view->detailText().contains(QStringLiteral("Refused AI answers (1)")) && view->detailText().contains(QStringLiteral("claude-other-mock-9")) &&
                         view->detailText().contains(QStringLiteral("claude-opus-mock-8")), qPrintable(view->detailText()));
            QTreeWidgetItem* row = refusedRow(view, 0);
            QVERIFY(row && row->childCount() == 1);
            QVERIFY2(row->child(0)->text(0).contains(QStringLiteral("(37)")), qPrintable(row->child(0)->text(0)));
            if (round == 0) {
                (void)s.act(ContextActionKind::Regenerate, 1, &created);
                QVERIFY(!created);
                QCOMPARE(refusedAnswers(s.song()->store()).value().answers.size(), std::size_t(1));  // a request that never left keeps nothing
                s.open();  // a new window on the same folder
            }
        }
        QCOMPARE(s.adapter->calls.load(), 2);
    }

    void refusedRevision() {
        tuned::World world;
        const auto sid = mgtest::createModeSession(*world.sessions, ws::SessionMode::Guided, "main").take();
        auto parent = mgtest::produceCandidate(*world.song, *world.sessions, sid, "bass@s01", "main", 43).take();
        RevisionRequestPanel panel(*world.song);
        panel.show();
        QVERIFY(QTest::qWaitForWindowExposed(&panel));
        QVERIFY(panel.setCandidate(QString::fromStdString(parent.recordHash)));
        panel.setBars(1, 1);
        panel.setTracks({"Guitar"});
        panel.setText("lower");
        panel.setProvider("pp_0011223344556677", "scripted-mock", true);
        panel.setConsentCheck([](const QString&, const QString&) { return true; });
        std::atomic<int> sent{0};
        std::atomic<int> pitch{35};
        panel.setSender([&](const RevisionDispatch&) -> Result<RevisionReply> {
            ++sent;
            return RevisionReply{tuned::answer(tuned::guitarNote(pitch, kModeBar / 2)), 1, std::nullopt, {}};
        });
        QSignalSpy finished(&panel, &RevisionRequestPanel::revisionFinished);
        panel.previewText();  // MG-3945: the line about the other model must be on screen before the send is asked for; the
                              // window does not show it by itself when another candidate or model is chosen, the first send does
        QVERIFY2(panel.submit(), qPrintable(panel.statusText()));
        QVERIFY(finished.wait(10000));
        QVERIFY2(panel.statusText().contains(QStringLiteral("Guitar, bar 1, beat 3: pitch 35 (B1) is outside drop c guitar C2..E6 (36..88)")) &&
                     panel.statusText().contains(kPlace), qPrintable(panel.statusText()));
        QCOMPARE(sent.load(), 1);
        QCOMPARE(refusedAnswers(world.store).value().answers.size(), std::size_t(1));
        pitch = 36;
        QVERIFY2(panel.submit(), qPrintable(panel.statusText()));
        QVERIFY(finished.wait(10000));
        QVERIFY2(!panel.lastChild().isEmpty(), qPrintable(panel.statusText()));
    }
};

MG_QTEST_MAIN(test_mg4131_tuned_answers, TestMg4131TunedAnswers)
#include "test_mg4131_tuned_answers.moc"
