#pragma once
// MG-445 timeline comparison panel: two versions of the song on the arrangement timeline, either side by side (before
// above after, both timelines) or overlaid (the after timeline with a difference strip drawn over the same bars), with
// one synchronized horizontal view: scrolling or zooming either timeline moves the other to the same ticks. The two
// versions are read-only copies held by the panel (private documents, never the studio document) and are read from
// the workspace with read snapshots, so comparing never creates, moves or changes a branch, version or checkpoint.
// Every view is labelled "Before:" / "After:" with the version it shows; differences are listed as text. Not docked
// yet (the studio shell hosts it later, MG-392..406).
// MG-1386: the "Axis" list draws both versions and the strip by beats (as before, chosen at first) or by the time in
// seconds from the start; the status text names the axis.
#include <QString>
#include <QStringList>
#include <QWidget>
#include <memory>

#include "document.h"
#include "midigenesis/arrange/timeline_compare.h"

class QComboBox;
class QLabel;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class ArrangementTimelineView;

// Paints the comparison cells over the bar range of the after timeline: + added, - removed, ~ changed (text and
// hatch pattern, never colour alone).
class ComparisonStrip : public QWidget {
    Q_OBJECT
public:
    explicit ComparisonStrip(QWidget* parent = nullptr);
    void setComparison(const arrange::TimelineComparison* c, const Composition* after, const ArrangementTimelineView* view);
    QSize sizeHint() const override { return {600, 60}; }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    const arrange::TimelineComparison* cmp_ = nullptr;
    const Composition* after_ = nullptr;
    const ArrangementTimelineView* view_ = nullptr;
};

class TimelineComparisonPanel : public QWidget {
    Q_OBJECT
public:
    explicit TimelineComparisonPanel(StudioDocument* doc, QWidget* parent = nullptr);
    ~TimelineComparisonPanel() override;
    QStringList versionRefs() const;               // selectable refs (attached: branches then main history)
    bool compare(const QString& beforeRef, const QString& afterRef);
    // Legacy or tests: compare two given songs with labels.
    void compareSongs(const Composition& before, const Composition& after, const QString& beforeLabel, const QString& afterLabel);
    void setOverlay(bool overlay);
    bool overlay() const { return overlay_; }
    void setTimeAxis(bool time);  // MG-1386; time shows the whole longer version, back to beats shows the bars seen before
    bool timeAxis() const;
    QString differenceText() const;
    QString statusText() const;
    ArrangementTimelineView* beforeView() const { return beforeView_; }
    ArrangementTimelineView* afterView() const { return afterView_; }
    const arrange::TimelineComparison& comparison() const { return cmp_; }

private:
    void refillRefs();
    void syncFrom(ArrangementTimelineView* source);
    void fitLonger();
    void setStatus(const QString& text);  // adds the axis
    struct BeatPlace;  // the scroll position and zoom of the beat view while the time view is shown

    StudioDocument* doc_;
    std::unique_ptr<StudioDocument> beforeDoc_, afterDoc_;  // private read-only copies
    arrange::TimelineComparison cmp_;
    bool overlay_ = false;
    bool syncing_ = false;
    QComboBox* before_ = nullptr;
    QComboBox* after_ = nullptr;
    QComboBox* mode_ = nullptr;
    QComboBox* axis_ = nullptr;
    QString message_;  // the status without the axis
    std::unique_ptr<BeatPlace> beatPlace_;
    QPushButton* compareBtn_ = nullptr;
    QLabel* beforeLabel_ = nullptr;
    QLabel* afterLabel_ = nullptr;
    ArrangementTimelineView* beforeView_ = nullptr;
    ArrangementTimelineView* afterView_ = nullptr;
    ComparisonStrip* strip_ = nullptr;
    QPlainTextEdit* diff_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
