// MG-454 approval inbox panel.
#include "approval_inbox_panel.h"

#include <utility>

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString scopeOf(const orch::InboxItem& i) {
    if (i.kind == orch::InboxItemKind::Plan) return QObject::tr("whole plan");
    if (i.kind == orch::InboxItemKind::Milestone) return QObject::tr("milestone %1").arg(q(i.milestone));
    QString s = i.wholeSong ? QObject::tr("whole song") : QObject::tr("bars %1-%2").arg(i.fromBar).arg(i.toBar);
    if (!i.tracks.empty()) {
        QStringList t;
        for (const auto& x : i.tracks) t << q(x);
        s += QObject::tr(", %1").arg(t.join(", "));
    }
    return s;
}
}  // namespace

ApprovalInboxPanel::ApprovalInboxPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent)
    : QWidget(parent), song_(&song), sessions_(&sessions), actions_(std::make_unique<orch::ApprovalInboxActions>(song, sessions)) {
    setObjectName("approvalInboxPanel");
    setAccessibleName(tr("Approval inbox"));
    auto* root = new QVBoxLayout(this);
    list_ = new QTreeWidget(this);
    list_->setObjectName("approvalInboxList");
    list_->setAccessibleDescription(tr("Choose an item to see what it changes; approve or reject it with the buttons below."));  // MG-608
    list_->setAccessibleName(tr("Items waiting for your decision, by stage and musical scope"));
    list_->setHeaderLabels({tr("Stage"), tr("Item"), tr("Scope"), tr("Role"), tr("Source"), tr("State")});
    list_->setRootIsDecorated(false);
    list_->setAllColumnsShowFocus(true);
    root->addWidget(list_, 1);
    // MG-1456: recovered candidates, apart from the waiting items.
    auto* recoveredLabel = new QLabel(tr("Recovered after an interruption (not approved; promote to review)"), this);
    root->addWidget(recoveredLabel);
    recoveredList_ = new QTreeWidget(this);
    recoveredList_->setObjectName("approvalInboxRecovered");
    recoveredList_->setAccessibleName(tr("Recovered after an interruption (not approved; promote to review)"));
    recoveredList_->setAccessibleDescription(tr("Candidates left by an interrupted task. They are never approved by themselves."));
    recoveredList_->setHeaderLabels({tr("Task"), tr("Scope"), tr("Role"), tr("Source"), tr("State")});
    recoveredList_->setRootIsDecorated(false);
    recoveredList_->setAllColumnsShowFocus(true);
    recoveredLabel->setBuddy(recoveredList_);
    root->addWidget(recoveredList_);
    auto* form = new QFormLayout();
    rationale_ = new QLineEdit(this);
    rationale_->setObjectName("approvalInboxRationale");
    rationale_->setAccessibleDescription(tr("Saved with your approval or rejection; it is never sent anywhere."));  // MG-608
    rationale_->setAccessibleName(tr("Reason for your decision (optional)"));
    form->addRow(tr("Rea&son"), rationale_);
    compareWith_ = new QComboBox(this);
    compareWith_->setObjectName("approvalInboxCompareWith");
    compareWith_->setAccessibleDescription(tr("Another candidate to compare the selected one with."));  // MG-608
    compareWith_->setAccessibleName(tr("Compare the selected candidate with"));
    form->addRow(tr("Compare &with"), compareWith_);
    root->addLayout(form);
    auto* buttons = new QHBoxLayout();
    approve_ = new QPushButton(tr("Approve (Alt+A)"), this);
    approve_->setObjectName("approvalInboxApprove");
    approve_->setAccessibleName(tr("Approve the selected item"));
    reject_ = new QPushButton(tr("Reject (Alt+R)"), this);
    reject_->setObjectName("approvalInboxReject");
    reject_->setAccessibleName(tr("Reject the selected item"));
    compare_ = new QPushButton(tr("Compare (Alt+C)"), this);
    compare_->setObjectName("approvalInboxCompare");
    compare_->setAccessibleName(tr("Compare the selected candidate"));
    replace_ = new QPushButton(tr("Preview replacement (Alt+P)"), this);
    replace_->setObjectName("approvalInboxReplace");
    replace_->setAccessibleName(tr("Carry the selected stale candidate onto the newest version"));
    promote_ = new QPushButton(tr("Promote to a branch (Alt+O)"), this);
    promote_->setObjectName("approvalInboxPromote");
    promote_->setAccessibleName(tr("Put the selected recovered candidate on a new branch for review"));
    refresh_ = new QPushButton(tr("Refresh (Alt+U)"), this);
    refresh_->setObjectName("approvalInboxRefresh");
    refresh_->setAccessibleName(tr("Read the waiting items again"));
    for (auto* b : {approve_, reject_, compare_, replace_, promote_, refresh_}) buttons->addWidget(b);
    buttons->addStretch(1);
    root->addLayout(buttons);
    compareText_ = new QPlainTextEdit(this);
    compareText_->setObjectName("approvalInboxCompareText");
    compareText_->setAccessibleDescription(tr("Differences between the selected candidate and the one chosen for comparison."));  // MG-608
    compareText_->setAccessibleName(tr("Comparison of candidates"));
    compareText_->setReadOnly(true);
    compareText_->setTabChangesFocus(true);
    root->addWidget(compareText_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("approvalInboxStatus");
    status_->setAccessibleDescription(tr("Approval inbox status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    // Explicit panel shortcuts (not mnemonics), as in the generator browser: they work on every platform plugin and
    // never clash with a mnemonic or the main menu access keys (File, Edit, Generate, Tools, View, Help).
    const std::pair<QPushButton*, QKeySequence> keys[] = {{approve_, QKeySequence(Qt::ALT | Qt::Key_A)},
                                                          {reject_, QKeySequence(Qt::ALT | Qt::Key_R)},
                                                          {compare_, QKeySequence(Qt::ALT | Qt::Key_C)},
                                                          {replace_, QKeySequence(Qt::ALT | Qt::Key_P)},
                                                          {promote_, QKeySequence(Qt::ALT | Qt::Key_O)},
                                                          {refresh_, QKeySequence(Qt::ALT | Qt::Key_U)}};
    for (const auto& [b, k] : keys) {
        auto* sc = new QShortcut(k, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(sc, &QShortcut::activated, b, [b] { if (b->isEnabled()) b->click(); });
        b->setAccessibleDescription(tr("Shortcut %1").arg(k.toString(QKeySequence::NativeText)));
    }
    connect(approve_, &QPushButton::clicked, this, [this] { approveSelected(); });
    connect(reject_, &QPushButton::clicked, this, [this] { rejectSelected(); });
    connect(compare_, &QPushButton::clicked, this, [this] { compareSelected(); });
    connect(replace_, &QPushButton::clicked, this, [this] { previewReplacementSelected(); });
    connect(promote_, &QPushButton::clicked, this, [this] { promoteRecoveredSelected(); });
    connect(recoveredList_, &QTreeWidget::currentItemChanged, this, [this] { updateButtons(); });
    connect(refresh_, &QPushButton::clicked, this, [this] {
        refusal_.clear();  // F4: the person acted
        refresh();
    });
    connect(list_, &QTreeWidget::currentItemChanged, this, [this] { updateButtons(); });
    exposeLabelTextTree(this);
    refresh();
}

void ApprovalInboxPanel::refresh() {
    list_->clear();
    items_.clear();
    recoveredList_->clear();
    recovered_.clear();
    auto inbox = orch::buildApprovalInbox(*song_, *sessions_);
    if (!inbox.ok()) {
        status_->setText(tr("The inbox could not be read: %1").arg(q(inbox.error().message)));
        updateButtons();
        return;
    }
    items_ = inbox.value().items;
    recovered_ = inbox.value().recovered;
    for (const auto& i : recovered_) {
        const QString source = (i.mock ? tr("scripted test result (mock)") : q(i.providerProfile)) + (i.model.empty() ? QString() : ", " + q(i.model));
        auto* row = new QTreeWidgetItem(recoveredList_, {q(i.taskKey), scopeOf(i), q(i.role), source, tr("recovered: not approved")});
        row->setData(0, Qt::AccessibleTextRole, q(i.text()));
        row->setToolTip(0, q(i.text()));
    }
    for (const auto& i : items_) {
        QString source = i.kind == orch::InboxItemKind::Patch
                             ? (i.mock ? tr("scripted test result (mock)") : q(i.providerProfile)) + (i.model.empty() ? QString() : ", " + q(i.model))
                             : tr("person");
        QString state = i.stale ? tr("stale: the song changed") : tr("waiting");
        if (!i.replacedBy.empty()) state += tr(", replaced by %1").arg(q(i.replacedBy.substr(0, 12)));
        if (!i.replaces.empty()) state += tr(", replaces %1").arg(q(i.replaces.substr(0, 12)));
        if (i.kind == orch::InboxItemKind::Plan && i.lastPlanChoice)
            state += tr(" (last decision: %1)").arg(q(std::string(orch::decisionChoiceName(*i.lastPlanChoice))));
        auto* row = new QTreeWidgetItem(list_, {q(std::string(orch::durableSessionStageName(i.stage))),
                                                q(std::string(orch::inboxItemKindName(i.kind))) + (i.taskKey.empty() ? QString() : " " + q(i.taskKey)),
                                                scopeOf(i), q(i.role), source, state});
        row->setData(0, Qt::AccessibleTextRole, q(i.text()));
        for (int c = 1; c < 6; ++c) row->setData(c, Qt::AccessibleTextRole, q(i.text()));
    }
    for (int c = 0; c < 6; ++c) list_->resizeColumnToContents(c);
    if (!items_.empty()) list_->setCurrentItem(list_->topLevelItem(0));
    QString t = items_.empty() ? tr("Nothing is waiting for your decision.") : tr("%1 item(s) waiting for your decision.").arg(items_.size());
    for (const auto& n : inbox.value().notes) t += " " + tr("Note: %1").arg(q(n));
    // F4 (MG-555 journey): a refused decision's reason stays first in the status line until the person acts.
    if (!refusal_.isEmpty()) t = tr("Not done: %1.").arg(refusal_) + " " + t;
    status_->setText(t);
    updateButtons();
}

void ApprovalInboxPanel::refreshKeepingSelection() {
    std::optional<orch::InboxItem> was;
    if (const auto* s = selected()) was = *s;
    refresh();
    for (int i = 0; was && i < itemCount(); ++i) {
        const auto& now = items_[static_cast<std::size_t>(i)];
        if (now.kind == was->kind && now.session == was->session && now.candidate == was->candidate && now.milestone == was->milestone)
            (void)selectRow(i);
    }
}

int ApprovalInboxPanel::itemCount() const { return static_cast<int>(items_.size()); }

QStringList ApprovalInboxPanel::rowTexts() const {
    QStringList out;
    for (int i = 0; i < list_->topLevelItemCount(); ++i) out << list_->topLevelItem(i)->data(0, Qt::AccessibleTextRole).toString();
    return out;
}

bool ApprovalInboxPanel::selectRow(int row) {
    if (row < 0 || row >= list_->topLevelItemCount()) return false;
    list_->setCurrentItem(list_->topLevelItem(row));
    return true;
}

const orch::InboxItem* ApprovalInboxPanel::selected() const {
    const int r = list_->indexOfTopLevelItem(list_->currentItem());
    if (r < 0 || r >= static_cast<int>(items_.size())) return nullptr;
    return &items_[static_cast<std::size_t>(r)];
}

void ApprovalInboxPanel::updateButtons() {
    const auto* i = selected();
    approve_->setEnabled(i != nullptr);
    reject_->setEnabled(i != nullptr);
    compare_->setEnabled(i && i->kind == orch::InboxItemKind::Patch);
    replace_->setEnabled(i && i->kind == orch::InboxItemKind::Patch && i->stale);
    promote_->setEnabled(recoveredList_->currentItem() != nullptr);
    compareWith_->clear();
    compareWith_->addItem(tr("its base version"), QString());
    if (i && i->kind == orch::InboxItemKind::Patch)
        for (const auto& o : items_)
            if (o.kind == orch::InboxItemKind::Patch && o.task == i->task && o.candidate != i->candidate)
                compareWith_->addItem(tr("another candidate of %1 (%2)").arg(q(o.taskKey), q(o.candidate.substr(0, 12))), q(o.candidate));
}

bool ApprovalInboxPanel::decide(orch::DecisionChoice choice) {
    const auto* i = selected();
    if (!i) {
        status_->setText(tr("Select an item first."));
        return false;
    }
    const orch::InboxItem item = *i;
    // MG-4132 FR-007: an approval writes the song, so an edit made just before is stored first and judged with it
    if (choice != orch::DecisionChoice::Reject)
        if (const QString why = beforeWrite_ ? beforeWrite_() : QString(); !why.isEmpty()) {
            status_->setText(tr("%1 Nothing was decided.").arg(why));
            return false;
        }
    refusal_.clear();  // F4: a new decision of the person replaces an earlier refusal
    auto r = actions_->decide(item, choice, orch::TaskActor::user(), rationale_->text().toStdString());
    if (!r.ok()) {
        refusal_ = q(r.error().message);
        refresh();  // "Not done: <reason>." stays before the waiting count
        emit refused(tr("%1: %2. Choose Refresh to read the inbox again, then decide the items that still wait.")
                         .arg(choice == orch::DecisionChoice::Approve ? tr("Not approved") : tr("Not rejected"), refusal_));  // MG-2522
        return false;
    }
    const QString what = choice == orch::DecisionChoice::Approve ? tr("Approved") : tr("Rejected");
    rationale_->clear();
    refresh();
    status_->setText(tr("%1: %2. The decision is saved in the workspace. %3").arg(what, q(item.title()), status_->text()));
    emit decided(choice == orch::DecisionChoice::Approve);
    return true;
}

bool ApprovalInboxPanel::stageResult(const ws::SessionId& session, const QString& candidate) {
    refusal_.clear();
    auto r = actions_->stageResult(session, candidate.toStdString());
    if (!r.ok()) {
        status_->setText(tr("Result not taken in: %1").arg(q(r.error().message)));
        refresh();
        return false;
    }
    refresh();
    status_->setText(tr("Result %1: %2.").arg(candidate.left(12), q(r.value().text())));
    lastStaging_ = r.value();
    return true;
}

bool ApprovalInboxPanel::approveSelected() { return decide(orch::DecisionChoice::Approve); }
bool ApprovalInboxPanel::rejectSelected() { return decide(orch::DecisionChoice::Reject); }

bool ApprovalInboxPanel::compareSelected() {
    const auto* i = selected();
    if (!i || i->kind != orch::InboxItemKind::Patch) {
        status_->setText(tr("Select a candidate to compare."));
        return false;
    }
    refusal_.clear();
    auto c = orch::compareCandidates(*song_, i->candidate, compareWith_->currentData().toString().toStdString());
    if (!c.ok()) {
        status_->setText(tr("Not compared: %1").arg(q(c.error().message)));
        return false;
    }
    compareText_->setPlainText(q(c.value().text()));
    status_->setText(tr("Comparison shown. Nothing was changed."));
    return true;
}

bool ApprovalInboxPanel::previewReplacementSelected() {
    const auto* i = selected();
    if (!i || i->kind != orch::InboxItemKind::Patch || !i->stale) {
        status_->setText(tr("Select a stale candidate to carry onto the newest version."));
        return false;
    }
    const orch::InboxItem item = *i;
    refusal_.clear();  // the person acted
    auto r = actions_->previewReplacement(item, orch::TaskActor::user());
    if (!r.ok()) {
        refusal_ = q(r.error().message);
        refresh();
        return false;
    }
    lastReplacement_ = r.value();
    if (r.value().kind == orch::ReplacementKind::Refused) {
        refusal_ = tr("no replacement for %1: %2").arg(q(item.candidate.substr(0, 12)), q(r.value().reasonText()));
        refresh();
        return false;
    }
    refresh();
    for (std::size_t k = 0; k < items_.size(); ++k)
        if (items_[k].candidate == r.value().replacement) selectRow(static_cast<int>(k));
    status_->setText(tr("Replacement ready: %1. It waits for your decision; the stale original stays in the history. %2")
                         .arg(q(r.value().text()), status_->text()));
    return true;
}

int ApprovalInboxPanel::recoveredCount() const { return static_cast<int>(recovered_.size()); }

QStringList ApprovalInboxPanel::recoveredTexts() const {
    QStringList out;
    for (int i = 0; i < recoveredList_->topLevelItemCount(); ++i) out << recoveredList_->topLevelItem(i)->data(0, Qt::AccessibleTextRole).toString();
    return out;
}

bool ApprovalInboxPanel::selectRecovered(int row) {
    if (row < 0 || row >= recoveredList_->topLevelItemCount()) return false;
    recoveredList_->setCurrentItem(recoveredList_->topLevelItem(row));
    return true;
}

bool ApprovalInboxPanel::promoteRecoveredSelected() {
    const int r = recoveredList_->indexOfTopLevelItem(recoveredList_->currentItem());
    if (r < 0 || r >= static_cast<int>(recovered_.size())) {
        status_->setText(tr("Select a recovered candidate to promote."));
        return false;
    }
    const orch::InboxItem item = recovered_[static_cast<std::size_t>(r)];
    refusal_.clear();
    auto p = actions_->promoteRecovered(item, orch::TaskActor::user());
    if (!p.ok()) {
        refusal_ = q(p.error().message);
        refresh();
        return false;
    }
    refresh();
    status_->setText(tr("Promoted: %1. %2").arg(q(p.value().text()), status_->text()));
    return true;
}

QString ApprovalInboxPanel::compareText() const { return compareText_->toPlainText(); }
QString ApprovalInboxPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
