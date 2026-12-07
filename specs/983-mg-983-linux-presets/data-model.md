# Data model: MG-983

- **Configure preset (Linux)**: name `linux-<gcc|clang>[-core]`; inherits `linux-base` (hidden: generator Ninja
  Multi-Config, configurations Debug;Release, condition hostSystemName == Linux, MIDIGENESIS_BUILD_TESTS ON,
  MIDIGENESIS_WARNINGS_AS_ERRORS OFF, CMAKE_SUPPRESS_REGENERATION ON); sets compilers; `binaryDir`
  `${sourceDir}/build/<name>`, `installDir` `${sourceDir}/out/install/<name>`; core: MIDIGENESIS_BUILD_QT OFF, else ON.
- **Build preset**: `<family>-debug|-release` -> configure `<family>`; `<family>-core-debug|-core-release` ->
  `<family>-core`; `<family>-install` -> `<family>`, Release, targets [install].
- **Test preset**: `<family>-debug|-release|-core-debug|-core-release`, output on failure, execution {noTestsAction
  error, jobs 16, timeout 600}; core presets filter exclude name `^(governance|docs)\.`.
- **Forbidden flag list**: six tokens (research.md); one list in fp_flags_test.cmake.
