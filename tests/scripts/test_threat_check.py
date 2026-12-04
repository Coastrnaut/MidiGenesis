"""MG-144: the threat register checker and surface policy reject defects (written before the checker)."""
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "threat_check.py"

AREAS = ["prompts", "model-output", "tool-calls", "provider-endpoints", "secrets-logs",
         "filesystem", "extensions-workers", "malformed-input", "supply-chain"]
CATS = ["S", "T", "R", "I", "D", "E"]


def make_register():
    threats = []
    for i in range(20):
        threats.append({
            "id": f"T{i + 1:02d}", "category": CATS[i % 6], "area": AREAS[i % len(AREAS)],
            "asset": "project", "entry_point": "prompt box", "threat": f"threat {i}",
            "likelihood": "medium", "impact": "high",
            "mitigations": [{"description": "guarded", "status": "implemented", "tests": ["test_foo::bar", "governance.x"]}]
            if i % 2 == 0 else [{"description": "later", "status": "planned", "feature": "MG-196"}],
        })
    return {"schema": "midigenesis.threat-register", "version": 1, "scale": ["low", "medium", "high"],
            "surface_allowlist": [{"file": "src/qt/worker.cpp", "call": "QProcess",
                                   "justification": "starts the manifest-approved worker host"}],
            "threats": threats}


class ThreatCheckTest(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="mg_threat_"))
        self.write("tests/CMakeLists.txt", "add_test(NAME governance.x COMMAND x)\n")
        self.write("tests/unit/test_foo.cpp", "class T { private slots:\n    void bar();\n};\nvoid T::bar() {}\n")
        self.write("src/qt/worker.cpp", "#include <QProcess>\nauto p = std::make_unique<QProcess>();\n")
        self.write("src/mgl/ok.cpp", "int f() { return 1; }\n")
        self.reg = make_register()
        self.save()
        r = self.run_tool("--write")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def write(self, rel, text):
        p = self.root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, encoding="utf-8")

    def save(self):
        self.write("docs/lab/engineering/security/threat-register.json", json.dumps(self.reg, indent=2))

    def run_tool(self, *args):
        return subprocess.run([sys.executable, "-I", str(TOOL), "--root", str(self.root), *args],
                              capture_output=True, text=True)

    def assertFails(self, *needles):
        r = self.run_tool()
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        for n in needles:
            self.assertIn(n, r.stdout)

    def resave_and_regen(self):
        """Register edits change the generated model too; regenerate so only the intended defect remains."""
        self.save()
        self.run_tool("--write")

    # --- clean ---
    def test_clean_passes(self):
        r = self.run_tool()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("threat model clean", r.stdout)

    # --- register (US1) ---
    def test_missing_test_named(self):
        self.reg["threats"][0]["mitigations"][0]["tests"] = ["test_nothere"]
        self.resave_and_regen()
        self.assertFails("THREAT T01", "test_nothere")

    def test_missing_test_function_named(self):
        self.reg["threats"][0]["mitigations"][0]["tests"] = ["test_foo::gone"]
        self.resave_and_regen()
        self.assertFails("THREAT T01", "test_foo::gone")

    def test_implemented_without_tests(self):
        self.reg["threats"][0]["mitigations"][0]["tests"] = []
        self.resave_and_regen()
        self.assertFails("THREAT T01")

    def test_planned_needs_valid_feature(self):
        self.reg["threats"][1]["mitigations"][0]["feature"] = "MG-136"
        self.resave_and_regen()
        self.assertFails("THREAT T02", "MG-136")

    def test_planned_feature_missing(self):
        del self.reg["threats"][1]["mitigations"][0]["feature"]
        self.resave_and_regen()
        self.assertFails("THREAT T02")

    def test_missing_field(self):
        del self.reg["threats"][2]["asset"]
        self.resave_and_regen()
        self.assertFails("THREAT T03", "asset")

    def test_bad_category(self):
        self.reg["threats"][2]["category"] = "X"
        self.resave_and_regen()
        self.assertFails("THREAT T03", "category")

    def test_bad_scale(self):
        self.reg["threats"][2]["likelihood"] = "critical"
        self.resave_and_regen()
        self.assertFails("THREAT T03", "likelihood")

    def test_too_few_entries(self):
        self.reg["threats"] = self.reg["threats"][:19]
        self.resave_and_regen()
        self.assertFails("at least 20")

    def test_missing_category_coverage(self):
        for t in self.reg["threats"]:
            if t["category"] == "R":
                t["category"] = "S"
        self.resave_and_regen()
        self.assertFails("category R")

    def test_missing_area_coverage(self):
        for t in self.reg["threats"]:
            if t["area"] == "supply-chain":
                t["area"] = "prompts"
        self.resave_and_regen()
        self.assertFails("supply-chain")

    def test_duplicate_id(self):
        self.reg["threats"][1]["id"] = "T01"
        self.resave_and_regen()
        self.assertFails("duplicate", "T01")

    # --- generated model (US3) ---
    def test_stale_model(self):
        self.reg["threats"][0]["threat"] = "changed wording"
        self.save()
        self.assertFails("STALE")

    def test_model_shows_weakest_status(self):
        self.reg["threats"][0]["mitigations"].append({"description": "more", "status": "planned", "feature": "MG-169"})
        self.resave_and_regen()
        text = (self.root / "docs" / "lab" / "engineering" / "security" / "threat-model.md").read_text(encoding="utf-8")
        row = next(l for l in text.splitlines() if l.startswith("| T01 "))
        self.assertIn("planned", row)

    # --- surface policy (US2), 3 of 3 seeded violations ---
    def test_seeded_shell_call(self):
        self.write("src/orchestration/bad.cpp", 'void f(){ system("cmd /c dir"); }\n')
        self.assertFails("SURFACE src/orchestration/bad.cpp:1", "system(")

    def test_seeded_unallowlisted_process(self):
        self.write("src/mcp/tool.cpp", "#include <QProcess>\nvoid f(){ QProcess p; }\n")
        self.assertFails("SURFACE src/mcp/tool.cpp:", "QProcess")

    def test_seeded_raw_socket(self):
        self.write("src/ai/net.cpp", "#include <winsock2.h>\nint f(){ return socket(2,1,0); }\n")
        self.assertFails("SURFACE src/ai/net.cpp:", "socket(")

    def test_shell_program_string_in_allowlisted_file(self):
        self.write("src/qt/worker.cpp", '#include <QProcess>\nvoid f(){ QProcess p; p.start("powershell.exe", {}); }\n')
        self.assertFails("SURFACE src/qt/worker.cpp:2", "shell")

    def test_commented_and_string_ignored(self):
        self.write("src/mgl/c.cpp", '// system("x");\n/* QProcess p; */\nconst char* s = "QTcpSocket";\n')
        r = self.run_tool()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_allowlist_needs_justification(self):
        self.reg["surface_allowlist"][0]["justification"] = ""
        self.resave_and_regen()
        self.assertFails("ALLOWLIST", "justification")

    def test_unused_allowlist_entry(self):
        self.reg["surface_allowlist"].append({"file": "src/qt/gone.cpp", "call": "QProcess", "justification": "old"})
        self.resave_and_regen()
        self.assertFails("ALLOWLIST", "src/qt/gone.cpp")

    def test_gui_not_scanned(self):
        self.write("src/gui/ok.cpp", "QProcess p;\n")
        r = self.run_tool()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
