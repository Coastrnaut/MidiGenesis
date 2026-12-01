#include "variant_generation_panel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

namespace mg::gui {

namespace {

using mg::orch::VariantJobState;
using mg::orch::VariantRowState;

QString rowStateText(const mg::orch::VariantRow& row) {
    switch (row.state) {
        case VariantRowState::NotRunYet: return QObject::tr("not run yet");
        case VariantRowState::Interrupted: return QObject::tr("interrupted (started, no result saved)");
        case VariantRowState::Stored:
            if (row.result && row.result->sameAs)
                return QObject::tr("stored (same as variant %1)").arg(*row.result->sameAs + 1);
            return QObject::tr("stored");
        case VariantRowState::Refused:
            return QObject::tr("refused: %1").arg(QString::fromStdString(row.result ? row.result->code : std::string()));
        case VariantRowState::Failed:
            return QObject::tr("failed: %1").arg(QString::fromStdString(row.result ? row.result->code : std::string()));
        case VariantRowState::NotRun: {
            const std::string code = row.result ? row.result->code : std::string();
            if (code == "limit.requests") return QObject::tr("not run (request limit)");
            if (code == "limit.tokens") return QObject::tr("not run (token limit)");
            if (code == "limit.time") return QObject::tr("not run (time limit)");
            if (code == "cancelled") return QObject::tr("not run (cancelled)");
            return QObject::tr("not run (%1)").arg(QString::fromStdString(code));
        }
    }
    return {};
}

QString jobStateText(const mg::orch::VariantJobView& v) {
    switch (v.state) {
        case VariantJobState::Requested: return QObject::tr("requested, no variant run yet");
        case VariantJobState::Interrupted: return QObject::tr("interrupted: %1 variant(s) without result; press Continue to run them").arg(v.remaining());
        case VariantJobState::Complete: return QObject::tr("complete");
        case VariantJobState::Stopped: {
            const auto& c = v.stopCode;
            const QString why = c == "limit.requests" ? QObject::tr("request limit")
                                : c == "limit.tokens" ? QObject::tr("token limit")
                                : c == "limit.time"   ? QObject::tr("time limit")
                                                      : QObject::tr("cancelled");
            return QObject::tr("stopped (%1)").arg(why);
        }
    }
    return {};
}

void name(QWidget* w, const QString& accessible, const QString& description) {
    w->setAccessibleName(accessible);
    w->setAccessibleDescription(description);
}

}  // namespace

VariantGenerationPanel::VariantGenerationPanel(mg::orch::VariantJobService& jobs, QWidget* parent)
    : QWidget(parent), jobs_(jobs), generator_(mg::orch::nativeVariantGenerator()) {
    setObjectName("variantGenerationPanel");
    setAccessibleName(tr("Generate variants"));
    auto* layout = new QVBoxLayout(this);
    taskLabelWidget_ = new QLabel(tr("No task chosen"), this);
    taskLabelWidget_->setObjectName(QStringLiteral("variantTask"));
    name(taskLabelWidget_, tr("Task"), tr("The session task the variants are generated for"));
    layout->addWidget(taskLabelWidget_);

    auto* form = new QFormLayout;
    count_ = new QSpinBox(this);
    count_->setRange(1, mg::orch::kMaxVariants);
    count_->setValue(3);
    count_->setSuffix(tr(" variants"));
    count_->setObjectName(QStringLiteral("variantCount"));
    name(count_, tr("Number of variants"), tr("How many alternatives to generate, 1 to 8"));
    seed_ = new QSpinBox(this);
    seed_->setRange(0, 2147483647);
    seed_->setValue(1);
    seed_->setObjectName(QStringLiteral("variantSeed"));
    name(seed_, tr("Base seed"), tr("Variant 1 uses this seed, variant 2 the next one, and so on"));
    tracks_ = new QListWidget(this);
    tracks_->setMaximumHeight(90);
    tracks_->setObjectName(QStringLiteral("variantTracks"));
    name(tracks_, tr("Tracks to vary"), tr("Check the tracks inside the task scope that the variants may change"));
    engineLabel_ = new QLabel(this);
    engineLabel_->setObjectName(QStringLiteral("variantEngine"));
    name(engineLabel_, tr("Engine"), tr("Which engine generates the variants"));
    maxRequests_ = new QSpinBox(this);
    maxRequests_->setRange(0, static_cast<int>(mg::orch::kMaxVariantRequests));
    maxRequests_->setValue(0);
    maxRequests_->setSuffix(tr(" requests"));
    maxRequests_->setObjectName(QStringLiteral("variantMaxRequests"));
    name(maxRequests_, tr("Request limit"), tr("Most provider requests this job may make; 0 means none"));
    maxTokens_ = new QSpinBox(this);
    maxTokens_->setRange(0, 2000000000);
    maxTokens_->setSpecialValueText(tr("no limit"));
    maxTokens_->setSuffix(tr(" tokens"));
    maxTokens_->setObjectName(QStringLiteral("variantMaxTokens"));
    name(maxTokens_, tr("Token limit"), tr("Most tokens counted for this job; unknown usage counts at its reservation"));
    maxSeconds_ = new QSpinBox(this);
    maxSeconds_->setRange(0, static_cast<int>(mg::orch::kMaxVariantSeconds));
    maxSeconds_->setSpecialValueText(tr("no limit"));
    maxSeconds_->setSuffix(tr(" s"));
    maxSeconds_->setObjectName(QStringLiteral("variantMaxSeconds"));
    name(maxSeconds_, tr("Time limit"), tr("Most elapsed seconds for this job, summed over every run"));
    auto addRow = [&](const QString& text, QWidget* w) {
        auto* l = new QLabel(text, this);
        l->setBuddy(w);
        form->addRow(l, w);
    };
    addRow(tr("&Variants:"), count_);
    addRow(tr("&Seed:"), seed_);
    addRow(tr("&Tracks:"), tracks_);
    form->addRow(tr("Engine:"), engineLabel_);
    addRow(tr("&Request limit:"), maxRequests_);
    addRow(tr("T&oken limit:"), maxTokens_);
    addRow(tr("Ti&me limit:"), maxSeconds_);
    layout->addLayout(form);

    limits_ = new QLabel(this);
    limits_->setWordWrap(true);
    limits_->setObjectName(QStringLiteral("variantLimits"));
    name(limits_, tr("Limits"), tr("Every limit of the job and the actual use"));
    layout->addWidget(limits_);

    acknowledge_ = new QCheckBox(tr("Run interrupted provider variants again although their earlier request may already have been charged"), this);
    acknowledge_->setObjectName(QStringLiteral("variantAcknowledge"));
    name(acknowledge_, tr("Acknowledge possible charge"),
         tr("Needed before an interrupted provider-backed variant is sent again; offline variants never need it"));
    layout->addWidget(acknowledge_);

    auto* buttons = new QHBoxLayout;
    generate_ = new QPushButton(tr("&Generate"), this);
    generate_->setObjectName(QStringLiteral("variantGenerate"));
    name(generate_, tr("Generate"), tr("Save the job, then generate the variants one by one"));
    continue_ = new QPushButton(tr("C&ontinue"), this);
    continue_->setObjectName(QStringLiteral("variantContinue"));
    name(continue_, tr("Continue job"), tr("Run only the variants of the selected job that have no result"));
    cancel_ = new QPushButton(tr("&Cancel remaining"), this);
    cancel_->setObjectName(QStringLiteral("variantCancel"));
    name(cancel_, tr("Cancel remaining variants"), tr("Stop after the running variant; finished candidates are kept"));
    buttons->addWidget(generate_);
    buttons->addWidget(continue_);
    buttons->addWidget(cancel_);
    layout->addLayout(buttons);

    jobsBox_ = new QComboBox(this);
    jobsBox_->setObjectName(QStringLiteral("variantJobs"));
    name(jobsBox_, tr("Variant jobs"), tr("Jobs of this task, oldest first"));
    jobsBox_->setFocusPolicy(Qt::StrongFocus);
    layout->addWidget(jobsBox_);
    results_ = new QTableWidget(0, 4, this);
    results_->setHorizontalHeaderLabels({tr("Variant"), tr("Seed"), tr("State"), tr("Candidate")});
    results_->horizontalHeader()->setStretchLastSection(true);
    results_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    results_->setSelectionBehavior(QAbstractItemView::SelectRows);
    results_->setObjectName(QStringLiteral("variantResults"));
    name(results_, tr("Variant results"), tr("One row per variant: seed, state in words and stored candidate"));
    layout->addWidget(results_);
    status_ = new QLabel(this);
    status_->setWordWrap(true);
    status_->setObjectName(QStringLiteral("variantStatus"));
    name(status_, tr("Status"), tr("What happened last"));
    layout->addWidget(status_);

    setTabOrder(count_, seed_);
    setTabOrder(seed_, tracks_);
    setTabOrder(tracks_, maxRequests_);
    setTabOrder(maxRequests_, maxTokens_);
    setTabOrder(maxTokens_, maxSeconds_);
    setTabOrder(maxSeconds_, acknowledge_);
    setTabOrder(acknowledge_, generate_);
    setTabOrder(generate_, continue_);
    setTabOrder(continue_, cancel_);
    setTabOrder(cancel_, jobsBox_);
    setTabOrder(jobsBox_, results_);

    watcher_ = new QFutureWatcher<mg::Result<mg::orch::VariantProduct>>(this);
    connect(watcher_, &QFutureWatcherBase::finished, this, &VariantGenerationPanel::onWorkFinished);
    connect(generate_, &QPushButton::clicked, this, [this] { generate(); });
    connect(continue_, &QPushButton::clicked, this, [this] { continueJob(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancel(); });
    connect(jobsBox_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int i) {
        if (i >= 0 && i < static_cast<int>(views_.size())) showJob(views_[static_cast<std::size_t>(i)]);
        updateEnabled();
    });
    for (QSpinBox* s : {count_, seed_, maxRequests_, maxTokens_, maxSeconds_})
        connect(s, qOverload<int>(&QSpinBox::valueChanged), this, [this] { updateLimits(); });
    engineLabel_->setText(tr("offline native engine (no provider request)"));
    setStatus(tr("Choose a task to generate variants for."));
    updateLimits();
    updateEnabled();
}

VariantGenerationPanel::~VariantGenerationPanel() {
    if (watcher_) watcher_->waitForFinished();
}

void VariantGenerationPanel::setTask(const mg::ws::TaskId& task, const QString& label, const QStringList& tracks) {
    task_ = task;
    taskLabel_ = label;
    taskLabelWidget_->setText(tr("Task: %1").arg(label));
    tracks_->clear();
    for (const auto& t : tracks) {
        auto* item = new QListWidgetItem(t, tracks_);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Checked);
    }
    setStatus(QString());
    refresh();
}

void VariantGenerationPanel::setEngine(const QString& engine, const QString& providerProfile, const QString& model, bool mock,
                                       qint64 tokensPerVariant, mg::orch::VariantGenerator generator) {
    engine_ = engine;
    profile_ = providerProfile;
    model_ = model;
    mock_ = mock;
    tokensPerVariant_ = tokensPerVariant;
    generator_ = std::move(generator);
    if (engine_ == QLatin1String(mg::orch::kNativeVariantEngine))
        engineLabel_->setText(tr("offline native engine (no provider request)"));
    else
        engineLabel_->setText(tr("%1, model %2%3").arg(engine_, model_, mock_ ? tr(" (mock)") : QString()));
    updateLimits();
    updateEnabled();
}

void VariantGenerationPanel::setReadOnly(bool readOnly, const QString& reason) {
    readOnly_ = readOnly;
    readOnlyReason_ = reason;
    refresh();
}

mg::orch::VariantJobSpec VariantGenerationPanel::currentSpec() const {
    mg::orch::VariantJobSpec s;
    if (task_) s.task = *task_;
    s.count = count_->value();
    s.baseSeed = static_cast<std::uint64_t>(seed_->value());
    for (int i = 0; i < tracks_->count(); ++i)
        if (tracks_->item(i)->checkState() == Qt::Checked) s.tracks.push_back(tracks_->item(i)->text().toStdString());
    s.engine = engine_.toStdString();
    s.providerProfile = profile_.toStdString();
    s.model = model_.toStdString();
    s.mock = mock_;
    s.tokensPerVariant = tokensPerVariant_;
    s.limits.maxRequests = maxRequests_->value();
    s.limits.maxTokens = maxTokens_->value();
    s.limits.maxSeconds = maxSeconds_->value();
    return s;
}

void VariantGenerationPanel::refresh() {
    const int keep = jobsBox_->currentIndex();
    views_.clear();
    jobsBox_->blockSignals(true);
    jobsBox_->clear();
    if (task_) {
        auto listed = jobs_.list(*task_);
        if (listed.ok()) {
            views_ = std::move(listed).take();
        } else {
            setStatus(tr("The jobs could not be read: %1").arg(QString::fromStdString(listed.error().message)));
        }
    }
    for (std::size_t i = 0; i < views_.size(); ++i)
        jobsBox_->addItem(tr("Job %1: %2 variants from seed %3").arg(i + 1).arg(views_[i].spec.count).arg(views_[i].spec.baseSeed));
    jobsBox_->blockSignals(false);
    int select = keep >= 0 && keep < static_cast<int>(views_.size()) ? keep : static_cast<int>(views_.size()) - 1;
    if (running_) {
        for (std::size_t i = 0; i < views_.size(); ++i)
            if (views_[i].id == *running_) select = static_cast<int>(i);
    }
    if (select >= 0) {
        jobsBox_->setCurrentIndex(select);
        showJob(views_[static_cast<std::size_t>(select)]);
    } else {
        results_->setRowCount(0);
    }
    if (!task_) {
        setStatus(tr("Choose a task to generate variants for."));
    } else if (readOnly_ || jobs_.checkAllowed(*task_).ok() == false) {
        if (!busy_) {
            auto allowed = jobs_.checkAllowed(*task_);
            const QString why = readOnly_ ? readOnlyReason_ : QString::fromStdString(allowed.ok() ? std::string() : allowed.error().message);
            if (!why.isEmpty()) setStatus(tr("Generation unavailable: %1").arg(why));
        }
    }
    updateLimits();
    updateEnabled();
}

void VariantGenerationPanel::showJob(const mg::orch::VariantJobView& job) {
    results_->setRowCount(static_cast<int>(job.rows.size()));
    for (std::size_t i = 0; i < job.rows.size(); ++i) {
        const auto& row = job.rows[i];
        const int r = static_cast<int>(i);
        results_->setItem(r, 0, new QTableWidgetItem(QString::number(row.index + 1)));
        results_->setItem(r, 1, new QTableWidgetItem(QString::number(row.seed)));
        results_->setItem(r, 2, new QTableWidgetItem(rowStateText(row)));
        const QString cand = row.result && !row.result->candidate.empty() ? QString::fromStdString(row.result->candidate.substr(0, 12)) : QString();
        results_->setItem(r, 3, new QTableWidgetItem(cand));
    }
    if (!busy_) setStatus(tr("Job: %1. %2 of %3 variants stored.").arg(jobStateText(job)).arg(job.stored()).arg(job.spec.count));
    updateLimits();
}

void VariantGenerationPanel::updateLimits() {
    const int i = jobsBox_->currentIndex();
    const auto spec = currentSpec();
    QString planned = QString::fromStdString(mg::orch::variantLimitsText(spec));
    if (i >= 0 && i < static_cast<int>(views_.size()))
        planned += QLatin1Char('\n') + tr("Selected job: ") + QString::fromStdString(mg::orch::variantLimitsText(views_[static_cast<std::size_t>(i)]));
    limits_->setText(planned);
}

void VariantGenerationPanel::setStatus(const QString& text) {
    status_->setText(text);
    status_->setAccessibleDescription(text.isEmpty() ? tr("What happened last") : text);
}

void VariantGenerationPanel::updateEnabled() {
    bool allowed = task_.has_value() && !readOnly_;
    if (allowed) allowed = jobs_.checkAllowed(*task_).ok();
    generate_->setEnabled(allowed && !busy_ && generator_ != nullptr);
    const int i = jobsBox_->currentIndex();
    bool canContinue = false;
    if (allowed && !busy_ && i >= 0 && i < static_cast<int>(views_.size())) {
        const auto& v = views_[static_cast<std::size_t>(i)];
        for (const auto& row : v.rows) {
            if (row.result) continue;
            if (row.state == VariantRowState::Interrupted && v.spec.providerBacked() && !acknowledge_->isChecked()) continue;
            canContinue = true;
        }
    }
    continue_->setEnabled(canContinue);
    cancel_->setEnabled(busy_ || (allowed && i >= 0 && i < static_cast<int>(views_.size()) && views_[static_cast<std::size_t>(i)].remaining() > 0));
    for (QWidget* w : {static_cast<QWidget*>(count_), static_cast<QWidget*>(seed_), static_cast<QWidget*>(tracks_),
                       static_cast<QWidget*>(maxRequests_), static_cast<QWidget*>(maxTokens_), static_cast<QWidget*>(maxSeconds_)})
        w->setEnabled(!busy_);
}

bool VariantGenerationPanel::generate() {
    if (busy_ || !task_) return false;
    if (readOnly_) {
        setStatus(tr("Generation unavailable: %1").arg(readOnlyReason_));
        return false;
    }
    auto job = jobs_.request(currentSpec(), mg::orch::TaskActor::user());
    if (!job.ok()) {
        setStatus(tr("Nothing was generated: %1").arg(QString::fromStdString(job.error().message)));
        updateEnabled();
        return false;
    }
    setStatus(tr("Job saved. Generating variant 1 of %1...").arg(job.value().spec.count));
    startRun(job.value().id);
    return true;
}

bool VariantGenerationPanel::continueJob() {
    const int i = jobsBox_->currentIndex();
    if (busy_ || i < 0 || i >= static_cast<int>(views_.size()) || !continue_->isEnabled()) return false;
    startRun(views_[static_cast<std::size_t>(i)].id);
    return true;
}

void VariantGenerationPanel::cancel() {
    if (busy_) {
        cancelRequested_ = true;
        setStatus(tr("Cancelling after the running variant..."));
        return;
    }
    const int i = jobsBox_->currentIndex();
    if (i < 0 || i >= static_cast<int>(views_.size())) return;
    auto s = jobs_.cancelRemaining(views_[static_cast<std::size_t>(i)].id, mg::orch::TaskActor::user());
    if (!s.ok()) setStatus(tr("Cancel failed: %1").arg(QString::fromStdString(s.error().message)));
    refresh();
}

void VariantGenerationPanel::selectJob(int index) {
    if (index >= 0 && index < jobsBox_->count()) jobsBox_->setCurrentIndex(index);
}

void VariantGenerationPanel::startRun(const mg::ws::EventId& job) {
    running_ = job;
    busy_ = true;
    cancelRequested_ = false;
    refresh();
    step();
}

void VariantGenerationPanel::step() {
    mg::orch::VariantRunOptions o;
    o.acknowledgeCharged = acknowledge_->isChecked();
    const bool cancelNow = cancelRequested_;
    o.cancelled = [cancelNow] { return cancelNow; };
    auto w = jobs_.next(*running_, mg::orch::TaskActor::user(), o);
    if (!w.ok() || !w.value()) {
        busy_ = false;
        const QString err = w.ok() ? QString() : QString::fromStdString(w.error().message);
        refresh();
        if (!err.isEmpty()) setStatus(tr("The job stopped: %1").arg(err));
        running_.reset();
        emit jobsChanged();
        return;
    }
    work_ = std::move(w).take();
    setStatus(tr("Generating variant %1 (seed %2)...").arg(work_->index + 1).arg(work_->seed));
    workStartMs_ = QDateTime::currentMSecsSinceEpoch();
    const mg::orch::VariantWork copy = *work_;
    const mg::orch::VariantGenerator gen = generator_;
    watcher_->setFuture(QtConcurrent::run([copy, gen]() -> mg::Result<mg::orch::VariantProduct> { return gen(copy); }));
}

void VariantGenerationPanel::onWorkFinished() {
    if (!work_) return;
    const auto product = watcher_->result();
    const qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - workStartMs_;
    auto r = jobs_.finish(*work_, product, elapsed);
    work_.reset();
    if (!r.ok()) {
        busy_ = false;
        refresh();
        setStatus(tr("Not saved: %1. The variant stays interrupted; nothing was claimed saved.").arg(QString::fromStdString(r.error().message)));
        running_.reset();
        emit jobsChanged();
        return;
    }
    refresh();
    step();
}

QString VariantGenerationPanel::limitsText() const { return limits_->text(); }
QString VariantGenerationPanel::statusText() const { return status_->text(); }
int VariantGenerationPanel::jobCount() const { return static_cast<int>(views_.size()); }
int VariantGenerationPanel::rowCount() const { return results_->rowCount(); }
QString VariantGenerationPanel::rowText(int row, int column) const {
    auto* item = results_->item(row, column);
    return item ? item->text() : QString();
}

}  // namespace mg::gui
