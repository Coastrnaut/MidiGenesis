#pragma once
// MG-457 candidate generation panel: the person asks for N alternatives (1..8) of one session task with a base seed,
// the tracks to vary and limits (provider requests, tokens, elapsed seconds), sees every limit before the job and the
// actual use after it, and sees one row per variant (seed, state in words, candidate). Everything is stored through
// mg::orch::VariantJobService: the job record before any variant runs, each variant's start before it runs and its
// result after it, candidates in the MG-363 storage (never main). Store access stays on the thread that owns the store
// (this one); the generator of each variant runs on a worker thread (QtConcurrent), so no generation work runs on the
// UI thread. Reopening shows jobs from the records only; nothing runs until the person presses Continue. Read-only
// projects show jobs with generation disabled and the reason. No database access here.
#include <QWidget>
#include <QFutureWatcher>
#include <optional>

#include "midigenesis/orchestration/variant_jobs.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace mg::gui {

class VariantGenerationPanel : public QWidget {
    Q_OBJECT
public:
    explicit VariantGenerationPanel(mg::orch::VariantJobService& jobs, QWidget* parent = nullptr);
    ~VariantGenerationPanel() override;

    // The task the variants belong to, a display label (e.g. "bass, verse, bars 5-12") and the tracks offered.
    void setTask(const mg::ws::TaskId& task, const QString& label, const QStringList& tracks);
    // Engine (default: the offline native engine). A provider engine's generator must come from the host's provider
    // factory path (consent, budget, audit); the panel only shows its label and mock flag.
    void setEngine(const QString& engine, const QString& providerProfile, const QString& model, bool mock, qint64 tokensPerVariant,
                   mg::orch::VariantGenerator generator);
    void setReadOnly(bool readOnly, const QString& reason);
    void refresh();

    // Actions (also bound to the buttons). generate/continueJob return false when nothing was started.
    bool generate();
    bool continueJob();
    void cancel();
    void selectJob(int index);

    bool busy() const { return busy_; }
    QString limitsText() const;
    QString statusText() const;
    int jobCount() const;
    int rowCount() const;
    QString rowText(int row, int column) const;  // columns: variant, seed, state, candidate

signals:
    void jobsChanged();

private:
    mg::orch::VariantJobSpec currentSpec() const;
    void startRun(const mg::ws::EventId& job);
    void step();
    void onWorkFinished();
    void showJob(const mg::orch::VariantJobView& job);
    void setStatus(const QString& text);
    void updateEnabled();
    void updateLimits();

    mg::orch::VariantJobService& jobs_;
    std::optional<mg::ws::TaskId> task_;
    QString taskLabel_;
    QString engine_ = "native", profile_ = "offline", model_ = "native";
    bool mock_ = false;
    qint64 tokensPerVariant_ = 0;
    mg::orch::VariantGenerator generator_;
    bool readOnly_ = false;
    QString readOnlyReason_;
    bool busy_ = false;
    bool cancelRequested_ = false;
    std::vector<mg::orch::VariantJobView> views_;
    std::optional<mg::ws::EventId> running_;
    std::optional<mg::orch::VariantWork> work_;
    qint64 workStartMs_ = 0;
    QFutureWatcher<mg::Result<mg::orch::VariantProduct>>* watcher_ = nullptr;

    QLabel* taskLabelWidget_ = nullptr;
    QSpinBox* count_ = nullptr;
    QSpinBox* seed_ = nullptr;
    QListWidget* tracks_ = nullptr;
    QLabel* engineLabel_ = nullptr;
    QSpinBox* maxRequests_ = nullptr;
    QSpinBox* maxTokens_ = nullptr;
    QSpinBox* maxSeconds_ = nullptr;
    QLabel* limits_ = nullptr;
    QCheckBox* acknowledge_ = nullptr;
    QPushButton* generate_ = nullptr;
    QPushButton* continue_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QComboBox* jobsBox_ = nullptr;
    QTableWidget* results_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
