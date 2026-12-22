// MG-591 AI settings page (see the header).
#include "ai_settings_page.h"
#include "cli_route_settings_panel.h"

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
#include <QSpinBox>
#include <QTimer>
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
    auto st = openSettings(deps_.settingsFile);
    settings_ = qt::loadProviderSettings(*st);
    pin_->setText(settings_.claudePinnedModel);
    endpoint_->setText(settings_.localEndpoint);
    model_->setText(settings_.localModel);
    context_->setValue(settings_.local.contextTokens);
}

void AiSettingsPage::saveSettings() {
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
    shown_ = summary;  // MG-3942: the notice now on screen; any mark is cleared
    announced_.clear();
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
    for (const auto& id : mg::ai::noticeStaleIds(shown_, qt::privacyInputFor(settings_, policy))) ids << QString::fromStdString(id);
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
    (void)checkNotice();  // MG-3942
    noticeTimer_->start();
    if (deps_.detectOnOpen && !detectedOnce_) {
        detectedOnce_ = true;
        (void)detectLocalModel();  // opening the AI settings is the person's request to look (MG-589)
    }
}

}  // namespace mg::gui
