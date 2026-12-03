"""MG-133 acceptance: SPDX SBOM of an installed package; unmapped shipped files hold distribution."""
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "sbom.py"
CREATED = "2026-01-01T00:00:00Z"

MAPPED = {
    "bin/Qt6Core.dll": "LGPL-3.0-only",
    "bin/Qt6Widgets.dll": "LGPL-3.0-only",
    "plugins/platforms/qwindows.dll": "LGPL-3.0-only",
    "plugins/multimedia/ffmpegmediaplugin.dll": "LGPL-3.0-only",
    "translations/qt_de.qm": "LGPL-3.0-only",
    "bin/avcodec-61.dll": "LGPL-2.1-or-later",
    "bin/avutil-59.dll": "LGPL-2.1-or-later",
    "bin/swresample-5.dll": "LGPL-2.1-or-later",
    "bin/swscale-8.dll": "LGPL-2.1-or-later",
    "bin/vcruntime140.dll": "LicenseRef-MSVC-Redistributable",
    "bin/vcruntime140_1.dll": "LicenseRef-MSVC-Redistributable",
    "bin/msvcp140.dll": "LicenseRef-MSVC-Redistributable",
    "bin/concrt140.dll": "LicenseRef-MSVC-Redistributable",
    "bin/midigenesis.exe": "MIT",
    "bin/midigenesis_studio.exe": "MIT",
    "bin/extensions/sample_extension/sample_extension.exe": "MIT",
    "bin/extensions/sample_extension/extension.json": "MIT",
    "share/midigenesis/LICENSE": "MIT",
    "share/midigenesis/THIRD_PARTY_NOTICES.md": "MIT",
}


def make_tree(paths):
    d = Path(tempfile.mkdtemp(prefix="mg_sbom_"))
    for rel in paths:
        p = d / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_bytes(("synthetic " + rel).encode("utf-8"))
    return d


def run(*args, root=None):
    cmd = [sys.executable, "-I", str(TOOL), "--created", CREATED]
    if root is not None:
        cmd += ["--root", str(root)]
    return subprocess.run(cmd + list(args), capture_output=True, text=True, cwd=ROOT)


class SbomTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg_sbom_out_"))
        self.out = self.tmp / "sbom.spdx.json"

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def files_by_name(self, doc):
        return {f["fileName"]: f for f in doc["files"]}

    def test_mapped_package_tree_passes(self):
        tree = make_tree(MAPPED)
        r = run("--package", str(tree), "--out", str(self.out))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        doc = json.loads(self.out.read_text(encoding="utf-8"))
        files = self.files_by_name(doc)
        for rel, lic in MAPPED.items():
            f = files["./package/" + rel]
            self.assertEqual(f["licenseConcluded"], lic, rel)
            sha = hashlib.sha256((tree / rel).read_bytes()).hexdigest()
            algos = {c["algorithm"]: c["checksumValue"] for c in f["checksums"]}
            self.assertEqual(algos["SHA256"], sha)
            self.assertIn("SHA1", algos)
        self.assertIn("0 unresolved", r.stdout)

    def test_sqlite_driver_carries_sqlite_notice(self):
        tree = make_tree(["plugins/sqldrivers/qsqlite.dll"])
        r = run("--package", str(tree), "--out", str(self.out))
        self.assertEqual(r.returncode, 0, r.stdout)
        f = self.files_by_name(json.loads(self.out.read_text(encoding="utf-8")))["./package/plugins/sqldrivers/qsqlite.dll"]
        self.assertIn("LGPL-3.0-only", f["licenseConcluded"])
        self.assertIn("blessing", f["licenseConcluded"])

    def test_unknown_dll_is_unresolved_and_holds_distribution(self):
        tree = make_tree(list(MAPPED) + ["bin/mystery.dll"])
        r = run("--package", str(tree), "--out", str(self.out))
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("UNRESOLVED", r.stdout)
        self.assertIn("bin/mystery.dll", r.stdout)
        self.assertIn("HOLD DISTRIBUTION", r.stdout)
        doc = json.loads(self.out.read_text(encoding="utf-8"))
        f = self.files_by_name(doc)["./package/bin/mystery.dll"]
        self.assertEqual(f["licenseConcluded"], "NOASSERTION")

    def test_model_weights_and_soundfonts_are_never_mapped(self):
        # The repository models/ folder was removed (owner 2026-12-03): nothing under bin/models is mapped any more.
        for rel in ("bin/models/weights/model.safetensors", "bin/soundfonts/General.sf2", "bin/models/x.onnx",
                    "bin/models/manifests/candidates.json"):
            tree = make_tree(["bin/midigenesis.exe", rel])
            r = run("--package", str(tree), "--out", str(self.out))
            self.assertNotEqual(r.returncode, 0, rel)
            self.assertIn(rel, r.stdout)

    def test_spdx_required_fields(self):
        tree = make_tree(MAPPED)
        r = run("--package", str(tree), "--out", str(self.out))
        self.assertEqual(r.returncode, 0, r.stdout)
        doc = json.loads(self.out.read_text(encoding="utf-8"))
        self.assertEqual(doc["spdxVersion"], "SPDX-2.3")
        self.assertEqual(doc["dataLicense"], "CC0-1.0")
        self.assertEqual(doc["SPDXID"], "SPDXRef-DOCUMENT")
        self.assertTrue(doc["name"])
        self.assertTrue(doc["documentNamespace"].startswith(("https://", "http://", "urn:")))
        self.assertEqual(doc["creationInfo"]["created"], CREATED)
        self.assertTrue(doc["creationInfo"]["creators"])
        ids = set()
        for p in doc["packages"]:
            for k in ("SPDXID", "name", "downloadLocation", "filesAnalyzed", "licenseConcluded", "licenseDeclared", "copyrightText"):
                self.assertIn(k, p, p.get("name"))
            ids.add(p["SPDXID"])
        for f in doc["files"]:
            for k in ("SPDXID", "fileName", "checksums", "licenseConcluded", "copyrightText"):
                self.assertIn(k, f)
            ids.add(f["SPDXID"])
        self.assertEqual(len(ids), len(doc["packages"]) + len(doc["files"]), "SPDXIDs must be unique")
        rels = doc["relationships"]
        self.assertTrue(any(x["spdxElementId"] == "SPDXRef-DOCUMENT" and x["relationshipType"] == "DESCRIBES" for x in rels))
        for x in rels:
            self.assertIn(x["relatedSpdxElement"], ids | {"SPDXRef-DOCUMENT"})
        declared = {e["licenseId"] for e in doc.get("hasExtractedLicensingInfos", [])}
        text = json.dumps(doc["packages"]) + json.dumps(doc["files"])
        import re
        for ref in set(re.findall(r"LicenseRef-[A-Za-z0-9.\-]+", text)):
            self.assertIn(ref, declared)
        names = {p["name"] for p in doc["packages"]}
        self.assertIn("Qt", names)
        self.assertIn("FFmpeg (as bundled by Qt Multimedia)", names)

    def test_repository_mode_lists_mit_source_and_dependencies(self):
        r = run("--out", str(self.out))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        doc = json.loads(self.out.read_text(encoding="utf-8"))
        pk = {p["name"]: p for p in doc["packages"]}
        self.assertEqual(pk["MidiGenesis"]["licenseDeclared"], "MIT")
        self.assertEqual(pk["Qt"]["licenseDeclared"], "LGPL-3.0-only")
        files = self.files_by_name(doc)
        self.assertIn("./src/core/random.cpp", files)
        self.assertEqual(files["./src/core/random.cpp"]["licenseConcluded"], "MIT")

    def test_foreign_license_text_in_source_is_unresolved(self):
        repo = Path(tempfile.mkdtemp(prefix="mg_sbom_repo_"))
        (repo / "docs" / "licenses").mkdir(parents=True)
        shutil.copy(ROOT / "docs" / "licenses" / "dependencies.json", repo / "docs" / "licenses")
        shutil.copy(ROOT / "LICENSE", repo / "LICENSE")
        (repo / "src").mkdir()
        (repo / "src" / "ok.cpp").write_text("int ok() { return 1; }\n", encoding="utf-8")
        (repo / "src" / "copied.cpp").write_text("// licensed under the GNU General Public License v3\n", encoding="utf-8")
        r = run("--out", str(self.out), root=repo)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn("src/copied.cpp", r.stdout)
        self.assertNotIn("src/ok.cpp", r.stdout.split("UNRESOLVED", 1)[-1])

    def test_output_is_deterministic(self):
        tree = make_tree(MAPPED)
        second = self.tmp / "second.json"
        run("--package", str(tree), "--out", str(self.out))
        run("--package", str(tree), "--out", str(second))
        self.assertEqual(self.out.read_bytes(), second.read_bytes())


if __name__ == "__main__":
    unittest.main(verbosity=2)
