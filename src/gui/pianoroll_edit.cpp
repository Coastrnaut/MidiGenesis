// Layered piano roll editor binding (MG-413): StudioDocument <-> scene/layers/scope, EditSink implementation.
#include "pianoroll_edit.h"

#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/pianoroll/expression.h"

#include <algorithm>

#include "document.h"
#include "pianoroll_raster.h"

namespace mg::gui {

using namespace mg::roll;

namespace {
bool overlapsAny(const std::vector<TickRange>& ranges, Tick start, Tick end) {
    return std::any_of(ranges.begin(), ranges.end(), [&](const TickRange& r) { return start < r.end && end > r.begin; });
}
bool holds(const std::vector<StableId>& sorted, StableId id) { return std::binary_search(sorted.begin(), sorted.end(), id); }
}  // namespace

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
    // MG-1562
    connect(view_, &LayeredRollWidget::isolateTracksRequested, this, &LayeredRollEditor::toggleTrackIsolation);
    connect(view_, &LayeredRollWidget::isolateBarsRequested, this, &LayeredRollEditor::toggleBarIsolation);
    connect(view_, &LayeredRollWidget::isolationEndRequested, this, &LayeredRollEditor::endIsolation);
    connect(doc_, &StudioDocument::projectOpened, this, &LayeredRollEditor::endIsolation);  // never carried to another song
    // MG-1576: passage and track undo from the roll; the result or the refusal is announced in the status text.
    connect(view_, &LayeredRollWidget::scopedUndoRequested, this, [this] {
        QString message;
        const mg::roll::UndoScope scope = view_->scopedUndoScope();
        if (scope.tracks.empty()) {
            view_->showStatus(tr("No active track to undo in."));
            return;
        }
        if (doc_->undoScoped(scope, &message)) view_->showStatus(tr("%1 (one undo step).").arg(message));
        else view_->showRefusal(mg::Error{doc_->lastErrorCode().toStdString(), message.toStdString()});
    });
    connect(view_, &LayeredRollWidget::quantizeRequested, this, &LayeredRollEditor::quantizeFromView);
    connect(view_, &LayeredRollWidget::quantizeApplyRequested, this, [this] {
        const QString what = preview_ ? QString::fromStdString(preview_->summary()) : QString();
        if (Status st = applyQuantize(); st.ok()) view_->showStatus(tr("Quantized: %1.").arg(what));
        else view_->showRefusal(st.error());
    });
    connect(view_, &LayeredRollWidget::quantizeCancelRequested, this, [this] {
        cancelQuantize();
        view_->showStatus(tr("Nothing was changed."));
    });
    connect(view_, &LayeredRollWidget::wideScopeRequested, this, &LayeredRollEditor::wideButton);
    connect(view_, &LayeredRollWidget::wideScopeEndRequested, this, &LayeredRollEditor::endWideScope);
    const auto otherSong = [this] {  // MG-1503, MG-1574: a project, or a new, composed or imported song
        // Tracks are numbered anew in every song: what was hidden, not editable or coloured there says nothing here. A
        // project's own saved view is applied after this.
        auto fresh = TrackLayerModel::fromSong(doc_->comp());
        layers_ = fresh.ok() ? std::move(fresh).take() : TrackLayerModel{};
        endWideScope();
        view_->forgetSong();
        if (shared_) {
            shared_->clearNotes();  // also those of a track that this roll does not edit
            shared_->clearRange();  // a range of bars chosen in the last song would select notes of this one
        }
        refresh();
    };
    connect(doc_, &StudioDocument::projectOpened, this, otherSong);
    connect(doc_, &StudioDocument::songLoaded, this, otherSong);
    connect(doc_, &StudioDocument::songLoaded, this, &LayeredRollEditor::endIsolation);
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
    if (!shared_) return;
    sharedToken_ = shared_->subscribe([this](const mg::tl::SharedSelection& s) { adoptShared(s); });
    using Cause = mg::tl::SelectionCause;
    disconnect(onChosen_);
    disconnect(onDropped_);
    onDropped_ = connect(view_, &LayeredRollWidget::selectionChanged, this, [this] { publishSelection(Cause::Derived); });
    onChosen_ = connect(view_, &LayeredRollWidget::selectionChosen, this, [this] { publishSelection(Cause::Person); });
    seenGesture_ = shared_->gesture();
    publishSelection(Cause::Derived);
}

void LayeredRollEditor::publishSelection(mg::tl::SelectionCause cause) {
    if (!shared_ || adopting_) return;
    // MG-4079: the notes of a range are shown as selected here, but the person chose the bars. When some of them drop out
    // by themselves, the notes chosen before stay as they are.
    if (cause == mg::tl::SelectionCause::Derived && shared_->newest() == mg::tl::SelectionPart::Range) return;
    publishing_ = true;
    shared_->setNotes(view_->gesture().selectedIds(), cause);
    publishing_ = false;
    seenGesture_ = shared_->gesture();
}

void LayeredRollEditor::adoptShared(const mg::tl::SharedSelection& s) {
    if (publishing_) return;
    // A range that the person chose selects its notes (MG-435 range scope). A range that was derived again after a song
    // change leaves what is shown (MG-4079).
    const bool chosen = s.gesture() != seenGesture_;
    seenGesture_ = s.gesture();
    const bool bars = s.newest() == mg::tl::SelectionPart::Range;
    if (bars && !chosen) return;
    const std::vector<StableId> want = bars ? s.range()->notes : s.notes();
    if (want == view_->gesture().selectedIds()) return;
    adopting_ = true;
    view_->adoptSelection(want);
    adopting_ = false;
}

void LayeredRollEditor::setLayers(const TrackLayerModel& layers) {
    const StableId before = layers_.active();
    layers_ = layers;
    refresh();
    if (layers_.active() != before) emit activeTrackShown(layers_.active());
}

Status LayeredRollEditor::setActiveTrack(StableId trackId) {
    const StableId before = layers_.active();
    Status st = layers_.setActive(trackId);
    if (st.ok()) refresh();
    if (layers_.active() != before) emit activeTrackShown(layers_.active());
    return st;
}

EditScope LayeredRollEditor::currentScope() const {
    const LayerOrder shown = effectiveLayers().renderOrder();  // MG-1562: what isolation hides is not edited
    return mode_ == EditMode::Focus ? focusScope(doc_->comp(), shown) : multiTrackScope(doc_->comp(), shown, chosen_);
}

void LayeredRollEditor::setFocusMode() {
    keepScope();
    mode_ = EditMode::Focus;
    isolatedTracks_.clear();  // MG-1562
    refresh();
}

void LayeredRollEditor::setMultiTrack(std::vector<StableId> chosen) {
    keepScope();
    std::sort(chosen.begin(), chosen.end());
    chosen.erase(std::unique(chosen.begin(), chosen.end()), chosen.end());
    mode_ = EditMode::MultiTrack;
    chosen_ = std::move(chosen);
    isolatedTracks_.clear();  // MG-1562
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

// MG-1574 a wider scope for a moment -----------------------------------------------------------------------------------

void LayeredRollEditor::beginWideScope() {
    if (narrow_) return;
    narrow_ = Narrow{mode_, chosen_, confirmed_};
    mode_ = EditMode::MultiTrack;
    chosen_.clear();
    for (const Track& t : doc_->comp().tracks) chosen_.push_back(t.id);  // the scope leaves hidden and locked ones out
    std::sort(chosen_.begin(), chosen_.end());
    wideEdited_ = false;
    refresh();
    view_->setWideScope(true);
}

void LayeredRollEditor::endWideScope() {
    if (!narrow_) return;
    mode_ = narrow_->mode;
    chosen_ = std::move(narrow_->chosen);
    confirmed_ = std::move(narrow_->confirmed);
    keepScope();
    refresh();
}

void LayeredRollEditor::keepScope() {
    if (!narrow_) return;
    narrow_.reset();
    wideHeld_ = false;
    view_->setWideScope(false);
}

void LayeredRollEditor::wideButton(bool down) {
    constexpr qint64 kHoldMs = 400;  // a shorter press is a click
    if (down) {
        if (narrow_) return endWideScope();  // clicked before: the second click ends it
        beginWideScope();
        wideHeld_ = true;
        wideSince_.start();
    } else if (wideHeld_) {
        wideHeld_ = false;
        if (wideEdited_ || wideSince_.elapsed() >= kHoldMs) endWideScope();
    }
}

// MG-1562 isolation --------------------------------------------------------------------------------------------------

void LayeredRollEditor::toggleTrackIsolation() {
    if (!isolatedTracks_.empty()) {
        isolatedTracks_.clear();
        refresh();
        return;
    }
    std::vector<StableId> keep;
    if (layers_.active() != 0) keep.push_back(layers_.active());
    for (const NoteTarget& n : view_->gesture().selection()) keep.push_back(n.trackId);
    if (keep.empty()) {
        view_->showRefusal({"pianoroll.isolate_no_track", "There is no track to isolate. Add a track first."});
        return;
    }
    std::sort(keep.begin(), keep.end());
    keep.erase(std::unique(keep.begin(), keep.end()), keep.end());
    isolatedTracks_ = std::move(keep);
    refresh();
}

void LayeredRollEditor::toggleBarIsolation() {
    if (!isolatedBars_.empty()) {
        isolatedBars_.clear();
        refresh();
        return;
    }
    const TimeMap& tm = doc_->comp().timeMap;
    std::vector<BarRange> bars;
    for (StableId id : view_->gesture().selectedIds())
        if (const NoteItem* n = scene_ ? scene_->findNote(id) : nullptr)
            bars.push_back({tm.tickToBar(n->start).bar, tm.tickToBar(n->end() - 1).bar + 1});
    if (bars.empty()) {
        view_->showRefusal({"pianoroll.isolate_no_selection", "Select notes first; their bars are then the ones shown."});
        return;
    }
    std::sort(bars.begin(), bars.end(), [](const BarRange& a, const BarRange& b) { return a.begin < b.begin; });
    for (const BarRange& b : bars) {
        if (!isolatedBars_.empty() && b.begin <= isolatedBars_.back().end)
            isolatedBars_.back().end = std::max(isolatedBars_.back().end, b.end);
        else
            isolatedBars_.push_back(b);
    }
    refresh();
}

void LayeredRollEditor::endIsolation() {
    if (isolatedTracks_.empty() && isolatedBars_.empty()) return;
    isolatedTracks_.clear();
    isolatedBars_.clear();
    refresh();
}

// Deleted tracks leave the isolation. It ends when another track became active. When the active track itself was deleted,
// the next isolated one becomes active.
void LayeredRollEditor::keepIsolationValid(const Composition& song) {
    if (isolatedTracks_.empty()) return;
    const std::size_t removed = std::erase_if(isolatedTracks_, [&](StableId id) {
        return std::none_of(song.tracks.begin(), song.tracks.end(), [&](const Track& t) { return t.id == id; });
    });
    if (removed > 0)
        for (StableId id : isolatedTracks_)
            if (holds(isolatedTracks_, layers_.active()) || layers_.setActive(id).ok()) break;
    if (!holds(isolatedTracks_, layers_.active())) isolatedTracks_.clear();
}

TrackLayerModel LayeredRollEditor::effectiveLayers() const {
    TrackLayerModel m = layers_;
    if (!isolatedTracks_.empty())
        for (const TrackLayer& l : layers_.layers())
            if (l.visible && !holds(isolatedTracks_, l.trackId)) (void)m.setVisible(l.trackId, false);
    return m;
}

std::vector<TickRange> LayeredRollEditor::isolatedTicks(const Composition& song) const {
    std::vector<TickRange> r;
    for (const BarRange& b : isolatedBars_) r.push_back({song.timeMap.barToTick(b.begin), song.timeMap.barToTick(b.end)});
    return r;
}

// "Isolated: track 2 B; bars 1, 3 to 4. Press Escape to show everything."; empty when nothing is isolated.
QString LayeredRollEditor::isolationText(const Composition& song) const {
    QStringList parts;
    if (!isolatedTracks_.empty()) {
        QStringList names;
        for (std::size_t i = 0; i < song.tracks.size(); ++i)
            if (holds(isolatedTracks_, song.tracks[i].id))
                names << QStringLiteral("%1 %2").arg(i + 1).arg(QString::fromStdString(song.tracks[i].name)).trimmed();
        parts << (names.size() == 1 ? tr("track %1") : tr("tracks %1")).arg(names.join(QStringLiteral(", ")));
    }
    if (!isolatedBars_.empty()) {
        QStringList bars;
        for (const BarRange& b : isolatedBars_)
            bars << (b.end - b.begin == 1 ? QString::number(b.begin + 1) : tr("%1 to %2").arg(b.begin + 1).arg(b.end));
        const bool one = isolatedBars_.size() == 1 && isolatedBars_.front().end - isolatedBars_.front().begin == 1;
        parts << (one ? tr("bar %1") : tr("bars %1")).arg(bars.join(QStringLiteral(", ")));
    }
    return parts.isEmpty() ? QString() : tr("Isolated: %1. Press Escape to show everything.").arg(parts.join(QStringLiteral("; ")));
}

// Refuses an edit after which a new or changed note sounds in none of the isolated bars: it would vanish from sight.
Status LayeredRollEditor::checkStaysVisible(const NoteEdit& edit, const EditScope& scope) const {
    if (isolatedBars_.empty()) return okStatus();
    Composition after = doc_->comp();
    if (Status st = applyEdit(after, edit, scope); !st.ok()) return st;
    const std::vector<TickRange> ranges = isolatedTicks(after);
    std::vector<StableId> touched;
    for (const NoteTarget& t : edit.targets) touched.push_back(t.noteId);
    if (edit.kind == EditKind::Create) touched = newNotesAfter(doc_->comp(), after);
    if (edit.kind == EditKind::PasteReplace || edit.kind == EditKind::PasteInsert) {  // MG-3777: the moved and the new notes
        if (edit.kind == EditKind::PasteReplace) touched.clear();
        for (StableId id : newNotesAfter(doc_->comp(), after)) touched.push_back(id);
    }
    std::sort(touched.begin(), touched.end());
    for (const Track& t : after.tracks)
        for (const Note& n : t.notes)
            if (holds(touched, n.id) && !overlapsAny(ranges, n.start, n.start + n.duration))
                return Status::fail("pianoroll.outside_isolation",
                                    "Nothing was changed: a note would end up outside the isolated bars, where it is not shown. "
                                    "Press Escape to show all bars, then repeat the edit.");
    return okStatus();
}

bool LayeredRollEditor::dragMayGoOn(const Scene* before, const Scene& now, const Composition& song) const {
    const RollGesture& g = view_->gesture();
    if (g.pressedNote() == 0 || !before || !shownTime_) return false;  // a lasso and a note being drawn end as always
    const EditScope scope = currentScope();
    if (scope.token() != g.scope().token() || isolatedBars_ != shownBars_) return false;
    const TimeMap& a = *shownTime_;
    const TimeMap& b = song.timeMap;
    const auto sameTempo = [](const TempoChange& x, const TempoChange& y) { return x.tick == y.tick && x.microsPerQuarter == y.microsPerQuarter; };
    const auto sameMeter = [](const MeterChange& x, const MeterChange& y) {
        return x.bar == y.bar && x.numerator == y.numerator && x.denominator == y.denominator;
    };
    if (a.ppq() != b.ppq() || !std::equal(a.tempos().begin(), a.tempos().end(), b.tempos().begin(), b.tempos().end(), sameTempo) ||
        !std::equal(a.meters().begin(), a.meters().end(), b.meters().begin(), b.meters().end(), sameMeter))
        return false;
    return std::all_of(scope.tracks.begin(), scope.tracks.end(), [&](StableId id) {
        const TrackItems* x = before->track(id);
        const TrackItems* y = now.track(id);
        return x && y && x->trackLocked == y->trackLocked && x->items == y->items;
    });
}

void LayeredRollEditor::refresh() {
    const Composition& song = doc_->comp();
    shown_ = &song;
    (void)layers_.reconcile(song);  // keeps settings of known IDs; a duplicate-ID song leaves the model unchanged
    // MG-551 follow-up: tracks the edit did not touch are taken over from the shown scene (exact comparison).
    auto built = scene_ ? Scene::rebuild(song, *scene_) : Scene::build(song);
    const std::shared_ptr<const Scene> before = scene_;
    if (built.ok()) scene_ = std::make_shared<const Scene>(std::move(built).take());
    preview_.reset();  // MG-417: a quantize preview never survives a song change (the view clears its overlay too)
    view_->refuseGestureForTrackChange(&song, layers_.active());  // MG-2161: a held drag never lands on another track
    view_->setSong(&song);  // MG-422: read-only access for copy and paste placement
    keepIsolationValid(song);  // MG-1562
    std::shared_ptr<const Scene> shown = scene_;
    if (!isolatedBars_.empty()) {
        const std::vector<TickRange> ranges = isolatedTicks(song);
        Composition part = song;
        for (Track& t : part.tracks)
            std::erase_if(t.notes, [&](const Note& n) { return !overlapsAny(ranges, n.start, n.start + n.duration); });
        if (auto b = Scene::build(part); b.ok()) shown = std::make_shared<const Scene>(std::move(b).take());
    }
    const bool keepDrag = built.ok() && dragMayGoOn(before.get(), *scene_, song);  // MG-2432; everything else ends a drag (MG-421)
    shownTime_ = song.timeMap;
    shownBars_ = isolatedBars_;
    view_->setScene(shown, &song.timeMap, shown == scene_ ? nullptr : scene_, keepDrag);
    view_->setLayerModel(effectiveLayers(), keepDrag);
    if (!keepDrag) view_->setDrawTrack(layers_.active());  // MG-420: notes are drawn into the active track
    view_->setEditScope(currentScope(), keepDrag);
    view_->setScopeDescription(scopeDescription());
    view_->setIsolation(isolationText(song));
    // MG-1567: authorship from the song workspace's stored versions (read calls only); a detached song has none.
    mg::roll::NoteAuthorship who;
    if (mg::ws::WorkspaceService* svc = doc_->attached() ? doc_->workspaceService() : nullptr) {
        // MG-4146: approvals stored before the model was named are read from the kept candidates (read calls only).
        auto r = authorship_.update(*svc, doc_->activeBranch().toStdString(), &song, mg::orch::approvalAuthorLookup(*svc));
        if (r.ok()) who = std::move(r).take();
    } else {
        authorship_.reset();
    }
    view_->setNoteAuthorship(std::move(who));
}

Status LayeredRollEditor::submitExpression(const ExpressionEdit& edit, const EditScope&) {
    const EditScope scope = currentScope();
    if (Status v = validateExpressionEdit(doc_->comp(), edit, scope); !v.ok()) return v;
    QString error;
    const bool ok = doc_->apply(QString::fromStdString(edit.label()),
                                [&](Composition& c) { return applyExpressionEdit(c, edit, scope); }, &error);
    if (!ok) return Status::fail("pianoroll.apply_failed", error.toStdString());
    wideEditDone();
    return okStatus();
}

Status LayeredRollEditor::submit(const NoteEdit& edit, const EditScope&) {
    // The scope the gesture saw is recorded in edit.scopeToken; validation uses the scope derived NOW, so a lock,
    // active-track or visibility change during the gesture refuses the edit (pianoroll.scope_changed).
    const EditScope scope = currentScope();
    if (Status c = checkBulkConfirmation(edit, scope, confirmed_); !c.ok()) return c;  // MG-414: shown scope first
    if (Status v = validateEdit(doc_->comp(), edit, scope); !v.ok()) return v;
    if (Status v = checkStaysVisible(edit, scope); !v.ok()) return v;  // MG-1562
    QString error;
    const bool ok = doc_->apply(QString::fromStdString(describeEdit(doc_->comp(), edit)),
                                [&](Composition& c) { return applyEdit(c, edit, scope); }, &error);
    if (!ok) return Status::fail("pianoroll.apply_failed", error.toStdString());
    wideEditDone();
    return okStatus();
}

void LayeredRollEditor::wideEditDone() {
    wideEdited_ = true;  // a clicked moment ends with its edit, a held one with the release
    if (!wideHeld_) endWideScope();
}

void LayeredRollEditor::quantizeFromView(int swingPercent) {
    QuantizeOptions o;
    o.division = view_->snapSettings().division;
    o.swingPercent = swingPercent;
    o.window = view_->gesture().timeRange();
    const auto p = previewQuantize(o);
    if (!p.ok()) return view_->showRefusal(p.error());
    const QString summary = QString::fromStdString(p.value().summary());
    if (!p.value().changes.empty()) return view_->showStatus(tr("%1. Enter applies it, Escape drops it.").arg(summary));
    cancelQuantize();
    view_->showStatus(tr("Nothing to move: %1.").arg(summary));
}

Result<QuantizePreview> LayeredRollEditor::previewQuantize(const QuantizeOptions& options) {
    preview_.reset();
    view_->clearQuantizePreview();
    const std::vector<NoteTarget>& sel = view_->gesture().selection();
    if (sel.empty()) {
        const GestureResult none = view_->gesture().refuseWithoutSelection();
        return Result<QuantizePreview>::fail(none.code, none.message);
    }
    auto p = quantizePreview(doc_->comp(), sel, options);
    if (!p.ok()) return p;
    preview_ = p.value();
    QStringList reasons;
    for (const std::string& r : quantizeReasons(*preview_, doc_->comp(), options)) reasons << QString::fromStdString(r);
    view_->setQuantizePreview(preview_->changes,
                              tr("quantize to %1: %2")
                                  .arg(QString::fromStdString(options.division.label()), QString::fromStdString(preview_->summary())),
                              reasons);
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
