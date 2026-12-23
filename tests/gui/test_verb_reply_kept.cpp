// MG-3939: a reply of the AI was paid for, so the AI verbs panel never drops one that cannot be used. Every AI here is a
// stand-in (a scripted provider behind the Claude API route, the fake claude program behind the Claude Code route, or a stub);
// nothing is sent. Rows: three failures (the check refuses the reply, the candidate cannot be stored, Apply is refused because a
// lock was set meanwhile) on both routes: the text equals the reply, the message names the reason and the file, one request, the
// song and its locks unchanged; a failed call that brought text; an unreadable reply; a reply that no file holds in full is
// asked about before the next send and before the window for a new song and the main window close; delete; the portable archive.
// MG-4398: in the studio's own window the question for Claude Code says where answers are stored, and what it says is true: the file
// is in the data folder and stays when the song is deleted; the song also holds the chart of an answer, word for word: at Apply, and by
// Write in the draft before the person accepts it, together with the brief, also one that the AI filled in.
#include "mg_test_main.h"
#include <QApplication>
#include <QClipboard>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QMap>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <fstream>
#include <memory>
#include <optional>
#include <sstream>

#include "accessible_naming.h"
#include "ai_connection_wiring.h"
#include "ai_new_song_window.h"
#include "ai_verb_panel.h"
#include "ai_verb_preview.h"
#include "api_verb_transport.h"
#include "brief_editor.h"
#include "claude_cli_test_util.h"
#include "cli_send_preview.h"
#include "cli_verb_transport.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/brief.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/transcripts.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "panels.h"
#include "simple_compose_page.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
namespace v = mg::ai::verbs;
namespace ar = mg::ai::apiroute;
namespace cp = mg::ws::chartproj;
namespace cli = mg::test::cli;

namespace {
const QString kSentence = QStringLiteral("make the drums half-time here");

std::string verbFile(const std::string& rel) {
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/ai_verbs/" + rel, std::ios::binary);
    std::ostringstream s;
    s << f.rdbuf();
    return s.str();
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t i = 0; (i = s.find(from, i)) != std::string::npos; i += to.size()) s.replace(i, from.size(), to);
    return s;
}

bool importSong(ws::WorkspaceService& svc) {
    ws::Actor person = ws::Actor::user();
    person.fileImport = true;
    return cp::importChart(svc, "main", verbFile("industrial-small.mgchart"), chart::Dialect::Industrial, "claude-test", person).ok();
}
Composition scoreOf(ws::WorkspaceService& svc) { return svc.snapshot("main").value().envelope.score; }
std::string dumpOf(ws::WorkspaceService& svc) { return toJson(scoreOf(svc)).dump(); }

struct Song {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    bool ok = false;
    Song() {
        svc.emplace(ws::WorkspaceService::create(store, "reply-kept").take());
        ok = importSong(*svc);
    }
    bool lockSnare() {
        auto head = svc->snapshot("main").value();
        Composition c = head.envelope.score;
        for (auto& t : c.tracks)
            if (t.name == "02 Snare") t.locked = true;
        ws::ChangeRequest r{"main", head.token.str(), ws::envelopeFromScore(c).value(), ws::ChangeKind::LockChange, "lock", "lock", {}};
        return svc->commit(r, ws::Actor::user()).ok();
    }
};

v::VerbScope drums(ws::WorkspaceService& svc) {
    const Composition c = scoreOf(svc);
    v::VerbScope sc;
    sc.occurrenceId = "s2";
    sc.lanes = {"KICK", "SNARE", "HATS"};
    sc.begin = c.timeMap.barToTick(4);
    sc.end = c.timeMap.barToTick(8);
    return sc;
}

// The request the panel will build, and the reply with the blocks that it has to echo.
std::string sectionReply(ws::WorkspaceService& svc, const std::string& name) {
    const Composition base = scoreOf(svc);
    auto head = svc.snapshot("main").value();
    v::VerbInput in;
    in.verb = v::Verb::SectionEdit;
    in.sentence = kSentence.toStdString();
    in.baseRevision = head.revision.id.str();
    in.baseToken = head.token.str();
    in.song = &base;
    in.scope = drums(svc);
    const auto req = *v::buildVerbRequest(in).value().request;
    const auto filled = [&](const std::string& removed) {
        std::string ctx = "BEGIN CONTEXT BEFORE\n";
        for (const auto& l : req.contextBefore) ctx += l + "\n";
        ctx += "END CONTEXT\nBEGIN CONTEXT AFTER\n";
        for (const auto& l : req.contextAfter) ctx += l + "\n";
        ctx += "END CONTEXT";
        std::string t = replaceAll(verbFile("replies/" + name), "{{CONTEXT}}", ctx);
        t = replaceAll(t, "{{PLACEMENT}}", req.placements.front().substr(0, req.placements.front().find(' ')));
        return replaceAll(t, "{{REMOVED}}", removed);
    };
    auto probe = v::checkVerbReply(req, &base, filled("none"));
    std::string removed = "none";
    if (probe.ok() && !probe.value().removedEvents.empty()) {
        removed.clear();
        for (const auto& e : probe.value().removedEvents) removed += (removed.empty() ? "" : " ") + e;
    }
    return filled(removed);
}

ai::StructuredResponse answer(const std::string& text) {
    ai::StructuredResponse r;
    r.ok = true;
    r.text = text;
    r.stopReason = ai::StopReason::EndTurn;
    r.requestId = "req-mock-1";
    r.usage.reported = true;
    r.usage.inputTokens = 10;
    r.usage.outputTokens = 20;
    return r;
}

// A connection that breaks off: the call fails after some text has arrived. The scripted provider drops the text of a failure.
class CutOffProvider : public ai::ScriptedModelProvider {
public:
    using ScriptedModelProvider::ScriptedModelProvider;
    std::string arrived;
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        auto r = ScriptedModelProvider::send(req);
        if (!r.ok) r.text = arrived;
        return r;
    }
};

// The Claude API route over a scripted provider; its files are in `folder`.
struct Api {
    std::shared_ptr<CutOffProvider> provider;
    std::shared_ptr<VerbTransport> transport;
    QString folder;
    Api(const QString& dir, std::vector<ai::StructuredResponse> script) : folder(dir) {
        provider = std::make_shared<CutOffProvider>("api-mock", ai::localCompatibleCapabilities(false), std::move(script));
        ar::Options o;
        o.model = "claude-test-model";
        o.keyLabel = "studio";
        o.capMicros = 5'000'000;
        o.maxOutputTokens = 2000;
        o.folder = std::filesystem::path(dir.toStdWString());
        ai::ModelPrice price;
        price.model = o.model;
        price.inputPerMTok = 1.0;
        price.outputPerMTok = 5.0;
        (void)o.prices.set(price);
        transport = std::make_shared<ApiRouteVerbTransport>(ar::ApiVerbRoute::create(provider, std::move(o)).value(),
                                                            [](const ar::Preview&, const QString&) { return true; });
    }
    QString project(ws::WorkspaceService& svc) const {
        return folder + "/projects/" + QString::fromStdString(ar::projectKey(svc.info().id.str()));
    }
    // No reply can be saved: a file stands where the folder of the replies would be.
    bool blockReplies(ws::WorkspaceService& svc) const {
        if (!QDir().mkpath(project(svc))) return false;
        QFile f(project(svc) + "/replies");
        return f.open(QIODevice::WriteOnly) && f.write("x") == 1;
    }
};

// The Claude Code route over the fake program, which replays `reply`.
struct Cli {
    std::shared_ptr<qt::CliStudioRoute> route;
    std::shared_ptr<VerbTransport> transport;
    bool ok = false;
    // What the stand-in answers from its next start on.
    static bool answers(const QTemporaryDir& tmp, const std::string& reply) {
        std::string quoted = Json(reply).dump();
        quoted = quoted.substr(1, quoted.size() - 2);
        QFile f(tmp.filePath("reply.jsonl"));
        if (!f.open(QIODevice::WriteOnly)) return false;
        const QByteArray lines = QByteArray::fromStdString(replaceAll(cli::readAll(cli::fixture("success.jsonl")).toStdString(), "Fake plan text for tests.", quoted));
        return f.write(lines) == lines.size();
    }
    Cli(const QTemporaryDir& tmp, ws::WorkspaceService& svc, const std::string& reply) {
        const QString lines = tmp.filePath("reply.jsonl");
        if (!answers(tmp, reply)) return;
        route = std::make_shared<qt::CliStudioRoute>(tmp.filePath("cli-route.json"), tmp.filePath("data"));
        if (!route->choose(true).ok()) return;
        auto m = route->state().settings;
        m.model = "claude-opus-5-5";
        if (!route->setSettings(m).ok()) return;
        qt::CliProgram p;
        p.program = cli::fakeProgram();
        p.prefixArgs = {cli::fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cli::cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_FIXTURE", lines.toStdString()}};
        p.timeoutMs = 20000;
        p.idleTimeoutMs = 10000;
        route->setProgram(p);
        ok = route->recordConsent(svc.info().id.str()).ok();
        transport = std::make_shared<CliRouteVerbTransport>(route, tmp.filePath("data"), [](CliSendPreviewDialog& dlg) -> std::optional<qt::CliSendOutcome> {
            dlg.setSynchronous(true);
            dlg.enterReading(10, 10);
            (void)dlg.pressSend();
            return dlg.outcome();
        });
    }
};

class Stub : public VerbTransport {
public:
    explicit Stub(std::string reply) : reply_(std::move(reply)) {}
    QString label() const override { return QStringLiteral("stub"); }
    bool isMock() const override { return true; }
    VerbSendResult send(const v::VerbRequest&) override {
        ++sends;
        VerbSendResult r;
        r.ok = true;
        r.reply = reply_;
        return r;
    }
    void cancel() override {}
    int sends = 0;

private:
    std::string reply_;
};

// The person's answers to the panel's questions.
struct Person {
    bool yes = false;
    QStringList asked;
    void answers(AiVerbPanel& p) {
        p.setReplyQuestionRunner([this](const QString& question) {
            asked << question;
            return yes;
        });
    }
};

bool prepareSection(AiVerbPanel& panel, ws::WorkspaceService& svc) {
    panel.setVerb(v::Verb::SectionEdit);
    panel.setSelection(drums(svc));
    panel.setSentence(kSentence);
    return panel.prepare();
}
bool sendAndWait(AiVerbPanel& panel) {
    if (!panel.confirmSend()) return false;
    return QTest::qWaitFor([&] { return !panel.busy(); }, 30000);
}
template <class T>
T* child(QWidget& w, const char* name) {
    return w.findChild<T*>(QString::fromLatin1(name));
}
QString shown(const QString& file) { return QDir::toNativeSeparators(file); }
const QString kOnlyHere = QStringLiteral("The reply could not be saved: it is only in this window and is lost when it closes. You can show or copy it below.");
// MG-3939: the Claude API route stores no reply text by itself; the window holds it and asks before it is lost.
const QString kOnlyWindow = QStringLiteral("This answer is only in this window. If the window closes, the program stops or the power fails, it is lost. You can show or copy it below.");
const QString kLoseQuestion = QStringLiteral("This answer was paid for and is only in this window. If you go on, it is lost.");
// Every file under `dir` whose bytes hold `text`.
QStringList filesHolding(const QString& dir, const std::string& text) {
    QStringList found;
    for (QDirIterator it(dir, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();) {
        const QString f = it.next();
        if (cli::readAll(f).contains(QByteArray::fromStdString(text))) found << f;
    }
    return found;
}

// MG-4398: the words as the owner approved them. The test has its own copy, so that a change of the text is seen.
const QString kWhereAnswersAre = QStringLiteral("MidiGenesis stores each answer as readable text in its own data folder on this computer; it "
                                                "stays there when you delete the song. The song itself can also contain parts of an answer, "
                                                "such as the chart, even before you accept them.");
const std::string kMarker = "MARKER OF AN ANSWER 4398";              // in the words before the chart
const std::string kChartMarker = "# MARKER INSIDE THE CHART 4398";  // a comment: only a chart that is stored word for word keeps it

class NoCredentials : public qt::CredentialStore {
public:
    std::optional<QString> read(const QString&) const override { return std::nullopt; }
    Result<bool> write(const QString&, const QString&) override { return true; }
    Result<bool> remove(const QString&) override { return false; }
    QString backendName() const override { return "none (test)"; }
};

// The studio's main window with Claude Code chosen; the stand-in replays one answer. The data folder and the song's folder are
// different folders under `dir`. The person works in the studio's own windows: the send window and its question box.
struct StudioWindow {
    QTemporaryDir dir, tools;
    std::unique_ptr<MainWindow> w;
    std::shared_ptr<qt::CliStudioRoute> route;
    std::string reply;
    QTimer person;
    bool allow = false;
    QStringList asked;
    bool enters = true;      // the person types both figures; else (MG-4439) they wait for the ones that the window reads
    QStringList seenAtSend;  // MG-4439: what the window said about the usage at each press of Send

    ~StudioWindow() {
        person.stop();
        clearVerbRoute("cli");
    }
    QString data() const { return dir.filePath("app/claude-cli"); }
    QString songs() const { return dir.filePath("songs"); }
    int starts() const { return static_cast<int>(cli::readAll(tools.filePath("starts.txt")).count('\n')); }

    bool open(bool withSong) {
        std::string quoted;
        reply = replaceAll(verbFile("replies/create_valid.txt"), "Here is the song.", "Here is the song. " + kMarker);
        reply = replaceAll(reply, "BEGIN CHART\n", "BEGIN CHART\n" + kChartMarker + "\n");
        quoted = Json(reply).dump();
        quoted = quoted.substr(1, quoted.size() - 2);
        const QString lines = tools.filePath("reply.jsonl");
        QFile f(lines);
        if (reply.find(kMarker) == std::string::npos || reply.find(kChartMarker) == std::string::npos || !f.open(QIODevice::WriteOnly)) return false;
        f.write(QByteArray::fromStdString(replaceAll(cli::readAll(cli::fixture("success.jsonl")).toStdString(), "Fake plan text for tests.", quoted)));
        f.close();
        if (!QDir().mkpath(dir.filePath("app")) || !QDir().mkpath(songs()) || !QDir().mkpath(tools.filePath("share"))) return false;
        MainWindow::Options o;
        o.settingsFile = dir.filePath("app/settings.ini");
        o.journalPath = dir.filePath("app/recovery.mgj");
        o.libraryPath = dir.filePath("app/library.sqlite");
        o.extensionDir = dir.filePath("app/extensions");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.shell = QStringLiteral("studio2");
        o.credentialStore = std::make_shared<NoCredentials>();
        if (withSong) o.workspaceDir = songs() + "/song.mgworkspace";
        w = std::make_unique<MainWindow>(o);
        w->show();
        w->studioShell()->setNewSongFolder(songs());
        auto* wiring = w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly);
        route = wiring ? wiring->cliRoute() : nullptr;
        if (!route || !route->choose(true).ok()) return false;
        auto m = route->state().settings;
        m.model = "claude-opus-5-5";
        if (!route->setSettings(m).ok()) return false;
        route->setUsageShareFolder(tools.filePath("share"));
        qt::CliProgram p;
        p.program = cli::fakeProgram();
        p.prefixArgs = {cli::fakeName()};
        p.cliVersion = "0.0.0-fake (Claude Code fake)";
        p.fake = true;
        p.environmentSource = cli::cleanEnvironment;
        p.extraEnv = {{"FAKE_CLAUDE_FIXTURE", lines.toStdString()},
                      {"FAKE_CLAUDE_USAGE_FIXTURE", cli::fixture("usage_ok.txt").toStdString()},
                      {"FAKE_CLAUDE_COUNT", tools.filePath("starts.txt").toStdString()}};
        p.timeoutMs = 20000;
        p.idleTimeoutMs = 10000;
        route->setProgram(p);
        person.setInterval(20);
        QObject::connect(&person, &QTimer::timeout, &person, [this] { act(); });
        return true;
    }
    // What the person does with the window that is in front. A click that opens another window goes through the event loop, so that
    // this timer goes on.
    void act() {
        QWidget* front = QApplication::activeModalWidget();
        if (auto* box = qobject_cast<QMessageBox*>(front)) {
            asked << box->text();
            for (QAbstractButton* b : box->buttons())
                if (b->text() == (allow ? QStringLiteral("Allow") : QStringLiteral("Do not allow"))) b->click();
        } else if (auto* dlg = qobject_cast<CliSendPreviewDialog*>(front)) {
            if (!enters) {
                if (!dlg->refusedCode().isEmpty()) return dlg->findChild<QPushButton*>("cliPreviewCancel")->click();
                if (!dlg->sendButton()->isEnabled() || (!seenAtSend.isEmpty() && dlg->readingText() == seenAtSend.last())) return;
                seenAtSend << dlg->readingText();
                QTimer::singleShot(0, dlg->sendButton(), &QPushButton::click);
                return;
            }
            if (dlg->property("mgSendPressed").toBool()) {
                if (!dlg->refusedCode().isEmpty()) dlg->findChild<QPushButton*>("cliPreviewCancel")->click();
                return;
            }
            dlg->setProperty("mgSendPressed", true);
            dlg->findChild<QDoubleSpinBox*>("cliPreviewFiveHour")->setValue(10);
            dlg->findChild<QDoubleSpinBox*>("cliPreviewWeekly")->setValue(10);
            dlg->findChild<QPushButton*>("cliPreviewUseReadings")->click();
            QTimer::singleShot(0, dlg->findChild<QPushButton*>("cliPreviewSend"), &QPushButton::click);
        }
    }
    // Create on the start page; the panel it opens has the request prepared.
    AiVerbPanel* create() {
        auto* page = w->studioShell()->composePage();
        page->promptEdit()->setPlainText(QStringLiteral("an industrial metal song at 140 BPM"));
        return page->create() ? w->findChild<AiVerbPanel*>() : nullptr;
    }
    bool send(AiVerbPanel& panel) {
        person.start();
        const bool ok = sendAndWait(panel);
        person.stop();
        return ok;
    }
    // Every text of an answer that lies anywhere under `dir`.
    QStringList answers() const { return filesHolding(dir.path(), kMarker); }
};

// A consent given to `text`, as an earlier studio stored it.
bool storeConsentTo(const QString& file, const QString& text) {
    auto j = Json::parse(cli::readAll(file).toStdString());
    if (!j.ok() || !j.value()["consents"].isObject() || j.value()["consents"].asObject().size() != 1) return false;
    const std::string song = j.value()["consents"].asObject().begin()->first;
    j.value()["consents"][song]["wording_sha256"] = QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256).toHex().toStdString();
    QFile f(file);
    const std::string out = j.value().dump();
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(out.data(), qint64(out.size())) == qint64(out.size());
}
}  // namespace

class TestVerbReplyKept : public QObject {
    Q_OBJECT
private slots:
    void refusedReply_data();
    void refusedReply();
    void failedCallWithText();
    void unreadableReply();
    void privatePartsAreOnlyInTheWindow();
    void unsavedReplyIsAskedAboutBeforeTheNextSend();
    void savedReplyAsksNothing();
    void newSongThatCannotBeStored();
    void mainWindowAsksBeforeClosing();
    void deleteTheReply();
    void deleteTheSavedReply();
    void archiveHoldsNoReply();
    void apiReplyIsStoredNowhere();
    void briefReplyIsNamed_data();
    void briefReplyIsNamed();
    void unsavedBriefReply();
    void briefReplyAskedBeforeWriteOrDiscard();
    void closeAsksAboutBriefReply();
    void draftLineKeepsTheFirstSong();
    void stoppedCodeSendKeepsThePlace();
    void questionSaysWhereAnswersAre();
    void answersAreWhereTheQuestionSays_data();
    void answersAreWhereTheQuestionSays();
    void appliedSongHoldsTheChartText_data();
    void appliedSongHoldsTheChartText();
    void draftOfWriteHoldsTheChartText();
    void draftOfWriteHoldsTheBrief_data();
    void draftOfWriteHoldsTheBrief();
    void personSeesUsageThenSends();
};

void TestVerbReplyKept::refusedReply_data() {
    QTest::addColumn<QString>("failure");
    QTest::addColumn<bool>("claudeCode");
    for (const char* failure : {"check", "store", "apply"})
        for (bool code : {false, true}) QTest::newRow(qPrintable(QStringLiteral("%1, %2").arg(failure, code ? "Claude Code" : "Claude API"))) << QString(failure) << code;
}

void TestVerbReplyKept::refusedReply() {
    QFETCH(QString, failure);
    QFETCH(bool, claudeCode);
    QTemporaryDir tmp;
    Song s;
    QVERIFY(s.ok);
    const std::string reply = sectionReply(*s.svc, failure == "check" ? "section_unknown_target.txt" : "section_valid.txt");
    std::optional<Api> api;
    std::optional<Cli> code;
    if (claudeCode) {
        code.emplace(tmp, *s.svc, reply);
        QVERIFY(code->ok);
    } else {
        api.emplace(tmp.filePath("api"), std::vector<ai::StructuredResponse>{answer(reply)});
    }
    Person person;
    AiVerbPanel panel(*s.svc, "main");
    person.answers(panel);
    panel.setTransport(claudeCode ? code->transport : api->transport);
    panel.show();
    QVERIFY(prepareSection(panel, *s.svc));
    QVERIFY(child<QPushButton>(panel, "aiVerbReplyShow")->isHidden());  // nothing is kept yet
    std::string before = dumpOf(*s.svc);
    if (failure == "store") s.store.failNextCommitForTest();
    QVERIFY(sendAndWait(panel));
    QString reason = failure == "check" ? "The reply was refused (ai.verb.unknown_target): " : "The result could not be kept (ws.store.io): ";
    if (failure == "apply") {
        QVERIFY2(panel.preview()->applyEnabled(), qPrintable(panel.statusText()));
        QVERIFY(!panel.hasKeptReply());
        QVERIFY(s.lockSnare());
        before = dumpOf(*s.svc);
        QVERIFY(!panel.applyResult());
        reason = "Apply refused (";
    }
    QVERIFY2(panel.statusText().startsWith(reason), qPrintable(panel.statusText()));
    QVERIFY(!panel.preview()->applyEnabled());

    // The place: Claude Code's file holds the reply byte for byte; the Claude API route stores it nowhere (MG-3939).
    const QString file = panel.keptReplyFile();
    QString place = kOnlyWindow;
    if (claudeCode) {
        QVERIFY2(QFileInfo::exists(file), qPrintable(file));
        QCOMPARE(cli::readAll(file).toStdString(), reply);
        place = QStringLiteral("The full reply is saved in %1. You can show or copy it below.").arg(shown(file));
    } else {
        QVERIFY2(file.isEmpty(), qPrintable(file));
        QCOMPARE(filesHolding(tmp.path(), reply), QStringList{});
    }
    QVERIFY2(panel.statusText().endsWith(place), qPrintable(panel.statusText()));
    QCOMPARE(child<QLabel>(panel, "aiVerbReplyPlace")->text(), place);

    // The text: shown and copied in full, by keyboard.
    auto* show = child<QPushButton>(panel, "aiVerbReplyShow");
    auto* copy = child<QPushButton>(panel, "aiVerbReplyCopy");
    auto* text = child<QPlainTextEdit>(panel, "aiVerbReplyText");
    QVERIFY(show->isVisible() && copy->isVisible() && child<QPushButton>(panel, "aiVerbReplyDelete")->isVisible() && text->isHidden());
    for (auto* b : {show, copy, child<QPushButton>(panel, "aiVerbReplyDelete")}) QVERIFY(b->focusPolicy() & Qt::TabFocus);
    QTest::keyClick(show, Qt::Key_Space);
    QVERIFY(text->isVisible() && text->isReadOnly());
    QCOMPARE(text->toPlainText().toStdString(), reply);
    const auto defects = namingDefects(&panel);
    for (const auto& d : defects) qWarning() << d.rule << d.path << d.name << d.detail;
    QVERIFY(defects.isEmpty());
    QApplication::clipboard()->clear();
    QTest::keyClick(copy, Qt::Key_Space);
    QCOMPARE(QApplication::clipboard()->text().toStdString(), reply);
    QTest::keyClick(show, Qt::Key_Space);
    QVERIFY(text->isHidden());

    // The song, its locks and the number of requests; the text is still there after the next Prepare.
    QCOMPARE(dumpOf(*s.svc), before);
    QCOMPARE(claudeCode ? code->route->programStarts() : api->provider->calls(), 1);
    (void)prepareSection(panel, *s.svc);
    QCOMPARE(panel.keptReplyText().toStdString(), reply);
    QVERIFY(show->isVisible());
    if (claudeCode) {
        QVERIFY(panel.mayLoseReply());
        QVERIFY(person.asked.isEmpty());  // a file holds all of it
    } else {
        QVERIFY(!panel.mayLoseReply());  // only the window holds it: asked, and No keeps it
        QCOMPARE(person.asked, QStringList{kLoseQuestion});
        QCOMPARE(panel.keptReplyText().toStdString(), reply);
    }
}

void TestVerbReplyKept::failedCallWithText() {
    QTemporaryDir tmp;
    Song s;
    ai::StructuredResponse r = answer("half of a reply");
    r.ok = false;
    r.failure = ai::makeFailure(ai::FailureKind::ServerError, "http.500", "mock failure", 500);
    Api api(tmp.path(), {r});
    api.provider->arrived = r.text;
    AiVerbPanel panel(*s.svc, "main");
    panel.setTransport(api.transport);
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    QVERIFY2(panel.statusText().startsWith("The AI call did not complete (http.500): "), qPrintable(panel.statusText()));
    QCOMPARE(panel.keptReplyText(), QString("half of a reply"));
    QVERIFY(panel.keptReplyFile().isEmpty());  // MG-3939: shown, stored nowhere
    QCOMPARE(filesHolding(tmp.path(), "half of a reply"), QStringList{});
    QVERIFY2(panel.statusText().endsWith(kOnlyWindow), qPrintable(panel.statusText()));
    QCOMPARE(api.provider->calls(), 1);
}

void TestVerbReplyKept::unreadableReply() {
    QTemporaryDir tmp;
    Song s;
    const std::string reply = sectionReply(*s.svc, "section_unreadable.txt");
    Api api(tmp.path(), {answer(reply)});
    AiVerbPanel panel(*s.svc, "main");
    panel.setTransport(api.transport);
    const std::string before = dumpOf(*s.svc);
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    QCOMPARE(panel.statusText(), QStringLiteral("The reply could not be read; it cannot be applied. ") + kOnlyWindow);
    QCOMPARE(panel.keptReplyText().toStdString(), reply);
    QCOMPARE(dumpOf(*s.svc), before);
}

void TestVerbReplyKept::privatePartsAreOnlyInTheWindow() {
    QTemporaryDir tmp;
    Song s;
    const std::string reply = sectionReply(*s.svc, "section_unknown_target.txt") + "\nwrite to someone@example.com\n";
    Api api(tmp.path(), {answer(reply)});
    Person person;
    AiVerbPanel panel(*s.svc, "main");
    person.answers(panel);
    panel.setTransport(api.transport);
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    QCOMPARE(panel.keptReplyText().toStdString(), reply);  // whole in the window
    QVERIFY(panel.keptReplyFile().isEmpty());              // MG-3939: no redacted copy either
    QCOMPARE(filesHolding(tmp.path(), "someone@example.com"), QStringList{});
    QCOMPARE(filesHolding(tmp.path(), "[email]"), QStringList{});
    QCOMPARE(panel.keptReplyPlace(), kOnlyWindow);
    QVERIFY(!panel.mayLoseReply());
    QCOMPARE(person.asked, QStringList{kLoseQuestion});
}

void TestVerbReplyKept::unsavedReplyIsAskedAboutBeforeTheNextSend() {
    QTemporaryDir tmp;
    Song s;
    const std::string bad = sectionReply(*s.svc, "section_unknown_target.txt"), good = sectionReply(*s.svc, "section_valid.txt");
    Api api(tmp.path(), {answer(bad), answer(good)});
    Person person;
    AiVerbPanel panel(*s.svc, "main");
    person.answers(panel);
    panel.setTransport(api.transport);
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    QVERIFY(panel.keptReplyFile().isEmpty());
    QVERIFY2(panel.statusText().endsWith(kOnlyWindow), qPrintable(panel.statusText()));
    QVERIFY(prepareSection(panel, *s.svc));
    QVERIFY(person.asked.isEmpty());  // Prepare loses nothing
    QVERIFY(!panel.confirmSend());
    QCOMPARE(person.asked, QStringList{kLoseQuestion});
    QCOMPARE(api.provider->calls(), 1);
    QCOMPARE(panel.keptReplyText().toStdString(), bad);
    person.yes = true;
    QVERIFY(sendAndWait(panel));
    QCOMPARE(api.provider->calls(), 2);
    QVERIFY(!panel.hasKeptReply());  // the new reply can be used
    QVERIFY(panel.preview()->applyEnabled());
    QVERIFY(child<QPushButton>(panel, "aiVerbReplyShow")->isHidden());
}

// Only Claude Code saves a reply (MG-3939: the Claude API route stores none): a saved reply asks nothing.
void TestVerbReplyKept::savedReplyAsksNothing() {
    QTemporaryDir tmp;
    Song s;
    const std::string reply = sectionReply(*s.svc, "section_unknown_target.txt");
    Cli code(tmp, *s.svc, reply);
    QVERIFY(code.ok);
    // The first send started two seconds ago: Send needs a usage reading that is newer than the last start, in whole seconds.
    std::int64_t secondsAgo = 2;
    code.route->setClock([&secondsAgo] { return QDateTime::currentSecsSinceEpoch() - secondsAgo; });
    Person person;
    AiVerbPanel panel(*s.svc, "main");
    person.answers(panel);
    panel.setTransport(code.transport);
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    const QString firstFile = panel.keptReplyFile();
    QVERIFY2(QFileInfo::exists(firstFile), qPrintable(firstFile));
    secondsAgo = 0;
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    QVERIFY2(code.route->programStarts() == 2, qPrintable(panel.statusText()));  // a refused send would leave the first answer shown
    QVERIFY(person.asked.isEmpty());
    QCOMPARE(panel.keptReplyText().toStdString(), reply);
    QVERIFY(panel.keptReplyFile() != firstFile);
    QCOMPARE(cli::readAll(firstFile).toStdString(), reply);
    // The file was removed by someone else: the window holds the only copy again.
    QVERIFY(QFile::remove(panel.keptReplyFile()));
    QVERIFY(!panel.mayLoseReply());
    QCOMPARE(person.asked, QStringList{"An AI reply that was not used is not saved in full. If you go on, its text is lost. Go on?"});
}

void TestVerbReplyKept::newSongThatCannotBeStored() {
    QTemporaryDir tmp;
    QFile notAFolder(tmp.filePath("songs"));
    QVERIFY(notAFolder.open(QIODevice::WriteOnly));
    notAFolder.close();
    const std::string reply = verbFile("replies/create_valid.txt");
    auto stub = std::make_shared<Stub>(reply);
    StudioDocument doc;
    AiNewSongWindow win(&doc, tmp.filePath("songs"));
    Person person;
    person.answers(*win.panel());
    win.panel()->setTransport(stub);
    win.prepareCreate("an industrial metal song at 140 BPM with a half-time bridge");
    QVERIFY(sendAndWait(*win.panel()));
    QVERIFY2(win.panel()->applyResult(), qPrintable(win.panel()->statusText()));
    QVERIFY(win.savedFolder().isEmpty() && !doc.workspaceService());
    QVERIFY2(win.statusText().contains("cannot be created in") && win.statusText().endsWith(kOnlyHere), qPrintable(win.statusText()));
    QCOMPARE(win.panel()->keptReplyText().toStdString(), reply);
    QVERIFY(win.isVisible());
    auto* close = win.findChild<QPushButton*>("aiNewSongClose");
    close->click();
    QVERIFY(win.isVisible());
    QTest::keyClick(&win, Qt::Key_Escape);
    QVERIFY(win.isVisible());
    QVERIFY(!win.close());
    QCOMPARE(person.asked.size(), 3);
    QCOMPARE(win.panel()->keptReplyText().toStdString(), reply);
    person.yes = true;
    close->click();
    QVERIFY(!win.isVisible());
    QCOMPARE(person.asked.size(), 4);
    QCOMPARE(stub->sends, 1);
}

void TestVerbReplyKept::mainWindowAsksBeforeClosing() {
    QTemporaryDir dir;
    MainWindow::Options o;
    o.settingsFile = dir.filePath("settings.ini");
    o.journalPath = dir.filePath("recovery.mgj");
    o.libraryPath = dir.filePath("library.sqlite");
    o.extensionDir = dir.filePath("extensions");
    o.autosaveMs = 0;
    o.audioDevice = false;
    o.shell = QStringLiteral("studio2");
    o.workspaceDir = dir.filePath("song.mgworkspace");
    MainWindow w(o);
    w.show();
    auto stub = std::make_shared<Stub>(verbFile("replies/create_unreadable.txt"));
    VerbRoute route;
    route.chosen = [] { return true; };
    route.transport = [stub] { return stub; };
    setVerbRoute("api", route);
    auto* page = w.studioShell()->composePage();
    page->promptEdit()->setPlainText(QStringLiteral("an industrial metal song at 140 BPM"));
    QVERIFY(page->create());
    auto* panel = w.findChild<AiVerbPanel*>();
    QVERIFY(panel);
    Person person;
    person.answers(*panel);
    QVERIFY2(sendAndWait(*panel), qPrintable(panel->statusText()));
    QVERIFY2(panel->hasKeptReply(), qPrintable(panel->statusText()));
    QVERIFY(!w.close());
    QCOMPARE(person.asked.size(), 1);
    QVERIFY(w.isVisible() && w.document()->attached());
    QVERIFY(w.document()->apply("after No", [](Composition& c) { c.title = "still open"; return okStatus(); }));  // not shut down
    QVERIFY(w.document()->flushAutosave());
    QCOMPARE(panel->keptReplyText().toStdString(), verbFile("replies/create_unreadable.txt"));
    person.yes = true;
    QVERIFY(w.close());
    QCOMPARE(person.asked.size(), 2);
    QCOMPARE(stub->sends, 1);
    clearVerbRoute("api");
}

// MG-4398: the question box names the place, once, at the end. "Do not allow" starts nothing and stores no answer. A consent to the
// text without the sentence asks again; the same text does not.
void TestVerbReplyKept::questionSaysWhereAnswersAre() {
    StudioWindow s;
    QVERIFY(s.open(true));
    AiVerbPanel* panel = s.create();
    QVERIFY(panel);
    QVERIFY(s.send(*panel));
    QCOMPARE(s.asked.size(), 1);
    QVERIFY2(s.asked[0].endsWith(QStringLiteral(" ") + kWhereAnswersAre), qPrintable(s.asked[0]));
    QCOMPARE(s.asked[0].count(kWhereAnswersAre), 1);
    QCOMPARE(s.starts(), 0);
    QCOMPARE(s.answers(), QStringList{});

    s.allow = true;
    QVERIFY(panel->prepare());
    QVERIFY(s.send(*panel));
    QCOMPARE(s.asked.size(), 2);
    QCOMPARE(s.answers().size(), 1);
    QVERIFY(panel->prepare());
    QVERIFY(s.send(*panel));
    QCOMPARE(s.asked.size(), 2);  // the same text

    QString old = s.asked[0];
    old.remove(QStringLiteral(" ") + kWhereAnswersAre);
    QVERIFY(storeConsentTo(s.route->settingsFile(), old));
    QVERIFY(s.route->load().ok());
    QVERIFY(panel->prepare());
    QVERIFY(s.send(*panel));
    QCOMPARE(s.asked.size(), 3);
    QVERIFY(s.w->close());
}

// MG-4439: the consent promises that both figures are seen before every send. The first send of a song: Send, question, yes, figures,
// Send. The next one: the figures, Send. No answer is stored before the figures were there.
void TestVerbReplyKept::personSeesUsageThenSends() {
    StudioWindow s;
    QVERIFY(s.open(true));
    s.allow = true;
    s.enters = false;
    AiVerbPanel* panel = s.create();
    QVERIFY(panel);
    const QString figures = QStringLiteral("Five-hour usage 40%, weekly usage 50% (source: claude /usage");
    QVERIFY2(s.send(*panel), qPrintable(panel->statusText()));
    QCOMPARE(s.asked.size(), 1);
    QCOMPARE(s.seenAtSend.size(), 2);
    QVERIFY2(s.seenAtSend[0].contains("is read after you allow Claude Code"), qPrintable(s.seenAtSend[0]));
    QVERIFY2(s.seenAtSend[1].startsWith(figures), qPrintable(s.seenAtSend[1]));
    QCOMPARE(s.answers().size(), 1);
    QCOMPARE(s.starts(), 2);  // the usage report and the send
    s.seenAtSend.clear();
    QTest::qWait(1100);  // a reading from the second in which the last send started does not count
    QVERIFY(panel->prepare());
    QVERIFY2(s.send(*panel), qPrintable(panel->statusText()));
    QCOMPARE(s.asked.size(), 1);
    QCOMPARE(s.seenAtSend.size(), 1);
    QVERIFY2(s.seenAtSend[0].startsWith(figures), qPrintable(s.seenAtSend[0]));
    QCOMPARE(s.answers().size(), 2);
    QVERIFY(s.w->close());
}

void TestVerbReplyKept::answersAreWhereTheQuestionSays_data() {
    QTest::addColumn<bool>("withSong");
    QTest::newRow("AI verbs tab of an open song") << true;
    QTest::newRow("new song") << false;
}

// MG-4398: the first sentence, on both ways to send. One readable file holds the whole answer; it is in the data folder; no
// other file has the words around the chart; it is unchanged after the song was deleted from the library and after its
// folder was deleted.
void TestVerbReplyKept::answersAreWhereTheQuestionSays() {
    QFETCH(bool, withSong);
    StudioWindow s;
    QVERIFY(s.open(withSong));
    s.allow = true;
    AiVerbPanel* panel = s.create();
    QVERIFY(panel);
    QVERIFY(s.send(*panel));
    QCOMPARE(s.asked.size(), 1);
    QCOMPARE(s.answers().size(), 1);
    const QString file = s.answers()[0];
    QVERIFY2(file.startsWith(s.data() + "/projects/") && file.endsWith(".txt"), qPrintable(file));
    QCOMPARE(cli::readAll(file).toStdString(), s.reply);

    // The person takes the song. Its folder now has the chart (next test), but not the words around it.
    QVERIFY2(panel->preview()->applyEnabled(), qPrintable(panel->statusText()));
    QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
    QVERIFY(s.w->document()->attached());
    QVERIFY(s.w->document()->flushAutosave());
    QVERIFY(!QDir(s.songs()).isEmpty());
    QCOMPARE(s.answers(), QStringList{file});

    // Deleted from the library.
    QVERIFY(s.w->saveProjectAs(s.songs() + "/song.mgproj").ok());
    QCOMPARE(s.w->library()->rows(), 1);
    s.w->library()->setConfirm([](const QString&) { return true; });
    QVERIFY(s.w->library()->deleteSelected(0));
    QCOMPARE(s.w->library()->rows(), 0);
    QCOMPARE(s.answers(), QStringList{file});

    // The folder deleted by the person, after the window has closed.
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(s.w->close());
    s.w.reset();
    QVERIFY(QDir(s.songs()).removeRecursively());
    QVERIFY(!QFileInfo::exists(s.songs()));
    QCOMPARE(s.answers(), QStringList{file});
    QCOMPARE(cli::readAll(file).toStdString(), s.reply);
}

void TestVerbReplyKept::appliedSongHoldsTheChartText_data() { answersAreWhereTheQuestionSays_data(); }

// MG-4398: before Apply the song's folder has nothing of the answer. After it the song in that folder, read again from the disk, holds
// the chart of the answer word for word; the words around the chart are only in the answer's file.
void TestVerbReplyKept::appliedSongHoldsTheChartText() {
    QFETCH(bool, withSong);
    StudioWindow s;
    QVERIFY(s.open(withSong));
    s.allow = true;
    AiVerbPanel* panel = s.create();
    QVERIFY(panel);
    QVERIFY(s.send(*panel));
    QCOMPARE(s.answers().size(), 1);
    QCOMPARE(filesHolding(s.dir.path(), kChartMarker), s.answers());
    QVERIFY2(panel->applyResult(), qPrintable(panel->statusText()));
    QVERIFY(s.w->document()->attached());
    const QString folder = s.w->document()->workspaceFolder();
    QVERIFY2(QDir::cleanPath(folder).startsWith(QDir::cleanPath(s.songs())), qPrintable(folder));
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(s.w->close());
    s.w.reset();

    auto store = ws::SqliteWorkspaceStore::open((folder + "/" + ws::kDatabaseFileName).toStdString());
    QVERIFY2(store.ok(), store.ok() ? "" : store.error().message.c_str());
    auto song = ws::WorkspaceService::open(*store.value());
    QVERIFY2(song.ok(), song.ok() ? "" : song.error().message.c_str());
    const auto chartText = cp::chartSourceOf(scoreOf(song.value()));
    QVERIFY2(chartText.ok(), chartText.ok() ? "" : chartText.error().message.c_str());
    QVERIFY(chartText.value().find(kChartMarker) != std::string::npos);
    QVERIFY(s.reply.find(chartText.value()) != std::string::npos);
    QVERIFY(chartText.value().find(kMarker) == std::string::npos);
}

// MG-4398: Write in the brief part stores the chart in the song's draft at once, without Apply; the main version is unchanged.
void TestVerbReplyKept::draftOfWriteHoldsTheChartText() {
    QTemporaryDir tmp;
    Song s;
    std::ifstream f(std::string(MG_FIXTURE_DIR) + "/proof_e/write_funk_clean.txt", std::ios::binary);
    std::ostringstream text;
    text << f.rdbuf();
    const std::string reply = replaceAll(text.str(), "BEGIN CHART\n", "BEGIN CHART\n" + kChartMarker + "\n");
    QVERIFY(reply.find(kChartMarker) != std::string::npos);
    Cli code(tmp, *s.svc, reply);
    QVERIFY(code.ok);
    const std::string before = dumpOf(*s.svc);
    ProofEPanel panel(*s.svc);
    panel.setTransport(code.transport);
    panel.setSentence(QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break"));
    QVERIFY2(panel.localBrief(), qPrintable(panel.statusText()));
    QVERIFY2(panel.write(), qPrintable(panel.statusText()));
    panel.setRepairConfirm([](const QString&) { return false; });
    (void)panel.confirmSend();
    QVERIFY(panel.run());
    QCOMPARE(code.route->programStarts(), 1);
    auto draft = s.svc->snapshot(panel.run()->branch);
    QVERIFY2(draft.ok(), draft.ok() ? "" : draft.error().message.c_str());
    const auto chartText = cp::chartSourceOf(draft.value().envelope.score);
    QVERIFY2(chartText.ok(), chartText.ok() ? "" : qPrintable(panel.statusText()));
    QVERIFY(chartText.value().find(kChartMarker) != std::string::npos);
    QVERIFY(reply.find(chartText.value()) != std::string::npos);
    QCOMPARE(dumpOf(*s.svc), before);  // not applied
}

void TestVerbReplyKept::draftOfWriteHoldsTheBrief_data() {
    QTest::addColumn<int>("bytes");  // of the brief as it is stored; 0 = as the AI filled it in
    QTest::addColumn<bool>("stored");
    QTest::newRow("as the AI filled it in") << 0 << true;
    QTest::newRow("one byte below 12 KB") << 12 * 1024 - 1 << true;
    QTest::newRow("12 KB: only a fingerprint") << 12 * 1024 << false;
}

// MG-4398: the AI fills in the brief, then Write. Before the person accepts anything, the draft holds the brief the song was written
// from, with the AI's words; of a brief of 12 KB or more it holds the fingerprint and none of the words.
void TestVerbReplyKept::draftOfWriteHoldsTheBrief() {
    namespace br = mg::ai::brief;
    namespace se = mg::orch::sentence;
    QFETCH(int, bytes);
    QFETCH(bool, stored);
    const auto file = [](const std::string& name) {
        std::ifstream f(std::string(MG_FIXTURE_DIR) + "/proof_e/" + name, std::ios::binary);
        std::ostringstream text;
        text << f.rdbuf();
        return text.str();
    };
    const std::string sentence = "a funk song at 104 BPM with a slap bass and a long horn break";
    const std::string aiWords = "MARKER OF A FILLED BRIEF 4398";
    auto filled = br::readBriefReply(replaceAll(file("brief_funk.json"), "sixteenth pocket", aiWords), sentence);
    QVERIFY2(filled.ok(), filled.ok() ? "" : filled.error().message.c_str());
    br::Brief brief = filled.value();
    if (bytes > 0) {
        const int missing = bytes - static_cast<int>(br::briefJson(brief).size());
        QVERIFY(missing > 0);
        brief.feel += std::string(static_cast<std::size_t>(missing), 'x');
        QCOMPARE(static_cast<int>(br::briefJson(brief).size()), bytes);
    }

    QTemporaryDir tmp;
    Song s;
    Cli code(tmp, *s.svc, br::briefJson(brief));
    QVERIFY(code.ok);
    const std::string before = dumpOf(*s.svc);
    ProofEPanel panel(*s.svc);
    panel.setTransport(code.transport);
    panel.setSentence(QString::fromStdString(sentence));
    QVERIFY2(panel.prepareAiBrief(), qPrintable(panel.statusText()));
    QVERIFY2(panel.confirmSend(), qPrintable(panel.statusText()));
    QCOMPARE(br::briefJson(panel.editor()->brief()), br::briefJson(brief));
    QVERIFY(Cli::answers(tmp, file("write_funk_clean.txt")));
    QVERIFY2(panel.write(), qPrintable(panel.statusText()));
    panel.setRepairConfirm([](const QString&) { return false; });
    (void)panel.confirmSend();
    QVERIFY(panel.run());
    QCOMPARE(code.route->programStarts(), 2);

    auto draft = s.svc->snapshot(panel.run()->branch);
    QVERIFY2(draft.ok(), draft.ok() ? "" : draft.error().message.c_str());
    auto tx = s.store.read();
    QVERIFY(tx.ok());
    auto events = tx.value()->events(1000);
    QVERIFY(events.ok());
    int briefs = 0, withTheWords = 0;
    for (const auto& e : events.value()) {
        withTheWords += e.payload.find(aiWords) != std::string::npos;
        if (e.kind != se::kBriefEvent) continue;
        ++briefs;
        QCOMPARE(e.subject.value_or(""), draft.value().branch.id.str());
        auto j = Json::parse(e.payload);
        QVERIFY(j.ok());
        QCOMPARE(j.value()["brief_sha256"].asString(), br::briefHash(brief));
        QCOMPARE(j.value().contains("brief"), stored);
        if (stored) QCOMPARE(j.value()["brief"].asString(), br::briefJson(brief));
    }
    QCOMPARE(briefs, 1);
    QCOMPARE(withTheWords, stored ? 1 : 0);
    QCOMPARE(dumpOf(*s.svc), before);  // not applied
}

void TestVerbReplyKept::deleteTheReply() {
    QTemporaryDir tmp;
    Song s;
    Api api(tmp.path(), {answer(sectionReply(*s.svc, "section_unknown_target.txt"))});
    Person person;
    AiVerbPanel panel(*s.svc, "main");
    person.answers(panel);
    panel.setTransport(api.transport);
    panel.show();
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    QVERIFY(panel.keptReplyFile().isEmpty());  // MG-3939: the Claude API route stores no reply
    const QString record = api.project(*s.svc) + "/calls.jsonl";
    const QByteArray calls = cli::readAll(record);
    QVERIFY(calls.count('\n') == 2);
    const std::string before = dumpOf(*s.svc);
    auto* remove = child<QPushButton>(panel, "aiVerbReplyDelete");
    remove->click();  // No
    QCOMPARE(person.asked, QStringList{"Delete the text of this reply? The song and the record of the call stay."});
    QVERIFY(panel.hasKeptReply());
    person.yes = true;
    remove->click();
    QVERIFY(!panel.hasKeptReply() && remove->isHidden());
    QCOMPARE(cli::readAll(record), calls);
    QCOMPARE(dumpOf(*s.svc), before);
}

// Claude Code's saved reply: deleted with its file; a file that cannot be removed is said, and both stay.
void TestVerbReplyKept::deleteTheSavedReply() {
    QTemporaryDir tmp;
    Song s;
    Cli code(tmp, *s.svc, sectionReply(*s.svc, "section_unknown_target.txt"));
    QVERIFY(code.ok);
    Person person;
    AiVerbPanel panel(*s.svc, "main");
    person.answers(panel);
    panel.setTransport(code.transport);
    panel.show();
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    const QString file = panel.keptReplyFile();
    QVERIFY2(QFileInfo::exists(file), qPrintable(file));
    // Every other file (the records of the call among them) is unchanged by the delete.
    const auto others = [&] {
        QMap<QString, QByteArray> m;
        for (QDirIterator it(tmp.path(), QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();) {
            const QString f = it.next();
            if (QFileInfo(f) != QFileInfo(file) && !f.startsWith(file)) m[f] = cli::readAll(f);
        }
        return m;
    };
    const auto kept = others();
    const std::string before = dumpOf(*s.svc);
    auto* remove = child<QPushButton>(panel, "aiVerbReplyDelete");
    remove->click();  // No
    QCOMPARE(person.asked, QStringList{"Delete the text of this reply and its file? The song and the record of the call stay."});
    QVERIFY(panel.hasKeptReply() && QFileInfo::exists(file));
    person.yes = true;
    QVERIFY(QFile::rename(file, file + ".away") && QDir().mkpath(file + "/inside"));
    remove->click();
    QCOMPARE(panel.statusText(), QStringLiteral("The reply was not deleted: %1 cannot be removed.").arg(shown(file)));
    QVERIFY(panel.hasKeptReply());
    QVERIFY(QDir(file).removeRecursively() && QFile::rename(file + ".away", file));
    remove->click();
    QVERIFY(!panel.hasKeptReply() && !QFileInfo::exists(file) && remove->isHidden());
    QCOMPARE(others(), kept);
    QCOMPARE(dumpOf(*s.svc), before);
}

void TestVerbReplyKept::archiveHoldsNoReply() {
    QTemporaryDir tmp;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(tmp.filePath("song")).ok());
    QVERIFY(importSong(*doc.workspaceService()));
    auto& svc = *doc.workspaceService();
    const std::string marker = "MARKER OF A REFUSED REPLY 3939";
    Api api(tmp.filePath("settings"), {answer(sectionReply(svc, "section_unknown_target.txt") + "\n" + marker + "\n")});
    {
        AiVerbPanel panel(svc, "main");
        panel.setTransport(api.transport);
        QVERIFY(prepareSection(panel, svc) && sendAndWait(panel));
        QVERIFY(panel.hasKeptReply());
        QVERIFY(panel.keptReplyText().contains(QString::fromStdString(marker)));
        QVERIFY(panel.keptReplyFile().isEmpty());  // MG-3939: nothing stored, so nothing outside the song either
        QCOMPARE(filesHolding(tmp.filePath("settings"), marker), QStringList{});
    }
    const QString archive = tmp.filePath("song.mgarchive");
    auto made = doc.exportArchive(archive);
    QVERIFY2(made.ok(), made.ok() ? "" : made.error().message.c_str());
    auto entries = ws::readContainerDirectory(archive.toStdString());
    QVERIFY(entries.ok() && !entries.value().empty());
    for (const auto& e : entries.value()) {
        QVERIFY2(e.name.find("replies") == std::string::npos, e.name.c_str());
        auto bytes = ws::readContainerEntry(archive.toStdString(), e, std::size_t{256} << 20);
        QVERIFY2(bytes.ok(), e.name.c_str());
        QVERIFY2(bytes.value().find(marker) == std::string::npos, e.name.c_str());
    }
    QVERIFY(doc.shutdown().ok());
    QDirIterator it(tmp.filePath("song"), QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString f = it.next();
        QVERIFY2(!cli::readAll(f).contains(marker.c_str()), qPrintable(f));
    }
}

// MG-3939: transcripts are off (the default); a Claude API reply arrives, is refused, and one more comes with a failed call. No file
// under the data folder or the song holds their text; the window holds the refused one.
void TestVerbReplyKept::apiReplyIsStoredNowhere() {
    QTemporaryDir tmp;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(tmp.filePath("song")).ok());
    QVERIFY(importSong(*doc.workspaceService()));
    auto& svc = *doc.workspaceService();
    const auto transcripts = ws::TranscriptVault(svc.store()).settings();
    QVERIFY(transcripts.ok() && !transcripts.value().enabled);
    const std::string refused = "REFUSED REPLY TEXT 3939", failed = "FAILED CALL TEXT 3939";
    ai::StructuredResponse broken = answer(failed);
    broken.ok = false;
    broken.failure = ai::makeFailure(ai::FailureKind::ServerError, "http.500", "mock failure", 500);
    Api api(tmp.filePath("data"), {answer(sectionReply(svc, "section_unknown_target.txt") + "\n" + refused + "\n"), broken});
    api.provider->arrived = failed;
    Person person;
    person.yes = true;
    AiVerbPanel panel(svc, "main");
    person.answers(panel);
    panel.setTransport(api.transport);
    QVERIFY(prepareSection(panel, svc) && sendAndWait(panel));
    QVERIFY(panel.keptReplyText().contains(QString::fromStdString(refused)));
    QVERIFY(prepareSection(panel, svc) && sendAndWait(panel));
    QCOMPARE(person.asked, QStringList{kLoseQuestion});  // the refused one was only in the window
    QCOMPARE(panel.keptReplyText(), QString::fromStdString(failed));
    QCOMPARE(api.provider->calls(), 2);
    const QString project = api.project(svc);
    QVERIFY(doc.shutdown().ok());
    QCOMPARE(filesHolding(tmp.path(), refused), QStringList{});
    QCOMPARE(filesHolding(tmp.path(), failed), QStringList{});
    QVERIFY(!QFileInfo::exists(project + "/replies"));
}

// ---- MG-4046: the brief part names the saved reply ----

namespace {
const QString kBand = QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break");
const std::string kProse = "Sure! Here is a brief for your song: a tight groove at 104 BPM.\n";
QString lastWords(const QString& file) { return QStringLiteral(" The reply is saved in %1.").arg(shown(file)); }
// MG-3939: the Claude API route stores no brief reply; the brief part shows it and says so.
const QString kBriefOnlyHere = QStringLiteral(" The reply is only in this window, above. If the window closes, the program stops or the power fails, it is lost.");
}  // namespace

void TestVerbReplyKept::briefReplyIsNamed_data() {
    QTest::addColumn<bool>("claudeCode");
    QTest::addColumn<bool>("newSong");
    QTest::newRow("Claude API") << false << false;
    QTest::newRow("Claude Code") << true << false;
    QTest::newRow("Claude API, window for a new song") << false << true;
}

void TestVerbReplyKept::briefReplyIsNamed() {
    QFETCH(bool, claudeCode);
    QFETCH(bool, newSong);
    QTemporaryDir tmp;
    Song s;
    QVERIFY(s.ok);
    std::optional<Api> api;
    std::optional<Cli> code;
    if (claudeCode) {
        code.emplace(tmp, *s.svc, kProse);
        QVERIFY(code->ok);
    } else {
        api.emplace(tmp.filePath("api"), std::vector<ai::StructuredResponse>{answer(kProse)});
    }
    StudioDocument doc;
    std::optional<AiNewSongWindow> window;
    std::optional<ProofEPanel> own;
    if (newSong) window.emplace(&doc, tmp.filePath("songs"));
    else own.emplace(*s.svc);
    ProofEPanel* panel = newSong ? window->findChild<ProofEPanel*>("proofEPanel") : &*own;
    QVERIFY(panel);
    panel->setTransport(claudeCode ? code->transport : api->transport);
    QStringList opened;
    panel->setFolderOpener([&](const QString& folder) {
        opened << folder;
        return true;
    });
    QPushButton* button = panel->replyFolderButton();
    const std::string before = dumpOf(*s.svc);
    panel->setSentence(kBand);
    QVERIFY(panel->prepareAiBrief());
    QVERIFY(button->isHidden());
    QVERIFY(!panel->confirmSend());

    const QString text = panel->statusText();
    if (claudeCode) {
        QStringList files;
        for (QDirIterator it(tmp.path(), {"*.txt"}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) {
            const QString f = it.next();
            if (f.contains("/replies/")) files << f;
        }
        QCOMPARE(files.size(), 1);
        QCOMPARE(cli::readAll(files[0]).toStdString(), kProse);
        QVERIFY2(text.startsWith("The AI brief was not used (brief.") && text.endsWith(lastWords(files[0])), qPrintable(text));
        QVERIFY(!button->isHidden() && button->isEnabled() && (button->focusPolicy() & Qt::TabFocus));
        QCOMPARE(button->accessibleName(), QStringLiteral("Open the folder of the saved reply"));
        QVERIFY(opened.isEmpty());  // only the person opens it
        QTest::keyClick(button, Qt::Key_Space);
        QCOMPARE(opened, QStringList{QFileInfo(files[0]).absolutePath()});
        QVERIFY(!panel->holdsUnsavedReply());
    } else {
        // MG-3939: no file holds it; the result shows it whole, and the window asks before it is lost.
        QCOMPARE(filesHolding(tmp.path(), "a tight groove at 104 BPM"), QStringList{});
        QVERIFY2(text.startsWith("The AI brief was not used (brief.") && text.endsWith(kBriefOnlyHere), qPrintable(text));
        QVERIFY(panel->resultText().contains(QString::fromStdString(kProse).trimmed()));
        QVERIFY(button->isHidden());
        QVERIFY(panel->holdsUnsavedReply());
    }

    // One request, the song as it was, and no path in the record of the run.
    QCOMPARE(panel->run()->sends, 1);
    if (api) QCOMPARE(api->provider->calls(), 1);
    QCOMPARE(dumpOf(*s.svc), before);
    const std::string record = orch::sentence::runRecord(*panel->run()).dump();
    QVERIFY2(record.find("replies") == std::string::npos, record.c_str());
}

// MG-3939: the Claude API route's unused brief reply is only in the window: its next send asks first, and No sends nothing.
void TestVerbReplyKept::unsavedBriefReply() {
    QTemporaryDir tmp;
    Song s;
    Api api(tmp.path(), {answer(kProse), answer(kProse)});
    ProofEPanel panel(*s.svc);
    QStringList asked;
    bool yes = false;
    panel.setMayLoseReply([&](const QString&) {
        asked << QStringLiteral("lose");
        return yes;
    });
    panel.setTransport(api.transport);
    panel.setSentence(kBand);
    QVERIFY(panel.prepareAiBrief());
    QVERIFY(!panel.confirmSend());
    const QString text = panel.statusText();
    QVERIFY2(text.startsWith("The AI brief was not used (") && text.endsWith(kBriefOnlyHere), qPrintable(text));
    QVERIFY2(!text.contains("replies") && !text.contains(shown(tmp.path())), qPrintable(text));
    QVERIFY(panel.replyFolderButton()->isHidden());
    QVERIFY(panel.holdsUnsavedReply());
    QVERIFY(asked.isEmpty());
    QVERIFY(panel.prepareAiBrief());
    QVERIFY(!panel.confirmSend());  // No: nothing is sent, the reply stays
    QCOMPARE(asked.size(), 1);
    QCOMPARE(api.provider->calls(), 1);
    QVERIFY(panel.holdsUnsavedReply());
    QVERIFY(panel.resultText().contains(QString::fromStdString(kProse).trimmed()));
    yes = true;
    QVERIFY(panel.prepareAiBrief());
    (void)panel.confirmSend();
    QCOMPARE(asked.size(), 2);
    QCOMPARE(api.provider->calls(), 2);
    QCOMPARE(filesHolding(tmp.path(), "a tight groove at 104 BPM"), QStringList{});
}

// MG-3939: the offline Write and Discard would replace the shown, unused API brief reply: both ask first; No changes nothing.
void TestVerbReplyKept::briefReplyAskedBeforeWriteOrDiscard() {
    QTemporaryDir tmp;
    Song s;
    Api api(tmp.path(), {answer(kProse)});
    ProofEPanel panel(*s.svc);
    int asked = 0;
    bool yes = false;
    panel.setMayLoseReply([&](const QString&) {
        ++asked;
        return yes;
    });
    panel.setTransport(api.transport);
    panel.setSentence(kBand);
    QVERIFY(panel.prepareAiBrief());
    QVERIFY(!panel.confirmSend());
    QVERIFY(panel.holdsUnsavedReply());
    const QString shownReply = panel.resultText();
    QVERIFY(shownReply.contains(QString::fromStdString(kProse).trimmed()));
    QVERIFY2(panel.localBrief(), qPrintable(panel.statusText()));  // a brief for Write; the reply stays
    QCOMPARE(asked, 0);
    panel.setTransport(nullptr);  // no AI: Write is the announced offline one
    QVERIFY(!panel.write());
    QCOMPARE(asked, 1);
    QCOMPARE(panel.statusText(), QStringLiteral("Nothing was written. The earlier reply is kept above."));
    QCOMPARE(panel.resultText(), shownReply);
    QVERIFY(!panel.offlineResult());
    panel.cancelResult();  // Discard: asked too
    QCOMPARE(asked, 2);
    QCOMPARE(panel.statusText(), QStringLiteral("Nothing was discarded. The earlier reply is kept above."));
    QCOMPARE(panel.resultText(), shownReply);
    // Yes, but the Write is refused (an unresolved brief): the reply is still the one shown, so the next action asks again.
    yes = true;
    panel.editor()->setBrief(ai::brief::Brief{});
    QVERIFY(!panel.write());
    QCOMPARE(asked, 3);
    QVERIFY2(panel.statusText().startsWith("Write refused (brief.unresolved)"), qPrintable(panel.statusText()));
    QVERIFY(panel.holdsUnsavedReply());
    QCOMPARE(panel.resultText(), shownReply);
    QVERIFY2(panel.localBrief(), qPrintable(panel.statusText()));
    QVERIFY2(panel.write(), qPrintable(panel.statusText()));
    QCOMPARE(asked, 4);
    QVERIFY(panel.offlineResult() && !panel.holdsUnsavedReply());
    QVERIFY(panel.resultText().startsWith("OFFLINE:"));
    QCOMPARE(api.provider->calls(), 1);
}

// MG-3939: closing the window asks about an unused brief reply that only the brief part holds; No keeps the window open.
void TestVerbReplyKept::closeAsksAboutBriefReply() {
    QTemporaryDir tmp;
    Api api(tmp.filePath("api"), {answer(kProse)});
    StudioDocument doc;
    AiNewSongWindow win(&doc, tmp.filePath("songs"));
    Person person;
    person.answers(*win.panel());
    win.show();
    ProofEPanel* brief = win.findChild<ProofEPanel*>("proofEPanel");
    QVERIFY(brief);
    brief->setTransport(api.transport);
    brief->setSentence(kBand);
    QVERIFY(brief->prepareAiBrief());
    QVERIFY(!brief->confirmSend());
    QVERIFY(brief->holdsUnsavedReply() && !win.panel()->hasKeptReply());
    QVERIFY(!win.close());
    QVERIFY(win.isVisible());
    QCOMPARE(person.asked, QStringList{kLoseQuestion});
    QVERIFY(brief->resultText().contains(QString::fromStdString(kProse).trimmed()));
    person.yes = true;
    QVERIFY(win.close());
    QCOMPARE(person.asked.size(), 2);
    QCOMPARE(api.provider->calls(), 1);
}

// MG-3939 with MG-4260's words: a writer reply whose chart has errors is on the run's draft line; its repair fails. The first
// reply's song is named on that line and only its full text is said to be in the window; the question at Discard names the line.
void TestVerbReplyKept::draftLineKeepsTheFirstSong() {
    const auto proofE = [](const std::string& name) {
        std::ifstream f(std::string(MG_FIXTURE_DIR) + "/proof_e/" + name, std::ios::binary);
        std::ostringstream s;
        s << f.rdbuf();
        return s.str();
    };
    QTemporaryDir tmp;
    struct {  // no song yet: a song that holds notes of an AI refuses the writer's song (ws.service.ai_notes_protected)
        ws::MemoryWorkspaceStore store;
        std::optional<ws::WorkspaceService> svc;
    } s;
    s.svc.emplace(ws::WorkspaceService::create(s.store, "draft-line").take());
    Api api(tmp.path(), {answer(proofE("brief_industrial.json")), answer(proofE("write_industrial_error.txt")), answer("no repair here")});
    ProofEPanel panel(*s.svc);
    QStringList asked;
    panel.setMayLoseReply([&](const QString& draftLine) {
        asked << draftLine;
        return false;
    });
    int repairs = 0;
    panel.setRepairConfirm([&](const QString&) { return repairs++ == 0; });
    panel.setTransport(api.transport);
    panel.setSentence(QStringLiteral("an industrial metal song at 140 BPM in drop D with a half-time bridge"));
    QVERIFY(panel.prepareAiBrief());
    QVERIFY2(panel.confirmSend(), qPrintable(panel.statusText()));
    QVERIFY(panel.write());
    QVERIFY(!panel.confirmSend());
    QCOMPARE(api.provider->calls(), 3);
    QVERIFY(panel.run() && panel.run()->songOnDraft);
    const QString line = QString::fromStdString(panel.run()->branch);
    const QString first = QStringLiteral("Reply 1: The song of this reply is the draft line %1 of the open song. The full text of the reply is only in "
                                         "this window, above. If the window closes, the program stops or the power fails, the text is lost.").arg(line);
    QVERIFY2(panel.resultText().contains(first), qPrintable(panel.resultText()));
    QVERIFY2(panel.resultText().contains("Reply 2: The reply is only in this window, above."), qPrintable(panel.resultText()));
    QVERIFY(panel.holdsUnsavedReply());
    QCOMPARE(panel.unusedReplyDraftLine(), line);
    panel.cancelResult();  // No: nothing is discarded
    QCOMPARE(asked, QStringList{line});
    QCOMPARE(panel.statusText(), QStringLiteral("Nothing was discarded. The earlier reply is kept above."));
    QCOMPARE(filesHolding(tmp.path(), "no repair here"), QStringList{});
}

// A reply of Claude Code that was complete when the person stopped the send: saved (MG-4067), or it could not be saved. And a
// send that was stopped before a reply arrived.
void TestVerbReplyKept::stoppedCodeSendKeepsThePlace() {
    QTemporaryDir tmp;
    Song s;
    Cli code(tmp, *s.svc, kProse);
    QVERIFY(code.ok);
    const QString file = tmp.filePath("call-1.txt");
    enum class Reply { Saved, NotSaved, None };
    for (const Reply reply : {Reply::Saved, Reply::NotSaved, Reply::None}) {
        const bool saved = reply == Reply::Saved;
        if (saved) {
            QFile f(file);
            QVERIFY(f.open(QIODevice::WriteOnly) && f.write("text") == 4);
        }
        auto stopped = std::make_shared<CliRouteVerbTransport>(code.route, tmp.filePath("data"), [&](CliSendPreviewDialog&) -> std::optional<qt::CliSendOutcome> {
            qt::CliSendOutcome o;
            o.started = true;
            o.callNumber = 1;
            o.response.failure.kind = ai::FailureKind::Cancelled;
            o.stoppedWithReply = reply != Reply::None;
            if (saved) o.replyPath = file;
            return o;
        });
        Song other;
        ProofEPanel panel(*other.svc);
        QVERIFY(code.route->recordConsent(other.svc->info().id.str()).ok());
        panel.setTransport(stopped);
        panel.setSentence(kBand);
        QVERIFY(panel.prepareAiBrief());
        QVERIFY(!panel.confirmSend());
        const QString text = panel.statusText();
        QVERIFY2(text.contains("proof_e.send_cancelled"), qPrintable(text));
        QVERIFY2(text.startsWith(reply == Reply::None ? "The AI brief did not arrive (" : "The AI brief was not used ("), qPrintable(text));
        const QString end = saved ? lastWords(file) : reply == Reply::NotSaved ? QStringLiteral(" The reply could not be saved.") : QStringLiteral("It is not resent.");
        QVERIFY2(text.endsWith(end), qPrintable(text));
        QCOMPARE(panel.replyFolderButton()->isHidden(), !saved);
    }
}

MG_QTEST_MAIN(test_verb_reply_kept, TestVerbReplyKept)
#include "test_verb_reply_kept.moc"
