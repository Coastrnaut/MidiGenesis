// MG-4822 (US2): after "too many requests" the studio's next request waits as long as the provider asked. The window's own AI
// connection (StudioAiConnection::songConnection) sends to a stand-in server on this computer; Retry this step is the person's
// press. No real model, no key, no network.
#include "mg_test_main.h"
#include <QCheckBox>
#include <QDockWidget>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QtTest>
#include <memory>

#include "../support/mock_http_server.h"
#include "ai_connection.h"
#include "ai_song_flow.h"
#include "brief_panel.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/json.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/providersettings.h"
#include "provider_studio.h"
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

    explicit Limited(const QByteArray& header, const QString& song = {}) {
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
        o.workspaceDir = song.isEmpty() ? dir.filePath("wait.mgworkspace") : song;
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
    // The plan requests that the song holds.
    int recorded() const {
        orch::SongSessionPlanner planner(*w->document()->workspaceService());
        const auto h = planner.history();
        return h.ok() ? static_cast<int>(h.value().size()) : -1;
    }
};

// The studio's own connection, except that it does not tell of a pause before the request is recorded. So it is when another
// request on the same connection is answered 429 while this one waits for its turn.
class LatePause : public ai::ModelProvider {
public:
    explicit LatePause(std::shared_ptr<ai::ModelProvider> real) : real_(std::move(real)) {}
    std::string name() const override { return real_->name(); }
    bool isMock() const override { return real_->isMock(); }
    ai::ProviderCapabilities capabilities() const override { return real_->capabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override { return real_->send(req); }
    void cancel() override { real_->cancel(); }
    void resetCancel() override { real_->resetCancel(); }
    std::int64_t waitBeforeSendMs() const override { return real_->waitBeforeSendMs(); }

private:
    std::shared_ptr<ai::ModelProvider> real_;
};
void pauseComesLate(Limited& t) {
    auto* conn = findStudioAiConnection(t.w.get());
    QVERIFY(conn);
    t.flow->setProviderSource([conn] {
        auto c = conn->songConnection();
        if (c.provider) c.provider = std::make_shared<LatePause>(c.provider);
        return c;
    });
}
}  // namespace

class TestMg4822RateLimitWait : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() { qputenv("MG_NO_LIVE_CALLS", "1"); }
    void retryWaits();
    void cancelEndsTheWait();
    void longWaitKeepsTheRetry();
    void noNamedWait();
    void programEndsInTheWait();
    void childWaits();
    void pauseAfterTheRecord();
    void otherSongEndsTheWait();
    void lockEndsTheWait();
    void waitsByTheHeaders();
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
    QVERIFY2(first == 0, qPrintable(told.join('\n')));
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
    QCOMPARE(t.recorded(), 1);  // the retry is not in the song before it leaves
    const qint64 before = t.clock.elapsed();
    auto* cancel = t.panel->findChild<QPushButton*>("aiSongCancel");
    QVERIFY(cancel);
    cancel->click();
    QVERIFY(!t.flow->isBusy());
    QVERIFY2(t.said().startsWith("Cancelled while waiting: the plan request to ") && t.said().contains(" was not sent and costs nothing."), qPrintable(t.said()));
    QVERIFY2(t.clock.elapsed() - before < 15000, "the cancelled wait was sat out");
    QCOMPARE(t.server.requests.size(), 1);
    QCOMPARE(t.recorded(), 1);
    QVERIFY(t.flow->fallbackAnnounced());
    QVERIFY(t.panel->retryButton()->isVisible());
    t.panel->retryButton()->click();  // the rest of the wait is still kept
    QVERIFY2(t.said().startsWith("Waiting "), qPrintable(t.said()));
    t.flow->cancel();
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

// MG-1369: the person ticks "Wait as long as the provider asks". The answer names no wait but says that no request is left for two
// seconds; the retry waits them out, although it goes over a new connection. The page tells of the wait, and one request is sent.
void TestMg4822RateLimitWait::waitsByTheHeaders() {
    Limited t("x-ratelimit-remaining-requests: 0\r\nx-ratelimit-reset-requests: 2s\r\n");
    auto* box = t.w->providerStudio()->findChild<QCheckBox*>("studioWaitAsAsked");
    QVERIFY(box && !box->isChecked());
    QCOMPARE(box->text(), QStringLiteral("Wait as long as the provider asks"));
    box->click();
    QVERIFY(QSettings(t.dir.filePath("settings.ini"), QSettings::IniFormat).value("studio/paceFromHeaders").toBool());
    QVERIFY2(t.askedAndLimited(), qPrintable(t.said()));
    // Every text of the page during the retry is kept: the "Waiting " text shows only during the 2 s wait, which a slow
    // machine may pass before a poll of the label looks (windows-ci).
    QStringList told;
    QObject::connect(t.flow, &AiSongFlow::statusChanged, t.flow, [&](const QString& s) { told << s; });
    t.panel->retryButton()->click();
    QVERIFY(t.idle());
    QVERIFY2(!told.filter(QRegularExpression(QStringLiteral("^Waiting "))).isEmpty(), qPrintable(told.join('\n')));
    QCOMPARE(t.server.requests.size(), 2);
    QCOMPARE(t.arrivals.size(), 2);
    QVERIFY2(t.arrivals[1] - t.arrivals[0] >= 2000, qPrintable(QStringLiteral("the retry arrived after %1 ms").arg(t.arrivals[1] - t.arrivals[0])));
    QVERIFY2(t.flow->step() == composer::AiFlowStep::Review, qPrintable(t.said()));
}

// The program is ended by force during the wait. Nothing had left, so the reopened song holds no request with an unknown outcome,
// and Retry this step is still offered.
void TestMg4822RateLimitWait::programEndsInTheWait() {
    QTemporaryDir d;
    const QString song = d.filePath("killed.mgworkspace"), ready = d.filePath("ready");
    QProcess child;
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("MG_4822_SONG"), song);
    env.insert(QStringLiteral("MG_4822_READY"), ready);
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg4822_rate_limit_wait"), QStringLiteral("childWaits")});
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 120000);
    QVERIFY2(QFile::exists(ready), "the child studio ended before it waited");
    child.kill();
    QVERIFY(child.waitForFinished(30000));

    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(song).ok());
    AiSongFlow flow(&doc, nullptr);
    QVERIFY(flow.begin());
    QVERIFY2(flow.statusText().startsWith("The last plan request failed (") && !flow.statusText().contains("unknown"), qPrintable(flow.statusText()));
    QVERIFY(flow.retryAvailable());
    orch::SongSessionPlanner planner(*doc.workspaceService());
    const auto h = planner.history();
    QVERIFY(h.ok());
    QCOMPARE(h.value().size(), std::size_t{1});
}

void TestMg4822RateLimitWait::childWaits() {
    const QString song = qEnvironmentVariable("MG_4822_SONG");
    if (song.isEmpty()) QSKIP("started only by programEndsInTheWait");
    Limited t("retry-after: 50\r\n", song);
    QVERIFY2(t.askedAndLimited(), qPrintable(t.said()));
    t.panel->retryButton()->click();
    QTRY_VERIFY2_WITH_TIMEOUT(t.said().startsWith("Waiting "), qPrintable(t.said()), 10000);
    QFile f(qEnvironmentVariable("MG_4822_READY"));
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.close();
    QTest::qWait(40000);  // ended by force long before
}

// The pause is known only after the retry was recorded: the page shows it all the same, and a cancel in it says that nothing was sent.
void TestMg4822RateLimitWait::pauseAfterTheRecord() {
    Limited t("retry-after: 30\r\n");
    QVERIFY2(t.askedAndLimited(), qPrintable(t.said()));
    pauseComesLate(t);
    t.panel->retryButton()->click();
    QCOMPARE(t.recorded(), 2);
    QTRY_VERIFY2_WITH_TIMEOUT(t.said().startsWith("Waiting "), qPrintable(t.said()), 10000);
    t.flow->cancel();
    QCOMPARE(t.said(), QStringLiteral("Cancelling the wait; the plan request had not been sent when you cancelled."));
    QVERIFY(t.idle());
    QVERIFY2(t.said().startsWith("Cancelled while waiting: the plan request to ") && t.said().contains(" was not sent and costs nothing."), qPrintable(t.said()));
    QCOMPARE(t.server.requests.size(), 1);
}

// Another song is opened during the wait: the question is dropped and never asked.
void TestMg4822RateLimitWait::otherSongEndsTheWait() {
    Limited t("retry-after: 2\r\n");
    QVERIFY2(t.askedAndLimited(), qPrintable(t.said()));
    t.panel->retryButton()->click();
    QVERIFY(t.flow->isBusy());
    // A window keeps its song folder; File > Open and New show another song as a new version in it.
    Composition other;
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") other = *mgl::compile(*mgl::parseText(e.text).document).composition;
    QVERIFY(!other.tracks.empty());
    QVERIFY(t.w->document()->loadSong(other, "another song").ok());
    QVERIFY(!t.flow->isBusy());
    QVERIFY2(t.said().startsWith("Not asked: another song was opened while the plan request waited. Nothing was sent."), qPrintable(t.said()));
    QTest::qWait(2500);  // past the pause
    QCOMPARE(t.server.requests.size(), 1);
    QCOMPARE(t.recorded(), 1);  // the first request only, as before the press
}

// The person locks a track during the wait: the plan could not keep it, so the question is dropped before it is recorded or sent.
void TestMg4822RateLimitWait::lockEndsTheWait() {
    Limited t("retry-after: 2\r\n");
    Composition own;
    for (const auto& e : mgl::modelExamples())
        if (e.id == "minimal_form") own = *mgl::compile(*mgl::parseText(e.text).document).composition;
    QVERIFY(!own.tracks.empty());
    own.tracks[0].name = "SOLO";
    QVERIFY(t.w->document()->loadSong(own, "load").ok());
    QVERIFY2(t.askedAndLimited(), qPrintable(t.said()));
    t.panel->retryButton()->click();
    QVERIFY(t.flow->isBusy());
    QVERIFY(t.w->document()->apply("lock", [](Composition& c) {
        c.tracks[0].locked = true;
        return okStatus();
    }));
    QTRY_VERIFY2_WITH_TIMEOUT(!t.flow->isBusy(), qPrintable(t.said()), 10000);
    QVERIFY2(t.said().startsWith("Not asked: ") && t.said().contains("SOLO") && t.said().contains("Nothing was sent. Unlock it"), qPrintable(t.said()));
    QCOMPARE(t.server.requests.size(), 1);
    QCOMPARE(t.recorded(), 1);
}

MG_QTEST_MAIN(test_mg4822_rate_limit_wait, TestMg4822RateLimitWait)
#include "test_mg4822_rate_limit_wait.moc"
