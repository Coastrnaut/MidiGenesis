#include "withdrawal_message.h"

#include <QAccessible>
#include <QApplication>
#include <QFileInfo>
#include <QLabel>
#include <QObject>

#include "factory_ask_view.h"
#include "factory_panel.h"
#include "factory_run_page.h"

namespace mg::gui {

QString withdrawalText(const WithdrawalSaid& s) {
    QStringList said;
    if (s.notStored) said << QObject::tr("What is not saved: %1").arg(QStringLiteral("%1 (%2).").arg(s.button, *s.notStored));
    else if (!s.taken.isEmpty()) said << s.taken;
    if (!s.leftovers.isEmpty()) said << QObject::tr("Could not be deleted: %1.").arg(s.leftovers.join(QStringLiteral(", ")));
    return said.join(QLatin1Char(' '));
}

void sayOn(QLabel* line, const QString& text) {
    line->setText(text);
    line->setAccessibleDescription(text);  // the line has a name of its own, which would hide its text from a screen reader
    line->setVisible(!text.isEmpty());
    if (text.isEmpty() || !QAccessible::isActive()) return;
    QAccessibleAnnouncementEvent ev(line, text);
    ev.setPoliteness(QAccessible::AnnouncementPoliteness::Assertive);
    QAccessible::updateAccessibility(&ev);
}

SongBatches songBatchesHere() {
    SongBatches found;
    const auto look = [&found](bool running, const QString& runFolder) {
        found.running = found.running || running;
        found.approved = found.approved || running || (!runFolder.isEmpty() && QFileInfo::exists(runFolder + QStringLiteral("/consent.json")));
    };
    const auto all = QApplication::allWidgets();
    for (QWidget* w : all) {
        if (const auto* page = qobject_cast<FactoryRunPage*>(w)) look(page->running(), {});
        else if (const auto* view = qobject_cast<FactoryAskView*>(w)) look(view->running(), view->runDir());
        else if (const auto* panel = qobject_cast<FactoryPanel*>(w)) look(false, panel->runDir());
    }
    return found;
}

}  // namespace mg::gui
