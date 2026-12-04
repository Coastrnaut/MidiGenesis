"""OD-3 (owner decision 2026-12-01, "Generate full page"): complete Qt third-party attribution page.

Checks scripts/qt_attribution.py on synthetic Qt documentation and install trees (no Qt installation needed):
generation from the deployed tree, coverage of every shipped Qt DLL and plugin (including the optional Qt OpenGL /
OpenGLWidgets modules), refusal of unknown Qt files, incomplete pages, stale or tampered output, determinism, and
the package rules that install the workspace CLI and the MCP server, and (RP-178 F8-04) that every program a user
guide tells the user to run is installed and required by the package check. Offline, standard library only.
"""
import importlib.util
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "qt_attribution.py"
CHECK_PACKAGE = ROOT / "scripts" / "check_package.py"
INSTALL_RULES = ROOT / "cmake" / "MidiGenesisInstall.cmake"
SBOM = ROOT / "scripts" / "sbom.py"
GUIDES = ROOT / "docs" / "guides"
SRC = ROOT / "src"
# Build-only programs a guide may name without shipping them (none today).
BUILD_TREE_ONLY = set()
OUT_REL = "share/midigenesis/licenses/Qt-third-party-attributions.html"


def page(module, slug, title, used_in, copyright_text, license_name, license_text):
    name = f"{module}-attribution-{slug}.html"
    return name, (
        "<html><head><title>x</title></head><body><div class=\"sidebar\"></div>\n"
        f"<h1 class=\"title\">{title}</h1>\n"
        f"<!-- $$${name}-description -->\n<div class=\"descr\" id=\"details\">\n"
        f"<span id=\"{slug}\"></span><p>{used_in}</p>\n"
        f"<p>The sources can be found in qtbase/src/3rdparty/{slug}.</p>\n"
        f"<pre class=\"cpp plain\" translate=\"no\">\n {copyright_text}\n</pre>\n"
        f"<p><a href=\"https://spdx.org/licenses/x.html\">{license_name}</a>.</p>\n"
        f"<pre class=\"cpp plain\" translate=\"no\">\n {license_text}\n</pre>\n"
        f"</div>\n<!-- @@@{name} -->\n</body></html>\n")


PAGES = [
    ("qtcore", "zlib", "Data Compression Library (zlib), version 1.3.2", "Used in Qt Core.",
     "Copyright (C) 1995-2024 Jean-loup Gailly and Mark Adler", "zlib License", "Zlib license text: altered versions must be marked."),
    ("qtcore", "md5", "MD5", "Used in Qt Core (QCryptographicHash).",
     "Written by Colin Plumb in 1993, no copyright is claimed.", "Public Domain", "Public domain dedication text."),
    ("qtgui", "libpng", "LibPNG, version 1.6.58", "Used in the qpng image plugin.",
     "Copyright (c) 1995-2026 The PNG Reference Library Authors", "libpng License", "PNG Reference Library License version 2 text."),
    ("qtsql", "sqlite", "SQLite, version 3.53.0", "Used in the SQLite plugin.",
     "The authors disclaim copyright to this source code.", "SQLite Blessing", "May you do good and not evil."),
    ("qtmultimedia", "ffmpeg", "FFmpeg, version 7.1.3", "Used in the FFmpeg media backend.",
     "Copyright (c) the FFmpeg developers", "GNU Lesser General Public License v2.1 or later", "LGPL 2.1 text placeholder."),
    ("qtsvg", "xsvg", "XSVG", "Used in Qt SVG.",
     "Copyright 2002 USC/Information Sciences Institute", "MIT License", "MIT permission notice text."),
    ("qtnetwork", "libpsl", "libpsl, version 0.21", "Used in Qt Network.",
     "Copyright (C) 2014-2024 Tim Ruehsen", "MIT License", "MIT permission notice text for libpsl."),
]

SHIPPED = [
    "bin/Qt6Core.dll", "bin/Qt6Gui.dll", "bin/Qt6Widgets.dll", "bin/Qt6Sql.dll", "bin/Qt6Network.dll",
    "bin/Qt6Multimedia.dll", "bin/Qt6Svg.dll", "bin/Qt6OpenGL.dll", "bin/Qt6OpenGLWidgets.dll",
    "bin/avcodec-61.dll", "bin/avutil-59.dll",
    "plugins/platforms/qwindows.dll", "plugins/styles/qmodernwindowsstyle.dll", "plugins/sqldrivers/qsqlite.dll",
    "plugins/imageformats/qjpeg.dll", "plugins/imageformats/qsvg.dll", "plugins/iconengines/qsvgicon.dll",
    "plugins/multimedia/ffmpegmediaplugin.dll", "plugins/tls/qschannelbackend.dll",
    "plugins/networkinformation/qnetworklistmanager.dll", "plugins/generic/qtuiotouchplugin.dll",
]
NOT_QT = ["bin/midigenesis.exe", "bin/midigenesis_ws.exe", "bin/midigenesis_mcp.exe", "bin/vcruntime140.dll"]


def run(*args):
    return subprocess.run([sys.executable, "-I", str(TOOL), *map(str, args)], capture_output=True, text=True, timeout=120)


class QtAttributionTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg_qtattr_"))
        self.docs = self.tmp / "Docs" / "Qt-6.11.1"
        for module in ("qtcore", "qtgui", "qtsql", "qtmultimedia", "qtsvg", "qtnetwork", "qtwidgets", "qtopengl", "qtdoc"):
            (self.docs / module).mkdir(parents=True)
        for spec in PAGES:
            name, text = page(*spec)
            (self.docs / spec[0] / name).write_text(text, encoding="utf-8")
        (self.docs / "qtdoc" / "licenses-used-in-qt.html").write_text("<html>overview</html>", encoding="utf-8")
        self.pkg = self.tmp / "pkg"
        for rel in SHIPPED + NOT_QT:
            p = self.pkg / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(b"MZ")
        self.out = self.pkg / OUT_REL

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def generate(self):
        r = run("generate", "--qt-docs", self.docs, "--package", self.pkg)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return self.out.read_text(encoding="utf-8")

    def test_generates_complete_page_and_check_passes(self):
        html = self.generate()
        for spec in PAGES:
            self.assertIn(spec[2], html)
            self.assertIn(spec[4], html, "copyright notice must be in the page")
            self.assertIn(spec[6], html, "full license text must be in the page")
        for rel in SHIPPED:
            self.assertIn(rel, html, f"shipped Qt file {rel} must be listed")
        for rel in NOT_QT:
            self.assertNotIn(rel, html)
        self.assertIn("Qt OpenGL", html)
        self.assertIn("Qt OpenGL Widgets", html)
        self.assertNotRegex(html, r"(?<![A-Za-z])[A-Za-z]:\\|(?<![A-Za-z])[A-Za-z]:/(?!/)","no absolute developer paths")
        r = run("check", "--package", self.pkg, "--qt-docs", self.docs)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("covered", r.stdout)

    def test_deterministic(self):
        first = self.generate()
        self.assertEqual(first, self.generate())

    def test_uncovered_plugin_fails_check(self):
        self.generate()
        extra = self.pkg / "plugins" / "imageformats" / "qgif.dll"
        extra.write_bytes(b"MZ")
        r = run("check", "--package", self.pkg)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("plugins/imageformats/qgif.dll", r.stdout)

    def test_uncovered_qt_dll_fails_check(self):
        self.generate()
        (self.pkg / "bin" / "Qt6Xml.dll").write_bytes(b"MZ")
        r = run("check", "--package", self.pkg)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("bin/Qt6Xml.dll", r.stdout)

    def test_unknown_qt_file_refuses_generation(self):
        (self.pkg / "bin" / "Qt6Quantum.dll").write_bytes(b"MZ")
        r = run("generate", "--qt-docs", self.docs, "--package", self.pkg)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("Qt6Quantum.dll", r.stdout + r.stderr)
        self.assertFalse(self.out.exists())

    def test_page_without_license_text_refuses_generation(self):
        target = self.docs / "qtgui" / "qtgui-attribution-libpng.html"
        text = target.read_text(encoding="utf-8")
        target.write_text(re.sub(r"(?s)<p><a href=.*?</pre>", "", text, count=1), encoding="utf-8")
        r = run("generate", "--qt-docs", self.docs, "--package", self.pkg)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("libpng", r.stdout + r.stderr)

    def test_removed_component_section_fails_check(self):
        html = self.generate()
        self.out.write_text(re.sub(r"(?s)<section class=\"component\" id=\"qtgui-libpng\">.*?</section>", "", html), encoding="utf-8")
        r = run("check", "--package", self.pkg)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("qtgui-libpng", r.stdout)

    def test_stale_page_fails_docs_check(self):
        self.generate()
        name, text = page("qtcore", "pcre2", "PCRE2, version 10.47", "Used in Qt Core.", "Copyright (c) 1997-2025 University of Cambridge",
                          "BSD 3-Clause", "BSD 3-clause text.")
        (self.docs / "qtcore" / name).write_text(text, encoding="utf-8")
        r = run("check", "--package", self.pkg, "--qt-docs", self.docs)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("qtcore-attribution-pcre2.html", r.stdout)

    def test_missing_page_fails_check(self):
        (self.pkg / "bin" / "Qt6Xml.dll").write_bytes(b"MZ")
        r = run("check", "--package", self.pkg)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("Qt-third-party-attributions.html", r.stdout)

    def test_check_package_requires_tools_and_attribution_coverage(self):
        spec = importlib.util.spec_from_file_location("check_package", CHECK_PACKAGE)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        for exe in ("bin/midigenesis_ws.exe", "bin/midigenesis_mcp.exe", "bin/midigenesis_ws_mcp.exe",
                    "bin/midigenesis_visualhost.exe"):
            self.assertIn(exe, mod.REQUIRED)
        launched = " ".join(" ".join(c) for c in mod.LAUNCH_COMMANDS)
        self.assertIn("midigenesis_ws.exe --version", launched)
        self.assertIn("midigenesis_mcp.exe --version", launched)
        self.assertIn("midigenesis_ws_mcp.exe --version", launched)
        self.assertIn("midigenesis_visualhost.exe", launched)
        for rel in mod.REQUIRED:
            p = self.pkg / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            if not p.exists():
                p.write_bytes(b"x")
        self.generate()
        r = subprocess.run([sys.executable, "-I", str(CHECK_PACKAGE), str(self.pkg)], capture_output=True, text=True, timeout=120)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        # RP-178 F8-04: a tree without the workspace MCP server or the visualiser host is refused.
        for rel in ("bin/midigenesis_ws_mcp.exe", "bin/midigenesis_visualhost.exe"):
            data = (self.pkg / rel).read_bytes()
            (self.pkg / rel).unlink()
            r = subprocess.run([sys.executable, "-I", str(CHECK_PACKAGE), str(self.pkg)], capture_output=True, text=True, timeout=120)
            self.assertNotEqual(r.returncode, 0)
            self.assertIn(f"missing {rel}", r.stdout)
            (self.pkg / rel).write_bytes(data)
        (self.pkg / "plugins" / "imageformats" / "qgif.dll").write_bytes(b"MZ")
        r = subprocess.run([sys.executable, "-I", str(CHECK_PACKAGE), str(self.pkg)], capture_output=True, text=True, timeout=120)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("qgif.dll", r.stdout)

    def test_install_rules_ship_tools_and_generate_page(self):
        rules = INSTALL_RULES.read_text(encoding="utf-8")
        self.assertRegex(rules, r"install\(TARGETS midigenesis_mcp\b")
        self.assertRegex(rules, r"install\(TARGETS midigenesis_ws\b")
        self.assertRegex(rules, r"qt_generate_deploy_app_script\(TARGET midigenesis_ws\b")
        self.assertIn("qt_attribution.py", rules)
        self.assertNotIn("licenses-used-in-qt.html|Qt-third-party-attributions.html", rules)
        self.assertIn("InstallRequiredSystemLibraries", rules, "OD-2: app-local VC++ runtime DLLs stay")

    def test_every_program_the_guides_name_is_installed(self):
        """RP-178 F8-04: each program target a user guide names is installed, required, launched and in the SBOM."""
        targets = set()
        for cm in SRC.rglob("CMakeLists.txt"):
            targets.update(re.findall(r"add_executable\((midigenesis[a-z_]*)\b", cm.read_text(encoding="utf-8")))
        named = set()
        for guide in GUIDES.glob("*.md"):
            named.update(re.findall(r"\b(midigenesis(?:_[a-z_]+)?)\b", guide.read_text(encoding="utf-8")))
        programs = sorted((targets & named) - BUILD_TREE_ONLY)
        for must in ("midigenesis_ws_mcp", "midigenesis_visualhost"):
            self.assertIn(must, programs)
        rules = INSTALL_RULES.read_text(encoding="utf-8")
        sbom = SBOM.read_text(encoding="utf-8")
        spec = importlib.util.spec_from_file_location("check_package", CHECK_PACKAGE)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        launched = {c[0] for c in mod.LAUNCH_COMMANDS}
        for prog in programs:
            with self.subTest(program=prog):
                self.assertRegex(rules, rf"install\(TARGETS {prog}\b")
                self.assertIn(f"bin/{prog}.exe", mod.REQUIRED)
                self.assertIn(f"{prog}.exe", launched)
                self.assertIn(f'"bin/{prog}.exe"', sbom)
        for prog in ("midigenesis_ws_mcp", "midigenesis_visualhost"):
            self.assertRegex(rules, rf"qt_generate_deploy_app_script\(TARGET {prog}\b")


if __name__ == "__main__":
    unittest.main(verbosity=2)
