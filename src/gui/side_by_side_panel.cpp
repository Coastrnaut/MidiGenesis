// MG-499 side-by-side roll.
#include "side_by_side_panel.h"

#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <tuple>

#include "accessible_naming.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/layers.h"
#include "pianoroll_raster.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

SideBySideRollPanel::SideBySideRollPanel(ws::WorkspaceService& song, QWidget* parent) : QWidget(parent), song_(&song) {
    setObjectName("sideBySidePanel");
    setAccessibleName(tr("Base and candidate side by side"));
    auto* root = new QVBoxLayout(this);
    baseLabel_ = new QLabel(this);
    baseLabel_->setObjectName("sideBySideBaseLabel");
    baseLabel_->setAccessibleDescription(tr("Which version the upper roll shows"));
    root->addWidget(baseLabel_);
    base_ = new LayeredRollWidget(this);
    base_->setObjectName("sideBySideBaseRoll");
    base_->setAccessibleName(tr("Base version (read only)"));
    root->addWidget(base_, 1);
    candLabel_ = new QLabel(this);
    candLabel_->setObjectName("sideBySideCandidateLabel");
    candLabel_->setAccessibleDescription(tr("Which candidate the lower roll shows"));
    root->addWidget(candLabel_);
    cand_ = new LayeredRollWidget(this);
    cand_->setObjectName("sideBySideCandidateRoll");
    cand_->setAccessibleName(tr("Candidate (read only)"));
    root->addWidget(cand_, 1);
    selection_ = new QLabel(this);
    selection_->setObjectName("sideBySideSelection");
    selection_->setAccessibleDescription(tr("Selected notes on both sides"));
    selection_->setWordWrap(true);
    root->addWidget(selection_);
    promote_ = new QPushButton(tr("&Promote candidate..."), this);
    promote_->setObjectName("sideBySidePromote");
    promote_->setAccessibleDescription(tr("Ask to apply this candidate to the song; you confirm first, then the approval path decides"));
    promote_->setEnabled(false);
    root->addWidget(promote_);
    status_ = new QLabel(this);
    status_->setObjectName("sideBySideStatus");
    status_->setAccessibleDescription(tr("Side-by-side status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    base_->setEditSink(&baseSink_);
    cand_->setEditSink(&candSink_);
    connect(base_, &LayeredRollWidget::viewportChanged, this, [this] { syncFrom(base_, cand_); });
    connect(cand_, &LayeredRollWidget::viewportChanged, this, [this] { syncFrom(cand_, base_); });
    connect(base_, &LayeredRollWidget::selectionChanged, this, [this] { selectionFrom(base_, cand_); });
    connect(cand_, &LayeredRollWidget::selectionChanged, this, [this] { selectionFrom(cand_, base_); });
    for (auto* r : {base_, cand_})
        connect(r, &LayeredRollWidget::editRefused, this, [this](const QString&, const QString& message) { status_->setText(message); });
    connect(promote_, &QPushButton::clicked, this, &SideBySideRollPanel::requestPromotion);
    exposeLabelTextTree(this);
    status_->setText(tr("No candidate selected."));
}

SideBySideRollPanel::~SideBySideRollPanel() {
    base_->setEditSink(nullptr);
    cand_->setEditSink(nullptr);
}

bool SideBySideRollPanel::showCandidate(const QString& recordHash) {
    auto c = orch::loadCandidate(*song_, recordHash.toStdString());
    if (!c.ok()) {
        status_->setText(tr("The candidate could not be read: %1 (%2). Nothing was changed.").arg(q(c.error().message), q(c.error().code)));
        return false;
    }
    auto base = song_->snapshotAt(c.value().record.baseRevision.str());
    if (!base.ok()) {
        status_->setText(tr("The base version could not be read: %1. Nothing was changed.").arg(q(base.error().message)));
        return false;
    }
    if (!present(base.value().envelope.score, c.value().envelope.score, tr("Base: version %1").arg(q(c.value().record.baseRevision.str())),
                 tr("Candidate: %1 (%2, profile %3%4)")
                     .arg(recordHash.left(16), q(c.value().record.provenance.role), q(c.value().record.provenance.providerProfile),
                          c.value().record.provenance.mock ? tr(", scripted test result (mock)") : QString())))
        return false;
    record_ = recordHash;
    promote_->setEnabled(true);
    return true;
}

bool SideBySideRollPanel::showSongs(const Composition& base, const Composition& candidate, const QString& baseLabel, const QString& candidateLabel) {
    record_.clear();
    promote_->setEnabled(false);
    return present(base, candidate, tr("Base: %1").arg(baseLabel), tr("Candidate: %1").arg(candidateLabel));
}

bool SideBySideRollPanel::present(Composition base, Composition cand, const QString& baseLabel, const QString& candLabel) {
    auto bs = roll::Scene::build(base);
    auto cs = roll::Scene::build(cand);
    if (!bs.ok() || !cs.ok()) {
        status_->setText(tr("The versions cannot be drawn: %1").arg(q((!bs.ok() ? bs.error() : cs.error()).message)));
        return false;
    }
    baseSong_ = std::move(base);
    candSong_ = std::move(cand);
    baseScene_ = std::make_shared<const roll::Scene>(std::move(bs).take());
    candScene_ = std::make_shared<const roll::Scene>(std::move(cs).take());
    syncing_ = true;
    for (auto [roll, song, scene] : {std::tuple{base_, &baseSong_, baseScene_}, std::tuple{cand_, &candSong_, candScene_}}) {
        roll->clearProposalPreview();
        roll->setSong(song);
        roll->setScene(scene, &song->timeMap);
        if (auto layers = roll::TrackLayerModel::fromSong(*song); layers.ok()) roll->setLayerModel(layers.value());
        // Selection may reach every track (view state); edits still go to the refusing read-only sink.
        std::vector<StableId> all;
        for (const auto& t : song->tracks) all.push_back(t.id);
        roll->setEditScope(roll::multiTrackScope(*song, roll->layerOrder(), all));
        roll->adoptSelection({});
    }
    cand_->setViewport(roll::syncViewport(base_->viewport(), cand_->viewport()));
    syncing_ = false;
    baseLabel_->setText(baseLabel);
    candLabel_->setText(candLabel);
    selection_->setText(tr("Nothing selected."));
    status_->setText(tr("Both rolls are read only and move together. Nothing changes until you promote the candidate."));
    return true;
}

void SideBySideRollPanel::syncFrom(LayeredRollWidget* source, LayeredRollWidget* target) {
    if (syncing_) return;
    syncing_ = true;
    target->setViewport(roll::syncViewport(source->viewport(), target->viewport()));
    syncing_ = false;
}

void SideBySideRollPanel::selectionFrom(LayeredRollWidget* source, LayeredRollWidget* target) {
    if (syncing_) return;
    const auto& otherScene = target == base_ ? baseScene_ : candScene_;
    if (!otherScene) return;
    const auto mapped = roll::mapSelection(source->gesture().selectedIds(), *otherScene);
    syncing_ = true;
    target->adoptSelection(mapped.ids);
    syncing_ = false;
    const QString side = source == base_ ? tr("base") : tr("candidate");
    QString t = tr("%1 note(s) selected on the %2 side; %3 also shown on the other side.")
                    .arg(mapped.ids.size() + mapped.withoutMatch.size())
                    .arg(side)
                    .arg(mapped.ids.size());
    if (!mapped.withoutMatch.empty()) {
        t += tr(" Only on the %1 side:").arg(side);
        for (StableId id : mapped.withoutMatch) t += QStringLiteral(" %1").arg(id);
        t += QLatin1Char('.');
    }
    selection_->setText(t);
}

void SideBySideRollPanel::requestPromotion() {
    if (record_.isEmpty()) {
        status_->setText(tr("Only a stored candidate can be promoted."));
        return;
    }
    const QString question = tr("Promote candidate %1? It is applied only through your approval, against the version it was made for; "
                                "the song changes only if that version is still current.")
                                 .arg(record_.left(16));
    const bool ok = confirm_ ? confirm_(question)
                             : QMessageBox::question(this, tr("Promote candidate"), question, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) ==
                                   QMessageBox::Yes;
    if (!ok) {
        status_->setText(tr("Not promoted. Nothing was changed."));
        return;
    }
    status_->setText(tr("Promotion requested for candidate %1; the approval decides.").arg(record_.left(16)));
    emit promotionRequested(record_);
}

QString SideBySideRollPanel::statusText() const { return status_->text(); }
QString SideBySideRollPanel::selectionText() const { return selection_->text(); }

}  // namespace mg::gui
