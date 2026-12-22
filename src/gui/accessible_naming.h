#pragma once
// MG-529 accessible naming scan: judges the names Qt exposes to assistive technology (QAccessibleInterface Name, which
// the Windows UI Automation bridge reports) for every actionable control in a widget tree. Rules:
//   name.missing   no spoken name
//   name.weak      fewer than 2 characters or no letter
//   name.mnemonic  a single '&' left in the name
//   name.role      the name ends with the control type ("... button"); screen readers add the type themselves
//   name.duplicate two visible, enabled buttons with the same name (case-insensitive) under the same dock or dialog
//   view.name      an item view without a name
//   view.heading   a multi-column view with an empty heading for a visible column
//   dialog.title   a dialog without a window title;  dialog.name: without a spoken name
//   toggle.state   a checkable button or group box whose accessible state is not checkable
//   label.hidden   a label whose explicit accessible name hides its current text
// GUI layer only. Automation: passing the scan is not a screen-reader review (MG-540).
#include <QList>
#include <QString>

class QWidget;

class QLabel;

namespace mg::gui {

struct NamingDefect {
    QString rule;
    QString path;    // owner (dock/dialog objectName or "window") / class:objectName-or-text
    QString name;    // current spoken name
    QString detail;
};

QString spokenName(QWidget* w);
bool isActionable(QWidget* w);

// Naming policy for text labels (label.hidden): an explicit accessible name on a text label replaces its live text for
// screen readers, so the caption moves to the accessible description and the current text becomes the spoken name.
// Labels showing only a pixmap keep their name. Applied by FocusNavigator to every widget of the studio window and its
// dialogs when polished, and by stand-alone studio dialogs in their constructors. Idempotent.
void exposeLabelText(QWidget* w);
void exposeLabelTextTree(QWidget* root);
// MG-2787: a label whose text is over 512 characters (Axe.Windows NameIsReasonableLength) is named by `shortName` and
// its full text becomes the description; shorter text: the label speaks its own text and `shortName` is the
// description. Call after each setText of a label whose text can grow long.
void capLabelName(QLabel* label, const QString& shortName);
// Scans root and its descendants that belong to root's window and are visible in it (raise tabbed docks to scan them).
QList<NamingDefect> namingDefects(QWidget* root);

}  // namespace mg::gui
