#pragma once
// MG-2213: the warning shown before a tempo, metre or key change that reaches locked material is committed. A standard
// warning box with the plain-text list, "Change anyway" and "Cancel"; Cancel is the default and the Escape button.
#include <QMessageBox>
#include <QString>

namespace mg::gui {

// The box, not shown. Object name lockWarningBox; the Change anyway button is objectName lockWarningChange.
QMessageBox* makeLockWarningBox(QWidget* parent, const QString& warning);
// Shows the box modally; true = change anyway.
bool askLockWarning(QWidget* parent, const QString& warning);

}  // namespace mg::gui
