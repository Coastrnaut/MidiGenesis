#pragma once
// MG-3603 (proof E, the window): the brief editor and the proof run around it. BriefEditor shows a brief as Band, Feel,
// Form and Sound; every field is a keyboard-editable control whose label carries its mark as text (said, inferred or
// unresolved with the reason), never colour alone; a cost line says what the next step costs. ProofEPanel drives the
// MG-3602 core run (orch::sentence) over the open song: Brief (local, 0 calls; or the AI brief after its preview and
// confirm), Write (its preview and confirm; each repair send is previewed and confirmed too), the chart check and the
// brief comparison beside Apply, the person's Apply (orch::sentence::applyKept) and Cancel (nothing on main). With no AI
// backend, Write uses the local engines from the brief, says so and sends nothing; the result is labelled offline. The
// panel never switches backend or route by itself.
#include <QStringList>
#include <QWidget>

#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "ai_verb_transport.h"
#include "copy_notice.h"
#include "midigenesis/ai/brief.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/workspace/service.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QVBoxLayout;

namespace mg::gui {

class AiAnswerBox;

class BriefEditor : public QWidget {
    Q_OBJECT
public:
    explicit BriefEditor(QWidget* parent = nullptr);
    void setBrief(const ai::brief::Brief& b);  // shows `b` as the kept brief; the fields start from it
    bool hasBrief() const { return base_.has_value(); }
    // The brief as the fields show it now: the kept brief when nothing changed; otherwise a new brief whose parent is the
    // kept brief's hash, every edited field marked said, unresolved rows re-checked against the profile.
    ai::brief::Brief brief() const;
    QString markText(const std::string& field) const;  // "said" | "inferred" | "unresolved: <reason>"
    void setCostLine(const QString& text);
    QString costLine() const;

    QComboBox* profileBox() const { return profile_; }
    QDoubleSpinBox* tempoBox() const { return tempo_; }
    QLineEdit* metreEdit() const { return metre_; }
    QLineEdit* keyEdit() const { return key_; }
    QLineEdit* sectionsEdit() const { return sections_; }
    QLineEdit* locksEdit() const { return locks_; }
    QLabel* lanesLabel() const { return lanes_; }
    QLabel* kitLabel() const { return kit_; }

signals:
    void edited();

private:
    void refreshMarks();
    std::optional<ai::brief::Brief> base_;
    bool filling_ = false;
    QComboBox* profile_ = nullptr;
    QDoubleSpinBox* tempo_ = nullptr;
    QLineEdit* metre_ = nullptr;
    QLineEdit* key_ = nullptr;
    QLineEdit* sections_ = nullptr;
    QLineEdit* locks_ = nullptr;
    QLabel* lanes_ = nullptr;
    QLabel* kit_ = nullptr;
    QLabel* profileMark_ = nullptr;
    QLabel* bandMark_ = nullptr;
    QLabel* tempoMark_ = nullptr;
    QLabel* metreMark_ = nullptr;
    QLabel* keyMark_ = nullptr;
    QLabel* sectionsMark_ = nullptr;
    QLabel* locksMark_ = nullptr;
    QLabel* kitMark_ = nullptr;
    QLabel* unresolved_ = nullptr;
    QLabel* cost_ = nullptr;
};

class ProofEPanel : public QWidget {
    Q_OBJECT
public:
    // Ruling 450: false while the song has no stored folder (set by the AI panel of the new-song window).
    void setSongStored(bool stored) { songStored_ = stored; }
    ProofEPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);
    ~ProofEPanel() override;

    // The backend for the next run. Null or unset: currentVerbTransport(); none there = Write goes offline, announced.
    void setTransport(std::shared_ptr<VerbTransport> transport);
    void setSentence(const QString& sentence);
    // MG-1544: the window's pad and bass guard for the offline Write (unset: off).
    void setPadBassGuard(std::function<bool()> guard) { padBassGuard_ = std::move(guard); }
    // Each repair send's preview and the person's answer. Unset: a dialog showing the outbound text.
    void setRepairConfirm(std::function<bool(const QString& request)> confirm) { repairConfirm_ = std::move(confirm); }
    // MG-3450: the person's answer to the personal-details question (Keep, Sanitise, Edit or Cancel). Unset: a question
    // box with the four choices, Cancel the default and the Escape answer.
    void setPersonalChoice(std::function<ai::personal::Choice(const QString& question)> choice) { personalChoice_ = std::move(choice); }

    // MG-4046: opens a folder for the person; false when it cannot. Unset: the file manager of the system.
    void setFolderOpener(std::function<bool(const QString& folder)> open) { openFolder_ = std::move(open); }

    bool localBrief();      // Brief: the local brief (0 calls, nothing sent)
    bool prepareAiBrief();  // the AI brief's preview (outbound text and cost); sent only by confirmSend
    bool write();           // Write: the writer send's preview, or with no backend the announced offline song
    bool confirmSend();     // the person's confirm of the shown preview: one send
    void cancelSend();      // stops a running send; nothing is resent
    // MG-3603 M1: the person closes every send of the song's proof runs that has no known outcome (uncertain_closed,
    // never resent); until then no new run starts (proof_e.open_send).
    bool closeOpenSends();
    QPushButton* closeSendButton() const { return closeSend_; }
    bool apply();           // the person's Apply
    // MG-4132 FR-007: stores the person's pending edits before Apply writes the song; returns why they could not be
    // stored, and then Apply does not run (the song made stays for Apply). Unset: nothing is pending.
    void setBeforeWrite(std::function<QString()> store) { beforeWrite_ = std::move(store); }
    void cancelResult();    // the person's Cancel: main gets nothing

    BriefEditor* editor() const { return editor_; }
    QString outboundText() const;
    QString resultText() const;
    QString statusText() const;
    QString modelNote() const;
    QString routeText() const;
    QPushButton* applyButton() const { return apply_; }
    QPushButton* sendButton() const { return send_; }
    QPushButton* replyFolderButton() const { return openReplyFolder_; }
    CopyNotice* copyNotice() const { return copyNotice_; }  // MG-4260
    const orch::sentence::Run* run() const { return run_.get(); }
    bool offlineResult() const { return offline_.has_value(); }

    // MG-4260: one box for each reply of the last send, and one for the AI brief in the editor.
    void setReplyQuestionRunner(std::function<bool(const QString&)> runner);
    void setSongInMemory(bool on) { songInMemory_ = on; }  // the new-song window: only a stored folder makes a reply safe
    bool sending() const { return sending_; }
    void showConnection() { updateButtons(); }  // MG-4844: the line that names the AI, after another one was chosen
    void settingsChanged(const QString& note);  // MG-4260 FR-032: a send that still runs on the old AI settings says so
    bool paidSend() const { return sending_ && runTransport_ && !runTransport_->isMock(); }
    void resultStored(bool briefToo);            // the window stored the applied song in a folder, with its brief or without
    void resultAppliedAgain();                    // MG-5250: before a second try to store it
    void resultNotStored(const QString& reason);  // it could not

signals:
    void songChanged();
    void applied(const QString& sentence, bool offline);  // before songChanged; the new-song window stores the song now
    void sendEnded();

private:
    std::shared_ptr<VerbTransport> backend() const;
    bool ensureRun();
    orch::sentence::Transport dispatcher(const std::string& sentence);
    // MG-3450: asks about the personal details of what a send would carry; Go = prepare it, Sanitised = the caller cleans it
    // first, Stop = nothing.
    enum class PersonalOutcome { Go, Sanitised, Stop };
    // `keptSha`: the review's hash when the person pressed Keep now, for a run that starts after the question (MG-4260:
    // the question comes before a new run, so its Cancel leaves the earlier song's Apply in place).
    PersonalOutcome reviewPersonal(const ai::personal::Review& review, std::string* keptSha);
    void carryKept(const std::string& keptSha);
    bool runStaysOpen() const;  // ensureRun() keeps the current run
    QString personalNote(const ai::personal::Review& review) const;  // " The brief holds 2 personal details: ...; kept."
    // MG-4046: a reply of the send that runs or ran last, and where the backend saved it ("" when it could not). Only the
    // window knows the path; it goes into no record.
    struct SavedReply {
        QString file;
        bool complete = false;  // the file equals the reply; otherwise paths, addresses and keys were removed
        std::string text;       // MG-4260: "" when only the backend knows that there was one
        std::string callId;
        bool notSaved = false;  // MG-4260: the backend tried to save it and could not
    };
    std::vector<AiAnswerBox*> answerBoxes_;  // MG-4260: the replies of the last send; hidden while the backend's file holds one
    AiAnswerBox* briefBox_ = nullptr;        // MG-4260: the reply that became the brief in the editor
    std::function<bool(const QString&)> replyQuestion_;
    QString notStored_;  // resultNotStored's reason while apply() runs
    bool songInMemory_ = false;
    QVBoxLayout* answers_ = nullptr;
    AiAnswerBox* addBox(const SavedReply& reply, const QString& name);
    void answersInSong(const orch::sentence::Run& run);
    void addBoxes();
    void dropBoxes();
    QString songGone();
    QString draftText() const;  // where the song of the run is stored, "" when nowhere
    void noteUnusedReplies(const QString& reason, QStringList lines = {});
    void openReplyFolder();
    std::vector<SavedReply> replies_;
    QString callNote_;          // MG-4865: the call of a stopped send, with its number
    QStringList repeatsNotes_;  // MG-4369: Claude Code's own repeats in the sends of the running send, in plain words
    QString replyFolder_;
    std::function<bool(const QString&)> openFolder_;

    void showResult();
    void setStatus(const QString& s);
    void updateButtons();
    void clearPreview();
    CopyNotice* copyNotice_ = nullptr;

    ws::WorkspaceService* song_;
    bool songStored_ = true;  // ruling 450
    std::shared_ptr<VerbTransport> transport_;
    bool pinned_ = false;
    std::function<bool(const QString&)> repairConfirm_;
    std::function<ai::personal::Choice(const QString&)> personalChoice_;  // MG-3450
    std::function<bool()> padBassGuard_;  // MG-1544
    std::function<QString()> beforeWrite_;
    Status lockBeforeSend(const orch::sentence::Run& run) const;  // MG-4740: with the newest edits stored
    bool sameAiAsPrepared();  // MG-4844: false: another AI is chosen, or none can be used; the preview is dropped and the status says so
    bool lockedNow();  // MG-4740: true: a lock is in the way of the run, and the status says so
    std::shared_ptr<std::atomic<bool>> closing_ = std::make_shared<std::atomic<bool>>(false);  // MG-4740: see window_thread.h
    bool storedForSend();  // MG-4740: false: the edits could not be stored, and the status says so
    std::shared_ptr<orch::sentence::Run> run_;  // M2: a running send holds its own reference
    std::shared_ptr<VerbTransport> runTransport_;
    std::optional<orch::sentence::PreparedSend> pending_;
    std::optional<ai::brief::Brief> pendingBrief_;  // the brief a prepared write is for
    std::string pendingSentence_;  // L2: the sentence of the prepared send (not the live text box)
    struct Offline {
        Composition song;
        ai::brief::Brief brief;
        std::string mainToken;
    };
    std::optional<Offline> offline_;
    bool sending_ = false, stopped_ = false;
    bool personStopped_ = false;  // MG-4866: the send ended by Cancel or Stop, not by a setting
    std::shared_ptr<std::atomic<bool>> stopNow_ = std::make_shared<std::atomic<bool>>(false);  // MG-4805: stopped_ for the sending thread

    QLabel* route_ = nullptr;
    QPlainTextEdit* sentence_ = nullptr;
    QPushButton* brief_ = nullptr;
    QPushButton* aiBrief_ = nullptr;
    BriefEditor* editor_ = nullptr;
    QPushButton* write_ = nullptr;
    QPlainTextEdit* outbound_ = nullptr;
    QLabel* cost_ = nullptr;
    QPushButton* send_ = nullptr;
    QPushButton* stop_ = nullptr;
    QPushButton* closeSend_ = nullptr;
    QPlainTextEdit* result_ = nullptr;
    QPushButton* apply_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QPushButton* openReplyFolder_ = nullptr;
    QLabel* status_ = nullptr;
    QLabel* modelNote_ = nullptr;  // MG-1329 FR-012: which model wrote a kept answer of another model; until the next send
};

}  // namespace mg::gui
