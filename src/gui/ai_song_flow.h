#pragma once
// AI song creation flow (MG-592, Round 4): the guided "Compose with AI" path - brief, LLM plan, plan review (plan card
// and plan editor), full-song generation through the roles, approval - as one controller plus a small step panel.
// It reuses the existing panels and services; it owns no musical state:
// - Brief: the MG-447 Brief tab; the brief is saved (composer::saveForDispatch) before anything is asked.
// - AI plan: MG-593 SongSessionPlanner over the provider chain the studio supplies (AiSongFlow::ProviderSource is the
//   seam for the Round 4 connection work MG-587..MG-590; by default the composer session's provider with its consent).
//   The request is recorded before it is sent; the send runs off the GUI thread; the checked plan is stored before the
//   flow shows it. When no model is connected or the request fails, the fallback is announced in the step panel (and
//   to the MG-537 alert center); only the person's "Continue offline" makes the built-in plan.
// - Plan review: the stored proposal is shown in the MG-451 plan card and opened in the MG-452 plan editor.
// - Generate: approval adopts the reviewed plan (MG-593: saved plan, started session, guided plan approval, ready tasks)
//   and starts the MG-221/MG-330 composer session from its MGL plan; the roles run off the GUI thread and every staged
//   proposal is persisted (MG-330) before the session view lists it.
// - Approve: the person approves or rejects each change in the composer Session tab (or the Approvals tab).
// The current step is derived from the durable records on (re)open (composer::flowSnapshot); nothing is sent on reopen.
// MG-624: a refused plan's kept text is shown with its reasons in RefusedPlanDialog ("Show refused plan" in the panel);
// the person's edit is checked locally and saved before its result is shown (saveRepair); a valid edit becomes the
// proposal (marked repaired by the person) and the flow moves to plan review. Nothing is sent.
#include <QFutureWatcher>
#include <QObject>
#include <QStringList>
#include <QWidget>
#include <atomic>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "account_in_use.h"
#include "ai_answer_box.h"
#include "lock_in_the_way.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/composer/ai_song_flow.h"
#include "midigenesis/composer/brief.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "plan_editor_panel.h"

class QLabel;
class QPushButton;
class QCheckBox;
class QSpinBox;
class QListWidget;
class QTimer;

namespace mg::gui {

class RefusedPlanDialog;
class WaitNotice;
class StudioDocument;
class ComposerSessionService;

class AiSongFlow : public QObject {
    Q_OBJECT
public:
    // The connected model, or why there is none (the reason is announced as the fallback reason).
    struct Connection {
        std::shared_ptr<ai::ModelProvider> provider;
        QString unavailable;
        QString model;  // "" = provider default
        int maxTokens = 0;  // output limit of the plan request; 0 = the planner's default (4096)
        bool constrainToGrammar = false;  // MG-1254: the saved option; refused when the provider takes no grammar
        QString profile;  // MG-1313: the provider profile id ("" = unknown)
    };
    // MG-4871: asked before a generation with a model when the song doesn't say whether this plan's generation has already run. Without a
    // prompter such a generation isn't started.
    using StartAgainPrompter = std::function<bool(const QString& question)>;
    void setStartAgainPrompter(StartAgainPrompter f) { startAgainPrompter_ = std::move(f); }
    bool hasStartAgainPrompter() const { return static_cast<bool>(startAgainPrompter_); }
    using ProviderSource = std::function<Connection()>;
    // MG-4844: the AI that the roles would ask now, named without asking anybody. key: "" = none can be used.
    struct NamedAi {
        QString key, goesTo, unavailable;
        QString who;  // goesTo without "Goes to: "; kept with an approval
        AccountInUse account;  // MG-5429
    };
    using BriefSource = std::function<composer::SongBrief()>;
    using SessionsSource = std::function<orch::SessionService*()>;
    using ReviewSource = std::function<std::optional<ReviewedPlan>()>;

    AiSongFlow(StudioDocument* doc, ComposerSessionService* composer, QObject* parent = nullptr);
    ~AiSongFlow() override;

    void setProviderSource(ProviderSource f) { provider_ = std::move(f); connected_ = {}; }
    // MG-5313: is a model connected? Asked at each refresh, so it asks the person nothing and counts nothing. Without it: yes, when there is a
    // provider source.
    void setConnectedSource(std::function<bool()> f) { connected_ = std::move(f); }
    void setNamedAiSource(std::function<NamedAi()> f) { namedNow_ = std::move(f); named_.reset(); }
    // The line beside Approve and beside Start generation: which AI the roles ask, and at Start generation also when the plan was
    // approved with another one. It is named when the plan is shown and changes only at a refused press, so that the person sees the
    // change. Empty elsewhere and for an offline plan.
    QString rolesGoTo();
    // MG-4844 amendment 002: the line beside "Ask AI for a plan": which AI is asked. Empty at the other steps.
    QString planGoesTo();
    // The page is shown (`anew`), or another AI was chosen: the line of the plan request names the AI of now. While the page stays in
    // sight a name in it changes only at a refused press; "no AI" gives way at once.
    void nameThePlansAi(bool anew);
    void setBriefSource(BriefSource f) { brief_ = std::move(f); }
    // MG-3538: writes the chosen number of layers into the brief (0 = none), and tells the limits and cost of such a plan.
    // `limits` gets the plan request that would be sent now, so that its cost is the one that is set aside (MG-4842).
    void setLayersControl(std::function<void(int)> write, std::function<QString(int, const ai::StructuredRequest&)> limits) {
        writeLayers_ = std::move(write);
        layerLimits_ = std::move(limits);
    }
    int layers() const { return brief_ ? brief_().layers.value_or(0) : 0; }
    void chooseLayers(int layers) {
        if (writeLayers_) writeLayers_(layers);
    }
    QString layerLimits() const;
    // MG-4149: the window's own settings file; the person's name list lies beside it ("" = the usual settings folder).
    void setSettingsFile(const QString& path) { settingsFile_ = path; }
    void setSessionsSource(SessionsSource f) { sessions_ = std::move(f); }
    // MG-3985: the plan editor's answer for the AI plan in review: its form, or why approval stops. No answer (there is no
    // editor) = the stored proposal unchanged; the line says so.
    void setReviewSource(ReviewSource f) { review_ = std::move(f); }
    // The line before approval: which plan it uses, or why it isn't possible; empty outside the review step.
    QString reviewLine() const;
    QString unusedLine() const;  // MG-3987: the person's changes that this song will not use, "" when there are none

    composer::AiFlowStep step() const { return step_; }
    QString statusText() const { return status_; }
    bool isBusy() const;
    // MG-4441: a plan is asked of an AI that isn't a stand-in, until its end is stored; heldBack: the provider asked for a wait, so the
    // request hasn't been sent.
    bool paidRequestRuns() const { return ask_ && !ask_->who.mock; }
    bool requestHeldBack() const { return inFlight_ && inFlight_->waitBeforeSendMs() > 0; }
    // A question that waits for the provider's pause isn't recorded yet: closing gives it up, or it would leave while closing asks.
    void cancelUnrecorded() {
        if (held_) cancel();
    }
    // MG-5292: the words of a plan's answer that the song could not store. In memory only, until the person deletes them or the next
    // request for a plan is recorded.
    const std::optional<AiAnswerBox::Answer>& unstoredAnswer() const { return unstoredAnswer_; }
    QString unstoredAnswerNote() const { return unstoredNote_; }
    void dropUnstoredAnswer();
    void setAnswerDropCheck(std::function<bool()> f) { answerDropCheck_ = std::move(f); }  // asked before the next request; false: nothing is sent
    void waitForIdle();
    bool fallbackAnnounced() const { return !fallbackReason_.isEmpty(); }
    QString fallbackReason() const { return fallbackReason_; }
    // The presentation calls this once the fallback notice is visible to the person (MG-590 seam).
    void noteFallbackShown() { fallbackShown_ = fallbackAnnounced(); }
    const std::optional<orch::LlmPlanOutcome>& proposal() const { return proposal_; }
    QString attempt() const { return attempt_; }
    // MG-624: the newest plan attempt when it is refused, or failed with a kept text (MG-5293), read from the song.
    std::optional<orch::PlanAttemptView> refusedAttempt() const;
    bool hasRefusedPlan() const { return refused_; }
    // MG-1316: a song is open, nothing is in flight and the newest plan attempt ended rate limited (read from the song).
    bool retryAvailable() const;
    // MG-1592: the status line of the last step, worded by how the generation really ended.
    struct GenerationEnd {
        orch::SessionStatus status = orch::SessionStatus::Completed;
        int open = 0;             // changes waiting for a decision
        QString details;          // the session service's own sentence (the reason of a failure is there)
        QString roles;            // MG-3013: whether every role finished, as its own sentence ("" when the details hold it)
        QString notRun;           // MG-3517: the specialists that did not work, as a sentence
        QStringList staged;       // "<role> <count>"
        QStringList waiting;      // MG-1592: sections with changes waiting, "<label> (bars a-b): <count>"
    };
    static QString generationEndText(const GenerationEnd& end);
    // Local check of an edited plan (nothing stored, nothing sent), with the person's name list as it is now (MG-4149).
    std::vector<orch::PlanReason> checkRepair(const QString& text) const;
    // The person's repair of the refused attempt: saved, then shown; a valid plan moves the flow to Review.
    Result<orch::LlmPlanOutcome> saveRepair(const QString& text);
    // MG-1280: the plan-versus-brief conflicts of the proposal under review (empty outside plan review), and the person's
    // per-field choice to use the plan's value (off by default; cleared by a new proposal, a reopen and the approval).
    // At approval a chosen field takes the plan's value and every other conflicting field the brief's; the decisions are recorded
    // in the adoption record (MG-674). MG-3988: a value in the Plan editor that is neither of the two is used instead.
    std::vector<orch::PlanDivergence> planValueConflicts() const;
    void setUsePlanValue(const std::string& field, bool use);
    std::vector<std::string> acceptedPlanValues() const { return acceptPlanValue_; }
    // MG-3988: the person changed this field (tempo, meter, key) in the Plan editor: the plan's value ticks its choice, the
    // brief's value unticks it, another value leaves it.
    void planValueEdited(const QString& field);
    // MG-3988: the Plan editor shows the person's plan again (a saved one, or its unsaved content): a field with the plan's value
    // ticks its choice. The AI's own draft holds the brief's values, so it ticks none.
    void takeEditorValues();
    // MG-1589: the roles the generation runs (one choice per role profile; default orch::aiSongRoleChoices()' defaultOn).
    // Reset to the default at each new plan proposal. Approval refuses an invalid choice and starts nothing. MG-3985: after the approval
    // they are the approved ones, which can't be changed any more.
    std::vector<std::string> chosenRoles() const;
    void setRoleChosen(const std::string& role, bool on);
    void resetRoleChoice() { chosenRoles_.reset(); }
    // The roles of the last started generation (empty before one starts).
    const std::vector<std::string>& startedRoles() const { return startedRoles_; }
    // MG-3775: at generate and approve with an adopted plan, one row per plan section and where it stands in the guided
    // session (composer::planSectionStates); empty at the other steps. Read from the stored records only (nothing sent):
    // on begin(), after an approval and whenever the composer session reports a change. When a record cannot be read the
    // rows stay empty and planSectionsNote() says why.
    const std::vector<composer::PlanSectionState>& planSections() const { return planSections_; }
    QString planSectionsNote() const { return planSectionsNote_; }

public slots:
    // Re-reads the durable records and shows the step they reached (no provider contact).
    bool begin();
    // Saves the brief, then asks the connected model for the plan (or announces the fallback).
    bool askForPlan();
    // Only after an announced, shown fallback: the built-in plan.
    bool continueOffline();
    // MG-1316: the person's retry of the rate-limited plan request: the same request once, recorded first. Never saves the
    // brief or reads the Brief tab.
    bool retryPlanStep();
    // The person's approval of the reviewed plan; starts the generation through the roles.
    bool approvePlan();
    // MG-4871: an approved plan whose generation never started (an older record, or the program ended before the run):
    // "Start generation" starts exactly one run from the stored plan. Nothing is approved again and the approval sends
    // nothing; the run's own requests follow the usual consent and limits.
    bool canStartGeneration() const { return startable_; }
    // MG-3985: Start generation is offered, but the approval (of an earlier version) doesn't say which roles were chosen.
    bool rolesUnknown() const { return startable_ && !approvedRoles_; }
    bool startGeneration();
    void cancel();

signals:
    // MG-4441: a plan request has ended and its outcome is stored, or its words are in the box: `answersKept` is false then.
    void requestEnded(bool answersKept);
    void unstoredAnswerChanged();  // MG-5292
    void stepChanged(mg::composer::AiFlowStep step);
    void statusChanged(const QString& text);
    void planReady(const mg::orch::PlanDraft& draft, const QString& mgl, const QString& source);
    void fallbackRequired(const QString& reason);
    void generationStarted();
    void planValueChoicesChanged();  // MG-1280
    void rolesChanged();             // MG-1589: another choice of roles
    void reviewChanged();            // MG-3985: reviewLine() may read differently now
    void planSectionsChanged();      // MG-3775
    // MG-3775: on (re)open at generate or approve, the adopted plan as MGL for the plan card, with its source.
    void adoptedPlanReady(const QString& mgl, const QString& source);

private:
    void setStep(composer::AiFlowStep s);
    void setStatus(const QString& s);
    // One plan question: what it says (checked for private words), the base plan, the brief's hash, and how the brief is saved
    // before anything is asked (sets the hash; empty for a retry, which saves nothing).
    struct PlanQuestion {
        std::string words;
        orch::PlanDraft base;
        std::string briefHash;
        std::function<bool(PlanQuestion&)> save;
    };
    // Every check between the person's press and the record of a plan request, for the first request and for the retry
    // (MG-1316) alike: busy, song, private marks and words, the saved brief, locks (MG-4043), the connection with its consent,
    // the name list (MG-4149) and the grammar (MG-1254). A new check belongs here. The answer is the connection to send with;
    // nullopt = nothing is sent or recorded, and the status line says why. Budget and limits are the connection's own.
    std::optional<Connection> clearedToSend(const QString& button, const std::function<std::optional<PlanQuestion>(ws::WorkspaceService&)>& question,
                                            QString* namesNote = nullptr);
    void announceFallback(const QString& reason);
    void sayNotAsked(const LockInTheWay& lock);  // MG-4740, MG-4043
    void sendAsync();
    // MG-4822: calls `go` at once, or after the pause that the provider asked for. Until then nothing of the request is stored or
    // sent, so Cancel, another song or the end of the program leave the flow as it was.
    bool afterThePause(const std::shared_ptr<ai::ModelProvider>& provider, const QString& who, std::function<bool()> go);
    void lookAtThePause();
    void dropHeld(const QString& why);
    void onReply();
    std::optional<orch::PlanStep> takeReply(const ai::StructuredResponse& reply);  // MG-5292: nothing: not stored, and the question has ended
    std::optional<AiAnswerBox::Answer> unstoredAnswer_;
    // MG-5293: what the box says of that answer, and the part of the message that points to the box (it goes when the box is empty).
    QString unstoredNote_, unstoredPlace_;
    void setUnstoredAnswer(AiAnswerBox::Answer answer, const QString& note, const QString& place);
    QString keptWords(const orch::LlmPlanOutcome& out) const;  // what the song keeps of an answer that is no usable plan
    orch::SongSessionPlanner& planner(ws::WorkspaceService& song);  // makes planner_ when there is none
    std::function<bool()> answerDropCheck_;
    void showOutcome(const orch::LlmPlanOutcome& out, const QString& detail = {});  // detail: added to a failed request's reason
    void composerUpdated();
    ws::WorkspaceService* song() const;
    std::string branch() const;
    orch::PlanDraft repairBase() const;
    void refreshAdoptedPlan(bool showPlan);  // MG-3775
    bool anotherAi(const QString& button);   // MG-4844: the AI of now isn't the named one; says so and names it
    bool anotherPlanAi(const QString& button);  // the same for the plan request
    bool accountRefused(AccountInUse account, const QString& earlier = {});  // MG-5429: another account of the same AI would pay, and there is no yes
    QString approvedWith() const;            // MG-4844: "" when the plan was approved with the named AI
    std::optional<orch::CompositionBrief> leadBriefFor(const std::vector<std::string>& roles) const;
    // MG-4871: the generation from an adoption, shared by the approval and by Start generation.
    Connection connectionFor(const std::string& planSource);  // may ask for consent; empty for a plan that was made offline
    bool startRun(const orch::PlanAdoption& adopted, const Connection& connection, const QString& mgl, const std::vector<std::string>& roles,
                  std::optional<orch::CompositionBrief> leadBrief, const QString& decided, bool askFirst, const QString& rolesNote);

    StudioDocument* doc_;
    ComposerSessionService* composer_;
    ProviderSource provider_;
    std::function<bool()> connected_;
    QString notOfferedText() const;
    std::string unreadCode_;  // MG-5313: why Start generation isn't offered although nobody can tell whether the plan's generation has run
    BriefSource brief_;
    QString settingsFile_;  // MG-4149
    std::function<void(int)> writeLayers_;
    std::function<QString(int, const ai::StructuredRequest&)> layerLimits_;
    SessionsSource sessions_;
    // MG-3988: the value that each differing field of the proposal gets with the choices as they are, put into `draft`.
    Result<std::vector<orch::PlanValueDecision>> decideValues(orch::PlanDraft& draft) const;
    ReviewSource review_;
    composer::AiFlowStep step_ = composer::AiFlowStep::Brief;
    bool startable_ = false;  // MG-4871: an approved plan without a run
    bool ran_ = false;        // MG-4871: the approved plan's generation has run (or left requests)
    bool unclear_ = false;    // MG-4871: nobody can say whether it has run
    StartAgainPrompter startAgainPrompter_;
    std::string runToNote_;   // MG-4871: the attempt whose started run isn't stored yet
    QString noteRun();        // why it could not be stored; empty: nothing to store, or stored
    composer::PlanRunTrace runTrace(const orch::PlanAttemptView& approved) const;
    QString ranAlreadyText() const;
    QString status_;
    QString fallbackReason_;
    bool fallbackShown_ = false;
    std::optional<orch::PlanDraft> base_;
    std::string briefHash_;
    std::unique_ptr<orch::SongSessionPlanner> planner_;
    // MG-4043: the locks of the open song that a plan from `base` cannot keep; empty when there are none.
    LockInTheWay lockInTheWayOf(const orch::PlanDraft& base) const;
    std::shared_ptr<std::atomic<bool>> closing_ = std::make_shared<std::atomic<bool>>(false);  // MG-4740: see window_thread.h
    LockInTheWay repairLock_;  // MG-4740: why the repair request of the last answer was not sent
    LockInTheWay sendLock_;    // MG-4362: what the last check before a send found; the failure that comes back holds only its text
    std::shared_ptr<ai::ModelProvider> inFlight_;
    std::function<NamedAi()> namedNow_;  // MG-4844
    // MG-5429: the Claude account last named, agreed to or used in this song's session. A page that is shown again goes on naming it, so
    // the next press asks about another one.
    std::optional<AccountInUse> knownAccount_;
    std::string knownAccountSong_;
    // The plan and the account of a Yes at Start generation; a start that fails after it doesn't ask again.
    std::string agreedPlan_;
    AccountInUse agreedAccount_;
    NamedAi nameAnew();  // the AI of now with that account
    std::optional<NamedAi> named_;       // MG-4844: the one that the person sees beside Approve or Start generation
    std::string startSource_, startAuthor_;  // MG-4844: of the approved plan: its source and the model that wrote it
    std::optional<orch::ApprovedRun::NamedAi> approvedAi_;
    std::optional<orch::PlanAsk> ask_;
    bool requestLeft_ = false;  // MG-4784: a request of this question has gone out
    bool cancelled_ = false;  // MG-4749: the person cancelled the plan request; no repair is asked for
    std::optional<orch::LlmPlanOutcome> proposal_;
    QString attempt_;
    std::optional<std::vector<std::string>> chosenRoles_;  // MG-1589: unset = the default choice
    std::optional<std::vector<std::string>> approvedRoles_;  // MG-3985: stored with the approval that is shown now
    std::vector<std::string> startedRoles_;
    std::vector<std::string> acceptPlanValue_;  // MG-1280: fields whose plan value the person chose
    std::vector<composer::PlanSectionState> planSections_;  // MG-3775
    QString planSectionsNote_;                              // MG-3775
    QString planTextNote_;                                  // MG-3986: why the approved plan can't be shown; kept until it is shown again
    bool generating_ = false;
    bool refused_ = false;  // MG-624: the newest attempt is refused; MG-5293: or failed, and its text is kept
    QFutureWatcher<ai::StructuredResponse>* watcher_;
    std::unique_ptr<WaitNotice> waitNotice_;  // MG-4822: a request that is already recorded and held back in send()
    struct Held {  // MG-4822: a question that waits, not yet recorded
        std::shared_ptr<ai::ModelProvider> provider;
        QString who;
        std::function<bool()> go;
        ws::WorkspaceService* song = nullptr;
        std::string branch;
    };
    std::optional<Held> held_;
    QTimer* pause_ = nullptr;
    bool cancelledWait_ = false;              // MG-4822: Cancel was pressed while the request was held back after a rate limit
};

class NetworkModeButton;

// The step panel of the AI composer's "Compose with AI" tab: the five steps as text (current, done, to do - not colour
// alone), the status line (also the fallback announcement), the next action and "Continue offline" when announced.
class AiSongFlowPanel : public QWidget {
    Q_OBJECT
public:
    AiSongFlowPanel(AiSongFlow* flow, QWidget* parent = nullptr);
    QPushButton* primaryButton() const { return primary_; }
    QPushButton* offlineButton() const { return offline_; }
    QLabel* stepsLabel() const { return steps_; }
    QLabel* statusLabel() const { return status_; }
    AiAnswerBox* answerBox() const { return answer_; }  // MG-5292
    bool mayLoseAnswer() { return answer_->mayDrop(AiAnswerBox::Leave::Close); }
    QPushButton* refusedButton() const { return refused_; }
    QPushButton* retryButton() const { return retry_; }  // MG-1316: shown only when the plan request was rate limited
    QPushButton* newPlanButton() const { return newPlan_; }  // MG-1982: shown at plan review when the plan has no notes or the like
    // MG-1280: one checkbox per plan-versus-brief conflict at plan review (object name planValueChoice_<field>).
    std::vector<QCheckBox*> planValueChoices() const { return choiceBoxes_; }
    // MG-1589: one checkbox per role profile (20, object name roleChoice_<id>), shown at plan review.
    std::vector<QCheckBox*> roleChoices() const { return roleBoxes_; }
    // MG-3775: the read-only "Plan sections" list (object name aiSongPlanSections), shown at generate and approve.
    QListWidget* planSectionsList() const { return sections_; }
    // MG-624: opens (or raises) the refused plan view; nullptr when there is no refused plan.
    RefusedPlanDialog* openRefusedPlan();
    // Runs the action the primary button offers for the current step.
    bool triggerPrimary();
    void showConnection();  // MG-4844: the cost line and the named AI, after another AI was chosen

protected:
    void showEvent(QShowEvent* e) override;

private:
    void refresh();
    void refreshChoices();
    void refreshLayers();
    void refreshReviewLine();  // MG-3985
    void refreshRoles();
    void refreshGoesTo();  // MG-4844
    void refreshSections();  // MG-3775
    QListWidget* sections_ = nullptr;
    AiSongFlow* flow_;
    QWidget* roles_ = nullptr;  // MG-1589
    QLabel* rolesTitle_ = nullptr;  // MG-3985: which choice the boxes show
    std::vector<QCheckBox*> roleBoxes_;
    QWidget* layersRow_ = nullptr;  // MG-3538: shown before the plan is asked for
    QSpinBox* layers_ = nullptr;
    QLabel* layersInfo_ = nullptr;
    QWidget* choices_ = nullptr;
    std::vector<QCheckBox*> choiceBoxes_;
    QString choicesKey_;
    QLabel* steps_;
    QLabel* status_;
    AiAnswerBox* answer_ = nullptr;
    QLabel* reviewLine_ = nullptr;  // MG-3985
    QLabel* unusedLine_ = nullptr;  // MG-3987
    NetworkModeButton* openNetworkMode_;  // MG-4279: under a "Local only" refusal
    QLabel* goesTo_;  // MG-4844
    QPushButton* primary_;
    QPushButton* offline_;
    QPushButton* refused_;
    QPushButton* newPlan_;
    QPushButton* retry_;
    RefusedPlanDialog* dialog_ = nullptr;
};

}  // namespace mg::gui
