#include "mainwindow.h"

#include "brief_panel.h"
#include "import_preview_dialog.h"
#include "midigenesis/core/private_marks.h"
#include "midigenesis/analysis/import_preview.h"
#include "dock_reach.h"  // MG-1660
#include "focus_ring.h"  // MG-2557
#include "lock_warning_box.h"  // MG-2213
#include "storage_status.h"    // MG-2808

#include <QDebug>
#include <chrono>
#include <mutex>
#include <utility>

#include "midigenesis/shell/fallback_notice.h"
#include "midigenesis/shell/generation_failure.h"
#include "midigenesis/shell/recovery.h"
#include "recovery_prompt.h"
#include "level_presenter.h"
#include "settings_window.h"
#include "cli_send_preview.h"
#include "command_palette.h"
#include "compose_record_words.h"
#include "register_planner_dialog.h"
#include "roll_sound_cues.h"
#include "originality_panel.h"
#include "panel_help.h"
#include "status_bar_fit.h"
#include "text_scale.h"
#include "motion_prefs.h"
#include "accessible_alerts.h"
#include "pianoroll_accessible.h"  // MG-2522
#include "pianoroll_raster.h"
#include "promote_dialog.h"
#include "promotion_notice.h"
#include "button_space_guard.h"
#include "shortcut_help.h"
#include "context_action_dialog.h"
#include "context_ai_actions.h"
#include "ai_activity_view.h"
#include "notification_area.h"  // MG-1696
#include "opening_progress.h"
#include "ai_connection.h"       // MG-4105: networkSettingsKey
#include "ai_connection_wiring.h"  // MG-5228
#include "ai_song_flow.h"        // MG-5292: a plan that the song could not store is asked about before the studio closes
#include "api_verb_transport.h"  // MG-4716: the reopen notice
#include "ai_answer_box.h"       // MG-5231: hasAnswer
#include "ai_verb_panel.h"       // MG-4260: a paid answer is asked about before the studio closes

#include "midigenesis/export/export_planned.h"
#include "midigenesis/export/fluidsynth.h"
#include "midigenesis/export/production_midi.h"
#include "midigenesis/core/record_append.h"          // MG-5228: kWindowRecordWait
#include "midigenesis/qt/cli_studio_route.h"         // MG-5228
#include "midigenesis/qt/paid_work_gate.h"         // MG-4707
#include "midigenesis/qt/provider_parameters.h"    // MG-4735
#include "midigenesis/qt/studioprefs.h"            // MG-833
#include "midigenesis/workspace/provider_budget.h"  // MG-833
#include "midigenesis/ai/audit.h"                    // MG-4207
#include "midigenesis/qt/transcript_cipher.h"        // MG-4207
#include "midigenesis/workspace/provider_audit.h"    // MG-4207
#include "midigenesis/workspace/draft_reopen.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/orchestration/role_configuration.h"  // MG-611
#include "theme_palette.h"
#include "play_status.h"  // MG-2300

#include <QAction>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <algorithm>
#include <QApplication>
#include <QCloseEvent>
#include <QDir>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QPointer>
#include <QTabBar>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QSessionManager>
#include <QMenu>
#include <QMenuBar>
#include <QAbstractButton>
#include <QMessageBox>
#include <QElapsedTimer>
#include <QPushButton>
#include <QSettings>
#include <QDateTime>
#include <QSignalBlocker>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSplitter>
#include <QStatusBar>
#include <QScrollArea>
#include <QScopeGuard>
#include <QScopedValueRollback>
#include <QStyleFactory>
#include <QTimer>
#include <QUuid>

#include "candidate_decisions_panel.h"
#include "changed_branch.h"
#include "salvage_dialog.h"
#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/ai/outbound_summary.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/mgl/input_kind.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/qt/claude.h"
#include "midigenesis/qt/llm.h"
#include "midigenesis/qt/provider_factory.h"
#include "midigenesis/qt/provider_profiles.h"
#include "midigenesis/workspace/archive_estimate.h"
#include "midigenesis/workspace/archive_import.h"
#include "midigenesis/workspace/lineage_check.h"
#include "midigenesis/composer/quickstart.h"
#include "midigenesis/core/key_text.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/migration_safety.h"
#include "midigenesis/workspace/restore.h"
#include "midigenesis/workspace_qt/project_lock.h"
#include "midigenesis/workspace_qt/sqlite_store.h"
#include "consentdialog.h"
#include "guided_tour.h"
#include "history_search_dialog.h"
#include "archive_import_progress.h"
#include "storage_dialog.h"
#include "lyric_fit_dialog.h"
#include "private_marks_panel.h"
#include "merge_dialog.h"
#include "studio_shell.h"
#include "factory_ask_view.h"
#include "factory_batch_notice.h"
#include "factory_run_page.h"
#include "semantic_icons.h"
#include "midigenesis/shell/integration.h"
#include "midigenesis/shell/theme.h"
#include "midigenesis/analysis/hook_recurrence.h"
#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/opened_song.h"
#include <QActionGroup>
#include <QGuiApplication>
#include <QStyleHints>
#include <QWindow>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif
#include "cli_kept_replies_dialog.h"  // MG-4903
#include "transcript_controls.h"
#include "window_thread.h"
#include "midigenesis/workspace/lock_send_check.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/qt/usersettings.h"
#include "midigenesis/qt/studio_profile.h"

namespace mg::gui {

// MG-4498's rule for a text of the window; an escape can stand before the key in both.
static bool holdsKey(const QString& key, const QString& text) {
    const std::string t = text.toStdString();
    return key == QStringLiteral("mgl.source") ? planTextHoldsKey(t) : composer::unreadableDraftHoldsKey(t);
}
static QString withoutKeys(const QString& key, const QString& text) {
    const std::string t = text.toStdString();
    return QString::fromStdString(key == QStringLiteral("mgl.source") ? planTextWithoutKeys(t) : composer::unreadableDraftWithoutKeys(t));
}

MainWindow::MainWindow(QWidget* parent) : MainWindow(Options{}, parent) {}

MainWindow::MainWindow(const Options& opt, QWidget* parent) : QMainWindow(parent), opt_(opt) {
    setObjectName("MidiGenesisMainWindow");
    setWindowTitle("MidiGenesis Studio");
    setAccessibleName(tr("MidiGenesis Studio"));
    // MG-833: one budget period per window in the song's provider ledger (printable, no '@', '/' or '\', at most 64 bytes).
    // The start time alone isn't unique (two windows can start in one second, or a song is opened again at once), and a shared
    // period would add one window's requests to the other's record, so 12 random hex digits follow it. Periods stored in the
    // old form "studio <second>Z" stay as they are: every reader takes the whole text or the prefix "studio ".
    spendPeriod_ = QStringLiteral("studio ") + opt_.startedAt.value_or(QDateTime::currentDateTimeUtc()).toUTC().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss.zzz")) +
                   QStringLiteral("Z ") + QUuid::createUuid().toString(QUuid::Id128).right(12);
    // MG-1302: one key store object for the whole window, with the place of a Claude key that is kept until the window closes.
    if (!opt_.credentialStore) opt_.credentialStore = qt::makePlatformCredentialStore();
    opt_.credentialStore->useSessionKey(std::make_shared<qt::SessionOnlyKey>(opt_.settingsFile));
    QString dataDir = qt::studioAppLocalDataFolder();
    QDir().mkpath(dataDir);
    if (opt_.journalPath.isEmpty()) opt_.journalPath = dataDir + "/recovery.mgj";
    if (opt_.libraryPath.isEmpty()) opt_.libraryPath = dataDir + "/library.sqlite";
    composeRecord_ = std::make_shared<ComposeRecord>(opt_.libraryPath, spendPeriod_);  // MG-5309: makes and reads nothing yet
    // MG-1228: every AI request of the studio goes through providerFactory_, so each one is recorded here before it is
    // sent (sampler values and runtime identity; no prompt, answer, key or path), beside the library.
    providerFactory_->setCallIdentityLog(std::make_shared<mg::ai::CallIdentityLog>(
        std::filesystem::path(QFileInfo(opt_.libraryPath).absoluteDir().filePath("provider-calls.jsonl").toStdU16String())));
    if (opt_.extensionDir.isEmpty()) opt_.extensionDir = QCoreApplication::applicationDirPath() + "/extensions";
    build();
    resize(1400, 900);
    connect(doc_, &StudioDocument::projectOpened, this, &MainWindow::announceSongProvider);  // MG-4128, before the first open
    // ---- MG-327 migration flag: attach the studio document to a song workspace (legacy .mgproj mode otherwise) ----
    if (opt_.workspaceRecoveryPrompt) {
        installRecoveryQuestion();  // MG-4350: every door asks, not only --workspace
        installUpgradeQuestion();   // MG-5235
    }
    // MG-4350: an attach that did not come through openSongWorkspace (the New Song ways) gets the same after-open steps;
    // openSongWorkspace takes them itself, after its own messages.
    connect(doc_, &StudioDocument::workspaceAttached, this, [this] {
        if (!openingSong_) afterSongAttached();
    });
    QString openFailure;  // MG-4114: shown again after the shell restores its page, so the person sees why
    QString openCallsLine;  // T075 (judge 6f): the open-calls count, shown again after the shell restores its page too
    if (!opt_.workspaceDir.isEmpty()) {
        const Status st = openSongFolder(opt_.workspaceDir, QStringLiteral("Untitled"), !opt_.workspaceMustExist);  // MG-4049: the shared way to open
        if (!st.ok()) openFailure = statusBar()->currentMessage();  // MG-5235: also after Cancel and Don't open
        else if (st.ok() && !openCallsStatus_.isEmpty()) openCallsLine = statusBar()->currentMessage();
    }
    // ---- end MG-327 ----
    if (shell_) shell_->restoreState();  // MG-393: the per-user workspace choice, after the song is open
    if (!openFailure.isEmpty()) statusBar()->showMessage(openFailure);  // MG-4114: the page text would hide it
    else if (!openCallsLine.isEmpty()) statusBar()->showMessage(openCallsLine);  // T075: so would it hide the count
    // MG-536: reduced motion (stored choice, else the Windows animation setting) and playhead following, applied
    // after the shell and its views exist.
    {
        const MotionPreferences prefs(settingsPath());
        applyReducedMotion(prefs.reduceMotion());
        applyFollowPlayhead(prefs.followPlayhead());
    }
    if (shell_) (void)shell_->restoreViewSession();  // MG-404: this song's own view (overrides the per-user choice)
    installPanelHelp(*this);  // MG-599: every panel's catalogue help line and guided empty state (all docks exist now)
    dropRetiredDockTabBars();  // the docks were tabified, split and moved above; no stale tab strip is shown with the window
    // MG-4802: a plan that a stopped program or a failed Compose left behind.
    QTimer::singleShot(0, this, [this] {
        auto left = keptPlans(plansFolder());
        std::erase_if(left, [](const KeptPlan& p) { return p.used; });
        tellKeptPlans(left, true);
    });
    // MG-4379: damage that is met while the program runs, on any thread, is told in this window.
    qt::setSettingsDamageListener([w = QPointer<MainWindow>(this)](const qt::SettingsDamage& d) {
        QMetaObject::invokeMethod(qApp, [w, d] { if (w && !w->closed_) w->tellSettingsDamage(d); }, Qt::QueuedConnection);
    });
}

MainWindow::~MainWindow() {
    qt::clearPaidWorkCheck(this);  // MG-4707
    *gone_ = true;  // MG-4883: a Compose job asks this window nothing any more
    // MG-393: the shell detaches its views from the presentation model and the shared selection; destroy it while
    // they (and the docks and editors it references) still exist.
    delete shell_;
    shell_ = nullptr;
    // MG-482: the session's provider chain holds a consent gate registered on consent_; destroy the panel (which waits
    // for its run) while the consent store still exists, not later with the other child widgets.
    auto* sessionService = session_ ? session_->service() : nullptr;  // MG-330: the service holds the provider chain
    delete session_;
    session_ = nullptr;
    delete sessionService;
    // The AI verbs panels, the AI connection and the AI plan dialog may still hold a provider chain. The chain's consent gate
    // leaves the consent store when it is destroyed, so the store must go last: children are deleted in the order they came.
    struct LastChild : QObject {
        LastChild(QObject* parent, std::unique_ptr<qt::ConsentStore> s) : QObject(parent), store(std::move(s)) {}
        std::unique_ptr<qt::ConsentStore> store;
    };
    new LastChild(this, std::move(consent_));
}

std::unique_ptr<MainWindow> MainWindow::launch(const Options& opt, bool smokeTest) {
    Options o = opt;
    o.workspaceMustExist = true;  // MG-4856: --workspace opens a song and never makes one
    o.workspaceRecoveryPrompt = !smokeTest;  // MG-346: the smoke test never prompts (Recover is the default)
    // MG-4379: a damaged settings file is copied and the person is told before the window exists, so before anything writes over
    // it. The smoke test neither asks nor writes: it judges such a file strictly and leaves it alone.
    qt::setDamagedSettingsLeftAlone(smokeTest);
    if (!smokeTest)
        if (const auto damage = qt::copyDamagedSettings(o.settingsFile)) {
            if (o.settingsDamageTeller) o.settingsDamageTeller(damage->text());
            else QMessageBox::warning(nullptr, tr("Settings file damaged"), damage->text());
            qt::settingsDamageShown(*damage);
        }
    auto w = std::make_unique<MainWindow>(o);
    w->show();
    // Offer to restore an interrupted session once the window is up; the smoke test must stay non-interactive.
    if (!smokeTest) QTimer::singleShot(0, w.get(), [p = QPointer<MainWindow>(w.get())] {
            (void)p->checkRecovery();  // MG-1632: it sets the status
            if (p) p->showNewSongAnswersNotKept();  // MG-4803: no song leads to them, and the New song window may never open again
            if (p) p->showComposeRecordAtStart();   // MG-5309
        });
    return w;
}

QString MainWindow::settingsPath() const { return opt_.settingsFile; }

// MG-833 (RP-178 F5-04/F5-05/F5-06)
void MainWindow::applySpendSafety(qt::ProviderChainOptions& o, const std::string& role) const {
    std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
    const qt::StudioProviderPrefs prefs = qt::loadStudioProviderPrefs(*s);
    // MG-4735: read here for every caller, so that none can leave the limits of the parameters page (MG-588) out.
    o.budget = qt::studioChainLimits(prefs, qt::parameterLimits(settingsPath(), o.claude ? ai::ProviderKind::Claude : ai::ProviderKind::LocalCompatible));
    if (o.consentRequest && o.budget->maxRequests == o.consentRequest->maxRequestsPerSession) o.consentRequest->requestsPlace = o.budget->requestsPlace;
    o.holdNextAfterRateLimit = true;  // MG-4822: the next request waits as long as the provider asked
    o.prices = qt::priceTableFor(prefs);
    o.unpricedApproved = prefs.allowUnpricedBillable;  // RP-179 C12-R1: the recorded approval (Provider studio), never automatic
    enterInSongRecord(o, role);
}

namespace {
constexpr const char* kComposeRole = "generate_compose";
constexpr const char* kReopenedDraftNotice = "draft:reopened";  // MG-1638
constexpr const char* kUnreadableDraftNotice = "draft:unreadable";
// MG-4650 (FR-001): the person's limits of this chain against what the song used in all its studio windows.
ws::SongSpan songSpanFor(const qt::ProviderChainOptions& o, const ai::BudgetLimits& l, const std::string& currency) {
    ws::SongSpan sp;
    sp.labelPrefix = "studio ";
    sp.way = ai::providerKindName(o.claude ? ai::ProviderKind::Claude : ai::ProviderKind::LocalCompatible);
    sp.maxRequests = std::max(0, l.maxRequests);
    sp.maxTotalTokens = std::max<std::int64_t>(0, l.maxTotalTokens);
    sp.maxCostMicros = l.maxCost > 0 ? ws::costToMicros(ai::CostEstimate{true, l.maxCost, currency, {}}, false).value_or(0) : 0;
    if (l.maxCost > 0 && sp.maxCostMicros == 0) sp.maxCostMicros = 1;  // a limit too small to hold in micro-units still holds
    sp.currency = currency.empty() ? std::string("USD") : currency.substr(0, 8);
    sp.requestsPlace = l.requestsPlace;
    sp.tokensPlace = l.totalTokensPlace;
    sp.costPlace = l.costPlace;
    return sp;
}
}  // namespace

void MainWindow::enterInSongRecord(qt::ProviderChainOptions& o, const std::string& role) const {
    // MG-4735: the song's record cannot hold the limits: there may be no song, and another song has another record.
    o.spendCount = spendCount(o.claude ? ai::ProviderKind::Claude : ai::ProviderKind::LocalCompatible);
    // MG-4650 (ruling 483): every way that sends the song comes here (applySpendSafety). A song open read-only in this window can't
    // be counted, so a model paid per request is refused before anything is held (the factory leaves local models and Claude Code
    // alone). The connection test and Check status don't belong to a song: they stay allowed and count in the window.
    songReadOnlyNow_->store(doc_->workspaceReadOnly());
    if (role != "connection_test" && role != "status_check") {
        if (doc_->workspaceReadOnly()) {
            if (!o.budget) o.budget = ai::BudgetLimits{};
            o.budget->songReadOnly = ai::songReadOnlyText();
        }
        // Finding 12: asked again before every request, so a connection kept from before the song became read-only here (no song,
        // or a song that could be written) sends nothing either, whatever connection is in use.
        o.songReadOnlyNow = [now = songReadOnlyNow_] { return now->load(); };
    }
    const auto open = doc_->workerStoreFactory();
    // MG-5309: Compose with Claude for a song without a song folder. An open song folder without a store never falls back to this record.
    const bool composeWithoutFolder = !open && !doc_->attached() && o.claude && role == kComposeRole;
    // MG-4878: so do the requests of the composer session to a model on this computer (one that may cost isn't asked, MG-4749), but they never wait for it.
    const bool localWithoutFolder = !open && !doc_->attached() && !o.claude && o.local && role == ComposeRecord::kLocalRole;
    if (open || composeWithoutFolder || localWithoutFolder) {
        std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
        ws::BudgetLimitValues recordOnly;  // the person's limits are enforced by the chain's budget layer
        recordOnly.currency = qt::loadStudioProviderPrefs(*s).currency.toStdString();
        qt::ProviderChainOptions::PersistentBudget pb;
        if (composeWithoutFolder) pb.port = composeRecord_->port(recordOnly);
        else if (localWithoutFolder) pb.port = composeRecord_->localPort(recordOnly, [guard = QPointer<const MainWindow>(this)](const QString& path) {
            QMetaObject::invokeMethod(qApp, [guard, path] { if (guard) guard->statusBar()->showMessage(composewords::localNotNoted(path)); }, Qt::QueuedConnection);
        });
        else pb.port = std::make_shared<ws::OpenOnUseBudgetPort>(
            [open]() -> Result<std::shared_ptr<ws::WorkspaceStore>> {
                auto st = open();  // the calling (worker) thread's own connection
                if (!st.ok()) return st.error();
                return std::shared_ptr<ws::WorkspaceStore>(std::move(st).take());
            },
            spendPeriod_.toStdString(), recordOnly);
        pb.sessionLabel = spendPeriod_.toStdString();
        pb.role = role;
        pb.providerProfile = qt::chainProfileText(o);  // MG-4650 (FR-007)
        // MG-4650: the window's own period stays record-only; the person's limits reach the song's total in every studio window.
        const auto prefs = qt::loadStudioProviderPrefs(*s);
        const ai::BudgetLimits limits = o.budget ? *o.budget
                                                 : qt::studioChainLimits(prefs, qt::parameterLimits(settingsPath(), o.claude ? ai::ProviderKind::Claude
                                                                                                                            : ai::ProviderKind::LocalCompatible));
        if (!localWithoutFolder) {
            pb.span = songSpanFor(o, limits, prefs.currency.toStdString());
            pb.span->songsWithoutFolder = composeWithoutFolder;
        }
        // FR-014 (ruling 480): the start of the song's count, read again before every reservation.
        pb.countFrom = [file = settingsPath(), kind = o.claude ? ai::ProviderKind::Claude : ai::ProviderKind::LocalCompatible] {
            return qt::songCountFrom(file, kind);  // ruling 481: no limit moves it
        };
        o.persistentBudget = std::move(pb);
    }
    applySessionRecord(o, role);  // MG-4207
}

namespace {
std::vector<composewords::Asked> askedOf(const std::vector<ComposeRecord::Request>& requests) {
    std::vector<composewords::Asked> out;
    for (const auto& r : requests) out.push_back({r.model, r.asked});
    return out;
}
}  // namespace

QString MainWindow::startNewSongCount() {
    if (doc_->workspaceService() && doc_->workspaceReadOnly())  // MG-4650 (finding 14)
        return tr("This song is open read-only in this window, so its count can't be started again here. Nothing was changed.");
    const QString nothing = tr("No song with a stored record is open in this window, so there is no song count to start again. Nothing was changed.");
    auto open = doc_->workerStoreFactory();
    if (!open) return doc_->attached() ? nothing : startNewComposeCount();
    auto st = open();
    if (!st.ok()) return tr("The song's record cannot be opened (%1). Nothing was changed.").arg(QString::fromStdString(st.error().message));
    std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
    ws::BudgetLimitValues recordOnly;  // as enterInSongRecord opens this window's period
    recordOnly.currency = qt::loadStudioProviderPrefs(*s).currency.toStdString();
    ws::ProviderBudgetLedger ledger(*st.value());
    if (auto p = ledger.openSession(spendPeriod_.toStdString(), recordOnly); !p.ok())
        return tr("The song's record cannot be written (%1). Nothing was changed.").arg(QString::fromStdString(p.error().message));
    const ws::UtcTime at = ws::utcNow();
    if (auto r = ledger.startNewSongCount(spendPeriod_.toStdString(), ws::Actor::user()); !r.ok())
        return tr("The song's record cannot be written (%1). Nothing was changed.").arg(QString::fromStdString(r.error().message));
    claudeSpend_->startNewCount();  // otherwise this window's own count would refuse at once
    localSpend_->startNewCount();
    const std::string t = ws::formatUtc(at);
    return tr("A new count of this song and this window started at %1 UTC.").arg(QString::fromStdString(t.substr(0, 10) + " " + t.substr(11, 5)));
}

QString MainWindow::startNewComposeCount() {
    using Kind = ComposeRecord::NewCount::Kind;
    const auto record = composeRecord_;
    const std::string currency = qt::loadStudioProviderPrefs(*qt::openUserSettings(settingsPath())).currency.toStdString();
    auto done = record->startNewCount(false, currency);
    if (done.kind == Kind::NeedsYes) {
        const auto open = record->openRequests();
        const QPointer<MainWindow> self(this);
        const auto answer = QMessageBox::question(this, tr("Start a new count"), composewords::newCountQuestion(record->file(), askedOf(open.all), open.complete),
                                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (!self || answer != QMessageBox::Yes) return composewords::nothingChanged();
        done = record->startNewCount(true, currency);
    }
    switch (done.kind) {
        case Kind::Started:
        case Kind::WindowOnly:
            claudeSpend_->startNewCount();
            localSpend_->startNewCount();
            return done.kind == Kind::Started ? composewords::newCountStarted(done.at) : composewords::newCountOfWindowOnly(record->file(), done.at);
        case Kind::NotRenamed: return composewords::newCountNotRenamed(record->file());
        case Kind::NotWritten: return composewords::newCountNotWritten(record->file(), done.damagedKept);
        default: return composewords::newCountRefused(record->file());
    }
}

void MainWindow::showComposeRecordAtStart() {
    if (!opt_.workspaceRecoveryPrompt) return;  // this window asks and tells nobody, so nothing is changed or marked as told
    const auto record = composeRecord_;
    const auto found = record->unfinished();
    switch (found.record.state) {
        case ComposeRecord::State::Missing:
        case ComposeRecord::State::Damaged: return addToStatus(composewords::startMissingOrDamaged(record->file()));
        case ComposeRecord::State::Newer: return addToStatus(composewords::startNewer(record->file()));
        case ComposeRecord::State::NotWritable:
        case ComposeRecord::State::Unavailable: return addToStatus(composewords::startNotNow(record->file()));
        default: break;  // Busy: another studio is using it; the next start names what there is
    }
    const QPointer<MainWindow> self(this);
    if (!found.all.empty()) {
        QMessageBox::warning(this, tr("Compose with Claude"), composewords::interrupted(askedOf(found.all)));
        (void)record->told(found.all);  // after the box is closed; when this fails, the next start names them again
    }
    if (!self || found.local.empty()) return;  // MG-4878
    QMessageBox::warning(this, tr("Model on this computer"), composewords::localMayBeLost(askedOf(found.local)));
    (void)record->told(found.local);
}

namespace {
// MG-4207: names a failed append of the session record (FR-011); the exchange's answer is unchanged, nothing retried.
class TellingAuditPort final : public ws::ProviderAuditPort {
public:
    TellingAuditPort(std::shared_ptr<ws::OpenOnUseAuditPort> inner, std::function<void(QString)> tell)
        : inner_(std::move(inner)), tell_(std::move(tell)) {}
    Result<std::int64_t> append(const ws::ProviderAuditRecord& e) override {
        auto r = inner_->append(e);
        if (!r.ok())
            tell_(QCoreApplication::translate("MainWindow", "Not kept with the song: the exchange (%1)").arg(QString::fromStdString(r.error().code)));
        return r;
    }

private:
    std::shared_ptr<ws::OpenOnUseAuditPort> inner_;
    std::function<void(QString)> tell_;
};
}  // namespace

void MainWindow::applySessionRecord(qt::ProviderChainOptions& o, const std::string& role) const {
    QPointer<MainWindow> guard(const_cast<MainWindow*>(this));
    std::function<void(QString)> tell = [guard](QString text) {  // from any thread, shown on the GUI thread
        QMetaObject::invokeMethod(qApp, [guard, text] { if (guard) guard->noteSessionRecord(text); }, Qt::QueuedConnection);
    };
    auto open = doc_->workerStoreFactory();
    if (!open) {
        if (doc_->workspaceService() && doc_->workspaceReadOnly() && !readOnlyRecordNoted_) {
            readOnlyRecordNoted_ = true;
            tell(tr("Not kept with the song: it is open read-only here, so AI exchanges are not recorded."));
        }
        return;
    }
    auto inner = std::make_shared<ws::OpenOnUseAuditPort>([open]() -> Result<std::shared_ptr<ws::WorkspaceStore>> {
        auto st = open();  // the calling (worker) thread's own connection
        if (!st.ok()) return st.error();
        return std::shared_ptr<ws::WorkspaceStore>(std::move(st).take());
    });
    qt::ProviderChainOptions::PersistentAudit pa;
    pa.port = std::make_shared<TellingAuditPort>(inner, tell);
    pa.sessionLabel = spendPeriod_.toStdString();
    pa.role = role;
    pa.providerProfile = qt::chainProfileText(o);  // MG-4650 (FR-007); the row's providerKind still names the kind
    pa.onRecorded = [inner, tell](std::int64_t seq, const mg::ai::StructuredRequest& req, const mg::ai::StructuredResponse& resp,
                                  const mg::ai::PrivacyPolicy& policy) {
        if (!mg::ai::exchangeHasText(req, resp)) return;  // nothing to keep (Edge Cases)
        auto cipher = qt::makePlatformTranscriptCipher();
        if (!cipher || cipher->scheme() == "unavailable") return;  // nothing is kept; the list says why (US2 AS4)
        auto store = inner->open();
        if (!store.ok()) {
            tell(QCoreApplication::translate("MainWindow", "Not kept with the song: the transcript (%1)").arg(QString::fromStdString(store.error().code)));
            return;
        }
        const auto t = mg::ai::keptTranscript(req, resp, policy);  // the MG-4171 redaction, tool calls included
        auto kept = ws::keepExchangeTranscript(*store.value(), seq, ws::TranscriptText{t.request, mg::ai::keptAnswerText(t)}, *cipher);
        if (!kept.ok())
            tell(QCoreApplication::translate("MainWindow", "Not kept with the song: the transcript (%1)").arg(QString::fromStdString(kept.error().code)));
    };
    o.persistentAudit = std::move(pa);
}

void MainWindow::noteSessionRecord(const QString& text) {
    sessionRecordNote_ = text;
    statusBar()->showMessage(text);
}

int MainWindow::expireWorkspaceTranscripts() {
    auto open = doc_->workerStoreFactory();
    if (!open) return 0;  // no writable song open: nothing to do
    auto st = open();
    if (!st.ok()) {
        noteSessionRecord(tr("Expired transcripts were not removed (%1).").arg(QString::fromStdString(st.error().code)));
        return 0;
    }
    auto n = ws::TranscriptVault(*st.value()).purgeExpired(ws::utcNow());
    if (!n.ok()) {
        noteSessionRecord(tr("Expired transcripts were not removed (%1).").arg(QString::fromStdString(n.error().code)));
        return 0;
    }
    if (n.value() > 0)
        noteSessionRecord(tr("%1 expired transcript(s) removed; the music and the record of each exchange are kept.").arg(n.value()));
    return n.value();
}

void MainWindow::linkAcceptedScore() {
    // MG-4207 FR-010: the accepted score is linked only to the exchange the approved change came from. An offline or
    // person's change links nothing (its version already names the offline engine, MG-834); a change whose exchange is
    // not known (restored from a saved session, or no song record when it was made) links nothing and says so.
    if (!session_) return;
    const auto& author = session_->service()->approvedAuthor();
    if (author && author->kind != orch::ProposalAuthorKind::Provider) return;
    if (!author || !author->exchange) {
        noteSessionRecord(tr("The accepted score is not linked: the AI exchange this change came from is not known."));
        return;
    }
    auto* svc = doc_->workspaceService();
    auto open = doc_->workerStoreFactory();
    if (!svc || !open) return;
    auto snap = svc->snapshot(doc_->activeBranch().toStdString());
    if (!snap.ok()) {
        noteSessionRecord(tr("Not kept with the song: the accepted score (%1)").arg(QString::fromStdString(snap.error().code)));
        return;
    }
    auto st = open();
    if (!st.ok()) {
        noteSessionRecord(tr("Not kept with the song: the accepted score (%1)").arg(QString::fromStdString(st.error().code)));
        return;
    }
    const ws::ResultLink link{snap->revision.scoreHash, std::nullopt, snap->revision.id};
    auto linked = ws::ProviderAuditLog(*st.value()).link(*author->exchange, link);
    if (!linked.ok())
        noteSessionRecord(tr("Not kept with the song: the accepted score (%1)").arg(QString::fromStdString(linked.error().code)));
}

QString MainWindow::spendSafetyKey() const {
    std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
    const qt::StudioProviderPrefs p = qt::loadStudioProviderPrefs(*s);
    auto num = [](const std::optional<double>& v) { return v ? QString::number(*v, 'g', 17) : QStringLiteral("-"); };
    return QStringLiteral("%1|%2|%3|%4|%5|%6|%7|%8|%9|")
        .arg(p.budgetMaxRequests)
        .arg(p.budgetMaxTotalTokens)
        .arg(QString::number(p.budgetMaxCost, 'g', 17), p.priceModel, num(p.inputPerMTok), num(p.outputPerMTok), p.currency)
        .arg(doc_->workerStoreFactory()  // the id too (MG-4260): a song opened later can get the address of a closed one
                 ? QString::number(quintptr(doc_->workspaceService()), 16) + QLatin1Char(' ') + QString::fromStdString(doc_->workspaceService()->info().id.str())
                 : doc_->workspaceReadOnly() ? QStringLiteral("read-only")  // MG-4650 (ruling 483): never a chain kept from before the song
                                             : QStringLiteral("none"))
        .arg(p.allowUnpricedBillable ? 1 : 0)  // RP-179 C12-R1
        + p.unconfirmed.join(QLatin1Char('+')) + QLatin1Char('|')  // MG-4379: a lost or confirmed limit makes a new chain
        + num(p.cacheWritePerMTok) + QLatin1Char('|') + num(p.cacheReadPerMTok)  // MG-1330
        + (p.paceFromHeaders ? QStringLiteral("|waits") : QString())  // MG-1369
        + QLatin1Char('|') + qt::parameterLimitsKey(settingsPath());  // MG-4735: a kept connection follows the parameters page too
}

Status MainWindow::loadSongPaused() {  // MG-525: same material and key as Play, without starting playback
    using transport::TransportOwner;
    const Composition c = exporter::applyPreviewMix(doc_->comp(), mixer_->previewMix());
    if (!qt::hasAudibleNotes(c)) return Status::fail("transport.empty", "nothing to play: no unmuted track has notes");
    if (transport_->isOwner(TransportOwner::Song) && !transport_->snapshot().stale) return okStatus();  // current material
    if (midiOutput_->playing()) midiOutput_->stop();  // one sound source (MG-523)
    const QString key = QString("song|%1").arg(QString::fromStdString(mixer_->previewMix().key()));
    return transport_->claimAndLoad(transport::TransportOwner::Song, "song", key, c, {}, instrumentPreview_->backend().get());
}

Status MainWindow::goToBar(int bar) {  // MG-3589
    auto st = loadSongPaused();
    if (!st) {
        statusBar()->showMessage(tr("Nothing to play: no unmuted track has notes"));
        transportStatus_->refresh();
        return st;
    }
    const Composition& c = doc_->comp();
    const int b = std::clamp(bar - 1, 0, std::max(1, c.totalBars()) - 1);
    transport_->seek(c.timeMap.tickToSeconds(c.timeMap.barToTick(b)));
    transportStatus_->refresh();
    statusBar()->showMessage(tr("Bar %1").arg(b + 1));
    return okStatus();
}

Status MainWindow::stepBar(int delta) {  // MG-525
    auto st = loadSongPaused();
    if (!st) {
        statusBar()->showMessage(tr("Nothing to play: no unmuted track has notes"));
        transportStatus_->refresh();
        return st;
    }
    const Composition& c = doc_->comp();
    const int bars = std::max(1, c.totalBars());
    // MG-526: a position a rounding error short of a bar line (seconds of a 90 BPM map) counts as on that bar line, so
    // Next then Previous returns to the same bar (the gate found it landing one bar early).
    const int here = c.timeMap.positionAtSeconds(transport_->snapshot().position + 5e-4).bar;
    const int bar = std::clamp(here + delta, 0, bars - 1);
    transport_->seek(c.timeMap.tickToSeconds(c.timeMap.barToTick(bar)));  // keeps playing when it was playing
    transportStatus_->refresh();
    return okStatus();
}

void MainWindow::returnToStart() {  // MG-525
    if (!loadSongPaused()) {
        transportStatus_->refresh();
        return;
    }
    transport_->seek(0.0);
    transportStatus_->refresh();
}

void MainWindow::announcePosition() {  // MG-525: one announcement on demand; focus stays where it is
    transportStatus_->announceNow();
    statusBar()->showMessage(transportStatus_->text());
}

Status MainWindow::playExternal() {  // MG-523
    // One sound source (FR-007): the in-app transport stops before the external device plays.
    if (transport_->isPlaying()) transport_->stop();
    auto st = midiOutput_->play(doc_->comp());
    // MG-3546 amendment 001: the device has 16 channels, so tracks that share one have one sound.
    const std::string shared = exporter::channelConflictText(doc_->comp());
    const QString mixed = shared.empty() ? QString() : QStringLiteral(". ") + QString::fromStdString(shared);
    statusBar()->showMessage(st ? tr("Playing on external MIDI device %1").arg(midiOutput_->deviceName()) + mixed
                                : (st.error().code == "midi.no_output" ? tr("Choose a MIDI output first (Transport > MIDI devices).")
                                                                        : tr("Nothing to play: no unmuted track has notes")));
    return st;
}

void MainWindow::toggleRecording() {  // MG-522
    QString err;
    const bool ok = recorder_->recording() ? recorder_->stop(&err) : recorder_->start(&err);
    if (!ok) statusBar()->showMessage(err);
    if (auto* a = findChild<QAction*>("actionRecordArm")) {
        const QSignalBlocker block(a);
        a->setChecked(recorder_->armed());
    }
}

ExportAssistantDialog* MainWindow::exportAssistant() {  // MG-524
    if (!exportAssistant_)
    {
        exportAssistant_ = new ExportAssistantDialog(doc_, [this] { return instrumentPreview_ ? instrumentPreview_->backend().get() : nullptr; },
                                                     [this] { return settingsPath(); }, this);
        exportAssistant_->setRunHooks([this] { ++exportAttempts_; }, [this] { return std::exchange(nextExportFail_, std::string()); });  // MG-1077
    }
    return exportAssistant_;
}

MidiDevicesDialog* MainWindow::midiDevicesDialog() {  // MG-521
    if (!midiDevicesDialog_) {
        midiDevicesDialog_ = new MidiDevicesDialog(midiInput_, [this] {
            std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
            return s->value("midi/inputDevice").toString();
        }, this);
        midiDevicesDialog_->attachOutput(midiOutput_, [this] {  // MG-523
            std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
            return s->value("midi/outputDevice").toString();
        });
        midiDevicesDialog_->setRecordingActive([this] { return recorder_ && recorder_->recording(); });  // MG-2554
    }
    return midiDevicesDialog_;
}

void MainWindow::build() {
    doc_ = new StudioDocument(this);
    doc_->setStudioDataFolder(QFileInfo(verbCliFolder(opt_.settingsFile)).absolutePath());  // MG-5354
    doc_->setLastLocalSend([record = composeRecord_]() -> std::optional<ws::EarlierSend> {  // MG-4878
        const auto last = record->lastLocal();
        if (!last) return std::nullopt;
        return ws::EarlierSend{ws::formatUtc(last->asked).substr(0, 19) + "Z", last->model};
    });
    // MG-4707: every paid door asks the open song whether paid work may start (FR-002, FR-004, FR-008), from any thread.
    qt::setPaidWorkCheck([note = doc_->saveNote()]() -> std::optional<std::string> {
        if (const auto why = StudioDocument::paidWorkPauseText(note->now())) return why->toStdString();
        return std::nullopt;
    }, this, [note = doc_->saveNote()]() -> std::optional<std::string> {
        // MG-4707 ruling 369: without a song folder an answer that may cost money has no stored place (owner wording, draft).
        if (note->now().hasFolder) return std::nullopt;
        return std::string(qt::kNoFolderPauseText);
    }, [note = doc_->saveNote()] { return note->now().readOnly; });
    // MG-4877, MG-5305: a window that runs already uses the usual recovery file, so this one takes a name of its own.
    if (!doc_->setJournalPath(opt_.journalPath)) (void)doc_->keepJournalForLater();
    doc_->setSecondKeptEditsFolder(QFileInfo(opt_.journalPath).absolutePath());  // MG-4370: when the song folder takes no file
    // MG-2213: a tempo, metre or key change that reaches locked material asks first (Cancel is the default).
    doc_->setLockWarningConfirm([this](const QString& warning) { return askLockWarning(this, warning); });
    // MG-392: one shared presentation model and command dispatcher per window; it publishes the document's revision.
    presentation_ = new ShellPresentation(doc_, this);
    (void)presentation_->dispatcher().add({"actionUndo", tr("Undo").toStdString(), true, true},
                                          [this](const shell::CommandContext&) { doc_->undo(); return okStatus(); },
                                          [this] { return doc_->canUndo(); });
    (void)presentation_->dispatcher().add({"actionRedo", tr("Redo").toStdString(), true, true},
                                          [this](const shell::CommandContext&) { doc_->redo(); return okStatus(); },
                                          [this] { return doc_->canRedo(); });
    // MG-396: transport commands (behaviour unchanged: the same play/pause and stop paths).
    (void)presentation_->dispatcher().add({"actionPlay", tr("Play/Pause").toStdString()},
                                          [this](const shell::CommandContext&) { togglePlayback(); return okStatus(); });
    (void)presentation_->dispatcher().add({"actionStop", tr("Stop").toStdString()},
                                          [this](const shell::CommandContext&) { stopPlayback(); return okStatus(); });
    timeline_ = new TimelineWidget(doc_, this);
    roll_ = new PianoRollWidget(doc_, this);
    // MG-520: a keyboard strip beside the roll (same rows) auditions keys; the transport is attached once it exists.
    auto* rollArea = new QWidget(this);
    rollArea->setObjectName("pianoRollArea");
    auto* rollRow = new QHBoxLayout(rollArea);
    rollRow->setContentsMargins(0, 0, 0, 0);
    rollRow->setSpacing(0);
    rollRow->addWidget(roll_, 1);
    auto* split = new QSplitter(Qt::Vertical, this);
    split->addWidget(timeline_);
    split->addWidget(rollArea);
    split->setStretchFactor(1, 3);
    setCentralWidget(split);
    auto dock = [this](QWidget* w, const QString& title, const QString& name, Qt::DockWidgetArea area) {
        auto* d = new QDockWidget(title, this);
        d->setObjectName(name);
        // MG-534: each panel sits in a frameless scroll area, so a tall panel (large font or display scale) scrolls
        // inside its dock instead of forcing the window taller than the screen; it never shrinks below its minimum size.
        auto* scroll = new PanelScrollArea(d);  // MG-599: a QScrollArea with a strip for the panel's help line
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setFocusPolicy(Qt::NoFocus);
        scroll->setWidget(w);
        d->setWidget(scroll);
        d->setAccessibleName(title);
        addDockWidget(area, d);
        return d;
    };
    tracks_ = new TrackPanel(doc_, this);
    chords_ = new ChordEditor(doc_, this);
    quality_ = new QualityDashboard(doc_, this);
    variations_ = new VariationBrowser(doc_, this);
    evaluation_ = new EvaluationPanel(doc_, this);  // MG-276
    jobs_ = new JobManager(this);
    models_ = new ModelManager(opt_.settingsFile, this, opt_.credentialStore, opt_.credentialTarget);
    models_->setProviderFactory(providerFactory_);  // MG-482
    models_->setSongRecord([this](qt::ProviderChainOptions& o, const std::string& role) { enterInSongRecord(o, role); });  // MG-4287
    {
        // MG-484: the persisted role routing table (role, task and profile ids only; invalid data loads the offline default).
        std::unique_ptr<QSettings> st = qt::openUserSettings(opt_.settingsFile);
        routing_ = qt::loadRoutingTable(*st);
    }
    // MG-172: consent grants live next to the other per-user settings; a revocation invalidates running jobs.
    consent_ = std::make_unique<qt::ConsentStore>(opt_.settingsFile);
    consent_->addRevocationListener([epoch = consentEpoch_, asked = askedByJobs_, store = consent_.get()](const QString& key) {
        ++*epoch;
        std::lock_guard<std::mutex> l(asked->m);
        for (const auto& [provider, consent] : asked->providers) {
            if (!key.isEmpty() && consent != key) continue;
            provider->cancel();  // MG-4353: the request that is running now, too
            store->noteStoppedRequest();
        }
    });
    library_ = std::make_unique<qt::LibraryDb>();
    if (library_->open(opt_.libraryPath).ok()) { library_->markInterruptedJobs(); libraryPanel_ = new LibraryPanel(library_.get(), this); }
    dock(tracks_, tr("Tracks"), "dockTracks", Qt::LeftDockWidgetArea);
    dock(chords_, tr("Chords"), "dockChords", Qt::RightDockWidgetArea);
    auto* q = dock(quality_, tr("Quality"), "dockQuality", Qt::BottomDockWidgetArea);
    auto* v = dock(variations_, tr("Variations"), "dockVariations", Qt::BottomDockWidgetArea);
    auto* j = dock(jobs_, tr("Jobs"), "dockJobs", Qt::BottomDockWidgetArea);
    auto* m = dock(models_, tr("Models"), "dockModels", Qt::RightDockWidgetArea);
    tabifyDockWidget(q, v);
    tabifyDockWidget(v, j);
    tabifyDockWidget(j, dock(evaluation_, tr("Evaluation"), "dockEvaluation", Qt::BottomDockWidgetArea));  // MG-276
    j->raise();  // keep the pre-MG-276 visible tab; the evaluation panel computes only when shown
    if (libraryPanel_) {
        tabifyDockWidget(m, dock(libraryPanel_, tr("Library"), "dockLibrary", Qt::RightDockWidgetArea));
        connect(libraryPanel_, &LibraryPanel::openRequested, this, [this](const QString& p) { openLibraryEntry(p); });
    }
    mgl_ = new MglEditorPanel(doc_, this);  // MG-162: plan editor; applies through doc_ (one undo step), never bypasses locks
    tabifyDockWidget(m, dock(mgl_, tr("MGL plan"), "dockMgl", Qt::RightDockWidgetArea));
    generators_ = new GeneratorBrowserPanel(doc_, opt_.settingsFile, this);  // MG-256: preview never changes doc_; apply is one undo step
    tabifyDockWidget(m, dock(generators_, tr("Generators"), "dockGenerators", Qt::RightDockWidgetArea));

    // MG-221: composer session (MG-218 coordinator); offline unless the user ticks provider use and consents (MG-171)
    // MG-330: the window owns the composer session service; the panel is a view that may be closed and recreated.
    session_ = new ComposerSessionPanel(new ComposerSessionService(doc_, this), this);
    session_->setPlanSupplier([this] { return mgl_->planText(); });
    connect(session_->service(), &ComposerSessionService::updated, this, [this, svc = session_->service()] {  // MG-4878
        if (!svc->isRunning() && svc->unsavedAnswers() == 0) composeRecord_->noteAnswersDecided();
    });
    session_->setConsent(consent_.get(), [this](const qt::ConsentRequest& r) {
        if (consentPrompter_) return consentPrompter_(r);
        ConsentDialog dlg(r, this);
        dlg.exec();
        return dlg.chosenScope();
    });
    // MG-611: roles whose stored Roles-panel configuration names a provider profile with tools switched off run without
    // tools; every other provider role uses its tools when the provider reports tool use.
    session_->service()->setRoleToolsDisabled([this]() -> mg::Result<std::set<std::string>> {
        std::set<std::string> off;
        if (ws::WorkspaceService* svc = doc_->workspaceService()) {
            auto all = orch::RoleConfigService(svc->store()).all();
            if (!all.ok()) return all.error();  // MG-1375: a saved limit that can't be read can't be kept; the session switches the tools off and says so
            for (const auto& c : all.value())
                if (c.config.providerProfile != "offline" && !c.config.settings.toolsEnabled) off.insert(c.config.role);
        }
        return off;
    });
    session_->service()->setRoleInputMultiples([this]() {  // MG-1375
        ws::WorkspaceService* svc = doc_->workspaceService();
        const auto all = svc ? orch::RoleConfigService(svc->store()).all() : mg::Result<std::vector<orch::StoredRoleConfiguration>>(std::vector<orch::StoredRoleConfiguration>{});
        using Limits = mg::Result<std::map<std::string, int>>;
        return all.ok() ? Limits(orch::roleInputMultiples(all.value())) : Limits(all.error());
    });
    // MG-482: the session's provider (also used by the orchestration coordinator) comes from the shared factory. The
    // chain carries a consent gate on this (GUI) thread's store; the panel still asks for consent before it starts.
    session_->setProviderSupplier([this]() -> ComposerSessionPanel::ProviderAccess {
        ComposerSessionPanel::ProviderAccess a;
        const auto ps = models_->providerSettings();
        const QString why = models_->providerGateReason();
        if (const auto id = qt::profileFromSettings(ps); id.ok()) a.profile = QString::fromStdString(id.value().id);  // MG-1313
        // MG-4036 send-rights: checked-by src/gui/composer_session.cpp: the session asks once per imported song and tags its requests.
        qt::ProviderChainOptions o;
        o.liveNetwork = qt::perUserNetworkSettingsSource(opt_.settingsFile);  // MG-4227: each request is judged against the person's current network settings (MG-2335)
        o.entry = qt::ProviderEntryPoint::ComposerSession;
        if (ps.provider == qt::ProviderChoice::LocalCompatible && why.isEmpty()) {
            auto cfg = models_->approvedLlm();
            if (!cfg) {
                a.unavailable = models_->llmGateReason();
                return a;
            }
            o.local = *cfg;
            a.model = cfg->model;  // MG-4765
            // MG-486: a local route that needs consent under the policy gets the same consent gate as Claude; the
            // panel asks before it starts (the chain reports requiresConsent).
            if (ai::consentRequired(ai::ProviderKind::LocalCompatible, !qt::endpointIsLoopback(cfg->baseUrl), cfg->consentPolicy)) {
                a.request = localConsentRequest(*cfg);
                // The adapter's own check (like Claude's): fails after any revocation; the gate checks the grant.
                o.local->consent = [e = consentEpoch_, epoch = consentEpoch_->load()] { return e->load() == epoch; };
                o.consentStore = consent_.get();
                o.consentRequest = a.request;
            }
        } else if (ps.provider != qt::ProviderChoice::Claude || !why.isEmpty()) {
            a.unavailable = why.isEmpty() ? tr("no provider selected in the Models panel") : why;
            return a;
        } else {
            a.request = qt::consentRequestFor(ps);
            a.model = ps.claudeModel;
            const int epoch = consentEpoch_->load();
            auto cfg = models_->claudeConfig([e = consentEpoch_, epoch] { return e->load() == epoch; });
            if (!cfg) {
                a.unavailable = tr("the Claude configuration is incomplete");
                return a;
            }
            o.claude = *cfg;
            o.consentStore = consent_.get();
            o.consentRequest = a.request;
        }
        applySpendSafety(o, "composer_session");  // MG-833: the person's limits and prices; spend recorded in the song
        if (o.consentRequest) a.request = *o.consentRequest;
        auto chain = providerFactory_->build(std::move(o));
        if (!chain) {
            a.unavailable = QString::fromStdString(chain.error().message);
            return a;
        }
        if (const auto no = chain.value()->priceRefusal()) a.noPrice = QString::fromStdString(no->message);
        a.provider = std::shared_ptr<qt::ProviderChain>(std::move(chain).take());
        return a;
    });
    // MG-4844: the same settings as above, read without building a connection.
    session_->setNamedAiSource([this] {
        const auto ps = models_->providerSettings();
        const bool claude = ps.provider == qt::ProviderChoice::Claude;
        const auto local = claude ? std::nullopt : models_->approvedLlm();
        const QString why = models_->providerGateReason();
        if (!why.isEmpty() || (!claude && !local)) return ComposerSessionService::NamedAi{{}, {}, why.isEmpty() ? models_->llmGateReason() : why};
        const QString address = claude ? ps.claudeEndpoint : local->baseUrl, model = claude ? ps.claudeModel : local->model;
        return ComposerSessionService::NamedAi{QStringLiteral("%1|%2|%3").arg(int(ps.provider)).arg(address, model),
                                               recipientWords(claude, address, model, !claude && !qt::endpointIsLoopback(address)), {},
                                               claude ? models_->accountInUse() : AccountInUse()};
    });
    // MG-4105: a run going on a provider built with other network settings ends when the Models panel changes them.
    session_->setNetworkKeySource([this] { return networkSettingsKey(models_->networkSettings()); });
    // MG-4227, MG-4436: only a chosen Offline.
    session_->setOfflineSource([this] { return models_->networkModeStored() && models_->networkSettings().mode == qt::NetworkMode::Offline; });
    connect(models_, &ModelManager::providerChanged, session_, [this] { session_->networkSettingsChanged(); });
    tabifyDockWidget(m, dock(session_, tr("Composer session"), "dockComposerSession", Qt::RightDockWidgetArea));

    // MG-292: provider studio (offline by default; shares this window's consent store; never contacts anything by itself).
    providerStudio_ = new ProviderStudio(models_, consent_.get(), opt_.settingsFile, this);
    providerStudio_->setProviderFactory(providerFactory_);  // MG-482
    providerStudio_->setSpendCount([this](ai::ProviderKind way) { return spendCount(way); });  // MG-4735
    providerStudio_->setNewSongCount([this] { return startNewSongCount(); });  // MG-4650 (FR-016)
    providerStudio_->setSongRecord([this](qt::ProviderChainOptions& o, const std::string& role) { enterInSongRecord(o, role); });  // MG-4287
    tabifyDockWidget(m, dock(providerStudio_, tr("Provider studio"), "dockProviderStudio", Qt::RightDockWidgetArea));
    if (auto* lib = findChild<QDockWidget*>("dockLibrary")) lib->raise();  // keep the pre-MG-162 visible tab
    else m->raise();
    connect(tracks_, &TrackPanel::trackActivated, roll_, &PianoRollWidget::setTrack);
    // MG-568 follow-up (KJ-F2): a track switched with Alt+Down/Alt+Up in the classic roll becomes the Tracks panel's row.
    connect(roll_, &PianoRollWidget::activeTrackChanged, this, [this](StableId id) {
        const auto& ts = doc_->comp().tracks;
        for (int i = 0; i < int(ts.size()); ++i)
            if (ts[std::size_t(i)].id == id) tracks_->setCurrentCell(i, TrackPanel::Name);
    });
    transport_ = new qt::TransportService(opt_.audioDevice, this);  // MG-512: one transport, one player
    generators_->setTransport(transport_);  // MG-1549: generator auditions play through the one transport
    applyMemoryBudget();  // MG-548
    {
        // MG-521: MIDI input opens a device only when the person chooses one; the remembered name only preselects it.
        midiInput_ = new qt::MidiInputService(opt_.midiInputPortFactory ? opt_.midiInputPortFactory() : qt::makeWinMmInputPort(), this);
        connect(midiInput_, &qt::MidiInputService::stateChanged, this, [this] {
            using S = qt::MidiInputService::State;
            if (midiInput_->state() == S::Connected || midiInput_->state() == S::Off) {
                std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
                s->setValue("midi/inputDevice", midiInput_->deviceName());
            }
            statusBar()->showMessage(midiInput_->statusText());
        });
        // MG-525: an accessible transport status (never focusable; text is its spoken name; throttled announcements).
        transportStatus_ = new TransportStatusLabel(transport_, doc_, [this] { return roll_->track(); }, this);
        statusBar()->addPermanentWidget(transportStatus_);
        // MG-523: external MIDI output; opened only on an explicit choice; every stop sends the safe reset.
        midiOutput_ = new qt::MidiOutputService(opt_.midiOutputPortFactory ? opt_.midiOutputPortFactory() : qt::makeWinMmOutputPort(), this);
        connect(midiOutput_, &qt::MidiOutputService::stateChanged, this, [this] {
            using S = qt::MidiOutputService::State;
            if (midiOutput_->state() == S::Connected || midiOutput_->state() == S::Off) {
                std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
                s->setValue("midi/outputDevice", midiOutput_->deviceName());
            }
            statusBar()->showMessage(midiOutput_->statusText());
        });
        // MG-522: recording into the explicitly armed track; a take starts at the song playhead when the song holds
        // the transport, else at the start. Status messages never move the focus.
        recorder_ = new MidiRecorder(doc_, midiInput_, this);
        recorder_->setStartTickProvider([this]() -> Tick {
            if (!transport_->isOwner(transport::TransportOwner::Song)) return 0;
            return doc_->comp().timeMap.secondsToTick(transport_->snapshot().position);
        });
        // MG-1573: the count-in click plays on the chosen external MIDI output (playback only, never in the song).
        recorder_->setClickSink(
            [this](const Composition& click) {
                if (midiOutput_->state() != qt::MidiOutputService::State::Connected) return false;
                if (midiOutput_->playing()) midiOutput_->stop();
                return static_cast<bool>(midiOutput_->play(click));
            },
            [this] {
                if (midiOutput_->playing()) midiOutput_->stop();
            });
        connect(recorder_, &MidiRecorder::armEnded, this, [this](const QString& why) {
            // MG-4499: after the words of the way that brought the other song, which come next and would hide it.
            QTimer::singleShot(0, this, [this, why] {
                const QString now = statusBar()->currentMessage();
                if (!now.contains(why)) statusBar()->showMessage(now.isEmpty() ? why : now + QStringLiteral("  ") + why);
            });
        });
        connect(recorder_, &MidiRecorder::stateChanged, this, [this] {
            if (!recorder_->statusText().isEmpty()) statusBar()->showMessage(recorder_->statusText());
            if (auto* a = findChild<QAction*>("actionRecordArm")) {
                const QSignalBlocker block(a);
                a->setChecked(recorder_->armed());
            }
            if (recorder_->hasPendingTake() && !recorder_->recording()) {
                showTakeReview();
            }
        });
    }
    {
        // MG-520: key audition through the active track's instrument and the selected instrument source.
        keyAudition_ = new KeyAuditioner(doc_, transport_, [this] { return instrumentPreview_ ? instrumentPreview_->backend().get() : nullptr; },
                                         [this] { return roll_->track(); }, this);
        keyboard_ = new KeyAuditionStrip(keyAudition_, roll_->parentWidget());
        keyboard_->setRowMapping(roll_->topPitch(), roll_->noteHeight());
        qobject_cast<QHBoxLayout*>(roll_->parentWidget()->layout())->insertWidget(0, keyboard_);
    }
    {
        // MG-294: the user-local SoundFont approval manifest next to the settings file (nothing is shipped).
        const QString userManifest = opt_.settingsFile.isEmpty() ? qt::defaultUserSoundFontManifest()
                                                                 : QFileInfo(opt_.settingsFile).absolutePath() + "/soundfonts.json";
        instrumentPreview_ = new InstrumentPreviewPanel(doc_, transport_, opt_.settingsFile, QStringList{},
                                                        userManifest, this);
        tabifyDockWidget(q, dock(instrumentPreview_, tr("Instrument preview"), "instrumentPreviewDock", Qt::BottomDockWidgetArea));
        j->raise();
        connect(instrumentPreview_, &InstrumentPreviewPanel::backendChanged, this, [this] {
            transport_->invalidateAll();  // every rendered audio used the old instruments
            transport_->renderCache()->clear();  // MG-518: no cached audio of the old instrument source
        });
        // MG-515: instrument browser (GM search, pitch audition through the shared transport with the current
        // instrument source, set track instrument as one undo step).
        instrumentBrowser_ = new InstrumentBrowserPanel(doc_, transport_, [this] { return instrumentPreview_->backend().get(); }, this);
        tabifyDockWidget(q, dock(instrumentBrowser_, tr("Instrument browser"), "instrumentBrowserDock", Qt::BottomDockWidgetArea));
        // MG-516: track mixer (song values as undo steps; preview-only trim/mute applied to song renders only).
        mixer_ = new TrackMixerPanel(doc_, this);
        tabifyDockWidget(q, dock(mixer_, tr("Track mixer"), "trackMixerDock", Qt::BottomDockWidgetArea));
        connect(mixer_, &TrackMixerPanel::previewMixChanged, this, [this] { transport_->invalidate(transport::TransportOwner::Song); });
        // MG-517: observed per-track meters in the mixer; measured when song audio is loaded while the dock is open.
        meters_ = new qt::MeterService(transport_, this);
        mixer_->setMeterService(meters_);
        if (auto* md = findChild<QDockWidget*>("trackMixerDock"))
            connect(md, &QDockWidget::visibilityChanged, this, [this](bool visible) {
                if (visible && transport_->isOwner(transport::TransportOwner::Song) && !meters_->measured()) measureMeters();
            });
        j->raise();
    }
    {
        // MG-293: composer workbench; only loadPlanText/approve change doc_ (one undo step each); audition claims the shared transport (MG-512).
        workbench_ = new ComposerWorkbench(doc_, transport_, this);
        tabifyDockWidget(m, dock(workbench_, tr("Composer workbench"), "dockComposerWorkbench", Qt::RightDockWidgetArea));
        if (auto* lib = findChild<QDockWidget*>("dockLibrary")) lib->raise();  // keep the visible tab unchanged
        else m->raise();
    }
    connect(doc_, &StudioDocument::changed, this, [this] {
        transport_->invalidate(transport::TransportOwner::Song);  // never keep playing stale song material
        transport_->renderCache()->invalidateScope("song");    // MG-518: an edit drops the earlier song audio
        transport_->renderCache()->invalidatePrefix("stem:");  // and the meter stems of earlier versions
        setWindowTitle(QString("MidiGenesis Studio - %1%2").arg(QString::fromStdString(doc_->comp().title), doc_->dirty() ? " *" : ""));
        if (roll_->track() == 0 && !doc_->comp().tracks.empty()) roll_->setTrack(doc_->comp().tracks.front().id);
        if (doc_->attached() && !doc_->workspaceReadOnly())  // MG-343: studio view kept as session data
            (void)doc_->setDraftDirty(QStringLiteral("session.view"), QStringLiteral("{\"track\":%1}").arg(roll_->track()));
    });
    statusBar()->showMessage(tr("Ready. Offline algorithmic engine; no network used."));
    // MG-342: save status badge; "saved" only after the version is stored and names that version.
    saveBadge_ = new QLabel(this);
    saveBadge_->setObjectName("saveBadge");
    saveBadge_->setFocusPolicy(Qt::TabFocus);
    statusBar()->addPermanentWidget(saveBadge_);
    mirrorStatusMessage(statusBar());  // MG-535: a notice longer than the bar stays available in full
    // MG-537: alerts as status text and announcements on the status bar; never focus, never a window.
    alerts_ = new AlertCenter(statusBar(), [this](const QString& t) { statusBar()->showMessage(t); }, this);
    connect(doc_, &StudioDocument::saveStateChanged, alerts_, [this] { alerts_->onSaveBadge(doc_->saveBadge()); });
    if (session_) {  // the window owns the service; it outlives a recreated panel (MG-330)
        ComposerSessionService* svc = session_->service();
        connect(svc, &ComposerSessionService::updated, alerts_, [this, svc] {
            int awaiting = 0;
            for (const auto& row : svc->proposalRows()) awaiting += row.approvable ? 1 : 0;
            alerts_->onComposer(svc->statusText(), svc->providerNotice(), awaiting, svc->refusals(), svc->refusalText());
        });
        connect(svc, &ComposerSessionService::aiChangeDecided, alerts_, [this](bool applied, const QString& text) {  // MG-2430; MG-4866: a refused one interrupts
            if (aiChangeAnnouncements_) alerts_->post(AlertKind::AiChange, applied ? AlertLevel::Polite : AlertLevel::Assertive, text);
        });
        // MG-4207: the accepted score is stored with the exchange the approved change came from, and with no other.
        connect(svc, &ComposerSessionService::aiChangeDecided, this, [this](bool applied, const QString&) {
            if (applied) linkAcceptedScore();
        });
    }
    // MG-4207: expired song transcripts go when a song is opened, once the window runs (a song attached at start) and
    // every 60 minutes.
    connect(doc_, &StudioDocument::projectOpened, this, [this] { expireWorkspaceTranscripts(); });
    workspaceTranscriptExpiryTimer_ = new QTimer(this);
    workspaceTranscriptExpiryTimer_->setObjectName("workspaceTranscriptExpiryTimer");
    workspaceTranscriptExpiryTimer_->setInterval(60 * 60 * 1000);
    connect(workspaceTranscriptExpiryTimer_, &QTimer::timeout, this, [this] { expireWorkspaceTranscripts(); });
    workspaceTranscriptExpiryTimer_->start();
    QTimer::singleShot(0, this, [this] { expireWorkspaceTranscripts(); });

    // MG-382: the active branch, as text (never colour only); shown for song workspaces.
    branchBadge_ = new QLabel(this);
    branchBadge_->setObjectName("branchBadge");
    branchBadge_->setFocusPolicy(Qt::TabFocus);
    statusBar()->addPermanentWidget(branchBadge_);
    connect(doc_, &StudioDocument::saveStateChanged, this, &MainWindow::updateSaveBadge);
    // MG-3934: what the song folder took back; the notice list keeps every text of the status bar.
    connect(doc_, &StudioDocument::editsTakenBack, this, [this](const QString& text) {
        statusBar()->showMessage(closing_ ? tr("%1 The window stays open; close it again to leave.").arg(text) : text);
    });
    connect(doc_, &StudioDocument::undoRefused, this, [this](const QString& text) { statusBar()->showMessage(text); });
    // MG-345: Windows session end (logoff, restart): the same close sequence without any prompt. MG-4370: edits that the song
    // still refuses are kept in a file and offered when the song is opened again.
    connect(qApp, &QGuiApplication::commitDataRequest, this, [this](QSessionManager&) {
        holdBatchesAtSessionEnd();  // it also says that the session ends (sessionEnds_) and takes that back after a minute
        // MG-4448: one more try to store an action's answer; Windows waits for no question. Another program can still stop the end of
        // the session, so closing asks again after that minute.
        for (auto* action : findChildren<ContextActionDialog*>()) (void)action->storeAnswer();
        // MG-4942: nobody can be asked, so of a text that looks like it holds an access key everything else is kept.
        if (doc_->attached()) {
            auto texts = textsOnlyHere();
            for (auto& [key, text] : texts) text = withoutKeys(key, text);
            QStringList said;
            (void)keepTexts(texts, said);
            if (!said.isEmpty()) statusBar()->showMessage(said.join(QLatin1Char(' ')));  // read when the sign-out is called off
        }
        (void)doc_->shutdown([this] {
            if (session_ && session_->service()->isRunning()) session_->service()->cancel();
        });
    }, Qt::DirectConnection);
    connect(doc_, &StudioDocument::journalLarge, this, [this](qint64 bytes) {  // MG-344
        statusBar()->showMessage(tr("The workspace journal is large (%1 MB): another reader keeps it from being folded back. "
                                    "Close other windows or tools reading this song, or reopen it. Saved versions are not affected.")
                                     .arg(bytes / (1024 * 1024)));
    });
    connect(doc_, &StudioDocument::changed, this, &MainWindow::updateSaveBadge);
    for (auto signal : {&StudioDocument::changed, &StudioDocument::saveStateChanged}) connect(doc_, signal, this, &MainWindow::endReopenedDraftNotice);
    for (auto signal : {&StudioDocument::changed, &StudioDocument::projectOpened, &StudioDocument::songLoaded})  // MG-4650 (finding 12)
        connect(doc_, signal, this, [this] { songReadOnlyNow_->store(doc_->workspaceReadOnly()); });
    connect(doc_, &StudioDocument::changed, this, &MainWindow::sayNewPrivatePlaces);
    // MG-3802: the batches of the open song (read from its folder; nothing is contacted).
    connect(doc_, &StudioDocument::changed, providerStudio_, [this] { providerStudio_->setSongFolder(doc_->workspaceFolder(), doc_->workspaceReadOnly()); });
    updateSaveBadge();
    // MG-348: backup status and the scheduled backup check (only with an attached song workspace).
    backupLabel_ = new QLabel(this);
    backupLabel_->setObjectName("backupStatusLabel");
    backupLabel_->setFocusPolicy(Qt::TabFocus);
    statusBar()->addPermanentWidget(backupLabel_);
    if (const qt::StudioProfile* own = qt::studioProfile()) {  // MG-5234
        auto* note = new QLabel(qt::ownProfileNote(), this);
        note->setObjectName("ownProfileNote");
        note->setToolTip(QDir::toNativeSeparators(own->folder));
        note->setAccessibleDescription(note->toolTip());
        statusBar()->addPermanentWidget(note);
    }
    connect(doc_, &StudioDocument::backupStatusChanged, this, &MainWindow::updateBackupStatus);
    // MG-2808: free space and last saved version; the low-space warning also reaches the status message once.
    auto* storage = new StorageStatusLabel(doc_, this);
    statusBar()->addPermanentWidget(storage);
    connect(storage, &StorageStatusLabel::lowSpace, this, [this](const QString& w) { statusBar()->showMessage(w); });
    backupTimer_ = new QTimer(this);
    backupTimer_->setInterval(60000);
    connect(backupTimer_, &QTimer::timeout, this, [this] { (void)doc_->tickBackups(); });
    updateBackupStatus();
    autosave_ = new QTimer(this);
    autosaveLabel_ = new QLabel(this);  // MG-3913
    autosaveLabel_->setObjectName("autosaveStatusLabel");
    statusBar()->addPermanentWidget(autosaveLabel_);
    connect(autosave_, &QTimer::timeout, this, [this] { (void)runAutosave(); });
    if (opt_.autosaveMs > 0)  // MG-4303 FR-010: a private mark is in the recovery copy at once
        connect(doc_, &StudioDocument::classicMarksChanged, this, [this] { (void)runAutosave(); });
    if (opt_.autosaveMs > 0) autosave_->start(opt_.autosaveMs);
    closeDecider_ = [this] {
        // RP-178 F2-01: in a song workspace the close prompt appears only when the final save failed; its buttons say
        // what they do (retry, recovery copy, close and lose the changes, cancel).
        if (doc_->attached()) return askCloseAfterFailedSave();
        auto b = QMessageBox::question(this, tr("Unsaved changes"), tr("Save changes before closing?"), QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        return b == QMessageBox::Save ? 0 : b == QMessageBox::Discard ? 1 : 2;
    };
    newSongDecider_ = [this] {  // MG-1672: File > New on an unsaved song outside a song workspace
        QMessageBox box(QMessageBox::Question, tr("New song"), tr("The song has unsaved changes."),
                        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, this);
        box.setObjectName(QStringLiteral("newSongUnsavedBox"));
        box.setInformativeText(tr("Save them before starting a new song, discard them (Undo still brings this song back), or cancel."));
        box.setDefaultButton(QMessageBox::Save);
        box.setEscapeButton(QMessageBox::Cancel);
        const int answer = box.exec();
        return answer == QMessageBox::Save ? 0 : answer == QMessageBox::Discard ? 1 : 2;
    };
    doc_->setOtherSongQuestion([this] { return askBeforeOtherSong(tr("Open another song"), false); });  // MG-4349
    recoveryOffer_ = [this] {  // MG-1632: Yes restores; No, Escape and the close button keep the journal; Discard asks again
        const auto b = QMessageBox::question(this, tr("Recover"), tr("A recovery journal was found. Restore the last autosaved state?\n\nNo keeps the journal for later and offers it again at the next start. Discard deletes it after you confirm."),
                                             QMessageBox::Yes | QMessageBox::No | QMessageBox::Discard, QMessageBox::Yes);
        if (b == QMessageBox::Yes) return JournalOffer::Restore;
        if (b == QMessageBox::Discard) return confirmJournalDiscard(this) ? JournalOffer::Discard : JournalOffer::Keep;
        return JournalOffer::Keep;
    };
    rollCues_ = new RollSoundCues(transport_, settingsPath(), this);  // MG-2218: off until switched on
    // MG-393 migration flag: the Studio 2.0 shell is built only on request; classic stays the default.
    if (opt_.shell == QStringLiteral("studio2")) {
        shell_ = new StudioShell(this);
        if (LayeredRollWidget* roll = shell_->layeredRoll()) rollCues_->attach(roll);  // MG-2218
        // MG-549: a fallback of the roll's drawing to software is told once, politely, without moving focus.
        if (LayeredRollWidget* roll = shell_->layeredRoll(); roll && alerts_)
            connect(roll, &LayeredRollWidget::renderFallback, alerts_,
                    [this](const QString& text) { alerts_->post(AlertKind::Rendering, AlertLevel::Polite, text); });
        // MG-2522: a refused roll edit is announced with the selected note and a next step; the announcement is raised
        // on the status bar, so focus, selection and the note cursor stay where they are.
        if (LayeredRollWidget* roll = shell_->layeredRoll(); roll && alerts_)
            connect(roll, &LayeredRollWidget::editRefused, alerts_, [this, roll](const QString& code, const QString& message) {
                const auto ids = roll->gesture().selectedIds();
                const QString words = ids.size() == 1 ? describeRollNote(*roll, ids.front())
                                      : ids.empty()   ? QString()
                                                      : tr("%n notes", "", int(ids.size()));
                alerts_->post(AlertKind::Edit, AlertLevel::Assertive, rollRefusalAnnouncement(code, message, words));
            });
    } else if (!opt_.shell.isEmpty() && opt_.shell != QStringLiteral("classic"))
        statusBar()->showMessage(tr("Unknown shell \"%1\"; the classic studio is shown (use classic or studio2).").arg(opt_.shell));
    (void)installContextAiActions(this);  // MG-594: AI actions in the editors' context menus and the AI actions toolbar
    (void)installAiActivity(this);        // MG-595: AI activity dock and its status-bar button
    buildMenus();
    (void)installSettingsWindow(this);  // MG-601: one Settings window, Tools > Settings... (Ctrl+,)
    (void)installLevelPresenter(this);  // MG-602: Simple and Professional levels from the catalogue rule (view only)
    // MG-403: the saved theme choice (default: follow the system) applies at start, and follows system changes.
    setThemeChoice(shell::parseThemeChoice(loadThemeSetting().toStdString()), false);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] { refreshSystemTheme(); });
}

void MainWindow::buildMenus() {
    auto act = [this](QMenu* menu, const QString& text, const QString& name, QKeySequence ks, std::function<void()> fn) {
        auto* a = menu->addAction(text);
        a->setObjectName(name);
        if (!ks.isEmpty()) a->setShortcut(ks);
        connect(a, &QAction::triggered, this, fn);
        return a;
    };
    auto* file = menuBar()->addMenu(tr("&File"));
    act(file, tr("&New"), "actionNew", QKeySequence::New, [this] { (void)newSongCommand(); });
    act(file, tr("&Open..."), "actionOpen", QKeySequence::Open, [this] {
        QString p = QFileDialog::getOpenFileName(this, tr("Open project"), QString(), tr("MidiGenesis projects and song texts (*.mgproj *.txt)"));
        if (songtext::isSongTextPath(p.toStdString())) (void)importSongText(p);  // MG-3545
        else if (!p.isEmpty()) openProject(p);
    });
    act(file, tr("&Save"), "actionSave", QKeySequence::Save, [this] { (void)saveCommand(); });
    // MG-1075: bring a MIDI idea in (the current song stays in Undo).
    act(file, tr("Im&port MIDI..."), "actionImportMidi", QKeySequence(), [this] { (void)importMidiFileCommand(); })
        ->setStatusTip(tr("Read a standard MIDI file into the song; Undo brings the current song back"));
    act(file, tr("Export &bundle..."), "actionExportBundle", QKeySequence(), [this] {
        QString dir = exportFolderProvider_ ? exportFolderProvider_() : QFileDialog::getExistingDirectory(this, tr("Export production bundle into"));
        if (dir.isEmpty()) return;
        exportBundleTo(dir, QString::fromStdString(doc_->comp().title));
    });
    // MG-295: production MIDI (song + per-track stems + stems.json + DAW import checklist) with default options.
    auto* prod = act(file, tr("Export production &MIDI..."), "actionExportProductionMidi", QKeySequence(), [this] {
        QString dir = exportFolderProvider_ ? exportFolderProvider_() : QFileDialog::getExistingDirectory(this, tr("Export production MIDI into"));
        if (dir.isEmpty()) return;
        exportProductionMidiTo(dir, QString::fromStdString(doc_->comp().title));
    });
    prod->setStatusTip(tr("Write the song, one MIDI file per track, stem metadata and a DAW import checklist"));
    // MG-3591: the song as one Standard MIDI File (or one per port) with every lane placed by the channel plan.
    act(file, tr("Export MIDI &file..."), "actionExportPlannedMidi", QKeySequence(), [this] {
        const bool routes = exporter::hasSourceRoutes(doc_->comp());
        if (midiFilePathProvider_) {
            const QString p = midiFilePathProvider_();
            if (!p.isEmpty()) (void)exportPlannedMidiTo(p, false);
            return;
        }
        const QString p = QFileDialog::getSaveFileName(this, tr("Export MIDI file"), QString(), tr("MIDI files (*.mid)"));
        if (p.isEmpty()) return;
        QDialog d(this);
        d.setObjectName(QStringLiteral("plannedMidiExportDialog"));
        d.setWindowTitle(tr("Export MIDI file"));
        auto* lay = new QVBoxLayout(&d);
        auto* split = new QCheckBox(tr("&Split across files when needed (one file per port)"), &d);
        split->setObjectName(QStringLiteral("exportSplitPorts"));
        split->setAccessibleName(tr("Split across files when the lanes need more than 16 channels"));
        auto* keep = new QCheckBox(tr("&Keep source routes (the port and channel each imported track came from)"), &d);
        keep->setObjectName(QStringLiteral("exportKeepSourceRoutes"));
        keep->setAccessibleName(tr("Keep source routes"));
        keep->setChecked(routes);
        keep->setEnabled(routes);
        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &d);
        connect(buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
        lay->addWidget(split);
        lay->addWidget(keep);
        lay->addWidget(buttons);
        if (d.exec() != QDialog::Accepted) {
            statusBar()->showMessage(tr("Export cancelled; nothing was written."));
            return;
        }
        (void)exportPlannedMidiTo(p, split->isChecked(), keep->isChecked());
    })->setStatusTip(tr("Write the song as a MIDI file; lanes that cannot share a channel get their own, or another file when allowed"));
    // MG-524: guided export (choose items, see every file before writing, explicit replace confirmation).
    act(file, tr("&Guided export..."), "actionExportAssistant", QKeySequence(), [this] {
        auto* d = exportAssistant();
        d->prepare();
        d->show();
        d->raise();
        d->activateWindow();
    })->setStatusTip(tr("Choose song MIDI, track MIDI, stem metadata and audio previews; nothing is overwritten without asking"));
    file->addSeparator();
    // MG-348: backups of the song workspace (verified snapshot copies; named backups are never removed automatically).
    act(file, tr("Back &Up Now"), "actionBackupNow", QKeySequence(), [this] {
        auto r = doc_->backupNow(ws::BackupReason::Manual, QString());
        statusBar()->showMessage(r.ok() ? tr("Backup created and verified.") : tr("Backup failed: %1").arg(doc_->backupStatusText()));
    })->setStatusTip(tr("Write a verified copy of the song's whole history to its backup folder"));
    act(file, tr("Create Named Ba&ckup..."), "actionBackupNamed", QKeySequence(), [this] {
        bool ok = false;
        const QString label = QInputDialog::getText(this, tr("Named backup"), tr("Name for this backup:"), QLineEdit::Normal, QString(), &ok);
        if (!ok || label.trimmed().isEmpty()) return;
        auto r = doc_->backupNow(ws::BackupReason::Named, label.trimmed());
        statusBar()->showMessage(r.ok() ? tr("Named backup created and verified.") : tr("Backup failed: %1").arg(doc_->backupStatusText()));
    })->setStatusTip(tr("Keep a named backup that is never removed automatically"));
    // MG-349: restore a verified backup into a NEW song workspace folder (the open song is never touched).
    act(file, tr("&Restore Backup as New Workspace..."), "actionRestoreBackup", QKeySequence(), [this] {
        const QString start = doc_->attached() ? QDir(doc_->workspaceFolder()).filePath(QStringLiteral("backups")) : QString();
        QString backup;
        if (!chooseUpgradeCopy(&backup)) return;
        if (backup.isEmpty()) backup = QFileDialog::getExistingDirectory(this, tr("Choose a backup folder"), start);
        if (backup.isEmpty()) return;
        const QString target = QFileDialog::getSaveFileName(this, tr("New song workspace folder"), QString(), QString(), nullptr,
                                                            QFileDialog::DontConfirmOverwrite);
        if (target.isEmpty()) return;
        restoreInteractive(backup, target);
    })->setStatusTip(tr("Check a backup completely and restore it into a new song workspace folder"));
    // MG-5385: the window part of salvage restore (MG-1641).
    act(file, tr("Sal&vage Damaged Song..."), "actionSalvageSong", QKeySequence(), [this] {
        const bool damagedHere = doc_->attached() && !doc_->songDamage().problems.isEmpty();
        const QString folder = QFileDialog::getExistingDirectory(this, tr("Folder of the damaged song or backup"), damagedHere ? doc_->workspaceFolder() : QString());
        if (folder.isEmpty()) return;
        const QString target = QFileDialog::getSaveFileName(this, tr("New song workspace folder"), QString(), QString(), nullptr,
                                                            QFileDialog::DontConfirmOverwrite);
        if (!target.isEmpty()) (void)salvageInteractive(folder, target);
    })->setStatusTip(tr("Make a new song from the versions of a damaged song that can still be read"));
    act(file, tr("Sa&lvage Report..."), "actionSalvageReport", QKeySequence(), [this] {
        (void)showSalvageReport();
    })->setStatusTip(tr("Show again what was saved and what was lost when this song was made by a salvage restore"));
    // MG-353: one portable file of the whole song (verified; transcripts excluded; never replaces a file).
    act(file, tr("Export Portable &Archive..."), "actionExportArchive", QKeySequence(), [this] {
        if (!doc_->attached()) {
            QMessageBox::information(this, tr("Export portable archive"), tr("Portable archives are made from a song workspace."));
            return;
        }
        // MG-1629: the size and what takes the most room, before anything is written. Without a size the export goes on.
        QString title = tr("Export portable archive");
        if (const auto size = doc_->archiveSizeText(); size.ok()) title += QStringLiteral(" - ") + size.value();
        else statusBar()->showMessage(QString::fromStdString(ws::archiveEstimateFailedText(size.error())));
        const QString target = QFileDialog::getSaveFileName(this, title, QString(),
                                                            tr("MidiGenesis archive (*.mgarchive)"), nullptr, QFileDialog::DontConfirmOverwrite);
        if (target.isEmpty()) return;
        QMessageBox::information(this, tr("Export portable archive"), exportArchive(target));
    })->setStatusTip(tr("Save the whole song with its history as one verified .mgarchive file"));
    // MG-354: a received archive becomes a NEW song workspace folder after every check passes (nothing is overwritten).
    act(file, tr("&Import Portable Archive as New Workspace..."), "actionImportArchive", QKeySequence(), [this] {
        const QString archive = QFileDialog::getOpenFileName(this, tr("Choose a portable archive"), QString(),
                                                             tr("MidiGenesis archive (*.mgarchive)"));
        if (archive.isEmpty()) return;
        const QString target = QFileDialog::getSaveFileName(this, tr("New song workspace folder"), QString(), QString(), nullptr,
                                                            QFileDialog::DontConfirmOverwrite);
        if (target.isEmpty()) return;
        QMessageBox::information(this, tr("Import portable archive"), importArchive(archive, target));
    })->setStatusTip(tr("Check a portable archive completely and import it into a new song workspace folder"));
    act(file, tr("Backup S&tatus..."), "actionBackupStatus", QKeySequence(), [this] {
        const QString text = doc_->attached() ? doc_->backupStatusText() : tr("Backups are available for song workspaces.");
        QMessageBox::information(this, tr("Backup status"), text);
    });
    file->addSeparator();
    // MG-527: Windows defines no standard Quit key (Alt+F4 is the window manager's close); Ctrl+Q is the command's key.
    act(file, tr("&Quit"), "actionQuit", QKeySequence(Qt::CTRL | Qt::Key_Q), [this] { close(); });
    auto* edit = menuBar()->addMenu(tr("&Edit"));
    // MG-392: Undo and Redo go through the shared command dispatcher (same checks from every entry point).
    auto triggerSource = [] {
        return qobject_cast<QMenu*>(QApplication::activePopupWidget()) ? shell::CommandSource::Menu : shell::CommandSource::Shortcut;
    };
    // MG-3815: Undo and Restore version can both bring the version before back; each says what it does to the versions.
    const auto explain = [](QAction* a, const QString& text) {
        a->setStatusTip(text);
        a->setToolTip(text);
    };
    explain(act(edit, tr("&Undo"), "actionUndo", QKeySequence::Undo, [this, triggerSource] { presentation_->dispatch(QStringLiteral("actionUndo"), triggerSource()); }),
            tr("Step back over the last change; Redo brings it back"));
    explain(act(edit, tr("&Redo"), "actionRedo", QKeySequence::Redo, [this, triggerSource] { presentation_->dispatch(QStringLiteral("actionRedo"), triggerSource()); }),
            tr("Bring back the change that Undo stepped over"));
    // MG-342: explicit retry after a storage failure (enabled only then; no automatic retry loop).
    retrySave_ = act(edit, tr("Retry sa&ve"), "actionRetrySave", QKeySequence(), [this] {
        QString why;
        // MG-3934: edits that the folder took back wait no longer; the notice about them stays.
        if (!doc_->retrySave(&why) && doc_->hasPendingEdits()) statusBar()->showMessage(tr("Save failed again: %1").arg(why));
        if (session_) (void)session_->service()->saveUnsavedAnswers();  // MG-4399: nothing else may wait to be saved
    });
    // MG-350: keep the music shown now (including an unsaved change) in a new project file outside the song folder.
    act(edit, tr("Save Recovery Cop&y..."), "actionSaveRecoveryCopy", QKeySequence(), [this] {
        (void)saveRecoveryCopyInteractive();
    })->setStatusTip(tr("Write the music shown now to a new project file in another folder"));
    updateSaveBadge();
    // MG-382: make another branch (alternative, draft or main) the active one; pending work stays with its branch.
    act(edit, tr("Switch &branch..."), "actionSwitchBranch", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_B),
        [this] { (void)switchBranchInteractive(); });
    // MG-386: restore an earlier version as a new version of the active branch (list, preview, confirm).
    explain(act(edit, tr("Res&tore version..."), "actionRestoreVersion", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_R), [this] { (void)restoreVersionInteractive(); }),
            tr("Choose any earlier version and copy it forward as a new version; nothing is deleted"));
    // MG-385: merge another branch or a named version into the active branch (prepare, review conflicts, merge).
    act(edit, tr("&Merge from branch..."), "actionMergeFromBranch", QKeySequence(), [this] {
        if (!doc_->attached()) {
            statusBar()->showMessage(tr("Merging needs a song workspace."));
            return;
        }
        MergeDialog dlg(doc_, activeTrackInFront(), this);  // MG-4986
        if (dlg.exec() == QDialog::Accepted) statusBar()->showMessage(dlg.statusText());
    });
    // MG-388: keep an assistant's candidate as a named alternative or stage it into the active branch.
    act(edit, tr("&Promote candidate..."), "actionPromoteCandidate", QKeySequence(), [this] { (void)promoteCandidateInteractive(); });
    // MG-507..MG-510: decisions on compared candidates (keep as alternative, accept part, reject or restore, export).
    act(edit, tr("Candidate &decisions..."), "actionCandidateDecisions", QKeySequence(), [this] { (void)openCandidateDecisions(); });
    // MG-387: filter every retained version by author, provider, time, instrument, section and decision (reads only).
    act(edit, tr("Search &history..."), "actionSearchHistory", QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_H), [this] {
        if (!doc_->attached()) {
            statusBar()->showMessage(tr("History search needs a song workspace."));
            return;
        }
        HistorySearchDialog dlg(doc_, this);
        dlg.exec();
    });
    // MG-3549: an opened song gets its tuning from its lowest notes; the person decides.
    act(edit, tr("Tunin&g..."), "actionSongTuning", QKeySequence(), [this] {
        QStringList titles{tr("Standard (bass from E1)")};
        std::vector<std::string> ids{theory::kStandardTuning};
        int now = 0;
        for (const auto& t : theory::lowTunings()) {
            if (&t == theory::tuningOfSong(doc_->comp())) now = static_cast<int>(ids.size());
            titles += QString::fromStdString(t.title);
            ids.push_back(t.id);
        }
        bool ok = false;
        const QString picked = QInputDialog::getItem(this, tr("Tuning"), tr("Tuning of bass and guitars in this song:"), titles, now, false, &ok);
        if (ok) (void)setSongTuning(ids[static_cast<std::size_t>(titles.indexOf(picked))]);
    })->setStatusTip(tr("Choose how low the bass and the guitars of this song may play; no note changes"));
    // MG-3831: only the person knows where the hook is; without a mark the first recorded theme is taken.
    auto answer = [this](const Status& st) {
        if (!st.ok()) statusBar()->showMessage(tr("The hook mark is unchanged: %1").arg(QString::fromStdString(st.error().message)));
    };
    act(edit, tr("Mar&k selection as hook"), "actionMarkHook", QKeySequence(), [this, answer] { answer(markSelectionAsHook()); })
        ->setStatusTip(tr("The selected bars of the selected track become the hook of this song; no note changes"));
    auto* unmark = act(edit, tr("R&emove hook mark"), "actionRemoveHookMark", QKeySequence(), [this, answer] { answer(removeHookMark()); });
    unmark->setStatusTip(tr("Forget which bars are the hook of this song; no note changes"));
    connect(edit, &QMenu::aboutToShow, unmark, [this, unmark] {  // the menu shows which bars are marked, also in a song opened later
        QString text = tr("R&emove hook mark");
        if (const auto mark = analysis::hookMarkOf(doc_->comp())) {
            QString part = tr("a deleted part");
            for (const auto& t : doc_->comp().tracks)
                if (t.id == mark->track) part = QString::fromStdString(t.name).replace("&", "&&");
            text += tr(" (bars %1 to %2 of %3)").arg(QString::number(mark->startBar + 1), QString::number(mark->endBar), part);
        }
        unmark->setText(text);
    });
    // MG-4123: fit the person's marked words to the notes a part already has; no note changes.
    act(edit, tr("Fit &words to melody..."), "actionFitLyric", QKeySequence(), [this] {
        LyricFitDialog dlg(doc_, this);
        if (dlg.exec() == QDialog::Accepted) statusBar()->showMessage(dlg.statusText());
    })->setStatusTip(tr("Fit your words to the notes of one part and keep them with the song; no note changes"));
    // MG-4341: which parts no AI may see. The track of the note view and the bars chosen in the timeline are preset.
    act(edit, tr("Pr&ivate parts..."), "actionPrivateParts", QKeySequence(), [this] {
        const TimeMap& time = doc_->comp().timeMap;
        const Tick from = timeline_->selectionStart(), to = timeline_->selectionEnd();
        PrivateMarksDialog dlg(doc_, activeTrackInFront(), to > from ? time.tickToBar(from).bar : 0, to > from ? time.tickToBar(to - 1).bar + 1 : 0, this);
        dlg.exec();
    })->setStatusTip(tr("Mark tracks, bars, sections or the whole song as private: AI features and connected assistants then don't get this song"));
    auto* gen = menuBar()->addMenu(tr("&Generate"));
    act(gen, tr("&Compose..."), "actionCompose", QKeySequence(Qt::CTRL | Qt::Key_G), [this] {
        CompositionWizard w(this);
        configureWizard(w);
        if (w.exec() != QDialog::Accepted) return;
        composeFromWizard(w);
    });
    act(gen, tr("&Regenerate selection"), "actionRegenerate", QKeySequence(Qt::CTRL | Qt::Key_R), [this] {
        auto st = regenerateSelection(static_cast<std::uint64_t>(QDateTime::currentMSecsSinceEpoch()));
        if (!st) statusBar()->showMessage(QString::fromStdString(st.error().message));  // success: the proposal text is shown
    });
    act(gen, tr("Make &variations"), "actionMakeVariations", QKeySequence(), [this] {
        auto st = makeVariations(static_cast<std::uint64_t>(QDateTime::currentMSecsSinceEpoch()));
        if (!st) statusBar()->showMessage(QString::fromStdString(st.error().message));
    });
    act(gen, tr("&Kept AI plans..."), "actionKeptPlans", QKeySequence(), [this] { showKeptPlans(); })
        ->setStatusTip(tr("Read the AI's plans that were paid for, and make a song from one without asking the AI again"));
    act(gen, tr("&Use the composed song"), "actionUseComposedSong", QKeySequence(), [this] { (void)useComposedSong(); });  // MG-4843
    showComposedSongAction();
    // MG-1544: the pad and bass guard. New songs have it unless it is unticked (kept in the settings). A saved song keeps
    // its own setting until the person ticks or unticks the entry.
    auto* guard = act(gen, tr("&Pad and bass guard"), "actionPadBassGuard", QKeySequence(), [] {});
    guard->setCheckable(true);
    guard->setStatusTip(tr("Repair a pad or bass line that stays on one pitch or one held note, and say what was repaired. New songs have it; a saved song keeps its own setting until you change this"));
    const std::optional<bool> stored = padBassGuardSetting();
    guard->setChecked(stored.value_or(true));
    doc_->setGuardNewSongs(stored.value_or(true));
    if (stored.value_or(false)) doc_->setPadBassGuard(true);
    connect(guard, &QAction::toggled, this, [this](bool on) { setPadBassGuard(on); });
    auto* tools = menuBar()->addMenu(tr("&Tools"));
    // MG-601: the one Settings window (installed after the menus); the other menu entries stay as shortcuts into it.
    act(tools, tr("Sett&ings..."), "actionSettings", QKeySequence(Qt::CTRL | Qt::Key_Comma), [this] {
        if (auto* s = settingsWindowFor(this)) (void)s->openSection(s->currentSection().isEmpty() ? QStringLiteral("ai") : s->currentSection());
    });
    tools->addSeparator();
    act(tools, tr("&Extensions..."), "actionExtensions", QKeySequence(), [this] {
        auto* d = extensionsDialog();
        d->rescan();
        d->show();
        d->raise();
        d->activateWindow();
    });
    act(tools, tr("&Transcripts..."), "actionTranscriptControls", QKeySequence(), [this] { openTranscriptControls(); });
    act(tools, tr("&Claude Code replies..."), "actionCliKeptReplies", QKeySequence(), [this] { openCliKeptReplies(); });  // MG-4903
    connect(tools, &QMenu::aboutToShow, this, [this] { refreshExtensionCommand(); });  // MG-1741: read when the menu opens
    act(tools, tr("&Generate into selected track (extension)"), "actionGenerateExtension", QKeySequence(), [this] {
        QStringList ids = enabledExtensionIds();
        if (ids.isEmpty()) {
            const QStringList stopped = stoppedExtensionIds();  // MG-1741: name the worker, not "not enabled"
            if (!stopped.isEmpty()) { statusBar()->showMessage(QString::fromStdString(generateFromExtension(stopped.front()).error().message)); return; }
            statusBar()->showMessage(tr("No extension is enabled. Enable one in Tools > Extensions first."));
            return;
        }
        QString id = ids.front();
        if (ids.size() > 1) {
            bool ok = false;
            id = QInputDialog::getItem(this, tr("Generate with extension"), tr("Extension"), ids, 0, false, &ok);
            if (!ok) return;
        }
        auto st = generateFromExtension(id);
        if (!st) statusBar()->showMessage(QString::fromStdString(st.error().message));  // success: the proposal text is shown
    });
    // MG-401: command palette (both shells): every window command by name or music term; unavailable ones never run.
    // MG-389: what the history stores, the storage budget and explicit removal of unwanted assistant candidates.
    act(tools, tr("&Storage and cleanup..."), "actionStorageCleanup", QKeySequence(), [this] {
        if (!doc_->attached()) {
            statusBar()->showMessage(tr("Storage information needs a song workspace."));
            return;
        }
        StorageDialog dlg(doc_, this);
        dlg.exec();
    });
    // MG-638: whole-mix register planner: review octave moves that lower register collisions; nothing changes until Apply.
    act(tools, tr("&Register planner..."), "actionRegisterPlanner", QKeySequence(), [this] {
        RegisterPlannerDialog dlg(doc_, this);
        dlg.exec();
    });
    act(tools, tr("Command &palette..."), "actionCommandPalette", QKeySequence(Qt::CTRL | Qt::Key_K), [this] { commandPalette()->open(); });
    act(tools, tr("&Keyboard shortcuts..."), "actionKeyboardShortcuts", QKeySequence(), [this] {  // MG-527
        KeyboardShortcutsDialog dlg(keymap_, this);
        dlg.exec();
    });
    // MG-527: Tools keeps Alt+T (Windows convention); Transport moved from the conflicting Alt+T to Alt+N.
    auto* transport = menuBar()->addMenu(tr("Tra&nsport"));
    // MG-396: Play/Pause and Stop run through the shared dispatcher (header buttons in the Studio 2.0 shell use it too).
    act(transport, tr("&Play/Pause"), "actionPlay", QKeySequence(Qt::Key_Space), [this, triggerSource] { presentation_->dispatch(QStringLiteral("actionPlay"), triggerSource()); });
    act(transport, tr("&Stop"), "actionStop", QKeySequence(Qt::Key_Period), [this, triggerSource] { presentation_->dispatch(QStringLiteral("actionStop"), triggerSource()); });
    // MG-525: keyboard transport (S608: status announced without moving focus). [ and ] stay typable in text fields.
    act(transport, tr("Return to s&tart"), "actionReturnToStart", QKeySequence(Qt::CTRL | Qt::Key_Home), [this] { returnToStart(); });
    act(transport, tr("Pre&vious bar"), "actionPreviousBar", QKeySequence(Qt::Key_BracketLeft), [this] { stepBar(-1); });
    act(transport, tr("N&ext bar"), "actionNextBar", QKeySequence(Qt::Key_BracketRight), [this] { stepBar(1); });
    act(transport, tr("Announce p&osition"), "actionAnnouncePosition", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Space), [this] { announcePosition(); });
    transport->addSeparator();
    // MG-522: explicit record arm (the piano roll's active track) and Record start/stop (Ctrl+R is Regenerate).
    auto* arm = act(transport, tr("Record &arm active track"), "actionRecordArm", QKeySequence(), [this] {
        if (recorder_->armed()) { recorder_->disarm(); return; }
        QString err;
        if (!recorder_->arm(activeTrackInFront(), &err)) statusBar()->showMessage(err);  // MG-4986
    });
    arm->setCheckable(true);
    act(transport, tr("&Record"), "actionRecord", QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R), [this] { toggleRecording(); });
    // MG-1573: count-in before recording (session setting, never stored in the song): off (default), 1 bar or 2 bars,
    // with drums optional. The click plays on the external MIDI output only.
    {
        QMenu* countIn = transport->addMenu(tr("&Count-in"));
        countIn->setObjectName("menuCountIn");
        auto* group = new QActionGroup(countIn);
        auto setBars = [this](int bars) {
            auto c = recorder_->countIn();
            c.bars = bars;
            recorder_->setCountIn(c);
            statusBar()->showMessage(QString::fromStdString(midi::countin::countInText(c)));
        };
        QAction* const choices[] = {
            act(countIn, tr("Count-in &off"), "actionCountIn0", QKeySequence(), [setBars] { setBars(0); }),
            act(countIn, tr("Count-in &1 bar"), "actionCountIn1", QKeySequence(), [setBars] { setBars(1); }),
            act(countIn, tr("Count-in &2 bars"), "actionCountIn2", QKeySequence(), [setBars] { setBars(2); })};
        for (int bars = 0; bars < 3; ++bars) {
            choices[bars]->setCheckable(true);
            choices[bars]->setChecked(bars == recorder_->countIn().bars);
            group->addAction(choices[bars]);
        }
        countIn->addSeparator();
        QAction* drums = act(countIn, tr("Count-in &drums"), "actionCountInDrums", QKeySequence(), [] {});
        drums->setCheckable(true);
        connect(drums, &QAction::toggled, this, [this](bool on) {
            auto c = recorder_->countIn();
            c.drums = on;
            recorder_->setCountIn(c);
            statusBar()->showMessage(QString::fromStdString(midi::countin::countInText(c)));
        });
    }
    // MG-523: external MIDI output and the panic (safe reset: all notes off on every channel).
    act(transport, tr("Play on e&xternal MIDI device"), "actionPlayExternal", QKeySequence(), [this] { playExternal(); });
    act(transport, tr("MIDI pa&nic (all notes off)"), "actionMidiPanic", QKeySequence(), [this] {
        midiOutput_->panic();
        statusBar()->showMessage(midiOutput_->state() == qt::MidiOutputService::State::Connected
                                     ? tr("MIDI panic: all notes off sent to %1").arg(midiOutput_->deviceName())
                                     : tr("MIDI panic: no MIDI output is connected"));
    });
    act(transport, tr("MIDI &devices..."), "actionMidiDevices", QKeySequence(), [this] {  // MG-521
        auto* d = midiDevicesDialog();
        d->refresh();
        d->show();
        d->raise();
        d->activateWindow();
    });
    auto* view = menuBar()->addMenu(tr("&View"));
    // MG-527: every View command has a distinct access key.
    // MG-403: Follow system theme (default) and the three token themes, exclusive and checked.
    {
        auto* themes = new QActionGroup(view);
        themes->setExclusive(true);
        for (QAction* a : {act(view, tr("Follow &system theme"), "actionThemeSystem", QKeySequence(), [this] { setThemeChoice(shell::ThemeChoice::System); }),
                           act(view, tr("&Light theme"), "actionThemeLight", QKeySequence(), [this] { applyTheme("light"); }),
                           act(view, tr("&Dark theme"), "actionThemeDark", QKeySequence(), [this] { applyTheme("dark"); }),
                           act(view, tr("&High contrast"), "actionThemeHighContrast", QKeySequence(), [this] { applyTheme("high-contrast"); })}) {
            a->setCheckable(true);
            themes->addAction(a);
        }
    }
    auto* rm = act(view, tr("Reduce &motion"), "actionReducedMotion", QKeySequence(), [this] { setReducedMotion(!reducedMotion_); });
    rm->setCheckable(true);
    // MG-536: playhead following is a separate, stored choice (paging is a jump, not an animation).
    auto* fp = act(view, tr("&Follow playhead"), "actionFollowPlayhead", QKeySequence(), [this] { setFollowPlayhead(!followPlayhead_); });
    fp->setCheckable(true);
    fp->setChecked(true);
    // MG-2218: a short sound for a note, a rest and a locked place when the position in the layered roll moves.
    auto* cues = act(view, tr("Piano roll sound cu&es"), "actionRollSoundCues", QKeySequence(), [this] { rollCues_->setEnabled(!rollCues_->enabled()); });
    cues->setCheckable(true);
    cues->setChecked(rollCues_->enabled());
    // MG-535: text size follows Windows (default) or a per-user studio choice; applied before the window is shown.
    textScale_ = new TextScaleController(settingsPath(), this);
    textScale_->load();
    view->addMenu(textScale_->buildMenu(view));
    act(view, tr("&Instrument preview"), "actionInstrumentPreview", QKeySequence(), [this] {  // MG-294
        if (shell_) shell_->panelRequestedFromPage(QStringLiteral("instrumentPreviewDock"));  // MG-597
        if (auto* d = findChild<QDockWidget*>("instrumentPreviewDock")) { d->show(); d->raise(); }
    });
    act(view, tr("Instrument &browser"), "actionInstrumentBrowser", QKeySequence(), [this] {  // MG-515
        if (shell_) shell_->panelRequestedFromPage(QStringLiteral("instrumentBrowserDock"));  // MG-597
        if (auto* d = findChild<QDockWidget*>("instrumentBrowserDock")) { d->show(); d->raise(); }
    });
    act(view, tr("Trac&k mixer"), "actionTrackMixer", QKeySequence(), [this] {  // MG-516
        if (shell_) shell_->panelRequestedFromPage(QStringLiteral("trackMixerDock"));  // MG-597
        if (auto* d = findChild<QDockWidget*>("trackMixerDock")) { d->show(); d->raise(); }
    });
    act(view, tr("Composer &workbench"), "actionComposerWorkbench", QKeySequence(), [this] {  // MG-293
        // MG-568: like View > Panels, bring a folded area back first (else the automatic fit folds the dock away again).
        if (shell_) shell_->panelRequestedFromPage(QStringLiteral("dockComposerWorkbench"));  // MG-597
        if (shell_ && shell_->showInReviewHub(QStringLiteral("dockComposerWorkbench"))) return;  // MG-596 x MG-600: Review > Proposals
        if (shell_) shell_->unfoldForPanel(QStringLiteral("dockComposerWorkbench"));
        if (panelRedirect_ && panelRedirect_(QStringLiteral("dockComposerWorkbench"))) return;  // MG-399
        if (auto* d = findChild<QDockWidget*>("dockComposerWorkbench")) { d->show(); d->raise(); }
    });
    act(view, tr("Save la&yout"), "actionSaveLayout", QKeySequence(), [this] { saveLayout(); });
    // MG-528: F6 / Shift+F6 move between the window's regions (Windows pane convention); Tab order follows regions.
    nav_ = new FocusNavigator(this);
    FocusRing::install(this);  // MG-2557: a 3:1 keyboard focus cue in every theme
    // Application scope so F6 also works from a floating (undocked) panel window.
    act(view, tr("Ne&xt panel"), "actionNextPanel", QKeySequence(Qt::Key_F6), [this] { nav_->focusRegion(1); })->setShortcutContext(Qt::ApplicationShortcut);
    act(view, tr("Pre&vious panel"), "actionPreviousPanel", QKeySequence(Qt::SHIFT | Qt::Key_F6), [this] { nav_->focusRegion(-1); })
        ->setShortcutContext(Qt::ApplicationShortcut);
    // MG-527: reopen every panel from the keyboard (12 had no menu command); show, raise in its tab group, focus inside.
    auto* panels = view->addMenu(tr("&Panels"));
    act(panels, tr("&Tracks"), "actionShowTracks", QKeySequence(), [this] { showPanel("dockTracks"); });
    act(panels, tr("&Chords"), "actionShowChords", QKeySequence(), [this] { showPanel("dockChords"); });
    act(panels, tr("&Quality"), "actionShowQuality", QKeySequence(), [this] { showPanel("dockQuality"); });
    act(panels, tr("&Variations"), "actionShowVariations", QKeySequence(), [this] { showPanel("dockVariations"); });
    act(panels, tr("&Models"), "actionShowModels", QKeySequence(), [this] { showPanel("dockModels"); });
    act(panels, tr("&Evaluation"), "actionShowEvaluation", QKeySequence(), [this] { showPanel("dockEvaluation"); });
    act(panels, tr("M&GL plan"), "actionShowMgl", QKeySequence(), [this] { showPanel("dockMgl"); });
    act(panels, tr("Ge&nerators"), "actionShowGenerators", QKeySequence(), [this] { showPanel("dockGenerators"); });
    act(panels, tr("Composer &session"), "actionShowComposerSession", QKeySequence(), [this] { showPanel("dockComposerSession"); });
    act(panels, tr("&Provider studio"), "actionShowProviderStudio", QKeySequence(), [this] { showPanel("dockProviderStudio"); });
    act(panels, tr("&Jobs"), "actionShowJobs", QKeySequence(), [this] { showPanel("dockJobs"); });
    act(panels, tr("&Library"), "actionShowLibrary", QKeySequence(), [this] { showPanel("dockLibrary"); });    auto* help = menuBar()->addMenu(tr("&Help"));
    // MG-538: searchable keyboard reference from the live key map (F1, the Windows help key); non-modal.
    act(help, tr("&Keyboard reference"), "actionKeyboardReference", QKeySequence(Qt::Key_F1), [this] {
        if (!keyRef_) keyRef_ = new KeyboardReferenceDialog(keymap_, this);
        keyRef_->setReturnFocusWidget(QApplication::focusWidget());  // MG-568 follow-up (KJ-F7): focus comes back on close
        keyRef_->refresh();
        keyRef_->show();
        keyRef_->raise();
        keyRef_->activateWindow();
        keyRef_->search()->setFocus(Qt::ShortcutFocusReason);
    });
    act(help, tr("&About"), "actionAbout", QKeySequence(), [this] {
        QMessageBox::about(this, tr("About MidiGenesis"), tr("MidiGenesis %1 — local-first algorithmic MIDI composition. MIT licensed.").arg(MIDIGENESIS_VERSION));
    });
    if (shell_) shell_->installMenus();  // MG-393: shell commands are part of the keyboard action map
    // MG-527: keyboard action map over every menu command and panel shortcut; user overrides are per-user settings.
    keymap_ = new KeyActionMap(this);
    new ButtonSpaceGuard(this);  // MG-541: Space presses the focused button instead of running Play/Pause
    {
        std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
        const QStringList skipped = keymap_->load(*s);
        if (!skipped.isEmpty())
            statusBar()->showMessage(tr("Keyboard shortcuts: %1 saved binding(s) ignored, defaults kept (%2). See Tools > Keyboard shortcuts.")
                                         .arg(skipped.size())
                                         .arg(skipped.join(QStringLiteral("; "))));
    }
    connect(keymap_, &KeyActionMap::bindingsChanged, this, [this] {
        std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
        keymap_->save(*s);
        s->sync();
        applyShortcutHints(*keymap_);  // MG-538: tooltips name the current key
    });
    applyShortcutHints(*keymap_);  // MG-538
}

bool MainWindow::focusNextPrevChild(bool next) {  // MG-528: region-ordered Tab; Qt's chain order as fallback
    return (nav_ && nav_->focusNextPrev(next)) || QMainWindow::focusNextPrevChild(next);
}

CommandPalette* MainWindow::commandPalette() {  // MG-598 (MG-401 palette, created on first use)
    if (!palette_) palette_ = new CommandPalette(this);
    return palette_;
}

void MainWindow::showPanel(const QString& dockName) {  // MG-527
    if (shell_) shell_->panelRequestedFromPage(dockName);  // MG-597: out of the Panels tab, back on its page
    if (shell_ && shell_->showInReviewHub(dockName)) return;  // MG-596 x MG-600: its content lives in the Review page
    if (shell_) shell_->unfoldForPanel(dockName);  // MG-402: a panel in a folded area brings its area back
    if (panelRedirect_ && panelRedirect_(dockName)) return;  // MG-399 (studio2 consolidated docks)
    auto* d = findChild<QDockWidget*>(dockName);
    if (!d) { statusBar()->showMessage(tr("That panel is not available in this session.")); return; }
    if (bringDockIntoReach(this, d))  // MG-1660: a floating panel outside every screen comes back into the window
        statusBar()->showMessage(tr("%1 was outside every screen; it is docked in the window again.").arg(d->windowTitle()));
    d->show();
    d->raise();
    focusFirstIn(d->widget());
}

void MainWindow::togglePlayback() {
    // MG-512: Space pauses the playing song; otherwise it plays the song, claiming the single transport (which stops
    // an instrument preview or candidate audition and tells it so). Fresh paused song material resumes where it was.
    using transport::TransportOwner;
    if (midiOutput_->playing()) midiOutput_->stop();  // MG-523: one sound source; the external device gets the safe reset
    if (transport_->isPlaying() && transport_->isOwner(TransportOwner::Song)) {
        transport_->pause();
        statusBar()->showMessage(transport_->describe());
        return;
    }
    // MG-516: the song is rendered with the preview-only mix (trim, preview mute); the key names the mix so a changed
    // mix is never mistaken for current material. The score itself is never changed by the preview mix.
    const Composition c = exporter::applyPreviewMix(doc_->comp(), mixer_->previewMix());
    if (!qt::hasAudibleNotes(c)) { statusBar()->showMessage(tr("Nothing to preview: no unmuted track has notes")); return; }
    const QString key = QString("song|%1").arg(QString::fromStdString(mixer_->previewMix().key()));
    auto st = transport_->claimAndLoad(TransportOwner::Song, "song", key, c, {}, instrumentPreview_->backend().get());  // offline render (MG-294 backend); respects mute/solo
    if (!st) { statusBar()->showMessage(QString::fromStdString(st.error().message)); return; }
    if (mixer_->isVisible() && !meters_->measured()) measureMeters();  // MG-517 (stems of the same backend)
    st = transport_->play();
    // MG-2300: names the sound source and, on a FluidSynth fallback, its cause.
    statusBar()->showMessage(st ? playStatusText(transport_->describe(), instrumentPreview_->resolution())
                                : QString::fromStdString(st.error().message));
}

Status MainWindow::measureMeters() {
    auto st = meters_->measure(doc_->comp(), mixer_->previewMix(), {}, instrumentPreview_->backend().get());
    mixer_->refreshMeters();
    return st;
}

void MainWindow::stopPlayback() {
    transport_->stop();
    if (midiOutput_->playing()) midiOutput_->stop();  // MG-523: Stop also ends external playback with the safe reset
    statusBar()->showMessage(tr("Stopped"));
}

void MainWindow::saveLayout() {
    std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
    s->setValue("window/geometry", saveGeometry());
    s->setValue(QString::fromStdString(shell::dockStateKey(shellName().toStdString())), saveState());  // MG-406: per shell
    if (shell_) shell_->saveCurrentLayout();  // MG-395: the arrangement of the current workspace and level
    s->setValue("ui/theme", QString::fromUtf8(shell::themeChoiceId(themeChoice_).data()));  // MG-403: the choice, not the resolved theme
    s->setValue("ui/reducedMotion", reducedMotion_);
    qt::markChosenNetworkMode(*s);  // MG-4379: settings of an earlier build get the mark beside their stored mode, and the record
    qt::recordStoredPrefs(*s);
    s->sync();
}

void MainWindow::tellSettingsDamage(const qt::SettingsDamage& damage) {
    const QString text = damage.text();
    if (models_) models_->reloadProviderSettings();  // both pages show what has to be chosen or confirmed again
    if (providerStudio_) providerStudio_->readLostSettings();
    statusBar()->showMessage(text);  // first: the hub notes every status text as an information, and the last notice of a text stays
    if (auto* hub = findChild<NotificationHub*>()) {
        auto n = mg::shell::statusNotice(text.toStdString());
        n.severity = mg::shell::Severity::Warning;
        hub->center().post(std::move(n));
    }
    qt::settingsDamageShown(damage);
}

bool MainWindow::restoreLayout() {
    std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
    bool ok = restoreGeometry(s->value("window/geometry").toByteArray()) && restoreState(s->value(QString::fromStdString(shell::dockStateKey(shellName().toStdString()))).toByteArray());
    dropRetiredDockTabBars();
    setThemeChoice(shell::parseThemeChoice(s->value("ui/theme").toString().toStdString()), false);
    applyReducedMotion(s->value("ui/reducedMotion", MotionPreferences(settingsPath()).reduceMotion()).toBool());
    return ok;
}

void MainWindow::dropRetiredDockTabBars() {
    // Each group of tabbed docks has a tab strip, a QTabBar child of this window owned by the QMainWindow layout. When
    // the layout drops a group (tabifyDockWidget/splitDockWidget moving a dock out of it while the window is built,
    // restoreState() rebuilding every group), Qt 6 retires its strip with deleteLater() only: the strip is neither
    // hidden nor moved and keeps its last tabs and place. A child never hidden is shown with the window, so until the
    // event loop runs the deferred delete, retired strips ("Chords | Inspector", "AI providers | AI composer") show
    // through the Studio pages; without a running loop (the screenshot tool, any processEvents-only caller) they never
    // go. Delivering only those strips' own pending DeferredDelete events finishes Qt's own retirement now; strips the
    // layout still uses have no such event and are left alone, and no other object's deferred delete is touched.
    // The layout retires strips when it next applies its state, so a pending layout pass runs first.
    if (layout()) layout()->activate();
    QList<QPointer<QTabBar>> bars;
    for (QTabBar* bar : findChildren<QTabBar*>(Qt::FindDirectChildrenOnly))
        if (bar->inherits("QMainWindowTabBar")) bars << bar;
    for (const QPointer<QTabBar>& bar : bars)
        if (bar) QCoreApplication::sendPostedEvents(bar, QEvent::DeferredDelete);
}

void MainWindow::applyTheme(const QString& name) {
    // MG-533 entry point kept: an explicit token theme ("light", "dark", "high-contrast"); anything else is light.
    setThemeChoice(name == QLatin1String("dark") ? shell::ThemeChoice::Dark
                   : name == QLatin1String("high-contrast") ? shell::ThemeChoice::HighContrast
                                                            : shell::ThemeChoice::Light);
}

namespace {
std::function<std::pair<bool, bool>()>& systemThemeProbe() {
    static std::function<std::pair<bool, bool>()> probe;
    return probe;
}
// The system's (dark, high contrast) setting: the toolkit's colour-scheme hint and the Windows high-contrast flag.
std::pair<bool, bool> readSystemTheme() {
    if (systemThemeProbe()) return systemThemeProbe()();
    const bool dark = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;
    bool highContrast = false;
#ifdef _WIN32
    HIGHCONTRASTW hc{};
    hc.cbSize = sizeof(hc);
    if (SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof(hc), &hc, 0)) highContrast = (hc.dwFlags & HCF_HIGHCONTRASTON) != 0;
#endif
    return {dark, highContrast};
}
}  // namespace

void MainWindow::setSystemThemeProbe(std::function<std::pair<bool, bool>()> probe) { systemThemeProbe() = std::move(probe); }

namespace {
std::function<std::optional<roll::SystemContrastPairs>()>& systemContrastProbe() {
    static std::function<std::optional<roll::SystemContrastPairs>()> probe;
    return probe;
}
// MG-1558: the window, window-text, highlight and highlighted-text colours of the system high-contrast theme.
std::optional<roll::SystemContrastPairs> readSystemContrastPairs() {
    if (systemContrastProbe()) return systemContrastProbe()();
    if (systemThemeProbe()) return std::nullopt;  // a simulated system theme has no colours of its own
#ifdef _WIN32
    auto sys = [](int index) {
        const DWORD c = GetSysColor(index);
        return roll::Rgba{GetRValue(c), GetGValue(c), GetBValue(c), 255};
    };
    return roll::SystemContrastPairs{sys(COLOR_WINDOW), sys(COLOR_WINDOWTEXT), sys(COLOR_HIGHLIGHT), sys(COLOR_HIGHLIGHTTEXT)};
#else
    return std::nullopt;
#endif
}
}  // namespace

void MainWindow::setSystemContrastProbe(std::function<std::optional<roll::SystemContrastPairs>()> probe) {
    systemContrastProbe() = std::move(probe);
}

QString MainWindow::loadThemeSetting() const {
    std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
    return s->value("ui/theme").toString();
}

void MainWindow::setThemeChoice(shell::ThemeChoice choice, bool save) {
    themeChoice_ = choice;
    if (auto* a = findChild<QAction*>(QString::fromUtf8(shell::themeChoiceAction(choice).data()))) a->setChecked(true);
    if (save) {
        std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
        s->setValue("ui/theme", QString::fromUtf8(shell::themeChoiceId(choice).data()));
        s->sync();
    }
    // Light-theme fix (MG-302): Follow system theme reads the system's own scheme (no request of ours in the way); an
    // explicit theme asks the toolkit for the matching colour scheme, so scheme-driven styles draw for the theme
    // instead of the Windows setting (matchApplicationStyle falls back to Fusion where the request is not honoured).
    static bool schemeRequested = false;  // the toolkit's colour scheme is application-wide
    auto* hints = QGuiApplication::styleHints();
    if (choice == shell::ThemeChoice::System && schemeRequested) {
        schemeRequested = false;
        hints->setColorScheme(Qt::ColorScheme::Unknown);  // back to the system's scheme
    }
    const auto [dark, highContrast] = readSystemTheme();
    const roll::Theme resolved = shell::resolveTheme(choice, dark, highContrast);
    if (choice != shell::ThemeChoice::System) {
        schemeRequested = true;
        hints->setColorScheme(resolved == roll::Theme::Light ? Qt::ColorScheme::Light : Qt::ColorScheme::Dark);
    }
    applyResolvedTheme(resolved);
}

void MainWindow::changeEvent(QEvent* e) {
    // The Windows high-contrast switch arrives as a theme change (it need not change the colour scheme hint).
    if (e->type() == QEvent::ThemeChange) refreshSystemTheme();
    QMainWindow::changeEvent(e);
}

void MainWindow::refreshSystemTheme() {
    if (themeChoice_ == shell::ThemeChoice::System) setThemeChoice(themeChoice_, false);
}

void MainWindow::applyResolvedTheme(roll::Theme t) {
    // MG-533: every theme takes its colours from the MG-312 design tokens (audited by test_contrast_audit). MG-403: the
    // application palette too, so menus, popups and dialogs created later use the theme; and the Studio 2.0 canvases.
    resolvedTheme_ = t;
    theme_ = QString::fromUtf8(roll::themeName(t).data());
    matchApplicationStyle(theme_);  // before the palette: a style change resets the application palette
    const QPalette p = tokenPalette(theme_);
    QApplication::setPalette(p);
    setPalette(p);
    for (auto* w : findChildren<QWidget*>()) w->setPalette(p);
    tracks_->setColorTheme(t);  // MG-529
    // MG-1558: while the system high-contrast theme is on and the studio follows the system or uses its own high-contrast
    // theme, the piano roll draws in the system's colour pairs (display only; nothing is saved).
    std::optional<roll::SystemContrastPairs> pairs;
    if ((themeChoice_ == shell::ThemeChoice::System || themeChoice_ == shell::ThemeChoice::HighContrast) && readSystemTheme().second)
        pairs = readSystemContrastPairs();
    if (shell_) shell_->setSystemContrast(pairs);
    if (shell_) shell_->applyTheme(t);
    recolourSemanticIcons(this);
}

void MainWindow::setReducedMotion(bool on) {
    MotionPreferences(settingsPath()).setReduceMotion(on);  // MG-536: stored at once, not only by Save layout
    applyReducedMotion(on);
}

void MainWindow::applyReducedMotion(bool on) {
    reducedMotion_ = on;
    applyMotion(this, on);  // MG-536: all 6 widget effects and dock animation
    if (auto* a = findChild<QAction*>("actionReducedMotion")) a->setChecked(on);
}

void MainWindow::setFollowPlayhead(bool on) {
    MotionPreferences(settingsPath()).setFollowPlayhead(on);
    applyFollowPlayhead(on);
}

void MainWindow::applyFollowPlayhead(bool on) {
    followPlayhead_ = on;
    applyFollow(this, shell_ ? &shell_->playhead() : nullptr, on);
    if (auto* a = findChild<QAction*>("actionFollowPlayhead")) a->setChecked(on);
}

bool MainWindow::checkRecovery() {
    using Look = StudioDocument::RecoveryLook;
    if (doc_->workspaceService()) return false;
    if (doc_->journalPath().isEmpty()) {
        if (!opt_.journalPath.isEmpty()) statusBar()->showMessage(tr("Autosave is off in this window because no free journal name was found."));  // MG-4877
        return false;
    }
    const auto native = [](const QString& p) { return QDir::toNativeSeparators(p); };
    // MG-4496: every file is read once (second reading, F1). An io.* error never moves a file; a damaged one is moved aside (ruling 510,
    // R1); one of a newer version stays (N3).
    QStringList said;
    const QString home = doc_->journalPath();
    const Look first = StudioDocument::lookAtRecovery(home);
    bool homeKept = false;
    if (first.kind == Look::Kind::Damaged) {
        bool gone = false;
        const QString aside = StudioDocument::setAsideUnreadableJournal(home, &gone);
        if (!aside.isEmpty()) {
            said << tr("The recovery file %1 can't be read (%2). It is moved to %3 and kept; delete it if you don't need it.")
                        .arg(native(home), first.reason, native(aside));
        } else if (!gone) {  // N1: gone means another window moved it first; nothing to say
            said << tr("The recovery file %1 can't be read (%2) and can't be moved aside. It is kept; delete it if you don't need it.")
                        .arg(native(home), first.reason);
            homeKept = true;
        }
    } else if (first.kind == Look::Kind::CantOpenNow) {
        said << tr("The recovery file %1 can't be opened now (%2). It is kept; the next start tries it again.").arg(native(home), first.reason);
        homeKept = true;
    } else if (first.kind == Look::Kind::Newer) {
        said << tr("The recovery file %1 was written by a newer version of the studio (%2). It is kept where it is.").arg(native(home), first.reason);
        homeKept = true;
    }
    // Ruling 511: the files that windows wrote beside a kept one are offered too, unless a running window uses them; the newest song
    // is offered, the others stay and are named.
    std::vector<Look> songs;
    if (first.kind == Look::Kind::Song) songs.push_back(first);
    QStringList others;
    for (const QString& beside : doc_->besideJournals()) {
        Look look = StudioDocument::lookAtRecovery(beside);
        if (look.kind == Look::Kind::Song) songs.push_back(std::move(look));
        else if (look.kind != Look::Kind::Missing) others << native(beside);
    }
    // The one written last is offered. B1 (third reading): a file beside the usual one is taken over only when this window gets its
    // mark; one that another start took first is left out (a running window's file is not named), and the next newest is tried.
    std::stable_sort(songs.begin(), songs.end(), [](const Look& a, const Look& b) { return a.written > b.written; });
    // B3 (fourth reading): the song was read before the mark was got; another start may have taken the file, decided and closed in
    // between. So once the mark is got, the file must still be there with the time it had when it was read, else it is left out.
    const auto asRead = [](const Look& l) {
        const QFileInfo now(l.path);
        return now.isFile() && now.lastModified() == l.written;
    };
    const QString current = doc_->journalPath();
    std::optional<std::size_t> chosen;
    for (std::size_t k = 0; k < songs.size() && !chosen; ++k) {
        if (songs[k].path == home) chosen = k;
        else if (doc_->useJournal(songs[k].path)) {
            if (asRead(songs[k])) chosen = k;
            else (void)doc_->setJournalPath(current);
        }
    }
    if (chosen)
        for (std::size_t k = *chosen + 1; k < songs.size(); ++k) others << native(songs[k].path);
    if (!chosen) songs.clear();  // every song beside the usual file is in use: go on as without a song, at the usual path
    if (!others.isEmpty()) said << tr("Other recovery files are kept: %1.").arg(others.join(", "));
    const auto show = [&](const QString& outcome) {
        QStringList all = said;
        if (!outcome.isEmpty()) all.prepend(outcome);
        if (!all.isEmpty()) statusBar()->showMessage(all.join(" "));
    };
    if (songs.empty()) {
        if (homeKept && !doc_->keepJournalForLater()) said << tr("Autosave is off in this window because no free journal name was found.");
        show(QString());
        return false;
    }
    const Look& offered = songs[*chosen];  // this window has taken over the file it offers
    // MG-1632: Restore, Keep for later (Escape, close) or a confirmed Discard; the outcome goes to the status line.
    askingRecovery_ = true;  // MG-4877: the file that the question is about isn't written meanwhile
    const JournalOffer answer = recoveryOffer_ ? recoveryOffer_() : JournalOffer::Keep;
    askingRecovery_ = false;
    if (answer == JournalOffer::Restore) {
        auto st = doc_->recoverFrom(*offered.song);
        show(st ? tr("Restored the last autosaved state from the recovery journal.")
                : tr("Could not restore the recovery journal: %1. The journal is kept.").arg(QString::fromStdString(st.error().message)));
        return st.ok();
    }
    if (answer == JournalOffer::Discard) {
        const QString path = doc_->journalPath();
        doc_->clearJournal(true);  // the person confirmed the discard (or code declined the offer)
        if (!QFileInfo::exists(path)) {
            show(tr("Discarded the recovery journal."));
            return false;
        }
        show(tr("The recovery journal could not be deleted; it is kept."));
    }
    // Kept: this window autosaves beside it, so the kept journal is offered unchanged at the next start.
    if (doc_->keepJournalForLater())
        show(tr("Kept the recovery journal for later; it will be offered again at the next start."));
    else
        show(tr("Kept the recovery journal for later; autosave is off in this window because no free journal name was found."));
    return false;
}

Status MainWindow::openProject(const QString& path) {
    if (const Status plan = refuseMglPlan(path); !plan.ok()) return plan;
    if (shell_) (void)shell_->saveViewSession();  // MG-404: the open song keeps its view before another one opens
    auto st = doc_->load(path);
    const QString why = st ? QString() : QString::fromStdString(st.error().message);
    const bool kept = !st && st.error().code == "doc.open.cancelled";  // MG-4349: no failure, the person's answer
    statusBar()->showMessage(st ? tr("Opened %1").arg(path) : kept ? why : tr("Could not open project: %1").arg(why));
    // MG-4716: a song file without a workspace keeps its Claude API records under the "studio-song" key (api_verb_transport.cpp).
    if (st && !doc_->workspaceService()) {
        (void)showOpenApiCalls(verbApiProjectId());
        showOpenCliCalls(verbApiProjectId());  // MG-5228: the same key
        offerUnusedApiAnswers(verbApiProjectId());  // MG-5231
    }
    return st;
}

QString MainWindow::statusText() const { return statusBar()->currentMessage(); }

int MainWindow::startComposeJob(const QString& name, std::function<Result<Composition>(JobContext)> fn, FallbackLines fallbacks, PadBassRepairs repairs,
                                std::vector<KeptPlan> plans) {
    if (const QString why = composeRefusal(); !why.isEmpty()) {
        statusBar()->showMessage(why);
        return -1;
    }
    auto result = std::make_shared<Composition>();
    auto answers = std::make_shared<PlanAnswers>(plansFolder());  // MG-4802: only a paid Compose hands it on
    const ComposePlace place = composePlace();  // MG-4843
    auto failCode = std::make_shared<std::string>();  // MG-3780: the failed job's stable code (written before the job ends)
    int id = jobs_->start(name, [fn = std::move(fn), result, failCode, answers](JobContext ctx) -> QString {
        ctx.received = [answers](const ai::StructuredResponse& r) { return answers->receive(r); };
        ctx.progress->store(5);
        auto c = fn(ctx);
        if (ctx.cancel->load()) return "cancelled";
        if (!c) {
            *failCode = c.error().code;
            return QString::fromStdString(c.error().message);
        }
        *result = c.value();
        ctx.progress->store(100);
        return QString();
    });
    connect(jobs_, &JobManager::jobFinished, this, [this, id, name, result, failCode, fallbacks, repairs, answers, plans, place](int jid, const QString& state) {
        if (jid != id) return;
        composing_.erase(id);
        // MG-4802: said after the text of the job's end, which would otherwise hide it.
        std::vector<KeptPlan> arrived = answers->plans();
        for (const auto& p : arrived)
            if (p.file.isEmpty()) unsavedPlans_.push_back(p);
        const auto tell = qScopeGuard([&] { tellKeptPlans(arrived, false); });
        lastGenerationFailure_.clear();
        fallbackNotices_.clear();
        padBassRepairs_.clear();
        if (state == QLatin1String("done")) {  // only a completed job touches the document
            ComposedSong made{id, name, *result, {}, {}, announcePlanFallback(*result), {}, place};  // MG-4051: told once, also when the song is only kept
            if (fallbacks)
                for (const auto& line : *fallbacks) made.fallbacks << QString::fromStdString(line);
            if (repairs)
                for (const auto& r : *repairs) made.repairs << QString::fromStdString(gen::padBassRepairText(r));
            made.plans = plans.empty() ? arrived : plans;
            const auto prov = result->metadata.find("planProvenance");
            const bool fromAi = prov != result->metadata.end() && prov->second != "algorithmic";
            if (!fromAi) made.plans.clear();  // made offline: the answers stay unused
            QString why = otherPlaceText(place);
            if (const QString recording = recordingText(); !recording.isEmpty()) {  // MG-4499
                made.keptAt = keepBeside(made);
                if (why.isEmpty()) why = tr("the song was not put in place: %1.").arg(recording);
            }
            if (!why.isEmpty()) keepComposedSong(std::move(made), why);
            else (void)placeComposedSong(std::move(made));
            if (fromAi) arrived.clear();  // the song is in place, or it is offered itself: its plans need no second offer
            return;
        }
        if (state == QLatin1String("cancelled")) {
            statusBar()->showMessage(tr("Compose %1").arg(state));
            return;
        }
        if (ai::endsPlanWithoutFallback(*failCode)) {  // MG-4883, MG-4707: its own words name the lock, the failing save or the private mark, and the way on
            statusBar()->showMessage(tr("Compose: %1").arg(jobs_->errorText(id)));
            return;
        }
        // MG-3780 (MG-1696 AC-2): a failed generation shows one class from the closed list and its advice (never a resend).
        const auto f = mg::shell::classifyGenerationFailure(*failCode);
        lastGenerationFailure_ = QString::fromStdString(f.id);
        const std::string text = mg::shell::generationFailureText(f);
        if (auto* hub = findChild<NotificationHub*>()) hub->center().post(mg::shell::statusNotice(text));
        statusBar()->showMessage(tr("Compose failed - %1").arg(QString::fromStdString(text)));
    });
    composing_.insert(id);
    return id;
}

MainWindow::ComposePlace MainWindow::composePlace() const {
    const QString version = doc_->revisionToken();  // first: it stores the edits that wait
    return {doc_->openedSong(), doc_->workspaceFolder(), doc_->activeBranchId(), version, QString::fromStdString(doc_->comp().title), doc_->activeBranch(), doc_->path()};
}

QString MainWindow::otherPlaceText(const ComposePlace& was) const {
    const ComposePlace now = composePlace();
    const QString title = was.title.isEmpty() ? tr("Untitled") : was.title;
    if (now.folder == was.folder && now.branch != was.branch)  // before the song: another branch can show another song
        return tr("the song was not put in place: it was made for the branch %1 of \"%2\", and another branch is open now.").arg(was.branchName, title);
    if (now.song != was.song && now.folder == was.folder && (!was.folder.isEmpty() || (!was.project.isEmpty() && now.project == was.project)))
        return tr("the song was not put in place: \"%1\" was closed and opened again while it was made.").arg(title);
    if (now.folder != was.folder || now.song != was.song)
        return tr("the song was not put in place: it was made for \"%1\", and another song is open now.").arg(title);
    if (now.version != was.version) return tr("the song was not put in place: \"%1\" was changed while it was made.").arg(title);
    if (session_ && session_->service()->isRunning())  // MG-4749 stops a run whose song is replaced
        return tr("the song was not put in place: an AI session is working on \"%1\", and another song would stop it.").arg(title);
    return QString();
}

void MainWindow::showComposedSongAction() {
    auto* use = findChild<QAction*>(QStringLiteral("actionUseComposedSong"));
    if (!use) return;
    use->setEnabled(keptSong_.has_value());
    use->setStatusTip(keptSong_ ? tr("Put the composed song that is kept in the place of the open song; nothing is composed or sent again")
                                : tr("No composed song is kept"));
}

// MG-3935, MG-4843: the open song stays; the composed one can be used until the next one is kept or the window closes.
void MainWindow::keepComposedSong(ComposedSong made, const QString& why) {
    auto* hub = findChild<NotificationHub*>();  // not in the classic window, where only the menu offers the kept song
    keptReason_ = why;
    if (!made.keptAt.isEmpty())
        statusBar()->showMessage((hub ? tr("Compose: %1 %2 \"Use the composed song\" puts it in place.")
                                      : tr("Compose: %1 %2 Generate > \"Use the composed song\" puts it in place.")).arg(keptReason_, made.keptAt) + made.planFallback);
    else statusBar()->showMessage((hub ? tr("Compose: %1 The composed song is kept until you compose again or close the studio; "
                                       "\"Use the composed song\" puts it in place.")
                                  : tr("Compose: %1 The composed song is kept until you compose again or close the studio; "
                                       "Generate > \"Use the composed song\" puts it in place.")).arg(keptReason_) + made.planFallback);
    made.keptWhy = why;
    const auto same = [&](const ComposedSong& kept) { return kept.job == made.job; };
    const bool again = std::erase_if(alsoKept_, same) > 0;
    if (keptSong_ && !same(*keptSong_)) {
        if (again || !recordingText().isEmpty()) alsoKept_.push_back(std::move(*keptSong_));  // MG-4499: neither replaces the other
        else dropKeptSongs();
    }
    if (hub) hub->center().replace(mg::shell::composedSongKeptNotice(made.job, made.name.toStdString(), keptReason_.toStdString(), made.keptAt.toStdString()));
    keptSong_ = std::move(made);
    showComposedSongAction();
    emit keptSongChanged();
}

void MainWindow::dropKeptSongs() {
    auto* hub = findChild<NotificationHub*>();
    if (keptSong_) alsoKept_.push_back(std::move(*keptSong_));
    keptSong_.reset();
    for (const auto& kept : std::exchange(alsoKept_, {})) {
        if (hub) (void)hub->center().resolve("job:" + std::to_string(kept.job));
        tellKeptPlans(kept.plans, false);  // MG-4802
    }
}

QString MainWindow::recordingText() const {
    if (recorder_ && recorder_->recording()) return tr("a recording is running");
    return recorder_ && recorder_->hasPendingTake() ? tr("a recording waits for your decision") : QString();
}

// MG-4499 FR-008: a composed song can't go in now, and a second one would take the place of the first.
QString MainWindow::composeRefusal() const {
    const QString recording = recordingText();
    if (recording.isEmpty() || (!keptSong_ && composing_.empty())) return {};
    return (keptSong_ ? tr("Not composed: a composed song waits already, and %1.") : tr("Not composed: another song is being composed, and %1.")).arg(recording) +
           QLatin1Char(' ') + (recorder_->recording() ? tr("Stop the recording first, then keep or discard it.") : tr("Keep or discard the recording first."));
}

QString MainWindow::keepBeside(const ComposedSong& made) {
    const QString onlyHere = tr("The composed song is only in this window, until you compose again or close the studio.");
    if (!doc_->attached()) return onlyHere;
    if (doc_->workspaceFolder() != made.madeFor.folder) return onlyHere;  // it isn't this folder's song
    const auto branch = doc_->storeBeside(made.song, tr("Composed song %1").arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm"))), made.name);
    if (branch.ok()) return tr("The composed song is stored in the song folder, on the branch %1. The song shown did not change.").arg(branch.value());
    return tr("The composed song could not be stored in the song folder: %1.").arg(QString::fromStdString(ws::refusalReason(branch.error()))) + QLatin1Char(' ') + onlyHere;
}

// MG-3935. The kept song goes through here again, so it is told in the same words as a song that was accepted at once.
Status MainWindow::placeComposedSong(ComposedSong made) {
    auto* hub = findChild<NotificationHub*>();
    if (const Status st = replaceSong(made.song, tr("Compose")); !st.ok()) {
        keepComposedSong(std::move(made), notReplacedText(st.error()));
        return st;
    }
    plansUsed(made.plans);
    if (keptSong_) {
        const auto same = [&](const ComposedSong& kept) { return kept.job == made.job; };
        if (std::erase_if(alsoKept_, same) > 0) {
            if (hub) (void)hub->center().resolve("job:" + std::to_string(made.job));
        } else if (!same(*keptSong_)) {
            dropKeptSongs();
        } else {
            if (hub) (void)hub->center().resolve("job:" + std::to_string(made.job));
            keptSong_.reset();
            if (!alsoKept_.empty()) {
                keptSong_ = std::move(alsoKept_.back());
                alsoKept_.pop_back();
            }
        }
        keptReason_ = keptSong_ ? keptSong_->keptWhy : QString();
        showComposedSongAction();
        emit keptSongChanged();
    }
    QString msg = tr("Compose %1").arg(QStringLiteral("done"));
    auto prov = made.song.metadata.find("planProvenance");
    if (prov != made.song.metadata.end()) msg += tr(" (plan: %1)").arg(QString::fromStdString(prov->second));
    msg += made.planFallback;
    // MG-1696 AC-1: a section written by a fallback engine is announced per section, never played silently.
    fallbackNotices_ = made.fallbacks;
    if (!fallbackNotices_.isEmpty()) {
        if (hub)
            for (const QString& line : fallbackNotices_) hub->center().post(mg::shell::statusNotice(line.toStdString()));
        msg += tr(" - %n section(s) fell back to another engine (see notices)", nullptr, static_cast<int>(fallbackNotices_.size()));
    }
    // MG-1544: each repair of the pad and bass guard is a notice of its own.
    padBassRepairs_ = made.repairs;
    if (!padBassRepairs_.isEmpty()) {
        if (hub)
            for (const QString& line : padBassRepairs_) hub->center().post(mg::shell::statusNotice(line.toStdString()));
        msg += tr(" - %n pad or bass repair(s) by the guard (see notices)", nullptr, static_cast<int>(padBassRepairs_.size()));
    }
    statusBar()->showMessage(msg);
    return okStatus();
}

// ---- MG-4802: the answers of a paid Compose ----
std::vector<KeptPlan> MainWindow::allKeptPlans() const {
    auto all = keptPlans(plansFolder());
    all.insert(all.end(), unsavedPlans_.begin(), unsavedPlans_.end());
    std::stable_sort(all.begin(), all.end(), [](const KeptPlan& a, const KeptPlan& b) { return a.when > b.when; });
    return all;
}

void MainWindow::plansUsed(const std::vector<KeptPlan>& plans) {
    if (plans.empty()) return;
    for (const auto& used : plans) {
        markPlanUsed(used);
        if (used.file.isEmpty())
            std::erase_if(unsavedPlans_, [&](const KeptPlan& p) { return p.when == used.when && p.text == used.text; });
    }
    const auto left = allKeptPlans();
    if (std::all_of(left.begin(), left.end(), [](const KeptPlan& p) { return p.used || !p.problem.isEmpty(); }))
        if (auto* hub = findChild<NotificationHub*>()) (void)hub->center().resolve(mg::shell::kPlanKeptKey);
    if (keptPlansWindow_) keptPlansWindow_->refresh();
}

void MainWindow::tellKeptPlans(const std::vector<KeptPlan>& plans, bool atStart) {
    if (plans.empty()) return;
    const auto inWindow = [](const KeptPlan& p) { return p.file.isEmpty() && p.savedAs.isEmpty(); };
    auto place = std::any_of(unsavedPlans_.begin(), unsavedPlans_.end(), inWindow) ? mg::shell::PlanPlace::EarlierInWindow : mg::shell::PlanPlace::OnDisk;
    for (const auto& p : plans)  // a failed write is said before a refused text
        if (inWindow(p) && place != mg::shell::PlanPlace::NotSaved) place = p.denied ? mg::shell::PlanPlace::Refused : mg::shell::PlanPlace::NotSaved;
    const bool makesSong = std::any_of(plans.begin(), plans.end(), [](const KeptPlan& p) { return ai::planFromKeptText(p.text).ok(); });
    if (atStart && !makesSong) return;  // an answer that no song can be made from is not brought up again
    if (keptPlansWindow_) keptPlansWindow_->refresh();
    if (auto* hub = findChild<NotificationHub*>()) {
        hub->center().replace(mg::shell::planKeptNotice(atStart, place, makesSong));
        return;
    }
    const QString before = statusBar()->currentMessage();  // the classic window has no notices
    const QString where = place == mg::shell::PlanPlace::OnDisk ? QString() : QString::fromStdString(mg::shell::planPlaceText(place)) + QLatin1Char(' ');
    statusBar()->showMessage((before.isEmpty() ? QString() : before + QLatin1Char(' ')) + where +
                             (makesSong ? tr("The AI's plan is kept: Generate > Kept AI plans...") : tr("The AI's answer is kept: Generate > Kept AI plans...")));
}

KeptPlansWindow* MainWindow::showKeptPlans() {
    if (!keptPlansWindow_) {
        keptPlansWindow_ = new KeptPlansWindow([this] { return allKeptPlans(); },
                                               [this](const KeptPlan& kept, const ai::SongPlan& plan) { composeFromKeptPlan(kept, plan); }, this);
        keptPlansWindow_->setAttribute(Qt::WA_DeleteOnClose);
        connect(keptPlansWindow_, &KeptPlansWindow::removed, this, [this](const KeptPlan& gone) { plansUsed({gone}); });
        connect(keptPlansWindow_, &KeptPlansWindow::savedAs, this, [this](const KeptPlan& plan, const QString& file) {
            for (auto& p : unsavedPlans_)
                if (p.when == plan.when && p.text == plan.text) p.savedAs = file;
        });
    }
    keptPlansWindow_->refresh();
    keptPlansWindow_->show();
    keptPlansWindow_->raise();
    keptPlansWindow_->activateWindow();
    return keptPlansWindow_;
}

int MainWindow::composeFromKeptPlan(const KeptPlan& kept, const ai::SongPlan& plan) {
    auto lines = std::make_shared<std::vector<std::string>>();
    auto repairs = std::make_shared<std::vector<gen::PadBassRepair>>();
    auto req = withPadBassGuard(ai::requestFromPlan(plan, static_cast<std::uint64_t>(kept.when)), doc_->newSongGuard());
    if (req.title.empty()) req.title = "Untitled";
    return startComposeJob(tr("Compose from a kept plan"), [req, lines, repairs](JobContext) -> Result<Composition> {
        gen::ComposeReport report;
        auto song = gen::composeSong(req, &report);
        if (!song) return song;
        *lines = shell::fallbackNoticeLines(report);
        *repairs = report.padBassRepairs;
        Composition out = song.value();
        out.metadata["request"] = exporter::requestToJson(req).dump();
        out.metadata["planProvenance"] = "llm:claude kept plan (nondeterministic)";
        out.metadata["planNote"] = "made from a kept plan; nothing was sent";
        return out;
    }, lines, repairs, {kept});
}

Status MainWindow::useComposedSong(std::optional<int> wanted) {
    if (!keptSong_) return Status::fail("compose.none_kept", "no composed song is kept");
    // MG-4843: the person decides, so the place is not compared again; but no other unsaved project goes without a question.
    const int job = wanted.value_or(keptSong_->job);
    const auto kept = [&]() -> const ComposedSong* {
        if (keptSong_ && keptSong_->job == job) return &*keptSong_;
        const auto it = std::find_if(alsoKept_.begin(), alsoKept_.end(), [&](const ComposedSong& c) { return c.job == job; });
        return it == alsoKept_.end() ? nullptr : &*it;
    };
    if (!kept()) return Status::fail("compose.none_kept", "that composed song is not kept any more");
    const bool otherSong = kept()->madeFor.song != doc_->openedSong();
    if (otherSong || !recordingText().isEmpty()) {
        const Status st = otherSong ? askBeforeOtherSong(tr("Use the composed song"), true) : askAboutRecordedTake(TakeAt::Opening);
        if (!st.ok()) return st;
        if (!kept()) return Status::fail("compose.none_kept", "another composed song is kept now");  // it came while the question was open
    }
    return placeComposedSong(*kept());
}

QString MainWindow::notReplacedText(const Error& why) const {
    if (doc_->hasPendingEdits())  // MG-4132: an edit that cannot be saved stopped it; the text names the edit and the ways out
        return tr("the song was not replaced. %1").arg(QString::fromStdString(why.message));
    const QString reason = QString::fromStdString(ws::refusalReason(why));
    if (why.code == "ws.service.locked" || why.code == "ws.service.lock_change_content")
        return tr("the song was not replaced: %1. The song is as it was. Unlock it, or start a new song folder.").arg(reason);
    if (why.code == "ws.service.stale") return tr("the song was not replaced: %1. Please try again.").arg(reason);
    if (ws::isRefusal(why)) return tr("the song was not replaced: %1.").arg(reason);
    return tr("the new song was not stored: %1. The song is as it was.").arg(reason);
}

Status MainWindow::replaceSong(const Composition& song, const QString& command, std::shared_ptr<const midi::ImportReport> report) {
    const Status st = doc_->loadSong(song, command, std::move(report));
    if (!st.ok()) {
        statusBar()->setToolTip(QString());
        statusBar()->showMessage(tr("%1: %2").arg(command, notReplacedText(st.error())));
    }
    return st;
}

// MG-4051 (MG-2570): Compose with Claude and Compose with the local model are the only writers of planNote
// (composeWithProvider, composeWithLocalLlm). A provider failure that made the song offline is announced, never silent.
QString MainWindow::announcePlanFallback(const Composition& song) {
    const auto prov = song.metadata.find("planProvenance");
    const auto note = song.metadata.find("planNote");
    if (prov == song.metadata.end() || note == song.metadata.end() || prov->second != "algorithmic") return QString();
    if (note->second.rfind("provider ", 0) != 0) return QString();  // "no provider configured" is no failure
    const std::string text = "Compose: the AI plan failed - " + note->second + ". The song was made offline with the algorithmic planner.";
    if (auto* hub = findChild<NotificationHub*>()) hub->center().post(mg::shell::statusNotice(text));
    return tr(" - made offline: the AI plan failed (see notices)");
}

// MG-327/MG-4049: the one way the studio opens a song folder (the folder given at program start and a recent song from
// the start screen): the open with its progress dialog, then the damage notice, the restored drafts and session, autosave,
// the recovery summary, the storage warning and backups. A second open while one runs is refused; the progress dialog is
// modal to the whole program and the integrity check lets no input through, so no click reaches another window.
// MG-4049 (FR-007, SC-003): one wait step of the open's integrity check. After 500 ms the open's progress dialog shows
// "Checking the song file" with Cancel (none for the check after an upgrade); the person's input is handled in it while
// it is shown (it is modal to the whole program). Returns true when Cancel was pressed.
bool MainWindow::songCheckWait(std::unique_ptr<OpeningProgress>& progress, const QElapsedTimer& clock,
                               const std::function<void()>& show, bool cancellable) {
    if (!progress && clock.elapsed() >= 500) show();
    if (!progress) return false;
    progress->setLabelText(tr("Checking the song file..."));
    progress->setValue(int(ws::openPhaseFraction(ws::OpenPhase::Database) * 100.0));
    progress->offerCancel(cancellable ? tr("Cancel") : QString());
    // Reader K: the person's input is handled only while the dialog is shown (it is modal to the whole program); once it
    // is hidden (Escape with no Cancel button) only paint events run, so no other window takes input meanwhile.
    QCoreApplication::processEvents(progress->isVisible() ? QEventLoop::AllEvents : QEventLoop::ExcludeUserInputEvents);
    return cancellable && progress->wasCanceled();
}

// MG-346, MG-4350: the question about a song whose last session did not close normally, installed once per window, so that
// every way a song folder reaches this window's document asks it (a start with the song, the start screen's recent songs,
// a second song, the New Song ways). Keyboard-accessible standard dialog with mnemonics.
void MainWindow::installRecoveryQuestion() {
    doc_->setRecoveryDecider([this](const ws::RecoveryScan& scan) {
        QMessageBox box(QMessageBox::Warning, tr("Recover song"),
                        tr("The last session of this song did not close normally."), QMessageBox::NoButton, this);
        QString details;
        for (const auto& r : scan.reasons) details += QString::fromStdString(r) + "\n";
        if (!doc_->recoveryTakeText().isEmpty()) details += doc_->recoveryTakeText() + "\n";  // MG-3816
        box.setInformativeText(details + tr("Recover keeps every stored version and draft; nothing is sent."));
        box.setDetailedText(doc_->recoveryTakeDetails());  // no "Show Details..." button when empty
        auto* recover = box.addButton(tr("&Recover"), QMessageBox::AcceptRole);
        auto* readOnly = box.addButton(tr("Open &read-only"), QMessageBox::RejectRole);
        auto* exportBtn = box.addButton(tr("&Export..."), QMessageBox::ActionRole);
        box.setDefaultButton(recover);
        box.setEscapeButton(readOnly);  // MG-1632: Escape and the close button open read-only, which writes nothing
        box.exec();
        if (box.clickedButton() == readOnly) return StudioDocument::RecoveryChoice{ws::RecoveryAction::OpenReadOnly, {}};
        if (box.clickedButton() == exportBtn) {
            const QString p = QFileDialog::getSaveFileName(this, tr("Export song"), QString(), tr("MidiGenesis projects (*.mgproj)"),
                                                           nullptr, QFileDialog::DontConfirmOverwrite);  // MG-4755: the export takes a new name only, so no question about replacing
            if (!p.isEmpty()) return StudioDocument::RecoveryChoice{ws::RecoveryAction::Export, p};
            return StudioDocument::RecoveryChoice{ws::RecoveryAction::OpenReadOnly, {}};
        }
        return StudioDocument::RecoveryChoice{ws::RecoveryAction::Recover, {}};
    });
}

// MG-5235: an upgraded song can't be opened by older programs any more, so the person decides, whichever way the song is opened.
void MainWindow::installUpgradeQuestion() {
    doc_->setUpgradeDecider([this](const QString& copyFolder) {
        QMessageBox box(QMessageBox::Question, tr("Upgrade this song?"), tr("This song was saved by an older version of MidiGenesis."),
                        QMessageBox::NoButton, this);
        box.setInformativeText(tr("To open it here, its song file has to be upgraded. After that, older versions of MidiGenesis can't open this "
                                  "song any more.\n\nBefore the upgrade, a copy of the song file as it is now is kept in this folder:\n%1\n\nIf "
                                  "you don't open it, the song file stays exactly as it is.")
                                   .arg(QDir::toNativeSeparators(copyFolder)));
        auto* upgrade = box.addButton(tr("&Upgrade and open"), QMessageBox::AcceptRole);
        auto* dontOpen = box.addButton(tr("&Don't open"), QMessageBox::RejectRole);
        box.setDefaultButton(dontOpen);
        box.setEscapeButton(dontOpen);  // Escape and the close button
        box.exec();
        return box.clickedButton() == upgrade;
    });
}

Status MainWindow::openSongWorkspace(const QString& dir, const QString& title) { return openSongFolder(dir, title, false); }

Status MainWindow::openSongFolder(const QString& dir, const QString& title, bool mayCreate) {
    if (openingSong_) return Status::fail("doc.open.busy", tr("A song is being opened; wait until it is open.").toStdString());
    openingSong_ = true;
    struct Done {
        bool& flag;
        ~Done() { flag = false; }
    } done{openingSong_};
    // MG-550: a progress dialog appears when the open takes longer than 500 ms (phase text, fraction, Cancel while
    // nothing has been written yet).
    QElapsedTimer openClock;
    openClock.start();
    std::unique_ptr<OpeningProgress> progress;
    auto showProgress = [&] {
        progress = std::make_unique<OpeningProgress>(this);
        progress->setWindowTitle(tr("Opening song workspace"));
        progress->setAccessibleName(tr("Opening song workspace"));
        progress->setRange(0, 100);
        progress->setMinimumDuration(0);
        progress->setWindowModality(Qt::ApplicationModal);  // MG-4049: no other window takes input meanwhile
        progress->show();
    };
    // MG-4049 (FR-007): while the song file is checked the dialog shows "Checking the song file" and answers input.
    struct WaitDone {
        StudioDocument* doc;
        ~WaitDone() { doc->setOpenWait({}); }
    } waitDone{doc_};
    doc_->setOpenWait([&](bool cancellable) { return songCheckWait(progress, openClock, showProgress, cancellable); });
    const auto observer = [&](ws::OpenPhase phase) {
        if (!progress && openClock.elapsed() >= 500 && phase != ws::OpenPhase::Done) showProgress();
        if (progress) {
            progress->setLabelText(QString::fromStdString(ws::openPhaseText(phase)));
            progress->setValue(int(ws::openPhaseFraction(phase) * 100.0));
            // MG-4049 (reader K): no Cancel once this open has upgraded the song file (the file was written)
            const bool canCancel = ws::openPhaseCancellable(phase) && doc_->openCancelAllowed();
            progress->offerCancel(canCancel ? tr("Cancel") : QString());  // no Cancel once writing began
            QCoreApplication::processEvents(progress->isVisible() ? QEventLoop::AllEvents : QEventLoop::ExcludeUserInputEvents);
            return !(canCancel && progress->wasCanceled());
        }
        return true;
    };
    auto st = mayCreate ? doc_->attachWorkspace(dir, title, observer) : doc_->openWorkspace(dir, title, observer);
    progress.reset();
    if (!st && st.error().code == "doc.open.cancelled" && !recordingText().isEmpty()) {
        statusBar()->showMessage(QString::fromStdString(st.error().message));  // MG-4499
    } else if (!st && st.error().code == "doc.open.cancelled") {
        statusBar()->showMessage(tr("Opening the song workspace was cancelled; nothing was changed."));
    } else
    statusBar()->showMessage(st ? (doc_->workspaceReadOnly() ? tr("Song workspace opened read-only: another instance is editing it.")
                                                              : tr("Song workspace opened; every edit is saved as a version."))
                                : tr("Song workspace not opened (%1): %2").arg(QString::fromStdString(st.error().code),
                                                                                QString::fromStdString(st.error().message)));
    if (st) announceSongDamage();  // MG-4049
    else if (st.error().code != "doc.open.cancelled") announceOpenRefused(statusBar()->currentMessage());  // MG-4049
    if (st) afterSongAttached();  // MG-4350: the steps every door takes, here after this way's own messages
    else updateSaveBadge();
    return st;
}

// MG-4350: the window's steps after a song folder is attached, the same for every door. openSongWorkspace calls it after
// its own messages; an attach that did not come through it (the New Song ways) reaches it through workspaceAttached().
void MainWindow::afterSongAttached() {
    if (mgl_) {  // MG-328: restore the unsaved MGL editor draft (never the accepted plan)
        const auto typed = mgl_->textOnlyHere();
        const auto d = doc_->draft(QStringLiteral("mgl.source"));
        if (typed && (!d || d->trimmed().isEmpty())) {
            mgl_->offerDraft();  // MG-4942: typed before the song was open; the song has none, so it becomes the song's
        } else if (d) {
            if (typed && *typed != *d) textGaveWay(QStringLiteral("mgl.source"), *typed);
            mgl_->showStored(*d, true);  // MG-4469: a text typed before is offered
        }
    }
    for (auto* brief : findChildren<BriefPanel*>()) (void)brief->storeTyped();  // MG-4942: the same; the panel says a refusal
    showRestoredTexts();  // MG-5220
    showUnreadableDrafts(true);  // MG-4743
    if (session_) session_->service()->restoreFromWorkspace();  // MG-330: saved composer session, offline
    if (!doc_->workspaceReadOnly()) {  // MG-342: completed edits are stored after a short pause
        const int debounce = std::clamp(opt_.autosaveDebounceMs, 0, 2000);
        doc_->setAutosaveOptions({debounce, std::max(debounce, 2000)});
        if (opt_.checkpointIntervalMs != 10000) (void)doc_->setCheckpointInterval(std::clamp(opt_.checkpointIntervalMs, 2000, 60000));
    }
    if (doc_->recoveryScan() && doc_->recoveryScan()->condition != ws::SessionCondition::Clean)
        statusBar()->showMessage(doc_->recoverySummary());  // MG-346: what was recovered, next task, proposals
    // MG-389: a warning only; nothing is ever removed automatically
    if (const QString warning = storageWarningText(doc_); !warning.isEmpty()) statusBar()->showMessage(warning);
    // MG-4350: a song opens on the branch this window last showed; a branch other than main is named, with the way back.
    if (const QString branch = doc_->activeBranch(); !branch.isEmpty() && branch != QStringLiteral("main")) {
        const QString note = tr("Opened on branch %1, the branch this window last showed; Edit > Switch branch... "
                                "(Ctrl+Alt+B) goes back to main.").arg(branch);
        const QString now = statusBar()->currentMessage();
        statusBar()->showMessage(now.isEmpty() ? note : now + QLatin1Char(' ') + note);
    }
    announceExportFailure();
    announceReopenedDraft();
    updateSaveBadge();
    startBackups();  // MG-348
    offerKeptEdits();
    // MG-4716: the song's paid Claude API requests with no known outcome, after the other opening messages; read-only too.
    if (doc_->workspaceService()) {
        (void)showOpenApiCalls(verbApiProjectId());
        showOpenCliCalls(verbApiProjectId());  // MG-5228
        offerUnusedApiAnswers(verbApiProjectId());  // MG-5231
    }
}

std::string MainWindow::verbApiProjectId() const {
    // As the AI panel sends (ai_verb_panel.cpp:628, api_verb_transport.cpp:41-44): the workspace's id; "studio-song" without one.
    const ws::WorkspaceService* svc = doc_ ? doc_->workspaceService() : nullptr;
    return verbApiProjectIdFor(svc ? svc->info().id.str() : std::string());
}

std::string MainWindow::verbApiProjectIdFor(const std::string& workspaceId) {
    return workspaceId.empty() ? std::string(ai::apiroute::kSharedSongKey) : workspaceId;
}

std::size_t MainWindow::showOpenApiCalls(const std::string& projectId) {
    // No route is built, no settings or key are read, nothing is sent (constitution III). Written is only MG-4803's "told" line,
    // and (MG-5277, ruling 495) in a window that writes, one settlement line for an amount whose request was never sent.
    lastOpenApiCallsProject_ = projectId;
    const auto folder = verbApiFolder(opt_.settingsFile);
    const bool writes = doc_ && doc_->workspaceService() && !doc_->workspaceReadOnly();
    if (writes) (void)ai::apiroute::saveKeptRecordLines(folder, kWindowRecordWait);  // MG-5228: a call that ended isn't named as open
    auto givenBack = ai::apiroute::giveBackNeverSent(folder, projectId, writes);
    auto read = ai::apiroute::openCallsOf(folder, projectId);
    read.givenBack = std::move(givenBack);
    openApiCalls_ = ai::apiroute::unknownOutcomeCount(read);  // J4716b N3: booked and no-charge calls have a known outcome
    openCallsStatus_.clear();
    if (!opt_.workspaceRecoveryPrompt) {
        // A window that asks no questions (the :1973 rule): a status line added after the message already there, never a box.
        QString add;
        if (openApiCalls_ > 0)
            add = tr("%1 Claude API request(s) with no known outcome for this song; see the record before sending again.").arg(openApiCalls_);
        else if (read.folderUnreadable)
            add = tr("The record of earlier Claude API requests can't be read.");
        for (const std::string& lines : {ai::apiroute::damagedLinesText(read.damagedLines), ai::apiroute::newerLinesText(read.newerLines),
                                         ai::apiroute::missingRecordText(read.missingRecord, read.missingRecordCostUnreadable, read.missingRecordEmpty)})
            if (!lines.empty())  // MG-4776: also beside a count
                add += (add.isEmpty() ? QString() : QStringLiteral("  ")) + QString::fromStdString(lines);
        if (!read.answersNotKept.empty())  // MG-4803
            add = (add + QLatin1Char(' ') + tr("%1 answer(s) of the Claude API for this song have no record that they were kept.").arg(read.answersNotKept.size())).trimmed();
        if (!read.givenBack.empty())  // MG-5277
            add = (add + QLatin1Char(' ') + tr("%1 amount(s) held for Claude API requests that were never sent no longer count against your cost limit.").arg(read.givenBack.size())).trimmed();
        openCallsStatus_ = add;
        addToStatus(add);
        return openApiCalls_;
    }
    showOpenCallsNotice(this, ai::apiroute::reopenNoticeText(read));
    answersTold(read);
    return openApiCalls_;
}

void MainWindow::showOpenCliCalls(const std::string& projectId) {
    // A song file without a workspace has no writer of its own; its records lie in the data folder, so it may write them.
    const bool writes = !doc_ || !doc_->workspaceService() || !doc_->workspaceReadOnly();
    if (auto* wiring = findChild<AiConnectionWiring*>(); wiring && writes) wiring->saveKeptCliRecord();
    const qt::CliOpenCalls read = qt::openCliCalls(verbCliFolder(opt_.settingsFile), projectId);
    if (read.unreadable) addToStatus(tr("The record of earlier Claude Code calls can't be read."));
    if (read.calls.empty()) return;
    if (!opt_.workspaceRecoveryPrompt) {  // this window asks no questions
        addToStatus(read.calls.size() == 1 ? tr("A Claude Code call has no known end.")
                                           : tr("%1 Claude Code calls have no known end.").arg(read.calls.size()));
        return;
    }
    showOpenCallsNotice(this, qt::cliOpenCallsText(read, writes));
    if (writes) qt::cliCallsTold(read);
}

void MainWindow::songAiExchangesDeleted(const std::string& projectId) {
    const auto folder = verbApiFolder(opt_.settingsFile);
    ai::apiroute::forgetSongTitle(folder, projectId);  // MG-4776
    ai::apiroute::forgetAnswers(folder, projectId);    // MG-5231 FR-009, FR-013: used and unused
}

void MainWindow::offerUnusedApiAnswers(const std::string& projectId) {
    // MG-5231 FR-007: reads only; after MG-4716's notice and status text, never in their place. Nothing is sent or written.
    // MG-5284 (T027): claims are no longer cleared at each opening; each panel releases its own when it lets the answer go
    unusedApiAnswers_ = ai::apiroute::unusedAnswers(verbApiFolder(opt_.settingsFile), projectId);
    if (projectId != ai::apiroute::kSharedSongKey)  // MG-5284 (FR-009): the answers of the new song this song was, through its mark
        for (auto& a : ai::apiroute::storedSongAnswers(verbApiFolder(opt_.settingsFile), projectId)) unusedApiAnswers_.push_back(std::move(a));
    if (unusedApiAnswers_.empty()) return;
    if (projectId == ai::apiroute::kSharedSongKey) {  // FR-014: songs without a workspace share one record; never put into a song
        const auto n = static_cast<int>(unusedApiAnswers_.size());
        const QString folder = QDir::toNativeSeparators(QFileInfo(QString::fromStdString(unusedApiAnswers_.front().file)).path());
        unusedApiAnswers_.clear();
        addToStatus(tr("%1 earlier answers from the Claude API of songs without a workspace weren't used; they are in %2. They aren't shown, because those songs share one record. Nothing was sent.")
                        .arg(n)
                        .arg(folder));
        return;
    }
    // MG-5284 (T021): before anything is offered, an answer the song holds is marked used and left out, and a taken one that it
    // doesn't hold is given back (FR-009's rule); a read-only window renames nothing.
    if (ws::WorkspaceService* song = document()->workspaceService(); song && song->info().id.str() == projectId)
        unusedApiAnswers_ = resolveKeptAnswers(*song, std::move(unusedApiAnswers_), chart::Dialect::Industrial);
    if (unusedApiAnswers_.empty()) return;
    QStringList said;
    const auto readable = std::find_if(unusedApiAnswers_.begin(), unusedApiAnswers_.end(), [](const auto& a) { return a.problem.empty(); });
    for (const auto& a : unusedApiAnswers_)
        if (!a.problem.empty())
            said << tr("An answer of an earlier Claude API request can't be read (%1: %2). Nothing was sent.")
                        .arg(QDir::toNativeSeparators(QString::fromStdString(a.file)), QString::fromStdString(a.problem));
    if (readable != unusedApiAnswers_.end()) {
        const QString file = QString::fromStdString(readable->file);
        const auto n = std::count_if(unusedApiAnswers_.begin(), unusedApiAnswers_.end(), [](const auto& a) { return a.problem.empty(); });
        // FR-017: the first panel of this song without an answer takes it; never a panel of another song (New song with AI).
        bool shown = false;
        for (AiVerbPanel* panel : findChildren<AiVerbPanel*>())
            if (!shown && panel->songId() == projectId && !panel->answerBox()->hasAnswer()) shown = panel->offerAnswers(unusedApiAnswers_);  // FR-007 order
        const QString folder = QDir::toNativeSeparators(QFileInfo(file).path());
        if (n == 1)
            said.prepend(tr("An earlier answer from the Claude API (%1) wasn't used; it is in %2. Nothing was sent.")
                             .arg(QString::fromStdString(readable->callId), QDir::toNativeSeparators(file)));
        else if (shown)
            // MG-5284: the best one is shown (FR-007), and a stored new song's answers lie in their own folder; %2 is the first one's
            said.prepend(tr("%1 earlier answers from the Claude API weren't used. One is shown. The first is in %2. Nothing was sent.").arg(n).arg(folder));
        else
            said.prepend(tr("%1 earlier answers from the Claude API weren't used. The first is in %2. Nothing was sent.").arg(n).arg(folder));
    }
    addToStatus(said.join(QStringLiteral("  ")));
}

void MainWindow::addToStatus(const QString& add) {
    if (add.isEmpty()) return;
    const QString now = statusBar()->currentMessage();
    statusBar()->showMessage(now.isEmpty() ? add : now + QStringLiteral("  ") + add);
}

// MG-4803: the person closed the notice that named these answers. A line that can't be written names them once more.
void MainWindow::answersTold(const ai::apiroute::OpenCallsRead& read) {
    for (std::size_t i = 0; i < read.answersNotKept.size() && i < ai::apiroute::kAnswersListed; ++i)
        (void)ai::apiroute::recordAnswer(verbApiFolder(opt_.settingsFile), read.answersNotKept[i].project, read.answersNotKept[i].id, ai::apiroute::kTold);
}

void MainWindow::showNewSongAnswersNotKept() {
    const auto read = ai::apiroute::newSongAnswersNotKept(verbApiFolder(opt_.settingsFile));
    // Records that can't be read stay so: a line in the status bar each time, or in the box when an answer is named with them.
    if (read.answersNotKept.empty() || !opt_.workspaceRecoveryPrompt) addToStatus(QString::fromStdString(ai::apiroute::unreadableNewSongRecordsText(read)));
    // Join of gate 13: its requests without a closing line are named at every opening of any song (ruling 450), not here.
    if (read.answersNotKept.empty()) return;
    if (!opt_.workspaceRecoveryPrompt)
        return addToStatus(tr("%1 answer(s) of the Claude API for a new song have no record that they were kept.").arg(read.answersNotKept.size()));
    showOpenCallsNotice(this, ai::apiroute::reopenNoticeText(read));
    answersTold(read);
}

void MainWindow::offerKeptEdits() {
    if (const QStringList& damaged = doc_->unreadableKeptEdits(); !damaged.isEmpty())
        statusBar()->showMessage(tr("A kept edit could not be read and was left where it is: %1.").arg(damaged.join(QStringLiteral(", "))));
    QList<StudioDocument::KeptEditOffer> waiting = doc_->keptEdits();
    if (waiting.isEmpty()) return;
    if (!opt_.workspaceRecoveryPrompt) {  // this window asks no questions
        statusBar()->showMessage(tr("%n kept edit(s) of an earlier session wait; they are offered when the song is opened in the studio.", nullptr,
                                    static_cast<int>(waiting.size())));
        return;
    }
    for (qsizetype i = 0; i < waiting.size();) {
        const QString id = waiting[i].id;
        const auto now = doc_->keptEdits();  // an edit put back before this one has made a new version
        const auto offer = std::find_if(now.begin(), now.end(), [&](const auto& k) { return k.id == id; });
        if (offer == now.end()) {
            ++i;
            continue;
        }
        switch (askKeptEdit(this, offer->names, QLocale().toString(offer->when, QLocale::ShortFormat), offer->reason, offer->onShownVersion)) {
            case KeptEditAnswer::PutBack: {
                QString said;
                (void)doc_->putBackKeptEdit(id, &said);
                statusBar()->showMessage(said);
                ++i;
                break;
            }
            case KeptEditAnswer::SaveFile: (void)saveRecoveryCopyInteractive(nullptr, id); break;  // the same offer again
            case KeptEditAnswer::Later:
                statusBar()->showMessage(tr("The edits are kept and offered again when this song is opened."));
                ++i;
                break;
            case KeptEditAnswer::Discard:
                if (!confirmKeptEditDiscard(this, offer->names)) break;  // the same offer again
                statusBar()->showMessage(doc_->discardKeptEdit(id) ? tr("The unsaved edits were discarded.")
                                                                   : tr("The unsaved edits could not be deleted; they are offered again."));
                ++i;
                break;
        }
    }
    updateSaveBadge();
}

// MG-4350: Export in the recovery question wrote its file or nothing. The song is open read-only; said in the status bar at once and
// again once the window is built, and as a warning in the list of notices.
void MainWindow::announceExportFailure() {
    if (const QString left = doc_->recoveryExportNote(); !left.isEmpty()) {  // MG-1624: the file was written; what stays only in the song folder
        const QString text = tr("The song was exported. %1").arg(left);
        statusBar()->showMessage(text);
        QTimer::singleShot(0, this, [this, text] { statusBar()->showMessage(text); });
    }
    if (doc_->recoveryExportFailure().isEmpty()) return;
    const QString text = tr("The song was not exported: %1. It is open read-only and unchanged; close it and open it again to "
                            "choose another file.").arg(doc_->recoveryExportFailure());
    statusBar()->showMessage(text);
    QTimer::singleShot(0, this, [this, text] {
        statusBar()->showMessage(text);
        auto notice = mg::shell::statusNotice(text.toStdString());
        notice.severity = mg::shell::Severity::Warning;  // after the status line, which posts the same text as information
        if (auto* hub = findChild<NotificationHub*>()) hub->center().post(std::move(notice));
    });
}

QString MainWindow::keepTextInFile(const QString& key, const QString& text, const QString& why) {
    if (!doc_->attached() || holdsKey(key, text)) return {};
    const QDir folder(doc_->workspaceFolder());
    const QByteArray bytes = text.toUtf8();
    if (const QFileInfo before(keptTextFiles_.value({why, key, text})); before.isFile() && before.dir() == folder) {
        QFile f(before.filePath());
        if (f.open(QIODevice::ReadOnly) && f.readAll() == bytes) return before.fileName();
    }
    const bool plan = key == QStringLiteral("mgl.source");
    const QString stem = (plan ? QStringLiteral("plan-text-") : QStringLiteral("song-brief-")) + why + QLatin1Char('-') +
                         QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    platform::SaveOptions options;
    options.keepUnconfirmed = true;
    for (int n = 1; n <= 99; ++n) {
        const QString name = stem + (n > 1 ? QStringLiteral("-%1").arg(n) : QString()) + (plan ? QStringLiteral(".mgl") : QStringLiteral(".txt"));
        const QString path = folder.filePath(name);
        // Never over a file that is there, also when another window makes it at this moment.
        const Status saved = platform::saveNew(std::filesystem::path(path.toStdU16String()), std::string_view(bytes.constData(), static_cast<std::size_t>(bytes.size())), options);
        if (saved.ok() || saved.error().code == "io.folder_flush") {
            keptTextFiles_.insert({why, key, text}, path);
            return name;
        }
        if (saved.error().code != "io.exists") break;
    }
    return {};
}

QString MainWindow::keepUnreadableBrief(const QString& text) {
    const QString name = keepTextInFile(QString::fromLatin1(composer::kBriefDraftKey), text, QStringLiteral("unreadable"));
    return name.isEmpty() ? QString() : tr("The stored brief could not be read; it is kept in %1.").arg(name);
}

QString MainWindow::textName(const QString& key) const { return key == QStringLiteral("mgl.source") ? tr("plan text") : tr("song brief"); }

QList<std::pair<QString, QString>> MainWindow::textsOnlyHere() const {
    QList<std::pair<QString, QString>> texts;
    if (const auto plan = mgl_ ? mgl_->textOnlyHere() : std::nullopt) texts.append({QStringLiteral("mgl.source"), *plan});
    // MG-4469: the text that gave way to another one in the editor, unless the opening has put it into a file of this song (textGaveWay).
    if (const QString aside = mgl_ ? mgl_->textAside() : QString(); !aside.isEmpty()) {
        const QFileInfo file(keptTextFiles_.value({QStringLiteral("typed-before-opening"), QStringLiteral("mgl.source"), aside}));
        if (!file.isFile() || file.dir() != QDir(doc_->workspaceFolder())) texts.append({QStringLiteral("mgl.source"), aside});
    }
    for (const BriefPanel* brief : findChildren<BriefPanel*>())
        if (const auto text = brief->textOnlyHere()) texts.append({QString::fromLatin1(composer::kBriefDraftKey), *text});
    return texts;
}

QStringList MainWindow::keepTexts(const QList<std::pair<QString, QString>>& texts, QStringList& said) {
    QStringList lost;
    for (const auto& [key, text] : texts) {
        const QString name = keepTextInFile(key, text, QStringLiteral("not-stored"));
        if (name.isEmpty())
            lost << (holdsKey(key, text)
                         ? tr("Your %1 contains something that looks like an access key, so it was not stored with the song or in a file.")
                         : tr("Your %1 could not be stored with the song, and no file could be written for it."))
                        .arg(textName(key));
        // The text that gave way to another one: the song may have stored it before, so nothing says that this failed.
        else if (key == QStringLiteral("mgl.source") && mgl_ && text == mgl_->textAside())
            said << tr("You typed a different %1 before; it is kept in %2.").arg(textName(key), name);
        else said << tr("Your %1 could not be stored with the song; it is kept in %2.").arg(textName(key), name);
    }
    return lost;
}

// MG-4942: before the window closes, a text that only it holds goes into a file of the song folder; the person is told, or asked when
// no file can be written. MG-5019: without a song folder there is no place for a file, so they are asked.
bool MainWindow::mayCloseWithTexts() {
    const auto texts = textsOnlyHere();
    if (texts.isEmpty()) return true;
    const bool song = doc_->attached();
    if (!song && !opt_.workspaceRecoveryPrompt) return true;  // this window asks no questions
    QStringList said, lost;
    if (song) lost = keepTexts(texts, said);
    else for (const auto& [key, text] : texts) lost << tr("Your %1 isn't part of a song.").arg(textName(key));
    const bool kept = lost.isEmpty();
    for (const QString& reason : lost) said << reason + QLatin1Char(' ') + tr("If you close the studio now, it is lost.");
    statusBar()->showMessage(said.join(QLatin1Char(' ')));
    if (!opt_.workspaceRecoveryPrompt) return kept;
    QMessageBox box(kept ? QMessageBox::Information : QMessageBox::Warning, song ? tr("Text not stored with the song") : tr("Text without a song"),
                    said.join(QStringLiteral("\n\n")), QMessageBox::NoButton, this);
    box.setObjectName("textOnlyHereBox");
    if (kept) {
        box.setInformativeText(tr("The song folder is %1.").arg(QDir::toNativeSeparators(doc_->workspaceFolder())));
        box.addButton(QMessageBox::Ok);
        box.exec();
        return true;
    }
    auto* discard = box.addButton(tr("Close anyway (discard)"), QMessageBox::DestructiveRole);
    auto* back = box.addButton(tr("Go back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);
    box.setEscapeButton(back);
    box.exec();
    return box.clickedButton() == discard;
}

// MG-4942: a text that was typed before the song was open; the panel shows the song's own now. The message comes behind those of the opening.
void MainWindow::textGaveWay(const QString& key, const QString& text) {
    const QString name = keepTextInFile(key, text, QStringLiteral("typed-before-opening"));
    const QString said = holdsKey(key, text) ? tr("You typed a different %1 before; it contains something that looks like an access key, so it is not in a file. "
                                                  "It is kept below the text in the plan editor.").arg(textName(key))
                         : name.isEmpty()    ? tr("You typed a different %1 before; it is kept below the text in the plan editor.").arg(textName(key))
                                             : tr("You typed a different %1 before; it is kept in %2.").arg(textName(key), name);
    QTimer::singleShot(0, this, [this, said, below = name.isEmpty() ? text : QString()] {
        if (mgl_ && !below.isEmpty()) mgl_->setPlanText(mgl_->planText() + QStringLiteral("\n\n") + below);
        const QString now = statusBar()->currentMessage();
        statusBar()->showMessage(now.isEmpty() ? said : now + QLatin1Char(' ') + said);
        auto notice = mg::shell::statusNotice(said.toStdString());
        notice.severity = mg::shell::Severity::Warning;
        if (auto* hub = findChild<NotificationHub*>()) hub->center().post(std::move(notice));
    });
}

// MG-4049: the integrity report of the opened song found damage (or could not run): the song is read-only and nothing is
// stored into it. Said in the status bar at once and in one notice once the window's notice center exists.
void MainWindow::announceSongDamage() {
    const auto& damage = doc_->songDamage();
    if (damage.problems.isEmpty()) return;
    const QString first = damage.problems.front();
    const int more = static_cast<int>(damage.problems.size()) - 1;
    const QString status = tr("Song workspace opened read-only: the song file is damaged (%1).").arg(first);
    QString text = tr("The song file is damaged: %1").arg(first);
    if (more > 0) text += tr(" (and %n more)", nullptr, more);
    text += tr(". Nothing is stored into it. You can look at it here (read-only), restore a backup as a new workspace "
               "(File > Restore Backup as New Workspace) or save a recovery copy (Edit > Save Recovery Copy).");
    text += tr(" Without a good backup, File > Salvage Damaged Song makes a new song from the versions that can still be read.");  // MG-5385
    if (damage.damagedNewest) text += tr(" The newest version is damaged; showing version %1.").arg(damage.shownRevision);
    statusBar()->showMessage(status);
    QTimer::singleShot(0, this, [this, status, text] {
        if (auto* hub = findChild<NotificationHub*>()) hub->center().post(mg::shell::statusNotice(text.toStdString()));
        statusBar()->showMessage(status);
    });
}

// MG-5220: a restored song text from which a version was made isn't called a draft. Texts that an earlier opening did not show are
// named with their time: added to what the status bar says once the opening or the change of the branch is through, and one notice.
void MainWindow::showRestoredTexts() {
    if (mgl_) mgl_->setAppliedText(doc_->restoredPlanApplied() ? doc_->draft(QStringLiteral("mgl.source")).value_or(QString()) : QString());
    const QString text = doc_->olderTextsBroughtBack();
    if (text.isEmpty()) return;
    QTimer::singleShot(0, this, [this, text] {
        if (auto* hub = findChild<NotificationHub*>()) hub->center().post(mg::shell::statusNotice(text.toStdString()));
        const QString now = statusBar()->currentMessage();
        statusBar()->showMessage(now.isEmpty() ? text : now + QLatin1Char(' ') + text);
    });
}

// MG-4743: a draft that can't be read stops neither the opening nor the change of the branch. It is named in one warning per
// opening, with the older draft that is shown instead; the status line has a few words about it each time its branch is shown.
void MainWindow::showUnreadableDrafts(bool opening) {
    if (opening) {
        warnedDrafts_.clear();
        warnedUnchecked_.clear();
        unreadableDraftsOf_.clear();
    }
    if (const QString unchecked = doc_->uncheckedDraftsText(); !unchecked.isEmpty()) {
        const bool first = warnedUnchecked_.insert(doc_->activeBranchId().toStdString()).second;
        QTimer::singleShot(0, this, [this, unchecked, first] {
            if (auto* hub = findChild<NotificationHub*>(); hub && first) {
                auto notice = mg::shell::statusNotice(unchecked.toStdString());
                notice.severity = mg::shell::Severity::Warning;
                hub->center().post(std::move(notice));
            }
            addToStatus(QString::fromStdString(ws::uncheckedDraftsStatus()));
        });
    }
    const auto drafts = doc_->unreadableDrafts();
    const QString shown = doc_->activeBranchId();
    // MG-1638: a warning only about the branch in front goes with it and comes back with it, until the person dismisses it.
    std::vector<ws::UnreadableDraftNote> fresh;
    if (auto left = unreadableDraftsOf_.extract(shown)) fresh = std::move(left.mapped());
    if (drafts.empty() && fresh.empty()) return;
    for (const auto& d : drafts)
        if (!warnedDrafts_.count(d.record.id.str())) fresh.push_back(d);
    const bool ownOnly = std::all_of(fresh.begin(), fresh.end(), [&](const auto& d) { return d.record.branch.str() == shown.toStdString(); });
    for (std::size_t i = 0; i < fresh.size() && i < ws::kUnreadableDraftsNamed; ++i) warnedDrafts_.insert(fresh[i].record.id.str());
    const QString warning = fresh.empty() ? QString() : doc_->unreadableDraftsText(fresh);
    const QString words = QString::fromStdString(ws::unreadableDraftsStatus(drafts));
    QTimer::singleShot(0, this, [this, warning, words, fresh, ownOnly, shown] {
        auto* hub = findChild<NotificationHub*>();
        if (hub && ownOnly && !warning.isEmpty()) {
            if (doc_->activeBranchId() != shown) {  // left meanwhile
                unreadableDraftsOf_[shown] = fresh;
                return;
            }
            unreadableDraft_ = fresh;
            mg::shell::Notice n;
            n.key = kUnreadableDraftNotice;
            n.severity = mg::shell::Severity::Warning;
            n.source = mg::shell::NoticeSource::Save;
            n.title = tr("Saved draft not restored").toStdString();
            n.happened = warning.toStdString();
            (void)hub->center().replace(std::move(n));
        } else if (hub && !warning.isEmpty()) {
            auto notice = mg::shell::statusNotice(warning.toStdString());
            notice.severity = mg::shell::Severity::Warning;
            hub->center().post(std::move(notice));
        }
        if (!words.isEmpty()) addToStatus(words);
    });
}

// MG-4049: a song that was not opened (an old song that is also damaged, for example) says why where it stays visible:
// the status bar again once the window is built (the shell's page line would replace it) and one notice.
void MainWindow::announceOpenRefused(const QString& status) {
    QTimer::singleShot(0, this, [this, status] {
        if (auto* hub = findChild<NotificationHub*>()) hub->center().post(mg::shell::statusNotice(status.toStdString()));
        statusBar()->showMessage(status);
    });
}

// MG-1638: a saved song text that is not the accepted song is said once, in the notice area; a window without one adds the
// sentence to its status line. A notice of an earlier branch ends here.
void MainWindow::announceReopenedDraft(bool typedTextStays) {
    QTimer::singleShot(0, this, [this, typedTextStays] {
        endReopenedDraftNotice();
        auto* hub = findChild<NotificationHub*>();
        const auto* draft = doc_->reopenedDraft();
        if (!draft || draft->state == ws::DraftReopenState::None) return;
        // MG-4743 (showUnreadableDrafts) has named a draft that can't be read, and a look at the drafts that failed.
        if (draft->state == ws::DraftReopenState::Unreadable && (!draft->unchecked || !doc_->uncheckedDraftsText().isEmpty())) return;
        std::string sentence = draft->sentence;
        if (typedTextStays && draft->state != ws::DraftReopenState::Unreadable)
            sentence = tr("This branch has an unsaved song-text draft. The editor keeps the text you typed instead, because nothing is "
                          "stored in a song that is open read-only.").toStdString() + draft->songHeard;
        if (!hub) {
            const QString now = statusBar()->currentMessage(), said = QString::fromStdString(sentence);
            statusBar()->showMessage(now.isEmpty() ? said : now + QLatin1Char(' ') + said);
            return;
        }
        if (draft->state == ws::DraftReopenState::Unreadable) {
            auto notice = mg::shell::statusNotice(sentence);
            notice.severity = mg::shell::Severity::Warning;
            hub->center().post(std::move(notice));
            return;
        }
        mg::shell::Notice n;
        n.key = kReopenedDraftNotice;
        n.severity = draft->state == ws::DraftReopenState::Compiles ? mg::shell::Severity::Info : mg::shell::Severity::Warning;
        n.source = mg::shell::NoticeSource::Save;
        n.title = tr("Unsaved song text").toStdString();
        n.happened = sentence;
        draftNotice_ = true;
        (void)hub->center().replace(std::move(n));
    });
}

// The notice names the version that was shown; with a newer one it is no longer true. An unreadable draft stays named.
void MainWindow::endReopenedDraftNotice() {
    if (!draftNotice_) return;
    const auto* draft = doc_->reopenedDraft();
    if (draft && (draft->state == ws::DraftReopenState::Compiles || draft->state == ws::DraftReopenState::Broken)) return;
    draftNotice_ = false;
    if (auto* hub = findChild<NotificationHub*>()) (void)hub->center().resolve(kReopenedDraftNotice);
}

void MainWindow::leaveUnreadableDraft(const QString& branchId) {
    auto* hub = findChild<NotificationHub*>();
    if (hub && hub->center().resolve(kUnreadableDraftNotice)) unreadableDraftsOf_[branchId] = unreadableDraft_;
}

int MainWindow::startProviderComposeJob(const QString& name, std::function<Result<Composition>(JobContext)> fn, FallbackLines fallbacks, PadBassRepairs repairs) {
    const int id = startComposeJob(name, std::move(fn), std::move(fallbacks), std::move(repairs));
    if (id < 0) return id;
    providerJobs_.insert(id);
    connect(jobs_, &JobManager::jobFinished, this, [this, id](int jid, const QString&) {
        if (jid != id) return;
        providerJobs_.erase(id);
        emit providerJobsChanged();
    });
    emit providerJobsChanged();
    return id;
}

// ---- MG-1544 pad and bass guard ----
std::optional<bool> MainWindow::padBassGuardSetting() const {
    std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
    const QVariant v = s->value(QStringLiteral("generate/padBassGuard"));
    return v.isValid() ? std::optional<bool>(v.toBool()) : std::nullopt;
}

void MainWindow::setPadBassGuard(bool on) {
    std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
    s->setValue(QStringLiteral("generate/padBassGuard"), on);
    doc_->setGuardNewSongs(on);
    doc_->setPadBassGuard(on);  // off after on: said, so a song that stored the guard is made without it next time
    statusBar()->showMessage(on ? tr("Pad and bass guard on: stuck pad and bass lines are repaired in new music, and each repair is named.")
                                : tr("Pad and bass guard off."));
}

// The guard for a whole new song, added to the request of every compose route (offline, Claude, local model).
gen::ComposeRequest MainWindow::withPadBassGuard(gen::ComposeRequest req, bool guard) {
    req.guardPadBass = guard;
    return req;
}

// ---- MG-548 memory budget ----
// Caps from settings (megabytes); invalid values keep the defaults and say so. The history notice and render refusals
// are reported once each as a plain status message (and kept in memoryNotices()).
void MainWindow::applyMemoryBudget() {
    std::unique_ptr<QSettings> s = qt::openUserSettings(settingsPath());
    MemoryBudget budget;
    const QVariant u = s->value(QStringLiteral("memory/undoHistoryMb"));
    const QVariant r = s->value(QStringLiteral("memory/renderCacheMb"));
    if (u.isValid() || r.isValid()) {
        bool okU = true, okR = true;
        const qlonglong um = u.isValid() ? u.toLongLong(&okU) : qlonglong(kDefaultUndoHistoryBytes / kMiB);
        const qlonglong rm = r.isValid() ? r.toLongLong(&okR) : qlonglong(kDefaultRenderCacheBytes / kMiB);
        auto b = okU && okR ? memoryBudgetFromMegabytes(um, rm) : Result<MemoryBudget>::fail("memory.options", "not a number");
        if (b.ok()) {
            budget = b.value();
        } else {
            postMemoryNotice(tr("The memory limits in the settings are not valid (16 MB to 64 GB); the defaults are used: undo history "
                                "%1 MB, rendered audio %2 MB.")
                                 .arg(kDefaultUndoHistoryBytes / kMiB)
                                 .arg(kDefaultRenderCacheBytes / kMiB));
        }
    }
    (void)doc_->setMemoryBudget(budget);
    transport_->renderCache()->setMaxBytes(static_cast<std::size_t>(budget.renderCacheBytes));
    renderRefused_ = transport_->renderCache()->stats().refused;
    connect(transport_, &qt::TransportService::stateChanged, this, [this] {
        const auto refused = transport_->renderCache()->stats().refused;
        if (refused > renderRefused_)
            postMemoryNotice(tr("Rendered audio is not kept: it is larger than the %1 MB memory limit, so playing it again renders it again.")
                                 .arg(doc_->memoryBudget().renderCacheBytes / kMiB));
        renderRefused_ = refused;
    });
    connect(doc_, &StudioDocument::changed, this, [this] {
        const QString n = doc_->memoryNotice();
        if (!n.isEmpty() && n != lastHistoryNotice_) {
            lastHistoryNotice_ = n;
            postMemoryNotice(n);
        }
    });
}

void MainWindow::postMemoryNotice(const QString& text) {
    memoryNotices_ << text;
    statusBar()->showMessage(text, 10000);
}

int MainWindow::providerJobsActive() const {
    int n = 0;
    for (int id : providerJobs_) {
        const QString s = jobs_->state(id);
        if (s == QLatin1String("queued") || s == QLatin1String("running")) ++n;
    }
    return n;
}

int MainWindow::composeAsync(const gen::ComposeRequest& asked) {
    const gen::ComposeRequest req = withPadBassGuard(asked, doc_->newSongGuard());  // MG-1544
    auto lines = std::make_shared<std::vector<std::string>>();
    auto repairs = std::make_shared<std::vector<gen::PadBassRepair>>();
    return startComposeJob(tr("Compose %1").arg(QString::fromStdString(req.preset)), [req, lines, repairs](JobContext) -> Result<Composition> {
        gen::ComposeReport report;
        auto c = gen::composeSong(req, &report);
        if (!c) return c;
        *lines = shell::fallbackNoticeLines(report);  // MG-1696
        *repairs = report.padBassRepairs;  // MG-1544
        Composition out = c.value();
        out.metadata["request"] = exporter::requestToJson(req).dump();  // like `midigenesis generate --project`
        return out;
    }, lines, repairs);
}

void MainWindow::configureWizard(CompositionWizard& w) const {
    w.showPrivateLine([doc = doc_] { return doc->presentPrivateMarks(); });
    if (models_->providerSettings().provider == qt::ProviderChoice::Claude) {  // MG-172
        w.setPlannerName(tr("Plan with Claude"));  // MG-1318: composeFromWizard asks Claude then
        const QString why = models_->providerGateReason();
        w.setLocalLlmAvailable(why.isEmpty(), why.isEmpty() ? tr("Claude (asks for consent before sending)") : tr("Disabled: %1.").arg(why));
        return;
    }
    auto cfg = models_->approvedLlm();
    w.setLocalLlmAvailable(cfg.has_value(), cfg ? cfg->baseUrl : tr("Disabled: %1.").arg(models_->llmGateReason()));
}

int MainWindow::composeFromWizard(const CompositionWizard& w) {
    if (!w.planWithLlm()) return composeAsync(w.request());
    QString title = w.promptText().left(60);
    if (title.isEmpty()) title = QStringLiteral("Untitled");
    const bool drums = w.drumsFollowPartsCheck()->isChecked();
    return models_->providerSettings().provider == qt::ProviderChoice::Claude ? composeWithProvider(w.promptText(), w.seed(), title, drums)
                                                                             : composeWithLocalLlm(w.promptText(), w.seed(), title, drums);
}

namespace {
// ---- MG-4280: Generate > Compose keeps the person's limits and enters its requests in the song's cost record ----
// What applySpendSafety prepared on the window's thread, for the chain that the job builds.
void takeSpendSafety(qt::ProviderChainOptions& o, const qt::ProviderChainOptions& prepared) {
    o.budget = prepared.budget;
    o.spendCount = prepared.spendCount;
    o.persistentBudget = prepared.persistentBudget;
    o.prices = prepared.prices;
    o.unpricedApproved = prepared.unpricedApproved;  // RP-179 C12-R1: no silent send to an unpriced billable model
    o.songReadOnlyNow = prepared.songReadOnlyNow;    // MG-4650 (finding 12)
}

static_assert(std::string_view(qt::kPersistencePausedCode) == ai::kSavePausedCode, "MG-4707: the save pause has one code");

// MG-4883: what the person reads when a lock, a failing save (MG-4707) or a private mark stopped a plan's request. `sent`: the requests that left before it.
Error noPlan(const Error& why, int sent) {
    if (!ai::endsPlanWithoutFallback(why.code)) return why;
    const std::string head = sent > 0 ? "the AI's answer could not be used, and it was not asked again: " : "nothing was sent: ";
    if (why.code == ai::kComposeLockedCode) return {why.code, head + why.message + "."};
    const std::string notSent = "Not sent: ";  // MG-4338, MG-4707: a whole sentence of its own, which starts with this
    const std::string said = head + (why.message.rfind(notSent, 0) == 0 ? why.message.substr(notSent.size()) : why.message);
    if (why.code == ai::kSavePausedCode) return {why.code, said + " No song was made in its place."};  // owner wording, draft
    return {why.code, said};
}

// MG-4353: names the provider of a job while it is asked, so that a withdrawal of `consent` stops it. `list`: MainWindow's.
template <class List>
class AskedNow {
public:
    AskedNow(std::shared_ptr<List> list, ai::ModelProvider& provider, const QString& consent) : list_(std::move(list)), provider_(&provider) {
        std::lock_guard<std::mutex> l(list_->m);
        list_->providers[provider_] = consent;
    }
    ~AskedNow() {
        std::lock_guard<std::mutex> l(list_->m);
        list_->providers.erase(provider_);
    }
    AskedNow(const AskedNow&) = delete;
    AskedNow& operator=(const AskedNow&) = delete;

private:
    std::shared_ptr<List> list_;
    ai::ModelProvider* provider_;
};

// One plan at a time per way: a second job waits instead of being refused for what the first one holds. False: cancelled while waiting.
bool waitForTurn(std::unique_lock<std::timed_mutex>& turn, const JobContext& ctx) {
    while (!turn.try_lock_for(std::chrono::milliseconds(50)))
        if (ctx.cancel->load()) return false;
    return !ctx.cancel->load();
}

// A plan that a limit or the song's record stopped: the note says what stopped it and how many requests really left.
// Every other note stays as it is. `record`: MG-5309, the cost record of a song without a song folder says itself why it refused.
void noteBudgetStop(ai::FallbackReport& rep, const ai::BudgetLedger& used, const std::string& lostLimits, const ComposeRecord* record = nullptr) {
    const auto& all = used.attempts();
    if (rep.usedProvider || all.empty()) return;
    const std::string code = all.back().failureCode;
    if (code == ai::kLimitsUnconfirmedCode) {  // MG-4379: names the lost limits and the way to confirm them
        rep.note = "provider request stopped (" + code + "): " + ai::limitsUnconfirmedText(lostLimits) + "; algorithmic fallback";
        return;
    }
    if (all.back().sent || code.rfind("budget.", 0) != 0 || code == "budget.cancelled") return;
    const auto sent = std::count_if(all.begin(), all.end(), [](const ai::AttemptRecord& a) { return a.sent; });
    std::string why;
    const char* then = "; ";
    if (code.rfind("budget.persistent", 0) == 0 && record) {
        why = record->lastRefusal();
        if (why.ends_with('.')) then = " ";
    }
    else if (code.rfind("budget.persistent", 0) == 0) why = "it could not be entered in the song's cost record";
    else if (code == ai::kPriceMissingCode) why = "the model has no price in the Provider studio (Cost and budget)";
    else why = all.back().limitText;  // MG-4735: which limit, its value, what is used and where it is set
    rep.note = "provider request stopped (" + code + "): " + why + then + std::to_string(sent) + " request(s) were sent for this plan, " +
               (sent > 0 ? "nothing more was sent" : "nothing was sent") + "; algorithmic fallback";
}
}  // namespace

std::string MainWindow::composeLock() const {
    ws::SendReach reach;
    reach.wholeSong = true;
    return ws::lockInTheWayOfSend(doc_->comp(), reach);
}

// When another song or branch is open by then, the composed song is kept for its own (MG-4843), so these locks say nothing. A changed
// version is still the same song: an edit, an Undo or the lock itself makes one.
std::function<Status()> MainWindow::composeLockCheck() const {
    return [this, gone = gone_, was = composePlace()] {
        return inWindowThread<Status>(gone, [this, was]() -> Status {
            const ComposePlace now = composePlace();
            if (now.song != was.song || now.folder != was.folder || now.branch != was.branch) return okStatus();
            const std::string lock = composeLock();
            return lock.empty() ? okStatus() : Status::fail(ai::kComposeLockedCode, lock);
        }, Status::fail(ai::kComposeLockedCode, "the window was closed"));
    };
}

int MainWindow::composeWithProvider(const QString& prompt, std::uint64_t seed, const QString& title, bool drumsFollowParts) {
    const auto ps = models_->providerSettings();
    const QString why = models_->providerGateReason();
    if (ps.provider == qt::ProviderChoice::LocalCompatible && why.isEmpty()) return composeWithLocalLlm(prompt, seed, title, drumsFollowParts);
    if (ps.provider != qt::ProviderChoice::Claude || !why.isEmpty()) {  // gate: no job, no network object
        statusBar()->showMessage(tr("Model planning unavailable: %1").arg(why));
        return -1;
    }
    // MG-4707 FR-001: nothing paid starts while the open song cannot be saved (before consent and any request).
    if (const auto paused = doc_->paidWorkPause()) {
        statusBar()->showMessage(*paused);
        return -1;
    }
    // MG-4338: with a private mark in the open song nothing is asked, built or sent.
    const auto content = ai::SongContent::askedIn(doc_->privateMarksSource());
    auto no = ai::privateRefusal(content);
    if (!no) no = ai::privateTextRefusal({prompt.toStdString()});
    if (no) {
        statusBar()->showMessage(QString::fromStdString(no->message));
        return -1;
    }
    if (const QString busy = composeRefusal(); !busy.isEmpty()) {  // MG-4499: before anything is asked or sent
        statusBar()->showMessage(busy);
        return -1;
    }
    if (const std::string lock = composeLock(); !lock.empty()) {  // MG-4883: the song could not go in, so no plan is asked for
        statusBar()->showMessage(tr("Not sent: %1.").arg(QString::fromStdString(lock)));
        return -1;
    }
    if (!canKeepPlans(plansFolder())) {  // MG-4802: a paid answer needs a place first
        statusBar()->showMessage(tr("Not sent: the AI's plan could not be kept on this computer (%1 cannot be written).").arg(QDir::toNativeSeparators(plansFolder())));
        return -1;
    }
    // MG-5309: without a song folder the request is entered in a record of its own; it must be usable before anything is asked.
    const auto record = doc_->attached() ? nullptr : composeRecord_;
    if (record)
        if (const Status ready = record->ready(); !ready) {
            statusBar()->showMessage(QString::fromStdString(ready.error().message));
            return -1;
        }
    // MG-171: affirmative consent for this destination and model before anything is constructed or sent.
    qt::ConsentRequest request = qt::consentRequestFor(ps);
    // MG-2528: this job's own parts first, from the request the job will send.
    auto planned = ai::structuredPlanRequest(prompt.toStdString(), ps.limits.maxOutputTokens, true);
    if (!ps.claudeEffort.isEmpty() && qt::validateEffort(ps.claudeEffort).ok()) planned.reasoning = ps.claudeEffort.toStdString();
    request.outboundFields.prepend(tr("This job sends: %1. If the answer cannot be used, one more request sends it back with the reason.")
                                       .arg(QString::fromStdString(ai::outboundSummaryText(ai::outboundSummary(planned)))));
    if (!ensureConsent(request)) {
        statusBar()->showMessage(tr("Not sent: network use was not allowed."));
        return -1;
    }
    // The job's consent check fails after any revocation (epoch) or once the consented per-session request limit
    // is used up; the adapter then refuses with consent_required and sends nothing more.
    const int limit = ps.limits.maxRequestsPerSession;
    qt::ConsentCheck check = [stands = consentOfJob(request), n = providerRequests_, limit] {
        if (!stands()) return false;
        return limit <= 0 || n->fetch_add(1) < limit;
    };
    auto cfg = models_->claudeConfig(std::move(check));
    if (!cfg) return -1;
    const std::string p = prompt.toStdString(), t = title.toStdString();
    // Key-file amendment: failover only for unusable keys (401/403), never for usage limits; notices (e-mails, never
    // keys) are shown in the Models panel and the status bar, not stored in the composition.
    QPointer<MainWindow> self(this);
    ai::AccountFailoverProvider::NoticeSink sink = [self](const ai::AccountNotice& n) {
        QMetaObject::invokeMethod(qApp, [self, n] {
            if (!self) return;
            self->models_->showAccountNotice(n);
            self->statusBar()->showMessage(QString::fromStdString(n.text));
        }, Qt::QueuedConnection);
    };
    qt::ProviderChainOptions pricing;
    pricing.claude = *cfg;
    applySpendSafety(pricing, kComposeRole);  // MG-4280
    auto lines = std::make_shared<std::vector<std::string>>();
    auto repairs = std::make_shared<std::vector<gen::PadBassRepair>>();
    return startProviderComposeJob(tr("Plan with Claude and compose"), [c = *cfg, p, t, seed, drumsFollowParts, pricing, record, content, pool = models_->accountPool(), sink, lines, repairs, turns = composeClaudeTurn_, locks = composeLockCheck(), guard = doc_->newSongGuard(),
                                                                 factory = providerFactory_, settingsFile = opt_.settingsFile, asked = askedByJobs_, consent = qt::consentKey(request)](JobContext ctx) -> Result<Composition> {
        qt::ClaudeConfig jc = c;
        jc.cancelRequested = [flag = ctx.cancel] { return flag->load(); };  // MG-175: cancelling the job stops the request
        std::unique_lock<std::timed_mutex> turn(*turns, std::defer_lock);
        if (!waitForTurn(turn, ctx)) return Error{"compose.cancelled", "cancelled before the plan was asked for; nothing was sent"};
        // MG-4707 FR-001: asked again once the job has its turn, directly before the plan request.
        if (const auto paused = qt::paidWorkPause()) return noPlan(Error{ai::kSavePausedCode, *paused}, 0);
        // MG-482: shared pipeline. Built on the job thread, so consent is the embedded epoch/limit check (not the
        // GUI-thread store); no automatic retries.
        // MG-4036 send-rights: no-opened-song: compose with Claude plans a new song from the typed prompt.
        qt::ProviderChainOptions o;
        o.liveNetwork = qt::perUserNetworkSettingsSource(settingsFile);  // MG-4227: each request is judged against the person's current network settings (MG-2335)
        o.entry = qt::ProviderEntryPoint::StudioComposeClaude;
        o.claude = jc;
        o.accounts = pool;
        o.accountNotices = sink;
        takeSpendSafety(o, pricing);
        auto built = factory->build(std::move(o));
        if (!built) return built.error();
        qt::ProviderChain& provider = *built.value();
        ai::FallbackReport rep;
        // MG-173: schema-constrained plan, validated against the schema and then semantically; offline fallback only.
        ai::StructuredOptions planOptions;
        planOptions.received = ctx.received;  // MG-4802: on disk before it is checked
        planOptions.content = content;
        // MG-4707: saving is asked about first, then the locks (MG-4883), right before every request of the plan (the repair too).
        provider.stateLastCheck([locks]() -> Status {
            if (const auto paused = qt::paidWorkPause()) return Status::fail(qt::kPersistencePausedCode, *paused);
            return locks();
        });
        auto plan = [&] {
            const AskedNow now(asked, provider, consent);
            return ai::planWithStructuredFallback(&provider, p, seed, &rep, planOptions);
        }();
        noteBudgetStop(rep, provider.budgetLedger(), pricing.budget ? pricing.budget->unconfirmed : std::string(), record.get());
        turn.unlock();
        if (!plan) return noPlan(plan.error(), rep.retries.sent);
        ctx.progress->store(40);
        auto req = withPadBassGuard(ai::requestFromPlan(plan.value(), seed), guard);
        req.drumsFollowParts = drumsFollowParts;  // MG-3830: after planning, so nothing sent changes
        if (!t.empty()) req.title = t;
        if (req.title.empty()) req.title = "Untitled";
        gen::ComposeReport report;
        auto comp = gen::composeSong(req, &report);
        if (!comp) return comp;
        *lines = shell::fallbackNoticeLines(report);  // MG-1696
        *repairs = report.padBassRepairs;  // MG-1544
        Composition out = comp.value();
        out.metadata["request"] = exporter::requestToJson(req).dump();
        // Provider output is nondeterministic and labelled as such; a fallback is labelled algorithmic.
        out.metadata["planProvenance"] = rep.usedProvider ? plan.value().provenance : std::string("algorithmic");
        out.metadata["planNote"] = rep.note;
        return out;
    }, lines, repairs);
}

// The consent check of one job or one connection, safe in every thread: it ends with any withdrawal in this window, and with one
// that another program made (MG-4365).
qt::ConsentCheck MainWindow::consentOfJob(const qt::ConsentRequest& request) const {
    return [e = consentEpoch_, epoch = consentEpoch_->load(), stands = consent_->standaloneCheck(request)] { return e->load() == epoch && stands(); };
}

bool MainWindow::ensureConsent(const qt::ConsentRequest& request, bool needed) {
    return confirmRecipient(*consent_, request, needed, tr("planning a song"), consentPrompter_, this) != qt::ConsentScope::None;
}

qt::ConsentRequest MainWindow::localConsentRequest(const qt::LlmEndpointConfig& cfg) const {
    qt::ProviderSettings ps = models_->providerSettings();
    ps.provider = qt::ProviderChoice::LocalCompatible;
    ps.localEndpoint = cfg.baseUrl;
    ps.localModel = cfg.model;
    return qt::consentRequestFor(ps);
}

int MainWindow::composeWithLocalLlm(const QString& prompt, std::uint64_t seed, const QString& title, bool drumsFollowParts) {
    auto cfg = models_->approvedLlm();
    if (!cfg) {  // gate: nothing is constructed and no network object exists
        statusBar()->showMessage(tr("Local LLM planning unavailable: %1").arg(models_->llmGateReason()));
        return -1;
    }
    const auto content = ai::SongContent::askedIn(doc_->privateMarksSource());  // MG-4338, as for Claude
    auto no = ai::privateRefusal(content);
    if (!no) no = ai::privateTextRefusal({prompt.toStdString()});
    if (no) {
        statusBar()->showMessage(QString::fromStdString(no->message));
        return -1;
    }
    if (const QString why = composeRefusal(); !why.isEmpty()) {  // MG-4499: before anything is asked or sent
        statusBar()->showMessage(why);
        return -1;
    }
    if (const std::string lock = composeLock(); !lock.empty()) {  // MG-4883: the song could not go in, so no plan is asked for
        statusBar()->showMessage(tr("Not sent: %1.").arg(QString::fromStdString(lock)));
        return -1;
    }
    // MG-486: under the explicit "require" loopback policy the local server is treated like a remote one: ask first,
    // then the job's embedded check fails after any revocation (epoch). The default policy keeps MG-171's exemption.
    // MG-1291: without required consent it is still shown when the last request of this window went to another recipient.
    const bool consentNeeded = ai::consentRequired(ai::ProviderKind::LocalCompatible, !qt::endpointIsLoopback(cfg->baseUrl), cfg->consentPolicy);
    if (!ensureConsent(localConsentRequest(*cfg), consentNeeded)) {
        statusBar()->showMessage(tr("Not sent: use of the model server was not allowed."));
        return -1;
    }
    if (consentNeeded) {
        cfg->consent = consentOfJob(localConsentRequest(*cfg));
    }
    const std::string p = prompt.toStdString(), t = title.toStdString();
    qt::ProviderChainOptions pricing;
    pricing.local = *cfg;  // MG-4650 (FR-007): the song's rows name the local model's profile id, as Claude's do
    applySpendSafety(pricing, kComposeRole);  // MG-4280
    auto lines = std::make_shared<std::vector<std::string>>();
    auto repairs = std::make_shared<std::vector<gen::PadBassRepair>>();
    return startProviderComposeJob(tr("Plan with local LLM and compose"), [c = *cfg, p, t, seed, drumsFollowParts, pricing, content, lines, repairs, turns = composeLocalTurn_, locks = composeLockCheck(), guard = doc_->newSongGuard(), factory = providerFactory_, settingsFile = opt_.settingsFile, asked = askedByJobs_,
                                                                      consent = consentNeeded ? qt::consentKey(localConsentRequest(*cfg)) : QString()](JobContext ctx) -> Result<Composition> {
        // MG-4036 send-rights: no-opened-song: compose with the local model plans a new song from the typed prompt.
        qt::ProviderChainOptions o;  // MG-482: shared pipeline (MG-486: consent per the explicit loopback policy)
        o.liveNetwork = qt::perUserNetworkSettingsSource(settingsFile);  // MG-4227: each request is judged against the person's current network settings (MG-2335)
        o.entry = qt::ProviderEntryPoint::StudioComposeLocal;
        o.local = c;
        takeSpendSafety(o, pricing);
        std::unique_lock<std::timed_mutex> turn(*turns, std::defer_lock);
        if (!waitForTurn(turn, ctx)) return Error{"compose.cancelled", "cancelled before the plan was asked for; nothing was sent"};
        auto built = factory->build(std::move(o));
        if (!built) return built.error();
        qt::ProviderChain& provider = *built.value();
        ai::FallbackReport rep;
        provider.stateContent(content);
        // MG-4707: saving is asked about first, then the locks (MG-4883), right before every request of the plan (the repair too).
        provider.stateLastCheck([locks]() -> Status {
            if (const auto paused = qt::paidWorkPause()) return Status::fail(qt::kPersistencePausedCode, *paused);
            return locks();
        });
        auto plan = [&] {
            const AskedNow now(asked, provider, consent);  // without a consent no withdrawal names it
            return ai::planWithFallback(&provider, p, 2, seed, &rep);
        }();
        noteBudgetStop(rep, provider.budgetLedger(), pricing.budget ? pricing.budget->unconfirmed : std::string());
        turn.unlock();
        if (!plan) return noPlan(plan.error(), rep.retries.sent);
        ctx.progress->store(40);
        auto req = withPadBassGuard(ai::requestFromPlan(plan.value(), seed), guard);
        req.drumsFollowParts = drumsFollowParts;  // MG-3830: after planning, so nothing sent changes
        if (!t.empty()) req.title = t;
        if (req.title.empty()) req.title = "Untitled";
        gen::ComposeReport report;
        auto comp = gen::composeSong(req, &report);
        if (!comp) return comp;
        *lines = shell::fallbackNoticeLines(report);  // MG-1696
        *repairs = report.padBassRepairs;  // MG-1544
        Composition out = comp.value();
        out.metadata["request"] = exporter::requestToJson(req).dump();
        // Provenance label: an LLM plan is never presented as algorithmic output and vice versa.
        out.metadata["planProvenance"] = rep.usedProvider ? (plan.value().provenance.empty() ? "llm:" + provider.name() : plan.value().provenance) : std::string("algorithmic");
        out.metadata["planNote"] = rep.note;
        return out;
    }, lines, repairs);
}

Status MainWindow::makeVariations(std::uint64_t seed) {
    const Composition& base = doc_->comp();
    std::vector<evo::Candidate> cands;
    QStringList skipped;
    auto preset = base.metadata.find("preset");
    auto prof = analysis::weightProfileFor(preset == base.metadata.end() ? "progressive_trance" : preset->second);
    std::uint64_t s = seed;
    for (const auto& v : exporter::defaultVariations()) {
        auto r = exporter::makeVariation(base, v, s);
        if (!r) { skipped << QString::fromStdString(v.name + ": " + r.error().message); ++s; continue; }
        evo::Candidate k;
        k.id = v.name;
        k.seed = s++;
        k.comp = r.value();
        k.comp.metadata.erase("request");  // a variation is not reproducible from the original request alone
        k.comp.metadata["lineage"] = "variation " + v.name + " (" + roleName(v.role) + " via " + v.strategy + ", seed " + std::to_string(k.seed) + ")";
        k.score = prof ? analysis::compositeScore(analysis::computeMetrics(k.comp), prof.value()).score : 0.0;
        k.lineage = {"current document", "regenerate " + roleName(v.role) + " with " + v.strategy};
        cands.push_back(std::move(k));
    }
    const auto n = cands.size();
    variations_->setCandidates(std::move(cands));
    if (n == 0) return Status::fail("ui.no_variations", "no variations possible: " + skipped.join("; ").toStdString());
    if (auto* dockV = findChild<QDockWidget*>("dockVariations")) { dockV->show(); dockV->raise(); }
    statusBar()->showMessage(tr("%1 variations ready in the Variations panel%2").arg(n).arg(skipped.isEmpty() ? QString() : tr(" (skipped: %1)").arg(skipped.join("; "))));
    return okStatus();
}

void MainWindow::indexInLibrary(const QString& path, const QString& status) {
    if (!libraryPanel_ || !library_) return;
    const Composition& c = doc_->comp();
    qt::LibraryEntry e;
    e.title = QString::fromStdString(c.title.empty() ? std::string("Untitled") : c.title);
    auto preset = c.metadata.find("preset");
    if (preset != c.metadata.end()) e.preset = QString::fromStdString(preset->second);
    if (auto req = doc_->composeRequest()) { e.seed = static_cast<qint64>(req->seed); if (e.preset.isEmpty()) e.preset = QString::fromStdString(req->preset); }
    auto prof = analysis::weightProfileFor(e.preset.isEmpty() ? "progressive_trance" : e.preset.toStdString());
    if (prof && !c.tracks.empty()) e.score = analysis::compositeScore(analysis::computeMetrics(c), prof.value()).score;
    e.path = path;
    e.status = status;
    auto r = library_->upsertByPath(e);
    if (!r) statusBar()->showMessage(tr("Library not updated: %1").arg(QString::fromStdString(r.error().message)));
    libraryPanel_->refresh();
}

QString MainWindow::askSavePath() {
    if (savePathProvider_) return savePathProvider_();
    return QFileDialog::getSaveFileName(this, tr("Save project"), QString(), tr("MidiGenesis projects (*.mgproj)"));
}

bool MainWindow::saveCommand() {
    if (doc_->attached()) {  // MG-539: every change is already a version; Save stores pending edits now
        if (doc_->workspaceReadOnly()) {
            statusBar()->showMessage(tr("Not saved: this song is open read-only."));
            return false;
        }
        QString error;
        if (doc_->hasPendingEdits() && !doc_->flushAutosave(&error)) {
            statusBar()->showMessage(tr("Save failed: %1").arg(error));
            return false;
        }
        statusBar()->showMessage(
            tr("Saved: every change is stored as a version in the song workspace (revision %1).").arg(doc_->committedRevisionToken()));
        return true;
    }
    return saveSongAskedAbout(doc_->revisionToken()).ok();
}

Status MainWindow::saveSongAskedAbout(const QString& asked) {
    // The program goes on while the file is chosen, so a Compose job may put its song here; that one is not saved under a
    // name meant for the song before it.
    const QString file = doc_->path().isEmpty() ? askSavePath() : doc_->path();
    const bool songChanged = doc_->revisionToken() != asked;
    if (!songChanged && !file.isEmpty()) return saveProjectAs(file);
    const QString why = songChanged ? tr("Not saved: the song changed while you chose the file.") : tr("Not saved: no file was chosen.");
    statusBar()->showMessage(why);
    return Status::fail(songChanged ? "save.song_changed" : "save.no_file", why.toStdString());
}

int MainWindow::askAboutShownSong(const std::function<int()>& question, QString& asked) {
    for (;;) {
        asked = doc_->revisionToken();
        const int answer = question();
        if (answer != 0 && answer != 1) return 2;
        if (doc_->revisionToken() == asked) return answer;
    }
}

QString MainWindow::notSavedText(const Error& why, const QString& then) const {
    QString reason = QString::fromStdString(why.message);
    if (!reason.startsWith(tr("Not saved"))) reason = tr("Not saved: %1").arg(reason);
    if (!reason.endsWith(QLatin1Char('.'))) reason += QLatin1Char('.');
    return reason + QLatin1Char(' ') + then;
}

Status MainWindow::saveProjectAs(const QString& path) {
    auto st = doc_->save(path);
    QString said = st ? tr("Saved %1").arg(path) : QString::fromStdString(st.error().message);
    if (const QString left = st ? doc_->rescueNoteText() : QString(); !left.isEmpty()) said += QStringLiteral(". ") + left;  // MG-1624
    statusBar()->showMessage(said);
    if (st) indexInLibrary(QDir::cleanPath(path), "saved");
    return st;
}

void MainWindow::showExportFailure(const Error& e, const QString& parentDir, const QString& name, bool putBack) {
    mg::shell::RecoveryFacts facts;
    if (e.code == "production.no_parent" || e.code == "bundle.no_parent") facts.name = parentDir.toStdString();
    if (e.code == "production.exists" || e.code == "bundle.exists" || e.code == "bundle.cancelled" || e.code == "bundle.other_files") facts.name = exporter::safeFileName(name.toStdString());
    if (e.code == "bundle.other_files") facts.otherFiles = exporter::otherFilesInBundle(parentDir.toStdString(), name.toStdString());
    // MG-1041: the folders the person has to choose between are in the message itself.
    if (e.code == "bundle.interrupted") facts.name = exporter::keptBundleCopies(parentDir.toStdString(), name.toStdString());
    facts.putBack = putBack;
    facts.notABundle = e.code == "bundle.exists" && exporter::existingBundle(parentDir.toStdString(), name.toStdString()) == exporter::ExistingBundle::Other;
    QString text = QString::fromStdString(mg::shell::recoveryText(mg::shell::recoveryMessage(e.code, facts)));
    if (putBack && e.code != "bundle.cancelled") text += QLatin1Char(' ') + tr("A copy left by an earlier export was put back.");
    const QString detail = QStringLiteral("%1 (%2: %3)").arg(text, QString::fromStdString(e.code), QString::fromStdString(e.message));
    statusBar()->showMessage(text);
    statusBar()->setToolTip(detail);
    statusBar()->setAccessibleDescription(detail);
    qInfo().noquote() << "Export:" << detail;
}

Status MainWindow::exportBundleTo(const QString& parentDir, const QString& name, const exporter::BundleOptions& bo) {
    ++exportAttempts_;  // MG-1077: one attempt per command
    auto req = doc_->composeRequest();  // recorded so `midigenesis reproduce` can verify studio exports
    exporter::BundleOptions opt = bo;
    if (opt.failAfterFile.empty()) opt.failAfterFile = std::exchange(nextExportFail_, std::string());
    // MG-1041 amendment 001 (FR-013): an old bundle left aside by an interrupted replace goes back before the question.
    // The window waits for another export, so it waits 2 s at most; then bundle.busy asks the person to try again.
    constexpr int kWindowWaitMs = 2000;
    opt.swapWaitMs = std::min(opt.swapWaitMs, kWindowWaitMs);
    bool putBack = false;
    {
        const auto earlier = exporter::recoverInterruptedBundle(parentDir.toStdString(), name.toStdString(), opt.swapWaitMs);
        if (!earlier) { showExportFailure(earlier.error(), parentDir, name); return earlier.error(); }
        putBack = earlier.value().restored;
    }
    // MG-1041 (FR-004): an existing bundle is replaced only after the person agrees (default Cancel); Cancel writes
    // nothing. A caller that already passes replace (bo.replace) has made that choice. Amendment 002: there is no question
    // about a folder that is not a bundle; exportBundle refuses it.
    if (!opt.replace) {
        const QString safe = QString::fromStdString(exporter::safeFileName(name.toStdString()));
        const auto there = exporter::existingBundle(parentDir.toStdString(), name.toStdString());
        // MG-4876: no question about a bundle with other files in it; exportBundle refuses it and names them.
        const bool others = !exporter::otherFilesInBundle(parentDir.toStdString(), name.toStdString()).empty();
        if (!others && (there == exporter::ExistingBundle::Bundle || there == exporter::ExistingBundle::EmptyFolder)) {
            QMessageBox box(QMessageBox::Question, tr("Replace bundle"),
                            (putBack ? tr("A copy left by an earlier export was put back.") + QLatin1Char(' ') : QString()) +
                            (there == exporter::ExistingBundle::Bundle
                                 ? tr("A bundle named %1 already exists in %2. Replace it? Its files, also ones you changed, are removed only after the new bundle is complete.")
                                 : tr("An empty folder named %1 already exists in %2. Replace it with the new bundle?"))
                                .arg(safe, QDir::toNativeSeparators(parentDir)),
                            QMessageBox::NoButton, this);
            auto* replaceButton = box.addButton(tr("Replace"), QMessageBox::AcceptRole);
            auto* cancelButton = box.addButton(QMessageBox::Cancel);
            box.setDefaultButton(cancelButton);
            box.exec();
            if (box.clickedButton() != replaceButton) {
                const Error cancelled{"bundle.cancelled", "export cancelled; the existing bundle was not changed"};
                showExportFailure(cancelled, parentDir, name, putBack);
                return cancelled;
            }
            opt.replace = true;
        }
    }
    opt.originalityScreen = true;  // MG-669: originality_screen.json
    if (opt.screenSources.empty()) {  // MG-3808, MG-4007: references and mode as chosen on the page
        opt.screenSources = evaluation_->originality()->references();
        opt.screenMode = evaluation_->originality()->mode();
    }
    auto backend = instrumentPreview_->backend();  // MG-294: keeps the loaded library alive during the export
    if (!opt.audioBackend && instrumentPreview_->resolution().usingFluidSynth) opt.audioBackend = backend.get();
    if (ws::WorkspaceService* svc = doc_->workspaceService()) {  // MG-3832: the plan and the request that wrote it, while the window still shows that plan
        const auto& md = doc_->comp().metadata;
        const auto shown = md.find(ws::kPlanMirrorKey);
        if (auto head = svc->snapshot(doc_->activeBranch().toStdString()); head.ok() && shown != md.end() && withoutPrivateLine(ws::planViewOf(head->envelope).planText) == shown->second)
            opt.recordedPlan = ws::recordedPlanOf(*svc, head.value());
    }
    auto r = exporter::exportBundle(doc_->comp(), req ? &*req : nullptr, parentDir.toStdString(), name.toStdString(), opt);
    if (!r) { showExportFailure(r.error(), parentDir, name, putBack); return r.error(); }
    statusBar()->setToolTip(QString());
    QString dir = QDir::cleanPath(QDir::fromNativeSeparators(QString::fromStdString(r.value().directory)));
    indexInLibrary(doc_->path().isEmpty() ? dir + "/composition.json" : QDir::cleanPath(doc_->path()), "exported");
    // MusicXML fidelity report (research mismatch item 10): say how much score.musicxml leaves out; the list is in
    // quality_report.json (musicxmlUnsupported).
    const QString fidelity = r.value().musicXmlUnsupported.empty()
                                 ? QString()
                                 : tr("; MusicXML leaves out %n kind(s) of detail, listed in quality_report.json", nullptr,
                                      static_cast<int>(r.value().musicXmlUnsupported.size()));
    // MG-648 (R6-027): every dropped, changed or fixed detail is an item of export_report.json; say how many.
    const QString drops = r.value().dropReport.items.empty()
                              ? QString()
                              : tr("; %n export difference(s) listed in export_report.json", nullptr, static_cast<int>(r.value().dropReport.items.size())) +
                                    [&] {  // MG-1530: MIDI, score and key-name counts apart
                                        const auto sum = exporter::summarizeLosses(r.value().dropReport);
                                        return tr(" (MIDI losses %1, MusicXML losses %2, key name changes %3)").arg(sum.midi).arg(sum.musicxml).arg(sum.keyNames);
                                    }();
    // MG-1041 amendment 001: an earlier interrupted export, or an older copy that was kept (empty for a normal export).
    QString leftovers = putBack ? QStringLiteral("; ") + tr("a copy left by an earlier export was put back and then replaced") : QString();
    for (const auto& n : r.value().notes) leftovers += QStringLiteral("; ") + QString::fromStdString(n);
    if (const int mistakes = static_cast<int>(r.value().notation.size()))  // MG-1529
        leftovers += tr("; %n mistake(s) in the notation of the score, first: ", nullptr, mistakes) + QString::fromStdString(r.value().notation.front().text());
    // MG-1533 (CAP-0178 AC-6): the register check's one line beside the success message (it never blocks the export).
    leftovers += QStringLiteral("; ") + QString::fromStdString(exporter::registerCheck(doc_->comp()).line);
    // MG-4292: each muted part, in the message itself (in the files unless the person left muted parts out).
    for (const auto& line : exporter::mutedPartLines(doc_->comp(), opt.excludeMuted, false)) leftovers += QStringLiteral("; ") + QString::fromStdString(line);
    statusBar()->showMessage(tr("Exported to %1%2%3%4").arg(dir, req ? tr(" (compose request recorded for reproduction)") : tr(" (no compose request: not reproducible)"), fidelity, drops) +
                             leftovers + privateFileLine());
    // MG-1533 (CAP-0178 AC-5): the export report view, one row per item of export_report.json in the same order; the
    // status bar's tool tip and accessible description show it.
    exportReportView_.clear();
    for (const auto& row : exporter::exportReportRows(r.value().dropReport)) exportReportView_ << QString::fromStdString(row);
    statusBar()->setToolTip(exportReportView_.isEmpty() ? QString() : tr("Export report (export_report.json):") + QLatin1Char('\n') + exportReportView_.join(QLatin1Char('\n')));
    statusBar()->setAccessibleDescription(statusBar()->toolTip());
    return okStatus();
}

Status MainWindow::importMidiFileCommand(midi::OpenOptions options) {
    options.keepReleaseVelocity = true;  // MG-3556: the person's import keeps release velocity
    options.roleReading = midi::RoleReading::NamesV2;  // MG-4177: and reads the roles its track names say
    options.keepFileSounds = true;  // MG-4868: and the instruments that other tracks of the file set
    QString path;
    if (importPathProvider_) {
        path = importPathProvider_();
    } else {
        // MG-1602 amendment 002: the file type in the dialog asks for the estimate; the first type (no estimate) is chosen unless the
        // Compose page already asked for it.
        const QStringList types{tr("MIDI files and song texts (*.mid *.midi *.txt)"),
                                tr("MIDI files, with sections and chords estimated from the notes (*.mid *.midi)")};
        QString chosen = types[options.estimate ? 1 : 0];
        path = QFileDialog::getOpenFileName(this, tr("Import MIDI"), QString(), types.join(QStringLiteral(";;")), &chosen);
        options.estimate = chosen == types[1];
    }
    if (path.isEmpty()) {
        statusBar()->showMessage(tr("Import cancelled; the song is unchanged."));
        return Status::fail("import.cancelled", "no file chosen");
    }
    return importMidiFile(path, options, !importPathProvider_ || importPreviewShown_);
}

Status MainWindow::askAboutUnsavedSong(const QString& title) {
    const Status st = askBeforeOtherSong(title, true);
    if (st.ok()) return st;
    if (st.error().code == "doc.open.cancelled" && recordingText().isEmpty())
        statusBar()->showMessage(takeKeptOnTheWay_ ? tr("Nothing was opened.") : tr("Import cancelled; the song is unchanged."));
    return Status::fail("import.cancelled", st.error().message);
}

Status MainWindow::askAboutPrivateParts(const QString& title, const QString& name, Composition& song) {
    if (hasPrivateMarks(song) || !doc_->presentPrivateMarks().any()) return okStatus();
    QMessageBox box(QMessageBox::Question, title, tr("This song has private parts. %1 can't say which of its notes they are.").arg(name), QMessageBox::Cancel, this);
    box.setObjectName(QStringLiteral("importPrivateBox"));
    box.setTextFormat(Qt::PlainText);
    box.setInformativeText(tr("Import it as private as a whole? You can change that later under Private parts."));
    QPushButton* whole = box.addButton(tr("Import as &private"), QMessageBox::AcceptRole);
    whole->setObjectName(QStringLiteral("importPrivateButton"));
    box.setDefaultButton(QMessageBox::Cancel);
    box.setEscapeButton(QMessageBox::Cancel);
    box.exec();
    if (box.clickedButton() != whole) {
        statusBar()->showMessage(takeKeptOnTheWay_ ? tr("Nothing was opened.") : tr("Import cancelled; the song is unchanged."));
        return Status::fail("import.cancelled", "the question about private parts was cancelled");
    }
    markWholeSongPrivate(song);
    return okStatus();
}

void MainWindow::sayNewPrivatePlaces() {
    std::set<std::string> now;
    QStringList added;
    if (hasPrivateMarks(doc_->comp()))
        for (const auto& mark : privateMarksOf(doc_->comp()).marks) {
            if (mark.by != "program") continue;
            now.insert(mark.id);
            if (!programMarks_.count(mark.id)) added << QString::fromStdString(describePrivateMark(mark, doc_->comp()));
        }
    programMarks_ = std::move(now);
    if (added.isEmpty() || openingSong_ || doc_->otherSongComing()) return;
    // After the message of the edit itself, which would replace this one.
    QTimer::singleShot(0, this, [this, text = tr("Private as well now: %1. Edit > Private parts lists it.").arg(added.join(QStringLiteral(", ")))] {
        statusBar()->showMessage(text, 10000);
    });
}

QString MainWindow::privateFileLine() const {
    const std::string note = privateFileNote(doc_->presentPrivateMarks());
    return note.empty() ? QString() : QStringLiteral(" ") + QString::fromStdString(note);
}

Status MainWindow::askBeforeOtherSong(const QString& title, bool undoBringsItBack) {
    if (const Status st = askAboutRecordedTake(TakeAt::Opening); !st.ok()) return st;  // MG-4499: kept notes belong to the song asked about next
    const auto keep = [this](const char* code, const QString& text) {
        statusBar()->showMessage(text);
        return Status::fail(code, text.toStdString());
    };
    while (doc_->dirty() && !doc_->attached()) {
        const QString asked = doc_->revisionToken();
        if (asked == untouchedNewSong_) return okStatus();
        QWidget* over = QApplication::activeModalWidget();  // the start screen or the new-song wizard, when it is open
        QMessageBox box(QMessageBox::Question, title, tr("The song has unsaved changes."),
                        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, over ? over : this);
        box.setObjectName(QStringLiteral("importUnsavedBox"));
        box.setInformativeText(undoBringsItBack
                                   ? tr("Save them first, or discard them (Undo still brings the current song back).")
                                   : tr("Save them first, or discard them. Discarded changes are gone: Undo cannot bring them back."));
        box.setDefaultButton(QMessageBox::Save);
        box.setEscapeButton(QMessageBox::Cancel);
        const int answer = box.exec();
        if (answer != QMessageBox::Save && answer != QMessageBox::Discard)
            return keep("doc.open.cancelled", takeKeptOnTheWay_ ? tr("Nothing was opened.") : tr("Nothing was opened; the song in the window is as it was."));
        // The program goes on while the question is open, so a Compose job may have put its song here: the answer was not
        // about that one (as in MG-4077).
        if (doc_->revisionToken() != asked) continue;
        if (answer == QMessageBox::Discard) return okStatus();
        const Status saved = saveSongAskedAbout(asked);
        return saved.ok() ? saved : keep("doc.open.not_saved", notSavedText(saved.error(), tr("Nothing was opened.")));
    }
    return okStatus();
}

Status MainWindow::importSongText(const QString& path) {
    if (const Status plan = refuseMglPlan(path); !plan.ok()) return plan;
    const QString name = QFileInfo(path).fileName();
    auto read = songtext::readFile(path.toStdString());
    if (!read.ok()) {
        const QString why = QString::fromStdString(read.error().message);
        statusBar()->showMessage(tr("Not imported: %1: %2. The song is unchanged.").arg(name, why));
        return Status::fail(read.error().code == "songtext.no_notes" ? "import.empty" : "import.not_midi", read.error().message);
    }
    if (const Status kept = askAboutUnsavedSong(tr("Open song text")); !kept.ok()) return kept;
    songtext::SongText text = std::move(read).take();
    if (const Status asked = askAboutPrivateParts(tr("Open song text"), name, text.song); !asked.ok()) return asked;
    int notes = 0, leftOut = 0;
    for (const auto& t : text.song.tracks) notes += static_cast<int>(t.notes.size());
    for (const auto& n : text.notes) leftOut += n.leftOut ? 1 : 0;
    if (const Status st = replaceSong(text.song, tr("Open song text")); !st.ok()) return st;
    const auto remarks = static_cast<int>(text.notes.size()) - leftOut;
    statusBar()->showMessage(tr("Opened %1: %2 tracks, %3 notes, %4 remarks, %5 lines not read completely.")
                                 .arg(name).arg(text.song.tracks.size()).arg(notes).arg(remarks).arg(leftOut));
    // The lines come from a file: a tool tip would read marks in them as layout, so they are escaped.
    statusBar()->setToolTip(QStringLiteral("<p style='white-space:pre'>%1</p>").arg(songTextLines(text.notes, 10).toHtmlEscaped()));
    if (leftOut > 0) showSongTextReport(name, songTextLines(text.notes, 500), leftOut);
    return okStatus();
}

QString MainWindow::songTextLines(const std::vector<songtext::LineNote>& notes, int most) {
    QStringList lines;
    for (const bool missing : {true, false}) {  // what is missing comes first
        for (const auto& n : notes)
            if (n.leftOut == missing && lines.size() < most) lines += (missing ? tr("Not read: ") : tr("Remark: ")) + QString::fromStdString(songtext::describe(n));
    }
    const auto more = static_cast<int>(notes.size()) - static_cast<int>(lines.size());
    if (more > 0) lines += tr("and %1 more").arg(more);
    return lines.join(QLatin1Char('\n'));
}

void MainWindow::showSongTextReport(const QString& name, const QString& lines, int leftOut) {
    auto* box = new QMessageBox(QMessageBox::Warning, tr("Song text"), QString(), QMessageBox::Ok, this);
    box->setObjectName(QStringLiteral("songTextReport"));
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setTextFormat(Qt::PlainText);
    box->setText(tr("%1 is open, but %2 lines could not be read completely.").arg(name).arg(leftOut));
    box->setInformativeText(tr("The details name each line. The text file itself is not changed."));
    box->setDetailedText(lines);
    box->open();
}

bool MainWindow::setSongTuning(const std::string& id) {
    QString why;
    const bool done = doc_->apply(tr("Set tuning"), [&id](Composition& song) { return theory::setSongTuning(song, id); }, &why);
    const auto* tuning = theory::tuningOfSong(doc_->comp());
    statusBar()->showMessage(done ? tr("The song now has the tuning: %1.").arg(tuning ? QString::fromStdString(tuning->title) : tr("Standard"))
                                  : tr("The tuning is unchanged: %1").arg(why));
    return done;
}

StableId MainWindow::activeTrackInFront() const {
    if (shell_) return shell_->frontRollTrack();
    return roll_ ? StableId(roll_->track()) : StableId{0};
}

Status MainWindow::markSelectionAsHook() {
    const Tick from = timeline_->selectionStart(), to = timeline_->selectionEnd();
    if (to <= from) return Status::fail("ui.no_selection", "select a bar range in the timeline first");
    const StableId track = activeTrackInFront();  // MG-4986
    if (!track) return Status::fail("ui.no_track", "select a track first");
    const TimeMap& time = doc_->comp().timeMap;
    const int first = time.tickToBar(from).bar, last = time.tickToBar(to - 1).bar;
    Status marked = okStatus();
    QString why;
    const bool done = doc_->apply(tr("Mark hook"), [&](Composition& song) { return marked = analysis::markHook(song, track, first, last + 1); }, &why);
    if (!marked.ok()) return marked;
    if (!done) return Status::fail("ui.unchanged", why.toStdString());
    const auto hook = analysis::hookRecurrence(doc_->comp()).hook;
    QString partName;
    for (const auto& t : doc_->comp().tracks)
        if (t.id == track) partName = QString::fromStdString(t.name);
    statusBar()->showMessage(tr("The hook is now bars %1 to %2 of %3. It plays %4 times, in %5 of %6 sections.")
                                 .arg(first + 1)
                                 .arg(last + 1)
                                 .arg(partName)
                                 .arg(hook.places.size())
                                 .arg(hook.sectionsWithHook)
                                 .arg(doc_->comp().sections.size()));
    return okStatus();
}

Status MainWindow::removeHookMark() {
    if (!doc_->comp().metadata.contains(analysis::kHookMarkMetadata)) return Status::fail("hook.no_mark", "this song has no hook mark");
    QString why;
    const auto clear = [](Composition& song) {
        analysis::clearHookMark(song);
        return okStatus();
    };
    if (!doc_->apply(tr("Remove hook mark"), clear, &why)) return Status::fail("ui.unchanged", why.toStdString());
    statusBar()->showMessage(tr("The hook mark is removed."));
    return okStatus();
}

// MG-2238: an MGL plan is known by its content, whatever its name; every way to open or import a file asks here first.
Status MainWindow::refuseMglPlan(const QString& path) {
    const auto kind = mgl::classifyFile(path.toStdString());
    if (kind != mgl::InputKind::MglText && kind != mgl::InputKind::MglJson) return okStatus();
    const QString why = tr("this is an MGL plan; paste its text into the \"MGL plan\" panel");
    statusBar()->showMessage(tr("Not opened: %1: %2. The song is unchanged.").arg(QFileInfo(path).fileName(), why));
    return Status::fail(mgl::kInputMglPlanCode, why.toStdString());
}

Status MainWindow::importMidiFile(const QString& path, midi::OpenOptions options, bool preview) {
    const QString name = QFileInfo(path).fileName();
    if (songtext::isSongTextPath(path.toStdString())) return importSongText(path);
    if (const Status plan = refuseMglPlan(path); !plan.ok()) return plan;
    auto refuse = [&](const char* code, const QString& why) {
        statusBar()->showMessage(tr("Not imported: %1 %2. The song is unchanged.").arg(name, why));
        return Status::fail(code, why.toStdString());
    };
    const auto refuseOverLimit = [&](const Error& e) {  // MG-1601
        return refuse("import.over_limit", tr("is over a limit for MIDI files: %1").arg(QString::fromStdString(e.message)));
    };
    auto bytes = midi::readMidiFile(path.toStdString());
    if (!bytes.ok() && midi::isOverLimit(bytes.error().code)) return refuseOverLimit(bytes.error());
    if (!bytes.ok()) return refuse("import.not_midi", tr("could not be read"));
    auto opened = midi::openSong(bytes.value(), path.toStdString(), options);
    if (!opened.ok()) {  // MG-1604: the person decides whether to open what can be read of a damaged file
        options.lenient = true;
        opened = midi::openSong(bytes.value(), path.toStdString(), options);
        if (!opened.ok() && midi::isOverLimit(opened.error().code)) return refuseOverLimit(opened.error());
        if (!opened.ok()) {
            // MG-3460: a file without the MIDI signature is not MIDI at all; any other refusal names the reader's own error.
            const auto& b = bytes.value();
            const bool signature = b.size() >= 4 && b[0] == 'M' && b[1] == 'T' && b[2] == 'h' && b[3] == 'd';
            if (!signature) return refuse("import.not_midi", tr("is not a standard MIDI file"));
            return refuse("import.refused", tr("was refused by the MIDI reader: %1: %2")
                                                .arg(QString::fromStdString(opened.error().code), QString::fromStdString(opened.error().message)));
        }
        const auto hasNotes = [](const Track& t) { return !t.notes.empty(); };
        if (std::none_of(opened->song.tracks.begin(), opened->song.tracks.end(), hasNotes))
            return refuse("import.not_midi", tr("is damaged, and no note of it can be read"));
        QStringList losses;
        for (const auto& loss : opened->losses) losses << QString::fromStdString(loss.message);
        constexpr int shownLosses = 10;
        if (const int more = static_cast<int>(losses.size()) - shownLosses; more > 0) {
            losses.resize(shownLosses);
            losses << tr("and %1 more").arg(more);
        }
        QMessageBox box(QMessageBox::Warning, tr("Import MIDI"), tr("%1 is damaged. Some of it cannot be read.").arg(name), QMessageBox::Cancel, this);
        box.setObjectName(QStringLiteral("importDamagedBox"));
        box.setTextFormat(Qt::PlainText);
        box.setInformativeText(tr("What was lost or repaired:\n%1\n\nThe file itself is not changed.").arg(losses.join(QLatin1Char('\n'))));
        QPushButton* openAnyway = box.addButton(tr("&Open what can be read"), QMessageBox::AcceptRole);
        openAnyway->setObjectName(QStringLiteral("importDamagedOpenButton"));
        box.setDefaultButton(QMessageBox::Cancel);
        box.setEscapeButton(QMessageBox::Cancel);
        box.exec();
        if (box.clickedButton() != openAnyway) {
            statusBar()->showMessage(tr("Import cancelled; the song is unchanged."));
            return Status::fail("import.cancelled", "the damaged file was not opened");
        }
    }
    const midi::ImportReport& report = opened->report;
    int notes = 0;
    for (const auto& t : opened->song.tracks) notes += static_cast<int>(t.notes.size());
    if (notes == 0) return refuse("import.empty", tr("has no notes"));
    if (const Status kept = askAboutUnsavedSong(tr("Import MIDI")); !kept.ok()) return kept;
    Composition song = std::move(opened->song);
    if (preview) {  // MG-2995: the person sees the roles and may name the lead before anything changes
        ImportPreviewDialog dialog(name, song, this);
        if (dialog.exec() != QDialog::Accepted) {
            statusBar()->showMessage(takeKeptOnTheWay_ ? tr("Nothing was opened.") : tr("Import cancelled; the song is unchanged."));
            return Status::fail("import.cancelled", "the preview was cancelled");
        }
        if (const auto lead = dialog.chosenLead()) analysis::applyLead(song, *lead);
    }
    if (const Status asked = askAboutPrivateParts(tr("Import MIDI"), name, song); !asked.ok()) return asked;
    const int tracks = static_cast<int>(song.tracks.size());
    QStringList remarks;  // MG-3549, MG-3552
    for (const std::string& remark : theory::completeOpenedSong(song, report.tracksWithoutProgram, report.sounds ? &*report.sounds : nullptr)) remarks += QString::fromStdString(remark);
    if (const Status st = replaceSong(song, tr("Import MIDI"), std::make_shared<const midi::ImportReport>(report)); !st.ok())  // MG-3794
        return st;
    // MG-4163: only warnings are counted; real losses come first (damage, then what was read past or not kept); the tempo
    // notes are one line with their number and the first place. The full list stays in the report.
    QString message = tr("Imported %1: %2 tracks, %3 notes, %4 import warnings.").arg(name).arg(tracks).arg(notes).arg(midi::importWarningCount(report));
    if (!opened->losses.empty()) message += QStringLiteral(" ") + tr("The file was damaged; losses and repairs: %1.").arg(opened->losses.size());
    for (const auto& w : midi::importLinesForPeople(report)) {  // MG-2234, MG-1602
        if (midi::isImportLoss(w.code)) message += QStringLiteral(" ") + tr("Lost: %1.").arg(QString::fromStdString(w.message));
        else if (midi::isOpenNote(w.code)) message += QStringLiteral(" ") + tr("Note: %1.").arg(QString::fromStdString(w.message));
    }
    if (!remarks.isEmpty()) message += tr(" Remark: %1.").arg(remarks.join(QStringLiteral("; ")));
    if (!report.namedRoles.empty()) {  // MG-4177: only then, so every other import message reads as before
        QStringList named;
        for (const Track& t : song.tracks)
            if (std::find(report.namedRoles.begin(), report.namedRoles.end(), t.id) != report.namedRoles.end())
                named << tr("%1 (%2)").arg(QString::fromStdString(t.name), QString::fromStdString(roleName(t.role)));
        message += tr(" Roles from track names: %1.").arg(named.join(QStringLiteral(", ")));
    }
    if (!report.drumNamesOffChannel10.empty()) {  // MG-4177 FR-014: a drum role is valid on channel 10 only
        QStringList kept;
        for (const Track& t : song.tracks)
            if (std::find(report.drumNamesOffChannel10.begin(), report.drumNamesOffChannel10.end(), t.id) != report.drumNamesOffChannel10.end())
                kept << tr("%1 (%2, channel %3)").arg(QString::fromStdString(t.name), QString::fromStdString(roleName(t.role))).arg(t.channel + 1);
        message += tr(" Named for drums but not on channel 10, so kept as melodic parts: %1. Notes and channels are unchanged.").arg(kept.join(QStringLiteral(", ")));
    }
    statusBar()->showMessage(message);
    statusBar()->setToolTip(remarks.join(QLatin1Char('\n')));
    return okStatus();
}

QString MainWindow::chooseExportFolder(const QString& caption) {
    return exportFolderProvider_ ? exportFolderProvider_() : QFileDialog::getExistingDirectory(this, caption);
}

Status MainWindow::exportProductionMidiTo(const QString& parentDir, const QString& name) {
    ++exportAttempts_;  // MG-1077: one attempt per command (File > Export production MIDI and the Compose page)
    // MG-1786: the command line's production export starts from the same options (no articulation events, no lanes, every
    // non-empty track, and MG-1517's "none" map), so both write the same files.
    exporter::ProductionOptions opt = exporter::defaultProductionOptions(name.toStdString(), doc_->comp().timeMap.ppq());
    opt.failAfterFile = std::exchange(nextExportFail_, std::string());
    auto r = exporter::exportProductionMidi(doc_->comp(), parentDir.toStdString(), opt);
    if (!r) { showExportFailure(r.error(), parentDir, name); return r.error(); }
    statusBar()->setToolTip(QString());
    QString done = tr("Exported production MIDI to %1 (%2 stems)").arg(QDir::cleanPath(QDir::fromNativeSeparators(QString::fromStdString(r.value().directory)))).arg(r.value().stems);
    for (const auto& line : exporter::mutedPartLines(doc_->comp(), opt.excludeMuted, false)) done += QStringLiteral("; ") + QString::fromStdString(line);  // MG-4292
    statusBar()->showMessage(done + privateFileLine());
    return okStatus();
}

// MG-4754: one question that names every file; No is the default, and closing the window is No.
bool MainWindow::confirmReplace(const QString& folder, const QStringList& names) {
    if (replaceAnswer_) return replaceAnswer_(names);
    QMessageBox box(QMessageBox::Question, tr("Replace files"),
                    tr("These files already exist in %1 and would be replaced:").arg(QDir::toNativeSeparators(folder)) + QLatin1String("\n\n") +
                        names.join(QLatin1Char('\n')) + QLatin1String("\n\n") + tr("Replace them?"),
                    QMessageBox::Yes | QMessageBox::No, this);
    box.setObjectName(QStringLiteral("replaceFilesQuestion"));
    box.setTextFormat(Qt::PlainText);
    box.setDefaultButton(QMessageBox::No);
    return box.exec() == QMessageBox::Yes;
}

Status MainWindow::exportPlannedMidiTo(const QString& path, bool split, std::optional<bool> keepSourceRoutes) {
    ++exportAttempts_;  // MG-1077: one attempt per command
    lastExportPlanReport_.clear();
    exporter::PlannedExportOptions po;
    po.ports = split ? 32 : 1;
    po.keepSourceRoutes = keepSourceRoutes;
    const auto planned = exporter::exportMidiPlanned(doc_->comp(), path.toStdString(), po);
    if (!planned) {
        showExportFailure(planned.error(), QFileInfo(path).absolutePath(), QFileInfo(path).fileName());
        return planned.error();
    }
    // MG-4754: the save dialog asked about the chosen name only; every other file that would be replaced is asked about here.
    std::vector<std::string> others;
    std::vector<FileToWrite> toWrite;
    for (const auto& f : planned.value().files) {
        if (!isSameFile(pathFromUtf8(f.name), pathFromUtf8(path.toStdString()))) others.push_back(f.name);
        toWrite.push_back({f.name, std::string(f.bytes.begin(), f.bytes.end())});
    }
    QStringList older;
    for (const auto& name : existingFiles(others)) older << QFileInfo(QString::fromStdString(name)).fileName();
    if (!older.isEmpty() && !confirmReplace(QFileInfo(path).absolutePath(), older)) {
        statusBar()->showMessage(tr("Export cancelled; nothing was written."));
        return Status::fail("export.cancelled", "export cancelled; nothing was written");
    }
    if (const Status st = writeFilesTogether(toWrite); !st) {
        // The message says itself which file failed and what every file holds now; the general texts say "nothing was changed".
        const QString text = (st.error().code == "io.folder_flush" ? tr("The files are written, but: %1") : tr("The export did not finish: %1"))
                                 .arg(QString::fromStdString(st.error().message));
        statusBar()->showMessage(text);
        statusBar()->setToolTip(text);
        statusBar()->setAccessibleDescription(text);
        qInfo().noquote() << "Export:" << text;
        return st;
    }
    for (const auto& line : exporter::plannedExportReportLines(planned.value())) lastExportPlanReport_ << QString::fromStdString(line);
    const auto& plan = planned.value().plan;
    QString text = tr("Exported %n MIDI file(s)", nullptr, static_cast<int>(planned.value().files.size())) +
                         tr("; %1 lane(s) on %2 port(s), %3 shared channel(s); source routes %4")
                             .arg(plan.routes.size())
                             .arg(plan.ports)
                             .arg(plan.shares.size())
                             .arg(planned.value().sourceRoutesKept ? tr("kept") : tr("not used"));
    for (const auto& line : exporter::mutedPartLines(doc_->comp(), false, false)) text += QStringLiteral("; ") + QString::fromStdString(line);  // MG-4292
    text += privateFileLine();
    statusBar()->showMessage(text);
    statusBar()->setToolTip(lastExportPlanReport_.join(QLatin1Char('\n')));
    return okStatus();
}

Status MainWindow::openLibraryEntry(const QString& path) {
    if (path.endsWith(".mgproj", Qt::CaseInsensitive)) return openProject(path);
    if (const Status plan = refuseMglPlan(path); !plan.ok()) return plan;
    auto text = readText(path.toStdString(), 256u * 1024u * 1024u);
    Status st = okStatus();
    if (!text) st = text.error();
    else {
        auto j = Json::parse(text.value(), projectJsonLimits());  // MG-4922
        if (!j) st = j.error();
        else {
            auto c = compositionFromJson(j.value());
            if (!c) st = c.error();
            else {
                if (const Status kept = askBeforeOtherSong(tr("Open from library"), true); !kept.ok()) return kept;  // MG-4349
                if (const Status loaded = replaceSong(c.value(), tr("Open from library")); !loaded.ok()) return loaded;
            }
        }
    }
    statusBar()->showMessage(st ? tr("Opened %1").arg(path) : tr("Could not open library entry: %1").arg(QString::fromStdString(st.error().message)));
    return st;
}

ExtensionsDialog* MainWindow::extensionsDialog() {
    if (!extDialog_) extDialog_ = new ExtensionsDialog(&extHost_, opt_.extensionDir, this);
    return extDialog_;
}

QStringList MainWindow::stoppedExtensionIds() {
    QStringList ids;
    if (!extDialog_) return ids;  // nothing was ever enabled; opening a menu creates no window
    auto* d = extDialog_;
    for (int i = 0; i < d->rows(); ++i) if (extHost_.workerStopped(d->idAt(i))) ids << d->idAt(i);
    return ids;
}

void MainWindow::refreshExtensionCommand() {
    auto* a = findChild<QAction*>(QStringLiteral("actionGenerateExtension"));
    if (!a) return;
    const QString base = tr("&Generate into selected track (extension)");
    const QStringList stopped = stoppedExtensionIds();
    if (stopped.isEmpty() || !enabledExtensionIds().isEmpty()) {
        a->setText(base);
        a->setStatusTip(QString());
        a->setToolTip(QString());
        return;
    }
    const QString why = tr("Unavailable: the worker process of extension %1 stopped. Enable it again in Tools > Extensions.").arg(stopped.join(", "));
    a->setText(base + tr(" - unavailable"));  // text, so it is read aloud and not shown by colour only
    a->setStatusTip(why);
    a->setToolTip(why);
}

QStringList MainWindow::enabledExtensionIds() {
    QStringList ids;
    auto* d = extensionsDialog();
    for (int i = 0; i < d->rows(); ++i) if (extHost_.enabled(d->idAt(i))) ids << d->idAt(i);
    return ids;
}

Status MainWindow::generateFromExtension(const QString& id) {
    if (extHost_.workerStopped(id))  // MG-1741: the edits go on; only this command waits for the person to enable it again
        return Status::fail("extension.worker_unavailable", "extension '" + id.toStdString() +
                                                                "' is unavailable: its worker process stopped; enable it again in Tools > Extensions");
    if (!extHost_.enabled(id)) return Status::fail("extension.not_enabled", "extension '" + id.toStdString() + "' is not enabled; enable it in Tools > Extensions");
    Tick a = timeline_->selectionStart(), b = timeline_->selectionEnd();
    if (b <= a) return Status::fail("ui.no_selection", "select a bar range in the timeline first");
    StableId trackId = activeTrackInFront();  // MG-4986
    if (!trackId) return Status::fail("ui.no_track", "select a track first");
    int low = 48, high = 84;
    for (const auto& t : doc_->comp().tracks) {
        if (t.id != trackId) continue;
        if (t.locked) return Status::fail("ui.locked", "the selected track is locked");
        if (!t.notes.empty()) {
            auto [mn, mx] = std::minmax_element(t.notes.begin(), t.notes.end(), [](const Note& x, const Note& y) { return x.pitch < y.pitch; });
            low = mn->pitch;
            high = std::max(mx->pitch, low + 12);
        }
    }
    auto notes = extHost_.generate(id, a, b, low, std::min(high, 127));
    if (!notes) return notes.error();
    if (notes.value().empty()) return Status::fail("extension.empty", "the extension returned no valid notes for this range");
    // MG-3575: the extension's notes go beside the track's notes on a copy; nothing is erased and nothing is written
    // until the person accepts the proposal.
    const std::string token = doc_->revisionToken().toStdString();  // first: a waiting edit becomes part of the base and replaces comp()
    return keepSelectionProposal(edit::proposeExtensionInsert(doc_->comp(), token, trackId, a, b, notes.value()),
                                 tr("Extension %1 into selection").arg(id));
}

Status MainWindow::regenerateSelection(std::uint64_t seed) {
    Tick a = timeline_->selectionStart(), b = timeline_->selectionEnd();
    if (b <= a) return Status::fail("ui.no_selection", "select a bar range in the timeline first");
    const StableId track = activeTrackInFront();  // MG-4986: read once, when the command starts
    if (!track) return Status::fail("ui.no_track", "select a track first");
    // MG-3575: the engine works on a copy; only notes that start inside the exact selection may change.
    const QString token = doc_->revisionToken();  // first: a waiting edit becomes part of the base
    auto p = edit::proposeSelectionRegeneration(doc_->comp(), token.toStdString(), track, a, b, seed, doc_->padBassGuard());
    QString label;
    if (p) label = tr("Regenerate selection (bars %1-%2 read)").arg(p.value().readStartBar + 1).arg(p.value().readEndBar);
    return keepSelectionProposal(std::move(p), label);
}

Status MainWindow::keepSelectionProposal(Result<edit::SelectionProposal> p, const QString& label) {
    if (!p) return p.error();
    selectionProposal_ = std::move(p.value());  // replaces a pending one
    selectionProposalLabel_ = label;
    showSelectionProposalBar();
    statusBar()->showMessage(selectionProposalText());
    return okStatus();
}

// MG-3575: Accept and Discard sit in the status bar while a proposal waits (buttons, not menu actions, so the action
// catalogues of other lanes stay as they are; the lead may promote them to menu actions).
void MainWindow::showSelectionProposalBar() {
    if (!proposalBar_) {
        proposalBar_ = new QWidget(this);
        proposalBar_->setObjectName("selectionProposalBar");
        auto* lay = new QHBoxLayout(proposalBar_);
        lay->setContentsMargins(0, 0, 0, 0);
        auto* accept = new QPushButton(tr("Accept proposal"), proposalBar_);
        accept->setObjectName("acceptSelectionProposal");
        accept->setAccessibleName(tr("Accept the selection proposal"));
        auto* discard = new QPushButton(tr("Discard proposal"), proposalBar_);
        discard->setObjectName("discardSelectionProposal");
        discard->setAccessibleName(tr("Discard the selection proposal"));
        lay->addWidget(accept);
        lay->addWidget(discard);
        connect(accept, &QPushButton::clicked, this, [this] {
            auto st = acceptSelectionProposal();
            statusBar()->showMessage(st ? tr("Proposal accepted") : QString::fromStdString(st.error().message));
        });
        connect(discard, &QPushButton::clicked, this, [this] {
            discardSelectionProposal();
            statusBar()->showMessage(tr("Proposal discarded; the song is unchanged"));
        });
        statusBar()->addPermanentWidget(proposalBar_);
    }
    proposalBar_->setVisible(selectionProposal_.has_value());
}

QString MainWindow::selectionProposalText() const {
    if (!selectionProposal_) return QString();
    return QString::fromStdString(edit::selectionProposalText(selectionProposal_->proposal.base, *selectionProposal_));
}

Status MainWindow::acceptSelectionProposal() {
    if (!selectionProposal_) return Status::fail("selection.no_proposal", "there is no proposal to accept; select a range and make one first");
    edit::SelectionProposal sp = std::move(*selectionProposal_);
    selectionProposal_.reset();  // accepted or refused, a proposal is used once (kept below when it was not judged at all)
    showSelectionProposalBar();
    const QString base = QString::fromStdString(sp.proposal.baseToken);
    const auto stale = [] {
        return Status::fail("selection.stale", "the song changed after this proposal was made; nothing was changed. Make a new proposal.");
    };
    if (doc_->revisionToken() != base) return stale();
    QString err;
    if (!doc_->approve(sp.proposal.result, base, selectionProposalLabel_, &err)) {
        if (doc_->hasPendingEdits()) {  // MG-4132: an edit that cannot be saved stopped it, not the proposal: that one stays
            selectionProposal_ = std::move(sp);
            showSelectionProposalBar();
            return Status::fail(doc_->lastErrorCode().toStdString(), err.toStdString() + " Nothing was changed; the proposal is still here.");
        }
        if (doc_->lastErrorCode() == QStringLiteral("ws.service.stale")) return stale();
        return Status::fail(doc_->lastErrorCode().isEmpty() ? "selection.refused" : doc_->lastErrorCode().toStdString(),
                            err.toStdString() + "; nothing was changed");
    }
    return okStatus();
}

void MainWindow::discardSelectionProposal() {
    selectionProposal_.reset();
    selectionProposalLabel_.clear();
    showSelectionProposalBar();
}

QString MainWindow::exportArchive(const QString& target) {
    auto r = doc_->exportArchive(target);
    if (!r.ok())
        return tr("The archive was not written (%1): %2 The open song is unchanged.")
            .arg(QString::fromStdString(r.error().code), QString::fromStdString(r.error().message));
    QString text = tr("Exported the song with %1 versions into one verified portable archive (%2 bytes; left out: %3). "
                      "The open song is unchanged.")
                       .arg(static_cast<qulonglong>(r.value().snapshot.snapshot.revisions.size()))
                       .arg(static_cast<qulonglong>(r.value().bytes))
                       .arg(QString::fromUtf8(ws::kArchiveLeftOut));
    for (const auto& line : ws::headsWithoutCopyLines(r.value().withoutCopy))  // MG-4921
        text += tr(" Also left out: %1.").arg(QString::fromStdString(line));
    if (!r.value().folderNotFlushed.empty())  // MG-1282
        text += tr(" Its folder could not be flushed to the disk, so the archive may be missing after a power loss (%1).")
                    .arg(QString::fromStdString(r.value().folderNotFlushed));
    return text + privateFileLine();
}

// MG-4303 FR-012: a copy may be older than a private mark of its song. Empty, or the sentence to add to the message.
QString MainWindow::takeMarksOfOriginal(const QString& target, const QString& source) {
    auto* song = doc_->workspaceService();
    const auto taken = ws::takeMarksOfOriginal(QDir(target).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString(), source.toStdString(),
                                            song ? &song->store() : nullptr, ws::sqliteStoreOpener());
    if (taken.ok() && taken.value() == ws::OriginalMarks::Taken) return QString();
    const QString why = taken.ok() ? QString::fromUtf8(ws::kOriginalNotFound)
                                   : QString::fromUtf8(ws::kMarksNotTaken) + QStringLiteral(" (%1)").arg(QString::fromStdString(taken.error().code));
    return QLatin1Char(' ') + why + QLatin1Char(' ') + QString::fromUtf8(ws::kOpenCopyInWindow);
}

// MG-3814: with a progress window and Cancel.
QString MainWindow::importArchive(const QString& archive, const QString& target) {
    const bool there = QFileInfo::exists(target);
    QString message = importArchiveWithProgress(this, archive, target);
    if (!there && QFileInfo::exists(target)) message += takeMarksOfOriginal(target, archive);  // imported
    // MG-4128: the imported song's recorded provider, read from the new folder (read-only; nothing is contacted).
    auto store = ws::sqliteStoreOpener()(QDir(target).filePath(QString::fromLatin1(ws::kDatabaseFileName)).toStdString(), true);
    if (!store.ok()) return message;  // not imported: the message above says why
    auto svc = ws::WorkspaceService::open(*store.value());
    if (!svc.ok()) return message;
    const auto profiles = providerProfiles();
    const auto notice = mg::composer::songProviderNotice(svc.value(), "main", &profiles);
    if (notice.needsNotice()) message += QLatin1Char(' ') + QString::fromStdString(notice.message);
    return message;
}

void MainWindow::announceSongProvider() {
    auto* hub = findChild<NotificationHub*>();
    ws::WorkspaceService* svc = doc_ ? doc_->workspaceService() : nullptr;
    mg::composer::SongProviderNotice notice;
    if (svc) {
        const auto profiles = providerProfiles();
        notice = mg::composer::songProviderNotice(*svc, doc_->activeBranch().toStdString(), &profiles);
    }
    if (!notice.needsNotice()) {
        if (hub) (void)hub->center().resolve("song.provider");
        return;
    }
    if (hub) {
        mg::shell::Notice n;
        n.key = "song.provider";
        n.severity = mg::shell::Severity::Warning;
        n.source = mg::shell::NoticeSource::Provider;
        n.title = notice.state == mg::composer::SongProviderState::Missing ? "The song's provider is not set up here"
                                                                            : "The song's provider choice cannot be read";
        n.happened = notice.message;
        n.safe = "The song is open and unchanged; nothing was contacted.";
        (void)hub->center().post(std::move(n));
    }
    statusBar()->showMessage(QString::fromStdString(notice.message));
}

// MG-1394: when the open song has copies from before a file upgrade, a list offers them next to choosing a backup folder.
bool MainWindow::chooseUpgradeCopy(QString* folder) {
    folder->clear();
    if (!doc_->attached()) return true;
    const auto copies = ws::listMigrationCopies(doc_->workspaceFolder().toStdString());
    if (!copies.ok() || copies->empty()) return true;
    QStringList rows{tr("A backup folder that I choose")};
    for (const auto& c : copies.value()) {
        if (c.manifest)
            rows << tr("Copy from before the upgrade of %1 (file version %2)")
                        .arg(QLocale().toString(QDateTime::fromMSecsSinceEpoch(c.manifest->createdAt.ms), QLocale::ShortFormat))
                        .arg(c.manifest->fromVersion);
        else
            rows << tr("Copy %1 - damaged").arg(QDir(QString::fromStdString(c.directory)).dirName());
    }
    // Two upgrades can fall in the same minute: a repeated row gets its number, so each row names one copy.
    for (int i = 1; i < rows.size(); ++i)
        if (rows.indexOf(rows[i]) < i) rows[i] += QStringLiteral(" #%1").arg(i);
    bool ok = false;
    const QString picked = QInputDialog::getItem(this, tr("Restore backup"), tr("Restore from:"), rows, 0, false, &ok);
    if (!ok) return false;
    const qsizetype row = rows.indexOf(picked);
    if (row > 0) *folder = QString::fromStdString(copies->at(static_cast<std::size_t>(row - 1)).directory);
    return true;
}

QString MainWindow::restoreBackup(const QString& backupDir, const QString& target, QString* code) {
    auto r = ws::restoreCopyAsNewWorkspace(backupDir.toStdString(), target.toStdString(), ws::kDatabaseFileName, ws::sqliteStoreOpener());
    if (code) *code = r.ok() ? QString() : QString::fromStdString(r.error().code);
    if (!r.ok())
        return tr("The backup was not restored (%1): %2 Nothing was created and the open song is unchanged.")
            .arg(QString::fromStdString(r.error().code), QString::fromStdString(r.error().message));
    return tr("Restored %1 checked versions into a new song workspace folder. Open it as a song workspace to continue there; "
              "the open song is unchanged.")
               .arg(static_cast<qulonglong>(r.value().versionsChecked)) +
           takeMarksOfOriginal(target, backupDir);
}

void MainWindow::restoreInteractive(const QString& backupDir, const QString& target) {
    QString code;
    const QString said = restoreBackup(backupDir, target, &code);
    if (damagedCopy(code) && !salvageSource(backupDir).isEmpty()) (void)salvageInteractive(backupDir, target, said);
    else QMessageBox::information(this, tr("Restore backup"), said);
}

bool MainWindow::salvageInteractive(const QString& folder, const QString& target, const QString& refusal) {
    const QString source = salvageSource(folder);
    if (source.isEmpty()) {
        QMessageBox::information(this, tr("Salvage restore"), tr("There is no song file in this folder. Nothing was created."));
        return false;
    }
    if (!askSalvage(this, refusal)) return false;
    const auto r = ws::salvageAsNewWorkspace(source.toStdString(), target.toStdString(), ws::kDatabaseFileName, ws::sqliteStoreOpener());
    if (!r.ok()) {
        QMessageBox::information(this, tr("Salvage restore"),
                                 tr("Nothing was salvaged (%1): %2. No song was created and the damaged song is unchanged.")
                                     .arg(QString::fromStdString(r.error().code), QString::fromStdString(r.error().message)));
        return false;
    }
    SalvageReportDialog(salvageReportText(r.value()) + "\n\n" +
                            tr("Open the new song as a song workspace to continue there. File > Salvage Report shows this list again."),
                        this)
        .exec();
    return true;
}

bool MainWindow::showSalvageReport() {
    const auto r = doc_->salvageReport();
    if (r.ok() && r->has_value()) {
        SalvageReportDialog(salvageReportText(r->value()), this).exec();
        return true;
    }
    QMessageBox::information(this, tr("Salvage report"),
                             r.ok() ? tr("This song was not made by a salvage restore.")
                                    : tr("The report can't be shown (%1): %2").arg(QString::fromStdString(r.error().code), QString::fromStdString(r.error().message)));
    return false;
}

// MG-348: per-user backup policy (application settings), the first scheduled backup check and the 60 s timer.
void MainWindow::startBackups() {
    if (!doc_->attached() || !backupTimer_) return;
    std::unique_ptr<QSettings> st = qt::openUserSettings(opt_.settingsFile);
    ws::BackupPolicy bp;
    bp.enabled = st->value("backup/enabled", true).toBool() && !doc_->workspaceReadOnly();
    bp.intervalHours = st->value("backup/intervalHours", bp.intervalHours).toInt();
    bp.keepScheduled = st->value("backup/keep", bp.keepScheduled).toInt();
    bp.quotaBytes = static_cast<std::uint64_t>(st->value("backup/quotaMiB", 1024).toLongLong()) << 20;
    bp.root = st->value("backup/root").toString().toStdString();
    bp.deleteNothing = qt::backupSettingsLost(*st);  // MG-4379
    if (!doc_->configureBackups(bp)) {  // invalid settings: the documented defaults
        ws::BackupPolicy defaults;
        defaults.enabled = !doc_->workspaceReadOnly();
        defaults.deleteNothing = bp.deleteNothing;
        (void)doc_->configureBackups(defaults);
    }
    (void)doc_->tickBackups();
    backupTimer_->start();
    updateBackupStatus();
}

void MainWindow::updateBackupStatus() {
    if (!backupLabel_) return;
    const auto s = doc_->backupStatus();
    if (!s) {
        backupLabel_->setVisible(false);
        return;
    }
    backupLabel_->setVisible(true);
    const QString full = doc_->backupStatusText();
    const QString shortText = s->lastFailure ? tr("Backup failed") : s->lastSuccessAt ? tr("Backup ok") : tr("No backup yet");
    backupLabel_->setText(shortText);
    setStatusBarStepsAside(backupLabel_, s->lastFailure ? -1 : 0);  // MG-5359: a failure stays in sight
    backupLabel_->setToolTip(full);
    backupLabel_->setAccessibleName(tr("Backup status: %1").arg(full));
}

void MainWindow::updateSaveBadge() {
    if (!saveBadge_) return;
    const ws::SaveBadge b = doc_->saveBadge();
    const QString text = QString::fromStdString(b.text);
    saveBadge_->setText(text);
    saveBadge_->setAccessibleName(tr("Save status: %1").arg(text));
    // MG-1835: when the branch shown was last saved, for the eye (tooltip) and for a screen reader; the label itself stays
    // short. Nothing is said when only another branch was saved: neither sentence would be true.
    QString saved;
    if (doc_->attached()) {
        const auto at = doc_->lastSavedAtMs();
        if (at) saved = tr("Last saved at %1.").arg(QLocale().toString(QDateTime::fromMSecsSinceEpoch(*at), QLocale::ShortFormat));
        else if (!doc_->savedSinceOpening()) saved = tr("Nothing has been saved since this song was opened.");
    }
    saveBadge_->setAccessibleDescription(saved);
    if (b.retryOffered) {  // MG-350: the reason, what to do, and both actions
        const auto fault = doc_->saveFault();
        const QString reason = fault ? QString::fromStdString(fault->message + " " + fault->action) : QString();
        saveBadge_->setToolTip(tr("%1. %2 Choose Edit > Retry save, or Edit > Save Recovery Copy to keep the music elsewhere.")
                                   .arg(text, reason) + (saved.isEmpty() ? QString() : QLatin1Char(' ') + saved));
    } else {
        saveBadge_->setToolTip(saved.isEmpty() ? text : text + (text.endsWith(QLatin1Char('.')) ? QStringLiteral(" ") : QStringLiteral(". ")) + saved);
    }
    if (retrySave_) retrySave_->setEnabled(b.retryOffered);
    if (branchBadge_) {
        const QString name = doc_->activeBranch();
        branchBadge_->setVisible(!name.isEmpty());
        branchBadge_->setText(tr("Branch: %1").arg(name));
        branchBadge_->setAccessibleName(tr("Active branch: %1").arg(name));
    }
}

bool MainWindow::restoreVersionInteractive(const QString& chosen) {
    if (!doc_->attached()) {
        statusBar()->showMessage(tr("Restoring needs a song workspace."));
        return false;
    }
    QString target = chosen;
    if (target.isEmpty()) {
        const auto entries = doc_->historyEntries();
        QStringList labels;
        for (const auto& e : entries) labels << e.text;
        bool okPressed = false;
        const QString picked = QInputDialog::getItem(this, tr("Restore version"),
                                                     tr("Restore this version as a new version (nothing is deleted):"), labels, 0, false, &okPressed);
        if (!okPressed || picked.isEmpty()) return false;
        target = entries.at(labels.indexOf(picked)).revision;
        QString summary, why;
        if (!doc_->previewRestore(target, &summary, &why)) {
            statusBar()->showMessage(tr("Cannot restore (%1): %2").arg(doc_->lastErrorCode(), why));
            return false;
        }
        if (QMessageBox::question(this, tr("Restore version"), tr("%1\n\nRestore this version?").arg(summary), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)  // MG-4864
            return false;
    }
    QString why;
    if (!doc_->restoreVersion(target, &why)) {
        statusBar()->showMessage(tr("Not restored (%1): %2").arg(doc_->lastErrorCode(), why));
        return false;
    }
    statusBar()->showMessage(tr("Restored as a new version; every earlier version is still in the history."));
    return true;
}

bool MainWindow::promoteCandidateInteractive(const QString& candidate, const QString& mode, const QString& alternative) {
    if (!doc_->attached()) {
        statusBar()->showMessage(tr("Candidates exist only in a song workspace."));
        return false;
    }
    const auto entries = doc_->candidateEntries();
    int index = -1;
    if (!candidate.isEmpty()) {
        for (int i = 0; i < entries.size(); ++i)
            if (entries.at(i).revision == candidate) index = i;
    } else {
        if (entries.isEmpty()) {
            statusBar()->showMessage(tr("No assistant candidates are saved in this song."));
            return false;
        }
        QStringList labels;
        for (const auto& e : entries) labels << e.text;
        bool okPressed = false;
        const QString picked = QInputDialog::getItem(this, tr("Promote candidate"), tr("Candidate to promote (main is not changed until you accept):"),
                                                     labels, 0, false, &okPressed);
        if (!okPressed || picked.isEmpty()) return false;
        index = static_cast<int>(labels.indexOf(picked));
    }
    if (index < 0) {
        statusBar()->showMessage(tr("That candidate is not available."));
        return false;
    }
    const auto chosen = entries.at(index);
    QString how = mode;
    ws::RevisionId listedFor;  // MG-5379: the version of the branch that the shown list of changes and conflicts was made for
    // The person's own unsaved edits are stored after the choice (or by the autosave while the list is open): that is said, too.
    const bool ownEdits = doc_->displayToken() != doc_->committedRevisionToken();
    const ws::RevisionId shownFirst = shownVersion(*doc_->bridge()).id;
    const auto ownEditsStored = [&] { return ownEdits && shownVersion(*doc_->bridge()).id != shownFirst; };
    const auto askHow = [&](const QString& whyAgain) {
        const PromotionList list = promotionList(*doc_->workspaceService(), chosen.revision, chosen.hash,
                                                 QString::fromStdString(doc_->bridge()->branchId().str()), doc_->activeBranch());
        listedFor = list.branchVersion;
        PromoteDialog dialog(chosen.text, list.text, whyAgain, this);
        dialog.exec();
        if (dialog.choice().isEmpty())
            statusBar()->showMessage(ownEditsStored() ? tr("Not promoted. Your own unsaved changes were saved as a new version; nothing else was changed.")
                                                      : tr("Not promoted. Nothing was changed."));
        return dialog.choice();
    };
    if (how.isEmpty()) how = askHow(QString());
    if (how.isEmpty()) return false;
    QString why;
    const auto keepAsAlternative = [&] {
        QString name = alternative;
        if (name.isEmpty()) {
            bool okPressed = false;
            name = QInputDialog::getText(this, tr("Promote candidate"), tr("Name of the new alternative:"), QLineEdit::Normal, QString(), &okPressed);
            if (!okPressed || name.trimmed().isEmpty()) return false;
        }
        if (!doc_->promoteToAlternative(chosen.revision, chosen.hash, name.trimmed(), name.trimmed(), &why)) {
            statusBar()->showMessage(tr("Not promoted (%1): %2").arg(doc_->lastErrorCode(), why));
            return false;
        }
        statusBar()->showMessage(tr("Kept as alternative \"%1\"; the song itself is unchanged.").arg(name.trimmed()));
        return true;
    };
    if (how == "alternative") return keepAsAlternative();
    const auto refused = [&] {
        statusBar()->showMessage(tr("Not accepted (%1): %2").arg(doc_->lastErrorCode(), why));
        return false;
    };
    if (!doc_->flushAutosave(&why)) return refused();
    // MG-5350: another writer's changes since the person saw the branch are named in the question. A yes counts for the version that
    // it was asked about only: when a newer one is there at the store, nothing is stored and the newer change is asked.
    SeenVersion seen = shownVersion(*doc_->bridge());
    QString changed;  // MG-1240, MG-4737: what changed in the song since the draft, for the question and the answer
    for (bool ask = mode.isEmpty();;) {
        auto staged = doc_->stagePromotion(chosen.revision, chosen.hash, &why);
        if (!staged) {
            statusBar()->showMessage(tr("Cannot stage (%1): %2").arg(doc_->lastErrorCode(), why));
            return false;
        }
        if (mode.isEmpty() && staged->merge.currentRevision != listedFor) {  // MG-5379: a newer version than the person's list is for
            const bool mine = ownEditsStored() && doc_->activeBranchIsAt(shownVersion(*doc_->bridge()).id);
            how = askHow((mine ? tr("Your own unsaved changes were saved first, so branch %1 has a new version. This is the new list.")
                               : tr("Branch %1 changed since this list was made. This is the new list."))
                             .arg(doc_->activeBranch()));
            if (how.isEmpty()) return false;
            if (how == "alternative") return keepAsAlternative();
            ask = true;
            continue;
        }
        if (!staged->merge.clean()) {
            statusBar()->showMessage(tr("The candidate conflicts with the current song in %1 place(s); use Merge from branch to resolve them.")
                                         .arg(staged->merge.conflicts.size()));
            return false;
        }
        const QStringList places = doc_->workspaceService()->readOnly() ? QStringList() : changedSince(seen, staged->merge);
        changed = changedSinceDraftText(staged->changed);
        if (ask || !places.isEmpty()) {
            QString text;
            if (!places.isEmpty())  // owner wording, draft
                text = changedBranchText(doc_->activeBranch(), places) + "\n\n" + tr("Your yes is for this version of the branch only.") + "\n\n";
            text += tr("Changes taken from the candidate: %1.").arg(staged->merge.applied.size());
            if (!changed.isEmpty()) text += "\n" + changed;
            text += "\n\n" + tr("Accept them into branch %1?").arg(doc_->activeBranch());
            if (QMessageBox::question(this, tr("Promote candidate"), text, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) {  // MG-4864
                if (places.isEmpty()) return false;
                QString said = tr("Not promoted: branch %1 changed and you said no. Nothing was promoted.").arg(doc_->activeBranch());
                if (doc_->followCommittedHead()) said += " " + tr("The window shows the branch as it is now.");
                statusBar()->showMessage(said);
                return false;
            }
        }
        seen = preparedVersion(staged->merge);
        if (doc_->acceptPromotion(*staged, tr("promote candidate"), &why)) break;
        if (doc_->lastErrorCode() != QLatin1String("ws.service.stale") || doc_->activeBranchIsAt(seen.id)) return refused();
        ask = false;
    }
    QString done = tr("Candidate accepted as a new version; the candidate itself is kept unchanged.");
    if (const QString note = doc_->lastPromotionNote(); !note.isEmpty()) done += " " + note;  // MG-4112 (reader K)
    if (!changed.isEmpty()) done += " " + changed.replace('\n', ' ');
    statusBar()->showMessage(done);
    return true;
}

CandidateDecisionsPanel* MainWindow::openCandidateDecisions() {
    if (!doc_->attached() || !doc_->workspaceService()) {
        statusBar()->showMessage(tr("Candidates exist only in a song workspace."));
        return nullptr;
    }
    if (!candidateDecisions_) {
        auto* win = new QWidget(this, Qt::Window);
        win->setObjectName("candidateDecisionsWindow");
        win->setAccessibleName(tr("Candidate decisions"));
        win->setWindowTitle(tr("Candidate decisions"));
        win->setAttribute(Qt::WA_DeleteOnClose);
        auto* lay = new QVBoxLayout(win);
        auto* panel = new CandidateDecisionsPanel(*doc_->workspaceService(), win);
        lay->addWidget(panel);
        panel->setPersonBridge([this] { return doc_->attached() ? doc_->bridge() : nullptr; });  // MG-508
        panel->setBeforeWrite([this] { return doc_->storePendingEdits(); });  // MG-4132 FR-007
        connect(panel, &CandidateDecisionsPanel::workspaceChanged, this, [this] {
            QString why;  // F6: the song view and revision show a decision's new version at once
            if (!doc_->followCommittedHead(&why)) statusBar()->showMessage(why);
            updateSaveBadge();
        });
        candidateDecisions_ = win;
    }
    candidateDecisions_->show();
    candidateDecisions_->raise();
    candidateDecisions_->activateWindow();
    return candidateDecisions_->findChild<CandidateDecisionsPanel*>();
}

bool MainWindow::switchBranchInteractive(const QString& chosen) {
    if (!doc_->attached()) {
        statusBar()->showMessage(tr("Branches exist only in a song workspace."));
        return false;
    }
    QString target = chosen;
    if (target.isEmpty()) {
        const QStringList names = doc_->branchNames();
        bool okPressed = false;
        target = QInputDialog::getItem(this, tr("Switch branch"), tr("Make this branch active (its own versions, undo and pending work):"),
                                       names, std::max(0, static_cast<int>(names.indexOf(doc_->activeBranch()))), false, &okPressed);
        if (!okPressed || target.isEmpty()) return false;
    }
    // The editor text is a draft of the branch shown: what isn't in that draft yet goes there first, then the editor shows the
    // other branch's own draft, so that typing never stores one branch's text over another's. A read-only song keeps nothing,
    // so a text typed there stays in the editor.
    const QString key = QString::fromLatin1(ws::kSongTextDraftKey);
    const auto stored = [&] { return doc_->draft(key).value_or(QString()).replace(QLatin1String("\r\n"), QLatin1String("\n")); };
    const bool notStored = mgl_ && mgl_->planText() != stored();
    Status kept = okStatus();
    if (notStored && !doc_->workspaceReadOnly()) kept = doc_->setDraftDirty(key, mgl_->planText());
    for (auto* brief : findChildren<BriefPanel*>())  // the Brief tab follows the branch by itself
        if (kept) kept = brief->storeTyped();
    if (!kept) {
        statusBar()->showMessage(tr("Branch not switched (%1): %2").arg(QString::fromStdString(kept.error().code), QString::fromStdString(kept.error().message)));
        return false;
    }
    if (shell_) (void)shell_->saveViewSession();  // each branch has its own stored view
    const auto before = doc_->activeBranchId();
    QString why;
    if (!doc_->switchBranch(target, nullptr, &why)) {
        statusBar()->showMessage(tr("Branch not switched (%1): %2").arg(doc_->lastErrorCode(), why));
        return false;
    }
    if (shell_) (void)shell_->restoreViewSession(true);
    const bool typedTextStays = mgl_ && notStored && doc_->workspaceReadOnly();
    const bool switched = doc_->activeBranchId() != before;  // not when the branch chosen was in front already
    if (mgl_ && switched) {
        if (typedTextStays) mgl_->forgetTextUndo();
        else mgl_->showStored(stored());  // MG-4469: also when both branches hold the same text; writes nothing
    }
    if (switched) {  // MG-1638: this branch's own draft
        leaveUnreadableDraft(before);
        showRestoredTexts();          // MG-5220
        showUnreadableDrafts(false);  // MG-4743
        announceReopenedDraft(typedTextStays);
    }
    statusBar()->showMessage(tr("Active branch: %1. Work prepared for other branches stays with them.").arg(doc_->activeBranch()));
    updateSaveBadge();
    return true;
}

// RP-178 F2-01: the close prompt of a song workspace whose final save failed. 0 retry, 1 close anyway, 2 cancel,
// 3 save a recovery copy.
int MainWindow::askCloseAfterFailedSave() {
    QMessageBox box(QMessageBox::Warning, tr("Changes not saved"),
                    tr("Your latest changes could not be saved, so closing now would lose them."), QMessageBox::NoButton, this);
    box.setObjectName("closeSaveFailedBox");
    QString info = tr("Reason: %1").arg(closeFailureReason_.isEmpty() ? tr("unknown") : closeFailureReason_);
    if (!closeRecoveryCopy_.isEmpty())
        info += QStringLiteral("\n\n") + tr("A recovery copy with these changes was written: %1").arg(QDir::toNativeSeparators(closeRecoveryCopy_));
    info += QStringLiteral("\n\n") +
            tr("Retry the save, keep the music in a recovery copy in another folder, or close anyway and lose the unsaved changes.");
    box.setInformativeText(info);
    QAbstractButton* retry = box.addButton(tr("Retry save"), QMessageBox::AcceptRole);
    QAbstractButton* copy = box.addButton(tr("Save a recovery copy..."), QMessageBox::ActionRole);
    QAbstractButton* discard = box.addButton(tr("Close anyway (discard)"), QMessageBox::DestructiveRole);
    QAbstractButton* cancel = box.addButton(QMessageBox::Cancel);
    retry->setObjectName("closeRetrySaveButton");
    copy->setObjectName("closeRecoveryCopyButton");
    discard->setObjectName("closeDiscardButton");
    box.setDefaultButton(qobject_cast<QPushButton*>(retry));
    box.setEscapeButton(cancel);
    box.exec();
    const QAbstractButton* clicked = box.clickedButton();
    if (clicked == retry) return 0;
    if (clicked == discard) return 1;
    if (clicked == copy) return 3;
    return 2;
}

bool MainWindow::saveRecoveryCopyInteractive(QString* writtenOut, const QString& keptEditId) {
    QString folder;
    if (recoveryFolderChooser_) {
        folder = recoveryFolderChooser_();
    } else {
        const QString docs = qt::studioDocumentsFolder();
        const QString suggested = QString::fromStdString(ws::suggestRecoveryFolder(docs.toStdString(), doc_->workspaceFolder().toStdString()));
        QDir().mkpath(suggested);
        folder = QFileDialog::getExistingDirectory(this, tr("Folder for the recovery copy"), suggested);
    }
    if (folder.isEmpty()) return false;
    QString written;
    const Status st = keptEditId.isEmpty() ? doc_->saveRecoveryCopy(folder, &written) : doc_->saveKeptEditCopy(keptEditId, folder, &written);
    if (!st) {
        statusBar()->showMessage(tr("Recovery copy not written: %1").arg(QString::fromStdString(st.error().message)));
        return false;
    }
    QString said = tr("Recovery copy written: %1").arg(QFileInfo(written).fileName());
    // MG-1624. Not for a kept edit: the note counts the versions beside the one shown, and that file holds another song.
    if (const QString left = keptEditId.isEmpty() ? doc_->rescueNoteText() : QString(); !left.isEmpty()) said += QStringLiteral(". ") + left;
    statusBar()->showMessage(said + privateFileLine());
    if (writtenOut) *writtenOut = written;
    return true;
}

// RP-178 F7-03: File > New. Unattached: a new empty song (Undo brings the old one back). In a song workspace the
// person is asked first: emptying would record an empty song as a new version of the active branch.
Status MainWindow::newSongCommand() {
    if (doc_->attached()) {
        QMessageBox box(QMessageBox::Question, tr("New song"),
                        tr("This song is kept in its song workspace. Starting over here would record an empty song as a new "
                           "version of branch %1.")
                            .arg(doc_->activeBranch()),
                        QMessageBox::NoButton, this);
        box.setObjectName("newSongInWorkspaceBox");
        QAction* wizard = findChild<QAction*>(QStringLiteral("actionNewSong"));
        box.setInformativeText(wizard ? tr("To start another song, choose New song...; this song stays as it is. Earlier versions "
                                           "stay in the history either way and Undo brings this song back.")
                                      : tr("To start another song, use the start screen or create a new song workspace; this song "
                                           "stays as it is. Earlier versions stay in the history either way and Undo brings this "
                                           "song back."));
        QAbstractButton* newSong = wizard ? box.addButton(tr("New song..."), QMessageBox::AcceptRole) : nullptr;
        QAbstractButton* empty = box.addButton(tr("Empty this song"), QMessageBox::DestructiveRole);
        QAbstractButton* cancel = box.addButton(QMessageBox::Cancel);
        empty->setObjectName("newEmptyThisSongButton");
        box.setDefaultButton(qobject_cast<QPushButton*>(newSong ? newSong : cancel));
        box.setEscapeButton(cancel);
        box.exec();
        if (newSong && box.clickedButton() == newSong) {
            wizard->trigger();
            return okStatus();
        }
        if (box.clickedButton() != empty) {
            statusBar()->showMessage(tr("Nothing changed: the song is as it was."));
            return Status::fail("new.cancelled", "the song was not emptied");
        }
    }
    if (!askAboutRecordedTake(TakeAt::Opening).ok()) return Status::fail("new.cancelled", "the song was not emptied");  // MG-4499
    if (!doc_->attached() && doc_->dirty()) {  // MG-1672: never replace unsaved changes without an answer
        QString asked;
        const int answer = newSongDecider_ ? askAboutShownSong(newSongDecider_, asked) : 2;
        const Status saved = answer == 0 ? saveSongAskedAbout(asked) : okStatus();
        if (answer == 2 || !saved.ok()) {
            const bool songChanged = !saved.ok() && saved.error().code == "save.song_changed";  // MG-4434: then it is not as it was
            statusBar()->showMessage(songChanged ? notSavedText(saved.error(), tr("Nothing was replaced.")) : tr("Nothing changed: the song is as it was."));
            return Status::fail("new.cancelled", "the song was not emptied");
        }
    }
    const bool saved = !doc_->attached() && !doc_->dirty();
    if (const Status st = replaceSong(Composition{}, tr("New")); !st.ok()) return st;
    // MG-4349: after Discard the question stays, because only Undo still has the discarded song and opening another ends Undo.
    untouchedNewSong_ = saved ? doc_->revisionToken() : QString();
    return okStatus();
}

// MG-4399: a paid request of the composer session is under way. The question of the other AI windows (MG-4260). After "stop" the
// window closes when the run has ended, so what arrived is stored or asked about first. True: nothing (more) to wait for.
// MG-4443: the same for an AI action on a selection that asks a model, in one question. A stand-in is waited for without one.
// MG-4441: and for a plan request of Compose with AI; one that is held back costs nothing, so it is stopped without the question.
bool MainWindow::mayStopSessionRequest() {
    auto* flow = findChild<AiSongFlow*>();
    // MG-4936: a Claude Code send that is still in its own window, for example for a song from the brief. An answer that came
    // before the stop keeps the studio open.
    for (auto* send : findChildren<CliSendPreviewDialog*>()) {
        if (!send->sendRuns()) continue;
        if (!closesWhenSendEnds_ && !askToStopRequests()) {
            statusBar()->showMessage(tr("Not closed: an AI request is running."));
            return false;
        }
        if (!closesWhenSendEnds_) {
            closesWhenSendEnds_ = true;
            if (flow) flow->cancelUnrecorded();
            connect(send, &QObject::destroyed, this, [this, outcome = send->sharedOutcome()] {
                closesWhenSendEnds_ = false;
                if (*outcome && (*outcome)->response.ok) statusBar()->showMessage(tr("Not closed: an AI answer isn't saved in the song."));
                else close();
            }, Qt::QueuedConnection);
            if (send->sendRuns()) send->pressStop();
        }
        statusBar()->showMessage(tr("The studio closes when the AI request has stopped."));
        return false;
    }
    auto* session = session_ ? session_->service() : nullptr;
    // MG-5292: until its end is told, the window doesn't know yet of an answer that the song couldn't store.
    const auto goesOn = [](ComposerSessionService* s) { return s->isRunning() || s->endNotToldYet(); };
    if (session && !goesOn(session)) session = nullptr;
    QPointer<ContextActionDialog> action;
    for (auto* dlg : findChildren<ContextActionDialog*>())
        if (dlg->requestRuns()) action = dlg;
    const auto runningPlan = [this, flow] { return flow && !sessionEnds_ && flow->paidRequestRuns() ? flow : nullptr; };
    auto* plan = runningPlan();
    if (!session && !action && !plan) return true;
    if (closesWhenRunEnds_) {  // pressed again while it stops: the window waits, as the other AI windows do
        statusBar()->showMessage(tr("The studio closes when the AI request has stopped."));
        return false;
    }
    const bool paid = (session && session->paidRequestRuns()) || (action && action->paidRequestRuns()) || (plan && !plan->requestHeldBack());
    const bool ends = session && (session->endsBeforeClose() || (!sessionEnds_ && session->endNotToldYet()));
    if (!paid && !action && !ends && !plan) return true;
    if (paid && !askToStopRequests()) {
        statusBar()->showMessage(tr("Not closed: an AI request is running."));
        return false;
    }
    if ((!paid && !ends) || (session && !goesOn(session))) session = nullptr;  // a stand-in's run ends with the song, as before
    plan = runningPlan();  // it may have ended, or started after its pause, while the question was open
    if (!session && !action && !plan) return true;
    closesWhenRunEnds_ = true;
    if (flow) flow->cancelUnrecorded();
    auto* waiting = new QObject(this);
    const auto closeWhenEnded = [this, waiting, session, action, plan, goesOn] {
        if (!closesWhenRunEnds_ || (session && goesOn(session)) || (action && action->requestRuns()) || (plan && plan->paidRequestRuns())) return;
        waiting->deleteLater();
        closesWhenRunEnds_ = false;
        close();
    };
    if (session) connect(session, &ComposerSessionService::updated, waiting, closeWhenEnded, Qt::QueuedConnection);
    const auto ended = [this, waiting, closeWhenEnded](bool answersKept, const QString& why) {
        if (answersKept) return closeWhenEnded();
        if (!closesWhenRunEnds_) return;
        waiting->deleteLater();
        closesWhenRunEnds_ = false;
        statusBar()->showMessage(why);
    };
    if (action)
        connect(action, &ContextActionDialog::requestEnded, waiting, [ended](bool answersKept) {
            ended(answersKept, tr("Not closed: an AI answer isn't saved in the song."));
        }, Qt::QueuedConnection);
    if (plan)
        connect(plan, &AiSongFlow::requestEnded, waiting, [ended](bool answersKept) {
            ended(answersKept, tr("Not closed: an answer of the AI is only in this window."));
        }, Qt::QueuedConnection);
    if (session && session->isRunning()) session->endForClose();
    if (action) action->cancelRequest();
    if (plan) plan->cancel();
    statusBar()->showMessage(tr("The studio closes when the AI request has stopped."));
    return false;
}

namespace {
// MG-4850: the first key or press after the end of a Windows session was announced: the person is back, so it was called off.
class PersonIsBack : public QObject {
public:
    PersonIsBack(QObject* parent, std::function<void()> then) : QObject(parent), then_(std::move(then)) {}
    bool eventFilter(QObject*, QEvent* e) override {
        const auto t = e->type();
        if (then_ && (t == QEvent::KeyPress || t == QEvent::MouseButtonPress || t == QEvent::NonClientAreaMouseButtonPress || t == QEvent::TouchBegin)) {
            std::exchange(then_, nullptr)();
            deleteLater();
        }
        return false;
    }

private:
    std::function<void()> then_;
};
}  // namespace

struct MainWindow::StudioBatch {
    QPointer<QObject> owner;
    QString folder;
    BatchLeft left;
    bool stopAsked = false, held = false;  // held: Stop or Pause was asked
    std::function<void()> stop, pause, holdPause;  // holdPause: in memory alone
    std::function<void(std::function<void()>)> whenEnded;  // once, after the songs under way have ended
    std::function<void(QObject*, std::function<void()>)> whenChanged;  // while the object lives
    std::function<QString()> note;  // why the file of a Stop or Pause could not be written, or ""
};

std::vector<MainWindow::StudioBatch> MainWindow::batchesGoing() {
    static constexpr auto once = static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::SingleShotConnection);
    std::vector<StudioBatch> out;
    if (FactoryAskView* v = shell_ ? shell_->factoryAskView() : nullptr; v && v->running())
        out.push_back({v, v->runDir(), v->left(), v->stopAsked(), v->stopAsked() || v->pauseAsked(), [v] { (void)v->stop(); }, [v] { (void)v->pause(); }, [v] { v->holdPause(); },
                       [this, v](std::function<void()> f) { connect(v, &FactoryAskView::runFinished, this, [f = std::move(f)] { f(); }, once); },
                       [v](QObject* by, std::function<void()> f) { connect(v, &FactoryAskView::batchChanged, by, std::move(f)); }, [v] { return v->askedNote(); }});
    for (FactoryRunPage* p : findChildren<FactoryRunPage*>())  // also when its panel floats or was never shown in this window
        if (p->running())
            out.push_back({p, p->runFolder(), p->left(), p->stopAsked(), p->stopAsked() || p->pauseAsked(), [p] { (void)p->stop(); }, [p] { (void)p->pause(); }, [p] { p->holdPause(); },
                           [this, p](std::function<void()> f) { connect(p, &FactoryRunPage::finished, this, [f = std::move(f)] { f(); }, once); },
                           [p](QObject* by, std::function<void()> f) { connect(p, &FactoryRunPage::batchChanged, by, std::move(f)); }, [p] { return p->askedNote(); }});
    return out;
}

// MG-4850 (ruling 325): Windows ends the session. No further song is sent, nobody is asked, and it is a Pause, so that the batch can go
// on another day. When the person calls the end of the session off, closing asks again from the first key or press, or a minute later.
void MainWindow::holdBatchesAtSessionEnd() {
    const auto going = batchesGoing();
    for (const auto& b : going)
        if (!b.held) b.holdPause();  // all of them first: a slow folder of one batch lets no song of another go out
    for (const auto& b : going)
        if (!b.held) b.pause();
    if (auto settings = shell_ ? shell_->userSettings() : nullptr) {  // nobody is asked, so the next start of the studio names them
        const auto keep = [&](const QString& folder, bool runPage) {
            if (rememberHeldBatch(*settings, folder, runPage)) heldAtSessionEnd_.emplace_back(folder, runPage);
        };
        for (const auto& b : going) keep(b.folder, qobject_cast<FactoryRunPage*>(b.owner.data()) != nullptr);
        if (FactoryAskView* v = shell_->factoryAskView(); v && v->waitsForPerson()) keep(v->runDir(), false);
    }
    sessionEnds_ = true;
    const auto calledOff = [this] {  // the session goes on, so the next start says nothing about its end
        sessionEnds_ = false;
        const auto kept = std::exchange(heldAtSessionEnd_, {});
        if (auto settings = shell_ && !kept.empty() ? shell_->userSettings() : nullptr)
            for (const auto& [folder, runPage] : kept) forgetHeldBatch(*settings, folder, runPage);
    };
    delete sessionEndWatch_.data();  // the minute of an earlier log-off that was called off doesn't end this one
    auto* back = new PersonIsBack(this, calledOff);
    sessionEndWatch_ = back;
    qApp->installEventFilter(back);
    // The minute only brings the question back. A log-off can take longer, so the folders stay kept until the person is there.
    QTimer::singleShot(sessionEndWaitMs_, back, [this] { sessionEnds_ = false; });
}

// MG-4850 (rulings 315 and 319): the studio never closes on a batch of songs without asking, and it closes when the songs that have
// already started have ended.
bool MainWindow::mayStopBatch() {
    auto going = batchesGoing();
    std::vector<BatchLeft> unasked;
    for (const auto& b : going)
        if (!b.stopAsked) unasked.push_back(b.left);
    if (sessionEnds_ && std::all_of(going.begin(), going.end(), [](const StudioBatch& b) { return b.held; })) return true;  // never held up
    FactoryAskView* view = shell_ ? shell_->factoryAskView() : nullptr;
    if (view && view->waitsForPerson() && !askWaitingBatchClose(this, view->left(), QDir::toNativeSeparators(view->runDir()))) {
        statusBar()->showMessage(tr("Not closed: a batch of songs waits for you."));
        return false;
    }
    going = batchesGoing();  // one may have ended while that question was open
    if (going.empty()) return true;
    if (!unasked.empty()) {
        if (askBatchClose(this, unasked, true) != BatchCloseAnswer::StopAfterCurrent) {
            statusBar()->showMessage(tr("Not closed: a batch of songs is being made."));
            return false;
        }
        going = batchesGoing();  // one may have ended while the question was open
        for (const auto& b : going) b.stop();  // MG-4852: it holds in memory, whatever the folder does
        if (going.empty()) return true;
    }
    int songs = 0;
    for (const auto& b : going) songs += b.left.going;
    if (!closesWhenBatchEnds_) {
        closesWhenBatchEnds_ = true;
        for (const auto& b : going)
            b.whenEnded([this] {
                if (!std::exchange(closesWhenBatchEnds_, false)) return;
                const QScopedValueRollback<bool> after(closesAfterBatch_, true);
                close();  // with another batch still going it waits again
            });
        auto* waits = new QObject(this);  // Continue on the Run page ends the Stop: then the studio stays open
        for (const auto& b : going)
            b.whenChanged(waits, [this, waits] {
                if (closesWhenBatchEnds_) {
                    const auto now = batchesGoing();
                    if (std::all_of(now.begin(), now.end(), [](const StudioBatch& n) { return n.stopAsked; })) return;
                    closesWhenBatchEnds_ = false;
                    statusBar()->showMessage(tr("The studio stays open, because you pressed Continue. Close it again when you want to leave."));
                }
                waits->deleteLater();
            });
    }
    QString said = tr("The studio closes when the batch has stopped. %1").arg(batchStartedText(songs));
    for (const auto& b : going)
        if (const QString note = b.note(); !note.isEmpty()) said += QLatin1Char(' ') + note;  // MG-4852: the reason, here too
    statusBar()->showMessage(said);
    return false;
}

bool MainWindow::askToStopRequests() {
    QMessageBox box(QMessageBox::Warning, tr("The AI is still working"),
                    tr("A paid request to the AI is still running. If you stop it, it may be charged all the same, and its answer may not "
                       "arrive. You will be asked about every answer that has arrived."), QMessageBox::NoButton, this);
    box.setObjectName("sessionRequestRunsBox");
    auto* stop = box.addButton(tr("Stop the request and close"), QMessageBox::DestructiveRole);
    auto* keep = box.addButton(tr("Keep the window open"), QMessageBox::RejectRole);
    box.setDefaultButton(keep);
    box.setEscapeButton(keep);
    box.exec();
    return box.clickedButton() == stop;
}

// MG-4399: a paid answer of the composer session that the song does not hold. One more try to save it, then the question of the
// other AI windows (MG-4260). During a run too: an answer that arrived and could not be stored.
bool MainWindow::mayLoseSessionAnswer() {
    auto* session = session_ ? session_->service() : nullptr;
    if (!session || (!session->isRunning() && session->unsavedAnswers() == 0 && session->unstoredRejections() == 0)) return true;
    const bool answersSaved = [&] {
        auto* song = doc_->workspaceService();
        const ws::SharedWriteWait shared(song ? &song->store() : nullptr, &closeWait_);  // MG-5402: not shared while the question is open
        return session->saveUnsavedAnswers() || session->unsavedAnswers() == 0;  // an offline session's changes are not asked about
    }();
    const int rejections = session->unstoredRejections();  // MG-2900
    if (answersSaved && rejections == 0) return true;
    QStringList lost;
    if (!answersSaved)
        lost << tr("%n change(s) of the composer session's last AI answer could not be saved in the song. If you close the studio now, "
                   "they are lost.", nullptr, session->unsavedAnswers());
    if (rejections == 1)
        lost << tr("1 rejection of a change of the composer session could not be saved in the song. If you close the studio now, the change may "
                   "wait for your approval again.");
    else if (rejections > 1)
        lost << tr("%1 rejections of changes of the composer session could not be saved in the song. If you close the studio now, the changes may "
                   "wait for your approval again.").arg(rejections);
    QMessageBox box(QMessageBox::Warning, answersSaved ? tr("A rejection isn't saved") : tr("The AI's answer isn't saved"),
                    lost.join(QStringLiteral("\n\n")), QMessageBox::NoButton, this);
    box.setObjectName("sessionAnswerDropBox");
    box.setInformativeText(answersSaved ? tr("Go back lets you save the song and try again.")
                           : session->isRunning() ? tr("Go back lets the run finish; then you can approve them.")
                                                  : tr("Go back lets you approve them, or save the song and try again."));
    auto* discard = box.addButton(!answersSaved ? tr("Discard the answer")
                                          : rejections == 1 ? tr("Close without saving it") : tr("Close without saving them"), QMessageBox::DestructiveRole);
    auto* back = box.addButton(tr("Go back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);
    box.setEscapeButton(back);
    box.exec();
    return box.clickedButton() == discard;
}

void MainWindow::showTakeReview() {
    if (!takeReview_) takeReview_ = new TakeReviewDialog(recorder_, this);
    takeReview_->refresh();
    takeReview_->show();
    takeReview_->raise();
}

// MG-4461, MG-4499: a take that waits is stored nowhere, so closing and opening ask first. A recording that still runs is stopped; without
// a note there is nothing to ask about.
Status MainWindow::askAboutRecordedTake(TakeAt at) {
    takeKeptOnTheWay_ = false;
    if (!recorder_) return okStatus();
    if (recorder_->recording()) (void)recorder_->stop();
    if (!recorder_->hasPendingTake()) return okStatus();
    const bool closing = at == TakeAt::Closing;
    const int notes = int(recorder_->pendingTake().size());  // gate 12 list, B11 (decision 476): one form for one note, one for several
    const QString track = recorder_->takeTrackName();
    const QString text =
        notes == 1 ? (closing ? tr("1 recorded note for the track %1 is only in this window. If you close the studio now without keeping it, it is lost.")
                              : tr("1 recorded note for the track %1 is only in this window. If you open another song now without keeping it, it is lost.")).arg(track)
                   : (closing ? tr("%1 recorded notes for the track %2 are only in this window. If you close the studio now without keeping them, they are lost.")
                              : tr("%1 recorded notes for the track %2 are only in this window. If you open another song now without keeping them, they are lost."))
                         .arg(notes).arg(track);
    QWidget* over = QApplication::activeModalWidget();  // the start screen or the new-song wizard, when it is open
    QMessageBox box(QMessageBox::Warning, tr("A recording isn't decided yet"), text, QMessageBox::NoButton, over ? over : this);
    box.setObjectName("recordedTakeDropBox");
    auto* keep = box.addButton(tr("Keep recording"), QMessageBox::AcceptRole);
    auto* discard = box.addButton(tr("Discard recording"), QMessageBox::DestructiveRole);
    auto* back = box.addButton(tr("Go back"), QMessageBox::RejectRole);
    box.setDefaultButton(back);
    box.setEscapeButton(back);
    box.exec();
    QString why;
    if (box.clickedButton() == discard) {
        recorder_->discard();
    } else if (box.clickedButton() != keep || !recorder_->keep(false, 0, 0, &why)) {  // kept as played, as the review window does it
        showTakeReview();
        const QString said = (closing ? tr("Not closed: %1") : tr("Nothing was opened: %1"))
                                 .arg(why.isEmpty() ? tr("a recording waits for your decision.") : tr("the recording was not kept: %1").arg(why));
        statusBar()->showMessage(said);
        return Status::fail("doc.open.cancelled", said.toStdString());
    }
    takeKeptOnTheWay_ = box.clickedButton() == keep;
    if (takeReview_) takeReview_->close();
    return okStatus();
}

// MG-4802: an answer of a paid Compose that has no file: it was refused by a safety check, or the write failed. The question of the
// other AI windows (MG-4260), with the answer in view.
// When the studio has only waited for a batch since the person gave these answers up (MG-4850), it asks about newer ones only.
bool MainWindow::mayLosePlans() {
    const auto same = [](const KeptPlan& a, const KeptPlan& b) { return a.when == b.when && a.text == b.text; };
    if (closesAfterBatch_ && std::all_of(unsavedPlans_.begin(), unsavedPlans_.end(), [&](const KeptPlan& p) {
            return std::any_of(plansGivenUp_.begin(), plansGivenUp_.end(), [&](const KeptPlan& g) { return same(p, g); });
        }))
        return true;
    plansGivenUp_.clear();
    if (!unsavedPlans_.empty() && !showKeptPlans()->mayClose()) return false;
    plansGivenUp_ = unsavedPlans_;
    return true;
}

void MainWindow::closeEvent(QCloseEvent* e) {
    // MG-4803: an answer that the person let go is gone only when the window does close; a later question may keep it open.
    const auto gone = qScopeGuard([this, e] {
        if (!e->isAccepted()) return;
        for (AiVerbPanel* panel : findChildren<AiVerbPanel*>()) panel->answersLetGo();
        (void)ai::apiroute::saveKeptRecordLines(verbApiFolder(opt_.settingsFile), kWindowRecordWait);  // MG-5228: the last try
    });
    // MG-5402: while another program holds the song, the writes of this close wait for it together, not each for itself. After
    // every question they have the whole time again: a question blocks this window, and its end is told by WindowUnblocked.
    // Edits that still wait for their save when a question opens go into the file of the kept edits, in case the program is ended there.
    closeWait_.renew();
    struct Answered final : QObject {
        Answered(ws::WriteWait& w, StudioDocument& d) : wait(w), doc(d) {}
        bool eventFilter(QObject*, QEvent* event) override {
            if (event->type() == QEvent::WindowUnblocked) wait.renew();
            if (event->type() == QEvent::WindowBlocked) doc.keepWaitingEdits();
            return false;
        }
        ws::WriteWait& wait;
        StudioDocument& doc;
    } answered(closeWait_, *doc_);
    installEventFilter(&answered);
    if (QWindow* native = windowHandle()) native->installEventFilter(&answered);  // it is told first; a second renew changes nothing
    const auto openAgain = qScopeGuard([this, before = doc_->setClosing(true)] { (void)doc_->setClosing(before); });
    if (!sessionEnds_ && doc_->hasPendingEdits()) {  // also in that file while the window stands still and waits for the song
        const auto from = closeWait_.now();
        if (doc_->heldWhileClosing()) doc_->keepWaitingEdits();
        closeWait_.waited(closeWait_.now() - from);
    }
    // MG-3939, MG-4260: a paid AI reply that only this window holds. Asked before anything is closed, so that "Go back" leaves
    // everything open.
    for (AiVerbPanel* panel : findChildren<AiVerbPanel*>())
        if (!panel->mayLoseReply()) {
            if (panel->closesWhenStopped())  // the person stopped a running request: close again when it has ended
                connect(panel, &AiVerbPanel::readyToClose, this, &QWidget::close,
                        static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::UniqueConnection | Qt::SingleShotConnection));
            statusBar()->showMessage(panel->closesWhenStopped() ? tr("The studio closes when the AI request has stopped.")
                                                                : tr("Not closed: an AI request is running, or an AI reply is only in this window."));
            e->ignore();
            return;
        }
    if (!mayStopSessionRequest()) {  // MG-4399
        e->ignore();
        return;
    }
    if (auto* flow = findChild<AiSongFlow*>()) flow->cancelUnrecorded();  // MG-4441: the questions below must not let it leave
    for (auto* action : findChildren<ContextActionDialog*>())  // MG-4448: after the request of an action, before the session's answer
        if (!sessionEnds_ && !action->mayLoseAnswer(&closeWait_)) {
            statusBar()->showMessage(tr("Not closed: an AI answer isn't saved in the song."));
            e->ignore();
            return;
        }
    // MG-5292: an answer that the song could not store, in the Session tab or in Compose with AI. Nobody is asked when Windows ends the session.
    auto* plans = findChild<AiSongFlowPanel*>();
    if (!sessionEnds_ && ((session_ && !session_->mayLoseAnswer()) || (plans && !plans->mayLoseAnswer()))) {
        statusBar()->showMessage(tr("Not closed: an answer of the AI is only in this window."));
        e->ignore();
        return;
    }
    if (!mayLoseSessionAnswer()) {
        const bool rejection = session_->service()->unsavedAnswers() == 0;  // MG-2900: only that waits, also during a run
        statusBar()->showMessage(rejection ? tr("Not closed: a rejection isn't saved in the song.") : tr("Not closed: an AI answer isn't saved in the song."));
        e->ignore();
        return;
    }
    if (!mayLosePlans()) {
        statusBar()->showMessage(tr("Not closed: an answer of the AI is only in this window."));
        e->ignore();
        return;
    }
    if (!sessionEnds_ && !mayCloseWithTexts()) {  // MG-4942, MG-5019
        statusBar()->showMessage(tr("Not closed: a text is only in this window."));
        e->ignore();
        return;
    }
    if (!askAboutRecordedTake(TakeAt::Closing).ok()) {
        e->ignore();
        return;
    }
    // MG-3797: closing the studio while the guided tour is open counts as skipping it, so the next start does not repeat it.
    const auto endOpenTour = [this] {
        if (GuidedTourDialog* tour = shell_ ? shell_->guidedTour() : nullptr; tour && tour->isVisible()) tour->close();
    };
    if (shell_) {  // MG-404: the song's view, before the workspace closes
        auto* song = doc_->workspaceService();
        const ws::SharedWriteWait shared(song ? &song->store() : nullptr, &closeWait_);  // MG-5402
        (void)shell_->saveViewSession();
    }
    if (doc_->unsavedEditsKeptAtSessionEnd()) {  // MG-4370: Windows ends the session; the edits are kept, nobody is asked
        endOpenTour();
        saveLayout();
        e->accept();
        return;
    }
    // MG-4850: the last question before the song is closed, so that a person who stays for another reason has not stopped the batch.
    const auto batchStays = [this, e] {
        if (mayStopBatch()) return false;
        e->ignore();
        return true;
    };
    if (doc_->attached()) {  // MG-345: stop dispatch, store edits, interrupt running tasks, record the close
        if (batchStays()) return;
        const auto stopDispatch = [this] {
            if (session_ && session_->service()->isRunning()) session_->service()->cancel();
        };
        QString summary;
        const QScopedValueRollback<bool> closing(closing_, true);
        Status st = doc_->shutdown(stopDispatch, &summary, true, &closeWait_);
        closeRecoveryCopy_.clear();
        // RP-178 F2-01: while the save keeps failing the window closes only on the explicit "close anyway (discard)"
        // answer. After kMaxCloseQuestions answers in one close attempt the close is refused and the unsaved changes
        // stay in this window (never a silent close that drops them).
        constexpr int kMaxCloseQuestions = 5;
        for (int asked = 0; !st.ok(); ++asked) {
            if (st.error().code == "ws.shutdown.taken_back") {  // MG-3934: the notice names the edits; the next close leaves
                e->ignore();
                return;
            }
            closeFailureReason_ = summary;
            const QString message = QString::fromStdString(st.error().message);
            if (!message.isEmpty() && !closeFailureReason_.contains(message))
                closeFailureReason_ = closeFailureReason_.isEmpty() ? message : tr("%1 (%2)").arg(closeFailureReason_, message);
            if (asked >= kMaxCloseQuestions) {
                statusBar()->showMessage(tr("Not closed: saving still fails (%1). Your unsaved changes are kept in this window; "
                                            "use Edit > Save Recovery Copy... or close again.")
                                             .arg(closeFailureReason_));
                e->ignore();
                return;
            }
            const int d = closeDecider_ ? closeDecider_() : 2;  // 0 retry, 1 close anyway (discard), 2 cancel, 3 recovery copy
            if (d == 1) {  // closed without a normal-close record: recovery is offered on reopen
                doc_->giveUpUnsavedEdits();  // MG-4370: the person gave these edits up; they are not offered again
                break;
            }
            if (d == 3) {
                QString written;
                if (saveRecoveryCopyInteractive(&written)) closeRecoveryCopy_ = written;
                continue;  // asked again: the save itself still failed
            }
            if (d != 0) {
                statusBar()->showMessage(tr("Not closed: %1").arg(closeFailureReason_));
                e->ignore();
                return;
            }
            closeWait_.renew();  // MG-5402: each Retry has its own waiting time
            st = doc_->shutdown(stopDispatch, &summary, true, &closeWait_);
        }
        endOpenTour();
        closed_ = true;  // MG-4379: damage met by this last write is told at the next start
        saveLayout();
        e->accept();
        return;
    }
    if (doc_->dirty() && closeDecider_) {
        QString asked;
        const int answer = askAboutShownSong(closeDecider_, asked);
        const Status saved = answer == 0 ? saveSongAskedAbout(asked) : okStatus();
        if (!saved.ok()) statusBar()->showMessage(notSavedText(saved.error(), tr("The studio stays open.")));
        if (answer == 2 || !saved.ok()) {
            e->ignore();
            return;
        }
    }
    if (batchStays()) return;
    doc_->clearJournal();  // clean shutdown; MG-345: only the journal this window wrote
    endOpenTour();
    closed_ = true;
    saveLayout();
    e->accept();
}

void MainWindow::openCliKeptReplies() {
    auto* d = findChild<CliKeptRepliesDialog*>();
    if (!d || !d->isVisible()) d = new CliKeptRepliesDialog(this);  // a closed one is about to be deleted
    const ws::WorkspaceService* song = doc_->workspaceService();
    d->showReplies(QDir(doc_->studioDataFolder()).filePath(QStringLiteral("claude-cli")), song ? song->info().id.str() : std::string());
    d->show();
    d->raise();
    d->activateWindow();
}

void MainWindow::openTranscriptControls() {
    std::shared_ptr<ws::TranscriptPort> port = transcriptPort_;
    bool readOnly = false;
    if (!port) {  // MG-4207: a port over the open song, built on demand
        auto shared = [](StudioDocument::WorkerStoreFactory f) {
            return [f]() -> Result<std::shared_ptr<ws::WorkspaceStore>> {
                auto st = f();
                if (!st.ok()) return st.error();
                return std::shared_ptr<ws::WorkspaceStore>(std::move(st).take());
            };
        };
        if (auto w = doc_->workerStoreFactory()) {
            port = std::make_shared<ws::OpenOnUseTranscriptPort>(shared(w));
        } else if (auto r = doc_->readStoreFactory()) {
            port = std::make_shared<ws::OpenOnUseTranscriptPort>(shared(r), true);
            readOnly = true;
        }
    }
    if (!port) {
        statusBar()->showMessage(tr("No song is open. A song keeps transcripts of its AI requests only when you switched them on: open the song, then choose Tools > Transcripts. "
                                    "Transcripts outside songs are set and deleted in View > Panels > Provider studio, under \"Transcripts and sharing\"."));  // MG-4283, MG-4207
        return;
    }
    TranscriptControlsDialog dlg(*port, this);
    if (const auto* song = doc_->workspaceService()) {
        const auto folder = verbApiFolder(opt_.settingsFile);
        const std::string id = song->info().id.str();
        dlg.setRecordsDeleted([this, id] { songAiExchangesDeleted(id); });  // MG-4776
        dlg.setRecordsOutside([folder, id] { return recordsOutsideSong(folder, folder.parent_path() / "claude-cli", id); });  // MG-5040
    }
    const auto cipher = qt::makePlatformTranscriptCipher();
    dlg.setEncryptionAvailable(cipher && cipher->scheme() != "unavailable");
    if (readOnly) dlg.setReadOnly(true, tr("This song is open read-only here (another window or program edits it); transcripts can only be listed."));
    dlg.exec();
}

bool MainWindow::composeWithAi() { return shell_ ? shell_->composeWithAi() : false; }

Status MainWindow::runAutosave() {
    if (!doc_->dirty() || askingRecovery_) return okStatus();
    Status st = doc_->autosave();
    if (st) {
        // A good write ends the streak: the label and a failure message still on the status bar are cleared.
        if (autosaveFailing_ && statusBar()->currentMessage().startsWith(tr("Autosave failed:"))) statusBar()->clearMessage();
        autosaveFailing_ = false;
        autosaveLabel_->clear();
        delete autosaveTooLarge_.data();  // MG-4922: the song is protected again
        autosaveTooLargeTold_ = false;
        return st;
    }
    const bool tooLarge = st.error().code == "journal.too_large";
    autosaveLabel_->setText(tooLarge ? tr("Autosave off: the song is too large") : tr("Autosave failed"));
    if (tooLarge) {  // MG-4922: another try can't help, so it is said once, in a window that stops nothing
        if (!autosaveTooLargeTold_) {
            auto* box = new QMessageBox(QMessageBox::Warning, tr("Autosave is off for this song"),
                                                tr("This song is too large for the autosave: %1.\n\nFrom now on your changes are not protected. If the studio or the "
                                                   "computer stops, they are lost. Make the song smaller. The autosave goes on by "
                                                   "itself when the song is small enough.")
                                                    .arg(QString::fromStdString(st.error().message)),
                                                QMessageBox::Ok, this);
            box->setObjectName(QStringLiteral("autosaveTooLargeNotice"));
            box->setTextFormat(Qt::PlainText);
            box->setAttribute(Qt::WA_DeleteOnClose);
            box->setModal(false);
            box->show();
            autosaveTooLarge_ = box;
        }
        autosaveTooLargeTold_ = autosaveFailing_ = true;
        return st;
    }
    if (!autosaveFailing_) {  // MG-3913: once per failure streak, never a dialog
        autosaveFailing_ = true;
        statusBar()->showMessage(tr("Autosave failed: %1. The song is not saved in the recovery journal; save it with File > Save.")
                                     .arg(QString::fromStdString(st.error().message)));
    }
    return st;
}

}  // namespace mg::gui
