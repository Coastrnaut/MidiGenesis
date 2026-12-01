// Layered piano roll raster backend (MG-407): executes the Qt-free draw list with QPainter.
#include "pianoroll_raster.h"

#include <QPainter>
#include <QPen>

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
}  // namespace

QPainterRollBackend::QPainterRollBackend(QPainter& painter, RenderBackend* tee) : p_(painter), tee_(tee) {}

void QPainterRollBackend::begin(int width, int height) {
    if (tee_) tee_->begin(width, height);
    p_.save();
    p_.setRenderHint(QPainter::Antialiasing, false);  // integer rects: exact pixel coverage (S424)
    p_.setClipRect(QRect(0, 0, width, height));
}

void QPainterRollBackend::rects(DrawLayer layer, const DrawStyle& s, std::span<const RectCmd> cmds) {
    if (tee_) tee_->rects(layer, s, cmds);
    const bool filled = s.fill.a != 0;
    const QColor fill = qcolor(s.fill);
    const QColor stroke = qcolor(s.stroke);
    for (const auto& c : cmds) {
        const QRect r(c.x, c.y, c.w, c.h);
        if (filled) {
            // Solid fill first (fast raster path, S420); a pattern is overlaid in the stroke colour.
            p_.fillRect(r, fill);
            if (s.pattern != FillPattern::Solid) p_.fillRect(r, QBrush(stroke, brushFor(s.pattern)));
        }
        if (s.outline != Outline::None) {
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
    p_.setPen(QPen(qcolor(s.stroke), outlineWidth(s.outline)));
    for (const auto& c : cmds) p_.drawLine(c.x1, c.y1, c.x2, c.y2);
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

LayeredRollWidget::LayeredRollWidget(QWidget* parent) : QWidget(parent) {
    setObjectName("layeredPianoRoll");
    setAccessibleName(tr("Layered piano roll"));
    setAccessibleDescription(tr("Shows the notes of all visible tracks; the active track is drawn in front."));
    setAttribute(Qt::WA_OpaquePaintEvent);
    vp_.width = width();
    vp_.height = height();
}

void LayeredRollWidget::setScene(std::shared_ptr<const Scene> scene, const mg::TimeMap* tm) {
    scene_ = std::move(scene);
    timeMap_ = tm;
    order_ = scene_ ? LayerOrder::fromScene(*scene_) : LayerOrder{};
    update();
}

void LayeredRollWidget::setLayerOrder(const LayerOrder& order) {
    order_ = order;
    update();
}

void LayeredRollWidget::setViewport(const Viewport& vp) {
    vp_ = vp;
    vp_.width = width();
    vp_.height = height();
    update();
}

void LayeredRollWidget::setTheme(const RenderTheme& theme) {
    theme_ = theme;
    update();
}

void LayeredRollWidget::setLayerModel(const TrackLayerModel& model) {
    order_ = model.renderOrder();
    update();
}

void LayeredRollWidget::setTrackPalette(const TrackPalette& palette, Theme theme, const TrackLayerModel* layers) {
    theme_ = makeRenderTheme(palette, theme, layers);
    update();
}

DrawList LayeredRollWidget::currentDrawList() const {
    if (!scene_) {
        static const Scene empty = Scene::build(Composition{}).value();
        return buildDrawList(empty, {}, vp_, theme_, timeMap_);
    }
    return buildDrawList(*scene_, order_, vp_, theme_, timeMap_);
}

void LayeredRollWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    paintDrawList(p, currentDrawList());
}

void LayeredRollWidget::resizeEvent(QResizeEvent*) {
    vp_.width = width();
    vp_.height = height();
}

}  // namespace mg::gui
