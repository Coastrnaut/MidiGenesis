# Research: MG-2300

- Decision: show the cause in the existing Play status message, not a new permanent status-bar widget.
  Rationale: the status bar is already crowded (batch L shortened its permanent texts); the Play message is where the
  sound source is already named. Alternatives: a permanent "Sound:" label (rejected: crowding, AI summary elision);
  a dialog (rejected: interrupts playback).
- Decision: use `BackendResolution::fellBack` and `cause` (MG-514) as the only inputs.
  Rationale: the same values drive the Instrument preview banner, so both places agree. Alternative: parse `reason`
  (rejected: carries the "using the original oscillator" suffix and is not structured).
- Decision: test with a library path inside a temporary folder that does not exist.
  Rationale: `FluidSynthLibrary::load` fails without touching any real library; no SoundFont is read; offline.
- Decision: planted fault = the old bracket text ("original oscillator synth" only) fed to the same check.
  Rationale: this is exactly MG-062's passed state for this ask, run on every test run.
