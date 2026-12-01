// MG-440 motif lane panel.
#include "motif_lane_panel.h"

#include "accessible_naming.h"

#include <QComboBox>
#include <QFormLayout>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
constexpr int kRoleMotif = Qt::UserRole;           // motif index in the lane
constexpr int kRoleOccurrence = Qt::UserRole + 1;  // occurrence index, -1 for a motif row
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

MotifLanePanel::MotifLanePanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("motifLanePanel");
    setAccessibleName(tr("Motif lane"));
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    filter_ = new QComboBox(this);
    filter_->setObjectName("motifLaneFilter");
    filter_->setAccessibleName(tr("Show motifs"));
    form->addRow(tr("&Show"), filter_);
    root->addLayout(form);
    list_ = new QListWidget(this);
    list_->setObjectName("motifLaneList");
    list_->setAccessibleName(tr("Motifs and their occurrences"));
    root->addWidget(list_, 1);
    detail_ = new QPlainTextEdit(this);
    detail_->setObjectName("motifLaneDetail");
    detail_->setAccessibleName(tr("Selected motif or occurrence details"));
    detail_->setReadOnly(true);
    detail_->setTabChangesFocus(true);
    detail_->setMaximumHeight(90);
    root->addWidget(detail_);
    connect(filter_, &QComboBox::currentIndexChanged, this, [this] { fillList(); });
    connect(list_, &QListWidget::currentRowChanged, this, &MotifLanePanel::rowChanged);
    connect(doc_, &StudioDocument::changed, this, &MotifLanePanel::rebuild);
    rebuild();
    exposeLabelTextTree(this);
}

void MotifLanePanel::rebuild() {
    lane_ = arrange::buildMotifLane(doc_->comp());
    const QString keep = filter_->currentData().toString();
    const QSignalBlocker b(filter_);
    filter_->clear();
    filter_->addItem(tr("All motifs"), QString());
    for (const auto& e : lane_.motifs) filter_->addItem(e.stored ? q(e.id) : tr("%1 (not stored)").arg(q(e.id)), q(e.id));
    const int idx = filter_->findData(keep);
    filter_->setCurrentIndex(idx >= 0 ? idx : 0);
    fillList();
}

void MotifLanePanel::fillList() {
    const QString only = filter_->currentData().toString();
    const QSignalBlocker b(list_);
    list_->clear();
    detail_->clear();
    if (lane_.motifs.empty()) {
        list_->addItem(tr("No stored motifs"));
        return;
    }
    for (std::size_t m = 0; m < lane_.motifs.size(); ++m) {
        const auto& e = lane_.motifs[m];
        if (!only.isEmpty() && q(e.id) != only) continue;
        const QString head = e.stored ? tr("Motif '%1': %2 notes, lineage: %3, %4 occurrences")
                                            .arg(q(e.id))
                                            .arg(e.length)
                                            .arg(e.provenance.empty() ? tr("lineage not stored in the song") : q(e.provenance))
                                            .arg(e.occurrences.size())
                                      : tr("Unknown motif '%1': not stored in the song, %2 occurrences").arg(q(e.id)).arg(e.occurrences.size());
        auto* it = new QListWidgetItem(head, list_);
        it->setData(kRoleMotif, int(m));
        it->setData(kRoleOccurrence, -1);
        for (std::size_t o = 0; o < e.occurrences.size(); ++o) {
            auto* oi = new QListWidgetItem(QStringLiteral("  ") + q(e.occurrences[o].description), list_);
            oi->setData(kRoleMotif, int(m));
            oi->setData(kRoleOccurrence, int(o));
        }
    }
}

void MotifLanePanel::rowChanged(int row) {
    auto* it = row >= 0 ? list_->item(row) : nullptr;
    if (!it || !it->data(kRoleMotif).isValid()) return;
    const auto& e = lane_.motifs[std::size_t(it->data(kRoleMotif).toInt())];
    const int o = it->data(kRoleOccurrence).toInt();
    if (o < 0) {
        detail_->setPlainText(it->text());
        return;
    }
    const auto& occ = e.occurrences[std::size_t(o)];
    detail_->setPlainText(tr("%1\nRelation: %2").arg(q(occ.description), q(occ.relation.label())));
    emit occurrenceActivated(quint64(occ.trackId), qint64(occ.begin), qint64(occ.end));
}

QString MotifLanePanel::laneText() const { return q(lane_.text()); }

}  // namespace mg::gui
