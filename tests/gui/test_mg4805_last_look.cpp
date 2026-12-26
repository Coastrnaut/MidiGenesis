// MG-4805: one last look directly before a paid AI verb is sent. A Stop while Claude Code is asked about itself, a Cancel just
// before a request to the Claude API, and a song that changed behind a question: nothing is sent, counted or booked, and the
// page says why. The person's way: the AI verbs panel offscreen. The stand-in program and scripted providers only; no key, no
// network, every file in the test's own temporary folder.
#include "mg_test_main.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <filesystem>
#include <memory>
#include <optional>
#include <string>

#include "ai_verb_panel.h"
#include "api_verb_transport.h"
#include "brief_editor.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
#include "cli_verb_transport.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/store.h"
#include "../core_standalone/proof_d_case.h"

using namespace mg;
using namespace mg::qt;
using namespace mg::gui;
using namespace mg::test::cli;
namespace v = mg::ai::verbs;
namespace pd = mg::test::proofd;
namespace ar = mg::ai::apiroute;
namespace fs = std::filesystem;

namespace {
const fs::path kProofD = fs::path(MG_PROOF_D_FIXTURES);
const std::string kModel = "claude-opus-5-5";
const QString kAnswer = QStringLiteral("The tempo is steady.");
const QString kCancelled = QStringLiteral("Cancelled. Nothing was written and nothing will be resent.");
const QString kChanged = QStringLiteral("Nothing was sent: the song changed after this preview");

ai::StructuredResponse answer() {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = kAnswer.toStdString();
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "req-stand-in";
    return r;
}

// The connection's wait for its turn: something happens meanwhile, then it asks the request's last look, as the studio's shared
// connection does (ai_connection.cpp).
class WaitingProvider : public ai::ScriptedModelProvider {
public:
    WaitingProvider() : ScriptedModelProvider("api-stand-in", ai::localCompatibleCapabilities(false), {answer()}) {}
    std::function<void()> meanwhile;
    int left = 0;
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        if (meanwhile) QMetaObject::invokeMethod(qApp, meanwhile, Qt::BlockingQueuedConnection);
        if (auto f = ai::refusedAtLast(r)) return ai::failedResponse(*this, std::move(*f));
        ++left;
        return ScriptedModelProvider::send(r);
    }
};

struct Bench {
    QTemporaryDir tmp;
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::optional<pd::CapturedCase> song;
    std::shared_ptr<CliStudioRoute> route;
    std::shared_ptr<WaitingProvider> provider = std::make_shared<WaitingProvider>();
    std::shared_ptr<ApiRouteVerbTransport> api;
    std::unique_ptr<AiVerbPanel> panel;  // last: it goes first and waits for a running send

    bool open() {
        svc.emplace(ws::WorkspaceService::create(store, "last-look").take());
        std::string error;
        song = pd::loadCase(kProofD / "cases" / "a-01", error);
        if (!song || !pd::setupSong(*svc, *song, kProofD / ".." / ".." / "..").empty()) return false;
        panel = std::make_unique<AiVerbPanel>(*svc, "main");
        panel->setVerb(v::Verb::Ask);
        panel->setSentence(QStringLiteral("what is the tempo of this song"));
        return true;
    }
    CliProgram program() {
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", record().toStdString()}, {"FAKE_CLAUDE_FIXTURE", tmp.filePath("stream.jsonl").toStdString()}};
        p.timeoutMs = 20000;
        p.idleTimeoutMs = 10000;
        return p;
    }
    QString record() const { return tmp.filePath("rec.json"); }  // written by the stand-in when it is started for a song

    bool claudeCode(CliRouteVerbTransport::PreviewRunner person) {
        const std::string text = "{\"type\":\"system\",\"subtype\":\"init\",\"session_id\":\"fake-s\",\"model\":\"" + kModel +
                                 "\",\"tools\":[],\"mcp_servers\":[],\"plugins\":[],\"apiKeySource\":\"none\",\"claude_code_version\":\"0.0.0-fake\"}\n"
                                 "{\"type\":\"assistant\",\"message\":{\"id\":\"m\",\"model\":\"" + kModel + "\",\"content\":[{\"type\":\"text\",\"text\":\"" +
                                 kAnswer.toStdString() +
                                 "\"}],\"stop_reason\":\"end_turn\",\"usage\":{\"input_tokens\":50,\"output_tokens\":5}}}\n"
                                 "{\"type\":\"result\",\"subtype\":\"success\",\"is_error\":false,\"result\":\"" + kAnswer.toStdString() +
                                 "\",\"stop_reason\":\"end_turn\",\"usage\":{\"input_tokens\":50,\"output_tokens\":5}}\n";
        QFile f(tmp.filePath("stream.jsonl"));
        if (!f.open(QIODevice::WriteOnly) || f.write(QByteArray::fromStdString(text)) != static_cast<qint64>(text.size())) return false;
        f.close();
        route = std::make_shared<CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        if (!route->choose(true).ok()) return false;
        auto s = route->state().settings;
        s.model = kModel;
        if (!route->setSettings(s).ok()) return false;
        route->setProgram(program());
        route->setClock([t = QDateTime::currentSecsSinceEpoch() - 300]() mutable { return ++t; });  // a reading entered later is newer
        if (!route->recordConsent(svc->info().id.str()).ok()) return false;
        panel->setTransport(std::make_shared<CliRouteVerbTransport>(route, tmp.filePath("data"), std::move(person)));
        return true;
    }
    void claudeApi(std::function<void()> whileAsked) {
        ar::Options o;
        o.model = "claude-test-model";
        o.keyLabel = "studio";
        o.capMicros = 5'000'000;
        o.maxOutputTokens = 2000;
        o.folder = apiFolder();
        ai::ModelPrice price;
        price.model = o.model;
        price.inputPerMTok = 1.0;
        price.outputPerMTok = 5.0;
        (void)o.prices.set(price);
        auto r = ar::ApiVerbRoute::create(provider, std::move(o)).value();
        api = std::make_shared<ApiRouteVerbTransport>(r, [whileAsked = std::move(whileAsked)](const ar::Preview&, const QString&) {
            if (whileAsked) whileAsked();
            return true;
        });
        panel->setTransport(api);
    }
    fs::path apiFolder() const { return fs::path(tmp.filePath("api").toStdWString()); }
    QByteArray journal() const { return readAll(tmp.filePath("api/budget-journal.jsonl")); }

    // Another program writes to the same song.
    bool changeSong() {
        auto b = ws::DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        Composition c = b.value().score();
        c.metadata["mg4805"] = "changed elsewhere";
        return b.value().edit(c, "a change from elsewhere").ok();
    }
    bool send() {
        const std::size_t before = panel->outcomes().size();
        return panel->prepare() && panel->confirmSend() &&
               QTest::qWaitFor([&] { return !panel->busy() && panel->outcomes().size() > before; }, 30000);
    }
};
}  // namespace

class TestMg4805LastLook : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        qputenv("PATH", QByteArray::fromStdString(pd::pathWithoutClaude(qEnvironmentVariable("PATH").toStdString())));
    }

    // Planted fault: cancel() leaves no mark. Claude Code is then started and counted.
    void stopDuringProgramCheck() {
        Bench b;
        QVERIFY(b.open());
        bool stopNow = true;
        QString said;
        QVERIFY(b.claudeCode([&](CliSendPreviewDialog& dlg) -> std::optional<CliSendOutcome> {
            CliProgram asked = b.program();  // not asked about itself yet, so Send asks it
            if (stopNow)
                asked.environmentSource = [route = b.route.get()] {
                    if (QThread::currentThread() != qApp->thread()) route->cancel();  // the send's thread: the person presses Stop now
                    return cleanEnvironment();
                };
            b.route->setProgram(asked);
            dlg.enterReading(10, 10);
            (void)dlg.pressSend();
            if (!QTest::qWaitFor([&] { return dlg.outcome().has_value(); }, 30000)) return std::nullopt;
            said = dlg.statusText();
            return dlg.outcome();
        }));
        const auto counted = b.route->state().personalCallsStarted;
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QCOMPARE(b.route->programStarts(), 0);
        QCOMPARE(b.route->state().personalCallsStarted, counted);
        QVERIFY(!QFile::exists(b.record()));
        QVERIFY2(said.startsWith("cli.stopped: ") && said.contains("nothing was sent"), qPrintable(said));
        QCOMPARE(b.panel->outcomes().back().kind, std::string("cancelled"));
        QVERIFY2(b.panel->statusText().startsWith(kCancelled), qPrintable(b.panel->statusText()));

        stopNow = false;  // the Stop belonged to that send only
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QCOMPARE(b.route->programStarts(), 1);
        QVERIFY(b.panel->answerText().contains(kAnswer));
    }

    // Planted fault: the request carries no last look. The route's reset wipes the Cancel and the request leaves.
    void cancelBeforeApiSend() {
        Bench b;
        QVERIFY(b.open());
        bool press = true;
        b.claudeApi([&] {
            if (press) b.panel->cancel();
        });
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QCOMPARE(b.provider->left, 0);
        QVERIFY(b.journal().isEmpty());
        QVERIFY(ar::openCalls(b.apiFolder()).empty());
        QCOMPARE(b.panel->outcomes().back().kind, std::string("cancelled"));
        QVERIFY2(b.panel->statusText().startsWith(kCancelled), qPrintable(b.panel->statusText()));

        press = false;
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QCOMPARE(b.provider->left, 1);
        QVERIFY(b.panel->answerText().contains(kAnswer));
    }

    // "Write the song from a sentence". Planted fault: its request carries no last look.
    void cancelInTheSentenceWindow() {
        Bench b;
        QVERIFY(b.open());
        ProofEPanel window(*b.svc);
        b.claudeApi([&] { window.cancelSend(); });
        window.setTransport(b.api);
        window.setSentence(QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break"));
        QVERIFY2(window.prepareAiBrief(), qPrintable(window.statusText()));
        QVERIFY(!window.confirmSend());
        QCOMPARE(b.provider->left, 0);
        QVERIFY(b.journal().isEmpty());
        QVERIFY(!window.editor()->hasBrief());
    }

    // Planted fault: the last look asks only for the Cancel. The answer is paid for and cannot be applied.
    void songChangedBehindConsent() {
        Bench b;
        QVERIFY(b.open());
        bool changed = false;
        b.claudeApi([&] { changed = b.changeSong(); });
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QVERIFY(changed);
        QCOMPARE(b.provider->left, 0);
        QVERIFY(b.journal().isEmpty());
        QCOMPARE(b.panel->outcomes().back().kind, std::string("refused"));
        QCOMPARE(b.panel->outcomes().back().code, std::string("ai.verb.song_changed"));
        QVERIFY2(b.panel->statusText().startsWith(kChanged), qPrintable(b.panel->statusText()));
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));  // a new preview of the song as it is now
        QCOMPARE(b.provider->left, 1);
    }

    void songChangedBehindPreview() {
        Bench b;
        QVERIFY(b.open());
        bool changed = false;
        QVERIFY(b.claudeCode([&](CliSendPreviewDialog& dlg) -> std::optional<CliSendOutcome> {
            changed = b.changeSong();
            dlg.setSynchronous(true);
            dlg.enterReading(10, 10);
            (void)dlg.pressSend();
            return dlg.outcome();
        }));
        const auto counted = b.route->state().personalCallsStarted;
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QVERIFY(changed);
        QCOMPARE(b.route->programStarts(), 0);
        QCOMPARE(b.route->state().personalCallsStarted, counted);
        QVERIFY(!QFile::exists(b.record()));
        QCOMPARE(b.panel->outcomes().back().code, std::string("ai.verb.song_changed"));
        QVERIFY2(b.panel->statusText().startsWith(kChanged), qPrintable(b.panel->statusText()));
    }

    // The song changes while the request waits for its turn: the reservation is given back.
    void lookAfterTheWait() {
        Bench b;
        QVERIFY(b.open());
        b.claudeApi({});
        b.provider->meanwhile = [&] { QVERIFY(b.changeSong()); };
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QCOMPARE(b.provider->left, 0);
        QVERIFY2(b.journal().contains("not_sent"), b.journal().constData());
        QVERIFY(ar::openCalls(b.apiFolder()).empty());
        QVERIFY2(b.panel->statusText().startsWith(kChanged), qPrintable(b.panel->statusText()));
    }
};

MG_QTEST_MAIN(test_mg4805_last_look, TestMg4805LastLook)
#include "test_mg4805_last_look.moc"
