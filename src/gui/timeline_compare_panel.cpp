// MG-445 timeline comparison panel.
#include "timeline_compare_panel.h"

#include "accessible_naming.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/service.h"
#include "timeline_view.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

// ---------------- ComparisonStrip ----------------

ComparisonStrip::ComparisonStrip(QWidget* parent) : QWidget(parent) {
    setObjectName("timelineCompareStrip");
    setAccessibleName(tr("Differences drawn over the after timeline"));
    setMinimumHeight(40);
}

void ComparisonStrip::setComparison(const arrange::TimelineComparison* c, const Composition* after, const ArrangementTimelineView* view) {
    cmp_ = c;
    after_ = after;
    view_ = view;
    setAccessibleDescription(c ? q(c->text()) : QString());
    update();
}

void ComparisonStrip::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.fillRect(rect(), palette().base());
    if (!cmp_ || !after_ || !view_ || cmp_->cells.empty()) {
        p.setPen(palette().color(QPalette::Text));
        p.drawText(rect(), Qt::AlignCenter, cmp_ && cmp_->identical() ? tr("No differences") : tr("No note differences"));
        return;
    }
    const auto& vp = view_->viewport();
    const int header = view_->layout().headerWidth;
    const int rows = static_cast<int>(cmp_->tracks.size());
    const double rowH = std::max(10.0, double(height()) / std::max(1, rows));
    for (const auto& c : cmp_->cells) {
        const Tick t0 = after_->timeMap.barToTick(c.startBar);
        const Tick t1 = after_->timeMap.barToTick(c.endBar);
        const double x0 = header + double(vp.xOfTick(view_->axisPlace(t0)));
        const double x1 = header + double(vp.xOfTick(view_->axisPlace(t1)));
        const QRectF r(x0, rowH * double(c.track), std::max(2.0, x1 - x0), rowH - 1);
        // Pattern encodes the kind (never colour alone): diagonal = added, cross = removed, dense = changed only.
        Qt::BrushStyle style = c.added ? Qt::BDiagPattern : c.removed ? Qt::DiagCrossPattern : Qt::Dense5Pattern;
        p.fillRect(r, QBrush(palette().color(QPalette::Highlight), style));
        p.setPen(palette().color(QPalette::Text));
        p.drawRect(r);
        p.drawText(r, Qt::AlignCenter, QStringLiteral("+%1 -%2 ~%3").arg(c.added).arg(c.removed).arg(c.changed));
    }
}

// ---------------- panel ----------------

struct TimelineComparisonPanel::BeatPlace {
    mg::roll::Viewport viewport;
};

TimelineComparisonPanel::TimelineComparisonPanel(StudioDocument* doc, QWidget* parent)
    : QWidget(parent), doc_(doc), beforeDoc_(std::make_unique<StudioDocument>()), afterDoc_(std::make_unique<StudioDocument>()) {
    setObjectName("timelineComparePanel");
    setAccessibleName(tr("Compare versions"));
    auto* root = new QVBoxLayout(this);
    auto* row = new QHBoxLayout();
    before_ = new QComboBox(this);
    before_->setObjectName("timelineCompareBefore");
    before_->setAccessibleName(tr("Before version"));
    after_ = new QComboBox(this);
    after_->setObjectName("timelineCompareAfter");
    after_->setAccessibleName(tr("After version"));
    mode_ = new QComboBox(this);
    mode_->setObjectName("timelineCompareMode");
    mode_->setAccessibleName(tr("Comparison layout"));
    mode_->addItem(tr("Side by side"));
    mode_->addItem(tr("Overlay"));
    axis_ = new QComboBox(this);
    axis_->setObjectName("timelineCompareAxis");
    axis_->setAccessibleName(tr("Axis: beats or time"));
    axis_->addItem(tr("Beats"));
    axis_->addItem(tr("Time"));
    auto* axisLabel = new QLabel(tr("Axis:"), this);
    axisLabel->setBuddy(axis_);
    compareBtn_ = new QPushButton(tr("&Compare"), this);
    compareBtn_->setObjectName("timelineCompareRun");
    compareBtn_->setAccessibleName(tr("Compare the chosen versions (read only)"));
    auto* lb = new QLabel(tr("&Before:"), this);
    lb->setBuddy(before_);
    auto* la = new QLabel(tr("&After:"), this);
    la->setBuddy(after_);
    row->addWidget(lb);
    row->addWidget(before_, 1);
    row->addWidget(la);
    row->addWidget(after_, 1);
    row->addWidget(mode_);
    row->addWidget(axisLabel);
    row->addWidget(axis_);
    row->addWidget(compareBtn_);
    root->addLayout(row);
    beforeLabel_ = new QLabel(this);
    beforeLabel_->setObjectName("timelineCompareBeforeLabel");
    beforeLabel_->setAccessibleName(tr("Before version shown"));
    root->addWidget(beforeLabel_);
    beforeView_ = new ArrangementTimelineView(beforeDoc_.get(), this);
    beforeView_->setObjectName("timelineCompareBeforeView");
    root->addWidget(beforeView_, 1);
    afterLabel_ = new QLabel(this);
    afterLabel_->setObjectName("timelineCompareAfterLabel");
    afterLabel_->setAccessibleName(tr("After version shown"));
    root->addWidget(afterLabel_);
    afterView_ = new ArrangementTimelineView(afterDoc_.get(), this);
    afterView_->setObjectName("timelineCompareAfterView");
    root->addWidget(afterView_, 1);
    strip_ = new ComparisonStrip(this);
    root->addWidget(strip_);
    diff_ = new QPlainTextEdit(this);
    diff_->setObjectName("timelineCompareDiff");
    diff_->setAccessibleName(tr("Differences between before and after"));
    diff_->setReadOnly(true);
    root->addWidget(diff_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("timelineCompareStatus");
    status_->setAccessibleDescription(tr("Comparison status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    connect(beforeView_, &ArrangementTimelineView::viewportChanged, this, [this] { syncFrom(beforeView_); });
    connect(afterView_, &ArrangementTimelineView::viewportChanged, this, [this] { syncFrom(afterView_); });
    connect(mode_, &QComboBox::currentIndexChanged, this, [this](int i) { setOverlay(i == 1); });
    connect(axis_, &QComboBox::currentIndexChanged, this, [this](int i) { setTimeAxis(i == 1); });
    connect(compareBtn_, &QPushButton::clicked, this, [this] { compare(before_->currentData().toString(), after_->currentData().toString()); });
    connect(doc_, &StudioDocument::changed, this, &TimelineComparisonPanel::refillRefs);
    refillRefs();
    setOverlay(false);
    setStatus(tr("Choose two versions and compare. Comparing never changes the song or any branch."));
    exposeLabelTextTree(this);
}

TimelineComparisonPanel::~TimelineComparisonPanel() = default;

void TimelineComparisonPanel::refillRefs() {
    const QString keepB = before_->currentData().toString(), keepA = after_->currentData().toString();
    const QSignalBlocker b1(before_), b2(after_);
    before_->clear();
    after_->clear();
    if (auto* svc = doc_->workspaceService()) {
        if (auto bs = svc->branches(); bs.ok())
            for (const auto& b : bs.value())
                if (!b.archived) {
                    before_->addItem(tr("Branch %1").arg(q(b.name)), q(b.name));
                    after_->addItem(tr("Branch %1").arg(q(b.name)), q(b.name));
                }
        const int firstHistory = before_->count();
        if (auto h = svc->history("main", 50); h.ok())
            for (const auto& r : h.value()) {
                const QString text = tr("Version %1 (%2)").arg(r.record.sequence).arg(q(r.record.reason));
                before_->addItem(text, q(r.record.id.str()));
                after_->addItem(text, q(r.record.id.str()));
            }
        // Defaults: before = main, after = the most recently created other branch (or main's previous version).
        before_->setCurrentIndex(std::max(0, before_->findData(QStringLiteral("main"))));
        int a = -1;
        for (int i = 0; i < after_->count(); ++i)
            if (after_->itemText(i).startsWith(tr("Branch ")) && after_->itemData(i).toString() != QStringLiteral("main")) a = i;
        after_->setCurrentIndex(a >= 0 ? a : std::min(after_->count() - 1, firstHistory + 1));
    } else if (!doc_->path().isEmpty()) {
        before_->addItem(tr("Saved file"), QStringLiteral("file"));
        after_->addItem(tr("Open song"), QStringLiteral("open"));
    }
    if (int i = before_->findData(keepB); i >= 0) before_->setCurrentIndex(i);
    if (int i = after_->findData(keepA); i >= 0) after_->setCurrentIndex(i);
    compareBtn_->setEnabled(before_->count() > 0 && after_->count() > 0);
}

QStringList TimelineComparisonPanel::versionRefs() const {
    QStringList out;
    for (int i = 0; i < before_->count(); ++i) out << before_->itemData(i).toString();
    return out;
}

bool TimelineComparisonPanel::compare(const QString& beforeRef, const QString& afterRef) {
    if (auto* svc = doc_->workspaceService()) {
        auto b = arrange::readVersion(*svc, beforeRef.toStdString());
        if (!b.ok()) {
            setStatus(tr("Not compared: %1").arg(q(b.error().message)));
            return false;
        }
        auto a = arrange::readVersion(*svc, afterRef.toStdString());
        if (!a.ok()) {
            setStatus(tr("Not compared: %1").arg(q(a.error().message)));
            return false;
        }
        compareSongs(b->score, a->score, q(b->label), q(a->label));
        return true;
    }
    if (beforeRef == QStringLiteral("file") && !doc_->path().isEmpty()) {
        auto saved = loadProject(doc_->path().toStdString());
        if (!saved.ok()) {
            setStatus(tr("Not compared: %1").arg(q(saved.error().message)));
            return false;
        }
        compareSongs(saved.value(), doc_->comp(), tr("saved file %1").arg(doc_->path()), tr("open song"));
        return true;
    }
    setStatus(tr("Not compared: comparison needs a song workspace or a saved file of the open song."));
    return false;
}

void TimelineComparisonPanel::compareSongs(const Composition& before, const Composition& after, const QString& beforeLabel,
                                           const QString& afterLabel) {
    cmp_ = arrange::compareTimelines(before, after, beforeLabel.toStdString(), afterLabel.toStdString());
    beforeDoc_->loadForComparisonWithoutLockCheck(before, CompareLoadKey{});
    afterDoc_->loadForComparisonWithoutLockCheck(after, CompareLoadKey{});
    beforeLabel_->setText(tr("Before: %1").arg(beforeLabel));
    afterLabel_->setText(tr("After: %1").arg(afterLabel));
    beforeView_->setAccessibleName(tr("Before: %1").arg(beforeLabel));
    afterView_->setAccessibleName(tr("After: %1").arg(afterLabel));
    diff_->setPlainText(q(cmp_.text()));
    beatPlace_.reset();  // it belonged to the versions shown before
    fitLonger();
    strip_->setComparison(&cmp_, &afterDoc_->comp(), afterView_);
    setStatus(cmp_.identical() ? tr("The two versions are identical.")
                               : tr("Compared (read only): nothing in the song or its branches was changed."));
}

// One axis: fit the longer version, then hold both views on exactly the same viewport.
void TimelineComparisonPanel::fitLonger() {
    const bool after = timeAxis() ? afterView_->axisEnd() >= beforeView_->axisEnd() : cmp_.afterBars >= cmp_.beforeBars;
    ArrangementTimelineView* longer = after ? afterView_ : beforeView_;
    longer->fitSong();
    longer->setViewport(longer->viewport());
    syncFrom(longer);
}

bool TimelineComparisonPanel::timeAxis() const { return afterView_->axis() == ArrangementTimelineView::Axis::Time; }

void TimelineComparisonPanel::setTimeAxis(bool time) {
    if (axis_->currentIndex() != (time ? 1 : 0)) {
        const QSignalBlocker b(axis_);
        axis_->setCurrentIndex(time ? 1 : 0);
    }
    if (time == timeAxis()) return;
    const auto axis = time ? ArrangementTimelineView::Axis::Time : ArrangementTimelineView::Axis::Beats;
    if (time) beatPlace_ = std::make_unique<BeatPlace>(BeatPlace{afterView_->viewport()});
    beforeView_->setAxis(axis);
    afterView_->setAxis(axis);
    if (!time && beatPlace_) {
        afterView_->setViewport(beatPlace_->viewport);
        syncFrom(afterView_);
    } else {
        fitLonger();
    }
    setStatus(message_);
}

void TimelineComparisonPanel::setStatus(const QString& text) {
    message_ = text;
    status_->setText(text + QLatin1Char(' ') + (timeAxis() ? tr("Axis: time (seconds from the start).") : tr("Axis: beats.")));
}

void TimelineComparisonPanel::syncFrom(ArrangementTimelineView* source) {
    if (syncing_) return;
    syncing_ = true;
    ArrangementTimelineView* other = source == beforeView_ ? afterView_ : beforeView_;
    other->setViewport(source->viewport());
    strip_->update();
    syncing_ = false;
}

void TimelineComparisonPanel::setOverlay(bool overlay) {
    overlay_ = overlay;
    beforeView_->setVisible(!overlay);
    beforeLabel_->setVisible(!overlay);
    strip_->setVisible(overlay);
    if (mode_->currentIndex() != (overlay ? 1 : 0)) {
        const QSignalBlocker b(mode_);
        mode_->setCurrentIndex(overlay ? 1 : 0);
    }
}

QString TimelineComparisonPanel::differenceText() const { return diff_->toPlainText(); }
QString TimelineComparisonPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
