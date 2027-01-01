// Round 4 integration of the AI connection (follow-up of MG-586, MG-590, MG-592). See ai_connection.h.
#include "ai_connection.h"

#include <QDir>
#include <QFileInfo>

#include <filesystem>

#include "api_verb_transport.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>
#include <atomic>
#include <chrono>

#include "accessible_alerts.h"
#include "accessible_naming.h"
#include "ai_verb_panel.h"
#include "brief_editor.h"
#include "connect_claude_dialog.h"
#include "connection_status_indicator.h"
#include "consentdialog.h"
#include "context_ai_actions.h"
#include "document.h"
#include "mainwindow.h"
#include "off_ui_thread.h"
#include "provider_parameters_panel.h"
#include "provider_studio.h"
#include "midigenesis/ai/audit.h"
#include "wait_notice.h"
#include "midigenesis/ai/budget.h"
#include "midigenesis/ai/consent_policy.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/ai/model_parameters.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/song_layers.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/paid_work_gate.h"  // MG-4707
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/qt/provider_profiles.h"
#include "midigenesis/qt/studioprefs.h"
#include "panels.h"
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/qt/studio_profile.h"
#include "window_thread.h"

namespace mg::gui {

namespace {
// MG-4227: the Claude key check leaves this computer, so Offline stored in this window's settings stops it, also while it runs.
std::shared_ptr<qt::HttpClaudeModelsPort> keyCheckPort(const QString& settingsFile) {
    qt::ClaudeModelsHttpConfig c;
    c.liveNetwork = qt::offlineStopsSource(settingsFile, qt::connectCheckNetwork(c.baseUrl));
    return std::make_shared<qt::HttpClaudeModelsPort>(c);
}

std::unique_ptr<QSettings> openSettings(const QString& file) {
    return qt::openUserSettings(file);
}

mg::ai::ConsentPolicy consentPolicyOf(const qt::ProviderSettings& ps) {
    mg::ai::ConsentPolicy p;
    p.loopback = ps.loopbackConsent;
    return p;
}

qt::ProviderEntryPoint entryFor(qt::ProviderChoice c) {
    return c == qt::ProviderChoice::LocalCompatible ? qt::ProviderEntryPoint::StudioComposeLocal : qt::ProviderEntryPoint::StudioComposeClaude;
}

QString kindLabel(mg::ai::ProviderKind k) {
    return k == mg::ai::ProviderKind::LocalCompatible ? QObject::tr("Local model") : QObject::tr("Claude");
}

// The models port is only asked while the person accepted Claude in this session (MG-585): the dialog's Connect press
// with the consent statement shown is the consent, and the policy accepted Claude before the dialog opened.
class PolicyGatedModelsPort final : public mg::ai::ClaudeModelsPort {
public:
    PolicyGatedModelsPort(std::shared_ptr<mg::ai::ClaudeModelsPort> inner, std::shared_ptr<std::atomic<bool>> allowed)
        : inner_(std::move(inner)), allowed_(std::move(allowed)) {}
    mg::ai::ModelsPageResponse fetchPage(const std::string& key, const std::string& afterId, const std::atomic<bool>& cancel) override {
        if (!allowed_->load() || !inner_)
            return {mg::ai::makeFailure(mg::ai::FailureKind::PolicyRefused, "offer.not_accepted", "Claude was not chosen in this session; nothing was sent"), {}};
        return inner_->fetchPage(key, afterId, cancel);
    }
    bool isMock() const override { return inner_ && inner_->isMock(); }

private:
    std::shared_ptr<mg::ai::ClaudeModelsPort> inner_;
    std::shared_ptr<std::atomic<bool>> allowed_;
};

// validate() never touches the commit port; this one refuses anything that would.
class NoCommit final : public mg::ai::ClaudeConnectCommitPort {
public:
    Status storeKey(const std::string&) override { return Status::fail("connect.check_only", "a key check stores nothing"); }
    Status recordConsent(const mg::ai::ListedClaudeModel&) override { return Status::fail("connect.check_only", "a key check stores nothing"); }
    Status applyProfile(const mg::ai::ListedClaudeModel&) override { return Status::fail("connect.check_only", "a key check stores nothing"); }
    Status rollback() override { return okStatus(); }
};

mg::ai::ProviderFailure failureFromConnect(const mg::ai::ConnectError& e) {
    using K = mg::ai::ConnectErrorKind;
    using F = mg::ai::FailureKind;
    F kind = F::ServerError;
    switch (e.kind) {
        case K::KeyFormat: kind = F::CredentialMissing; break;
        case K::ConsentMissing: kind = F::ConsentRequired; break;
        case K::InvalidKey: kind = F::Authentication; break;
        case K::NoAccess: kind = F::Permission; break;
        case K::Network: kind = F::Network; break;
        case K::RateLimited: kind = F::RateLimited; break;
        case K::Malformed: kind = F::MalformedResponse; break;
        case K::Cancelled: kind = F::Cancelled; break;
        case K::NoModels:
        case K::NoOpus: kind = F::NotFound; break;
        default: break;
    }
    return mg::ai::makeFailure(kind, e.code.empty() ? std::string("connect.failed") : e.code, e.message, e.httpStatus);
}

// The check failed before or at the provider (no answer about the key itself): the studio continues offline.
// MG-1303: a key that can use no model is an answer about the key, so the window stays open for another one.
bool unreachable(mg::ai::ConnectErrorKind k) {
    using K = mg::ai::ConnectErrorKind;
    return k == K::Network || k == K::RateLimited || k == K::ProviderError || k == K::Malformed;
}

mg::ai::ValidationOutcome checkKey(const std::shared_ptr<mg::ai::ClaudeModelsPort>& port, const std::string& key) {
    NoCommit commit;
    mg::ai::ClaudeConnector c(*port, commit);
    std::atomic<bool> cancel{false};
    return c.validate(key, true, cancel);
}

}  // namespace

mg::ai::ProviderTarget targetForSettings(const qt::ProviderSettings& p) {
    mg::ai::ProviderTarget t;
    if (p.provider == qt::ProviderChoice::Offline) {
        t.name = "offline";
        t.kind = mg::ai::ProviderKind::Offline;
        return t;
    }
    const qt::ConsentRequest req = qt::consentRequestFor(p);
    t.name = req.providerName.toStdString();
    t.model = req.model.toStdString();  // MG-1291
    t.destination = req.destination.toStdString();
    if (p.provider == qt::ProviderChoice::Claude) {
        t.kind = mg::ai::ProviderKind::Claude;
        t.remote = true;
    } else {
        t.kind = mg::ai::ProviderKind::LocalCompatible;
        t.remote = !qt::endpointIsLoopback(p.localEndpoint);
    }
    return t;
}

mg::ai::ProviderTarget localSearchTarget() { return {"local model on this computer (127.0.0.1)", mg::ai::ProviderKind::LocalCompatible, false, {}, {}}; }

StudioAiConnection*& verbApiOwner() {
    static StudioAiConnection* owner = nullptr;  // the window whose connection installed the "api" verb route
    return owner;
}

// ---------------------------------------------------------------------------------------------------------------------

StudioAiConnection::StudioAiConnection(MainWindow* window, mg::ai::OnlineOfferPolicy* policy, QString settingsFile,
                                       std::shared_ptr<qt::CredentialStore> store, ConsentAsk ask)
    : QObject(window),
      window_(window),
      policy_(policy),
      settingsFile_(std::move(settingsFile)),
      store_(store ? std::move(store) : qt::makePlatformCredentialStore()),
      ask_(std::move(ask)),
      claudeAccepted_(std::make_shared<std::atomic<bool>>(false)) {
    setObjectName(QStringLiteral("studioAiConnection"));
    if (window) withdrawalListener_ = window->consentStore().addWithdrawalOverListener([this] { consentWithdrawn(); });
}

StudioAiConnection::~StudioAiConnection() {
    // While the window is being destroyed `window_` is empty; its consent store lives until its last child is gone and tells
    // nobody any more.
    if (auto* session = store_->sessionKey()) (void)session->forget();  // MG-1302: closing the window forgets the session's key
    if (MainWindow* w = window_.data(); w && withdrawalListener_) w->consentStore().removeRevocationListener(withdrawalListener_);
    if (verbApiOwner() == this) {
        clearVerbRoute("api");
        verbApiOwner() = nullptr;
    }
}

MainWindow* StudioAiConnection::window() const { return window_.data(); }

std::shared_ptr<mg::ai::ClaudeModelsPort> StudioAiConnection::modelsPort() const {
    if (modelsFactory_) return modelsFactory_();
    return keyCheckPort(settingsFile_);  // the official model list through the guarded transport
}

qt::ProviderSettings StudioAiConnection::providerSettings() const {
    auto s = openSettings(settingsFile_);
    return qt::loadProviderSettings(*s);
}

qt::LocalDetectOptions StudioAiConnection::detectOptions(qt::ProbeTrigger trigger) const {
    const qt::ProviderSettings ps = providerSettings();
    qt::LocalDetectOptions o;
    o.trigger = trigger;
    // MG-585 seam, evaluated now on the window's thread: the person accepted AI for a model on this computer.
    bool accepted = false;
    if (policy_ && policy_->target()) {
        const auto& t = *policy_->target();
        const auto m = policy_->mode();
        accepted = (m == mg::ai::OfferMode::Accepted || m == mg::ai::OfferMode::Connected) && t.kind == mg::ai::ProviderKind::LocalCompatible && !t.remote;
    }
    o.accepted = [accepted] { return accepted; };
    o.configuredEndpoint = ps.localEndpoint;
    o.ports = detectPorts_;
    o.consentPolicy = consentPolicyOf(ps);
    // MG-4734: a first look, so no token source: a server that needs its key is picked on the AI settings page.
    return o;  // deriver empty: the MG-588 derivation (deriveLocalParameters)
}

StudioAiConnection::LocalOfferMode StudioAiConnection::localOfferMode() const {
    if (qt::loadNetworkSettings(*openSettings(settingsFile_)).mode != qt::NetworkMode::Offline) return LocalOfferMode::Unchanged;
    MainWindow* w = window();
    auto* wiring = w ? w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly) : nullptr;
    const auto claudeCode = wiring ? wiring->cliRoute() : nullptr;
    if (claudeCode && claudeCode->state().chosen) return LocalOfferMode::AskWhich;
    if (claudeCode && claudeCode->chosenOrUnknown()) return LocalOfferMode::AskWhichUnknown;  // MG-4793
    return qt::claudeCliRunsNow() > 0 ? LocalOfferMode::EndsClaudeCode : LocalOfferMode::SetsLocalOnly;
}

Result<qt::ProviderSettings> StudioAiConnection::useLocalOffer(const qt::LocalModelOffer& offer, std::optional<qt::NetworkMode> agreed) {
    {
        auto s = openSettings(settingsFile_);
        qt::NetworkSettings net = qt::loadNetworkSettings(*s);
        const bool needsMode = net.mode == qt::NetworkMode::Offline;  // stored, or no mode stored
        if (needsMode && (!agreed || *agreed == qt::NetworkMode::Offline))
            return Error{"connect.network_mode", "the network mode is Offline or was not chosen yet, and no other mode was agreed to; nothing was changed"};
        const qt::ProviderSettings ps = qt::applyLocalOffer(qt::loadProviderSettings(*s), offer);
        qt::saveProviderSettings(*s, ps);
        if (needsMode) {
            net.mode = *agreed;  // MG-4279: the mode the person read in the question
            qt::saveNetworkSettings(*s, net);
        }
        s->sync();
        if (s->status() != QSettings::NoError) return Error{"connect.settings_write", "the local connection could not be saved"};
    }
    // MG-588: the parameters come from the model's loaded context and reported tool flag (saved with the metadata).
    qt::ProviderParameterStore params(settingsFile_);
    auto derived = params.deriveAndApply(
        mg::ai::metadataFromLocalModel(offer.model.id.toStdString(), offer.params.contextTokens, offer.model.toolUse, std::nullopt, offer.model.reasoning));
    if (!derived.ok()) return derived.error();
    {
        auto s = openSettings(settingsFile_);
        const qt::ProviderSettings ps = qt::loadProviderSettings(*s);
        if (auto profile = qt::profileFromSettings(ps); profile.ok()) {  // MG-483: the nonsecret profile
            auto reg = qt::loadProviderProfiles(*s);
            if (reg.add(profile.value()).ok()) qt::saveProviderProfiles(*s, reg);
        }
    }
    configurationChanged();
    return providerSettings();
}

mg::ai::ConnectFlow StudioAiConnection::planConnectFlow(const std::optional<mg::ai::DetectedLocal>& detected) {
    lastConnectFlow_ = mg::ai::connectFlowSteps(connectEntry_, detected);
    return lastConnectFlow_;
}

mg::ai::ReopenCheck StudioAiConnection::savedModelCheck() const {
    const qt::ProviderSettings ps = providerSettings();
    if (ps.provider != qt::ProviderChoice::Claude) return {};
    return mg::ai::checkSavedModelOnReopen(qt::savedConnectionOf(ps), qt::savedModelClock());  // never sends
}

Result<qt::ProviderSettings> StudioAiConnection::answerSavedModelCheck(const mg::ai::ReopenCheck& check, bool accept) {
    qt::ProviderSettings ps = providerSettings();
    const mg::ai::SavedConnection before = qt::savedConnectionOf(ps);
    // The check must still describe the stored settings (another window may have connected meanwhile).
    if (mg::ai::checkSavedModelOnReopen(before, qt::savedModelClock()).offeredModel != check.offeredModel || check.state != mg::ai::ReopenState::RetiredOffer)
        return ps;
    const mg::ai::SavedConnection after = mg::ai::applyReopenAnswer(before, check, accept);
    if (after.model == before.model) return ps;  // declined: unchanged, the next step stays held
    const qt::ProviderSettings stored = ps;
    const QString was = ps.claudeModel.trimmed();
    ps.claudeModel = QString::fromStdString(after.model);
    if (!ps.claudePinnedModel.isEmpty() && ps.claudePinnedModel == was) ps.claudePinnedModel = ps.claudeModel;  // the person chose it
    {
        auto s = openSettings(settingsFile_);
        qt::saveProviderSettings(*s, ps);
        s->sync();
        if (s->status() != QSettings::NoError) {
            // QSettings keeps a failed write in memory and hands it to every later reader of the file: take it back, so that the
            // saved model stays the one in the file and the next step stays held.
            qt::saveProviderSettings(*s, stored);
            return Error{"connect.settings_write", "the provider settings could not be written"};
        }
    }
    // MG-588: the parameters of the newly chosen model, as at connect.
    for (const auto& m : ps.claudeKeptModels)
        if (m.id == after.model) {
            qt::ProviderParameterStore params(settingsFile_);
            if (auto d = params.deriveAndApply(mg::ai::metadataFromListedModel(m)); !d.ok()) return d.error();
        }
    configurationChanged();
    return providerSettings();
}

void StudioAiConnection::askLocalLook(QWidget* parent, std::function<void(bool)> answered) {
    if (localLookAsk_) {
        answered(localLookAsk_());
        return;
    }
    const QString text = tr("Look for an AI model that runs on this computer? Only this computer is checked, and nothing is contacted until you choose Allow. Allow covers this look only.");
    auto* box = new QMessageBox(QMessageBox::Question, tr("Connect AI"), text, QMessageBox::NoButton, parent ? parent : window_.data());
    box->setObjectName(QStringLiteral("localLookQuestion"));
    box->setAccessibleName(text);
    box->setAttribute(Qt::WA_DeleteOnClose);
    QPushButton* allow = box->addButton(tr("Allow"), QMessageBox::AcceptRole);
    allow->setObjectName(QStringLiteral("localLookAllow"));
    allow->setAutoDefault(false);
    QPushButton* deny = box->addButton(tr("Do not allow"), QMessageBox::RejectRole);
    deny->setObjectName(QStringLiteral("localLookDeny"));
    box->setDefaultButton(deny);  // Enter never allows
    box->setEscapeButton(deny);
    connect(box, &QMessageBox::finished, this, [box, allow, answered = std::move(answered)](int) { answered(box->clickedButton() == allow); });
    box->open();
}

void StudioAiConnection::askSavedModelOnReopen() {
    const mg::ai::ReopenCheck check = savedModelCheck();
    if (check.announcement.empty()) return;  // old route or a current model: nothing to say
    MainWindow* w = window_.data();
    const bool offer = check.state == mg::ai::ReopenState::RetiredOffer;
    auto* box = new QMessageBox(offer ? QMessageBox::Question : QMessageBox::Information, tr("Connect AI"),
                                QString::fromStdString(check.announcement), offer ? (QMessageBox::Yes | QMessageBox::No) : QMessageBox::Ok, w);
    box->setObjectName(QStringLiteral("savedModelRetiredQuestion"));
    box->setAccessibleName(QString::fromStdString(check.announcement));
    box->setAttribute(Qt::WA_DeleteOnClose);
    if (offer) {
        box->setDefaultButton(QMessageBox::No);
        box->setEscapeButton(QMessageBox::No);
    }
    connect(box, &QMessageBox::finished, this, [this, check, box](int) {
        const bool yes = box->clickedButton() == box->button(QMessageBox::Yes);
        if (check.state != mg::ai::ReopenState::RetiredOffer) return;
        if (answerSavedModelCheck(check, yes).ok()) return;
        const QString text = tr("Your choice could not be saved, so the saved Claude model is still %1. Nothing was sent.").arg(providerSettings().claudeModel);
        auto* failed = new QMessageBox(QMessageBox::Warning, tr("Connect AI"), text, QMessageBox::Ok, window_.data());
        failed->setObjectName(QStringLiteral("savedModelNotSaved"));
        failed->setAccessibleName(text);
        failed->setAttribute(Qt::WA_DeleteOnClose);
        failed->open();
    });
    box->open();  // window-modal; the studio's event loop keeps running
}

ConnectClaudeDialog* StudioAiConnection::createConnectDialog(QWidget* parent) {
    MainWindow* w = window_.data();
    auto models = std::make_shared<PolicyGatedModelsPort>(modelsPort(), claudeAccepted_);
    // The window's consent store (non-owning: the dialog lives inside the window) and this window's settings file.
    std::shared_ptr<qt::ConsentStore> consent = w ? std::shared_ptr<qt::ConsentStore>(&w->consentStore(), [](qt::ConsentStore*) {})
                                                  : std::make_shared<qt::ConsentStore>(settingsFile_);
    auto commit = std::make_shared<qt::StudioConnectCommitPort>(store_, consent, settingsFile_);
    auto* d = new ConnectClaudeDialog(models, commit, parent);
    d->setAttribute(Qt::WA_DeleteOnClose);
    d->setParameterStore(std::make_shared<qt::ProviderParameterStore>(settingsFile_));
    connect(d, &ConnectClaudeDialog::connected, this, [this] {
        if (window_) window_->providerFactory().clearPinStops();  // MG-1329: the person connected again
        configurationChanged();
    });
    if (ModelManager* m = w ? w->models() : nullptr)  // MG-4318: the Models panel shows and uses the new limits at once
        connect(d->parametersPanel(), &ProviderParametersPanel::applied, m, &ModelManager::reloadProviderSettings);
    return d;
}

StudioAiConnection::Route StudioAiConnection::build(const qt::ProviderSettings& ps, qt::ProviderEntryPoint entry) {
    Route r;
    r.kind = ps.provider == qt::ProviderChoice::Claude ? mg::ai::ProviderKind::Claude : mg::ai::ProviderKind::LocalCompatible;
    r.model = r.kind == mg::ai::ProviderKind::Claude ? ps.claudeModel : ps.localModel;
    const qt::ConsentRequest req = qt::consentRequestFor(ps);
    r.profile = req.providerName;
    if (auto id = qt::profileFromSettings(ps); id.ok()) r.profileId = QString::fromStdString(id.value().id);  // MG-4048
    MainWindow* w = window_.data();
    if (!w) {
        r.unavailable = tr("the studio window is closing");
        return r;
    }
    if (!qt::validateModelId(r.model).ok()) {
        r.unavailable = tr("no model is selected for %1").arg(kindLabel(r.kind));
        return r;
    }
    // MG-2576 (T011): a saved Claude model that the kept model list marks retired is never used silently; the step is held
    // (connect.saved_model_retired) until the person accepts the offer or connects again. Before the kept chain is handed out.
    if (const QString held = qt::savedModelHold(ps); !held.isEmpty()) {
        r.unavailable = held;
        return r;
    }
    // MG-4281: the Claude account chosen in the Models panel, also before a kept chain is handed out. The key source below
    // follows a later choice, so switching accounts keeps the chain and its counts.
    ModelManager* accounts = w->models();
    if (r.kind == mg::ai::ProviderKind::Claude) r.unavailable = accountProblem();
    if (!r.unavailable.isEmpty()) return r;
    // MG-4071: the stored network settings are part of the key; the adapters judge every request against the copy they were
    // built with, so a chain built with other settings (another mode, a removed host or LAN server) is never reused.
    auto s = openSettings(settingsFile_);
    const qt::NetworkSettings net = qt::loadNetworkSettings(*s);
    const QString netKey = networkSettingsKey(net);
    const QString key = QStringLiteral("%1|%2|%3|%4|%5")
                            .arg(int(r.kind))
                            .arg(r.model, r.kind == mg::ai::ProviderKind::Claude ? ps.claudeEndpoint : ps.localEndpoint)
                            .arg(int(entry))
                            .arg(ps.limits.maxOutputTokens) +
                        QStringLiteral("|") + w->spendSafetyKey() +  // MG-833: a changed limit, price or song rebuilds the chain
                        QStringLiteral("|") + netKey;
    const bool verb = entry == qt::ProviderEntryPoint::StudioVerbApi;  // MG-3655: its own cache beside the compose chain
    if (verb ? (verbChain_ && key == verbChainKey_) : (chain_ && key == chainKey_)) return verb ? verbChainRoute_ : chainRoute_;
    qt::ProviderChainOptions o;
    o.liveNetwork = qt::perUserNetworkSettingsSource(settingsFile_);  // MG-4227: each request is judged against the person's current network settings (MG-2335)
    o.entry = entry;
    if (r.kind == mg::ai::ProviderKind::Claude) {
        const std::uint64_t changes = qt::keyChanges(QString::fromLatin1(qt::kClaudeCredentialTarget));
        noKey_.reset();
        if (const auto k = qt::readClaudeKey(*store_, QString::fromLatin1(qt::kClaudeCredentialTarget));
            !k.ok() && (!accounts || accounts->credentialManagerChosen())) {
            r.unavailable = k.error().code == "cred.none"
                                ? tr("no Claude key is stored; connect Claude with your API key")
                            : qt::keyErrorIsItsOwnSentence(k.error().code)  // MG-4855: a key may well be stored; MG-1302: not confirmed
                                ? QString::fromStdString(k.error().message)
                                : tr("the stored value is not a usable Claude key (%1); connect Claude again").arg(QString::fromStdString(k.error().message));
            noKey_ = NoKey{changes, r.unavailable};
            return r;
        }
        const qt::CredentialSource stored = qt::makeCredentialSource(store_, {});
        qt::CredentialSource keySource = accounts ? accounts->chosenAccountKey(stored) : stored;
        if (verb) {  // MG-4337: the AI verbs compare the account with the song's consent, and only that key is used
            r.account = accounts ? accounts->chosenAccount(stored) : [stored]() -> mg::ai::PayingAccount {
                const auto k = stored();
                return k ? mg::ai::PayingAccount{ModelManager::storedKeyName().toStdString(), k->trimmed().toStdString()} : mg::ai::PayingAccount{};
            };
            r.sendKey = std::make_shared<mg::ai::apiroute::SendKey>();
            keySource = [held = r.sendKey]() -> std::optional<QString> {
                const auto k = held->key();
                return k ? std::optional<QString>(QString::fromStdString(*k)) : std::nullopt;
            };
        }
        o.claude = qt::claudeConfigFrom(ps, net, std::move(keySource), qt::consentCheckFor(w->consentStore(), req));
        o.consentStore = &w->consentStore();
        o.consentRequest = req;
    } else {
        const bool remote = !qt::endpointIsLoopback(ps.localEndpoint);
        const bool need = mg::ai::consentRequired(mg::ai::ProviderKind::LocalCompatible, remote, consentPolicyOf(ps));
        o.local = qt::localConfigFrom(ps, net, need ? qt::consentCheckFor(w->consentStore(), req) : qt::ConsentCheck{},
                                      qt::makeCompatibleTokenSource(store_, qt::compatibleTokenTarget(ps.localEndpoint)));
        if (need) {
            o.consentStore = &w->consentStore();
            o.consentRequest = req;
        }
    }
    // MG-833 (RP-178 F5-04/F5-05): the person's limits and prices, and every request recorded in the song's provider ledger
    // before it is sent.
    w->applySpendSafety(o, "ai_song_flow");
    auto chain = w->providerFactory().build(std::move(o));
    if (!chain.ok()) {
        r.unavailable = QString::fromStdString(chain.error().message);
        return r;
    }
    ++built_;
    std::shared_ptr<qt::ProviderChain> c(std::move(chain).take());
    r.mock = c->isMock();
    r.provider = c;
    if (verb) {
        verbChain_ = c;
        verbChainKey_ = key;
        verbChainNetKey_ = netKey;
        verbChainRoute_ = r;
        return r;
    }
    chain_ = c;
    chainTurn_ = std::make_shared<std::timed_mutex>();
    chainKey_ = key;
    chainNetKey_ = netKey;
    chainRoute_ = r;
    return r;
}

StudioAiConnection::Route StudioAiConnection::peek(qt::ProviderEntryPoint entry) {
    const qt::ProviderSettings ps = providerSettings();
    if (ps.provider == qt::ProviderChoice::Offline) {
        Route r;
        // MG-4165 (US3 scenario 1, reader K): the same sentence as route(), so the action window says how to connect one
        r.unavailable = tr("no AI model is connected; choose Compose with AI on the start screen or File > Connect AI... to connect one");
        return r;
    }
    (void)entry;
    return build(ps, entryFor(ps.provider));
}

std::optional<StudioAiConnection::Route> StudioAiConnection::offeredCloudRoute(const qt::ProviderSettings& local, qt::ProviderEntryPoint entry,
                                                                               const QString& feature) {
    MainWindow* w = window_.data();
    auto* wiring = w ? w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly) : nullptr;
    if (!policy_ || !wiring || !wiring->indicator()) return std::nullopt;
    // The last request or Retry check of the model on this computer did not reach it (MG-590 status).
    const mg::ai::ConnectionStatus& st = wiring->indicator()->status();
    const mg::ai::ProviderTarget from = targetForSettings(local);
    if (from.kind != mg::ai::ProviderKind::LocalCompatible || from.remote || st.provider != from.kind ||
        (st.cause != mg::ai::ConnectionCause::LocalUnavailable && st.cause != mg::ai::ConnectionCause::LocalSlow) || st.sequence == offeredFailure_)
        return std::nullopt;
    qt::ProviderSettings cloud = local;
    cloud.provider = qt::ProviderChoice::Claude;
    if (qt::loadNetworkSettings(*openSettings(settingsFile_)).mode != qt::NetworkMode::ApprovedRemote || !qt::validateModelId(cloud.claudeModel).ok() ||
        !qt::readClaudeKey(*store_, QString::fromLatin1(qt::kClaudeCredentialTarget)).ok())
        return std::nullopt;  // Claude is not set up, or the person keeps the studio on this computer
    if (policy_->mode() == mg::ai::OfferMode::Offline || policy_->mode() == mg::ai::OfferMode::Offered) return std::nullopt;
    (void)policy_->fallback(mg::ai::FallbackReason::ConnectionFailed);  // the status announced it when it happened
    const auto offer = policy_->offerCloud(targetForSettings(cloud), feature.toStdString(), std::max(1, cloud.limits.maxOutputTokens));
    if (!offer) return std::nullopt;
    offeredFailure_ = st.sequence;
    const AccountInUse payer = w && w->models() ? w->models()->accountInUse() : AccountInUse();  // MG-5429
    const auto askBox = [w, &payer](const mg::ai::CloudOffer& o) {
        QString text = tr("The model on this computer could not be reached.\n\nSend this one request to %1 instead?\n\nDestination: %2\nModel: %3\n")
                           .arg(QString::fromStdString(o.disclosure.provider), QString::fromStdString(o.disclosure.destination),
                                QString::fromStdString(o.disclosure.model));
        if (const QString account = payer.text().trimmed(); !account.isEmpty()) text += account + QLatin1Char('\n');
        for (const std::string& line : mg::ai::sendDisclosureLines(o.disclosure)) text += QString::fromStdString(line) + QLatin1Char('\n');
        text += tr("Limit: one request, up to %1 output tokens\n\nNothing goes there unless you choose Yes. Your AI settings stay as they are.")
                    .arg(o.maxOutputTokens);
        QMessageBox box(QMessageBox::Question, tr("Use Claude for this request?"), text, QMessageBox::Yes | QMessageBox::No, w);
        box.setAccessibleName(tr("Offer to send one request to another AI"));
        box.setDefaultButton(QMessageBox::No);
        box.setEscapeButton(QMessageBox::No);
        return box.exec() == QMessageBox::Yes;
    };
    if (!(cloudOfferAsk_ ? cloudOfferAsk_(*offer) : askBox(*offer)) || !payer.same()) {
        (void)policy_->answerCloudOffer(false, false);
        return std::nullopt;  // the person's own AI is tried again; nothing goes to the cloud
    }
    Route r;
    const qt::ConsentRequest req = qt::consentRequestFor(cloud);
    w->consentStore().noteRecipient(req);  // the offer showed this recipient
    // The offer is not the consent: without a recorded one it is asked for as always (MG-486).
    const bool consent = confirmRecipient(w->consentStore(), req, true, feature, ask_, w) != qt::ConsentScope::None;
    if (!consent) {
        (void)policy_->answerCloudOffer(false, false);
        w->consentStore().noteRecipient(qt::consentRequestFor(local));
        r.unavailable = tr("network use was not allowed, so nothing was sent");
        return r;
    }
    Status started = policy_->answerCloudOffer(true, consent);
    if (started.ok()) started = policy_->sendStarted(offer->cloud, feature.toStdString(), offer->maxOutputTokens);
    if (!started.ok()) {
        r.unavailable = QString::fromStdString(started.error().message);
        return r;
    }
    noteClaudeAccepted();
    r = build(cloud, entry == qt::ProviderEntryPoint::StudioVerbApi ? entry : entryFor(cloud.provider));
    if (r.provider) r.provider = std::make_shared<mg::ai::OneRequestProvider>(r.provider, offer->maxOutputTokens, payer.keyCheck());
    r.oneRequest = true;
    return r;
}

StudioAiConnection::Route StudioAiConnection::route(qt::ProviderEntryPoint entry, const QString& feature) {
    Route r;
    const qt::ProviderSettings ps = providerSettings();
    if (ps.provider == qt::ProviderChoice::Offline) {
        r.unavailable = tr("no AI model is connected; choose Compose with AI on the start screen or File > Connect AI... to connect one");
        return r;
    }
    MainWindow* w = window_.data();
    if (!w) {
        r.unavailable = tr("the studio window is closing");
        return r;
    }
    if (const QString held = qt::savedModelHold(ps); !held.isEmpty()) {  // MG-2576 (T011): nothing is asked or sent
        r.unavailable = held;
        r.model = ps.claudeModel;
        r.kind = mg::ai::ProviderKind::Claude;
        return r;
    }
    if (auto offered = offeredCloudRoute(ps, entry, feature)) return *offered;  // MG-1291
    const mg::ai::ProviderTarget t = targetForSettings(ps);
    const qt::ConsentRequest req = qt::consentRequestFor(ps);
    const mg::ai::SendDisclosure shown = mg::ai::sendDisclosureFor(t, feature.toStdString());
    const bool need = mg::ai::consentRequired(t.kind, t.remote, consentPolicyOf(ps));
    const bool consent = !need || w->consentStore().grantFor(req) != qt::ConsentScope::None;
    if (policy_) {
        auto d = policy_->mayContact(t, consent);
        if (d.code == "offer.not_accepted" || d.code == "offer.offline" || d.code == "offer.provider_mismatch" || !policy_->target() ||
            !mg::ai::sameRecipient(*policy_->target(), t)) {
            // The person asked for AI work now: that accepts the configured provider for this session (MG-585). Only the
            // provider the person configured is used; nothing switches by itself.
            (void)policy_->accept(t);
            d = policy_->mayContact(t, consent);
        }
        const bool ask = d.code == "offer.consent_missing" || d.code == "offer.disclosure_pending" || w->consentStore().isSwitch(req);
        if (ask) {
            // MG-1291: another recipient than the last one is shown again even when consent for it exists.
            if (confirmRecipient(w->consentStore(), req, need, feature, ask_, w) == qt::ConsentScope::None) {
                if (d.code == "offer.consent_missing") {
                    // MG-2574: the decline is an announced fallback of the session's offer policy (never stored as consent
                    // or as a permanent refusal: the next AI request asks again), and the person is pointed to offline
                    // composing.
                    (void)policy_->fallback(mg::ai::FallbackReason::ConsentDeclined);
                    r.unavailable = tr("network use was not allowed, so nothing was sent; choose Continue offline to compose with the "
                                       "built-in planner now");
                } else {
                    r.unavailable = tr("you did not confirm the new AI, so nothing was sent");
                }
                return r;
            }
            (void)policy_->acknowledgeDisclosure(shown);  // the question showed this recipient; nothing to do for the first
            d = policy_->mayContact(t, true);
        }
        w->consentStore().noteRecipient(req);
        if (d.allowed)
            if (auto s = policy_->sendStarted(t, shown.feature, std::max(1, ps.limits.maxOutputTokens)); !s.ok()) d = {false, s.error().code};
        if (!d.allowed) {
            r.unavailable = tr("AI use is not allowed right now (%1)").arg(QString::fromStdString(d.code));
            return r;
        }
    }
    if (t.kind == mg::ai::ProviderKind::Claude) noteClaudeAccepted();
    return build(ps, entry == qt::ProviderEntryPoint::StudioVerbApi ? entry : entryFor(ps.provider));
}

namespace {
// MG-4443: "Compose with AI" and the AI actions use one chain, so that the person's limits count both. The chain takes one
// request at a time and its cancel() ends whichever runs. Each of the two asks through an object of this class: it waits for its
// turn, and its cancel() ends its own request only.
class OneAtATime final : public mg::ai::ModelProvider {
public:
    OneAtATime(std::shared_ptr<mg::ai::ModelProvider> chain, std::shared_ptr<std::timed_mutex> turn) : chain_(std::move(chain)), turn_(std::move(turn)) {}
    std::string name() const override { return chain_->name(); }
    bool isMock() const override { return chain_->isMock(); }
    mg::ai::ProviderCapabilities capabilities() const override { return chain_->capabilities(); }
    mg::ai::StructuredResponse send(const mg::ai::StructuredRequest& req) override {
        using mg::ai::SendAnswer, mg::ai::SendAsk;
        const auto ask = [&req](SendAsk a) { return req.askToSend ? req.askToSend(a) : SendAnswer::Yes; };
        std::unique_lock<std::timed_mutex> turn(*turn_, std::defer_lock);
        for (;;) {
            if (!turn.try_lock()) {
                if (ask(SendAsk::Waits) == SendAnswer::No || cancelled_.exchange(false)) return neverSent();
                if (!turn.try_lock_for(std::chrono::milliseconds(50))) continue;
            }
            // MG-4749: the run may have been paused or cancelled meanwhile. While it is paused the other AI actions get the turn.
            const SendAnswer now = ask(SendAsk::Now);
            if (now == SendAnswer::Yes) {
                if (auto f = mg::ai::refusedAtLast(req)) return mg::ai::failedResponse(*this, std::move(*f));  // gives the turn back
                break;
            }
            turn.unlock();
            if (now == SendAnswer::No || ask(SendAsk::WhenAllowed) == SendAnswer::No) return neverSent();
        }
        {
            std::lock_guard lock(m_);
            if (cancelled_.exchange(false)) return neverSent();
            sending_ = true;
        }
        // MG-4707 FR-002: right before the send; nothing is queued. Ruling 369: a Claude request also waits without a song folder.
        // MG-4650 ruling 483: whether a read-only song holds it, the chain itself says, with the way out; one that isn't paid goes.
        const bool mayCost = chain_->capabilities().kind == mg::ai::ProviderKind::Claude || chain_->capabilities().remote;
        const auto* own = dynamic_cast<const mg::qt::ProviderChain*>(chain_.get());
        if (auto readOnly = own ? own->readOnlyRefusal() : std::nullopt) {
            std::lock_guard lock(m_);
            sending_ = false;
            return mg::ai::failedResponse(*this, std::move(*readOnly));
        }
        if (const auto paused = own ? mg::qt::pauseUnlessReadOnly(mayCost) : mayCost ? mg::qt::paidRequestPause() : mg::qt::paidWorkPause()) {
            std::lock_guard lock(m_);
            sending_ = false;
            return mg::ai::failedResponse(*this, mg::ai::makeFailure(mg::ai::FailureKind::PolicyRefused, mg::qt::kPersistencePausedCode, *paused));
        }
        mg::ai::StructuredResponse r = chain_->send(req);
        std::lock_guard lock(m_);
        sending_ = false;
        // A cancel that came when this request had just ended must not refuse the next request of the other.
        if (cancelled_.exchange(false)) chain_->resetCancel();
        return r;
    }
    void cancel() override {
        std::lock_guard lock(m_);
        cancelled_ = true;
        if (sending_) chain_->cancel();
    }
    void resetCancel() override { cancelled_ = false; }
    bool sharesTrackNames() const override { return chain_->sharesTrackNames(); }  // MG-4315
    std::optional<mg::ai::ProviderFailure> refusalBeforeSend(const mg::ai::StructuredRequest& req) const override {  // MG-4314
        return chain_->refusalBeforeSend(req);
    }
    std::int64_t waitBeforeSendMs() const override {  // MG-4822: of this object's own request, not of the other one's
        std::lock_guard lock(m_);
        return sending_ ? chain_->waitBeforeSendMs() : 0;
    }
    std::int64_t pauseBeforeNextMs() const override { return chain_->pauseBeforeNextMs(); }

private:
    mg::ai::StructuredResponse neverSent() const {
        return mg::ai::failedResponse(*this, mg::ai::makeFailure(mg::ai::FailureKind::Cancelled, "budget.cancelled",
                                                                 "cancelled while another AI request was running; nothing was sent"));
    }
    std::shared_ptr<mg::ai::ModelProvider> chain_;
    std::shared_ptr<std::timed_mutex> turn_;
    mutable std::mutex m_;
    bool sending_ = false;
    std::atomic<bool> cancelled_{false};
};
}  // namespace

std::shared_ptr<mg::ai::ModelProvider> StudioAiConnection::oneAtATime(std::shared_ptr<mg::ai::ModelProvider> chain) const {
    return std::make_shared<OneAtATime>(std::move(chain), chainTurn_);
}

AiSongFlow::Connection StudioAiConnection::songConnection() {
    const Route r = route(qt::ProviderEntryPoint::StudioComposeClaude, tr("planning a song"));
    AiSongFlow::Connection c{r.provider ? oneAtATime(r.provider) : nullptr, r.unavailable, r.model};
    // The plan request uses the derived output limit (MG-588; also the consented per-request limit), not the planner's
    // fixed 4096, so a local reasoning model is not cut off by its reasoning.
    if (r.provider) c.maxTokens = std::max(1, providerSettings().limits.maxOutputTokens);
    c.constrainToGrammar = providerSettings().local.constrainPlans;  // MG-1254
    c.profile = r.profileId;                                         // MG-1313
    return c;
}

QString StudioAiConnection::planLimitsText(int layers, mg::ai::StructuredRequest request) const {
    const qt::ProviderSettings ps = providerSettings();
    if (ps.provider == qt::ProviderChoice::Offline)
        return QString::fromStdString(orch::songLayersLimitText(layers, 0)) + QLatin1Char(' ') +
               tr("No AI model is connected; the built-in planner makes its own smaller number of layers.");
    const int limit = std::max(1, ps.limits.maxOutputTokens);
    const bool local = ps.provider == qt::ProviderChoice::LocalCompatible;
    const std::string model = (local ? ps.localModel : ps.claudeModel).trimmed().toStdString();
    auto s = openSettings(settingsFile_);
    const mg::ai::PriceTable prices = qt::priceTableFor(qt::loadStudioProviderPrefs(*s));
    request.model = model;
    request.maxTokens = limit;
    request.cachePrefix = !local && ps.cachePrompts;
    // MG-4842: worked out and rounded as the song's cost record does it when the request is set aside.
    const mg::ai::CostEstimate cost = mg::ai::preflightEstimate(request, prices, model).cost;
    const auto micros = mg::ws::costToMicros(cost, true);
    const auto price = prices.find(model);
    QString words;
    if (micros)
        words = tr("Set aside for one request: %1 %2 (estimated input and the longest possible answer).")
                    .arg(QString::number(static_cast<double>(*micros) / 1e6, 'f', 6), QString::fromStdString(cost.currency));
    else if (model.empty() || (price && price->inputPerMTok && price->outputPerMTok))
        words = tr("The cost of one request is unknown: %1.").arg(QString::fromStdString(cost.reason));
    else if (!local || !qt::endpointIsLoopback(ps.localEndpoint))
        words = tr("There is no price for %1 yet, so the cost is unknown.").arg(QString::fromStdString(model));
    if (!words.isEmpty()) words += QLatin1Char(' ');
    return QString::fromStdString(orch::songLayersLimitText(layers, limit)) + QLatin1Char(' ') +
           words + tr("One repair request may follow.");
}

namespace {
// MG-4048: why one reply of a contextual action ends the action, or nullopt when it can be read. MG-4131: a reply that
// was received keeps the model that served it, so its record under "Refused AI answers" names that model.
std::optional<orch::ContextProviderFailure> contextReplyFailure(const mg::ai::StructuredResponse& resp) {
    const std::string& words = resp.text.empty() ? resp.refusedText : resp.text;  // MG-4448
    if (mg::ai::answeredByOtherModel(resp)) {  // MG-4969: before the cut, because it also explains why nothing more is sent
        orch::ContextProviderFailure f{resp.failure.code, resp.failure.message, resp.model, words, true, std::nullopt};
        if (auto j = mg::ai::parseStructuredReply(resp.refusedText, false); j.ok() && j.value().isObject()) f.answer = std::move(j).take();
        return f;
    }
    // The cut is named first: the studio's validating provider refuses a reply cut inside its JSON as malformed but keeps
    // its stop reason (the words of MG-4205 on the command line).
    if (resp.stopReason == mg::ai::StopReason::MaxTokens)
        return orch::ContextProviderFailure{orch::kContextReplyCutOff, "the AI reply was cut at the output limit and was not used", resp.model, words};
    // The studio's provider factory refuses text that is not well-formed JSON before the action reads it
    // (response.malformed_json): it is the reply that is not one role result object.
    if (!resp.ok && resp.failure.code == "response.malformed_json")
        return orch::ContextProviderFailure{orch::kContextReplyMalformed, "the AI answer was not one role result object (" + resp.failure.code + ")",
                                            resp.model, words};
    if (!resp.ok) {
        // The MG-590 status has seen this outcome through the factory observer. A response.* refusal of the chain keeps its
        // own code (and so its record, MG-4131 FR-007).
        return orch::ContextProviderFailure{resp.failure.code.empty() ? std::string("provider.failed") : resp.failure.code,
                                            resp.failure.message.empty() ? std::string("the AI request failed") : resp.failure.message,
                                            orch::contextFailureIsRefusedReply(resp.failure.code) ? resp.model : std::string(), words};
    }
    return std::nullopt;
}
// MG-4048: hands one good answer to the service (stored before the next request), or keeps it for the service when the
// caller set no onAnswer. False when storing failed (the failure is set).
bool handOverContextAnswer(const orch::ContextProviderCall& call, orch::ContextProviderReply& reply, const Json& answer, const std::string& model) {
    if (!call.onAnswer) {
        reply.roleResults.push_back(answer);
        reply.servedModels.push_back(model);  // MG-3798
        return true;
    }
    if (auto st = call.onAnswer(answer, model); !st.ok()) {
        reply.failure = orch::ContextProviderFailure{st.error().code, st.error().message};
        return false;
    }
    ++reply.delivered;
    return true;
}
}  // namespace

Result<orch::ContextProviderReply> StudioAiConnection::contextReply(const orch::ContextProviderCall& call, std::shared_ptr<AccountInUse> shown) {
    if (auto no = mg::ai::privateRefusal(call.content)) return *no;  // MG-4338: before the consent question
    // MG-4844: the music goes only to the model the person was shown. The settings can have changed since, also from another window.
    // An accepted cloud offer (MG-1291) changes the route of one request, not the settings, and its own question names the model.
    if (const Route now = peek(qt::ProviderEntryPoint::StudioComposeClaude);
        now.kind != mg::ai::ProviderKind::Offline && (now.profileId.toStdString() != call.providerProfile || now.model.toStdString() != call.model)) {
        if (actions_) bindContextActions(actions_);  // the window shows the new model next
        return Error{orch::kContextModelChanged, "the AI has changed: this action was made for " + (call.model.empty() ? std::string("another model") : call.model) +
                                                     ", and now " + (now.model.isEmpty() ? std::string("another model") : now.model.toStdString()) + " is connected; nothing was sent"};
    }
    // MG-5429: the window has asked about another account before it recorded the action; a change since then sends nothing. An account
    // that can't be used at all is told by route().
    if (const Route now = peek(qt::ProviderEntryPoint::StudioComposeClaude); now.provider) {
        if (!shown) shown = std::make_shared<AccountInUse>(accountOf(now));
        if (const Status st = shown->still(); !st.ok()) return Error{orch::kContextModelChanged, st.error().message};
    }
    const AccountInUse account = shown ? *shown : AccountInUse();
    const Route r = route(qt::ProviderEntryPoint::StudioComposeClaude, tr("changing a marked part of the song"));
    if (!r.provider) return Error{"ctx.provider_unavailable", r.unavailable.toStdString()};
    const qt::ProviderSettings ps = providerSettings();
    const auto model = oneAtATime(r.provider);
    orch::ContextProviderReply reply;
    reply.requests = 0;
    std::int64_t tokens = 0;
    bool tokensKnown = true;
    const int n = r.oneRequest ? 1 : std::clamp(call.count, 1, 8);  // MG-1291: an accepted offer is one request
    reply.planned = n;
    // MG-4740: a lock set since the preview or since the last answer. MG-4844: and AI switched off since then.
    const std::function<Status()> stillAllowed = [self = QPointer<StudioAiConnection>(this), &call, account]() -> Status {
        if (!self) return Status::fail(orch::kContextCancelled, "the window was closed");
        if (Status st = account.still(); !st.ok()) return st;
        if (self->providerSettings().provider == qt::ProviderChoice::Offline)
            return Status::fail(orch::kContextSwitchedOff, "AI was switched off; the rest was not asked for");
        return call.stillAllowed ? call.stillAllowed() : okStatus();
    };
    for (int i = 0; i < n; ++i) {
        mg::ai::StructuredRequest req;
        req.model = r.model.toStdString();
        req.content = call.content;
        req.system = "You are the MidiGenesis " + call.role + " role. The user message is a MidiGenesis context payload (" + call.action +
                     " of one region). Reply with exactly one JSON object of schema " + orch::kRoleResultSchemaId +
                     " that changes only that region; no other text.";
        req.turns.push_back(mg::ai::ChatTurn{"user", call.payload, {}, {}});
        req.outputSchema = orch::roleResultSchema();
        req.maxTokens = std::max(1, ps.limits.maxOutputTokens);
        // MG-4036 send-rights: material: the region's song travels with each request; the provider chain refuses an
        // imported song the person has not confirmed (ContextActionDialog asks first). Never sent.
        if (call.material.imported()) req.material = call.material;
        req.songTracks = call.songTracks;  // MG-611: the chain withholds the track names. Never sent.
        if (auto st = stillAllowed(); !st.ok()) {
            reply.failure = orch::ContextProviderFailure{st.error().code, st.error().message};
            break;
        }
        if (call.waitSource) call.waitSource(waitOf(model));  // MG-4822
        // MG-4443: the transport refuses a request on the window's thread, so each one runs on a worker.
        if (call.onRequest && !call.onRequest(i + 1, n, [model] { model->cancel(); })) {
            reply.failure = orch::ContextProviderFailure{orch::kContextCancelled, "cancelled; this alternative was not asked for"};
            break;
        }
        // MG-4740: again when its turn has come. This function waits for the answer with a live window.
        req.lastCheck = [stillAllowed, closing = std::make_shared<std::atomic<bool>>(false)] {
            return inWindowThread<Status>(closing, stillAllowed, Status::fail(orch::kContextCancelled, "the window was closed"));
        };
        req.keyCheck = account.keyCheck();
        const auto resp = runOffUiThread<mg::ai::StructuredResponse>([&] { return model->send(req); }, QEventLoop::AllEvents);
        // Only a request that left this computer counts: one the budget, consent or policy layer refused before sending
        // was never sent (the same rule as the plan notice of MG-4051).
        if (resp.ok || !mg::ai::failedBeforeSending(resp.failure)) ++reply.requests;
        if (resp.usage.reported) tokens += resp.usage.inputTokens + resp.usage.outputTokens;
        else tokensKnown = false;
        // MG-4048: a failed, cut-off or malformed reply ends the action; the answers handed over before it stay stored,
        // and nothing is sent again.
        if (auto f = contextReplyFailure(resp)) {
            reply.failure = std::move(f);
            break;
        }
        // The chain accepts a reply in a ``` fence (response_isolation.h); it is read the same way here.
        auto j = mg::ai::parseStructuredReply(resp.text, false);
        if (!j.ok() || !j.value().isObject()) {
            reply.failure = orch::ContextProviderFailure{orch::kContextReplyMalformed, "the AI answer was not one role result object", resp.model, resp.text};
            break;
        }
        if (!handOverContextAnswer(call, reply, j.value(), resp.model)) break;  // the song could not be written, or it refused the answer: send nothing more
    }
    if (tokensKnown) reply.tokens = tokens;
    return reply;
}

void StudioAiConnection::bindContextActions(ContextAiActions* actions) {
    actions_ = actions;
    boundTo_ = storedChoiceKey();
    if (!actions_) return;
    // Ruling 620: named from the stored settings only; the connection is built by the press (contextReply -> route()).
    Route r = describe();
    if (chain_ && r.unavailable.isEmpty() && chainRoute_.profileId == r.profileId && chainRoute_.model == r.model) r.mock = chainRoute_.mock;
    QPointer<StudioAiConnection> self(this);
    const auto bindAgain = [self] {  // MG-4844
        if (self && self->actions_) self->bindContextActions(self->actions_);
    };
    // MG-4281: with a chosen account that cannot be used the AI stays offered, so the action itself says why (and works again
    // once the key file is loaded).
    if (!r.unavailable.isEmpty() && (r.kind != mg::ai::ProviderKind::Claude || accountProblem().isEmpty())) {
        actions_->setProviderSeam({}, {}, {}, false, r.unavailable);  // the offline engine is offered; MG-4165: with the reason
        actions_->setRouteWords({}, {}, bindAgain);
        return;
    }
    const ModelManager* accounts = window_ ? window_->models() : nullptr;
    const auto shown = std::make_shared<AccountInUse>(r.kind == mg::ai::ProviderKind::Claude && accounts ? accounts->accountNamedOnly() : AccountInUse());
    actions_->setProviderSeam(
        [self, shown](const orch::ContextProviderCall& c) -> Result<orch::ContextProviderReply> {
            if (!self) return Error{"ctx.provider_unavailable", "the studio window is closing"};
            return self->contextReply(c, shown);
        },
        r.profileId, r.model, r.mock);  // MG-4048: the profile id the request validation accepts (was the consent name)
    // Ruling 317: these actions use the stored connection also when Claude Code is chosen for the AI verbs (MG-4926).
    const auto mockNow = [self, profileId = r.profileId, model = r.model, mock = r.mock] {  // ruling 620: known once the press built it
        if (!self) return mock;
        const auto built = [&] { return self->chain_ && self->chainRoute_.profileId == profileId && self->chainRoute_.model == model; };
        if (!built()) (void)self->peek(qt::ProviderEntryPoint::StudioComposeClaude);  // asked by a press only
        return built() ? self->chainRoute_.mock : mock;
    };
    actions_->setRouteWords(goesTo(r), chosenVerbRoute() == "cli" ? tr("Claude Code isn't used for this action.") : QString(), bindAgain, shown,
                            mockNow);
}

QString recipientWords(bool claude, const QString& address, const QString& model, bool mayCharge) {
    if (claude) return StudioAiConnection::tr("Claude API, %1 (paid)").arg(model);
    const QString words = qt::endpointIsLoopback(address) ? StudioAiConnection::tr("LM Studio on this computer, %1").arg(model)
                                                          : StudioAiConnection::tr("%1, %2").arg(QUrl(address).host(), model);
    return mayCharge ? StudioAiConnection::tr("%1 (may be charged)").arg(words) : words;
}

QString StudioAiConnection::whoGets(const Route& r) const {
    const QString endpoint = providerSettings().localEndpoint;
    const bool claude = r.kind == mg::ai::ProviderKind::Claude;
    // Ruling 620: a route named from the settings has no provider; a Claude or another computer's server may charge.
    const bool charges = r.provider ? mg::ai::mayCharge(*r.provider) : !r.mock && (claude || !qt::endpointIsLoopback(endpoint));
    return recipientWords(claude, endpoint, r.model, charges);
}

QString StudioAiConnection::goesTo(const Route& r) const { return tr("Goes to: %1").arg(whoGets(r)); }

AccountInUse StudioAiConnection::accountOf(const Route& r) const {
    const ModelManager* accounts = window_ ? window_->models() : nullptr;
    return r.kind == mg::ai::ProviderKind::Claude && accounts ? accounts->accountInUse() : AccountInUse();
}

StudioAiConnection::Route StudioAiConnection::describe() const {
    Route r;
    const qt::ProviderSettings ps = providerSettings();
    if (ps.provider == qt::ProviderChoice::Offline) {
        r.unavailable = tr("no AI model is connected; choose Compose with AI on the start screen or File > Connect AI... to connect one");
        return r;
    }
    r.kind = ps.provider == qt::ProviderChoice::Claude ? mg::ai::ProviderKind::Claude : mg::ai::ProviderKind::LocalCompatible;
    r.model = r.kind == mg::ai::ProviderKind::Claude ? ps.claudeModel : ps.localModel;
    r.profile = qt::consentRequestFor(ps).providerName;
    if (auto id = qt::profileFromSettings(ps); id.ok()) r.profileId = QString::fromStdString(id.value().id);
    const ModelManager* accounts = window_ ? window_->models() : nullptr;
    if (!window_) r.unavailable = tr("the studio window is closing");
    else if (!qt::validateModelId(r.model).ok()) r.unavailable = tr("no model is selected for %1").arg(kindLabel(r.kind));
    else if (const QString held = qt::savedModelHold(ps); !held.isEmpty()) r.unavailable = held;
    else if (r.kind == mg::ai::ProviderKind::Claude && accounts) {
        r.unavailable = accounts->claudeGateReason();  // the settings only
        if (r.unavailable.isEmpty() && !accounts->credentialManagerChosen()) r.unavailable = accountProblem();  // the key file, in memory
    } else if (r.kind != mg::ai::ProviderKind::Claude) {
        const qt::NetworkSettings net = qt::loadNetworkSettings(*openSettings(settingsFile_));
        if (net.mode == qt::NetworkMode::Offline)
            r.unavailable = net.modeLost ? qt::networkModeLostText() : tr("networking is off (offline mode); choose Local only in the Models panel");
    }
    return r;
}

AiSongFlow::NamedAi StudioAiConnection::namedNow() {
    const Route r = describe();  // ruling 620: nothing is built or looked up to name it
    if (!r.unavailable.isEmpty()) return {QString(), QString(), r.unavailable, {}};
    const ModelManager* accounts = window_ ? window_->models() : nullptr;
    // Ruling 639: the last press found no usable key. The page says so before anything runs offline; the next press looks again.
    if (r.kind == mg::ai::ProviderKind::Claude && accounts && accounts->credentialManagerChosen() && noKey_ &&
        noKey_->changes == qt::keyChanges(QString::fromLatin1(qt::kClaudeCredentialTarget)))
        return {QString(), QString(), noKey_->why, {}};
    return {r.profileId + QLatin1Char('|') + r.model, goesTo(r), {}, whoGets(r),
            r.kind == mg::ai::ProviderKind::Claude && accounts ? accounts->accountNamedOnly() : AccountInUse()};
}

QString StudioAiConnection::storedChoiceKey() const {
    const qt::ProviderSettings ps = providerSettings();
    const bool claude = ps.provider == qt::ProviderChoice::Claude;
    return QStringLiteral("%1|%2|%3").arg(int(ps.provider)).arg(claude ? ps.claudeModel : ps.localModel, claude ? ps.claudeEndpoint : ps.localEndpoint);
}

AiConnectionWiring::Checker StudioAiConnection::claudeChecker() const {
    auto store = store_;
    auto file = settingsFile_;
    auto factory = modelsFactory_;
    auto accepted = claudeAccepted_;
    // MG-4286: the chosen account, asked for on the window's thread; the check runs on a worker.
    const ModelManager* accounts = window_ ? window_->models() : nullptr;
    const bool storedKey = !accounts || accounts->credentialManagerChosen();
    std::string problem = accountProblem().toStdString();
    if (problem.empty()) problem = "the chosen Claude account changed during the check; nothing was sent and no other key was used";
    const qt::CredentialSource fileKey = accounts ? accounts->chosenAccountKey({}) : qt::CredentialSource{};
    return [store, file, factory, accepted, storedKey, problem, fileKey]() -> AiConnectionWiring::CheckResult {
        AiConnectionWiring::CheckResult r;
        if (!accepted->load()) {
            r.failure = mg::ai::makeFailure(mg::ai::FailureKind::PolicyRefused, "offer.not_accepted", "Claude was not chosen in this session; nothing was sent");
            return r;
        }
        const std::optional<QString> account = storedKey ? std::nullopt : fileKey();
        if (!storedKey && !account) {
            r.failure = mg::ai::makeFailure(mg::ai::FailureKind::CredentialMissing, mg::ai::kAccountUnusableCode, problem);
            return r;
        }
        const Result<QString> key =
            account ? Result<QString>(*account) : qt::readClaudeKey(*store, QString::fromLatin1(qt::kClaudeCredentialTarget));
        if (!key.ok()) {
            const bool none = key.error().code == "cred.none", unread = qt::keyErrorIsItsOwnSentence(key.error().code);  // MG-4855, MG-1302
            r.failure = mg::ai::makeFailure(mg::ai::FailureKind::CredentialMissing, mg::ai::kAccountUnusableCode,
                                            (none ? "no Claude key is stored" : unread ? key.error().message : "the stored value is not a usable Claude key: " + key.error().message) +
                                                "; nothing was sent and no other key was used");
            return r;
        }
        auto s = openSettings(file);
        const qt::ProviderSettings ps = qt::loadProviderSettings(*s);
        auto port = factory ? factory() : keyCheckPort(file);
        const auto v = checkKey(port, key.value().toStdString());
        if (!v.ok && v.error.kind != mg::ai::ConnectErrorKind::NoOpus) {
            r.failure = failureFromConnect(v.error);
            return r;
        }
        {   // MG-2576: the newer list of the key replaces the kept one, unless a connect changed the settings meanwhile.
            auto now = openSettings(file);
            const qt::ProviderSettings fresh = qt::loadProviderSettings(*now);
            if (fresh.provider == qt::ProviderChoice::Claude && fresh.claudeModel == ps.claudeModel &&
                mg::ai::keptModelsToJson(fresh.claudeKeptModels).dump() == mg::ai::keptModelsToJson(ps.claudeKeptModels).dump())
                qt::saveKeptModelList(*now, v.models);
        }
        for (const auto& m : v.models)
            if (QString::fromStdString(m.id) == ps.claudeModel) {
                r.ok = true;
                r.model = m.id;
                return r;
            }
        r.failure = mg::ai::makeFailure(mg::ai::FailureKind::NotFound, "status.model_not_listed", "the connected Claude model is not in the key's model list");
        return r;
    };
}

qt::KeyTester StudioAiConnection::keyTester() const {
    auto factory = modelsFactory_;
    return [factory, file = settingsFile_](const QString& key) -> qt::KeyTestResult {
        qt::KeyTestResult r;
        auto port = factory ? factory() : keyCheckPort(file);
        const std::string k = key.toStdString();
        const auto v = checkKey(port, k);
        using K = mg::ai::ConnectErrorKind;
        if (v.ok || v.error.kind == K::NoOpus) {
            r.ok = true;
            r.code = QStringLiteral("key.valid");
            r.message = v.ok ? QObject::tr("The key works with Claude; the newest Opus it can use is %1.").arg(QString::fromStdString(v.selection.model.displayName))
                             : QObject::tr("The key works with Claude, but it can use no Opus model.");
            return r;
        }
        r.code = (v.error.kind == K::InvalidKey || v.error.kind == K::NoAccess || v.error.kind == K::NoModels || v.error.kind == K::KeyFormat) ? QStringLiteral("key.invalid")
                                                                                                                 : QStringLiteral("key.unreachable");
        r.message = QString::fromStdString(mg::ai::redactKey(v.error.message, k));
        r.httpStatus = v.error.httpStatus;  // MG-1367: for the record of the key check
        return r;
    };
}

QString StudioAiConnection::storedNetworkKey() const {
    auto s = openSettings(settingsFile_);
    return networkSettingsKey(qt::loadNetworkSettings(*s));
}

void StudioAiConnection::networkSettingsChanged() {
    const QString now = storedNetworkKey();
    bool stale = false;
    // A request still running on the compose chain built with other network settings is cancelled: what arrived is kept by its
    // caller, and nothing is resent (MG-585).
    if (chain_ && chainNetKey_ != now) {
        chain_->cancel();
        stale = true;
    }
    if (verbChain_ && verbChainNetKey_ != now) stale = true;
    // MG-4105, MG-4106: other network settings, or another model or output limit chosen in the Models panel: a preview or
    // Proof E run still holding the session can never send through it again.
    if (verbApiRoute_ && !verbApiSessionCurrent(verbApiNetKey_, verbApiLimitsKey_, now, storedVerbApiLimitsKey())) stale = true;
    if (stale) {
        configurationChanged();
        return;
    }
    stopForbiddenVerbApiSends();  // no kept session is old, but one that was left before may still be sending
    if (boundTo_ != storedChoiceKey()) {  // MG-4844: another AI, model or address, or none
        bindContextActions(actions_);
        refreshNames();
    }
}

void StudioAiConnection::refreshNames() {
    if (!window_) return;
    for (AiSongFlowPanel* page : window_->findChildren<AiSongFlowPanel*>()) page->showConnection();
    for (AiVerbPanel* panel : window_->findChildren<AiVerbPanel*>()) panel->proofE()->showConnection();
}

void StudioAiConnection::showPanelLimit(bool reached) {
    MainWindow* w = window_.data();
    if (auto* wiring = w ? w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly) : nullptr)
        wiring->panelLimitReached(reached);
}

void StudioAiConnection::leaveVerbApiRoute() {
    if (!verbApiRoute_) return;
    showPanelLimit(false);  // MG-4866: another limit, price, model, connection or song: the last refusal says nothing about the next request
    verbApiRoute_->refuseNewSends();
    leftVerbApiRoutes_.push_back({verbApiRoute_, verbApiEndpoint_});
    verbApiRoute_.reset();
}

void StudioAiConnection::stopForbiddenVerbApiSends() {
    std::erase_if(leftVerbApiRoutes_, [](const LeftSession& l) { return l.route.expired(); });
    if (leftVerbApiRoutes_.empty()) return;
    auto s = openSettings(settingsFile_);
    const qt::NetworkSettings net = qt::loadNetworkSettings(*s);
    const bool offline = providerSettings().provider == qt::ProviderChoice::Offline;
    for (const LeftSession& l : leftVerbApiRoutes_)
        if (offline || !qt::evaluateEndpoint(l.endpoint, net).allowed)
            if (const auto route = l.route.lock())  // MG-4260: the panel names the setting, never "Cancelled"
                route->retire(offline || net.mode == qt::NetworkMode::Offline
                                  ? "the AI connection was set to Offline"
                                  : net.mode == qt::NetworkMode::LocalOnly
                                        ? "the network was set to Local only"
                                        : "the network settings no longer allow this host (it was taken off the list)");
}

void StudioAiConnection::tellSendsAboutNewSettings() const {
    if (!window_) return;
    for (AiVerbPanel* panel : window_->findChildren<AiVerbPanel*>()) panel->settingsChanged();
}

bool StudioAiConnection::retireStaleVerbApiRoute() {
    if (!verbApiRoute_) return false;
    const bool settings = !verbApiSettingsCurrent();
    const bool held = qt::savedModelRefusal(providerSettings()).has_value();  // MG-2576: the next Prepare names the retired model
    if (!settings && !held && verbApiSongKey_ == openSongKey()) return false;  // MG-4260 FR-022: its calls go to the record of the song of then
    leaveVerbApiRoute();
    stopForbiddenVerbApiSends();
    if (settings) tellSendsAboutNewSettings();
    return true;
}

void StudioAiConnection::verbApiLimitsChanged() {
    if (retireStaleVerbApiRoute()) emit connectionChanged();
}

void StudioAiConnection::consentWithdrawn() {
    // MG-1302: without the permission to contact Claude the key of this session is forgotten, also while a local model is the chosen one.
    if (auto claude = providerSettings(); window_ && store_->sessionKey()) {
        claude.provider = qt::ProviderChoice::Claude;
        if (window_->consentStore().grantFor(qt::consentRequestFor(claude)) == qt::ConsentScope::None) (void)store_->sessionKey()->forget();
    }
    chain_.reset();
    chainKey_.clear();
    chainRoute_ = {};
    verbChain_.reset();
    verbChainKey_.clear();
    verbChainRoute_ = {};
    // The AI verbs' sessions, also those left before: a running request ends and names the reason, a preview sends nothing.
    leaveVerbApiRoute();
    for (const LeftSession& l : leftVerbApiRoutes_)
        if (const auto route = l.route.lock()) route->retire("the consent was withdrawn");
    leftVerbApiRoutes_.clear();
    verbApiProblem_.clear();
    emit connectionChanged();
}

void StudioAiConnection::configurationChanged() {
    chain_.reset();
    chainKey_.clear();
    chainRoute_ = {};
    // MG-3655: a new configuration is a new API route session (a stopped route starts again only from here).
    verbChain_.reset();
    verbChainKey_.clear();
    verbChainRoute_ = {};
    // MG-4106: a preview still holding the old session can never send through it (the next click builds a new one).
    leaveVerbApiRoute();
    stopForbiddenVerbApiSends();
    tellSendsAboutNewSettings();
    verbApiProblem_.clear();
    if (MainWindow* w = window_.data())
        if (ModelManager* m = w->models()) m->reloadProviderSettings();  // the Models panel shows what was connected
    if (actions_) bindContextActions(actions_);
    refreshNames();
    emit connectionChanged();
}

// ---------------------------------------------------------------------------------------------------------------------

LocalModelOfferDialog::LocalModelOfferDialog(const qt::LocalModelOffer& offer, StudioAiConnection::LocalOfferMode mode, QWidget* parent)
    : QDialog(parent) {
    setObjectName(QStringLiteral("localModelOfferDialog"));
    setWindowTitle(tr("Local model found"));
    setAccessibleName(tr("Local model found"));
    auto* lay = new QVBoxLayout(this);
    const QString name = offer.model.displayName.isEmpty() ? offer.model.id : offer.model.displayName;
    text_ = new QLabel(tr("%1 is running on this computer (context %2 tokens, output limit %3 per request). Use it for AI composing? "
                          "Your prompts and the musical context stay on this computer.")
                           .arg(name,
                                offer.params.contextTokens > 0 ? QString::number(offer.params.contextTokens) : tr("unknown"))
                           .arg(offer.params.maxOutputTokens),
                       this);
    text_->setObjectName(QStringLiteral("localModelOfferText"));
    text_->setWordWrap(true);
    lay->addWidget(text_);
    using Mode = StudioAiConnection::LocalOfferMode;
    const bool ask = mode == Mode::AskWhich || mode == Mode::AskWhichUnknown;
    if (mode != Mode::Unchanged) {  // MG-4279: never a surprise: what the answer does to the network mode, before it is given
        auto* note = new QLabel(
            ask ? (mode == Mode::AskWhich ? tr("You have turned on Claude Code, which sends to Anthropic. Which one do you want?")
                                          : tr("You may have turned on Claude Code, which sends to Anthropic: its settings file can't be read. Which one "
                                               "do you want?")) +
                      QStringLiteral("\n\n") +
                  tr("The local model only: this sets the network mode to \"Local only\", and Claude Code is not used until you allow it "
                     "(choose Approved remote in Models > Network mode). A song or request that Claude Code is running then ends; it "
                     "may be charged and is not sent again.\n\n"
                     "The local model and Claude Code: this sets the network mode to \"Approved remote\". Claude Code and the online "
                     "providers on your list may then be used.")
                : tr("Using it sets the network mode to \"Local only\": only models on this computer or on an approved local server are "
                     "used, and Claude Code is not used until you allow it (choose Approved remote in Models > Network mode).") +
                      (mode == Mode::EndsClaudeCode
                           ? QStringLiteral("\n\n") + tr("Claude Code is turned off, but a song or request that it was given is still running. It then "
                                                         "ends; it may be charged and is not sent again.")
                           : QString()),
            this);
        note->setObjectName(QStringLiteral("localModelOfferMode"));
        note->setTextFormat(Qt::PlainText);
        note->setWordWrap(true);
        lay->addWidget(note);
    }
    auto* row = new QHBoxLayout();
    use_ = new QPushButton(ask ? tr("%1 only").arg(offer.label) : offer.label, this);
    use_->setObjectName(QStringLiteral("localModelOfferUse"));
    use_->setAccessibleName(use_->text());
    if (ask) {
        both_ = new QPushButton(tr("%1 and Claude Code").arg(offer.label), this);
        both_->setObjectName(QStringLiteral("localModelOfferBoth"));
        both_->setAccessibleName(both_->text());
        both_->setAutoDefault(false);
        connect(both_, &QPushButton::clicked, this, [this] {
            choice_ = Choice::UseLocalAndClaudeCode;
            accept();
        });
    }
    claude_ = new QPushButton(tr("Connect &Claude instead"), this);
    claude_->setObjectName(QStringLiteral("localModelOfferClaude"));
    claude_->setAccessibleName(tr("Connect Claude instead"));
    claude_->setAutoDefault(false);
    cancel_ = new QPushButton(tr("Cancel"), this);
    cancel_->setObjectName(QStringLiteral("localModelOfferCancel"));
    cancel_->setAccessibleName(tr("Cancel"));
    cancel_->setAutoDefault(false);
    row->addStretch();
    row->addWidget(cancel_);
    row->addWidget(claude_);
    use_->setAutoDefault(false);
    cancel_->setDefault(true);  // MG-4864 (ruling 299): Enter never agrees to a model or to a change of the network mode
    if (ask) {  // the two answers, one below the other, above Cancel
        lay->addWidget(use_);
        lay->addWidget(both_);
        setTabOrder(use_, both_);
        setTabOrder(both_, claude_);
    } else {
        row->addWidget(use_);
        setTabOrder(use_, claude_);
    }
    lay->addLayout(row);
    setTabOrder(claude_, cancel_);
    connect(use_, &QPushButton::clicked, this, [this] {
        choice_ = Choice::UseLocal;
        accept();
    });
    connect(claude_, &QPushButton::clicked, this, [this] {
        choice_ = Choice::Claude;
        accept();
    });
    connect(cancel_, &QPushButton::clicked, this, &QDialog::reject);
    exposeLabelTextTree(this);
    cancel_->setFocus(Qt::OtherFocusReason);
}

// ---------------------------------------------------------------------------------------------------------------------

namespace {

class StudioConnectionFlow final : public QObject, public AiConnectionFlow {
public:
    explicit StudioConnectionFlow(StudioAiConnection* c) : c_(c) {}
    QString name() const override { return QStringLiteral("studio"); }
    bool running() const override { return done_ != nullptr; }

    void start(QWidget* parent, mg::ai::OnlineOfferPolicy& policy, std::function<void(const ConnectionOutcome&)> done) override {
        if (done_ || !c_) {  // one connection at a time; a second start reports Cancelled at once
            ConnectionOutcome o;
            o.kind = c_ ? ConnectionOutcome::Kind::Cancelled : ConnectionOutcome::Kind::Failed;
            o.reason = mg::ai::FallbackReason::NotConfigured;
            if (done) done(o);
            return;
        }
        done_ = std::move(done);
        parent_ = parent;
        policy_ = &policy;
        attempted_ = false;
        lastError_ = {};
        // MG-828 (R6-252): the session as it was before this journey; Cancel returns to it (RP-178 F1-02).
        before_ = policy.snapshot();
        claudeBefore_ = c_->contactAllowedForClaude();
        // MG-2576 (T014): nothing goes out, not even to 127.0.0.1, before the person allows the look; No goes on to Claude.
        c_->askLocalLook(parent, [self = QPointer<StudioConnectionFlow>(this)](bool allowed) {
            if (!self || !self->done_ || !self->c_) return;
            if (allowed) {
                self->look();
                return;
            }
            (void)self->c_->planConnectFlow(std::nullopt);
            self->openClaude();
        });
    }

private:
    void look() {
        // MG-585: the person allowed it; accept a model on this computer before anything is contacted. Probing the loopback
        // server is only allowed now (MG-589 ai_accepted).
        (void)policy_->accept(localSearchTarget());
        if (!detector_) {
            detector_ = new qt::LocalDetectService(this, c_->detectRunner());
            connect(detector_, &qt::LocalDetectService::finished, this, [this](const qt::LocalDetectResult& r) { onDetected(r); });
        }
        qt::LocalDetectOptions options = c_->detectOptions(qt::ProbeTrigger::AiAccepted);
        options.consent = [] { return true; };  // the answer just given, also under "Ask before contacting model servers"
        if (!detector_->start(options) && !detector_->running() && done_ && !detector_->last()) {
            (void)c_->planConnectFlow(std::nullopt);  // MG-2576: consent statement, connect
            openClaude();
        }
    }

    void onDetected(const qt::LocalDetectResult& r) {
        if (!done_ || !c_) return;
        // MG-2576 (T012): the steps come from connectFlowSteps for the entry the person used; a found model is offered only
        // when its server is on this computer (loopback host).
        std::optional<mg::ai::DetectedLocal> found;
        if (r.state == qt::DetectState::Found && r.offer)
            found = mg::ai::DetectedLocal{QUrl(r.offer->model.baseUrl).host().toStdString(), r.offer->model.id.toStdString()};
        const mg::ai::ConnectFlow plan = c_->planConnectFlow(found);
        if (plan.localOffer) showOffer(*r.offer);
        else if (found) openClaude();
        else openClaude(qt::detectStateText(r.state));  // MG-828: say why no local model was offered (RP-178 F1-01)
    }

    void showOffer(const qt::LocalModelOffer& offer) {
        const auto mode = c_->localOfferMode();
        auto* d = new LocalModelOfferDialog(offer, mode, parent_);
        d->setAttribute(Qt::WA_DeleteOnClose);
        connect(d, &QDialog::finished, this, [this, d, offer, mode](int) {
            switch (d->choice()) {
                case LocalModelOfferDialog::Choice::UseLocal: useLocal(offer, mode, qt::NetworkMode::LocalOnly); break;
                case LocalModelOfferDialog::Choice::UseLocalAndClaudeCode: useLocal(offer, mode, qt::NetworkMode::ApprovedRemote); break;
                case LocalModelOfferDialog::Choice::Claude: openClaude(); break;
                case LocalModelOfferDialog::Choice::None: cancelled(); break;
            }
        });
        d->open();
    }

    // `asked`: what the question said about the network mode; `agreed`: the mode of the answer.
    void useLocal(const qt::LocalModelOffer& offer, StudioAiConnection::LocalOfferMode asked, qt::NetworkMode agreed) {
        if (!done_ || !c_) return;
        // MG-4279: it changed while the question was open (Claude Code turned on, another window's mode, a next song of a
        // batch started): the answer was given to other words, so the person is asked again. A song that has ended by itself
        // meanwhile takes nothing from the answer.
        using Mode = StudioAiConnection::LocalOfferMode;
        const Mode now = c_->localOfferMode();
        if (now != asked && !(asked == Mode::EndsClaudeCode && now == Mode::SetsLocalOnly)) {
            showOffer(offer);
            return;
        }
        auto stored = c_->useLocalOffer(offer, asked == StudioAiConnection::LocalOfferMode::Unchanged ? std::nullopt : std::optional(agreed));
        if (!stored.ok()) {
            failed(mg::ai::FallbackReason::ConnectionFailed);
            return;
        }
        const qt::ProviderSettings ps = stored.value();
        const mg::ai::ProviderTarget t = targetForSettings(ps);
        (void)policy_->accept(t);  // the person chose this model (still on this computer)
        mg::ai::ConsentPolicy cp;
        cp.loopback = ps.loopbackConsent;
        ConnectionOutcome o;
        o.kind = ConnectionOutcome::Kind::Connected;
        o.target = t;
        o.consentRecorded = !mg::ai::consentRequired(t.kind, t.remote, cp) ||
                            (c_->window() && c_->window()->consentStore().grantFor(qt::consentRequestFor(ps)) != qt::ConsentScope::None);
        showConnected(t.kind, ps.localModel);
        finish(o);
    }

    void openClaude(const QString& localNote = {}) {
        if (!done_ || !c_) return;
        qt::ProviderSettings claude;
        claude.provider = qt::ProviderChoice::Claude;
        const mg::ai::ProviderTarget t = targetForSettings(claude);
        (void)policy_->accept(t);  // the person chose Claude: its consent is the Connect press in the dialog
        c_->noteClaudeAccepted();
        dialog_ = c_->createConnectDialog(parent_);
        if (!localNote.isEmpty()) dialog_->showLocalDetection(localNote);
        connect(dialog_, &ConnectClaudeDialog::openAiSettingsRequested, this, [this] { leaveDialog(Leave::AiSettings); });
        connect(dialog_, &ConnectClaudeDialog::composeOfflineRequested, this, [this] { leaveDialog(Leave::Offline); });
        connect(dialog_, &ConnectClaudeDialog::connected, this, [this](const QString& modelId, const QString&) { onClaudeConnected(modelId); });
        connect(dialog_, &ConnectClaudeDialog::attemptFinished, this, [this](bool ok) {
            if (ok || !dialog_) return;
            attempted_ = true;
            lastError_ = dialog_->lastResult().error;
            if (unreachable(lastError_.kind)) {
                // Claude could not be reached: announce and continue offline (the start screen offers it); the key was
                // not stored. The dialog closes; the same check is never resent automatically.
                // Close first (without its own Cancelled outcome) so the window behind gets the keyboard back.
                if (dialog_) {
                    disconnect(dialog_, &QDialog::finished, this, nullptr);
                    dialog_->close();
                }
                if (parent_) parent_->activateWindow();
                failed(mg::ai::FallbackReason::ConnectionFailed);
            }
        });
        connect(dialog_, &QDialog::finished, this, [this](int) {
            if (!done_) return;
            using K = mg::ai::ConnectErrorKind;
            const bool refused = attempted_ && (lastError_.kind == K::InvalidKey || lastError_.kind == K::NoAccess || lastError_.kind == K::NoModels || lastError_.kind == K::NoOpus);
            if (refused) failed(mg::ai::FallbackReason::ProviderRefused);
            else cancelled();
        });
        dialog_->open();
    }

    void onClaudeConnected(const QString& modelId) {
        if (!done_) return;
        const qt::ProviderSettings ps = c_->providerSettings();
        const mg::ai::ProviderTarget t = targetForSettings(ps);
        (void)policy_->accept(t);
        ConnectionOutcome o;
        o.kind = ConnectionOutcome::Kind::Connected;
        o.target = t;
        o.consentRecorded = true;  // recorded by the connect (MG-171 store)
        o.isMock = dialog_ && dialog_->lastResult().mockTransport;
        showConnected(t.kind, modelId);
        if (dialog_) {
            disconnect(dialog_, &QDialog::finished, this, nullptr);
            dialog_->accept();
        }
        if (parent_) parent_->activateWindow();
        finish(o);
    }

    void showConnected(mg::ai::ProviderKind kind, const QString& model) {
        if (!c_ || !c_->window()) return;
        if (auto* wiring = c_->window()->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly))
            if (auto* ind = wiring->indicator()) {
                ind->onConnectRequested(static_cast<int>(kind), kindLabel(kind), model);
                ind->onConnected(model);  // the model list (Claude) or the loopback server (local) answered
            }
    }

    // MG-828: the person left the journey before anything connected: the session returns to its state before the
    // journey (no announcement) and the journey's Claude acceptance is taken back.
    void withdraw() {
        if (policy_) (void)policy_->withdraw(before_);  // refused (unchanged) once something connected or fell back
        if (c_ && !claudeBefore_) c_->withdrawClaudeAccepted();
    }
    void cancelled(bool offlineChosen = false) {
        if (!done_) return;
        withdraw();
        ConnectionOutcome o;
        o.kind = ConnectionOutcome::Kind::Cancelled;
        o.offlineChosen = offlineChosen;
        finish(o);
    }
    enum class Leave { AiSettings, Offline };
    void leaveDialog(Leave how) {
        if (!done_) return;
        if (dialog_) {
            disconnect(dialog_, &QDialog::finished, this, nullptr);  // no second (Cancelled) outcome from the close
            dialog_->close();
        }
        if (parent_) parent_->activateWindow();
        QPointer<StudioAiConnection> conn(c_);
        cancelled(how == Leave::Offline);
        if (how == Leave::AiSettings && conn && conn->window())
            if (auto* wiring = conn->window()->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly))
                (void)wiring->openAiSettings();  // the person asked to fix the local model there (MG-589 settings probe)
    }
    void failed(mg::ai::FallbackReason reason) {
        ConnectionOutcome o;
        o.kind = ConnectionOutcome::Kind::Failed;
        o.reason = reason;
        finish(o);
    }
    void finish(const ConnectionOutcome& o) {
        if (!done_) return;
        auto d = std::move(done_);
        done_ = nullptr;
        d(o);  // exactly once
    }

    QPointer<StudioAiConnection> c_;
    std::function<void(const ConnectionOutcome&)> done_;
    QPointer<QWidget> parent_;
    mg::ai::OnlineOfferPolicy* policy_ = nullptr;
    qt::LocalDetectService* detector_ = nullptr;
    QPointer<ConnectClaudeDialog> dialog_;
    bool attempted_ = false;
    mg::ai::ConnectError lastError_;
    mg::ai::OfferSnapshot before_;
    bool claudeBefore_ = false;
};

}  // namespace

std::unique_ptr<AiConnectionFlow> makeStudioConnectionFlow(StudioAiConnection* connection) {
    if (!connection) return makeUnavailableConnectionFlow();
    return std::make_unique<StudioConnectionFlow>(connection);
}

QString networkSettingsKey(const qt::NetworkSettings& n) {
    QStringList parts{qt::networkModeName(n.mode)};
    for (const auto& e : n.allowlist) parts << QStringLiteral("a:%1:%2").arg(e.host).arg(e.port);
    for (const auto& p : n.localProfiles) parts << QStringLiteral("l:%1:%2").arg(p.host).arg(p.port);
    return parts.join(QLatin1Char(','));
}

StudioAiConnection* findStudioAiConnection(QObject* window) {
    return window ? window->findChild<StudioAiConnection*>(QStringLiteral("studioAiConnection"), Qt::FindDirectChildrenOnly) : nullptr;
}

StudioAiConnection* installStudioAiConnection(MainWindow* window, mg::ai::OnlineOfferPolicy* policy, const QString& settingsFile,
                                              std::shared_ptr<qt::CredentialStore> store, StudioAiConnection::ConsentAsk ask) {
    if (!window) return nullptr;
    if (auto* existing = findStudioAiConnection(window)) return existing;
    auto* c = new StudioAiConnection(window, policy, settingsFile, std::move(store), std::move(ask));
    // MG-2576 (T010): a saved Claude model that the kept list marks retired is announced when the studio opens; nothing is sent.
    QTimer::singleShot(0, c, [c] { c->askSavedModelOnReopen(); });
    c->installVerbApiRoute();  // MG-3655: the "api" verb route while the Claude API is the chosen AI
    // MG-590 Retry for Claude and MG-591 Test key / Detect run the MG-587 key check and the MG-589 detection.
    if (AiConnectionWiring* wiring = installAiConnectionStatus(window, settingsFile)) {
        wiring->setClaudeCheckerSource([self = QPointer<StudioAiConnection>(c)] {
            return self ? self->claudeChecker() : AiConnectionWiring::Checker();
        });
        wiring->setKeyTester(c->keyTester());
        wiring->setCredentialStore(c->credentialStore());
        // MG-4104, MG-4227, MG-4279: Offline or "Local only" chosen in the Models panel ends a Claude Code program that is running, at once. An answer
        // that arrived whole is kept as the send's result; otherwise the send says that it may be charged. Nothing is resent.
        if (ModelManager* m = window->models())
            QObject::connect(m, &ModelManager::providerChanged, wiring, [wiring] {
                if (auto route = wiring->cliRoute()) route->stopForOffline(route->networkHold());  // nothing held back: no stop
            });
        QObject::connect(wiring, &AiConnectionWiring::providerSettingsChanged, c, &StudioAiConnection::configurationChanged);
    }
    // MG-4071: the Models panel's network mode, hosts and LAN servers reach the kept providers.
    if (ModelManager* m = window->models()) QObject::connect(m, &ModelManager::providerChanged, c, &StudioAiConnection::networkSettingsChanged);
    // MG-4106: a cap or price saved in the Provider Studio retires a kept API route session built with the old figures.
    if (ProviderStudio* ps = window->providerStudio()) {
        QObject::connect(ps, &ProviderStudio::prefsChanged, c, &StudioAiConnection::verbApiLimitsChanged);
        // MG-4353: Revoke all means all: the AI verbs and Claude Code too, although that page doesn't know them.
        const auto claudeCode = [w = QPointer<MainWindow>(window)]() -> std::shared_ptr<qt::CliStudioRoute> {
            auto* wiring = w ? w->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly) : nullptr;
            return wiring ? wiring->cliRoute() : nullptr;
        };
        ProviderStudio::OtherWays ways;
        ways.hasConsent = [self = QPointer<StudioAiConnection>(c), claudeCode](const QString& model) {
            if (self && self->verbsHaveConsent(model)) return true;
            const auto route = model.isEmpty() ? claudeCode() : nullptr;
            return route && route->countConsents() > 0;
        };
        ways.obey = [self = QPointer<StudioAiConnection>(c), claudeCode](const QString& model) {
            ProviderStudio::OtherWays::Done done;
            if (self && !self->clearVerbConsents(model).ok()) done.leftovers << QStringLiteral("consent.json");
            if (const auto route = model.isEmpty() ? claudeCode() : nullptr) {
                const auto r = route->obeyWithdrawal();
                done.stopped = r.stopped;
                if (!r.cleared.ok()) done.leftovers << QFileInfo(route->settingsFile()).fileName();
            }
            return done;
        };
        ps->setOtherWays(std::move(ways));
    }
    // MG-594: the contextual AI actions route through this connection (installed before or after the shell).
    if (auto* acts = window->findChild<ContextAiActions*>(QStringLiteral("contextAiActions"))) c->bindContextActions(acts);
    return c;
}

}  // namespace mg::gui

// ---- MG-3655 Claude API verb route ------------------------------------------------------------------------------------

namespace mg::gui {

bool StudioAiConnection::claudeApiChosen() const { return providerSettings().provider == qt::ProviderChoice::Claude; }

std::shared_ptr<mg::ai::apiroute::ApiVerbRoute> StudioAiConnection::verbApiRoute() const {
    if (!accountProblem().isEmpty()) return nullptr;  // MG-4281: a kept session is not handed out either
    // MG-4071, MG-4106: a session built with other network settings or other limits is not handed out (the next click builds a
    // new one).
    return claudeApiChosen() && verbApiRoute_ && verbApiSettingsCurrent() && verbApiSongKey_ == openSongKey() ? verbApiRoute_ : nullptr;
}

QString StudioAiConnection::accountProblem() const {
    MainWindow* w = window_.data();
    return w && w->models() ? w->models()->chosenAccountProblem() : QString();
}

QString verbCliFolder(const QString& settingsFile) {
    const QString base = settingsFile.isEmpty() ? qt::studioAppDataFolder() : QFileInfo(settingsFile).absolutePath();
    return QDir(base).filePath(QStringLiteral("claude-cli"));
}

std::filesystem::path verbApiFolder(const QString& settingsFile) {
    const QString base = settingsFile.isEmpty() ? qt::studioAppDataFolder() : QFileInfo(settingsFile).absolutePath();
    return std::filesystem::path(QDir(base).filePath(QStringLiteral("claude-api")).toStdWString());
}

QString StudioAiConnection::buildVerbApiRoute() {
    if (const QString why = claudeApiChosen() ? accountProblem() : QString(); !why.isEmpty()) return verbApiProblem_ = why;  // MG-4281
    if (!claudeApiChosen()) return verbApiProblem_ = tr("the Claude API is not the chosen AI");
    // MG-4071, MG-4105, MG-4106, MG-4260: a session built with other network settings or limits, or for another open song, is
    // replaced below and never sends again.
    if (verbApiRoute_ && !retireStaleVerbApiRoute()) return QString();
    MainWindow* w = window_.data();
    if (!w) return verbApiProblem_ = tr("the studio window is closing");
    Route r = route(qt::ProviderEntryPoint::StudioVerbApi, tr("an AI verb on the song"));
    if (!r.provider) return verbApiProblem_ = r.unavailable;
    if (auto* chain = dynamic_cast<qt::ProviderChain*>(r.provider.get()))  // MG-4650 (ruling 483): before the route keeps any record
        if (const auto no = chain->readOnlyRefusal()) return verbApiProblem_ = QString::fromStdString(no->message);
    const qt::ProviderSettings ps = providerSettings();
    auto s = openSettings(settingsFile_);
    const qt::StudioProviderPrefs prefs = qt::loadStudioProviderPrefs(*s);
    // MG-4379: the same rule and words as on every other paid way, and not "no cost limit is set".
    if (prefs.limitLost() && !qt::endpointIsLoopback(ps.claudeEndpoint))
        return verbApiProblem_ = QString::fromStdString(mg::ai::limitsUnconfirmedText(qt::lostLimitsText(prefs).toStdString()));
    mg::ai::apiroute::Options o;
    o.model = r.model.toStdString();
    o.keyLabel = "studio";  // what records hold in place of an account's name; the key itself is never written
    o.account = r.account;  // MG-4337: the chosen Claude account (MG-4281), read at each send
    o.sendKey = r.sendKey;
    o.capMicros = prefs.budgetMaxCost > 0 ? static_cast<std::int64_t>(prefs.budgetMaxCost * 1e6) : 0;
    o.maxOutputTokens = ps.limits.maxOutputTokens > 0 ? ps.limits.maxOutputTokens : 8192;
    o.prices = qt::priceTableFor(prefs);
    o.folder = verbApiFolder(settingsFile_);  // MG-4716: the same folder the reopen notice reads
    o.consentStore = mg::ws::resolveConsentStorePath(settingsFile_.toStdString());  // MG-4365: this window's consent place
    if (auto* chain = dynamic_cast<qt::ProviderChain*>(r.provider.get())) o.chainLayers = chain->layers();
    auto made = mg::ai::apiroute::ApiVerbRoute::create(r.provider, std::move(o));
    if (!made.ok()) return verbApiProblem_ = QString::fromStdString(made.error().message);
    verbApiRoute_ = made.value();
    verbApiEndpoint_ = qt::claudeConfigFrom(ps, {}, {}, {}).baseUrl;
    verbApiNetKey_ = storedNetworkKey();
    verbApiSongKey_ = openSongKey();
    verbApiLimitsKey_ = storedVerbApiLimitsKey();
    verbApiProblem_.clear();
    return QString();
}

bool StudioAiConnection::verbsHaveConsent(const QString& model) const {
    const auto n = mg::ai::apiroute::countConsents(verbApiFolder(settingsFile_), mg::ws::resolveConsentStorePath(settingsFile_.toStdString()), model.toStdString());
    return !n || *n > 0;
}

Status StudioAiConnection::clearVerbConsents(const QString& model) const {
    return mg::ai::apiroute::removeConsents(verbApiFolder(settingsFile_), model.toStdString());
}

QString StudioAiConnection::storedVerbApiLimitsKey() const {
    auto s = openSettings(settingsFile_);
    const qt::StudioProviderPrefs p = qt::loadStudioProviderPrefs(*s);
    // MG-4735: the connection inside the session holds the requests and tokens of both pages as well.
    return verbApiLimitsKey(p, providerSettings()) + QStringLiteral("|%1|%2|").arg(p.budgetMaxRequests).arg(p.budgetMaxTotalTokens) +
           qt::parameterLimitsKey(settingsFile_);
}

bool StudioAiConnection::verbApiSettingsCurrent() const {
    return verbApiSessionCurrent(verbApiNetKey_, verbApiLimitsKey_, storedNetworkKey(), storedVerbApiLimitsKey());
}

QString StudioAiConnection::openSongKey() const {
    MainWindow* w = window_.data();
    StudioDocument* d = w ? w->document() : nullptr;
    if (!d) return {};
    ws::WorkspaceService* song = d->workspaceService();
    if (song && d->workspaceReadOnly())  // MG-4650 (finding 12): never the key of "no song", so a kept session is replaced
        return QStringLiteral("read-only %1 %2").arg(QString::fromStdString(song->info().id.str())).arg(quintptr(song), 0, 16);
    if (!d->workerStoreFactory()) return {};  // none: no record is kept
    return QStringLiteral("%1 %2").arg(QString::fromStdString(song->info().id.str())).arg(quintptr(song), 0, 16);
}

QString verbApiLimitsKey(const qt::StudioProviderPrefs& p, const qt::ProviderSettings& ps) {
    auto num = [](const std::optional<double>& v) { return v ? QString::number(*v, 'g', 17) : QStringLiteral("-"); };
    return QStringLiteral("%1|%2|%3|%4|%5|%6|%7|%8|%9")
        .arg(QString::number(p.budgetMaxCost, 'g', 17), p.priceModel, num(p.inputPerMTok), num(p.outputPerMTok),
             num(p.cacheWritePerMTok), num(p.cacheReadPerMTok), p.currency, p.allowUnpricedBillable ? QStringLiteral("1") : QStringLiteral("0"),
             QString::number(ps.limits.maxOutputTokens)) +
           QLatin1Char('|') + ps.claudeModel + QLatin1Char('|') + p.unconfirmed.join(QLatin1Char('+')) +  // MG-4379: lost limits
           (p.paceFromHeaders ? QStringLiteral("|waits") : QString());                                 // MG-1369
}

bool verbApiSessionCurrent(const QString& builtNet, const QString& builtLimits, const QString& nowNet, const QString& nowLimits) {
    return builtNet == nowNet && builtLimits == nowLimits;
}

void StudioAiConnection::installVerbApiRoute() {
    QPointer<StudioAiConnection> self(this);
    verbApiOwner() = this;
    installApiVerbTransport([self] { return self && self->claudeApiChosen(); },
                            [self]() -> std::shared_ptr<mg::ai::apiroute::ApiVerbRoute> {
                                if (!self) return nullptr;
                                (void)self->retireStaleVerbApiRoute();  // MG-4106: settings written by another writer
                                return self->verbApiRoute();
                            },
                            [self] {
                                if (self) (void)self->buildVerbApiRoute();
                            },
                            [self](const mg::ai::apiroute::Preview& p, const QString& song) {
                                if (self && self->verbApiConsent_) return self->verbApiConsent_(p, song);
                                return askApiConsentBox(p, song);
                            },
                            [self](const std::shared_ptr<mg::ai::apiroute::ApiVerbRoute>& session, bool reached) {  // MG-4866, on the sending thread
                                QMetaObject::invokeMethod(qApp, [self, sent = std::weak_ptr(session), reached] {  // the message keeps no session alive
                                    if (const auto s = sent.lock(); s && self && self->verbApiRoute_ == s) self->showPanelLimit(reached);  // not of a dropped session
                                }, Qt::QueuedConnection);
                            },
                            [file = settingsFile_] { return qt::savedModelRefusal(qt::loadProviderSettings(*openSettings(file))); },
                            [self]() -> std::string { return self ? self->verbApiUnavailable().toStdString() : std::string(); });  // MG-4650 (finding 13)
}

}  // namespace mg::gui
