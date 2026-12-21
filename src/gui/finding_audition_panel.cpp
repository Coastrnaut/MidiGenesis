// MG-3779: finding audition panel. See finding_audition_panel.h.
#include "finding_audition_panel.h"

#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QShowEvent>
#include <QTimer>
#include <QVBoxLayout>

#include "ab_audition_panel.h"
#include "document.h"
#include "mac_enter_activates.h"
#include "midigenesis/shell/findings_repair.h"
#include "midigenesis/shell/inspector.h"

namespace mg::gui {

FindingAuditionPanel::FindingAuditionPanel(AbAuditionController* controller, QWidget* parent) : QWidget(parent), ab_(controller) {
    setObjectName("findingAuditionPanel");
    setAccessibleName(tr("Finding audition"));
    auto* lay = new QVBoxLayout(this);
    auto* listLabel = new QLabel(tr("Fi&ndings"), this);
    list_ = new QListWidget(this);
    list_->setObjectName("findingAuditionList");
    list_->setAccessibleName(tr("Findings of the song"));
    list_->setAccessibleDescription(tr("Enter shows the finding in the piano roll; Alt+Left goes back to the view before"));
    list_->setToolTip(list_->accessibleDescription());
#ifdef Q_OS_MACOS
    enterActivates(list_);  // MAC-RUN-011
#endif
    listLabel->setBuddy(list_);
    audition_ = new QPushButton(tr("Au&dition before and after repair"), this);
    audition_->setObjectName("findingAuditionButton");
    audition_->setAccessibleDescription(tr("Loads the song before the repair as A and the repaired copy as B, at the finding's bars"));
    result_ = new QLabel(this);
    result_->setObjectName("findingAuditionResult");
    result_->setWordWrap(true);
    result_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    abPanel_ = new AbAuditionPanel(ab_, this);
    abPanel_->listenOnly(QStringLiteral("findingAudition"), tr("Finding audition"), QStringLiteral("panel:dockFindingAudition"), tr("before repair"),
                         tr("after repair"));
    lay->addWidget(listLabel);
    lay->addWidget(list_);
    lay->addWidget(audition_);
    lay->addWidget(result_);
    lay->addWidget(abPanel_);
    connect(list_, &QListWidget::currentRowChanged, this, [this](int) { updateButton(); });
    connect(list_, &QListWidget::itemActivated, this, [this](QListWidgetItem*) { (void)openSelected(); });
    connect(audition_, &QPushButton::clicked, this, [this] { auditionSelected(); });
    setSong({}, {});
}

void FindingAuditionPanel::setSong(const Composition& song, std::vector<analysis::Finding> findings) {
    song_ = song;
    findings_ = std::move(findings);
    list_->clear();
    for (const auto& f : findings_)
        list_->addItem(QString::fromStdString(f.code + " at " + analysis::locationText(f.location) + ": " + f.message));
    result_->setText(findings_.empty() ? tr("No findings in this song: nothing to audition.") : QString());
    updateButton();
}

void FindingAuditionPanel::followDocument(StudioDocument* doc) {
    doc_ = doc;
    timer_ = new QTimer(this);
    timer_->setSingleShot(true);
    timer_->setInterval(150);
    connect(timer_, &QTimer::timeout, this, &FindingAuditionPanel::refreshNow);
    connect(doc_, &StudioDocument::changed, this, &FindingAuditionPanel::songChanged);
    connect(doc_, &StudioDocument::songLoaded, this, &FindingAuditionPanel::songChanged);  // its import details are known now
    songChanged();
}

void FindingAuditionPanel::songChanged() {
    pending_ = true;
    if (ab_->loaded() && !ab_->stale() && !pairHash_.empty() && shell::songHash(doc_->comp()) != pairHash_) {
        ab_->invalidate();  // at once: the older song can't be heard any more
        result_->setText(tr("The song changed; audition the finding again."));
    }
    if (isVisible()) timer_->start();
}

void FindingAuditionPanel::showEvent(QShowEvent* event) {
    refreshNow();
    QWidget::showEvent(event);
}

void FindingAuditionPanel::refreshNow() {
    if (!doc_ || !pending_) return;
    pending_ = false;
    timer_->stop();
    const Composition& now = doc_->comp();
    std::string hash = shell::songHash(now);
    auto report = doc_->importReport();
    if (hash == shownHash_ && report == shownReport_) return;  // e.g. a save: the list, the choice and the pair stay
    std::optional<analysis::Finding> chosen;
    if (const int row = selectedFinding(); row >= 0) chosen = findings_[static_cast<std::size_t>(row)];
    const bool outOfDate = ab_->stale();
    setSong(now, shell::inspectorFindings(now, report.get()));
    shownHash_ = std::move(hash);
    shownReport_ = std::move(report);
    if (outOfDate) result_->setText(tr("The song changed; audition the finding again."));
    if (!chosen) return;
    for (std::size_t i = 0; i < findings_.size(); ++i) {
        const auto& a = findings_[i];
        if (a.code == chosen->code && a.location.track == chosen->location.track && a.location.noteIds == chosen->location.noteIds &&
            a.location.startTick == chosen->location.startTick && a.location.endTick == chosen->location.endTick) {
            selectFinding(static_cast<int>(i));
            return;
        }
    }
}

void FindingAuditionPanel::selectFinding(int index) { list_->setCurrentRow(index); }

int FindingAuditionPanel::selectedFinding() const {
    const int row = list_->currentRow();
    return row >= 0 && row < static_cast<int>(findings_.size()) ? row : -1;
}

void FindingAuditionPanel::updateButton() { audition_->setEnabled(selectedFinding() >= 0); }

QString FindingAuditionPanel::resultText() const { return result_->text(); }

Status FindingAuditionPanel::openSelected() {
    refreshNow();  // never a place of an older revision
    const int row = selectedFinding();
    if (row < 0) {
        result_->setText(tr("Choose a finding first."));
        return Status::fail("finding.none", "no finding is selected");
    }
    const analysis::FindingLocation& at = findings_[static_cast<std::size_t>(row)].location;
    if (at.track < 0 && at.endTick <= at.startTick) {
        result_->setText(tr("This finding has no place in the song."));
        return Status::fail("finding.no_location", "the finding has no place in the song");
    }
    int pitch = -1;
    if (at.track >= 0 && static_cast<std::size_t>(at.track) < song_.tracks.size() && !at.noteIds.empty())
        for (const Note& n : song_.tracks[static_cast<std::size_t>(at.track)].notes)
            if (n.id == at.noteIds.front()) pitch = n.pitch;
    emit openRequested(at.track, static_cast<qint64>(at.startTick), pitch);
    return okStatus();
}

Status FindingAuditionPanel::auditionSelected() {
    refreshNow();  // MG-3794: never from an older revision
    const int row = selectedFinding();
    if (row < 0) {
        result_->setText(tr("Choose a finding first."));
        return Status::fail("finding.none", "no finding is selected");
    }
    const auto plan = shell::planFindingAudition(song_, findings_[static_cast<std::size_t>(row)]);
    if (plan.status != "planned") {
        result_->setText(QString::fromStdString(plan.text));  // the controller is left as it was
        return Status::fail(plan.code, plan.message);
    }
    const QString idA = QString::fromStdString("finding:A:" + shell::songHash(song_));
    const QString idB = QString::fromStdString("finding:B:" + shell::songHash(*plan.repaired));
    ab_->setSideLabels(tr("before repair"), tr("after repair"));
    if (auto st = ab_->load(song_, *plan.repaired, {}, idA, idB); !st.ok()) {
        pairHash_.clear();
        result_->setText(tr("The audition could not be loaded: %1").arg(QString::fromStdString(st.error().message)));
        return st;
    }
    pairHash_ = shell::songHash(song_);
    QString text = QString::fromStdString(plan.text);
    // The loop first (it seeks to its lead-in), then the start bar: both sides at the first beat of the finding's bar.
    loopFrom_ = loopTo_ = 0;
    if (auto st = ab_->setLoopRegion(plan.startBar, plan.lastBar, 1, 1); st.ok()) {
        loopFrom_ = plan.startBar;
        loopTo_ = plan.lastBar;
        text += tr(" Looping bars %1-%2 with one bar before and after.").arg(plan.startBar).arg(plan.lastBar);
    } else {
        text += tr(" The loop was not set (%1).").arg(QString::fromStdString(st.error().message));
    }
    if (auto st = ab_->setStartBar(plan.startBar); !st.ok())
        text += tr(" The start bar was not set: %1.").arg(QString::fromStdString(st.error().message));
    result_->setText(text);
    abPanel_->refresh();
    return okStatus();
}

}  // namespace mg::gui
