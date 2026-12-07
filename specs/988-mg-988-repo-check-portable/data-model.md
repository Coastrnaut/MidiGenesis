# Data model: MG-988

- Host rule (cmake/host_platform.cmake): `MG_HOST_WINDOWS` (ON/OFF), `MG_HOST_EXE` (`.exe` | empty),
  `MG_HOST_PRESET_FAMILY` (`windows-msvc` | `linux-gcc`), from `CMAKE_HOST_WIN32` unless `MG_SIMULATE_HOST` is
  `windows` or `posix` (anything else: FATAL_ERROR).
- Offline probe Row (offline_probe_os.h, unchanged): proto, local/remote address and port, state, pid.
- Gate step commands: Windows text unchanged; POSIX `cmake --preset linux-gcc`, `cmake --build --preset
  linux-gcc-release -j N`, `ctest --preset linux-gcc-release`, core: `linux-gcc-core`, `linux-gcc-core-release`.
