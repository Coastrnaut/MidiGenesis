// Candidate decisions panel (MG-507..MG-510).
#include "candidate_decisions_panel.h"

#include <utility>

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/orchestration/candidate_branch.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString shortHash(const std::string& h) { return q(h.substr(0, 12)); }
QString providerText(const std::optional<ws::ProviderRef>& p) {
    if (!p) return QObject::tr("provider not recorded");
    return q(p->profile) + (p->model.empty() ? QString() : ", " + q(p->model));
}
}  // namespace

CandidateDecisionsPanel::CandidateDecisionsPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("candidateDecisionsPanel");
    setAccessibleName(tr("Candidate decisions"));
    auto* root = new QVBoxLayout(this);
    list_ = new QTreeWidget(this);
    list_->setObjectName("candidateDecisionsList");
    list_->setAccessibleName(tr("Saved assistant candidates, newest first"));
    list_->setHeaderLabels({tr("Candidate"), tr("Role"), tr("Source"), tr("Status"), tr("Content")});
    list_->setRootIsDecorated(false);
    list_->setAllColumnsShowFocus(true);
    root->addWidget(list_, 1);
    auto* form = new QFormLayout();
    name_ = new QLineEdit(this);
    name_->setObjectName("candidateDecisionsName");
    name_->setAccessibleName(tr("Name of the new alternative"));
    form->addRow(tr("Alternative &name"), name_);
    root->addLayout(form);
    auto* buttons = new QHBoxLayout();
    keep_ = new QPushButton(tr("Keep as alternative (Alt+K)"), this);
    keep_->setObjectName("candidateDecisionsKeep");
    keep_->setAccessibleName(tr("Keep the selected candidate as a named alternative; the song is not changed"));
    refresh_ = new QPushButton(tr("Refresh (Alt+U)"), this);
    refresh_->setObjectName("candidateDecisionsRefresh");
    refresh_->setAccessibleName(tr("Read the saved candidates again"));
    for (auto* b : {keep_, refresh_}) buttons->addWidget(b);
    buttons->addStretch(1);
    root->addLayout(buttons);
    detail_ = new QPlainTextEdit(this);
    detail_->setObjectName("candidateDecisionsDetail");
    detail_->setAccessibleName(tr("Details of the last decision"));
    detail_->setReadOnly(true);
    detail_->setTabChangesFocus(true);
    root->addWidget(detail_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("candidateDecisionsStatus");
    status_->setAccessibleDescription(tr("Candidate decisions status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    // Explicit panel shortcuts (as in the approval inbox): they never clash with the main menu access keys.
    const std::pair<QPushButton*, QKeySequence> keys[] = {{keep_, QKeySequence(Qt::ALT | Qt::Key_K)},
                                                          {refresh_, QKeySequence(Qt::ALT | Qt::Key_U)}};
    for (const auto& [b, k] : keys) {
        auto* sc = new QShortcut(k, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(sc, &QShortcut::activated, b, [b] { if (b->isEnabled()) b->click(); });
        b->setAccessibleDescription(tr("Shortcut %1").arg(k.toString(QKeySequence::NativeText)));
    }
    connect(keep_, &QPushButton::clicked, this, [this] { keepSelected(); });
    connect(refresh_, &QPushButton::clicked, this, [this] { refresh(); });
    connect(list_, &QTreeWidget::currentItemChanged, this, [this] { onSelectionChanged(); });
    exposeLabelTextTree(this);
    refresh();
}

void CandidateDecisionsPanel::refresh() {
    list_->clear();
    candidates_.clear();
    auto listed = ws::listCandidateVersions(*song_);
    if (!listed.ok()) {
        status_->setText(tr("The candidates could not be read: %1").arg(q(listed.error().message)));
        updateButtons();
        return;
    }
    candidates_ = std::move(listed).take();
    for (const auto& c : candidates_) {
        auto kept = orch::alternativesOfCandidate(*song_, c.revision);
        const QString status = kept.ok() && !kept->empty() ? tr("kept as %1 alternative(s)").arg(kept->size()) : tr("open");
        auto* row = new QTreeWidgetItem(list_, {q(c.branch), q(c.role), providerText(c.provider), status, shortHash(c.hash)});
        const QString spoken = tr("Candidate %1 by %2, %3, %4, content %5").arg(q(c.branch), q(c.role), providerText(c.provider), status, shortHash(c.hash));
        for (int col = 0; col < 5; ++col) row->setData(col, Qt::AccessibleTextRole, spoken);
    }
    for (int col = 0; col < 5; ++col) list_->resizeColumnToContents(col);
    if (!candidates_.empty()) list_->setCurrentItem(list_->topLevelItem(0));
    status_->setText(candidates_.empty() ? tr("No assistant candidates are saved in this song.") : tr("%1 saved candidate(s).").arg(candidates_.size()));
    onSelectionChanged();
}

int CandidateDecisionsPanel::candidateCount() const { return static_cast<int>(candidates_.size()); }

QStringList CandidateDecisionsPanel::rowTexts() const {
    QStringList out;
    for (int i = 0; i < list_->topLevelItemCount(); ++i) out << list_->topLevelItem(i)->data(0, Qt::AccessibleTextRole).toString();
    return out;
}

bool CandidateDecisionsPanel::selectRow(int row) {
    if (row < 0 || row >= list_->topLevelItemCount()) return false;
    list_->setCurrentItem(list_->topLevelItem(row));
    return true;
}

QString CandidateDecisionsPanel::alternativeName() const { return name_->text(); }

const ws::CandidateVersion* CandidateDecisionsPanel::selected() const {
    const int i = list_->indexOfTopLevelItem(list_->currentItem());
    if (i < 0 || i >= static_cast<int>(candidates_.size())) return nullptr;
    return &candidates_[static_cast<std::size_t>(i)];
}

void CandidateDecisionsPanel::onSelectionChanged() {
    if (const auto* c = selected()) {
        auto sel = orch::resolveSelection(*song_, {c->revision.str(), c->hash});
        if (sel.ok()) {
            auto name = orch::suggestAlternativeName(*song_, sel.value());
            if (name.ok()) name_->setText(q(name.value()));
        }
    } else {
        name_->clear();
    }
    updateButtons();
}

bool CandidateDecisionsPanel::keepSelected() {
    const auto* c = selected();
    if (!c) return false;
    const QString name = name_->text().trimmed();
    if (name.isEmpty()) {
        status_->setText(tr("Name the alternative first."));
        return false;
    }
    auto r = orch::keepAsAlternative(*song_, {c->revision.str(), c->hash}, name.toStdString(), "", "kept after comparison", ws::Actor::user());
    if (!r.ok()) {
        status_->setText(tr("Not kept (%1): %2").arg(q(r.error().code), q(r.error().message)));
        return false;
    }
    QString detail = tr("Kept as alternative \"%1\".\nCandidate version %2 by %3 (%4), content %5.\nThe song (main) is unchanged: %6.")
                         .arg(q(r->promotion.branch.name), q(r->candidate.revision.str()), q(r->candidate.role), providerText(r->candidate.provider),
                              q(r->candidate.hash), r->mainUnchanged() ? tr("yes") : tr("no"));
    if (r->candidate.record)
        detail += tr("\nTask %1, prepared against version %2.").arg(q(r->candidate.record->task.str()), q(r->candidate.record->baseRevision.str()));
    if (!r->earlierAlternatives.empty()) {
        QStringList names;
        for (const auto& n : r->earlierAlternatives) names << q(n);
        detail += tr("\nAlready kept before as: %1.").arg(names.join(", "));
    }
    detail_->setPlainText(detail);
    const QString kept = q(r->promotion.branch.name);
    refresh();
    status_->setText(tr("Kept as alternative \"%1\"; the song itself is unchanged.").arg(kept));
    emit workspaceChanged();
    return true;
}

QString CandidateDecisionsPanel::detailText() const { return detail_->toPlainText(); }
QString CandidateDecisionsPanel::statusText() const { return status_->text(); }

void CandidateDecisionsPanel::updateButtons() {
    const bool any = selected() != nullptr;
    keep_->setEnabled(any && !song_->readOnly());
}

}  // namespace mg::gui
