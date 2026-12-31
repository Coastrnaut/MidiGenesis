// MG-5402: closing the studio while another program holds the song. The writes of a close wait 5 s together, not each for itself,
// and none is left out. The person's way: the studio window offscreen, its own close, the buttons of the questions. The AI is a
// scripted stand-in; nothing is sent over a network. The other program is a second connection, on a thread of its own, that holds
// the song file's write lock. The checks count how long each write was allowed to wait (watchWritesForTest), not the clock.
//   firstQuestionComesSoon      an unsaved answer and three AI sessions: 5000 ms before each question and a short wait for each later
//                               write, every write tried
//   editOnItsWayCounts          a save that is on its way uses up the shared time too
//   editIsTriedOnceMore         an edit whose save was on its way at the first question is tried once more before the next one
//   shortHoldSavesAll           the song is let go after 2 s: saved, no question
//   freeBetweenWrites           let go after the first write gave up: the later ones are stored; Retry save has its own 5000 ms
//   automaticSavesTryBriefly    250 ms while the question is open, 5000 ms after Go back; then the answer is stored
//   automaticSaveComesLater     a draft and an edit that are due beside the question: the edit isn't handed to the background
//                               thread, no "not saved" is told, and the edit lies in the file of the kept edits; once the
//                               song is free both are stored without the person's help, and the file goes
//   automaticSaveComesLaterOnTheWindowsThread   the same with the edit stored on the window's thread
//   waitingEditIsKeptAtOnce     an edit that isn't due yet when a question opens is in that file from the first moment
//   normalCloseLeavesNoFile     that file is there while the question is open; after the close it is gone, and the next start of
//                               the studio asks nothing and has nothing to recover
//   discardedEditIsGone         "Close anyway (discard)": the file goes with the edit, and the next start offers nothing to put back
//   keptEditIsOfferedAfterAnEnd a second studio is killed while the question is open: the next start offers the edit, and Put them
//                               back brings it back
//   endInTheFirstWait           the same with the second studio killed before any question, while its close waits for the song
//   putOffSaveRunsAtOnce        the person stays: the save starts in the window's next turn, not a second or a checkpoint later
//   arrivingAnswerKeepsItsWait  an answer that arrives while a question is open waits 5000 ms as always
#include "mg_test_main.h"
#include <QAction>
#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QLabel>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <vector>

#include "composer_session.h"
#include "document.h"
#include "mainwindow.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/workspace/kept_edits.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/startup_recovery.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"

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

// Another program that holds the song file, until release() or the given time.
class Hold {
public:
    explicit Hold(const QString& song) {
        std::promise<bool> begun;
        auto held = begun.get_future();
        thread_ = std::thread([this, song, &begun] {
            const QString name = QStringLiteral("mg5402_hold_%1").arg(++count_);
            {
                QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
                db.setDatabaseName(QDir(song).filePath(QString::fromUtf8(ws::kDatabaseFileName)));
                begun.set_value(db.open() && QSqlQuery(db).exec(QStringLiteral("BEGIN IMMEDIATE")));
                std::unique_lock l(mutex_);
                while (!free_) {
                    if (!until_) changed_.wait(l);
                    else if (changed_.wait_until(l, *until_) == std::cv_status::timeout) break;
                }
                QSqlQuery(db).exec(QStringLiteral("ROLLBACK"));
                db.close();
            }
            QSqlDatabase::removeDatabase(name);
        });
        held_ = held.get();
    }
    ~Hold() { release(); }
    bool held() const { return held_; }
    void releaseIn(int ms) {
        const std::lock_guard l(mutex_);
        until_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
        changed_.notify_all();
    }
    void release() {
        {
            const std::lock_guard l(mutex_);
            free_ = true;
            changed_.notify_all();
        }
        if (thread_.joinable()) thread_.join();
    }

private:
    inline static std::atomic<int> count_{0};
    std::mutex mutex_;
    std::condition_variable changed_;
    bool free_ = false, held_ = false;
    std::optional<std::chrono::steady_clock::time_point> until_;
    std::thread thread_;
};

// The studio window over a song folder. `writes`: every attempt of the window's own connection to write into the song.
struct Studio {
    struct Write {
        int allowedMs;
        bool began;
    };
    QTemporaryDir files;
    std::vector<Write> writes;
    std::function<void()> onBusy;  // after a write that gave up
    std::unique_ptr<MainWindow> window;
    explicit Studio(const QString& song, int checkpointMs = 60000, int debounceMs = 500, bool asksAtTheStart = false) {
        MainWindow::Options o;
        o.settingsFile = files.filePath("settings.ini");
        o.journalPath = files.filePath("recovery.mgj");
        o.libraryPath = files.filePath("library.sqlite");
        o.autosaveMs = 0;
        o.autosaveDebounceMs = debounceMs;
        o.checkpointIntervalMs = checkpointMs;
        o.audioDevice = false;
        o.workspaceDir = song;
        o.workspaceRecoveryPrompt = asksAtTheStart;
        window = std::make_unique<MainWindow>(o);
        window->show();
        auto* store = dynamic_cast<ws::SqliteWorkspaceStore*>(&doc().workspaceService()->store());
        if (store)
            store->watchWritesForTest([this](int allowedMs, bool began) {
                writes.push_back({allowedMs, began});
                if (!began && onBusy) onBusy();
            });
    }
    StudioDocument& doc() { return *window->document(); }
    ComposerSessionService& session() { return *window->composerSession()->service(); }
    QString shown() { return window->composerSession()->findChild<QLabel*>("sessionStatus")->text(); }
};

// Presses the buttons of the closing questions, one per question, and notes which writes were tried before and beside each.
struct Answers {
    struct Question {
        QString text;
        std::size_t shownAt, pressedAt;  // places in Studio::writes
    };
    Studio& studio;
    QStringList next;
    std::vector<Question> questions;
    std::function<void()> beforePress;
    QMessageBox* last = nullptr;
    QTimer timer;
    Answers(Studio& s, const QStringList& presses) : studio(s), next(presses) {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || !box->isVisible() || box == last) return;
            last = box;
            QObject::connect(box, &QDialog::finished, &timer, [this] { last = nullptr; });  // the next one may get the same address
            questions.push_back({box->text() + QLatin1Char('\n') + box->informativeText(), studio.writes.size(), 0});
            const QString press = next.isEmpty() ? QString() : next.takeFirst();
            QTimer::singleShot(0, box, [this, box, press] {
                if (beforePress) beforePress();
                questions.back().pressedAt = studio.writes.size();
                for (QAbstractButton* b : box->buttons())
                    if (!press.isEmpty() && b->text().remove(QLatin1Char('&')) == press) return b->click();
                QTest::keyClick(box, Qt::Key_Escape);
            });
        });
        timer.start();
    }
    // The waits allowed to the writes before question `n`, since the answer of the one before.
    std::vector<int> waitsBefore(std::size_t n) const {
        std::vector<int> out;
        for (std::size_t i = n == 0 ? 0 : questions[n - 1].pressedAt; i < questions[n].shownAt; ++i) out.push_back(studio.writes[i].allowedMs);
        return out;
    }
};

QString waitsText(const std::vector<int>& waits) {
    QStringList out;
    for (const int w : waits) out << QString::number(w);
    return QStringLiteral("allowed waits in ms: ") + (out.isEmpty() ? QStringLiteral("none") : out.join(QStringLiteral(", ")));
}

// 5000 ms together, and 250 ms for each later write, 1000 ms together at most.
bool together(const std::vector<int>& waits) {
    int sum = 0;
    for (const int w : waits) sum += w;
    return sum <= 6000;
}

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

// A run whose answer arrives while the song file is held: listed for approval, not saved.
void answerNotSaved(Studio& st, const QString& song, std::unique_ptr<Hold>& hold, std::shared_ptr<StandIn>& model) {
    model = std::make_shared<StandIn>();
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(st.shown()));
    QTRY_VERIFY_WITH_TIMEOUT(model->sent.load() == 1, 120000);
    hold = std::make_unique<Hold>(song);
    QVERIFY(hold->held());
    model->release = true;
    waitIdle(st.session());
    QVERIFY2(waiting(st.session()) >= 1, qPrintable(st.shown()));
    QVERIFY2(st.shown().contains(QStringLiteral("not saved yet")), qPrintable(st.shown()));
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
// AI sessions of the song with a step that runs: a close marks each of them.
bool openSessions(Studio& st, int count) {
    orch::SessionService service(st.doc().workspaceService()->store());
    for (int i = 0; i < count; ++i) {
        orch::DurableSessionConfig cfg;
        cfg.branch = "main";
        auto made = service.create(cfg, orch::planSongDag({{"a", 1, 8}}).value(), orch::TaskActor::user());
        if (!made.ok()) return false;
        const auto form = made->task("form@song")->record.id;
        using enum orch::TaskState;
        if (!service.transition(form, Queued, 0, Ready, orch::TaskActor::systemActor(), "").ok() ||
            !service.transition(form, Ready, 1, Running, orch::TaskActor::systemActor(), "").ok())
            return false;
    }
    return true;
}
int interrupted(Studio& st) {
    orch::SessionService service(st.doc().workspaceService()->store());
    const auto all = service.list();
    if (!all.ok()) return -1;
    return static_cast<int>(std::count_if(all->begin(), all->end(), [](const auto& s) { return s.status == ws::SessionStatus::Interrupted; }));
}

bool personEdits(Studio& st) {
    return st.doc().apply(QStringLiteral("the person's edit"), [](Composition& c) {
        c.title = "Edited by the person";
        return okStatus();
    });
}
// The edits that lie in the song folder in case the program is ended: the text of the one file, or how many there are.
QString keptEdits(const QString& song) {
    const QDir folder(QDir(song).filePath(QString::fromUtf8(ws::kKeptEditsFolder)));
    const QStringList files = folder.entryList({QStringLiteral("*.json")}, QDir::Files);
    if (files.size() != 1) return QStringLiteral("%1 files").arg(files.size());
    QFile f(folder.filePath(files.front()));
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QStringLiteral("not readable");
}
const QString kNoFile = QStringLiteral("0 files");
const QString kNotSaved = QStringLiteral("Your latest changes could not be saved");
const QString kOffer = QStringLiteral("An earlier session of this song ended with edits that could not be saved.");
const char* kChildDir = "MG_5402_CHILD_DIR";

// A second studio, in this program's own child: the test ends it by force.
void startChild(QProcess& child, const QString& root, const char* slot) {
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QString::fromLatin1(kChildDir), root);
    for (const char* name : {"TEMP", "TMP", "TMPDIR"}) env.insert(QString::fromLatin1(name), QDir::toNativeSeparators(root));
    child.setProcessEnvironment(env);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    child.start(QCoreApplication::applicationFilePath(), {QStringLiteral("test_mg5402_close_held_song"), QString::fromLatin1(slot)});
}
// The child says how far it is with an empty file.
void sayHere(const QString& root, const char* name) {
    QFile f(QDir(root).filePath(QString::fromLatin1(name)));
    QVERIFY(f.open(QIODevice::WriteOnly));
}

// The boxes of a start of the studio. "Recover" and "Put them back" are pressed; any other box is answered with Escape.
struct NextStart {
    QStringList asked;
    QMessageBox* last = nullptr;
    QTimer timer;
    NextStart() {
        timer.setInterval(20);
        QObject::connect(&timer, &QTimer::timeout, [this] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            if (!box || !box->isVisible() || box == last) return;
            last = box;
            QObject::connect(box, &QDialog::finished, &timer, [this] { last = nullptr; });  // the next one may get the same address
            asked << box->text() + QLatin1Char('\n') + box->informativeText();
            for (QAbstractButton* b : box->buttons()) {
                const QString text = b->text().remove(QLatin1Char('&'));
                if (text == QStringLiteral("Recover") || text == QStringLiteral("Put them back")) return b->click();
            }
            QTest::keyClick(box, Qt::Key_Escape);
        });
        timer.start();
    }
    QString all() const { return asked.join(QStringLiteral(" | ")); }
};
}  // namespace

class TestMg5402CloseHeldSong : public QObject {
    Q_OBJECT
private slots:
    void firstQuestionComesSoon();
    void editOnItsWayCounts();
    void editIsTriedOnceMore();
    void shortHoldSavesAll();
    void freeBetweenWrites();
    void automaticSavesTryBriefly();
    void automaticSaveComesLater();
    void automaticSaveComesLaterOnTheWindowsThread();
    void waitingEditIsKeptAtOnce();
    void normalCloseLeavesNoFile();
    void discardedEditIsGone();
    void keptEditIsOfferedAfterAnEnd();
    void childAsksThenWaits();  // only as the process that keptEditIsOfferedAfterAnEnd starts
    void endInTheFirstWait();
    void childClosesAndWaits();  // only as the process that endInTheFirstWait starts
    void putOffSaveRunsAtOnce();
    void arrivingAnswerKeepsItsWait();

private:
    void saveComesLater(bool inTheBackground);
    void nextStartOffersTheEdit(const QString& song);
};

void TestMg5402CloseHeldSong::firstQuestionComesSoon() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    QVERIFY(openSessions(st, 3));
    std::unique_ptr<Hold> hold;
    std::shared_ptr<StandIn> model;
    answerNotSaved(st, song, hold, model);
    if (QTest::currentTestFailed()) return;
    const int open = waiting(st.session());
    st.writes.clear();
    Answers answers(st, {QStringLiteral("Discard the answer"), QStringLiteral("Cancel")});
    QVERIFY(!st.window->close());
    QCOMPARE(answers.questions.size(), std::size_t(2));
    const auto first = answers.waitsBefore(0), second = answers.waitsBefore(1);
    qInfo().noquote() << "before the first question," << waitsText(first);
    qInfo().noquote() << "before the second question," << waitsText(second);
    QCOMPARE(first.size(), std::size_t(2));  // the change and the session's record: both tried
    QCOMPARE(first.front(), 5000);
    QVERIFY2(together(first), qPrintable(waitsText(first)));
    QVERIFY2(answers.questions[1].text.startsWith(kNotSaved), qPrintable(answers.questions[1].text));
    QCOMPARE(second.size(), std::size_t(3));  // the three sessions
    QCOMPARE(second.front(), 5000);           // after the question the whole time again
    QVERIFY2(together(second), qPrintable(waitsText(second)));
    QCOMPARE(waiting(st.session()), open);
    hold->release();
}

void TestMg5402CloseHeldSong::editOnItsWayCounts() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    Hold hold(song);
    QVERIFY(hold.held());
    QVERIFY(personEdits(st));
    QVERIFY2(QTest::qWaitFor([&] { return st.doc().storeInFlight(); }, 10000), "the edit was not handed to the background thread");
    st.writes.clear();
    Answers answers(st, {QStringLiteral("Cancel")});
    QVERIFY(!st.window->close());
    QCOMPARE(answers.questions.size(), std::size_t(1));
    const auto waits = answers.waitsBefore(0);
    qInfo().noquote() << "after a save on its way," << waitsText(waits);
    QCOMPARE(waits.size(), std::size_t(2));  // the short look, and the edit once more
    QCOMPARE(waits.front(), 250);
    QVERIFY2(waits.back() < 3000, qPrintable(waitsText(waits)));
    QCOMPARE(QString::fromStdString(st.doc().comp().title), QStringLiteral("Edited by the person"));
    hold.release();
}

void TestMg5402CloseHeldSong::editIsTriedOnceMore() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    std::unique_ptr<Hold> hold;
    std::shared_ptr<StandIn> model;
    answerNotSaved(st, song, hold, model);
    if (QTest::currentTestFailed()) return;
    QVERIFY(personEdits(st));
    QVERIFY2(QTest::qWaitFor([&] { return st.doc().storeInFlight(); }, 10000), "the edit was not handed to the background thread");
    st.writes.clear();
    Answers answers(st, {QStringLiteral("Discard the answer"), QStringLiteral("Cancel")});
    QVERIFY(!st.window->close());
    QCOMPARE(answers.questions.size(), std::size_t(2));
    const auto second = answers.waitsBefore(1);
    qInfo().noquote() << "before the second question," << waitsText(second);
    QCOMPARE(second.size(), std::size_t(1));  // the edit once more
    QVERIFY2(answers.questions[1].text.startsWith(kNotSaved), qPrintable(answers.questions[1].text));
    QCOMPARE(QString::fromStdString(st.doc().comp().title), QStringLiteral("Edited by the person"));
    hold->release();
}

void TestMg5402CloseHeldSong::shortHoldSavesAll() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    int open = 0;
    {
        Studio st(song);
        std::unique_ptr<Hold> hold;
        std::shared_ptr<StandIn> model;
        answerNotSaved(st, song, hold, model);
        if (QTest::currentTestFailed()) return;
        open = waiting(st.session());
        QVERIFY(personEdits(st));
        Answers none(st, {});
        hold->releaseIn(2000);
        QVERIFY(st.window->close());
        QCOMPARE(none.questions.size(), std::size_t(0));
    }
    QCOMPARE(keptEdits(song), kNoFile);
    QCOMPARE(listedOnReopening(song), open);
    StudioDocument again;
    QVERIFY(again.attachWorkspace(song).ok());
    QCOMPARE(QString::fromStdString(again.comp().title), QStringLiteral("Edited by the person"));
}

void TestMg5402CloseHeldSong::freeBetweenWrites() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    {
        Studio st(song);
        QVERIFY(openSessions(st, 2));
        Hold hold(song);
        QVERIFY(hold.held());
        QVERIFY(personEdits(st));
        st.writes.clear();
        st.onBusy = [&] {
            if (st.writes.back().allowedMs > 250) hold.release();  // not after the short look
        };
        Answers answers(st, {QStringLiteral("Retry save")});
        int marked = -1;
        answers.beforePress = [&] { marked = interrupted(st); };
        QVERIFY(st.window->close());
        QCOMPARE(answers.questions.size(), std::size_t(1));
        const auto first = answers.waitsBefore(0);
        qInfo().noquote() << "let go after the first write," << waitsText(first);
        QCOMPARE(first.size(), std::size_t(4));  // the short look; the edit gives up; both sessions are stored
        QVERIFY2(together(first), qPrintable(waitsText(first)));
        QCOMPARE(marked, 2);
        QVERIFY(st.writes.size() > answers.questions[0].pressedAt);
        QCOMPARE(st.writes[answers.questions[0].pressedAt].allowedMs, 5000);  // Retry save
    }
    StudioDocument again;
    QVERIFY(again.attachWorkspace(song).ok());
    QCOMPARE(QString::fromStdString(again.comp().title), QStringLiteral("Edited by the person"));
}

void TestMg5402CloseHeldSong::automaticSavesTryBriefly() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song, 2000);
    std::unique_ptr<Hold> hold;
    std::shared_ptr<StandIn> model;
    answerNotSaved(st, song, hold, model);
    if (QTest::currentTestFailed()) return;
    const int open = waiting(st.session());
    {
        st.writes.clear();
        Answers answers(st, {QStringLiteral("Go back")});
        answers.beforePress = [&] {
            const std::size_t from = st.writes.size();
            (void)QTest::qWaitFor([&] { return st.writes.size() >= from + 2; }, 20000);
        };
        QVERIFY(!st.window->close());
        QCOMPARE(answers.questions.size(), std::size_t(1));
        std::vector<int> beside;
        for (std::size_t i = answers.questions[0].shownAt; i < answers.questions[0].pressedAt; ++i) beside.push_back(st.writes[i].allowedMs);
        qInfo().noquote() << "beside the question," << waitsText(beside);
        QVERIFY2(beside.size() >= 2, "no automatic save was tried while the question was open");
        QVERIFY2(std::all_of(beside.begin(), beside.end(), [](int w) { return w <= 250; }), qPrintable(waitsText(beside)));
    }
    st.writes.clear();
    QVERIFY(QTest::qWaitFor([&] { return !st.writes.empty(); }, 20000));
    QCOMPARE(st.writes.front().allowedMs, 5000);  // after Go back as always
    hold->release();
    st.window->findChild<QAction*>("actionRetrySave")->trigger();
    QTRY_VERIFY2_WITH_TIMEOUT(st.shown().contains(QStringLiteral("saved in the song now")), qPrintable(st.shown()), 30000);
    QCOMPARE(waiting(st.session()), open);
}

void TestMg5402CloseHeldSong::automaticSaveComesLater() { saveComesLater(true); }
void TestMg5402CloseHeldSong::automaticSaveComesLaterOnTheWindowsThread() { saveComesLater(false); }

void TestMg5402CloseHeldSong::saveComesLater(bool inTheBackground) {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song, 2000);
    if (!inTheBackground) st.doc().setOffThreadStoreAllowed(false);
    QCOMPARE(st.doc().storesOffUiThread(), inTheBackground);
    auto model = std::make_shared<StandIn>();
    model->stepwise = true;
    model->paid = true;
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(st.shown()));
    QVERIFY2(answerArrived(st, *model, [&] { return st.session().statusText().contains(QStringLiteral("stored so far")); }), "no answer was stored");
    QVERIFY(st.doc().saveView().state != ws::SaveState::Failed);
    bool toldFailed = false, handedOver = false;
    QObject::connect(&st.doc(), &StudioDocument::saveStateChanged, st.window.get(), [&] {
        toldFailed = toldFailed || st.doc().saveView().state == ws::SaveState::Failed;
        handedOver = handedOver || st.doc().storeInFlight();
    });
    Answers answers(st, {QStringLiteral("Keep the window open")});
    std::vector<int> beside;
    bool held = false, edited = false, failed = true, handedOverWhileHeld = true, stored = false;
    QString keptWhileHeld, keptAfterwards;
    answers.beforePress = [&] {
        {
            const Hold hold(song);
            held = hold.held();
            st.writes.clear();
            edited = personEdits(st) && st.doc().setDraftDirty(QStringLiteral("mgl.source"), QStringLiteral("MGL 1")).ok();
            (void)QTest::qWaitFor([&] { return st.writes.size() >= 2; }, 20000);
            for (const auto& w : st.writes) beside.push_back(w.allowedMs);
            failed = st.doc().saveView().state == ws::SaveState::Failed;
            handedOverWhileHeld = handedOver;
            keptWhileHeld = keptEdits(song);
        }
        stored = QTest::qWaitFor([&] { return st.doc().saveView().state == ws::SaveState::Saved; }, 20000);
        keptAfterwards = keptEdits(song);
    };
    QVERIFY(!st.window->close());
    qInfo().noquote() << "beside the question," << waitsText(beside);
    QVERIFY(held && edited);
    QVERIFY2(beside.size() >= 2, "no automatic save was due while the question was open");
    QVERIFY2(std::all_of(beside.begin(), beside.end(), [](int w) { return w <= 250; }), qPrintable(waitsText(beside)));
    QVERIFY2(!handedOverWhileHeld, "the edit was handed to the background thread while the song was held");
    QVERIFY2(keptWhileHeld.contains(QStringLiteral("Edited by the person")), qPrintable(keptWhileHeld.left(300)));
    QVERIFY2(!failed && !toldFailed, qPrintable(QString::fromStdString(st.doc().saveBadge().text)));
    QVERIFY2(stored, "the edit was not stored after the song was free");
    QCOMPARE(keptAfterwards, kNoFile);
    model->allowed = 1000;
    waitIdle(st.session());
}

void TestMg5402CloseHeldSong::waitingEditIsKeptAtOnce() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song, 60000, 2000);
    auto model = std::make_shared<StandIn>();
    model->stepwise = true;
    model->paid = true;
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(st.shown()));
    QVERIFY2(answerArrived(st, *model, [&] { return st.session().statusText().contains(QStringLiteral("stored so far")); }), "no answer was stored");
    Answers answers(st, {QStringLiteral("Keep the window open")});
    QString kept;
    Hold hold(song);  // so the edit waits on a slow machine too
    QVERIFY(hold.held());
    answers.beforePress = [&] {
        kept = keptEdits(song);
        hold.release();
    };
    QVERIFY(personEdits(st));  // due in 2 s
    QVERIFY(!st.window->close());
    QCOMPARE(answers.questions.size(), std::size_t(1));
    QVERIFY2(kept.contains(QStringLiteral("Edited by the person")), qPrintable(kept.left(300)));
    QTRY_VERIFY_WITH_TIMEOUT(st.doc().saveView().state == ws::SaveState::Saved, 20000);
    QCOMPARE(keptEdits(song), kNoFile);
    model->allowed = 1000;
    waitIdle(st.session());
}

void TestMg5402CloseHeldSong::normalCloseLeavesNoFile() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    {
        Studio st(song, 60000, 2000);
        std::unique_ptr<Hold> hold;
        std::shared_ptr<StandIn> model;
        answerNotSaved(st, song, hold, model);
        if (QTest::currentTestFailed()) return;
        QVERIFY(personEdits(st));
        Answers answers(st, {QStringLiteral("Discard the answer")});
        QString kept;
        answers.beforePress = [&] {
            kept = keptEdits(song);
            hold->release();
        };
        QVERIFY(st.window->close());
        QCOMPARE(answers.questions.size(), std::size_t(1));
        QVERIFY2(kept.contains(QStringLiteral("Edited by the person")), qPrintable(kept.left(300)));
        QCOMPARE(keptEdits(song), kNoFile);
    }
    const NextStart start;
    Studio next(song, 60000, 500, true);
    QCoreApplication::processEvents();
    QVERIFY2(start.asked.isEmpty(), qPrintable(start.all()));
    QVERIFY(next.doc().keptEdits().isEmpty());
    QVERIFY(next.doc().recoveryScan() && next.doc().recoveryScan()->condition == ws::SessionCondition::Clean);
    QCOMPARE(QString::fromStdString(next.doc().comp().title), QStringLiteral("Edited by the person"));
}

void TestMg5402CloseHeldSong::discardedEditIsGone() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    QString before;
    {
        Studio st(song, 60000, 2000);
        before = QString::fromStdString(st.doc().comp().title);
        const Hold hold(song);  // until the studio has ended
        QVERIFY(hold.held());
        QVERIFY(personEdits(st));
        Answers answers(st, {QStringLiteral("Close anyway (discard)")});
        QString kept;
        answers.beforePress = [&] { kept = keptEdits(song); };
        QVERIFY(st.window->close());
        QCOMPARE(answers.questions.size(), std::size_t(1));
        QVERIFY2(answers.questions[0].text.startsWith(kNotSaved), qPrintable(answers.questions[0].text));
        QVERIFY2(kept.contains(QStringLiteral("Edited by the person")), qPrintable(kept.left(300)));
        QCOMPARE(keptEdits(song), kNoFile);
        st.window.reset();
    }
    QCOMPARE(keptEdits(song), kNoFile);
    const NextStart start;  // the close was not recorded, so the start may ask to recover the song, as before
    Studio next(song, 60000, 500, true);
    QCoreApplication::processEvents();
    QVERIFY2(!start.all().contains(kOffer) && !start.all().contains(QStringLiteral("edits were not saved and are kept")), qPrintable(start.all()));
    QVERIFY(next.doc().keptEdits().isEmpty());
    QCOMPARE(QString::fromStdString(next.doc().comp().title), before);
}

// The studio that keptEditIsOfferedAfterAnEnd kills: an edit waits for its save, the song is held, and a question is open.
void TestMg5402CloseHeldSong::childAsksThenWaits() {
    const QString root = qEnvironmentVariable(kChildDir);
    if (root.isEmpty()) QSKIP("only as the child of keptEditIsOfferedAfterAnEnd");
    const QString song = QDir(root).filePath("song.mgworkspace");
    Studio st(song, 60000, 2000);
    auto model = std::make_shared<StandIn>();
    model->stepwise = true;
    model->paid = true;
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(st.shown()));
    QVERIFY2(answerArrived(st, *model, [&] { return st.session().statusText().contains(QStringLiteral("stored so far")); }), "no answer was stored");
    Answers answers(st, {QStringLiteral("Keep the window open")});
    const Hold hold(song);
    QVERIFY(hold.held());
    answers.beforePress = [&] {
        sayHere(root, "ready.txt");
        QTest::qWait(15000);  // killed here
    };
    QVERIFY(personEdits(st));
    (void)st.window->close();
    model->allowed = 1000;
    waitIdle(st.session());
}

void TestMg5402CloseHeldSong::keptEditIsOfferedAfterAnEnd() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace"), ready = dir.filePath("ready.txt");
    QProcess child;
    startChild(child, dir.path(), "childAsksThenWaits");
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(ready) || child.state() == QProcess::NotRunning, 120000);
    child.kill();  // only the process this test started
    QVERIFY(child.waitForFinished(30000));
    QVERIFY2(QFile::exists(ready), "the second studio ended before its question was open");
    const QString kept = keptEdits(song);
    QVERIFY2(kept.contains(QStringLiteral("Edited by the person")) && kept.contains(QStringLiteral("not_stored_yet")), qPrintable(kept.left(300)));
    nextStartOffersTheEdit(song);
}

void TestMg5402CloseHeldSong::nextStartOffersTheEdit(const QString& song) {
    const NextStart start;
    Studio next(song, 60000, 500, true);
    QCoreApplication::processEvents();
    const QStringList offers = start.asked.filter(kOffer);
    QVERIFY2(offers.size() == 1 && offers[0].contains(QStringLiteral("the person's edit")), qPrintable(start.all()));
    QCOMPARE(QString::fromStdString(next.doc().comp().title), QStringLiteral("Edited by the person"));
    QCOMPARE(keptEdits(song), kNoFile);
}

// The studio that endInTheFirstWait kills: it closes, and its first write waits for the song. No question is open yet.
void TestMg5402CloseHeldSong::childClosesAndWaits() {
    const QString root = qEnvironmentVariable(kChildDir);
    if (root.isEmpty()) QSKIP("only as the child of endInTheFirstWait");
    const QString song = QDir(root).filePath("song.mgworkspace");
    Studio st(song, 60000, 2000);
    const Hold hold(song);
    QVERIFY(hold.held());
    QVERIFY(personEdits(st));
    st.onBusy = [&] {
        if (st.writes.back().allowedMs > 250) sayHere(root, "waited.txt");  // the save of the edit gave up; the question comes next
    };
    Answers answers(st, {QStringLiteral("Cancel")});
    sayHere(root, "closing.txt");
    (void)st.window->close();
}

void TestMg5402CloseHeldSong::endInTheFirstWait() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    QProcess child;
    startChild(child, dir.path(), "childClosesAndWaits");
    QVERIFY2(child.waitForStarted(30000), qPrintable(child.errorString()));
    const auto ended = [&] { return child.state() == QProcess::NotRunning; };
    (void)QTest::qWaitFor([&] { return keptEdits(song) != kNoFile || QFile::exists(dir.filePath("waited.txt")) || ended(); }, 120000);
    child.kill();  // only the process this test started
    QVERIFY(child.waitForFinished(30000));
    QVERIFY2(QFile::exists(dir.filePath("closing.txt")), "the second studio ended before its close");
    QVERIFY2(!QFile::exists(dir.filePath("waited.txt")), "the edit was in no file while the close waited for the song");
    const QString kept = keptEdits(song);
    QVERIFY2(kept.contains(QStringLiteral("Edited by the person")), qPrintable(kept.left(300)));
    nextStartOffersTheEdit(song);
}

void TestMg5402CloseHeldSong::putOffSaveRunsAtOnce() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);  // the next checkpoint is a minute away
    auto model = std::make_shared<StandIn>();
    model->stepwise = true;
    model->paid = true;
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(st.shown()));
    QVERIFY2(answerArrived(st, *model, [&] { return st.session().statusText().contains(QStringLiteral("stored so far")); }), "no answer was stored");
    bool edited = false, putOff = false, started = false, startedTooSoon = true;
    QObject::connect(&st.doc(), &StudioDocument::saveStateChanged, st.window.get(), [&] { started = started || st.doc().storeInFlight(); });
    QElapsedTimer sinceTheAnswer;
    Answers answers(st, {QStringLiteral("Keep the window open")});
    answers.beforePress = [&] {
        {
            const Hold hold(song);
            st.writes.clear();
            edited = hold.held() && personEdits(st);
            // Pressed right after the due save was put off: without a start of its own the save would come about 1 s later.
            putOff = QTest::qWaitFor([&] { return !st.writes.empty(); }, 20000) && !st.writes.back().began;
        }
        startedTooSoon = started;
        sinceTheAnswer.start();
    };
    QVERIFY(!st.window->close());
    QVERIFY2(edited && putOff && !startedTooSoon, "the save was not put off while the question was open");
    // "At once" is counted in turns of the window, not in time, so a slow machine changes nothing.
    int turns = 0;
    while (!started && turns < 20) {
        QCoreApplication::processEvents();
        ++turns;
    }
    qInfo().noquote() << QStringLiteral("the save started after %1 turns of the window, %2 ms after the answer").arg(turns).arg(sinceTheAnswer.elapsed());
    QVERIFY2(started, "the save did not start when the person stayed");
    QVERIFY(sinceTheAnswer.elapsed() < 5000);  // half the time between two checkpoints
    QTRY_VERIFY_WITH_TIMEOUT(st.doc().saveView().state == ws::SaveState::Saved, 20000);
    QCOMPARE(keptEdits(song), kNoFile);
    model->allowed = 1000;
    waitIdle(st.session());
}

void TestMg5402CloseHeldSong::arrivingAnswerKeepsItsWait() {
    QTemporaryDir dir;
    const QString song = dir.filePath("song.mgworkspace");
    Studio st(song);
    auto model = std::make_shared<StandIn>();
    model->stepwise = true;
    model->paid = true;
    QVERIFY2(st.session().startFromPlanText(QString::fromUtf8(kPlan), toolsOff(), model), qPrintable(st.shown()));
    QVERIFY2(answerArrived(st, *model, [&] { return st.session().statusText().contains(QStringLiteral("stored so far")); }), "no answer was stored");
    std::unique_ptr<Hold> hold;
    st.writes.clear();
    Answers answers(st, {QStringLiteral("Keep the window open")});
    answers.beforePress = [&] {
        hold = std::make_unique<Hold>(song);
        model->allowed = 1000;  // the answers that are asked for arrive now
        (void)QTest::qWaitFor([&] { return std::any_of(st.writes.begin(), st.writes.end(), [](const auto& w) { return !w.began; }); }, 60000);
        hold->release();
    };
    QVERIFY(!st.window->close());
    QCOMPARE(answers.questions.size(), std::size_t(1));
    std::vector<int> gaveUp;
    for (const auto& w : st.writes)
        if (!w.began) gaveUp.push_back(w.allowedMs);
    QVERIFY2(!gaveUp.empty(), "no answer arrived while the question was open");
    QCOMPARE(gaveUp.front(), 5000);
    waitIdle(st.session());
}

MG_QTEST_MAIN(test_mg5402_close_held_song, TestMg5402CloseHeldSong)
#include "test_mg5402_close_held_song.moc"
