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

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "ai_verb_transport.h"
#include "midigenesis/ai/brief.h"
#include "midigenesis/orchestration/sentence_song.h"
#include "midigenesis/workspace/service.h"

class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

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
    // MG-3939: an unused reply that no route stored is shown in the result and held only by this window.
    bool holdsUnsavedReply() const { return unusedHere_; }
    // Asked before the next send, an offline Write or Discard would drop such a reply; false = nothing changes. Unset: nothing
    // is asked. `draftLine`: the draft line that keeps the reply's song ("" when none), so only the full text would be lost.
    void setMayLoseReply(std::function<bool(const QString& draftLine)> ask) { mayLoseReply_ = std::move(ask); }
    QString unusedReplyDraftLine() const { return unusedDraftLine_; }
    // The song lives only in memory (the window for a new song): a draft line of it is no safe place either.
    void setSongInMemory(bool on) { songInMemory_ = on; }
    const orch::sentence::Run* run() const { return run_.get(); }
    bool offlineResult() const { return offline_.has_value(); }

signals:
    void songChanged();

private:
    std::shared_ptr<VerbTransport> backend() const;
    bool ensureRun();
    orch::sentence::Transport dispatcher(const std::string& sentence);
    // MG-3450: asks about the sentence's personal details; Go = prepare it, Sanitised = prepare `*sanitised`, Stop = nothing.
    enum class PersonalOutcome { Go, Sanitised, Stop };
    PersonalOutcome reviewPersonal(const std::string& sentence, std::string* sanitised);
    QString personalNote(const ai::personal::Review& review) const;  // " The brief holds 2 personal details: ...; kept."
    // MG-4046: a reply of the send that runs or ran last, and where the backend saved it ("" when it could not). Only the
    // window knows the path; it goes into no record.
    struct SavedReply {
        QString file;
        bool complete = false;  // the file equals the reply; otherwise private parts were removed
        QString text;           // MG-3939: the reply itself, shown when the route stores none (onlyHere)
        bool onlyHere = false;  // the route stores no text by itself (Claude API): this window holds the only copy
    };
    void noteUnusedReplies(const QString& reason, QStringList lines = {});
    void openReplyFolder();
    std::vector<SavedReply> replies_;
    std::function<bool(const QString&)> mayLoseReply_;
    void setResult(const QString& text);  // replaces the result text, and with it a shown unused reply
    QString unusedDraftLine_;
    bool unusedHere_ = false;
    bool songInMemory_ = false;
    bool mayDropUnusedReply(const QString& nothingDone);  // MG-3939: asks before a shown, unused, unstored reply is replaced  // MG-3939: an unused reply is shown below and only this window holds it
    QString replyFolder_;
    std::function<bool(const QString&)> openFolder_;

    void showResult();
    void setStatus(const QString& s);
    void updateButtons();
    void clearPreview();

    ws::WorkspaceService* song_;
    std::shared_ptr<VerbTransport> transport_;
    bool pinned_ = false;
    std::function<bool(const QString&)> repairConfirm_;
    std::function<ai::personal::Choice(const QString&)> personalChoice_;  // MG-3450
    std::function<bool()> padBassGuard_;  // MG-1544
    std::function<QString()> beforeWrite_;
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
    bool sending_ = false;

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
