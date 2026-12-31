// MG-591 AI settings page (see the header).
#include "ai_settings_page.h"
#include "cli_route_settings_panel.h"

#include <algorithm>

#include <QCheckBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "midigenesis/ai/keyfile.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/studio_profile.h"
#include "midigenesis/qt/usersettings.h"

namespace mg::gui {

namespace {
std::unique_ptr<QSettings> openSettings(const QString& file) {
    return qt::openUserSettings(file);
}
QPushButton* button(QWidget* parent, const QString& text, const QString& accessible) {
    auto* b = new QPushButton(text, parent);
    b->setAutoDefault(false);  // MG-5007: Enter never removes a key or connects
    b->setAccessibleName(accessible);
    return b;
}
}  // namespace

AiSettingsPage::AiSettingsPage(AiSettingsDeps deps, QWidget* parent) : QWidget(parent), deps_(std::move(deps)) {
    setObjectName(QStringLiteral("aiSettingsPage"));
    setAccessibleName(tr("AI settings"));
    store_ = deps_.store ? deps_.store : qt::makePlatformCredentialStore();
    account_ = std::make_unique<qt::AiAccountService>(store_);
    detector_ = new qt::LocalDetectService(this, deps_.detectRunner);
    connect(detector_, &qt::LocalDetectService::finished, this, &AiSettingsPage::onDetected);

    auto* column = new QVBoxLayout(this);

    // Claude key.
    auto* claude = new QGroupBox(tr("Claude API key"), this);
    claude->setObjectName(QStringLiteral("aiSettingsClaude"));
    auto* cform = new QVBoxLayout(claude);
    keyState_ = new QLabel(claude);
    keyState_->setObjectName(QStringLiteral("aiKeyState"));
    keyState_->setWordWrap(true);
    key_ = new QLineEdit(claude);
    key_->setObjectName(QStringLiteral("aiKeyInput"));
    key_->setEchoMode(QLineEdit::Password);
    key_->setAccessibleName(tr("New Claude API key"));
    key_->setPlaceholderText(tr("Paste a new key to replace the stored one"));
    auto* keyRow = new QHBoxLayout();
    auto* replace = button(claude, tr("Replace key"), qt::keyStoreWords(tr("Store the pasted key in Windows Credential Manager")));
    replace->setObjectName(QStringLiteral("aiKeyReplace"));
    auto* test = button(claude, tr("Test key"), tr("Check the stored key with Claude"));
    test->setObjectName(QStringLiteral("aiKeyTest"));
    auto* remove = button(claude, tr("Remove key"), qt::keyStoreWords(tr("Delete the stored key from Windows Credential Manager")));
    remove->setObjectName(QStringLiteral("aiKeyRemove"));
    connect(replace, &QPushButton::clicked, this, [this] { replaceKey(key_->text()); });
    connect(test, &QPushButton::clicked, this, [this] { testKey(); });
    connect(remove, &QPushButton::clicked, this, [this] { removeKey(); });
    keyRow->addWidget(replace);
    keyRow->addWidget(test);
    keyRow->addWidget(remove);
    useStored_ = button(claude, tr("Use the stored key"), tr("Confirm that the stored Claude key may be used"));  // MG-1302
    useStored_->setObjectName(QStringLiteral("aiKeyUseStored"));
    connect(useStored_, &QPushButton::clicked, this, [this] { useStoredKey(); });
    stopFile_ = button(claude, tr("Stop using the key file"), tr("Stop using the chosen key file; the file itself is not deleted"));  // MG-4823
    stopFile_->setObjectName(QStringLiteral("aiKeyFileStop"));
    connect(stopFile_, &QPushButton::clicked, this, [this] { stopUsingKeyFile(); });
    keyStatus_ = new QLabel(claude);
    keyStatus_->setObjectName(QStringLiteral("aiKeyStatus"));
    keyStatus_->setWordWrap(true);
    keyStatus_->setFocusPolicy(Qt::TabFocus);
    pinStatus_ = new QLabel(claude);  // MG-4318: a line of its own, so that a message about the key does not replace it
    pinStatus_->setObjectName(QStringLiteral("aiPinnedModelStatus"));
    pinStatus_->setWordWrap(true);
    pinStatus_->setFocusPolicy(Qt::TabFocus);
    pinStatus_->setVisible(false);  // until there is a message
    pin_ = new QLineEdit(claude);
    pin_->setObjectName(QStringLiteral("aiClaudePinnedModel"));
    pin_->setAccessibleName(tr("Pinned Claude model id (empty: the newest Opus available to the key)"));
    pin_->setPlaceholderText(tr("Pin a model id, or leave empty for the newest Opus"));
    connect(pin_, &QLineEdit::editingFinished, this, [this] {
        if (pin_->isModified() || pin_->text().trimmed() != settings_.claudePinnedModel) setPinnedModel(pin_->text());
    });
    if (deps_.connectAi) {  // MG-2576: the same connect flow as File > Connect AI, with that menu item's words
        auto* connectAi = button(claude, tr("Conn&ect AI..."),
                                 tr("Connect Claude with your API key or use a model running on this computer; nothing is sent until you agree"));
        connectAi->setObjectName(QStringLiteral("aiConnectAi"));
        connect(connectAi, &QPushButton::clicked, this, [f = deps_.connectAi] { f(); });
        cform->addWidget(connectAi, 0, Qt::AlignLeft);
    }
    cform->addWidget(keyState_);
    cform->addWidget(key_);
    cform->addLayout(keyRow);
    cform->addWidget(useStored_, 0, Qt::AlignLeft);
    cform->addWidget(stopFile_, 0, Qt::AlignLeft);
    cform->addWidget(pin_);
    cform->addWidget(pinStatus_);
    cform->addWidget(keyStatus_);
    column->addWidget(claude);

    // Local connection.
    auto* local = new QGroupBox(tr("Local model on this computer"), this);
    local->setObjectName(QStringLiteral("aiSettingsLocal"));
    auto* lcol = new QVBoxLayout(local);
    auto* lform = new QFormLayout();
    endpoint_ = new QLineEdit(local);
    endpoint_->setObjectName(QStringLiteral("aiLocalEndpoint"));
    endpoint_->setPlaceholderText(QStringLiteral("http://127.0.0.1:1234/v1"));
    endpoint_->setAccessibleName(tr("Local server address"));
    model_ = new QLineEdit(local);
    model_->setObjectName(QStringLiteral("aiLocalModel"));
    model_->setAccessibleName(tr("Local model id"));
    context_ = new QSpinBox(local);
    context_->setObjectName(QStringLiteral("aiLocalContext"));
    context_->setRange(0, qt::kMaxLocalContextTokens);
    context_->setSpecialValueText(tr("unknown"));
    context_->setAccessibleName(tr("Context length in tokens"));
    connect(context_->findChild<QLineEdit*>(), &QLineEdit::textEdited, this, [this] { contextTyped_ = true; });
    lform->addRow(tr("&Address:"), endpoint_);
    lform->addRow(tr("&Model:"), model_);
    lform->addRow(tr("&Context length:"), context_);
    lcol->addLayout(lform);
    grammarServer_ = new QCheckBox(tr("This server accepts a GBNF &grammar (llama.cpp server)"), local);
    grammarServer_->setObjectName(QStringLiteral("aiLocalGrammarServer"));
    grammarServer_->setAccessibleName(tr("This server accepts a GBNF grammar"));
    grammarServer_->setAccessibleDescription(tr("Tick this only if your server's documentation says so; MidiGenesis does not test it."));
    grammarPlans_ = new QCheckBox(tr("&Constrain plans to the MGL grammar"), local);
    grammarPlans_->setObjectName(QStringLiteral("aiLocalGrammarPlans"));
    grammarPlans_->setAccessibleName(tr("Constrain plans to the MGL grammar"));
    grammarPlans_->setAccessibleDescription(
        tr("The local model can then only write text that follows the MGL grammar. A model that takes no grammar is refused, not used without it."));
    for (auto* box : {grammarServer_, grammarPlans_}) {
        connect(box, &QCheckBox::toggled, this, [this] { setGrammarOptions(grammarServer_->isChecked(), grammarPlans_->isChecked()); });
        lcol->addWidget(box);
    }
    auto* lrow = new QHBoxLayout();
    auto* detect = button(local, tr("Detect"), tr("Look for a running LM Studio on this computer"));
    detect->setObjectName(QStringLiteral("aiLocalDetect"));
    useDetected_ = button(local, tr("Use detected model"), tr("Use the detected local model"));
    useDetected_->setObjectName(QStringLiteral("aiLocalUseDetected"));
    useDetected_->setEnabled(false);
    auto* save = button(local, tr("Save local connection"), tr("Save the local server address, model and context length"));
    save->setObjectName(QStringLiteral("aiLocalSave"));
    auto* lremove = button(local, tr("Remove local connection"), tr("Remove the local connection and its token"));
    lremove->setObjectName(QStringLiteral("aiLocalRemove"));
    connect(detect, &QPushButton::clicked, this, [this] { detectLocalModel(); });
    connect(useDetected_, &QPushButton::clicked, this, [this] { useDetectedModel(); });
    connect(save, &QPushButton::clicked, this, [this] { saveLocalConnection(); });
    connect(lremove, &QPushButton::clicked, this, [this] { removeLocalConnection(); });
    lrow->addWidget(detect);
    lrow->addWidget(useDetected_);
    lrow->addWidget(save);
    lrow->addWidget(lremove);
    lcol->addLayout(lrow);
    localStatus_ = new QLabel(local);
    localStatus_->setObjectName(QStringLiteral("aiLocalStatus"));
    localStatus_->setWordWrap(true);
    localStatus_->setFocusPolicy(Qt::TabFocus);
    lcol->addWidget(localStatus_);
    column->addWidget(local);

    // MG-3588: Claude Code (subscription), only when the window gives the page its route.
    if (deps_.cliRoute) {
        cli_ = new CliRouteSettingsPanel(deps_.cliRoute, {}, this);
        connect(cli_, &CliRouteSettingsPanel::routeChanged, this, &AiSettingsPage::settingsChanged);
        connect(cli_, &CliRouteSettingsPanel::routeChanged, this, &AiSettingsPage::refreshKeyState);  // MG-4823
        column->addWidget(cli_);
    }

    // What is sent and to whom.
    auto* priv = new QGroupBox(tr("What is sent and to whom"), this);
    priv->setObjectName(QStringLiteral("aiSettingsPrivacy"));
    auto* pcol = new QVBoxLayout(priv);
    privacy_ = new QPlainTextEdit(priv);
    privacy_->setObjectName(QStringLiteral("aiPrivacySummary"));
    privacy_->setReadOnly(true);
    privacy_->setAccessibleName(tr("What is sent and to whom"));
    privacy_->setTabChangesFocus(true);
    pcol->addWidget(privacy_);
    // MG-3942: the out-of-date mark and Refresh notice.
    noticeMark_ = new QLabel(priv);
    noticeMark_->setObjectName(QStringLiteral("aiPrivacyStale"));
    noticeMark_->setAccessibleName(tr("Notice status"));
    noticeMark_->setWordWrap(true);
    noticeMark_->setVisible(false);
    pcol->addWidget(noticeMark_);
    refreshNotice_ = new QPushButton(tr("Refresh notice"), priv);
    refreshNotice_->setObjectName(QStringLiteral("aiPrivacyRefresh"));
    refreshNotice_->setAccessibleName(tr("Refresh notice"));
    refreshNotice_->setAccessibleDescription(tr("Read \"What is sent and to whom\" again from the current settings"));
    connect(refreshNotice_, &QPushButton::clicked, this, [this] { refreshPrivacy(); });
    pcol->addWidget(refreshNotice_, 0, Qt::AlignLeft);
    setTabOrder(privacy_, refreshNotice_);
    noticeTimer_ = new QTimer(this);
    noticeTimer_->setObjectName(QStringLiteral("aiPrivacyNoticeTimer"));
    noticeTimer_->setInterval(2000);
    connect(noticeTimer_, &QTimer::timeout, this, [this] { (void)checkNotice(); });
    column->addWidget(priv, 1);

    loadSettings();
    refreshKeyState();
    refreshPrivacy();
}

AiSettingsPage::~AiSettingsPage() {
    if (keyTest_) keyTest_->waitForFinished();  // FR-010: the worker uses the account service
}

void AiSettingsPage::post(const QString& text, bool assertive) {
    if (deps_.post) deps_.post(text, assertive);
}

void AiSettingsPage::loadSettings() {
    settings_ = stored();
    outputLimitRead_ = settings_.limits.maxOutputTokens;
    pin_->setText(settings_.claudePinnedModel);
    showLocalConnection();
}

qt::ProviderSettings AiSettingsPage::stored() const { return qt::loadProviderSettings(*openSettings(deps_.settingsFile)); }

// MG-4318: `now` is what is stored with only this step's change in it. The page then shows it; a field with text that is not
// saved yet keeps the text.
void AiSettingsPage::save(const qt::ProviderSettings& now) {
    {
        auto st = openSettings(deps_.settingsFile);
        qt::saveProviderSettings(*st, now);
        st->sync();
    }
    if (pin_->text().trimmed() == settings_.claudePinnedModel) pin_->setText(now.claudePinnedModel);
    if (!endpoint_->isModified() && endpoint_->text().trimmed() == settings_.localEndpoint) endpoint_->setText(now.localEndpoint);
    if (!model_->isModified() && model_->text().trimmed() == settings_.localModel) model_->setText(now.localModel);
    if (!contextTyped_ && context_->value() == settings_.local.contextTokens) context_->setValue(now.local.contextTokens);
    settings_ = now;
    showGrammarOptions();  // MG-1254: a new server address drops what was said about the old one
    refreshPrivacy();
    emit settingsChanged();
}

void AiSettingsPage::showLocalConnection() {
    endpoint_->setText(settings_.localEndpoint);
    model_->setText(settings_.localModel);
    context_->setValue(settings_.local.contextTokens);
    contextTyped_ = false;
    showGrammarOptions();
}

// MG-4823: the account of a chosen key file is used for every Claude request, and the stored key then never is (MG-4286).
QString AiSettingsPage::keyFileInUse() const {
    const auto now = stored();
    if (now.keyFilePath.isEmpty() || now.selectedAccount == QLatin1String(mg::ai::kCredentialManagerAccount)) return {};
    return QFileInfo(now.keyFilePath).fileName();  // never the full path
}

// MG-4823: what Claude can still use when no key is stored. It says "off" only when nothing is left. The file is not read
// here: accounts loaded earlier stay usable after the file is gone, so a chosen file always counts.
QString AiSettingsPage::claudeWithoutStoredKey() const {
    const QString file = keyFileInUse();
    if (!file.isEmpty()) return tr("Claude can still use the key file you chose: %1.").arg(file);
    if (deps_.cliRoute && deps_.cliRoute->state().chosen) {
        const auto& given = deps_.cliRoute->state().consents;
        const bool agreed = std::any_of(given.begin(), given.end(), [](const auto& c) { return !c.second.withdrawn; });
        return agreed ? tr("The Claude API stays off until you add a key. Claude Code (subscription) can still be used.")
                      : tr("The Claude API stays off until you add a key. Claude Code (subscription) stays available, and asks before the first call.");
    }
    return tr("Claude stays off until you add a key.");
}

void AiSettingsPage::refreshKeyState() {
    const auto state = account_->keyState();
    const QString left = claudeWithoutStoredKey();
    keyState_->setText(state == qt::KeyState::None ? tr("No Claude key is stored. %1").arg(left) : qt::keyStateText(state));
    keyState_->setAccessibleDescription(keyState_->text());
    useStored_->setVisible(state == qt::KeyState::NotConfirmed);
    stopFile_->setVisible(!keyFileInUse().isEmpty());
    const QString now = QStringLiteral("%1|%2").arg(int(state)).arg(left);
    if (!saidAbout_.isEmpty() && saidAbout_ != now) {  // an older message about what Claude can use is no longer true
        saidAbout_.clear();
        keyStatus_->clear();
    }
}

// Shows a message about what Claude can use, until that changes.
void AiSettingsPage::sayAboutKeys(const QString& text) {
    saidAbout_.clear();
    refreshKeyState();
    keyStatus_->setText(text);
    saidAbout_ = QStringLiteral("%1|%2").arg(int(account_->keyState())).arg(claudeWithoutStoredKey());
}

QString AiSettingsPage::keyStatus() const { return keyStatus_->text(); }
QString AiSettingsPage::localStatus() const { return localStatus_->text(); }
QString AiSettingsPage::privacyText() const { return privacy_->toPlainText(); }

QString AiSettingsPage::setPinnedModel(const QString& id) {
    QString text;
    auto now = stored();
    if (id.trimmed().isEmpty()) {
        now.claudePinnedModel.clear();
        save(now);
        text = tr("No model is pinned: Connect picks the newest Opus model available to the key.");
    } else if (auto v = qt::validateModelId(id); v.ok()) {
        now.claudePinnedModel = v.value();
        save(now);
        text = tr("Pinned model %1: Connect uses exactly this model, or stops if the key cannot use it (no other model "
                  "is chosen).").arg(v.value());
    } else {
        text = tr("The pinned model was not changed: %1").arg(QString::fromStdString(v.error().message));
    }
    pin_->setText(settings_.claudePinnedModel);
    pinStatus_->setText(text);
    pinStatus_->setVisible(true);
    post(text, false);
    return text;
}

void AiSettingsPage::showGrammarOptions() {
    const QSignalBlocker server(grammarServer_), plans(grammarPlans_);
    grammarServer_->setChecked(settings_.local.supportsGrammar);
    grammarPlans_->setChecked(settings_.local.constrainPlans);
}

QString AiSettingsPage::setGrammarOptions(bool serverAccepts, bool constrainPlans) {
    auto now = stored();  // MG-4318: only the box that was changed here
    if (serverAccepts != settings_.local.supportsGrammar) now.local.supportsGrammar = serverAccepts;
    if (constrainPlans != settings_.local.constrainPlans) now.local.constrainPlans = constrainPlans;
    save(now);
    serverAccepts = now.local.supportsGrammar;
    constrainPlans = now.local.constrainPlans;
    const QString text = !constrainPlans ? tr("Plans are not constrained to the grammar.")
                         : serverAccepts && !qt::endpointIsLoopback(now.localEndpoint)
                             ? tr("Plans will be refused: a grammar is sent only to a server on this computer.")
                         : serverAccepts ? tr("Plans from the local model are constrained to the MGL grammar.")
                                         : tr("Plans will be refused until the connected server is ticked as accepting a grammar.");
    localStatus_->setText(text);
    post(text, false);
    return text;
}

QString AiSettingsPage::replaceKey(const QString& key) {
    const auto r = account_->replaceKey(key);
    key_->clear();  // never kept in the widget
    QString text;
    if (r.ok()) {
        auto now = stored();
        if (!now.keyFilePath.isEmpty() || !now.selectedAccount.isEmpty()) {  // MG-4286: the pasted key is the choice
            now.selectedAccount = QString::fromLatin1(mg::ai::kCredentialManagerAccount);
            save(now);
        }
        text = tr("The new key is stored in %1. Claude requests use this key from now on.").arg(account_->backendName());
        if (!now.keyFilePath.isEmpty())
            text += tr(" The accounts of the key file %1 are not used until you choose one in the Models panel.").arg(QFileInfo(now.keyFilePath).fileName());
        text += tr(" Test it to check it with Claude.");
    } else text = (r.error().code == qt::kKeyNotConfirmedCode ? tr("The new key is not used yet: %1") : tr("The key was not stored: %1")).arg(qt::redactSecrets(QString::fromStdString(r.error().message), {key}));
    sayAboutKeys(text);
    post(text, !r.ok());
    return text;
}

QString AiSettingsPage::testKey() {
    saidAbout_.clear();
    if (!deps_.keyTester) {
        const auto res = account_->testKey({});
        keyStatus_->setText(res.message);
        post(res.message, true);
        emit keyTested(false);
        return res.message;
    }
    if (keyTest_ && keyTest_->isRunning()) return keyStatus_->text();  // one test at a time
    keyStatus_->setText(tr("Testing the stored key with Claude..."));
    if (!keyTest_) {
        keyTest_ = new QFutureWatcher<qt::KeyTestResult>(this);
        connect(keyTest_, &QFutureWatcher<qt::KeyTestResult>::finished, this, [this] {
            const auto res = keyTest_->result();
            keyStatus_->setText(res.message);
            post(res.message, !res.ok);
            emit keyTested(res.ok);
        });
    }
    // The account service reads the key on the worker and hands it only to the tester.
    const qt::AiAccountService* account = account_.get();
    keyTest_->setFuture(QtConcurrent::run([account, tester = deps_.keyTester] { return account->testKey(tester); }));
    return keyStatus_->text();
}

QString AiSettingsPage::useStoredKey() {
    const auto r = account_->confirmStoredKey();
    const QString text = r.ok() ? tr("Claude requests may use the stored key from now on.")
                                : tr("The stored key is not used yet: %1").arg(QString::fromStdString(r.error().message));
    sayAboutKeys(text);
    post(text, !r.ok());
    return text;
}

QString AiSettingsPage::removeKey() {
    if (account_->forgetSessionKey()) {  // MG-1302: a stored key stays; the line above says whether there is one
        const QString text = tr("The key of this session is forgotten.");
        sayAboutKeys(text);
        refreshPrivacy();
        post(text, false);
        return text;
    }
    const auto r = account_->removeKey();
    QString text;
    if (!r.ok())  // MG-4855: when the store deleted nothing and can't be read, "the key" would claim that there is one
        text = (r.error().code == qt::kKeyStoreUnreadableCode ? tr("Nothing was removed: %1") : tr("The key could not be removed: %1")).arg(QString::fromStdString(r.error().message));
    else if (r.value()) text = tr("The key was deleted from %1. %2").arg(account_->backendName(), claudeWithoutStoredKey());
    else text = tr("No key was stored; nothing to remove. %1").arg(claudeWithoutStoredKey());
    sayAboutKeys(text);
    refreshPrivacy();
    post(text, !r.ok());
    return text;
}

QString AiSettingsPage::stopUsingKeyFile() {
    auto now = stored();
    const QString file = QFileInfo(now.keyFilePath).fileName();
    if (file.isEmpty()) return keyStatus_->text();
    now.keyFilePath.clear();
    if (now.selectedAccount != QLatin1String(mg::ai::kCredentialManagerAccount)) now.selectedAccount.clear();
    save(now);  // the Models panel drops the accounts it had read from the file
    const QString text = tr("MidiGenesis no longer uses the key file %1. The file itself was not deleted. %2")
                             .arg(file, account_->keyState() == qt::KeyState::Stored
                                            ? tr("Claude can still use the key stored in %1.").arg(account_->backendName())
                                        : account_->keyState() == qt::KeyState::Unreadable
                                            ? qt::keyStateText(qt::KeyState::Unreadable)  // MG-4855: do not ask for a key
                                            : claudeWithoutStoredKey());
    sayAboutKeys(text);
    post(text, false);
    return text;
}

QString AiSettingsPage::saveLocalConnection() {
    // MG-4318: a field the person neither changed nor typed again keeps the stored value.
    const auto now = stored();
    const bool address = endpoint_->isModified() || endpoint_->text().trimmed() != settings_.localEndpoint,
               model = model_->isModified() || model_->text().trimmed() != settings_.localModel,
               context = contextTyped_ || context_->value() != settings_.local.contextTokens;
    const auto r = account_->updateLocalConnection(now, address ? endpoint_->text() : now.localEndpoint, model ? model_->text() : now.localModel,
                                                   context ? context_->value() : now.local.contextTokens);
    QString text;
    if (r.ok()) {
        save(r.value());
        showLocalConnection();
        text = tr("Local connection saved: %1 at %2.").arg(settings_.localModel, settings_.localEndpoint);
    } else {
        text = tr("Not saved: %1").arg(QString::fromStdString(r.error().message));
    }
    localStatus_->setText(text);
    post(text, !r.ok());
    return text;
}

QString AiSettingsPage::removeLocalConnection() {
    auto token = qt::TokenRemoval::None;
    save(account_->removeLocalConnection(stored(), &token));
    showLocalConnection();
    offer_.reset();
    keyServer_.clear();
    enableUseDetected(false);
    QString text = tr("Local connection removed.");
    if (token == qt::TokenRemoval::Deleted) text = tr("Local connection removed, and its token was deleted from %1.").arg(account_->backendName());
    if (token == qt::TokenRemoval::StillStored)  // MG-4824
        text = tr("The local connection is off, but its token could not be deleted: it is still stored in %1. The address stays here so that you "
                  "can press \"Remove local connection\" again.").arg(account_->backendName());
    localStatus_->setText(text);
    post(text, token == qt::TokenRemoval::StillStored);
    return text;
}

void AiSettingsPage::enableUseDetected(bool on) {
    // MG-4734: a button that is switched off hands the keyboard to the next one, Save, and a second Space there would save.
    if (!on && useDetected_->hasFocus()) localStatus_->setFocus();
    useDetected_->setEnabled(on);
}

bool AiSettingsPage::detectLocalModel() { return lookForLocalModel({}); }

bool AiSettingsPage::lookForLocalModel(const QString& pickedServer) {
    // MG-4318: the consent and the address as they are stored now; the page's copy may be old. A typed address is used.
    const auto now = stored();
    const QString typed = endpoint_->text().trimmed();
    qt::LocalDetectOptions o;
    o.trigger = qt::ProbeTrigger::AiSettingsOpened;
    o.configuredEndpoint = typed.isEmpty() || (typed == settings_.localEndpoint && !endpoint_->isModified()) ? now.localEndpoint : typed;
    o.consentPolicy.loopback = now.loopbackConsent;
    qt::NetworkSettings local;  // MG-5361: a stored Offline stops the look; every other mode leaves it as it is
    local.mode = qt::NetworkMode::LocalOnly;
    o.liveNetwork = qt::offlineStopsSource(deps_.settingsFile, local);
    if (!pickedServer.isEmpty()) {  // MG-4734: the person picked this server; its own key goes there and nowhere else
        auto store = store_;
        o.pickedServer = pickedServer;
        o.tokenFor = [store](const QString& base) { return qt::makeCompatibleTokenSource(store, qt::compatibleTokenTarget(base)); };
    }
    if (detector_->running()) return false;
    keyServer_.clear();
    if (!offer_) enableUseDetected(false);
    localStatus_->setText(tr("Looking for a local model on this computer (127.0.0.1 only)..."));
    return detector_->start(o);
}

void AiSettingsPage::onDetected(const qt::LocalDetectResult& r) {
    offer_ = r.offer;
    keyServer_.clear();
    QString named;  // MG-4734: the server that needs its key: with a stored key first, the saved or typed address before others
    if (!offer_ && !r.keyNeeded.empty()) {  // also when another server answered without a usable model
        const auto keyStored = [this](const QString& base) {
            return qt::makeCompatibleTokenSource(store_, qt::compatibleTokenTarget(base))().has_value();
        };
        const auto ports = qt::detectPorts(endpoint_->text().trimmed().isEmpty() ? stored().localEndpoint : endpoint_->text().trimmed());
        const QString own = qt::detectBaseUrl(ports.back());
        for (const QString& base : r.keyNeeded) {
            if (!keyStored(base)) continue;
            if (keyServer_.isEmpty() || base == own) keyServer_ = base;
        }
        named = !keyServer_.isEmpty() ? keyServer_ : (r.keyNeeded.empty() ? QString() : r.keyNeeded.front());
    }
    enableUseDetected(offer_.has_value() || !keyServer_.isEmpty());
    QString text;
    if (offer_) {
        useDetected_->setText(offer_->label);
        useDetected_->setAccessibleName(offer_->label);
        text = tr("Found %1 (context %2, output limit %3). Choose \"%4\" to use it.")
                   .arg(offer_->model.id,
                        offer_->params.contextTokens > 0 ? QString::number(offer_->params.contextTokens) : tr("unknown"))
                   .arg(offer_->params.maxOutputTokens)
                   .arg(offer_->label);
    } else {
        useDetected_->setText(tr("Use detected model"));
        const QString others = r.state == qt::DetectState::TokenRequired ? QString() : qt::detectStateText(r.state) + QLatin1Char(' ');
        text = !named.isEmpty()     ? others + QStringLiteral("%1 (%2)").arg(qt::detectStateText(qt::DetectState::TokenRequired), named)
               : r.detail.isEmpty() ? qt::detectStateText(r.state)
                                    : r.detail;
    }
    localStatus_->setText(text);
    post(text, false);
}

QString AiSettingsPage::useDetectedModel() {
    if (!offer_) {
        if (!keyServer_.isEmpty()) (void)lookForLocalModel(QString(keyServer_));  // MG-4734: the pick; one look, never repeated by itself
        return localStatus_->text();
    }
    auto now = stored();
    const int limit = now.limits.maxOutputTokens;
    now = qt::applyLocalOffer(now, *offer_);
    // MG-4318: an output limit changed elsewhere since this page was opened stays, if it fits the model's context.
    if (limit != outputLimitRead_ && qt::validateLocalModelSettings(now.local, limit).ok()) now.limits.maxOutputTokens = limit;
    else outputLimitRead_ = now.limits.maxOutputTokens;
    save(now);
    showLocalConnection();
    const QString text = tr("Using local model %1. The values stay editable here.").arg(settings_.localModel);
    localStatus_->setText(text);
    post(text, false);
    return text;
}

void AiSettingsPage::refreshPrivacy() {
    const auto policy = deps_.privacyPolicy ? deps_.privacyPolicy() : qt::defaultPrivacyPolicy();
    const auto summary = mg::ai::describeWhatIsSent(qt::privacyInputFor(stored(), policy));  // MG-4318: never the page's old copy
    const QString text = QString::fromStdString(mg::ai::privacySummaryText(summary));
    if (privacy_->toPlainText() != text) privacy_->setPlainText(text);  // the reading place stays when nothing changed
    shown_ = summary;  // MG-3942: the notice now on screen; any mark is cleared
    announced_.clear();
    refreshKeyState();  // MG-4823: a key file chosen or stopped in the Models panel
    if (noticeMark_) {
        noticeMark_->clear();
        noticeMark_->setVisible(false);
    }
}

QString AiSettingsPage::noticeLineName(const std::string& id) {
    if (id == "recipient_header") return tr("who receives it");
    if (id == "retention_facts") return tr("retention facts");
    if (id == "title") return tr("song title");
    if (id == "track_names") return tr("track names");
    if (id == "score_context") return tr("song summary");
    return QString::fromStdString(id).replace(QLatin1Char('_'), QLatin1Char(' '));
}

QStringList AiSettingsPage::checkNotice() {
    const auto policy = deps_.privacyPolicy ? deps_.privacyPolicy() : qt::defaultPrivacyPolicy();
    QStringList ids;
    for (const auto& id : mg::ai::noticeStaleIds(shown_, qt::privacyInputFor(stored(), policy))) ids << QString::fromStdString(id);
    if (ids.isEmpty()) {
        noticeMark_->clear();
        noticeMark_->setVisible(false);
        announced_.clear();
        return ids;
    }
    QStringList names;
    for (const auto& id : ids) names << noticeLineName(id.toStdString());
    const QString text = ids.size() == 1
                             ? tr("Out of date: 1 line of this notice no longer matches the current settings (%1). Choose Refresh notice to read it again.")
                                   .arg(names.join(QStringLiteral(", ")))
                             : tr("Out of date: %1 lines of this notice no longer match the current settings (%2). Choose Refresh notice to read it again.")
                                   .arg(ids.size())
                                   .arg(names.join(QStringLiteral(", ")));
    noticeMark_->setText(text);
    noticeMark_->setAccessibleDescription(text);
    noticeMark_->setVisible(true);
    if (ids != announced_) {  // once per new out-of-date state (FR-007)
        announced_ = ids;
        post(tr("The privacy notice in AI settings is out of date; choose Refresh notice to read it again."), false);
    }
    return ids;
}

QString AiSettingsPage::noticeMark() const { return noticeMark_->text(); }

void AiSettingsPage::hideEvent(QHideEvent* e) {
    noticeTimer_->stop();
    QWidget::hideEvent(e);
}

void AiSettingsPage::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    refreshPrivacy();  // MG-4318: a second program may have chosen another provider
    noticeTimer_->start();  // MG-3942: a change while the page is open is marked
    if (deps_.detectOnOpen && !detectedOnce_) {
        detectedOnce_ = true;
        (void)detectLocalModel();  // opening the AI settings is the person's request to look (MG-589)
    }
}

}  // namespace mg::gui
