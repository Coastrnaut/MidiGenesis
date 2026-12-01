// Layered piano roll editor binding (MG-413): StudioDocument <-> scene/layers/scope, EditSink implementation.
#include "pianoroll_edit.h"

#include "document.h"
#include "pianoroll_raster.h"

namespace mg::gui {

using namespace mg::roll;

LayeredRollEditor::LayeredRollEditor(StudioDocument* doc, LayeredRollWidget* view, QObject* parent)
    : QObject(parent), doc_(doc), view_(view) {
    if (auto m = TrackLayerModel::fromSong(doc_->comp()); m.ok()) layers_ = std::move(m).take();
    view_->setEditSink(this);
    connect(doc_, &StudioDocument::changed, this, &LayeredRollEditor::refresh);
    refresh();
}

LayeredRollEditor::~LayeredRollEditor() {
    if (view_) view_->setEditSink(nullptr);
}

void LayeredRollEditor::setLayers(const TrackLayerModel& layers) {
    layers_ = layers;
    refresh();
}

Status LayeredRollEditor::setActiveTrack(StableId trackId) {
    Status st = layers_.setActive(trackId);
    if (st.ok()) refresh();
    return st;
}

EditScope LayeredRollEditor::currentScope() const { return focusScope(doc_->comp(), layers_.renderOrder()); }

void LayeredRollEditor::refresh() {
    const Composition& song = doc_->comp();
    (void)layers_.reconcile(song);  // keeps settings of known IDs; a duplicate-ID song leaves the model unchanged
    auto built = Scene::build(song);
    if (built.ok()) scene_ = std::make_shared<const Scene>(std::move(built).take());
    view_->setScene(scene_, &song.timeMap);
    view_->setLayerModel(layers_);
    view_->setEditScope(currentScope());
}

Status LayeredRollEditor::submit(const NoteEdit& edit, const EditScope&) {
    // The scope the gesture saw is recorded in edit.scopeToken; validation uses the scope derived NOW, so a lock,
    // active-track or visibility change during the gesture refuses the edit (pianoroll.scope_changed).
    const EditScope scope = currentScope();
    if (Status v = validateEdit(doc_->comp(), edit, scope); !v.ok()) return v;
    QString error;
    const bool ok = doc_->apply(QString::fromStdString(edit.label()),
                                [&](Composition& c) { return applyEdit(c, edit, scope); }, &error);
    if (!ok) return Status::fail("pianoroll.apply_failed", error.toStdString());
    return okStatus();
}

}  // namespace mg::gui
