// MG-1632: the second question of Discard at the recovery offer (see recovery_prompt.h).
#include "recovery_prompt.h"

#include <QAbstractButton>
#include <QMessageBox>
#include <QPushButton>

namespace mg::gui {

bool confirmJournalDiscard(QWidget* parent) {
    QMessageBox box(QMessageBox::Warning, QObject::tr("Discard recovery journal"),
                    QObject::tr("Discard the autosaved changes? They were never saved, and this cannot be undone."), QMessageBox::NoButton,
                    parent);
    auto* discard = box.addButton(QObject::tr("&Discard"), QMessageBox::DestructiveRole);
    auto* keep = box.addButton(QObject::tr("&Keep"), QMessageBox::RejectRole);
    discard->setObjectName(QStringLiteral("recoveryConfirmDiscard"));
    keep->setObjectName(QStringLiteral("recoveryConfirmKeep"));
    box.setDefaultButton(keep);
    box.setEscapeButton(keep);
    box.exec();
    return box.clickedButton() == discard;
}

}  // namespace mg::gui
