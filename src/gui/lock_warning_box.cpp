// MG-2213 lock warning box. See lock_warning_box.h.
#include "lock_warning_box.h"

#include <QAbstractButton>
#include <QPushButton>

namespace mg::gui {

QMessageBox* makeLockWarningBox(QWidget* parent, const QString& warning) {
    auto* box = new QMessageBox(QMessageBox::Warning, QMessageBox::tr("Locked material affected"), warning, QMessageBox::NoButton, parent);
    box->setObjectName(QStringLiteral("lockWarningBox"));
    box->setTextFormat(Qt::PlainText);
    box->setAccessibleName(QMessageBox::tr("Locked material affected"));
    box->setAccessibleDescription(warning);
    QPushButton* change = box->addButton(QMessageBox::tr("Change &anyway"), QMessageBox::AcceptRole);
    change->setObjectName(QStringLiteral("lockWarningChange"));
    change->setAccessibleName(QMessageBox::tr("Change anyway"));
    QPushButton* cancel = box->addButton(QMessageBox::Cancel);
    cancel->setAccessibleName(QMessageBox::tr("Cancel"));
    box->setDefaultButton(cancel);
    box->setEscapeButton(cancel);
    return box;
}

bool askLockWarning(QWidget* parent, const QString& warning) {
    QMessageBox* box = makeLockWarningBox(parent, warning);
    box->exec();
    const bool change = box->clickedButton() && box->clickedButton()->objectName() == QStringLiteral("lockWarningChange");
    box->deleteLater();
    return change;
}

}  // namespace mg::gui
