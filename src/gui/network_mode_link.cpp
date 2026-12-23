// MG-4279. See network_mode_link.h.
#include "network_mode_link.h"

#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QDialog>
#include <QPointer>
#include <QScrollArea>
#include <QStackedWidget>
#include <QTabWidget>
#include <QTimer>

#include "mainwindow.h"
#include "panels.h"
#include "settings_window.h"

namespace mg::gui {

namespace {
MainWindow* studioOf(QWidget* from) {
    for (QWidget* p = from; p; p = p->parentWidget())
        if (auto* w = qobject_cast<MainWindow*>(p)) return w;
    for (QWidget* top : QApplication::topLevelWidgets())  // a window without a parent
        if (auto* w = qobject_cast<MainWindow*>(top); w && w->isVisible()) return w;
    return nullptr;
}

void bringForward(MainWindow* studio) {
    auto* list = studio->models() ? studio->models()->findChild<QComboBox*>(QStringLiteral("networkMode")) : nullptr;
    if (!list) return;
    if (auto* settings = qobject_cast<SettingsWindow*>(list->window())) (void)settings->openEntry(QStringLiteral("ai.providers"));
    else studio->showPanel(QStringLiteral("dockModels"));
    // Every page and tab around the list to the front, and the list scrolled into view.
    for (QWidget *child = list, *p = list->parentWidget(); p; child = p, p = p->parentWidget()) {
        if (auto* pages = qobject_cast<QStackedWidget*>(p); pages && pages->indexOf(child) >= 0) {
            auto* tabs = qobject_cast<QTabWidget*>(pages->parentWidget());
            if (tabs) tabs->setCurrentWidget(child);
            else pages->setCurrentWidget(child);
        }
    }
    // The page just brought forward is laid out first; before that its scroll areas do not know where the list is.
    QCoreApplication::sendPostedEvents(nullptr, QEvent::LayoutRequest);
    for (QWidget* p = list->parentWidget(); p; p = p->parentWidget())
        if (auto* scroll = qobject_cast<QScrollArea*>(p)) scroll->ensureWidgetVisible(list);
    list->window()->raise();
    list->window()->activateWindow();
    list->setFocus(Qt::OtherFocusReason);
}
}  // namespace

bool showNetworkModeSetting(QWidget* from) {
    MainWindow* studio = studioOf(from);
    if (!studio) return false;
    if (auto* dialog = from ? qobject_cast<QDialog*>(from->window()) : nullptr; dialog && dialog->isModal()) dialog->reject();
    // After the click has ended: the dialog that holds the button may be gone by then.
    QTimer::singleShot(0, studio, [studio] { bringForward(studio); });
    return true;
}

NetworkModeButton::NetworkModeButton(QWidget* parent) : QPushButton(tr("Open the &network mode setting"), parent) {
    setAccessibleName(tr("Open the network mode setting"));
    setToolTip(tr("Shows the network mode list in the Models panel. Nothing is changed until you choose another mode there."));
    setAutoDefault(false);
    hide();
    connect(this, &QPushButton::clicked, this, [this] { (void)showNetworkModeSetting(this); });
}

void NetworkModeButton::follow(const QString& status) { setVisible(status.contains(QLatin1String("net.local_only"))); }

}  // namespace mg::gui
