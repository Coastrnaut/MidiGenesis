// MG-4400: "Vary with AI" for three alternatives, and the song can't store the third answer. The person selects Bass notes of bars
// 5-6, opens Vary with AI and creates three alternatives with a connected Claude (a scripted MOCK behind the real chain).
//   - laterStoreFails: the song file refuses only the third answer. The first two are in Approvals at once, the window says so and
//     says that one more arrived, and the person approves one of them.
//   - handOverFails: another program locks the song file when the third answer arrives and keeps it. The window says that two answers
//     are stored but not listed; "Open approvals" says so again while the file is locked and lists them when it is free.
//   - endNotRecorded: the song file refuses only the record of the action's end. The three answers are in Approvals; the window says so
//     and that the end isn't recorded yet, and "Open approvals" opens. Once the file takes it, the end is recorded.
//   - onlyRefusedEndNotRecorded: the checks refuse all three answers and the song keeps them as refused. Then the song file refuses the
//     record of the action's end: the window gives the file's reason.
//   - refusedBeforeUnstored: the checks refuse the first answers and the song keeps them; then it can't store the last one. The window
//     says where the refused ones are, and again after "Discard the answer", with the reason when the end can't be recorded then.
// Every provider here is a MOCK; no network, no spend.
#include "mg_test_main.h"
#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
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

#include "../core_standalone/session_mode_fixture.h"
#include "../support/mock_http_server.h"
#include "ai_connection.h"
#include "ai_connection_wiring.h"
#include "approval_inbox_panel.h"
#include "connect_claude_dialog.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/refused_answer.h"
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

const QString kFakeKey = QStringLiteral("sk-ant-api03-fake-mg4400-key-000000000000000");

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
    bool noAnswer = false;  // MG-4998: the request leaves, and the server gives no answer
    int refused = 0;  // so many first answers lie outside the bars that were asked for, so the checks refuse them
    std::string name() const override { return "scripted-claude-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& r) override {
        const int n = ++calls;
        NotePatch p;
        p.add = {NoteAdd{"Bass", 40 + n, n > refused ? 4 * mgtest::kModeBar + mgtest::kModeBar / 2 : 0, mgtest::kModeBar / 4, 90}};
        ai::StructuredResponse out;
        out.providerName = name();
        out.providerKind = ai::ProviderKind::Claude;
        out.isMock = true;
        out.model = r.model;
        out.ok = true;
        out.text = roleResultDocument("scripted mock answer", {}, p).dump();
        out.stopReason = ai::StopReason::EndTurn;
        out.usage.inputTokens = 500;
        out.usage.outputTokens = 80;
        out.usage.reported = true;
        if (arrives) arrives(n);
        if (noAnswer) {
            out.ok = false;
            out.text.clear();
            out.failure = ai::makeFailure(ai::FailureKind::ServerError, "http.500", "the server gave no answer");
        }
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
        db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("mg4400_other"));
        db_.setDatabaseName(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)));
        open_ = db_.open();
    }
    ~OtherProgram() {
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(QStringLiteral("mg4400_other"));
    }
    bool run(const QString& sql) { return open_ && QSqlQuery(db_).exec(sql); }

private:
    QSqlDatabase db_;
    bool open_ = false;
};

}  // namespace

class TestMg4400EarlierAnswersListed : public QObject {
    Q_OBJECT
private slots:
    void init();
    void cleanup();
    void laterStoreFails();
    void handOverFails();
    void endNotRecorded();
    void onlyRefusedEndNotRecorded();
    void firstStoreFails();     // MG-4998
    void noAnswerStoreFails();  // MG-4998
    void offlineStoreFails();   // MG-4998
    void refusedBeforeUnstored_data();
    void refusedBeforeUnstored();

private:
    void openVary();  // the window with a song, connected, and "Vary with AI" open for three alternatives
    QPushButton* button(const char* name) const { return dlg_->findChild<QPushButton*>(QString::fromUtf8(name)); }
    ApprovalInboxPanel* approvals() const { return w_->findChild<ApprovalInboxPanel*>(); }

    std::unique_ptr<QTemporaryDir> dir_;
    std::unique_ptr<MockHttpServer> noLocal_;  // MOCK loopback port without a model server
    std::shared_ptr<VaryMock> model_;
    std::unique_ptr<MainWindow> w_;
    std::unique_ptr<OtherProgram> other_;
    ws::WorkspaceService* song_ = nullptr;
    ContextActionDialog* dlg_ = nullptr;
};

void TestMg4400EarlierAnswersListed::init() {
    dir_ = std::make_unique<QTemporaryDir>();
    noLocal_ = std::make_unique<MockHttpServer>();
    noLocal_->status = 404;
    noLocal_->reason = "Not Found";
    noLocal_->body = "{}";
    model_ = std::make_shared<VaryMock>();
}

void TestMg4400EarlierAnswersListed::cleanup() {
    other_.reset();  // frees the song file before the window closes
    w_.reset();
    song_ = nullptr;
    dlg_ = nullptr;
}

void TestMg4400EarlierAnswersListed::openVary() {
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
    dlg_->countBox()->setValue(3);
    dlg_->wordsBox()->setPlainText(QStringLiteral("a busier bass"));
    QVERIFY2(dlg_->createButton()->isEnabled(), qPrintable(dlg_->statusText()));
}

void TestMg4400EarlierAnswersListed::laterStoreFails() {
    openVary();
    if (QTest::currentTestFailed()) return;
    const std::string head = song_->snapshot("main").value().revision.id.str();
    bool planted = false;
    model_->arrives = onThreadOf(w_.get(), std::function<void(int)>([&](int n) {
        if (n == 3)
            planted = other_->run(QStringLiteral("CREATE TRIGGER full BEFORE INSERT ON events WHEN NEW.kind = 'candidate.stored' "
                                                 "BEGIN SELECT RAISE(ABORT, 'no space left'); END"));
    }));
    // The Approvals tab is already open and empty: it must show the answers without a press on Refresh.
    emit w_->findChild<ContextAiActions*>("contextAiActions")->approvalsRequested();
    QTRY_VERIFY(approvals());
    QCOMPARE(approvals()->itemCount(), 0);

    dlg_->createButton()->click();
    QVERIFY(planted);
    QCOMPARE(model_->calls.load(), 3);
    const QString said = dlg_->statusText();
    QVERIFY2(said.contains("2 of 3 alternatives stored") && said.contains("nothing was sent again"), qPrintable(said));
    QVERIFY2(said.contains("1 more answer arrived but could not be stored: "), qPrintable(said));
    QCOMPARE(approvals()->itemCount(), 2);
    QCOMPARE(song_->snapshot("main").value().revision.id.str(), head);

    SessionService sessions(song_->store());
    ContextActionService actions(*song_, sessions);
    const auto listed = actions.list();
    QVERIFY(listed.ok() && !listed.value().empty());
    const ContextActionView record = listed.value().back();
    QVERIFY(record.state == ContextActionState::Stored);
    QCOMPARE(record.requests, std::int64_t(3));
    QCOMPARE(record.candidates.size(), std::size_t(2));
    QCOMPARE(record.unstored, 1);

    // The person opens Approvals and approves one of the two.
    QVERIFY(button("contextActionOpenApprovals")->isEnabled());
    button("contextActionOpenApprovals")->click();
    QVERIFY(approvals()->selectRow(0));
    approvals()->findChild<QPushButton*>("approvalInboxApprove")->click();
    QVERIFY2(song_->snapshot("main").value().revision.id.str() != head, qPrintable(approvals()->statusText()));
    QCOMPARE(model_->calls.load(), 3);
}

void TestMg4400EarlierAnswersListed::handOverFails() {
    openVary();
    if (QTest::currentTestFailed()) return;
    bool locked = false;
    model_->arrives = onThreadOf(w_.get(), std::function<void(int)>([&](int n) {
        if (n == 3) locked = other_->run(QStringLiteral("BEGIN IMMEDIATE"));
    }));
    dlg_->createButton()->click();
    QVERIFY(locked);
    QCOMPARE(model_->calls.load(), 3);
    const auto saysUnlisted = [this] {
        const QString said = dlg_->statusText();
        return said.contains("2 of 3 answers are stored in the song but are not listed in Approvals yet") && !said.contains("Not created") &&
               said.contains("1 more answer arrived but could not be stored: ");
    };
    QVERIFY2(saysUnlisted(), qPrintable(dlg_->statusText()));
    QVERIFY(!dlg_->createButton()->isEnabled());

    // Still locked: "Open approvals" says so again and opens nothing.
    auto* open = button("contextActionOpenApprovals");
    QVERIFY(open->isEnabled());
    open->click();
    QVERIFY2(saysUnlisted(), qPrintable(dlg_->statusText()));
    QVERIFY(!approvals());
    // Asking again in the same window sends nothing before the two answers are listed.
    button("contextActionRefresh")->click();
    dlg_->createButton()->click();
    QVERIFY2(saysUnlisted(), qPrintable(dlg_->statusText()));
    QCOMPARE(model_->calls.load(), 3);

    // The other program is done: one press lists both.
    QVERIFY(other_->run(QStringLiteral("ROLLBACK")));
    open->click();
    QTRY_VERIFY(approvals());
    QCOMPARE(approvals()->itemCount(), 2);
    QVERIFY2(dlg_->statusText().contains("2 of 3 alternatives stored"), qPrintable(dlg_->statusText()));
    QCOMPARE(model_->calls.load(), 3);
}

void TestMg4400EarlierAnswersListed::endNotRecorded() {
    openVary();
    if (QTest::currentTestFailed()) return;
    QVERIFY(other_->run(QStringLiteral("CREATE TRIGGER no_end BEFORE INSERT ON events WHEN NEW.kind = '%1' "
                                       "BEGIN SELECT RAISE(ABORT, 'no space left'); END").arg(QString::fromUtf8(kContextResultEvent))));
    emit w_->findChild<ContextAiActions*>("contextAiActions")->approvalsRequested();  // the tab is already open
    QTRY_VERIFY(approvals());
    dlg_->createButton()->click();
    QCOMPARE(model_->calls.load(), 3);
    const auto saysListed = [this] {
        const QString said = dlg_->statusText();
        return said.contains("3 of 3 answers are stored in the song and listed in Approvals, but the end of the action isn't recorded yet: ") &&
               !said.contains("not listed") && !said.contains("Not created") && !said.contains("could not be stored");
    };
    QVERIFY2(saysListed(), qPrintable(dlg_->statusText()));
    QCOMPARE(approvals()->itemCount(), 3);

    // The file still refuses the end: the answers are listed, so "Open approvals" opens them all the same.
    int opened = 0;
    connect(dlg_, &ContextActionDialog::approvalsRequested, this, [&opened] { ++opened; });
    auto* open = button("contextActionOpenApprovals");
    QVERIFY(open->isEnabled());
    open->click();
    QCOMPARE(opened, 1);
    QVERIFY2(saysListed(), qPrintable(dlg_->statusText()));

    QVERIFY(other_->run(QStringLiteral("DROP TRIGGER no_end")));
    open->click();
    QCOMPARE(opened, 2);
    QVERIFY2(dlg_->statusText().startsWith("3 candidate"), qPrintable(dlg_->statusText()));
    QCOMPARE(approvals()->itemCount(), 3);
    QCOMPARE(model_->calls.load(), 3);
}

void TestMg4400EarlierAnswersListed::onlyRefusedEndNotRecorded() {
    model_->refused = 3;
    openVary();
    if (QTest::currentTestFailed()) return;
    const std::string head = song_->snapshot("main").value().revision.id.str();
    QVERIFY(other_->run(QStringLiteral("CREATE TRIGGER no_end BEFORE INSERT ON events WHEN NEW.kind = '%1' "
                                       "BEGIN SELECT RAISE(ABORT, 'no space left'); END").arg(QString::fromUtf8(kContextResultEvent))));
    dlg_->createButton()->click();
    QCOMPARE(model_->calls.load(), 3);
    const auto kept = refusedAnswers(song_->store());
    QVERIFY(kept.ok());
    QCOMPARE(kept.value().answers.size(), std::size_t(3));
    const QString said = dlg_->statusText(), start = QStringLiteral("3 requests were sent to the AI and may be charged; nothing is sent again by itself. The action's result could not be stored: ");
    QVERIFY2(said.startsWith(start) && said.mid(start.size()).contains("no space left") &&
                 said.endsWith(". 3 refused answers are kept: AI activity, Refused AI answers. Nothing was sent again."), qPrintable(said));
    QVERIFY(!dlg_->answerWaits());
    QCOMPARE(song_->snapshot("main").value().revision.id.str(), head);
}

void TestMg4400EarlierAnswersListed::refusedBeforeUnstored_data() {
    QTest::addColumn<int>("count");
    QTest::addColumn<bool>("endToo");  // the song refuses the record of the action's end as well
    QTest::addColumn<QString>("place");
    const QString one = QStringLiteral(" An earlier answer was refused. The answer is kept: AI activity, Refused AI answers. Nothing was sent again.");
    QTest::newRow("one refused") << 2 << false << one;
    QTest::newRow("one refused, the end isn't recorded") << 2 << true << one;
    QTest::newRow("two refused") << 3 << false
        << QStringLiteral(" 2 earlier answers were refused. 2 refused answers are kept: AI activity, Refused AI answers. Nothing was sent again.");
}

void TestMg4400EarlierAnswersListed::refusedBeforeUnstored() {
    QFETCH(int, count);
    QFETCH(bool, endToo);
    QFETCH(QString, place);
    model_->refused = count - 1;
    openVary();
    if (QTest::currentTestFailed()) return;
    dlg_->countBox()->setValue(count);
    bool planted = false;
    model_->arrives = onThreadOf(w_.get(), std::function<void(int)>([&](int n) {
        if (n == count)
            planted = other_->run(QStringLiteral("CREATE TRIGGER full BEFORE INSERT ON events WHEN NEW.kind IN ('candidate.stored', '%1') "
                                                 "BEGIN SELECT RAISE(ABORT, 'no space left'); END")
                                      .arg(endToo ? QString::fromUtf8(kContextResultEvent) : QStringLiteral("candidate.stored")));
    }));
    dlg_->createButton()->click();
    QVERIFY(planted);
    QCOMPARE(model_->calls.load(), count);
    QCOMPARE(refusedAnswers(song_->store()).value().answers.size(), std::size_t(count - 1));
    const QString waits = dlg_->statusText();
    QVERIFY2(dlg_->answerWaits() && waits.startsWith(QStringLiteral("%1 requests were sent to the AI and may be charged. The AI's answer arrived but is not stored in the song: ").arg(count)) && waits.contains("no space left") &&
                 waits.endsWith(place), qPrintable(waits));

    QTimer person;
    int asked = 0;
    connect(&person, &QTimer::timeout, this, [&asked] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        if (!box) return;
        ++asked;
        for (auto* b : box->buttons())
            if (b->text() == QStringLiteral("Discard the answer")) return b->click();
        box->reject();
    });
    person.start(20);
    QVERIFY(dlg_->mayLoseAnswer());  // as when the studio closes; the window itself is still open here
    person.stop();
    QCOMPARE(asked, 1);
    const QString said = dlg_->statusText();
    const QString gone = QStringLiteral("You discarded the answer. Nothing was sent again. The song has not changed.") + place;
    if (endToo) QVERIFY2(said.startsWith(gone + " The end of the action isn't recorded yet: ") && said.contains("no space left"), qPrintable(said));
    else QCOMPARE(said, gone);
    QCOMPARE(refusedAnswers(song_->store()).value().answers.size(), std::size_t(count - 1));
    QCOMPARE(model_->calls.load(), count);
}

// MG-4998: the first answer arrives and can't be stored: the window says that the request was sent and may be charged.
void TestMg4400EarlierAnswersListed::firstStoreFails() {
    openVary();
    if (QTest::currentTestFailed()) return;
    bool planted = false;
    model_->arrives = onThreadOf(w_.get(), std::function<void(int)>([&](int n) {
        if (n == 1)
            planted = other_->run(QStringLiteral("CREATE TRIGGER full BEFORE INSERT ON events WHEN NEW.kind = 'candidate.stored' "
                                                 "BEGIN SELECT RAISE(ABORT, 'no space left'); END"));
    }));
    dlg_->createButton()->click();
    QVERIFY(planted);
    const QString said = dlg_->statusText();
    QVERIFY2(said.startsWith("1 request was sent to the AI and may be charged. The AI's answer arrived but is not stored in the song: ") && said.contains("no space left") &&
                 said.endsWith("nothing is sent again.") && !said.contains("Not created"), qPrintable(said));
    QVERIFY(dlg_->answerWaits());
    QCOMPARE(model_->calls.load(), 1);  // the other two alternatives weren't asked for
}

// MG-4998: the request left, no answer came, and the song can't take the end of the action either.
void TestMg4400EarlierAnswersListed::noAnswerStoreFails() {
    model_->noAnswer = true;
    openVary();
    if (QTest::currentTestFailed()) return;
    QVERIFY(other_->run(QStringLiteral("CREATE TRIGGER no_end BEFORE INSERT ON events WHEN NEW.kind = '%1' "
                                       "BEGIN SELECT RAISE(ABORT, 'no space left'); END").arg(QString::fromUtf8(kContextResultEvent))));
    dlg_->createButton()->click();
    QCOMPARE(model_->calls.load(), 1);
    const QString said = dlg_->statusText();
    QVERIFY2(said.startsWith("1 request was sent to the AI and may be charged; nothing is sent again by itself. The action's result could not be stored: ") &&
                 said.contains("no space left") && !said.contains("arrived"), qPrintable(said));
}

// MG-4998: nothing was sent, so nothing about a charge.
void TestMg4400EarlierAnswersListed::offlineStoreFails() {
    openVary();
    if (QTest::currentTestFailed()) return;
    dlg_->routeBox()->setCurrentIndex(0);  // offline
    QVERIFY(other_->run(QStringLiteral("CREATE TRIGGER full BEFORE INSERT ON events WHEN NEW.kind = 'candidate.stored' "
                                       "BEGIN SELECT RAISE(ABORT, 'no space left'); END")));
    dlg_->createButton()->click();
    const QString said = dlg_->statusText();
    QVERIFY2(said.startsWith("Not created: ") && !said.contains("charged"), qPrintable(said));
    QCOMPARE(model_->calls.load(), 0);
}

MG_QTEST_MAIN(test_mg4400_earlier_answers_listed, TestMg4400EarlierAnswersListed)
#include "test_mg4400_earlier_answers_listed.moc"
