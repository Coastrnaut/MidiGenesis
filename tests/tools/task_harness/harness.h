#pragma once
// MG-552 task success harness: scripted journeys through the real studio (Studio 2.0 shell) on a real song workspace.
// Scripted automation of the UI; not a usability result. Contract:
// specs/552-mg-552-task-success-harness/contracts/task-success-report.md.
//
// A journey has an untimed setup (direct calls that prepare preconditions) and a timed run that only delivers
// synthetic input (QTest) to the real controls, answers modal dialogs inside their own event loop and ends with
// oracles over the document's committed workspace state. Steps whose control is not reachable in the shell are
// recorded as gaps with the owning feature, never faked. Later features (MG-553..MG-557) add journeys through their own
// register function, called from main.cpp.
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QTemporaryDir>
#include <QTimer>
#include <deque>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "mainwindow.h"
#include "midigenesis/qt/credentials.h"

class QAction;
class QComboBox;
class QMenu;
class QWidget;

namespace mg::harness {

struct Counts {
    int clicks = 0, keyChords = 0, keystrokes = 0, typedChars = 0, dialogs = 0;
    bool operator==(const Counts&) const = default;
};

struct StepRecord {
    QString id, method, outcome, detail, missing, owner;
    bool primary = false;
    Counts counts;
    bool closed = false;
};

struct OracleRecord {
    QString name;
    bool ok = false;
    QString detail;
};

struct AcceptanceRecord {  // MG-553: one acceptance condition of a journey run
    QString condition, status, evidence;  // status: met | not_met | gap
};

struct RunRecord {
    int index = 0;
    std::vector<AcceptanceRecord> acceptance;
    QString outcome;
    std::optional<double> elapsedMs;
    std::vector<StepRecord> steps;
    std::vector<OracleRecord> oracles;
    QStringList errors;
};

class Harness;

// MG-553: how the studio is opened before a journey. Workspace: on the run's new song workspace folder (untimed).
// Legacy: without a workspace folder, the default first launch (untimed). Timed: not opened; the journey opens it as a
// counted launch step.
enum class Launch { Workspace, Legacy, Timed };

struct Journey {
    QString id, title, goal, feature;
    std::function<void(Harness&)> setup;  // untimed preconditions (direct calls allowed); the studio is already open
    std::function<void(Harness&)> run;    // timed: input to the real controls, then oracles
    Launch launch = Launch::Workspace;
    bool keepCredentials = false;  // MG-606: the run's credential store keeps what is written (fake keys only)
};

class Harness : public QObject {
public:
    Harness();
    ~Harness() override;

    // ---- lifecycle (used by the runner and by journeys that close and reopen the studio)
    gui::MainWindow::Options options(bool withWorkspace = true) const;
    gui::MainWindow& openStudio(bool withWorkspace = true);  // on the run's song workspace folder, or legacy (first launch)
    // MG-553: the run's credential store counts reads and writes (it stays empty: nothing can be read back).
    int credentialReads() const;
    int credentialWrites() const;
    int credentialsHeld() const;  // MG-606: items held by a keeping store (0 for the default empty store)
    void acceptance(const QString& condition, const QString& status, const QString& evidence);
    void closeStudio();             // normal close path (File > Quit semantics without input)
    gui::MainWindow* studio() const { return mw_.get(); }
    gui::StudioDocument* doc() const;
    QString songFolder() const;
    QString runFolder() const;  // temporary folder of the current run
    const QString& planText() const { return planText_; }
    void setPlanText(QString t) { planText_ = std::move(t); }

    // ---- steps (timed part)
    void step(const char* id, const char* method, bool primary);
    void ok(const QString& detail = {});
    void error(const QString& detail);
    void refusedExpected(const QString& detail);
    void gap(const char* id, const QString& missing, const char* owner);  // a whole step that cannot be performed
    // ---- input (counted on the open step)
    void click(QWidget* w, QPoint p = QPoint(-1, -1));
    void chord(QWidget* w, int key, Qt::KeyboardModifiers mods = Qt::NoModifier);
    void type(QWidget* w, const QString& text);
    bool menu(const char* actionObjectName);  // clicks the menu-bar title, any submenu entries and the item
    bool chooseInCombo(QComboBox* box, int index);  // clicks the box, then Home/End, Down and Return in its open list
    // The next dialog goes to this handler. With `name`, its objectName, any other dialog is an error (MG-5296).
    void expectDialog(std::function<void(QWidget*)> handler, const QString& name = {});
    // MG-5296: a dialog that the journey opens and looks at itself. The poll may miss it when another one soon covers it, so it takes
    // no handler. The name stands for one widget: the first that the poll sees, or the one that the journey names once it has it.
    // Another one with that name is unexpected.
    void ownDialog(const QString& name) { own_.push_back({name, {}, false}); }
    void ownDialog(QWidget* w);
    bool waitFor(const std::function<bool()>& pred, int ms, const QString& what);  // not an interaction
    QWidget* keyTarget();
    // ---- oracles
    void oracle(const QString& name, bool ok, const QString& detail = {});
    void setupFailed(const QString& why) {  // a precondition could not be prepared: the run is skipped and failed
        if (run_) run_->errors << QStringLiteral("setup: ") + why;
    }
    bool failed() const;
    // waits until the document stored its pending edits (debounce) without input; false on timeout
    bool waitCommitted(int ms = 5000);

    // ---- runner
    RunRecord runJourney(const Journey& j, int index, bool timed);
    static void settle();

protected:
    bool eventFilter(QObject* o, QEvent* e) override;

private:
    QString planText_;
    QTimer poll_;
    std::unique_ptr<QTemporaryDir> tmp_;
    std::shared_ptr<qt::CredentialStore> credentials_;  // per run (survives a reopen within the run)
    std::unique_ptr<gui::MainWindow> mw_;
    RunRecord* run_ = nullptr;
    StepRecord* cur_ = nullptr;
    bool timing_ = false;
    bool inSetup_ = false;
    QElapsedTimer timer_;
    bool inHandler_ = false;
    QPointer<QWidget> lastModal_;
    struct Handler {
        std::function<void(QWidget*)> run;
        QString name;
    };
    std::deque<Handler> handlers_;
    struct Own {
        QString name;
        QPointer<QWidget> widget;
        bool known;
    };
    std::vector<Own> own_;
    std::vector<QPointer<QWidget>> handledModals_;  // MG-606: modals handled in this run
    StepRecord* open();
    void closeOpen();
    void pollModal();
    void reactivate();
};

// Journey registration (one function per feature).
void registerBaseJourneys(std::vector<Journey>& out);  // MG-552: first_song, edit, arrangement, compare, restore, resume
void registerNewUserJourneys(std::vector<Journey>& out);  // MG-553: new_user, new_user_workspace
void registerProfessionalJourneys(std::vector<Journey>& out);  // MG-554: professional
void registerGuidedJourneys(std::vector<Journey>& out);  // MG-555: guided
void registerCollaborativeJourneys(std::vector<Journey>& out);  // MG-556: collaborative
void registerAutonomousJourneys(std::vector<Journey>& out);  // MG-557: autonomous
void registerRound4Journeys(std::vector<Journey>& out);  // MG-606: r4_* (start screen, connections, AI song, tool loop, tabs, review)

// Shared helpers for journeys.
int noteCount(const Composition& c);
std::string songJson(const Composition& c);
Composition sampleSong(std::uint64_t seed);  // a deterministic multi-section song for preconditions
bool setupSong(Harness& h, std::uint64_t seed, const QString& label);  // untimed: one committed version

QJsonObject toJson(const RunRecord& r);
QJsonObject countsJson(const Counts& c, int primary = -1, int steps = -1);

}  // namespace mg::harness
