// MG-456 inline correction panel.
#include "inline_correction_panel.h"

#include <algorithm>

#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include "accessible_naming.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString shortHash(const std::string& h) { return q(h.substr(0, 12)); }
}  // namespace

InlineCorrectionPanel::InlineCorrectionPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("inlineCorrectionPanel");
    setAccessibleName(tr("Inline correction"));
    auto* root = new QVBoxLayout(this);
    parentLabel_ = new QLabel(this);
    parentLabel_->setObjectName("inlineCorrectionParent");
    parentLabel_->setAccessibleDescription(tr("Candidate being corrected"));
    parentLabel_->setWordWrap(true);
    root->addWidget(parentLabel_);
    auto* form = new QFormLayout();
    text_ = new QLineEdit(this);
    text_->setObjectName("inlineCorrectionText");
    text_->setAccessibleName(tr("What to fix in the region"));
    form->addRow(tr("&What to fix"), text_);
    auto* bars = new QHBoxLayout();
    fromBar_ = new QSpinBox(this);
    fromBar_->setObjectName("inlineCorrectionFromBar");
    fromBar_->setAccessibleName(tr("First bar to correct"));
    fromBar_->setRange(1, orch::kMaxInstructionBar);
    toBar_ = new QSpinBox(this);
    toBar_->setObjectName("inlineCorrectionToBar");
    toBar_->setAccessibleName(tr("Last bar to correct, inclusive"));
    toBar_->setRange(1, orch::kMaxInstructionBar);
    bars->addWidget(fromBar_);
    bars->addWidget(new QLabel(tr("to"), this));
    bars->addWidget(toBar_);
    form->addRow(tr("&Bars"), bars);
    tracks_ = new QListWidget(this);
    tracks_->setObjectName("inlineCorrectionTracks");
    tracks_->setAccessibleName(tr("Tracks to correct; none ticked means every track"));
    form->addRow(tr("&Tracks"), tracks_);
    chosenLabel_ = new QLabel(this);
    chosenLabel_->setObjectName("inlineCorrectionChosen");
    chosenLabel_->setAccessibleDescription(tr("Chosen notes"));
    form->addRow(tr("Notes"), chosenLabel_);
    auto* op = new QHBoxLayout();
    kind_ = new QComboBox(this);
    kind_->setObjectName("inlineCorrectionKind");
    kind_->setAccessibleName(tr("Offline correction"));
    kind_->addItem(tr("Transpose (semitones)"), int(orch::NativeCorrectionKind::Transpose));
    kind_->addItem(tr("Change velocity (steps)"), int(orch::NativeCorrectionKind::Velocity));
    kind_->addItem(tr("Remove notes"), int(orch::NativeCorrectionKind::Remove));
    kind_->addItem(tr("Change length (percent)"), int(orch::NativeCorrectionKind::Lengthen));
    amount_ = new QSpinBox(this);
    amount_->setObjectName("inlineCorrectionAmount");
    amount_->setAccessibleName(tr("Amount of the correction"));
    amount_->setRange(-300, 300);
    amount_->setValue(2);
    op->addWidget(kind_, 1);
    op->addWidget(amount_);
    form->addRow(tr("&Correction"), op);
    root->addLayout(form);
    request_ = new QPushButton(tr("Re&quest correction"), this);
    request_->setObjectName("inlineCorrectionRequest");
    request_->setAccessibleName(tr("Create a corrected candidate; the original stays unchanged"));
    root->addWidget(request_);
    lineage_ = new QListWidget(this);
    lineage_->setObjectName("inlineCorrectionLineage");
    lineage_->setAccessibleName(tr("Corrections of this task: original and corrected candidates"));
    root->addWidget(lineage_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("inlineCorrectionStatus");
    status_->setAccessibleDescription(tr("Inline correction status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(request_, &QPushButton::clicked, this, [this] { requestCorrection(); });
    exposeLabelTextTree(this);
    setChosenNotes({});
    parentLabel_->setText(tr("No candidate selected."));
}

bool InlineCorrectionPanel::setCandidate(const QString& recordHash) {
    auto l = orch::loadCandidate(*song_, recordHash.toStdString());
    tracks_->clear();
    if (!l.ok()) {
        haveParent_ = false;
        parentLabel_->setText(tr("The candidate could not be read: %1").arg(q(l.error().message)));
        return false;
    }
    loaded_ = std::move(l).take();
    haveParent_ = true;
    parent_ = recordHash;
    parentLabel_->setText(tr("Correcting candidate %1 of role %2 (%3 added, %4 removed, %5 modified). It stays unchanged; a correction becomes a new candidate.")
                              .arg(shortHash(loaded_.recordHash), q(loaded_.record.provenance.role))
                              .arg(loaded_.record.evaluation.added)
                              .arg(loaded_.record.evaluation.removed)
                              .arg(loaded_.record.evaluation.modified));
    for (const auto& t : loaded_.envelope.score.tracks) {
        auto* item = new QListWidgetItem(q(t.name), tracks_);
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(Qt::Unchecked);
    }
    refreshLineage();
    return true;
}

void InlineCorrectionPanel::setChosenNotes(const std::vector<StableId>& ids) {
    chosen_ = ids;
    chosenLabel_->setText(ids.empty() ? tr("No notes chosen: every unlocked note in the bars and tracks") : tr("%1 chosen note(s)").arg(ids.size()));
}

void InlineCorrectionPanel::setBars(int fromBar, int toBar) {
    fromBar_->setValue(fromBar);
    toBar_->setValue(toBar);
}

void InlineCorrectionPanel::setTracks(const QStringList& names) {
    for (int i = 0; i < tracks_->count(); ++i)
        tracks_->item(i)->setCheckState(names.contains(tracks_->item(i)->text()) ? Qt::Checked : Qt::Unchecked);
}

void InlineCorrectionPanel::setCorrection(orch::NativeCorrectionKind kind, int amount) {
    kind_->setCurrentIndex(std::max(0, kind_->findData(int(kind))));
    amount_->setValue(amount);
}

void InlineCorrectionPanel::setInstructionText(const QString& text) { text_->setText(text); }

bool InlineCorrectionPanel::requestCorrection() {
    if (!haveParent_) {
        status_->setText(tr("Select a candidate first."));
        return false;
    }
    orch::RegionInstruction in;
    in.text = text_->text().trimmed().toStdString();
    in.fromBar = fromBar_->value();
    in.toBar = toBar_->value();
    for (int i = 0; i < tracks_->count(); ++i)
        if (tracks_->item(i)->checkState() == Qt::Checked) in.tracks.push_back(tracks_->item(i)->text().toStdString());
    in.notes = chosen_;
    const orch::NativeCorrection op{static_cast<orch::NativeCorrectionKind>(kind_->currentData().toInt()), amount_->value()};
    auto patch = orch::nativeCorrectionPatch(loaded_.envelope.score, in, op);
    if (!patch.ok()) {
        status_->setText(tr("Not done: %1").arg(q(patch.error().message)));
        return false;
    }
    const ws::UtcTime now{QDateTime::currentMSecsSinceEpoch()};
    auto req = orch::requestCorrection(*song_, ws::processIdGenerator(), parent_.toStdString(), in, orch::TaskActor::user(), now);
    if (!req.ok()) {
        status_->setText(tr("Not done: %1").arg(q(req.error().message)));
        return false;
    }
    orch::CandidateProvenance prov{loaded_.record.provenance.role, "offline", std::string("native-correction:") + std::string(orch::nativeCorrectionName(op.kind)), false};
    auto child = orch::storeCorrectionCandidate(*song_, ws::processIdGenerator(), req.value().id, patch.value().patch, prov, now);
    if (!child.ok()) {
        status_->setText(tr("The request is saved, but no correction was stored: %1").arg(q(child.error().message)));
        refreshLineage();
        return false;
    }
    lastChild_ = q(child.value().stored.recordHash);
    QString t = tr("Corrected candidate %1 stored; the original %2 is unchanged.").arg(shortHash(child.value().stored.recordHash), shortHash(child.value().parent));
    if (!patch.value().skipped.empty()) t += " " + tr("%1 locked note(s) were left unchanged.").arg(patch.value().skipped.size());
    status_->setText(t);
    refreshLineage();
    return true;
}

void InlineCorrectionPanel::refreshLineage() {
    lineage_->clear();
    if (!haveParent_) return;
    auto links = orch::candidateLineage(*song_, loaded_.record.task);
    if (!links.ok()) {
        lineage_->addItem(tr("Lineage could not be read: %1").arg(q(links.error().message)));
        return;
    }
    if (links.value().empty()) lineage_->addItem(tr("No corrections yet for this task."));
    for (const auto& l : links.value()) lineage_->addItem(tr("%1 corrected into %2").arg(shortHash(l.parent), shortHash(l.child)));
}

QStringList InlineCorrectionPanel::lineageLines() const {
    QStringList out;
    for (int i = 0; i < lineage_->count(); ++i) out << lineage_->item(i)->text();
    return out;
}

QString InlineCorrectionPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
