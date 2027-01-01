#pragma once
// MG-3665: "ask for N songs" in the studio. A Create sentence with a count and a known kind ("make 12 funk songs with a
// long intro") opens this view instead of a single Create. It plans the batch through the one planning path
// (mg::factory::planAsk: the MG-3653 pool, the person's words on every brief, MG-3656's plan with a pilot of min(4, N)) in a
// new folder under <studio data>/factory-runs and shows N, the pilot, the prompt sheet, the arm label, the jobs, the
// guard figures and the worst case. Nothing is sent until Approve (never the default button), which records the one
// approval of the exact plan (owner decision 201) and runs the pilot through MG-3656's runner on a worker thread. The
// rest waits for Release. Pause and Stop write the runner's PAUSE and STOP files. Close before Approve sends nothing
// and records no approval. Consent, the usage guard (MG-3662 readings before every send), the spend-refusal stop, no
// silent fallback or switch and no automatic resend are the runner's and stay as they are. MG-4850: while songs are being
// made, Close, X and Esc ask first; FactoryBatchStrip shows a batch whose window is hidden. MG-3661's factory panel
// reaches the same view (setPanelHook), so there is one path and one runner.
#include <QDialog>
#include <QFutureWatcher>
#include <QString>

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>

#include "factory_batch_close.h"
#include "factory_run_hold.h"
#include "midigenesis/ai/cli_send_guard.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/ai/factory_ask.h"
#include "midigenesis/orchestration/factory_ask_plan.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"

class QLabel;
class QListWidget;
class QPushButton;

namespace mg::qt {
class CliStudioRoute;
}

namespace mg::gui {

class NetworkModeButton;

class FactoryAskView : public QDialog {
    Q_OBJECT
public:
    struct Env {
        QString runsFolder;  // <studio data>/factory-runs
        // The factory arm of the chosen AI (route, model, CLI version); a refusal is shown and nothing is planned.
        std::function<Result<mg::ai::factory::Arm>()> arm;
        mg::ai::factory::RouteResolver resolve;
        // MG-3662: a fresh reading before every send on the subscription route (nullopt: the reader failed or is off).
        std::function<std::optional<mg::ai::UsageReading>()> usage;
        // MG-4573 (ruling 356): the same, but no shared reading without a five-hour figure or read before `notBefore` (seconds).
        std::function<std::optional<mg::ai::UsageReading>(std::int64_t notBefore)> usageFull;
        // MG-3929 FR-014 (lead, 2026-12-22): a finished reply's own rate-limit event, written to the login's shared
        // reading (extra usage there holds the batch before its next song); nullopt: the reply had none.
        std::function<std::optional<mg::ai::UsageReading>(const std::string& rawStream)> usageFromReply;
        std::filesystem::path consentStore;   // MG-4365: the window's shared consent file; empty: the person's own
        std::function<std::int64_t()> clock;  // seconds since the epoch; default: the system clock
        QString author;                       // who releases (default: the OS user name)
        // T006: a delivered song opened as a new song (MG-3660's path). Returns "" or the reason. MG-4146: `arm` is the arm
        // the run was planned and made with, not the one chosen when Open is clicked.
        std::function<QString(const QString& title, const std::string& chart, chart::Dialect dialect, const mg::ai::factory::Arm& arm)> openSong;
        FactoryRunHold::FlagFile flagFile;  // MG-4852, tests: a run folder that refuses the STOP or PAUSE file
    };

    FactoryAskView(Env env, QWidget* parent = nullptr);
    ~FactoryAskView() override;

    // Plans the batch in a new run folder (nothing is sent). false with the reason shown when refused.
    bool plan(const mg::ai::BatchRequest& request);
    bool approve();  // the one approval, then the pilot (or all songs when N <= 4) on a worker thread
    bool release();  // records the release and runs the rest
    // MG-4852: true means that the request holds (no further song), also when its file could not be written; the window says so.
    bool pause();
    bool stop();
    bool resume();  // ends a Pause and a Stop; false with the reason shown when a file stays, and the batch is then still held
    bool openDelivered(int cell);  // T006
    // MG-3914: re-reads the song list from the run folder (the MG-3772 liveness rule applies), outside a run step.
    void refreshSongList() { refreshSongs(); }

    bool running() const;
    BatchLeft left() const;  // MG-4850
    bool stopAsked() const { return hold_.stopAsked(); }
    QString askedNote() const { return hold_.note(); }  // why the file of a Stop or Pause could not be written; "" when it was
    // MG-4850: songs or a decision are still to come, so a hidden window is kept and the main window shows the batch.
    bool hasStarted() const { return approved_; }  // MG-4850: songs may be in its folder
    bool unfinished() const { return !state_.isEmpty() && state_ != QLatin1String("planned") && state_ != QLatin1String("done"); }
    // MG-4850 (rulings 326 and 347): nothing runs, songs are left that were never tried (or their number can't be read), and the person
    // didn't press Stop, whatever ended the last step. Such a batch is never given up without the person.
    bool waitsForPerson() const;
    void renew();  // MG-4850: Continue on the Run page may have ended this window's Stop while the window was out of sight
    bool pauseAsked() const { return hold_.pauseAsked(); }
    void holdPause() { hold_.holdPause(); }  // in memory, before the files of any batch are written
    QString stateWords() const;  // "waits for Release", "paused", ...; "" while it runs
    bool waitIdle(int ms);  // test seam: waits for the worker, processing events
    QString runDir() const;
    QString planText() const;
    QString statusText() const;
    QString runState() const { return state_; }  // planned | running | waiting_for_release | done | paused | stopped | incomplete | refused
    QString runCode() const { return code_; }
    int sendsTotal() const { return sendsTotal_; }
    const std::optional<mg::factory::AskPlan>& askPlan() const { return plan_; }

    QPushButton* approveButton() const { return approve_; }
    QPushButton* releaseButton() const { return release_; }
    QPushButton* pauseButton() const { return pause_; }
    QPushButton* stopButton() const { return stop_; }
    QPushButton* openButton() const { return open_; }
    QListWidget* songList() const { return songs_; }

    // The studio's environment for a window: the chosen verb route ("cli": the MG-3588 Claude Code route, its program,
    // model and MG-3662 reader; "api": refused with factory.route_unavailable until MG-3655's factory route is in the
    // studio). Tests replace it (fake Claude Code or the scripted mock).
    static void setEnvSource(std::function<std::optional<Env>(QWidget* window)> source);
    static std::optional<Env> envFor(QWidget* window);
    // The Claude Code part of envFor: arm, routes and usage (a reading before every send, each reply shared) from the
    // studio's route (MG-3929 amendment 001: the tests use this real wiring).
    static Env cliEnv(std::shared_ptr<qt::CliStudioRoute> route);

    // MG-3661 (T009): the factory panel opens the same view for a run it plans; one path, one runner.
    static void setPanelHook(std::function<FactoryAskView*(QWidget* parent)> hook);
    static FactoryAskView* openFromPanel(QWidget* parent);

public slots:
    void reject() override;  // Close, X and Esc

signals:
    void runFinished(const QString& state, const QString& code);
    void batchChanged();  // MG-4850: a step started, a song ended, Stop was asked, or the window was shown or hidden

protected:
    void showEvent(QShowEvent* e) override;
    void hideEvent(QHideEvent* e) override;

private:
    void runStep();
    void finishStep();
    int pilotMissing() const;                 // MG-4866
    void sayHeld();                           // MG-4866: announces a hold, or why it could not be stored
    void refreshSongs();
    void showError(const QString& code, const QString& message);
    void setStatus(const QString& text);
    void showWaiting();                  // MG-4852: Stop or Pause was asked and songs are still going
    void showAsked(const QString& text);  // MG-4852: the request, and why its file could not be written
    void showHeld();                     // MG-4852: the batch is stopped or paused and nothing runs
    QString heldText() const;
    QString lastMomentText() const;  // MG-4852: the songs that were held right before Claude Code (MG-4562), and how to make them; or ""
    void updateButtons();
    std::int64_t now() const;

    Env env_;
    std::optional<mg::factory::AskPlan> plan_;
    std::optional<mg::ai::factory::Arm> arm_;
    std::filesystem::path run_;
    QFutureWatcher<Result<mg::ai::factory::RunResult>> worker_;
    bool endTold_ = true;  // false from a step's start until finishStep(); the worker counts as finished a little before that
    QString state_, code_;
    int sendsTotal_ = 0;
    FactoryRunHold hold_;  // MG-4852
    bool stopShown_ = false;  // MG-4850: the words say that a Stop asked in the studio holds this batch
    bool approved_ = false;
    QLabel* plan_label_ = nullptr;
    QLabel* status_ = nullptr;
    NetworkModeButton* openNetworkMode_ = nullptr;  // MG-4279: under a "Local only" refusal
    QListWidget* songs_ = nullptr;
    QPushButton* approve_ = nullptr;
    QPushButton* release_ = nullptr;
    QPushButton* pause_ = nullptr;
    QPushButton* stop_ = nullptr;
    QPushButton* open_ = nullptr;
    QPushButton* close_ = nullptr;
};

}  // namespace mg::gui
