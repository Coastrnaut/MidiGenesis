// MG-4448: an answer of an AI action arrives and the song can't store it. It stays in the action's window with its text; "Store the
// answer" stores it later; closing the window or the studio tries once more and then asks. The person's way: Bass notes of bars 5-6,
// "Vary with AI", Create candidate with a connected Claude (a scripted MOCK behind the real chain). Another program makes the song
// file refuse the answer. No network, no spend.
#include "mg_test_main.h"
#include <QClipboard>
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSpinBox>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <optional>

#include "../core_standalone/session_mode_fixture.h"
#include "../support/mock_http_server.h"
#include "ai_answer_box.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "ai_song_flow.h"
#include "approval_inbox_panel.h"
#include "connect_claude_dialog.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "off_ui_thread.h"
#include "pianoroll_raster.h"  // LayeredRollWidget
#include "start_screen.h"
#include "studio_shell.h"

using namespace mg;
using namespace mg::gui;
using namespace mg::orch;
using mgtest::MockHttpServer;

namespace {

const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-mg4448-key-000000000000000");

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
    o.workspaceDir = d.filePath("vary.mgworkspace");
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

// Scripted MOCK Claude: every answer adds one Bass note inside bars 5-6. `arrives(n)` runs before answer n is handed over; the
// tests let it run on the window's thread (MG-4443: the request itself is on a worker), where the other program's connection lives.
class VaryMock : public ai::ModelProvider {
public:
    std::function<void(int)> arrives;
    std::atomic<int> calls{0};
    bool usable = true;  // false: the note lies outside the bars that were asked for, so the checks refuse it
    std::string words = "scripted mock answer", track = "Bass";
    std::optional<std::string> cutText;  // set: the reply is cut at the output limit and holds this
    std::string name() const override { return "scripted-claude-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        const int n = ++calls;
        NotePatch p;
        p.add = {NoteAdd{track, 40 + n, usable ? 4 * mgtest::kModeBar + mgtest::kModeBar / 2 : 0, mgtest::kModeBar / 4, 90}};
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = r.model;
        out.ok = true;
        out.text = roleResultDocument(words, {}, p).dump();
        out.stopReason = ai::StopReason::EndTurn;
        if (cutText) {
            out.text = *cutText;
            out.stopReason = ai::StopReason::MaxTokens;
        }
        out.usage.inputTokens = 500;
        out.usage.outputTokens = 80;
        out.usage.reported = true;
        if (arrives) arrives(n);
        return out;
    }
    void cancel() override {}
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

// Another program's connection to the song file.
class OtherProgram {
public:
    explicit OtherProgram(const QString& song) {
        db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4448_other"));
        db_.setDatabaseName(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)));
        open_ = db_.open();
    }
    ~OtherProgram() {
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("mg4448_other"));
    }
    bool run(const QString& sql) { return open_ && QSqlQuery(db_).exec(sql); }

private:
    QSqlDatabase db_;
    bool open_ = false;
};

// Answers the question about the unstored answer when it comes, and counts it.
class Answerer : public QObject {
public:
    explicit Answerer(std::function<void(QMessageBox*)> act) : act_(std::move(act)) {
        connect(&t_, &QTimer::timeout, this, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || box == seen_) return;
            seen_ = box;
            ++asked;
            text = box->text();
            named = box->objectName();
            act_(box);
        });
        t_.start(20);
    }
    int asked = 0;
    QString text, named;

private:
    std::function<void(QMessageBox*)> act_;
    QPointer<QMessageBox> seen_;
    QTimer t_;
};

void press(QMessageBox* box, const QString& text) {
    for (auto* b : box->buttons())
        if (b->text() == text) {
            b->click();
            return;
        }
    box->reject();
}

QStringList filesIn(const QString& dir) {
    QStringList out;
    for (QDirIterator it(dir, QDir::Files, QDirIterator::Subdirectories); it.hasNext();) out << it.next();
    out.sort();
    return out;
}

}  // namespace

class TestUnstoredActionAnswer : public QObject {
    Q_OBJECT
private slots:
    void init();
    void cleanup();
    void onlyAnswerStaysAndIsStoredLater();
    void refusedAnswerStaysToo();
    void cutReplyShowsItsOwnText();
    void replyWithoutTextSaysSo();
    void refusedAnswerEndNotRecorded();
    void thirdOfThreeStaysAndJoins();
    void noNewRequestMeanwhile();
    void noOtherFile();
    void keyLikeTextIsNotWritten_data();
    void keyLikeTextIsNotWritten();
    void anotherSongMeanwhile();
    void closingTheWindowAsks();
    void closingTheWindowStoresFirst();
    void endOfTheWindowsSession_data();
    void endOfTheWindowsSession();
    void closingTheStudioAsks();
    void closingAsksActionBeforePlan();

private:
    void openVary(int count);
    void askWhileFull(int count, int from);  // from answer `from` on the song takes no answer
    bool full() { return other_->run(QStringLiteral("CREATE TRIGGER full BEFORE INSERT ON events WHEN NEW.kind IN ('candidate.stored', '%1') "
                                                    "BEGIN SELECT RAISE(ABORT, 'no space left'); END").arg(QString::fromUtf8(kRefusedAnswerEvent))); }
    // The answer can be stored, the record of the action's end can't.
    bool noEnd() { return other_->run(QStringLiteral("CREATE TRIGGER full BEFORE INSERT ON events WHEN NEW.kind = '%1' "
                                                     "BEGIN SELECT RAISE(ABORT, 'no space left'); END").arg(QString::fromUtf8(kContextResultEvent))); }
    bool roomAgain() { return other_->run(QStringLiteral("DROP TRIGGER full")); }
    std::string head() const { return song_->snapshot("main").value().revision.id.str(); }
    QPushButton* button(const char* name) const { return dlg_->findChild<QPushButton*>(QString::fromUtf8(name)); }
    QString answerText() const { return dlg_->findChild<QPlainTextEdit*>("contextActionAnswer")->toPlainText(); }
    std::size_t waiting() const {
        SessionService sessions(song_->store());
        const auto inbox = buildApprovalInbox(*song_, sessions);
        std::size_t n = 0;
        if (inbox.ok())
            for (const auto& i : inbox.value().items) n += i.kind == InboxItemKind::Patch ? 1 : 0;
        return n;
    }

    QStringList filesHolding(const QByteArray& text) const {
        QStringList found;
        for (const QString& f : filesIn(dir_->path())) {
            QFile file(f);
            if (file.open(QIODevice::ReadOnly) && file.readAll().contains(text)) found << QFileInfo(f).fileName();
        }
        return found;
    }

    std::unique_ptr<QTemporaryDir> dir_;
    std::unique_ptr<MockHttpServer> noLocal_;  // MOCK loopback port without a model server
    std::shared_ptr<VaryMock> model_;
    std::unique_ptr<MainWindow> w_;
    std::unique_ptr<OtherProgram> other_;
    ws::WorkspaceService* song_ = nullptr;
    QPointer<ContextActionDialog> dlg_;
};

void TestUnstoredActionAnswer::init() {
    dir_ = std::make_unique<QTemporaryDir>();
    noLocal_ = std::make_unique<MockHttpServer>();
    noLocal_->status = 404;
    noLocal_->reason = "Not Found";
    noLocal_->body = "{}";
    model_ = std::make_shared<VaryMock>();
}

void TestUnstoredActionAnswer::cleanup() {
    other_.reset();  // frees the song file before the window closes
    w_.reset();
    song_ = nullptr;
    dlg_ = nullptr;
}

void TestUnstoredActionAnswer::openVary(int count) {
    const auto options = opts(*dir_, std::make_shared<MemoryStore>());
    w_ = std::make_unique<MainWindow>(options);
    StudioAiConnection* conn = findStudioAiConnection(w_.get());
    QVERIFY(conn);
    conn->setLocalLookAsk([] { return true; });  // MG-2576: the person allows the look for a local model
    conn->setDetectPorts({static_cast<int>(noLocal_->server.serverPort())});
    conn->setModelsPortFactory([] { return std::make_shared<MockModels>(); });
    w_->providerFactory().setAdapterBuilder(
        [m = model_](const qt::AdapterSpec&) -> std::unique_ptr<ai::ModelProvider> { return std::make_unique<Forwarder>(m); });
    w_->show();
    QVERIFY(QTest::qWaitForWindowExposed(w_.get()));
    w_->document()->setComposition(mgtest::modeSong(), QStringLiteral("seed"));
    QString why;
    QVERIFY2(w_->document()->flushAutosave(&why), qPrintable(why));
    song_ = w_->document()->workspaceService();
    QVERIFY(song_);
    other_ = std::make_unique<OtherProgram>(options.workspaceDir);

    StartScreenDialog* start = w_->studioShell()->openStartScreen();
    QVERIFY(start);
    start->composeAiButton()->click();
    auto* connect = waitForChild<ConnectClaudeDialog>(w_.get());
    QVERIFY(connect);
    connect->findChild<QLineEdit*>("connectClaudeKey")->setText(kFakeKey);
    connect->startConnect();
    QTRY_VERIFY_WITH_TIMEOUT(!start->isVisible(), 10000);

    auto* acts = w_->findChild<ContextAiActions*>("contextAiActions");
    QVERIFY(acts && acts->providerAvailable());
    const Composition score = song_->snapshot("main").value().envelope.score;
    std::vector<StableId> bass;
    for (const auto& t : score.tracks)
        if (t.name == "Bass")
            for (const auto& n : t.notes)
                if (n.start >= 4 * mgtest::kModeBar && n.start < 6 * mgtest::kModeBar) bass.push_back(n.id);
    QVERIFY(!bass.empty() && w_->studioShell()->selection().setNotes(bass));
    dlg_ = acts->openAction(w_->studioShell()->layeredRoll(), ContextActionKind::Vary, ContextTargetKind::Selection);
    QVERIFY(dlg_);
    dlg_->routeBox()->setCurrentIndex(1);  // the connected model
    dlg_->countBox()->setValue(count);
    dlg_->wordsBox()->setPlainText(QStringLiteral("a busier bass"));
    QVERIFY2(dlg_->createButton()->isEnabled(), qPrintable(dlg_->statusText()));
}

void TestUnstoredActionAnswer::askWhileFull(int count, int from) {
    openVary(count);
    if (QTest::currentTestFailed()) return;
    bool planted = false;
    model_->arrives = onThreadOf(w_.get(), std::function<void(int)>([&](int n) {
        if (n == from) planted = full();
    }));
    dlg_->createButton()->click();
    model_->arrives = nullptr;
    QVERIFY(planted);
    QCOMPARE(model_->calls.load(), from);
    QVERIFY(dlg_ && dlg_->isVisible() && dlg_->answerWaits());
}

void TestUnstoredActionAnswer::onlyAnswerStaysAndIsStoredLater() {
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    const std::string before = head();
    const QString said = dlg_->statusText();
    QVERIFY2(said.startsWith("1 request was sent to the AI and may be charged. The AI's answer arrived but is not stored in the song: ") && said.contains("no space left") &&
                 said.endsWith("It is only in this window. Store the answer tries again; nothing is sent again."), qPrintable(said));
    QVERIFY2(answerText().contains("scripted mock answer"), qPrintable(answerText()));
    QCOMPARE(waiting(), std::size_t(0));
    button("contextActionCopyAnswer")->click();
    QCOMPARE(QGuiApplication::clipboard()->text(), answerText());

    button("contextActionStoreAnswer")->click();  // still no space
    QVERIFY2(dlg_->statusText().startsWith("Still not stored: ") && dlg_->statusText().endsWith("The answer stays in this window."),
             qPrintable(dlg_->statusText()));
    QVERIFY(dlg_->answerWaits() && button("contextActionStoreAnswer")->isVisible());

    QVERIFY(roomAgain());
    button("contextActionStoreAnswer")->click();
    QCOMPARE(dlg_->statusText(), QStringLiteral("The answer is stored; it waits in Approvals. The song has not changed."));
    QVERIFY(!dlg_->answerWaits() && !button("contextActionStoreAnswer")->isVisible());
    QCOMPARE(waiting(), std::size_t(1));
    QCOMPARE(model_->calls.load(), 1);
    QCOMPARE(head(), before);
    QVERIFY(button("contextActionOpenApprovals")->isEnabled() && button("contextActionRefresh")->isEnabled());
}

void TestUnstoredActionAnswer::refusedAnswerStaysToo() {
    model_->usable = false;
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    QVERIFY(!answerText().isEmpty());
    QVERIFY(roomAgain());
    button("contextActionStoreAnswer")->click();
    QCOMPARE(dlg_->statusText(), QStringLiteral("The answer is stored under Refused AI answers in AI activity. The song has not changed."));
    QCOMPARE(refusedAnswers(song_->store()).value().answers.size(), std::size_t(1));
    QCOMPARE(waiting(), std::size_t(0));
    QCOMPARE(model_->calls.load(), 1);
    QVERIFY2(!w_->statusText().contains("Approvals"), qPrintable(w_->statusText()));  // no candidate waits there
}

// Paid words that no check could read: the person sees and copies them, not our sentence about them.
void TestUnstoredActionAnswer::cutReplyShowsItsOwnText() {
    model_->cutText = "{\"summary\":\"a paid beginning";
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(answerText(), QStringLiteral("{\"summary\":\"a paid beginning"));
    button("contextActionCopyAnswer")->click();
    QCOMPARE(QGuiApplication::clipboard()->text(), answerText());
    dlg_->setFileChooser([this] { return dir_->filePath("mine.txt"); });
    button("contextActionSaveAnswer")->click();
    QCOMPARE(filesHolding("a paid beginning"), QStringList{QStringLiteral("mine.txt")});
    const auto* note = dlg_->findChild<QLabel*>("contextActionAnswerNote");
    QVERIFY2(note->isVisible() && note->text().contains("The song stores only this reason"), qPrintable(note->text()));
    QVERIFY(roomAgain());
    QVERIFY(dlg_->storeAnswer());
    QCOMPARE(refusedAnswers(song_->store()).value().answers.size(), std::size_t(1));
    QCOMPARE(filesHolding("a paid beginning"), QStringList{QStringLiteral("mine.txt")});  // the song has the reason only
}

void TestUnstoredActionAnswer::replyWithoutTextSaysSo() {
    model_->cutText = std::string();
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    QVERIFY(!button("contextActionCopyAnswer")->isVisible() && !button("contextActionSaveAnswer")->isVisible());
    QVERIFY(button("contextActionStoreAnswer")->isVisible() && !dlg_->findChild<QPlainTextEdit*>("contextActionAnswer")->isVisible());
    const auto* note = dlg_->findChild<QLabel*>("contextActionAnswerNote");
    QVERIFY2(note->isVisible() && note->text().startsWith("The reply has no text to show. Only the reason can be stored: "), qPrintable(note->text()));
}

void TestUnstoredActionAnswer::refusedAnswerEndNotRecorded() {
    model_->usable = false;
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    QVERIFY(roomAgain() && noEnd());
    button("contextActionStoreAnswer")->click();
    QVERIFY2(dlg_->statusText().contains("but the end of the action isn't recorded yet: "), qPrintable(dlg_->statusText()));
    QCOMPARE(refusedAnswers(song_->store()).value().answers.size(), std::size_t(1));
    QVERIFY(roomAgain());
    button("contextActionOpenApprovals")->click();
    SessionService sessions(song_->store());
    const auto actions = ContextActionService(*song_, sessions).list();
    QVERIFY(actions.ok() && actions.value().size() == 1);
    QVERIFY2(actions.value().front().state == ContextActionState::Refused && actions.value().front().refused == 1,
             actions.value().front().stateText().c_str());
    QCOMPARE(refusedAnswers(song_->store()).value().answers.size(), std::size_t(1));  // not stored twice
    QCOMPARE(model_->calls.load(), 1);
}

void TestUnstoredActionAnswer::thirdOfThreeStaysAndJoins() {
    askWhileFull(3, 3);
    if (QTest::currentTestFailed()) return;
    const QString said = dlg_->statusText();
    QVERIFY2(said.contains("2 of 3 alternatives stored") && said.contains("1 more answer arrived but could not be stored: ") &&
                 said.contains("It is only in this window."), qPrintable(said));
    QCOMPARE(waiting(), std::size_t(2));
    button("contextActionOpenApprovals")->click();  // the two are there; the third still waits here
    QVERIFY(dlg_ && dlg_->answerWaits());
    QVERIFY(roomAgain());
    button("contextActionStoreAnswer")->click();
    QCOMPARE(waiting(), std::size_t(3));
    QCOMPARE(model_->calls.load(), 3);
}

void TestUnstoredActionAnswer::noNewRequestMeanwhile() {
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    const QString said = dlg_->statusText();
    const auto off = [this] { return !dlg_->createButton()->isEnabled() && !button("contextActionRefresh")->isEnabled(); };
    QVERIFY(off());
    dlg_->createButton()->click();
    dlg_->countBox()->setValue(2);
    dlg_->wordsBox()->setPlainText(QStringLiteral("other words"));
    QVERIFY(!dlg_->refreshPreview() && !dlg_->createCandidates());
    QVERIFY(off());
    QCOMPARE(dlg_->statusText(), said);
    QCOMPARE(model_->calls.load(), 1);
    QVERIFY(roomAgain());
    button("contextActionStoreAnswer")->click();
    button("contextActionRefresh")->click();
    QVERIFY2(dlg_->createButton()->isEnabled(), qPrintable(dlg_->statusText()));  // a new request can be made again
}

// The studio writes the answer nowhere by itself; the person's own press writes one file, and the answer still waits.
void TestUnstoredActionAnswer::noOtherFile() {
    openVary(1);
    if (QTest::currentTestFailed()) return;
    model_->arrives = onThreadOf(w_.get(), std::function<void(int)>([&](int) { (void)full(); }));
    dlg_->createButton()->click();
    QVERIFY(dlg_ && dlg_->answerWaits());
    const auto holding = [this] { return filesHolding("scripted mock answer"); };
    QCOMPARE(holding(), QStringList());
    dlg_->setFileChooser([this] { return dir_->filePath("mine.txt"); });
    button("contextActionSaveAnswer")->click();
    QCOMPARE(holding(), QStringList{QStringLiteral("mine.txt")});
    QVERIFY2(dlg_->statusText().endsWith("still not stored in the song."), qPrintable(dlg_->statusText()));
    Answerer person([](QMessageBox* box) { press(box, QStringLiteral("Go back")); });
    dlg_->close();
    QCOMPARE(person.asked, 1);  // a file is not the song
    QVERIFY(dlg_ && dlg_->isVisible());
}

// The song keeps the notes and our own words for a refusal, never the answer's words: something like a key in them reaches no file,
// also not by the one try at the end of a Windows session, which is this same storeAnswer().
void TestUnstoredActionAnswer::keyLikeTextIsNotWritten_data() {
    QTest::addColumn<bool>("usable");
    QTest::newRow("in the words of a usable answer") << true;
    QTest::newRow("as the track of a refused answer") << false;
}

void TestUnstoredActionAnswer::keyLikeTextIsNotWritten() {
    QFETCH(bool, usable);
    const std::string key = std::string("sk-") + "ant-api03-" + "NotARealKeyOnlyForThisTest0123456789";
    if (usable) model_->words = "made with " + key;
    else model_->track = key;
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    QVERIFY(roomAgain());
    QVERIFY(dlg_->storeAnswer());
    QCOMPARE(waiting(), std::size_t(usable ? 1 : 0));
    QCOMPARE(refusedAnswers(song_->store()).value().answers.size(), std::size_t(usable ? 0 : 1));
    QCOMPARE(filesHolding(QByteArray::fromStdString(key)), QStringList());
}

// A project file opened meanwhile becomes a new version of this song folder, and another song folder is refused in this window. The
// answer goes to the version it was asked for; the notes shown now don't change and no other folder gets it.
void TestUnstoredActionAnswer::anotherSongMeanwhile() {
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    const std::string asked = head();
    QVERIFY(roomAgain());
    Composition other = w_->document()->comp();
    Track more;
    more.id = other.allocateId();
    more.name = "Another part";
    more.role = TrackRole::Bass;
    other.tracks.push_back(more);
    const QString file = dir_->filePath("other.mgproj"), folder = dir_->filePath("other-song");
    QVERIFY(saveProject(file.toStdString(), other).ok());
    QVERIFY(w_->openProject(file).ok());
    const auto refused = w_->openSongWorkspace(folder, "Other");
    QVERIFY(!refused.ok());
    QCOMPARE(QString::fromStdString(refused.error().code), QStringLiteral("doc.ws.attached"));
    QVERIFY(!QDir(folder).exists());
    QCOMPARE(w_->document()->workspaceService(), song_);
    const std::string now = head();
    QVERIFY(now != asked);

    QVERIFY(dlg_ && dlg_->answerWaits());
    button("contextActionStoreAnswer")->click();
    QCOMPARE(head(), now);
    QCOMPARE(w_->document()->comp().tracks.size(), other.tracks.size());
    SessionService sessions(song_->store());
    const auto inbox = buildApprovalInbox(*song_, sessions);
    QVERIFY(inbox.ok());
    int found = 0;
    for (const auto& i : inbox.value().items) {
        if (i.kind != InboxItemKind::Patch) continue;
        ++found;
        QVERIFY(i.stale);
        const auto made = loadCandidate(*song_, i.candidate);
        QVERIFY(made.ok());
        QCOMPARE(made.value().record.baseRevision.str(), asked);
        QCOMPARE(made.value().envelope.score.tracks.size(), other.tracks.size() - 1);
    }
    QCOMPARE(found, 1);
    QCOMPARE(model_->calls.load(), 1);
}

void TestUnstoredActionAnswer::closingTheWindowAsks() {
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    {  // Escape, Enter and the button all go back
        int turn = 0;
        Answerer person([&turn](QMessageBox* box) {
            if (turn == 0) QTest::keyClick(box, Qt::Key_Escape);
            else if (turn == 1) QTest::keyClick(box, Qt::Key_Return);
            else press(box, QStringLiteral("Go back"));
        });
        for (; turn < 3; ++turn) {
            button("contextActionClose")->click();
            QCOMPARE(person.asked, turn + 1);
            QCOMPARE(person.named, QStringLiteral("actionAnswerDropBox"));
            QVERIFY2(person.text.contains("If you close now, it is lost."), qPrintable(person.text));
            QVERIFY(dlg_ && dlg_->isVisible() && dlg_->answerWaits());
        }
    }
    Answerer person([](QMessageBox* box) { press(box, QStringLiteral("Discard the answer")); });
    button("contextActionClose")->click();
    QCOMPARE(person.asked, 1);
    QTRY_VERIFY(!dlg_);
    QCOMPARE(waiting(), std::size_t(0));
    QCOMPARE(model_->calls.load(), 1);
}

void TestUnstoredActionAnswer::closingTheWindowStoresFirst() {
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    QVERIFY(roomAgain());
    Answerer person([](QMessageBox* box) { press(box, QStringLiteral("Go back")); });
    button("contextActionClose")->click();
    QTRY_VERIFY(!dlg_);
    QCOMPARE(person.asked, 0);
    QCOMPARE(waiting(), std::size_t(1));
    QVERIFY2(w_->statusText().contains("wait in Approvals"), qPrintable(w_->statusText()));
    QCOMPARE(model_->calls.load(), 1);
}

// Windows ends its session: one try, no question, also when the song still can't be written.
void TestUnstoredActionAnswer::endOfTheWindowsSession_data() {
    QTest::addColumn<bool>("free");
    QTest::newRow("the song can be written") << true;
    QTest::newRow("the song can't be written") << false;
}

void TestUnstoredActionAnswer::endOfTheWindowsSession() {
    QFETCH(bool, free);
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    if (free) QVERIFY(roomAgain());
    Answerer person([](QMessageBox* box) { press(box, QStringLiteral("Go back")); });
    alignas(16) static char notUsed[256] = {};  // the window doesn't look at the session manager, which only Qt can make
    emit qApp->commitDataRequest(reinterpret_cast<QSessionManager&>(notUsed));
    QVERIFY(w_->close());
    QCOMPARE(person.asked, 0);
    const auto options = opts(*dir_, std::make_shared<MemoryStore>());
    other_.reset();
    w_.reset();
    w_ = std::make_unique<MainWindow>(options);
    song_ = w_->document()->workspaceService();
    QVERIFY(song_);
    QCOMPARE(waiting(), std::size_t(free ? 1 : 0));
    QCOMPARE(model_->calls.load(), 1);
}

void TestUnstoredActionAnswer::closingTheStudioAsks() {
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    Answerer person([](QMessageBox* box) { press(box, QStringLiteral("Go back")); });
    QVERIFY(!w_->close());
    QCOMPARE(person.asked, 1);
    QCOMPARE(person.named, QStringLiteral("actionAnswerDropBox"));
    QVERIFY(w_->isVisible() && dlg_ && dlg_->answerWaits());
    QCOMPARE(w_->statusText(), QStringLiteral("Not closed: an AI answer isn't saved in the song."));
    // The song can be written again: the studio stores the answer and closes without a question. It is there on reopening.
    QVERIFY(roomAgain());
    QVERIFY(w_->close());
    QCOMPARE(person.asked, 1);
    const auto options = opts(*dir_, std::make_shared<MemoryStore>());
    other_.reset();
    w_.reset();
    w_ = std::make_unique<MainWindow>(options);
    song_ = w_->document()->workspaceService();
    QVERIFY(song_);
    QCOMPARE(waiting(), std::size_t(1));
    QCOMPARE(model_->calls.load(), 1);
}

// MG-5292: the answer of the action is asked about first, then a plan's answer that the song could not store either.
void TestUnstoredActionAnswer::closingAsksActionBeforePlan() {
    askWhileFull(1, 1);
    if (QTest::currentTestFailed()) return;
    w_->document()->saveTracker()->clearFailure();
    QVERIFY(other_->run(QStringLiteral("CREATE TRIGGER noplan BEFORE INSERT ON events WHEN NEW.kind = '%1' BEGIN SELECT RAISE(ABORT, 'no space left'); END")
                            .arg(QString::fromUtf8(kLlmPlanResultEvent))));
    (void)w_->composeWithAi();
    ai::StructuredResponse words;
    words.text = "Which key do you want?";
    words.stopReason = ai::StopReason::EndTurn;
    auto planner = std::make_shared<ai::ScriptedModelProvider>("scripted-planner", ai::claudeCapabilities(), std::vector{words, words});
    AiSongFlow* flow = w_->studioShell()->aiSongFlow();
    flow->setProviderSource([planner] { return AiSongFlow::Connection{planner, {}, {}}; });
    flow->setBriefSource([] {
        composer::SongBrief b;
        b.prompt = "A warm evening song.";
        return b;
    });
    QVERIFY2(flow->askForPlan(), qPrintable(flow->statusText()));
    flow->waitForIdle();
    QTRY_VERIFY_WITH_TIMEOUT(!flow->isBusy(), 60000);
    QCoreApplication::processEvents();
    auto* panel = w_->findChild<AiSongFlowPanel*>();
    auto* box = panel ? panel->findChild<AiAnswerBox*>() : nullptr;
    QVERIFY2(box && box->hasAnswer(), qPrintable(flow->statusText()));
    {
        Answerer person([](QMessageBox* q) { press(q, QStringLiteral("Go back")); });
        QVERIFY(!w_->close());
        QCOMPARE(person.asked, 1);
        QCOMPARE(person.named, QStringLiteral("actionAnswerDropBox"));
        QVERIFY(roomAgain());  // the action's answer can be stored now, the plan's can't
        QVERIFY(!w_->close());
        QCOMPARE(person.asked, 2);
        QCOMPARE(person.named, QStringLiteral("aiAnswerDropBox"));
        QCOMPARE(w_->statusText(), QStringLiteral("Not closed: an answer of the AI is only in this window."));
        QVERIFY(box->hasAnswer());
    }
    Answerer person([](QMessageBox* q) { press(q, QStringLiteral("Discard the answer")); });
    QVERIFY(w_->close());
    QCOMPARE(person.asked, 1);
}

MG_QTEST_MAIN(test_unstored_action_answer, TestUnstoredActionAnswer)
#include "test_unstored_action_answer.moc"
