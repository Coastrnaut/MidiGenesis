// MG-402 eliding status label. See fit_label.h.
#include "fit_label.h"

#include <QPainter>
#include <algorithm>
#include <QStyle>
#include <QStyleOption>

namespace mg::gui {

FitLabel::FitLabel(QWidget* parent) : QLabel(parent) {
    setProperty("mgElides", true);  // read by the clip scan (clip_scan.cpp)
    setTextFormat(Qt::PlainText);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

QSize FitLabel::minimumSizeHint() const {
    const QSize full = QLabel::minimumSizeHint();
    const QFontMetrics fm = fontMetrics();
    const int shortest = fm.horizontalAdvance(text().left(4) + QChar(0x2026)) + contentsMargins().left() + contentsMargins().right();
    return {std::min(full.width(), shortest), full.height()};
}

bool FitLabel::elided() const {
    return fontMetrics().horizontalAdvance(text()) > contentsRect().width();
}

void FitLabel::paintEvent(QPaintEvent* e) {
    if (!elided()) {
        QLabel::paintEvent(e);
        return;
    }
    if (toolTip().isEmpty()) setToolTip(text());  // the whole text on hover (the spoken name is the text already)
    QPainter p(this);
    const QRect r = contentsRect();
    const QString shown = fontMetrics().elidedText(text(), Qt::ElideRight, r.width());
    style()->drawItemText(&p, r, int(alignment()), palette(), isEnabled(), shown, foregroundRole());
}

}  // namespace mg::gui
