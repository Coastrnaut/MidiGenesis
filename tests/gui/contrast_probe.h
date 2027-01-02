#pragma once
// MG-2587: the rendered-text contrast probe of the theme contrast audit (MG-533), shared by tests/gui/test_contrast_audit.cpp
// and tests/gui/test_mg2587_a11y.cpp. Test-only, header-only.
#include <QHash>
#include <QImage>
#include <QString>
#include <QWidget>
#include <cstdint>

#include "midigenesis/pianoroll/palette.h"

namespace mgtest {

inline mg::roll::Rgba px(QRgb c) { return {std::uint8_t(qRed(c)), std::uint8_t(qGreen(c)), std::uint8_t(qBlue(c)), 255}; }

// Contrast of a control's label as the style actually draws it: the control is rendered (QWidget::grab), the face is
// the most frequent colour inside the control (frame inset), and the text colour is the inner pixel with the highest
// contrast against that face (glyph stems reach the full text colour). Unrounded WCAG ratio.
inline double renderedTextContrast(QWidget* w, QString* detail) {
    const QImage img = w->grab().toImage().convertToFormat(QImage::Format_RGB32);
    const QRect inner = img.rect().adjusted(4, 4, -4, -4);
    QHash<QRgb, int> freq;
    for (int y = inner.top(); y <= inner.bottom(); ++y)
        for (int x = inner.left(); x <= inner.right(); ++x) ++freq[img.pixel(x, y) & 0xFFFFFF];
    QRgb face = 0;
    int best = -1;
    for (auto it = freq.cbegin(); it != freq.cend(); ++it)
        if (it.value() > best) best = it.value(), face = it.key();
    double ratio = 1.0;
    QRgb text = face;
    for (auto it = freq.cbegin(); it != freq.cend(); ++it) {
        const double r = mg::roll::contrastRatio(px(it.key()), px(face));
        if (r > ratio) ratio = r, text = it.key();
    }
    *detail = QString("text #%1 on face #%2").arg(text & 0xFFFFFF, 6, 16, QLatin1Char('0')).arg(face & 0xFFFFFF, 6, 16, QLatin1Char('0'));
    return ratio;
}

}  // namespace mgtest
