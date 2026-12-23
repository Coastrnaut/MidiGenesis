// MG-455 proposal detail panel.
#include "proposal_detail_panel.h"

#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/orchestration/coordinator.h"  // MG-3013: roleCellText

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
const char* kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
QString noteText(const std::optional<Note>& n) {
    if (!n) return QObject::tr("-");
    return QStringLiteral("%1%2 start %3 len %4 vel %5")
        .arg(kNames[((n->pitch % 12) + 12) % 12])
        .arg(n->pitch / 12 - 1)
        .arg(n->start)
        .arg(n->duration)
        .arg(n->velocity);
}
QString num(const std::optional<double>& v) { return v ? QString::number(*v, 'g', 4) : QObject::tr("unknown"); }
}  // namespace

ProposalDetailPanel::ProposalDetailPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("proposalDetailPanel");
    setAccessibleName(tr("Proposal detail"));
    auto* root = new QVBoxLayout(this);
    header_ = new QLabel(this);
    header_->setObjectName("proposalDetailHeader");
    header_->setAccessibleDescription(tr("Role, source and versions of the proposal"));
    header_->setWordWrap(true);
    root->addWidget(header_);
    auto* rl = new QLabel(tr(orch::kRationaleHeading), this);
    root->addWidget(rl);
    rationale_ = new QPlainTextEdit(this);
    rationale_->setObjectName("proposalDetailRationale");
    rationale_->setAccessibleName(tr("Summary supplied with the result, not the model's reasoning"));
    rationale_->setReadOnly(true);
    rationale_->setTabChangesFocus(true);
    root->addWidget(rationale_);
    changes_ = new QTableWidget(0, 5, this);
    changes_->setObjectName("proposalDetailChanges");
    changes_->setAccessibleName(tr("Changed notes"));
    changes_->setHorizontalHeaderLabels({tr("Change"), tr("Track"), tr("Bar and beat"), tr("Before"), tr("After")});
    changes_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    changes_->setTabKeyNavigation(false);
    changes_->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(changes_, 1);
    metrics_ = new QTableWidget(0, 4, this);
    metrics_->setObjectName("proposalDetailMetrics");
    metrics_->setAccessibleName(tr("Symbolic measures, base and candidate"));
    metrics_->setHorizontalHeaderLabels({tr("Measure"), tr("Base"), tr("Candidate"), tr("Change")});
    metrics_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    metrics_->setTabKeyNavigation(false);
    metrics_->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(metrics_, 1);
    detail_ = new QPlainTextEdit(this);
    detail_->setObjectName("proposalDetailText");
    detail_->setAccessibleName(tr("Full proposal detail as text"));
    detail_->setReadOnly(true);
    detail_->setTabChangesFocus(true);
    root->addWidget(detail_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("proposalDetailStatus");
    status_->setAccessibleDescription(tr("Proposal detail status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    exposeLabelTextTree(this);
    status_->setText(tr("No proposal selected."));
}

bool ProposalDetailPanel::showCandidate(const QString& recordHash) {
    auto d = orch::proposalDetail(*song_, recordHash.toStdString());
    changes_->setRowCount(0);
    metrics_->setRowCount(0);
    if (!d.ok()) {
        header_->setText(QString());
        rationale_->clear();
        detail_->clear();
        status_->setText(tr("The proposal could not be read: %1").arg(q(d.error().message)));
        return false;
    }
    const auto& v = d.value();
    header_->setText(tr("Role %1%2. Source: %3. Profile %4, model label %5.%6")
                         .arg(q(orch::roleCellText(v.role, false)), v.roleTitle.empty() ? QString() : QStringLiteral(" (%1)").arg(q(v.roleTitle)), q(v.source), q(v.providerProfile),
                              v.model.empty() ? tr("none recorded") : q(v.model), v.stale ? tr(" Stale: the song changed since.") : QString()));
    if (v.rationale && !v.rationale->summary.empty()) {
        QString t = q(v.rationale->summary) + "\n";
        for (const auto& f : v.rationale->findings)
            t += tr("- bar %1%2: %3\n").arg(f.bar).arg(f.track.empty() ? QString() : " (" + q(f.track) + ")", q(f.message));
        t += "\n" + tr(orch::kRationaleDisclaimer);
        rationale_->setPlainText(t);
    } else {
        rationale_->setPlainText(tr("No summary was recorded with this result."));
    }
    for (const auto& c : v.changes) {
        const int r = changes_->rowCount();
        changes_->insertRow(r);
        changes_->setItem(r, 0, new QTableWidgetItem(q(std::string(orch::changeKindOfNoteName(c.kind)))));
        changes_->setItem(r, 1, new QTableWidgetItem(q(c.track)));
        changes_->setItem(r, 2, new QTableWidgetItem(tr("bar %1 beat %2").arg(c.bar).arg(c.beat)));
        changes_->setItem(r, 3, new QTableWidgetItem(noteText(c.before)));
        changes_->setItem(r, 4, new QTableWidgetItem(noteText(c.after)));
    }
    for (const auto& m : v.metrics) {
        const int r = metrics_->rowCount();
        metrics_->insertRow(r);
        metrics_->setItem(r, 0, new QTableWidgetItem(q(m.id)));
        metrics_->setItem(r, 1, new QTableWidgetItem(num(m.base)));
        metrics_->setItem(r, 2, new QTableWidgetItem(num(m.candidate)));
        metrics_->setItem(r, 3, new QTableWidgetItem(m.base && m.candidate ? QString::number(*m.candidate - *m.base, 'g', 4) : tr("unknown")));
    }
    detail_->setPlainText(q(v.text()));
    status_->setText(v.changedRegion ? tr("%1 note change(s) in bars %2-%3. Nothing was changed by viewing.").arg(v.changes.size()).arg(v.fromBar).arg(v.toBar)
                                     : tr("No notes changed. Nothing was changed by viewing."));
    return true;
}

QString ProposalDetailPanel::detailText() const { return detail_->toPlainText(); }
QString ProposalDetailPanel::headerText() const { return header_->text(); }
int ProposalDetailPanel::changeRows() const { return changes_->rowCount(); }
int ProposalDetailPanel::metricRows() const { return metrics_->rowCount(); }
QString ProposalDetailPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
