// MG-587 "Connect Claude" dialog.
#include "connect_claude_dialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <utility>

#include "accessible_naming.h"
#include "midigenesis/qt/claude_connect_service.h"
#include "midigenesis/qt/consent.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/provider_parameters.h"
#include "midigenesis/qt/studio_profile.h"
#include "provider_parameters_panel.h"

namespace mg::gui {

QString ConnectClaudeDialog::consentStatement() {
    return qt::keyStoreWords(tr("Connect sends this key to the official Claude API (api.anthropic.com, secure connection) to check it and to list "
              "the models it can use; MidiGenesis then picks the newest Opus model, or the model pinned in the settings. After "
              "connecting, your prompts and the "
              "musical context you choose are sent to Claude only when you ask for AI work. Anthropic bills that use to your "
              "account. The key is kept only in Windows Credential Manager, never in settings, projects or logs. Pressing "
              "Connect allows this; you can disconnect or revoke consent later."));
}

ConnectClaudeDialog::ConnectClaudeDialog(std::shared_ptr<mg::ai::ClaudeModelsPort> models, std::shared_ptr<mg::ai::ClaudeConnectCommitPort> commit,
                                         QWidget* parent)
    : QDialog(parent), models_(std::move(models)), commit_(std::move(commit)), cancel_(std::make_shared<std::atomic<bool>>(false)) {
    setObjectName("connectClaudeDialog");
    setWindowTitle(tr("Connect Claude"));
    setAccessibleName(tr("Connect Claude"));
    auto* lay = new QVBoxLayout(this);
    auto* keyLabel = new QLabel(tr("Claude API &key"), this);
    key_ = new QLineEdit(this);
    key_->setObjectName("connectClaudeKey");
    key_->setEchoMode(QLineEdit::Password);  // never echoed; copy and cut are disabled in password mode
    key_->setAccessibleName(tr("Claude API key"));
    key_->setAccessibleDescription(tr("Paste your API key from the Claude Console. It is not shown."));
    key_->setPlaceholderText(tr("Paste your API key"));
    key_->setContextMenuPolicy(Qt::NoContextMenu);
    key_->setDragEnabled(false);
    key_->setMaxLength(static_cast<int>(mg::ai::kMaxClaudeKeyLength) + 64);
    keyLabel->setBuddy(key_);
    lay->addWidget(keyLabel);
    lay->addWidget(key_);
    consent_ = new QLabel(consentStatement(), this);
    consent_->setObjectName("connectClaudeConsent");
    consent_->setAccessibleName(tr("What connecting allows"));
    consent_->setWordWrap(true);
    lay->addWidget(consent_);
    status_ = new QLabel(this);
    status_->setObjectName("connectClaudeStatus");
    status_->setAccessibleName(tr("Connection status"));
    status_->setWordWrap(true);
    status_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    lay->addWidget(status_);
    // MG-1302: shown only after the key store did not take a checked key. None is the default button; Enter and Escape choose none.
    custody_ = new QWidget(this);
    custody_->setObjectName("connectClaudeCustody");
    auto* choices = new QVBoxLayout(custody_);
    choices->setContentsMargins(0, 0, 0, 0);
    auto* question = new QLabel(tr("The key could not be kept safely on this computer. What do you want to do? Cancel keeps nothing."), custody_);
    question->setObjectName("connectClaudeCustodyQuestion");
    question->setWordWrap(true);
    choices->addWidget(question);
    const auto choice = [&](const QString& text, const QString& description) {
        auto* b = new QPushButton(text, custody_);
        b->setAccessibleName(QString(text).remove(QLatin1Char('&')));
        b->setAccessibleDescription(description);
        b->setToolTip(description);
        b->setAutoDefault(false);
        choices->addWidget(b);
        return b;
    };
    sessionOnly_ = choice(tr("&Keep it for this session only"), tr(mg::ai::kSessionOnlyKeyText));
    sessionOnly_->setObjectName("connectClaudeSessionOnly");
    workOffline_ = choice(tr("&Work offline"), tr("Keeps no key and contacts no AI provider."));
    workOffline_->setObjectName("connectClaudeWorkOffline");
    useLocal_ = choice(tr("Use a &local model"), tr("Keeps no key and opens the AI settings, where a model on this computer is set up."));
    useLocal_->setObjectName("connectClaudeUseLocal");
    custody_->setVisible(false);
    lay->addWidget(custody_);
    // MG-828 (R6-252): shown only after a not-ready local detection (showLocalDetection); never the default button.
    openSettings_ = new QPushButton(tr("Open AI &settings"), this);
    openSettings_->setObjectName("connectClaudeOpenAiSettings");
    openSettings_->setAccessibleName(tr("Open AI settings"));
    openSettings_->setAccessibleDescription(tr("Fix the local model in the AI settings."));
    openSettings_->setAutoDefault(false);
    openSettings_->setVisible(false);
    composeOffline_ = new QPushButton(tr("Compose o&ffline"), this);
    composeOffline_->setObjectName("connectClaudeComposeOffline");
    composeOffline_->setAccessibleName(tr("Compose offline"));
    composeOffline_->setAccessibleDescription(tr("Compose with the studio's own algorithms. No AI provider is contacted."));
    composeOffline_->setAutoDefault(false);
    composeOffline_->setVisible(false);
    auto* row = new QHBoxLayout();
    row->addWidget(openSettings_);  // same row as Cancel/Connect: the Tab cycle never jumps upward
    row->addWidget(composeOffline_);
    useOffered_ = new QPushButton(this);
    useOffered_->setObjectName("connectClaudeUseOffered");
    useOffered_->setVisible(false);
    useOffered_->setAutoDefault(false);
    close_ = new QPushButton(tr("Cancel"), this);
    close_->setObjectName("connectClaudeClose");
    close_->setAccessibleName(tr("Cancel"));
    close_->setAutoDefault(false);
    connect_ = new QPushButton(tr("&Connect"), this);
    connect_->setObjectName("connectClaudeConnect");
    connect_->setAccessibleName(tr("Connect Claude with this key"));
    connect_->setAutoDefault(false);  // Enter never grants network consent (MG-171 convention)
    row->addStretch();
    row->addWidget(useOffered_);
    row->addWidget(close_);
    row->addWidget(connect_);
    lay->addLayout(row);
    // MG-588 Advanced section: collapsed; available once a Claude model is connected.
    advanced_ = new QToolButton(this);
    advanced_->setObjectName("connectClaudeAdvanced");
    advanced_->setText(tr("Ad&vanced parameters"));
    advanced_->setAccessibleName(tr("Show advanced parameters"));
    advanced_->setCheckable(true);
    advanced_->setArrowType(Qt::RightArrow);
    advanced_->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    advanced_->setVisible(false);
    lay->addWidget(advanced_);
    QObject::connect(advanced_, &QToolButton::toggled, this, [this](bool on) {
        advanced_->setArrowType(on ? Qt::DownArrow : Qt::RightArrow);
        if (panel_) {
            panel_->refresh();
            panel_->setVisible(on);
        }
    });
    setTabOrder(key_, connect_);
    setTabOrder(connect_, sessionOnly_);
    setTabOrder(sessionOnly_, workOffline_);
    setTabOrder(workOffline_, useLocal_);
    setTabOrder(useLocal_, close_);
    setTabOrder(close_, openSettings_);
    setTabOrder(openSettings_, composeOffline_);
    setTabOrder(composeOffline_, useOffered_);
    setTabOrder(useOffered_, advanced_);
    QObject::connect(connect_, &QPushButton::clicked, this, &ConnectClaudeDialog::startConnect);
    QObject::connect(useOffered_, &QPushButton::clicked, this, &ConnectClaudeDialog::acceptOffered);
    QObject::connect(sessionOnly_, &QPushButton::clicked, this, &ConnectClaudeDialog::keepForSession);
    QObject::connect(workOffline_, &QPushButton::clicked, this, [this] { leaveFor(&ConnectClaudeDialog::composeOfflineRequested); });
    QObject::connect(useLocal_, &QPushButton::clicked, this, [this] { leaveFor(&ConnectClaudeDialog::openAiSettingsRequested); });
    QObject::connect(key_, &QLineEdit::textEdited, this, [this] { showCustody(false); });  // another key was not checked
    QObject::connect(close_, &QPushButton::clicked, this, &ConnectClaudeDialog::reject);
    QObject::connect(openSettings_, &QPushButton::clicked, this, &ConnectClaudeDialog::openAiSettingsRequested);
    QObject::connect(composeOffline_, &QPushButton::clicked, this, &ConnectClaudeDialog::composeOfflineRequested);
    QObject::connect(&watcher_, &QFutureWatcher<mg::ai::ValidationOutcome>::finished, this, &ConnectClaudeDialog::onChecked);
    exposeLabelTextTree(this);
}

ConnectClaudeDialog::~ConnectClaudeDialog() {
    cancel_->store(true);
    watcher_.waitForFinished();
}

ConnectClaudeDialog* ConnectClaudeDialog::forStudio(QWidget* parent) {
    auto models = std::make_shared<qt::HttpClaudeModelsPort>();
    auto commit = std::make_shared<qt::StudioConnectCommitPort>(qt::makePlatformCredentialStore(), std::make_shared<qt::ConsentStore>());
    auto* d = new ConnectClaudeDialog(models, commit, parent);
    d->setParameterStore(std::make_shared<qt::ProviderParameterStore>());
    return d;
}

void ConnectClaudeDialog::setParameterStore(std::shared_ptr<qt::ProviderParameterStore> store) {
    params_ = std::move(store);
    if (panel_) {
        panel_->deleteLater();
        panel_ = nullptr;
    }
    if (!params_) {
        advanced_->setVisible(false);
        return;
    }
    panel_ = new ProviderParametersPanel(params_, mg::ai::ProviderKind::Claude, this);
    panel_->setVisible(false);
    layout()->addWidget(panel_);
    setTabOrder(advanced_, panel_);
    advanced_->setVisible(panel_->hasModel());
}

QString ConnectClaudeDialog::statusText() const { return status_->text(); }

void ConnectClaudeDialog::showLocalDetection(const QString& sentence) {
    if (sentence.isEmpty()) return;
    status_->setText(sentence);
    status_->setAccessibleDescription(sentence);
    openSettings_->setVisible(true);
    composeOffline_->setVisible(true);
}

void ConnectClaudeDialog::setBusy(bool busy) {
    busy_ = busy;
    key_->setEnabled(!busy);
    connect_->setEnabled(!busy);
    useOffered_->setEnabled(!busy);
    close_->setText(busy ? tr("Stop") : tr("Cancel"));
}

void ConnectClaudeDialog::startConnect() {
    if (busy_) return;
    useOffered_->setVisible(false);
    showCustody(false);
    pending_ = {};
    connected_ = false;
    const std::string key = key_->text().toStdString();
    // Local shape check first: nothing is sent for a malformed key.
    if (auto shaped = mg::ai::validateKeyShape(key); !shaped.ok()) {
        last_ = {};
        last_.error = mg::ai::makeConnectError(mg::ai::ConnectErrorKind::KeyFormat);
        last_.error.message = shaped.error().message;
        last_.statusText = last_.error.message;
        showResult(last_);
        return;
    }
    cancel_ = std::make_shared<std::atomic<bool>>(false);
    setBusy(true);
    status_->setText(tr("Checking the key with Claude..."));
    auto models = models_;
    auto commit = commit_;
    auto cancel = cancel_;
    commit_->noteYes();  // MG-5303: a withdrawal from now on wins over this press
    const std::string pin = commit_->pinnedModel();  // read on this (window) thread; empty = newest Opus
    // Pressing Connect with the statement shown is the consent (consentAccepted = true).
    watcher_.setFuture(QtConcurrent::run([models, commit, cancel, key, pin]() {
        mg::ai::ClaudeConnector c(*models, *commit);  // validate() touches only the models port on this worker
        c.setPinnedModel(pin);
        return c.validate(key, true, *cancel);
    }));
}

void ConnectClaudeDialog::onChecked() {
    const auto v = watcher_.result();
    setBusy(false);
    if (v.error.kind == mg::ai::ConnectErrorKind::NoOpus && v.selection.found) {
        pending_ = v;
        last_ = {};
        last_.error = v.error;
        last_.statusText = v.error.message;
        last_.mockTransport = v.mockTransport;
        status_->setText(QString::fromStdString(v.error.message));
        useOffered_->setText(tr("Use %1").arg(QString::fromStdString(v.selection.model.displayName)));
        useOffered_->setAccessibleName(tr("Connect with %1 instead (not an Opus model)").arg(QString::fromStdString(v.selection.model.displayName)));
        useOffered_->setVisible(true);
        close_->setFocus();  // MG-1320: using another model is a consent too; Space and Enter never press it unasked
        emit attemptFinished(false);
        return;
    }
    commitChecked(v, false, mg::ai::KeyCustody::Stored);
}

void ConnectClaudeDialog::commitChecked(const mg::ai::ValidationOutcome& v, bool acceptAlternative, mg::ai::KeyCustody custody) {
    mg::ai::ClaudeConnector c(*models_, *commit_);
    const auto r = c.commit(key_->text().toStdString(), v, acceptAlternative, custody);
    if (r.offersSession) {
        refused_ = v;
        refusedAlternative_ = acceptAlternative;
    }
    showCustody(r.offersSession);
    showResult(r);
}

void ConnectClaudeDialog::showCustody(bool shown) {
    if (!shown) refused_ = {};
    if (shown == !custody_->isHidden()) return;
    custody_->setVisible(shown);
    if (shown) close_->setFocus();  // as with "Use <model>": no key pressed without moving first chooses anything
}

void ConnectClaudeDialog::keepForSession() {
    if (busy_ || custody_->isHidden()) return;
    // The yes of the earlier press still has to stand; a withdrawal since then stops this. Nothing is checked or sent again.
    commitChecked(mg::ai::ValidationOutcome(refused_), refusedAlternative_, mg::ai::KeyCustody::SessionOnly);
}

void ConnectClaudeDialog::leaveFor(void (ConnectClaudeDialog::*asked)()) {
    key_->clear();
    showCustody(false);
    emit(this->*asked)();
    if (isVisible()) QDialog::reject();  // nobody closed it
}

void ConnectClaudeDialog::acceptOffered() {
    if (busy_ || pending_.error.kind != mg::ai::ConnectErrorKind::NoOpus) return;
    commit_->noteYes();  // MG-5303: this press is a yes of its own
    const auto offered = std::exchange(pending_, {});
    useOffered_->setVisible(false);
    commitChecked(offered, true, mg::ai::KeyCustody::Stored);
}

void ConnectClaudeDialog::showResult(const mg::ai::ConnectResult& r) {
    last_ = r;
    connected_ = r.connected;
    // Every message is produced by the connector (fixed texts plus redaction); re-redact against the field anyway.
    status_->setText(qt::keyStoreWords(QString::fromStdString(mg::ai::redactKey(r.statusText, key_->text().toStdString()))));
    const QString details = r.connected ? tr("Model id: %1").arg(QString::fromStdString(r.model.id)) : QString();
    status_->setToolTip(details);
    status_->setAccessibleDescription(details);
    if (r.connected && !r.notices.empty()) {
        QString text = status_->text();
        for (const auto& n : r.notices) text += QLatin1Char('\n') + QString::fromStdString(n);
        status_->setText(text);
    }
    if (r.connected && panel_) {
        panel_->refresh();
        advanced_->setVisible(true);
    }
    if (r.connected) {
        key_->clear();  // nothing of the key stays in the window once it is in the Credential Manager
        connect_->setText(tr("&Connect again"));
        close_->setText(tr("Close"));
        emit connected(QString::fromStdString(r.model.id), QString::fromStdString(r.model.displayName));
    }
    emit attemptFinished(r.connected);
}

void ConnectClaudeDialog::reject() {
    if (busy_) {
        cancel_->store(true);  // the worker returns "cancelled"; nothing is stored
        status_->setText(tr("Stopping..."));
        return;
    }
    key_->clear();
    showCustody(false);
    QDialog::reject();
}

}  // namespace mg::gui
