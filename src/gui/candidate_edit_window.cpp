// MG-4145: see candidate_edit_window.h.
#include "candidate_edit_window.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "document.h"
#include "pianoroll_edit.h"
#include "pianoroll_raster.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
// The keys of the roll that matter here: it edits one track, the active one (reader W, 2026-12-23).
QString trackKeys() {
    return QObject::tr("The roll edits the active track: Alt+Up and Alt+Down switch it, Ctrl+Alt+Z undoes its latest change.");
}
}  // namespace

CandidateEditWindow::CandidateEditWindow(orch::CandidateFlow& flow, std::string parentId, int number, QWidget* parent)
    : QWidget(parent, Qt::Window), flow_(&flow), parent_(std::move(parentId)), doc_(std::make_unique<StudioDocument>()) {
    setObjectName(QStringLiteral("candidateEditWindow"));
    setWindowTitle(tr("Edit kept candidate %1 as a child").arg(number));
    setAccessibleName(windowTitle());
    auto* col = new QVBoxLayout(this);
    roll_ = new LayeredRollWidget(this);
    roll_->setAccessibleName(tr("Notes of the child (a copy; the song is not changed)"));
    col->addWidget(roll_, 1);
    // A copy of the candidate's notes in a document of its own: the roll's edits never reach the song.
    if (const Composition* result = flow_->resultOf(parent_)) doc_->loadSong(*result, tr("Kept candidate %1").arg(number));
    editor_ = std::make_unique<LayeredRollEditor>(doc_.get(), roll_);
    // The first track of the candidate's scope is the active one, so an edit lands where the candidate may change notes
    // (reader W fault 3: the song's first track was active, and a bass candidate's edit was refused as out of scope).
    const Track* active = nullptr;
    if (const orch::FlowCandidate* fc = flow_->find(parent_))
        for (StableId t : fc->record.scope.tracks)
            if (!active)
                for (const Track& track : doc_->comp().tracks)
                    if (track.id == t) active = &track;
    if (!active && !doc_->comp().tracks.empty()) active = &doc_->comp().tracks.front();
    if (active) (void)editor_->setActiveTrack(active->id);
    roll_->setTrackPalette(roll::TrackPalette::builtin(), roll::Theme::Light, &editor_->layers());
    auto* row = new QHBoxLayout();
    keep_ = new QPushButton(tr("&Keep as child"), this);
    close_ = new QPushButton(tr("C&lose"), this);
    keep_->setAccessibleName(tr("Keep these notes as a child of kept candidate %1").arg(number));
    close_->setAccessibleName(tr("Close without keeping"));
    row->addWidget(keep_);
    row->addWidget(close_);
    col->addLayout(row);
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("candidateEditStatus"));
    status_->setAccessibleDescription(tr("Child keep status"));
    status_->setWordWrap(true);
    status_->setText(tr("Change the notes of track %1, then keep them as a child of kept candidate %2. The song is not changed.")
                         .arg(active ? q(active->name) : QString(), QString::number(number)) +
                     QLatin1Char(' ') + trackKeys());
    col->addWidget(status_);
    setTabOrder(roll_, keep_);
    setTabOrder(keep_, close_);
    connect(keep_, &QPushButton::clicked, this, [this] { (void)keepAsChild(); });
    connect(close_, &QPushButton::clicked, this, &QWidget::close);
}

CandidateEditWindow::~CandidateEditWindow() {
    editor_.reset();  // the editor holds the roll and the document: release it first
}

QString CandidateEditWindow::statusText() const { return status_->text(); }

QString CandidateEditWindow::keepAsChild() {
    edit::CandidateDetails details;
    details.tool = "person.edit";
    details.toolVersion = 1;
    details.parameters = {{"surface", "studio"}};
    details.seed = 0;
    auto kept = flow_->keepEdit(parent_, doc_->comp(), std::move(details), orch::CandidateSource::Tool);
    if (!kept.ok()) {
        status_->setText(tr("Not kept (%1): %2.").arg(q(kept.error().code), q(kept.error().message)) + QLatin1Char(' ') + trackKeys());
        return {};
    }
    const QString child = q(kept.value());
    status_->setText(tr("Kept candidate %1 as a child of %2.").arg(child.left(12), q(parent_.substr(0, 12))));
    emit childKept(child);
    return child;
}

}  // namespace mg::gui
