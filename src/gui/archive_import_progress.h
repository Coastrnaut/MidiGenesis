#pragma once
// MG-3814: File > Import Portable Archive as New Workspace with a progress window. The import runs on a worker thread
// (midigenesis/workspace/import_progress.h names its steps); the window-modal progress window shows the step and the
// percentage as text and offers Cancel (also Escape and the close button) until the import ends. A cancelled import
// leaves nothing behind. Contract: specs/3814-mg-3814-archive-import-progress-cancel/contracts/import-progress.md.
#include <QString>
#include <functional>

#include "midigenesis/workspace/import_progress.h"

class QProgressDialog;
class QWidget;

namespace mg::gui {

// Called on the window's thread after each update of the progress window (tests).
using ImportProgressHook = std::function<void(QProgressDialog&, const ws::ImportProgress&)>;

// Imports and returns the plain message to show: imported, cancelled or refused (no paths). Runs an event loop.
QString importArchiveWithProgress(QWidget* parent, const QString& archive, const QString& target, const ImportProgressHook& hook = {});

}  // namespace mg::gui
