# Contract: cmake/build_timing.cmake additions

```
cmake -DPRESET=<windows-msvc|windows-msvc-core|windows-msvc-ninja|timing-ninja-release|linux-gcc|linux-clang|macos-appleclang>
      -DBINARY_DIR=<new dir> -DLABEL=<name> -DOUT_DIR=<dir> [-DSTEPS=...]
      [-DEDIT_FILE=<src rel> -DEDIT_OUTPUT=<binary rel>]
      [-DSKETCH_COMMAND=<exe;args> -DSKETCH_OUTPUTS=<f;...>] [-DVARIANT_COMMAND=.. -DVARIANT_OUTPUTS=..]
      [-DEXPORT_COMMAND=.. -DEXPORT_OUTPUTS=..] [-DTOKEN_DIR=<dir>|NONE] -P cmake/build_timing.cmake
```
New steps: `warm-rebuild`, `edit`, `generate-sketch`, `generate-variant`, `generate-export`.
Writes `<OUT_DIR>/<LABEL>.json` (unchanged fields) and `<OUT_DIR>/<LABEL>.manifest.json`.
Messages: `stale edit sample`, `missing output <path>`, refusals `edit needs EDIT_FILE and EDIT_OUTPUT`,
`<step> needs <VAR>_COMMAND`. Exit 0/1/2 as before.
CTest: `governance.r8_build_timing_fixture`.
