// MG-498 before/after note diff panel.
#include "candidate_diff_panel.h"

#include <QLabel>
#include <QListWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/layers.h"
#include "pianoroll_raster.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

CandidateDiffPanel::CandidateDiffPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("candidateDiffPanel");
    setAccessibleName(tr("Before and after note differences"));
    auto* root = new QVBoxLayout(this);
    summary_ = new QLabel(this);
    summary_->setObjectName("candidateDiffSummary");
    summary_->setAccessibleDescription(tr("Counts of added, removed, changed and unchanged notes"));
    summary_->setWordWrap(true);
    root->addWidget(summary_);
    legend_ = new QLabel(tr("Legend: + added (diagonal fill, thick outline); x removed (cross-hatch, dashed outline); ~ changed (old place "
                            "dashed, new place dotted); L locked (cannot be applied)."),
                         this);
    legend_->setObjectName("candidateDiffLegend");
    legend_->setAccessibleDescription(tr("How the differences are drawn, in words"));
    legend_->setWordWrap(true);
    root->addWidget(legend_);
    roll_ = new LayeredRollWidget(this);
    roll_->setObjectName("candidateDiffRoll");
    roll_->setAccessibleName(tr("Shown version with the differences drawn over it (read only)"));
    root->addWidget(roll_, 2);
    list_ = new QListWidget(this);
    list_->setObjectName("candidateDiffList");
    list_->setAccessibleName(tr("Note differences, one per row"));
    root->addWidget(list_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("candidateDiffStatus");
    status_->setAccessibleDescription(tr("Note difference status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(list_, &QListWidget::currentRowChanged, this, &CandidateDiffPanel::selectChange);
    exposeLabelTextTree(this);
    status_->setText(tr("No candidate selected."));
}

CandidateDiffPanel::~CandidateDiffPanel() = default;

bool CandidateDiffPanel::showCandidate(const QString& recordHash, const QString& before) {
    auto d = orch::candidateNoteDiff(*song_, recordHash.toStdString(), before.toStdString());
    if (!d.ok()) {
        list_->clear();
        roll_->clearProposalPreview();
        summary_->clear();
        status_->setText(tr("The differences could not be computed: %1 (%2). Nothing was changed.").arg(q(d.error().message), q(d.error().code)));
        return false;
    }
    auto v = std::move(d).take();
    return present(std::move(v.diff), std::move(v.before));
}

bool CandidateDiffPanel::showSongs(const Composition& before, const Composition& after, const QString& beforeLabel, const QString& afterLabel) {
    auto d = orch::diffNotes(before, after, beforeLabel.toStdString(), afterLabel.toStdString());
    if (!d.ok()) {
        status_->setText(tr("The differences could not be computed: %1 (%2).").arg(q(d.error().message), q(d.error().code)));
        return false;
    }
    return present(std::move(d).take(), before);
}

bool CandidateDiffPanel::present(orch::NoteDiff diff, Composition before) {
    before_ = std::move(before);
    auto scene = roll::Scene::build(before_);
    if (!scene.ok()) {
        status_->setText(tr("The shown version cannot be drawn: %1").arg(q(scene.error().message)));
        return false;
    }
    diff_ = std::move(diff);
    scene_ = std::make_shared<const roll::Scene>(std::move(scene).take());
    roll_->clearProposalPreview();
    roll_->setSong(&before_);
    roll_->setScene(scene_, &before_.timeMap);
    if (auto layers = roll::TrackLayerModel::fromSong(before_); layers.ok()) roll_->setLayerModel(layers.value());
    // Selection (for keyboard navigation of the list) may reach every track; there is still no edit path.
    std::vector<StableId> all;
    for (const auto& t : before_.tracks) all.push_back(t.id);
    roll_->setEditScope(roll::multiTrackScope(before_, roll_->layerOrder(), all));
    QStringList lines;
    for (const auto& c : diff_.changes) lines << q(c.cue + " " + c.text);
    const bool shown = roll_->setProposalPreview(diff_.diff, lines);
    summary_->setText(q(diff_.beforeLabel + " -> " + diff_.afterLabel + ": " + diff_.summary()));
    list_->clear();
    for (const auto& c : diff_.changes) {
        auto* item = new QListWidgetItem(q(c.cue + "  " + c.label + " - " + c.text), list_);
        item->setData(Qt::AccessibleTextRole, q(c.text));
    }
    if (diff_.changes.empty()) status_->setText(tr("No notes differ. Nothing was changed by viewing."));
    else status_->setText(tr("%1 difference(s). Read only: nothing was changed by viewing.%2")
                              .arg(diff_.changes.size())
                              .arg(shown ? QString() : tr(" The overlay could not be drawn on this version; the list is complete.")));
    return true;
}

void CandidateDiffPanel::selectChange(int row) {
    if (row < 0 || row >= static_cast<int>(diff_.changes.size())) return;
    const auto& c = diff_.changes[static_cast<std::size_t>(row)];
    // Removed and changed notes exist in the shown version; an added note exists only in the candidate.
    if (scene_ && scene_->findNote(c.note) && c.kind != roll::ChangeKind::Added) roll_->adoptSelection({c.note});
    else roll_->adoptSelection({});
    status_->setText(q(c.text));
}

QString CandidateDiffPanel::summaryText() const { return summary_->text(); }
QString CandidateDiffPanel::legendText() const { return legend_->text(); }
int CandidateDiffPanel::changeRows() const { return list_->count(); }
QString CandidateDiffPanel::changeText(int row) const {
    auto* it = list_->item(row);
    return it ? it->text() : QString();
}
QString CandidateDiffPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
