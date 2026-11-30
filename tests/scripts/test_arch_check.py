"""MG-143: the architecture checker rejects forbidden include and link edges (written before the checker)."""
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "arch_check.py"

BASE_CMAKE = {
    "src/CMakeLists.txt": "add_library(mg_core STATIC ${SOURCES})\ntarget_link_libraries(midigenesis PRIVATE mg_core)\n",
    "src/qt/CMakeLists.txt": "target_link_libraries(mg_qtsupport PUBLIC mg_core Qt6::Core Qt6::Network)\n",
    "src/gui/CMakeLists.txt": "target_link_libraries(mg_gui PUBLIC mg_qtsupport Qt6::Widgets Qt6::Gui)\ntarget_link_libraries(midigenesis_studio PRIVATE mg_gui)\n",
}


class ArchCheckTest(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="mg_arch_"))
        (self.root / "docs" / "architecture").mkdir(parents=True)
        shutil.copy(ROOT / "docs" / "architecture" / "dependency-rules.json", self.root / "docs" / "architecture")
        shutil.copytree(ROOT / "docs" / "architecture" / "adr", self.root / "docs" / "architecture" / "adr")
        for rel, text in BASE_CMAKE.items():
            self.write(rel, text)
        self.write("src/core/ok.cpp", '#include <vector>\n#include "midigenesis/core/score.h"\n')
        self.write("src/qt/ok.cpp", "#include <QString>\n#include <QNetworkAccessManager>\n")

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def write(self, rel, text):
        p = self.root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, encoding="utf-8")

    def check(self):
        return subprocess.run([sys.executable, "-I", str(TOOL), "--root", str(self.root)], capture_output=True, text=True)

    def assertViolation(self, *needles):
        r = self.check()
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        for n in needles:
            self.assertIn(n, r.stdout)

    def test_clean_tree_passes(self):
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("architecture clean", r.stdout)

    def test_core_includes_qt(self):
        self.write("src/core/x.cpp", "#include <QString>\n")
        self.assertViolation("src/core/x.cpp", "QString")

    def test_core_includes_network(self):
        self.write("src/generators/y.cpp", "#include <winsock2.h>\n")
        self.assertViolation("src/generators/y.cpp", "winsock2.h")

    def test_core_includes_service_header(self):
        self.write("src/mgl/z.cpp", '#include "midigenesis/qt/llm.h"\n')
        self.assertViolation("src/mgl/z.cpp", "midigenesis/qt/llm.h")

    def test_cli_links_qt(self):
        self.write("src/CMakeLists.txt", "target_link_libraries(midigenesis PRIVATE mg_core Qt6::Core)\n")
        self.assertViolation("midigenesis", "Qt6::Core")

    def test_core_links_qt(self):
        self.write("src/CMakeLists.txt", "target_link_libraries(mg_core PUBLIC Qt6::Gui)\ntarget_link_libraries(midigenesis PRIVATE mg_core)\n")
        self.assertViolation("mg_core", "Qt6::Gui")

    def test_toolservice_links_gui(self):
        self.write("src/mcp/CMakeLists.txt", "target_link_libraries(midigenesis_mcp PRIVATE mg_core mg_gui)\n")
        self.assertViolation("midigenesis_mcp", "mg_gui")

    def test_cli_links_gui_transitively(self):
        self.write("src/CMakeLists.txt", "target_link_libraries(\n    midigenesis\n    PRIVATE mg_gui)\n")
        self.assertViolation("midigenesis", "mg_gui")

    def test_service_includes_studio_header(self):
        self.write("src/qt/bad.cpp", '#include "../gui/mainwindow.h"\n#include "midigenesis/gui/panels.h"\n')
        self.assertViolation("src/qt/bad.cpp", "midigenesis/gui/panels.h")

    def test_commented_include_ignored(self):
        self.write("src/core/c.cpp", '// #include <QString>\n/* #include <winsock2.h> */\nconst char* s = "#include <QWidget>";\n')
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_adr_must_be_accepted(self):
        adr = next((self.root / "docs" / "architecture" / "adr").glob("0001-*.md"))
        adr.write_text(adr.read_text(encoding="utf-8").replace("Accepted", "Proposed"), encoding="utf-8")
        self.assertViolation("ADR", "0001")

    def test_rule_must_cite_existing_adr(self):
        p = self.root / "docs" / "architecture" / "dependency-rules.json"
        p.write_text(p.read_text(encoding="utf-8").replace("0005-mcp-tool-service-process", "9999-missing"), encoding="utf-8")
        self.assertViolation("9999-missing")


if __name__ == "__main__":
    unittest.main()
