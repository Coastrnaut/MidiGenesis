// MG-1420 boundary cadence panel.
#include "boundary_cadence_panel.h"

#include "accessible_naming.h"

#include <QListWidget>
#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

BoundaryCadencePanel::BoundaryCadencePanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("boundaryCadencePanel");
    setAccessibleName(tr("Boundary cadences"));
    auto* root = new QVBoxLayout(this);
    list_ = new QListWidget(this);
    list_->setObjectName("boundaryCadenceList");
    list_->setAccessibleName(tr("Section ends: closing, open or unknown"));
    root->addWidget(list_, 1);
    detail_ = new QPlainTextEdit(this);
    detail_->setObjectName("boundaryCadenceDetail");
    detail_->setAccessibleName(tr("Selected boundary details"));
    detail_->setReadOnly(true);
    detail_->setTabChangesFocus(true);
    detail_->setMaximumHeight(90);
    root->addWidget(detail_);
    connect(list_, &QListWidget::currentRowChanged, this, &BoundaryCadencePanel::rowChanged);
    connect(doc_, &StudioDocument::changed, this, &BoundaryCadencePanel::rebuild);
    rebuild();
    exposeLabelTextTree(this);
}

void BoundaryCadencePanel::rebuild() {
    report_ = analysis::boundaryCadenceLabels(doc_->comp());
    const QSignalBlocker b(list_);
    list_->clear();
    detail_->clear();
    for (const auto& l : report_.labels) {
        const QString what = l.label == "unknown" ? tr("unknown (%1)").arg(q(l.reason)) : tr("%1 (%2)").arg(q(l.label), q(l.subtype));
        list_->addItem(tr("Bar %1: end of %2%3: %4").arg(l.bar).arg(q(l.section)).arg(l.songEnd ? tr(" (song end)") : QString()).arg(what));
    }
    // MG-3030 (US1/AC4): a song with notes and no section ends says why the list is empty and what to do; a song with
    // no notes is the panel help line's no-notes case.
    if (report_.labels.empty() && !doc_->comp().tracks.empty())
        detail_->setPlainText(tr("No sections yet: add sections in the Section inspector."));
}

int BoundaryCadencePanel::rowCount() const { return static_cast<int>(report_.labels.size()); }

bool BoundaryCadencePanel::selectBoundary(int row) {
    if (row < 0 || row >= rowCount()) return false;
    list_->setCurrentRow(row);
    return true;
}

QString BoundaryCadencePanel::detailText() const { return detail_->toPlainText(); }

void BoundaryCadencePanel::rowChanged(int row) {
    if (row < 0 || row >= rowCount()) return;
    const auto& l = report_.labels[static_cast<std::size_t>(row)];
    QString text = tr("Section %1 ends at bar %2: %3").arg(q(l.section)).arg(l.bar).arg(q(l.label));
    text += tr("\nCadence: %1").arg(q(l.subtype));
    text += tr("\nKey: %1").arg(l.key.empty() ? tr("unknown") : q(l.key));
    if (!l.reason.empty()) text += tr("\nReason: %1").arg(q(l.reason));
    detail_->setPlainText(text);
    emit barRequested(l.bar);
}

}  // namespace mg::gui
