// MG-591 AI settings page (see the header).
#include "ai_settings_page.h"

#include <QCheckBox>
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
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/payload.h"

namespace mg::gui {

namespace {
std::unique_ptr<QSettings> openSettings(const QString& file) {
    return std::unique_ptr<QSettings>(file.isEmpty() ? new QSettings() : new QSettings(file, QSettings::IniFormat));
}
QPushButton* button(QWidget* parent, const QString& text, const QString& accessible) {
    auto* b = new QPushButton(text, parent);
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
    auto* replace = button(claude, tr("Replace key"), tr("Store the pasted key in Windows Credential Manager"));
    replace->setObjectName(QStringLiteral("aiKeyReplace"));
    auto* test = button(claude, tr("Test key"), tr("Check the stored key with Claude"));
    test->setObjectName(QStringLiteral("aiKeyTest"));
    auto* remove = button(claude, tr("Remove key"), tr("Delete the stored key from Windows Credential Manager"));
    remove->setObjectName(QStringLiteral("aiKeyRemove"));
    connect(replace, &QPushButton::clicked, this, [this] { replaceKey(key_->text()); });
    connect(test, &QPushButton::clicked, this, [this] { testKey(); });
    connect(remove, &QPushButton::clicked, this, [this] { removeKey(); });
    keyRow->addWidget(replace);
    keyRow->addWidget(test);
    keyRow->addWidget(remove);
    keyStatus_ = new QLabel(claude);
    keyStatus_->setObjectName(QStringLiteral("aiKeyStatus"));
    keyStatus_->setWordWrap(true);
    keyStatus_->setFocusPolicy(Qt::TabFocus);
    pin_ = new QLineEdit(claude);
    pin_->setObjectName(QStringLiteral("aiClaudePinnedModel"));
    pin_->setAccessibleName(tr("Pinned Claude model id (empty: the newest Opus available to the key)"));
    pin_->setPlaceholderText(tr("Pin a model id, or leave empty for the newest Opus"));
    connect(pin_, &QLineEdit::editingFinished, this, [this] {
        if (pin_->text().trimmed() != settings_.claudePinnedModel) setPinnedModel(pin_->text());
    });
    cform->addWidget(keyState_);
    cform->addWidget(key_);
    cform->addLayout(keyRow);
    cform->addWidget(pin_);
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

    // What is sent and to whom.
    auto* priv = new QGroupBox(tr("What is sent and to whom"), this);
    priv->setObjectName(QStringLiteral("aiSettingsPrivacy"));
    auto* pcol = new QVBoxLayout(priv);
    privacy_ = new QPlainTextEdit(priv);
    privacy_->setObjectName(QStringLiteral("aiPrivacySummary"));
    privacy_->setReadOnly(true);
    privacy_->setAccessibleName(tr("What is sent and to whom"));
    privacy_->setTabChangesFocus(true);
    statisticsOnly_ = new QCheckBox(tr("Share &statistics only (no notes, plan text or motifs)"), priv);
    statisticsOnly_->setObjectName(QStringLiteral("aiStatisticsOnly"));
    statisticsOnly_->setAccessibleName(tr("Share statistics only"));
    statisticsOnly_->setAccessibleDescription(tr("When on, AI roles get counts, ranges, chords and sections of the song, but none of its notes."));
    connect(statisticsOnly_, &QCheckBox::toggled, this, [this](bool on) { setStatisticsOnly(on); });
    pcol->addWidget(statisticsOnly_);
    pcol->addWidget(privacy_);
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
    auto st = openSettings(deps_.settingsFile);
    settings_ = qt::loadProviderSettings(*st);
    pin_->setText(settings_.claudePinnedModel);
    endpoint_->setText(settings_.localEndpoint);
    model_->setText(settings_.localModel);
    context_->setValue(settings_.local.contextTokens);
    showGrammarOptions();
    const QSignalBlocker block(statisticsOnly_);
    statisticsOnly_->setChecked(settings_.statisticsOnly);
}

void AiSettingsPage::saveSettings() {
    showGrammarOptions();  // a new server address drops what was said about the old one
    auto st = openSettings(deps_.settingsFile);
    qt::saveProviderSettings(*st, settings_);
    st->sync();
    emit settingsChanged();
}

void AiSettingsPage::refreshKeyState() {
    keyState_->setText(qt::keyStateText(account_->keyState()));
    keyState_->setAccessibleDescription(keyState_->text());
}

QString AiSettingsPage::keyStatus() const { return keyStatus_->text(); }
QString AiSettingsPage::localStatus() const { return localStatus_->text(); }
QString AiSettingsPage::privacyText() const { return privacy_->toPlainText(); }

QString AiSettingsPage::setPinnedModel(const QString& id) {
    QString text;
    if (id.trimmed().isEmpty()) {
        settings_.claudePinnedModel.clear();
        saveSettings();
        text = tr("No model is pinned: Connect picks the newest Opus model available to the key.");
    } else if (auto v = qt::validateModelId(id); v.ok()) {
        settings_.claudePinnedModel = v.value();
        saveSettings();
        text = tr("Pinned model %1: Connect uses exactly this model, or stops if the key cannot use it (no other model "
                  "is chosen).").arg(v.value());
    } else {
        text = tr("The pinned model was not changed: %1").arg(QString::fromStdString(v.error().message));
    }
    pin_->setText(settings_.claudePinnedModel);
    keyStatus_->setText(text);
    post(text, false);
    return text;
}

QString AiSettingsPage::setStatisticsOnly(bool on) {
    settings_.statisticsOnly = on;
    saveSettings();
    {
        const QSignalBlocker block(statisticsOnly_);
        statisticsOnly_->setChecked(on);
    }
    refreshPrivacy();
    const QString text = on ? tr("Statistics only: the song's notes are not shared with a model. This applies from the next request or session.")
                            : tr("AI roles may read the song's notes again. This applies from the next request or session.");
    post(text, false);
    return text;
}

void AiSettingsPage::showGrammarOptions() {
    const QSignalBlocker server(grammarServer_), plans(grammarPlans_);
    grammarServer_->setChecked(settings_.local.supportsGrammar);
    grammarPlans_->setChecked(settings_.local.constrainPlans);
}

QString AiSettingsPage::setGrammarOptions(bool serverAccepts, bool constrainPlans) {
    settings_.local.supportsGrammar = serverAccepts;
    settings_.local.constrainPlans = constrainPlans;
    saveSettings();
    const QString text = !constrainPlans ? tr("Plans are not constrained to the grammar.")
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
    if (r.ok()) text = tr("The new key is stored in %1. Test it to check it with Claude.").arg(account_->backendName());
    else text = tr("The key was not stored: %1").arg(qt::redactSecrets(QString::fromStdString(r.error().message), {key}));
    keyStatus_->setText(text);
    refreshKeyState();
    post(text, !r.ok());
    return text;
}

QString AiSettingsPage::testKey() {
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

QString AiSettingsPage::removeKey() {
    const auto r = account_->removeKey();
    QString text;
    if (!r.ok()) text = tr("The key could not be removed: %1").arg(QString::fromStdString(r.error().message));
    else if (r.value()) text = tr("The key was deleted from %1. Claude stays off until you add a key.").arg(account_->backendName());
    else text = tr("No key was stored; nothing to remove.");
    keyStatus_->setText(text);
    refreshKeyState();
    refreshPrivacy();
    post(text, !r.ok());
    return text;
}

QString AiSettingsPage::saveLocalConnection() {
    const auto r = account_->updateLocalConnection(settings_, endpoint_->text(), model_->text(), context_->value());
    QString text;
    if (r.ok()) {
        settings_ = r.value();
        saveSettings();
        text = tr("Local connection saved: %1 at %2.").arg(settings_.localModel, settings_.localEndpoint);
    } else {
        text = tr("Not saved: %1").arg(QString::fromStdString(r.error().message));
    }
    localStatus_->setText(text);
    refreshPrivacy();
    post(text, !r.ok());
    return text;
}

QString AiSettingsPage::removeLocalConnection() {
    bool tokenDeleted = false;
    settings_ = account_->removeLocalConnection(settings_, &tokenDeleted);
    saveSettings();
    endpoint_->clear();
    model_->clear();
    context_->setValue(0);
    offer_.reset();
    useDetected_->setEnabled(false);
    const QString text = tokenDeleted ? tr("Local connection removed, and its token was deleted from %1.").arg(account_->backendName())
                                      : tr("Local connection removed.");
    localStatus_->setText(text);
    refreshPrivacy();
    post(text, false);
    return text;
}

bool AiSettingsPage::detectLocalModel() {
    qt::LocalDetectOptions o;
    o.trigger = qt::ProbeTrigger::AiSettingsOpened;
    o.configuredEndpoint = endpoint_->text().trimmed().isEmpty() ? settings_.localEndpoint : endpoint_->text().trimmed();
    o.consentPolicy.loopback = settings_.loopbackConsent;
    auto store = store_;
    o.tokenFor = [store](const QString& base) { return qt::makeCompatibleTokenSource(store, qt::compatibleTokenTarget(base)); };
    if (detector_->running()) return false;
    localStatus_->setText(tr("Looking for a local model on this computer (127.0.0.1 only)..."));
    return detector_->start(o);
}

void AiSettingsPage::onDetected(const qt::LocalDetectResult& r) {
    offer_ = r.offer;
    useDetected_->setEnabled(offer_.has_value());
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
        text = r.detail.isEmpty() ? qt::detectStateText(r.state) : r.detail;
    }
    localStatus_->setText(text);
    post(text, false);
}

QString AiSettingsPage::useDetectedModel() {
    if (!offer_) return localStatus_->text();
    settings_ = qt::applyLocalOffer(settings_, *offer_);
    saveSettings();
    endpoint_->setText(settings_.localEndpoint);
    model_->setText(settings_.localModel);
    context_->setValue(settings_.local.contextTokens);
    const QString text = tr("Using local model %1. Nothing was sent; the values stay editable here.").arg(settings_.localModel);
    localStatus_->setText(text);
    refreshPrivacy();
    post(text, false);
    return text;
}

void AiSettingsPage::refreshPrivacy() {
    const auto policy = deps_.privacyPolicy ? deps_.privacyPolicy() : qt::defaultPrivacyPolicy();
    const auto summary = mg::ai::describeWhatIsSent(qt::privacyInputFor(settings_, policy));
    privacy_->setPlainText(QString::fromStdString(mg::ai::privacySummaryText(summary)));
}

void AiSettingsPage::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    if (deps_.detectOnOpen && !detectedOnce_) {
        detectedOnce_ = true;
        (void)detectLocalModel();  // opening the AI settings is the person's request to look (MG-589)
    }
}

}  // namespace mg::gui
