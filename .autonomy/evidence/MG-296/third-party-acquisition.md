# MG-296 / MG-130: third-party acquisition record (projectM, GLEW)

Owner approval (2026-11-30, quoted from the lead's instruction): "the owner approved installing projectM (LGPL).
Rules: obtain projectM only from its official source (github.com/projectM-visualizer/projectm releases; if no
prebuilt Windows binary exists, build libprojectM from the official source release tag with CMake/MSVC, or use
the official vcpkg port) - verify and record license (LGPL-2.1), version, URLs, SHA-256 BEFORE use. Put
downloads/builds in a new directory outside the repository [...], never commit binaries, presets or textures."

Recorded before first use (2026-11-30). Nothing below is in the repository; the product never downloads anything.
Install root: `%LOCALAPPDATA%\MidiGenesis\third_party\` (outside the repository, no elevation).

## libprojectM 4.1.8 (required component)

| Item | Value |
|---|---|
| Source | https://github.com/projectM-visualizer/projectm/releases/tag/v4.1.8 (latest release, published 2026-10-06) |
| Asset | https://github.com/projectM-visualizer/projectm/releases/download/v4.1.8/libprojectM-4.1.8.tar.gz (1 309 526 bytes) |
| SHA-256 (asset) | `f72135e8b8e5fd807f908537255b41ac7ba4830309265e830cb756535487239e` (matches the digest GitHub publishes for the asset) |
| Prebuilt Windows binary | none in the release (source tarball only) - built from source as the approval allows |
| License | LGPL-2.1 (`LICENSE.txt`/`COPYING`: "GNU LESSER GENERAL PUBLIC LICENSE Version 2.1"; `vcpkg.json`: `LGPL-2.1-only`) |
| Vendored inside the tarball | projectm-eval (MIT, `vendor/projectm-eval/LICENSE.md`), hlslparser (MIT, `vendor/hlslparser/LICENSE`), SOIL2 incl. stb_image (public domain / MIT-style), GLM (MIT) |
| Build | `cmake -G "Visual Studio 18 2026" -A x64 -DBUILD_SHARED_LIBS=ON -DENABLE_PLAYLIST=OFF -DENABLE_SYSTEM_PROJECTM_EVAL=OFF -DENABLE_SDL_UI=OFF -DBUILD_TESTING=OFF` + GLEW include/lib from below; `cmake --build --config Release`; `cmake --install` (MSVC 14.51.36231, CMake 4.4.0) |
| Built library | `%LOCALAPPDATA%\MidiGenesis\third_party\projectm\4.1.8\install\bin\projectM-4.dll`, SHA-256 `e3331b8d18133255a54b12c8691e2679b31b0c405cbb80a6908d86eb8b2b73d3` |
| Presets used | `presets/tests/*.milk` (38 minimal test presets shipped inside the same official tarball, same license), referenced in place, not copied |

## GLEW 2.3.1 (runtime dependency of libprojectM on Windows)

libprojectM's CMakeLists requires `find_package(GLEW REQUIRED)` on Windows; the official vcpkg manifest also lists
`glew` for Windows. GLEW is permissively licensed (no ambiguity), so it is used under the same approval route.

| Item | Value |
|---|---|
| Source | https://github.com/nigels-com/glew/releases/tag/glew-2.3.1 (latest release) |
| Asset | https://github.com/nigels-com/glew/releases/download/glew-2.3.1/glew-2.3.1-win32.zip (2 703 503 bytes, official prebuilt Windows binaries) |
| SHA-256 (asset) | `3792b7bb563d2870ce08491fd3f1147f2fe6a27a43076df475eea7c2b853fd0f` (matches the published digest) |
| License | Modified BSD License + Mesa 3-D License (MIT) + Khronos License (MIT) (`LICENSE.txt`); the GPL text in `doc/` covers only the upstream code generator, not the library |
| Runtime file | `bin/Release/x64/glew32.dll` SHA-256 `a4428b3283ded13b701797d433343eb923d29efe198d27d89e1f3f64f6516427`, copied next to `projectM-4.dll` in the install directory |

## Distribution status

Optional, user-installed, dynamically loaded at a user-configured absolute path, not linked, not distributed,
not committed (no binaries, presets or textures in git).
