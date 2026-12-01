// MG-475 result summary panel.
#include "result_summary_panel.h"

#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

ResultSummaryPanel::ResultSummaryPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent)
    : QWidget(parent), song_(&song), sessions_(&sessions) {
    setObjectName("resultSummaryPanel");
    setAccessibleName(tr("Agent result summaries"));
    auto* root = new QVBoxLayout(this);
    counts_ = new QLabel(this);
    counts_->setObjectName("resultSummaryCounts");
    counts_->setAccessibleDescription(tr("Number of outputs per outcome"));
    counts_->setWordWrap(true);
    root->addWidget(counts_);
    table_ = new QTableWidget(0, 5, this);
    table_->setObjectName("resultSummaryTable");
    table_->setAccessibleName(tr("Outputs with their outcome and recorded reason"));
    table_->setHorizontalHeaderLabels({tr("Role"), tr("Task"), tr("Outcome"), tr("Reason"), tr("Stored artifact")});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setTabKeyNavigation(false);
    table_->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(table_, 2);
    text_ = new QPlainTextEdit(this);
    text_->setObjectName("resultSummaryText");
    text_->setAccessibleName(tr("Plain-text summary of all outputs"));
    text_->setReadOnly(true);
    text_->setTabChangesFocus(true);
    root->addWidget(text_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("resultSummaryStatus");
    status_->setAccessibleDescription(tr("Result summary status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    exposeLabelTextTree(this);
    status_->setText(tr("No session selected."));
}

bool ResultSummaryPanel::showSession(const QString& sessionId) {
    table_->setRowCount(0);
    counts_->clear();
    auto id = ws::SessionId::parse(sessionId.toStdString());
    auto s = id.ok() ? orch::buildResultSummary(*song_, *sessions_, id.value()) : Result<orch::ResultSummary>(id.error());
    if (!s.ok()) {
        text_->clear();
        status_->setText(tr("The results could not be read: %1").arg(q(s.error().message)));
        return false;
    }
    const auto& v = s.value();
    counts_->setText(tr("%1 accepted, %2 rejected, %3 revision requested, %4 withdrawn, %5 waiting; %6 with no musical change, %7 refused at validation.")
                         .arg(v.accepted)
                         .arg(v.rejected)
                         .arg(v.revisionRequested)
                         .arg(v.withdrawn)
                         .arg(v.waiting)
                         .arg(v.summarized)
                         .arg(v.quarantined));
    for (const auto& l : v.lines) {
        const int r = table_->rowCount();
        table_->insertRow(r);
        table_->setItem(r, 0, new QTableWidgetItem(q(l.role)));
        table_->setItem(r, 1, new QTableWidgetItem(q(l.taskKey)));
        QString outcome = q(std::string(orch::outputOutcomeName(l.outcome)));
        if (l.cause != orch::WithdrawnCause::None) outcome += QStringLiteral(" (%1)").arg(q(std::string(orch::withdrawnCauseName(l.cause))));
        table_->setItem(r, 2, new QTableWidgetItem(outcome));
        table_->setItem(r, 3, new QTableWidgetItem(q(l.reason)));
        table_->setItem(r, 4, new QTableWidgetItem(tr("candidate %1, version %2").arg(q(l.record.substr(0, 12)), q(l.candidateRevision.str()))));
    }
    text_->setPlainText(q(v.text()));
    QString st = tr("%1 output(s). Nothing was changed by viewing.").arg(v.lines.size());
    if (!v.notes.empty()) st += " " + tr("%1 record(s) could not be read; see the text.").arg(v.notes.size());
    status_->setText(st);
    return true;
}

int ResultSummaryPanel::rowCount() const { return table_->rowCount(); }
QString ResultSummaryPanel::cellText(int row, int column) const {
    const auto* it = table_->item(row, column);
    return it ? it->text() : QString();
}
QString ResultSummaryPanel::countsText() const { return counts_->text(); }
QString ResultSummaryPanel::summaryText() const { return text_->toPlainText(); }
QString ResultSummaryPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
