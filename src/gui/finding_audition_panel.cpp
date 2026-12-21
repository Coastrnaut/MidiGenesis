// MG-3779: finding audition panel. See finding_audition_panel.h.
#include "finding_audition_panel.h"

#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QShowEvent>
#include <QVBoxLayout>

#include "ab_audition_panel.h"
#include "midigenesis/shell/findings_repair.h"

namespace mg::gui {

FindingAuditionPanel::FindingAuditionPanel(AbAuditionController* controller, QWidget* parent) : QWidget(parent), ab_(controller) {
    setObjectName("findingAuditionPanel");
    setAccessibleName(tr("Finding audition"));
    auto* lay = new QVBoxLayout(this);
    auto* listLabel = new QLabel(tr("F&indings"), this);
    list_ = new QListWidget(this);
    list_->setObjectName("findingAuditionList");
    list_->setAccessibleName(tr("Findings of the song"));
    listLabel->setBuddy(list_);
    audition_ = new QPushButton(tr("Au&dition before and after repair"), this);
    audition_->setObjectName("findingAuditionButton");
    audition_->setAccessibleDescription(tr("Loads the song before the repair as A and the repaired copy as B, at the finding's bars"));
    result_ = new QLabel(this);
    result_->setObjectName("findingAuditionResult");
    result_->setWordWrap(true);
    result_->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    abPanel_ = new AbAuditionPanel(ab_, this);
    abPanel_->setAcceptState(false, tr("a finding audition never changes the song"));
    // The Compare dock lists the same four keys under "compare.ab..."; this panel's own set is a separate entry of the
    // keyboard action map, so changing one never changes the other.
    for (auto* key : abPanel_->findChildren<QShortcut*>()) {
        key->setProperty("mgKeyId", key->property("mgKeyId").toString().replace(QStringLiteral("compare."), QStringLiteral("finding.")));
        key->setProperty("mgKeyLabel", key->property("mgKeyLabel").toString().replace(tr("Compare dock A/B"), tr("Finding audition")));
        key->setProperty("mgKeyScope", QStringLiteral("panel:dockRoles"));
    }
    lay->addWidget(listLabel);
    lay->addWidget(list_);
    lay->addWidget(audition_);
    lay->addWidget(result_);
    lay->addWidget(abPanel_);
    connect(list_, &QListWidget::currentRowChanged, this, [this](int) { updateButton(); });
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

void FindingAuditionPanel::setSource(Source source) {
    source_ = std::move(source);
    sourcePending_ = true;
    if (isVisible()) readSource();
}

void FindingAuditionPanel::songChanged() {
    if (ab_->loaded() && !ab_->stale()) ab_->invalidate();
    sourcePending_ = true;
    if (isVisible()) readSource();
}

void FindingAuditionPanel::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    if (sourcePending_) readSource();
}

void FindingAuditionPanel::readSource() {
    sourcePending_ = false;
    if (!source_) return;
    Composition song;
    std::vector<analysis::Finding> findings;
    source_(song, findings);
    const QString chosen = list_->currentItem() ? list_->currentItem()->text() : QString();
    setSong(song, std::move(findings));
    if (!chosen.isEmpty())
        if (const auto same = list_->findItems(chosen, Qt::MatchExactly); !same.isEmpty()) list_->setCurrentItem(same.front());
    if (ab_->loaded() && ab_->stale()) result_->setText(tr("The song changed: audition the finding again to hear it as it is now."));
    abPanel_->refresh();
}

void FindingAuditionPanel::selectFinding(int index) { list_->setCurrentRow(index); }

int FindingAuditionPanel::selectedFinding() const {
    const int row = list_->currentRow();
    return row >= 0 && row < static_cast<int>(findings_.size()) ? row : -1;
}

void FindingAuditionPanel::updateButton() { audition_->setEnabled(selectedFinding() >= 0); }

QString FindingAuditionPanel::resultText() const { return result_->text(); }

Status FindingAuditionPanel::auditionSelected() {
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
        result_->setText(tr("The audition could not be loaded: %1").arg(QString::fromStdString(st.error().message)));
        return st;
    }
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
