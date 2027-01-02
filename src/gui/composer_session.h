#pragma once
// Composer session (MG-221, MG-330): the studio front end of the MG-218 coordinator. Starts a session from a brief (lead
// composer plan first) or from the current MGL plan, runs it off the GUI thread, shows the plan and role order, findings
// with bars and tracks, every proposal with its merge decision, footprint and pending id, the run log and budget usage,
// and lets the user approve or reject each staged change. Approval and rejection go through the MG-202 composition state
// (the coordinator never approves); an approved change replaces the studio composition through StudioDocument::approve
// with the revision token the session was prepared against (MG-327). Cancel stops the session before the next role.
// Offline by default: a provider is used only when the user ticks "Use the selected provider" and, for providers that
// require consent, only after an MG-171 consent grant; without consent the session runs offline and says so.
//
// MG-330: the authoritative session state lives in ComposerSessionService, owned by the studio window, not in any panel.
// Panels are views over one service: destroying and recreating a panel (closing it, switching workspace views) loses
// no task, proposal, finding or status and does not stop a run. In a song workspace every staged proposal's candidate is
// saved as an agent candidate version (MG-329 saveCandidate) and the session record (mg.composer.session/1) is kept in
// the workspace checkpoint drafts after each run and decision; reopening the workspace restores the record (unfinished
// work shown as interrupted, nothing sent anywhere) and restored proposals stay approvable through their stored
// candidates with the same base-token, lock and hash checks. Every control has an accessible name. All composition
// logic stays in mg_core.
#include <QFutureWatcher>
#include <QObject>
#include <QWidget>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "account_in_use.h"
#include "ai_answer_box.h"
#include "lock_in_the_way.h"
#include "document.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/orchestration/durable_role_loops.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/cancellation.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/lead_composer.h"
#include "midigenesis/orchestration/role_configuration.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace/storage_budget.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace mg::orch {
class RunSendGate;  // MG-4749
}

namespace mg::gui {
class RunProviderGate;  // MG-832, composer_session.cpp
class OpenSong;         // MG-4044, composer_session.cpp
class WaitNotice;       // MG-4822, wait_notice.h
}

class QCheckBox;
class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

namespace mg::gui {

class ComposerSessionService : public QObject {
    Q_OBJECT
public:
    // What the studio offers when the user asks for provider use. `provider` null = unavailable (reason in `unavailable`).
    struct ProviderAccess {
        std::shared_ptr<ai::ModelProvider> provider;
        qt::ConsentRequest request;  // used when the provider requires consent
        QString unavailable;
        QString model;  // MG-4765: the model's name; empty: the one in `request`
        QString noPrice;  // MG-4765: why every request would be refused, when the model has no price
        QString profile;  // MG-1313: the provider profile id ("" = unknown); a role saved with another one runs offline
    };
    using ProviderSupplier = std::function<ProviderAccess()>;
    using ConsentPrompter = std::function<qt::ConsentScope(const qt::ConsentRequest&)>;
    // MG-4844: the AI that a session would ask now, read from the settings without asking anybody. key: "" = none can be used.
    struct NamedAi {
        QString key, who, unavailable;
        AccountInUse account;  // MG-5429
        QString text() const { return key.isEmpty() ? tr("No AI can be used (%1), so the roles run offline.").arg(unavailable) : tr("Goes to: %1.").arg(who) + account.text(); }
    };

    struct StartParams {
        QString genre;  // empty = the lead composer chooses
        int durationSeconds = 60;
        int seed = 1;
        int maxSteps = 16;
        int providerCalls = 4;
        bool useProvider = false;
        AccountInUse account;  // MG-5429: the one that the person saw or agreed to; a run's record keeps its mark
        // MG-611: provider roles use their musical tools when the provider reports tool use (default on). A tool loop
        // makes up to orch::kDefaultRoleToolTurns provider calls per role, within providerCalls.
        bool useTools = true;
        // MG-1593: provider turns per role with tools on (2..8); tools off makes one turn per role, so this stays at the
        // default then (any other value is refused).
        int toolTurns = orch::kDefaultRoleToolTurns;
        // MG-614: coordinator roles of the session (empty = the default session); the AI song flow adds the generation
        // specialists (orch::aiSongSessionRoles()).
        std::vector<std::string> roles;
        // MG-1589: plan-text runs that list lead_composer start with this brief (the coordinator needs one for that role).
        std::optional<orch::CompositionBrief> leadBrief;
    };
    // MG-611: one-line cost note shown next to every tools switch.
    static QString toolCostNote();

    // One row of the proposals view: live (coordinator) or restored (session record).
    struct ProposalRow {
        QString id, role, stage, decision, status, pending, footprint, summary;
        bool approvable = false;
    };

    explicit ComposerSessionService(StudioDocument* doc, QObject* parent = nullptr);
    StudioDocument* document() const { return doc_; }  // MG-4341
    ~ComposerSessionService() override;

    void setPlanSupplier(std::function<QString()> f) { planSupplier_ = std::move(f); }
    void setProviderSupplier(ProviderSupplier f) { providerSupplier_ = std::move(f); }
    void setNamedAiSource(std::function<NamedAi()> f) { namedNow_ = std::move(f); }
    std::optional<NamedAi> namedAi() const { return namedNow_ ? std::optional<NamedAi>(namedNow_()) : std::nullopt; }
    // What the person saw named before the press. A start whose AI is another one by then sends nothing and says so.
    void setShownAi(std::optional<NamedAi> shown) { shownAi_ = std::move(shown); }
    const std::optional<NamedAi>& shownAi() const { return shownAi_; }  // MG-5429: after a Yes with the account that got it
    bool resumableAsksAi() const { return resume_ && resume_->params.useProvider && resumeInfo().available; }
    // MG-4105: the current network settings as a key (the window's Models panel); read when a run takes its provider.
    void setNetworkKeySource(std::function<QString()> f) { networkKey_ = std::move(f); }
    // MG-4227: whether the stored network mode is Offline (the status then says Offline stopped the run).
    void setOfflineSource(std::function<bool()> f) { offline_ = std::move(f); }
    // MG-4649: a clock in milliseconds for the roles' budgets (a test seam; empty in the product, which uses the steady clock).
    void setRoleClock(std::function<std::int64_t()> f) { roleClock_ = std::move(f); }
    // MG-4105: the network settings may have changed. A run whose provider was granted with other network settings is
    // cancelled (what arrived stays; nothing is resent); equal settings, no run or the AI song flow's own provider: nothing.
    void networkSettingsChanged();
    void setConsent(qt::ConsentStore* store, ConsentPrompter prompter) {
        consentStore_ = store;
        consentPrompter_ = std::move(prompter);
    }
    // MG-4036: asked once per imported open song and run, before the session's first send (argument: the question;
    // without a prompter a Yes/No box, No by default). The Yes is recorded in `dir` (default: the studio's per-user data
    // folder) and the session's requests then carry the song's material.
    using RightsPrompter = std::function<bool(const QString& question)>;
    void setRightsPrompter(RightsPrompter prompter, QString dir = {}) {
        rightsPrompter_ = std::move(prompter);
        rightsDir_ = std::move(dir);
    }
    // MG-330: asked before a new session replaces a restored session that still has open proposals (argument: their
    // count). Without a prompter the replacement is refused. Stored candidates are never deleted either way.
    using ReplacePrompter = std::function<bool(int openProposals)>;
    void setReplacePrompter(ReplacePrompter f) { replacePrompter_ = std::move(f); }
    // MG-611: roles whose tools the person switched off (the Roles panel's per-role tools setting).
    // MG-1375: an error means that the settings can't be read: then no role gets a tool loop in that run, and the run says so.
    void setRoleToolsDisabled(std::function<Result<std::set<std::string>>()> f) { toolsDisabled_ = std::move(f); }
    // MG-1375: the saved input limit of each role's tool loop, read at each start and resume. When it can't be read, it can't be kept:
    // no role gets a tool loop in that run, and the status says so.
    void setRoleInputMultiples(std::function<Result<std::map<std::string, int>>()> f) { inputMultiples_ = std::move(f); }
    // MG-611: the AI song flow's adopted durable session; a role's tool loop is recorded durably on that session's task
    // of the same role (own store connection on the run's thread). Unset: loops run in memory, labelled not durable.
    void setDurableLoopSession(std::optional<ws::SessionId> s) { durableSession_ = std::move(s); }
    // MG-611: the tool policy of the current session (null: no tools).
    std::shared_ptr<const orch::RoleToolPolicy> toolPolicy() const { return toolPolicy_; }

    // MG-611 follow-up (2026-12-02): resumable runs. A run whose role tool loops are recorded durably keeps a resume
    // record in the workspace drafts (key "composer.resume": run id, durable session, plan text and start parameters;
    // no provider, consent or credential data). Every loop of the run has a stable id per (run, role, attempt)
    // (orch::durableRoleLoopRunner). After an interruption (studio closed or crashed, cancel, lost connection) nothing
    // is sent until the person chooses Resume: the same run starts again over the same records, saved turns are
    // replayed, the propose tool's staging is recomputed (each proposal once, stored candidates reused) and only the
    // remaining turns are sent; replayed turns count against the session's provider-call budget. A turn whose answer
    // was lost is never re-sent on its own: the person decides it first (retry, which may charge again, or abandon).
    struct LoopDecision {
        QString loop, role;
        int turn = 0;
        ws::TaskId task;
        bool noAnswer = false;  // MG-4765: the request ended without an answer (time, a server fault, a stop); else the answer was not saved
        bool noCallsLeft = false;  // the run may send nothing more: Retry isn't offered
    };
    struct ResumeInfo {
        bool available = false;
        QString runId, session, state;  // state: running (the studio closed during the run) | interrupted | done
        int openLoops = 0;
        std::vector<LoopDecision> decisions;  // turns whose answer was lost: the person decides before resuming
        QString reason;                       // why resuming is not offered
        bool neverRan = false;                // MG-4871: the record of a start that was refused
        QString lockChange;                   // MG-4749: only locks changed since the start: which, and the way out
    };
    ResumeInfo resumeInfo() const;
    // MG-5313: has the run that is going on a model now? And can the interrupted run of `session` ask one? Yes, unless its record says no.
    bool asksModel() const { return provider_ != nullptr; }
    bool savedRunAsksModel(const QString& session) const { return !resume_ || resume_->session != session.toStdString() || resume_->asksModel; }
    enum class LoopChoice { Retry, Abandon, Cancel };
    using LoopDecisionPrompter = std::function<LoopChoice(const LoopDecision&)>;
    // Asked for each lost-answer turn when the person resumes (Retry is taken as the acknowledgement that the lost
    // turn may already have been charged). Without a prompter such a run is not resumed.
    // MG-4749: before a run of an older program goes on, whose song does not hold the answers of these roles: true = ask them again,
    // which may be paid again. Without a prompter such a paid run is not resumed.
    using PayAgainPrompter = std::function<bool(const QStringList& roles)>;
    void setPayAgainPrompter(PayAgainPrompter f) { payAgainPrompter_ = std::move(f); }
    bool hasPayAgainPrompter() const { return static_cast<bool>(payAgainPrompter_); }
    // MG-4765: a run goes on with another model than the one in its record only after this question. `startedWith` is empty when the
    // record names none. Each name comes with the way it is reached, "name (Claude API)". Without a prompter it is not resumed.
    using ModelChangePrompter = std::function<bool(const QString& startedWith, const QString& now)>;
    void setModelChangePrompter(ModelChangePrompter f) { modelPrompter_ = std::move(f); }
    bool hasModelChangePrompter() const { return static_cast<bool>(modelPrompter_); }
    // MG-4765 (ruling 366): the requests of these roles have changed, so they would be asked again: `answered` hold an answer,
    // `withoutAnswer` were sent and have none. `mayCharge`: that can cost money again. True: ask them. Asked before anything is sent;
    // without a prompter such a run is not resumed. `callsLeft`: set when the run's limit leaves fewer requests than there are roles.
    using AskAgainPrompter = std::function<bool(const QStringList& answered, const QStringList& withoutAnswer, bool mayCharge, std::optional<int> callsLeft)>;
    void setAskAgainPrompter(AskAgainPrompter f) { askAgainPrompter_ = std::move(f); }
    bool hasAskAgainPrompter() const { return static_cast<bool>(askAgainPrompter_); }
    void setLoopDecisionPrompter(LoopDecisionPrompter f) { loopPrompter_ = std::move(f); }
    bool hasLoopDecisionPrompter() const { return static_cast<bool>(loopPrompter_); }
    // MG-4783: why no new run with a model starts here: the record of the earlier run can't be read, or (`sendsToo`: for a model that
    // charges) a record of a sent request. Empty: they can be read.
    // MG-5313: `partRead`, for a model that doesn't charge: such a record only when it can be read in part.
    QString unreadableRecords(bool sendsToo = true, bool partRead = false);
    // The person's Resume action. `provider`, `model` and `profile` as in startFromPlanText (null: the provider supplier with consent).
    bool resumeRun(std::shared_ptr<ai::ModelProvider> provider = nullptr, const QString& model = {}, const QString& profile = {});
    // Test seam: which task a role's loops are recorded on (default: the durable session's task of the role).
    void setDurableLoopTaskResolver(orch::LoopTaskResolver f) { loopTaskResolver_ = std::move(f); }
    QString runId() const { return QString::fromStdString(runId_); }
    bool hasReplacePrompter() const { return static_cast<bool>(replacePrompter_); }

    bool startFromBrief(const StartParams& p);
    // MG-4045: after a brief that a lock refused, the title of the open song's plan that can be started instead ("" = none).
    // Showing it starts, asks and sends nothing.
    QString offeredPlan() const { return offer_ ? offer_->title : QString(); }
    bool startOfferedPlan(const StartParams& p);  // the same way as startFromPlan
    bool startFromPlan(const StartParams& p);
    // MG-592: starts from the given MGL plan text (the AI song flow's approved plan) instead of the MGL plan panel. With
    // p.useProvider and a non-null `provider` (already consented by the caller's connection), that provider is used for
    // this session instead of asking the provider supplier; otherwise the usual choice applies.
    // `model` names the model of `provider` for the run's record (MG-4765); `profile` is its profile id (MG-1313).
    bool startFromPlanText(const QString& planText, const StartParams& p, std::shared_ptr<ai::ModelProvider> provider = nullptr, const QString& model = {},
                           const QString& profile = {});
    // MG-4043: why a session from this plan would not start over what is locked in the open song; empty when no lock is in the
    // way (a plan with an error of its own included). Changes and sends nothing.
    QString lockInTheWayOf(const QString& planText) const { return lockObstacleOf(planText).why; }
    LockInTheWay lockObstacleOf(const QString& planText) const;  // MG-4362: the same with its cause
    // MG-592: the provider the session would use, with the consent decision of chooseProvider (asks the consent prompter
    // when no grant exists). `provider` null = unavailable or refused, `notice` says why ("Offline: ...").
    struct ProviderGrant {
        std::shared_ptr<ai::ModelProvider> provider;  // keeps any consent gate and its inner provider alive
        QString notice;
        QString profile, model;
        QString profileId;  // MG-1313
    };
    ProviderGrant grantProvider();
    void cancel();
    // MG-4749: the person's pause of the run that is going. The request under way finishes and its answer is kept; the run then
    // waits before the next role or request until resumePaused() (or ends with cancel()). False: no run is going.
    bool pause();
    bool holdSends();  // the first half of pause(): nothing new is sent, and no text says so yet (the caller stores the pause first)
    bool resumePaused();
    // Why the paused run may not go on: the song changed, so Approve would refuse what it makes. Changed locks are no reason.
    QString resumeRefusal() const;
    bool isPaused() const;
    bool requestInFlight() const;  // a request to an AI is under way
    bool runGoing() const;         // running, paused, or waiting for the decision about its plan
    // MG-4765: another run of the song shown was interrupted while the plan of this one waits. Resume then says so.
    bool resumeWaitsForPlan() const;
    bool endNotToldYet() const { return !endTold_ && !isRunning(); }  // the run's thread has ended; its result comes with updated()
    // The saved session the run belongs to; none for a run started in the Session tab.
    std::optional<ws::SessionId> runSession() const { return runSession_; }
    QString runName() const;  // how texts name the run
    bool approveRow(int row);
    bool rejectRow(int row);
    bool isRunning() const;
    // Blocks until the current run finished (tests and shutdown).
    void waitForRun();

    QString statusText() const { return status_; }
    // MG-4866: how often the session did not do, or could not store, what it was asked; refusalText() says the last one.
    int refusals() const { return refusals_; }
    QString refusalText() const { return refusalText_; }
    // MG-4558: the model change lines of the current run's Start (empty when no role changed or the run is offline).
    const std::vector<std::string>& modelChangeLines() const { return modelChanges_; }
    // MG-4278: which engine played in the plan this session started from (or resumed) where the asked one could not; else empty.
    QString engineNotice() const { return engineNotice_; }
    QString providerModeText() const { return providerMode_; }
    // MG-537: why a requested provider is not used in the current session ("Offline: ..."); empty otherwise.
    QString providerNotice() const { return providerNotice_; }
    // MG-1313: "Offline by the saved settings: Lead composer (set to offline)." for this session's run with an AI; empty when no
    // role stays offline because of what the person saved.
    QString roleNotice() const { return roleNotice_; }
    // Read the coordinator and state only while !isRunning(): a run changes them on its own thread.
    const orch::Coordinator* coordinator() const { return coordinator_.get(); }
    // MG-4207: the author of the change approved last (with the exchange it came from, when known), set before
    // aiChangeDecided(true, ...); nullopt for a change restored from a saved session (its exchange is not carried).
    const std::optional<orch::ProposalAuthor>& approvedAuthor() const { return approvedAuthor_; }
    const orch::CompositionState* state() const { return state_.get(); }

    // MG-330 durable session. While a run is in flight: the rows taken when it started, none approvable.
    std::vector<ProposalRow> proposalRows() const;
    const std::optional<ws::SessionRecord>& restoredRecord() const { return restored_; }
    bool hasSession() const { return coordinator_ != nullptr || restored_.has_value(); }
    // Reads the session record from the attached workspace (no network, no provider). Returns true when a session was
    // restored. A damaged record is ignored with a status note.
    bool restoreFromWorkspace();
    // Saves the record (and candidates of staged proposals) to the attached workspace; no-op in legacy mode.
    Status persist();
    // MG-1590: appends " (session not saved: <reason> [<code>])" to the status when `st` failed; returns st.ok().
    bool noteSaveOutcome(const Status& st);
    // MG-1590: whether persist() writes anything durable (false: legacy, read-only or started without a song folder).
    bool persistsHere() const;
    // MG-4399: the waiting changes of a session that used an AI connection and that a reopened song would not list (no stored
    // copy, or the session's list could not be written). While a run is under way: the changes that arrived and are not stored.
    int unsavedAnswers() const;
    // MG-5292: the words of an answer that the song could not store. They are in memory only, until the person deletes them or the next
    // session with a model begins. unstoredAnswerPlace(): the sentence of the status that points to them.
    const std::optional<AiAnswerBox::Answer>& unstoredAnswer() const { return unstoredAnswer_; }
    QString unstoredAnswerNote() const { return unstoredNote_; }  // whose answer it is
    static QString unstoredAnswerPlace() { return tr(" You can read, copy or save it in the Session tab."); }
    static QString unstoredAnswersPlace() { return tr(" You can read, copy or save them in the Session tab."); }  // MG-5293
    void dropUnstoredAnswer();
    // Asked before a session with a model starts or goes on while such an answer is here: false = the person keeps it, nothing is sent.
    void setAnswerDropCheck(std::function<bool()> f) { answerDropCheck_ = std::move(f); }
    // MG-4399: a request to an AI that costs money (not a stand-in) is under way.
    bool paidRequestRuns() const;
    // MG-4749: the studio closes. A held run, or a real one between two requests, must end and store its answers first.
    bool endsBeforeClose() const;
    void endForClose();
    // MG-4399: tries once to store what waits and is not stored (an offline session's changes too); true when nothing is left.
    // Sends nothing. Called after every save of the song, by Retry save, at the close and before a new session.
    bool saveUnsavedAnswers();
    // MG-2900: the rejections that the song has not taken yet; saveUnsavedAnswers() tries them too. They are only in this window.
    int unstoredRejections() const { return static_cast<int>(unstoredRejections_.size()); }
    std::size_t rejectionReads() const { return rejected_.reads(); }  // for tests: how often a save read the decisions of the whole song

signals:
    void updated();  // after every run, approval, rejection, cancellation or restore
    void unstoredAnswerChanged();  // MG-5292
    // MG-2430: once per approval of a change an AI role made (provider model or offline engines; never the person's own
    // proposals): applied after the version is stored, or refused; `text` is the screen reader announcement
    // (midigenesis/shell/ai_change_announcement.h), facts only.
    void aiChangeDecided(bool applied, const QString& text);

private:
    StudioDocument* doc_;
    std::function<QString()> planSupplier_;
    ProviderSupplier providerSupplier_;
    std::function<QString()> networkKey_;  // MG-4105
    std::function<bool()> offline_;        // MG-4227
    std::function<std::int64_t()> roleClock_;  // MG-4649
    QString runNetworkKey_;                // MG-4105: the key when the running run took its provider; empty = not judged
    qt::ConsentStore* consentStore_ = nullptr;
    ConsentPrompter consentPrompter_;
    RightsPrompter rightsPrompter_;  // MG-4036
    QString rightsDir_;
    bool confirmSendRights(const ai::sendrights::Material& material, QString* why);  // MG-4036
    ReplacePrompter replacePrompter_;

    std::unique_ptr<orch::CompositionState> state_;
    std::unique_ptr<orch::Coordinator> coordinator_;
    std::vector<ProposalRow> runRows_;  // proposalRows() while a run is in flight (taken in runAsync, while idle)
    std::shared_ptr<ai::ModelProvider> provider_;      // the provider chain in use (null = offline)
    std::shared_ptr<qt::ConsentGatedProvider> gated_;  // consent gate around provider_ when required
    std::shared_ptr<ai::ModelProvider> innerProvider_;
    std::shared_ptr<ai::ModelProvider> overrideProvider_;  // MG-592: one session's provider from startFromPlanText
    QString overrideModel_;                                // MG-4765: and its model's name
    // MG-1313: what the person saved for the roles, read once at the start of a run with an AI.
    struct RoleSettings {
        std::vector<orch::StoredRoleConfiguration> saved;
        orch::RoleRunLimits fixed;  // handed to offline, and for a resumed run what held at its start
    };
    Result<RoleSettings> readRoleSettings() const;
    static orch::RoleRunLimits limitsFor(const RoleSettings& s, const QString& profile, const QString& model);
    QString overrideProfile_, runProfile_;  // provider profile ids: of overrideProvider_, and of the run's provider
    QString roleNotice_, storedNotice_;
    // MG-1313: an offline role of a resumed run that was answered before the stop.
    struct StoredRole {
        std::string role, reason;
        bool complete = false;  // it came to its end; the run isn't done before this answer is used
    };
    std::vector<StoredRole> storedRoles_;
    bool storedPaid_ = false;
    void noteStoredRoles(const orch::SessionConfig& cfg);
    enum class StoredUse { NotReached, Used, NotUsable, Failed };  // NotUsable: its words were judged (MG-5293); Failed: they could not be taken up now
    StoredUse storedUse(const std::string& role) const;
    void tellStoredRoles();
    // MG-832 (R6-256, RP-178 F5-02): per run, Cancel and close stop the provider request in flight through the run's
    // cancellation signal and provider binding (MG-371); the gate refuses requests after the cancel (nothing sent) and
    // forwards the cancel to the chain only while a request is in flight, so an idle cancel never touches the shared
    // connection. A request stopped in flight is reported as uncertain (may be charged) and never resent.
    std::unique_ptr<WaitNotice> waitNotice_;  // MG-4822
    std::shared_ptr<RunProviderGate> runGate_;
    // MG-4749: the one place each role, tool turn and request of the run asks before it starts; made anew by start().
    std::shared_ptr<orch::RunSendGate> sendGate_;
    std::optional<ws::SessionId> runSession_;
    bool endTold_ = true;
    bool leftSong_ = false;  // another song was shown during the run and the run's own song is not open again
    bool awayFromItsSong() const;
    // MG-4749: what the run's thread reads before each request: whether the run's song is shown, with the document's count of
    // changes it was noted for. When the document has moved on since, the run asks the window's thread.
    enum class Where : std::uint64_t { ItsSong = 0, MayBeAnother = 1, Left = 2 };
    static constexpr std::uint64_t kLocked = 4;  // MG-4740: region locks that cannot be read; noted beside Where
    Where noteWhere();
    std::atomic<std::uint64_t> noted_{0};
    std::optional<std::uint64_t> settledNote(const StudioDocument::ShownMark& mark) const;  // none: the window must be asked
    Status lockBeforeSend(const StudioDocument::ShownMark& mark);  // MG-4740
    Status keepOtherModelAnswer(const ai::StructuredResponse& answer, const QString& folder);  // MG-4969; `folder`: the run's song
    std::optional<AiAnswerBox::Answer> unstoredAnswer_;  // MG-5292
    QString unstoredNote_;
    // MG-5293: the roles whose answers could not be used and are in the box; the outcomes of the run that were looked at, and those before
    // which the person has let the answers go.
    QStringList unusedRoles_;
    std::size_t outcomesRead_ = 0, outcomesDone_ = 0;
    bool lostAnswerInTab() const { return unstoredAnswer_ && unstoredAnswer_->storeFailed; }  // the one that the song could not store
    std::function<bool()> answerDropCheck_;
    bool mayDropAnswer();         // asks the person when an answer is here
    // When a run has ended: is its answer in the list of changes, or does the person get its words? MG-5293: with those that no role could use.
    void judgeUnstoredAnswer();
    void followShownSong();
    void followRecord();
    void tellOffer();
    ResumeInfo noteOffer();  // what is offered on the song shown now
    QString songOpenAgain(const QString& run, int waiting) const;
    QString offeredRun_, offerBranch_;
    int offerSong_ = 0;
    struct NotRecorded {  // what the song did not take from the run; written in the run's threads
        std::mutex mutex;
        bool request = false;
        struct Answer {
            std::string role, text;
            bool used = false;              // the run got it all the same
            std::set<std::string> changes;  // the ids of the changes that the model made with it
            bool judged = false, listed = false;  // listed: one of them is in the run's list
        };
        std::optional<Answer> answer;  // one at most: nothing is sent after it
        std::optional<Error> unread;    // MG-5313: why nobody can tell what was sent for a role
        bool any() { const std::scoped_lock l(mutex); return request || answer; }
        void lost(Answer a) {
            const std::scoped_lock l(mutex);
            if (!answer || answer->text.empty()) answer = std::move(a);
        }
        std::optional<Error> unreadNow() { const std::scoped_lock l(mutex); return unread; }
    };
    std::shared_ptr<NotRecorded> notRecorded_ = std::make_shared<NotRecorded>();
    std::shared_ptr<std::atomic<bool>> otherAccount_ = std::make_shared<std::atomic<bool>>(false);  // MG-5429: this run met another account and stops
    bool mayBeItsSong() const;  // away, but nobody can tell whether it is another song
    int runSong_ = 0;       // StudioDocument::shownSong() of the run
    int runLastSong_ = 0;   // StudioDocument::lastSong() when the run started
    bool saysOtherVersion_ = false;  // the text of the pause sends the person back to the run's version
    QString recordBranch_;  // the branch of resume_
    void tellLeftSong();
    std::string tokenNow(const std::string& baseToken) const;
    bool showsPause_ = false;
    void openSendGate();
    void showPause();  // the status text of a paused run
    void showRunning();
    std::unique_ptr<orch::CancellationSignal> runSignal_;
    std::unique_ptr<orch::CancellationSignal::ProviderBinding> runBinding_;
    void releaseRunProvider();
    void offlineRun(const QString& why);
    QFutureWatcher<void>* watcher_;
    QString status_, providerMode_ = "offline";
    QString providerNotice_;  // MG-537
    std::optional<orch::ProposalAuthor> approvedAuthor_;  // MG-4207
    QString note_;     // outcome of the last approve/reject, prefixed to the status after the refresh
    QString docBase_;  // MG-327: document revision token the session's approvals are prepared against
    Composition docBaseScore_;  // MG-1623: the song at docBase_ (running session only), read for the harmony warning
    // MG-4044: the open song as the run sees it, renewed while a run is under way. Nothing while another
    // branch is shown, and nothing more once another song was.
    std::shared_ptr<OpenSong> openSong_;
    bool followsSong_ = false;
    void showSongToRun();
    // MG-1623: " The harmony under this part changed ..." for a change refused as stale, "" when its harmony is the same.
    QString harmonyNote(const std::string& pendingId) const;           // a change of the running session
    QString harmonyNoteRestored(const ws::RevisionId& candidate, const std::string& baseToken) const;  // a saved change
    QString docBranch_;  // MG-382: branch id the session works on ("" in legacy mode); approvals elsewhere refused
    // MG-378: the session's provider labels; MG-834: a version records them only for a proposal the provider made
    // (orch::approvalProviderRef), the offline engines' proposals record "offline".
    QString providerProfile_ = QStringLiteral("offline"), providerModel_ = QStringLiteral("native-coordinator");
    // MG-4558: the model change lines shown at this Start (one per provider role whose latest stored proposal was made by
    // another profile or model), recorded with the session before the first request.
    std::vector<std::string> modelChanges_;
    std::vector<std::string> roleModelChanges() const;
    StartParams params_;
    QString origin_;   // brief | plan
    bool bringsOwnSong_ = false;  // MG-4457: started from a brief, so its first approved change replaces the song shown by another one
    std::optional<ws::SessionRecord> restored_;  // MG-330: a session restored from the workspace (no coordinator)
    std::map<std::string, ws::SessionProposalRecord> saved_;  // MG-330: stored candidates by proposal id
    // MG-4103: a run with a provider stores each answer's proposals before the next request is sent (MG-4399: tools on too).
    std::optional<std::string> keepAnswerFromRun(const std::string& role, const orch::Snapshot& base,
                                                 const std::vector<orch::SessionProposal>& answer);  // the run's thread
    std::optional<std::string> keepAnswerNow(const std::string& role, const orch::Snapshot& base,
                                             const std::vector<orch::SessionProposal>& answer);  // the window's thread
    Status persistRunning();  // the record while the run goes on: status running, the stored proposals staged
    void noteUnsavedAnswer();  // MG-4103: after a run that could not store an answer, says what is not saved yet
    std::set<std::string> notKept_;  // MG-4399: the proposals of the answer that could not be stored in this run
    int arrivedUnsaved_ = 0;         // MG-4399: the changes that arrived in the run under way and are not stored
    int waitingUnstored() const;     // MG-4399: after a run: unsavedAnswers() for every session, offline ones included
    bool recordSaved_ = true;        // MG-4399: the last write of this session's record succeeded; otherwise the next save writes it
    std::set<ws::RevisionId> recorded_;  // MG-4399: the versions that the song's record names. A later write that fails takes none away.
    void noteRecord(const Status& written, const ws::SessionRecord& rec);  // MG-4399: a write of this record, into the two above
    bool itsFolderOpen() const;      // MG-4399: the open song folder has the session's branch
    bool answerBroughtNothing() const;  // MG-4399: the answer that could not be stored has no change in the list
    bool savingAnswers_ = false, retryQueued_ = false;  // MG-4399: a try is under way or comes from the event loop
    std::vector<ws::SessionOfflineRole> setOffline_;  // MG-1313: roles of the run that are offline by what the person saved
    std::vector<ws::SessionOfflineRole> runOffline_;  // MG-4735: offlineRoles() while the run goes on
    struct UnstoredRejection {  // MG-2900
        ws::RevisionId version;
        std::string hash, branch;  // the content, and the session's branch
        ws::UtcTime at;            // when the person rejected it
    };
    std::vector<UnstoredRejection> unstoredRejections_;
    int rejectionsStored_ = 0;  // those that the song has taken; the others were dropped (restored since, or the version is gone)
    ws::RejectedVersions rejected_;  // MG-2900: read once for each save
    std::vector<ws::SessionProposalRecord> runKept_;  // MG-4103: proposals stored during the run, in order
    std::optional<ws::Snapshot> runBase_;  // MG-4103: the version the changes are made from; MG-4399: follows docBase_
    // MG-5022: the entries of runKept_ (by id) that come from before a resume and that the resumed run has not replaced yet.
    std::set<std::string> carried_;
    void renameKept(const std::string& from, const std::string& to);
    std::string setAsideAnother(const orch::SessionProposal& p);  // an earlier change that only shares its id with `p` gets an id of its own
    void keepInRun(const ws::SessionProposalRecord& stored);  // into runKept_, in the place of the change it replaces
    int keptWaiting() const;                                  // the changes that only runKept_ lists, after such a resume
    std::vector<std::size_t> keptOnly() const;         // MG-4103: runKept_ indices the coordinator does not list
    void noteRejection(const ws::RevisionId& version, const std::string& hash);  // MG-2900: into unstoredRejections_
    Status storeRejections();                                                    // MG-2900: writes unstoredRejections_
    Status storeRejectionsIn(ws::WorkspaceService& song);                        // MG-2900: the same through the given connection
    void tryRejectionsSoon();  // MG-2900: one short try before a Start or Resume, which it neither refuses nor holds up
    std::optional<std::set<ws::RevisionId>> rejectedVersions();                  // MG-2900: those rejected now; nothing when it can't be read
    bool decideKept(int keptRow, bool approve);        // MG-4103: approve or reject one of those (its stored candidate)
    std::shared_ptr<std::atomic<bool>> closing_ = std::make_shared<std::atomic<bool>>(false);                // MG-4103: set when the session closes; a waiting hook gives up
    // MG-611 tool use
    std::function<Result<std::set<std::string>>()> toolsDisabled_;
    std::function<Result<std::map<std::string, int>>()> inputMultiples_;
    std::string toolsOffWhy_;  // MG-1375: why the role settings of this run could not be read; said with its outcome; empty = they were read
    bool toolsOffSinceResume_ = false;  // MG-1375: they could be read at the start, and not when the run was resumed
    QString offlineAndToolsText() const;  // what a limit or unreadable role settings changed in this run
    // MG-327, MG-4044: other music than the run was made from; locks don't count. `token`: the version shown when it is known to
    // the caller. Without it an edit that waits counts as a change and is not stored for this question.
    bool songChangedSinceStart(const QString& token = {}) const;
    std::optional<ws::SessionId> durableSession_;
    std::shared_ptr<const orch::RoleToolPolicy> toolPolicy_;
    std::shared_ptr<mcp::ToolRegistry> toolRegistry_;  // the in-app registry the resolver calls (outlives the policy's runs)
    std::shared_ptr<const orch::RoleToolPolicy> buildToolPolicy();
    orch::ToolLoopRunner recordingRunner();
    std::optional<orch::DurableRoleLoopConfig> loopRecords() const;  // where and how this run records its loops; nothing: nowhere
    AskAgainPrompter askAgainPrompter_;
    struct AskAgain {  // MG-4765: written before the run starts, then only by the run's thread
        std::set<std::string> agreed;
        QString stoppedAt;  // the role that was not asked again: the person didn't want it, or
        bool noCallsLeft = false;  // its call limit is used up
    };
    std::shared_ptr<AskAgain> askAgain_ = std::make_shared<AskAgain>();
    bool mayAskAgain(const orch::RoleAskedAgain& role);  // the run's thread
    QString askAgainRefusal(const orch::SessionConfig& cfg, const mgl::Project& project);
    std::vector<std::pair<LoopDecision, LoopChoice>> decided_;  // MG-4765: what the person chose in this Resume; stored once it goes on
    Status storeDecisions();  // also lifts the stored pause of the run
    QString placeForAnswers(const std::vector<std::string>& runRoles);
    std::optional<ProviderAccess> nextAccess_;
    std::function<NamedAi()> namedNow_;  // MG-4844
    std::optional<NamedAi> shownAi_;
    QString lockChangeText() const;
    bool recordUnreadable_ = false;  // MG-4783: the song holds a run record that this program can't read
    bool runSentNothing() const;
    QString interruptedRunSent() const;  // MG-4783: what the interrupted run sent, from its send records; empty: nothing
    // MG-611 follow-up: resumable runs.
    struct ResumeRecord {
        std::string run, session, plan, origin, state, baseToken, baseSong, baseMusic;  // MG-4749: hashes of the song, and without its locks
        std::set<std::string> baseLocks;
        StartParams params;
        // MG-4783: "recorded": every request of the run is in its send records (a model that costs money, MG-4749); "free": the
        // model does not charge and only requests with tools are recorded; empty: not known (older records, or both kinds).
        std::string requests;
        // MG-4765: the model that works on the run, and the ones before it, oldest first. An empty name: an older record.
        struct Model {
            std::string name, provider;  // provider: the kind, as ai::providerKindName
            bool operator==(const Model&) const = default;
        };
        Model model;
        std::vector<Model> earlierModels;
        bool asksModel = true;             // MG-5313: false only when the record says that the run uses no model
        bool neverRan = false;             // MG-4871: the start was refused after this record was made; no run of the plan
        orch::RoleRunLimits roleLimits;    // MG-1313: what held at the start
        std::optional<bool> padBassGuard;  // MG-1544: the setting the run started with (unset: a record from before it)
        std::string toolsOffWhy;           // MG-1375: the role settings could not be read; empty: they were
        bool toolsOffSinceResume = false;  // MG-1375: that was at a resume; the part before it had them
    };
    bool planGuard_ = false;
    QString engineNotice_;  // MG-4278
    std::string runId_;
    struct KeepsRun;  // MG-4765
    bool resuming_ = false;
    std::optional<ResumeRecord> resume_;
    LoopDecisionPrompter loopPrompter_;
    PayAgainPrompter payAgainPrompter_;
    ModelChangePrompter modelPrompter_;
    static QString modelText(const ResumeRecord::Model& model);
    static QString noAiText(const ResumeRecord::Model& model, const QString& notice);
    ResumeRecord::Model resumeModel_;  // MG-4765: the model that the last Resume compared, and the person agreed to
    QString modelRefusal();  // MG-4765: why the run is not resumed with the model of now; empty: the same one, or the person said yes
    std::shared_ptr<mg::ai::ModelProvider> modelForRun();  // builds the connection, sends nothing
    QStringList rolesPaidAgain();
    orch::LoopTaskResolver loopTaskResolver_;
    QString planText_;  // the plan text of the current run (startFromPlanText)
    void loadResumeRecord();
    static std::string resumeRecordText(const ResumeRecord& record);
    Status saveResumeRecord();
    void putBackRecord(std::optional<ResumeRecord> before);  // MG-4783: after a record that could not be saved
    bool keepGoingRecord();    // MG-4783: before the run goes on after a decision; false: a paid run must send nothing more
    bool paidRun_ = false;     // the run of coordinator_ sends requests that can cost money
    QString resumeHint(const QString& choose) const;  // MG-4783: with what is known about the answers it already paid for
    void settleResumeRecord();  // after a run: done, or interrupted while loops are open
    QString withoutAnswerText() const;  // MG-4765: why a resumed run stopped before its next role; empty: it didn't

    struct PlanOffer {
        QString title, text;
        std::string song;     // the content of the song that the plan was checked against
        QString message;      // the refusal that names it
    };
    std::optional<PlanOffer> offer_;
    std::optional<PlanOffer> planOfTheSong() const;
    bool start(mgl::Project project, std::optional<orch::CompositionBrief> brief, const std::vector<gen::EngineSwap>& swaps = {});
    void chooseProvider(orch::SessionConfig& cfg);
    void runAsync();
    void afterDecision();
    void finishRefresh();
    void addRolesSentence();  // MG-3013: which roles finished, after the sentence shown
    void setStatus(const QString& s) { status_ = s; }
    // MG-4866: the session does not do, or can't store, what was asked: every such answer is counted here, so that it is announced.
    // One about an AI's change is announced by aiChangeDecided(false, ...) instead, with the role, and isn't counted.
    void countRefusal(const QString& s) {
        refusalText_ = s;
        ++refusals_;
    }
    void setRefusal(const QString& s) {
        status_ = s;
        countRefusal(s);
    }
    int refusals_ = 0;
    QString refusalText_;
    static Status savingFailsCheck(const StudioDocument::SaveNote& note);  // MG-4707: the run waits while saving the song fails (openSendGate)
    ws::SessionRecord buildRecord() const;
    std::vector<ws::SessionOfflineRole> offlineRolesNow() const;  // reads the coordinator: never while its thread works
    std::vector<ws::SessionOfflineRole> offlineRoles() const;                              // MG-4735
    static QString offlineRolesText(const std::vector<ws::SessionOfflineRole>& roles);
    bool approveRestored(int row);
    bool mayReplaceSession();
};

class ComposerSessionPanel : public QWidget {
    Q_OBJECT
public:
    using ProviderAccess = ComposerSessionService::ProviderAccess;
    using ProviderSupplier = ComposerSessionService::ProviderSupplier;
    using ConsentPrompter = ComposerSessionService::ConsentPrompter;

    // A panel with its own session service (legacy construction; the service lives as long as the panel).
    explicit ComposerSessionPanel(StudioDocument* doc, QWidget* parent = nullptr);
    // MG-330: a view over a service owned elsewhere (the studio window); destroying the panel keeps the session.
    explicit ComposerSessionPanel(ComposerSessionService* service, QWidget* parent = nullptr);
    ~ComposerSessionPanel() override;

    ComposerSessionService* service() const { return svc_; }
    void setPlanSupplier(std::function<QString()> f) { svc_->setPlanSupplier(std::move(f)); }
    void setNamedAiSource(std::function<ComposerSessionService::NamedAi()> f) { svc_->setNamedAiSource(std::move(f)); }
    void setProviderSupplier(ProviderSupplier f) { svc_->setProviderSupplier(std::move(f)); }
    void setOfflineSource(std::function<bool()> f) { svc_->setOfflineSource(std::move(f)); }                       // MG-4227
    void setNetworkKeySource(std::function<QString()> f) { svc_->setNetworkKeySource(std::move(f)); }  // MG-4105
    void networkSettingsChanged() {
        svc_->networkSettingsChanged();  // MG-4105
        nameAi(false);                   // MG-4844: beside Resume the line follows the settings; beside Start it changes at the press
    }
    void setConsent(qt::ConsentStore* store, ConsentPrompter prompter) { svc_->setConsent(store, std::move(prompter)); }

    // Actions (the buttons call these). Return false when refused (reason in statusText()).
    bool startFromBrief();
    bool startOfferedPlan();  // MG-4045
    QPushButton* offeredPlanButton() const { return startOffered_; }
    bool startFromPlan();
    void cancel() { svc_->cancel(); }
    AiAnswerBox* answerBox() const { return answer_; }  // MG-5292
    bool mayLoseAnswer() { return answer_->mayDrop(AiAnswerBox::Leave::Close); }
    bool resumeRun();  // MG-611 follow-up
    bool approveRow(int row) { return svc_->approveRow(row); }
    bool rejectRow(int row) { return svc_->rejectRow(row); }
    bool isRunning() const { return svc_->isRunning(); }

    QString statusText() const { return svc_->statusText(); }
    QString providerModeText() const { return svc_->providerModeText(); }
    const orch::Coordinator* coordinator() const { return svc_->coordinator(); }
    const orch::CompositionState* state() const { return svc_->state(); }

    // Controls (tests and accessibility checks)
    QComboBox* genreBox() const { return genre_; }
    QSpinBox* durationBox() const { return duration_; }
    QSpinBox* seedBox() const { return seed_; }
    QSpinBox* stepsBox() const { return steps_; }
    QSpinBox* callsBox() const { return calls_; }
    QCheckBox* providerCheck() const { return useProvider_; }
    QCheckBox* toolsCheck() const { return useTools_; }  // MG-611
    QSpinBox* toolTurnsBox() const { return toolTurns_; }  // MG-1593
    QPushButton* briefButton() const { return startBrief_; }
    QPushButton* planButton() const { return startPlan_; }
    QPushButton* cancelButton() const { return cancel_; }
    QPushButton* approveButton() const { return approve_; }
    QPushButton* rejectButton() const { return reject_; }
    QPushButton* resumeButton() const { return resume_; }  // MG-611 follow-up
    QTableWidget* proposalsTable() const { return proposals_; }
    QTableWidget* findingsTable() const { return findings_; }
    QPlainTextEdit* logView() const { return log_; }
    QLabel* budgetLabel() const { return budget_; }
    QLabel* planLabel() const { return plan_; }

signals:
    void sessionUpdated();  // after every run, approval, rejection or cancellation

private:
    ComposerSessionService* svc_;
    bool ownsService_ = false;

    QComboBox* genre_;
    QSpinBox *duration_, *seed_, *steps_, *calls_;
    QCheckBox* useProvider_;
    QCheckBox* useTools_;  // MG-611
    QSpinBox* toolTurns_ = nullptr;  // MG-1593
    QPushButton *startBrief_, *startPlan_, *cancel_, *approve_, *reject_;
    QPushButton* startOffered_ = nullptr;  // MG-4045: shown only while a plan is offered
    QPushButton* resume_ = nullptr;  // MG-611 follow-up: Resume interrupted run
    QTableWidget *proposals_, *findings_;
    QPlainTextEdit* log_;
    AiAnswerBox* answer_ = nullptr;  // MG-5292
    QLabel *budget_, *plan_, *statusLabel_;

    QLabel* goesTo_ = nullptr;  // MG-4844: which AI the roles would ask
    std::optional<ComposerSessionService::NamedAi> named_;

    void build();
    void nameAi(bool again);
    bool startNamed(const std::function<bool()>& start);
    ComposerSessionService::StartParams params() const;
    void refreshViews();
};

}  // namespace mg::gui
