#pragma once
// MG-3635 (F26): Qt monitoring and revision review of MGChart experiments. One workspace panel over the shared
// monitor service (midigenesis/workspace/experiment_monitor.h): a run queue with text and state filters, title details, the revision
// tree with the current private selection, a protected diff between two revisions, score explanations per choice,
// evidence links and two safe status controls (Cancel a queued or running run; Roll back a title's selection when its
// generation is unchanged). Every read runs on a worker thread (QtConcurrent); a result that arrives after a newer
// request is dropped, so the UI never shows stale data as current and never blocks on a slow or vanished folder.
// When the folder is unreachable the panel keeps the last rows, marks them stale and reconnects on the next refresh.
// Keyboard: Ctrl+F filter, Escape clears it, Up/Down in the queue, Return opens the selected run's details, F5
// refreshes. Writes only through MonitorSource::requestCancel and MonitorSource::rollback, each after confirmation.
#include <QFutureWatcher>
#include <QWidget>
#include <functional>
#include <memory>
#include <vector>

#include "midigenesis/workspace/experiment_monitor.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;
class QTableWidget;
class QTextBrowser;
class QTimer;
class QTreeWidget;

namespace mg::gui {

class ExperimentMonitorPanel : public QWidget {
    Q_OBJECT
public:
    explicit ExperimentMonitorPanel(std::shared_ptr<monitor::MonitorSource> source, QWidget* parent = nullptr);
    ~ExperimentMonitorPanel() override;

    // Asked before a write; the default shows a QMessageBox. Tests replace it.
    using Confirm = std::function<bool(const QString& title, const QString& text)>;
    void setConfirm(Confirm confirm) { confirm_ = std::move(confirm); }
    void setAutoRefresh(int milliseconds);  // 0 turns it off

    bool loading() const { return listWatcher_ != nullptr || detailWatcher_ != nullptr; }
    bool connected() const { return connected_; }
    QString statusText() const;
    QString selectedRunId() const;
    const std::vector<monitor::RunRow>& rows() const { return rows_; }
    const std::optional<monitor::RunDetail>& detail() const { return detail_; }

public slots:
    void refresh();
    void openSelected();
    void cancelSelected();
    void rollbackSelectedTitle();
    void showDiff(const QString& fromRevision, const QString& toRevision);

signals:
    void runsLoaded();
    void detailLoaded();
    void diffLoaded();
    void actionFinished(bool ok, const QString& message);

private:
    void applyFilter();
    void rebuildQueue();
    void fillDetail();
    void updateControls();
    void setStatus(const QString& text);

    std::shared_ptr<monitor::MonitorSource> source_;
    Confirm confirm_;
    std::vector<monitor::RunRow> rows_;
    std::optional<monitor::RunDetail> detail_;
    bool connected_ = false;
    bool rowsStale_ = false;
    quint64 listGeneration_ = 0, detailGeneration_ = 0, diffGeneration_ = 0;
    // Results travel as shared pointers: QFuture needs a default-constructible type.
    using ListResult = std::shared_ptr<Result<std::vector<monitor::RunRow>>>;
    using DetailResult = std::shared_ptr<Result<monitor::RunDetail>>;
    using DiffResult = std::shared_ptr<Result<std::vector<monitor::DiffLine>>>;
    QFutureWatcher<ListResult>* listWatcher_ = nullptr;
    QFutureWatcher<DetailResult>* detailWatcher_ = nullptr;
    QFutureWatcher<DiffResult>* diffWatcher_ = nullptr;

    QLineEdit* filter_ = nullptr;
    QComboBox* stateFilter_ = nullptr;
    QPushButton* refreshButton_ = nullptr;
    QPushButton* cancelButton_ = nullptr;
    QPushButton* rollbackButton_ = nullptr;
    QLabel* status_ = nullptr;
    QTreeWidget* queue_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QTextBrowser* summary_ = nullptr;
    QTreeWidget* revisions_ = nullptr;
    QPlainTextEdit* diff_ = nullptr;
    QTableWidget* scores_ = nullptr;
    QListWidget* evidence_ = nullptr;
    QTimer* timer_ = nullptr;
    QString statusMessage_;
};

}  // namespace mg::gui
