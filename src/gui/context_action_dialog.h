#pragma once
// MG-594 contextual AI action dialog: the preview of one regenerate / vary / revise action on a selection, section or
// track, and the person's explicit "Create candidate". Every change of a field recomputes the read-only preview (exact
// counts per alternative, locked tracks left alone, route and engine; the provider route shows the payload size and
// fingerprint and is unavailable without a provider). Create is enabled only for a current, valid preview and stores
// the request and candidates that wait for approval; the song itself never changes here. Fully keyboard operable.
// MG-4443: while a model is asked the window shows which alternative it makes and the time, and offers Cancel; the rest of the
// studio stays usable. Closing it asks first when the request is a paid one.
// MG-4448: an answer that the song can't take stays in this window with its text, until it is stored or the person discards it.
#include <QDialog>
#include <QElapsedTimer>
#include <QString>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "account_in_use.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "wait_notice.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QProgressBar;
class QPushButton;
class QSpinBox;
class QTimer;

namespace mg::gui {

struct ContextProviderInfo {
    orch::ContextProviderSeam seam;  // empty = no provider available
    QString profile, model;
    bool mock = false;
    QString unavailable;  // MG-4165: why no model can be used (empty when there is a seam, or when not known)
    QString goesTo;       // MG-4844: the route in words, "Goes to: Claude API, MODEL (paid)"; empty = "Connected model: ..."
    // MG-5429: the account that the window has named, or the one that got a Yes since; shared with the seam. Empty: not known here.
    std::shared_ptr<AccountInUse> account;
    QString note;         // MG-4844: shown under the route: a chosen Claude Code isn't used for this action
    // Ruling 620: the route is named from the settings, so whether it is a stand-in is known only once the press has built the
    // connection; this reads it then (empty: `mock` holds).
    std::function<bool()> mockNow;
};

class ContextActionDialog : public QDialog {
    Q_OBJECT
public:
    ContextActionDialog(ws::WorkspaceService& song, QString branch, orch::ContextActionRequest request, ContextProviderInfo provider,
                        QWidget* parent = nullptr);

    orch::ContextActionRequest request() const;
    bool refreshPreview();  // false when the preview was refused (reason in the preview text and status)
    // False when refused or nothing was stored. MG-4443: with a model it returns when the action has ended, and handles keys and
    // clicks meanwhile.
    bool createCandidates();
    // MG-4443: a model is asked by this window (from Create candidate until its last answer is stored); a real one, not stopped.
    bool requestRuns() const { return asking_; }
    bool paidRequestRuns() const;
    // MG-4866: every candidate of the last action is stored and waits in Approvals.
    bool candidatesStored() const { return candidatesStored_; }
    // Ends the request under way and sends no further one. What has arrived is stored; requestEnded() follows.
    void cancelRequest();
    QString previewText() const;
    QString statusText() const;
    const std::optional<orch::ContextActionPreview>& preview() const { return preview_; }
    QPushButton* createButton() const { return create_; }
    QComboBox* routeBox() const { return route_; }
    QSpinBox* countBox() const { return count_; }
    // MG-4036: the send-rights question for an imported song (test hook; default: a Yes/No box, No by default) and the
    // folder of its record line (default: the studio's per-user data folder).
    using RightsRunner = std::function<bool(const QString& question)>;
    // MG-4740: stores the edits that are not in the song yet; called before each preview, Create and request.
    void setBeforeRead(std::function<void()> store) { beforeRead_ = std::move(store); }
    // MG-4844: the model that is connected now; asked at Create, so that only the model this window names is asked.
    // rebind true: read from the stored settings now; false: what the studio's connection was told (ruling 621).
    void setProviderReader(std::function<ContextProviderInfo(bool rebind)> now) { providerNow_ = std::move(now); }
    void setRightsRunner(RightsRunner runner) { rightsRunner_ = std::move(runner); }
    void setRightsRecordDir(QString dir) { rightsDir_ = std::move(dir); }
    QPlainTextEdit* wordsBox() const { return words_; }
    // MG-4448: an answer is only in this window. storeAnswer() tries once more to store it; false: it is still only here.
    bool answerWaits() const { return unfinished_ && !unfinished_->unstored.empty(); }
    bool storeAnswer();
    // Tries once more to store it, then asks; false: "Go back". MG-5402: a close hands in the waiting time that its writes share.
    bool mayLoseAnswer(ws::WriteWait* wait = nullptr);
    using FileChooser = std::function<QString()>;  // test hook; default: the save dialog
    void setFileChooser(FileChooser f) { fileChooser_ = std::move(f); }

signals:
    void created(const QString& actionId);  // the action ended and is recorded; candidatesStored() says with what
    void approvalsRequested();
    void providerShown();  // MG-4844: the window names the provider anew
    void requestEnded(bool answersKept);  // MG-4443: false: an answer that arrived could not be stored

public slots:
    void reject() override;  // MG-4443: Close, Escape and the window's own close button

private:
    bool storeCandidates(const orch::ContextProviderSeam& seam);
    bool sayResult(bool stored);
    void startAsking();
    void stopAsking();
    void showElapsed();
    bool mayStopRequest();  // the question before closing
    QString cancelledText(const orch::ContextActionView& view) const;
    bool asking_ = false;
    bool stopped_ = false;           // the person cancelled: no further request
    bool closesWhenEnded_ = false;   // and wants the window closed
    bool candidatesStored_ = false;  // MG-4866
    bool answersKept_ = true;        // no answer of the last action is missing in the song
    int asked_ = 0;                  // requests this action has started
    std::int64_t sent_ = 0;          // MG-4998: of these, the ones that left this computer; known when the action has ended
    std::function<void()> stopRequest_;
    std::function<std::int64_t()> waitMs_;    // MG-4822: how long the request is still held back
    std::unique_ptr<WaitNotice> waitNotice_;
    std::vector<QWidget*> offMeanwhile_;  // the controls that were on before
    QElapsedTimer since_;
    QTimer* tick_ = nullptr;
    QWidget* progressRow_ = nullptr;
    QProgressBar* progress_ = nullptr;
    QLabel* elapsed_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QString storedStatusText(const orch::ContextActionView& view) const;  // MG-4048
    QString providerLabel() const;
    void showProviderName();
    bool adoptProviderNow(bool rebind = true);  // MG-4844: names the model that is connected now; true: it is another one
    void nameStandIn();
    bool takeOverNewModel(bool rebind = true);  // MG-4844: true when another model is connected now; the window then shows it and says so
    QString noProviderLabel() const;   // MG-4165: the route item without a model, with the reason when known
    QString noProviderStatus() const;  // MG-4165: the status line without a model, with the reason when known
    ws::WorkspaceService* song_;
    QString branch_;
    orch::ContextActionRequest base_;
    ContextProviderInfo provider_;
    std::function<void()> beforeRead_;
    std::function<ContextProviderInfo(bool)> providerNow_;  // MG-4844
    std::optional<orch::ContextActionPreview> preview_;
    RightsRunner rightsRunner_;  // MG-4036
    QString rightsDir_;
    bool confirmRights(QString* why);  // MG-4036: true when nothing needs asking or the person said Yes
    std::optional<orch::UnfinishedAction> unfinished_;  // MG-4400: answers stored in the song that Approvals does not list yet
    bool listUnfinished();  // tries it (again); false: the status says why it is still not listed
    void showUnfinished();
    void openApprovals();
    void showAnswers();  // MG-4448: the box with the unstored answers, or none; Create and Preview again are off meanwhile
    QString sentText(const QString& end) const;
    QString waitingText(int n) const;
    QString refusedText() const;
    void saveAnswerToFile();
    void answersGone();  // stored or discarded: the window can ask again
    FileChooser fileChooser_;
    QWidget* answerRow_ = nullptr;
    QPlainTextEdit* answerBox_ = nullptr;
    QPushButton* storeAnswer_ = nullptr;
    QPushButton *copyAnswer_ = nullptr, *saveAnswer_ = nullptr;
    QLabel* answerNote_ = nullptr;  // what storing keeps of a reply that could not be read
    QLabel* target_ = nullptr;
    QSpinBox* count_ = nullptr;
    QSpinBox* seed_ = nullptr;
    QComboBox* editKind_ = nullptr;
    QSpinBox* amount_ = nullptr;
    QPlainTextEdit* words_ = nullptr;
    QComboBox* density_ = nullptr;  // MG-2582 steering
    QComboBox* register_ = nullptr;
    QComboBox* contour_ = nullptr;
    QComboBox* route_ = nullptr;
    QPlainTextEdit* previewBox_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QPushButton* create_ = nullptr;
    QPushButton* approvals_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* routeNote_ = nullptr;  // MG-4844
    bool createWaits_ = false;     // MG-4844: Create comes on again when the new name could be read
    QString notRecorded_;          // why the last action is not in the song at all; empty when it is
};

}  // namespace mg::gui
