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
#include <QShortcut>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <initializer_list>
#include <utility>
#include <algorithm>
#include <set>

namespace mg::gui {

namespace {

using mg::orch::VariantJobState;
using mg::orch::VariantRowState;

constexpr int kMaxSameResults = 3;  // MG-1614: seeds tried for one duplicate before the window stops offering more

QString rowStateText(const mg::orch::VariantRow& row) {
    switch (row.state) {
        case VariantRowState::NotRunYet: return QObject::tr("not run yet");
        case VariantRowState::Interrupted: return QObject::tr("interrupted (started, no result saved)");
        case VariantRowState::Stored:
            if (row.result && row.result->sameAs)
                return QObject::tr("stored (same as variant %1)").arg(*row.result->sameAs + 1);
            return QObject::tr("stored");
        case VariantRowState::Refused:
            if (row.result && !row.result->message.empty())  // MG-4131: why, in words, with the code
                return QObject::tr("refused: %1 (%2)").arg(QString::fromStdString(row.result->message), QString::fromStdString(row.result->code));
            return QObject::tr("refused: %1").arg(QString::fromStdString(row.result ? row.result->code : std::string()));
        case VariantRowState::Failed:
            if (row.result && !row.result->message.empty() && !row.result->code.empty())  // MG-3852: the refusal's code too
                return QObject::tr("failed: %1 (%2)").arg(QString::fromStdString(row.result->message), QString::fromStdString(row.result->code));
            if (row.result && !row.result->message.empty()) return QObject::tr("failed: %1").arg(QString::fromStdString(row.result->message));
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

// MG-1073 duplicate mark of a stored row ("" for rows without a stored result).
QString duplicateText(const mg::orch::VariantRow& row) {
    if (row.state != VariantRowState::Stored || !row.result) return {};
    if (!row.result->distinctKey) return QObject::tr("distinctness unknown");
    if (row.result->distinctAs) return QObject::tr("duplicate of variant %1").arg(*row.result->distinctAs + 1);
    return QObject::tr("distinct");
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
    name(tracks_, tr("Tracks to vary"), tr("Check up to 8 tracks inside the task scope that the variants may change; all tracks of one group count as one"));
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
    // MG-3852: the context arm and the chosen context section of the offline engine.
    contextArm_ = new QCheckBox(tr("Read context, one bar each side (Alt+X)"), this);
    contextArm_->setObjectName(QStringLiteral("variantContextArm"));
    name(contextArm_, tr("Read context"),
         tr("The offline engine reads the music around the bars (one bar each side, or the chosen section on its side)"));
    contextSection_ = new QSpinBox(this);
    contextSection_->setRange(0, 999);
    contextSection_->setSpecialValueText(tr("none"));
    contextSection_->setObjectName(QStringLiteral("variantContextSection"));
    name(contextSection_, tr("Context section"),
         tr("A section of the song, counted from 1, that the offline engine reads as a whole on its side instead of one bar; "
            "needs Read context; none = one bar"));
    auto addRow = [&](const QString& text, QWidget* w) {
        auto* l = new QLabel(text, this);
        l->setBuddy(w);
        form->addRow(l, w);
    };
    addRow(tr("V&ariants:"), count_);
    addRow(tr("&Seed:"), seed_);
    addRow(tr("Trac&ks:"), tracks_);
    form->addRow(tr("Engine:"), engineLabel_);
    addRow(tr("&Request limit:"), maxRequests_);
    addRow(tr("T&oken limit:"), maxTokens_);
    addRow(tr("Ti&me limit:"), maxSeconds_);
    form->addRow(QString(), contextArm_);
    addRow(tr("Context section (Alt+T):"), contextSection_);
    // MG-3852: panel shortcuts (as the other panels' keys), not mnemonics: Alt+X ticks Read context, Alt+T goes to the section.
    for (const auto& [key, w] : std::initializer_list<std::pair<Qt::Key, QWidget*>>{{Qt::Key_X, contextArm_}, {Qt::Key_T, contextSection_}}) {
        auto* sc = new QShortcut(QKeySequence(Qt::ALT | key), this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        QWidget* target = w;
        connect(sc, &QShortcut::activated, this, [this, target] {
            if (!target->isEnabled()) return;
            if (target == contextArm_) contextArm_->toggle();
            else target->setFocus(Qt::ShortcutFocusReason);
        });
    }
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
    generate_ = new QPushButton(tr("Generate"), this);
    generate_->setObjectName(QStringLiteral("variantGenerate"));
    name(generate_, tr("Generate"), tr("Save the job, then generate the variants one by one"));
    continue_ = new QPushButton(tr("Cont&inue"), this);
    continue_->setObjectName(QStringLiteral("variantContinue"));
    name(continue_, tr("Continue job"), tr("Run only the variants of the selected job that have no result"));
    cancel_ = new QPushButton(tr("&Cancel remaining"), this);
    cancel_->setObjectName(QStringLiteral("variantCancel"));
    name(cancel_, tr("Cancel remaining variants"), tr("Stop after the running variant; finished candidates are kept"));
    offline_ = new QPushButton(tr("&Use offline engine"), this);
    offline_->setObjectName(QStringLiteral("variantUseOffline"));
    name(offline_, tr("Use the offline engine instead"),
         tr("Switch to the offline native engine by your choice; it makes no provider request"));
    buttons->addWidget(generate_);
    buttons->addWidget(continue_);
    buttons->addWidget(cancel_);
    buttons->addWidget(offline_);
    layout->addLayout(buttons);

    jobsBox_ = new QComboBox(this);
    jobsBox_->setObjectName(QStringLiteral("variantJobs"));
    name(jobsBox_, tr("Variant jobs"), tr("Jobs of this task, oldest first"));
    jobsBox_->setFocusPolicy(Qt::StrongFocus);
    layout->addWidget(jobsBox_);
    results_ = new QTableWidget(0, 6, this);
    results_->setHorizontalHeaderLabels({tr("Variant"), tr("Seed"), tr("State"), tr("Candidate"), tr("Duplicate"), tr("Difference")});
    results_->horizontalHeaderItem(4)->setData(Qt::AccessibleDescriptionRole,
                                               tr("Whether the variant has the same notes as an earlier variant of this job: distinct, "
                                                  "duplicate of variant N, or distinctness unknown"));
    results_->horizontalHeaderItem(5)->setData(Qt::AccessibleDescriptionRole,
                                               tr("Notes added, removed and changed against the task's base version and the bars they "
                                                  "fall in, from the stored candidate"));
    results_->horizontalHeader()->setStretchLastSection(true);
    results_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    results_->setSelectionBehavior(QAbstractItemView::SelectRows);
    results_->setObjectName(QStringLiteral("variantResults"));
    name(results_, tr("Variant results"),
         tr("One row per variant: seed, state in words, stored candidate, duplicate mark and difference against the base"));
    layout->addWidget(results_);
    trySeed_ = new QPushButton(tr("Tr&y another seed"), this);
    trySeed_->setObjectName(QStringLiteral("variantTrySeed"));
    name(trySeed_, tr("Try another seed"),
         tr("For the selected duplicate: generate one new variant with a seed this task has not used, and compare its notes"));
    layout->addWidget(trySeed_);
    summary_ = new QLabel(this);
    summary_->setObjectName(QStringLiteral("variantSummary"));
    name(summary_, tr("Distinct variants"), tr("How many stored variants have different notes"));
    layout->addWidget(summary_);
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
    setTabOrder(maxSeconds_, contextArm_);
    setTabOrder(contextArm_, contextSection_);
    setTabOrder(contextSection_, acknowledge_);
    setTabOrder(acknowledge_, generate_);
    setTabOrder(generate_, continue_);
    setTabOrder(continue_, cancel_);
    setTabOrder(cancel_, offline_);
    setTabOrder(offline_, jobsBox_);
    setTabOrder(jobsBox_, results_);
    setTabOrder(results_, trySeed_);

    watcher_ = new QFutureWatcher<mg::Result<mg::orch::VariantProduct>>(this);
    connect(watcher_, &QFutureWatcherBase::finished, this, &VariantGenerationPanel::onWorkFinished);
    connect(generate_, &QPushButton::clicked, this, [this] { generate(); });
    connect(continue_, &QPushButton::clicked, this, [this] { continueJob(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancel(); });
    connect(offline_, &QPushButton::clicked, this, [this] { useOfflineEngine(); });
    connect(trySeed_, &QPushButton::clicked, this, [this] { tryAnotherSeed(); });
    connect(results_, &QTableWidget::itemSelectionChanged, this, [this] { updateEnabled(); });
    connect(contextArm_, &QCheckBox::toggled, this, [this] { updateEngineLabel(); });  // MG-3852
    connect(contextSection_, qOverload<int>(&QSpinBox::valueChanged), this, [this] { updateEngineLabel(); });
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
    // MG-4956: the offline generator works on its own copy and costs nothing, so closing doesn't wait for it; its variant
    // stays recorded as started and reads "interrupted". A provider's generator is waited for.
    closing_->store(true);
    if (waitForWork_) watcher_->waitForFinished();
}

void VariantGenerationPanel::setTask(const mg::ws::TaskId& task, const QString& label, const QStringList& tracks) {
    task_ = task;
    trying_.reset();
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
    updateEngineLabel();
    updateLimits();
    updateEnabled();
}

bool VariantGenerationPanel::providerEngine() const { return engine_ != QLatin1String(mg::orch::kNativeVariantEngine); }

QString VariantGenerationPanel::providerReason() const {
    if (!providerEngine()) return {};
    switch (providerState_) {
        case ProviderState::Available: return {};
        case ProviderState::Unavailable:
            return tr("the provider is unavailable (%1)").arg(providerStateReason_.isEmpty() ? tr("no reason given") : providerStateReason_);
        case ProviderState::ConsentDenied: return tr("consent denied");
    }
    return {};
}

bool VariantGenerationPanel::generationAllowed() const { return !readOnly_ && providerReason().isEmpty(); }

void VariantGenerationPanel::setProviderState(ProviderState state, const QString& reason) {
    providerState_ = state;
    providerStateReason_ = reason;
    if (busy_ && providerEngine() && state != ProviderState::Available) {
        // Stop before the next variant; the running one finishes and is stored; nothing is sent again.
        cancelRequested_ = true;
        providerStop_ = providerReason();
        setStatus(tr("Stopping before the next variant: %1. Nothing is sent again.").arg(providerStop_));
    } else if (!busy_) {
        refresh();  // states the reason (read-only first) and updates the buttons
        if (!task_ && !providerReason().isEmpty())
            setStatus(tr("Generation unavailable: %1. Nothing was sent. You can use the offline engine instead.").arg(providerReason()));
    }
    updateEnabled();
}

bool VariantGenerationPanel::useOfflineEngine() {
    if (busy_ || !providerEngine()) return false;
    setEngine(QString::fromLatin1(mg::orch::kNativeVariantEngine), QStringLiteral("offline"), QStringLiteral("native"), false, 0,
              mg::orch::nativeVariantGenerator());
    setStatus(tr("Switched to the offline native engine by your choice; no provider request will be made."));
    return true;
}

QString VariantGenerationPanel::engineText() const { return engineLabel_->text(); }

void VariantGenerationPanel::updateEngineLabel() {
    if (engine_ == QLatin1String(mg::orch::kNativeVariantEngine))
        engineLabel_->setText(tr("offline native engine (no provider request)") + contextText());
    else
        engineLabel_->setText(tr("%1, model %2%3").arg(engine_, model_, mock_ ? tr(" (mock)") : QString()));
}

// MG-3852: ", context section N" / ", context one bar each side" / ", context section N without the context arm"; "" by default.
QString VariantGenerationPanel::contextText() const {
    if (providerEngine()) return {};
    const int n = contextSection_->value();
    if (n > 0) return contextArm_->isChecked() ? tr(", context section %1").arg(n) : tr(", context section %1 without Read context").arg(n);
    return contextArm_->isChecked() ? tr(", context one bar each side") : QString();
}

// MG-3852: with the defaults the engine the host set (unchanged); otherwise the offline engine with the context options.
mg::orch::VariantGenerator VariantGenerationPanel::activeGenerator() const {
    if (providerEngine() || (!contextArm_->isChecked() && contextSection_->value() == 0)) return generator_;
    mg::orch::NativeVariantOptions o;
    o.contextAware = contextArm_->isChecked();
    if (contextSection_->value() > 0) o.contextSection = contextSection_->value();
    return mg::orch::nativeVariantGenerator(o);
}

QString VariantGenerationPanel::summaryText() const { return summary_->text(); }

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
        summary_->clear();
    }
    if (!task_) {
        setStatus(tr("Choose a task to generate variants for."));
    } else if (readOnly_ || jobs_.checkAllowed(*task_).ok() == false) {
        if (!busy_) {
            auto allowed = jobs_.checkAllowed(*task_);
            const QString why = readOnly_ ? readOnlyReason_ : QString::fromStdString(allowed.ok() ? std::string() : allowed.error().message);
            if (!why.isEmpty()) setStatus(tr("Generation unavailable: %1").arg(why));
        }
    } else if (!busy_ && !providerReason().isEmpty()) {  // MG-1073: the read-only reason above takes precedence
        setStatus(tr("Generation unavailable: %1. Nothing was sent. You can use the offline engine instead.").arg(providerReason()));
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
        // MG-1073: duplicate mark and factual difference (stored rows only).
        auto* dup = new QTableWidgetItem(duplicateText(row));
        dup->setData(Qt::AccessibleDescriptionRole, dup->text());
        results_->setItem(r, 4, dup);
        QString diffText, diffWords;
        if (row.state == VariantRowState::Stored && row.result) {
            if (auto d = jobs_.difference(*row.result); d.ok()) {
                const auto& v = d.value();
                diffText = tr("+%1 -%2 ~%3 notes").arg(v.added).arg(v.removed).arg(v.modified);
                diffWords = tr("%1 notes added, %2 removed, %3 changed").arg(v.added).arg(v.removed).arg(v.modified);
                if (v.fromBar > 0) {
                    diffText += tr(", bars %1-%2").arg(v.fromBar).arg(v.toBar);
                    diffWords += tr(", bars %1 to %2").arg(v.fromBar).arg(v.toBar);
                }
            } else {
                diffText = diffWords = tr("difference unavailable (%1)").arg(QString::fromStdString(d.error().code));
            }
        }
        auto* diff = new QTableWidgetItem(diffText);
        diff->setData(Qt::AccessibleDescriptionRole, diffWords);
        results_->setItem(r, 5, diff);
    }
    QString summary = tr("%1 distinct of %2 stored").arg(job.distinctCount()).arg(job.stored());
    if (job.unknownKeys() > 0) summary += tr(", %1 unknown").arg(job.unknownKeys());
    summary_->setText(summary);
    summary_->setAccessibleDescription(summary);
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
    bool allowed = task_.has_value() && generationAllowed();
    if (allowed) allowed = jobs_.checkAllowed(*task_).ok();
    offline_->setEnabled(!busy_ && providerEngine());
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
    const auto duplicate = selectedDuplicate();
    const auto* from = duplicate ? findJob(duplicate->job) : nullptr;
    QString whyNot;
    if (!from) whyNot = tr("Select a variant that is marked as a duplicate.");
    else if (!sameEngine(from->spec)) whyNot = tr("This job was made with another engine than the chosen one.");
    else if (sameResults(*duplicate) >= kMaxSameResults) whyNot = tr("Several other seeds gave notes this task already has.");
    trySeed_->setEnabled(generate_->isEnabled() && whyNot.isEmpty());
    trySeed_->setToolTip(whyNot);
    cancel_->setEnabled(busy_ || (allowed && i >= 0 && i < static_cast<int>(views_.size()) && views_[static_cast<std::size_t>(i)].remaining() > 0));
    for (QWidget* w : {static_cast<QWidget*>(count_), static_cast<QWidget*>(seed_), static_cast<QWidget*>(tracks_),
                       static_cast<QWidget*>(maxRequests_), static_cast<QWidget*>(maxTokens_), static_cast<QWidget*>(maxSeconds_)})
        w->setEnabled(!busy_);
    for (QWidget* w : {static_cast<QWidget*>(contextArm_), static_cast<QWidget*>(contextSection_)})  // MG-3852
        w->setEnabled(!busy_ && !readOnly_ && !providerEngine());
}

bool VariantGenerationPanel::generate() {
    if (busy_ || !task_) return false;
    if (readOnly_) {
        setStatus(tr("Generation unavailable: %1").arg(readOnlyReason_));
        return false;
    }
    if (const QString why = providerReason(); !why.isEmpty()) {  // MG-1073: no job record, no generator call
        setStatus(tr("Generation unavailable: %1. Nothing was sent. You can use the offline engine instead.").arg(why));
        return false;
    }
    providerStop_.clear();
    auto job = jobs_.request(currentSpec(), mg::orch::TaskActor::user());
    if (!job.ok()) {
        setStatus(tr("Nothing was generated: %1").arg(QString::fromStdString(job.error().message)));
        updateEnabled();
        return false;
    }
    setStatus(tr("Job saved. Generating variant 1 of %1%2...").arg(job.value().spec.count).arg(contextText()));
    startRun(job.value().id);
    return true;
}

bool VariantGenerationPanel::continueJob() {
    const int i = jobsBox_->currentIndex();
    if (busy_ || i < 0 || i >= static_cast<int>(views_.size()) || !continue_->isEnabled() || !generationAllowed()) return false;
    providerStop_.clear();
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

const mg::orch::VariantJobView* VariantGenerationPanel::findJob(const mg::ws::EventId& id) const {
    for (const auto& v : views_)
        if (v.id == id) return &v;
    return nullptr;
}

bool VariantGenerationPanel::sameEngine(const mg::orch::VariantJobSpec& spec) const {
    return spec.engine == engine_.toStdString() && spec.providerProfile == profile_.toStdString() && spec.model == model_.toStdString() &&
           spec.mock == mock_;
}

int& VariantGenerationPanel::sameResults(const Duplicate& duplicate) { return sameResults_[{duplicate.job.str(), duplicate.notesKey}]; }

std::optional<VariantGenerationPanel::Duplicate> VariantGenerationPanel::selectedDuplicate() const {
    const int i = jobsBox_->currentIndex();
    const auto selected = results_->selectionModel()->selectedRows();
    if (i < 0 || i >= static_cast<int>(views_.size()) || selected.size() != 1) return std::nullopt;
    const auto& job = views_[static_cast<std::size_t>(i)];
    const int r = selected.front().row();
    if (r < 0 || r >= static_cast<int>(job.rows.size())) return std::nullopt;
    const auto& row = job.rows[static_cast<std::size_t>(r)];
    if (row.state != VariantRowState::Stored || !row.result || !row.result->distinctKey || !row.result->distinctAs) return std::nullopt;
    return Duplicate{job.id, r, *row.result->distinctKey};
}

// The first number after the job's seeds that no variant of the task has; after the largest seed it goes on from 0.
std::uint64_t VariantGenerationPanel::unusedSeed(const mg::orch::VariantJobView& after) const {
    std::set<std::uint64_t> used;
    for (const auto& v : views_)
        for (const auto& row : v.rows) used.insert(row.seed);
    std::uint64_t seed = after.spec.baseSeed + static_cast<std::uint64_t>(after.spec.count - 1);
    do {
        seed = seed >= mg::orch::kMaxVariantSeed ? 0 : seed + 1;
    } while (used.count(seed) != 0);
    return seed;
}

bool VariantGenerationPanel::tryAnotherSeed() {
    if (busy_ || !trySeed_->isEnabled()) return false;
    const auto duplicate = selectedDuplicate();
    return duplicate && startTry(*duplicate);
}

bool VariantGenerationPanel::startTry(const Duplicate& duplicate) {
    const auto* from = findJob(duplicate.job);
    if (!from) return false;
    auto spec = currentSpec();
    spec.count = 1;
    spec.tracks = from->spec.tracks;
    spec.baseSeed = unusedSeed(*from);
    providerStop_.clear();
    auto job = jobs_.request(spec, mg::orch::TaskActor::user());
    if (!job.ok()) {
        setStatus(tr("Nothing was generated: %1").arg(QString::fromStdString(job.error().message)));
        updateEnabled();
        return false;
    }
    trying_ = duplicate;
    startRun(job.value().id);
    return true;
}

// Compares the finished try with every stored variant of the task and says the result in words.
bool VariantGenerationPanel::finishTry(const mg::ws::EventId& job) {
    const Duplicate duplicate = *trying_;
    trying_.reset();
    const auto* tried = findJob(job);
    if (!tried || tried->rows.empty()) return false;
    const auto row = tried->rows.front();
    if (row.state != VariantRowState::Stored || !row.result) {
        QString text = tr("The variant with seed %1 was not stored (%2).").arg(row.seed).arg(rowStateText(row));
        if (!providerStop_.isEmpty()) text += QLatin1Char(' ') + tr("Stopped: %1. Nothing was sent again.").arg(providerStop_);
        setStatus(text);
        return false;
    }
    if (!row.result->distinctKey) {
        setStatus(tr("Seed %1 gave a variant that cannot be compared.").arg(row.seed));
        return false;
    }
    QString same;
    int sourceIndex = -1;
    for (std::size_t j = 0; j < views_.size(); ++j) {
        if (views_[j].id == duplicate.job) sourceIndex = static_cast<int>(j);
        if (views_[j].id == job) continue;
        for (const auto& other : views_[j].rows)
            if (same.isEmpty() && other.state == VariantRowState::Stored && other.result && other.result->distinctKey == row.result->distinctKey)
                same = tr("variant %1 of job %2").arg(other.index + 1).arg(j + 1);
    }
    if (same.isEmpty()) {
        setStatus(tr("Seed %1 gave a different variant: no other variant of this task has these notes.").arg(row.seed));
        return false;
    }
    const int count = ++sameResults(duplicate);
    // Only the offline engine goes on by itself; a provider request is always the person's own press.
    const bool mayGoOn = !providerEngine() && !cancelRequested_ && count < kMaxSameResults && generationAllowed() && generator_ &&
                         task_ && jobs_.checkAllowed(*task_).ok() && sourceIndex >= 0 &&
                         sameEngine(views_[static_cast<std::size_t>(sourceIndex)].spec);
    if (mayGoOn) return startTry(duplicate);
    // Show the duplicate again: the new one-variant job alone would read "distinct".
    if (sourceIndex >= 0) {
        jobsBox_->setCurrentIndex(sourceIndex);
        results_->selectRow(duplicate.row);
    }
    updateEnabled();
    setStatus(count >= kMaxSameResults
                  ? tr("Seed %1 gave the same notes as %2. %3 other seeds gave no new notes; this engine may not use the seed here. "
                       "Change the tracks or the task to get something else.").arg(row.seed).arg(same).arg(count)
                  : tr("Seed %1 gave the same notes as %2. You can try another seed.").arg(row.seed).arg(same));
    return false;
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
    o.person = mg::ws::Actor::user();  // MG-4378: the person started this job here, so its variants are proposals
    const bool cancelNow = cancelRequested_;
    o.cancelled = [cancelNow] { return cancelNow; };
    auto w = jobs_.next(*running_, mg::orch::TaskActor::user(), o);
    if (!w.ok() || !w.value()) {
        busy_ = false;
        const QString err = w.ok() ? QString() : QString::fromStdString(w.error().message);
        refresh();
        if (!err.isEmpty()) {
            trying_.reset();
            setStatus(tr("The job stopped: %1").arg(err));
        }
        else if (!providerStop_.isEmpty())
            setStatus(statusText() + QLatin1Char(' ') +
                      tr("Stopped: %1. Nothing was sent again; you can use the offline engine instead.").arg(providerStop_));
        const mg::ws::EventId finished = *running_;
        running_.reset();
        if (trying_ && finishTry(finished)) return;  // the next unused seed is running
        emit jobsChanged();
        return;
    }
    work_ = std::move(w).take();
    setStatus(tr("Generating variant %1 (seed %2)...").arg(work_->index + 1).arg(work_->seed));
    workStartMs_ = QDateTime::currentMSecsSinceEpoch();
    const mg::orch::VariantWork copy = *work_;
    const mg::orch::VariantGenerator gen = activeGenerator();  // MG-3852: the context options of the offline engine
    waitForWork_ = providerEngine();
    watcher_->setFuture(QtConcurrent::run([copy, gen, closing = closing_]() -> mg::Result<mg::orch::VariantProduct> {
        if (closing->load()) return mg::Error{"orch.variant.closed", "the panel was closed before this variant was started"};
        return gen(copy);
    }));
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
        trying_.reset();
        emit jobsChanged();
        return;
    }
    // MG-1073: a provider error stops a provider-backed job before its next variant (no automatic resend).
    if (providerEngine() && r.value().outcome == mg::orch::VariantOutcome::Failed) {
        cancelRequested_ = true;
        providerStop_ = tr("the provider returned an error (%1)").arg(QString::fromStdString(r.value().code));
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
QString VariantGenerationPanel::rowDescription(int row, int column) const {
    auto* item = results_->item(row, column);
    return item ? item->data(Qt::AccessibleDescriptionRole).toString() : QString();
}

}  // namespace mg::gui
