#pragma once
// MG-3661: the Run page of the Song factory panel. It drives the MG-3656 batch runner exactly as `midigenesis_ws factory
// plan|consent|usage|run|rerun|pause|resume|stop` does: the same arm and pool readers, the same run folder, the same
// flag files and the same Claude Code route (MG-3665 mg::qt::makeFactoryCliRoute in the studio). Plan shows the
// recorded plan and its sha256; nothing is sent until the person approves that exact plan once (owner decision 201;
// the runner refuses consent.required otherwise and refuses any send whose bytes differ). The page has no send loop,
// retry or resend of its own: a rerun is the person's action on one cell. A route the resolver lacks is shown as
// factory.route_unavailable and nothing else runs in its place. Every state shown is read from the run folder.
// Contract: specs/3661-mg-3661-factory-panel/contracts/panel.md.
#include <QString>
#include <QWidget>
#include <QMessageBox>
#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "factory_batch_close.h"
#include "factory_run_hold.h"
#include "midigenesis/ai/factory.h"

class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QTimer;

namespace mg::gui {

class FactoryPanel;
class NetworkModeButton;

class FactoryRunPage : public QWidget {
    Q_OBJECT
public:
    // routes: the host's resolver (the studio resolves the mock or the connected Claude Code route through
    // mg::qt::makeFactoryCliRoute; tests pass a mock-only resolver).
    FactoryRunPage(ai::factory::RouteResolver routes, FactoryPanel* panel, QWidget* parent = nullptr);
    ~FactoryRunPage() override;  // a running batch is stopped (STOP flag) and waited for

    // Tests (MG-4852): a run folder that refuses the STOP or PAUSE file.
    void setFlagFile(FactoryRunHold::FlagFile write) { hold_.setFlagFile(std::move(write)); }
    // Tests: run Start and Rerun on the calling thread.
    void setSynchronous(bool on) { synchronous_ = on; }
    // Tests (MG-4227): the host's resolver, to make a route the way a run does.
    const ai::factory::RouteResolver& routeResolver() const { return routes_; }
    // MG-3914: asked before an uncertain cell (a send with no outcome) is rerun; true = rerun it. Default: a question
    // box saying the first try may already have used allowance, No the default. Held, failed and refused cells are not asked.
    void setRerunAsk(std::function<bool(int cell)> ask) { rerunAsk_ = std::move(ask); }
    // MG-3914 (contracts/rerun-question.md): the question asked before an uncertain cell is rerun; Yes and No, No the
    // default. Tests read its title, text and default button.
    static std::unique_ptr<QMessageBox> makeRerunQuestion(QWidget* parent, int cell, bool stored = false);  // stored: MG-1373
    // MG-4745: the question for a song that a usage limit stopped after an answer (paidPart), or when that can't be read.
    static std::unique_ptr<QMessageBox> makeLimitRerunQuestion(QWidget* parent, int cell, bool paidPart);
    // Tests: the clock the runner and the readings use (seconds since the epoch).
    void setClock(std::function<std::int64_t()> clock) { clock_ = std::move(clock); }
    // MG-3929 amendment 001: each reply's rate-limit events go to the login's shared reading (extra usage is stored and
    // holds later single sends), and the login's stored hold stops the run before its next song although the figures
    // are typed in. The studio sets both from its Claude Code route.
    void setUsageShare(std::function<std::optional<ai::UsageReading>(const std::string& rawStream)> fromReply,
                       std::function<std::optional<Error>()> hold) {
        usageFromReply_ = std::move(fromReply);
        usageHold_ = std::move(hold);
    }

    // MG-4850: the usage is read before every send of a batch that the batch window planned, as that window does. Other run folders
    // keep the figures that the person types in.
    // `full` (MG-4573): the same reading, but none that was shared without a five-hour figure or read before its argument (seconds).
    void setBatchUsage(std::function<std::optional<ai::UsageReading>()> read,
                       std::function<std::optional<ai::UsageReading>(std::int64_t notBefore)> full = {}) {
        batchUsage_ = std::move(read);
        batchUsageFull_ = std::move(full);
    }
    // MG-4365: asked for the window's shared consent file at each approval and start; unset or empty: the person's own, as on
    // the command line.
    void setConsentPlace(std::function<std::filesystem::path()> consentStoreFile) { consentStore_ = std::move(consentStoreFile); }

    // Actions (the same as the buttons). Each returns false and shows the code on a refusal.
    bool plan();
    bool approve();
    bool useReadings();
    bool start();
    bool rerunSelected();
    bool pause();
    bool resume();
    bool stop();
    void refresh();

    bool running() const { return running_; }
    // MG-4850: the run that goes, for the question on closing and the status bar.
    BatchLeft left() const;
    bool stopAsked() const { return hold_.stopAsked(); }
    bool pauseAsked() const { return hold_.pauseAsked(); }
    void holdPause() { hold_.holdPause(); }  // in memory, before the files of any batch are written
    QString askedNote() const { return hold_.note(); }
    bool inSight() const { return isVisible() && !visibleRegion().isEmpty(); }  // a tab behind another one is not
    void bringForward();  // every tab that holds this page comes to the front
    QString runFolder() const;  // of the run that goes, else the chosen one
    QString planSha() const { return planSha_; }
    QString runStateText() const;
    QString cellRequestText() const;  // the selected plan row's exact outbound request
    QString lastCode() const { return lastCode_; }
    QTableWidget* cells() const { return cells_; }
    QTableWidget* planTable() const { return planTable_; }

signals:
    void finished();  // a Start or Rerun returned (runStateText() is set)
    void batchChanged();  // MG-4850: a run started, a song ended, Stop was asked, or the page was shown or hidden

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void showEvent(QShowEvent* e) override;
    void hideEvent(QHideEvent* e) override;

private:
    struct Inputs {
        ai::factory::Arm arm;
        std::vector<ai::factory::Cell> cells;
        std::string poolSha, poolSchema, dialect = "unknown";  // dialect: MG-3679 envelope label, as the CLI reads it
        int planVersion = 1;  // MG-4574: the pool's plan_version (a pool from before: 1)
    };
    std::optional<Inputs> readInputs();
    void useBatchFiles();
    ai::factory::RunOptions options();
    bool launch(std::optional<int> rerunCell, bool payAgain = false, bool acceptUncertain = false);
    void done(const Result<ai::factory::RunResult>& r);
    void setRunning(bool on);
    void setState(const QString& text);
    bool refuse(const std::string& code, const std::string& message);
    void post(const QString& text, bool assertive = false);
    std::int64_t now() const;
    std::filesystem::path controlledFolder() const;  // MG-4852: the running batch's folder, else the chosen one
    void sayAsked(bool assertive);
    QString pickFile(const QString& title, const QString& filter);
    void showReading();
    void planRowSelected();

    ai::factory::RouteResolver routes_;
    FactoryPanel* panel_ = nullptr;
    bool synchronous_ = false;
    std::function<bool(int)> rerunAsk_;  // MG-3914
    std::function<std::int64_t()> clock_;
    std::function<std::optional<ai::UsageReading>(const std::string& rawStream)> usageFromReply_;
    std::function<std::optional<Error>()> usageHold_;
    std::function<std::optional<ai::UsageReading>()> batchUsage_;
    std::function<std::optional<ai::UsageReading>(std::int64_t notBefore)> batchUsageFull_;
    std::optional<std::pair<QString, QString>> ownFiles_;  // MG-4850: the person's two file names, while a batch's files are there
    std::function<std::filesystem::path()> consentStore_;
    QString lastCode_;
    QString planSha_;
    QString result_;
    std::vector<ai::factory::Cell> planned_;
    std::atomic<bool> running_{false};
    std::thread worker_;
    FactoryRunHold hold_;              // MG-4852
    std::filesystem::path runningDir_;  // MG-4852: the folder of the run that goes
    std::optional<int> rerunCell_;     // MG-4850: of the run that goes, with the attempts that cell had before
    int rerunAttempts_ = 0;
    int capSends_ = 0;                 // 0: none
    int triedBefore_ = 0;
    QObject* watchedWindow_ = nullptr;

    QLineEdit* arm_ = nullptr;
    QLineEdit* pool_ = nullptr;
    QLabel* armFacts_ = nullptr;
    QSpinBox* jobs_ = nullptr;
    QSpinBox* cap_ = nullptr;
    QSpinBox* pilot_ = nullptr;
    QPushButton* plan_ = nullptr;
    QTableWidget* planTable_ = nullptr;
    QPlainTextEdit* request_ = nullptr;
    QLabel* sha_ = nullptr;
    QPushButton* approve_ = nullptr;
    QDoubleSpinBox* five_ = nullptr;
    QDoubleSpinBox* weekly_ = nullptr;
    QPushButton* useReadings_ = nullptr;
    QLabel* reading_ = nullptr;
    QPushButton* start_ = nullptr;
    QPushButton* pause_ = nullptr;
    QPushButton* resume_ = nullptr;
    QPushButton* stop_ = nullptr;
    QTableWidget* cells_ = nullptr;
    QPushButton* rerun_ = nullptr;
    QLabel* state_ = nullptr;
    NetworkModeButton* openNetworkMode_ = nullptr;  // MG-4279: under a "Local only" refusal
    QTimer* timer_ = nullptr;
};

}  // namespace mg::gui
