// MG-1632: recovery questions (see recovery_prompt.h).
#include "recovery_prompt.h"

#include <QAbstractButton>
#include <QFileDialog>
#include <QMessageBox>
#include <QPushButton>

#include "midigenesis/workspace/startup_recovery.h"

namespace mg::gui {

JournalOffer askJournalOffer(QWidget* parent) {
    QMessageBox box(QMessageBox::Question, QObject::tr("Recover"),
                    QObject::tr("A recovery journal was found. Restore the last autosaved state?"), QMessageBox::NoButton, parent);
    box.setInformativeText(QObject::tr("Keep for later leaves the journal as it is and offers it again at the next start."));
    auto* restore = box.addButton(QObject::tr("&Restore"), QMessageBox::AcceptRole);
    auto* keep = box.addButton(QObject::tr("&Keep for later"), QMessageBox::RejectRole);
    auto* discard = box.addButton(QObject::tr("&Discard..."), QMessageBox::DestructiveRole);
    restore->setObjectName(QStringLiteral("recoveryRestore"));
    keep->setObjectName(QStringLiteral("recoveryKeep"));
    discard->setObjectName(QStringLiteral("recoveryDiscard"));
    box.setDefaultButton(restore);
    box.setEscapeButton(keep);  // Escape and the close button keep the journal
    box.exec();
    if (box.clickedButton() == restore) return JournalOffer::Restore;
    if (box.clickedButton() == discard) return confirmJournalDiscard(parent) ? JournalOffer::Discard : JournalOffer::Keep;
    return JournalOffer::Keep;
}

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

StudioDocument::RecoveryChoice askWorkspaceRecovery(QWidget* parent, const ws::RecoveryScan& scan) {
    QMessageBox box(QMessageBox::Warning, QObject::tr("Recover song"), QObject::tr("The last session of this song did not close normally."),
                    QMessageBox::NoButton, parent);
    QString details;
    for (const auto& r : scan.reasons) details += QString::fromStdString(r) + "\n";
    box.setInformativeText(details + QObject::tr("Recover keeps every stored version and draft; nothing is sent."));
    auto* recover = box.addButton(QObject::tr("&Recover"), QMessageBox::AcceptRole);
    auto* readOnly = box.addButton(QObject::tr("Open &read-only"), QMessageBox::RejectRole);
    auto* exportBtn = box.addButton(QObject::tr("&Export..."), QMessageBox::ActionRole);
    recover->setObjectName(QStringLiteral("workspaceRecover"));
    readOnly->setObjectName(QStringLiteral("workspaceReadOnly"));
    exportBtn->setObjectName(QStringLiteral("workspaceExport"));
    box.setDefaultButton(recover);
    box.setEscapeButton(readOnly);  // MG-1632: Escape and the close button write nothing
    box.exec();
    if (box.clickedButton() == readOnly) return {ws::RecoveryAction::OpenReadOnly, {}};
    if (box.clickedButton() == exportBtn) {
        const QString p = QFileDialog::getSaveFileName(parent, QObject::tr("Export song"), QString(), QObject::tr("MidiGenesis projects (*.mgproj)"));
        if (!p.isEmpty()) return {ws::RecoveryAction::Export, p};
        return {ws::RecoveryAction::OpenReadOnly, {}};
    }
    if (box.clickedButton() == recover) return {ws::RecoveryAction::Recover, {}};
    return {ws::RecoveryAction::OpenReadOnly, {}};
}

}  // namespace mg::gui
