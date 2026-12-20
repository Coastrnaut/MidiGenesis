// MG-1679: the Energy candidate box (offline candidate for a raised section energy target).
#include "energy_candidate_box.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "document.h"
#include "midigenesis/timeline/hierarchy.h"

namespace mg::gui {
namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString two(double v) { return QString::number(v, 'f', 2); }
}  // namespace

EnergyCandidateBox::EnergyCandidateBox(StudioDocument* doc, QWidget* parent) : QWidget(parent, Qt::Tool), doc_(doc) {
    setObjectName(QStringLiteral("energyCandidateBox"));
    setWindowTitle(tr("Energy candidate"));
    setAccessibleName(tr("Energy candidate"));
    auto* root = new QVBoxLayout(this);
    summary_ = new QLabel(this);
    summary_->setObjectName(QStringLiteral("energyCandidateSummary"));
    summary_->setWordWrap(true);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("energyCandidateStatus"));
    status_->setWordWrap(true);
    accept_ = new QPushButton(tr("Accept"), this);
    accept_->setObjectName(QStringLiteral("energyCandidateAccept"));
    accept_->setAccessibleName(tr("Accept the energy candidate"));
    accept_->setAccessibleDescription(tr("Replaces the song with the candidate as one undo step"));
    discard_ = new QPushButton(tr("Discard"), this);
    discard_->setObjectName(QStringLiteral("energyCandidateDiscard"));
    discard_->setAccessibleName(tr("Discard the energy candidate"));
    discard_->setAccessibleDescription(tr("Drops the candidate; the song is unchanged"));
    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    buttons->addWidget(accept_);
    buttons->addWidget(discard_);
    root->addWidget(summary_);
    root->addWidget(status_);
    root->addLayout(buttons);
    connect(accept_, &QPushButton::clicked, this, [this] { accept(); });
    connect(discard_, &QPushButton::clicked, this, [this] { discard(); });
    refresh();
}

bool EnergyCandidateBox::request(const mg::arrange::EnergyGenerationRequest& r) {
    candidate_.reset();
    auto c = mg::arrange::makeEnergyCandidate(doc_->comp(), r.section, r.target);
    if (!c) {
        status_->setText(tr("No candidate: %1").arg(q(c.error().message)));
    } else {
        candidate_ = std::move(c.value());
        status_->setText(tr("Nothing has changed yet: accept or discard the candidate."));
    }
    refresh();
    return candidate_.has_value();
}

bool EnergyCandidateBox::accept(QString* error) {
    if (!candidate_) return false;
    if (mg::tl::songFingerprint(doc_->comp()) != candidate_->fingerprint) {
        const QString msg = tr("The song changed since this candidate was made; request it again.");
        status_->setText(msg);
        if (error) *error = msg;
        return false;
    }
    const Composition song = candidate_->song;
    QString err;
    if (!doc_->apply(tr("Energy candidate: %1").arg(q(candidate_->label)), [song](Composition& c) {
            c = song;
            return okStatus();
        }, &err)) {
        status_->setText(tr("Not applied: %1").arg(err));
        if (error) *error = err;
        return false;
    }
    status_->setText(tr("Accepted as one undo step: '%1' measured %2 now.").arg(q(candidate_->label), two(candidate_->after)));
    candidate_.reset();
    refresh();
    return true;
}

void EnergyCandidateBox::discard() {
    if (!candidate_) return;
    candidate_.reset();
    status_->setText(tr("Discarded; the song is unchanged."));
    refresh();
}

QString EnergyCandidateBox::statusText() const { return status_->text(); }

void EnergyCandidateBox::refresh() {
    if (candidate_) {
        QString text = tr("%1: measured %2 now, %3 in the candidate (target %4).")
                           .arg(q(candidate_->label), two(candidate_->before), two(candidate_->after), two(candidate_->target));
        if (candidate_->after + 1e-9 < candidate_->target)
            text += QLatin1Char(' ') + tr("Reached %1 of target %2.").arg(two(candidate_->after), two(candidate_->target));
        summary_->setText(text);
    } else {
        summary_->setText(tr("No candidate."));
    }
    accept_->setEnabled(candidate_.has_value());
    discard_->setEnabled(candidate_.has_value());
}

}  // namespace mg::gui
