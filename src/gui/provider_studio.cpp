// MG-292 Provider studio (see provider_studio.h). No timers, no network objects; only checkStatus(), and for an
// accepted batch offer sendBatch() and collectBatches(), may contact a provider, and only after the gate and consent.
#include "provider_studio.h"

#include "payload_inspector.h"
#include "off_ui_thread.h"

#include <QCheckBox>
#include <QClipboard>
#include <QDialog>
#include <QGuiApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileInfo>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>
#include <algorithm>
#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <utility>

#include "accessible_naming.h"
#include "consentdialog.h"
#include "midigenesis/ai/batch_send.h"
#include "keys_panel.h"
#include "panels.h"
#include "midigenesis/ai/model_names.h"
#include "midigenesis/shell/recovery.h"
#include "reasoning_verdict_text.h"
#include "typed_again.h"
#include "typed_limit.h"
#include "withdrawal_message.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/resilience.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/claude_batch.h"
#include "midigenesis/qt/paid_work_gate.h"  // MG-4707
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/key_ring_vault.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/payload.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/transcripts.h"
#include "midigenesis/workspace/batch_store.h"
#include "midigenesis/qt/studio_profile.h"
#include "midigenesis/qt/usersettings.h"

namespace mg::gui {
namespace {
const char* kCheckSystem = "You are a connectivity check for a local music tool.";
const char* kCheckUser = "Reply with the single word OK.";
constexpr int kCheckMaxTokens = 8;

std::unique_ptr<QSettings> openSettings(const QString& file) {
    return qt::openUserSettings(file);
}
// MG-4173: the day of an entry as the person reads it, for the questions before deleting.
QString localDate(const QDateTime& t) {
    return t.isValid() ? t.toLocalTime().date().toString(Qt::ISODate) : QStringLiteral("no readable date");
}
QString scopeName(qt::ConsentScope s) {
    switch (s) {
        case qt::ConsentScope::Session: return QStringLiteral("session");
        case qt::ConsentScope::Persistent: return QStringLiteral("persistent");
        case qt::ConsentScope::None: break;
    }
    return QStringLiteral("none");
}
template <class W>
W* named(W* w, const char* objectName, const QString& accessible) {
    w->setObjectName(objectName);
    w->setAccessibleName(accessible);
    return w;
}
}  // namespace

ProviderStudio::ProviderStudio(ModelManager* models, qt::ConsentStore* consent, QString settingsFile, QWidget* parent)
    : QWidget(parent), models_(models), consent_(consent), settingsFile_(std::move(settingsFile)) {
    setObjectName("providerStudio");
    setAccessibleName(tr("Provider studio"));
    {
        auto st = openSettings(settingsFile_);
        prefs_ = qt::loadStudioProviderPrefs(*st);
    }
    transcriptDir_ = settingsFile_.isEmpty() ? qt::defaultTranscriptDirectory()
                                             : QFileInfo(settingsFile_).absolutePath() + "/transcripts";
    sessionId_ = "studio_" + QDateTime::currentDateTimeUtc().toString("yyyyMMdd_HHmmss");
    lastCheck_ = tr("Status: not checked. The studio never checks in the background; press Check status.");
    // A mock mode stored next to a real provider choice is not honoured: the explicit provider choice wins.
    if (prefs_.mockMode && models_->providerSettings().provider != qt::ProviderChoice::Offline)
        edit([](qt::StudioProviderPrefs& p) { p.mockMode = false; });
    clock_ = [] { return QDateTime::currentDateTimeUtc(); };
    confirmDelete_ = [this](const QString& question) {
        return QMessageBox::question(this, tr("Delete transcripts"), question, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) ==
               QMessageBox::Yes;
    };
    askSameAccount_ = [this](const QString& question) {
        return QMessageBox::question(this, tr("Is this the same Claude account?"), question, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) ==
               QMessageBox::Yes;
    };
    build();
    connect(models_, &ModelManager::providerChanged, this, &ProviderStudio::refresh);
    // MG-4173: expired transcripts go at start and every 60 minutes while the studio exists (local files only).
    expiryTimer_ = new QTimer(this);
    expiryTimer_->setObjectName("studioTranscriptExpiryTimer");
    expiryTimer_->setInterval(60 * 60 * 1000);
    connect(expiryTimer_, &QTimer::timeout, this, [this] { expireTranscripts(); });
    expiryTimer_->start();
    refresh();
    expireTranscripts();
    started_ = true;
}

QString ProviderStudio::modeName(Mode m) {
    switch (m) {
        case Mode::Mock: return tr("Mock (offline demo)");
        case Mode::Local: return tr("Local server");
        case Mode::Claude: return tr("Claude");
        case Mode::Offline: break;
    }
    return tr("Offline");
}

ProviderStudio::Mode ProviderStudio::mode() const {
    switch (models_->providerSettings().provider) {
        case qt::ProviderChoice::Claude: return Mode::Claude;
        case qt::ProviderChoice::LocalCompatible: return Mode::Local;
        case qt::ProviderChoice::Offline: break;
    }
    return prefs_.mockMode ? Mode::Mock : Mode::Offline;
}

void ProviderStudio::setMode(Mode m) {
    edit([m](qt::StudioProviderPrefs& p) { p.mockMode = m == Mode::Mock; });
    switch (m) {
        case Mode::Claude: models_->setProvider(qt::ProviderChoice::Claude); break;
        case Mode::Local: models_->setProvider(qt::ProviderChoice::LocalCompatible); break;
        case Mode::Offline:
        case Mode::Mock: models_->setProvider(qt::ProviderChoice::Offline); break;
    }
    refresh();
    emit modeChanged();
}

void ProviderStudio::build() {
    auto* root = new QVBoxLayout(this);

    auto* modeBox = new QGroupBox(tr("Provider"), this);
    auto* modeForm = new QFormLayout(modeBox);
    mode_ = named(new QComboBox(modeBox), "studioMode", tr("Provider mode"));
    for (Mode m : {Mode::Offline, Mode::Mock, Mode::Local, Mode::Claude}) mode_->addItem(modeName(m), int(m));
    modeForm->addRow(tr("Mode"), mode_);
    status_ = named(new QLabel(modeBox), "studioStatus", tr("Provider status"));
    status_->setWordWrap(true);
    modeForm->addRow(status_);
    check_ = named(new QPushButton(tr("Check status"), modeBox), "studioCheck", tr("Check provider status now"));
    check_->setToolTip(tr("Sends one minimal request after asking for consent (Local server, Claude). Never automatic."));
    modeForm->addRow(check_);
    lastCheckLabel_ = named(new QLabel(modeBox), "studioLastCheck", tr("Last status check"));
    lastCheckLabel_->setWordWrap(true);
    modeForm->addRow(lastCheckLabel_);
    // MG-3943: the core's reasoning-setting verdict of the last call, directly under its status line.
    reasoningVerdict_ = named(new QLabel(noCallYetLine(), modeBox), "providerReasoningVerdict", tr("Reasoning setting verdict"));
    reasoningVerdict_->setWordWrap(true);
    modeForm->addRow(reasoningVerdict_);
    root->addWidget(modeBox);

    auto* consentBox = new QGroupBox(tr("Consent"), this);
    auto* consentLayout = new QVBoxLayout(consentBox);
    consentLabel_ = named(new QLabel(consentBox), "studioConsent", tr("Consent state"));
    consentLabel_->setWordWrap(true);
    consentLayout->addWidget(consentLabel_);
    retentionNote_ = named(new QLabel(consentBox), "studioRetentionNote", tr("Provider data retention"));
    retentionNote_->setWordWrap(true);
    consentLayout->addWidget(retentionNote_);
    auto* consentButtons = new QHBoxLayout();
    revoke_ = named(new QPushButton(tr("Revoke consent"), consentBox), "studioRevoke", tr("Revoke consent for this provider and model"));
    revokeAll_ = named(new QPushButton(tr("Revoke all"), consentBox), "studioRevokeAll", tr("Revoke every consent grant"));
    consentButtons->addWidget(revoke_);
    consentButtons->addWidget(revokeAll_);
    consentLayout->addLayout(consentButtons);
    revoked_ = named(new QLabel(consentBox), "studioRevoked", tr("Result of taking a consent back"));
    revoked_->setWordWrap(true);
    revoked_->setTextFormat(Qt::PlainText);
    revoked_->setVisible(false);
    consentLayout->addWidget(revoked_);
    root->addWidget(consentBox);

    auto* credBox = new QGroupBox(tr("Credentials and accounts"), this);
    auto* credForm = new QFormLayout(credBox);
    credentials_ = named(new QLabel(credBox), "studioCredentials", tr("Credential state"));
    credentials_->setWordWrap(true);
    credForm->addRow(credentials_);
    accounts_ = named(new QComboBox(credBox), "studioAccounts", tr("Claude accounts (masked keys)"));
    switch_ = named(new QPushButton(tr("Switch account"), credBox), "studioSwitchAccount", tr("Switch to the selected account"));
    auto* accRow = new QHBoxLayout();
    accRow->addWidget(accounts_, 1);
    accRow->addWidget(switch_);
    credForm->addRow(tr("Account"), accRow);
    keyFilePath_ = named(new QLineEdit(credBox), "studioKeyFilePath", tr("Key file path"));
    keyFilePath_->setPlaceholderText(tr("Path of your git-ignored key file (optional)"));
    loadKeyFile_ = named(new QPushButton(tr("Load key file"), credBox), "studioLoadKeyFile", tr("Load the key file"));
    auto* keyRow = new QHBoxLayout();
    keyRow->addWidget(keyFilePath_, 1);
    keyRow->addWidget(loadKeyFile_);
    credForm->addRow(tr("Key file"), keyRow);
    // MG-872: the Claude key ring (up to five keys, per-key caps, announced rollover) in its own window.
    auto* keysButton = named(new QPushButton(tr("Claude keys..."), credBox), "studioClaudeKeys",
                             tr("Open the Claude keys panel: labels, caps, spend and the rollover log"));
    credForm->addRow(tr("Key ring"), keysButton);
    connect(keysButton, &QPushButton::clicked, this, [this] {
        auto* dlg = new QDialog(this);
        dlg->setAttribute(Qt::WA_DeleteOnClose);
        dlg->setWindowTitle(tr("Claude keys"));
        auto* lay = new QVBoxLayout(dlg);
        auto vault = std::make_shared<qt::CredentialKeyVault>(qt::makePlatformCredentialStore());
        lay->addWidget(new KeysPanel(vault, qt::defaultKeyRingLedgerPath(), [] { return QGuiApplication::clipboard()->text(); }, dlg));
        dlg->resize(640, 480);
        dlg->show();
    });
    root->addWidget(credBox);

    auto* costBox = new QGroupBox(tr("Cost and budget"), this);
    auto* costForm = new QFormLayout(costBox);
    priceModel_ = named(new QLineEdit(costBox), "studioPriceModel", tr("Model the prices apply to"));
    inputPrice_ = named(new QLineEdit(costBox), "studioInputPrice", tr("Input price per million tokens"));
    outputPrice_ = named(new QLineEdit(costBox), "studioOutputPrice", tr("Output price per million tokens"));
    cacheWritePrice_ = named(new QLineEdit(costBox), "studioCacheWritePrice", tr("Cache-write price per million tokens"));
    cacheReadPrice_ = named(new QLineEdit(costBox), "studioCacheReadPrice", tr("Cache-read price per million tokens"));
    cacheWritePrice_->setPlaceholderText(tr("blank = unknown"));
    cacheReadPrice_->setPlaceholderText(tr("blank = unknown"));
    currency_ = named(new QLineEdit(costBox), "studioCurrency", tr("Price currency label"));
    inputPrice_->setPlaceholderText(tr("blank = unknown"));
    outputPrice_->setPlaceholderText(tr("blank = unknown"));
    applyPrices_ = named(new QPushButton(tr("Apply prices"), costBox), "studioApplyPrices", tr("Apply the entered prices"));
    costForm->addRow(tr("Model"), priceModel_);
    costForm->addRow(tr("Input / MTok"), inputPrice_);
    costForm->addRow(tr("Output / MTok"), outputPrice_);
    costForm->addRow(tr("Cache write / MTok"), cacheWritePrice_);
    costForm->addRow(tr("Cache read / MTok"), cacheReadPrice_);
    costForm->addRow(tr("Currency"), currency_);
    costForm->addRow(applyPrices_);
    pricesNote_ = named(new QLabel(tr("The typed prices are not applied yet and not used. Press Apply prices to use them."), costBox), "studioPricesNote",
                        tr("Typed prices that are not applied"));
    pricesNote_->setWordWrap(true);
    pricesNote_->setVisible(false);
    costForm->addRow(pricesNote_);
    maxRequests_ = named(new QSpinBox(costBox), "studioMaxRequests", tr("Request limit, this window and the open song (0 = unlimited)"));
    maxRequests_->setRange(0, qt::kMaxStudioRequests);
    maxTokens_ = named(new QSpinBox(costBox), "studioMaxTokens", tr("Token limit, this window and the open song (0 = unlimited)"));
    maxTokens_->setRange(0, static_cast<int>(qt::kMaxStudioTokens));
    maxCost_ = named(new QDoubleSpinBox(costBox), "studioMaxCost", tr("Cost limit, this window and the open song (0 = unlimited)"));
    maxCost_->setRange(0, qt::kMaxStudioCost);
    maxCost_->setDecimals(4);
    // MG-4396 and MG-4692: a typed limit counts when the typing ends, and only as a finished number (N1 otherwise).
    const auto report = [this](QAbstractSpinBox* field, const QString& text) { showLimitRefusal(field, text); };
    limitGuards_ = {storeWhenTypedNoLimit(maxRequests_, tr("Max requests"), report), storeWhenTypedNoLimit(maxTokens_, tr("Max tokens"), report),
                    storeWhenTypedNoLimit(maxCost_, tr("Max cost"), report)};
    costForm->addRow(tr("Max requests"), maxRequests_);
    costForm->addRow(tr("Max tokens"), maxTokens_);
    costForm->addRow(tr("Max cost"), maxCost_);
    waitAsAsked_ = named(new QCheckBox(tr("Wait as long as the provider asks"), costBox), "studioWaitAsAsked",  // MG-1369
                         tr("Wait as long as the provider asks, when its answers say that no request or too few tokens are left"));
    costForm->addRow(waitAsAsked_);
    auto* scope = named(new QLabel(qt::limitScopeText(settingsFile_), costBox), "studioLimitScope", tr("What the limits count"));  // MG-4735
    capLabelName(scope, tr("What the limits count"));  // MG-2787: a long text keeps a short spoken name
    scope->setWordWrap(true);
    costForm->addRow(scope);
    // MG-4650 (FR-016, rulings 480 and 481): a person content with the limits goes on without inventing another number; the
    // sentence of what it does stands beside it before it is pressed. It acts on the song open in this window only.
    auto* newCount = named(new QPushButton(tr("Start a new count"), costBox), "studioNewCount", tr("Start a new count for the open song, or for all songs without a song folder"));
    auto* newCountSays = named(new QLabel(tr("The counts for this song and this window start again at 0; what was spent stays spent. For a song without a "
                                               "song folder this is the count of all such songs."), costBox), "studioNewCountSays",
                               tr("What Start a new count does"));
    newCountSays->setWordWrap(true);
    costForm->addRow(newCount, newCountSays);
    connect(newCount, &QPushButton::clicked, this, [this, scope, newCountSays] {
        newCountSays->setText(newSongCount_ ? newSongCount_()
                                            : tr("No song with a stored record is open in this window, so there is no song count to start again. Nothing was changed."));
        scope->setText(qt::limitScopeText(settingsFile_));
        capLabelName(scope, tr("What the limits count"));
    });
    limitsRefused_ = named(new QLabel(costBox), "studioLimitsRefused", tr("Typed limits that were not taken"));  // MG-4692
    limitsRefused_->setWordWrap(true);
    limitsRefused_->setTextFormat(Qt::PlainText);
    limitsRefused_->setVisible(false);
    costForm->addRow(limitsRefused_);
    limitsLost_ = named(new QLabel(costBox), "studioLimitsLost", tr("Limits that cannot be read"));  // MG-4379
    limitsLost_->setWordWrap(true);
    costForm->addRow(limitsLost_);
    confirmLimits_ = named(new QPushButton(tr("Use these limits"), costBox), "studioConfirmLimits", tr("Use the limits shown here"));
    costForm->addRow(confirmLimits_);
    // RP-179 C12-R1: off by default; ticking it is the person's recorded approval to send without a price.
    allowUnpriced_ = named(new QCheckBox(tr("Send to a billable model without a price (cost unknown)"), costBox), "studioAllowUnpriced",
                           tr("Allow requests to a billable model that has no price; their cost is recorded as unknown"));
    costForm->addRow(allowUnpriced_);
    cost_ = named(new QLabel(costBox), "studioCost", tr("Cost estimate and session usage"));
    cost_->setWordWrap(true);
    costForm->addRow(cost_);
    root->addWidget(costBox);

    auto* sentBox = new QGroupBox(tr("Requests since the program started"), this);  // MG-3799
    auto* sentForm = new QFormLayout(sentBox);
    sendReport_ = named(new QLabel(sentBox), "studioSendReport", tr("What was replaced, refused and sent, for each route"));
    sendReport_->setWordWrap(true);
    sendReport_->setTextFormat(Qt::PlainText);
    sentForm->addRow(sendReport_);
    root->addWidget(sentBox);

    auto* batchBox = new QGroupBox(tr("Batch route"), this);  // MG-1330
    auto* batchForm = new QFormLayout(batchBox);
    batchOptIn_ = named(new QCheckBox(tr("Offer the batch route for Claude work with several independent requests"), batchBox), "studioBatchOptIn",
                        tr("Offer the batch route for Claude work with several independent requests"));
    batchOffer_ = named(new QPushButton(tr("Show the batch offer"), batchBox), "studioBatchOffer", tr("Show the batch offer; nothing is sent"));
    batchSend_ = named(new QPushButton(tr("Accept and send this batch"), batchBox), "studioBatchSend", tr("Accept the batch offer and send the batch once"));
    batchCollect_ = named(new QPushButton(tr("Get the batch results"), batchBox), "studioBatchCollect", tr("Ask once for the results of the open batch"));
    // MG-3847: Stop asks the provider once to cancel the open batch; nothing is sent again. Alt+W takes no menu access key and no other shortcut (Alt+B is the Generators dock's Keep as B).
    batchStop_ = named(new QPushButton(tr("Stop the batch (Alt+W)"), batchBox), "studioBatchStop", tr("Stop the open batch; nothing is sent again"));
    batchStop_->setAccessibleDescription(tr("Shortcut %1").arg(QKeySequence(Qt::ALT | Qt::Key_W).toString(QKeySequence::NativeText)));
    batchNote_ = named(new QLabel(batchBox), "studioBatchNote", tr("Batch route note"));
    batchNote_->setWordWrap(true);
    batchForm->addRow(batchOptIn_);
    batchForm->addRow(batchOffer_);
    auto* batchPrivate = named(new QLabel(tr("This batch holds no part of a song."), batchBox), "studioBatchPrivate", tr("Private parts"));  // MG-4341
    batchPrivate->setWordWrap(true);
    batchForm->addRow(batchPrivate);
    batchForm->addRow(batchSend_);
    batchForm->addRow(batchCollect_);
    batchForm->addRow(batchStop_);
    batchForm->addRow(batchNote_);
    root->addWidget(batchBox);

    auto* trBox = new QGroupBox(tr("Transcripts and sharing"), this);
    auto* trForm = new QFormLayout(trBox);
    retention_ = named(new QSpinBox(trBox), "studioRetention", tr("Transcript retention in days (0 = off)"));
    retention_->setRange(0, 365);
    retention_->setSpecialValueText(tr("Off"));
    storeWhenTyped(retention_);  // MG-4173: a typed value applies when editing ends, not per key press
    shareTitle_ = named(new QCheckBox(tr("Share the title"), trBox), "studioShareTitle", tr("Share the composition title with the provider"));
    shareTracks_ = named(new QCheckBox(tr("Share track names"), trBox), "studioShareTracks", tr("Share track names with the provider"));
    // MG-487: show the exact payload (after redaction) and approve it before each request; only that payload is sent.
    inspectPayload_ = named(new QCheckBox(tr("Show the payload before sending"), trBox), "providerStudioInspectPayload",
                            tr("Show the exact payload and approve it before each request"));
    payloadLost_ = named(new QLabel(tr("Your choice for \"Show the payload before sending\" cannot be read, so it is switched on until you set it again."), trBox),
                         "studioPayloadLost", tr("The payload choice cannot be read"));  // MG-4379
    payloadLost_->setWordWrap(true);
    deleteTranscripts_ = named(new QPushButton(tr("Delete all transcripts"), trBox), "studioDeleteTranscripts", tr("Delete all stored transcripts"));
    deleteHeld_ = named(new QPushButton(tr("Delete the kept transcripts"), trBox), "studioDeleteKeptTranscripts",
                        tr("Delete the older transcripts kept because you said no"));
    deleteHeld_->setVisible(false);
    transcriptNote_ = named(new QLabel(trBox), "studioTranscriptNote", tr("Transcript storage note"));
    transcriptNote_->setWordWrap(true);
    trForm->addRow(tr("Keep transcripts"), retention_);
    trForm->addRow(shareTitle_);
    trForm->addRow(shareTracks_);
    trForm->addRow(inspectPayload_);
    trForm->addRow(payloadLost_);
    trForm->addRow(deleteTranscripts_);
    trForm->addRow(deleteHeld_);
    trForm->addRow(transcriptNote_);
    root->addWidget(trBox);
    root->addStretch(1);

    connect(mode_, &QComboBox::currentIndexChanged, this, [this](int) { setMode(static_cast<Mode>(mode_->currentData().toInt())); });
    // MG-4318: choosing the entry that is already shown stores it too; another program may have chosen a different provider.
    connect(mode_, &QComboBox::activated, this, [this](int i) { setMode(static_cast<Mode>(mode_->itemData(i).toInt())); });
    connect(check_, &QPushButton::clicked, this, [this] { checkStatus(); });
    connect(revoke_, &QPushButton::clicked, this, &ProviderStudio::revokeConsent);
    connect(revokeAll_, &QPushButton::clicked, this, &ProviderStudio::revokeAllConsent);
    connect(switch_, &QPushButton::clicked, this, [this] { switchAccount(accounts_->currentData().toString()); });
    connect(loadKeyFile_, &QPushButton::clicked, this, [this] { loadKeyFile(keyFilePath_->text()); });
    connect(applyPrices_, &QPushButton::clicked, this,
            [this] {
                const QString write = cacheWritePrice_->text(), read = cacheReadPrice_->text();  // setPrices() refreshes the fields
                if (!qt::parsePrice(write).ok() || !qt::parsePrice(read).ok()) setCachePrices(write, read);  // MG-4318: refused, nothing is stored
                else if (setPrices(priceModel_->text(), inputPrice_->text(), outputPrice_->text(), currency_->text())) setCachePrices(write, read);
            });
    for (auto* field : {priceModel_, inputPrice_, outputPrice_, cacheWritePrice_, cacheReadPrice_, currency_})
        connect(field, &QLineEdit::textChanged, this, &ProviderStudio::showPricesNote);
    connect(batchOptIn_, &QCheckBox::toggled, this, [this](bool on) {
        models_->setBatchOptIn(on);
        refresh();
    });
    // MG-4396: a click does not leave the limit's field on every system, so the number in it is taken first.
    const auto batchButton = [this](QPushButton* button, QString (ProviderStudio::*act)()) {
        connect(button, &QPushButton::clicked, this, [this, act] {
            if (!takeTypedLimits()) return;  // MG-4692: nothing is offered, sent or collected; N1 names the field
            batchNote_->setText((this->*act)());
        });
    };
    batchButton(batchOffer_, &ProviderStudio::offerBatch);
    batchButton(batchSend_, &ProviderStudio::sendBatch);
    batchButton(batchCollect_, &ProviderStudio::collectBatches);
    connect(batchStop_, &QPushButton::clicked, this, [this] { batchNote_->setText(stopBatches()); });
    {
        auto* stopKey = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_W), this);  // MG-3847
        stopKey->setContext(Qt::WidgetWithChildrenShortcut);
        stopKey->setProperty("mgKeyId", QStringLiteral("providerStudio.stopBatch"));  // one id in both shells (keyboard.md)
        stopKey->setProperty("mgKeyLabel", tr("Provider studio: Stop the batch"));
        connect(stopKey, &QShortcut::activated, batchStop_, [this] { if (batchStop_->isEnabled()) batchStop_->click(); });
        setTabOrder(batchCollect_, batchStop_);
    }
    // MG-4318: a limit or the retention that is shown already and typed once more is stored too.
    const auto storeAgain = [this](const std::function<void(qt::StudioProviderPrefs&)>& change) {
        edit(change);
        refresh();
    };
    onTypedAgain(maxRequests_, [storeAgain](int v) { storeAgain([v](qt::StudioProviderPrefs& p) { p.budgetMaxRequests = v; p.unconfirmed.removeAll(qt::kLostRequests); }); });
    onTypedAgain(maxTokens_, [storeAgain](int v) { storeAgain([v](qt::StudioProviderPrefs& p) { p.budgetMaxTotalTokens = v; p.unconfirmed.removeAll(qt::kLostTokens); }); });
    onTypedAgain(maxCost_, [storeAgain](double v) { storeAgain([v](qt::StudioProviderPrefs& p) { p.budgetMaxCost = v; p.unconfirmed.removeAll(qt::kLostCost); }); });
    onTypedAgain(retention_, [this](int d) { setTranscriptRetention(d); });
    connect(maxRequests_, &QSpinBox::valueChanged, this, [this](int v) { setBudget(v, prefs_.budgetMaxTotalTokens, prefs_.budgetMaxCost); });
    connect(maxTokens_, &QSpinBox::valueChanged, this, [this](int v) { setBudget(prefs_.budgetMaxRequests, v, prefs_.budgetMaxCost); });
    connect(maxCost_, &QDoubleSpinBox::valueChanged, this, [this](double v) { setBudget(prefs_.budgetMaxRequests, prefs_.budgetMaxTotalTokens, v); });
    connect(confirmLimits_, &QPushButton::clicked, this, [this] { confirmLimits(); });
    connect(retention_, &QSpinBox::valueChanged, this, [this](int d) { setTranscriptRetention(d); });
    connect(shareTitle_, &QCheckBox::toggled, this, [this](bool on) { setSharing(on, prefs_.shareTrackNames); });
    connect(shareTracks_, &QCheckBox::toggled, this, [this](bool on) { setSharing(prefs_.shareTitle, on); });
    connect(inspectPayload_, &QCheckBox::toggled, this, [this](bool on) { setInspectPayload(on); });
    connect(waitAsAsked_, &QCheckBox::toggled, this, [this](bool on) { setWaitAsAsked(on); });
    connect(allowUnpriced_, &QCheckBox::toggled, this, [this](bool on) { setAllowUnpricedBillable(on); });
    connect(deleteTranscripts_, &QPushButton::clicked, this, [this] { deleteAllTranscripts(); });
    connect(deleteHeld_, &QPushButton::clicked, this, [this] { deleteKeptTranscripts(); });
}

void ProviderStudio::edit(const std::function<void(qt::StudioProviderPrefs&)>& change, bool writeRetention) {
    auto st = openSettings(settingsFile_);
    const int retention = prefs_.transcriptRetentionDays;
    prefs_ = qt::loadStudioProviderPrefs(*st);  // another program may have changed them
    if (!qt::readStoredRetention(*st).stored()) prefs_.transcriptRetentionDays = retention;  // MG-4173: unreadable is not "off"
    change(prefs_);
    qt::saveStudioProviderPrefs(*st, prefs_, writeRetention);
    st->sync();
    emit prefsChanged();
}

qt::StoredRetention ProviderStudio::readRetention() {
    auto st = openSettings(settingsFile_);
    auto r = qt::readStoredRetention(*st);
    if (r.stored()) prefs_.transcriptRetentionDays = r.days;
    return r;
}

void ProviderStudio::setLastCheck(const QString& text) {
    lastCheck_ = QDateTime::currentDateTime().toString("HH:mm:ss") + " - " + text;
    refresh();
}

QString ProviderStudio::reasoningVerdictText() const { return reasoningVerdict_->text(); }

QString ProviderStudio::currentModel() const {
    const auto& p = models_->providerSettings();
    if (p.provider == qt::ProviderChoice::Claude) return p.claudeModel;
    if (p.provider == qt::ProviderChoice::LocalCompatible) return p.localModel;
    return QString();
}

std::optional<qt::ConsentRequest> ProviderStudio::currentConsentRequest() const {
    const Mode m = mode();
    if (m != Mode::Claude && m != Mode::Local) return std::nullopt;
    return qt::consentRequestFor(models_->providerSettings());
}

// ---------------- texts ----------------
QString ProviderStudio::statusText() const {
    const Mode m = mode();
    if (m == Mode::Offline)
        return tr("Offline - nothing is contacted. Choose Local server or Claude to use a model; every request asks for your consent first.");
    if (m == Mode::Mock)
        return tr("Mock (offline demo) - an in-process scripted mock answers. It is not a real model and nothing is contacted.");
    const auto& p = models_->providerSettings();
    const QString model = currentModel().isEmpty() ? tr("(no model id)") : currentModel();
    const auto req = qt::consentRequestFor(p);
    const QString why = models_->providerGateReason();
    QString s = tr("%1 - model '%2' at %3. Declared capabilities: %4. ").arg(modeName(m), model, req.destination,
                                                                   qt::describeCapabilities(qt::capabilitiesFor(p)));
    s += why.isEmpty() ? tr("Ready; asks for consent before sending.") : tr("Not ready: %1.").arg(why);
    return s + tr(" Nothing is contacted until you press Check status.");
}

QString ProviderStudio::consentStateText() const {
    const auto req = currentConsentRequest();
    if (!req) return tr("Consent: not needed for the choice on this page; it contacts nobody. This page does not cover Claude Code or a song batch that "
                         "was started from the command line; both send to Anthropic.");
    return tr("Consent: %1 for %2 (%3, model '%4').")
        .arg(scopeName(consent_->grantFor(*req)), req->providerName, req->destination, req->model);
}

QString ProviderStudio::credentialText() const {
    const Mode m = mode();
    if (m == Mode::Offline || m == Mode::Mock) return tr("No credentials are used in this mode.");
    if (m == Mode::Local)
        return qt::keyStoreWords(tr("Local server: an optional bearer token is read from the Windows Credential Manager when configured; LM Studio needs none by default."));
    QString s = tr("Credential source: %1.").arg(qt::keyStoreWords(QString::fromStdString(mg::ai::keySourceName(models_->keySource()))));
    const auto pool = models_->accountPool();
    const int idx = pool->activeIndex();
    if (idx >= 0) {
        const auto masks = pool->maskedKeys();
        const QString mask = idx < static_cast<int>(masks.size()) ? QString::fromStdString(masks[static_cast<std::size_t>(idx)]) : QString();
        s += tr(" Active account: %1 (%2).").arg(QString::fromStdString(pool->activeEmail()), mask);
    } else if (models_->hasUsableKey()) {
        s += qt::keyStoreWords(tr(" Active key: Windows Credential Manager (stored there; never shown)."));
    } else if (const QString why = models_->chosenAccountProblem(); !why.isEmpty() && !pool->exhausted()) {
        s += tr(" Not usable: %1.").arg(why);  // MG-4286
    } else {
        s += tr(" No usable API key: load a key file or save a key in the Models panel.");
    }
    if (pool->exhausted()) s += tr(" Every key-file account was rejected (401/403).");
    if (!models_->keyFileIssues().isEmpty()) s += tr(" Key file issues: %1").arg(models_->keyFileIssues());
    if (lastNotice_) {
        s += tr(" Last notice: %1").arg(QString::fromStdString(lastNotice_->text));
        if (lastNotice_->kind != mg::ai::AccountNoticeKind::Switched)
            s += tr(" Use Switch account to choose another account; the studio never switches on usage limits.");
    }
    return s;
}

QString ProviderStudio::costText() const {
    const auto& p = models_->providerSettings();
    // RP-179 C12-R1: the preflight figure is an estimate; the session figures come from the usage the provider reported.
    QString s = tr("Preflight estimate per request (output side): %1.").arg(qt::worstCaseCostText(prefs_, currentModel(), p.limits.maxOutputTokens));
    s += tr(" The preflight check uses token estimates and your prices, not a provider count; recorded spend uses the tokens "
            "the provider reports, priced with your prices.");
    if (!prefs_.allowUnpricedBillable)
        s += tr(" A request to a billable model without a price is refused (budget.price_missing) unless you tick \"Send to a billable model without a price\".");
    // MG-4735: of all pages, as the limits count them; an open batch is named below. Only a model on this computer has a count of its
    // own: what Claude used is shown with the studio offline too.
    const auto way = mode() == Mode::Local ? mg::ai::ProviderKind::LocalCompatible : mg::ai::ProviderKind::Claude;
    mg::ai::BudgetTotals used = countOf(way)->totalsWithoutBatches();
    if (way == mg::ai::ProviderKind::Claude) mg::ai::addTotals(used, batchUsed_);
    s += tr(" Used since this window opened or since its newest new count, on all pages: %1 requests sent, %2 tokens, known cost %3 %4%5.")
             .arg(used.requestsSent)
             .arg(used.inputTokens + used.outputTokens)
             .arg(QString::number(used.knownCost, 'f', 6), prefs_.currency,
                  used.unknownCostAttempts > 0 ? tr(" (lower bound: %1 attempts without a price)").arg(used.unknownCostAttempts) : QString());
    // MG-1330: what the session would have cost without a cache, against the cost limit.
    const auto uncached = uncachedInAll();
    const QString counted = QString::number(uncached.amount, 'f', 6), uncounted = QString::number(uncached.notCounted);
    s += prefs_.budgetMaxCost > 0
             ? tr(" Counted as if nothing were cached: %1 %3 of %2 %3 allowed").arg(counted, QString::number(prefs_.budgetMaxCost, 'f', 4), prefs_.currency)
             : tr(" Counted as if nothing were cached: %1 %2 (no cost limit)").arg(counted, prefs_.currency);
    s += uncached.notCounted > 0 ? tr(" (%1 requests not counted: no price).").arg(uncounted) : QStringLiteral(".");
    if (const auto waiting = openBatchWorst(); waiting.requestsSent > 0)
        s += tr(" An open batch counts as up to %1 requests and %2 %3 until its results are booked.")
                 .arg(waiting.requestsSent)
                 .arg(QString::number(waiting.knownCost, 'f', 6), prefs_.currency);
    const auto lim = qt::studioChainLimits(prefs_, qt::parameterLimits(settingsFile_, way));  // MG-4735: the ones that hold, from both pages
    s += tr(" Limits: %1 requests, %2 tokens, %3 %4 (0 = unlimited). Prices are yours; none are built in.")
             .arg(lim.maxRequests)
             .arg(lim.maxTotalTokens)
             .arg(QString::number(prefs_.budgetMaxCost, 'f', 4), prefs_.currency);
    return s;
}

// ---------------- batch route (MG-1330, MG-3801) ----------------
struct ProviderStudio::Batch {
    Batch(mg::ai::BatchConditionSource conditions, mg::ai::BatchSave save)
        : sender(route, std::move(conditions), {}, qt::defaultPrivacyPolicy(), std::move(save), ledger) {}
    qt::ClaudeBatchRoute route;
    mg::ai::BudgetLedger ledger;
    mg::ai::BatchSender sender;
    std::vector<mg::ai::BatchItem> items;  // of the offer on screen
    std::string destination;
    int offerId = 0;                       // 0: no offer on screen
    std::size_t bookedAttempts = 0;        // of `ledger`, already part of the session totals
    // What the window shows, read after each use of the sender: a request may be running on another thread meanwhile.
    std::vector<std::string> open;
    mg::ai::BudgetTotals openWorst;
    mg::ai::BudgetTotals offered;  // MG-4735: the worst case of the offer on screen
    bool busy = false;
    // MG-3802: the songs of this session. A record stays with the song it came from.
    using Store = std::shared_ptr<mg::ws::BatchStore>;
    std::map<QString, Store> stores;
    Store song;                            // of the open song
    QString shownFolder;
    bool shownReadOnly = false;
    std::map<std::string, Store> places;   // record -> its song
    std::set<std::string> uncertain;       // records
    std::uint64_t sendingWith = 0;         // MG-1302 amendment 001: number of the session-only key of the batch that leaves now; 0: another key
    std::map<std::string, std::uint64_t> sessionKeys;  // record -> that number, in this window only
    QStringList damaged;                   // files of the open song
    QStringList unsaved;                   // MG-4948: files that could not be written, of any song of this session
};

ProviderStudio::~ProviderStudio() {
    if (batch_ && !batch_->busy) (void)batch_->sender.saveAgain();  // MG-4948: the last try
}

// MG-4948 (specs/4948-mg-4948-batch-record-not-saved/contracts/unsaved-record.md).
static QString unsavedRecordText(const std::string& key) {
    return ProviderStudio::tr("Its record could not be saved: batches/%1.json in the song's folder. MidiGenesis tries again at the next save and sends no new batch before.")
        .arg(QString::fromStdString(key));
}

ProviderStudio::Batch& ProviderStudio::batch() {
    if (!batch_)
        batch_ = std::make_unique<Batch>(
            [this](const std::string&) {
                mg::ai::BatchConditions c;
                c.optedIn = models_->providerSettings().batchOptIn;
                const auto consent = currentConsentRequest();
                c.consentRecorded = consent && qt::consentCheckFor(*consent_, *consent)();
                c.limits = qt::studioChainLimits(prefs_, qt::parameterLimits(settingsFile_, mg::ai::ProviderKind::Claude));  // MG-4735
                // holdBatch() in sendBatch() decides about the limit. What it holds is left out here, and the sender adds the open
                // batches itself, so that each batch is in the sender's own look once.
                c.spent = countOf(mg::ai::ProviderKind::Claude)->totalsWithoutBatches();
                mg::ai::addTotals(c.spent, batchUsed_);
                c.uncached = uncachedInAll();
                return c;
            },
            [this](const mg::ai::BatchRecord& r) { return keepBatch(r); });
    batch_->sender.setRules(qt::priceTableFor(prefs_), qt::defaultPrivacyPolicy());
    return *batch_;
}

std::optional<qt::ClaudeConfig> ProviderStudio::batchConfig() const {
    if (mode() != Mode::Claude) return std::nullopt;
    auto c = models_->claudeConfig(qt::consentCheckFor(*consent_, *currentConsentRequest()));
    if (c) c->liveNetwork = qt::perUserNetworkSettingsSource(settingsFile_);  // MG-4227: the batch leaves this computer
    if (c) c->cancelRequested = [stop = stopBatchRequest_] { return stop->load(); };  // MG-4353
    return c;
}

// MG-4286: why there is no configuration for an open batch.
QString ProviderStudio::noBatchReason() const {
    return mode() == Mode::Claude ? models_->providerGateReason() : tr("choose Claude again first");
}

QString ProviderStudio::batchStateText() const {
    QStringList said;
    if (batch_) {
        if (!batch_->open.empty()) said << tr("A batch is with the provider. Ask for its results; it is not sent again.");
        const auto unclear = std::count_if(batch_->uncertain.begin(), batch_->uncertain.end(), [this](const std::string& key) {
            const auto at = batch_->places.find(key);
            return at == batch_->places.end() || at->second == batch_->song;
        });
        if (unclear > 0)
            said << tr("Uncertain: it is not known whether the provider took %1 batch(es) of this song. They are not sent again.").arg(unclear);
        if (!batch_->unsaved.isEmpty())  // MG-4948
            said << tr("These batch records are not saved yet: %1. MidiGenesis tries again at the next save and sends no new batch before.").arg(batch_->unsaved.join(", "));
        if (!batch_->damaged.isEmpty())
            said << tr("These batch records in the song's folder \"batches\" cannot be read: %1. No batch is offered while they are there.").arg(batch_->damaged.join(", "));
    }
    return said.isEmpty() ? tr("Nothing is sent until you have seen the offer and sent it.") : said.join(QLatin1Char(' '));
}

mg::ai::UncachedEquivalent ProviderStudio::uncachedInAll() const {
    auto all = mg::ai::uncachedEquivalentOf(countOf(mg::ai::ProviderKind::Claude)->booked(), qt::priceTableFor(prefs_));
    all.amount += batchUncached_.amount;
    all.notCounted += batchUncached_.notCounted;
    return all;
}

mg::ai::BudgetTotals ProviderStudio::openBatchWorst() const { return batch_ ? batch_->openWorst : mg::ai::BudgetTotals{}; }

bool ProviderStudio::canKeepBatch() const { return batchSave_ || (batch_ && batch_->song && batch_->song->writable()); }

Status ProviderStudio::keepBatch(const mg::ai::BatchRecord& record) {
    // MG-1302 amendment 001: noted before the batch leaves, and forgotten when it is closed or was not sent.
    using State = mg::ai::BatchState;
    const qt::SessionOnlyKey* session = models_ ? models_->sessionKey() : nullptr;  // none at the last try while the window closes (MG-4948)
    const QString key = QString::fromStdString(record.key);
    const bool noted = session && record.state == State::Saved && batch_->sendingWith != 0;
    if (noted) {
        if (const auto n = session->noteBatch(key, true); !n.ok()) return Status::fail(n.error().code, n.error().message);
        batch_->sessionKeys[record.key] = batch_->sendingWith;
    }
    const Status kept = keepBatchRecord(record);
    if (session && (noted ? !kept.ok() : record.state != State::Saved && record.state != State::Submitted && kept.ok()) && session->sentBatch(key))
        (void)session->noteBatch(key, false);
    return kept;
}

QString ProviderStudio::otherKeyReason(const std::string& batchId) const {
    const std::string record = batch_->sender.recordKey(batchId);
    const auto at = batch_->sessionKeys.find(record);
    const std::uint64_t sent = at == batch_->sessionKeys.end() ? 0 : at->second, now = models_->sessionKeyNumber();
    const qt::SessionOnlyKey* session = models_->sessionKey();
    const QString name = QString::fromStdString(batchId);
    if (sent != 0 || (session && session->sentBatch(QString::fromStdString(record))))
        return sent != 0 && sent == now ? QString()
                                        : tr("Batch %1 was sent with a Claude key that was kept for one session only, and that key is no longer in use.").arg(name);
    return now == 0 ? QString() : tr("Batch %1 was not sent with the Claude key that is kept for this session.").arg(name);
}

QString ProviderStudio::lostSessionKeyText() const {
    QString said;
    if (mode() != Mode::Claude) return said;
    for (const std::string& id : batch_->open)
        if (const QString why = otherKeyReason(id); !why.isEmpty())
            said += QLatin1Char(' ') + why + tr(" Enter the key of the account that sent it, then press the button again.");
    return said;
}

std::vector<std::string> ProviderStudio::batchesForThisKey(QStringList& said, std::set<std::string>& agreed) {
    std::vector<std::string> mine;
    const auto open = batch_->open;
    for (const std::string& id : open) {
        const QString why = otherKeyReason(id);
        if (!why.isEmpty()) {
            if (!askSameAccount_ || !askSameAccount_(why + tr(" Only the account that sent it can reach it. Is the key in use now (%1) from that account?").arg(models_->keyInUseText()))) {
                said << why + tr(" Enter the key of the account that sent it, then press the button again.") +
                            tr(" Nobody was asked about this batch. It stays open: Claude may still be working on it, and that costs.");
                continue;
            }
            agreed.insert(id);
        }
        mine.push_back(id);
    }
    return mine;
}

Status ProviderStudio::keepBatchRecord(const mg::ai::BatchRecord& record) {
    if (batchSave_) return batchSave_(record);
    if (const auto at = batch_->places.find(record.key); at != batch_->places.end()) {
        const Status kept = at->second->update(record);
        // MG-4948: the file was deleted, the song is there: the record of a paid batch is written as a new file.
        if (!kept.ok() && kept.error().code == "ws.batch.missing" && at->second->songFolderThere()) return at->second->add(record);
        return kept;
    }
    if (!batch_->song) return Status::fail("batch.no_place", "no place to keep the batch record");
    const Status kept = batch_->song->add(record);
    if (kept.ok()) batch_->places[record.key] = batch_->song;
    return kept;
}

void ProviderStudio::setSongFolder(const QString& folder, bool readOnly) {
    songFolder_ = folder;
    songReadOnly_ = readOnly;
    readSongBatches();
    saveUnsavedBatches();
}

void ProviderStudio::readSongBatches() {
    if (!batch_ && songFolder_.isEmpty()) return;
    Batch& b = batch();
    if (b.busy || (b.shownFolder == songFolder_ && b.shownReadOnly == songReadOnly_)) return;  // busy: called again after the run
    b.shownFolder = songFolder_;
    b.shownReadOnly = songReadOnly_;
    b.song.reset();
    b.damaged.clear();
    if (!songFolder_.isEmpty()) {
        auto& store = b.stores[songFolder_];
        if (!store) store = std::make_shared<mg::ws::BatchStore>(std::filesystem::path(songFolder_.toStdU16String()), !songReadOnly_);
        store->setWritable(!songReadOnly_);
        b.song = store;
        const auto found = store->load();
        for (const std::string& name : found.damaged) b.damaged << QString::fromStdString(name);
        for (const auto& record : found.records) {
            b.places.emplace(record.key, store);
            if (b.sender.resume(record) == mg::ai::BatchState::Uncertain) b.uncertain.insert(record.key);
        }
        bookBatches();
    }
    refresh();
}

// MG-4948: runs at every change of the open song. Writes only while a record is unsaved.
void ProviderStudio::saveUnsavedBatches() {
    if (!batch_ || batch_->busy || batch_->unsaved.isEmpty()) return;
    (void)batch_->sender.saveAgain();
    const QStringList before = batch_->unsaved;
    readUnsavedBatches();
    if (batch_->unsaved != before) refresh();
}

void ProviderStudio::readUnsavedBatches() {
    batch_->unsaved.clear();
    for (const std::string& key : batch_->sender.unsavedRecords()) batch_->unsaved << QStringLiteral("batches/%1.json").arg(QString::fromStdString(key));
}

void ProviderStudio::withdrawBatchOffer() {
    if (batch_) batch_->offerId = 0;
    batchSend_->setEnabled(false);
    batchCollect_->setEnabled(batch_ && !batch_->busy && !batch_->open.empty());
    batchStop_->setEnabled(batch_ && !batch_->busy && !batch_->open.empty());  // MG-3847
}

void ProviderStudio::bookBatches() {
    const auto& attempts = batch_->ledger.attempts();
    mg::ai::BudgetLedger added;
    for (; batch_->bookedAttempts < attempts.size(); ++batch_->bookedAttempts) added.record(attempts[batch_->bookedAttempts]);
    const mg::ai::BudgetTotals& t = added.totals();
    mg::ai::addTotals(batchUsed_, t);
    const auto uncached = mg::ai::uncachedEquivalentOf(added, qt::priceTableFor(prefs_));
    batchUncached_.amount += uncached.amount;
    batchUncached_.notCounted += uncached.notCounted;
    batch_->open = batch_->sender.openBatches();
    batch_->openWorst = batch_->sender.openWorst();
    countOf(mg::ai::ProviderKind::Claude)->setBatches(batchUsed_, batch_->openWorst);  // MG-4735
    readUnsavedBatches();
}

QString ProviderStudio::offerBatch() {
    withdrawBatchOffer();
    if (mode() != Mode::Claude) return tr("The batch route is offered only for Claude. Nothing was sent.");
    const auto cfg = batchConfig();
    if (!cfg) return tr("There is no offer: %1. Nothing was sent.").arg(models_->providerGateReason());
    Batch& b = batch();
    if (!b.damaged.isEmpty())
        return tr("There is no offer: the batch record %1 cannot be read, so what it cost is unknown. Nothing was sent.").arg(b.damaged.join(", "));
    b.route.setConfig(*cfg);
    mg::ai::BatchItem item;
    item.name = "status-check";
    item.request.model = currentModel().toStdString();
    item.request.system = kCheckSystem;
    item.request.turns = {{"user", kCheckUser, {}, {}}};
    item.request.maxTokens = kCheckMaxTokens;
    item.request.content = mg::ai::SongContent::noSong();  // two fixed sentences
    item.request.cachePrefix = models_->providerSettings().cachePrompts;
    b.items = {item};
    b.destination = b.route.destination();
    const mg::ai::BatchOffer o = b.sender.offer(b.items);
    readUnsavedBatches();
    b.offerId = o.id;
    b.offered = {};
    b.offered.requestsSent = o.checked.requests;
    b.offered.inputTokens = o.checked.estimate.inputTokens;
    b.offered.outputTokens = o.checked.estimate.outputTokens;
    if (o.checked.estimate.cost.known) b.offered.knownCost = o.checked.estimate.cost.amount;
    else b.offered.unknownCostAttempts = o.checked.requests;
    batchSend_->setEnabled(o.allowed);
    return QString::fromStdString(o.text()) + (o.allowed ? tr(" Nothing is sent until you press \"Accept and send this batch\".") : QString());
}

QString ProviderStudio::sendBatch() {
    if (!batch_ || batch_->offerId == 0) return tr("Nothing was sent: show the batch offer first.");
    Batch& b = *batch_;
    const int offer = std::exchange(b.offerId, 0);  // whatever happens now, this offer is over
    auto say = [this](const QString& text) {
        refresh();
        return text;
    };
    if (!canKeepBatch()) return say(tr("Nothing was sent: there is no place to keep the batch record. Open a song workspace first."));
    if (const auto paused = qt::paidRequestPause()) return say(QString::fromStdString(*paused));  // MG-4707 FR-008: before consent
    auto cfg = batchConfig();
    if (!cfg || qt::addressOrigin(cfg->baseUrl).toStdString() != b.destination)
        return say(tr("Nothing was sent: the provider settings changed. Show a new offer."));
    // MG-1291: after a switch the recorded grant is not enough; the new recipient is shown before the batch leaves.
    if (const auto request = currentConsentRequest(); request && consent_->isSwitch(*request) && !ensureConsent(*request, tr("a batch of requests")))
        return say(tr("Nothing was sent: the new recipient %1 (model '%2') was not allowed.").arg(request->destination, request->model));
    if (prefs_.inspectPayload) {  // MG-487: only the approved bytes leave
        const PayloadRenderer render = [&](bool, bool) { return qt::previewClaudeBatchPayload(*cfg, b.items, qt::defaultPrivacyPolicy()); };
        const InspectorDecision d = inspectPayload(render);
        if (!d.send) return say(tr("Nothing was sent: the payload was not approved."));
        auto approval = std::make_shared<qt::PayloadApproval>();
        if (auto a = approval->approve(render(d.shareTitle, d.shareTrackNames)); !a)
            return say(tr("Nothing was sent: %1.").arg(QString::fromStdString(a.error().message)));
        cfg->payloadGate = qt::payloadGateFor(approval);
    }
    // MG-4707 FR-008 (research recheck): asked again after the last question, directly before the batch leaves.
    if (const auto paused = qt::paidRequestPause()) return say(QString::fromStdString(*paused));
    b.sendingWith = models_->sessionKeyNumber();  // MG-1302 amendment 001: the key that is noted is the key that is used
    cfg->credential = models_->onlyWithKey(b.sendingWith, cfg->credential);
    b.route.setConfig(*cfg);
    // MG-4735: held in the window's count before it leaves; bookBatches() below puts in place what became of it.
    const auto lim = qt::studioChainLimits(prefs_, qt::parameterLimits(settingsFile_, mg::ai::ProviderKind::Claude));
    if (const auto over = countOf(mg::ai::ProviderKind::Claude)->holdBatch(lim, b.offered))
        return say(tr("Not sent: %1.").arg(QString::fromStdString(mg::ai::limitReachedText(lim, *over, countOf(mg::ai::ProviderKind::Claude)->including(), prefs_.currency.toStdString()))));
    b.sender.accept(offer);
    *stopBatchRequest_ = false;
    b.busy = true;
    const mg::ai::BatchSendResult r = runOffUiThread<mg::ai::BatchSendResult>([&b, offer] { return b.sender.send(offer, b.items); });
    b.busy = false;
    bookBatches();
    if (r.record.state == mg::ai::BatchState::Uncertain) b.uncertain.insert(r.record.key);
    readSongBatches();  // when another song was opened meanwhile
    const QString message = QString::fromStdString(r.message);
    if (r.ok) return say(tr("Sent once: %1. Provider's name for it: %2.").arg(message, QString::fromStdString(r.record.batchId)));
    if (r.record.state == mg::ai::BatchState::Uncertain) return say(tr("Uncertain: %1.").arg(message));
    return say(tr("Not sent or not taken: %1.").arg(message));
}

namespace {
QStringList finishedBatchText(const QString& name, const mg::ai::BatchCollected& c) {
    QStringList said;
    for (const auto& i : c.items) {
        if (i.missing) said << ProviderStudio::tr("Batch %1 is finished, without a result.").arg(name);
        else if (!i.response.ok) said << ProviderStudio::tr("Batch %1 is finished. The request failed: %2.").arg(name, QString::fromStdString(i.response.failure.message));
        else said << ProviderStudio::tr("Batch %1 is finished. Claude answered \"%2\".").arg(name, QString::fromStdString(i.response.text).left(40));
        if (i.servedModel) said << QString::fromStdString(mg::ai::otherModelText(*i.servedModel, c.model));  // MG-1329
    }
    if (!c.unsavedRecord.empty()) said << unsavedRecordText(c.unsavedRecord);  // MG-4948
    return said;
}
}  // namespace

QString ProviderStudio::collectBatches() {
    if (!batch_ || batch_->busy || batch_->open.empty()) return tr("There is no open batch.");
    Batch& b = batch();
    if (!batchConfig()) return tr("The results were not read: %1. The batch stays open.").arg(noBatchReason()) + lostSessionKeyText();
    // MG-1302 amendment 001: never another account's key by itself.
    QStringList said;
    std::set<std::string> agreed;
    const QString keyAsked = models_->keyInUseText();
    const std::uint64_t number = models_->sessionKeyNumber();
    const auto open = batchesForThisKey(said, agreed);
    if (open.empty()) return said.join(QLatin1Char(' '));
    if (!mayAskAboutBatch(tr("the results of an open batch"))) return tr("Nothing was contacted: you did not allow it. The batch stays open.");
    auto cfg = batchConfig();  // read after the question: the person may have changed something meanwhile
    if (!cfg) return tr("The results were not read: %1. The batch stays open.").arg(noBatchReason());
    if (b.busy || b.open.empty()) return tr("There is no open batch.");
    if (models_->sessionKeyNumber() != number || models_->keyInUseText() != keyAsked)
        return tr("The results were not read: %1. The batch stays open.").arg(tr("another Claude key is in use now"));
    cfg->credential = models_->onlyWithKey(number, cfg->credential);
    b.route.setConfig(*cfg);
    *stopBatchRequest_ = false;
    b.busy = true;
    for (const std::string& id : open) {
        const mg::ai::BatchCollected c = runOffUiThread<mg::ai::BatchCollected>([&b, &id] { return b.sender.collect(id); });
        const QString name = QString::fromStdString(id), message = QString::fromStdString(c.message);
        if (!c.ok || c.pending) {
            said << tr("Batch %1 is still open: %2.").arg(name, message);
            if (!c.ok)  // MG-3802 FR-012: a way out when the provider no longer has it
                said << tr("Its record is batches/%1.json in the song's folder. Without that file it no longer counts after a restart.")
                            .arg(QString::fromStdString(b.sender.recordKey(id)));
            continue;
        }
        said << finishedBatchText(name, c);
    }
    b.busy = false;
    bookBatches();
    refresh();
    readSongBatches();
    return said.join(QLatin1Char(' '));
}

// MG-3847 (specs/3847-mg-3847-provider-batch-stop-button): one cancel per open batch, then one read of what the provider
// still returns; the batch is closed and its record says which requests were answered and which were cancelled. Never
// submits anything.
QString ProviderStudio::stopBatches() {
    if (!batch_ || batch_->busy || batch_->open.empty()) return tr("There is no open batch.");
    Batch& b = batch();
    if (!batchConfig()) return tr("The batch was not stopped: %1. The batch stays open.").arg(noBatchReason()) + lostSessionKeyText();
    // MG-1302 amendment 001: never another account's key by itself.
    QStringList said;
    std::set<std::string> agreed;
    const QString keyAsked = models_->keyInUseText();
    const std::uint64_t number = models_->sessionKeyNumber();
    const auto open = batchesForThisKey(said, agreed);
    if (open.empty()) return said.join(QLatin1Char(' '));
    if (!mayAskAboutBatch(tr("stopping an open batch")))
        return tr("Nothing was contacted: you did not allow it. The batch stays open: Claude may still be working on it, and that costs.");
    auto cfg = batchConfig();
    if (!cfg) return tr("The batch was not stopped: %1. The batch stays open.").arg(noBatchReason());
    if (b.busy || b.open.empty()) return tr("There is no open batch.");
    if (models_->sessionKeyNumber() != number || models_->keyInUseText() != keyAsked)
        return tr("The batch was not stopped: %1. The batch stays open.").arg(tr("another Claude key is in use now"));
    cfg->credential = models_->onlyWithKey(number, cfg->credential);
    b.route.setConfig(*cfg);
    *stopBatchRequest_ = false;
    b.busy = true;
    for (const std::string& id : open) {
        const QString name = QString::fromStdString(id);
        if (agreed.count(id) != 0) {  // a stop closes the batch here whatever the provider says, so an account that doesn't know it must not send one
            const mg::ai::BatchCollected seen = runOffUiThread<mg::ai::BatchCollected>([&b, &id] { return b.sender.collect(id); });
            if (!seen.ok) {
                said << tr("Batch %1 was not stopped: %2.").arg(name, QString::fromStdString(seen.message));
                continue;
            }
            if (!seen.pending) {
                said << finishedBatchText(name, seen);
                continue;
            }
        }
        const mg::ai::BatchCollected c = runOffUiThread<mg::ai::BatchCollected>([&b, &id] { return b.sender.cancel(id); });
        if (c.pending || c.code == mg::ai::kBatchUnknownCode) {
            said << tr("Batch %1 was not stopped: %2.").arg(name, QString::fromStdString(c.message));
            continue;
        }
        QStringList answered, cancelled, expired;
        for (const auto& i : c.items) {
            const auto& f = i.response.failure;
            const bool unprocessed = !i.missing && !i.response.ok && mg::ai::sentButNotProcessed(f.code);  // MG-2354: no answer came
            if (unprocessed && f.kind != mg::ai::FailureKind::Cancelled) expired << tr("Batch %1 is finished. The request failed: %2.").arg(name, QString::fromStdString(f.message));
            const bool wasCancelled = i.missing || unprocessed || (!i.response.ok && f.kind == mg::ai::FailureKind::Cancelled);
            (wasCancelled ? cancelled : answered) << QString::fromStdString(i.name);
        }
        const QString none = tr("none");
        said << tr("Batch %1 was stopped. Answered: %2. Cancelled: %3. Nothing was sent again.")
                    .arg(name, answered.isEmpty() ? none : answered.join(QStringLiteral(", ")), cancelled.isEmpty() ? none : cancelled.join(QStringLiteral(", ")));
        said << expired;
        for (const auto& i : c.items)
            if (i.servedModel) said << QString::fromStdString(i.name) + QStringLiteral(": ") + QString::fromStdString(mg::ai::otherModelText(*i.servedModel, c.model));  // MG-1329
        if (!c.unsavedRecord.empty()) said << unsavedRecordText(c.unsavedRecord);
    }
    b.busy = false;
    bookBatches();
    refresh();
    readSongBatches();
    return said.join(QLatin1Char(' '));
}

void ProviderStudio::showEvent(QShowEvent* e) {
    sendReport_->setText(QString::fromStdString(factory_->sendReport().text()));
    readLostSettings();
    QWidget::showEvent(e);
}

void ProviderStudio::readLostSettings() {
    const QStringList lost = qt::loadStudioProviderPrefs(*openSettings(settingsFile_)).unconfirmed;
    if (lost == prefs_.unconfirmed) return;
    prefs_.unconfirmed = lost;
    if (lost.contains(qt::kLostPayload)) prefs_.inspectPayload = true;
    refresh();
}

void ProviderStudio::refresh() {
    const Mode m = mode();
    {
        QSignalBlocker b(mode_);
        mode_->setCurrentIndex(mode_->findData(int(m)));
    }
    status_->setText(statusText());
    lastCheckLabel_->setText(lastCheck_);
    check_->setEnabled(m != Mode::Offline);
    consentLabel_->setText(consentStateText());
    const auto req = currentConsentRequest();
    revoke_->setEnabled(req.has_value());
    if (req) {
        const auto d = mg::ai::retentionDisclosure(m == Mode::Claude ? mg::ai::ProviderKind::Claude : mg::ai::ProviderKind::LocalCompatible,
                                                   qt::capabilitiesFor(models_->providerSettings()).remote);
        retentionNote_->setText(tr("%1 (facts checked on %2). Sent: %3.")
                                    .arg(QString::fromStdString(d.summary), QString::fromStdString(d.checkedOn), req->dataCategories.join(", ")) +
                                (req->localServerLogNote.isEmpty() ? QString() : QStringLiteral(" ") + req->localServerLogNote));
    } else {
        retentionNote_->setText(tr("Nothing is sent in this mode."));
    }
    credentials_->setText(credentialText());
    {
        QSignalBlocker b(accounts_);
        accounts_->clear();
        const auto pool = models_->accountPool();
        const auto emails = pool->emails();
        const auto masks = pool->maskedKeys();
        for (std::size_t i = 0; i < emails.size(); ++i) {
            const QString e = QString::fromStdString(emails[i]);
            accounts_->addItem(QString("%1 (%2)").arg(e, i < masks.size() ? QString::fromStdString(masks[i]) : QString()), e);
        }
        if (models_->hasApiKey()) accounts_->addItem(qt::keyStoreWords(tr("Windows Credential Manager key")), QString(mg::ai::kCredentialManagerAccount));
        const int active = pool->activeIndex();
        if (active >= 0) accounts_->setCurrentIndex(active);
    }
    accounts_->setEnabled(m == Mode::Claude);
    switch_->setEnabled(m == Mode::Claude && accounts_->count() > 0);
    {
        QSignalBlocker b1(keyFilePath_);
        if (keyFilePath_->text().isEmpty()) keyFilePath_->setText(models_->providerSettings().keyFilePath);
    }
    {
        QSignalBlocker b1(maxRequests_), b2(maxTokens_), b3(maxCost_), b4(retention_), b5(shareTitle_), b6(shareTracks_), b7(inspectPayload_),
            b8(allowUnpriced_), b9(batchOptIn_), b10(waitAsAsked_);
        batchOptIn_->setChecked(models_->providerSettings().batchOptIn);
        maxRequests_->setValue(prefs_.budgetMaxRequests);
        maxTokens_->setValue(static_cast<int>(prefs_.budgetMaxTotalTokens));
        maxCost_->setValue(prefs_.budgetMaxCost);
        retention_->setValue(prefs_.transcriptRetentionDays);
        shareTitle_->setChecked(prefs_.shareTitle);
        shareTracks_->setChecked(prefs_.shareTrackNames);
        inspectPayload_->setChecked(prefs_.inspectPayload);
        allowUnpriced_->setChecked(prefs_.allowUnpricedBillable);
        waitAsAsked_->setChecked(prefs_.paceFromHeaders);
    }
    limitsLost_->setText(lostLimitsNote());
    limitsLost_->setVisible(prefs_.limitLost());
    confirmLimits_->setVisible(prefs_.limitLost());
    payloadLost_->setVisible(prefs_.unconfirmed.contains(qt::kLostPayload));
    if (!pricesTyped()) showPrices();
    showPricesNote();
    cost_->setText(costText());
    capLabelName(cost_, tr("Cost estimate and session usage"));  // MG-2787
    sendReport_->setText(QString::fromStdString(factory_->sendReport().text()));
    withdrawBatchOffer();
    batchNote_->setText(batchStateText());
    QString note = !transcriptError_.isEmpty() ? transcriptError_
                   : prefs_.transcriptRetentionDays == 0
                       ? tr("Transcripts are off: no transcript is written.")
                       : tr("Redacted transcripts are kept for %1 days in %2.").arg(prefs_.transcriptRetentionDays).arg(QDir::toNativeSeparators(transcriptDir_));
    if (!expiryNote_.isEmpty()) note += " " + expiryNote_;  // MG-4173: what the last expiry removed, kept or could not delete
    if (heldEntries_ > 0)  // MG-4173: only the entries the person was asked about and said no to
        note += " " + tr("%1 kept because you said no to deleting them on %2; newer entries expire as the setting says. "
                         "\"Delete the kept transcripts\" removes them.")
                          .arg(heldEntries_ == 1 ? tr("1 older transcript entry is") : tr("%1 older transcript entries are").arg(heldEntries_))
                          .arg(localDate(heldSince_));
    deleteHeld_->setVisible(heldEntries_ > 0);
    transcriptNote_->setText(note);
}

QStringList ProviderStudio::priceTexts() const {
    return {priceModel_->text(), inputPrice_->text(), outputPrice_->text(), cacheWritePrice_->text(), cacheReadPrice_->text(), currency_->text()};
}
void ProviderStudio::showPrices() {
    const auto text = [](const std::optional<double>& price) { return price ? QString::number(*price, 'g', 12) : QString(); };
    pricesShown_ = {prefs_.priceModel.isEmpty() ? currentModel() : prefs_.priceModel,
                    text(prefs_.inputPerMTok),
                    text(prefs_.outputPerMTok),
                    text(prefs_.cacheWritePerMTok),
                    text(prefs_.cacheReadPerMTok),
                    prefs_.currency};
    QLineEdit* const fields[] = {priceModel_, inputPrice_, outputPrice_, cacheWritePrice_, cacheReadPrice_, currency_};
    for (int i = 0; i < 6; ++i) fields[i]->setText(pricesShown_[i]);
}
void ProviderStudio::showPricesNote() { pricesNote_->setVisible(pricesTyped()); }

// ---------------- settings ----------------
bool ProviderStudio::setPrices(const QString& model, const QString& inputPerMTok, const QString& outputPerMTok, const QString& currency) {
    auto in = qt::parsePrice(inputPerMTok);
    auto out = qt::parsePrice(outputPerMTok);
    qt::StudioProviderPrefs next = prefs_;
    next.priceModel = model.trimmed();
    next.currency = currency.trimmed().isEmpty() ? QStringLiteral("USD") : currency.trimmed();
    if (in.ok()) next.inputPerMTok = in.value();
    if (out.ok()) next.outputPerMTok = out.value();
    auto v = qt::validateStudioProviderPrefs(next);
    if (!in.ok() || !out.ok() || !v.ok()) {
        const auto& e = !in.ok() ? in.error() : !out.ok() ? out.error() : v.error();
        refresh();
        cost_->setText(tr("Rejected: %1. ").arg(QString::fromStdString(e.message)) + costText());
        capLabelName(cost_, tr("Cost estimate and session usage"));  // MG-2787
        return false;
    }
    edit([&next](qt::StudioProviderPrefs& p) {
        p.priceModel = next.priceModel;
        p.currency = next.currency;
        p.inputPerMTok = next.inputPerMTok;
        p.outputPerMTok = next.outputPerMTok;
    });
    pricesShown_.clear();  // MG-4318: applied: the fields show what is stored
    refresh();
    return true;
}

bool ProviderStudio::setCachePrices(const QString& writePerMTok, const QString& readPerMTok) {
    auto write = qt::parsePrice(writePerMTok);
    auto read = qt::parsePrice(readPerMTok);
    if (!write.ok() || !read.ok()) {
        const auto& e = !write.ok() ? write.error() : read.error();
        refresh();
        cost_->setText(tr("Rejected: %1. ").arg(QString::fromStdString(e.message)) + costText());
        capLabelName(cost_, tr("Cost estimate and session usage"));  // MG-2787
        return false;
    }
    edit([&](qt::StudioProviderPrefs& p) {
        p.cacheWritePerMTok = write.value();
        p.cacheReadPerMTok = read.value();
    });
    pricesShown_.clear();
    refresh();
    return true;
}

bool ProviderStudio::setBudget(int maxRequests, qint64 maxTotalTokens, double maxCost) {
    qt::StudioProviderPrefs next = prefs_;
    next.budgetMaxRequests = maxRequests;
    next.budgetMaxTotalTokens = maxTotalTokens;
    next.budgetMaxCost = maxCost;
    if (!qt::validateStudioProviderPrefs(next).ok()) {
        refresh();
        return false;
    }
    // MG-4318: a limit still as shown was not changed here. MG-4379: a lost limit the person changes is known again; the others stay
    // lost until "Use these limits".
    edit([shown = prefs_, &next](qt::StudioProviderPrefs& p) {
        const auto take = [&](auto limit, QLatin1StringView name) {
            if (next.*limit == shown.*limit) return;
            p.*limit = next.*limit;
            p.unconfirmed.removeAll(name);
        };
        take(&qt::StudioProviderPrefs::budgetMaxRequests, qt::kLostRequests);
        take(&qt::StudioProviderPrefs::budgetMaxTotalTokens, qt::kLostTokens);
        take(&qt::StudioProviderPrefs::budgetMaxCost, qt::kLostCost);
    });
    refresh();
    return true;
}

bool ProviderStudio::setTranscriptRetention(int days) {
    if (!qt::retentionDaysValid(days)) {
        refresh();
        return false;
    }
    {
        // MG-4173: a setting that would delete existing transcripts (a shorter time, 0, or any time while files from an
        // unconfirmed setting remain) says first what it deletes, and deletes only after the person agrees.
        const auto plan = qt::TranscriptStore(transcriptDir_, days, qt::defaultPrivacyPolicy()).planExpiry(clock_());
        if (plan.filesDeleted > 0 || plan.filesShortened > 0 || plan.entriesRemoved > 0) {
            const QString question = retentionQuestion(days, plan);
            asking_ = true;  // while this box is open, the hourly check neither deletes nor asks
            const bool agreed = confirmDelete_ && confirmDelete_(question);
            asking_ = false;
            if (!agreed) {
                expiryNote_ = tr("Retention not changed: nothing was deleted.");
                refresh();  // the box shows the old value again
                return false;
            }
        }
    }
    edit([days](qt::StudioProviderPrefs& p) { p.transcriptRetentionDays = days; }, /*writeRetention=*/true);
    {
        auto st = openSettings(settingsFile_);
        qt::saveRetentionAnswer(*st, days, true);  // the person chose this setting: later expiries under it ask nothing
    }
    expireTranscripts();  // refreshes
    return true;
}

qt::TranscriptExpiry ProviderStudio::expireTranscripts() {
    if (asking_) return {};  // the open question decides first
    heldEntries_ = 0;        // set again below when a no still holds entries back
    const QDateTime now = clock_ ? clock_() : QDateTime::currentDateTimeUtc();
    const auto policy = qt::defaultPrivacyPolicy();
    auto removes = [](const qt::TranscriptExpiry& p) { return p.entriesRemoved > 0 || p.filesDeleted > 0 || p.filesShortened > 0; };
    const auto stored = readRetention();
    if (!stored.stored()) {
        // Rule 1: a setting that was not really stored, or cannot be read, deletes nothing. Said in the note while there
        // are transcripts it would concern; the note holds it once however often the check runs.
        if (removes(qt::TranscriptStore(transcriptDir_, 0, policy).planExpiry(now)))
            expiryNote_ = tr("Transcripts not expired: the stored transcript retention cannot be used (%1); nothing was deleted.")
                              .arg(stored.reason());
        if (transcriptNote_) refresh();
        return {};
    }
    qt::TranscriptStore store(transcriptDir_, stored.days, policy);
    if (stored.confirmedDays != stored.days) {
        // Rule 3: under a setting the person has not confirmed (the first start after the update, or a value changed
        // outside this studio), nothing goes without the person's yes.
        const auto plan = store.planExpiry(now);
        if (!removes(plan)) {
            if (!plan.changedNothing()) expiryNote_ = QDateTime::currentDateTime().toString("HH:mm") + " - " + plan.text();
            if (transcriptNote_) refresh();
            return plan;
        }
        if (stored.declinedDays == stored.days) {
            // Lead ruling (a44 gap): a no holds back only the entries the question named, those dated before the time of
            // the no minus the retention (under "off": all); every newer entry expires as the setting says.
            if (!stored.declinedAt) {
                expiryNote_ = tr("Transcripts not expired: the time of your earlier no cannot be read; nothing was deleted.");
                if (transcriptNote_) refresh();
                return {};
            }
            // The cut-off the question used (under "off" the store holds every entry).
            const QDateTime keepUpTo = stored.declinedAt->addDays(-stored.days);
            auto result = store.expire(now, keepUpTo);
            heldEntries_ = result.entriesHeld;
            heldSince_ = *stored.declinedAt;
            expiryNote_ = result.changedNothing() ? QString() : QDateTime::currentDateTime().toString("HH:mm") + " - " + result.text();
            if (transcriptNote_) refresh();
            return result;
        }
        if (!started_) {  // the studio is still being created: ask once it runs
            QTimer::singleShot(0, this, [this] { expireTranscripts(); });
            return {};
        }
        const int files = plan.filesDeleted + plan.filesShortened;
        const QString question =
            tr("%1 in %2 in %3, dated %4 to %5, %6 under the setting \"%7\". They were kept until now. Delete them? "
               "Musical work is not touched. No keeps these entries, and you are not asked about them again until you change the "
               "setting; newer entries still expire as the setting says.")
                .arg(plan.entriesRemoved == 1 ? tr("1 transcript entry") : tr("%1 transcript entries").arg(plan.entriesRemoved))
                .arg(files == 1 ? tr("1 file") : tr("%1 files").arg(files))
                .arg(QDir::toNativeSeparators(transcriptDir_))
                .arg(localDate(plan.oldestRemoved), localDate(plan.newestRemoved))
                .arg(stored.days == 0 ? tr("would all go") : tr("are older than %1 days and would go").arg(stored.days))
                .arg(stored.days == 0 ? tr("off") : tr("keep for %1 days").arg(stored.days));
        asking_ = true;
        const bool yes = confirmDelete_ && confirmDelete_(question);
        asking_ = false;
        {
            auto st = openSettings(settingsFile_);
            qt::saveRetentionAnswer(*st, stored.days, yes, now);  // a no keeps its time: only these entries are held
        }
        if (!yes) {
            heldEntries_ = plan.entriesRemoved;
            heldSince_ = now;
            expiryNote_.clear();
            if (transcriptNote_) refresh();
            return {};
        }
    }
    auto result = store.expire(now);  // the same moment as the question: only what it counted goes
    if (!result.changedNothing())
        expiryNote_ = QDateTime::currentDateTime().toString("HH:mm") + " - " + result.text();
    if (transcriptNote_) refresh();
    return result;
}

QString ProviderStudio::transcriptNoteText() const { return transcriptNote_ ? transcriptNote_->text() : QString(); }

void ProviderStudio::setSharing(bool title, bool trackNames) {
    edit([shown = prefs_, title, trackNames](qt::StudioProviderPrefs& p) {
        if (title != shown.shareTitle) p.shareTitle = title;
        if (trackNames != shown.shareTrackNames) p.shareTrackNames = trackNames;
    });
    refresh();
}

void ProviderStudio::setWaitAsAsked(bool on) {
    edit([on](qt::StudioProviderPrefs& p) { p.paceFromHeaders = on; });
    refresh();
}

void ProviderStudio::setAllowUnpricedBillable(bool on) {
    edit([on](qt::StudioProviderPrefs& p) { p.allowUnpricedBillable = on; });
    refresh();
}

bool ProviderStudio::takeTypedLimits() {
    bool refused = false;  // every field is checked, so each unfinished one gets its own N1 line
    for (NoLimitField* guard : limitGuards_) {
        const bool now = guard->refuse(), clicked = guard->takeClickRefusal();  // both are asked every time
        refused = refused || now || clicked;
    }
    if (refused) return false;
    for (QAbstractSpinBox* limit : std::initializer_list<QAbstractSpinBox*>{maxRequests_, maxTokens_, maxCost_}) limit->interpretText();
    return true;
}

void ProviderStudio::showLimitRefusal(QAbstractSpinBox* field, const QString& text) {
    if (!limitsRefused_) return;
    if (text.isEmpty()) limitRefusals_.remove(field);
    else limitRefusals_[field] = text;
    QStringList lines;
    for (QAbstractSpinBox* f : std::initializer_list<QAbstractSpinBox*>{maxRequests_, maxTokens_, maxCost_})
        if (limitRefusals_.contains(f)) lines << limitRefusals_.value(f);
    limitsRefused_->setText(lines.join('\n'));
    limitsRefused_->setAccessibleDescription(limitsRefused_->text());  // read by screen readers
    limitsRefused_->setVisible(!lines.isEmpty());
}

void ProviderStudio::confirmLimits() {
    if (!takeTypedLimits()) return;  // MG-4692: nothing is confirmed; a lost limit stays unconfirmed
    edit([shown = prefs_](qt::StudioProviderPrefs& p) {  // the values the person sees, also when another program stored others meanwhile
        p.budgetMaxRequests = shown.budgetMaxRequests;
        p.budgetMaxTotalTokens = shown.budgetMaxTotalTokens;
        p.budgetMaxCost = shown.budgetMaxCost;
        for (const auto name : {qt::kLostRequests, qt::kLostTokens, qt::kLostCost}) p.unconfirmed.removeAll(name);
    });
    refresh();
}

QString ProviderStudio::lostLimitsNote() const {
    if (!prefs_.limitLost()) return {};
    return tr("Not known: %1. What you had set cannot be read, so no paid request is sent. Check the values above (0 = no limit), "
              "change them if needed, then press \"Use these limits\".").arg(qt::lostLimitsText(prefs_));
}

void ProviderStudio::setInspectPayload(bool on) {
    edit([on](qt::StudioProviderPrefs& p) {
        p.inspectPayload = on;
        p.unconfirmed.removeAll(qt::kLostPayload);  // MG-4379
    });
    refresh();
}

void ProviderStudio::setTranscriptDirectory(const QString& dir) {
    transcriptDir_ = dir;
    expiryNote_.clear();  // MG-4173: the note speaks about the new folder only
    expireTranscripts();  // refreshes
}

bool ProviderStudio::agreedToDelete(const std::function<QString()>& question) {
    if (asking_) return false;  // the open question decides first
    for (QString asked = question(); !asked.isEmpty();) {  // empty: nothing would go
        asking_ = true;
        const bool yes = confirmDelete_ && confirmDelete_(asked);
        asking_ = false;
        if (!yes) {
            expiryNote_ = tr("Nothing was deleted.");
            refresh();
            return false;
        }
        // A reply can have written a transcript while the box was open: a yes counts only for what the box named.
        const QString now = question();
        if (now == asked) break;
        asked = now;
    }
    return true;
}

QString ProviderStudio::retentionQuestion(int days, const qt::TranscriptExpiry& plan) const {
    return tr("Keeping transcripts for %1 deletes %2 transcript file(s) and shortens %3, removing %4 entr(y/ies) from %5 now, "
              "dated %6 to %7. Musical work is not touched. Delete them?")
        .arg(days == 0 ? tr("0 days (off)") : tr("%1 days").arg(days))
        .arg(plan.filesDeleted)
        .arg(plan.filesShortened)
        .arg(plan.entriesRemoved)
        .arg(QDir::toNativeSeparators(transcriptDir_))
        .arg(localDate(plan.oldestRemoved), localDate(plan.newestRemoved));
}

QString ProviderStudio::deletionQuestion(bool all, int retentionDays) const {
    const auto plan = qt::TranscriptStore(transcriptDir_, all ? 0 : retentionDays, qt::defaultPrivacyPolicy())  // 0 days: every entry counts
                          .planExpiry(clock_ ? clock_() : QDateTime::currentDateTimeUtc());
    if (plan.filesDeleted + plan.filesShortened == 0) return {};
    if (all)
        return tr("Delete all %1 stored transcripts? MidiGenesis can't bring them back. The music, its history, candidates and the audit "
                  "records are kept.").arg(plan.entriesRemoved);
    const QString folder = QDir::toNativeSeparators(transcriptDir_);
    const auto files = [](int n) { return n == 1 ? tr("1 file") : tr("%1 files").arg(n); };
    const auto are = [](int n) { return n == 1 ? tr("is") : tr("are"); };
    const bool one = plan.entriesRemoved == 1;
    const QString first = localDate(plan.oldestRemoved), last = localDate(plan.newestRemoved);
    QString text = one ? tr("Delete 1 kept transcript entry now? ") : tr("Delete %1 kept transcript entries now? ").arg(plan.entriesRemoved);
    if (plan.filesDeleted == 0) {
        text += tr("%1 in %2 %3 shortened. ").arg(files(plan.filesShortened), folder, are(plan.filesShortened));
    } else {
        text += tr("%1 in %2 %3 deleted").arg(files(plan.filesDeleted), folder, are(plan.filesDeleted));
        if (plan.filesShortened > 0) text += tr(" and %1 %2 shortened").arg(plan.filesShortened).arg(are(plan.filesShortened));
        text += tr(". ");
    }
    text += (one ? tr("The entry is") : tr("The entries are")) + (first == last ? tr(" dated %1. ").arg(first) : tr(" dated %1 to %2. ").arg(first, last));
    return text + (one ? tr("MidiGenesis can't bring it back. ") : tr("MidiGenesis can't bring them back. ")) + tr("Musical work is not touched.");
}

qt::TranscriptExpiry ProviderStudio::deleteKeptTranscripts() {
    // The person's own action on the kept entries: the setting counts as confirmed, and they expire as it says.
    const auto stored = readRetention();
    if (!stored.stored() || heldEntries_ <= 0) return {};
    if (!agreedToDelete([this, days = stored.days] { return deletionQuestion(false, days); })) return {};
    {
        auto st = openSettings(settingsFile_);
        qt::saveRetentionAnswer(*st, stored.days, true);
    }
    return expireTranscripts();
}

int ProviderStudio::deleteAllTranscripts() {
    if (!agreedToDelete([this] { return deletionQuestion(true, 0); })) return 0;
    qt::TranscriptStore store(transcriptDir_, prefs_.transcriptRetentionDays, qt::defaultPrivacyPolicy());
    const int n = store.deleteAll();
    // MG-4173: name what stays: studio transcripts that could not be deleted, and files that are not studio transcripts.
    // gate 12 list, A32 (decision 476); the files are counted, which can differ from the transcripts the question counted
    QString note = n == 1 ? tr("Deleted: 1 transcript file.") : tr("Deleted: %1 transcript files.").arg(n);
    QStringList stuck;
    for (const auto& id : store.sessions()) stuck << id + ".json";
    const auto rest = store.planExpiry(clock_ ? clock_() : QDateTime::currentDateTimeUtc());
    if (stuck.isEmpty()) heldEntries_ = 0;  // MG-4965: the kept ones went too
    stuck << rest.failed;  // files that could not even be read
    if (!stuck.isEmpty()) note += " " + tr("Could not be deleted: %1.").arg(stuck.join(", "));
    if (!rest.foreign.isEmpty()) note += " " + tr("Not studio transcripts, left in place: %1.").arg(rest.foreign.join(", "));
    expiryNote_ = note;
    refresh();
    return n;
}

// ---------------- consent and credentials ----------------
void ProviderStudio::revokeConsent() {
    const auto req = currentConsentRequest();
    if (!req) return refresh();
    const QString model = mode() == Mode::Claude ? req->model : QString();  // the AI verbs build on the Claude consent of their model
    const bool other = !model.isEmpty() && otherWays_.hasConsent && otherWays_.hasConsent(model);
    const auto r = consent_->revoke(*req);
    const QString taken = model.isEmpty()  // a local server: the AI verbs have no consent there
                              ? tr("The consent for %1 (model '%2') was taken back. The next request asks again.")
                              : tr("The consent for %1 (model '%2') was taken back, also for the AI verbs with this model. The next request asks again.");
    sayRevoked(r, taken.arg(req->providerName, req->model), model, other, false);
}

void ProviderStudio::revokeAllConsent() {
    const SongBatches batches = songBatchesHere();
    const bool other = (otherWays_.hasConsent && otherWays_.hasConsent({})) || batches.approved;
    const auto r = consent_->revokeAll();
    sayRevoked(r, tr("All consents were taken back: AI providers, AI verbs, Claude Code and approved song batches. The next request asks again."), {},
               other, true);
}

void ProviderStudio::sayRevoked(const qt::WithdrawalResult& r, const QString& taken, const QString& model, bool hadOther, bool all) {
    OtherWays::Done done;
    if (otherWays_.obey && (all || !model.isEmpty())) done = otherWays_.obey(model);
    WithdrawalSaid s;
    s.button = (all ? revokeAll_ : revoke_)->text();
    s.taken = taken;
    if (r.notStored) s.notStored = QString::fromStdString(r.notStored->message);
    s.hadConsent = r.hadConsent || hadOther;
    if (!r.leftover.isEmpty()) s.leftovers << r.leftover;
    s.leftovers << done.leftovers;
    s.stopped = r.stopped || done.stopped;
    // This page's own request about a batch. It goes to Claude, so only a withdrawal for Claude, or of everything, stops it.
    const bool claude = all || !model.isEmpty();
    if (claude && batch_ && batch_->busy) {
        *stopBatchRequest_ = true;
        s.stopped = true;
    }
    s.songBatchRuns = all && songBatchesHere().running;  // in the studio a song batch runs over Claude Code only
    s.batchAtProvider = claude && batch_ && !batch_->open.empty();
    withdrawalOpen_ = s.notStored.has_value();
    refresh();
    sayOn(revoked_, withdrawalText(s));
}

QString ProviderStudio::revokedText() const { return revoked_->text(); }

bool ProviderStudio::mayAskAboutBatch(const QString& feature) {
    const auto request = currentConsentRequest();
    return request && ensureConsent(*request, feature);
}

bool ProviderStudio::loadKeyFile(const QString& path) {
    const bool ok = models_->loadKeyFile(path);
    keyFilePath_->setText(models_->providerSettings().keyFilePath);
    refresh();
    return ok;
}

bool ProviderStudio::switchAccount(const QString& selection) {
    if (selection.isEmpty()) return false;
    const bool ok = models_->switchAccount(selection);
    if (ok) lastNotice_.reset();
    refresh();
    return ok;
}

bool ProviderStudio::ensureConsent(const qt::ConsentRequest& request, const QString& feature) {
    if (!withdrawalOpen_) sayOn(revoked_, {});  // the next action on this page: the line has done its work; one about a withdrawal that failed stays
    const auto ask = [this](const qt::ConsentRequest& r) {
        ++prompts_;
        if (prompter_) return prompter_(r);
        ConsentDialog dlg(r, this);
        dlg.exec();
        return dlg.chosenScope();
    };
    return confirmRecipient(*consent_, request, true, feature, ask, this) != qt::ConsentScope::None;  // MG-1291
}

// ---------------- the one provider action ----------------
ProviderStudio::Outcome ProviderStudio::checkStatus() {
    if (!takeTypedLimits()) return Outcome::Gated;  // MG-4692: nothing is sent; N1 names the field
    const Mode m = mode();
    if (m == Mode::Offline) {
        setLastCheck(tr("Not sent: the studio is offline; choose a provider first."));
        return Outcome::Gated;
    }
    if (m == Mode::Mock) return runMock();
    const QString why = models_->providerGateReason();
    if (!why.isEmpty()) {
        setLastCheck(tr("Not sent: %1.").arg(why));
        return Outcome::Gated;
    }
    // MG-4707 FR-008: a real test call waits before consent; the mock one runs. MG-4650 ruling 483: two fixed sentences, not the song,
    // so a read-only song doesn't hold it.
    if (const auto paused = qt::pauseUnlessReadOnly(false)) {
        setLastCheck(QString::fromStdString(*paused));
        return Outcome::Failed;
    }
    const qt::ConsentRequest request = qt::consentRequestFor(models_->providerSettings());
    if (!ensureConsent(request, tr("checking the connection"))) {
        setLastCheck(tr("Not sent: consent was declined for %1 (model '%2').").arg(request.destination, request.model));
        return Outcome::ConsentDeclined;
    }
    return runProvider(m);
}

ProviderStudio::Outcome ProviderStudio::runMock() {
    mg::ai::StructuredResponse scripted;
    scripted.ok = true;
    scripted.text = "OK";
    mg::ai::ScriptedModelProvider mock("mock", mg::ai::localCompatibleCapabilities(false), {scripted});
    mg::ai::StructuredRequest req;
    req.model = "mock";
    req.system = kCheckSystem;
    req.turns = {{"user", kCheckUser, {}, {}}};
    req.maxTokens = kCheckMaxTokens;
    req.content = mg::ai::SongContent::noSong();  // two fixed sentences
    const auto r = mock.send(req);
    setLastCheck(tr("Mock reply (scripted, not a real model): %1. Nothing was contacted.")
                     .arg(r.ok ? QString::fromStdString(r.text) : QString::fromStdString(r.failure.message)));
    return Outcome::Mock;
}

ProviderStudio::Outcome ProviderStudio::runProvider(Mode m) {
    // MG-4707 ruling 369: a Claude call also waits while the song has no folder; a local one asks only about saving.
    if (const auto paused = qt::pauseUnlessReadOnly(m == Mode::Claude)) {  // FR-008: before payload approval and consent
        setLastCheck(QString::fromStdString(*paused));
        return Outcome::Failed;
    }
    const auto& ps = models_->providerSettings();
    // Session budget: a used-up dimension needs an explicit approval for this one attempt (fail closed without one).
    // MG-4735: with what the window's other pages and the batches used (MG-3801: an open batch at its worst case); the chain
    // below holds the check in the same count before it is sent.
    const auto way = m == Mode::Claude ? mg::ai::ProviderKind::Claude : mg::ai::ProviderKind::LocalCompatible;
    const mg::ai::BudgetTotals all = countOf(way)->totals();
    const int spentRequests = all.requestsSent;
    const qint64 spentTokens = all.inputTokens + all.outputTokens;
    const double spentCost = all.knownCost;
    const mg::ai::BudgetLimits lim = qt::studioChainLimits(prefs_, qt::parameterLimits(settingsFile_, way));
    // MG-4379: a lost limit stops a paid check before anything is shown or built. The budget layer refuses it once more.
    if (!lim.unconfirmed.empty() && !qt::endpointIsLoopback(m == Mode::Claude ? ps.claudeEndpoint : ps.localEndpoint)) {
        setLastCheck(tr("Not sent: %1.").arg(QString::fromStdString(mg::ai::limitsUnconfirmedText(lim.unconfirmed))));
        return Outcome::Failed;
    }
    std::optional<mg::ai::OverCapRequest> over;
    if (lim.maxRequests > 0 && spentRequests >= lim.maxRequests)
        over = mg::ai::OverCapRequest{mg::ai::BudgetDimension::Requests, double(lim.maxRequests), double(spentRequests), 1, 0, "session request limit reached"};
    else if (lim.maxTotalTokens > 0 && spentTokens >= lim.maxTotalTokens)
        over = mg::ai::OverCapRequest{mg::ai::BudgetDimension::TotalTokens, double(lim.maxTotalTokens), double(spentTokens), kCheckMaxTokens, 0,
                                      "session token limit reached"};
    else if (lim.maxCost > 0 && spentCost >= lim.maxCost)
        over = mg::ai::OverCapRequest{mg::ai::BudgetDimension::Cost, lim.maxCost, spentCost, 0, 0, "session cost limit reached"};
    const bool approvedOver = over && approver_ && approver_(*over);
    if (over && !approvedOver) {
        setLastCheck(tr("Not sent: %1.").arg(QString::fromStdString(mg::ai::limitReachedText(lim, *over, countOf(way)->including(), prefs_.currency.toStdString()))));
        return Outcome::Failed;
    }
    mg::ai::BudgetLimits call;
    call.maxRateLimitRetries = 0;  // a status check never waits and retries
    call.unconfirmed = lim.unconfirmed;  // MG-4379
    if (!approvedOver) {
        call.maxRequests = lim.maxRequests;
        call.maxTotalTokens = lim.maxTotalTokens;
        call.maxCost = lim.maxCost;
        call.requestsPlace = lim.requestsPlace;
        call.totalTokensPlace = lim.totalTokensPlace;
        call.costPlace = lim.costPlace;
    }

    auto policy = qt::defaultPrivacyPolicy();
    policy.shareTitle = prefs_.shareTitle;
    policy.shareTrackNames = prefs_.shareTrackNames;
    mg::ai::StructuredRequest req;
    req.model = currentModel().toStdString();
    req.system = kCheckSystem;
    req.turns = {{"user", kCheckUser, {}, {}}};
    req.maxTokens = kCheckMaxTokens;
    req.content = mg::ai::SongContent::noSong();  // two fixed sentences
    const qt::ConsentRequest consentReq = qt::consentRequestFor(ps);
    qt::ConsentCheck check = qt::consentCheckFor(*consent_, consentReq);

    // MG-482: one shared pipeline (validation -> audit -> privacy -> budget -> [Claude: account failover] -> adapter).
    // Consent stays the embedded check for this exact destination and model (asked for above, stricter than the
    // adapter minimum).
    // MG-4036 send-rights: no-opened-song: the provider check sends a fixed short text, never a song.
    qt::ProviderChainOptions o;
    o.liveNetwork = qt::perUserNetworkSettingsSource(settingsFile_);  // MG-4227: each request is judged against the person's current network settings (MG-2335)
    o.entry = qt::ProviderEntryPoint::ProviderStudioCheck;
    o.privacy = policy;
    o.budget = call;
    o.prices = qt::priceTableFor(prefs_);
    o.unpricedApproved = prefs_.allowUnpricedBillable;  // RP-179 C12-R1: the recorded approval, never automatic
    o.approver = onThreadOf(this, approver_);  // MG-547: the request runs on a worker; approvals stay on this thread
    if (m == Mode::Claude) {
        auto cfg = models_->claudeConfig(check);
        if (!cfg) {
            setLastCheck(tr("Not sent: %1.").arg(models_->providerGateReason()));
            return Outcome::Gated;
        }
        auto pool = models_->accountPool();
        o.claude = *cfg;
        o.accounts = pool;
        o.accountNotices = onThreadOf(this, std::function<void(const mg::ai::AccountNotice&)>([this](const mg::ai::AccountNotice& n) {
            lastNotice_ = n;
            models_->showAccountNotice(n);
        }));
        o.accountLabel = [pool] { return pool->activeEmail(); };
    } else {
        qt::LlmEndpointConfig cfg = qt::localConfigFrom(ps, models_->networkSettings(), check);
        cfg.maxTokens = kCheckMaxTokens;
        o.local = cfg;
    }
    // MG-487: with "Show the payload before sending", only the payload the musician approved can be transmitted.
    std::shared_ptr<qt::PayloadApproval> approval;
    if (prefs_.inspectPayload) {
        approval = std::make_shared<qt::PayloadApproval>();
        o.payloadApproval = approval;
    }
    if (songRecord_) songRecord_(o, "status_check");  // MG-4287: entered before it is sent
    o.spendCount = countOf(way);
    auto built = factory_->build(std::move(o));
    if (!built) {
        setLastCheck(tr("Not sent: %1.").arg(QString::fromStdString(built.error().message)));
        return Outcome::Gated;
    }
    qt::ProviderChain& chain = *built.value();
    if (approval) {
        // The check request carries no song data, so the sharing choices do not change this payload; they are still
        // offered (and saved) so the musician sees what they govern.
        const PayloadRenderer render = [&chain, &req](bool, bool) { return chain.previewPayload(req); };
        const InspectorDecision d = inspectPayload(render);
        if (d.shareTitle != prefs_.shareTitle || d.shareTrackNames != prefs_.shareTrackNames) setSharing(d.shareTitle, d.shareTrackNames);
        if (!d.send) {
            setLastCheck(tr("Not sent: the payload was not approved."));
            return Outcome::PayloadDeclined;
        }
        if (auto a = approval->approve(chain.previewPayload(req)); !a) {
            setLastCheck(tr("Not sent: %1.").arg(QString::fromStdString(a.error().message)));
            return Outcome::Gated;
        }
    }
    // MG-4707 FR-008 (research recheck): asked again after the consent and payload windows, directly before the call leaves.
    if (const auto paused = qt::pauseUnlessReadOnly(m == Mode::Claude)) {
        setLastCheck(QString::fromStdString(*paused));
        return Outcome::Gated;
    }
    // MG-547: the request runs on a worker thread while this thread keeps painting (input excluded until it returns).
    const mg::ai::StructuredResponse r = runOffUiThread<mg::ai::StructuredResponse>([&chain, &req] { return chain.send(req); });
    // MG-3943: this call's own audit record (written by the audit layer, success or failure); no request is made here.
    if (!chain.audit().records.empty()) reasoningVerdict_->setText(reasoningVerdictLine(chain.audit().records.back()));
    const std::string providerName = chain.name();
    const mg::ai::BudgetTotals totals = chain.budgetLedger().totals();

    const QString name = QString::fromStdString(providerName);
    if (!r.ok) {
        const bool budget = r.failure.kind == mg::ai::FailureKind::LimitExceeded;
        const QString msg = QString::fromStdString(mg::ai::messageWithRemedy(r.failure));  // MG-1303
        const auto& known = mg::shell::knownRecoveryCodes();
        if (r.failure.code.rfind("budget.persistent", 0) == 0)  // MG-4287
            setLastCheck(tr("Not sent: the request could not be entered in the song's cost record; nothing was sent."));
        else if (r.failure.code.rfind("net.", 0) == 0 && std::find(known.begin(), known.end(), r.failure.code) != known.end()) {
            // MG-3461: a network refusal reads the recovery catalogue's cause and action (fixed text: no address, key or
            // payload); the code goes on the line, the transport's own text only to the log.
            setLastCheck(tr("Failed: %1 (%2)").arg(QString::fromStdString(mg::shell::recoveryText(mg::shell::recoveryMessage(r.failure.code))),
                                                  QString::fromStdString(r.failure.code)));
            qInfo().noquote() << "Provider check:" << QString::fromStdString(r.failure.code) << msg << name;
        } else setLastCheck(budget ? tr("Not sent (budget): %1").arg(msg) : tr("Failed: %1 (%2).").arg(msg, name));
        return Outcome::Failed;
    }
    const QString reply = QString::fromStdString(r.text).left(40);
    // MG-3798: which model answered beside the one asked for; a silent answer is never shown as the asked model.
    const QString asked = QString::fromStdString(req.model), served = QString::fromStdString(r.model);
    const bool pinned = m == Mode::Claude && !asked.isEmpty() && models_->providerSettings().claudePinnedModel == asked;
    QString models = served.isEmpty() ? tr("served model not reported") : tr("served model '%1'").arg(served);
    models += (pinned ? tr(", pinned model '%1'") : tr(", requested model '%1'")).arg(asked);
    if (!served.isEmpty() && served != asked) models += tr(": they differ");
    setLastCheck(tr("Reachable: %1 answered (%2, %3 input / %4 output tokens). The reply \"%5\" is shown only as a connectivity check.")
                     .arg(name, models)
                     .arg(r.usage.inputTokens)
                     .arg(r.usage.outputTokens)
                     .arg(reply));
    recordTranscript(name, currentModel(), QString("%1\n%2").arg(kCheckSystem, kCheckUser), QString::fromStdString(r.text));
    return Outcome::Done;
}

ProviderStudio::InspectorDecision ProviderStudio::inspectPayload(const PayloadRenderer& render) {
    if (inspector_) return inspector_(render, prefs_.shareTitle, prefs_.shareTrackNames);
    PayloadInspectorDialog dlg(this);
    dlg.setRenderer(render);
    dlg.setSharing(prefs_.shareTitle, prefs_.shareTrackNames);
    dlg.exec();
    return {dlg.sendChosen(), dlg.shareTitle(), dlg.shareTrackNames()};
}

void ProviderStudio::recordTranscript(const QString& provider, const QString& model, const QString& request, const QString& response) {
    const auto stored = readRetention();  // MG-4173: another window may have switched transcripts off
    if (prefs_.transcriptRetentionDays <= 0) return;  // off: nothing is written
    if (!stored.stored()) {
        transcriptError_ = tr("Transcript not written: the stored transcript retention cannot be used (%1).").arg(stored.reason());
        refresh();
        return;
    }
    auto policy = qt::defaultPrivacyPolicy();
    qt::TranscriptStore store(transcriptDir_, prefs_.transcriptRetentionDays, policy);
    qt::TranscriptEntry e;
    e.sessionId = sessionId_;
    e.at = QDateTime::currentDateTimeUtc();
    e.provider = provider;
    e.model = model;
    e.request = request;
    e.response = response;
    auto w = store.append(e);
    transcriptError_ = w.ok() ? QString() : tr("Transcript not written: %1").arg(QString::fromStdString(w.error().message));
    expireTranscripts();  // MG-4173: after each write; refreshes
}

}  // namespace mg::gui
