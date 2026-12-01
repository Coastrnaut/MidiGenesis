// MG-476 stage history panel.
#include "stage_history_panel.h"

#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QTableWidget* makeTable(QWidget* parent, const QString& spoken, const QStringList& headers) {
    auto* t = new QTableWidget(0, headers.size(), parent);
    t->setAccessibleName(spoken);
    t->setHorizontalHeaderLabels(headers);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setTabKeyNavigation(false);
    t->horizontalHeader()->setStretchLastSection(true);
    return t;
}
}  // namespace

StageHistoryPanel::StageHistoryPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent)
    : QWidget(parent), song_(&song), sessions_(&sessions) {
    setObjectName("stageHistoryPanel");
    setAccessibleName(tr("Stage history"));
    auto* root = new QVBoxLayout(this);
    stages_ = makeTable(this, tr("Session stages with their status and recorded times"),
                        {tr("Stage"), tr("Status"), tr("Started (UTC)"), tr("Completed (UTC)")});
    stages_->setObjectName("stageHistoryStages");
    root->addWidget(stages_, 1);
    timeline_ = makeTable(this, tr("Recorded session events, decisions and checkpoints"),
                          {tr("Time (UTC)"), tr("Kind"), tr("By"), tr("Detail")});
    timeline_->setObjectName("stageHistoryTimeline");
    root->addWidget(timeline_, 2);
    text_ = new QPlainTextEdit(this);
    text_->setObjectName("stageHistoryText");
    text_->setAccessibleName(tr("Full stage history as text"));
    text_->setReadOnly(true);
    text_->setTabChangesFocus(true);
    root->addWidget(text_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("stageHistoryStatus");
    status_->setAccessibleDescription(tr("Stage history status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    exposeLabelTextTree(this);
    status_->setText(tr("No session selected."));
}

bool StageHistoryPanel::showSession(const QString& sessionId) {
    stages_->setRowCount(0);
    timeline_->setRowCount(0);
    auto id = ws::SessionId::parse(sessionId.toStdString());
    auto h = id.ok() ? orch::buildStageHistory(*song_, *sessions_, id.value()) : Result<orch::StageHistory>(id.error());
    if (!h.ok()) {
        text_->clear();
        status_->setText(tr("The stage history could not be read: %1").arg(q(h.error().message)));
        return false;
    }
    const auto& v = h.value();
    for (const auto& s : v.stages) {
        const int r = stages_->rowCount();
        stages_->insertRow(r);
        stages_->setItem(r, 0, new QTableWidgetItem(q(std::string(orch::durableSessionStageName(s.stage)))));
        stages_->setItem(r, 1, new QTableWidgetItem(q(std::string(orch::stageStatusName(s.status)))));
        stages_->setItem(r, 2, new QTableWidgetItem(s.started ? q(ws::formatUtc(s.started->at)) : tr("-")));
        stages_->setItem(r, 3, new QTableWidgetItem(s.completed ? q(ws::formatUtc(s.completed->at)) : tr("-")));
    }
    for (const auto& e : v.entries) {
        const int r = timeline_->rowCount();
        timeline_->insertRow(r);
        timeline_->setItem(r, 0, new QTableWidgetItem(q(ws::formatUtc(e.at))));
        timeline_->setItem(r, 1, new QTableWidgetItem(q(std::string(orch::timelineKindName(e.kind)))));
        timeline_->setItem(r, 2, new QTableWidgetItem(e.actor.empty() ? tr("(no actor recorded)") : q(e.actor)));
        timeline_->setItem(r, 3, new QTableWidgetItem(q(e.detail)));
    }
    text_->setPlainText(q(v.text()));
    QString st = tr("%1 recorded entries. Times are as recorded; nothing is estimated.").arg(v.entries.size());
    if (!v.notes.empty()) st += " " + tr("%1 record(s) could not be read; see the text.").arg(v.notes.size());
    status_->setText(st);
    return true;
}

int StageHistoryPanel::stageRows() const { return stages_->rowCount(); }
int StageHistoryPanel::timelineRows() const { return timeline_->rowCount(); }
QString StageHistoryPanel::stageCell(int row, int column) const {
    const auto* it = stages_->item(row, column);
    return it ? it->text() : QString();
}
QString StageHistoryPanel::timelineCell(int row, int column) const {
    const auto* it = timeline_->item(row, column);
    return it ? it->text() : QString();
}
QString StageHistoryPanel::historyText() const { return text_->toPlainText(); }
QString StageHistoryPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
