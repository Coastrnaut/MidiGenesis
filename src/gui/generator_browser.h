#pragma once
// MG-256 studio Generators panel: browse/search/filter the strategy catalog, inspect metadata, edit bounded
// parameters, choose and pin seeds, preview on the current composition context without changing it, keep two
// candidates and compare their metrics (MG-276 difference model), apply through the undoable document path using the
// MG-254 lock-aware pipeline apply, and export a preview as MIDI. All computation is in mg_core; no network.
#include <QAbstractTableModel>
#include <QElapsedTimer>
#include <QThreadPool>
#include <QWidget>
#include <array>
#include <atomic>
#include <functional>
#include <map>
#include <optional>

#include "document.h"
#include "evaluation.h"
#include "midigenesis/generators/strategy_browser.h"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableView;
class QTextBrowser;

namespace mg::qt {
class TransportService;
}

namespace mg::gui {

// Rows = strategies; columns: id, name, category, roles, seed policy.
class StrategyTableModel : public QAbstractTableModel {
    Q_OBJECT
public:
    using QAbstractTableModel::QAbstractTableModel;
    void setStrategies(std::vector<gen::StrategyInfo> s);
    const gen::StrategyInfo* at(int row) const;
    int rowOf(const QString& id) const;
    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation o, int role = Qt::DisplayRole) const override;

private:
    std::vector<gen::StrategyInfo> s_;
};

class GeneratorBrowserPanel : public QWidget {
    Q_OBJECT
public:
    using PreviewFunction = std::function<Result<gen::StrategyPreview>(const gen::PreviewRequest&, const gen::Context&)>;

    explicit GeneratorBrowserPanel(StudioDocument* doc, const QString& settingsFile = {}, QWidget* parent = nullptr);
    ~GeneratorBrowserPanel() override;

    StrategyTableModel* strategyModel() const { return model_; }
    CandidateDiffModel* compareModel() const { return diff_; }
    double lastFilterMs() const { return lastFilterMs_; }
    bool selectStrategy(const QString& id);
    QString selectedStrategy() const { return selected_; }
    gen::PreviewRequest currentRequest() const;
    const std::optional<gen::StrategyPreview>& currentPreview() const { return preview_; }
    // MG-1544 (AC-1): starts a preview beside the window; its result is shown when it is done, unless it was given up by then
    // (stopPreview, another strategy, a newer preview). False when nothing was started.
    bool startPreview();
    bool previewRunning() const { return previewRunning_; }
    void stopPreview();   // gives up the running preview; an engine cannot be interrupted, its late result is dropped
    bool previewNow();    // startPreview, then waits for the result; true when there is one
    void setPreviewFunction(PreviewFunction f) { previewFunction_ = std::move(f); }  // tests: a slow engine
    // MG-1549 (CAP-0185): Audition prepares the preview like startPreview and plays it through the studio transport as
    // the instrument preview (the song is never touched). lastAuditionMs is the click-to-play time (-1 before any).
    void setTransport(qt::TransportService* transport) { transport_ = transport; }
    bool startAudition();
    double lastAuditionMs() const { return lastAuditionMs_; }
    bool auditionPlaying() const;
    // MG-1549 (AC-2): a click on Preview or Audition. With the same request as the running preparation it cancels it
    // ("Preview cancelled."); otherwise it starts (MG-1544: a changed request restarts). True when one was started.
    bool clickPreview(bool audition);
    bool keepCandidate(int slot);  // 0 = A, 1 = B
    bool applyNow(QString* error = nullptr);
    bool exportPreview(const QString& path, QString* error = nullptr);
    void setTargetTrack(StableId id);  // 0 = new track
    QString statusText() const;
    // MG-1544 (W-008): what the pad and bass guard would change in `p` and why; empty when it finds nothing. Changes nothing.
    static QString guardNote(const gen::StrategyPreview& p, const gen::Context& context);
    QString guardNoteText() const;
    const std::map<std::string, std::uint64_t>& pins() const { return pins_; }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void refreshList();
    void showStrategy(const QString& id);
    void rebuildParams(const gen::StrategyInfo& s);
    void resetParams();
    void refreshTargets();
    void setPinned(bool on);
    void savePins();
    void setStatus(const QString& s);
    void updateActions();
    bool giveUpPreview();  // true when one was running
    void showPreviewResult(std::uint64_t number, const Result<gen::StrategyPreview>& result, const QString& guardNote);
    void playAudition();

    StudioDocument* doc_;
    QString settingsFile_;
    StrategyTableModel* model_;
    CandidateDiffModel* diff_;
    QLineEdit* search_;
    QComboBox *category_, *role_, *policy_, *previewRole_, *target_;
    QCheckBox *includeDisabled_, *pin_;
    QTableView *table_, *compare_;
    QTextBrowser* details_;
    QWidget* params_;
    QFormLayout* paramForm_;
    std::map<std::string, QDoubleSpinBox*> paramBoxes_;
    QSpinBox *seed_, *startBar_, *bars_;
    QPushButton *previewBtn_, *auditionBtn_ = nullptr, *stopBtn_, *keepA_, *keepB_, *applyBtn_, *exportBtn_, *resetBtn_;
    QLabel *status_, *guardNote_;
    QString selected_;
    std::optional<gen::StrategyPreview> preview_;
    PreviewFunction previewFunction_;
    QThreadPool previewWorker_;                  // one thread: previews are computed one after another
    std::atomic<std::uint64_t> previewNumber_{0};  // the number of the only result that may still be shown
    bool previewRunning_ = false;
    std::optional<gen::PreviewRequest> runningRequest_;  // MG-1549: what the running preparation computes
    qt::TransportService* transport_ = nullptr;
    bool auditionPending_ = false;
    QElapsedTimer auditionClock_;
    double lastAuditionMs_ = -1.0;
    struct Candidate { gen::StrategyPreview preview; std::vector<analysis::MetricValue> metrics; };
    std::array<std::optional<Candidate>, 2> candidates_;
    std::map<std::string, std::uint64_t> pins_;
    double lastFilterMs_ = 0.0;
};

}  // namespace mg::gui
