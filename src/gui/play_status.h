#pragma once
// MG-2300 (extends MG-062): the studio window's Play status names the active sound source and, when a configured or
// selected FluidSynth could not be used, why the original oscillator plays instead. The cause stays on screen only.
#include <QString>

#include "midigenesis/qt/fluidsynth_loader.h"

namespace mg::gui {

// "<describe> (FluidSynth <version>)", "<describe> (original oscillator synth)" or, on a fallback,
// "<describe> (original oscillator synth; FluidSynth cannot be used: <cause>)".
QString playStatusText(const QString& describe, const qt::BackendResolution& r);

}  // namespace mg::gui
