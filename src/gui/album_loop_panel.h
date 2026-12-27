#pragma once
// MG-1596 (CAP-0218 AC-3): the studio's album loop panel. It runs the autonomous album loop (offline, draft branches
// only, main never changes) on a worker thread with its own store connection, and while it runs refreshes, every
// 250 ms and once at the end, the anytime curve, decision log and fault counts from the run's stored decision records
// through the screen's connection. The view is composer::albumLoopView, the same one `studio auto album-status` prints,
// so the panel never draws anything the records do not hold.
#include <QWidget>
#include <functional>
#include <memory>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/service.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QThread;
class QTimer;

namespace mg::composer {
struct AlbumRunOptions;
}

namespace mg::gui {

class AlbumLoopPanel : public QWidget {
    Q_OBJECT
public:
    using StoreFactory = std::function<Result<std::unique_ptr<ws::WorkspaceStore>>()>;
    // `song` is the screen thread's workspace service (reads); `workerStore` opens a store on the worker thread.
    AlbumLoopPanel(ws::WorkspaceService* song, StoreFactory workerStore, QWidget* parent = nullptr);
    ~AlbumLoopPanel() override;

    void setBriefPath(const QString& path);
    // MG-1544: read when a run starts; the tracks of a run are new songs (without it: on).
    void setPadBassGuard(std::function<bool()> guard) { padBassGuard_ = std::move(guard); }
    // The refresh interval while a run is going (default 250 ms); tests use 0 to refresh on every event-loop pass.
    void setRefreshIntervalMs(int ms);
    // MG-4262: fills the lists from a view of composer::albumLoopView; a run without a missing song or a warning shows no notes.
    void showView(const Json& view);
    // The outcome in words where the stored word is no plain one ("tracks_missing"); any other as it is.
    static QString outcomeText(const QString& outcome);
    // Starts a run of the brief at the brief path. False (with the reason in the status) when the brief cannot be read
    // or parsed, a run is already going, or no writable workspace is attached; nothing is written then.
    bool start();
    bool running() const { return thread_ != nullptr; }
    int albumRun() const { return run_; }             // 0 until the run's album branch exists
    int refreshes() const { return refreshes_; }      // view refreshes that read records
    const Json& view() const { return view_; }        // the last view shown
    QString statusText() const;
    QString outcome() const { return outcome_; }
    // MG-4237: exactly the options the last started run was given (null before the first), so that a check can judge a run
    // by the rules a person gets in this window.
    std::shared_ptr<const composer::AlbumRunOptions> runOptions() const { return runOptions_; }

    QListWidget* curveList() const { return curve_; }
    QListWidget* decisionList() const { return decisions_; }
    QListWidget* faultList() const { return faults_; }
    QListWidget* noteList() const { return notes_; }  // MG-4262: missing songs and warnings, hidden when there are none

signals:
    void finished(bool ok);

private:
    std::function<bool()> padBassGuard_;
    bool refresh();  // false when the records of the run cannot be read
    QString albumIdText() const;  // MG-3038
    void onDone(bool ok, int run, const QString& outcome, const QString& error);
    int highestAlbumRun();

    ws::WorkspaceService* song_;
    StoreFactory workerStore_;
    QLineEdit* brief_ = nullptr;
    QPushButton* runButton_ = nullptr;
    QListWidget* curve_ = nullptr;
    QListWidget* decisions_ = nullptr;
    QListWidget* faults_ = nullptr;
    QLabel* notesTitle_ = nullptr;
    QListWidget* notes_ = nullptr;
    QLabel* status_ = nullptr;
    QTimer* timer_ = nullptr;
    QThread* thread_ = nullptr;
    int baseRun_ = 0;
    int run_ = 0;
    int refreshes_ = 0;
    Json view_;
    QString outcome_;
    std::shared_ptr<const composer::AlbumRunOptions> runOptions_;
};

}  // namespace mg::gui
