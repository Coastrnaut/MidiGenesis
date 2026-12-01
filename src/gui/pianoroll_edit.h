#pragma once
// Layered piano roll editor binding (MG-413). Connects a StudioDocument to a LayeredRollWidget:
// - rebuilds the Qt-free scene and reconciles the track layer model (MG-409) whenever the document changes;
// - derives the edit scope (focus: the active track) and hands it to the widget;
// - implements mg::roll::EditSink: each completed gesture's NoteEdit is validated against the CURRENT scope (stale
//   scope, IDs, owning tracks, track and note locks) and applied as ONE StudioDocument::apply step (one undo step).
// Seam for MG-327: the workspace service will implement EditSink with its durable revision transaction; the widget
// and gesture code do not change. Not wired into MainWindow (the old single-track roll stays the default editor).
#include <QObject>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/pianoroll/edit.h"
#include "midigenesis/pianoroll/layers.h"
#include "midigenesis/pianoroll/scene.h"
#include "midigenesis/pianoroll/snap.h"

namespace mg::gui {

class StudioDocument;
class LayeredRollWidget;

class LayeredRollEditor : public QObject, public mg::roll::EditSink {
    Q_OBJECT
public:
    LayeredRollEditor(StudioDocument* doc, LayeredRollWidget* view, QObject* parent = nullptr);
    ~LayeredRollEditor() override;

    const mg::roll::TrackLayerModel& layers() const { return layers_; }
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

    Status submit(const mg::roll::NoteEdit& edit, const mg::roll::EditScope& scope) override;

    // MG-417 quantize: preview the view's current selection (read-only; shown as an overlay with a summary), then
    // apply it as ONE edit through submit() (one undo step) or cancel. Errors: pianoroll.empty_selection, the
    // quantizePreview errors, pianoroll.no_preview (apply without a preview) and the edit errors.
    Result<mg::roll::QuantizePreview> previewQuantize(const mg::roll::QuantizeOptions& options);
    Status applyQuantize();
    void cancelQuantize();
    bool hasQuantizePreview() const { return preview_.has_value(); }

public slots:
    void confirmScope();  // confirms the CURRENT scope; any later scope change needs a new confirmation
    void refresh();  // rebuild scene from the document, reconcile layers, push scene/layers/scope to the view

private:
    StudioDocument* doc_;
    LayeredRollWidget* view_;
    mg::roll::TrackLayerModel layers_;
    std::shared_ptr<const mg::roll::Scene> scene_;
    mg::roll::EditMode mode_ = mg::roll::EditMode::Focus;
    std::vector<StableId> chosen_;
    std::string confirmed_;
    std::optional<mg::roll::QuantizePreview> preview_;
};

}  // namespace mg::gui
