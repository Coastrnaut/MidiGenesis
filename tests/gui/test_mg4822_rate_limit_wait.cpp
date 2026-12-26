// MG-4822 (US2): after "too many requests" the studio's next request waits as long as the provider asked. The window's own AI
// connection (StudioAiConnection::songConnection) sends to a stand-in server on this computer; Retry this step is the person's
// press. No real model, no key, no network.
#include "mg_test_main.h"
#include <QDockWidget>
#include <QElapsedTimer>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "../support/mock_http_server.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/providersettings.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using mgtest::MockHttpServer;

namespace {
MockHttpServer::Reply tooMany(const QByteArray& header) {
    return {429, "Too Many Requests", R"({"error":{"message":"slow down","type":"rate_limit_error"}})", header};
}
// The answer of an OpenAI-compatible server with a whole plan.
QByteArray planReply() {
    std::string mglText;
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") mglText = e.text;
    Json message = Json::object();
    message["role"] = "assistant";
    message["content"] = mglText;
    Json choice = Json::object();
    choice["index"] = Json(std::int64_t{0});
    choice["message"] = message;
    choice["finish_reason"] = "stop";
    Json choices = Json::array();
    choices.push(choice);
    Json reply = Json::object();
    reply["id"] = "c1";
    reply["model"] = "test/mock-local";
    reply["choices"] = choices;
    return QByteArray::fromStdString(reply.dump());
}

// A studio window whose settings name the stand-in server as the model on this computer; the first plan request was answered 429.
struct Limited {
    QTemporaryDir dir;
    MockHttpServer server;
    QElapsedTimer clock;
    QList<qint64> arrivals;  // when each connection arrived
    std::unique_ptr<MainWindow> w;
    AiSongFlow* flow = nullptr;
    AiSongFlowPanel* panel = nullptr;

    explicit Limited(const QByteArray& header) {
        clock.start();
        QObject::connect(&server.server, &QTcpServer::newConnection, &server, [this] { arrivals << clock.elapsed(); });
        server.script = {tooMany(header)};
        server.body = planReply();
        const QString file = dir.filePath("settings.ini");
        {
            QSettings s(file, QSettings::IniFormat);
            qt::ProviderSettings ps;
            ps.provider = qt::ProviderChoice::LocalCompatible;
            ps.localEndpoint = QStringLiteral("http://127.0.0.1:%1/v1").arg(server.port());
            ps.localModel = QStringLiteral("test/mock-local");
            qt::saveProviderSettings(s, ps);
            qt::NetworkSettings n;
            n.mode = qt::NetworkMode::LocalOnly;
            qt::saveNetworkSettings(s, n);
        }
        MainWindow::Options o;
        o.settingsFile = file;
        o.journalPath = dir.filePath("recovery.mgj");
        o.libraryPath = dir.filePath("library.sqlite");
        o.extensionDir = dir.filePath("extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.workspaceDir = dir.filePath("wait.mgworkspace");
        w = std::make_unique<MainWindow>(o);
        w->show();
        if (!QTest::qWaitForWindowExposed(w.get())) qFatal("the window did not open");
        flow = w->studioShell()->aiSongFlow();
        w->composeWithAi();
        QCoreApplication::processEvents();
        auto* tabs = w->findChild<QDockWidget*>("dockComposer")->findChild<QTabWidget*>("composerTabs");
        for (int i = 0; i < tabs->count(); ++i) {
            const QString id = tabs->widget(i)->property("mgTab").toString();
            if (id == "ai_song") panel = qobject_cast<AiSongFlowPanel*>(tabs->widget(i));
            if (id == "brief") {
                composer::SongBrief b;
                b.prompt = "A warm evening song.";
                qobject_cast<BriefPanel*>(tabs->widget(i))->setBrief(b);
            }
        }
    }
    bool idle() {  // the server answers on this thread, so the wait keeps the events going
        const bool done = QTest::qWaitFor([this] { return !flow->isBusy(); }, 60000);
        QCoreApplication::processEvents();
        return done;
    }
    bool askedAndLimited() { return panel && flow->askForPlan() && idle() && server.requests.size() == 1 && flow->retryAvailable(); }
    QString said() const { return panel->statusLabel()->text(); }
};
}  // namespace

class TestMg4822RateLimitWait : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { qputenv("MG_NO_LIVE_CALLS", "1"); }
    void retryWaits();
    void cancelEndsTheWait();
    void longWaitKeepsTheRetry();
    void noNamedWait();
};

// The person retries at once; exactly one more request arrives, not before the two seconds the provider named. Until it leaves, the
// page says for how long it waits and that nothing has been sent; then it says that it asks.
void TestMg4822RateLimitWait::retryWaits() {
    Limited t("retry-after: 2\r\n");
    QVERIFY2(t.askedAndLimited(), qPrintable(t.said()));
    QTest::qWait(200);
    QCOMPARE(t.server.requests.size(), 1);  // nothing is sent by itself
    QStringList told;  // each text of the page, with the requests the server had by then
    QObject::connect(t.flow, &AiSongFlow::statusChanged, t.flow, [&](const QString& s) { told << QStringLiteral("%1|%2").arg(t.arrivals.size()).arg(s); });
    t.panel->retryButton()->click();
    QVERIFY(t.idle());
    QCOMPARE(t.server.requests.size(), 2);
    QCOMPARE(t.arrivals.size(), 2);
    static const QRegularExpression waits("^1\\|Waiting [12] s before asking .+ after too many requests\\. Nothing has been sent yet; Cancel step now costs nothing\\.$");
    const qsizetype first = told.indexOf(waits);
    QVERIFY2(first > 0, qPrintable(told.join('\n')));
    QVERIFY2(told.filter(QStringLiteral("Waiting ")).size() == told.filter(waits).size(), qPrintable(told.join('\n')));
    const qsizetype last = told.lastIndexOf(waits);
    QVERIFY2(last + 1 < told.size() && told[last + 1].contains("|Step 2 of 5: asking "), qPrintable(told.join('\n')));
    QVERIFY2(t.arrivals[1] - t.arrivals[0] >= 2000, qPrintable(QStringLiteral("the retry arrived after %1 ms").arg(t.arrivals[1] - t.arrivals[0])));
    QVERIFY2(t.flow->step() == composer::AiFlowStep::Review, qPrintable(t.said()));
}

// The person cancels the wait: it ends well before its time, nothing is sent, and the page says so.
void TestMg4822RateLimitWait::cancelEndsTheWait() {
    Limited t("retry-after: 30\r\n");
    QVERIFY2(t.askedAndLimited(), qPrintable(t.said()));
    t.panel->retryButton()->click();
    QVERIFY(t.flow->isBusy());
    QTRY_VERIFY2_WITH_TIMEOUT(t.said().startsWith("Waiting "), qPrintable(t.said()), 10000);  // the wait has begun
    QVERIFY(t.flow->isBusy());
    const qint64 before = t.clock.elapsed();
    auto* cancel = t.panel->findChild<QPushButton*>("aiSongCancel");
    QVERIFY(cancel);
    cancel->click();
    QCOMPARE(t.said(), QStringLiteral("Cancelling the wait; the plan request had not been sent when you cancelled."));
    QVERIFY(t.idle());
    QVERIFY2(t.said().startsWith("Cancelled while waiting: the plan request to ") && t.said().contains(" was not sent and costs nothing."), qPrintable(t.said()));
    QVERIFY2(t.clock.elapsed() - before < 15000, "the cancelled wait was sat out");
    QCOMPARE(t.server.requests.size(), 1);
}

// Ten minutes are not sat out: refused at once with the time left, nothing sent, and Retry this step stays.
void TestMg4822RateLimitWait::longWaitKeepsTheRetry() {
    Limited t("retry-after: 600\r\n");
    QVERIFY2(t.askedAndLimited(), qPrintable(t.said()));
    for (int press = 0; press < 2; ++press) {
        t.panel->retryButton()->click();
        QVERIFY(t.idle());
        QCOMPARE(t.server.requests.size(), 1);
        const QString said = t.said();
        QVERIFY2(said.contains("was held back") && said.contains("the provider asked to wait after too many requests") && said.contains("nothing was sent"),
                 qPrintable(said));
        QVERIFY2(QRegularExpression("; (5\\d\\d|600) s are left").match(said).hasMatch(), qPrintable(said));
        QVERIFY(t.flow->retryAvailable());
        QVERIFY(t.panel->retryButton()->isVisible());
    }
}

// No wait was named: the retry leaves without one, as before.
void TestMg4822RateLimitWait::noNamedWait() {
    Limited t("");
    QVERIFY2(t.askedAndLimited(), qPrintable(t.said()));
    t.panel->retryButton()->click();
    QVERIFY(t.idle());
    QCOMPARE(t.server.requests.size(), 2);
    QVERIFY2(t.flow->step() == composer::AiFlowStep::Review, qPrintable(t.said()));
}

MG_QTEST_MAIN(test_mg4822_rate_limit_wait, TestMg4822RateLimitWait)
#include "test_mg4822_rate_limit_wait.moc"
