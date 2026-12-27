// MG-2557: tab bars that mark the current tab (see marked_tabs.h).
#include "marked_tabs.h"

#include <QPainter>

namespace mg::gui {

void MarkedTabBar::paintEvent(QPaintEvent* e) {
    QTabBar::paintEvent(e);
    const int i = currentIndex();
    if (i < 0 || !isTabVisible(i)) return;
    const QRect r = tabRect(i);
    if (r.isEmpty()) return;
    QRect mark;
    switch (shape()) {
        case QTabBar::RoundedSouth:
        case QTabBar::TriangularSouth: mark = QRect(r.left(), r.top(), r.width(), kMarkWidth); break;
        case QTabBar::RoundedWest:
        case QTabBar::TriangularWest: mark = QRect(r.right() - kMarkWidth + 1, r.top(), kMarkWidth, r.height()); break;
        case QTabBar::RoundedEast:
        case QTabBar::TriangularEast: mark = QRect(r.left(), r.top(), kMarkWidth, r.height()); break;
        default: mark = QRect(r.left(), r.bottom() - kMarkWidth + 1, r.width(), kMarkWidth); break;
    }
    QPainter p(this);
    p.fillRect(mark, palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::Highlight));
}

MarkedTabWidget::MarkedTabWidget(QWidget* parent) : QTabWidget(parent) { setTabBar(new MarkedTabBar(this)); }

}  // namespace mg::gui
