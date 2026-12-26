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
#include <functional>
#include <memory>
#include <optional>
#include <vector>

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

namespace mg::gui {

class RefusedPlanDialog;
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
    };
    using ProviderSource = std::function<Connection()>;
    using BriefSource = std::function<composer::SongBrief()>;
    using SessionsSource = std::function<orch::SessionService*()>;
    using ReviewSource = std::function<std::optional<ReviewedPlan>()>;

    AiSongFlow(StudioDocument* doc, ComposerSessionService* composer, QObject* parent = nullptr);
    ~AiSongFlow() override;

    void setProviderSource(ProviderSource f) { provider_ = std::move(f); }
    void setBriefSource(BriefSource f) { brief_ = std::move(f); }
    // MG-3538: writes the chosen number of layers into the brief (0 = none), and tells the limits and cost of such a plan.
    void setLayersControl(std::function<void(int)> write, std::function<QString(int)> limits) {
        writeLayers_ = std::move(write);
        layerLimits_ = std::move(limits);
    }
    int layers() const { return brief_ ? brief_().layers.value_or(0) : 0; }
    void chooseLayers(int layers) {
        if (writeLayers_) writeLayers_(layers);
    }
    QString layerLimits() const { return layerLimits_ && layers() != 0 ? layerLimits_(layers()) : QString(); }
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
    void waitForIdle();
    bool fallbackAnnounced() const { return !fallbackReason_.isEmpty(); }
    QString fallbackReason() const { return fallbackReason_; }
    // The presentation calls this once the fallback notice is visible to the person (MG-590 seam).
    void noteFallbackShown() { fallbackShown_ = fallbackAnnounced(); }
    const std::optional<orch::LlmPlanOutcome>& proposal() const { return proposal_; }
    QString attempt() const { return attempt_; }
    // MG-624: the newest plan attempt when it is refused (its kept text and reasons), read from the song.
    std::optional<orch::PlanAttemptView> refusedAttempt() const;
    bool hasRefusedPlan() const { return refused_; }
    // MG-1316: a song is open, nothing is in flight and the newest plan attempt ended rate limited (read from the song).
    bool retryAvailable() const;
    // MG-1592: the status line of the last step, worded by how the generation really ended.
    struct GenerationEnd {
        orch::SessionStatus status = orch::SessionStatus::Completed;
        int open = 0;             // changes waiting for a decision
        QString details;          // the session service's own sentence (the reason of a failure is there)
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
    // Reset to the default at each new plan proposal. Approval refuses an invalid choice and starts nothing.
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
    void cancel();

signals:
    void stepChanged(mg::composer::AiFlowStep step);
    void statusChanged(const QString& text);
    void planReady(const mg::orch::PlanDraft& draft, const QString& mgl, const QString& source);
    void fallbackRequired(const QString& reason);
    void generationStarted();
    void planValueChoicesChanged();  // MG-1280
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
    std::optional<Connection> clearedToSend(const std::function<std::optional<PlanQuestion>(ws::WorkspaceService&)>& question,
                                            QString* namesNote = nullptr);
    void announceFallback(const QString& reason);
    void sendAsync();
    void onReply();
    void showOutcome(const orch::LlmPlanOutcome& out, const QString& detail = {});  // detail: added to a failed request's reason
    void composerUpdated();
    ws::WorkspaceService* song() const;
    std::string branch() const;
    orch::PlanDraft repairBase() const;
    void refreshAdoptedPlan(bool showPlan);  // MG-3775

    StudioDocument* doc_;
    ComposerSessionService* composer_;
    ProviderSource provider_;
    BriefSource brief_;
    QString settingsFile_;  // MG-4149
    std::function<void(int)> writeLayers_;
    std::function<QString(int)> layerLimits_;
    SessionsSource sessions_;
    // MG-3988: the value that each differing field of the proposal gets with the choices as they are, put into `draft`.
    Result<std::vector<orch::PlanValueDecision>> decideValues(orch::PlanDraft& draft) const;
    ReviewSource review_;
    composer::AiFlowStep step_ = composer::AiFlowStep::Brief;
    QString status_;
    QString fallbackReason_;
    bool fallbackShown_ = false;
    std::optional<orch::PlanDraft> base_;
    std::string briefHash_;
    std::unique_ptr<orch::SongSessionPlanner> planner_;
    std::shared_ptr<ai::ModelProvider> inFlight_;
    std::optional<orch::PlanAsk> ask_;
    std::optional<orch::LlmPlanOutcome> proposal_;
    QString attempt_;
    std::optional<std::vector<std::string>> chosenRoles_;  // MG-1589: unset = the default choice
    std::vector<std::string> startedRoles_;
    std::vector<std::string> acceptPlanValue_;  // MG-1280: fields whose plan value the person chose
    std::vector<composer::PlanSectionState> planSections_;  // MG-3775
    QString planSectionsNote_;                              // MG-3775
    QString planTextNote_;                                  // MG-3986: why the approved plan can't be shown; kept until it is shown again
    bool generating_ = false;
    bool refused_ = false;  // MG-624: the newest attempt is refused
    QFutureWatcher<ai::StructuredResponse>* watcher_;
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

protected:
    void showEvent(QShowEvent* e) override;

private:
    void refresh();
    void refreshChoices();
    void refreshLayers();
    void refreshReviewLine();  // MG-3985
    void refreshRoles();
    void refreshSections();  // MG-3775
    QListWidget* sections_ = nullptr;
    AiSongFlow* flow_;
    QWidget* roles_ = nullptr;  // MG-1589
    std::vector<QCheckBox*> roleBoxes_;
    QWidget* layersRow_ = nullptr;  // MG-3538: shown before the plan is asked for
    QSpinBox* layers_ = nullptr;
    QLabel* layersInfo_ = nullptr;
    QWidget* choices_ = nullptr;
    std::vector<QCheckBox*> choiceBoxes_;
    QString choicesKey_;
    QLabel* steps_;
    QLabel* status_;
    QLabel* reviewLine_ = nullptr;  // MG-3985
    QLabel* unusedLine_ = nullptr;  // MG-3987
    NetworkModeButton* openNetworkMode_;  // MG-4279: under a "Local only" refusal
    QPushButton* primary_;
    QPushButton* offline_;
    QPushButton* refused_;
    QPushButton* newPlan_;
    QPushButton* retry_;
    RefusedPlanDialog* dialog_ = nullptr;
};

}  // namespace mg::gui
