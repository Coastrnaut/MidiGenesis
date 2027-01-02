// MG-590 wiring of the persistent AI connection status (see the header).
#include "ai_connection_wiring.h"

#include "ai_connection.h"  // MG-5228: verbCliFolder
#include "cli_verb_transport.h"

#include <QDir>
#include <QFileInfo>
#include "settings_window.h"

#include <QApplication>
#include <QFutureWatcher>
#include <QKeyEvent>
#include <QSettings>
#include <QStatusBar>
#include <QTimer>
#include <QtConcurrent/QtConcurrentRun>
#include <atomic>
#include <memory>
#include <utility>
#include <vector>

#include <QToolButton>
#include <QVBoxLayout>

#include "accessible_alerts.h"
#include "ai_settings_page.h"
#include "connection_status_indicator.h"
#include "status_bar_fit.h"
#include "mainwindow.h"
#include "midigenesis/core/record_append.h"
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/workspace/cost_token_view.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/store.h"
#include "document.h"
#include "midigenesis/qt/credentials.h"
#include "midigenesis/qt/localserver.h"
#include "midigenesis/qt/providersettings.h"
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/qt/studio_profile.h"
#include "midigenesis/workspace/consent_store.h"
#include "timeline_view.h"
#include "mgl_editor.h"
#include "panels.h"
#include "pianoroll_raster.h"
#include "studio_shell.h"

namespace mg::gui {

namespace {
QString providerLabel(mg::ai::ProviderKind k) {
    switch (k) {
        case mg::ai::ProviderKind::Claude: return QObject::tr("Claude");
        case mg::ai::ProviderKind::LocalCompatible: return QObject::tr("Local model");
        case mg::ai::ProviderKind::Mock: return QObject::tr("Test provider");
        default: return QObject::tr("Offline");
    }
}
}  // namespace

AiConnectionWiring::AiConnectionWiring(MainWindow* window, QString settingsFile)
    : QObject(window), window_(window), settingsFile_(std::move(settingsFile)) {
    setObjectName(QStringLiteral("aiConnectionWiring"));
    auto post = [w = QPointer<MainWindow>(window)](const QString& text, bool assertive) {
        if (w && w->alertCenter()) w->alertCenter()->post(AlertKind::Provider, assertive ? AlertLevel::Assertive : AlertLevel::Polite, text);
    };
    indicator_ = new ConnectionStatusIndicator(post, window);
    window->statusBar()->addPermanentWidget(indicator_);
    connect(indicator_, &ConnectionStatusIndicator::retryRequested, this, &AiConnectionWiring::runCheck);
    connect(indicator_, &ConnectionStatusIndicator::retryLeavesFocus, this, &AiConnectionWiring::returnToEditing);
    qApp->installEventFilter(this);
    // MG-591: the AI settings page (Claude key, local connection, what is sent and to whom).
    auto* settingsButton = new QToolButton(window);
    settingsButton->setObjectName(QStringLiteral("aiSettingsButton"));
    setStatusBarTexts(settingsButton, tr("AI settings"), tr("Settings"));
    settingsButton->setAccessibleName(tr("Open the AI settings"));
    settingsButton->setToolTip(tr("Claude key, local model and what is sent to whom"));
    settingsButton->setAccessibleDescription(settingsButton->toolTip());
    settingsButton->setFocusPolicy(Qt::StrongFocus);
    window->statusBar()->addPermanentWidget(settingsButton);
    connect(settingsButton, &QToolButton::clicked, this, [this] { (void)openAiSettings(); });
    // Real exchanges feed the status. The observer runs on the sending (job) thread: the event is queued to the
    // application's thread, where the QPointer is checked (the wiring may be gone by then).
    QPointer<AiConnectionWiring> self(this);
    (void)cliRoute();  // MG-3589 T016: installs the verb panel's backend (none until Claude Code is chosen)
    window->providerFactory().setOutcomeObserver([self](const qt::ChainOutcome& o) {
        QMetaObject::invokeMethod(qApp, [self, o] { if (self) self->apply(o); }, Qt::QueuedConnection);
    });
    // MG-4558: the count of requests with no known outcome follows the open song folder and every status change.
    if (StudioDocument* doc = window->document()) {
        connect(doc, &StudioDocument::workspaceAttached, this, &AiConnectionWiring::refreshUncertainCount);
        connect(doc, &StudioDocument::projectOpened, this, &AiConnectionWiring::refreshUncertainCount);
        connect(doc, &StudioDocument::songLoaded, this, &AiConnectionWiring::refreshUncertainCount);
    }
    connect(indicator_, &ConnectionStatusIndicator::statusChanged, this, &AiConnectionWiring::refreshUncertainCount);
    refreshUncertainCount();
}

void AiConnectionWiring::refreshUncertainCount() {
    if (!indicator_) return;
    std::size_t n = 0;
    StudioDocument* doc = window_ ? window_->document() : nullptr;
    if (const auto open = doc ? doc->readStoreFactory() : StudioDocument::WorkerStoreFactory()) {
        if (auto store = open(); store.ok() && store.value()) {
            if (auto periods = ws::budgetPeriods(*store.value()); periods.ok()) {
                ws::ProviderBudgetLedger ledger(*store.value());
                for (const auto& p : periods.value())
                    if (p.exists)
                        if (auto u = ledger.usage(p.label); u.ok()) n += static_cast<std::size_t>(u.value().uncertainAttempts);
            }
        }
    }
    indicator_->setUncertainCount(n);
}

AiConnectionWiring::~AiConnectionWiring() = default;

void AiConnectionWiring::apply(const qt::ChainOutcome& o) {
    if (!indicator_ || o.kind == mg::ai::ProviderKind::Offline) return;
    const auto& st = indicator_->status();
    if (!o.finished) {
        const bool same = st.provider == o.kind && st.model == o.model &&
                          (st.state == mg::ai::ConnectionState::Connected || st.state == mg::ai::ConnectionState::Connecting);
        if (!same) indicator_->onConnectRequested(static_cast<int>(o.kind), providerLabel(o.kind), QString::fromStdString(o.model));
        return;
    }
    if (st.provider != o.kind) indicator_->onConnectRequested(static_cast<int>(o.kind), providerLabel(o.kind), QString::fromStdString(o.model));
    if (o.ok) indicator_->onConnected(QString::fromStdString(o.model));
    else indicator_->onFailure(o.failure);
    if (o.unsettled && window_)  // MG-1134: never silent
        window_->statusBar()->showMessage(tr("The cost of the last AI request could not be saved (attempt %1, %2). Its highest possible cost stays booked.")
                                              .arg(QString::fromStdString(o.unsettled->id.str()), QString::fromStdString(o.unsettled->code)));
}

void AiConnectionWiring::panelLimitReached(bool reached) {
    if (indicator_) indicator_->setPanelLimitReached(reached);
}

AiConnectionWiring::CheckResult AiConnectionWiring::localCheck() const {
    CheckResult r;
    std::unique_ptr<QSettings> settings = qt::openUserSettings(settingsFile_);
    const auto p = qt::loadProviderSettings(*settings);
    if (p.provider != qt::ProviderChoice::LocalCompatible || p.localEndpoint.trimmed().isEmpty() || !qt::endpointIsLoopback(p.localEndpoint)) {
        r.failure = mg::ai::makeFailure(mg::ai::FailureKind::PolicyRefused, "status.no_local_connection",
                                        "no local connection on this computer is configured");
        return r;
    }
    qt::NetworkSettings net;
    net.mode = qt::NetworkMode::LocalOnly;
    // The window's key store, and only the key stored for the saved address (MG-4734).
    std::shared_ptr<qt::CredentialStore> store = store_ ? store_ : std::shared_ptr<qt::CredentialStore>(qt::makePlatformCredentialStore());
    auto cfg = qt::localConfigFrom(p, net, {}, qt::makeCompatibleTokenSource(store, qt::compatibleTokenTarget(p.localEndpoint)));
    cfg.liveNetwork = qt::perUserNetworkSettingsSource(settingsFile_);  // MG-2335 FR-003: Offline stops this check too
    std::atomic<bool> cancel{false};
    const auto list = qt::listCompatibleModels(cfg, cancel);
    if (!list.ok) {
        r.failure = list.failure;
        return r;
    }
    for (const auto& m : list.chatModels)
        if (m == p.localModel) {
            r.ok = true;
            r.model = p.localModel.toStdString();
            return r;
        }
    r.failure = mg::ai::makeFailure(mg::ai::FailureKind::NotFound, "status.model_not_listed", "the selected local model is not listed by the server");
    return r;
}

QWidget* AiConnectionWiring::editorOf(QWidget* w) const {
    if (!window_ || !w) return nullptr;
    std::vector<QWidget*> editors{window_->timeline(), window_->trackPanel(), window_->mglEditor()};
    if (auto* shell = window_->studioShell()) editors.insert(editors.end(), {shell->layeredRoll(), shell->editTimeline(), shell->arrangeTimeline()});
    for (QWidget* e : editors)
        if (e && (e == w || e->isAncestorOf(w))) return e;
    return nullptr;
}

bool AiConnectionWiring::eventFilter(QObject* watched, QEvent* event) {
    const auto type = event->type();
    if ((type == QEvent::FocusIn || type == QEvent::KeyPress || type == QEvent::MouseButtonPress) && watched->isWidgetType()) {
        auto* w = static_cast<QWidget*>(watched);
        if (editorOf(w)) {
            bool byTab = false;
            if (type == QEvent::FocusIn) {
                const auto reason = static_cast<QFocusEvent*>(event)->reason();
                byTab = reason == Qt::TabFocusReason || reason == Qt::BacktabFocusReason;
            } else if (type == QEvent::KeyPress) {
                const int key = static_cast<QKeyEvent*>(event)->key();
                byTab = key == Qt::Key_Tab || key == Qt::Key_Backtab || key == Qt::Key_Shift;
            }
            if (w->focusPolicy() != Qt::NoFocus) (byTab ? passedEditor_ : usedEditor_) = w;
        }
    }
    return QObject::eventFilter(watched, event);
}

void AiConnectionWiring::returnToEditing() {
    QWidget* to = usedEditor_ ? usedEditor_ : passedEditor_;
    if (!to || !to->isVisible() || !to->isEnabled()) return;  // the window's own rule moves the focus when Retry hides
    to->setFocus(Qt::OtherFocusReason);
    returnedTo_ = to;
}

// `newerMessage`: what another part of the studio wrote into the status line while the check ran; it stays there.
void AiConnectionWiring::tellBackToEditing(const QString& newerMessage) {
    const QPointer<QWidget> editor = std::exchange(returnedTo_, nullptr);
    if (!window_ || !editor || window_->focusWidget() != editor || !window_->alertCenter()) return;
    QWidget* in = editorOf(editor);
    if (!in) return;
    auto* shell = window_->studioShell();
    LayeredRollWidget* roll = shell ? shell->layeredRoll() : nullptr;
    const QString line = tr("Back to editing: %1").arg(roll && in == roll ? roll->modeText() : in->accessibleName());
    QStatusBar* bar = window_->statusBar();
    const QString outcome = bar->currentMessage();
    window_->alertCenter()->post(AlertKind::Provider, AlertLevel::Polite, line, false);
    if (!newerMessage.isEmpty()) {
        bar->showMessage(newerMessage);
        return;
    }
    const QString both = outcome.isEmpty() ? line : outcome + QLatin1Char(' ') + line;
    bar->showMessage(both);
    QTimer::singleShot(10000, bar, [bar, both, outcome] {
        if (bar->currentMessage() == both) bar->showMessage(outcome);
    });
}

void AiConnectionWiring::runCheck(int providerKind) {
    checkingMessage_ = window_ ? window_->statusBar()->currentMessage() : QString();
    const auto kind = static_cast<mg::ai::ProviderKind>(providerKind);
    Checker check;
    if (kind == mg::ai::ProviderKind::LocalCompatible) check = localChecker_ ? localChecker_ : Checker([this] { return localCheck(); });
    else if (kind == mg::ai::ProviderKind::Claude) check = claudeChecker_ || !claudeCheckerSource_ ? claudeChecker_ : claudeCheckerSource_();
    if (!check) {  // Claude without a checker: the person's next AI request reports the outcome
        tellBackToEditing({});
        return;
    }
    ++checks_;
    auto* watcher = new QFutureWatcher<CheckResult>(this);
    connect(watcher, &QFutureWatcher<CheckResult>::finished, this, [this, watcher] {
        const auto r = watcher->result();
        watcher->deleteLater();
        if (!indicator_) return;
        const QString shown = window_ ? window_->statusBar()->currentMessage() : QString();
        if (r.ok) indicator_->onConnected(QString::fromStdString(r.model));
        else indicator_->onFailure(r.failure);
        tellBackToEditing(shown == checkingMessage_ ? QString() : shown);
    });
    watcher->setFuture(QtConcurrent::run(check));
}

AiSettingsPage* AiConnectionWiring::createAiSettingsPage(QWidget* parent) {
    AiSettingsDeps deps;
    deps.settingsFile = settingsFile_;
    deps.keyTester = keyTester_;
    deps.detectRunner = detectRunner_;
    deps.store = store_;
    QPointer<MainWindow> w(window_);
    deps.post = [w](const QString& text, bool assertive) {
        if (w && w->alertCenter()) w->alertCenter()->post(AlertKind::Provider, assertive ? AlertLevel::Assertive : AlertLevel::Polite, text);
    };
    deps.cliRoute = cliRoute();
    deps.connectAi = connectAi_;  // MG-2576
    auto* page = new AiSettingsPage(std::move(deps), parent);
    connect(page, &AiSettingsPage::settingsChanged, this, &AiConnectionWiring::providerSettingsChanged);
    connect(page, &AiSettingsPage::settingsChanged, this, [this] { (void)announceCliRoute(); });
    if (ModelManager* m = window_ ? window_->models() : nullptr)  // MG-4318: "What is sent and to whom" names the receiver in use
        connect(m, &ModelManager::providerChanged, page, &AiSettingsPage::refreshPrivacy);
    return page;
}

std::shared_ptr<qt::CliStudioRoute> AiConnectionWiring::cliRoute() {
    if (!cliRoute_) {
        const QString dir = verbCliFolder(settingsFile_);
        cliRoute_ = std::make_shared<qt::CliStudioRoute>(QDir(dir).filePath(QStringLiteral("cli-route.json")), dir);
        cliRoute_->setConsentPlace(ws::resolveConsentStorePath(settingsFile_.toStdString()));  // MG-4365: this window's consent place
        // MG-4793: an unreadable file leaves the route off, is never written over, and is named once the window runs.
        if (const Status read = cliRoute_->load(); !read)
            QTimer::singleShot(0, this, [this, text = QString::fromStdString(read.error().message)] {
                if (window_ && window_->alertCenter()) window_->alertCenter()->post(AlertKind::Provider, AlertLevel::Assertive, text);
            });
        // MG-4104, MG-4279: Claude Code honours the window's stored network mode, read at the start of every send: Offline and
        // "Local only" (it sends to Anthropic, so it is remote) both refuse it. A window that has never stored a mode keeps the
        // old route (Claude Code chosen in AI settings sets none).
        cliRoute_->setOfflineCheck([file = settingsFile_]() -> qt::NetworkHold {
            // MG-4227, MG-4379: settings that cannot be read, and a mode that was lost, hold it back (unknown is never "allowed").
            return qt::networkHoldFrom(*qt::openUserSettings(file));
        });
        // MG-4110: the send preview says when no mode was chosen (the same file, read at every prepare).
        cliRoute_->setModeChosenCheck([file = settingsFile_] {
            std::unique_ptr<QSettings> s = qt::openUserSettings(file);
            return qt::networkModeStored(*s);
        });
        // MG-3589 T016: the verb panel sends through this route (its preview, consent and guard) while Claude Code is
        // the chosen AI; otherwise the panel has no backend.
        installCliVerbTransport(cliRoute_, dir);
    }
    return cliRoute_;
}

void AiConnectionWiring::saveKeptCliRecord() {
    if (cliRoute_) (void)cliRoute_->saveKeptRecord(kWindowRecordWait);
}

void AiConnectionWiring::setCliRoute(std::shared_ptr<qt::CliStudioRoute> r) {
    cliRoute_ = std::move(r);
    if (cliRoute_) cliRoute_->setConsentPlace(ws::resolveConsentStorePath(settingsFile_.toStdString()));  // MG-4365
    if (cliRoute_) installCliVerbTransport(cliRoute_, QFileInfo(cliRoute_->settingsFile()).absolutePath());
}

QString AiConnectionWiring::announceCliRoute() {
    auto r = cliRoute();
    if (!r->state().chosen || !r->program() || !indicator_) return r->announcement();
    indicator_->announceCliRoute(QString::fromStdString(r->program()->cliVersion), QString::fromStdString(r->state().settings.model));
    return r->announcement();
}

AiSettingsPage* AiConnectionWiring::openAiSettings() {
    if (!window_) return nullptr;
    // MG-601: with the one Settings window installed, the AI settings live in Settings > AI (no second window).
    if (auto* settings = settingsWindowFor(window_)) {
        if (!settings->openSection(QStringLiteral("ai"))) return nullptr;
        return qobject_cast<AiSettingsPage*>(settings->page(QStringLiteral("aiSettings")));
    }
    if (!settingsWindow_) {
        auto* host = new QWidget(window_, Qt::Window);
        host->setObjectName(QStringLiteral("aiSettingsWindow"));
        host->setWindowTitle(tr("AI settings"));
        host->setAttribute(Qt::WA_DeleteOnClose);
        auto* layout = new QVBoxLayout(host);
        settingsPage_ = createAiSettingsPage(host);
        layout->addWidget(settingsPage_);
        settingsWindow_ = host;
    }
    settingsWindow_->show();
    settingsWindow_->raise();
    settingsWindow_->activateWindow();
    return settingsPage_;
}

AiConnectionWiring* installAiConnectionStatus(MainWindow* window, const QString& settingsFile) {
    if (!window) return nullptr;
    if (auto* existing = window->findChild<AiConnectionWiring*>(QStringLiteral("aiConnectionWiring"), Qt::FindDirectChildrenOnly)) return existing;
    return new AiConnectionWiring(window, settingsFile);
}

}  // namespace mg::gui
