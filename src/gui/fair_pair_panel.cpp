// Fair pair controls of the A/B page (MG-1384). See fair_pair_panel.h.
#include "fair_pair_panel.h"

#include <QAccessible>
#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStandardItemModel>
#include <QStringList>
#include <QVBoxLayout>
#include <algorithm>
#include <array>
#include <string_view>
#include <limits>

#include "accessible_naming.h"

namespace mg::gui {

FairPairPanel::FairPairPanel(QWidget* parent) : QWidget(parent) {
    setObjectName("fairPairPanel");
    setAccessibleName(tr("Fair pair"));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    origin_ = new QLabel(this);
    origin_->setObjectName("fairPairOrigin");
    origin_->setAccessibleDescription(tr("How the two sides were made"));
    origin_->setWordWrap(true);
    root->addWidget(origin_);
    auto* form = new QFormLayout();
    track_ = new QComboBox(this);
    track_->setObjectName("fairPairTrack");
    track_->setAccessibleName(tr("Track to make again"));
    track_->setAccessibleDescription(tr("Both sides get new notes on this track only"));
    form->addRow(tr("Track to make again"), track_);
    whole_ = new QCheckBox(tr("Whole song"), this);
    whole_->setObjectName("fairPairWholeSong");
    whole_->setAccessibleDescription(tr("Off: only the bars below get new notes"));
    form->addRow(QString(), whole_);
    auto spin = [this](int low, int high, const QString& name, const QString& what) {
        auto* s = new QSpinBox(this);
        s->setRange(low, high);
        s->setValue(1);
        s->setAccessibleName(name);
        s->setAccessibleDescription(what);
        return s;
    };
    from_ = spin(1, 1, tr("First bar to make again"), tr("Used when Whole song is off"));
    to_ = spin(1, 1, tr("Last bar to make again"), tr("Used when Whole song is off"));
    from_->setObjectName("fairPairFrom");
    to_->setObjectName("fairPairTo");
    form->addRow(tr("First bar to make again"), from_);
    form->addRow(tr("Last bar to make again"), to_);
    seed_ = spin(0, std::numeric_limits<int>::max(), tr("Seed for both sides"),
                 tr("The same number and the same request give the same notes again"));
    seed_->setObjectName("fairPairSeed");
    form->addRow(tr("Seed for both sides"), seed_);
    setting_ = new QComboBox(this);
    setting_->setObjectName("fairPairSetting");
    setting_->addItem(tr("Joins the bars around it"), int(orch::FairSetting::JoinsBars));
    setting_->addItem(tr("Repeats the motif of the bar before (both sides join the bars around them)"), int(orch::FairSetting::JoinsBarsMotif));
    // MG-3560: settings that listen to the other tracks over all the chosen bars, the whole song included.
    setting_->addItem(tr("Fits the other tracks (no new note clashes with them)"), int(orch::FairSetting::Listens));
    setting_->addItem(tr("Repeats the song's motif at every section (both sides fit the other tracks)"), int(orch::FairSetting::ListensMotif));
    setting_->setAccessibleName(tr("What side B does differently"));
    setting_->setAccessibleDescription(tr("Side A is made without it; everything else is the same"));
    form->addRow(tr("What side B does differently"), setting_);
    reason_ = new QLabel(this);
    reason_->setObjectName("fairPairReason");
    reason_->setAccessibleDescription(tr("Why a choice is greyed out"));
    reason_->setWordWrap(true);
    form->addRow(reason_);
    root->addLayout(form);
    make_ = new QPushButton(tr("Make a fair pair"), this);
    make_->setObjectName("fairPairMake");
    make_->setAccessibleDescription(
        tr("Make two candidates offline with the same seed, track, bars and starting version, and load them as A and B. Your song is not changed."));
    root->addWidget(make_);
    status_ = new QLabel(this);
    status_->setObjectName("fairPairStatus");
    status_->setAccessibleDescription(tr("Result of the last request"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(make_, &QPushButton::clicked, this, &FairPairPanel::makeRequested);
    connect(whole_, &QCheckBox::toggled, this, &FairPairPanel::updateChoices);
    connect(track_, &QComboBox::currentIndexChanged, this, &FairPairPanel::updateChoices);
    connect(setting_, &QComboBox::currentIndexChanged, this, &FairPairPanel::updateChoices);
    for (QSpinBox* bar : {from_, to_}) connect(bar, &QSpinBox::valueChanged, this, &FairPairPanel::updateChoices);
    exposeLabelTextTree(this);
    updateButtons();
}

void FairPairPanel::setSong(const Composition* song, const QString& why) {
    const QVariant chosen = track_->currentData();
    const QSignalBlocker block(track_);
    track_->clear();
    anyUnlocked_ = false;
    song_.reset();
    if (song) {
        song_ = *song;
        for (const auto& t : song->tracks) anyUnlocked_ = anyUnlocked_ || !t.locked;
        for (const auto& t : song->tracks)
            track_->addItem(t.locked ? tr("%1 (locked)").arg(QString::fromStdString(t.name)) : QString::fromStdString(t.name), qulonglong(t.id));
        const int bars = std::max(1, song->totalBars());
        from_->setMaximum(bars);
        to_->setMaximum(bars);
        if (const int i = track_->findData(chosen); i >= 0) track_->setCurrentIndex(i);
    }
    QString blocked;
    if (!song) blocked = why;
    else if (track_->count() == 0) blocked = tr("The song has no track yet.");
    else if (!anyUnlocked_) blocked = tr("Every track is locked; unlock one first.");
    if (!blocked.isEmpty()) status_->setText(blocked);
    else if (status_->text() == blocked_) status_->clear();  // the last result stays, an old reason doesn't
    blocked_ = blocked;
    updateChoices();
}

void FairPairPanel::updateChoices() {
    // Only the reasons that belong to a setting are told in advance; the others come with the answer to a request.
    auto why = [this](orch::FairPairRequest r, orch::FairSetting setting) -> QString {
        r.setting = setting;
        const Status can = orch::checkFairRequest(*song_, r);
        static const std::array<std::string_view, 4> told{"fair_ab.no_bars_around", "fair_ab.no_motif", "fair_ab.drum_track", "fair_ab.no_other_tracks"};
        if (can.ok() || std::find(told.begin(), told.end(), can.error().code) == told.end()) return {};
        QString text = QString::fromStdString(can.error().message);
        text[0] = text[0].toUpper();
        return text + QLatin1Char('.');
    };
    QStringList reasons;
    possible_ = true;
    bool wholeWorks = !song_;
    auto* items = qobject_cast<QStandardItemModel*>(setting_->model());
    const orch::FairPairRequest chosen = request();
    orch::FairPairRequest whole = chosen;
    whole.fromBar = whole.toBar = 0;
    for (int i = 0; i < setting_->count(); ++i) {
        const auto setting = static_cast<orch::FairSetting>(setting_->itemData(i).toInt());
        const QString reason = song_ ? why(chosen, setting) : QString(), forWhole = song_ ? why(whole, setting) : QString();
        wholeWorks = wholeWorks || forWhole.isEmpty();
        if (items) {
            items->item(i)->setEnabled(reason.isEmpty());
            items->item(i)->setToolTip(reason);
        }
        if (i == setting_->currentIndex()) possible_ = reason.isEmpty();
        for (const QString& text : {forWhole, reason})
            if (!text.isEmpty() && !reasons.contains(text)) reasons.push_back(text);
    }
    // The whole song stays a choice once it is chosen, so that it can be taken back.
    whole_->setEnabled(wholeWorks || whole_->isChecked());
    reason_->setText(reasons.join(QLatin1Char('\n')));
    updateButtons();
}

orch::FairPairRequest FairPairPanel::request() const {
    orch::FairPairRequest r;
    r.track = static_cast<StableId>(track_->currentData().toULongLong());
    if (!whole_->isChecked()) {
        r.fromBar = from_->value();
        r.toBar = to_->value();
    }
    r.seed = static_cast<std::uint64_t>(seed_->value());
    r.setting = static_cast<orch::FairSetting>(setting_->currentData().toInt());
    return r;
}

void FairPairPanel::setBusy(bool busy) {
    busy_ = busy;
    if (busy) status_->setText(tr("Making the pair..."));
    updateButtons();
}

void FairPairPanel::setStatus(const QString& text) {
    status_->setText(text);
    if (text.isEmpty() || !QAccessible::isActive()) return;
    QAccessibleAnnouncementEvent ev(status_, text);
    ev.setPoliteness(QAccessible::AnnouncementPoliteness::Polite);
    QAccessible::updateAccessibility(&ev);
}

void FairPairPanel::setOrigins(const std::optional<orch::CandidateOrigin>& a, const std::optional<orch::CandidateOrigin>& b) {
    if (!a || !b) {
        origin_->clear();
        return;
    }
    origin_->setText(QString::fromStdString(a->text("A") + "\n" + b->text("B") + "\n" + orch::judgeFairness(*a, *b).text()));
}

void FairPairPanel::updateButtons() {
    make_->setEnabled(!busy_ && anyUnlocked_ && possible_);
    from_->setEnabled(!whole_->isChecked());
    to_->setEnabled(!whole_->isChecked());
}

void FairPairPanel::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    emit shown();
}

QString FairPairPanel::statusText() const { return status_->text(); }
QString FairPairPanel::originText() const { return origin_->text(); }

}  // namespace mg::gui
