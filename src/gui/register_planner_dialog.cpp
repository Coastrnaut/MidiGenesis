#include "register_planner_dialog.h"

#include <QHBoxLayout>
#include <cstdlib>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "document.h"
#include "midigenesis/workspace/stale_edit.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString rateText(const arrange::CollisionStats& s) {
    return QObject::tr("%1 (%2 of %3 notes)").arg(s.rate, 0, 'f', 2).arg(s.collidingNotes).arg(s.pitchedNotes);
}
QString shiftText(int shift) {
    if (shift == 0) return QObject::tr("none");
    const int oct = std::abs(shift) / 12;
    return shift > 0 ? QObject::tr("up %n octave(s)", nullptr, oct) : QObject::tr("down %n octave(s)", nullptr, oct);
}
}  // namespace

RegisterPlannerDialog::RegisterPlannerDialog(StudioDocument* doc, QWidget* parent) : QDialog(parent), doc_(doc) {
    setWindowTitle(tr("Register planner"));
    setObjectName("registerPlannerDialog");
    setAccessibleName(tr("Whole-mix register planner"));
    auto* lay = new QVBoxLayout(this);
    summary_ = new QLabel(this);
    summary_->setObjectName("registerPlannerSummary");
    summary_->setAccessibleDescription(tr("Register collisions before and after the proposal"));
    summary_->setWordWrap(true);
    summary_->setFocusPolicy(Qt::TabFocus);
    lay->addWidget(summary_);
    table_ = new QTableWidget(this);
    table_->setObjectName("registerPlannerTable");
    table_->setAccessibleName(tr("Register bands per track"));
    table_->setColumnCount(7);
    table_->setHorizontalHeaderLabels({tr("Track"), tr("Role"), tr("Lane"), tr("Current band"), tr("Suggested band"), tr("Shift"), tr("Status")});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->verticalHeader()->setVisible(false);
    lay->addWidget(table_, 1);
    auto* ovLabel = new QLabel(tr("&Overlapping parts:"), this);
    lay->addWidget(ovLabel);
    overlaps_ = new QListWidget(this);
    overlaps_->setObjectName("registerPlannerOverlaps");
    overlaps_->setAccessibleName(tr("Overlapping parts that collide"));
    ovLabel->setBuddy(overlaps_);
    lay->addWidget(overlaps_);
    auto* buttons = new QHBoxLayout;
    apply_ = new QPushButton(tr("&Apply proposal"), this);
    apply_->setObjectName("registerPlannerApply");
    apply_->setAccessibleName(tr("Apply the proposed octave moves as one undoable step"));
    close_ = new QPushButton(tr("&Close"), this);
    close_->setObjectName("registerPlannerClose");
    close_->setAccessibleName(tr("Close without changing the song"));
    buttons->addStretch(1);
    buttons->addWidget(apply_);
    buttons->addWidget(close_);
    lay->addLayout(buttons);
    connect(apply_, &QPushButton::clicked, this, [this] {
        if (applyProposal()) accept();
    });
    connect(close_, &QPushButton::clicked, this, &QDialog::reject);
    resize(760, 480);
    fill();
}

void RegisterPlannerDialog::fill() {
    base_ = doc_->comp();
    baseToken_ = doc_->revisionToken();
    plan_ = arrange::planScoreRegisters(base_);
    table_->setRowCount(static_cast<int>(plan_.tracks.size()));
    for (int r = 0; r < static_cast<int>(plan_.tracks.size()); ++r) {
        const auto& t = plan_.tracks[static_cast<std::size_t>(r)];
        QString status;
        if (t.fixed) status = tr("locked: %1").arg(q(t.fixedReason));
        else if (t.shift != 0) status = tr("moves: %1").arg(q(t.reason));
        else status = tr("kept");
        const QStringList cells{q(t.name), q(roleName(t.role)), tr("%1 (%2)").arg(q(t.lane), q(arrange::bandText(t.laneBand))),
                                q(arrange::bandText(t.current)), q(arrange::bandText(t.suggested)), shiftText(t.shift), status};
        for (int c = 0; c < cells.size(); ++c) table_->setItem(r, c, new QTableWidgetItem(cells[c]));
    }
    table_->resizeColumnsToContents();
    overlaps_->clear();
    for (const auto& f : plan_.overlapsBefore)
        overlaps_->addItem(tr("%1 %2 and %3 %4: %5 colliding notes%6")
                               .arg(q(f.a), q(arrange::bandText(f.bandA)), q(f.b), q(arrange::bandText(f.bandB)))
                               .arg(f.collidingNotes)
                               .arg(f.sections.empty() ? QString() : tr(" in %1").arg(q([&] {
                                   std::string s;
                                   for (const auto& x : f.sections) s += (s.empty() ? "" : ", ") + x;
                                   return s;
                               }()))));
    if (plan_.overlapsBefore.empty()) overlaps_->addItem(tr("No parts collide."));
    apply_->setEnabled(plan_.changed);
    if (plan_.tracks.empty()) summary_->setText(tr("The song has no pitched parts; nothing to plan."));
    else if (plan_.changed)
        summary_->setText(tr("Register collisions %1 now, %2 with the proposal. Nothing changes until you apply it.")
                              .arg(rateText(plan_.before), rateText(plan_.after)));
    else
        summary_->setText(tr("Register collisions %1. No octave move lowers them; the current layout is kept.").arg(rateText(plan_.before)));
}

QString RegisterPlannerDialog::summaryText() const { return summary_->text(); }

bool RegisterPlannerDialog::applyProposal(QString* error) {
    QString why;
    if (!plan_.changed) {
        why = tr("There is no proposal to apply.");
    } else {
        const Composition planned = arrange::applyScoreRegisterPlan(base_, plan_);
        if (doc_->approve(planned, baseToken_, tr("Register layout"), &why)) {
            summary_->setText(tr("Applied: register collisions %1. Undo restores the previous layout.").arg(rateText(plan_.after)));
            apply_->setEnabled(false);
            return true;
        }
        if (doc_->lastErrorCode() == QStringLiteral("ws.service.stale"))  // MG-1623: name the bars whose harmony changed
            if (const auto harmony = ws::harmonyWarning(base_, doc_->comp(), planned); !harmony.empty()) why += QStringLiteral(" ") + q(harmony);
    }
    summary_->setText(tr("Not applied: %1").arg(why));
    if (error) *error = why;
    return false;
}

}  // namespace mg::gui
