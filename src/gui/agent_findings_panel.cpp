// MG-472 agent findings panel.
#include "agent_findings_panel.h"

#include <QEvent>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"
#ifdef Q_OS_MACOS
#include "mac_enter_activates.h"  // MAC-RUN-011
#endif

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString severityCell(const orch::AgentFinding& f) {
    if (!f.severity) return QObject::tr("not recorded");
    return QStringLiteral("%1 (%2)").arg(q(std::string(orch::severityLevelName(f.level)))).arg(QString::number(*f.severity, 'g', 3));
}
QString sourceCell(orch::FindingSource s) {
    switch (s) {
        case orch::FindingSource::Critic: return QObject::tr("critic report");
        case orch::FindingSource::Result: return QObject::tr("summary supplied with a result");
        case orch::FindingSource::CritiqueRound: return QObject::tr("critique round");
    }
    return {};
}
}  // namespace

AgentFindingsPanel::AgentFindingsPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent)
    : QWidget(parent), song_(&song), sessions_(&sessions) {
    setObjectName("agentFindingsPanel");
    setAccessibleName(tr("Role findings"));
    auto* root = new QVBoxLayout(this);
    table_ = new QTableWidget(0, 6, this);
    table_->setObjectName("agentFindingsTable");
    table_->setAccessibleName(tr("Findings; press Enter to go to the bars and notes of the current finding"));
    table_->setHorizontalHeaderLabels({tr("Severity"), tr("Support"), tr("Role"), tr("Where"), tr("Explanation"), tr("Source")});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setTabKeyNavigation(false);
    table_->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(table_, 2);
    caveats_ = new QPlainTextEdit(this);
    caveats_->setObjectName("agentFindingsCaveats");
    caveats_->setAccessibleName(tr("Caveats of the current finding"));
    caveats_->setReadOnly(true);
    caveats_->setTabChangesFocus(true);
    root->addWidget(caveats_, 1);
    text_ = new QPlainTextEdit(this);
    text_->setObjectName("agentFindingsText");
    text_->setAccessibleName(tr("All findings as text"));
    text_->setReadOnly(true);
    text_->setTabChangesFocus(true);
    root->addWidget(text_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("agentFindingsStatus");
    status_->setAccessibleDescription(tr("Role findings status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(table_, &QTableWidget::currentCellChanged, this, [this](int row, int, int, int) { showCaveats(row); });
    // Enter/Return on the current row and double-click both arrive as activated (one signal per gesture).
#ifdef Q_OS_MACOS
    enterActivates(table_);  // MAC-RUN-011
#endif
    connect(table_, &QAbstractItemView::activated, this, [this](const QModelIndex& index) { activateRow(index.row()); });
    exposeLabelTextTree(this);
    status_->setText(tr("No session selected."));
}

bool AgentFindingsPanel::showSession(const QString& sessionId) {
    table_->setRowCount(0);
    caveats_->clear();
    view_ = {};
    hasTarget_ = false;
    auto id = ws::SessionId::parse(sessionId.toStdString());
    if (!id.ok()) {
        text_->clear();
        status_->setText(tr("The findings could not be read: %1").arg(q(id.error().message)));
        return false;
    }
    auto v = orch::buildFindingsView(*song_, *sessions_, id.value());
    if (!v.ok()) {
        text_->clear();
        status_->setText(tr("The findings could not be read: %1").arg(q(v.error().message)));
        return false;
    }
    view_ = std::move(v).take();
    for (const auto& f : view_.findings) {
        const int r = table_->rowCount();
        table_->insertRow(r);
        table_->setItem(r, 0, new QTableWidgetItem(severityCell(f)));
        table_->setItem(r, 1, new QTableWidgetItem(q(f.supportText())));  // MG-2243
        table_->setItem(r, 2, new QTableWidgetItem(q(f.role)));
        table_->setItem(r, 3, new QTableWidgetItem(q(f.where())));
        table_->setItem(r, 4, new QTableWidgetItem(q(f.explanation)));
        table_->setItem(r, 5, new QTableWidgetItem(sourceCell(f.source)));
    }
    text_->setPlainText(q(view_.text()));
    QString s = view_.findings.empty() ? tr("No findings were recorded for this session.")
                                       : tr("%1 finding(s). Press Enter on a finding to go to its bars and notes.").arg(view_.findings.size());
    if (!view_.notes.empty()) s += " " + tr("%1 record(s) could not be read; see the text.").arg(view_.notes.size());
    status_->setText(s + " " + tr("Nothing was changed by viewing."));
    return true;
}

void AgentFindingsPanel::showCaveats(int row) {
    if (row < 0 || row >= static_cast<int>(view_.findings.size())) {
        caveats_->clear();
        return;
    }
    QStringList lines{q(view_.findings[static_cast<std::size_t>(row)].sourceText())};  // MG-2705
    for (const auto& c : view_.findings[static_cast<std::size_t>(row)].caveats) lines << q(c);
    caveats_->setPlainText(lines.join("\n"));
}

bool AgentFindingsPanel::activateRow(int row) {
    if (row < 0 || row >= static_cast<int>(view_.findings.size())) return false;
    if (view_.findings[static_cast<std::size_t>(row)].target.wholeSong) {  // MG-2243: nothing to jump to
        hasTarget_ = false;
        status_->setText(tr("This finding is about the whole song; the view stays where it is."));
        return true;
    }
    last_ = view_.findings[static_cast<std::size_t>(row)].target;
    hasTarget_ = true;
    QList<qint64> notes;
    for (StableId n : last_.notes) notes << static_cast<qint64>(n);
    status_->setText(tr("Going to %1.").arg(q(last_.text())));
    emit navigateRequested(q(last_.track), static_cast<qint64>(last_.fromTick), static_cast<qint64>(last_.toTick), notes);
    return true;
}

int AgentFindingsPanel::rowCount() const { return table_->rowCount(); }
QString AgentFindingsPanel::cellText(int row, int column) const {
    const auto* it = table_->item(row, column);
    return it ? it->text() : QString();
}
QString AgentFindingsPanel::caveatText() const { return caveats_->toPlainText(); }
QString AgentFindingsPanel::viewText() const { return text_->toPlainText(); }
QString AgentFindingsPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
