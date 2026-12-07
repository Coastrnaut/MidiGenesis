# Contract: Linux Qt services (MG-990)

| Area | Windows (unchanged) | Linux |
|---|---|---|
| Project lock | LockFileEx on byte 2^40, messages "(Windows error N)" | F_OFD_SETLK on byte 2^40; io errors "(<strerror text>)"; same diagnosis text |
| Probe | read-only open, shared lock, released at once | O_RDONLY open (ENOENT: "No session holds the workspace."), F_RDLCK test, released at once |
| FluidSynth load | `.dll`, PE x64 check, LoadLibraryExW | `.so[.n]`, ELF64 x86-64 ET_DYN check, dlopen RTLD_NOW\|RTLD_LOCAL |
| FluidSynth errors | unchanged | not_configured; relative or missing or wrong name: `fluidsynth.library_missing` ("... (expected an existing .so file)"); bad image: `fluidsynth.load_failed` ("the FluidSynth library could not be loaded: not a Linux x86-64 shared library (...)"); dlopen failure: `fluidsynth.load_failed` with the loader text |
| projectM load | `.dll`, PE check | relative: `projectm.path_not_absolute`; missing: `projectm.not_found`; wrong name or image: `projectm.not_a_library` ("... is not a Linux shared library (ELF x86-64 image with a .so name)"); dlopen failure: `projectm.load_failed` |
| projectM initGlew | glew32.dll | "not_loaded" |
| Sandbox | AppContainer job | `sandbox.unavailable` (unchanged) |
| Native MIDI | WinMM | apiName "none", no devices, `midi.device_missing` (unchanged) |
