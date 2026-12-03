# Quickstart: MG-636 validation

Prerequisites: Release build (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 16`) and
the core build (`cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-release -j 16`).

1. Fallback demo (acceptance 1 and 3): compile a plan with an `af_*` engine on a 2-bar intro
   (`midigenesis mgl compile tests/fixtures/mgl/robustness/short_intro.mgl --out x.mid` or the core check);
   expect success and one `warning mgl.compile.engine_fallback` naming INTRO, the track, the engine, the fallback
   and the reason.
2. Strict mode: the compiler unit test compiles the same failing plan with `engineFallback=false` and expects
   `mgl.compile.engine_failed`.
3. Catalogue limits (acceptance 2): `midigenesis catalog af_rondo` prints `min_section_bars=` and
   `min_register_span=`; `ctest --preset windows-msvc-release -R catalog.engine_limits` checks the page is fresh.
4. Byte identity: `ctest -R "mgl|corpus|catalog|generators"` pass unchanged; fixtures.json unchanged.
5. Core: `ctest --preset windows-msvc-core-release -R core.engine_robustness`.
