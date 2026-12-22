#pragma once
// Default routes of the catalogue command palette (MG-598): how an "Open panel" entry opens its panel and how a
// "Settings" entry opens its settings place today. MG-597 (Panels tab) and MG-601 (Settings window) replace them with
// CommandPalette::setPanelRoute / setSettingsRoute; these defaults use the window's existing commands, docks and tabs.
// Opening a panel or a setting sends nothing and changes no song state.
#include <QString>

#include "midigenesis/shell/ia_catalogue.h"
#include "midigenesis/shell/palette.h"

class QAction;
class QWidget;

namespace mg::gui {

class MainWindow;

// Why `item` (a panel) cannot be opened in this window now; empty when it can. A panel is openable through one of the
// commands it covers (its own reason when that command is disabled), its dock, its tab inside its dock (page property
// "mgTab" or "roleView"), a covered dock, or a placed widget of its class.
QString panelUnavailableReason(MainWindow& w, const mg::shell::IaItem& item);

// Opens the panel the default way (same resolution as panelUnavailableReason); false when nothing was opened.
bool openPanelDefault(MainWindow& w, const mg::shell::IaItem& item);

// MG-2789: the widget an opened panel shows (Review hub view, dock, current tab page or placed widget of its class), by
// the same resolution as openPanelDefault; null when there is none.
QWidget* panelWidget(MainWindow& w, const mg::shell::IaItem& item);

// Opens a settings entry the default way: a command runs as its menu item; a panel opens as above; a dialog runs the
// catalogue command with the same keyboard path in this shell; otherwise the section's place (ai: AI setup panel,
// audio_midi: Sound panel, keyboard: keyboard shortcuts, advanced: storage and cleanup).
bool openSettingDefault(MainWindow& w, const mg::shell::PaletteEntry& entry);

// Runs a window command exactly as its menu item does (dispatcher command with source "search" when registered, else
// the QAction); false when the command does not exist or is disabled.
bool runWindowCommand(MainWindow& w, const QString& id);

}  // namespace mg::gui
