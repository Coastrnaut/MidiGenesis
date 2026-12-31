// MG-480 reviewer dashboard panel.
#include "reviewer_dashboard_panel.h"

#include <utility>

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString num(double v) { return QString::number(v, 'g', 3); }
}  // namespace

ReviewerDashboardPanel::ReviewerDashboardPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent)
    : QWidget(parent), song_(&song), sessions_(&sessions) {
    setObjectName("reviewerDashboardPanel");
    setAccessibleName(tr("Reviewer dashboard"));
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    branch_ = new QComboBox(this);
    branch_->setObjectName("reviewerDashboardBranch");
    branch_->setAccessibleName(tr("Song version to review (branch)"));
    auto bs = song_->branches();
    if (bs.ok())
        for (const auto& b : bs.value()) branch_->addItem(q(b.name), q(b.name));
    form->addRow(tr("&Branch"), branch_);
    root->addLayout(form);
    basis_ = new QLabel(this);
    basis_->setObjectName("reviewerDashboardBasis");
    basis_->setWordWrap(true);
    basis_->setText(q(orch::kMeasurementBasis));
    basis_->setAccessibleName(basis_->text());
    root->addWidget(basis_);
    counts_ = new QLabel(this);
    counts_->setObjectName("reviewerDashboardCounts");
    counts_->setWordWrap(true);
    root->addWidget(counts_);
    coverage_ = new QTreeWidget(this);
    coverage_->setObjectName("reviewerDashboardCoverage");
    coverage_->setAccessibleName(tr("Review coverage per section"));
    coverage_->setHeaderLabels({tr("Section"), tr("Bars"), tr("Review"), tr("Tasks")});
    coverage_->setRootIsDecorated(false);
    coverage_->setAllColumnsShowFocus(true);
    root->addWidget(coverage_, 1);
    findings_ = new QTreeWidget(this);
    findings_->setObjectName("reviewerDashboardFindings");
    findings_->setAccessibleName(tr("Measured findings: unresolved, then no longer flagged, then not counted as resolved"));
    findings_->setHeaderLabels({tr("State"), tr("Metric"), tr("Where"), tr("Measured"), tr("Typical"), tr("Deviation"), tr("Section")});
    findings_->setRootIsDecorated(false);
    findings_->setAllColumnsShowFocus(true);
    root->addWidget(findings_, 2);
    notMeasured_ = new QListWidget(this);
    notMeasured_->setObjectName("reviewerDashboardNotMeasured");
    notMeasured_->setAccessibleName(tr("Metrics that could not be measured, with the reason"));
    root->addWidget(notMeasured_, 1);
    auto* buttons = new QHBoxLayout();
    refresh_ = new QPushButton(tr("Refresh (Alt+U)"), this);
    refresh_->setObjectName("reviewerDashboardRefresh");
    refresh_->setAccessibleName(tr("Measure the chosen version again"));
    buttons->addWidget(refresh_);
    buttons->addStretch(1);
    root->addLayout(buttons);
    status_ = new QLabel(this);
    status_->setObjectName("reviewerDashboardStatus");
    status_->setAccessibleDescription(tr("Reviewer dashboard status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    auto* sc = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_U), this);
    sc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(sc, &QShortcut::activated, refresh_, [this] { refresh_->click(); });
    refresh_->setAccessibleDescription(tr("Shortcut %1").arg(QKeySequence(Qt::ALT | Qt::Key_U).toString(QKeySequence::NativeText)));
    connect(refresh_, &QPushButton::clicked, this, [this] { refresh(); });
    connect(branch_, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    exposeLabelTextTree(this);
    refresh();
}

void ReviewerDashboardPanel::refresh() {
    coverage_->clear();
    findings_->clear();
    notMeasured_->clear();
    const std::string branch = branch_->currentData().toString().toStdString();
    auto d = orch::buildReviewerDashboard(*song_, *sessions_, branch.empty() ? std::string("main") : branch);
    if (!d.ok()) {
        dashboard_ = {};
        counts_->setText(QString());
        status_->setText(tr("The dashboard could not be built: %1").arg(q(d.error().message)));
        return;
    }
    dashboard_ = std::move(d).take();
    counts_->setText(q(dashboard_.countsText()));
    counts_->setAccessibleName(counts_->text());
    for (const auto& r : dashboard_.coverage) {
        auto* it = new QTreeWidgetItem(coverage_, {q(r.section), tr("%1-%2").arg(r.fromBar).arg(r.toBar), q(std::string(orch::coverageStatusWords(r.status))),
                                                   QString::number(r.tasks.size())});
        it->setData(0, Qt::AccessibleTextRole, q(r.text()));
    }
    for (const auto& f : dashboard_.findings) {
        QStringList secs;
        for (const auto& s : f.sections) secs << q(s);
        const QString where = (f.bars <= 1 ? tr("bar %1").arg(f.bar) : tr("bars %1-%2").arg(f.bar).arg(f.bar + f.bars - 1)) +
                              (f.track.empty() ? QString() : tr(", track %1").arg(q(f.track)));
        auto* it = new QTreeWidgetItem(findings_, {tr("unresolved"), q(f.metric), where, num(f.value), num(f.typical), num(f.deviation), secs.join(", ")});
        it->setData(0, Qt::AccessibleTextRole, tr("Unresolved: %1").arg(q(f.text())));
    }
    for (const auto& r : dashboard_.resolved) {
        auto* it = new QTreeWidgetItem(findings_, {tr("no longer flagged"), q(r.citation.metric), tr("bar %1").arg(r.citation.bar), QString(), QString(), QString(), QString()});
        it->setData(0, Qt::AccessibleTextRole, q(r.text()));
    }
    for (const auto& r : dashboard_.notResolved) {  // MG-3333: no longer flagged, but the round did not change the bars as asked
        auto* it = new QTreeWidgetItem(findings_, {tr("not counted as resolved"), q(r.citation.metric),
                                                   r.citation.located ? tr("bar %1").arg(r.citation.bar) : tr("not located"), QString(), QString(), QString(),
                                                   QString()});
        it->setData(0, Qt::AccessibleTextRole, q(r.text()));
    }
    for (const auto& n : dashboard_.notMeasured) notMeasured_->addItem(tr("%1: not measured - %2").arg(q(n.metric), q(n.reason)));
    QString st = dashboard_.criticError.empty() ? tr("Measured version %1 of %2.").arg(q(dashboard_.revision.str()), q(dashboard_.branch))
                                                : tr("Nothing could be measured on this version (%1).").arg(q(dashboard_.criticError));
    for (const auto& n : dashboard_.notes) st += " " + q(n);
    status_->setText(st);
}

bool ReviewerDashboardPanel::selectBranch(const QString& name) {
    const int i = branch_->findData(name);
    if (i < 0) return false;
    branch_->setCurrentIndex(i);
    return true;
}

QString ReviewerDashboardPanel::basisText() const { return basis_->text(); }
QString ReviewerDashboardPanel::countsText() const { return counts_->text(); }

QStringList ReviewerDashboardPanel::coverageTexts() const {
    QStringList out;
    for (int i = 0; i < coverage_->topLevelItemCount(); ++i) out << coverage_->topLevelItem(i)->data(0, Qt::AccessibleTextRole).toString();
    return out;
}

QStringList ReviewerDashboardPanel::findingTexts() const {
    QStringList out;
    for (int i = 0; i < findings_->topLevelItemCount(); ++i) {
        const QString t = findings_->topLevelItem(i)->data(0, Qt::AccessibleTextRole).toString();
        if (t.startsWith("Unresolved")) out << t;
    }
    return out;
}

QStringList ReviewerDashboardPanel::notMeasuredTexts() const {
    QStringList out;
    for (int i = 0; i < notMeasured_->count(); ++i) out << notMeasured_->item(i)->text();
    return out;
}

}  // namespace mg::gui
