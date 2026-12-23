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

KeptEditAnswer askKeptEdit(QWidget* parent, const QString& names, const QString& when, const QString& reason, bool onShownVersion) {
    QMessageBox box(QMessageBox::Question, QObject::tr("Edits that were not saved"),
                    QObject::tr("An earlier session of this song ended with edits that could not be saved."), QMessageBox::NoButton, parent);
    box.setObjectName(QStringLiteral("keptEditBox"));
    box.setTextFormat(Qt::PlainText);  // the names are the person's own words
    const QString effect = onShownVersion
                               ? QObject::tr("Put them back stores them as a new version. Undo takes them out again.")
                               : QObject::tr("The song has other versions since then. Put them back stores the edits on a new branch; the song "
                                             "as it is now does not change.");
    box.setInformativeText(QObject::tr("Edits: %1").arg(names) + QLatin1Char('\n') + QObject::tr("Kept: %1").arg(when) + QLatin1Char('\n') +
                           QObject::tr("Reason: %1").arg(reason) + QStringLiteral("\n\n") + effect + QLatin1Char(' ') +
                           QObject::tr("Keep for later asks again when this song is opened the next time."));
    auto* putBack = box.addButton(QObject::tr("Put them &back"), QMessageBox::AcceptRole);
    auto* file = box.addButton(QObject::tr("Save as a &file..."), QMessageBox::ActionRole);
    auto* later = box.addButton(QObject::tr("&Keep for later"), QMessageBox::RejectRole);
    auto* discard = box.addButton(QObject::tr("&Discard..."), QMessageBox::DestructiveRole);
    putBack->setObjectName(QStringLiteral("keptPutBackButton"));
    file->setObjectName(QStringLiteral("keptSaveFileButton"));
    later->setObjectName(QStringLiteral("keptLaterButton"));
    discard->setObjectName(QStringLiteral("keptDiscardButton"));
    box.setDefaultButton(putBack);
    box.setEscapeButton(later);
    box.exec();
    const QAbstractButton* clicked = box.clickedButton();
    if (clicked == putBack) return KeptEditAnswer::PutBack;
    if (clicked == file) return KeptEditAnswer::SaveFile;
    if (clicked == discard) return KeptEditAnswer::Discard;
    return KeptEditAnswer::Later;
}

bool confirmKeptEditDiscard(QWidget* parent, const QString& names) {
    QMessageBox box(QMessageBox::Warning, QObject::tr("Discard unsaved edits"),
                    QObject::tr("Discard these edits? They are in no version of the song, and this cannot be undone."), QMessageBox::NoButton,
                    parent);
    box.setObjectName(QStringLiteral("keptEditDiscardBox"));
    box.setTextFormat(Qt::PlainText);
    box.setInformativeText(QObject::tr("Edits: %1").arg(names));
    auto* discard = box.addButton(QObject::tr("&Discard"), QMessageBox::DestructiveRole);
    auto* keep = box.addButton(QObject::tr("&Keep"), QMessageBox::RejectRole);
    discard->setObjectName(QStringLiteral("keptConfirmDiscardButton"));
    keep->setObjectName(QStringLiteral("keptConfirmKeepButton"));
    box.setDefaultButton(keep);
    box.setEscapeButton(keep);
    box.exec();
    return box.clickedButton() == discard;
}

}  // namespace mg::gui
