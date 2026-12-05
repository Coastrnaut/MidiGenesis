# Quickstart: MG-856 (R6-281)

1. `cmake --preset windows-msvc` and build `windows-msvc-release`.
2. Count check: `ctest --preset windows-msvc-release -N -R "^(governance\.qt_attribution|governance\.sbom|governance\.distribution|governance\.r6_install_without_python|governance\.r6_repo_check_batch_parity)"` gives 5.
3. Run those tests; all pass.
4. Install without Python: `cmake -E env PATH=<cmake bin dir> cmake --install build/windows-msvc --config Release --prefix out/stage`
   writes `share/midigenesis/licenses/Qt-third-party-attributions.html`.
5. `cmake -DMG_PKG_PREFIX=out/stage -DMG_PKG_MANIFEST=out/package-manifest.json -P cmake/check_package.cmake` exits 0.
6. `build/windows-msvc/Release/mg_repo_check sbom --package out/stage --out out/sbom.spdx.json` exits 0.
