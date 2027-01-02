#pragma once
// Text contrast of a widget measured on the pixels it drew (MG-2557), shared by test_drawn_contrast and test_edit_contrast_walk.
#include <QAbstractButton>
#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QPixmap>
#include <QRadioButton>
#include <QStyle>
#include <QStyleOption>
#include <QStyleOptionGroupBox>

#include "midigenesis/pianoroll/drawn_contrast.h"
#include "midigenesis/pianoroll/palette.h"

namespace mgtest {
namespace roll = mg::roll;

inline roll::PixelGrid grid(const QImage& src) {
    const QImage img = src.convertToFormat(QImage::Format_RGB32);
    roll::PixelGrid g;
    g.width = img.width();
    g.height = img.height();
    g.px.reserve(std::size_t(g.width) * std::size_t(g.height));
    for (int y = 0; y < g.height; ++y)
        for (int x = 0; x < g.width; ++x) {
            const QRgb c = img.pixel(x, y);
            g.px.push_back({std::uint8_t(qRed(c)), std::uint8_t(qGreen(c)), std::uint8_t(qBlue(c)), 255});
        }
    return g;
}
// Device-independent grab: rendered at scale 1 so a pixel row is a logical row.
inline roll::PixelGrid grabGrid(QWidget* w, const QRect& r = QRect()) {
    QImage img = w->grab(r.isNull() ? w->rect() : r).toImage();
    if (img.devicePixelRatio() != 1.0) img = img.scaled(img.size() / img.devicePixelRatio(), Qt::IgnoreAspectRatio, Qt::FastTransformation);
    return grid(img);
}
inline QString hex(roll::Rgba c) { return QString::fromStdString(roll::toHex(c)); }

inline QString name(QWidget* w) {
    QStringList parts;
    for (QWidget* p = w; p && !p->isWindow(); p = p->parentWidget())
        if (!p->objectName().isEmpty()) {
            parts.prepend(p->objectName());
            if (parts.size() == 3) break;
        }
    return parts.isEmpty() ? QString::fromLatin1(w->metaObject()->className()) : parts.join('/');
}
// The text a widget draws itself (empty: no glyphs of its own, skipped).
inline QString ownText(QWidget* w) {
    if (auto* l = qobject_cast<QLabel*>(w)) return l->pixmap().isNull() ? l->text() : QString();
    if (auto* b = qobject_cast<QAbstractButton*>(w)) return b->text();
    if (auto* e = qobject_cast<QLineEdit*>(w)) return e->text().isEmpty() ? e->placeholderText() : e->text();
    if (auto* c = qobject_cast<QComboBox*>(w)) return c->isEditable() ? QString() : c->currentText();
    if (auto* g = qobject_cast<QGroupBox*>(w)) return g->title();
    return {};
}
// The rectangle where a widget draws its own text, so the measure sees only the text and the face behind it (review
// 2026-12-22: over the whole widget the most contrasting colour anywhere, such as a check box's dark indicator, was taken
// for the text, so faint text beside a dark indicator passed).
inline QRect textArea(QWidget* w) {
    QStyle* st = w->style();
    if (auto* b = qobject_cast<QCheckBox*>(w)) {
        QStyleOptionButton o;
        o.initFrom(b);
        o.text = b->text();
        o.icon = b->icon();
        o.iconSize = b->iconSize();
        return st->subElementRect(QStyle::SE_CheckBoxContents, &o, b);
    }
    if (auto* b = qobject_cast<QRadioButton*>(w)) {
        QStyleOptionButton o;
        o.initFrom(b);
        o.text = b->text();
        o.icon = b->icon();
        o.iconSize = b->iconSize();
        return st->subElementRect(QStyle::SE_RadioButtonContents, &o, b);
    }
    if (auto* g = qobject_cast<QGroupBox*>(w)) {
        QStyleOptionGroupBox o;
        o.initFrom(g);
        o.text = g->title();
        o.lineWidth = 1;
        o.midLineWidth = 0;
        o.textAlignment = g->alignment();
        o.subControls = QStyle::SC_GroupBoxFrame | QStyle::SC_GroupBoxLabel;
        if (g->isCheckable()) o.subControls |= QStyle::SC_GroupBoxCheckBox;
        o.features = g->isFlat() ? QStyleOptionFrame::Flat : QStyleOptionFrame::None;
        return st->subControlRect(QStyle::CC_GroupBox, &o, QStyle::SC_GroupBoxLabel, g);
    }
    if (auto* l = qobject_cast<QLabel*>(w)) return l->contentsRect();
    return w->rect();
}
// The drawn label measured inside its text area (inset 1 there; the whole widget at inset 3 otherwise).
inline roll::DrawnLabel textContrast(QWidget* c) {
    const QRect a = textArea(c).intersected(c->rect());
    const bool own = a != c->rect();
    return roll::drawnLabelContrast(grabGrid(c, a), own ? 1 : 3);
}

}  // namespace mgtest
