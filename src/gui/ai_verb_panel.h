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

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <vector>

#include "ai_verb_transport.h"
#include "copy_notice.h"
#include "wait_notice.h"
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

class AiAnswerBox;
class AiVerbPreview;
class NetworkModeButton;
class ProofEPanel;

// MG-5231 FR-017: a stored answer is shown in one AI verbs panel per opening; the window releases the claims at each opening.
bool claimKeptAnswer(const QString& file);
void releaseKeptAnswerClaims();
// MG-5284 (T027, F6): a panel's claim ends when that panel lets the answer go (a new answer, Cancel, Put aside, the panel closing),
// not at each opening, so a panel made later never offers an answer another panel still holds.
void releaseKeptAnswerClaim(const QString& file);
// MG-5284 (FR-002, plan item 3): whether the song holds a stored answer already: a candidate of any of its branches, a discarded one
// too, names its request (call and request sha256 equal), or, for a Create, a version on the recorded branch holds its chart byte
// for byte. Reads only.
bool answerHeldInSong(ws::WorkspaceService& song, const ai::apiroute::UnusedAnswer& answer, chart::Dialect createDialect);
// MG-5284 (FR-002, FR-005, T021): at an opening, before the offer. A held answer is marked used (a taken one settled) and gets its
// `in_song` line, and is left out; a taken one that isn't held is given back under FR-009's rule (giveBackFoundTaken). A read-only
// window renames and writes nothing: held ones are only left out. Returns the rest, in the same order.
std::vector<ai::apiroute::UnusedAnswer> resolveKeptAnswers(ws::WorkspaceService& song, std::vector<ai::apiroute::UnusedAnswer> answers,
                                                           chart::Dialect createDialect);

class AiVerbPanel : public QWidget {
    Q_OBJECT
public:
    AiVerbPanel(ws::WorkspaceService& song, std::string branch, QWidget* parent = nullptr);
    ~AiVerbPanel() override;

protected:
    void closeEvent(QCloseEvent* event) override;  // MG-5284 (T027): a closed panel lets its claim go, even before it is deleted

public:
    void setTransport(std::shared_ptr<VerbTransport> transport);
    // MG-4958: the branch in front (as the constructor's: name or id). A text that was prepared before is not sent any more; a
    // result waits, with Apply off, until its own branch is in front again. A request on another branch meanwhile leaves it as it is.
    void setBranch(std::string branch);
    // The connection this panel sends through: its own when one was set, else the studio's.
    std::shared_ptr<VerbTransport> sendingTransport() const { return transport_ ? transport_ : currentVerbTransport(); }
    // MG-3449: asks the person whether they may send imported material (the question text); true = Yes. Called on the
    // GUI thread when Send is pressed for an imported song. Empty: the default modal box (No is the default and Escape).
    using RightsRunner = std::function<bool(const QString& question)>;
    void setRightsRunner(RightsRunner runner) { rightsRunner_ = std::move(runner); }
    // MG-4740, tests only: the last question before a send takes the song as unchanged, so that the question about the locks stands alone.
    void takeSongAsUnchangedForTest() { takenAsUnchanged_ = true; }
    // MG-3939: asks before the only copy of a reply is lost, and before a kept reply is deleted; true = Yes. Empty: a modal
    // box, No is the default and Escape.
    using ReplyQuestionRunner = std::function<bool(const QString& question)>;
    void setReplyQuestionRunner(ReplyQuestionRunner runner);
    // Whether the window may close now. A paid answer that nothing holds is asked about. While a paid request runs the
    // person chooses: stop it (then false until readyToClose) or keep the window open (false).
    bool mayLoseReply();
    void answersLetGo();  // MG-4803: the window does close now, so what mayLoseReply let go is gone
    using StopQuestionRunner = std::function<bool(const QString& question)>;  // true = stop the request; empty: a message box
    void setStopQuestionRunner(StopQuestionRunner runner) { stopQuestion_ = std::move(runner); }
    bool closesWhenStopped() const { return closeWhenStopped_; }
    // MG-4440: the song of the New song window was stored as `song`: the consents under which requests for it were sent go with it. The
    // stored song asks again where that fails, so nothing is said.
    void consentsGoTo(const std::string& song) const {
        for (const auto& [place, m] : consentMovers_) (void)m.move(songId(), song);
    }
    std::string songId() const { return song_->info().id.str(); }  // MG-5231: only an answer of this song is brought back here
    bool hasKeptReply() const;  // an answer that was not used is offered below the preview
    QString keptReplyText() const;
    QString keptReplyFile() const;
    QString keptReplyPlace() const;  // the sentence that names the file, or says that the text is only in this window
    // MG-1290: keeps the person's answer, Yes or No, to that question (the import source and the answer). When it can not
    // be kept, nothing is sent. Without a recorder the answer covers the one request only.
    using RightsRecorder = std::function<Status(ws::WorkspaceService& song, const std::string& origin, bool yes)>;
    void setRightsRecorder(RightsRecorder recorder) { rightsRecorder_ = std::move(recorder); }
    void setVerb(ai::verbs::Verb verb);  // does nothing while a request runs (MG-4260 FR-030)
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
    // MG-4260 FR-032: the AI settings changed. A request that still runs on the old ones says so.
    void settingsChanged();
    static QString busyText();        // why nothing new is prepared while busy

    QString statusText() const;
    QString answerText() const;       // Ask answer or decline text, bar links marked
    QString modelNote() const;        // MG-1329: which model wrote a kept answer of another model ("" otherwise)
    QStringList barLinks() const;     // "bar:<n>" of bars that exist
    void openBarLink(const QString& link);  // as a click on a bar link
    AiVerbPreview* preview() const { return preview_; }
    // MG-4260: the answer as it came, where it is stored, and the question before a paid one is lost.
    AiAnswerBox* answerBox() const { return answerBox_; }
    // MG-4260: the next Prepare drops a result that could be applied. Asks when its answer is paid and unsaved; false = go back.
    // MG-4958: a result of another branch isn't dropped; it is laid aside for its branch.
    bool releaseResult();
    // The host could not store an applied new song: the answer is unsaved again. Returns the sentence that says where it is.
    void answerAppliedAgain(bool ofVerb);  // MG-5250: the applied song is about to be saved once more; ofVerb: this panel's, else the brief part's
    QString answerNotStored(const QString& reason);
    // The host stored the applied song in a folder: the answers it came from are safe. briefToo: its brief is stored there, too.
    void answerStored(bool briefToo);
    // MG-4260: the panel's song is only in memory (the new-song window): nothing kept in it is safe.
    void setSongInMemory(bool on);
    // MG-4260: this window's song isn't the one in whose record the studio keeps the calls (the new-song window): the open
    // song, or null when none is open. The preview then names that song if it keeps an encrypted copy.
    void setRecordSong(CopyNotice::RecordSong song);
    bool applyResult();               // the person's Apply
    // MG-5231: puts a stored answer of an earlier Claude API request that wasn't used back into the answer area, as not used.
    void showKeptAnswer(const QString& text, const QString& file, const QString& callId);
    // MG-5231 ruling 467: once, when a transport is first known, the newest stored answer of this song that wasn't used.
    void offerKeptAnswer();
    // The same for an answer the window found; false when it can't be read or another panel shows it already (FR-017).
    bool showKeptAnswer(const ai::apiroute::UnusedAnswer& answer);
    // MG-5284 (FR-007): of these answers, after the check, the first that can be applied goes into the panel (then one whose facts
    // are unknown, then one that can't be applied, with the reason). False when none was put in. The New song window's offer.
    bool offerAnswers(const std::vector<ai::apiroute::UnusedAnswer>& answers);
    // MG-5284: the record key of the brought-back answer in this run, empty for a fresh answer (the New song window's mark)
    std::string broughtBackKey() const { return answerKey_; }
    // The route folder of that answer's own file (reader's last look, point 3: not the connection of now, which may have changed).
    std::filesystem::path broughtBackFolder() const { return keptFolder_; }
    // MG-5284 (reader's finding 1): an earlier answer that can be applied is shown; a Create of the simple page then only fills in
    // the sentence and prepares nothing, so the offer and its Apply stay
    bool holdsBroughtBack() const { return brought_.has_value() && !waitsElsewhere(); }
    static QString usedElsewhereText();  // MG-5231 FR-017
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
    // Ruling 450: false for the new-song window's song, which has no stored folder; its sends are marked so that every
    // opening of any song lists them while they stay open. The brief part follows.
    void setSongStored(bool stored);

signals:
    void barRequested(int bar);
    void songChanged();
    void createApplied();
    // Before songChanged, for each applied result: the new-song window stores the song now and reports answerStored() or
    // answerNotStored(). wholeChart: the AI's chart is the song (Create, Write); else the song in the panel is.
    void resultApplied(const QString& sentence, bool wholeChart);
    void readyToClose();  // the request that the person stopped for closing has ended; closing asks about what arrived

private:
    bool paidRequestRuns() const;
    bool mayStopRequest();
    void requestEnded();
    std::string lockInTheWay(ai::verbs::Verb verb, const ai::verbs::VerbScope& scope) const;  // MG-4740: in the song as it is now
    bool stopBeforeSend();  // MG-4740: the song changed or a lock is in the way; said on the status line
    void notSent(const std::string& code, const std::string& why);  // the status line for a send that was refused at the last question
    void reply(const VerbSendResult& r);
    void record(std::string kind, std::string code, std::string version = {});
    void setStatus(const QString& s);
    void resetRun();
    void updateHeader();
    void showDifference();
    // MG-3939, MG-4260: the call's answer was not used: the box offers it, and the status is `reason` and where it is.
    // inPreview: the reason also takes the place of the preview.
    void notUsed(const QString& reason, bool inPreview = true);
    void sayEncryptedCopy(std::int64_t exchange);  // MG-4260: whether the song's transcripts hold this call (written by the chain, MG-4207)
    // MG-5284 (FR-003, FR-007, T016): what a brought-back answer is at this opening, from its recorded facts and the song at its base
    // revision, with no sentence and no question; reads only (nothing kept, taken, written or sent). rank: 0 can be applied, 1 facts
    // unknown, 2 can't be applied (the check, the branch, a changed song; `status` says why), 3 only shown (MG-5231's words).
    struct KeptLook {
        int rank = 3;
        QString status;
        bool otherBranch = false;  // MG-4958: refused for its branch
        std::optional<ai::verbs::VerbRequest> request;
        std::optional<Composition> base;
        std::optional<ai::verbs::VerbCheck> check;
        QString note;  // kind, place and time, and what wasn't checked (N7)
    };
    KeptLook lookAtKept(const ai::apiroute::UnusedAnswer& answer) const;
    bool keepBroughtBack();  // T016: Apply of a brought-back edit keeps its candidate first, named by the opening line (N7)
    std::string broughtBackLabel() const;  // "Answer <call> brought back"

    ws::WorkspaceService* song_;
    bool songStored_ = true;  // ruling 450
    std::string branch_;  // the one in front
    // MG-4958: of the request from its Prepare on (or of the answer brought back), of flow_, and of the last applied result
    std::string requestBranch_, flowBranch_, appliedBranch_;
    QString resultNote_;                                 // shown with the result each time it is offered
    std::optional<ai::apiroute::UnusedAnswer> waiting_;  // a stored answer refused only because another branch is in front
    QString branchName(const std::string& branch) const;  // empty: the song no longer has it
    QString otherBranchText(const std::string& branch) const;
    QString scopeLine() const;  // the scope and, in a song with more than one branch, the branch of the request
    void offerResultHere();
    void offerWaitingAnswer();
    Status openFlow();
    // MG-4958 (FR-004): what this tab holds of one answer. `aside_` has those whose place another branch's request or answer took; each
    // comes back when its branch is in front again. Nothing is asked, recorded or stored when one goes there or comes back.
    struct Aside;
    std::vector<std::unique_ptr<Aside>> aside_;
    QWidget* asideBoxes_ = nullptr;  // never shown; holds their answer boxes, so closing asks about them too
    QLabel* waitingLine_ = nullptr;
    bool asking_ = false;  // confirmSend asks: nothing changes places
    bool isInFront(const std::string& branch) const;
    bool waitsElsewhere() const;  // the answer shown can be applied, but on another branch
    bool branchGone(const std::string& branch) const;
    void exchange(Aside& other);
    void layAside();
    bool takeBack(const QString& said);  // true: the answer of the branch in front is shown, after `said` on the status line
    void markShown();                    // the answer on the screen counts as seen when there is nothing to apply
    void offerNextKept();                // after a stored answer was applied, put aside or deleted
    void sayWhoWaits();
    void refuseForGoneBranch();
    std::shared_ptr<VerbTransport> transport_;
    std::map<std::string, ConsentMover> consentMovers_;  // MG-4440: by place, of every transport that was asked to send here
    std::shared_ptr<VerbTransport> sentBy_, answeredBy_;  // MG-4803: of the last send, and of the answer in the box
    bool songInMemory_ = false;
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
    std::string answerKey_;  // MG-5284 (M5): the record of the brought-back answer in the box; empty for a fresh send
    bool keptLinesOff_ = false;  // reader's finding 8a: a brought-back file that doesn't match its answer line gets no kept line
    std::optional<ai::apiroute::UnusedAnswer> brought_;  // MG-5284: the brought-back answer that Apply would use, else none
    std::filesystem::path keptFolder_;  // MG-5284: the route's folder of the brought-back answer in the box (its kept lines go there)
    QString claimed_;                   // MG-5284 (T027): the stored answer this panel claimed; released when it lets it go
    void releaseClaim();
    void releaseAllClaims();  // of the answers laid aside too
    QString repeatsNote_;  // MG-4369: Claude Code repeated the request in spite of the 0 (plain words), else empty
    std::optional<std::string> modelServed_;  // MG-1329: as VerbSendResult, of the answer now shown
    std::string modelAsked_;
    QLabel* modelNote_ = nullptr;
    bool takenAsUnchanged_ = false;  // takeSongAsUnchangedForTest
    std::string preparedToken_;  // MG-3592 FR-011: the song version the preview was made on ("" = no song yet)
    std::string headToken() const;  // of requestBranch_
    std::string headTokenOf(const std::string& branch) const;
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
    std::shared_ptr<VerbTransport> pinned_;  // setTransport's own; empty: the studio's connection, looked up at each Prepare
    RightsRunner rightsRunner_;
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
    AiAnswerBox* answerBox_ = nullptr;
    CopyNotice* copyNotice_ = nullptr;
    bool keptOffered_ = false;  // MG-5231: offerKeptAnswer ran with a transport
    QString notStored_;  // answerNotStored's reason while applyResult() runs
    StopQuestionRunner stopQuestion_;
    bool closeWhenStopped_ = false;
    bool gotText_ = false;  // the last call brought text; the box holds it
    ProofEPanel* proofE_ = nullptr;
    QFutureWatcher<VerbSendResult>* watcher_ = nullptr;
    std::shared_ptr<std::atomic<bool>> closing_ = std::make_shared<std::atomic<bool>>(false);  // MG-4740: see window_thread.h
    std::shared_ptr<std::atomic<bool>> stopAsked_;  // MG-4805: the person cancelled the running send
    std::unique_ptr<WaitNotice> waitNotice_;  // MG-4822
    bool awaitingReply_ = false;  // from Send until reply() has handled the result
    bool nothingToApply_ = false;  // MG-4958: a decline or a plain answer that nobody has seen yet
};

}  // namespace mg::gui
