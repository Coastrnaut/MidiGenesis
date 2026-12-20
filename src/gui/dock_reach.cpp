// MG-1660: bring a floating dock that lies outside every screen back into the main window.
#include "dock_reach.h"

#include <QDockWidget>
#include <QGuiApplication>
#include <QMainWindow>
#include <QScreen>

namespace mg::gui {

bool dockOutOfReach(const QDockWidget* dock) {
    if (!dock || !dock->isFloating()) return false;
    const QRect frame = dock->frameGeometry();
    const auto screens = QGuiApplication::screens();
    for (const QScreen* s : screens)
        if (s && s->availableGeometry().intersects(frame)) return false;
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
