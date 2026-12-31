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
    if (s.notStored && s.leftovers.isEmpty())
        said << QObject::tr("The withdrawal could not be recorded: %1. The consents were removed from the files of this studio, and in this window nothing "
                            "is sent without a new yes. An approved song batch, or another MidiGenesis program that is open, may still use the old "
                            "consent, also after a restart. When the cause is gone, press the button again.")
                    .arg(*s.notStored);
    else if (s.notStored)
        said << QObject::tr("The consent could not be taken back for good: %1. In this window nothing is sent without a new yes. After a restart, or in another "
                            "MidiGenesis program, the old consent may still count. When the cause is gone, press the button again.")
                    .arg(*s.notStored);
    else
        said << (s.hadConsent ? s.taken : QObject::tr("There was no consent to take back."));
    if (!s.notStored && !s.leftovers.isEmpty())
        said << QObject::tr("An old entry could not be removed from %1. This version no longer uses it; an older version of MidiGenesis might.")
                    .arg(s.leftovers.join(QStringLiteral(", ")));
    if (s.stopped) said << QObject::tr("A running request in this window was stopped. It may be charged, and it is not sent again. A request already on its way in "
                                         "another MidiGenesis program is not stopped; it is the last one that program sends without a new yes.");
    if (s.songBatchRuns) said << QObject::tr("The song batch ends before its next song.");
    if (s.batchAtProvider)
        said << QObject::tr("A batch is still with the provider. You can still ask for its answers; the window asks for your consent first.");
    return said.join(QLatin1Char(' '));
}

void sayOn(QLabel* line, const QString& text) {
    line->setText(text);
    // A name of its own hides the text from a screen reader. In the window the line has none (exposeLabelText): its text is read already.
    if (!line->accessibleName().isEmpty()) line->setAccessibleDescription(text);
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
        found.approved = found.approved || running ||
                         (!runFolder.isEmpty() && (QFileInfo::exists(runFolder + QStringLiteral("/consent.json")) || QFileInfo::exists(runFolder + QStringLiteral("/consent-after-take-over.json"))));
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
