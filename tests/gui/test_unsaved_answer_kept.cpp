// MG-4399: an AI answer that the composer session could not save in the song is tried again at every save of the song, and
// closing the window asks before it is lost. The person's way: the studio window offscreen, the buttons of its composer
// panel, Edit > Retry save, the window's own close, the question's buttons. The AI is a scripted stand-in (isMock true;
// nothing is sent over a network). "Could not be saved" is made by a second connection that holds the song file's write lock,
// as another program would.
//   savedWithTheSong    the file is free again: the next save of the song stores the answer too
//   savedAfterAnEdit    the same after an edit; the answer is stored on the version it was made from and listed on reopening
//   nothingToList       an answer whose changes the session refuses all: nothing is said to be listed or saved
//   closingAsks         the file is still locked: Escape and Go back leave the window open with the answer; Discard closes it
//   closingSavesFirst   the file is free again: the close stores the answer and asks nothing; no question without an answer
//   closingAsksWithoutAPlaceToSave  another branch is shown, or the song has no folder: the question comes too
//   closingDuringARun   an answer arrived and the next request is under way: with a song folder it is stored already (tools on or
//                       off), without one the question comes
//   closingDuringAPaidRequest  a request that costs money is under way: the close asks whether to stop it; an answer that had arrived
//                       in a song without a folder is asked about before the window closes
//   stoppingKeepsWhatArrived  Cancel, and going offline, in a song without a folder: what had arrived is listed, and the close asks
//   decidedPlanIsNotUnsaved   the plan was rejected and the run goes on: the close doesn't call the decided plan unsaved
//   startKeepsTheAnswer a new session doesn't replace the unsaved answer
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QFileInfo>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QStatusBar>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QThread>
#include <QTimer>
#include <QtTest>

#include <atomic>
#include <chrono>
#include <functional>
#include <memory>
#include <set>
#include <thread>

#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "mgl_editor.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "panels.h"
#include "waiting_changes.h"

using namespace mg;
using namespace mg::gui;

namespace {
const char* kPlan =
    "MGL 1\nCOMPOSITION \"Unsaved answer\"\nPPQ 96\nTEMPO 100\nKEY C_MAJOR\nMETER 4/4\nSECTION A 4 BARS\nSECTION B 4 BARS\n"
    "HARMONY { C | Am | F | G }\nTRACK LEAD { ENGINE contour_arch; ROLE lead; REGISTER C5..C6 }\n"
    "TRACK BASS { ENGINE bass_root_fifth; ROLE bass }\nTRACK PAD { ENGINE pad_voice_led; ROLE pad; REGISTER C3..G4 }\n";

// MOCK: answers every request; the first one waits until the test has locked the song file. With `stepwise` every request waits
// for its turn (`allowed`). `paid`: says that it is no mock, only to reach the question about a request that costs money.
class StandIn final : public ai::ModelProvider {
public:
    std::string name() const override { return "unsaved-answer-mock"; }
    bool isMock() const override { return !paid; }
    ai::ProviderCapabilities capabilities() const override { return ai::localCompatibleCapabilities(false); }
    void cancel() override { stopped = true; }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        const int n = ++sent;
        withTools = withTools || !req.tools.empty();
        const auto waits = [&] { return !stopped.load() && (stepwise ? n > allowed.load() : n == 1 && !release.load()); };
        const auto until = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        while (waits() && std::chrono::steady_clock::now() < until) std::this_thread::sleep_for(std::chrono::milliseconds(5));
        ai::StructuredResponse r;
        r.isMock = !paid;
        r.providerName = name();
        r.ok = true;
        r.text = R"({"commentary":"Scripted answer."})";
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        r.usage = {20, 7, 0, 0, true};
        return r;
    }
    std::atomic<int> sent{0};
    std::atomic<bool> release{false}, stopped{false}, withTools{false};
    std::atomic<int> allowed{0};
    bool stepwise = false, paid = false;
};

// Another program that holds the song file: nothing can be written while this lives.
class SongLock {
public:
    explicit SongLock(const QString& song) : name_(QStringLiteral("mg4399_lock_%1").arg(++count_)) {
        db_ = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name_);
        db_.setDatabaseName(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)));
        held_ = db_.open() && QSqlQuery(db_).exec(QStringLiteral("BEGIN IMMEDIATE"));
    }
    ~SongLock() {
        QSqlQuery(db_).exec(QStringLiteral("ROLLBACK"));
        db_.close();
        db_ = QSqlDatabase();
        QSqlDatabase::removeDatabase(name_);
    }
    bool held() const { return held_; }

private:
    inline static int count_ = 0;
    QString name_;
    QSqlDatabase db_;
    bool held_ = false;
};

// A message box shows no title on macOS (Qt leaves it empty there).
QString shownTitle(const QString& title) {
#ifdef Q_OS_MACOS
    Q_UNUSED(title);
    return {};
#else
    return title;
#endif
}

// Presses buttons of the closing question, one per question: "" is Escape.
struct Answers {
    QStringList next;
    QStringList texts;  // title, text and further text of every question that came
    QStringList defaults;
    std::function<void()> beforePress;
    QMessageBox* last = nullptr;
    QTimer timer;
    explicit Answers(const QStringList& presses) : next(presses) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || !box->isVisible() || box == last) return;
            last = box;
            QObject::connect(box, &QDialog::finished, &timer, [this] { last = nullptr; });  // the next one may get the same address
            defaults << (box->defaultButton() ? box->defaultButton()->text().remove(QLatin1Char('&')) : QString());
            texts << box->windowTitle() + QLatin1Char('\n') + box->text() + QLatin1Char('\n') + box->informativeText();
            const QString press = next.isEmpty() ? QStringLiteral("Discard the answer") : next.takeFirst();
            QTimer::singleShot(0, box, [this, box, press] {
                if (beforePress) beforePress();
                for (QAbstractButton* b : box->buttons())
                    if (!press.isEmpty() && b->text().remove(QLatin1Char('&')) == press) return b->click();
                QTest::keyClick(box, Qt::Key_Escape);
            });
        });
        timer.start();
    }
};

// The studio window over a song folder ("" = no folder), with its composer panel.
struct Studio {
    QTemporaryDir files;
    std::unique_ptr<MainWindow> window;
    explicit Studio(const QString& song) {
        MainWindow::Options o;
        o.settingsFile = files.filePath("settings.ini");
        o.journalPath = files.filePath("recovery.mgj");
        o.libraryPath = files.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.audioDevice = false;
        o.workspaceDir = song;
        window = std::make_unique<MainWindow>(o);
        window->show();
    }
    StudioDocument& doc() { return *window->document(); }
    ComposerSessionService& session() { return *window->composerSession()->service(); }
    QString shown() { return window->composerSession()->findChild<QLabel*>("sessionStatus")->text(); }
    void press(const char* button) { window->composerSession()->findChild<QPushButton*>(QLatin1String(button))->click(); }
};

int waiting(ComposerSessionService& s) {
    int n = 0;
    for (const auto& r : s.proposalRows()) n += r.approvable ? 1 : 0;
    return n;
}

// The changes that a studio started afterwards lists for approval in this song.
int listedOnReopening(const QString& song) {
    StudioDocument doc;
    if (!doc.attachWorkspace(song).ok()) return -1;
    ComposerSessionService s(&doc);
    return s.restoreFromWorkspace() ? waiting(s) : 0;
}

ComposerSessionService::StartParams withModel(bool tools) {
    ComposerSessionService::StartParams p;
    p.useProvider = true;
    p.useTools = tools;
    p.providerCalls = 32;
    p.maxSteps = 32;
    p.roles = orch::defaultSessionRoles();
    for (const char* r : {"harmony_specialist", "form_specialist", "melody_specialist", "bass_specialist"}) p.roles.emplace_back(r);
    return p;
}
ComposerSessionService::StartParams toolsOff() { return withModel(false); }

// Until the window has the result too: isRunning() turns false on the run's thread, before the end is told here and the text is set.
void waitIdle(ComposerSessionService& s) {
    QTRY_VERIFY_WITH_TIMEOUT(!s.isRunning() && !s.endNotToldYet(), 120000);
    QCoreApplication::processEvents();
}

// A run whose answer arrives while the song file is locked by `lock`: listed for approval, not saved.
void answerNotSaved(Studio& st, const QString& song, std::unique_ptr<SongLock>& lock, std::shared_ptr<StandIn>& model, bool tools = false) {
    model = std::make_shared<StandIn>();
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), withModel(tools), model), qPrintable(st.shown()));
    QTRY_VERIFY_WITH_TIMEOUT(model->sent.load() == 1, 120000);
    lock = std::make_unique<SongLock>(song);
    QVERIFY(lock->held());
    model->release = true;
    waitIdle(st.session());
    QVERIFY2(waiting(st.session()) >= 1, qPrintable(st.shown()));
    QVERIFY2(st.shown().contains(QStringLiteral("not saved yet")), qPrintable(st.shown()));
    QCOMPARE(model->withTools.load(), tools);
}

// Lets one request after the other go until `arrived` is true and the next request is under way.
bool answerArrived(Studio& st, StandIn& model, const std::function<bool()>& arrived) {
    for (int turn = 1; turn < 64; ++turn) {
        if (!QTest::qWaitFor([&] { return model.sent.load() == turn || !st.session().isRunning(); }, 60000) || !st.session().isRunning()) return false;
        if (arrived()) return true;
        model.allowed = turn;
    }
    return false;
}
}  // namespace

class TestUnsavedAnswerKept : public QObject {
    Q_OBJECT
private slots:
    void savedWithTheSong();
    void savedAfterAnEdit();
    void nothingToList();
    void closingAsks_data();
    void closingAsks();
    void closingSavesFirst();
    void closingAsksWithoutAPlaceToSave();
    void closingDuringARun_data();
    void closingDuringARun();
    void closingDuringAPaidRequest_data();
    void closingDuringAPaidRequest();
    void stoppingKeepsWhatArrived_data();
    void stoppingKeepsWhatArrived();
    void decidedPlanIsNotUnsaved();
    void startKeepsTheAnswer();
    void otherSongKeepsItsOwn();
    void unstoredRejectionAsks_data();
    void unstoredRejectionAsks();
    void unstoredRejectionSaidAfterLeaving();
    void startWithAWaitingRejection_data();
    void startWithAWaitingRejection();
    void unsavedAnswerStillRefuses();
};

void TestUnsavedAnswerKept::savedWithTheSong() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    std::unique_ptr<SongLock> lock;
    std::shared_ptr<StandIn> model;
    answerNotSaved(st, song, lock, model);
    if (QTest::currentTestFailed()) return;
    const int open = waiting(st.session());
    const int sent = model->sent;
    const QString music = st.doc().revisionToken();
    lock.reset();
    QAction* retry = st.window->findChild<QAction*>("actionRetrySave");
    QVERIFY(retry);
    QVERIFY2(retry->isEnabled(), "Edit > Retry save is not offered after the failed save");
    retry->trigger();
    QTRY_VERIFY2_WITH_TIMEOUT(st.shown().contains(QStringLiteral("is saved in the song now")), qPrintable(st.shown()), 15000);
    QCOMPARE(waiting(st.session()), open);          // still for the person to decide
    QCOMPARE(st.doc().revisionToken(), music);      // the song itself didn't change
    QCOMPARE(model->sent.load(), sent);             // nothing was sent
    Answers none({});
    QVERIFY(st.window->close());
    QCOMPARE(none.texts, QStringList());
    st.window.reset();
    QCOMPARE(listedOnReopening(song), open);
}

void TestUnsavedAnswerKept::savedAfterAnEdit() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    std::unique_ptr<SongLock> lock;
    std::shared_ptr<StandIn> model;
    answerNotSaved(st, song, lock, model);
    if (QTest::currentTestFailed()) return;
    const int open = waiting(st.session());
    const int sent = model->sent;
    const QString before = st.doc().revisionToken();
    lock.reset();
    QString why;
    QVERIFY2(st.doc().apply(QStringLiteral("the person's edit"), [](Composition& c) {
        c.title = "Edited by the person";
        return okStatus();
    }, &why), qPrintable(why));
    QVERIFY2(st.doc().flushAutosave(&why), qPrintable(why));  // the autosave's own store, without waiting for its timer
    const QString edited = st.doc().revisionToken();
    QVERIFY(edited != before);
    QTRY_VERIFY2_WITH_TIMEOUT(st.shown().contains(QStringLiteral("is saved in the song now")), qPrintable(st.shown()), 15000);
    QCOMPARE(st.doc().revisionToken(), edited);
    QCOMPARE(QString::fromStdString(st.doc().comp().title), QStringLiteral("Edited by the person"));
    QCOMPARE(model->sent.load(), sent);
    // every stored change was made on the version before the edit
    const auto text = st.doc().draft(QString::fromUtf8(ws::kSessionDraftKey));
    QVERIFY(text.has_value());
    const auto rec = ws::parseSessionRecord(text->toStdString());
    QVERIFY(rec.ok());
    int stored = 0;
    for (const auto& p : rec.value().proposals) {
        if (!p.candidateRevision || p.status == "rejected") continue;
        ++stored;
        const auto line = st.doc().workspaceService()->history(p.candidateBranch, 2);
        QVERIFY2(line.ok() && line.value().size() == 2, p.candidateBranch.c_str());
        QCOMPARE(QString::fromStdString(line.value()[1].token.str()), before);
    }
    QCOMPARE(stored, open);
    Answers none({});
    QVERIFY(st.window->close());
    QCOMPARE(none.texts, QStringList());
    st.window.reset();
    QCOMPARE(listedOnReopening(song), open);
}

void TestUnsavedAnswerKept::nothingToList() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    // the open song is the plan's own song with every track, chord and section locked, so the session refuses each change of the answer
    QVERIFY(st.session().startFromPlanText(QString::fromUtf8(kPlan), [] {
        ComposerSessionService::StartParams p;  // offline
        return p;
    }()));
    waitIdle(st.session());
    const auto planned = st.session().state()->current()->project.score;
    st.doc().setComposition(planned, QStringLiteral("the plan's song"));
    QString why;
    QVERIFY2(st.doc().apply(QStringLiteral("lock all"), [](Composition& c) {
        for (Track& t : c.tracks) t.locked = true;
        for (ChordEvent& chord : c.chords) chord.locked = true;
        for (Section& s : c.sections) s.locked = true;
        return okStatus();
    }, &why), qPrintable(why));
    QVERIFY(st.doc().flushAutosave(&why));
    auto model = std::make_shared<StandIn>();
    if (!st.session().startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model)) QFAIL(qPrintable(st.shown()));
    QTRY_VERIFY_WITH_TIMEOUT(model->sent.load() == 1, 120000);
    SongLock lock(song);
    QVERIFY(lock.held());
    model->release = true;
    waitIdle(st.session());
    qInfo("mg4399 nothingToList: %s", qPrintable(st.shown()));
    QCOMPARE(waiting(st.session()), 0);
    QVERIFY2(st.shown().contains(QStringLiteral("brought no change that can be approved")), qPrintable(st.shown()));
    QVERIFY2(!st.shown().contains(QStringLiteral("listed for approval")), qPrintable(st.shown()));
}

void TestUnsavedAnswerKept::closingAsks_data() {
    QTest::addColumn<bool>("tools");
    QTest::newRow("tools off") << false;
    QTest::newRow("tools on") << true;
}
void TestUnsavedAnswerKept::closingAsks() {
    QFETCH(bool, tools);
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    std::unique_ptr<SongLock> lock;
    std::shared_ptr<StandIn> model;
    answerNotSaved(st, song, lock, model, tools);
    if (QTest::currentTestFailed()) return;
    const int open = waiting(st.session());
    const int sent = model->sent;
    const QString said = st.shown();
    for (const QString& stay : {QString(), QStringLiteral("Go back")}) {
        Answers answers({stay});
        QVERIFY2(!st.window->close(), "the window closed although the answer is not saved");
        QCOMPARE(answers.texts.size(), 1);
        QVERIFY2(answers.texts.first().startsWith(shownTitle(QStringLiteral("The AI's answer isn't saved")) + QLatin1Char('\n')), qPrintable(answers.texts.first()));
        QVERIFY(st.window->isVisible());
        QCOMPARE(waiting(st.session()), open);
        QCOMPARE(st.shown(), said);  // tried again and still not saved: the message doesn't grow
        QVERIFY2(st.window->statusBar()->currentMessage().startsWith(QStringLiteral("Not closed:")),
                 qPrintable(st.window->statusBar()->currentMessage()));
    }
    QCOMPARE(model->sent.load(), sent);
    // Discard: the answer's question is over, and the song itself (free again) closes as always
    Answers answers({QStringLiteral("Discard the answer")});
    answers.beforePress = [&lock] { lock.reset(); };
    QVERIFY(st.window->close());
    QCOMPARE(answers.texts.size(), 1);
}

void TestUnsavedAnswerKept::closingSavesFirst() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    int open = 0;
    {
        Studio st(song);
        std::unique_ptr<SongLock> lock;
        std::shared_ptr<StandIn> model;
        answerNotSaved(st, song, lock, model);
        if (QTest::currentTestFailed()) return;
        open = waiting(st.session());
        lock.reset();
        Answers none({});
        QVERIFY(st.window->close());
        QCOMPARE(none.texts, QStringList());
    }
    QCOMPARE(listedOnReopening(song), open);
    // no question either when every change is decided, or when the session never used an AI connection
    for (const bool withAi : {true, false}) {
        QTemporaryDir other;
        const QString next = other.filePath("song.mgworkspace");
        Studio st(next);
        std::unique_ptr<SongLock> lock;
        std::shared_ptr<StandIn> model;
        if (withAi) {
            answerNotSaved(st, next, lock, model);
            if (QTest::currentTestFailed()) return;
            auto* rows = st.window->composerSession()->findChild<QTableWidget*>("sessionProposals");
            QVERIFY(rows);
            lock.reset();
            for (int guard = 0; guard < 64 && waiting(st.session()) > 0; ++guard) {
                const auto all = st.session().proposalRows();
                for (std::size_t i = 0; i < all.size(); ++i)
                    if (all[i].approvable) {
                        rows->setCurrentCell(static_cast<int>(i), 0);
                        break;
                    }
                st.press("sessionReject");
                waitIdle(st.session());
            }
            QCOMPARE(waiting(st.session()), 0);
        } else {
            lock = std::make_unique<SongLock>(next);
            auto p = toolsOff();
            p.useProvider = false;
            QVERIFY(st.session().startFromPlanText(QString::fromUtf8(kPlan), p));
            waitIdle(st.session());
            QVERIFY(waiting(st.session()) >= 1);
            QCOMPARE(st.session().coordinator()->usage().providerCalls, 0);
        }
        Answers none({});
        QTimer::singleShot(0, st.window.get(), [&] { lock.reset(); });
        if (!withAi) QCoreApplication::processEvents();
        QVERIFY(st.window->close());
        QCOMPARE(none.texts, QStringList());
    }
}

void TestUnsavedAnswerKept::closingAsksWithoutAPlaceToSave() {
    {  // another branch is shown
        QTemporaryDir dir;
        const QString song = dir.filePath("song.mgworkspace");
        Studio st(song);
        QVERIFY(st.doc().workspaceService()->createBranch("Other", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
        std::unique_ptr<SongLock> lock;
        std::shared_ptr<StandIn> model;
        answerNotSaved(st, song, lock, model);
        if (QTest::currentTestFailed()) return;
        lock.reset();
        QString why;
        QVERIFY2(st.doc().switchBranch(QStringLiteral("Other"), nullptr, &why), qPrintable(why));
        // MG-4749: the next save stores the answer on the session's own branch, so closing has nothing to ask.
        QTRY_COMPARE_WITH_TIMEOUT(st.session().unsavedAnswers(), 0, 15000);
        Answers none({});
        QVERIFY(st.window->close());
        QCOMPARE(none.texts, QStringList());
    }
    {  // a song without a folder: a session is never stored there
        Studio st{QString()};
        auto model = std::make_shared<StandIn>();
        model->release = true;
        QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(st.shown()));
        waitIdle(st.session());
        QVERIFY(waiting(st.session()) >= 1);
        Answers stay({QStringLiteral("Go back"), QStringLiteral("Discard the answer")});
        QVERIFY(!st.window->close());
        QCOMPARE(stay.texts.size(), 1);
        QVERIFY(st.window->close());
        QCOMPARE(stay.texts.size(), 2);
    }
}

void TestUnsavedAnswerKept::closingDuringARun_data() {
    QTest::addColumn<bool>("folder");
    QTest::addColumn<bool>("tools");
    QTest::newRow("song folder, tools on") << true << true;
    QTest::newRow("no song folder, tools on") << false << true;
    QTest::newRow("no song folder, tools off") << false << false;
}
void TestUnsavedAnswerKept::closingDuringARun() {
    QFETCH(bool, folder);
    QFETCH(bool, tools);
    QTemporaryDir dir;
    const QString song = folder ? dir.filePath("song.mgworkspace") : QString();
    auto model = std::make_shared<StandIn>();
    model->stepwise = true;
    {
        Studio st(song);
        QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), withModel(tools), model), qPrintable(st.shown()));
        const auto arrived = [&] { return folder ? st.session().statusText().contains(QStringLiteral("stored so far")) : st.session().unsavedAnswers() > 0; };
        QVERIFY2(answerArrived(st, *model, arrived), "the run ended before an answer had arrived and been handed over");
        QCOMPARE(model->withTools.load(), tools);
        Answers answers({QStringLiteral("Go back"), QStringLiteral("Discard the answer")});
        if (!folder) {
            QVERIFY2(!st.window->close(), "the window closed although an answer that arrived is nowhere but here");
            QCOMPARE(answers.texts.size(), 1);
            QVERIFY2(answers.texts.first().startsWith(shownTitle(QStringLiteral("The AI's answer isn't saved")) + QLatin1Char('\n')), qPrintable(answers.texts.first()));
            QCOMPARE(answers.defaults, QStringList(QStringLiteral("Go back")));
            QVERIFY(st.session().isRunning());  // Go back leaves the run going
        }
        QVERIFY(st.window->close());
        QCOMPARE(answers.texts.size(), folder ? 0 : 2);
    }
    if (folder) QVERIFY2(listedOnReopening(song) >= 1, "the answer that had arrived is not in the song");
}

void TestUnsavedAnswerKept::closingDuringAPaidRequest_data() {
    QTest::addColumn<bool>("arrived");
    QTest::newRow("song folder, nothing arrived") << false;
    QTest::newRow("no song folder, an answer arrived") << true;
}
void TestUnsavedAnswerKept::closingDuringAPaidRequest() {
    QFETCH(bool, arrived);
    QTemporaryDir dir;
    auto model = std::make_shared<StandIn>();
    model->stepwise = true;
    model->paid = true;
    Studio st(arrived ? QString() : dir.filePath("song.mgworkspace"));
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), withModel(true), model), qPrintable(st.shown()));
    QTRY_COMPARE_WITH_TIMEOUT(model->sent.load(), 1, 60000);
    if (arrived) QVERIFY(answerArrived(st, *model, [&] { return st.session().unsavedAnswers() > 0; }));
    const int sent = model->sent;
    {
        Answers escape({QString()});
        QVERIFY2(!st.window->close(), "the window closed although a paid request is under way");
        QCOMPARE(escape.texts.size(), 1);
        QVERIFY2(escape.texts.first().startsWith(shownTitle(QStringLiteral("The AI is still working")) + QLatin1Char('\n')), qPrintable(escape.texts.first()));
        QCOMPARE(escape.defaults, QStringList(QStringLiteral("Keep the window open")));
        QVERIFY(st.session().isRunning() && !model->stopped);
        QVERIFY(st.window->isVisible());
    }
    Answers stop({QStringLiteral("Stop the request and close"), QStringLiteral("Go back"), QStringLiteral("Discard the answer")});
    (void)st.window->close();
    if (arrived) {  // the promise of the question: "You will be asked about every answer that has arrived."
        QTRY_COMPARE_WITH_TIMEOUT(stop.texts.size(), 2, 60000);
        QVERIFY2(stop.texts.last().startsWith(shownTitle(QStringLiteral("The AI's answer isn't saved")) + QLatin1Char('\n')), qPrintable(stop.texts.last()));
        waitIdle(st.session());
        QVERIFY(st.window->isVisible());
        QVERIFY2(waiting(st.session()) >= 1, qPrintable(st.shown()));  // Go back: it is listed for approval
        QVERIFY(st.window->close());
    }
    QTRY_VERIFY_WITH_TIMEOUT(!st.window->isVisible(), 60000);  // without an answer by itself, when the run has ended
    QVERIFY(model->stopped);
    QCOMPARE(model->sent.load(), sent);
    QCOMPARE(stop.texts.size(), arrived ? 3 : 1);
}

void TestUnsavedAnswerKept::stoppingKeepsWhatArrived_data() {
    QTest::addColumn<bool>("offline");
    QTest::newRow("Cancel") << false;
    QTest::newRow("going offline") << true;
}
void TestUnsavedAnswerKept::stoppingKeepsWhatArrived() {
    QFETCH(bool, offline);
    auto model = std::make_shared<StandIn>();
    model->stepwise = true;
    Studio st{QString()};
    st.window->models()->setNetworkMode(qt::NetworkMode::LocalOnly);
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), withModel(false), model), qPrintable(st.shown()));
    QVERIFY(answerArrived(st, *model, [&] { return st.session().unsavedAnswers() > 0; }));
    const int sent = model->sent;
    if (offline) st.window->models()->setNetworkMode(qt::NetworkMode::Offline);
    else st.press("sessionCancel");
    waitIdle(st.session());
    QCOMPARE(model->sent.load(), sent);
    QVERIFY2(waiting(st.session()) >= 1, qPrintable(st.shown()));
    QVERIFY2(st.shown().contains(QStringLiteral("await your approval")), qPrintable(st.shown()));
    Answers discard({QStringLiteral("Discard the answer")});
    QVERIFY(st.window->close());
    QCOMPARE(discard.texts.size(), 1);
}

void TestUnsavedAnswerKept::decidedPlanIsNotUnsaved() {
    auto model = std::make_shared<StandIn>();
    model->stepwise = true;
    Studio st{QString()};
    st.session().setProviderSupplier([model]() -> ComposerSessionService::ProviderAccess { return {model, {}, {}}; });
    st.window->composerSession()->findChild<QCheckBox*>("sessionUseProvider")->setChecked(true);
    st.window->composerSession()->findChild<QCheckBox*>("sessionUseTools")->setChecked(false);
    st.press("sessionStartBrief");
    QVERIFY(!answerArrived(st, *model, [] { return false; }));  // until the run waits for the person
    waitIdle(st.session());
    QCOMPARE(st.session().coordinator()->status(), orch::SessionStatus::AwaitingApproval);
    QVERIFY(st.session().unsavedAnswers() > 0);  // the plan waits and is nowhere else
    int row = -1;
    const auto rows = st.session().proposalRows();
    for (int i = 0; i < static_cast<int>(rows.size()); ++i)
        if (rows[static_cast<std::size_t>(i)].approvable) row = i;
    const int sent = model->sent;
    QVERIFY(st.session().rejectRow(row));
    QTRY_VERIFY_WITH_TIMEOUT(model->sent.load() > sent && st.session().isRunning(), 60000);
    st.session().dropUnstoredAnswer();  // MG-5293: the words that made no plan have a question of their own
    Answers none({});
    QVERIFY(st.window->close());
    QCOMPARE(none.texts, QStringList());
}

// An answer that waits from a song without a song folder isn't written into the folder opened next, which has its own
// answers waiting; closing still asks about it, and a new session can start there.
void TestUnsavedAnswerKept::otherSongKeepsItsOwn() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    const auto run = [](Studio& st) {
        auto model = std::make_shared<StandIn>();
        model->release = true;
        QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(st.shown()));
        waitIdle(st.session());
    };
    {
        Studio st(song);
        run(st);
        if (QTest::currentTestFailed()) return;
        QVERIFY(st.window->close());
    }
    const int own = listedOnReopening(song);
    QVERIFY(own >= 1);
    {
        Studio st{QString()};
        run(st);
        if (QTest::currentTestFailed()) return;
        const int shown = waiting(st.session());
        QVERIFY(shown >= 1);
        QVERIFY(st.session().unsavedAnswers() > 0);
        QVERIFY(st.doc().attachWorkspace(song).ok());
        QVERIFY(st.doc().apply("edit", [](Composition& c) {
            c.title = "Edited";
            return okStatus();
        }));
        QVERIFY(st.doc().storePendingEdits().isEmpty());
        QCoreApplication::processEvents();  // a save tries what waits again
        QCOMPARE(waiting(st.session()), shown);  // still shown, still counted
        QVERIFY(st.session().unsavedAnswers() > 0);
        Answers answers({QStringLiteral("Go back"), QStringLiteral("Discard the answer")});
        QVERIFY(!st.window->close());
        QCOMPARE(waiting(st.session()), shown);
        QVERIFY(st.window->close());
        QCOMPARE(answers.texts.size(), 2);
    }
    QCOMPARE(listedOnReopening(song), own);  // the opened song's own answers, untouched
}

void TestUnsavedAnswerKept::startKeepsTheAnswer() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    std::unique_ptr<SongLock> lock;
    std::shared_ptr<StandIn> model;
    answerNotSaved(st, song, lock, model);
    if (QTest::currentTestFailed()) return;
    const auto ids = [&] {
        std::set<QString> all;
        for (const auto& r : st.session().proposalRows()) all.insert(r.id);
        return all;
    };
    const auto before = ids();
    const int sent = model->sent;
    auto* plan = st.window->findChild<MglEditorPanel*>();
    QVERIFY(plan);
    plan->setPlanText(QString::fromUtf8(kPlan));
    for (const char* start : {"sessionStartPlan", "sessionStartBrief"}) {
        st.press(start);
        QVERIFY2(!st.session().isRunning(), start);
        QVERIFY2(st.shown().startsWith(QStringLiteral("Not started:")), qPrintable(st.shown()));
        QVERIFY2(st.shown().contains(QStringLiteral("not saved in the song yet")), qPrintable(st.shown()));
        QVERIFY(ids() == before);
    }
    QCOMPARE(model->sent.load(), sent);
    lock.reset();  // the file is free again: the start saves the answer first and goes on
    const int open = waiting(st.session());
    st.press("sessionStartPlan");
    waitIdle(st.session());
    int drafts = 0;
    const auto branches = st.doc().workspaceService()->branches();
    QVERIFY(branches.ok());
    for (const auto& b : branches.value()) drafts += b.name.rfind("session/", 0) == 0 ? 1 : 0;
    QVERIFY2(drafts >= open, "the unsaved answer was replaced without being stored");
}

// A finished run whose changes are saved and wait.
void answerSaved(Studio& st, bool offline = false) {
    auto model = std::make_shared<StandIn>();
    model->release = true;
    auto params = toolsOff();
    params.useProvider = !offline;
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), params, model), qPrintable(st.shown()));
    waitIdle(st.session());
    QVERIFY(st.session().persist().ok());
    QVERIFY(waiting(st.session()) >= 1);
}
int firstWaiting(ComposerSessionService& s) {
    const auto rows = s.proposalRows();
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i].approvable) return static_cast<int>(i);
    return -1;
}

// MG-2900: the song was held by another program when the person rejected a change, so the rejection is only in this window.
void TestUnsavedAnswerKept::unstoredRejectionAsks_data() {
    QTest::addColumn<bool>("offline");
    QTest::newRow("a model's changes") << false;
    QTest::newRow("offline changes") << true;
}
void TestUnsavedAnswerKept::unstoredRejectionAsks() {
    QFETCH(bool, offline);
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    int open = 0;
    {
        Studio st(song);
        answerSaved(st, offline);
        if (QTest::currentTestFailed()) return;
        open = waiting(st.session());
        auto lock = std::make_unique<SongLock>(song);
        QVERIFY(lock->held());
        QVERIFY(st.session().rejectRow(firstWaiting(st.session())));
        QCOMPARE(st.session().unstoredRejections(), 1);
        Answers ask({QStringLiteral("Go back")});
        QVERIFY(!st.window->close());
        QCOMPARE(ask.texts.size(), 1);
        QVERIFY2(ask.texts[0].contains(QStringLiteral("1 rejection of a change of the composer session could not be saved in the song.")), qPrintable(ask.texts[0]));
        QCOMPARE(ask.defaults, QStringList{QStringLiteral("Go back")});
        QVERIFY2(!ask.texts[0].contains(QStringLiteral("last AI answer")), qPrintable(ask.texts[0]));
        lock.reset();
        QVERIFY(st.window->close());  // the song takes it now, so there is nothing to ask
        QCOMPARE(ask.texts.size(), 1);
        QCOMPARE(st.session().unstoredRejections(), 0);
    }
    QCOMPARE(listedOnReopening(song), open - 1);
}

const char* kRefuseRejections = "CREATE TRIGGER mg2900 BEFORE INSERT ON events WHEN NEW.kind = 'candidate.rejected' BEGIN SELECT RAISE(ABORT, 'full'); END";
ComposerSessionService::StartParams offlineStart() {
    auto p = toolsOff();
    p.useProvider = false;
    return p;
}

// A model's changes that the song holds, and one rejection that it doesn't: the next session starts, also while the song can't be
// written and after a second song was refused in this window. No failed write makes the song's own changes count as unsaved.
void TestUnsavedAnswerKept::startWithAWaitingRejection_data() {
    QTest::addColumn<bool>("otherSong");
    QTest::newRow("the song is held by another program") << false;
    QTest::newRow("a second song folder is refused") << true;
}
void TestUnsavedAnswerKept::startWithAWaitingRejection() {
    QFETCH(bool, otherSong);
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    answerSaved(st);
    if (QTest::currentTestFailed()) return;
    waiting_changes::SongFile other(song);
    QVERIFY(other.run(kRefuseRejections));
    QVERIFY(st.session().rejectRow(firstWaiting(st.session())));
    QCOMPARE(st.session().unstoredRejections(), 1);
    QVERIFY2(waiting(st.session()) >= 1, "nothing else waits, so nothing could be counted");
    QCOMPARE(st.session().unsavedAnswers(), 0);
    std::unique_ptr<SongLock> lock;
    if (otherSong) {  // MG-4350: a second song in a window that already shows one is refused; the rejection still waits
        const Status second = st.doc().attachWorkspace(dir.filePath("second.mgworkspace"));
        QVERIFY(!second.ok());
        QCOMPARE(QString::fromStdString(second.error().code), QStringLiteral("doc.ws.attached"));
        QVERIFY(!QFileInfo::exists(dir.filePath("second.mgworkspace")));
        QCOMPARE(st.session().unstoredRejections(), 1);
    } else {
        lock = std::make_unique<SongLock>(song);
        QVERIFY(lock->held());
    }
    QVERIFY(!st.session().persist().ok());
    QCOMPARE(st.session().unstoredRejections(), 1);
    QCOMPARE(st.session().unsavedAnswers(), 0);  // the song still holds them
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), offlineStart()), qPrintable(st.shown()));
    lock.reset();
    waitIdle(st.session());
    QCOMPARE(st.session().unstoredRejections(), 1);
}

// The same rejection beside an answer that the song really doesn't hold: that one still refuses the start.
void TestUnsavedAnswerKept::unsavedAnswerStillRefuses() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    answerSaved(st);
    if (QTest::currentTestFailed()) return;
    waiting_changes::SongFile other(song);
    QVERIFY(other.run(kRefuseRejections));
    QVERIFY(st.session().rejectRow(firstWaiting(st.session())));
    std::unique_ptr<SongLock> lock;
    std::shared_ptr<StandIn> model;
    answerNotSaved(st, song, lock, model);
    if (QTest::currentTestFailed()) return;
    QCOMPARE(st.session().unstoredRejections(), 1);
    const int unsaved = st.session().unsavedAnswers();
    QVERIFY(unsaved >= 1);
    QVERIFY(!st.session().startFromPlanText(QString::fromUtf8(kPlan), offlineStart()));
    QVERIFY2(st.shown().startsWith(QStringLiteral("Not started: %1 change").arg(unsaved)), qPrintable(st.shown()));
    QCOMPARE(st.session().unsavedAnswers(), unsaved);
}

// The next run stops because another branch is open: its last words name the rejection that isn't stored yet.
void TestUnsavedAnswerKept::unstoredRejectionSaidAfterLeaving() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    answerSaved(st);
    if (QTest::currentTestFailed()) return;
    waiting_changes::SongFile other(song);
    QVERIFY(other.run("CREATE TRIGGER mg2900 BEFORE INSERT ON events WHEN NEW.kind = 'candidate.rejected' BEGIN SELECT RAISE(ABORT, 'full'); END"));
    QVERIFY(st.session().rejectRow(firstWaiting(st.session())));
    QVERIFY(st.doc().workspaceService()->createBranch("Other", ws::BranchKind::Alternative, "main", ws::Actor::user()).ok());
    auto model = std::make_shared<StandIn>();
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(st.shown()));
    QTRY_VERIFY_WITH_TIMEOUT(model->sent.load() == 1, 120000);
    {  // closing during the run, while only the rejection waits
        Answers ask({QStringLiteral("Go back")});
        QVERIFY(!st.window->close());
        QCOMPARE(ask.texts.size(), 1);
        QVERIFY2(ask.texts[0].contains(QStringLiteral("1 rejection of a change")) && !ask.texts[0].contains(QStringLiteral("AI answer")), qPrintable(ask.texts[0]));
        QCOMPARE(st.window->statusText(), QStringLiteral("Not closed: a rejection isn't saved in the song."));
    }
    QString why;
    QVERIFY2(st.doc().switchBranch(QStringLiteral("Other"), nullptr, &why), qPrintable(why));
    model->release = true;
    waitIdle(st.session());
    QCOMPARE(st.session().unstoredRejections(), 1);  // a new session doesn't drop it
    QVERIFY2(st.shown().contains(QStringLiteral("A rejection isn't stored yet")), qPrintable(st.shown()));
    QVERIFY(other.run("DROP TRIGGER mg2900"));
    Answers none({});
    QVERIFY(st.window->close());
    QCOMPARE(st.session().unstoredRejections(), 0);
}

MG_QTEST_MAIN(test_unsaved_answer_kept, TestUnsavedAnswerKept)
#include "test_unsaved_answer_kept.moc"
