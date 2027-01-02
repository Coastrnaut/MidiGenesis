# Third-party notices

MidiGenesis is MIT licensed (see `LICENSE`). Binary packages contain the following unmodified
third-party runtime components. They are dynamically linked and can be replaced by the user.

| Component | Version | License | Where | Source |
|---|---|---|---|---|
| Qt (Core, Gui, Widgets, Network, Multimedia, Sql, Concurrent, Svg, OpenGL, OpenGLWidgets as deployed) | 6.11.1 | LGPL-3.0-only | `bin/Qt6*.dll`, `plugins/` | https://download.qt.io/official_releases/qt/ |
| FFmpeg libraries bundled by Qt Multimedia (avcodec, avformat, avutil, swresample, swscale) | 7.1.3 (as shipped with Qt 6.11.1) | LGPL-2.1-or-later (Qt's LGPL build) | `bin/av*.dll`, `bin/sw*.dll` | https://code.qt.io/cgit/qt/qtmultimedia.git and https://ffmpeg.org |
| SQLite (inside the Qt `qsqlite` driver) | as shipped with Qt 6.11.1 | SQLite Blessing (public-domain dedication) | `plugins/sqldrivers/` | https://sqlite.org |
| Microsoft Visual C++ runtime | 14.51 | Microsoft Visual Studio distributable-code terms (unmodified files from `VC\redist`) | `bin/vcruntime140*.dll`, `bin/msvcp140*.dll`, `bin/concrt140.dll` | Visual Studio (Microsoft.VC145.CRT) |

## Qt and FFmpeg (LGPL): relinking and corresponding source

- **Dynamic linking.** Qt 6.11.1 and the FFmpeg n7.1.3 libraries bundled by Qt Multimedia are dynamically linked:
  they ship as separate DLLs in `bin/` and `plugins/`; nothing from them is statically linked into MidiGenesis.
- **Unmodified.** The DLLs are the unmodified binaries of the official Qt 6.11.1 open-source installation
  (Qt's LGPL FFmpeg build: no GPL or nonfree configure options).
- **Replacing and relinking.** You may replace the Qt and FFmpeg DLLs with your own compatible builds (same major
  version, MSVC x64 ABI) or relink MidiGenesis against them; MidiGenesis loads whatever compatible DLLs are next to
  its executables. No key, signature or installer data is needed to run with replaced DLLs.
- **License texts.** Full license texts ship in `share/midigenesis/licenses/`: `Qt-LICENSE-LGPL3-GPL3.txt`
  (LGPL-3.0 and GPL-3.0), `FFmpeg-LGPL-2.1-or-later.txt`; attributions for the third-party code bundled inside Qt
  (zlib, PCRE2, FreeType, HarfBuzz, libpng, libjpeg, md4c, FFmpeg parts and others), with their copyright notices
  and full license texts, are in `Qt-third-party-attributions.html`, generated from the shipped Qt DLLs and plugins
  and the Qt documentation (text from the Qt documentation: GNU FDL 1.3, in `GNU-FDL-1.3.txt`).
- **Upstream source.** Qt 6.11.1 source: https://download.qt.io/official_releases/qt/ (and
  https://code.qt.io for Qt's FFmpeg build scripts); FFmpeg n7.1.3 source: https://ffmpeg.org.
- **Corresponding-source mechanism.** Corresponding source for these exact versions is provided through the
  written offer below (owner decision OD-1 of 2026-11-30, recorded in `packaging-review.md`). Publication of
  binary packages is on hold (owner decision OD-4).

## Written offer for corresponding source (Qt and FFmpeg)

For at least three years from the last distribution of the binary package by the MidiGenesis project, the
project offers to any third party the complete corresponding source code of the exact versions of the
LGPL-licensed libraries shipped in that package: Qt 6.11.1 and FFmpeg n7.1.3 (as built and bundled by Qt
Multimedia, including Qt's FFmpeg build scripts), for a charge no more than the cost of physically performing
source distribution. To request it, open an issue in the project's GitHub repository,
https://github.com/Coastrnaut/MidiGenesis, naming the MidiGenesis package version you received. The upstream
locations above remain available as well; this offer does not depend on them.

Not included: no SoundFonts, samples, model weights or datasets are shipped. Optional components
need explicit owner approval.

## Statistics made from research data sets

`resources/analysis/statistics/genre-statistics.json` holds only summary numbers per genre, measured on 22,202 MIDI files
of the Lakh MIDI Dataset (Raffel 2016, Creative Commons Attribution 4.0, https://colinraffel.com/projects/lmd/) and
GigaMIDI (Lee et al. 2025, Creative Commons Attribution-NonCommercial 4.0); it holds no notes and no songs. Artist names came from the Million Song Dataset
(Bertin-Mahieux et al. 2011, http://millionsongdataset.com/, licence not stated by the source), genre labels from the tagtraum annotations (Schreiber 2015)
and the Last.fm tags, both for non-commercial research only. The MIT license of MidiGenesis covers our own code and does
not change the terms of these data sets.

## External services (user-side terms, nothing shipped)

- **Anthropic Claude API** (optional, opt-in with consent): you use your own API key under your own agreement
  with Anthropic. MidiGenesis ships no key, key file or account data.
- **LM Studio with a local model such as Qwen** (optional): LM Studio and any model are installed by you and used
  under their own terms and licenses; MidiGenesis connects only to the localhost endpoint you configure and never
  ships or downloads model weights. Tested example: `qwen/qwen3.8-27b` in LM Studio; its official model card
  (https://huggingface.co/Qwen/Qwen3.8-27B) states the license Apache-2.0.

Optional, user-installed, not distributed (MG-296): the optional `midigenesis_visualhost` developer tool can
load a libprojectM 4.x library (LGPL-2.1-only, https://github.com/projectM-visualizer/projectm) that the user
installed separately, from an absolute path the user supplies, at runtime. MidiGenesis does not link, bundle,
download or redistribute projectM, its presets, or its Windows runtime dependency GLEW (Modified BSD + MIT,
https://github.com/nigels-com/glew); the user can replace or remove them at any time. Versions verified on the
development host: libprojectM 4.1.8, GLEW 2.3.1 (see `dependencies.json`).

## Optional, user-installed, not distributed

MidiGenesis can use these components when the user installs them and configures their paths in the
studio (Instrument preview > Audio backend). They are not part of any MidiGenesis package, are never
downloaded by MidiGenesis, and are not linked at build time; the FluidSynth library is loaded at run time
and can be replaced by the user.

| Component | Version reviewed | License | Source |
|---|---|---|---|
| FluidSynth (libfluidsynth-3.dll; its official Windows zip also contains SDL3 under the zlib license and libsndfile under LGPL-2.1-or-later) | 2.6.3 | LGPL-2.1-or-later | https://github.com/FluidSynth/fluidsynth/releases |
| FluidR3_GM General MIDI SoundFont (Frank Wen) | 3.1 (Debian package 3.1-5.3) | MIT | https://packages.debian.org/trixie/fluid-soundfont-gm |

A SoundFont is used only when its SHA-256 has an approved entry in a SoundFont manifest; see
`docs/guides/instrument-preview.md` and `docs/lab/engineering/licenses-review/review-register.md` (rows 14 and 15).

## Development and test-time dependencies (not shipped)

- **libxml2** (MIT, https://gitlab.gnome.org/GNOME/libxml2): libxml2 is not shipped. It is used only by the development
  tool `mg_musicxml_xsd` (tools/musicxml_xsd, MG-860) that validates exported MusicXML against the official MusicXML
  4.0 schema in the test suite. The build finds it with `find_package(LibXml2)` when a developer has installed it and
  never downloads or installs it; no libxml2 file is part of the binary package. Without it the MusicXML schema tests
  are reported as skipped.
