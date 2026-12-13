// Layered piano roll editor binding (MG-413): StudioDocument <-> scene/layers/scope, EditSink implementation.
#include "pianoroll_edit.h"

#include "midigenesis/pianoroll/expression.h"

#include <algorithm>

#include "document.h"
#include "pianoroll_raster.h"

namespace mg::gui {

using namespace mg::roll;

LayeredRollEditor::LayeredRollEditor(StudioDocument* doc, LayeredRollWidget* view, QObject* parent)
    : QObject(parent), doc_(doc), view_(view) {
    if (auto m = TrackLayerModel::fromSong(doc_->comp()); m.ok()) layers_ = std::move(m).take();
    view_->setEditSink(this);
    connect(view_, &LayeredRollWidget::scopeConfirmationRequested, this, &LayeredRollEditor::confirmScope);
    connect(doc_, &StudioDocument::changed, this, &LayeredRollEditor::refresh);
    connect(doc_, &StudioDocument::saveStateChanged, this, [this] {
        // the stored score replaced the pending one: rebind (a new pending edit is followed by changed(), which refreshes)
        if (!doc_->hasPendingEdits() && &doc_->comp() != shown_) refresh();
    });
    // MG-530: Alt+Up/Down in the roll make another track active; the layer model follows (scope and layers refresh).
    connect(view_, &LayeredRollWidget::activeTrackChanged, this, [this](StableId id) { (void)setActiveTrack(id); });
    refresh();
}

LayeredRollEditor::~LayeredRollEditor() {
    if (shared_) shared_->unsubscribe(sharedToken_);
    if (view_) view_->setEditSink(nullptr);
}

void LayeredRollEditor::setSharedSelection(mg::tl::SharedSelection* sel) {
    if (shared_) shared_->unsubscribe(sharedToken_);
    shared_ = sel;
    sharedToken_ = 0;
    lastRange_.clear();
    if (!shared_) return;
    sharedToken_ = shared_->subscribe([this](const mg::tl::SharedSelection& s) { adoptShared(s); });
    connect(view_, &LayeredRollWidget::selectionChanged, this, &LayeredRollEditor::publishSelection, Qt::UniqueConnection);
    if (shared_->range()) lastRange_ = shared_->range()->fingerprint;
    publishSelection();
}

void LayeredRollEditor::publishSelection() {
    if (!shared_ || adopting_) return;
    publishing_ = true;
    shared_->setNotes(view_->gesture().selectedIds());
    publishing_ = false;
}

void LayeredRollEditor::adoptShared(const mg::tl::SharedSelection& s) {
    if (publishing_) return;
    std::vector<StableId> want = s.notes();
    // A newly set timeline range selects its notes (MG-435 range scope).
    const std::string fp = s.range() ? s.range()->fingerprint : std::string();
    if (fp != lastRange_) {
        lastRange_ = fp;
        if (s.range()) want = s.range()->notes;
    }
    if (want == view_->gesture().selectedIds()) return;
    adopting_ = true;
    view_->adoptSelection(want);
    adopting_ = false;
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

EditScope LayeredRollEditor::currentScope() const {
    return mode_ == EditMode::Focus ? focusScope(doc_->comp(), layers_.renderOrder())
                                    : multiTrackScope(doc_->comp(), layers_.renderOrder(), chosen_);
}

void LayeredRollEditor::setFocusMode() {
    mode_ = EditMode::Focus;
    refresh();
}

void LayeredRollEditor::setMultiTrack(std::vector<StableId> chosen) {
    std::sort(chosen.begin(), chosen.end());
    chosen.erase(std::unique(chosen.begin(), chosen.end()), chosen.end());
    mode_ = EditMode::MultiTrack;
    chosen_ = std::move(chosen);
    refresh();
}

void LayeredRollEditor::confirmScope() {
    if (mode_ != EditMode::MultiTrack) return;
    confirmed_ = currentScope().token();
    refresh();
}

QString LayeredRollEditor::scopeDescription() const {
    const EditScope scope = currentScope();
    QString s = QString::fromStdString(describeScope(doc_->comp(), scope));
    if (scope.mode == EditMode::MultiTrack && scope.tracks.size() > 1)
        s += confirmed_ == scope.token() ? tr(" Scope confirmed.")
                                         : tr(" Press Enter to confirm this scope before editing several tracks at once.");
    return s;
}

void LayeredRollEditor::refresh() {
    const Composition& song = doc_->comp();
    shown_ = &song;
    (void)layers_.reconcile(song);  // keeps settings of known IDs; a duplicate-ID song leaves the model unchanged
    // MG-551 follow-up: tracks the edit did not touch are taken over from the shown scene (exact comparison).
    auto built = scene_ ? Scene::rebuild(song, *scene_) : Scene::build(song);
    if (built.ok()) scene_ = std::make_shared<const Scene>(std::move(built).take());
    preview_.reset();  // MG-417: a quantize preview never survives a song change (the view clears its overlay too)
    view_->refuseGestureForTrackChange(&song, layers_.active());  // MG-2161: a held drag never lands on another track
    view_->setSong(&song);  // MG-422: read-only access for copy and paste placement
    view_->setScene(scene_, &song.timeMap);
    view_->setLayerModel(layers_);
    view_->setDrawTrack(layers_.active());  // MG-420: notes are drawn into the active track
    view_->setEditScope(currentScope());
    view_->setScopeDescription(scopeDescription());
}

Status LayeredRollEditor::submitExpression(const ExpressionEdit& edit, const EditScope&) {
    const EditScope scope = currentScope();
    if (Status v = validateExpressionEdit(doc_->comp(), edit, scope); !v.ok()) return v;
    QString error;
    const bool ok = doc_->apply(QString::fromStdString(edit.label()),
                                [&](Composition& c) { return applyExpressionEdit(c, edit, scope); }, &error);
    if (!ok) return Status::fail("pianoroll.apply_failed", error.toStdString());
    return okStatus();
}

Status LayeredRollEditor::submit(const NoteEdit& edit, const EditScope&) {
    // The scope the gesture saw is recorded in edit.scopeToken; validation uses the scope derived NOW, so a lock,
    // active-track or visibility change during the gesture refuses the edit (pianoroll.scope_changed).
    const EditScope scope = currentScope();
    if (Status c = checkBulkConfirmation(edit, scope, confirmed_); !c.ok()) return c;  // MG-414: shown scope first
    if (Status v = validateEdit(doc_->comp(), edit, scope); !v.ok()) return v;
    QString error;
    const bool ok = doc_->apply(QString::fromStdString(describeEdit(doc_->comp(), edit)),
                                [&](Composition& c) { return applyEdit(c, edit, scope); }, &error);
    if (!ok) return Status::fail("pianoroll.apply_failed", error.toStdString());
    return okStatus();
}

Result<QuantizePreview> LayeredRollEditor::previewQuantize(const QuantizeOptions& options) {
    preview_.reset();
    view_->clearQuantizePreview();
    const std::vector<NoteTarget>& sel = view_->gesture().selection();
    if (sel.empty()) return Result<QuantizePreview>::fail("pianoroll.empty_selection", "Nothing is selected.");
    auto p = quantizePreview(doc_->comp(), sel, options);
    if (!p.ok()) return p;
    preview_ = p.value();
    view_->setQuantizePreview(preview_->changes,
                              tr("quantize to %1: %2")
                                  .arg(QString::fromStdString(options.division.label()), QString::fromStdString(preview_->summary())));
    return p;
}

Status LayeredRollEditor::applyQuantize() {
    if (!preview_) return Status::fail("pianoroll.no_preview", "There is no quantize preview to apply.");
    const QuantizePreview p = *preview_;
    preview_.reset();
    view_->clearQuantizePreview();
    if (p.changes.empty()) return Status::fail("pianoroll.edit_noop", "All selected notes are already on the grid.");
    return submit(quantizeEdit(p, currentScope().token()), currentScope());  // one validated edit, one undo step
}

void LayeredRollEditor::cancelQuantize() {
    preview_.reset();
    view_->clearQuantizePreview();
}

}  // namespace mg::gui
