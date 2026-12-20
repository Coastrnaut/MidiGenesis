# Data Model: Build guide commands checked (MG-3784)

- **Build block**: fence start line, info words, host list (from `host=`), its build commands. Valid when the host list
  is non-empty and every name is windows, linux or macos.
- **Build command**: line number, program (`cmake`, `ctest`, `cpack`), mode (configure, build, test, package,
  workflow, script, install), preset name, target names, script path, `-D` variable names.
- **Known names**: preset names per kind (from `CMakePresets.json`), target names (from the CMake files), script texts.
- **Defect**: class (`HOST`, `PRESET`, `TARGET`, `SCRIPT`, `OPTION`), line, text. Printed as
  `DEFECT docs/guides/build.md:<line> <CLASS> <text>`.
