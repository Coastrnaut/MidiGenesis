#pragma once
// Round 4 integration (follow-up of MG-586, MG-590 and MG-592): the studio's ONE AI connection, wired for real.
//
// StudioAiConnection (one per Studio 2.0 window, objectName "studioAiConnection") owns no provider state of its own: it
// reads the provider settings that the one-step Claude connect (MG-587) or an accepted local model offer (MG-589) wrote,
// and turns them into
//   - the provider route for AI work: the configured Claude or local profile through the MG-482 factory chain with the
//     MG-171 consent gate, the MG-176 budget from the MG-588 derived parameters and the MG-180 audit (entry points
//     studio_compose_claude / studio_compose_local), gated by the MG-585 online-offer policy: nothing is contacted
//     before the person asks for AI work in this session, consent is asked when it is missing, and another provider is
//     never chosen automatically. The AI song flow (MG-592) and the contextual AI actions (MG-594) use it; every send
//     reports to the MG-590 connection status through the factory's outcome observer.
//   - the MG-587 key check (official model list) for the MG-590 Retry and the MG-591 "Test key";
//   - the "Connect Claude" dialog bound to this window's settings file, credential store and consent store.
// makeStudioConnectionFlow() is the MG-586 AiConnectionFlow behind "Compose with AI" and "Connect AI...": accept through
// the online-offer policy first, look for a loopback LM Studio model (MG-589, only after acceptance) and offer it, else
// open the Claude connect dialog; Connected, Cancelled or Failed is reported exactly once.
// Test seams (labelled mock by the tests): the models port factory, the local detection runner and its ports.
#include "midigenesis/ai/api_verb_route.h"
#include <QDialog>
#include <QObject>
#include <QPointer>
#include <QString>
#include <atomic>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include "ai_connection_flow.h"
#include "ai_connection_wiring.h"
#include "ai_song_flow.h"
#include "midigenesis/ai/claude_connect.h"
#include "midigenesis/ai/connect_reopen.h"
#include "midigenesis/ai/online_offer.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/local_detect.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/studioprefs.h"  // MG-4106

class QLabel;
class QPushButton;

namespace mg::gui {

// MG-4844: the one way to name who gets a request: "Claude API, MODEL (paid)", "LM Studio on this computer, MODEL", "HOST, MODEL (may be charged)".
QString recipientWords(bool claude, const QString& address, const QString& model, bool mayCharge);

class MainWindow;
class ConnectClaudeDialog;
class ContextAiActions;

// The online-offer target of provider settings: the consent provider name (e.g. "claude@api.anthropic.com",
// "openai-compatible@127.0.0.1:1234"), the kind and whether it is another computer. Offline settings -> Offline kind.
mg::ai::ProviderTarget targetForSettings(const qt::ProviderSettings& p);
// The target accepted while looking for a local model (before a model is chosen).
mg::ai::ProviderTarget localSearchTarget();
// MG-4716: the Claude API route's data folder (`claude-api` beside the settings file, or in the app data folder when the
// settings file is the default one). The route and the reopen notice both use it.
std::filesystem::path verbApiFolder(const QString& settingsFile);
// MG-5228: the data folder of the window's own Claude Code route (`claude-cli` in the same place); the route and the notice at the
// opening of a song both use it.
QString verbCliFolder(const QString& settingsFile);

class StudioAiConnection : public QObject {
    Q_OBJECT
public:
    using ModelsPortFactory = std::function<std::shared_ptr<mg::ai::ClaudeModelsPort>()>;
    using ConsentAsk = std::function<qt::ConsentScope(const qt::ConsentRequest&)>;
    struct Route {
        std::shared_ptr<mg::ai::ModelProvider> provider;  // null: unavailable (reason below)
        QString unavailable;
        QString model;    // the configured model id
        QString profile;  // the consent provider name
        QString profileId;  // MG-4048: the provider profile id ("pp_" + 16 hex) a contextual AI action records
        mg::ai::ProviderKind kind = mg::ai::ProviderKind::Offline;
        bool mock = false;
        bool oneRequest = false;  // MG-1291: an accepted cloud offer: the provider lets one request through
        // MG-4337, AI verbs over the Claude API only: who would pay now, and where a send puts that account's key for the provider.
        std::function<mg::ai::PayingAccount()> account;
        std::shared_ptr<mg::ai::apiroute::SendKey> sendKey;
    };
    // MG-1291: shows the cloud offer after the model on this computer could not be reached; true = accepted.
    using CloudOfferAsk = std::function<bool(const mg::ai::CloudOffer&)>;

    // settingsFile empty: the per-user settings; store null: Windows Credential Manager; ask empty: the MG-171 dialog.
    StudioAiConnection(MainWindow* window, mg::ai::OnlineOfferPolicy* policy, QString settingsFile, std::shared_ptr<qt::CredentialStore> store,
                       ConsentAsk ask = {});
    ~StudioAiConnection() override;

    // ---- seams (tests pass labelled mocks; production uses the official API and a real loopback detection) ----
    void setModelsPortFactory(ModelsPortFactory f) { modelsFactory_ = std::move(f); }
    void setDetectRunner(qt::LocalDetectService::Runner r) { detectRunner_ = std::move(r); }
    void setDetectPorts(std::vector<int> ports) { detectPorts_ = std::move(ports); }
    const std::vector<int>& detectPorts() const { return detectPorts_; }
    qt::LocalDetectService::Runner detectRunner() const { return detectRunner_; }
    std::shared_ptr<qt::CredentialStore> credentialStore() const { return store_; }
    const QString& settingsFile() const { return settingsFile_; }
    mg::ai::OnlineOfferPolicy* policy() const { return policy_; }
    MainWindow* window() const;
    void setCloudOfferAsk(CloudOfferAsk a) { cloudOfferAsk_ = std::move(a); }  // test seam: empty = the question box

    qt::ProviderSettings providerSettings() const;
    // Detection options for this window (loopback only; the trigger decides whether probing is allowed at all).
    qt::LocalDetectOptions detectOptions(qt::ProbeTrigger trigger) const;
    // MG-4279: what using a model on this computer would do to the stored network mode; the question must say it first.
    enum class LocalOfferMode {
        Unchanged,      // "Local only" or Approved remote is stored: the model can be used as it is
        SetsLocalOnly,  // Offline is stored, or no mode: the model needs "Local only"
        AskWhich,       // the same, but the person has turned on Claude Code, which "Local only" refuses: they decide
        AskWhichUnknown, // MG-4793: as AskWhich, but the settings file of Claude Code cannot be read, so it is not known
        EndsClaudeCode, // as SetsLocalOnly; Claude Code was turned off, but a song or request of it still runs and would end
    };
    LocalOfferMode localOfferMode() const;
    // The person chose "Use local model": provider settings (applyLocalOffer) and the MG-588 parameters from the model's
    // loaded context. `agreed` is the network mode the question named; it is stored while the mode is Offline or none is
    // stored. Without it such a mode refuses (connect.network_mode) and nothing is stored: the mode never changes unsaid.
    // Nothing is sent. Returns the stored settings.
    Result<qt::ProviderSettings> useLocalOffer(const qt::LocalModelOffer& offer, std::optional<qt::NetworkMode> agreed = std::nullopt);
    // The MG-587 dialog bound to this window (settings file, credential store, consent store, MG-588 parameters). The
    // models port only answers while `contactAllowed()` (the person accepted Claude in this session).
    ConnectClaudeDialog* createConnectDialog(QWidget* parent);
    // MG-2576 (T010): the reopen check of the saved Claude model against the model list kept at the last connect. Sends
    // nothing. Old route (no kept list) and offline/local settings give no announcement.
    mg::ai::ReopenCheck savedModelCheck() const;
    // The person's answer to the reopen question: Yes stores the offered model (pinned when the retired one was pinned) and
    // its MG-588 parameters; No changes nothing and the next AI step stays held (connect.saved_model_retired).
    Result<qt::ProviderSettings> answerSavedModelCheck(const mg::ai::ReopenCheck& check, bool accept);
    // MG-2576 (T014): asks whether the studio may look for a model server on this computer (objectName localLookQuestion:
    // Allow, Do not allow; the default and Escape are Do not allow). Nothing is contacted before the answer; nothing is stored.
    void askLocalLook(QWidget* parent, std::function<void(bool)> answered);
    void setLocalLookAsk(std::function<bool()> a) { localLookAsk_ = std::move(a); }  // test seam: answers without the question
    // Shows the announcement (objectName savedModelRetiredQuestion; Yes/No with an offer, OK without) when the check finds a
    // retired saved model; called once when the studio opens.
    void askSavedModelOnReopen();
    // MG-2576 (T012, T015): the entry the next connect starts from (File > Connect AI or the settings AI section) and the steps
    // of the last connect, built by connectFlowSteps; a local offer only for a loopback server.
    void setConnectEntry(mg::ai::ConnectEntry e) { connectEntry_ = e; }
    mg::ai::ConnectFlow planConnectFlow(const std::optional<mg::ai::DetectedLocal>& detected);
    const mg::ai::ConnectFlow& lastConnectFlow() const { return lastConnectFlow_; }
    // Claude accepted by the person in this session (set by the flow and by route()); read on worker threads.
    bool contactAllowedForClaude() const { return claudeAccepted_->load(); }
    void noteClaudeAccepted() { claudeAccepted_->store(true); }
    // MG-828: a cancelled connection journey takes its Claude acceptance back (the key check refuses again).
    void withdrawClaudeAccepted() { claudeAccepted_->store(false); }

    // ---- the provider route (GUI thread) ----
    // The configured provider as a factory chain, after the online-offer and consent checks: the person asked for AI
    // work, which accepts the configured provider for this session; missing consent is asked; nothing is sent here.
    // MG-1291: `feature` says what the request is for. A recipient other than the one used last in this session is shown
    // first, also when consent for it exists. After the model on this computer could not be reached, a Claude connection
    // the person has set up is offered for one request; without a Yes nothing goes to it.
    Route route(qt::ProviderEntryPoint entry, const QString& feature);
    // The same chain without touching the policy or asking anything (for labels); null provider when not configured.
    Route peek(qt::ProviderEntryPoint entry);
    AiSongFlow::Connection songConnection();
    // MG-4443: `chain` for one user of it: its requests take turns with those of every other user.
    std::shared_ptr<mg::ai::ModelProvider> oneAtATime(std::shared_ptr<mg::ai::ModelProvider> chain) const;
    // MG-3538: the answer limit and the cost estimate of a plan with this many layers, for the person to read before anything
    // is sent. Reads the settings only.
    QString planLimitsText(int layers, mg::ai::StructuredRequest request) const;  // `request`: the plan request that would be sent now
    // MG-594 provider route: one structured request per alternative (mg.role.result/1 schema) through route(). MG-4443: called on
    // the window's thread, where the questions are asked and the answers are stored; each request runs on a worker thread, and
    // the window goes on handling keys and clicks until it has ended.
    // MG-5429: `shown` is the account that the action named; another one gets nothing. Without it, the account of this call's start.
    Result<orch::ContextProviderReply> contextReply(const orch::ContextProviderCall& call, std::shared_ptr<AccountInUse> shown = {});
    // Keeps the contextual AI actions' seam and labels current (re-bound on every configuration change).
    void bindContextActions(ContextAiActions* actions);
    // MG-4844: the AI that the stored settings lead to now, for a window that names it before a send. Asks nobody.
    // Ruling 620: from the stored settings only: no connection, adapter or key lookup before the person presses.
    AiSongFlow::NamedAi namedNow();
    // Ruling 620: the route that the stored settings name (no provider; the reason when the settings already rule it out).
    Route describe() const;

    // ---- MG-587 key check ----
    AiConnectionWiring::Checker claudeChecker() const;  // MG-590 Retry (configured model must be listed)
    qt::KeyTester keyTester() const;                    // MG-591 Test key

    int chainsBuilt() const { return built_; }

    // ---- MG-3655 Claude API verb route ----
    // Whether the person chose the Claude API as the AI (the "api" verb route is chosen).
    bool claudeApiChosen() const;
    // The current API route session (cached; null until built on a click, or when not available).
    std::shared_ptr<mg::ai::apiroute::ApiVerbRoute> verbApiRoute() const;
    // Builds the route session on the person's click: the configured provider through route(studio_verb_api) (online
    // offer and provider consent as today), one pinned key (`studio`), the Provider Studio cost limit as the cap. Returns
    // the reason when it is not available (also kept in verbApiUnavailable()).
    QString buildVerbApiRoute();
    QString verbApiUnavailable() const { return verbApiProblem_; }
    // Test seam: the consent asked before the first API send of a song (empty: a question box).
    void setVerbApiConsentRunner(std::function<bool(const mg::ai::apiroute::Preview&, const QString&)> r) { verbApiConsent_ = std::move(r); }
    // MG-4353: the songs' stored consents for the AI verbs over the Claude API, for one model or (empty) for all: is there one
    // that counts (also when that can't be read), and the tidying away after a withdrawal.
    bool verbsHaveConsent(const QString& model) const;
    Status clearVerbConsents(const QString& model) const;
    // Installs the "api" verb route bound to this connection (the studio calls it once per window).
    void installVerbApiRoute();

public slots:
    // Provider settings changed (connect, local offer, AI settings page): drop the cached chain, reload the Models
    // panel and re-bind the consumers.
    void configurationChanged();
    // MG-4071: the stored network settings may have changed (the Models panel's providerChanged). A kept provider built with
    // other network settings is dropped through configurationChanged(); when every kept provider matches the stored settings
    // nothing happens. A running request of the compose chain is cancelled (what arrived is kept; nothing is resent), one of
    // the AI panel only when the new settings don't allow it (MG-4260 FR-032).
    void networkSettingsChanged();
    // MG-4106: the Provider Studio saved its prefs (cap, prices, currency). A kept API route session built with other limits
    // sends nothing more from now on, so a preview prepared before the change can never send with the old cap or prices.
    void verbApiLimitsChanged();
    // MG-4353: a consent was taken back in this window (the consent store tells it, after every provider has heard of it). The
    // kept providers refuse for ever now, so they are dropped: the next request asks and gets a new one, which goes on counting
    // where the old one stopped (the window's count, MG-4735). Nothing is contacted, and no refused work starts again.
    void consentWithdrawn();

signals:
    void connectionChanged();

private:
    // MG-1291: the cloud offer, when one is due: a route for one request after a Yes, otherwise nullopt.
    std::optional<Route> offeredCloudRoute(const qt::ProviderSettings& local, qt::ProviderEntryPoint entry, const QString& feature);
    CloudOfferAsk cloudOfferAsk_;
    std::uint64_t offeredFailure_ = 0;  // the status change of the local failure the offer was already made for
    std::shared_ptr<mg::ai::ClaudeModelsPort> modelsPort() const;
    QString storedNetworkKey() const;  // MG-4071: networkSettingsKey() of the settings file
    Route build(const qt::ProviderSettings& ps, qt::ProviderEntryPoint entry);
    AccountInUse accountOf(const Route& r) const;  // MG-5429: none for an AI without a Claude account
    QString goesTo(const Route& r) const;  // MG-4844: "Goes to: Claude API, MODEL (paid)"
    QString whoGets(const Route& r) const;  // the same without "Goes to: "
    QString storedChoiceKey() const;       // MG-4844: the stored provider, model and address
    void refreshNames();                   // MG-4844: the song page and the Write panels show the AI of now
    QString accountProblem() const;  // MG-4281: why the Claude account chosen in the Models panel cannot be used ("" = it can)
    QPointer<MainWindow> window_;
    mg::ai::OnlineOfferPolicy* policy_;
    QString settingsFile_;
    std::shared_ptr<qt::CredentialStore> store_;
    ConsentAsk ask_;
    ModelsPortFactory modelsFactory_;
    qt::LocalDetectService::Runner detectRunner_;
    std::vector<int> detectPorts_;
    std::shared_ptr<std::atomic<bool>> claudeAccepted_;
    std::shared_ptr<mg::ai::ModelProvider> chain_;  // cached per configuration (one budget ledger per session)
    QString chainKey_;
    Route chainRoute_;
    struct NoKey { std::uint64_t changes; QString why; };
    std::optional<NoKey> noKey_;  // ruling 639: a press found no usable stored key; until one is stored the Compose page names no AI
    std::shared_ptr<std::timed_mutex> chainTurn_ = std::make_shared<std::timed_mutex>();  // MG-4443: held by the one request that chain_ is sending
    QString chainNetKey_;  // MG-4071: the network settings the kept chain was built with
    // MG-3655: the verb chain (entry studio_verb_api) is cached apart from the compose chain.
    std::shared_ptr<mg::ai::ModelProvider> verbChain_;
    QString verbChainKey_;
    Route verbChainRoute_;
    QString verbChainNetKey_;
    int withdrawalListener_ = 0;
    std::shared_ptr<mg::ai::apiroute::ApiVerbRoute> verbApiRoute_;
    QString verbApiNetKey_;     // MG-4071: the network settings the API route session was built with
    QString verbApiLimitsKey_;  // MG-4106: the cap, prices, output limit and model it was built with
    QString storedVerbApiLimitsKey() const;
    QString openSongKey() const;
    QString verbApiSongKey_;  // MG-4260: the song that was open when the session was built; its calls are kept in that record
    bool verbApiSettingsCurrent() const;  // built with the network settings and limits stored now
    bool retireStaleVerbApiRoute();  // MG-4106: drops a kept session built with other settings; true if it did
    // MG-4260 FR-032: a dropped session sends nothing new, but its running request goes on under the settings it was sent with.
    // It is stopped only when the stored settings don't allow it any more (Offline, Local only, its host no longer approved).
    void showPanelLimit(bool reached);  // MG-4866: the note in the status bar
    void leaveVerbApiRoute();
    void stopForbiddenVerbApiSends();
    void tellSendsAboutNewSettings() const;  // the panels say that a running request keeps its old settings
    struct LeftSession {
        std::weak_ptr<mg::ai::apiroute::ApiVerbRoute> route;
        QString endpoint;
    };
    std::vector<LeftSession> leftVerbApiRoutes_;
    QString verbApiEndpoint_;  // the address that the kept session sends to
    QString verbApiProblem_;
    std::function<bool(const mg::ai::apiroute::Preview&, const QString&)> verbApiConsent_;
    int built_ = 0;
    QPointer<ContextAiActions> actions_;
    mg::ai::ConnectEntry connectEntry_ = mg::ai::ConnectEntry::FileConnectAi;  // MG-2576
    mg::ai::ConnectFlow lastConnectFlow_;
    std::function<bool()> localLookAsk_;  // MG-2576 (T014)
    QString boundTo_;  // MG-4844: storedChoiceKey() when the actions were bound
};

// "Use local model <name>" / "Connect Claude instead" / Cancel, shown when a loopback model was detected. MG-4279: it says
// when the model sets the network mode to "Local only"; a person who has turned on Claude Code gets two answers instead, the
// model only ("Local only") or the model and Claude Code (Approved remote), and Enter chooses neither.
class LocalModelOfferDialog : public QDialog {
    Q_OBJECT
public:
    enum class Choice { None, UseLocal, UseLocalAndClaudeCode, Claude };
    LocalModelOfferDialog(const qt::LocalModelOffer& offer, StudioAiConnection::LocalOfferMode mode, QWidget* parent = nullptr);
    Choice choice() const { return choice_; }
    QPushButton* useButton() const { return use_; }
    QPushButton* bothButton() const { return both_; }  // null unless the person is asked which one they want
    QPushButton* claudeButton() const { return claude_; }
    QPushButton* cancelButton() const { return cancel_; }

private:
    Choice choice_ = Choice::None;
    QLabel* text_ = nullptr;
    QPushButton* use_ = nullptr;
    QPushButton* both_ = nullptr;
    QPushButton* claude_ = nullptr;
    QPushButton* cancel_ = nullptr;
};

// The MG-586 connection flow over this window's connection (name "studio").
std::unique_ptr<AiConnectionFlow> makeStudioConnectionFlow(StudioAiConnection* connection);

// Installs the connection once per window (child of the window); wires the MG-590 status (Retry checker), the MG-591
// settings page (key tester, credential store) and, when present, the MG-594 contextual AI actions.
StudioAiConnection* installStudioAiConnection(MainWindow* window, mg::ai::OnlineOfferPolicy* policy, const QString& settingsFile,
                                              std::shared_ptr<qt::CredentialStore> store, StudioAiConnection::ConsentAsk ask = {});
StudioAiConnection* findStudioAiConnection(QObject* window);
// MG-4071: the stored network settings as part of the route key: the mode, every allowlist host and port and every approved
// LAN server and port, so a kept provider is never reused after any of them changed.
QString networkSettingsKey(const qt::NetworkSettings& n);
// MG-4106: what a Claude API verb route session is built from: the cost cap, every price (model, input, output, cache write,
// cache read, currency, unpriced approval), the output-token limit and the Claude model. Nothing else (not the song).
QString verbApiLimitsKey(const qt::StudioProviderPrefs& p, const qt::ProviderSettings& ps);
// MG-4071, MG-4106: a kept session is current only while both keys equal the stored ones.
bool verbApiSessionCurrent(const QString& builtNet, const QString& builtLimits, const QString& nowNet, const QString& nowLimits);

}  // namespace mg::gui
