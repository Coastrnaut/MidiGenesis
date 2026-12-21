#pragma once
// Arrangement timeline view (MG-433..MG-436): a raster QWidget that shows the Qt-free timeline read model
// (include/midigenesis/timeline) through the MG-407 draw-list path (paintDrawList). It never edits the song: it
// rebuilds its read model from the StudioDocument snapshot on every change and reports user intent through signals.
// Optional advanced view; the existing studio TimelineWidget and layout are unchanged.
#include <QImage>
#include <QWidget>
#include <memory>
#include <optional>
#include <vector>

#include "midigenesis/arrange/accessible_arrangement.h"
#include "midigenesis/pianoroll/drawlist.h"
#include "midigenesis/pianoroll/viewport.h"
#include "midigenesis/timeline/hierarchy.h"
#include "midigenesis/timeline/markers.h"
#include "midigenesis/timeline/navigation.h"
#include "midigenesis/timeline/render.h"
#include "midigenesis/timeline/selection.h"
#include "midigenesis/timeline/time_axis.h"

class QScrollBar;

namespace mg::gui {

class StudioDocument;

class ArrangementTimelineView : public QWidget {
    Q_OBJECT
public:
    explicit ArrangementTimelineView(StudioDocument* doc, QWidget* parent = nullptr);
    ~ArrangementTimelineView() override;

    const mg::tl::Timeline* timeline() const { return timeline_.get(); }
    const std::vector<mg::tl::SectionMarker>& markers() const { return markers_; }
    const mg::tl::TimelineLayout& layout() const { return layout_; }
    const mg::roll::Viewport& viewport() const { return vp_; }
    void setViewport(const mg::roll::Viewport& vp);  // explicit viewport: stops auto-fit (MG-445)
    std::optional<std::size_t> focusedMarker() const { return focused_; }
    // MG-1386: the horizontal axis. On the time axis everything is drawn by its place in time (time_axis.h); sections,
    // tracks and bars chosen by the person, signals and the status text stay in the song's own bars and ticks.
    enum class Axis { Beats, Time };
    void setAxis(Axis axis);
    Axis axis() const { return axis_; }
    Tick axisPlace(Tick tick) const;  // where `tick` is drawn on the viewport: the tick itself, or its place in time
    Tick axisEnd() const;             // the drawn end of the song; 0 without a song
    mg::roll::DrawList currentDrawList() const;  // what the next paint executes
    QString statusText() const;                   // description of the focused marker, or a model status
    QSize sizeHint() const override { return {900, 220}; }

    // MG-434: the studio's shared selection (not owned) and the piano roll's layer model (not owned, optional).
    void setSelectionModel(mg::tl::SharedSelection* sel);
    void setLayerModel(mg::roll::TrackLayerModel* layers);
    void setTheme(mg::roll::Theme t);  // follow the piano roll's theme so lane colours match it
    mg::roll::Theme theme() const { return rollTheme_; }
    // MG-436: the studio's shared playhead (not owned). Follow pages unless suspended by a manual scroll.
    void setPlayhead(mg::tl::SharedPlayhead* ph);
    bool followSuspended() const { return followSuspended_; }
    void fitSong();
    const mg::roll::Scene* scene() const { return scene_.get(); }
    // MG-531: the recorded AI work (MG-444 overlay, not owned, may be null) is named in the spoken status for the
    // active track and the focused section. Ctrl+L puts the whole arrangement listing into the status until the next key.
    void setAgentOverlay(const mg::arrange::AgentOverlay* overlay);
    QString listingText() const;
    static const std::vector<mg::arrange::KeyEquivalent>& keyEquivalents() { return mg::arrange::timelineKeyEquivalents(); }

signals:
    void sectionActivated(int section, qint64 begin, qint64 end);
    void trackActivated(quint64 trackId);
    void rangeSelected(qint64 begin, qint64 end);
    // MG-445: the person scrolled or zoomed (not emitted by setViewport), so linked views can follow.
    void viewportChanged();

protected:
    void paintEvent(QPaintEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    bool event(QEvent*) override;

private:
    void rebuild();
    void focusMarker(std::optional<std::size_t> m, bool emitSignal);
    void updateAccessibility();

    StudioDocument* doc_;
    QImage frame_;  // MG-3081: the last painted picture, reused for its memory
    std::unique_ptr<mg::tl::Timeline> timeline_;
    std::vector<mg::tl::SectionMarker> markers_;
    // MG-1386: the copies that are drawn on the time axis (empty on the beat axis) and the choice between them.
    const mg::tl::Timeline& drawn() const { return timeTimeline_ ? *timeTimeline_ : *timeline_; }  // needs timeline_
    const std::vector<mg::tl::SectionMarker>& drawnMarkers() const { return timeTimeline_ ? timeMarkers_ : markers_; }
    void buildTimeCopies();
    int barAt(std::int64_t canvasX) const;
    Axis axis_ = Axis::Beats;
    std::unique_ptr<mg::tl::Timeline> timeTimeline_;
    std::vector<mg::tl::SectionMarker> timeMarkers_;
    std::unique_ptr<mg::roll::Scene> timeScene_;
    QString modelError_;
    mg::tl::TimelineLayout layout_;
    mg::roll::Viewport vp_;
    mg::tl::TimelineTheme theme_;
    std::optional<std::size_t> focused_;
    // MG-434
    void selectLane(std::size_t lane, bool additive = false);
    std::unique_ptr<mg::roll::Scene> scene_;
    mg::tl::SharedSelection* selection_ = nullptr;
    std::size_t selectionToken_ = 0;
    mg::roll::TrackLayerModel* layers_ = nullptr;
    QString syncMessage_;
    QString laneStatus_;
    mg::roll::Theme rollTheme_ = mg::roll::Theme::Light;
    // MG-435
    void setScope(mg::Result<mg::tl::RangeScope> r);
    int anchorBar_ = -1;
    int focusBar_ = -1;
    std::vector<StableId> scopeTracks_;
    QString rangeStatus_;
    // MG-531
    void moveBarCursor(int delta, bool extend);
    std::vector<StableId> laneScopeTracks() const;
    QString cellStatus() const;
    const mg::arrange::AgentOverlay* overlay_ = nullptr;
    bool listing_ = false;
    // MG-436
    void wheelEvent(QWheelEvent*) override;
    void setView(const mg::roll::Viewport& canvasVp, bool manualScroll);
    void syncScrollBar();
    void zoomBy(int steps, std::int64_t anchorX);
    QScrollBar* scrollBar_ = nullptr;
    mg::tl::SharedPlayhead* playhead_ = nullptr;
    std::size_t playheadToken_ = 0;
    bool followSuspended_ = false;
    bool lastFollow_ = true;
    bool autoFit_ = true;
    bool syncingBar_ = false;
};

}  // namespace mg::gui
