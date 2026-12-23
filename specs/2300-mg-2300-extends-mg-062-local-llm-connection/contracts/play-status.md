# Contract: Play status text (studio window)

| Resolution | Status text |
|---|---|
| FluidSynth in use | `<describe> (FluidSynth <version>)` (unchanged) |
| oscillator, no fallback | `<describe> (original oscillator synth)` (unchanged) |
| fell back | `<describe> (original oscillator synth; FluidSynth cannot be used: <cause>)` |

A Play refusal keeps its existing message. CTest `backlog.r8_027.ac01` checks rows 2 and 3 and a planted row-2 text on
a fallback.
