#pragma once
// MG-3589 studio AI verbs panel (T011, T012, T016): Create, Ask, Section edit and Global change over the song's MG Chart.
// Beside the person's sentence it shows the announced backend, the verb and the scope (FR-001). Prepare builds the
// request (Qt-free ai::verbs layer); an ambiguity or control conflict becomes one question at a time that is never sent;
// otherwise the exact outbound text is shown and nothing is sent until the person confirms. One attempt per send, never
// resent; Cancel stops the running call and writes nothing. A reply is checked; Ask shows the answer with bar links;
// a decline is shown as such; an edit result is kept as an MG-3590 candidate before the preview and reaches the song
// only by the person's Apply. Every verb ends with one recorded outcome carrying the call record id (FR-014).
// MG-3939: a reply was paid for. When it is refused, cannot be stored or cannot be applied, its full text stays in the panel
// with the reason and its file, to show, copy or delete; while no file holds all of it, nothing drops it without a question.
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "ai_verb_transport.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/orchestration/candidate_flow.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
template <typename T>
class QFutureWatcher;

namespace mg::gui {

class AiVerbPreview;
class NetworkModeButton;
class ProofEPanel;

class AiVerbPanel : public QWidget {
    Q_OBJECT
public:
    AiVerbPanel(ws::WorkspaceService& song, std::string branch, QWidget* parent = nullptr);
    ~AiVerbPanel() override;

    void setTransport(std::shared_ptr<VerbTransport> transport);
    // MG-3449: asks the person whether they may send imported material (the question text); true = Yes. Called on the
    // GUI thread when Send is pressed for an imported song. Empty: the default modal box (No is the default and Escape).
    using RightsRunner = std::function<bool(const QString& question)>;
    void setRightsRunner(RightsRunner runner) { rightsRunner_ = std::move(runner); }
    // MG-3939: asks before the only copy of a reply is lost, and before a kept reply is deleted; true = Yes. Empty: a modal
    // box, No is the default and Escape.
    using ReplyQuestionRunner = std::function<bool(const QString& question)>;
    void setReplyQuestionRunner(ReplyQuestionRunner runner) { replyQuestion_ = std::move(runner); }
    // True when nothing would be lost, or the person agrees to lose it. Asked before the next send and before the window closes.
    bool mayLoseReply();
    bool mayLoseVerbReply();  // the same for this panel's own reply only (before its next send)
    bool askLoseBriefReply(const QString& draftLine);  // MG-3939: the question about the brief part's unused reply
    // The last reply was not used after all (the new song could not be stored): keeps it and returns the text that says where.
    QString keepLastReply();
    bool hasKeptReply() const { return kept_.has_value(); }
    QString keptReplyText() const;
    QString keptReplyFile() const;
    QString keptReplyPlace() const;  // the sentence that names the file, or says that the text is only in this window
    // MG-1290: keeps the person's answer, Yes or No, to that question (the import source and the answer). When it can not
    // be kept, nothing is sent. Without a recorder the answer covers the one request only.
    using RightsRecorder = std::function<Status(ws::WorkspaceService& song, const std::string& origin, bool yes)>;
    void setRightsRecorder(RightsRecorder recorder) { rightsRecorder_ = std::move(recorder); }
    void setVerb(ai::verbs::Verb verb);
    ai::verbs::Verb verb() const;
    void setSentence(const QString& sentence);
    // The host's selection: occurrence, lanes and ticks (section edit), or an occurrence for Ask. Shown as the scope.
    void setSelection(const ai::verbs::VerbScope& scope);
    void setControls(const ai::verbs::VerbControls& controls);
    void setCritique(const QString& critique);
    void setCreateDialect(chart::Dialect d) { createDialect_ = d; }

    // Prepare (the "Prepare send" button): a question, a refusal, or the outbound text awaiting confirmation.
    bool prepare();
    QString questionText() const;
    QStringList questionChoices() const;
    bool answerQuestion(int choice);  // answers the shown question and prepares again
    QString outboundText() const;     // what will be sent (empty until prepared)
    bool confirmSend();               // starts the one send; false when nothing is prepared or no backend
    void cancel();                    // stops a running send; nothing is written or resent
    bool busy() const;

    QString statusText() const;
    QString answerText() const;       // Ask answer or decline text, bar links marked
    QString modelNote() const;        // MG-1329: which model wrote a kept answer of another model ("" otherwise)
    QStringList barLinks() const;     // "bar:<n>" of bars that exist
    void openBarLink(const QString& link);  // as a click on a bar link
    AiVerbPreview* preview() const { return preview_; }
    bool applyResult();               // the person's Apply
    // MG-4132 FR-007: stores the person's pending edits before Apply writes the song; returns why they could not be
    // stored, and then Apply does not run (the result stays, nothing is sent again). Unset: nothing is pending.
    void setBeforeWrite(std::function<QString()> store);  // also the brief editor's Apply in this tab
    void cancelResult();              // the person's Cancel of a shown result
    const std::vector<ai::verbs::VerbOutcome>& outcomes() const { return outcomes_; }
    std::optional<std::string> keptCandidate() const { return candidate_; }
    QString scopeText() const;
    void refreshSong();  // re-reads the song's sections into the occurrence list and the difference's "changed since" line
    QString differenceText() const;  // MG-3781: the last applied, unverified edit's difference ("" when there is none)
    QString backendText() const;
    // MG-3603 (proof E): sentence to song through an editable brief (Brief, Write, each send previewed, the person's Apply).
    ProofEPanel* proofE() const { return proofE_; }

signals:
    void barRequested(int bar);
    void songChanged();
    void createApplied();

private:
    void reply(const VerbSendResult& r);
    void record(std::string kind, std::string code, std::string version = {});
    void setStatus(const QString& s);
    void resetRun();
    void updateHeader();
    void showDifference();
    struct Reply {
        QString text;
        QString file;           // "" when none
        bool complete = false;  // the file equals the text
        bool onlyHere = false;  // MG-3939: the route stores no text (Claude API): this window holds the only copy
    };
    void notUsed(const QString& reason);  // the status is `reason` and where the kept reply is
    void deleteKeptReply();
    void updateReply();
    bool ask(const QString& title, const QString& question);

    ws::WorkspaceService* song_;
    std::string branch_;
    std::shared_ptr<VerbTransport> transport_;
    std::function<QString()> beforeWrite_;
    ai::verbs::VerbInput input_;
    ai::verbs::VerbScope selection_;
    chart::Dialect createDialect_ = chart::Dialect::Industrial;
    std::optional<ai::verbs::VerbQuestion> question_;
    std::optional<ai::verbs::VerbRequest> request_;
    std::optional<Composition> base_;
    std::optional<ai::verbs::VerbCheck> check_;
    std::optional<std::string> candidate_;
    bool notKept_ = false;  // MG-4133: the shown reply could not be kept; its one outcome ("refused") is already recorded
    std::optional<orch::CandidateFlow> flow_;
    std::string callRecordId_, cliVersion_;
    QString repeatsNote_;  // MG-4369: Claude Code repeated the request in spite of the 0 (plain words), else empty
    std::optional<std::string> modelServed_;  // MG-1329: as VerbSendResult, of the answer now shown
    std::string modelAsked_;
    QLabel* modelNote_ = nullptr;
    std::string preparedToken_;  // MG-3592 FR-011: the song version the preview was made on ("" = no song yet)
    std::string headToken() const;
    std::vector<ai::verbs::VerbOutcome> outcomes_;
    QString applied_;            // MG-3781: difference of the last applied, unverified edit
    std::string appliedToken_;   // the song version that edit made
    QStringList links_;

    QLabel* backend_ = nullptr;
    QComboBox* verbBox_ = nullptr;
    QLabel* scope_ = nullptr;
    QComboBox* occurrence_ = nullptr;
    QLineEdit* lanes_ = nullptr;
    QSpinBox* barFrom_ = nullptr;
    QSpinBox* barTo_ = nullptr;
    void selectionFromControls();
    bool filling_ = false;
    bool pinnedTransport_ = false;
    RightsRunner rightsRunner_;
    ReplyQuestionRunner replyQuestion_;
    Reply last_;                 // the reply that came last, used or not
    std::optional<Reply> kept_;  // the one that was not used
    QLabel* replyPlace_ = nullptr;
    QPushButton* replyShow_ = nullptr;
    QPushButton* replyCopy_ = nullptr;
    QPushButton* replyDelete_ = nullptr;
    QPlainTextEdit* replyText_ = nullptr;
    RightsRecorder rightsRecorder_;
    QPlainTextEdit* sentence_ = nullptr;
    QLineEdit* fields_ = nullptr;
    QPushButton* prepare_ = nullptr;
    QLabel* question_label_ = nullptr;
    QComboBox* choices_ = nullptr;
    QPushButton* answer_ = nullptr;
    QPlainTextEdit* outbound_ = nullptr;
    QPushButton* send_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QLabel* answerLabel_ = nullptr;
    QLabel* status_ = nullptr;
    NetworkModeButton* openNetworkMode_ = nullptr;  // MG-4279: under a "Local only" refusal
    QLabel* difference_ = nullptr;
    AiVerbPreview* preview_ = nullptr;
    ProofEPanel* proofE_ = nullptr;
    QFutureWatcher<VerbSendResult>* watcher_ = nullptr;
    bool awaitingReply_ = false;  // from Send until reply() has handled the result
};

}  // namespace mg::gui
