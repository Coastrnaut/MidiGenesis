// MG-2300: Play status text of the studio window (contracts/play-status.md of the feature).
#include "play_status.h"

#include <QCoreApplication>

namespace mg::gui {

QString playStatusText(const QString& describe, const qt::BackendResolution& r) {
    const auto tr = [](const char* s) { return QCoreApplication::translate("MainWindow", s); };
    if (r.usingFluidSynth) return tr("%1 (%2)").arg(describe, tr("FluidSynth %1").arg(r.fluidVersion));
    if (!r.fellBack) return tr("%1 (%2)").arg(describe, tr("original oscillator synth"));
    const QString cause = r.cause.isEmpty() ? r.reason : r.cause;
    return tr("%1 (original oscillator synth; FluidSynth cannot be used: %2)").arg(describe, cause);
}

}  // namespace mg::gui
