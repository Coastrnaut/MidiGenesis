// Layered piano roll raster backend (MG-407): executes the Qt-free draw list with QPainter.
#include "pianoroll_raster.h"

#include "pianoroll_accel.h"

#include <QKeyEvent>
#include <QTimer>
#include <QListWidget>
#include <QMenu>
#include <QContextMenuEvent>
#include <QStringList>
#include <algorithm>
#include <QMouseEvent>
#include <QPaintEngine>
#include <QPainter>
#include <QCursor>
#include <QPen>
#include <QWheelEvent>
#include <cmath>

namespace mg::gui {

using namespace mg::roll;

namespace {
QColor qcolor(Rgba c) { return QColor(c.r, c.g, c.b, c.a); }

Qt::BrushStyle brushFor(FillPattern p) {
    switch (p) {
        case FillPattern::Diagonal: return Qt::BDiagPattern;
        case FillPattern::Dots: return Qt::Dense6Pattern;
        case FillPattern::CrossHatch: return Qt::DiagCrossPattern;
        case FillPattern::Solid: break;
    }
    return Qt::SolidPattern;
}

int outlineWidth(Outline o) { return o == Outline::Thick ? 2 : 1; }
// MG-418: the logical pixel containing a (possibly fractional) logical position, at any display scale.
QPoint floorPoint(const QPointF& p) { return QPoint(int(logicalPixel(p.x())), int(logicalPixel(p.y()))); }
}  // namespace

QPainterRollBackend::QPainterRollBackend(QPainter& painter, RenderBackend* tee, PixelTarget* pixels)
    : p_(painter), tee_(tee), pixels_(pixels) {}

void QPainterRollBackend::begin(int width, int height) {
    if (tee_) tee_->begin(width, height);
    p_.save();
    p_.setRenderHint(QPainter::Antialiasing, false);  // integer rects: exact pixel coverage (S424)
    p_.setClipRect(QRect(0, 0, width, height));
    clipW_ = width;
    clipH_ = height;
}

// The strips of an outline that rects() fills, for a rectangle wholly inside the picture. False: the size has no strips.
// Every rectangle passed to `put` is opaque and in one colour, so their order does not matter.
template <class Put>
bool outlineStrips(const RectCmd& c, Outline o, Put put) {
    const int ow = outlineWidth(o);
    if (o == Outline::Thin && (c.w == 1 || c.h == 1) && c.w != 2 && c.h != 2) {
        // The pen rectangle has zero width or height: the raster engine draws the line without its first pixel
        // (a 1x1 rectangle draws nothing; 1x2 and 2x1 differ again and have no strips).
        if (c.w == 1 && c.h >= 3) put(c.x, c.y + 1, 1, c.h - 1);
        else if (c.h == 1 && c.w >= 3) put(c.x + 1, c.y, c.w - 1, 1);
        return true;
    }
    if (c.w < ow + 1 || c.h < ow + 1 || (o != Outline::Thin && (c.w < 3 || c.h < 3))) return false;
    if (c.w <= 2 * ow || c.h <= 2 * ow) {
        put(c.x, c.y, c.w, c.h);
        return true;
    }
    put(c.x, c.y, c.w, ow);
    put(c.x, c.y + c.h - ow, c.w, ow);
    put(c.x, c.y + ow, ow, c.h - 2 * ow);
    put(c.x + c.w - ow, c.y + ow, ow, c.h - 2 * ow);
    return true;
}

void QPainterRollBackend::rects(DrawLayer layer, const DrawStyle& s, std::span<const RectCmd> cmds) {
    if (tee_) tee_->rects(layer, s, cmds);
    const bool filled = s.fill.a != 0;
    const QColor fill = qcolor(s.fill);
    const QColor stroke = qcolor(s.stroke);
    const QTransform& dt = p_.deviceTransform();
    const bool unscaled = dt.type() <= QTransform::TxTranslate && dt.dx() == std::floor(dt.dx()) && dt.dy() == std::floor(dt.dy());
    const bool strips = (s.outline == Outline::Thin || s.outline == Outline::Thick) && s.stroke.a == 255 && unscaled &&
                        p_.compositionMode() == QPainter::CompositionMode_SourceOver && p_.device() != nullptr &&
                        p_.paintEngine() && p_.paintEngine()->type() == QPaintEngine::Raster;  // OpenGL: one call per outline is cheaper
    const int dx = strips ? int(dt.dx()) : 0, dy = strips ? int(dt.dy()) : 0;
    const int devW = strips ? p_.device()->width() : 0, devH = strips ? p_.device()->height() : 0;
    const Ink fillInk = pixels_ && filled ? makeInk(fill) : Ink{};
    const Ink patternInk = pixels_ && filled && s.pattern != FillPattern::Solid ? makeInk(QBrush(stroke, brushFor(s.pattern))) : Ink{};
    const Ink strokeInk = pixels_ && strips ? makeInk(stroke) : Ink{};
    const auto strip = [&](int x, int y, int w, int h) {
        if (pixels_) pixels_->fill(QRect(x, y, w, h), strokeInk);
        else p_.fillRect(QRect(x, y, w, h), stroke);
    };
    for (const auto& c : cmds) {
        const QRect r(c.x, c.y, c.w, c.h);
        if (filled) {
            // Solid fill first (fast raster path, S420); a pattern is overlaid in the stroke colour.
            if (pixels_) pixels_->fill(r, fillInk);
            else p_.fillRect(r, fill);
            if (s.pattern != FillPattern::Solid) {
                if (pixels_) pixels_->fill(r, patternInk);
                else p_.fillRect(r, QBrush(stroke, brushFor(s.pattern)));
            }
        }
        // MG-551 follow-up: an opaque solid outline of a rectangle that lies wholly inside the clip and the device, on
        // an unscaled painter, is filled as the exact strips the aliased inset drawRect below covers, at a fraction of
        // the cost per note. Degenerate sizes (Thick narrower than 3 px) and clipped rectangles keep the drawRect path,
        // whose rasterization there is irregular. Pixel identity: TestLayeredRollRaster::outlineStripsMatchDrawRect.
        const bool inside = strips && c.x >= 0 && c.y >= 0 && c.x + c.w <= clipW_ && c.y + c.h <= clipH_ && c.x + dx >= 0 &&
                            c.y + dy >= 0 && c.x + dx + c.w <= devW && c.y + dy + c.h <= devH;
        if (inside && outlineStrips(c, s.outline, strip)) {
            // drawn
        } else if (s.outline != Outline::None) {
            const int w = outlineWidth(s.outline);
            QPen pen(stroke, w, s.outline == Outline::Dashed ? Qt::DashLine : Qt::SolidLine);
            pen.setJoinStyle(Qt::MiterJoin);
            p_.setPen(pen);
            p_.setBrush(Qt::NoBrush);
            // Inset so the outline stays inside the rectangle (what is drawn is what is hit).
            const qreal inset = w / 2.0;
            p_.drawRect(QRectF(c.x + inset, c.y + inset, c.w - w, c.h - w));
        }
    }
}

void QPainterRollBackend::lines(DrawLayer layer, const DrawStyle& s, std::span<const LineCmd> cmds) {
    if (tee_) tee_->lines(layer, s, cmds);
    const int w = outlineWidth(s.outline);
    const QColor colour = qcolor(s.stroke);
    p_.setPen(QPen(colour, w));
    for (const auto& c : cmds) {
        // MG-429 T012: horizontal and vertical lines are filled as the exact pixel rectangle the raster engine covers
        // for an aliased drawLine (axisLineRect). The OpenGL paint engine rasterizes an aliased line on a pixel edge one
        // pixel to the left/top of the raster engine; rectangle fills are identical on both engines.
        if (const auto r = axisLineRect(c, w)) p_.fillRect(*r, colour);
        else p_.drawLine(c.x1, c.y1, c.x2, c.y2);
    }
}

std::optional<QRect> axisLineRect(const LineCmd& c, int width) {
    if (width < 1) return std::nullopt;
    const int lo = width / 2;  // an even pen is centred on the pixel edge, an odd pen on the pixel to the right/below
    if (c.x1 == c.x2) {
        const int y0 = std::min(c.y1, c.y2), y1 = std::max(c.y1, c.y2);
        return width == 1 ? QRect(c.x1, y0, 1, y1 - y0 + 1) : QRect(c.x1 - lo, y0 - lo, width, y1 - y0 + width);
    }
    if (c.y1 == c.y2) {
        const int x0 = std::min(c.x1, c.x2), x1 = std::max(c.x1, c.x2);
        return width == 1 ? QRect(x0, c.y1, x1 - x0 + 1, 1) : QRect(x0 - lo, c.y1 - lo, x1 - x0 + width, width);
    }
    return std::nullopt;
}

void QPainterRollBackend::texts(DrawLayer layer, const DrawStyle& s, std::span<const TextCmd> cmds) {
    if (tee_) tee_->texts(layer, s, cmds);
    p_.setPen(qcolor(s.stroke));
    const QFontMetrics fm = p_.fontMetrics();
    for (const auto& c : cmds) p_.drawText(QPoint(c.x, c.y + fm.ascent()), QString::fromStdString(c.text));
}

void QPainterRollBackend::end() {
    p_.restore();
    if (tee_) tee_->end();
}

void paintDrawList(QPainter& painter, const DrawList& list, RenderBackend* tee) {
    QPainterRollBackend backend(painter, tee);
    execute(list, backend);
}

void paintDrawListFramed(QPainter& painter, const DrawList& list, QImage& frame) {
    // The first command must cover the picture, because the kept picture still holds the last frame.
    const bool covers = !list.batches.empty() && list.batches[0].kind == CmdKind::Rects && !list.batches[0].rects.empty() &&
                        list.styles[list.batches[0].style].fill.a == 255 && list.batches[0].rects[0].x <= 0 && list.batches[0].rects[0].y <= 0 &&
                        list.batches[0].rects[0].x + list.batches[0].rects[0].w >= list.width &&
                        list.batches[0].rects[0].y + list.batches[0].rects[0].h >= list.height;
    if (!covers || list.width <= 0 || list.height <= 0 || !canUseFrame(painter)) return paintDrawList(painter, list);
    const auto draw = [&list](QPainterRollBackend& backend, auto begin, auto end) {
        backend.begin(list.width, list.height);
        for (auto b = begin; b != end; ++b) {
            const DrawStyle& s = list.styles[b->style];
            if (b->kind == CmdKind::Rects) backend.rects(b->layer, s, b->rects);
            else if (b->kind == CmdKind::Lines) backend.lines(b->layer, s, b->lines);
            else backend.texts(b->layer, s, b->texts);
        }
        backend.end();
    };
    // Text stays on the widget's own painter: its font and smoothing belong to the widget and its screen.
    const auto text = std::find_if(list.batches.begin(), list.batches.end(), [](const DrawBatch& b) { return b.kind == CmdKind::Texts; });
    {
        PixelTarget pixels(frameOf(frame, QSize(list.width, list.height)));
        QPainter onFrame(&frame);
        QPainterRollBackend backend(onFrame, nullptr, &pixels);
        draw(backend, list.batches.begin(), text);
    }
    painter.drawImage(0, 0, frame);
    QPainterRollBackend backend(painter);
    draw(backend, text, list.batches.end());
}

LayeredRollWidget::LayeredRollWidget(QWidget* parent) : QWidget(parent) {
    installRollAccessibility();  // MG-530: notes as accessible items (before the first interface query)
    setObjectName("layeredPianoRoll");
    setAccessibleName(tr("Layered piano roll"));
    setAccessibleDescription(tr("Shows the notes of all visible tracks; the active track is drawn in front."));
    setAttribute(Qt::WA_OpaquePaintEvent);
    setFocusPolicy(Qt::StrongFocus);  // MG-413: Delete and Escape reach the roll
    setMouseTracking(true);           // MG-421: hovering a start/end handle shows a resize cursor and a hint
    // MG-415: keyboard-operable pick list for overlapping notes (hidden until a press is ambiguous).
    pickList_ = new QListWidget(this);
    pickList_->setObjectName(QStringLiteral("overlapPickList"));
    pickList_->setAccessibleName(tr("Overlapping notes"));
    pickList_->setAccessibleDescription(tr("Several notes overlap here. Up and Down choose, Enter selects, Escape cancels."));
    pickList_->setSelectionMode(QAbstractItemView::SingleSelection);
    pickList_->installEventFilter(this);
    pickList_->hide();
    // MG-1566: why the notes of a shown quantize preview move (hidden without one).
    reasons_ = new QListWidget(this);
    reasons_->setObjectName(QStringLiteral("quantizeReasons"));
    reasons_->setAccessibleName(tr("Why notes move"));
    reasons_->setAccessibleDescription(tr("One line for each note that moves. Enter applies the change, Escape drops it."));
    reasons_->setSelectionMode(QAbstractItemView::NoSelection);
    reasons_->installEventFilter(this);
    reasons_->hide();
    // MG-1565: voice-leading findings (hidden while empty); Enter selects a finding's two notes.
    findingsList_ = new QListWidget(this);
    findingsList_->setObjectName(QStringLiteral("voiceFindings"));
    findingsList_->setAccessibleName(tr("Voice-leading findings"));
    findingsList_->setAccessibleDescription(tr("One line for each finding. Up and Down choose, Enter selects its two notes, Escape returns to the roll."));
    findingsList_->setSelectionMode(QAbstractItemView::SingleSelection);
    findingsList_->installEventFilter(this);
    findingsList_->hide();
    connect(findingsList_, &QListWidget::itemActivated, this, [this](QListWidgetItem* item) { selectFinding(findingsList_->row(item)); });
    connect(pickList_, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
        if (!scene_) return;
        handle(gesture_.pickNote(*scene_, StableId(item->data(Qt::UserRole).toULongLong())));
    });
    setEditScope(mg::roll::EditScope{});
    vp_.width = width();
    vp_.height = height();
    // MG-429: software by default; MIDIGENESIS_ROLL_RENDER=off|auto|on (testing and owner validation) overrides.
    applyRenderDecision();
    const QByteArray env = qgetenv("MIDIGENESIS_ROLL_RENDER");
    if (!env.isEmpty()) setRenderPreference(parseRenderPreference(env.toStdString()));
}

// MG-429 render path ---------------------------------------------------------------------------------------------------

void LayeredRollWidget::setRenderPreference(RenderPreference pref, const RenderProbe* injected) {
    renderPref_ = pref;
    probeInjected_ = injected != nullptr;
    if (injected) injectedProbe_ = *injected;
    applyRenderDecision();
}

void LayeredRollWidget::applyRenderDecision() {
    RenderProbe probe = probeInjected_ ? injectedProbe_ : (renderPref_ == RenderPreference::Off ? RenderProbe{} : probeRendering());
    probe.glTurnedOff = probe.glTurnedOff || openGlTurnedOff();  // MG-2329: whatever the preference, and for an injected probe
    probe.contextLostBefore = probe.contextLostBefore || contextLostBefore_;
    probe.remoteSession = probe.remoteSession || remoteNow_;  // MG-549: a remote session seen by the watch
    const BackendDecision before = decision_;
    decision_ = decideBackend(renderPref_, probe);
    const bool wantGl = decision_.path == RenderPath::Accelerated;
    // MG-549: the remote-session watch runs only while the accelerated path is chosen.
    if (wantGl && !remoteTimer_) {
        remoteTimer_ = new QTimer(this);
        remoteTimer_->setInterval(kRemoteRecheckMs);
        connect(remoteTimer_, &QTimer::timeout, this, &LayeredRollWidget::recheckRenderEnvironment);
    }
    if (remoteTimer_) {
        if (wantGl) remoteTimer_->start();
        else remoteTimer_->stop();
    }
#if defined(MG_HAVE_QT_OPENGL)
    if (wantGl && !glSurface_ && glSurfaceEnabled_) {
        auto* s = new RollGlSurface(this);
        s->setGeometry(rect());
        connect(s, &RollGlSurface::contextLost, this, &LayeredRollWidget::onContextLost, Qt::QueuedConnection);
        glSurface_ = s;
        if (isVisible()) s->show();
    }
#endif
    if (!wantGl && glSurface_) {
        glSurface_->hide();
        glSurface_->deleteLater();
        glSurface_ = nullptr;
    }
    updateAccessibleText();
    emit renderPathChanged();
    if (const std::string text = describeFallback(before, decision_); !text.empty()) emit renderFallback(QString::fromStdString(text));
}

void LayeredRollWidget::onContextLost() {
    if (!glSurface_) return;
    contextLostBefore_ = true;  // Auto will not retry in this session
    applyRenderDecision();      // the probe now carries context_lost -> software
}

void LayeredRollWidget::recheckRenderEnvironment() {
    if (decision_.path != RenderPath::Accelerated || remoteNow_) return;
    const bool remote = remoteReader_ ? remoteReader_() : isRemoteSessionNow();
    if (!remote) return;
    remoteNow_ = true;  // stays for the session: no automatic return to the accelerated path
    applyRenderDecision();
}

void LayeredRollWidget::setRemoteSessionReaderForTest(std::function<bool()> reader) { remoteReader_ = std::move(reader); }

void LayeredRollWidget::simulateContextLossForTest() {
    contextLostBefore_ = true;
    applyRenderDecision();
}

void LayeredRollWidget::setScene(std::shared_ptr<const Scene> scene, const mg::TimeMap* tm, std::shared_ptr<const Scene> whole, bool keepDrag) {
    scene_ = std::move(scene);
    wholeScene_ = std::move(whole);
    timeMap_ = tm;
    order_ = scene_ ? LayerOrder::fromScene(*scene_) : LayerOrder{};
    // MG-421: a song change ends a drag (pre-press selection restored). MG-2432: not one that leaves the dragged notes alone.
    if (!keepDrag) cancelGesture();
    gesture_.setSnap(snap_, timeMap_);
    // MG-1503: without the folded rows, which may gain one from this song; refreshDrumRows hands over the new ones.
    if (!keepDrag) (void)gesture_.setShownRows(scene_.get(), {});
    quantizePreview_.clear();  // MG-417: a preview never survives a song change
    reasons_->hide();
    quantizeText_.clear();
    placeText_.clear();  // MG-2218: said of the song as it was
    syncPickList();
    // MG-427: a proposal preview never outlives the content it was computed from.
    // MG-551 follow-up: the fingerprint (a pass over every note) is computed only when a proposal needs it.
    sceneFingerprint_.reset();
    if (proposal_ && proposal_->baseFingerprint != sceneFingerprint()) {
        proposal_.reset();
        proposalLines_.clear();
        proposalNotice_ = tr("Proposal preview removed: the song changed after it was made. Request a new comparison.");
    }
    refreshLanes();  // MG-426: the active track's channel may have changed
    updateAccessibleText();
    emit sceneChanged();
}

void LayeredRollWidget::submitExpression(const ExpressionEdit& edit) {
    if (!sink_) {
        statusText_ = tr("Editing is not connected.");
        emit editRefused(QStringLiteral("pianoroll.no_sink"), statusText_);
        updateAccessibleText();
        return;
    }
    const ExpressionEdit e = edit;  // the sink may refresh the view before returning
    const Status st = sink_->submitExpression(e, gesture_.scope());
    if (st.ok()) {
        statusText_ = QString::fromStdString(e.label());
        emit editApplied(statusText_);
    } else {
        statusText_ = QString::fromStdString(st.error().message);
        emit editRefused(QString::fromStdString(st.error().code), statusText_);
    }
    updateAccessibleText();
}

void LayeredRollWidget::submitEdit(const NoteEdit& edit) {
    GestureResult r;
    r.kind = GestureResult::Kind::Edit;
    r.edit = edit;
    handle(r);
}

void LayeredRollWidget::setLayerOrder(const LayerOrder& order) {
    order_ = order;
    refreshLanes();
    refreshDrumRows();
    refreshRollAccessibility(*this, a11y_, true);  // MG-530: visibility changes the items
    update();
}

void LayeredRollWidget::setViewport(const Viewport& vp) {
    Viewport next = vp;
    next.rows = vp_.rows;  // MG-1503: only refreshDrumRows decides which rows are shown
    vp_ = std::move(next);
    vp_.width = width();
    vp_.height = height();
    vp_.clampScroll();
    updateAccessibleText();
    emit viewportChanged();
}

void LayeredRollWidget::setTheme(const RenderTheme& theme) {
    theme_ = theme;
    update();
}

void LayeredRollWidget::setLayerModel(const TrackLayerModel& model, bool keepDrag) {
    order_ = model.renderOrder();
    refreshLanes();
    refreshDrumRows(keepDrag);  // here and not in setScene, whose order shows every track until this call
    refreshRollAccessibility(*this, a11y_, true);  // MG-530
    update();
}

// MG-428 playhead -------------------------------------------------------------------------------------------------------

void LayeredRollWidget::followPlayhead() {
    Viewport v = vp_;
    if (!follow_.onUpdate(v, playhead_, gesture_.pressed())) return;
    followScrolling_ = true;  // view state only
    setViewport(v);
    followScrolling_ = false;
}

void LayeredRollWidget::setPlayhead(const PlayheadView& p) {
    const bool changed = !(p == playhead_);
    playhead_ = p;
    followPlayhead();
    if (changed) updateAccessibleText();
}

QString LayeredRollWidget::playheadText() const {
    static const mg::TimeMap defaultMap(480);
    return QString::fromStdString(mg::roll::playheadText(playhead_, timeMap_ ? *timeMap_ : defaultMap));
}

void LayeredRollWidget::setPlaybackStatus(const QString& text) {
    playbackStatus_ = text;
    statusText_ = text;
    updateAccessibleText();
}

void LayeredRollWidget::manualHorizontalNavigation() {
    const bool wasSuspended = follow_.suspended();
    follow_.onManualHorizontalNavigation(playhead_.playing);
    if (follow_.suspended() != wasSuspended) {
        statusText_ = QString::fromStdString(follow_.text());
        updateAccessibleText();
    }
}

void LayeredRollWidget::requestSeek(Tick tick) {
    follow_.onSeek();
    emit seekRequested(std::clamp<Tick>(tick, 0, kMaxTick));
}

void LayeredRollWidget::mouseDoubleClickEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton && e->modifiers().testFlag(Qt::ShiftModifier)) {
        const QPoint at = floorPoint(e->position());
        Tick t = std::max<Tick>(0, vp_.firstTickAtX(at.x()));  // the first tick of the clicked pixel
        if (snap_.enabled && timeMap_) t = snapTick(t, snap_.division, *timeMap_);
        requestSeek(t);
        e->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(e);
}

// MG-427 proposal preview --------------------------------------------------------------------------------------------

std::uint64_t LayeredRollWidget::sceneFingerprint() const {
    const auto& song = wholeScene_ ? wholeScene_ : scene_;  // MG-1562: isolated bars are still the same song
    if (!sceneFingerprint_) sceneFingerprint_ = song ? mg::roll::sceneFingerprint(*song, timeMap_) : 0;
    return *sceneFingerprint_;
}

bool LayeredRollWidget::setProposalPreview(const ProposalDiff& diff, const QStringList& lines) {
    if (!scene_ || diff.baseFingerprint != sceneFingerprint()) {
        proposal_.reset();
        proposalLines_.clear();
        proposalNotice_ = tr("Proposal preview not shown: it was made for a different version of the song.");
        updateAccessibleText();
        return false;
    }
    proposal_ = diff;
    proposalLines_ = lines;
    proposalNotice_.clear();
    statusText_ = QString::fromStdString(proposalSummary(diff));
    updateAccessibleText();
    return true;
}

void LayeredRollWidget::clearProposalPreview() {
    proposal_.reset();
    proposalLines_.clear();
    proposalNotice_.clear();
    updateAccessibleText();
}

// MG-426 drum lanes ------------------------------------------------------------------------------------------------

LanePresentation LayeredRollWidget::lanePresentation() const {
    if (!scene_) {
        LanePresentation p;
        p.trackId = order_.active;
        return p;
    }
    return mg::roll::lanePresentation(*scene_, order_.active, pitchView_);
}

void LayeredRollWidget::refreshLanes() {
    const LanePresentation p = lanePresentation();
    if (p == lanes_) return;
    lanes_ = p;
    updateAccessibleText();
    emit lanePresentationChanged();
}

void LayeredRollWidget::setPitchView(bool on) {
    if (pitchView_ == on) return;
    pitchView_ = on;
    refreshLanes();
    refreshDrumRows();
    update();
}

QString LayeredRollWidget::modeText() const {
    QString t = modeText_;
    const LanePresentation p = lanePresentation();
    if (!p.modeText.empty()) t += QLatin1Char(' ') + QString::fromStdString(p.modeText) + QLatin1Char('.');
    if (!p.noticeText.empty()) t += QLatin1Char(' ') + QString::fromStdString(p.noticeText) + QLatin1Char('.');
    if (!vp_.rows.empty()) t += QLatin1Char(' ') + tr("Only used drum rows are shown.");
    return t;
}

// MG-1503 folded drum view -------------------------------------------------------------------------------------------

void LayeredRollWidget::refreshDrumRows(bool keepDrag) {
    std::vector<int> rows;
    if (drumFold_ && scene_ && lanePresentation().kind == LaneMode::DrumLanes)
        rows = usedDrumRows(wholeScene_ ? *wholeScene_ : *scene_, order_, addedDrumRows_);
    if (rows == vp_.rows) {
        if (keepDrag) return;  // MG-2432: the gesture holds these rows already
        if (gesture_.setShownRows(scene_.get(), rows)) emit selectionChanged();
        return;
    }
    if (keepDrag) cancelGesture();  // MG-2432: other rows move the notes under the pointer
    if (vp_.rows.empty()) unfolded_ = vp_;
    Viewport v = vp_;
    if (rows.empty() && unfolded_) {
        v.rowHeight = unfolded_->rowHeight;
        v.scrollY = unfolded_->scrollY;
    } else if (vp_.rows.empty()) {
        v.scrollY = 0;
    }
    vp_.rows = std::move(rows);
    const bool dropped = gesture_.setShownRows(scene_.get(), vp_.rows);  // hidden notes do not stay selected
    setViewport(v);
    if (dropped) emit selectionChanged();
}

Viewport LayeredRollWidget::unfoldedViewport() const {
    Viewport v = vp_;
    if (v.rows.empty() || !unfolded_) return v;
    v.rows.clear();
    v.rowHeight = unfolded_->rowHeight;
    v.scrollY = unfolded_->scrollY;
    return v;
}

void LayeredRollWidget::restoreUnfoldedViewport(const Viewport& vp) {
    if (vp_.rows.empty()) {
        setViewport(vp);
        return;
    }
    unfolded_ = vp;
    Viewport v = vp_;
    v.zoom = vp.zoom;
    v.scrollX = vp.scrollX;
    setViewport(v);
}

void LayeredRollWidget::setDrumFold(bool on) {
    if (on == drumFold_) return;
    drumFold_ = on;
    if (!on) addedDrumRows_.clear();
    refreshDrumRows();
    if (!on)
        statusText_ = tr("All rows are shown.");
    else if (!vp_.rows.empty())
        statusText_ = tr("Only used drum rows are shown.");
    else if (lanePresentation().kind == LaneMode::DrumLanes)
        statusText_ = tr("There are no drum notes yet; all rows stay.");
    else
        statusText_ = tr("Only used drum rows will be shown when a drum track is active.");
    updateAccessibleText();
    emit drumFoldChanged();
}

void LayeredRollWidget::showDrumRow(int pitch) {
    if (pitch < kMinPitch || pitch > kMaxPitch) return;
    setDrumFold(true);
    if (std::find(addedDrumRows_.begin(), addedDrumRows_.end(), pitch) == addedDrumRows_.end()) addedDrumRows_.push_back(pitch);
    refreshDrumRows();
    if (!vp_.rows.empty()) {
        Viewport v = vp_;
        const std::int64_t y = v.yOfPitch(pitch);
        if (y < 0) v.scrollY += y;
        else if (y + v.rowHeight > v.height) v.scrollY += y + v.rowHeight - v.height;
        setViewport(v);
        statusText_ = tr("Row %1 is shown.").arg(QString::fromStdString(std::to_string(pitch) + " " + laneLabel(pitch)));
    }
    updateAccessibleText();
}

void LayeredRollWidget::setTrackPalette(const TrackPalette& palette, Theme theme, const TrackLayerModel* layers) {
    tokenTheme_ = makeRenderTheme(palette, theme, layers);
    theme_ = systemContrast_ ? withSystemContrast(tokenTheme_, *systemContrast_) : tokenTheme_;
    update();
}

void LayeredRollWidget::setSystemContrast(const std::optional<SystemContrastPairs>& pairs) {
    if (pairs == systemContrast_) return;
    systemContrast_ = pairs;
    if (tokenTheme_.trackColor) theme_ = systemContrast_ ? withSystemContrast(tokenTheme_, *systemContrast_) : tokenTheme_;
    update();
}

DrawList LayeredRollWidget::currentDrawList() const {
    if (!scene_) {
        static const Scene empty = Scene::build(Composition{}).value();
        return buildDrawList(empty, {}, vp_, theme_, timeMap_);
    }
    // MG-426: outside pitch view, labels of notes on percussion-channel tracks end with the GM drum name.
    RenderTheme theme = theme_;
    if (!pitchView_ && theme_.noteLabel) {
        const Scene* sc = scene_.get();
        auto base = theme_.noteLabel;
        theme.noteLabel = [sc, base](const NoteItem& n, bool active) {
            std::string label = base(n, active);
            const TrackItems* t = sc->track(n.trackId);
            if (t && isPercussionChannel(t->channel)) label += " " + laneLabel(n.pitch);
            return label;
        };
    }
    // MG-1567: a text mark before the label of a note written by a model ("AI") or by an unknown author ("?").
    if (theme.noteLabel && authorship_.known) {
        auto base = theme.noteLabel;
        const auto* who = &authorship_;
        theme.noteLabel = [who, base](const NoteItem& n, bool active) {
            std::string label = base(n, active);
            const std::string_view mark = mg::roll::authorMark(who->of(n.noteId));
            if (!mark.empty()) label = std::string(mark) + (label.empty() ? "" : " ") + label;
            return label;
        };
    }
    // MG-4341: the word "private" before the label of a note in a private part; a song without marks draws as before.
    const PrivateMarks marks = song_ ? privateMarksOf(*song_) : PrivateMarks{};
    if (theme.noteLabel && marks.any()) {
        auto base = theme.noteLabel;
        theme.noteLabel = [&marks, base](const NoteItem& n, bool active) {
            std::string label = base(n, active);
            return isPrivatePlace(marks, n.trackId, n.start, n.end()) ? "private" + (label.empty() ? label : " " + label) : label;
        };
    }
    DrawList dl = buildDrawListCached(gridCache_, *scene_, order_, vp_, theme, timeMap_, gesture_.selectedIds());  // MG-430
    // MG-413: transient drag preview (dashed outlines in the Overlay layer); never written to the song.
    const std::vector<PixelRect> preview = previewRects(*scene_, vp_, gesture_.preview());
    if (!preview.empty()) {
        DrawBatch b;
        b.layer = DrawLayer::Overlay;
        b.kind = CmdKind::Rects;
        dl.styles.push_back({{0, 0, 0, 0}, theme_.selection, FillPattern::Solid, Outline::Dashed});
        b.style = std::uint32_t(dl.styles.size() - 1);
        for (const auto& r : preview) {
            if (r.x >= dl.width || r.y >= dl.height || r.x + r.w <= 0 || r.y + r.h <= 0) continue;
            const std::int64_t x0 = std::max<std::int64_t>(r.x, -kClipGuardPx), y0 = std::max<std::int64_t>(r.y, -kClipGuardPx);
            const std::int64_t x1 = std::min<std::int64_t>(r.x + r.w, dl.width + kClipGuardPx);
            const std::int64_t y1 = std::min<std::int64_t>(r.y + r.h, dl.height + kClipGuardPx);
            b.rects.push_back({std::int32_t(x0), std::int32_t(y0), std::int32_t(x1 - x0), std::int32_t(y1 - y0), 0});
        }
        if (!b.rects.empty()) {
            // Overlay goes before the Label batches so labels stay readable.
            auto it = std::find_if(dl.batches.begin(), dl.batches.end(), [](const DrawBatch& x) { return x.layer == DrawLayer::Label; });
            dl.batches.insert(it, std::move(b));
        }
    }
    // MG-415: outline the candidate highlighted in the overlap list.
    if (gesture_.picking()) {
        if (const NoteItem* n = scene_->findNote(gesture_.pickList()[gesture_.pickIndex()].noteId)) {
            const PixelRect r = vp_.noteRect(*n);
            DrawBatch b;
            b.layer = DrawLayer::Overlay;
            b.kind = CmdKind::Rects;
            dl.styles.push_back({{0, 0, 0, 0}, theme_.selection, FillPattern::Solid, Outline::Thick});
            b.style = std::uint32_t(dl.styles.size() - 1);
            if (r.x < dl.width && r.y < dl.height && r.x + r.w > 0 && r.y + r.h > 0)
                b.rects.push_back({std::int32_t(std::max<std::int64_t>(r.x, -kClipGuardPx)), std::int32_t(r.y),
                                   std::int32_t(std::min<std::int64_t>(r.x + r.w, dl.width + kClipGuardPx) - std::max<std::int64_t>(r.x, -kClipGuardPx)),
                                   std::int32_t(r.h), n->noteId});
            if (!b.rects.empty()) {
                auto it = std::find_if(dl.batches.begin(), dl.batches.end(), [](const DrawBatch& x) { return x.layer == DrawLayer::Label; });
                dl.batches.insert(it, std::move(b));
            }
        }
    }
    // MG-417: division lines between beat lines (snapping on) and the read-only quantize preview outlines.
    if (snap_.enabled && timeMap_) {
        const DivisionLines dv = divisionLines(vp_, *timeMap_, snap_.division);
        if (!dv.sub.empty()) {
            DrawBatch g;
            g.layer = DrawLayer::Grid;
            g.kind = CmdKind::Lines;
            dl.styles.push_back({theme_.gridBeat, theme_.gridBeat, FillPattern::Solid, Outline::Dashed});
            g.style = std::uint32_t(dl.styles.size() - 1);
            for (std::int64_t x : dv.sub) g.lines.push_back({std::int32_t(x), 0, std::int32_t(x), std::int32_t(dl.height)});
            // After the last Grid batch so bar and beat lines keep their order.
            auto it = std::find_if(dl.batches.begin(), dl.batches.end(),
                                   [](const DrawBatch& x) { return x.layer != DrawLayer::Background && x.layer != DrawLayer::Grid; });
            dl.batches.insert(it, std::move(g));
        }
    }
    if (!quantizePreview_.empty()) {
        DrawBatch q;
        q.layer = DrawLayer::Overlay;
        q.kind = CmdKind::Rects;
        dl.styles.push_back({{0, 0, 0, 0}, theme_.selection, FillPattern::Solid, Outline::Dashed});
        q.style = std::uint32_t(dl.styles.size() - 1);
        for (const QuantizeChange& c : quantizePreview_) {
            const NoteItem* n = scene_->findNote(c.noteId);
            if (!n) continue;
            NoteItem moved = *n;
            moved.start = c.newStart;
            moved.duration = c.newDuration;
            const PixelRect r = vp_.noteRect(moved);
            if (r.x >= dl.width || r.y >= dl.height || r.x + r.w <= 0 || r.y + r.h <= 0) continue;
            const std::int64_t x0 = std::max<std::int64_t>(r.x, -kClipGuardPx);
            const std::int64_t x1 = std::min<std::int64_t>(r.x + r.w, dl.width + kClipGuardPx);
            q.rects.push_back({std::int32_t(x0), std::int32_t(r.y), std::int32_t(x1 - x0), std::int32_t(r.h), c.noteId});
        }
        if (!q.rects.empty()) {
            auto it = std::find_if(dl.batches.begin(), dl.batches.end(), [](const DrawBatch& x) { return x.layer == DrawLayer::Label; });
            dl.batches.insert(it, std::move(q));
        }
    }
    // MG-420: the note being drawn (dashed preview; nothing is written until release).
    if (gesture_.drawing() && gesture_.drawPreview().active) {
        const DrawPreview& d = gesture_.drawPreview();
        NoteItem n;
        n.trackId = d.trackId;
        n.start = d.start;
        n.duration = d.duration;
        n.pitch = d.pitch;
        const PixelRect rc = vp_.noteRect(n);
        DrawBatch b;
        b.layer = DrawLayer::Overlay;
        b.kind = CmdKind::Rects;
        dl.styles.push_back({theme_.selection, theme_.selection, FillPattern::Diagonal, Outline::Dashed});
        b.style = std::uint32_t(dl.styles.size() - 1);
        const std::int64_t x0 = std::max<std::int64_t>(rc.x, -kClipGuardPx);
        const std::int64_t x1 = std::min<std::int64_t>(rc.x + rc.w, dl.width + kClipGuardPx);
        if (x1 > x0 && rc.y < dl.height && rc.y + rc.h > 0) {
            b.rects.push_back({std::int32_t(x0), std::int32_t(rc.y), std::int32_t(x1 - x0), std::int32_t(rc.h), 0});
            auto it = std::find_if(dl.batches.begin(), dl.batches.end(), [](const DrawBatch& x) { return x.layer == DrawLayer::Label; });
            dl.batches.insert(it, std::move(b));
        }
    }
    // MG-1560: the time range (dashed, over the full height).
    if (const TickRange range = gesture_.timeRange(); !range.empty() && !gesture_.marqueeActive()) {
        const std::int64_t x0 = std::max<std::int64_t>(vp_.xOfTick(range.begin), -kClipGuardPx);
        const std::int64_t x1 = std::min<std::int64_t>(vp_.xOfTick(range.end), dl.width + kClipGuardPx);
        if (x1 > x0 && x0 < dl.width && x1 > 0) {
            DrawBatch b;
            b.layer = DrawLayer::Overlay;
            b.kind = CmdKind::Rects;
            dl.styles.push_back({{0, 0, 0, 0}, theme_.selection, FillPattern::Solid, Outline::Dashed});
            b.style = std::uint32_t(dl.styles.size() - 1);
            b.rects.push_back({std::int32_t(x0), 0, std::int32_t(x1 - x0), std::int32_t(dl.height), 0});
            auto it = std::find_if(dl.batches.begin(), dl.batches.end(), [](const DrawBatch& x) { return x.layer == DrawLayer::Label; });
            dl.batches.insert(it, std::move(b));
        }
    }
    // MG-419: lasso rectangle (dashed; a time range spans the full height) and the always-visible selection count.
    if (gesture_.marqueeActive()) {
        PixelRect rc = gesture_.marqueeRect();
        if (gesture_.marqueeIsRange()) rc = {rc.x, 0, rc.w, dl.height};
        DrawBatch m;
        m.layer = DrawLayer::Overlay;
        m.kind = CmdKind::Rects;
        dl.styles.push_back({{0, 0, 0, 0}, theme_.selection, FillPattern::Solid, Outline::Dashed});
        m.style = std::uint32_t(dl.styles.size() - 1);
        const std::int64_t x0 = std::max<std::int64_t>(rc.x, -kClipGuardPx), y0 = std::max<std::int64_t>(rc.y, -kClipGuardPx);
        const std::int64_t x1 = std::min<std::int64_t>(rc.x + rc.w, dl.width + kClipGuardPx);
        const std::int64_t y1 = std::min<std::int64_t>(rc.y + rc.h, dl.height + kClipGuardPx);
        if (x1 > x0 && y1 > y0) {
            m.rects.push_back({std::int32_t(x0), std::int32_t(y0), std::int32_t(x1 - x0), std::int32_t(y1 - y0), 0});
            auto it = std::find_if(dl.batches.begin(), dl.batches.end(), [](const DrawBatch& x) { return x.layer == DrawLayer::Label; });
            dl.batches.insert(it, std::move(m));
        }
    }
    {
        const std::string text = selectionSummary(gesture_.selection()).text;
        const std::int32_t y = std::max(0, dl.height - 16);
        DrawBatch bg;
        bg.layer = DrawLayer::Label;
        bg.kind = CmdKind::Rects;
        dl.styles.push_back({theme_.background, theme_.text, FillPattern::Solid, Outline::None});
        bg.style = std::uint32_t(dl.styles.size() - 1);
        bg.rects.push_back({0, y, std::int32_t(std::min<std::size_t>(std::size_t(dl.width), 8 + 7 * text.size())), 16, 0});
        dl.batches.push_back(std::move(bg));
        DrawBatch tx;
        tx.layer = DrawLayer::Label;
        tx.kind = CmdKind::Texts;
        dl.styles.push_back({theme_.text, theme_.text, FillPattern::Solid, Outline::None});
        tx.style = std::uint32_t(dl.styles.size() - 1);
        tx.texts.push_back({4, y + 2, text});
        dl.batches.push_back(std::move(tx));
    }
    // MG-414: in multi-track mode the scope is always visible as a banner (text, not colour only).
    if (gesture_.scope().mode == EditMode::MultiTrack && !scopeText_.isEmpty()) {
        DrawBatch t;
        t.layer = DrawLayer::Label;
        t.kind = CmdKind::Texts;
        dl.styles.push_back({theme_.text, theme_.text, FillPattern::Solid, Outline::None});
        t.style = std::uint32_t(dl.styles.size() - 1);
        t.texts.push_back({4, 2, scopeText_.toStdString()});
        dl.batches.push_back(std::move(t));
    }
    // MG-1562: what is isolated, in words, under the MG-414 banner's line.
    if (isolated()) {
        DrawBatch t;
        t.layer = DrawLayer::Label;
        t.kind = CmdKind::Texts;
        dl.styles.push_back({theme_.text, theme_.text, FillPattern::Solid, Outline::None});
        t.style = std::uint32_t(dl.styles.size() - 1);
        t.texts.push_back({4, 16, isolationText_.toStdString()});
        dl.batches.push_back(std::move(t));
    }
    // MG-425: scale and chord guides under the notes (read-only; nothing when both are off).
    if (guides_.any() && song_) dl = withGuides(dl, guideLayer(harmonyRegions(*song_), guides_, vp_, theme_));
    // MG-427: read-only proposal overlay above the notes (Overlay/Label layers; never hit targets).
    if (proposal_) appendProposalOverlay(dl, *proposal_, order_, vp_, theme_);
    // MG-428: loop band (grid layer) and playhead line (overlay layer); display only.
    // MG-1558 FR-004: with the system's high-contrast colours on, the play cursor uses the system highlight.
    if (systemContrast_) {
        RenderTheme cursor = theme_;
        cursor.text = cursor.selection;
        appendPlayheadOverlay(dl, playhead_, vp_, cursor);
    } else {
        appendPlayheadOverlay(dl, playhead_, vp_, theme_);
    }
    return dl;
}

void LayeredRollWidget::setGuideSettings(const GuideSettings& s) {
    guides_ = s;
    updateAccessibleText();
}

QString LayeredRollWidget::guideText() const {
    if (!song_) return guides_.any() ? tr("Guides: no song.") : tr("Guides off.");
    Tick at = std::max<Tick>(0, vp_.tickAtX(0));
    if (scene_ && gesture_.cursor())
        if (const NoteItem* n = scene_->findNote(gesture_.cursor())) at = n->start;
    return QString::fromStdString(describeGuides(harmonyRegions(*song_), guides_, at));
}

void LayeredRollWidget::setEditScope(const EditScope& scope, bool keepDrag) {
    const std::vector<StableId> before = gesture_.selectedIds();
    if (!keepDrag) {  // MG-2432: kept only when it is the scope the drag began in
        cancelGesture();  // MG-421: a scope change ends a drag (pre-press selection restored, selectionChanged emitted)
        gesture_.setScope(scope);
    }
    syncPickList();
    // MG-4127: notes outside the new scope were dropped; say so, so the shared selection and the inspector follow.
    const bool dropped = gesture_.selectedIds() != before;
    if (scope.empty()) {
        const QString why = scope.excluded.empty() ? QStringLiteral("no_active") : QString::fromStdString(scope.excluded.front().reason);
        modeText_ = tr("Nothing can be edited (%1).").arg(why);
    } else if (scope.mode == EditMode::Focus) {
        modeText_ = tr("Focus mode: editing track %1 only; other tracks are context.").arg(scope.tracks.front());
    } else {
        QStringList ids;
        for (StableId t : scope.tracks) ids << QString::number(t);
        modeText_ = tr("Multi-track mode: editing tracks %1.").arg(ids.join(QStringLiteral(", ")));
    }
    scopeModeText_ = modeText_;
    if (gesture_.tool() == RollTool::Draw)
        modeText_ += QLatin1Char(' ') + tr("Draw tool: click to add a note to track %1.").arg(gesture_.activeTrack());
    updateAccessibleText();
    if (dropped) {
        statusText_ = selectionText();
        emit selectionChanged();
    }
}

void LayeredRollWidget::setScopeDescription(const QString& text) {
    scopeText_ = text;
    updateAccessibleText();
}

void LayeredRollWidget::setIsolation(const QString& text) {
    if (text == isolationText_) return;
    isolationText_ = text;
    statusText_ = text.isEmpty() ? tr("Isolation ended; everything is shown as before.") : text;
    updateAccessibleText();
    emit isolationChanged();
}

void LayeredRollWidget::showRefusal(const mg::Error& e) {
    statusText_ = QString::fromStdString(e.message);
    emit editRefused(QString::fromStdString(e.code), statusText_);
    updateAccessibleText();
}

void LayeredRollWidget::showStatus(const QString& text) {
    statusText_ = text;
    updateAccessibleText();
}

void LayeredRollWidget::reachPlace(Tick at) {
    const TickRange step = stepAround(*song_, snap_, at);
    const auto place = placeAt(*song_, gesture_.activeTrack(), step.begin, step.end);
    if (!place) return showStatus(tr("No active track."));
    listenAt_ = step.begin;
    placeText_ = QString::fromStdString(mg::roll::placeText(*song_, *place));
    if (const std::int64_t x = vp_.xOfTick(step.begin); x < 0 || x >= vp_.width) panView(x - vp_.width / 4, 0);
    emit placeReached(*place);
}

void LayeredRollWidget::stepListening(int direction) {
    if (!song_ || !scene_) return showStatus(tr("No song is open."));
    const NoteItem* cursor = gesture_.cursor() ? scene_->findNote(gesture_.cursor()) : nullptr;
    const bool cursorMoved = cursor && cursor->noteId != listenCursor_;
    Tick to = 0;
    if (cursorMoved) {
        to = cursor->start;  // the person chose another note since: go on from there
    } else if (!listenAt_ || *listenAt_ >= songEndTick(*song_)) {
        to = std::clamp<Tick>(vp_.tickAtX(0), 0, std::max<Tick>(0, songEndTick(*song_) - 1));
    } else if (const auto next = listenStep(*song_, snap_, *listenAt_, direction)) {
        to = *next;
    } else {
        return showStatus(direction > 0 ? tr("Already at the end of the song.") : tr("Already at the start of the song."));
    }
    const auto place = placeAt(*song_, gesture_.activeTrack(), to, to + 1);
    if (!place) return showStatus(tr("No active track."));
    reachPlace(to);
    // The first editable note that starts in this step takes the note cursor, so the note keys go on from here.
    const TickRange step = stepAround(*song_, snap_, to);
    if (const TrackItems* track = scene_->track(gesture_.activeTrack()))
        for (const NoteItem& n : track->items)
            if (n.start >= step.begin && n.start < step.end && !n.locked) {
                handle(gesture_.focusNote(*scene_, n.noteId));
                break;
            }
    listenCursor_ = gesture_.cursor();
    showStatus(placeText_);
}

void LayeredRollWidget::moveNoteCursor(CursorStep step, bool extend) {
    const bool leftStop = !lockedStopText().isEmpty();
    handle(gesture_.stepCursor(*scene_, step, extend));
    if (leftStop) statusText_ = selectionText();  // MG-1564: also when the selection stays, as in extending back over it
    const NoteItem* n = song_ && gesture_.cursor() ? scene_->findNote(gesture_.cursor()) : nullptr;
    if (n && n->trackId == gesture_.activeTrack()) {
        reachPlace(n->start);
        listenCursor_ = n->noteId;
    }
    if (const QString stop = lockedStopText(); !stop.isEmpty()) statusText_ = stop;  // MG-1564
    updateAccessibleText();  // otherwise the status line keeps the selection count
}

QString LayeredRollWidget::lockedStopText() const {
    const NoteItem* n = scene_ && gesture_.cursor() ? scene_->findNote(gesture_.cursor()) : nullptr;
    if (!n || !n->locked) return {};
    const NoteWording w = noteWording(*scene_, song_, n->trackId, timeMap_, pitchView_);
    return tr("%1 (locked, read only)").arg(QString::fromStdString(describeNote(*n, w, NoteStates{})));
}

void LayeredRollWidget::setWideScope(bool on) {
    if (on == wideScope_) return;
    wideScope_ = on;
    showStatus(on ? tr("All visible tracks can be edited for a moment.") : tr("The edit scope is as before."));
    emit wideScopeChanged();
}

void LayeredRollWidget::forgetSong() {
    stopHearing();
    pasteMode_ = PasteMode::Merge;  // MG-3777 FR-011
    if (!findings_.empty()) setVoiceFindings({});  // MG-1564: they name places of the last song
    const bool dropped = gesture_.forgetSong();
    zoomHistory_.clear();
    selectionHistory_.clear();
    addedDrumRows_.clear();
    refreshDrumRows();
    updateAccessibleText();
    if (dropped) emit selectionChanged();
    update();
}

void LayeredRollWidget::setNoteAuthorship(mg::roll::NoteAuthorship authorship) {
    if (authorshipSet_ && authorship == authorship_) return;
    authorship_ = std::move(authorship);
    authorshipSet_ = true;
    QString tip = authorshipText();
    if (authorship_.known) tip += tr("\nNote marks: AI = written by a model, ? = author unknown, no mark = written by a person.");
    setToolTip(tip);
    updateAccessibleText();
    update();
}

QString LayeredRollWidget::authorshipText() const {
    if (!authorshipSet_) return {};
    static const mg::Composition none;
    return QString::fromStdString(mg::roll::trackAuthorshipText(authorship_, song_ ? *song_ : none, order_.active));
}

void LayeredRollWidget::updateAccessibleText() {
    QString d = tr("Shows the notes of all visible tracks; the active track is drawn in front. ") + modeText();
    if (!scopeText_.isEmpty()) d += QLatin1Char(' ') + scopeText_;
    if (isolated()) d += QLatin1Char(' ') + isolationText_;  // MG-1562
    d += QLatin1Char(' ') + gridText() + QLatin1Char('.');
    d += QLatin1Char(' ') + zoomText() + QLatin1Char('.');
    d += QLatin1Char(' ') + selectionText() + QLatin1Char('.');
    if (const QString stop = lockedStopText(); !stop.isEmpty()) d += QLatin1Char(' ') + tr("Note cursor: %1.").arg(stop);  // MG-1564
    if (!gesture_.timeRange().empty()) d += QLatin1Char(' ') + timeRangeText() + QLatin1Char('.');  // MG-1560
    if (!quantizeText_.isEmpty()) d += QLatin1Char(' ') + quantizeText_;
    if (authorshipSet_) d += QLatin1Char(' ') + authorshipText() + QLatin1Char('.');  // MG-1567
    d += QLatin1Char(' ') + guideText();  // MG-425
    d += QLatin1Char(' ') + tr("Rendering: %1.").arg(renderPathText());  // MG-429
    if (glSurface_) glSurface_->update();
    if (!placeText_.isEmpty()) d += QLatin1Char(' ') + placeText_;  // MG-2218
    // MG-428: playhead, follow state and transport refusals.
    if (playhead_.visible || playhead_.stale) d += QLatin1Char(' ') + playheadText() + QLatin1Char('.');
    d += QLatin1Char(' ') + QString::fromStdString(follow_.text()) + QLatin1Char('.');
    if (!playbackStatus_.isEmpty()) d += QLatin1Char(' ') + playbackStatus_;
    // MG-427: proposal preview summary and change lines (or the stale notice).
    if (proposal_) {
        d += QLatin1Char(' ') + QString::fromStdString(proposalSummary(*proposal_)) + QStringLiteral(" (preview only). ");
        d += proposalLines_.join(QStringLiteral("; "));
    } else if (!proposalNotice_.isEmpty()) {
        d += QLatin1Char(' ') + proposalNotice_;
    }
    // MG-422: clipboard contents and paste mapping.
    if (!clipboard_.empty())
        d += QLatin1Char(' ') + tr("Clipboard: %1; paste %2.").arg(QString::fromStdString(clipboard_.describe()),
                                                                     QString::fromStdString(mapping_.describe()));
    d += QLatin1Char(' ') + tr("Paste mode: %1.").arg(QString::fromLatin1(pasteModeName(pasteMode_).data(), int(pasteModeName(pasteMode_).size())));  // MG-3777
    // MG-421: the drag in progress (operation, note count, signed amounts, constrained axis).
    if (gesture_.dragging()) d += QLatin1Char(' ') + QString::fromStdString(describePreview(gesture_.preview())) + QLatin1Char('.');
    setAccessibleDescription(d);
    refreshRollAccessibility(*this, a11y_, true);  // MG-530: items, summary and events
    update();
}

// MG-530 ------------------------------------------------------------------------------------------------------------

RollAccessState& LayeredRollWidget::accessState() const {
    if (a11y_.dirty) refreshRollAccessibility(const_cast<LayeredRollWidget&>(*this), a11y_, false);
    return a11y_;
}

bool LayeredRollWidget::refuseGestureForTrackChange(const mg::Composition* song, StableId next) {
    if (!gesture_.pressed() || next == order_.active) return false;
    auto words = [&](StableId id) {
        if (song)
            for (std::size_t i = 0; i < song->tracks.size(); ++i)
                if (song->tracks[i].id == id)
                    return tr("track %1 %2").arg(i + 1).arg(QString::fromStdString(song->tracks[i].name)).trimmed();
        return tr("a track that was removed");
    };
    const QString message = tr("The active track changed from %1 to %2 while the mouse button was held. The drag was given up and "
                               "nothing was changed.").arg(words(order_.active), words(next));
    cancelGesture();
    statusText_ = message;
    updateAccessibleText();
    emit editRefused(QStringLiteral("pianoroll.active_track_changed"), message);
    return true;
}

void LayeredRollWidget::switchActiveTrack(int step) {
    if (!scene_) return;
    const StableId next = nextEditableLayer(*scene_, order_, order_.active, step);
    if (next == 0) {
        statusText_ = tr("No visible, editable track to switch to.");
        updateAccessibleText();
        return;
    }
    activateTrack(next);
}

void LayeredRollWidget::activateTrack(StableId next) {
    const QString refused = refuseGestureForTrackChange(song_, next) ? statusText_ + QLatin1Char(' ') : QString();  // MG-2161
    order_.active = next;
    setDrawTrack(next);
    if (gesture_.scope().mode == EditMode::Focus) {
        if (song_) {
            setEditScope(focusScope(*song_, order_));
        } else {
            EditScope s;
            const TrackItems* t = scene_->track(next);
            if (t && !t->trackLocked) s.tracks = {next};
            setEditScope(s);
        }
    }
    refreshLanes();
    refreshDrumRows();
    const NoteWording w = noteWording(*scene_, song_, next, timeMap_, pitchView_);
    QString words = tr("track %1").arg(w.trackNumber);
    if (!w.trackName.empty()) words += QLatin1Char(' ') + QString::fromStdString(w.trackName);
    statusText_ = refused + tr("Active track: %1.").arg(words);
    if (gesture_.scope().empty()) statusText_ += QLatin1Char(' ') + modeText();
    updateAccessibleText();
    emit activeTrackChanged(next);
}

void LayeredRollWidget::syncPickList() {
    if (!pickList_) return;
    if (!gesture_.picking()) {
        if (!pickList_->isHidden()) {
            const bool hadFocus = pickList_->hasFocus();
            pickList_->hide();
            if (hadFocus) setFocus(Qt::OtherFocusReason);  // focus returns to the roll
        }
        return;
    }
    const auto& picks = gesture_.pickList();
    bool same = pickList_->count() == int(picks.size());
    for (int i = 0; same && i < pickList_->count(); ++i)
        same = pickList_->item(i)->data(Qt::UserRole).toULongLong() == picks[std::size_t(i)].noteId;
    if (!same) {
        pickList_->clear();
        for (const auto& p : picks) {
            auto* item = new QListWidgetItem(QString::fromStdString(p.text), pickList_);
            item->setData(Qt::UserRole, QVariant::fromValue<qulonglong>(p.noteId));
        }
        const int w = std::min(width(), std::max(220, pickList_->sizeHintForColumn(0) + 12));
        const int h = std::min(height(), pickList_->sizeHintForRow(0) * int(picks.size()) + 6);
        const int x = std::clamp(pickAt_.x(), 0, std::max(0, width() - w));
        const int y = std::clamp(pickAt_.y() + 8, 0, std::max(0, height() - h));
        pickList_->setGeometry(x, y, w, h);
    }
    pickList_->setCurrentRow(int(gesture_.pickIndex()));
    if (pickList_->isHidden()) {
        pickList_->show();
        pickList_->raise();
    }
    pickList_->setFocus(Qt::OtherFocusReason);
    update();
}

bool LayeredRollWidget::eventFilter(QObject* watched, QEvent* event) {
    if (watched == findingsList_ && event->type() == QEvent::KeyPress) {  // MG-1565
        const int key = static_cast<QKeyEvent*>(event)->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            selectFinding(findingsList_->currentRow());
            return true;
        }
        if (key == Qt::Key_Escape) {
            setFocus(Qt::OtherFocusReason);
            return true;
        }
    }
    if (watched == reasons_ && event->type() == QEvent::KeyPress) {  // MG-1566: the same two keys as in the roll
        const int key = static_cast<QKeyEvent*>(event)->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Escape) {
            setFocus(Qt::OtherFocusReason);
            if (key == Qt::Key_Escape) emit quantizeCancelRequested();
            else emit quantizeApplyRequested();
            return true;
        }
    }
    if (watched == pickList_ && event->type() == QEvent::KeyPress && scene_) {
        auto* k = static_cast<QKeyEvent*>(event);
        switch (k->key()) {
            case Qt::Key_Down:
            case Qt::Key_Tab: gesture_.cyclePick(1); break;
            case Qt::Key_Up:
            case Qt::Key_Backtab: gesture_.cyclePick(-1); break;
            case Qt::Key_Home: gesture_.pickFirst(); break;
            case Qt::Key_End: gesture_.pickLast(); break;
            case Qt::Key_Return:
            case Qt::Key_Enter: handle(gesture_.acceptPick(*scene_)); return true;
            case Qt::Key_Escape: gesture_.cancelPick(); syncPickList(); return true;
            default: return QWidget::eventFilter(watched, event);
        }
        syncPickList();
        return true;
    }
    return QWidget::eventFilter(watched, event);
}

void LayeredRollWidget::handle(const GestureResult& r) {
    switch (r.kind) {
        case GestureResult::Kind::None: break;
        case GestureResult::Kind::Ambiguous:
            statusText_ = QString::fromStdString(r.message.empty() ? std::string("Several notes overlap here; choose one.") : r.message);
            break;
        case GestureResult::Kind::SelectionChanged:
            statusText_ = selectionText();  // MG-419: the count is always visible
            emit selectionChanged();
            break;
        case GestureResult::Kind::Refused:
            statusText_ = QString::fromStdString(r.message);
            emit editRefused(QString::fromStdString(r.code), statusText_);
            break;
        case GestureResult::Kind::Edit: {
            if (!sink_) {
                statusText_ = tr("Editing is not connected.");
                emit editRefused(QStringLiteral("pianoroll.no_sink"), statusText_);
                break;
            }
            const NoteEdit edit = r.edit;  // the sink may refresh the view (and this gesture) before returning
            const Status st = sink_->submit(edit, gesture_.scope());
            if (st.ok()) {
                statusText_ = QString::fromStdString(edit.label());
                emit editApplied(statusText_);
            } else {
                statusText_ = QString::fromStdString(st.error().message);
                emit editRefused(QString::fromStdString(st.error().code), statusText_);
                if (st.error().code == "pianoroll.scope_unconfirmed")
                    emit scopeConfirmationRequired(statusText_ + QLatin1Char(' ') + scopeText_);
            }
            break;
        }
    }
    if (r.chose) emit selectionChosen();  // MG-4079
    if (!gesture_.pressed()) selectionHistory_.record(gesture_.selection());  // MG-1575
    syncPickList();
    updateAccessibleText();
}

void LayeredRollWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton || !scene_) return;
    setFocus(Qt::MouseFocusReason);
    const QPoint p = floorPoint(e->position());
    pickAt_ = p;
    gesture_.setSnapOverride(e->modifiers().testFlag(Qt::AltModifier));
    gesture_.setSelectModifiers(e->modifiers().testFlag(Qt::ShiftModifier), e->modifiers().testFlag(Qt::AltModifier));
    handle(gesture_.press(*scene_, order_, vp_, p.x(), p.y(), e->modifiers().testFlag(Qt::ControlModifier)));
}

void LayeredRollWidget::mouseMoveEvent(QMouseEvent* e) {
    if (!scene_) return;
    const QPoint p = floorPoint(e->position());
    if (!gesture_.pressed()) {
        if (!e->buttons().testFlag(Qt::LeftButton)) updateHover(p);  // MG-2161: a refusal stays readable until the release
        return;
    }
    gesture_.setSnapOverride(e->modifiers().testFlag(Qt::AltModifier));
    gesture_.setConstrain(e->modifiers().testFlag(Qt::ShiftModifier));  // MG-421: Shift during the drag
    gesture_.move(*scene_, vp_, p.x(), p.y());  // preview only
    if (gesture_.dragging()) {
        statusText_ = QString::fromStdString(describePreview(gesture_.preview()));
        hearDrag();
        updateAccessibleText();
    }
    update();
}

// MG-1560, MG-1566, MG-1575 ------------------------------------------------------------------------------------------

void LayeredRollWidget::hearDrag() {
    const NoteItem* n = hearMoves_ && gesture_.preview().kind == EditKind::Move ? scene_->findNote(gesture_.pressedNote()) : nullptr;
    if (!n) return;
    const int pitch = n->pitch + gesture_.preview().deltaPitch;
    if (pitch == (heardPitch_ < 0 ? n->pitch : heardPitch_)) return;  // only when it reaches another key
    heardPitch_ = pitch;
    audition_.play(pitch, n->velocity);
}

void LayeredRollWidget::stopHearing() {
    audition_.stop();
    heardPitch_ = -1;
}

void LayeredRollWidget::setHearMoves(bool on) {
    hearMoves_ = on;
    stopHearing();
    showStatus(on ? tr("Notes sound while they are dragged to another key.") : tr("Dragged notes are silent."));
}

void LayeredRollWidget::setKeepDragDirection(bool on) {
    gesture_.setFirstAxisLock(on);
    showStatus(on ? tr("A dragged note keeps the direction in which the drag began: only its time or only its pitch changes.")
                  : tr("Dragged notes move freely; Shift limits a drag to time or pitch."));
}

QString LayeredRollWidget::timeRangeText() const {
    const TickRange r = gesture_.timeRange();
    if (r.empty()) return {};
    static const mg::TimeMap defaultMap(480);
    const mg::TimeMap& tm = timeMap_ ? *timeMap_ : defaultMap;
    const auto place = [&](Tick t) {
        const mg::MusicalPosition at = tm.positionAt(std::max<Tick>(0, t));
        QString s = tr("bar %1 beat %2").arg(at.bar + 1).arg(at.beat + 1);
        if (at.tick) s += tr(" plus %1 ticks").arg(at.tick);
        return s;
    };
    return tr("Time range: %1 to %2").arg(place(r.begin), place(r.end));
}

void LayeredRollWidget::extendTimeRange(int steps) {
    if (!scene_) return;
    const GestureResult r = gesture_.extendTimeRange(*scene_, steps);
    handle(r);
    if (r.kind == GestureResult::Kind::Refused) return;
    const std::int64_t x = vp_.xOfTick(gesture_.timeRange().end);
    if (x >= vp_.width || x < 0) panView(x - vp_.width * 3 / 4, 0);  // its end stays in sight
    showStatus(timeRangeText() + QStringLiteral("; ") + selectionText());
}

void LayeredRollWidget::setSelectionVelocity(int velocity) {
    if (velocity < 1 || velocity > 127)
        return showRefusal({"pianoroll.velocity_out_of_range", "A velocity is a whole number from 1 to 127."});
    if (!scene_ || gesture_.selection().empty()) {
        const GestureResult none = gesture_.refuseWithoutSelection();
        return showRefusal({none.code, none.message});
    }
    std::vector<NoteVelocity> values;
    for (const NoteTarget& t : gesture_.selection()) values.push_back({t.noteId, velocity});
    const NoteEdit edit = velocityEdit(*scene_, gesture_.selection(), values, gesture_.scope().token());
    if (edit.targets.empty()) return showStatus(tr("The selected notes already have velocity %1.").arg(velocity));
    submitEdit(edit);
}

void LayeredRollWidget::zoomTo(const Viewport& next) {
    zoomHistory_.record(vp_, next);
    setViewport(next);
}

void LayeredRollWidget::backOneZoomStep() {
    const std::optional<Viewport> v = zoomHistory_.back(vp_);
    if (!v) return showStatus(tr("There is no earlier zoom step."));
    if (v->scrollX != vp_.scrollX || !(v->zoom == vp_.zoom)) manualHorizontalNavigation();
    setViewport(*v);
    showStatus(zoomText());
}

void LayeredRollWidget::selectEarlier() {
    if (!scene_) return;
    selectionHistory_.record(gesture_.selection());  // another active track may have cleared it without a gesture
    const auto was = selectionHistory_.back(*scene_, gesture_.scope(), vp_.rows);
    if (!was) return showStatus(tr("There is no earlier selection."));
    std::vector<StableId> ids;
    for (const NoteTarget& t : *was) ids.push_back(t.noteId);
    adoptSelection(ids);
}

void LayeredRollWidget::setPasteMapping(const TrackMapping& mapping) {
    mapping_ = mapping;
    updateAccessibleText();
}

bool LayeredRollWidget::copySelection() {
    if (!song_) {
        showRefusal({"pianoroll.no_song", "No song is connected."});
        return false;
    }
    auto clip = copyNotes(*song_, gesture_.selection(), presentMarks_ ? presentMarks_() : PrivateMarks{});
    if (!clip.ok()) {
        showRefusal(clip.error());
        return false;
    }
    clipboard_ = std::move(clip).take();
    clipboardSong_ = songNumber_ ? songNumber_() : 0;
    nextPasteBar_ = clipboard_.lastBar + 1;
    statusText_ = tr("Copied %1.").arg(QString::fromStdString(clipboard_.describe()));
    updateAccessibleText();
    return true;
}

UndoScope LayeredRollWidget::scopedUndoScope() const {
    UndoScope scope;
    const StableId active = gesture_.activeTrack();
    if (active == 0) return scope;
    scope.tracks.push_back(active);
    if (!song_) return scope;
    int first = 0, last = 0;
    for (const auto& sel : gesture_.selection()) {
        if (sel.trackId != active) continue;
        for (const auto& t : song_->tracks) {
            if (t.id != active) continue;
            for (const auto& n : t.notes) {
                if (n.id != sel.noteId) continue;
                const int bar = song_->timeMap.tickToBar(n.start).bar + 1;
                first = first == 0 ? bar : std::min(first, bar);
                last = std::max(last, bar);
            }
        }
    }
    if (first > 0) scope.bars = std::pair{first, last};
    return scope;
}

void LayeredRollWidget::setPasteMode(PasteMode mode) {
    pasteMode_ = mode;
    statusText_ = tr("Paste mode: %1.").arg(QString::fromLatin1(pasteModeName(mode).data(), int(pasteModeName(mode).size())));
    updateAccessibleText();
}

int LayeredRollWidget::nextPasteBar() const { return nextPasteBar_ >= 0 ? nextPasteBar_ : clipboard_.lastBar + 1; }

bool LayeredRollWidget::pasteAtBar(int bar) { return pasteAtBar(bar, mapping_); }

bool LayeredRollWidget::pasteAtBar(int bar, const TrackMapping& mapping) {
    if (!song_) {
        showRefusal({"pianoroll.no_song", "No song is connected."});
        return false;
    }
    NoteClipboard clip = clipboard_;
    if (clipboardSong_ != 0 && songNumber_ && songNumber_() == clipboardSong_) clip.fromClosedSong = false;  // MG-4303: its own song needs no new mark
    auto edit = pasteEdit(*song_, clip, bar, mapping, gesture_.scope(), pasteMode_);  // MG-3777: in the current mode
    if (!edit.ok()) {
        showRefusal(edit.error());
        return false;
    }
    return submitPaste(edit.value(), bar, std::size_t(clipboard_.lastBar - clipboard_.firstBar + 1));
}

bool LayeredRollWidget::duplicateSelection() {
    if (!song_) {
        showRefusal({"pianoroll.no_song", "No song is connected."});
        return false;
    }
    if (gesture_.selection().empty()) {
        const GestureResult none = gesture_.refuseWithoutSelection();
        showRefusal({none.code, none.message});
        return false;
    }
    auto clip = copyNotes(*song_, gesture_.selection());
    if (!clip.ok()) {
        showRefusal(clip.error());
        return false;
    }
    const int bar = clip.value().lastBar + 1;
    auto edit = pasteEdit(*song_, clip.value(), bar, TrackMapping{}, gesture_.scope());
    if (!edit.ok()) {
        showRefusal(edit.error());
        return false;
    }
    return submitPaste(edit.value(), bar, std::size_t(clip.value().lastBar - clip.value().firstBar + 1));
}

bool LayeredRollWidget::submitPaste(const NoteEdit& edit, int bar, std::size_t barSpan) {
    // One Create edit through the sink; afterwards the notes the paste created (new IDs in the target tracks) become
    // the selection, and the next keyboard paste goes after this one.
    const Composition before = *song_;
    GestureResult r;
    r.kind = GestureResult::Kind::Edit;
    r.edit = edit;
    handle(r);
    if (!song_) return false;
    std::vector<StableId> targets;
    for (const auto& n : edit.creations) targets.push_back(n.trackId);
    std::vector<StableId> fresh;
    for (StableId id : newNotesAfter(before, *song_))
        for (const auto& t : song_->tracks)
            if (std::find(targets.begin(), targets.end(), t.id) != targets.end())
                for (const auto& n : t.notes)
                    if (n.id == id) fresh.push_back(id);
    if (fresh.empty()) return false;  // refused (status and editRefused already set by handle)
    nextPasteBar_ = bar + int(barSpan);
    const QString label = statusText_;
    adoptSelection(fresh);
    statusText_ = label;
    updateAccessibleText();
    return true;
}

void LayeredRollWidget::updateHover(const QPoint& p) {
    // MG-421: a handle under the pointer (editable note of the edit scope) shows a horizontal resize cursor and says
    // which edge a drag changes. Nothing else changes.
    HitPart part = HitPart::None;
    if (!gesture_.scope().empty()) {
        const HitPolicy pol = gesture_.scope().mode == EditMode::Focus ? HitPolicy::ActiveTrackOnly : HitPolicy::AllEditable;
        for (const auto& c : hitTest(*scene_, order_, vp_, p.x(), p.y(), pol).candidates)
            if (c.editable && gesture_.scope().contains(c.trackId)) {
                part = c.part;
                break;
            }
    }
    if (part == HitPart::ResizeStart || part == HitPart::ResizeEnd) {
        setCursor(Qt::SizeHorCursor);
        const QString hint = part == HitPart::ResizeStart ? tr("Drag to change the start of the note (the end stays).")
                                                          : tr("Drag to change the end of the note (the start stays).");
        if (statusText_ != hint) {
            hoverHint_ = true;
            statusText_ = hint;
            updateAccessibleText();
        }
    } else {
        unsetCursor();
        if (hoverHint_) {
            hoverHint_ = false;
            statusText_ = selectionText();
            updateAccessibleText();
        }
    }
}

void LayeredRollWidget::cancelGesture() {
    // MG-421: a cancelled drag writes nothing and restores the selection from before the press.
    stopHearing();
    if (gesture_.cancel()) {
        statusText_ = selectionText();
        emit selectionChanged();
    }
    updateAccessibleText();
}

void LayeredRollWidget::mouseReleaseEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton || !scene_) return;
    const QPoint p = floorPoint(e->position());
    gesture_.setSnapOverride(e->modifiers().testFlag(Qt::AltModifier));
    gesture_.setConstrain(e->modifiers().testFlag(Qt::ShiftModifier));
    stopHearing();
    handle(gesture_.release(*scene_, vp_, p.x(), p.y()));
    gesture_.setSnapOverride(false);
}

void LayeredRollWidget::setTool(RollTool tool) {
    cancelGesture();  // MG-421
    gesture_.setTool(tool);
    modeText_ = scopeModeText_;
    if (tool == RollTool::Draw)
        modeText_ += QLatin1Char(' ') + tr("Draw tool: click to add a note to track %1.").arg(gesture_.activeTrack());
    updateAccessibleText();
}

void LayeredRollWidget::setDrawTrack(StableId trackId) {
    gesture_.setActiveTrack(trackId);
    setTool(gesture_.tool());  // refresh the mode text
}

QString LayeredRollWidget::selectionText() const {
    return QString::fromStdString(selectionSummary(gesture_.selection()).text);
}

void LayeredRollWidget::adoptSelection(const std::vector<StableId>& ids) {
    if (!scene_) return;
    handle(gesture_.selectIds(*scene_, ids, SelectMode::Replace));
}

QString LayeredRollWidget::zoomText() const { return QString::fromStdString(zoomDescription(vp_)); }

void LayeredRollWidget::zoomTime(int steps, std::int64_t anchorX) {
    manualHorizontalNavigation();  // MG-428
    zoomTo(zoomHorizontal(vp_, steps, anchorX));
}
void LayeredRollWidget::zoomRows(int steps, std::int64_t anchorY) { zoomTo(zoomVertical(vp_, steps, anchorY)); }
void LayeredRollWidget::panView(std::int64_t dx, std::int64_t dy) {
    if (dx != 0) manualHorizontalNavigation();  // MG-428: vertical-only panning keeps follow
    setViewport(panBy(vp_, dx, dy));
}

bool LayeredRollWidget::keyboardAnchor(std::int64_t& x, std::int64_t& y) const {
    const QPoint p = floorPoint(QPointF(mapFromGlobal(QCursor::pos())));
    if (rect().contains(p)) {
        x = p.x();
        y = p.y();
        return true;
    }
    x = width() / 2;
    y = height() / 2;
    return false;
}

void LayeredRollWidget::resizeSelection(bool endEdge, int steps) {
    if (scene_) handle(gesture_.resizeEdge(*scene_, endEdge ? RollGesture::Edge::End : RollGesture::Edge::Start, steps));
}

void LayeredRollWidget::fitSelection() {
    manualHorizontalNavigation();  // MG-428
    if (!scene_) return;
    const NoteBounds b = noteBounds(*scene_, gesture_.selectedIds());
    if (b.empty) return fitSong();
    zoomTo(fitBounds(vp_, b));
}

void LayeredRollWidget::fitSong() {
    manualHorizontalNavigation();  // MG-428
    if (!scene_) return;
    const NoteBounds b = songBounds(*scene_);
    if (b.empty) {
        statusText_ = tr("Nothing to fit.");
        return;
    }
    zoomTo(fitBounds(vp_, b));
}

void LayeredRollWidget::wheelEvent(QWheelEvent* e) {
    const QPoint a = floorPoint(e->position());
    const Qt::KeyboardModifiers m = e->modifiers();
    // MG-1562: does this movement belong to the one before? The device says it with the gesture phase; without phases
    // (wheels, and touchpads on Windows) two events at most kWheelRestMs apart are one movement.
    bool continues = e->phase() != Qt::NoScrollPhase && e->phase() != Qt::ScrollBegin;
    if (e->phase() == Qt::NoScrollPhase)
        continues = e->timestamp() != 0 && lastWheelMs_ != 0 && e->timestamp() >= lastWheelMs_ && e->timestamp() - lastWheelMs_ <= kWheelRestMs;
    lastWheelMs_ = e->timestamp();
    const Viewport next = wheel_.apply(vp_, e->angleDelta().x(), e->angleDelta().y(), m.testFlag(Qt::ControlModifier),
                                       m.testFlag(Qt::ShiftModifier), m.testFlag(Qt::AltModifier), a.x(), a.y(), continues);
    if (!(next == vp_)) {
        if (next.scrollX != vp_.scrollX || !(next.zoom == vp_.zoom)) manualHorizontalNavigation();  // MG-428
        if (next.zoom == vp_.zoom && next.rowHeight == vp_.rowHeight) setViewport(next);
        else zoomTo(next);
    }
    e->accept();
}

void LayeredRollWidget::keyPressEvent(QKeyEvent* e) {
    // MG-1565: Shift+F10 and the Menu key open the note menu at the cursor note (handled here so every platform agrees).
    if ((e->key() == Qt::Key_F10 && e->modifiers() == Qt::ShiftModifier) || (e->key() == Qt::Key_Menu && e->modifiers() == Qt::NoModifier)) {
        openNoteMenu();
        return;
    }
    // MG-418 navigation keys (view state only; checked before the editing keys so Ctrl+= never changes velocity).
    {
        const bool ctrl = e->modifiers().testFlag(Qt::ControlModifier);
        const bool shift = e->modifiers().testFlag(Qt::ShiftModifier);
        std::int64_t ax = 0, ay = 0;
        const int k = e->key();
        if (ctrl && (k == Qt::Key_Equal || k == Qt::Key_Plus || k == Qt::Key_Minus || k == Qt::Key_Underscore)) {
            const int steps = (k == Qt::Key_Minus || k == Qt::Key_Underscore) ? -1 : 1;
            keyboardAnchor(ax, ay);
            if (shift) zoomRows(steps, ay);
            else zoomTime(steps, ax);
            return;
        }
        if (k == Qt::Key_PageUp || k == Qt::Key_PageDown) {
            const std::int64_t dir = k == Qt::Key_PageUp ? -1 : 1;
            if (ctrl) panView(dir * vp_.width, 0);
            else panView(0, dir * 12 * vp_.rowHeight);
            return;
        }
        if (!ctrl && !e->modifiers().testFlag(Qt::AltModifier) && k == Qt::Key_U) {  // MG-1566, MG-1575
            if (shift) selectEarlier();
            else backOneZoomStep();
            return;
        }
        if (!ctrl && k == Qt::Key_Z) { fitSelection(); return; }
        if (!ctrl && k == Qt::Key_X) { fitSong(); return; }
        // MG-428: F follow (resume / off / on), G seek to the note cursor, L loop the time range or the selection,
        // Shift+L clear (not with Ctrl: the window uses those keys for Loop and Professional level).
        if (!ctrl && !shift && k == Qt::Key_F) {
            follow_.pressF();
            followPlayhead();
            statusText_ = QString::fromStdString(follow_.text());
            updateAccessibleText();
            return;
        }
        if (!ctrl && !shift && k == Qt::Key_G) {
            Tick t = std::max<Tick>(0, vp_.firstTickAtX(0));
            if (scene_ && gesture_.cursor())
                if (const NoteItem* n = scene_->findNote(gesture_.cursor())) t = n->start;
            requestSeek(t);
            return;
        }
        if (!ctrl && k == Qt::Key_L) {
            if (shift) {
                emit loopClearRequested();
                return;
            }
            if (!gesture_.timeRange().empty()) {  // MG-1560: the shown range, also its empty bars
                emit loopRequested(gesture_.timeRange());
                return;
            }
            TickRange span{kMaxTick, 0};
            if (scene_)
                for (StableId id : gesture_.selectedIds())
                    if (const NoteItem* n = scene_->findNote(id)) {
                        span.begin = std::min(span.begin, n->start);
                        span.end = std::max(span.end, n->end());
                    }
            if (span.empty()) {
                statusText_ = tr("Select notes to loop their time span.");
                updateAccessibleText();
                return;
            }
            emit loopRequested(span);
            return;
        }
        // MG-425: K toggles the scale guide, J the chord guide (display only).
        if (!ctrl && !shift && k == Qt::Key_K) {
            setGuideSettings({!guides_.scale, guides_.chord});
            statusText_ = guideText();
            updateAccessibleText();
            return;
        }
        if (!ctrl && !shift && k == Qt::Key_J) {
            setGuideSettings({guides_.scale, !guides_.chord});
            statusText_ = guideText();
            updateAccessibleText();
            return;
        }
    }
    // MG-426: Ctrl+Shift+D toggles pitch view for percussion tracks (view state; Ctrl+D stays duplicate).
    if (e->key() == Qt::Key_D && e->modifiers() == (Qt::ControlModifier | Qt::ShiftModifier)) {
        setPitchView(!pitchView_);
        statusText_ = pitchView_ ? tr("Pitch view on for percussion tracks.") : tr("Drum lanes on for percussion tracks.");
        updateAccessibleText();
        return;
    }
    if (e->key() == Qt::Key_Delete || e->key() == Qt::Key_Backspace) {
        handle(gesture_.deleteSelection());
        return;
    }
    if (e->key() == Qt::Key_Escape) {
        // MG-419: Escape first cancels a gesture in progress; then (MG-1562) it ends an isolation; otherwise it clears the selection.
        if (gesture_.pressed()) {
            cancelGesture();
        } else if (reasons_->isVisibleTo(this)) {
            emit quantizeCancelRequested();
        } else if (wideScope_) {
            emit wideScopeEndRequested();
        } else if (isolated()) {
            emit isolationEndRequested();
        } else {
            handle(gesture_.clearSelection());
        }
        return;
    }
    // MG-1562: I isolates tracks, Shift+I bars (view only; the editor decides which).
    if (e->key() == Qt::Key_I && (e->modifiers() == Qt::NoModifier || e->modifiers() == Qt::ShiftModifier)) {
        if (e->modifiers() == Qt::ShiftModifier) emit isolateBarsRequested();
        else emit isolateTracksRequested();
        return;
    }
    // MG-414 keyboard paths: each press is at most one edit through the same sink checks.
    if (!scene_) return QWidget::keyPressEvent(e);
    // MG-2218: N / Shift+N step the listening position.
    if (e->key() == Qt::Key_N && (e->modifiers() == Qt::NoModifier || e->modifiers() == Qt::ShiftModifier)) {
        stepListening(e->modifiers() == Qt::ShiftModifier ? -1 : 1);
        return;
    }
    // MG-420: B toggles the draw tool; Ctrl+Enter adds a note after the note cursor (checked before Enter).
    if (e->key() == Qt::Key_B && e->modifiers() == Qt::NoModifier) {
        setTool(gesture_.tool() == RollTool::Draw ? RollTool::Select : RollTool::Draw);
        return;
    }
    if ((e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) && e->modifiers().testFlag(Qt::ControlModifier)) {
        handle(gesture_.createAtCursor(*scene_, vp_));
        return;
    }
    // MG-1576: Ctrl+Alt+Z undoes the latest change to the active track (or the bars of its selected notes) only.
    if (e->key() == Qt::Key_Z && e->modifiers() == (Qt::ControlModifier | Qt::AltModifier)) {
        emit scopedUndoRequested();
        return;
    }
    // MG-3777: Ctrl+Alt+V cycles the paste mode (merge -> replace -> insert).
    if (e->key() == Qt::Key_V && e->modifiers() == (Qt::ControlModifier | Qt::AltModifier)) {
        setPasteMode(nextPasteMode(pasteMode_));
        return;
    }
    // MG-422 copy / paste / duplicate (Ctrl+C, Ctrl+V, Ctrl+Shift+V, Ctrl+D; no Alt).
    if (e->modifiers().testFlag(Qt::ControlModifier) && !e->modifiers().testFlag(Qt::AltModifier)) {
        const bool shiftHeld = e->modifiers().testFlag(Qt::ShiftModifier);
        if (e->key() == Qt::Key_C && !shiftHeld) { copySelection(); return; }
        if (e->key() == Qt::Key_D && !shiftHeld) { duplicateSelection(); return; }
        if (e->key() == Qt::Key_V) {
            std::int64_t ax = 0, ay = 0;
            int bar = nextPasteBar();
            if (keyboardAnchor(ax, ay) && song_) bar = song_->timeMap.tickToBar(std::max<Tick>(0, vp_.firstTickAtX(ax))).bar;
            if (shiftHeld) {
                TrackMapping active;
                active.mode = MappingMode::ActiveTrack;
                active.activeTrack = gesture_.activeTrack();
                pasteAtBar(bar, active);
            } else {
                pasteAtBar(bar);
            }
            return;
        }
    }
    // MG-530: Alt+Down / Alt+Up switch the active track (before the plain pitch nudge, which ignored Alt).
    if (e->modifiers() == Qt::AltModifier && (e->key() == Qt::Key_Down || e->key() == Qt::Key_Up)) {
        switchActiveTrack(e->key() == Qt::Key_Down ? 1 : -1);
        return;
    }
    // MG-1560: the time range grows or shrinks by one grid step (checked before the keys with fewer modifiers).
    if (e->modifiers() == (Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier) &&
        (e->key() == Qt::Key_Left || e->key() == Qt::Key_Right)) {
        extendTimeRange(e->key() == Qt::Key_Right ? 1 : -1);
        return;
    }
    // MG-421 keyboard edge resizing (checked before the Ctrl selection keys): Alt+Shift+Left/Right move the end edge,
    // Alt+Ctrl+Left/Right the start edge, by one grid position (one beat without snapping); one edit per press.
    if (e->modifiers().testFlag(Qt::AltModifier) && (e->key() == Qt::Key_Left || e->key() == Qt::Key_Right)) {
        const int steps = e->key() == Qt::Key_Right ? 1 : -1;
        if (e->modifiers().testFlag(Qt::ShiftModifier) && !e->modifiers().testFlag(Qt::ControlModifier)) {
            resizeSelection(true, steps);
            return;
        }
        if (e->modifiers().testFlag(Qt::ControlModifier) && !e->modifiers().testFlag(Qt::ShiftModifier)) {
            resizeSelection(false, steps);
            return;
        }
    }
    // MG-419 keyboard selection (checked before the nudge keys so Ctrl+arrows never move notes).
    if (e->modifiers().testFlag(Qt::ControlModifier)) {
        const bool ext = e->modifiers().testFlag(Qt::ShiftModifier);
        switch (e->key()) {
            case Qt::Key_Right: moveNoteCursor(CursorStep::Next, ext); return;
            case Qt::Key_Left: moveNoteCursor(CursorStep::Prev, ext); return;
            case Qt::Key_Up: moveNoteCursor(CursorStep::Up, ext); return;
            case Qt::Key_Down: moveNoteCursor(CursorStep::Down, ext); return;
            case Qt::Key_Space: handle(gesture_.toggleCursor(*scene_)); return;
            case Qt::Key_Home:
                if (ext) { handle(gesture_.extendCursorTo(*scene_, true)); return; }
                break;
            case Qt::Key_End:
                if (ext) { handle(gesture_.extendCursorTo(*scene_, false)); return; }
                break;
            default: break;
        }
    }
    const bool shift = e->modifiers().testFlag(Qt::ShiftModifier);
    const Tick beat = timeMap_ ? timeMap_->ppq() : 480;
    switch (e->key()) {
        case Qt::Key_Up: handle(gesture_.nudge(*scene_, 0, shift ? 12 : 1)); return;
        case Qt::Key_Down: handle(gesture_.nudge(*scene_, 0, shift ? -12 : -1)); return;
        // MG-417: one grid position when snapping, one beat otherwise.
        case Qt::Key_Right: handle(gesture_.snapping() ? gesture_.nudgeGrid(*scene_, 1) : gesture_.nudge(*scene_, beat, 0)); return;
        case Qt::Key_Left: handle(gesture_.snapping() ? gesture_.nudgeGrid(*scene_, -1) : gesture_.nudge(*scene_, -beat, 0)); return;
        case Qt::Key_Plus:
        case Qt::Key_Equal: handle(gesture_.changeVelocity(*scene_, 8)); return;
        case Qt::Key_Minus: handle(gesture_.changeVelocity(*scene_, -8)); return;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (reasons_->isVisibleTo(this)) emit quantizeApplyRequested();
            else emit scopeConfirmationRequested();
            return;
        case Qt::Key_A:
            if (e->modifiers().testFlag(Qt::ControlModifier)) {
                handle(gesture_.selectAll(*scene_));
                return;
            }
            break;
        default: break;
    }
    QWidget::keyPressEvent(e);
}

void LayeredRollWidget::focusOutEvent(QFocusEvent* e) {
    cancelGesture();  // a drag never survives focus loss (MG-421: the selection from before the press returns)
    QWidget::focusOutEvent(e);
}

void LayeredRollWidget::setSnapSettings(const SnapSettings& s) {
    const bool changed = !(s == snap_);
    snap_ = s;
    gesture_.setSnap(snap_, timeMap_);
    updateAccessibleText();
    if (changed) emit snapSettingsChanged();
}

QString LayeredRollWidget::gridText() const {
    return tr("Grid %1, snap %2").arg(QString::fromStdString(snap_.division.label()), snap_.enabled ? tr("on") : tr("off"));
}

// MG-1566: at the right edge, at most a third of a wide roll, so most notes stay in sight.
// MG-1565 voice-leading findings and the note menu ---------------------------------------------------------------------

void LayeredRollWidget::placeFindings() {
    const int rows = std::min(5, findingsList_->count());
    const int h = std::min(height() / 2, findingsList_->sizeHintForRow(0) * rows + 6);
    findingsList_->setGeometry(0, height() - h, width(), h);
}

void LayeredRollWidget::setVoiceFindings(const std::vector<mg::theory::Finding>& findings) {
    findings_ = findings;
    findingsList_->clear();
    for (const auto& f : findings_) findingsList_->addItem(QString::fromStdString(describeFinding(f)));
    findingsList_->setVisible(!findings_.empty());
    if (!findings_.empty()) {
        findingsList_->setCurrentRow(0);
        placeFindings();
        findingsList_->raise();
        setTabOrder(this, findingsList_);  // FR-003: the list follows the roll
    }
    emit voiceFindingsShown(!findings_.empty());
}

void LayeredRollWidget::listVoiceFindings(bool on) {
    if (!on) {
        setVoiceFindings({});
        return showStatus(tr("The voice-leading findings are hidden."));
    }
    std::vector<mg::theory::Finding> found;
    std::size_t chords = 0;
    bool unread = false;
    if (song_) {
        auto passage = mg::theory::voicedPassageFromComposition(*song_);
        if (!passage.ok()) {
            setVoiceFindings({});
            return showRefusal(passage.error());
        }
        std::erase_if(passage.value().voices, [&](const mg::theory::PassageVoice& v) {
            const LayerView* l = order_.find(song_->tracks[static_cast<std::size_t>(v.track)].id);
            return !l || !l->visible;
        });
        // The rules compare single lines: a track with chords is no voice.
        chords = std::erase_if(passage.value().voices, [](const mg::theory::PassageVoice& v) {
            for (std::size_t i = 1; i < v.notes.size(); ++i)
                if (v.notes[i].onset < v.notes[i - 1].end()) return true;
            return false;
        });
        if (passage.value().voices.size() >= 2) {
            auto report = mg::theory::checkVoiceLeading(passage.value());
            if (!report.ok()) {
                setVoiceFindings({});
                return showRefusal(report.error());
            }
            found = std::move(report.value().findings);
            // Never "no findings" for a song the rules do not read.
            const auto& skipped = report.value().notApplicable;
            unread = std::any_of(skipped.begin(), skipped.end(), [](const mg::theory::NotApplicable& n) { return n.reason == "input_out_of_scope"; });
        }
        std::erase_if(found, [&](const mg::theory::Finding& f) { return !findingNotePair(*song_, f).ok(); });  // two notes to show
    }
    setVoiceFindings(found);
    const QString left = chords == 0 ? QString() : QLatin1Char(' ') + tr("Tracks with chords left out: %1.").arg(chords);
    if (unread) return showStatus(tr("Not checked: the voice-leading rules read songs in 4/4 whose notes start and end on sixteenths or eighth triplets.") + left);
    showStatus((found.empty() ? tr("No voice-leading findings between the tracks shown.")
             : found.size() == 1 ? tr("1 voice-leading finding, listed below the roll. Enter shows its notes.")
                                 : tr("%1 voice-leading findings, listed below the roll. Enter shows the notes of one.").arg(found.size())) + left);
}

// MG-1564: the finding's bar at the left edge and its note between the top and the findings list; the zoom stays.
void LayeredRollWidget::showFindingPlace(StableId noteId) {
    const NoteItem* n = scene_->findNote(noteId);
    if (!n) return;
    Viewport v = vp_;
    const mg::TimeMap& tm = song_->timeMap;
    const int bar = tm.tickToBar(n->start).bar;
    if (v.xOfTick(tm.barToTick(bar)) < 0 || v.xOfTick(tm.barToTick(bar + 1)) > v.width) v.scrollX = v.absX(tm.barToTick(bar));
    v.clampScroll();
    if (v.xOfTick(n->start) >= v.width) v.scrollX = v.absX(n->start) - v.width / 4;  // a bar wider than the view
    const int free = findingsList_->isHidden() ? height() : height() - findingsList_->height();
    if (const std::int64_t y = v.yOfPitch(n->pitch); y < 0 || y + v.rowHeight > free) v.scrollY += y - free / 2;
    v.scrollX = std::max<std::int64_t>(0, v.scrollX);
    v.scrollY = std::max<std::int64_t>(0, v.scrollY);
    manualHorizontalNavigation();  // while playing, the view stays where the person went
    setViewport(v);
}

bool LayeredRollWidget::selectFinding(int row) {
    if (row < 0 || std::size_t(row) >= findings_.size()) return false;
    if (!song_ || !scene_) {
        showRefusal({"pianoroll.no_song", "No song is connected."});
        return false;
    }
    // FR-009: resolved against the song as it is now, every time.
    auto pair = findingNotePair(*song_, findings_[std::size_t(row)]);
    if (!pair.ok()) {
        showRefusal(pair.error());
        return false;
    }
    const NoteTarget first = pair.value()[0], second = pair.value()[1];
    const auto trackName = [&](StableId id) {
        for (const auto& t : song_->tracks)
            if (t.id == id && !t.name.empty()) return QString::fromStdString(t.name);
        return tr("track %1").arg(id);
    };
    // MG-1564: the first note's track becomes the active one, unless it cannot be edited here at all.
    const LayerView* layer = order_.find(first.trackId);
    const bool multi = gesture_.scope().mode == EditMode::MultiTrack;
    if (!layer || !layer->visible || !layer->editable || (multi && !gesture_.scope().contains(first.trackId))) {
        showRefusal({"pianoroll.finding_out_of_scope",
                     (multi ? tr("The notes of this finding cannot be selected here; include %1 in the multi-track edit.")
                            : tr("The notes of this finding cannot be selected here; show %1 and let it be edited first."))
                         .arg(trackName(first.trackId)).toStdString()});
        return false;
    }
    if (order_.active != first.trackId) activateTrack(first.trackId);
    handle(gesture_.selectIds(*scene_, {first.noteId, second.noteId}, SelectMode::Replace));
    handle(gesture_.focusNote(*scene_, first.noteId));
    showFindingPlace(first.noteId);
    const std::vector<StableId> chosen = gesture_.selectedIds();
    const auto isChosen = [&](StableId id) { return std::find(chosen.begin(), chosen.end(), id) != chosen.end(); };
    QStringList words;
    if (isChosen(first.noteId)) words << selectionText();
    else if (gesture_.cursor() == first.noteId) words << lockedStopText();
    else words << tr("%1 is locked, so its note is shown but not selected").arg(trackName(first.trackId));
    if (!gesture_.scope().contains(second.trackId))
        words << tr("The finding's other note is on %1; include it in a multi-track edit to select it").arg(trackName(second.trackId));
    else if (!isChosen(second.noteId)) words << tr("The finding's other note, on %1, is locked").arg(trackName(second.trackId));
    statusText_ = words.join(QStringLiteral(". "));
    updateAccessibleText();
    update();
    return true;
}

bool LayeredRollWidget::openNoteMenu() {
    const NoteItem* n = scene_ && gesture_.cursor() ? scene_->findNote(gesture_.cursor()) : nullptr;
    if (!n) {
        statusText_ = tr("No note under the cursor");
        updateAccessibleText();
        return false;
    }
    if (n->locked) {  // MG-1564: every action of the menu but Copy would change it
        showRefusal({"pianoroll.note_locked", lockedStopText().toStdString()});
        return false;
    }
    // The menu acts on the note under the cursor: it becomes the selection unless it is already part of it.
    const auto sel = gesture_.selectedIds();
    if (std::find(sel.begin(), sel.end(), n->noteId) == sel.end()) {
        handle(gesture_.selectIds(*scene_, {n->noteId}, SelectMode::Replace));
        handle(gesture_.focusNote(*scene_, n->noteId));
    }
    menuCursor_ = n->noteId;
    if (!noteMenu_) {
        noteMenu_ = new QMenu(this);
        noteMenu_->setObjectName(QStringLiteral("noteContextMenu"));
        noteMenu_->setAccessibleName(tr("Note actions"));
        noteMenu_->addAction(tr("Copy"), this, [this] { copySelection(); });
        noteMenu_->addAction(tr("Duplicate"), this, [this] { duplicateSelection(); });
        noteMenu_->addAction(tr("Delete"), this, [this] { handle(gesture_.deleteSelection()); });
        noteMenu_->addAction(tr("Louder"), this, [this] { if (scene_) handle(gesture_.changeVelocity(*scene_, 8)); });
        noteMenu_->addAction(tr("Softer"), this, [this] { if (scene_) handle(gesture_.changeVelocity(*scene_, -8)); });
        connect(noteMenu_, &QMenu::aboutToHide, this, [this] {
            // FR-006: back to the roll with the same cursor note (unless the chosen action removed it). Queued so the
            // chosen action has run first.
            QTimer::singleShot(0, this, [this] {
                setFocus(Qt::PopupFocusReason);
                if (scene_ && menuCursor_ && scene_->findNote(menuCursor_)) handle(gesture_.focusNote(*scene_, menuCursor_));
                updateAccessibleText();
            });
        });
    }
    // FR-004: top-left corner at the note's top-left corner, clamped into the visible roll.
    const PixelRect r = vp_.noteRect(*n);
    const int x = int(std::clamp<std::int64_t>(r.x, 0, std::max(0, width() - 1)));
    const int y = int(std::clamp<std::int64_t>(r.y, 0, std::max(0, height() - 1)));
    noteMenu_->popup(mapToGlobal(QPoint(x, y)));
    return true;
}

void LayeredRollWidget::contextMenuEvent(QContextMenuEvent* e) {
    if (e->reason() == QContextMenuEvent::Keyboard) {
        openNoteMenu();
        e->accept();
        return;
    }
    QWidget::contextMenuEvent(e);
}

void LayeredRollWidget::placeReasons() {
    const int w = std::min(width(), std::max(width() / 3, 220));
    const int h = std::min(height(), reasons_->sizeHintForRow(0) * reasons_->count() + 6);
    reasons_->setGeometry(width() - w, 0, w, h);
}

void LayeredRollWidget::setQuantizePreview(const std::vector<QuantizeChange>& changes, const QString& summary, const QStringList& reasons) {
    quantizePreview_ = changes;
    quantizeText_ = summary.isEmpty() ? QString() : tr("Quantize preview: %1.").arg(summary);
    reasons_->clear();
    reasons_->addItems(reasons);
    reasons_->setVisible(!reasons.isEmpty());
    if (!reasons.isEmpty()) {
        placeReasons();
        reasons_->raise();
        quantizeText_ += QLatin1Char(' ') + tr("Enter applies it, Escape drops it.");
    }
    updateAccessibleText();
}

void LayeredRollWidget::clearQuantizePreview() {
    quantizePreview_.clear();
    quantizeText_.clear();
    reasons_->hide();
    updateAccessibleText();
}

void LayeredRollWidget::paintEvent(QPaintEvent*) {
    if (glSurface_) {  // MG-429: the accelerated surface paints the same draw list
        glSurface_->update();
        return;
    }
    QPainter p(this);
    paintDrawListFramed(p, currentDrawList(), frame_);
    ++paintedFrames_;
}

void LayeredRollWidget::resizeEvent(QResizeEvent*) {
    if (glSurface_) glSurface_->setGeometry(rect());  // MG-429
    if (findingsList_->isVisibleTo(this)) placeFindings();
    vp_.width = width();
    vp_.height = height();
    if (reasons_->isVisibleTo(this)) placeReasons();
    refreshRollAccessibility(*this, a11y_, true);  // MG-530: the view size decides which notes are items
    emit viewportChanged();
}

}  // namespace mg::gui
