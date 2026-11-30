# Third-party notices

MidiGenesis is MIT licensed (see `LICENSE`). Binary packages contain the following unmodified
third-party runtime components. They are dynamically linked and can be replaced by the user.

| Component | Version | License | Where | Source |
|---|---|---|---|---|
| Qt (Core, Gui, Widgets, Network, Multimedia, Sql, Svg as deployed) | 6.11.1 | LGPL-3.0-only | `bin/Qt6*.dll`, `plugins/` | https://download.qt.io/official_releases/qt/ |
| FFmpeg libraries bundled by Qt Multimedia (avcodec, avformat, avutil, swresample, swscale) | 7.1.3 (as shipped with Qt 6.11.1) | LGPL-2.1-or-later (Qt's LGPL build) | `bin/av*.dll`, `bin/sw*.dll` | https://code.qt.io/cgit/qt/qtmultimedia.git and https://ffmpeg.org |
| SQLite (inside the Qt `qsqlite` driver) | as shipped with Qt 6.11.1 | SQLite Blessing (public-domain dedication) | `plugins/sqldrivers/` | https://sqlite.org |
| Microsoft Visual C++ runtime | 14.51 | Microsoft redistribution terms (VC++ redistributable) | `bin/vcruntime140*.dll`, `bin/msvcp140*.dll`, `bin/concrt140.dll` | Visual Studio |

LGPL obligations: Qt and FFmpeg are used as shared libraries without modification; users may
replace the DLLs with compatible builds. Full license texts ship in `share/midigenesis/licenses/`
(`Qt-LICENSE-LGPL3-GPL3.txt`, `FFmpeg-LGPL-2.1-or-later.txt`); attributions for the third-party code
bundled inside Qt (zlib, PCRE2, FreeType, HarfBuzz, libpng, libjpeg, md4c, FFmpeg parts and others) are
in `Qt-third-party-attributions.html` (GNU FDL 1.3, text in `GNU-FDL-1.3.txt`). Upstream source is
linked above; how corresponding source is offered for a public release is an open owner action
(see `review-register.md`).

Not included: no SoundFonts, samples, model weights or datasets are shipped. Optional components
need explicit owner approval.

Optional, user-installed, not distributed (MG-296): the optional `midigenesis_visualhost` developer tool can
load a libprojectM 4.x library (LGPL-2.1-only, https://github.com/projectM-visualizer/projectm) that the user
installed separately, from an absolute path the user supplies, at runtime. MidiGenesis does not link, bundle,
download or redistribute projectM, its presets, or its Windows runtime dependency GLEW (Modified BSD + MIT,
https://github.com/nigels-com/glew); the user can replace or remove them at any time. Versions verified on the
development host: libprojectM 4.1.8, GLEW 2.3.1 (see `dependencies.json`).
