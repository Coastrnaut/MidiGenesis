#include "merge_dialog.h"
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStringList>
#include <QTableWidget>
#include <QVBoxLayout>

#include "document.h"
#include "midigenesis/workspace/changed_since_draft.h"
#include "midigenesis/workspace/stale_parts.h"
#include "promotion_notice.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString choiceText(ws::ConflictChoice c) {
    switch (c) {
        case ws::ConflictChoice::KeepCurrent: return QObject::tr("Keep current");
        case ws::ConflictChoice::TakeIncoming: return QObject::tr("Take incoming");
        case ws::ConflictChoice::TakeBase: return QObject::tr("Take base");
        case ws::ConflictChoice::Manual: return QObject::tr("Manual value");
    }
    return {};
}
}  // namespace

MergeDialog::MergeDialog(StudioDocument* doc, StableId activeTrack, QWidget* parent) : QDialog(parent), doc_(doc), activeTrack_(activeTrack) {
    setWindowTitle(tr("Merge into branch %1").arg(doc_->activeBranch()));
    setObjectName("mergeDialog");
    setAccessibleName(tr("Merge into the active branch"));
    auto* lay = new QVBoxLayout(this);
    auto* form = new QFormLayout;
    source_ = new QComboBox(this);
    source_->setObjectName("mergeSource");
    source_->setAccessibleName(tr("Merge from"));
    for (const auto& name : doc_->branchNames())
        if (name != doc_->activeBranch()) source_->addItem(name);
    for (const auto& name : doc_->versionNames()) source_->addItem(name);
    form->addRow(tr("Merge &from:"), source_);
    scope_ = new QComboBox(this);
    scope_->setObjectName("mergeScope");
    scope_->setAccessibleName(tr("What to merge"));
    scope_->addItem(tr("Whole song (notes, tracks, chords, sections and settings)"));
    scope_->addItem(tr("Active track only"));
    scope_->addItem(tr("Bar range (all tracks, with chords and sections)"));
    form->addRow(tr("&Scope:"), scope_);
    fromBar_ = new QSpinBox(this);
    fromBar_->setRange(1, 9999);
    fromBar_->setAccessibleName(tr("First bar"));
    toBar_ = new QSpinBox(this);
    toBar_->setRange(1, 9999);
    toBar_->setValue(8);
    toBar_->setAccessibleName(tr("Last bar"));
    form->addRow(tr("From &bar:"), fromBar_);
    form->addRow(tr("&To bar:"), toBar_);
    lay->addLayout(form);
    prepare_ = new QPushButton(tr("&Prepare merge"), this);
    prepare_->setObjectName("mergePrepare");
    prepare_->setAccessibleName(tr("Prepare merge (nothing is written)"));
    lay->addWidget(prepare_);
    table_ = new QTableWidget(0, 6, this);
    table_->setObjectName("mergeConflicts");
    table_->setAccessibleName(tr("Conflicts: base, current and incoming values"));
    table_->setHorizontalHeaderLabels({tr("Item"), tr("Why"), tr("Base"), tr("Current"), tr("Incoming"), tr("Choice")});
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    lay->addWidget(table_);
    findingsText_ = new QLabel(tr("The merged song would have these problems. Tick each one that you accept; Merge stores the song when all are ticked."), this);
    findingsText_->setObjectName("mergeFindingsText");
    findingsText_->setWordWrap(true);
    lay->addWidget(findingsText_);
    findings_ = new QListWidget(this);
    findings_->setObjectName("mergeFindings");
    findings_->setAccessibleName(tr("Problems of the merged song to accept"));
    lay->addWidget(findings_);
    newerNotes_ = new QLabel(this);
    newerNotes_->setObjectName("mergeNewerNotes");
    newerNotes_->setWordWrap(true);
    newerNotes_->setFocusPolicy(Qt::TabFocus);
    lay->addWidget(newerNotes_);
    status_ = new QLabel(this);
    status_->setObjectName("mergeStatus");
    status_->setWordWrap(true);
    status_->setFocusPolicy(Qt::TabFocus);
    lay->addWidget(status_);
    auto* box = new QDialogButtonBox(this);
    merge_ = box->addButton(tr("&Merge"), QDialogButtonBox::AcceptRole);
    merge_->setObjectName("mergeCommit");
    merge_->setEnabled(false);
    box->addButton(QDialogButtonBox::Cancel);
    lay->addWidget(box);
    connect(prepare_, &QPushButton::clicked, this, [this] { (void)prepare(); });
    connect(merge_, &QPushButton::clicked, this, [this] {
        if (mergeNow()) accept();
    });
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    for (auto* choice : {source_, scope_}) connect(choice, &QComboBox::currentIndexChanged, this, [this] { dropPrepared(); });
    for (auto* bar : {fromBar_, toBar_}) connect(bar, &QSpinBox::valueChanged, this, [this] { dropPrepared(); });
    dropPrepared();
}

void MergeDialog::dropPrepared() {
    staged_.reset();
    rows_.clear();
    table_->setRowCount(0);
    findings_->clear();
    showFindings({});
    merge_->setEnabled(false);
    status_->setText(tr("Choose what to merge, then Prepare. Nothing is written until you press Merge."));
}

ws::MergeScope MergeDialog::currentScope() const {
    ws::MergeScope s;
    if (scope_->currentIndex() == 1 && activeTrack_ != 0) s.tracks = {activeTrack_};
    if (scope_->currentIndex() == 2) {
        const auto& tm = doc_->comp().timeMap;
        const int from = std::min(fromBar_->value(), toBar_->value()) - 1;
        const int to = std::max(fromBar_->value(), toBar_->value());
        s.begin = tm.barToTick(from);
        s.end = tm.barToTick(to);
        s.chords = s.sections = true;
    }
    return s;
}

bool MergeDialog::prepare() {
    // MG-5350: the studio may follow another writer while this window is open. An edit that waits here is stored at Merge and is the
    // person's own, so then the version shown after that counts.
    if (!seen_ && doc_->bridge() && !doc_->hasPendingEdits()) seen_ = shownVersion(*doc_->bridge());
    return prepareFrom(source_->currentText(), currentScope());
}

bool MergeDialog::prepareFrom(const QString& source, const ws::MergeScope& scope) {
    QString why;
    dropPrepared();
    auto staged = doc_->stageMerge(source, scope, &why);
    if (!staged) {
        status_->setText(tr("Not prepared (%1): %2").arg(doc_->lastErrorCode(), why));
        return false;
    }
    staged_ = std::move(staged);
    preparedFrom_ = source;
    preparedScope_ = scope;
    const auto stale = ws::staleParts(*staged_);
    // MG-4263 (FR-008): what an earlier merge left behind is taken unless the person leaves it out again, row by row.
    const auto leftBehind = ws::askLeftBehind(*staged_);
    const auto isLeftBehind = [&leftBehind](const ws::ConflictRow& row) { return std::find(leftBehind.begin(), leftBehind.end(), row.key) != leftBehind.end(); };
    rows_ = ws::conflictRows(*staged_);
    table_->setRowCount(static_cast<int>(rows_.size()));
    for (int r = 0; r < static_cast<int>(rows_.size()); ++r) {
        const auto& row = rows_[static_cast<std::size_t>(r)];
        table_->setItem(r, 0, new QTableWidgetItem(q(row.title)));
        table_->setItem(r, 1, new QTableWidgetItem(q(row.reasonText)));
        table_->setItem(r, 2, new QTableWidgetItem(q(row.baseText)));
        table_->setItem(r, 3, new QTableWidgetItem(q(row.currentText)));
        table_->setItem(r, 4, new QTableWidgetItem(q(row.incomingText)));
        auto* choice = new QComboBox(table_);
        choice->setAccessibleName(tr("Choice for %1").arg(q(row.title)));
        for (auto c : row.options)
            if (c != ws::ConflictChoice::Manual) choice->addItem(choiceText(c), static_cast<int>(c));
        if (isLeftBehind(row)) choice->setCurrentIndex(std::max(0, choice->findData(static_cast<int>(ws::ConflictChoice::TakeIncoming))));
        table_->setCellWidget(r, 5, choice);
        connect(choice, &QComboBox::currentIndexChanged, this, [this] { showFindings(tickedFindings()); });
    }
    showFindings({});
    // MG-4159: a merge that would take nothing and asks nothing says so, and there is nothing to merge. As on the command line, a merge is nothing taken when it takes nothing and no row offers a choice (the plan
    // question and a locked item have keep current as their only answer); answering real conflicts "keep current" is a decision.
    const bool nothingTaken = staged_->applied.empty() &&
                              std::none_of(rows_.begin(), rows_.end(), [](const ws::ConflictRow& row) { return row.options.size() > 1; });
    merge_->setEnabled(!nothingTaken);
    const std::size_t taken = staged_->applied.size() + leftBehind.size(), questions = rows_.size() - leftBehind.size();
    status_->setText(nothingTaken ? tr("Nothing will be taken from %1.").arg(source)
                     : questions == 0 ? tr("%1 change(s) will be taken; no conflicts.").arg(taken)
                                   : tr("%1 change(s) will be taken; %2 conflict(s) need your choice (default: keep current).")
                                         .arg(taken)
                                         .arg(questions));
    if (const std::string numbers = ws::newNumbersText(*staged_); !numbers.empty())  // MG-5351
        status_->setText(status_->text() + tr(" New numbers: %1.").arg(q(numbers)));
    // MG-4263 (FR-004): tracks and bars, not the numbers of the notes.
    const auto places = [&](const std::vector<std::string>& items) { return q(ws::changesText(*staged_, items)); };
    std::map<std::string, std::vector<std::string>> leftOut;  // MG-3563: by reason, also what stays in the draft
    for (const auto& l : staged_->leftOut) leftOut[l.reason].push_back(l.part);
    if (!leftOut.empty()) {
        QStringList parts;
        for (const auto& [reason, items] : leftOut) parts << tr("%1 (%2)").arg(places(items), q(reason));
        status_->setText(status_->text() + tr(" Left out: %1.").arg(parts.join(QStringLiteral(", "))));
    }
    // MG-4263: before Merge is clicked, the window says what stays in the draft and what an earlier limited merge left.
    if (staged_->partial())
        status_->setText(status_->text() + tr(" %1 change(s) stay in %2 and can be merged later.").arg(staged_->rest.size()).arg(source));
    std::vector<std::string> earlier, earlierTracks, unclearAsked, unclearOnly;
    for (const auto& e : staged_->earlierPartial) (e.item.rfind("track:", 0) == 0 ? earlierTracks : earlier).push_back(e.item);
    for (const auto& e : staged_->unclear) {
        const bool asked = std::any_of(rows_.begin(), rows_.end(), [&](const ws::ConflictRow& row) { return row.key == e.item; });
        (asked ? unclearAsked : unclearOnly).push_back(e.item);
    }
    if (!earlier.empty())
        status_->setText(status_->text() + tr(" Left behind by an earlier merge and taken now, unless you choose Keep current: %1.").arg(places(earlier)));
    if (!earlierTracks.empty())  // a whole track has no row (askLeftBehind)
        status_->setText(status_->text() + tr(" Left behind by an earlier merge and taken now as a whole: %1.").arg(places(earlierTracks)));
    if (!unclearAsked.empty())
        status_->setText(status_->text() + tr(" Unclear from an earlier merge, please choose: %1.").arg(places(unclearAsked)));
    if (!unclearOnly.empty())
        status_->setText(status_->text() + tr(" Unclear from an earlier merge, not taken: %1.").arg(places(unclearOnly)));
    if (!stale.empty())  // MG-3050: a warning; the merge stays possible
        status_->setText(status_->text() + tr(" Look at these parts again: %1.").arg(q(ws::describeStaleParts(stale))));
    return true;
}

bool MergeDialog::setChoice(int row, ws::ConflictChoice choice) {
    auto* box = qobject_cast<QComboBox*>(table_->cellWidget(row, 5));
    if (!box) return false;
    const int i = box->findData(static_cast<int>(choice));
    if (i < 0) return false;
    box->setCurrentIndex(i);
    return true;
}

ws::ConflictChoice MergeDialog::choiceIn(int row) const {
    auto* box = qobject_cast<QComboBox*>(table_->cellWidget(row, 5));
    return static_cast<ws::ConflictChoice>(box ? box->currentData().toInt() : 0);
}

std::vector<ws::ConflictResolution> MergeDialog::choices() const {
    std::vector<ws::ConflictResolution> res;
    for (int r = 0; r < static_cast<int>(rows_.size()); ++r) res.push_back({rows_[static_cast<std::size_t>(r)].key, choiceIn(r), std::nullopt});
    return res;
}

MergeDialog::Ticks MergeDialog::tickedFindings() const {
    Ticks ticks;
    for (int i = 0; i < findings_->count(); ++i)
        if (const auto* line = findings_->item(i); line->checkState() == Qt::Checked) ticks.emplace(line->data(Qt::UserRole).toString(), line->text());
    return ticks;
}

void MergeDialog::showFindings(const Ticks& ticks) {
    findings_->clear();
    std::vector<ws::SemanticFinding> found;
    QString newer;
    const auto look = [&](const ws::StagedMerge& ready) {
        found = ws::semanticFindings(ready);
        if (auto* service = doc_->workspaceService()) newer = changedSinceDraftText(ws::newerNotesOfMerge(*service, ready));
    };
    if (staged_ && staged_->clean()) {
        look(*staged_);
    } else if (staged_) {  // choices that cannot be combined are refused by Merge, with the reason
        if (const auto ready = ws::resolveConflicts(*staged_, choices()); ready.ok()) look(ready.value());
    }
    newerNotes_->setText(newer);
    newerNotes_->setVisible(!newer.isEmpty());
    for (const auto& f : found) {
        auto* line = new QListWidgetItem(q(ws::semanticFindingText(f)), findings_);
        line->setData(Qt::UserRole, q(f.key));
        line->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsUserCheckable);
        line->setCheckState(ticks.count({q(f.key), line->text()}) ? Qt::Checked : Qt::Unchecked);
    }
    findingsText_->setVisible(!found.empty());
    findings_->setVisible(!found.empty());
}

int MergeDialog::openFindings() const { return findings_->count() - static_cast<int>(tickedFindings().size()); }

// MG-5350: the choices are answers to rows, so they stand for every row that is still the same. MG-4773: so do the ticks.
bool MergeDialog::prepareAgain() {
    const auto applied = staged_->applied;  // names only, so a newer version of the source counts as different too
    const ws::RevisionId incoming = staged_->incomingRevision;
    const auto rows = rows_;
    std::vector<ws::ConflictChoice> choices;
    for (int r = 0; r < static_cast<int>(rows.size()); ++r) choices.push_back(choiceIn(r));
    const QString source = preparedFrom_;
    const ws::MergeScope scope = preparedScope_;
    const Ticks ticks = tickedFindings();
    if (!prepareFrom(source, scope)) return false;
    bool same = incoming == staged_->incomingRevision && applied == staged_->applied && rows.size() == rows_.size();
    for (std::size_t now = 0; now < rows_.size(); ++now) {
        const auto was = std::find_if(rows.begin(), rows.end(), [&](const ws::ConflictRow& row) {
            const ws::ConflictRow& it = rows_[now];
            return row.key == it.key && row.baseText == it.baseText && row.currentText == it.currentText && row.incomingText == it.incomingText;
        });
        if (was == rows.end() || !setChoice(static_cast<int>(now), choices[static_cast<std::size_t>(was - rows.begin())])) same = false;
    }
    showFindings(ticks);
    if (openFindings() > 0) same = false;  // a finding that the person hasn't seen
    if (!same)  // owner wording, draft
        status_->setText(tr("Branch %1 has a new version, so the merge was prepared again. Nothing was merged: look at it, then press Merge.").arg(doc_->activeBranch()) +
                         QLatin1Char(' ') + status_->text());
    return same;
}

bool MergeDialog::askChangedBranch() {
    const QStringList places = changedSince(seen_ ? *seen_ : shownVersion(*doc_->bridge()), *staged_);
    if (places.isEmpty() || doc_->workspaceService()->readOnly()) {
        seen_ = preparedVersion(*staged_);
        return true;
    }
    // Owner wording, draft.
    const QString text = changedBranchText(doc_->activeBranch(), places) + QStringLiteral("\n\n") +
                         tr("The merge goes into the branch as it is now. Your yes is for this version of the branch only.\n\nMerge anyway?");
    if (QMessageBox::question(this, tr("Merge from branch"), text, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
        seen_ = preparedVersion(*staged_);
        return true;
    }
    QString said = tr("Not merged: branch %1 changed and you said no. Nothing was merged.").arg(doc_->activeBranch());
    if (doc_->followCommittedHead()) {
        seen_ = shownVersion(*doc_->bridge());
        said += QLatin1Char(' ') + tr("The studio shows the branch as it is now.");
    }
    status_->setText(said);
    return false;
}

bool MergeDialog::mergeNow() {
    if (!staged_) return false;
    if (const int open = openFindings(); open > 0) {
        status_->setText(tr("Not merged: %1 problem(s) are not ticked. Nothing was written.").arg(open));
        findings_->setFocus();
        return false;
    }
    QString why, numbers;
    const auto refused = [&] {
        status_->setText(tr("Not merged (%1): %2").arg(doc_->lastErrorCode(), why));
        return false;
    };
    if (!doc_->flushAutosave(&why)) return refused();
    for (;;) {
        if (!doc_->activeBranchIsAt(staged_->currentRevision) && !prepareAgain()) return false;
        if (!askChangedBranch()) return false;
        std::vector<StudioDocument::ApprovedFinding> approved;
        for (const auto& [key, sentence] : tickedFindings()) approved.push_back({key.toStdString(), sentence.toStdString()});
        if (doc_->commitMerge(*staged_, choices(), tr("Merge from %1").arg(preparedFrom_), &why, &numbers, approved)) break;
        // Another writer stored after the yes, so nothing was merged: the newer change is asked in its turn.
        if (doc_->lastErrorCode() != QLatin1String("ws.service.stale") || doc_->activeBranchIsAt(staged_->currentRevision)) return refused();
    }
    status_->setText(tr("Merged into %1.").arg(doc_->activeBranch()));
    if (!numbers.isEmpty()) status_->setText(status_->text() + tr(" New numbers: %1.").arg(numbers));  // MG-5351
    if (!newerNotes_->text().isEmpty()) status_->setText(status_->text() + QLatin1Char(' ') + newerNotes_->text());  // MG-4929
    return true;
}

QString MergeDialog::statusText() const { return status_->text(); }

}  // namespace mg::gui
