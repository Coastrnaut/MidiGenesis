// MG-5354 (offscreen): what the AI panel and the New song window sent stands in the notice before a part is made private. The Claude
// API is a scripted stand-in that is recorded as a real one; Claude Code is the fake program, and its record is marked as real
// afterwards, because stand-ins are never listed. No real model, no key, no network.
#include "mg_test_main.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "ai_answer_box.h"
#include "ai_connection.h"
#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "api_verb_transport.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
#include "cli_verb_transport.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/core/json.h"
#include "midigenesis/qt/cli_studio_route.h"
#include "midigenesis/workspace/service.h"
#include "private_marks_panel.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::qt;
using namespace mg::test::cli;
namespace v = mg::ai::verbs;
namespace ar = mg::ai::apiroute;

namespace {

const char* const kCliModel = "claude-opus-5-5";
const char* const kApiModel = "claude-test-model";
const QString kNone = QStringLiteral("No earlier send of this song is recorded.");

std::filesystem::path pathOf(const QString& p) { return std::filesystem::path(p.toStdWString()); }
std::string bytesOf(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}
std::string reply() { return bytesOf(std::filesystem::path(MG_FIXTURE_DIR) / "ai_verbs/replies/create_valid.txt"); }

MainWindow::Options windowOptions(const QTemporaryDir& d) {
    MainWindow::Options o;
    o.settingsFile = d.filePath("settings.ini");
    o.journalPath = d.filePath("recovery.mgj");
    o.libraryPath = d.filePath("library.sqlite");
    o.autosaveMs = 0;
    o.audioDevice = false;
    return o;
}

class Paid : public ai::ScriptedModelProvider {
public:
    using ai::ScriptedModelProvider::ScriptedModelProvider;
    bool isMock() const override { return false; }
};
std::shared_ptr<VerbTransport> apiTransport(const QTemporaryDir& d) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = reply();
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "req-stand-in";
    r.usage.reported = true;
    r.usage.inputTokens = 10;
    r.usage.outputTokens = 20;
    ar::Options o;
    o.model = kApiModel;
    o.keyLabel = "studio";
    o.capMicros = 5'000'000;
    o.maxOutputTokens = 2000;
    o.folder = verbApiFolder(d.filePath("settings.ini"));
    ai::ModelPrice price;
    price.model = o.model;
    price.inputPerMTok = 1.0;
    price.outputPerMTok = 5.0;
    (void)o.prices.set(price);
    auto provider = std::make_shared<Paid>("api-stand-in", ai::localCompatibleCapabilities(false), std::vector<ai::StructuredResponse>{r});
    return std::make_shared<ApiRouteVerbTransport>(ar::ApiVerbRoute::create(std::move(provider), std::move(o)).value(),
                                                   [](const ar::Preview&, const QString&) { return true; });
}

// Claude Code through the studio's own route and preview, in the folder that the window with these settings uses.
struct Cli {
    std::shared_ptr<CliStudioRoute> route;
    std::shared_ptr<CliRouteVerbTransport> transport;
    bool open(const QTemporaryDir& d) {
        const QString data = verbCliFolder(d.filePath("settings.ini"));
        route = std::make_shared<CliStudioRoute>(d.filePath("cli-settings/cli-route.json"), data);
        if (!route->load().ok() || !route->choose(true).ok()) return false;
        auto s = route->state().settings;
        s.model = kCliModel;
        if (!route->setSettings(s).ok()) return false;
        const std::string quoted = Json(reply()).dump(), model = std::string("\"model\":\"") + kCliModel + "\",";
        std::ofstream(pathOf(d.filePath("stream.jsonl")), std::ios::binary)
            << "{\"type\":\"system\",\"subtype\":\"init\",\"session_id\":\"fake-s\"," << model
            << "\"tools\":[],\"mcp_servers\":[],\"plugins\":[],\"apiKeySource\":\"none\",\"claude_code_version\":\"0.0.0-fake\"}\n"
            << "{\"type\":\"assistant\",\"message\":{\"id\":\"m\"," << model << "\"content\":[{\"type\":\"text\",\"text\":" << quoted
            << "}],\"stop_reason\":\"end_turn\",\"usage\":{\"input_tokens\":50,\"output_tokens\":5}}}\n"
            << "{\"type\":\"result\",\"subtype\":\"success\",\"is_error\":false,\"num_turns\":1,\"result\":" << quoted << ",\"session_id\":\"fake-s\"}\n";
        CliProgram p;
        p.program = fakeProgram();
        p.prefixArgs = {fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_RECORD", d.filePath("fake-record.json").toStdString()}, {"FAKE_CLAUDE_FIXTURE", d.filePath("stream.jsonl").toStdString()}};
        p.timeoutMs = 60000;
        p.idleTimeoutMs = 30000;
        route->setProgram(p);
        route->setClock([t = QDateTime::currentSecsSinceEpoch() - 300]() mutable { return ++t; });  // a reading is always newer than the last start
        transport = std::make_shared<CliRouteVerbTransport>(route, data, [this](CliSendPreviewDialog& dlg) -> std::optional<CliSendOutcome> {
            dlg.setSynchronous(true);
            dlg.enterReading(10, 10);
            const QString shown = dlg.pressSend();
            if (!dlg.outcome()) qWarning("nothing sent; Send gave %s: %s", qPrintable(shown), qPrintable(dlg.statusText()));
            return dlg.outcome();
        });
        return true;
    }
};
// The fake program's records of every song, as those of the real one would read. Returns how many files changed.
int asReal(const QTemporaryDir& d) {
    int changed = 0;
    const auto projects = pathOf(verbCliFolder(d.filePath("settings.ini"))) / "projects";
    std::error_code ec;
    for (std::filesystem::directory_iterator it(projects, ec), end; !ec && it != end; it.increment(ec))
        for (const char* name : {"calls.jsonl", "started.jsonl"}) {
            const auto file = it->path() / "provider" / "claude-cli" / name;
            std::string text = bytesOf(file);
            const std::string from = "\"mock\":true", to = "\"mock\":false";
            bool any = false;
            for (std::size_t i = 0; (i = text.find(from, i)) != std::string::npos; i += to.size()) text.replace(i, from.size(), to), any = true;
            if (any) std::ofstream(file, std::ios::binary | std::ios::trunc) << text, ++changed;
        }
    return changed;
}

// The sentence is given, the request is sent and its answer is there.
bool ask(AiVerbPanel& panel, const std::shared_ptr<VerbTransport>& through) {
    panel.answerBox()->setDropRunner([] { return AiAnswerBox::Choice::Discard; });  // the person lets an earlier answer go
    panel.setTransport(through);
    panel.setVerb(v::Verb::Create);
    panel.setSentence(QStringLiteral("an industrial metal song at 140 BPM with a half-time bridge"));
    if (panel.prepare() && panel.confirmSend() && QTest::qWaitFor([&] { return !panel.busy(); }, 30000)) return true;
    qWarning("not asked: %s", qPrintable(panel.statusText()));
    return false;
}
QString noticeOf(MainWindow& w) {
    PrivateMarksDialog dlg(w.document(), 0, 0, 0);
    return dlg.noticeLabel()->text();
}
bool openSong(MainWindow& w, const QString& folder) {
    w.document()->setRecoveryDecider([](const ws::RecoveryScan&) { return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}}; });
    return w.openSongWorkspace(folder, QStringLiteral("Earlier sends")).ok();
}

}  // namespace

class TestMg5354EarlierSends : public QObject {
    Q_OBJECT
private slots:
    // US1: a request of the AI panel through each of the two AIs is in the notice of this song, and in no other song's.
    void panelSendsAreListed() {
        QTemporaryDir d;
        {
            MainWindow w(windowOptions(d));
            QVERIFY(openSong(w, d.filePath("one.mgworkspace")));
            QVERIFY2(noticeOf(w).contains(kNone), qPrintable(noticeOf(w)));
            const std::string id = w.document()->workspaceService()->info().id.str();
            Cli cli;
            QVERIFY(cli.open(d));
            QVERIFY(cli.route->recordConsent(id).ok());
            AiVerbPanel panel(*w.document()->workspaceService(), "main");
            QVERIFY(ask(panel, cli.transport));
            QVERIFY2(noticeOf(w).contains(kNone), qPrintable(noticeOf(w)));  // a stand-in isn't a send
            QCOMPARE(asReal(d), 2);
            QVERIFY2(noticeOf(w).contains(QStringLiteral("to Claude Code ") + kCliModel), qPrintable(noticeOf(w)));
            AiVerbPanel other(*w.document()->workspaceService(), "main");
            QVERIFY(ask(other, apiTransport(d)));
            const QString text = noticeOf(w);
            QVERIFY2(text.contains(QStringLiteral("to Claude Code ") + kCliModel) && text.contains(QStringLiteral("to Claude API ") + kApiModel), qPrintable(text));
            QVERIFY2(!text.contains(kNone) && !text.contains(QStringLiteral("cut off")), qPrintable(text));
            w.close();
        }
        MainWindow again(windowOptions(d));  // another start of the studio
        QVERIFY(openSong(again, d.filePath("one.mgworkspace")));
        QVERIFY2(noticeOf(again).contains(QStringLiteral("to Claude API ") + kApiModel), qPrintable(noticeOf(again)));
        QVERIFY(openSong(again, d.filePath("two.mgworkspace")));
        QVERIFY2(noticeOf(again).contains(kNone), qPrintable(noticeOf(again)));
        again.close();
    }

    // US1 scenario 3: a song that was made in the New song window shows the calls made there, whichever AI was asked last.
    void newSongSendsAreListed_data() {
        QTest::addColumn<bool>("cliLast");
        QTest::newRow("Claude Code last") << true;
        QTest::newRow("Claude API last") << false;
    }
    void newSongSendsAreListed() {
        QFETCH(bool, cliLast);
        QTemporaryDir d;
        MainWindow w(windowOptions(d));
        AiNewSongWindow win(w.document(), [folder = d.filePath("songs")] { return folder; }, &w);
        Cli cli;
        QVERIFY(cli.open(d));
        win.panel()->setTransport(cli.transport);
        const std::string number = cli.transport->projectId();  // the window's own song number; the consent belongs to it
        QVERIFY(cli.route->recordConsent(number).ok());
        const std::shared_ptr<VerbTransport> api = apiTransport(d), code = cli.transport;
        QVERIFY(ask(*win.panel(), cliLast ? api : code));
        QVERIFY(ask(*win.panel(), cliLast ? code : api));
        QSignalSpy stored(&win, &AiNewSongWindow::songStored);
        QVERIFY2(win.panel()->applyResult(), qPrintable(win.panel()->statusText()));
        QCOMPARE(stored.count(), 1);
        QVERIFY(w.document()->workspaceService());
        QVERIFY(w.document()->workspaceService()->info().id.str() != number);
        QVERIFY(asReal(d) > 0);
        const QString text = noticeOf(w);
        QVERIFY2(text.contains(QStringLiteral("to Claude Code ") + kCliModel) && text.contains(QStringLiteral("to Claude API ") + kApiModel), qPrintable(text));
        // Only the number of the stored song is written: no title and no path.
        const auto starts = bytesOf(pathOf(CliStudioRoute::providerFolder(cli.transport->projectDir())) / "started.jsonl");
        const auto at = starts.find("song_stored");
        QVERIFY(at != std::string::npos);
        const std::string line = starts.substr(starts.rfind('\n', at) + 1, starts.find('\n', at) - starts.rfind('\n', at) - 1);
        const auto j = Json::parse(line);
        QVERIFY2(j.ok() && j.value().asObject().size() == 5 && j.value()["song"].asString() == w.document()->workspaceService()->info().id.str(), line.c_str());
        w.close();
    }

    // US2 scenario 4: a song without a song folder has no record of its own; that isn't "no earlier send".
    void songWithoutFolder() {
        StudioDocument doc;
        PrivateMarksDialog dlg(&doc, 0, 0, 0);
        const QString text = dlg.noticeLabel()->text();
        QVERIFY2(text.contains(QStringLiteral("This song has no song folder, so sends of it aren't recorded under its name.")) && !text.contains(kNone), qPrintable(text));
    }
};

MG_QTEST_MAIN(test_mg5354_earlier_sends, TestMg5354EarlierSends)
#include "test_mg5354_earlier_sends.moc"
