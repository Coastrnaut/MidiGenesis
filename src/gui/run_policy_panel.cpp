#include "run_policy_panel.h"

#include <QButtonGroup>
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QRadioButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

namespace mg::gui {

namespace {

void name(QWidget* w, const QString& accessible, const QString& description) {
    w->setAccessibleName(accessible);
    w->setAccessibleDescription(description);
}

QString modeText(mg::ws::SessionMode m) {
    switch (m) {
        case mg::ws::SessionMode::Guided: return QObject::tr("guided");
        case mg::ws::SessionMode::Collaborative: return QObject::tr("collaborative");
        case mg::ws::SessionMode::Autonomous: return QObject::tr("autonomous");
    }
    return {};
}

}  // namespace

RunPolicyPanel::RunPolicyPanel(mg::orch::RunPolicyService& policy, QWidget* parent) : QWidget(parent), policy_(policy) {
    setObjectName("runPolicyPanel");
    setAccessibleName(tr("Session policy and milestones"));
    auto* layout = new QVBoxLayout(this);
    current_ = new QLabel(tr("No session chosen"), this);
    current_->setWordWrap(true);
    current_->setObjectName(QStringLiteral("policyCurrent"));
    name(current_, tr("Current policy"), tr("The policy version the session uses now"));
    layout->addWidget(current_);

    modes_ = new QButtonGroup(this);
    guided_ = new QRadioButton(tr("Gu&ided: you approve the plan and every change"), this);
    guided_->setObjectName(QStringLiteral("policyGuided"));
    name(guided_, tr("Guided"), tr("Every plan and every proposed change needs your approval"));
    collaborative_ = new QRadioButton(tr("C&ollaborative: you approve the plan and milestones; agents stage safe work on the draft"), this);
    collaborative_->setObjectName(QStringLiteral("policyCollaborative"));
    name(collaborative_, tr("Collaborative"),
         tr("Agents may stage validated work on the session draft inside open milestones; you merge into main"));
    autonomous_ = new QRadioButton(tr("A&utonomous: agents draft the song within your limits; you promote it"), this);
    autonomous_->setObjectName(QStringLiteral("policyAutonomous"));
    name(autonomous_, tr("Autonomous"),
         tr("Agents work on the session draft within the limits below; main changes only when you promote the draft"));
    modes_->addButton(guided_, static_cast<int>(mg::ws::SessionMode::Guided));
    modes_->addButton(collaborative_, static_cast<int>(mg::ws::SessionMode::Collaborative));
    modes_->addButton(autonomous_, static_cast<int>(mg::ws::SessionMode::Autonomous));
    guided_->setChecked(true);
    layout->addWidget(guided_);
    layout->addWidget(collaborative_);
    layout->addWidget(autonomous_);

    milestones_ = new QTableWidget(0, 2, this);
    milestones_->setHorizontalHeaderLabels({tr("Milestone"), tr("Planned tasks (comma separated)")});
    milestones_->horizontalHeader()->setStretchLastSection(true);
    milestones_->setObjectName(QStringLiteral("policyMilestones"));
    name(milestones_, tr("Milestones"),
         tr("Ordered milestones of a collaborative session; every planned task belongs to exactly one; set before the run"));
    suggest_ = new QPushButton(tr("&Suggest stage milestones"), this);
    suggest_->setObjectName(QStringLiteral("policySuggestMilestones"));
    name(suggest_, tr("Suggest stage milestones"),
         tr("Fill the milestones with the foundation, parts, arrangement and review stages of the plan"));
    layout->addWidget(milestones_);
    layout->addWidget(suggest_);

    auto* form = new QFormLayout;
    maxRequests_ = new QSpinBox(this);
    maxRequests_->setRange(0, static_cast<int>(mg::orch::kMaxAutoRequests));
    maxRequests_->setValue(20);
    maxRequests_->setSuffix(tr(" requests"));
    maxRequests_->setObjectName(QStringLiteral("policyMaxRequests"));
    name(maxRequests_, tr("Request limit"), tr("Most provider requests of the autonomous run; 0 means none"));
    maxMinutes_ = new QSpinBox(this);
    maxMinutes_->setRange(1, static_cast<int>(mg::orch::kMaxAutoSeconds / 60));
    maxMinutes_->setValue(60);
    maxMinutes_->setSuffix(tr(" min"));
    maxMinutes_->setObjectName(QStringLiteral("policyMaxMinutes"));
    name(maxMinutes_, tr("Time limit"), tr("Most minutes of the autonomous run, counted from its first start"));
    maxCost_ = new QSpinBox(this);
    maxCost_->setRange(0, static_cast<int>(mg::orch::kMaxAutoCostMicros));
    maxCost_->setValue(0);
    maxCost_->setSuffix(tr(" micro-units"));
    maxCost_->setObjectName(QStringLiteral("policyMaxCost"));
    name(maxCost_, tr("Cost limit"), tr("Most cost in micro-units of the budget currency; 0 means no paid request"));
    acceptance_ = new QComboBox(this);
    acceptance_->addItem(tr("Stage valid changes on the draft"), static_cast<int>(mg::orch::AcceptancePolicy::StageValid));
    acceptance_->addItem(tr("Hold every change for my review"), static_cast<int>(mg::orch::AcceptancePolicy::HoldAll));
    acceptance_->setObjectName(QStringLiteral("policyAcceptance"));
    name(acceptance_, tr("Acceptance"), tr("What happens to validated changes in an autonomous run"));
    auto addRow = [&](const QString& text, QWidget* w) {
        auto* l = new QLabel(text, this);
        l->setBuddy(w);
        form->addRow(l, w);
    };
    addRow(tr("&Request limit:"), maxRequests_);
    addRow(tr("Ti&me limit:"), maxMinutes_);
    addRow(tr("Cost &limit:"), maxCost_);
    addRow(tr("Acce&ptance:"), acceptance_);
    layout->addLayout(form);

    statements_ = new QListWidget(this);
    statements_->setObjectName(QStringLiteral("policyBoundaries"));
    name(statements_, tr("Permission boundaries"),
         tr("What agents may and may not do under the chosen policy, before you apply it"));
    layout->addWidget(statements_);
    apply_ = new QPushButton(tr("&Apply to future tasks"), this);
    apply_->setObjectName(QStringLiteral("policyApply"));
    name(apply_, tr("Apply policy"),
         tr("Store this policy as a new version; tasks already running keep their policy until they start again"));
    layout->addWidget(apply_);
    status_ = new QLabel(this);
    status_->setWordWrap(true);
    status_->setObjectName(QStringLiteral("policyStatus"));
    name(status_, tr("Status"), tr("What happened last"));
    layout->addWidget(status_);

    setTabOrder(guided_, collaborative_);
    setTabOrder(collaborative_, autonomous_);
    setTabOrder(autonomous_, milestones_);
    setTabOrder(milestones_, suggest_);
    setTabOrder(suggest_, maxRequests_);
    setTabOrder(maxRequests_, maxMinutes_);
    setTabOrder(maxMinutes_, maxCost_);
    setTabOrder(maxCost_, acceptance_);
    setTabOrder(acceptance_, statements_);
    setTabOrder(statements_, apply_);

    connect(modes_, &QButtonGroup::idToggled, this, [this](int, bool on) {
        if (on) {
            updatePreview();
            updateEnabled();
        }
    });
    connect(suggest_, &QPushButton::clicked, this, [this] { suggestMilestones(); });
    connect(apply_, &QPushButton::clicked, this, [this] { apply(); });
    connect(milestones_, &QTableWidget::itemChanged, this, [this] { updatePreview(); });
    for (QSpinBox* s : {maxRequests_, maxMinutes_, maxCost_}) connect(s, qOverload<int>(&QSpinBox::valueChanged), this, [this] { updatePreview(); });
    connect(acceptance_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { updatePreview(); });
    setStatus(tr("Choose a session to set its policy."));
    updatePreview();
    updateEnabled();
}

void RunPolicyPanel::setSession(const mg::ws::SessionId& session, const mg::orch::TaskGraph& plan) {
    session_ = session;
    plan_ = plan;
    setStatus(QString());
    refresh();
}

void RunPolicyPanel::setReadOnly(bool readOnly, const QString& reason) {
    readOnly_ = readOnly;
    readOnlyReason_ = reason;
    refresh();
}

void RunPolicyPanel::refresh() {
    if (!session_) {
        updatePreview();
        updateEnabled();
        return;
    }
    auto cur = policy_.current(*session_);
    if (!cur.ok()) {
        setStatus(tr("The policy could not be read: %1").arg(QString::fromStdString(cur.error().message)));
        updateEnabled();
        return;
    }
    const auto& v = cur.value();
    if (v.version == 0)
        current_->setText(tr("Current policy: %1 (derived from the session; not set by you yet)").arg(modeText(v.policy.mode)));
    else
        current_->setText(tr("Current policy: version %1, %2").arg(v.version).arg(modeText(v.policy.mode)));
    loadIntoControls(v.policy);
    // A closed session refuses changes; the reason comes from the service on apply, shown up front here.
    auto probe = policy_.preview(*session_, v.policy);
    if (!probe.ok()) setStatus(QString::fromStdString(probe.error().message));
    if (readOnly_) setStatus(tr("Changes unavailable: %1").arg(readOnlyReason_));
    updatePreview();
    updateEnabled();
}

void RunPolicyPanel::loadIntoControls(const mg::orch::RunPolicy& p) {
    if (auto* b = modes_->button(static_cast<int>(p.mode))) b->setChecked(true);
    milestones_->blockSignals(true);
    milestones_->setRowCount(static_cast<int>(p.milestones.size()));
    for (std::size_t i = 0; i < p.milestones.size(); ++i) {
        QStringList keys;
        for (const auto& k : p.milestones[i].tasks) keys << QString::fromStdString(k);
        milestones_->setItem(static_cast<int>(i), 0, new QTableWidgetItem(QString::fromStdString(p.milestones[i].name)));
        milestones_->setItem(static_cast<int>(i), 1, new QTableWidgetItem(keys.join(QStringLiteral(", "))));
    }
    milestones_->blockSignals(false);
    if (p.mode == mg::ws::SessionMode::Autonomous) {
        maxRequests_->setValue(static_cast<int>(p.limits.maxRequests));
        maxMinutes_->setValue(static_cast<int>(std::max<std::int64_t>(1, p.limits.maxSeconds / 60)));
        maxCost_->setValue(static_cast<int>(p.limits.maxCostMicros));
        acceptance_->setCurrentIndex(p.acceptance == mg::orch::AcceptancePolicy::HoldAll ? 1 : 0);
    }
}

void RunPolicyPanel::setMode(mg::ws::SessionMode mode) {
    if (auto* b = modes_->button(static_cast<int>(mode))) b->setChecked(true);
    updatePreview();
    updateEnabled();
}

void RunPolicyPanel::suggestMilestones() {
    mg::orch::RunPolicy p = editedPolicy();
    p.milestones = mg::orch::stageMilestones(plan_);
    const auto mode = p.mode;
    loadIntoControls(p);
    setMode(mode);
}

mg::orch::RunPolicy RunPolicyPanel::editedPolicy() const {
    mg::orch::RunPolicy p;
    p.mode = static_cast<mg::ws::SessionMode>(std::max(0, modes_->checkedId()));
    if (p.mode == mg::ws::SessionMode::Collaborative) {
        for (int r = 0; r < milestones_->rowCount(); ++r) {
            mg::orch::Milestone m;
            m.name = milestones_->item(r, 0) ? milestones_->item(r, 0)->text().trimmed().toStdString() : std::string();
            const QString keys = milestones_->item(r, 1) ? milestones_->item(r, 1)->text() : QString();
            for (const auto& k : keys.split(QLatin1Char(','), Qt::SkipEmptyParts)) m.tasks.push_back(k.trimmed().toStdString());
            if (!m.name.empty() || !m.tasks.empty()) p.milestones.push_back(std::move(m));
        }
    }
    if (p.mode == mg::ws::SessionMode::Autonomous) {
        p.limits.maxRequests = maxRequests_->value();
        p.limits.maxSeconds = static_cast<std::int64_t>(maxMinutes_->value()) * 60;
        p.limits.maxCostMicros = maxCost_->value();
        p.acceptance = acceptance_->currentIndex() == 1 ? mg::orch::AcceptancePolicy::HoldAll : mg::orch::AcceptancePolicy::StageValid;
    }
    return p;
}

void RunPolicyPanel::updatePreview() {
    statements_->clear();
    std::vector<mg::orch::PermissionStatement> st;
    if (session_) {
        auto pv = policy_.preview(*session_, editedPolicy());
        if (!pv.ok()) {
            auto* item = new QListWidgetItem(tr("Not available: %1").arg(QString::fromStdString(pv.error().message)), statements_);
            (void)item;
            return;
        }
        st = pv.value();
    } else {
        st = mg::orch::permissionStatements(editedPolicy(), "draft", mg::ws::BranchKind::Draft);
    }
    for (const auto& s : st)
        new QListWidgetItem((s.grants ? tr("Allowed: ") : tr("Not allowed: ")) + QString::fromStdString(s.text), statements_);
}

void RunPolicyPanel::updateEnabled() {
    const bool editable = session_.has_value() && !readOnly_;
    const auto mode = static_cast<mg::ws::SessionMode>(std::max(0, modes_->checkedId()));
    for (QWidget* w : {static_cast<QWidget*>(guided_), static_cast<QWidget*>(collaborative_), static_cast<QWidget*>(autonomous_)})
        w->setEnabled(editable);
    milestones_->setEnabled(editable && mode == mg::ws::SessionMode::Collaborative);
    suggest_->setEnabled(editable && mode == mg::ws::SessionMode::Collaborative);
    for (QWidget* w : {static_cast<QWidget*>(maxRequests_), static_cast<QWidget*>(maxMinutes_), static_cast<QWidget*>(maxCost_),
                       static_cast<QWidget*>(acceptance_)})
        w->setEnabled(editable && mode == mg::ws::SessionMode::Autonomous);
    apply_->setEnabled(editable);
}

bool RunPolicyPanel::apply() {
    if (!session_ || readOnly_) return false;
    auto r = policy_.apply(*session_, editedPolicy(), mg::orch::TaskActor::user());
    if (!r.ok()) {
        refresh();  // MG-4854: first, because it can write its own status line
        const QString why = tr("Not applied: %1").arg(QString::fromStdString(r.error().message));
        setStatus(r.error().code == mg::ws::kPartReadCode  // MG-5313 (owner wording, draft)
                      ? why + tr(". The rules stay as they are. Make the change again when the records can be read; Cancel and Pause work.")
                      : why);
        return false;
    }
    const auto& c = r.value();
    if (!c.changed) {
        setStatus(tr("Nothing changed: this is already policy version %1.").arg(c.version.version));
        return true;
    }
    QStringList kept;
    for (const auto& k : c.version.kept) kept << tr("%1 (keeps version %2)").arg(QString::fromStdString(k.key)).arg(k.version);
    QString text = tr("Applied policy version %1 (%2). It applies to %3 task(s) when they start.")
                       .arg(c.version.version)
                       .arg(modeText(c.version.policy.mode))
                       .arg(c.futureTasks);
    if (!kept.isEmpty()) text += QLatin1Char(' ') + tr("Already running: %1.").arg(kept.join(QStringLiteral(", ")));
    refresh();
    setStatus(text);
    emit policyApplied(c.version.version);
    return true;
}

QStringList RunPolicyPanel::statementTexts() const {
    QStringList out;
    for (int i = 0; i < statements_->count(); ++i) out << statements_->item(i)->text();
    return out;
}

QString RunPolicyPanel::currentText() const { return current_->text(); }
QString RunPolicyPanel::statusText() const { return status_->text(); }

void RunPolicyPanel::setStatus(const QString& text) {
    status_->setText(text);
    status_->setAccessibleDescription(text.isEmpty() ? tr("What happened last") : text);
}

}  // namespace mg::gui
