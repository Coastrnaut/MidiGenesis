#pragma once
// Layered piano roll editor binding (MG-413). Connects a StudioDocument to a LayeredRollWidget:
// - rebuilds the Qt-free scene and reconciles the track layer model (MG-409) whenever the document changes;
// - derives the edit scope (focus: the active track) and hands it to the widget;
// - implements mg::roll::EditSink: each completed gesture's NoteEdit is validated against the CURRENT scope (stale
//   scope, IDs, owning tracks, track and note locks) and applied as ONE StudioDocument::apply step (one undo step).
// Seam for MG-327: the workspace service will implement EditSink with its durable revision transaction; the widget
// and gesture code do not change. Not wired into MainWindow (the old single-track roll stays the default editor).
#include <QElapsedTimer>
#include <QObject>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/authorship.h"
#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/layers.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/snap.h"
#include "midigenesis/timeline/selection.h"

namespace mg::gui {

class StudioDocument;
class LayeredRollWidget;

class LayeredRollEditor : public QObject, public mg::roll::EditSink {
    Q_OBJECT
public:
    LayeredRollEditor(StudioDocument* doc, LayeredRollWidget* view, QObject* parent = nullptr);
    ~LayeredRollEditor() override;

    const mg::roll::TrackLayerModel& layers() const { return layers_; }  // as stored, without an isolation
    // Replaces the layer settings (view preferences; never written to the song) and refreshes the view.
    void setLayers(const mg::roll::TrackLayerModel& layers);
    Status setActiveTrack(StableId trackId);  // errors as TrackLayerModel::setActive
    mg::roll::EditScope currentScope() const;
    // MG-414 explicit multi-track editing (view state only; never saved in the song).
    void setFocusMode();
    void setMultiTrack(std::vector<StableId> chosen);
    mg::roll::EditMode mode() const { return mode_; }
    const std::vector<StableId>& chosenTracks() const { return chosen_; }
    const std::string& confirmedToken() const { return confirmed_; }
    QString scopeDescription() const;
    std::shared_ptr<const mg::roll::Scene> scene() const { return scene_; }

    // MG-1562 isolation: shows only some tracks, only some bars, or both, until it ends. A view state: layers(), the song
    // and the saved view never change by it, so ending it shows exactly what was shown before. While bars are isolated, an
    // edit that would leave a note where it cannot be seen is refused (pianoroll.outside_isolation).
    struct BarRange {  // half-open, zero-based
        int begin = 0, end = 0;
        bool operator==(const BarRange&) const = default;
    };
    const std::vector<StableId>& isolatedTracks() const { return isolatedTracks_; }
    const std::vector<BarRange>& isolatedBars() const { return isolatedBars_; }

    Status submit(const mg::roll::NoteEdit& edit, const mg::roll::EditScope& scope) override;
    // MG-424 expression lanes: validated against the CURRENT scope, applied as ONE StudioDocument::apply step.
    Status submitExpression(const mg::roll::ExpressionEdit& edit, const mg::roll::EditScope& scope) override;

    // MG-417 quantize: preview the view's current selection (read-only; shown as an overlay with a summary), then
    // apply it as ONE edit through submit() (one undo step) or cancel. Errors: pianoroll.empty_selection, the
    // quantizePreview errors, pianoroll.no_preview (apply without a preview) and the edit errors.
    Result<mg::roll::QuantizePreview> previewQuantize(const mg::roll::QuantizeOptions& options);
    Status applyQuantize();
    void cancelQuantize();
    bool hasQuantizePreview() const { return preview_.has_value(); }

    // MG-419: one shared selection across views. The roll's note selection is published to `sel` on every change;
    // notes set there by another view (or the notes of a newly set timeline range) are adopted for the notes the roll
    // may edit. Adopted selections are not re-published (no feedback loop). nullptr detaches. `sel` must outlive this.
    void setSharedSelection(mg::tl::SharedSelection* sel);

signals:
    void activeTrackShown(mg::StableId trackId);  // MG-2211: another track became the active one

public slots:
    void confirmScope();  // confirms the CURRENT scope; any later scope change needs a new confirmation
    void toggleTrackIsolation();  // the active track and the tracks of selected notes, or off
    void toggleBarIsolation();    // the bars in which the selected notes sound, or off
    void endIsolation();          // both
    // MG-1560: previews the selection on the view's grid, inside its time range; 0 = straight, 50..75 = swing percent.
    void quantizeFromView(int swingPercent);
    // MG-1574: every visible, unlocked track can be edited for a moment. Afterwards mode, chosen tracks and confirmation are
    // as before. Holding the button keeps it on until the release; a short click keeps it on for one edit.
    void beginWideScope();
    void endWideScope();
    void refresh();  // rebuild scene from the document, reconcile layers, push scene/layers/scope to the view

private:
    StudioDocument* doc_;
    // The song object the view was last bound to. In a song workspace the document shows a pending edit until the
    // autosave stores it and then the stored score (another object, same content, no changed() signal); the view
    // holds pointers into the shown song, so the editor rebinds when the object changes (found by MG-552).
    const Composition* shown_ = nullptr;
    LayeredRollWidget* view_;
    mg::roll::AuthorshipTracker authorship_;  // MG-1567: who wrote each note, from the stored history
    mg::roll::TrackLayerModel layers_;
    std::shared_ptr<const mg::roll::Scene> scene_;
    // MG-2432: a held note drag outlives a refresh that leaves the notes it may change, and where they are drawn, as they
    // were (a change of another track, a stored autosave). `before` is the scene shown until now.
    bool dragMayGoOn(const mg::roll::Scene* before, const mg::roll::Scene& now, const Composition& song) const;
    std::optional<mg::TimeMap> shownTime_;  // of the song last shown
    std::vector<BarRange> shownBars_;       // the isolated bars last shown
    mg::roll::EditMode mode_ = mg::roll::EditMode::Focus;
    std::vector<StableId> chosen_;
    std::string confirmed_;
    struct Narrow {  // MG-1574: the scope to return to
        mg::roll::EditMode mode;
        std::vector<StableId> chosen;
        std::string confirmed;
    };
    std::optional<Narrow> narrow_;
    QElapsedTimer wideSince_;
    bool wideHeld_ = false, wideEdited_ = false;
    void wideButton(bool down);
    void wideEditDone();
    void keepScope();  // the scope of now stays and the moment is over
    std::optional<mg::roll::QuantizePreview> preview_;
    mg::tl::SharedSelection* shared_ = nullptr;
    std::size_t sharedToken_ = 0;
    QMetaObject::Connection onChosen_, onDropped_;  // MG-4079: the view's two selection signals
    bool publishing_ = false, adopting_ = false;
    std::uint64_t seenGesture_ = 0;  // MG-4079: the last choice in the shared selection that this roll took over or made
    std::vector<StableId> isolatedTracks_;  // MG-1562: sorted; empty = no track isolation
    std::vector<BarRange> isolatedBars_;    // MG-1562: sorted, not touching each other; empty = no bar isolation
    void keepIsolationValid(const Composition& song);
    mg::roll::TrackLayerModel effectiveLayers() const;
    std::vector<mg::roll::TickRange> isolatedTicks(const Composition& song) const;
    QString isolationText(const Composition& song) const;
    Status checkStaysVisible(const mg::roll::NoteEdit& edit, const mg::roll::EditScope& scope) const;
    void publishSelection(mg::tl::SelectionCause cause);
    void adoptShared(const mg::tl::SharedSelection& sel);
};

}  // namespace mg::gui
