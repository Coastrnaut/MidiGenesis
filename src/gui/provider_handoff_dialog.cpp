#include "provider_handoff_dialog.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <set>

#include "midigenesis/orchestration/role.h"

namespace mg::gui {

namespace {

void name(QWidget* w, const QString& accessible, const QString& description) {
    w->setAccessibleName(accessible);
    w->setAccessibleDescription(description);
}

QString actionText(const mg::orch::HandoffTaskPlan& t) {
    switch (t.action) {
        case mg::orch::HandoffAction::Switch: return QObject::tr("moves: %1").arg(QString::fromStdString(t.reason));
        default: return QObject::tr("stays: %1").arg(QString::fromStdString(t.reason));
    }
}

QString targetName(const mg::orch::HandoffTarget& t) {
    if (t.offline()) return QObject::tr("Offline (native engine, no provider request)");
    QString s = QString::fromStdString(t.label.empty() ? t.profile : t.label);
    if (!t.model.empty()) s += QObject::tr(", model %1").arg(QString::fromStdString(t.model));
    return s;
}

}  // namespace

ProviderHandoffDialog::ProviderHandoffDialog(mg::ws::WorkspaceService& song, mg::orch::SessionService& sessions, QWidget* parent)
    : QDialog(parent), song_(song), sessions_(sessions) {
    setObjectName("providerHandoffDialog");
    setWindowTitle(tr("Hand off unfinished work"));
    setAccessibleName(tr("Hand off unfinished work"));
    auto* layout = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    role_ = new QComboBox(this);
    role_->setObjectName(QStringLiteral("handoffRole"));
    name(role_, tr("Role"), tr("Whose unfinished tasks move; every role or one role"));
    target_ = new QComboBox(this);
    target_->setObjectName(QStringLiteral("handoffTarget"));
    name(target_, tr("Target"), tr("The provider profile or offline work that takes over the unfinished tasks"));
    auto addRow = [&](const QString& text, QWidget* w) {
        auto* l = new QLabel(text, this);
        l->setBuddy(w);
        form->addRow(l, w);
    };
    addRow(tr("&Role:"), role_);
    addRow(tr("&Target:"), target_);
    layout->addLayout(form);
    tasks_ = new QTableWidget(0, 4, this);
    tasks_->setHorizontalHeaderLabels({tr("Task"), tr("State"), tr("Current provider"), tr("Handoff")});
    tasks_->horizontalHeader()->setStretchLastSection(true);
    tasks_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tasks_->setObjectName(QStringLiteral("handoffTasks"));
    name(tasks_, tr("Tasks"), tr("What moves and what stays; done tasks are never sent again"));
    layout->addWidget(tasks_);
    auto* ctxLabel = new QLabel(tr("Conte&xt the new provider works from (saved song state, not an earlier conversation):"), this);
    context_ = new QPlainTextEdit(this);
    context_->setReadOnly(true);
    context_->setObjectName(QStringLiteral("handoffContext"));
    name(context_, tr("Context preview"), tr("The exact structured context of the first task that moves"));
    ctxLabel->setBuddy(context_);
    layout->addWidget(ctxLabel);
    layout->addWidget(context_);
    consentNote_ = new QLabel(this);
    consentNote_->setWordWrap(true);
    consentNote_->setObjectName(QStringLiteral("handoffConsent"));
    name(consentNote_, tr("Consent"), tr("Whether the target needs your consent before any request"));
    layout->addWidget(consentNote_);
    budget_ = new QLabel(this);
    budget_->setWordWrap(true);
    budget_->setObjectName(QStringLiteral("handoffBudget"));
    name(budget_, tr("Budget"), tr("The session budget check for a provider target"));
    layout->addWidget(budget_);
    auto* buttons = new QHBoxLayout;
    handOff_ = new QPushButton(tr("&Hand off"), this);
    handOff_->setObjectName(QStringLiteral("handoffApply"));
    name(handOff_, tr("Hand off"),
         tr("Check consent and budget again, then move the listed unfinished tasks; nothing is sent until a task runs"));
    close_ = new QPushButton(tr("&Close"), this);
    close_->setObjectName(QStringLiteral("handoffClose"));
    name(close_, tr("Close"), tr("Close without changing anything"));
    close_->setAutoDefault(false);
    handOff_->setAutoDefault(false);
    buttons->addWidget(handOff_);
    buttons->addWidget(close_);
    layout->addLayout(buttons);
    status_ = new QLabel(this);
    status_->setWordWrap(true);
    status_->setObjectName(QStringLiteral("handoffStatus"));
    name(status_, tr("Status"), tr("What happened last"));
    layout->addWidget(status_);
    setTabOrder(role_, target_);
    setTabOrder(target_, tasks_);
    setTabOrder(tasks_, context_);
    setTabOrder(context_, handOff_);
    setTabOrder(handOff_, close_);

    connect(role_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refreshPreview(); });
    connect(target_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] { refreshPreview(); });
    connect(handOff_, &QPushButton::clicked, this, [this] { handOff(); });
    connect(close_, &QPushButton::clicked, this, &QDialog::reject);
    setTargets({});
}

void ProviderHandoffDialog::setSession(const mg::ws::SessionId& session, const QString& budgetLabel) {
    session_ = session;
    budgetLabel_ = budgetLabel;
    role_->blockSignals(true);
    role_->clear();
    role_->addItem(tr("Every role"), QString());
    auto v = sessions_.load(session);
    if (v.ok()) {
        std::set<std::string> roles;
        for (const auto& t : v.value().tasks) roles.insert(t.record.role);
        for (const auto& r : roles) role_->addItem(QString::fromStdString(r), QString::fromStdString(r));
    }
    role_->blockSignals(false);
    refreshPreview();
}

void ProviderHandoffDialog::setTargets(const std::vector<mg::orch::HandoffTarget>& targets) {
    targets_.clear();
    targets_.push_back(mg::orch::HandoffTarget{});
    for (const auto& t : targets)
        if (!t.offline()) targets_.push_back(t);
    target_->blockSignals(true);
    target_->clear();
    for (const auto& t : targets_) target_->addItem(targetName(t));
    target_->blockSignals(false);
    refreshPreview();
}

void ProviderHandoffDialog::setReadOnly(bool readOnly, const QString& reason) {
    readOnly_ = readOnly;
    readOnlyReason_ = reason;
    refreshPreview();
}

void ProviderHandoffDialog::selectRole(const QString& role) {
    const int i = role_->findData(role);
    if (i >= 0) role_->setCurrentIndex(i);
}

void ProviderHandoffDialog::selectTarget(int index) {
    if (index >= 0 && index < target_->count()) target_->setCurrentIndex(index);
}

mg::orch::HandoffScope ProviderHandoffDialog::scope() const {
    mg::orch::HandoffScope s;
    if (session_) s.session = *session_;
    s.role = role_->currentData().toString().toStdString();
    return s;
}

std::optional<mg::orch::HandoffTarget> ProviderHandoffDialog::target() const {
    const int i = target_->currentIndex();
    if (i < 0 || i >= static_cast<int>(targets_.size())) return std::nullopt;
    return targets_[static_cast<std::size_t>(i)];
}

void ProviderHandoffDialog::refreshPreview() {
    preview_.reset();
    tasks_->setRowCount(0);
    handOff_->setEnabled(false);
    if (!session_ || !target()) {
        context_->setPlainText(QString());
        setStatus(tr("Choose a session."));
        return;
    }
    auto p = mg::orch::previewHandoff(song_, sessions_, scope(), *target(), budgetLabel_.toStdString());
    if (!p.ok()) {
        setStatus(tr("No preview: %1").arg(QString::fromStdString(p.error().message)));
        return;
    }
    preview_ = p.value();
    const auto& v = p.value();
    tasks_->setRowCount(static_cast<int>(v.tasks.size()));
    for (std::size_t i = 0; i < v.tasks.size(); ++i) {
        const auto& t = v.tasks[i];
        const int r = static_cast<int>(i);
        tasks_->setItem(r, 0, new QTableWidgetItem(QString::fromStdString(t.key)));
        tasks_->setItem(r, 1, new QTableWidgetItem(QString::fromStdString(std::string(mg::orch::taskStateName(t.state)))));
        tasks_->setItem(r, 2, new QTableWidgetItem(QString::fromStdString(t.currentProfile)));
        tasks_->setItem(r, 3, new QTableWidgetItem(actionText(t)));
    }
    context_->setPlainText(QString::fromStdString(v.contextPreview));
    consentNote_->setText(v.consentRequired ? tr("Consent: %1 needs your consent before any request; you are asked when you press Hand off.")
                                                  .arg(targetName(v.target))
                                            : tr("Consent: not needed; offline work makes no provider request."));
    budget_->setText(tr("Budget: %1").arg(QString::fromStdString(v.budget.text)));
    handOff_->setEnabled(!readOnly_ && v.switching > 0 && v.budget.sufficient);
    if (readOnly_)
        setStatus(tr("Changes unavailable: %1").arg(readOnlyReason_));
    else
        setStatus(QString::fromStdString(v.text));
}

bool ProviderHandoffDialog::handOff() {
    if (!session_ || readOnly_ || !target()) return false;
    const auto t = *target();
    bool consented = false;
    if (!t.offline()) {
        consented = consent_ ? consent_(t) : false;
        if (!consented) {
            setStatus(tr("Consent for %1 was not given; nothing was changed.").arg(targetName(t)));
            return false;
        }
    }
    auto r = mg::orch::applyHandoff(song_, sessions_, scope(), t, budgetLabel_.toStdString(), consented, mg::orch::TaskActor::user());
    if (!r.ok()) {
        refreshPreview();  // MG-4854: first, because it writes its own status line
        setStatus(tr("Nothing was handed off: %1").arg(QString::fromStdString(r.error().message)));
        return false;
    }
    const auto moved = r.value().switched.size();
    refreshPreview();
    setStatus(tr("%1 task(s) now use %2; %3 stayed. Nothing was sent; each moved task uses the new provider when it next runs.")
                  .arg(moved)
                  .arg(targetName(t))
                  .arg(r.value().kept.size()));
    return true;
}

QString ProviderHandoffDialog::contextPreview() const { return context_->toPlainText(); }
QString ProviderHandoffDialog::budgetText() const { return budget_->text(); }
QString ProviderHandoffDialog::statusText() const { return status_->text(); }
int ProviderHandoffDialog::taskRows() const { return tasks_->rowCount(); }
QString ProviderHandoffDialog::taskText(int row, int column) const {
    auto* i = tasks_->item(row, column);
    return i ? i->text() : QString();
}

void ProviderHandoffDialog::setStatus(const QString& text) {
    status_->setText(text);
    status_->setAccessibleDescription(text);
}

ProviderHandoffDialog* openOfflineHandoff(mg::ws::WorkspaceService& song, mg::orch::SessionService& sessions,
                                          const mg::ws::SessionId& session, QWidget* parent) {
    auto* d = new ProviderHandoffDialog(song, sessions, parent);
    d->setAttribute(Qt::WA_DeleteOnClose);
    d->setTargets({});  // offline only
    d->setSession(session, QString());
    d->selectRole(QString());
    d->selectTarget(0);
    d->refreshPreview();
    d->open();
    return d;
}

}  // namespace mg::gui
