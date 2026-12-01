// MG-473 agent handoff panel.
#include "agent_handoff_panel.h"

#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString joined(const std::vector<std::string>& v) {
    QStringList l;
    for (const auto& s : v) l << q(s);
    return l.isEmpty() ? QObject::tr("none") : l.join(", ");
}
}  // namespace

AgentHandoffPanel::AgentHandoffPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent)
    : QWidget(parent), song_(&song), sessions_(&sessions) {
    setObjectName("agentHandoffPanel");
    setAccessibleName(tr("Agent hand-offs"));
    auto* root = new QVBoxLayout(this);
    table_ = new QTableWidget(0, 6, this);
    table_->setObjectName("agentHandoffTable");
    table_->setAccessibleName(tr("Tasks with their input version, outputs and stale state"));
    table_->setHorizontalHeaderLabels({tr("Task"), tr("Role"), tr("State"), tr("Input version"), tr("Outputs"), tr("Stale")});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setTabKeyNavigation(false);
    table_->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(table_, 2);
    detail_ = new QPlainTextEdit(this);
    detail_->setObjectName("agentHandoffDetail");
    detail_->setAccessibleName(tr("Selected task: inputs, hand-offs, outputs, edges and traces"));
    detail_->setReadOnly(true);
    detail_->setTabChangesFocus(true);
    root->addWidget(detail_, 2);
    text_ = new QPlainTextEdit(this);
    text_->setObjectName("agentHandoffText");
    text_->setAccessibleName(tr("All hand-offs as text"));
    text_->setReadOnly(true);
    text_->setTabChangesFocus(true);
    root->addWidget(text_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("agentHandoffStatus");
    status_->setAccessibleDescription(tr("Agent hand-off status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(table_, &QTableWidget::currentCellChanged, this, [this](int row, int, int, int) { showDetail(row); });
    exposeLabelTextTree(this);
    status_->setText(tr("No session selected."));
}

bool AgentHandoffPanel::showSession(const QString& sessionId) {
    table_->setRowCount(0);
    detail_->clear();
    view_ = {};
    auto id = ws::SessionId::parse(sessionId.toStdString());
    auto v = id.ok() ? orch::buildHandoffView(*song_, *sessions_, id.value()) : Result<orch::HandoffView>(id.error());
    if (!v.ok()) {
        text_->clear();
        status_->setText(tr("The hand-offs could not be read: %1").arg(q(v.error().message)));
        return false;
    }
    view_ = std::move(v).take();
    for (const auto& t : view_.tasks) {
        const int r = table_->rowCount();
        table_->insertRow(r);
        table_->setItem(r, 0, new QTableWidgetItem(q(t.key)));
        table_->setItem(r, 1, new QTableWidgetItem(q(t.role)));
        table_->setItem(r, 2, new QTableWidgetItem(q(std::string(orch::taskStateName(t.state)))));
        table_->setItem(r, 3, new QTableWidgetItem(tr("%1 (sequence %2)").arg(q(t.baseRevision.str())).arg(t.baseSequence)));
        QString outputs = t.candidates.empty() && t.outcomes.empty()
                              ? tr("nothing produced yet")
                              : tr("%1 candidate(s), %2 result outcome(s)").arg(t.candidates.size()).arg(t.outcomes.size());
        table_->setItem(r, 4, new QTableWidgetItem(outputs));
        QStringList st;
        if (t.stale()) st << tr("stale");
        if (!t.baseIsHead) st << tr("behind the branch");
        table_->setItem(r, 5, new QTableWidgetItem(st.isEmpty() ? tr("current") : st.join(", ")));
    }
    text_->setPlainText(q(view_.text()));
    QString s = tr("%1 task(s), %2 dependency edge(s).").arg(view_.tasks.size()).arg(view_.edges.size());
    if (!view_.notes.empty()) s += " " + tr("%1 record(s) could not be read; see the text.").arg(view_.notes.size());
    status_->setText(s + " " + tr("Nothing was changed by viewing."));
    return true;
}

void AgentHandoffPanel::showDetail(int row) {
    if (row < 0 || row >= static_cast<int>(view_.tasks.size())) {
        detail_->clear();
        return;
    }
    const auto& t = view_.tasks[static_cast<std::size_t>(row)];
    QString d = q(t.text());
    auto up = orch::traceUpstream(view_, t.key);
    auto down = orch::traceDownstream(view_, t.key);
    d += tr("Upstream (everything it depends on): %1\n").arg(up.ok() ? joined(up.value()) : q(up.error().message));
    d += tr("Downstream (everything that depends on it): %1\n").arg(down.ok() ? joined(down.value()) : q(down.error().message));
    detail_->setPlainText(d);
}

bool AgentHandoffPanel::selectTask(const QString& key) {
    for (int r = 0; r < table_->rowCount(); ++r)
        if (table_->item(r, 0)->text() == key) {
            table_->setCurrentCell(r, 0);
            showDetail(r);
            return true;
        }
    return false;
}

int AgentHandoffPanel::rowCount() const { return table_->rowCount(); }
QString AgentHandoffPanel::cellText(int row, int column) const {
    const auto* it = table_->item(row, column);
    return it ? it->text() : QString();
}
QString AgentHandoffPanel::detailText() const { return detail_->toPlainText(); }
QString AgentHandoffPanel::viewText() const { return text_->toPlainText(); }
QString AgentHandoffPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
