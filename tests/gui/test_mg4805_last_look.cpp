// MG-4805: one last look directly before a paid AI verb is sent. A Stop while Claude Code is asked about itself, a Cancel just
// before a request to the Claude API, and a song that changed behind a question: nothing is sent, counted or booked, and the
// page says why. The person's way: the AI verbs panel offscreen. The stand-in program and scripted providers only; no key, no
// network, every file in the test's own temporary folder.
#include "mg_test_main.h"
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QTemporaryDir>
#include <QThread>
#include <QtTest>

#include <atomic>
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
const QString kCancelledAfterSend = QStringLiteral("Cancelled. A request had already been sent, so it may still be charged. Nothing was written and nothing will be resent.");
// MG-4865: a connection that knows its call names it; the page then says the charge once, in those words.
const auto cancelledCall = [](const char* note) { return QStringLiteral("Cancelled. %1 Nothing was written and nothing will be resent.").arg(QLatin1String(note)); };
const QString kChanged = QStringLiteral("Nothing was sent: the song changed after this preview");

ai::StructuredResponse answer() {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = kAnswer.toStdString();
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "req-stand-in";
    return r;
}

// The connection's wait for its turn: something happens meanwhile. Like the studio's shared connection (ai_connection.cpp) it
// answers a Cancel itself, with nothing sent, and otherwise asks the request's last look.
class WaitingProvider : public ai::ScriptedModelProvider {
public:
    WaitingProvider() : ScriptedModelProvider("api-stand-in", ai::localCompatibleCapabilities(false), {answer()}) {}
    std::function<void()> meanwhile;
    std::function<void()> underWay;  // MG-4784: when the request has left
    int left = 0;
    void cancel() override { gone_ = true; }
    void resetCancel() override { gone_ = false; }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        if (meanwhile) QMetaObject::invokeMethod(qApp, meanwhile, Qt::BlockingQueuedConnection);
        if (gone_.exchange(false))
            return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "budget.cancelled",
                                                             "cancelled while another AI request was running; nothing was sent"));
        if (auto f = ai::refusedAtLast(r)) return ai::failedResponse(*this, std::move(*f));
        ++left;
        if (underWay) QMetaObject::invokeMethod(qApp, underWay, Qt::BlockingQueuedConnection);
        if (gone_.exchange(false)) return ai::failedResponse(*this, ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled"));
        return ScriptedModelProvider::send(r);
    }

private:
    std::atomic<bool> gone_{false};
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
    QByteArray journal() const {  // the shared cost record and each song's own (MG-4776)
        QByteArray all;
        for (QDirIterator it(tmp.filePath("api"), {QStringLiteral("budget-journal.jsonl")}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();)
            all += readAll(it.next());
        return all;
    }

    // A new song instead of the question: only a request for a change can be refused by a lock or by edits that aren't stored.
    void askForASong() {
        panel->setVerb(v::Verb::Create);
        panel->setSentence(QStringLiteral("an industrial metal song at 140 BPM with a half-time bridge"));
    }
    bool lockSong() {
        auto b = ws::DocumentBridge::attach(*svc);
        if (!b.ok()) return false;
        Composition c = b.value().score();
        for (Track& t : c.tracks) t.locked = true;
        return !c.tracks.empty() && b.value().edit(c, "lock").ok();
    }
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
        QCOMPARE(b.panel->statusText(), cancelledCall("The send was stopped before Claude Code started, so this request was not sent."));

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
        for (const bool write : {false, true}) {
            Bench b;
            QVERIFY(b.open());
            ProofEPanel window(*b.svc);
            b.claudeApi([&] { window.cancelSend(); });
            window.setTransport(b.api);
            window.setSentence(QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break"));
            QVERIFY2(write ? window.localBrief() && window.write() : window.prepareAiBrief(), qPrintable(window.statusText()));
            QVERIFY(!window.confirmSend());
            QCOMPARE(b.provider->left, 0);
            QVERIFY(b.journal().isEmpty());
            QCOMPARE(window.editor()->hasBrief(), write);
            QCOMPARE(window.statusText(), QStringLiteral("Stopped before anything was sent. The song is unchanged."));  // MG-5256
            QCOMPARE(window.run()->code, std::string("ai.verb.stopped"));
            QCOMPARE(window.run()->sends, 0);
            QVERIFY(!window.closeOpenSends());  // no send is left open
        }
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

    // Planted fault: a Cancel is always booked as possibly sent. The worst price then stays reserved for a request that never left.
    void cancelDuringTheWait() {
        Bench b;
        QVERIFY(b.open());
        b.claudeApi({});
        b.provider->meanwhile = [&] { b.panel->cancel(); };
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QCOMPARE(b.provider->left, 0);
        QVERIFY2(b.journal().contains("not_sent") && !b.journal().contains("uncertain"), b.journal().constData());
        QVERIFY(ar::openCalls(b.apiFolder()).empty());
        QCOMPARE(b.panel->outcomes().back().kind, std::string("cancelled"));
        b.provider->meanwhile = nullptr;
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QCOMPARE(b.provider->left, 1);
    }

    // MG-4784: the page names a possible charge only when the request had left. Planted fault: the words of before.
    void cancelNamesTheCharge() {
        for (const bool api : {true, false})
            for (const bool left : {false, true}) {
                Bench b;
                QVERIFY(b.open());
                if (api) b.claudeApi({});
                else b.panel->setTransport(std::make_shared<ModelProviderVerbTransport>(b.provider, QStringLiteral("a stand-in"), 1024));
                (left ? b.provider->underWay : b.provider->meanwhile) = [&] { b.panel->cancel(); };
                QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
                QCOMPARE(b.provider->left, left ? 1 : 0);
                QCOMPARE(b.panel->outcomes().back().kind, std::string("cancelled"));
                QCOMPARE(b.panel->statusText(), !left ? kCancelled
                                                : api ? cancelledCall("The request had been sent to the Claude API (api-call-1) and may be charged.")
                                                      : kCancelledAfterSend);
                if (api) QCOMPARE(b.journal().contains("not_sent"), !left);  // the words and the booking agree
            }
        // Claude Code: the preview is closed, or the program that was started is stopped.
        for (const bool left : {false, true}) {
            Bench b;
            QVERIFY(b.open());
            QVERIFY(b.claudeCode([&](CliSendPreviewDialog&) -> std::optional<CliSendOutcome> {
                if (!left) return std::nullopt;
                CliSendOutcome o;
                o.started = true;
                o.callNumber = 1;
                o.response.failure = ai::makeFailure(ai::FailureKind::Cancelled, "cli.cancelled", "the CLI run was cancelled");
                return o;
            }));
            QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
            QCOMPARE(b.panel->statusText(), cancelledCall(left ? "Call 1 was started with Claude Code and counts as a call."
                                                               : "The window was closed before Send, so this request was not sent."));
        }
    }

    // The lock is set while the question about the Claude API is open.
    void lockSetBehindConsent() {
        Bench b;
        QVERIFY(b.open());
        b.askForASong();
        bool locked = false;
        b.claudeApi([&] { locked = b.lockSong(); });
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QVERIFY(locked);
        QCOMPARE(b.provider->left, 0);
        QVERIFY(b.journal().isEmpty());
        QCOMPARE(b.panel->outcomes().back().code, std::string("ai.verb.locked"));
        QVERIFY2(b.panel->statusText().startsWith("Nothing was sent (ai.verb.locked): "), qPrintable(b.panel->statusText()));
    }

    // The newest edits can no longer be stored when the question has been answered.
    void editsNotStored() {
        Bench b;
        QVERIFY(b.open());
        b.askForASong();
        QString why;
        b.panel->setBeforeWrite([&] { return why; });
        b.claudeApi([&] { why = QStringLiteral("The newest edits are not saved."); });
        QVERIFY2(b.send(), qPrintable(b.panel->statusText()));
        QCOMPARE(b.provider->left, 0);
        QVERIFY(b.journal().isEmpty());
        QCOMPARE(b.panel->outcomes().back().code, std::string("ai.verb.not_stored"));
        QVERIFY2(b.panel->statusText().contains(why), qPrintable(b.panel->statusText()));
    }

    // The window goes while the request waits; its last look then has no window to ask.
    void windowClosedDuringLook() {
        Bench b;
        QVERIFY(b.open());
        b.claudeApi({});
        b.provider->meanwhile = [&] { QMetaObject::invokeMethod(qApp, [&] { b.panel.reset(); }, Qt::QueuedConnection); };
        QVERIFY(b.panel->prepare() && b.panel->confirmSend());
        QElapsedTimer took;
        took.start();
        QVERIFY(QTest::qWaitFor([&] { return !b.panel; }, 30000));
        QVERIFY2(took.elapsed() < 5000, qPrintable(QString::number(took.elapsed())));
        QCOMPARE(b.provider->left, 0);
        QVERIFY2(b.journal().contains("not_sent"), b.journal().constData());
        QVERIFY(ar::openCalls(b.apiFolder()).empty());
    }

    // Stop inside the last look, directly before Claude Code starts. Planted fault: no Stop check after the look.
    void stopAtTheLastLook() {
        Bench b;
        QVERIFY(b.open());
        QVERIFY(b.claudeCode([](CliSendPreviewDialog&) -> std::optional<CliSendOutcome> { return std::nullopt; }));
        auto p = b.route->prepare(b.svc->info().id.str(), b.tmp.filePath("project"), "ask", "", "what is the tempo of this song", ai::SongContent::noSong());
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
        int looks = 0;
        p.value().lastCheck = [&] {
            ++looks;
            b.route->cancel();
            return okStatus();
        };
        const auto counted = b.route->state().personalCallsStarted;
        const CliSendOutcome out = b.route->send(p.value(), ai::UsageReading{10, 10, b.route->clockNow(), "entered"});
        QCOMPARE(looks, 1);
        QVERIFY(!out.started);
        QCOMPARE(QString::fromStdString(out.decision.code), QStringLiteral("cli.stopped"));
        QCOMPARE(b.route->programStarts(), 0);
        QCOMPARE(b.route->state().personalCallsStarted, counted);
        QVERIFY(!QFile::exists(b.record()));
    }

    // The person changes a Claude Code setting, withdraws the consent or chooses Offline while the last look waits. Planted fault: the
    // look comes after the settings were read. Claude Code is then started, and the older settings are written over the change.
    void settingsChangedDuringLook_data() {
        QTest::addColumn<QString>("change");
        QTest::newRow("another model") << "model";
        QTest::newRow("consent withdrawn") << "consent";
        QTest::newRow("Offline") << "offline";
    }
    void settingsChangedDuringLook() {
        QFETCH(QString, change);
        Bench b;
        QVERIFY(b.open());
        QVERIFY(b.claudeCode([](CliSendPreviewDialog&) -> std::optional<CliSendOutcome> { return std::nullopt; }));
        std::atomic<bool> offline{false};
        b.route->setOfflineCheck([&offline] { return NetworkHold(offline.load()); });
        const std::string song = b.svc->info().id.str();
        auto p = b.route->prepare(song, b.tmp.filePath("project"), "ask", "", "what is the tempo of this song", ai::SongContent::noSong());
        QVERIFY2(p.ok(), p.ok() ? "" : p.error().message.c_str());
        int looks = 0;
        bool changed = false;
        p.value().lastCheck = [&] {
            ++looks;
            if (change == "model") {
                auto s = b.route->state().settings;
                s.model = "claude-another-model";
                changed = b.route->setSettings(s).ok();
            } else if (change == "consent") {
                changed = b.route->withdrawAllConsent().ok();
            } else {
                changed = offline = true;
            }
            return okStatus();
        };
        const auto counted = b.route->state().personalCallsStarted;
        const CliSendOutcome out = b.route->send(p.value(), ai::UsageReading{10, 10, b.route->clockNow(), "entered"});
        QCOMPARE(looks, 1);
        QVERIFY(changed);
        QVERIFY2(!out.started && !out.decision.code.empty(), out.decision.code.c_str());
        QCOMPARE(b.route->programStarts(), 0);
        QVERIFY(!QFile::exists(b.record()));
        CliStudioRoute stored(b.tmp.filePath("cli-route.json"), b.tmp.filePath("data"));  // as the next start of the studio reads it
        QVERIFY(stored.load().ok());
        QCOMPARE(stored.state().personalCallsStarted, counted);
        QCOMPARE(QString::fromStdString(stored.state().settings.model), QString::fromStdString(change == "model" ? "claude-another-model" : kModel));
        const auto consent = stored.state().consents.find(song);
        QVERIFY(consent != stored.state().consents.end());
        QCOMPARE(consent->second.withdrawn, change == "consent");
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
