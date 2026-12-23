// MG-3939: a reply of the AI was paid for, so the AI verbs panel never drops one that cannot be used. Every AI here is a
// stand-in (a scripted provider behind the Claude API route, the fake claude program behind the Claude Code route, or a stub);
// nothing is sent. Rows: three failures (the check refuses the reply, the candidate cannot be stored, Apply is refused because a
// lock was set meanwhile) on both routes: the text equals the reply, the message names the reason and the file, one request, the
// song and its locks unchanged; a failed call that brought text; an unreadable reply; a reply that no file holds in full is
// asked about before the next send and before the window for a new song and the main window close; delete; the portable archive.
#include "mg_test_main.h"
#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTemporaryDir>
#include <QtTest>

#include <fstream>
#include <memory>
#include <optional>
#include <sstream>

#include "accessible_naming.h"
#include "ai_answer_box.h"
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
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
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
};

// The Claude Code route over the fake program, which replays `reply`.
struct Cli {
    std::shared_ptr<qt::CliStudioRoute> route;
    std::shared_ptr<VerbTransport> transport;
    QString lines;
    bool ok = false;
    bool setReply(const std::string& reply) const {  // what the program answers from now on
        std::string quoted = Json(reply).dump();
        quoted = quoted.substr(1, quoted.size() - 2);
        const QByteArray text = QByteArray::fromStdString(replaceAll(cli::readAll(cli::fixture("success.jsonl")).toStdString(), "Fake plan text for tests.", quoted));
        QFile f(lines);
        return f.open(QIODevice::WriteOnly | QIODevice::Truncate) && f.write(text) == text.size();
    }
    Cli(const QTemporaryDir& tmp, ws::WorkspaceService& svc, const std::string& reply) : lines(tmp.filePath("reply.jsonl")) {
        if (!setReply(reply)) return;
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
const QString kOnlyHere = QStringLiteral("This answer is only in this window. If the window closes, the program stops or the power fails, it is lost. Save it as a file to keep it.");
const QString kLost = QStringLiteral("This answer was paid for and is only in this window. If you go on, it is lost.");
// MG-4260 FR-010: whether any file below `folder` holds `part`.
bool inAnyFile(const QString& folder, const std::string& part) {
    for (QDirIterator it(folder, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories); it.hasNext();)
        if (cli::readAll(it.next()).contains(QByteArray::fromStdString(part))) return true;
    return false;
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
    void archiveHoldsNoReply();
    void briefReplyIsNamed_data();
    void briefReplyIsNamed();
    void unsavedBriefReply();
    void stoppedCodeSendKeepsThePlace();
    void unusedBriefReplyIsOffered();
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

    // The place: the file of Claude Code holds the reply byte for byte; the Claude API stores nothing by itself (MG-4260).
    const QString file = panel.keptReplyFile();
    QString place = kOnlyHere;
    if (claudeCode) {
        QVERIFY2(QFileInfo::exists(file), qPrintable(file));
        QCOMPARE(cli::readAll(file).toStdString(), reply);
        place = QStringLiteral("The full reply is saved in %1. You can show or copy it below.").arg(shown(file));
    } else {
        QVERIFY2(file.isEmpty(), qPrintable(file));
        QVERIFY(!inAnyFile(api->folder, reply));
    }
    QVERIFY2(panel.statusText().endsWith(place), qPrintable(panel.statusText()));
    QCOMPARE(child<QLabel>(panel, "aiVerbReplyPlace")->text(), place);

    // The text: shown and copied in full, by keyboard.
    auto* show = child<QPushButton>(panel, "aiVerbReplyShow");
    auto* copy = child<QPushButton>(panel, "aiVerbReplyCopy");
    auto* text = child<QPlainTextEdit>(panel, "aiVerbReplyText");
    QVERIFY(show->isVisible() && copy->isVisible() && child<QPushButton>(panel, "aiVerbReplyDelete")->isVisible());
    QVERIFY(text->isVisible());  // MG-4260 FR-007: shown beside the reason at once
    for (auto* b : {show, copy, child<QPushButton>(panel, "aiVerbReplyDelete")}) QVERIFY(b->focusPolicy() & Qt::TabFocus);
    QTest::keyClick(show, Qt::Key_Space);
    QVERIFY(text->isHidden());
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
    QVERIFY(person.asked.isEmpty());  // Prepare loses nothing
    QCOMPARE(panel.mayLoseReply(), claudeCode);  // Claude Code: a file holds all of it; Claude API: asked, and the person says No
    QCOMPARE(person.asked, claudeCode ? QStringList{} : QStringList{kLost});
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
    QVERIFY2(panel.statusText().endsWith(kOnlyHere), qPrintable(panel.statusText()));
    QVERIFY(panel.keptReplyFile().isEmpty() && !inAnyFile(tmp.path(), "half of a reply"));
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
    QVERIFY2(panel.statusText().startsWith(QStringLiteral("The reply could not be read; it cannot be applied. ") + kOnlyHere), qPrintable(panel.statusText()));
    QVERIFY(!inAnyFile(tmp.path(), reply));
    QCOMPARE(panel.keptReplyText().toStdString(), reply);
    QCOMPARE(dumpOf(*s.svc), before);
}

void TestVerbReplyKept::privatePartsAreOnlyInTheWindow() {
    QTemporaryDir tmp;
    Song s;
    const std::string reply = sectionReply(*s.svc, "section_unknown_target.txt") + "\nwrite to someone@example.com\n";
    const std::string plain = sectionReply(*s.svc, "section_unknown_target.txt");
    Api api(tmp.filePath("api"), {answer(reply), answer(plain)});
    Person person;
    AiVerbPanel panel(*s.svc, "main");
    person.answers(panel);
    panel.setTransport(api.transport);
    panel.show();
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    QCOMPARE(panel.keptReplyText().toStdString(), reply);
    QVERIFY(panel.keptReplyFile().isEmpty() && !inAnyFile(tmp.path(), "someone@example.com"));
    QCOMPARE(panel.keptReplyPlace(), kOnlyHere);
    QVERIFY(!panel.mayLoseReply());
    QCOMPARE(person.asked.size(), 1);

    // MG-4260: before a file is written the panel says that private parts will be in it. Planted fault: the label is not filled.
    const QString warned = QStringLiteral("This answer holds private parts (e-mail addresses: 1). A file that you save will hold them too.");
    auto* privateParts = child<QLabel>(panel, "aiAnswerPrivate");
    QVERIFY(privateParts && privateParts->isVisible());
    QCOMPARE(privateParts->text(), warned);
    const QString file = tmp.filePath("by-hand.txt");
    QString saidBefore;
    panel.answerBox()->setSavePathRunner([&](const QString&) {
        saidBefore = QFileInfo::exists(file) ? QString() : privateParts->text();
        return file;
    });
    child<QPushButton>(panel, "aiAnswerSave")->click();
    QCOMPARE(saidBefore, warned);
    QCOMPARE(cli::readAll(file).toStdString(), reply);  // whole, private parts too, as announced
    // A reply without private parts says that none were found.
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    QCOMPARE(privateParts->text(), QStringLiteral("No e-mail address, file path or key was found in this answer."));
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
    QVERIFY2(panel.statusText().endsWith(kOnlyHere), qPrintable(panel.statusText()));
    QVERIFY(prepareSection(panel, *s.svc));
    QVERIFY(person.asked.isEmpty());  // Prepare loses nothing
    QVERIFY(!panel.confirmSend());
    QCOMPARE(person.asked, QStringList{kLost});
    QCOMPARE(api.provider->calls(), 1);
    QCOMPARE(panel.keptReplyText().toStdString(), bad);
    person.yes = true;
    QVERIFY(sendAndWait(panel));
    QCOMPARE(api.provider->calls(), 2);
    QVERIFY(!panel.hasKeptReply());  // the new reply can be used
    QVERIFY(panel.preview()->applyEnabled());
    QVERIFY(child<QPushButton>(panel, "aiVerbReplyShow")->isHidden());
}

void TestVerbReplyKept::savedReplyAsksNothing() {
    QTemporaryDir tmp;
    Song s;
    const std::string first = sectionReply(*s.svc, "section_unknown_target.txt"), second = sectionReply(*s.svc, "section_context_mismatch.txt");
    Cli code(tmp, *s.svc, first);  // Claude Code: its route saves every reply
    QVERIFY(code.ok);
    Person person;
    AiVerbPanel panel(*s.svc, "main");
    person.answers(panel);
    panel.setTransport(code.transport);
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    QVERIFY(code.setReply(second));
    const QString firstFile = panel.keptReplyFile();
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    QVERIFY(person.asked.isEmpty());
    QCOMPARE(panel.keptReplyText().toStdString(), second);
    QVERIFY(panel.keptReplyFile() != firstFile);
    QCOMPARE(cli::readAll(firstFile).toStdString(), first);
    // The file was removed by someone else: the window holds the only copy again.
    QVERIFY(QFile::remove(panel.keptReplyFile()));
    QVERIFY(!panel.mayLoseReply());
    QCOMPARE(person.asked.size(), 1);

    // MG-4260, Claude API: only the file that the person saved counts, and only while it is there.
    Api api(tmp.filePath("api"), {answer(first), answer(second)});
    Person apiPerson;
    AiVerbPanel apiPanel(*s.svc, "main");
    apiPerson.answers(apiPanel);
    apiPanel.setTransport(api.transport);
    QVERIFY(prepareSection(apiPanel, *s.svc) && sendAndWait(apiPanel));
    const QString byHand = tmp.filePath("by-hand.txt");
    apiPanel.answerBox()->setSavePathRunner([&](const QString&) { return byHand; });
    QVERIFY(apiPanel.answerBox()->save());
    QVERIFY(apiPanel.mayLoseReply());
    QVERIFY(prepareSection(apiPanel, *s.svc) && sendAndWait(apiPanel));
    QVERIFY(apiPerson.asked.isEmpty());
    QCOMPARE(api.provider->calls(), 2);
    QCOMPARE(cli::readAll(byHand).toStdString(), first);
    QVERIFY(apiPanel.answerBox()->save());  // the second reply, in its turn
    QVERIFY(QFile::remove(byHand));
    QVERIFY(!apiPanel.mayLoseReply());
    QCOMPARE(apiPerson.asked, QStringList{kLost});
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

void TestVerbReplyKept::deleteTheReply() {
    QTemporaryDir tmp;
    Song s;
    const std::string reply = sectionReply(*s.svc, "section_unknown_target.txt");
    Cli code(tmp, *s.svc, reply);
    QVERIFY(code.ok);
    Person person;
    AiVerbPanel panel(*s.svc, "main");
    person.answers(panel);
    panel.setTransport(code.transport);
    panel.show();
    QVERIFY(prepareSection(panel, *s.svc) && sendAndWait(panel));
    const QString file = panel.keptReplyFile();  // <record folder>/replies/call-N.txt
    const QString record = QFileInfo(QFileInfo(file).absolutePath()).absolutePath() + "/calls.jsonl";
    const QByteArray calls = cli::readAll(record);
    QVERIFY2(!calls.isEmpty(), qPrintable(record));
    const std::string before = dumpOf(*s.svc);
    auto* remove = child<QPushButton>(panel, "aiVerbReplyDelete");
    remove->click();  // No
    QCOMPARE(person.asked, QStringList{"Delete the text of this reply and its file? The song and the record of the call stay."});
    QVERIFY(panel.hasKeptReply() && QFileInfo::exists(file));
    // The file cannot be removed (a folder stands in its place): said, and both stay.
    person.yes = true;
    QVERIFY(QFile::rename(file, file + ".away") && QDir().mkpath(file + "/inside"));
    remove->click();
    QCOMPARE(panel.statusText(), QStringLiteral("The reply was not deleted: %1 cannot be removed.").arg(shown(file)));
    QVERIFY(panel.hasKeptReply());
    QVERIFY(QDir(file).removeRecursively() && QFile::rename(file + ".away", file));
    remove->click();
    QVERIFY(!panel.hasKeptReply() && !QFileInfo::exists(file) && remove->isHidden());
    QCOMPARE(cli::readAll(record), calls);
    QCOMPARE(dumpOf(*s.svc), before);

    // MG-4260, Claude API: there is no file to remove, so the question says that the reply is lost.
    Api api(tmp.filePath("api"), {answer(reply)});
    Person apiPerson;
    AiVerbPanel apiPanel(*s.svc, "main");
    apiPerson.answers(apiPanel);
    apiPanel.setTransport(api.transport);
    apiPanel.show();
    QVERIFY(prepareSection(apiPanel, *s.svc) && sendAndWait(apiPanel));
    const QString apiRecord = api.project(*s.svc) + "/calls.jsonl";
    const QByteArray apiCalls = cli::readAll(apiRecord);
    QCOMPARE(apiCalls.count('\n'), 2);
    auto* removeApi = child<QPushButton>(apiPanel, "aiVerbReplyDelete");
    removeApi->click();  // No
    QCOMPARE(apiPerson.asked, QStringList{kLost});
    QCOMPARE(apiPanel.keptReplyText().toStdString(), reply);
    apiPerson.yes = true;
    removeApi->click();
    QVERIFY(!apiPanel.hasKeptReply() && removeApi->isHidden());
    QCOMPARE(cli::readAll(apiRecord), apiCalls);
    QCOMPARE(dumpOf(*s.svc), before);
}

void TestVerbReplyKept::archiveHoldsNoReply() {
    QTemporaryDir tmp;
    StudioDocument doc;
    QVERIFY(doc.attachWorkspace(tmp.filePath("song")).ok());
    QVERIFY(importSong(*doc.workspaceService()));
    auto& svc = *doc.workspaceService();
    const std::string marker = "MARKER OF A REFUSED REPLY 3939";
    const std::string reply = sectionReply(svc, "section_unknown_target.txt") + "\n" + marker + "\n";
    {
        Api api(tmp.filePath("settings"), {answer(reply)});
        AiVerbPanel panel(svc, "main");
        panel.setTransport(api.transport);
        QVERIFY(prepareSection(panel, svc) && sendAndWait(panel));
        QVERIFY(panel.hasKeptReply() && panel.keptReplyFile().isEmpty());
        QVERIFY(!inAnyFile(api.folder, marker));  // MG-4260: the Claude API route stores no text
    }
    {
        Cli code(tmp, svc, reply);  // Claude Code: its file lies outside the song
        QVERIFY(code.ok);
        AiVerbPanel panel(svc, "main");
        panel.setTransport(code.transport);
        QVERIFY(prepareSection(panel, svc) && sendAndWait(panel));
        QVERIFY(panel.hasKeptReply());
        QVERIFY(cli::readAll(panel.keptReplyFile()).contains(marker.c_str()));
        QVERIFY(!QFileInfo(panel.keptReplyFile()).absoluteFilePath().startsWith(QDir(tmp.filePath("song")).absolutePath() + "/"));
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

// ---- MG-4046: the brief part names the saved reply ----

namespace {
const QString kBand = QStringLiteral("a funk song at 104 BPM with a slap bass and a long horn break");
const std::string kProse = "Sure! Here is a brief for your song: a tight groove at 104 BPM.\n";
QString lastWords(const QString& file) { return QStringLiteral(" The reply is saved in %1.").arg(shown(file)); }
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

    QStringList files;
    for (QDirIterator it(tmp.path(), {"*.txt"}, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) {
        const QString f = it.next();
        if (f.contains("/replies/")) files << f;
    }
    const QString text = panel->statusText();
    auto* box = panel->findChild<AiAnswerBox*>("proofEAnswerBox1");
    if (claudeCode) {
        QCOMPARE(files.size(), 1);
        QCOMPARE(cli::readAll(files[0]).toStdString(), kProse);
        QVERIFY2(text.startsWith("The AI brief was not used (brief.") && text.endsWith(lastWords(files[0])), qPrintable(text));
        QVERIFY(!button->isHidden() && button->isEnabled() && (button->focusPolicy() & Qt::TabFocus));
        QCOMPARE(button->accessibleName(), QStringLiteral("Open the folder of the saved reply"));
        QVERIFY(opened.isEmpty());  // only the person opens it
        QTest::keyClick(button, Qt::Key_Space);
        QCOMPARE(opened, QStringList{QFileInfo(files[0]).absolutePath()});
        QVERIFY(!box);
    } else {  // MG-4260: no file; the reply is offered in the window, and there is no folder to open
        QVERIFY2(files.isEmpty() && !inAnyFile(api->folder, kProse), qPrintable(files.join(' ')));
        QVERIFY2(text.startsWith("The AI brief was not used (brief.") && text.endsWith(' ' + kOnlyHere), qPrintable(text));
        QVERIFY(button->isHidden());
        QVERIFY(box);
        QCOMPARE(box->shownText().toStdString(), kProse);
    }

    // One request, the song as it was, and no path in the record of the run.
    QCOMPARE(panel->run()->sends, 1);
    if (api) QCOMPARE(api->provider->calls(), 1);
    QCOMPARE(dumpOf(*s.svc), before);
    const std::string record = orch::sentence::runRecord(*panel->run()).dump();
    QVERIFY2(record.find("replies") == std::string::npos, record.c_str());
}

void TestVerbReplyKept::unsavedBriefReply() {
    QTemporaryDir tmp;
    Song s;
    Api api(tmp.path(), {answer(kProse)});
    ProofEPanel panel(*s.svc);
    panel.setTransport(api.transport);
    panel.setSentence(kBand);
    QVERIFY(panel.prepareAiBrief());
    QVERIFY(!panel.confirmSend());
    const QString text = panel.statusText();
    QVERIFY2(text.startsWith("The AI brief was not used (") && text.endsWith(' ' + kOnlyHere), qPrintable(text));
    QVERIFY2(!text.contains("replies") && !text.contains(shown(tmp.path())), qPrintable(text));
    QVERIFY(panel.replyFolderButton()->isHidden());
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

// MG-4260: no file holds the unused reply of the brief part, so the panel offers it. The stand-in counts as paid; nothing real is
// called. Planted fault: noteUnusedReplies makes no box.
void TestVerbReplyKept::unusedBriefReplyIsOffered() {
    class PaidStub : public Stub {
    public:
        using Stub::Stub;
        bool isMock() const override { return false; }
    };
    QTemporaryDir tmp;
    Song s;
    auto stub = std::make_shared<PaidStub>(kProse);
    AiVerbPanel panel(*s.svc, "main");
    panel.setTransport(stub);
    ProofEPanel* brief = panel.proofE();
    brief->setSentence(kBand);
    QVERIFY(brief->prepareAiBrief());
    QVERIFY(!brief->confirmSend());
    auto* box = brief->findChild<AiAnswerBox*>("proofEAnswerBox1");
    QVERIFY2(box, qPrintable(brief->statusText()));
    QCOMPARE(box->shownText().toStdString(), kProse);
    QVERIFY2(brief->statusText().endsWith(kOnlyHere), qPrintable(brief->statusText()));
    int asked = 0;
    auto choice = AiAnswerBox::Choice::GoBack;
    box->setDropRunner([&] {
        ++asked;
        return choice;
    });
    QVERIFY(!panel.mayLoseReply());  // closing
    QCOMPARE(asked, 1);
    QVERIFY(brief->prepareAiBrief());
    QVERIFY(!brief->confirmSend());  // the next send
    QCOMPARE(asked, 2);
    QCOMPARE(stub->sends, 1);
    QCOMPARE(box->shownText().toStdString(), kProse);
    const QString file = tmp.filePath("brief.txt");
    box->setSavePathRunner([&](const QString&) { return file; });
    choice = AiAnswerBox::Choice::Save;
    QVERIFY(panel.mayLoseReply());
    QCOMPARE(asked, 3);
    QCOMPARE(cli::readAll(file).toStdString(), kProse);
    QVERIFY(panel.mayLoseReply());  // saved: no second question
    QCOMPARE(asked, 3);
}

MG_QTEST_MAIN(test_verb_reply_kept, TestVerbReplyKept)
#include "test_verb_reply_kept.moc"
