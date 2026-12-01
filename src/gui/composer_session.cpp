// Composer session panel (MG-221). See composer_session.h.
#include "composer_session.h"

#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "consentdialog.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace mg::gui {

namespace {

QString q(const std::string& s) { return QString::fromStdString(s); }

const char* kSessionSeedPlan = "MGL 1\nCOMPOSITION \"Composer session\"\nTEMPO 120\nSECTION A 4 BARS\nTRACK P { ENGINE pad_voice_led; ROLE pad }\n";

std::optional<mgl::Project> compilePlan(const QString& text, QString* why) {
    auto parsed = mgl::parseText(text.toStdString());
    if (!parsed.ok()) {
        *why = parsed.diagnostics.empty() ? QStringLiteral("the plan does not parse") : q(mgl::formatDiagnostic(parsed.diagnostics.front()));
        return std::nullopt;
    }
    mgl::Project p;
    p.plan = *parsed.document;
    auto c = mgl::compile(p.plan);
    if (!c.ok()) {
        *why = c.diagnostics.empty() ? QStringLiteral("the plan does not compile") : q(mgl::formatDiagnostic(c.diagnostics.front()));
        return std::nullopt;
    }
    p.score = *c.composition;
    return p;
}

QTableWidget* makeTable(QWidget* parent, const QStringList& headers, const QString& name, const QString& accessible) {
    auto* t = new QTableWidget(0, static_cast<int>(headers.size()), parent);
    t->setHorizontalHeaderLabels(headers);
    t->setObjectName(name);
    t->setAccessibleName(accessible);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->horizontalHeader()->setStretchLastSection(true);
    t->verticalHeader()->setVisible(false);
    t->setCornerButtonEnabled(false);
    for (auto* b : t->findChildren<QAbstractButton*>()) b->setAccessibleName(accessible + QObject::tr(" (corner)"));  // internal corner button
    return t;
}

}  // namespace

ComposerSessionPanel::ComposerSessionPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("composerSessionPanel");
    setAccessibleName(tr("Composer session"));
    auto* root = new QVBoxLayout(this);

    auto* briefBox = new QGroupBox(tr("Brief"), this);
    briefBox->setAccessibleName(tr("Session brief"));
    auto* form = new QFormLayout(briefBox);
    genre_ = new QComboBox(briefBox);
    genre_->setObjectName("sessionGenre");
    genre_->setAccessibleName(tr("Genre"));
    genre_->addItem(tr("(lead composer chooses)"), QString());
    for (const auto& p : gen::genrePresets()) genre_->addItem(q(p.id), q(p.id));
    duration_ = new QSpinBox(briefBox);
    duration_->setObjectName("sessionDuration");
    duration_->setAccessibleName(tr("Duration in seconds"));
    duration_->setRange(10, 1200);
    duration_->setValue(60);
    seed_ = new QSpinBox(briefBox);
    seed_->setObjectName("sessionSeed");
    seed_->setAccessibleName(tr("Seed"));
    seed_->setRange(1, 1000000);
    seed_->setValue(1);
    form->addRow(tr("Genre"), genre_);
    form->addRow(tr("Duration (s)"), duration_);
    form->addRow(tr("Seed"), seed_);
    root->addWidget(briefBox);

    auto* budgetBox = new QGroupBox(tr("Budgets and provider"), this);
    budgetBox->setAccessibleName(tr("Session budgets and provider"));
    auto* bform = new QFormLayout(budgetBox);
    steps_ = new QSpinBox(budgetBox);
    steps_->setObjectName("sessionMaxSteps");
    steps_->setAccessibleName(tr("Maximum role steps"));
    steps_->setRange(1, orch::kMaxSessionSteps);
    steps_->setValue(16);
    calls_ = new QSpinBox(budgetBox);
    calls_->setObjectName("sessionProviderCalls");
    calls_->setAccessibleName(tr("Maximum provider calls per session"));
    calls_->setRange(0, 32);
    calls_->setValue(4);
    useProvider_ = new QCheckBox(tr("Use the selected provider (asks for consent; offline otherwise)"), budgetBox);
    useProvider_->setObjectName("sessionUseProvider");
    useProvider_->setAccessibleName(tr("Use the selected provider"));
    useProvider_->setChecked(false);  // offline by default
    bform->addRow(tr("Role steps"), steps_);
    bform->addRow(tr("Provider calls"), calls_);
    bform->addRow(useProvider_);
    root->addWidget(budgetBox);

    auto* buttons = new QHBoxLayout();
    auto button = [&](const QString& text, const QString& name, const QString& accessible) {
        auto* b = new QPushButton(text, this);
        b->setObjectName(name);
        b->setAccessibleName(accessible);
        buttons->addWidget(b);
        return b;
    };
    startBrief_ = button(tr("Start from brief"), "sessionStartBrief", tr("Start a composer session from the brief"));
    startPlan_ = button(tr("Start from MGL plan"), "sessionStartPlan", tr("Start a composer session on the current MGL plan"));
    cancel_ = button(tr("Cancel"), "sessionCancel", tr("Cancel the composer session"));
    approve_ = button(tr("Approve"), "sessionApprove", tr("Approve the selected change"));
    reject_ = button(tr("Reject"), "sessionReject", tr("Reject the selected change"));
    root->addLayout(buttons);

    plan_ = new QLabel(tr("No session"), this);
    plan_->setObjectName("sessionPlan");
    plan_->setAccessibleName(tr("Session plan and role order"));
    plan_->setWordWrap(true);
    root->addWidget(plan_);
    proposals_ = makeTable(this, {tr("Id"), tr("Role"), tr("Stage"), tr("Decision"), tr("Status"), tr("Pending"), tr("Bars and tracks"), tr("Summary")},
                           "sessionProposals", tr("Proposed changes"));
    root->addWidget(proposals_, 2);
    findings_ = makeTable(this, {tr("Id"), tr("Role"), tr("Code"), tr("Severity"), tr("Bars"), tr("Tracks"), tr("Finding")}, "sessionFindings",
                          tr("Role findings"));
    root->addWidget(findings_, 2);
    budget_ = new QLabel(this);
    budget_->setObjectName("sessionBudget");
    budget_->setAccessibleName(tr("Budget usage"));
    root->addWidget(budget_);
    log_ = new QPlainTextEdit(this);
    log_->setObjectName("sessionLog");
    log_->setAccessibleName(tr("Session run log"));
    log_->setReadOnly(true);
    root->addWidget(log_, 1);
    statusLabel_ = new QLabel(this);
    statusLabel_->setObjectName("sessionStatus");
    statusLabel_->setAccessibleName(tr("Session status"));
    statusLabel_->setWordWrap(true);
    root->addWidget(statusLabel_);

    watcher_ = new QFutureWatcher<void>(this);
    connect(watcher_, &QFutureWatcher<void>::finished, this, [this] {
        refreshViews();
        emit sessionUpdated();
    });
    connect(startBrief_, &QPushButton::clicked, this, [this] { startFromBrief(); });
    connect(startPlan_, &QPushButton::clicked, this, [this] { startFromPlan(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancel(); });
    connect(approve_, &QPushButton::clicked, this, [this] { approveRow(proposals_->currentRow()); });
    connect(reject_, &QPushButton::clicked, this, [this] { rejectRow(proposals_->currentRow()); });
    setStatus(tr("Offline by default. Start a session from a brief or from the current MGL plan."));
    refreshViews();
}

ComposerSessionPanel::~ComposerSessionPanel() {
    if (coordinator_) coordinator_->cancel();
    watcher_->waitForFinished();
}

bool ComposerSessionPanel::isRunning() const { return watcher_->isRunning(); }

QString ComposerSessionPanel::statusText() const { return status_; }
QString ComposerSessionPanel::providerModeText() const { return providerMode_; }

void ComposerSessionPanel::setStatus(const QString& s) {
    status_ = s;
    statusLabel_->setText(s);
}

bool ComposerSessionPanel::startFromBrief() {
    if (isRunning()) {
        setStatus(tr("A session is running; cancel it first."));
        return false;
    }
    QString why;
    auto seedProject = compilePlan(QString::fromUtf8(kSessionSeedPlan), &why);
    if (!seedProject) {
        setStatus(tr("Cannot start: %1").arg(why));
        return false;
    }
    orch::CompositionBrief brief;
    const QString g = genre_->currentData().toString();
    if (!g.isEmpty()) brief.genre = g.toStdString();
    brief.durationSeconds = duration_->value();
    brief.title = "Composer session";
    return start(std::move(*seedProject), brief);
}

bool ComposerSessionPanel::startFromPlan() {
    if (isRunning()) {
        setStatus(tr("A session is running; cancel it first."));
        return false;
    }
    const QString text = planSupplier_ ? planSupplier_() : QString();
    if (text.trimmed().isEmpty()) {
        setStatus(tr("Cannot start: there is no MGL plan. Write one in the MGL plan panel or start from a brief."));
        return false;
    }
    QString why;
    auto project = compilePlan(text, &why);
    if (!project) {
        setStatus(tr("Cannot start: %1").arg(why));
        return false;
    }
    return start(std::move(*project), std::nullopt);
}

void ComposerSessionPanel::chooseProvider(orch::SessionConfig& cfg) {
    provider_.reset();
    gated_.reset();
    innerProvider_.reset();
    providerMode_ = "offline";
    if (!useProvider_->isChecked()) return;
    if (!providerSupplier_) {
        setStatus(tr("Offline: no provider is configured."));
        return;
    }
    auto access = providerSupplier_();
    if (!access.provider) {
        setStatus(tr("Offline: provider unavailable (%1).").arg(access.unavailable));
        return;
    }
    innerProvider_ = access.provider;
    if (innerProvider_->capabilities().requiresConsent) {
        if (!consentStore_) {
            setStatus(tr("Offline: provider use needs consent and no consent store is available."));
            innerProvider_.reset();
            return;
        }
        auto scope = consentStore_->grantFor(access.request);
        if (scope == qt::ConsentScope::None) {
            scope = consentPrompter_ ? consentPrompter_(access.request) : [&] {
                ConsentDialog dlg(access.request, this);
                dlg.exec();
                return dlg.chosenScope();
            }();
            if (scope == qt::ConsentScope::None) {
                setStatus(tr("Offline: network use was not allowed; nothing is sent."));
                innerProvider_.reset();
                return;
            }
            consentStore_->grant(access.request, scope);
        }
        gated_ = std::make_shared<qt::ConsentGatedProvider>(*innerProvider_, *consentStore_, access.request);
        provider_ = gated_;
    } else {
        provider_ = innerProvider_;
    }
    cfg.provider = provider_.get();
    providerMode_ = q(provider_->name()) + (provider_->isMock() ? tr(" (mock provider, protocol test, not a real model)") : QString());
}

bool ComposerSessionPanel::start(mgl::Project project, std::optional<orch::CompositionBrief> brief) {
    auto created = orch::CompositionState::create(std::move(project));
    if (!created.ok()) {
        setStatus(tr("Cannot start: %1").arg(q(created.error.message)));
        return false;
    }
    orch::SessionConfig cfg;
    cfg.brief = std::move(brief);
    cfg.seed = static_cast<std::uint64_t>(seed_->value());
    cfg.budget.maxSteps = steps_->value();
    cfg.budget.providerCallsPerSession = calls_->value();
    setStatus(tr("Starting offline."));
    chooseProvider(cfg);
    if (auto bad = orch::validateSessionConfig(cfg)) {
        setStatus(tr("Cannot start: %1").arg(q(*bad)));
        return false;
    }
    coordinator_.reset();
    state_ = std::move(created.state);
    docBase_ = doc_->revisionToken();  // MG-327: approvals are prepared against this version of the song
    coordinator_ = std::make_unique<orch::Coordinator>(*state_, cfg);
    runAsync();
    return true;
}

void ComposerSessionPanel::runAsync() {
    if (!coordinator_ || isRunning()) return;
    setStatus(tr("Running (%1)...").arg(providerMode_));
    for (auto* w : std::initializer_list<QWidget*>{startBrief_, startPlan_, approve_, reject_}) w->setEnabled(false);
    cancel_->setEnabled(true);
    orch::Coordinator* c = coordinator_.get();
    watcher_->setFuture(QtConcurrent::run([c] { c->run(); }));
}

void ComposerSessionPanel::cancel() {
    if (!coordinator_) return;
    coordinator_->cancel();
    if (!isRunning()) {
        coordinator_->run();  // records the cancellation
        refreshViews();
        emit sessionUpdated();
    }
    setStatus(tr("Cancelled: no further role runs. Staged changes stay pending until you approve or reject them."));
}

bool ComposerSessionPanel::approveRow(int row) {
    if (!coordinator_ || isRunning() || row < 0 || row >= static_cast<int>(coordinator_->proposals().size())) {
        setStatus(tr("Select a staged change first."));
        return false;
    }
    const auto& p = coordinator_->proposals()[static_cast<std::size_t>(row)];
    if (p.pendingId.empty() || (p.status != orch::ProposalStatus::Staged && p.status != orch::ProposalStatus::Restaged)) {
        setStatus(tr("%1 is not awaiting approval.").arg(q(p.id)));
        return false;
    }
    // MG-327: the song may have changed since the session started (manual edits, another writer). Refuse before the
    // session records an approval, so the panel and the document never disagree; nothing is overwritten.
    if (doc_->revisionToken() != docBase_) {
        note_ = tr("Not applied: ws.service.stale the song changed since this session was prepared; start a new session or review again.");
        afterDecision();
        return false;
    }
    std::string base;
    for (const auto& info : state_->pending())
        if (info.id == p.pendingId) base = info.baseRevision;
    const auto res = state_->approve({p.pendingId, base, orch::kUserAuthor});
    if (!res.ok()) {
        note_ = tr("Not applied: %1.").arg(q(res.error.code + " " + res.error.message));
        afterDecision();
        return false;
    }
    const QString label = tr("Composer session: approve %1 (%2)").arg(q(p.id), q(p.role));
    QString why;
    if (!doc_->approve(res.snapshot->project.score, docBase_, label, &why)) {  // one version / undo step, same checks as edits
        note_ = tr("Not applied: %1 %2").arg(doc_->lastErrorCode(), why);
        afterDecision();
        return false;
    }
    docBase_ = doc_->revisionToken();
    note_ = tr("Approved %1; the composition was updated (undo is available).").arg(q(p.id));
    afterDecision();
    return true;
}

bool ComposerSessionPanel::rejectRow(int row) {
    if (!coordinator_ || isRunning() || row < 0 || row >= static_cast<int>(coordinator_->proposals().size())) {
        setStatus(tr("Select a staged change first."));
        return false;
    }
    const auto& p = coordinator_->proposals()[static_cast<std::size_t>(row)];
    if (p.pendingId.empty() || (p.status != orch::ProposalStatus::Staged && p.status != orch::ProposalStatus::Restaged)) {
        setStatus(tr("%1 is not awaiting approval.").arg(q(p.id)));
        return false;
    }
    const auto err = state_->reject(p.pendingId);
    note_ = err.ok() ? tr("Rejected %1.").arg(q(p.id)) : tr("Not rejected: %1.").arg(q(err.code));
    afterDecision();
    return err.ok();
}

void ComposerSessionPanel::afterDecision() {
    coordinator_->refresh();
    if (coordinator_->status() == orch::SessionStatus::AwaitingApproval) {
        runAsync();  // the plan was decided: continue the session on the then-current score
        return;
    }
    refreshViews();
    emit sessionUpdated();
}

void ComposerSessionPanel::refreshViews() {
    const bool running = isRunning();
    startBrief_->setEnabled(!running);
    startPlan_->setEnabled(!running);
    cancel_->setEnabled(running || (coordinator_ && coordinator_->status() == orch::SessionStatus::AwaitingApproval));
    const bool any = coordinator_ && !coordinator_->proposals().empty();
    approve_->setEnabled(!running && any);
    reject_->setEnabled(!running && any);
    if (!coordinator_) {
        proposals_->setRowCount(0);
        findings_->setRowCount(0);
        log_->clear();
        budget_->setText(tr("No session (offline by default)"));
        return;
    }
    const auto& c = *coordinator_;
    QStringList roles;
    for (const auto& r : c.roleOrder()) roles << q(r);
    plan_->setText(tr("Plan: %1 | status %2 | provider: %3").arg(roles.join(QStringLiteral(" > ")), q(orch::sessionStatusName(c.status())), providerMode_));
    proposals_->setRowCount(static_cast<int>(c.proposals().size()));
    for (int i = 0; i < static_cast<int>(c.proposals().size()); ++i) {
        const auto& p = c.proposals()[static_cast<std::size_t>(i)];
        QStringList fp;
        for (const auto& x : p.footprint.describe()) fp << q(x);
        const QStringList cells = {q(p.id), q(p.role), q(orch::sessionStageName(p.stage)), q(orch::mergeDecisionName(p.decision)),
                                   q(orch::proposalStatusName(p.status)), q(p.pendingId), fp.join(QStringLiteral(", ")),
                                   q(p.summary) + (p.reason.empty() ? QString() : QStringLiteral(" | ") + q(p.reason))};
        for (int k = 0; k < cells.size(); ++k) proposals_->setItem(i, k, new QTableWidgetItem(cells[k]));
    }
    findings_->setRowCount(static_cast<int>(c.findings().size()));
    for (int i = 0; i < static_cast<int>(c.findings().size()); ++i) {
        const auto& f = c.findings()[static_cast<std::size_t>(i)];
        QStringList tracks;
        for (const auto& t : f.tracks) tracks << q(t);
        const QString bars = f.bars > 1 ? QStringLiteral("%1-%2").arg(f.bar).arg(f.bar + f.bars - 1) : QString::number(f.bar);
        const QStringList cells = {q(f.id), q(f.role), q(f.code), q(f.severity), bars, tracks.join(QStringLiteral(", ")), q(f.text)};
        for (int k = 0; k < cells.size(); ++k) findings_->setItem(i, k, new QTableWidgetItem(cells[k]));
    }
    QStringList lines;
    for (const auto& e : c.log().entries()) lines << QStringLiteral("%1 [%2/%3] %4: %5").arg(e.seq).arg(q(e.role), q(e.stage), q(e.event), q(e.message));
    log_->setPlainText(lines.join('\n'));
    const auto& u = c.usage();
    const auto& b = c.config().budget;
    budget_->setText(tr("Steps %1/%2 | provider calls %3/%4 | output tokens %5/%6%7 | proposals %8/%9")
                         .arg(u.steps)
                         .arg(b.maxSteps)
                         .arg(u.providerCalls)
                         .arg(b.providerCallsPerSession)
                         .arg(u.outputTokens)
                         .arg(b.outputTokensPerSession)
                         .arg(u.tokensReported ? QString() : tr(" (not reported)"))
                         .arg(u.proposals)
                         .arg(b.proposalsPerSession));
    if (!running) {
        switch (c.status()) {
            case orch::SessionStatus::AwaitingApproval: setStatus(tr("The lead composer's plan is staged: approve or reject it to continue.")); break;
            case orch::SessionStatus::Completed:
            case orch::SessionStatus::BudgetExhausted: {
                std::size_t waiting = 0;
                for (const auto& p : c.proposals())
                    waiting += (p.status == orch::ProposalStatus::Staged || p.status == orch::ProposalStatus::Restaged) ? 1 : 0;
                setStatus(tr("Session %1 (%2): %3 change(s) await your approval.").arg(q(orch::sessionStatusName(c.status())), providerMode_).arg(waiting));
                break;
            }
            case orch::SessionStatus::Cancelled: setStatus(tr("Cancelled: no further role runs.")); break;
            case orch::SessionStatus::Failed: setStatus(tr("Failed: %1").arg(q(c.error()))); break;
            default: break;
        }
        if (!note_.isEmpty()) {  // keep the outcome of the last decision visible
            setStatus(note_ + QLatin1Char(' ') + status_);
            note_.clear();
        }
    }
}

}  // namespace mg::gui
