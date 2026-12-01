// MG-403 semantic icons. See semantic_icons.h.
#include "semantic_icons.h"

#include <QAbstractButton>
#include <QIconEngine>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QToolButton>
#include <algorithm>

#include "midigenesis/shell/icons.h"

namespace mg::gui {

namespace {

class SemanticIconEngine : public QIconEngine {
public:
    SemanticIconEngine(QString id, QColor normal, QColor disabled) : id_(std::move(id)), normal_(normal), disabled_(disabled) {}
    void paint(QPainter* p, const QRect& rect, QIcon::Mode mode, QIcon::State) override {
        (void)paintSemanticIcon(*p, id_, QRectF(rect), mode == QIcon::Disabled ? disabled_ : normal_);
    }
    QPixmap pixmap(const QSize& size, QIcon::Mode mode, QIcon::State state) override { return scaledPixmap(size, mode, state, 1.0); }
    QPixmap scaledPixmap(const QSize& size, QIcon::Mode mode, QIcon::State state, qreal scale) override {
        // Drawn at the device pixel ratio: sharp at 150% and 200% without per-scale assets (S763).
        QPixmap pm(QSize(qRound(size.width() * scale), qRound(size.height() * scale)));
        pm.fill(Qt::transparent);
        {
            QPainter p(&pm);
            p.scale(scale, scale);
            paint(&p, QRect(QPoint(0, 0), size), mode, state);
        }
        pm.setDevicePixelRatio(scale);
        return pm;
    }
    QIconEngine* clone() const override { return new SemanticIconEngine(id_, normal_, disabled_); }
    QString key() const override { return QStringLiteral("mg-semantic"); }

private:
    QString id_;
    QColor normal_, disabled_;
};

QString iconOf(const QObject* o) { return o->property("mgIcon").toString(); }

}  // namespace

bool paintSemanticIcon(QPainter& p, const QString& id, const QRectF& r, const QColor& color) {
    const shell::IconSpec* icon = shell::findIcon(id.toStdString());
    if (!icon) return false;
    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    const double side = std::min(r.width(), r.height());
    p.translate(r.x() + (r.width() - side) / 2, r.y() + (r.height() - side) / 2);
    p.scale(side / 16.0, side / 16.0);
    for (const auto& s : icon->shapes) {
        QPainterPath path;
        path.moveTo(s.points.front().x, s.points.front().y);
        for (std::size_t k = 1; k < s.points.size(); ++k) path.lineTo(s.points[k].x, s.points[k].y);
        if (s.closed) path.closeSubpath();
        if (s.filled) p.fillPath(path, color);
        if (s.stroked) {
            QPen pen(color, s.strokeWidth, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            if (!s.dash.empty()) {
                QList<qreal> pattern;
                for (double d : s.dash) pattern << d / s.strokeWidth;  // Qt dash lengths are in pen widths
                pen.setDashPattern(pattern);
                pen.setCapStyle(Qt::FlatCap);
            }
            p.strokePath(path, pen);
        }
    }
    p.restore();
    return true;
}

QIcon semanticIcon(const QString& id, const QColor& normal, const QColor& disabled) {
    if (!shell::findIcon(id.toStdString())) return {};
    return QIcon(new SemanticIconEngine(id, normal, disabled));
}

void setSemanticIcon(QAbstractButton* b, const QString& id) {
    if (!b) return;
    b->setProperty("mgIcon", id);
    const QPalette& pal = b->palette();
    b->setIcon(semanticIcon(id, pal.color(QPalette::Active, QPalette::ButtonText), pal.color(QPalette::Disabled, QPalette::ButtonText)));
    if (auto* tb = qobject_cast<QToolButton*>(b)) tb->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
}

void setSemanticIconLabel(QLabel* label, const QString& id) {
    if (!label) return;
    label->setProperty("mgIcon", id);
    if (id.isEmpty() || !shell::findIcon(id.toStdString())) {
        label->setPixmap(QPixmap());
        label->hide();
        return;
    }
    const qreal dpr = label->devicePixelRatioF();
    const QColor ink = label->palette().color(QPalette::WindowText);
    label->setPixmap(semanticIcon(id, ink, ink).pixmap(QSize(16, 16), dpr));
    label->setFixedSize(16, 16);
    label->show();
}

void recolourSemanticIcons(QWidget* root) {
    if (!root) return;
    for (QAbstractButton* b : root->findChildren<QAbstractButton*>())
        if (!iconOf(b).isEmpty()) setSemanticIcon(b, iconOf(b));
    for (QLabel* l : root->findChildren<QLabel*>())
        if (l->property("mgIcon").isValid()) setSemanticIconLabel(l, iconOf(l));
}

}  // namespace mg::gui
