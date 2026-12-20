// MG-1660: bring a floating dock that lies outside every screen back into the main window.
#include "dock_reach.h"

#include <QDockWidget>
#include <QGuiApplication>
#include <QMainWindow>
#include <QScreen>

namespace mg::gui {
namespace {
std::function<QList<QRect>()>& areasOverride() {
    static std::function<QList<QRect>()> f;
    return f;
}
}  // namespace

void setUsableScreenAreasForTest(std::function<QList<QRect>()> areas) { areasOverride() = std::move(areas); }

QList<QRect> usableScreenAreas() {
    if (areasOverride()) return areasOverride()();
    QList<QRect> out;
    for (const QScreen* s : QGuiApplication::screens())
        if (s) out.push_back(s->availableGeometry());
    return out;
}

bool dockOutOfReach(const QDockWidget* dock) {
    if (!dock || !dock->isFloating()) return false;
    const QRect frame = dock->frameGeometry();
    for (const QRect& r : usableScreenAreas())
        if (r.intersects(frame)) return false;
    return true;
}

bool bringDockIntoReach(QMainWindow* window, QDockWidget* dock) {
    if (!window || !dockOutOfReach(dock)) return false;
    const Qt::DockWidgetArea area = window->dockWidgetArea(dock);
    dock->setFloating(false);
    if (area == Qt::NoDockWidgetArea || window->dockWidgetArea(dock) == Qt::NoDockWidgetArea)
        window->addDockWidget(Qt::RightDockWidgetArea, dock);
    return true;
}

}  // namespace mg::gui
