// MG-454 approval inbox panel.
#include "approval_inbox_panel.h"

#include <utility>

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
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
#include "document.h"
#include "editors.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/timeline/status_words.h"
#include "midigenesis/workspace/utc_time.h"
#include "midigenesis/orchestration/coordinator.h"  // MG-3013: roleCellText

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
    edit_ = new QPushButton(tr("Edit candidate (Alt+I)"), this);  // MG-2468
    edit_->setObjectName("approvalInboxEdit");
    edit_->setAccessibleName(tr("Edit the selected candidate before you decide"));
    discard_ = new QPushButton(tr("Discard edit (Alt+Y)"), this);
    discard_->setObjectName("approvalInboxDiscard");
    discard_->setAccessibleName(tr("Discard the selected edit; the role's candidate still waits"));
    refresh_ = new QPushButton(tr("Refresh (Alt+U)"), this);
    refresh_->setObjectName("approvalInboxRefresh");
    refresh_->setAccessibleName(tr("Read the waiting items again"));
    for (auto* b : {approve_, reject_, compare_, replace_, edit_, discard_, promote_, refresh_}) buttons->addWidget(b);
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
                                                          {edit_, QKeySequence(Qt::ALT | Qt::Key_I)},
                                                          {discard_, QKeySequence(Qt::ALT | Qt::Key_Y)},
                                                          {refresh_, QKeySequence(Qt::ALT | Qt::Key_U)}};
    for (const auto& [b, k] : keys) {
        auto* sc = new QShortcut(k, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        sc->setAutoRepeat(false);  // MG-4864: a held key decides about one item, not about one after another
        connect(sc, &QShortcut::activated, b, [b] { if (b->isEnabled()) b->click(); });
        b->setAccessibleDescription(tr("Shortcut %1").arg(k.toString(QKeySequence::NativeText)));
    }
    connect(approve_, &QPushButton::clicked, this, [this] { approveSelected(); });
    connect(reject_, &QPushButton::clicked, this, [this] { rejectSelected(); });
    connect(compare_, &QPushButton::clicked, this, [this] { compareSelected(); });
    connect(replace_, &QPushButton::clicked, this, [this] { previewReplacementSelected(); });
    connect(promote_, &QPushButton::clicked, this, [this] { promoteRecoveredSelected(); });
    connect(edit_, &QPushButton::clicked, this, [this] { editSelected(); });
    connect(discard_, &QPushButton::clicked, this, [this] { discardEditSelected(); });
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
        const QString roleCell = q(orch::roleCellText(i.role, false));
        auto* row = new QTreeWidgetItem(recoveredList_, {q(i.taskKey), scopeOf(i), roleCell, source, tr("recovered: not approved")});
        // MG-3013: a row without a recorded role says so in its spoken text too (the item text names a recorded role)
        row->setData(0, Qt::AccessibleTextRole, q(i.text()) + (i.role.empty() ? tr(" Role: %1.").arg(roleCell) : QString()));
        row->setToolTip(0, q(i.text()));
    }
    for (const auto& i : items_) {
        QString source = i.kind == orch::InboxItemKind::Patch
                             ? (i.mock ? tr("scripted test result (mock)") : q(i.providerProfile)) + (i.model.empty() ? QString() : ", " + q(i.model))
                             : tr("person");
        QString state = q(std::string(i.stale ? tl::kApprovalStaleWords : tl::kApprovalWaitingWords));
        if (!i.editedFrom.empty()) state += i.superseded ? tr(", your edit (superseded)") : tr(", your edit");  // MG-2468
        if (i.analysisFailed) state += tr(", analysis not available");
        if (!i.replacedBy.empty()) state += tr(", replaced by %1").arg(q(i.replacedBy.substr(0, 12)));
        if (!i.replaces.empty()) state += tr(", replaces %1").arg(q(i.replaces.substr(0, 12)));
        if (i.kind == orch::InboxItemKind::Plan && i.lastPlanChoice)
            state += tr(" (last decision: %1)").arg(q(std::string(orch::decisionChoiceName(*i.lastPlanChoice))));
        auto* row = new QTreeWidgetItem(list_, {q(std::string(orch::durableSessionStageName(i.stage))),
                                                q(std::string(orch::inboxItemKindName(i.kind))) + (i.taskKey.empty() ? QString() : " " + q(i.taskKey)),
                                                scopeOf(i), q(orch::roleCellText(i.role, i.kind == orch::InboxItemKind::Milestone)), source, state});
        const QString spoken = q(i.text()) + (i.role.empty() ? tr(" Role: %1.").arg(row->text(3)) : QString());  // MG-3013
        for (int c = 0; c < 6; ++c) row->setData(c, Qt::AccessibleTextRole, spoken);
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
    approve_->setEnabled(i != nullptr && !i->analysisFailed && !i->superseded);  // MG-2468: never approved by default
    const bool guidedPatch = i && i->kind == orch::InboxItemKind::Patch && i->mode == ws::SessionMode::Guided;
    edit_->setEnabled(guidedPatch && !i->analysisFailed && !i->stale);
    discard_->setEnabled(guidedPatch && !i->editedFrom.empty());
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
    if (choice == orch::DecisionChoice::Approve && (item.analysisFailed || item.superseded)) {  // MG-2468
        status_->setText(item.analysisFailed ? tr("Not approved: the candidate could not be analysed; you can reject it.")
                                             : tr("Not approved: a newer edit of this candidate waits; decide that one."));
        return false;
    }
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

bool ApprovalInboxPanel::editSelected() {
    const auto* i = selected();
    if (!i || !edit_->isEnabled()) {
        status_->setText(tr("Select a waiting candidate of a guided session to edit it."));
        return false;
    }
    auto loaded = orch::loadCandidate(*song_, i->candidate);
    if (!loaded.ok()) {
        status_->setText(tr("Not done: the candidate could not be read: %1.").arg(q(loaded.error().message)));
        return false;
    }
    QDialog dialog(this);
    dialog.setObjectName("approvalInboxEditDialog");
    dialog.setWindowTitle(tr("Edit candidate"));
    dialog.setAccessibleName(tr("Edit candidate"));
    auto* doc = new StudioDocument(&dialog);  // a copy: the studio's open song is never changed here
    doc->setObjectName("approvalInboxEditDocument");
    doc->setComposition(loaded.value().envelope.score, tr("candidate"));
    auto* lay = new QVBoxLayout(&dialog);
    auto* note = new QLabel(tr("Change the notes of %1's candidate. Save keeps your edit beside the original; nothing changes "
                               "in the song until you approve it.").arg(q(i->role)), &dialog);
    note->setWordWrap(true);
    lay->addWidget(note);
    auto* roll = new PianoRollWidget(doc, &dialog);
    roll->setObjectName("approvalInboxEditRoll");
    roll->setAccessibleName(tr("Piano roll of the candidate copy"));
    lay->addWidget(roll, 1);
    auto* box = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    box->setObjectName("approvalInboxEditButtons");
    lay->addWidget(box);
    connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    exposeLabelTextTree(&dialog);
    const int row = list_->indexOfTopLevelItem(list_->currentItem());
    const bool save = dialog.exec() == QDialog::Accepted;
    bool stored = false;
    if (save) stored = editSelectedWith(doc->comp());
    else status_->setText(tr("Edit cancelled; nothing was saved."));
    if (!stored && row >= 0 && row < list_->topLevelItemCount()) list_->setCurrentItem(list_->topLevelItem(row));
    list_->setFocus(Qt::OtherFocusReason);  // FR-012: focus returns to the inbox row
    return stored;
}

bool ApprovalInboxPanel::editSelectedWith(const Composition& edited) {
    const auto* i = selected();
    if (!i || i->kind != orch::InboxItemKind::Patch || i->mode != ws::SessionMode::Guided) {
        status_->setText(tr("Select a waiting candidate of a guided session to edit it."));
        return false;
    }
    refusal_.clear();
    const std::string original = i->candidate;
    auto r = orch::storeEditedCandidate(*song_, ws::processIdGenerator(), orch::TaskActor::user(), original, edited, ws::utcNow());
    if (!r.ok()) {
        refusal_ = q(r.error().message);
        refresh();
        emit refused(tr("Edit not saved: %1.").arg(refusal_));
        return false;
    }
    const std::string saved = r.value().recordHash;
    refresh();
    for (int k = 0; k < static_cast<int>(items_.size()); ++k)
        if (items_[static_cast<std::size_t>(k)].candidate == saved) list_->setCurrentItem(list_->topLevelItem(k));
    status_->setText(r.value().created ? tr("Your edit is saved beside the role's candidate; approve it to put it in the song. %1").arg(status_->text())
                                       : tr("The edit changes nothing new; the candidate stays as it was. %1").arg(status_->text()));
    return r.value().created;
}

bool ApprovalInboxPanel::discardEditSelected() {
    const auto* i = selected();
    if (!i || i->editedFrom.empty()) {
        status_->setText(tr("Select one of your edits to discard it."));
        return false;
    }
    auto loaded = orch::loadCandidate(*song_, i->candidate);
    if (!loaded.ok()) {
        status_->setText(tr("Not done: the edit could not be read: %1.").arg(q(loaded.error().message)));
        return false;
    }
    auto r = orch::rejectCandidate(*song_, ws::processIdGenerator(),
                                   orch::CandidateSelection{i->candidate, loaded.value().record.candidateHash}, "edit discarded",
                                   ws::Actor::user(), ws::utcNow());
    if (!r.ok()) {
        refusal_ = q(r.error().message);
        refresh();
        return false;
    }
    refresh();
    status_->setText(tr("Edit discarded; the role's candidate still waits for your decision. %1").arg(status_->text()));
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
