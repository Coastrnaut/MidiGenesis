"""MG-140: the research-register checker rejects every tested defect (written before the checker)."""
import copy
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
from source_register import load_register  # noqa: E402
import ledger as L  # noqa: E402  (round6_planned_last)
TOOL = ROOT / "scripts" / "research_check.py"
REGISTER = ROOT / "docs" / "lab" / "engineering" / "research"


class ResearchCheckTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = Path(tempfile.mkdtemp(prefix="mg_research_"))
        cls.base = load_register(REGISTER)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.tmp, ignore_errors=True)

    def setUp(self):
        self.d = copy.deepcopy(self.base)
        self.path = self.tmp / f"{self._testMethodName}.json"

    def run_check(self, path=None):
        return subprocess.run([sys.executable, "-I", str(TOOL), "--file", str(path or self.path)],
                              cwd=ROOT, capture_output=True, text=True, timeout=60)

    def save(self):
        self.path.write_text(json.dumps(self.d, indent=2), encoding="utf-8")

    def assertFails(self, needle):
        self.save()
        r = self.run_check()
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn(needle, r.stdout)

    def src(self, i=0):
        return self.d["sources"][i]

    # --- positive ---------------------------------------------------------------------------
    def test_committed_register_passes(self):
        r = subprocess.run([sys.executable, "-I", str(TOOL)], cwd=ROOT, capture_output=True, text=True, timeout=60)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("165/165 features covered", r.stdout)
        self.assertGreaterEqual(len(self.base["sources"]), 40)

    def test_unmodified_copy_passes(self):
        self.save()
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    # --- negative ---------------------------------------------------------------------------
    def test_too_few_sources(self):
        keep = self.d["sources"][:39]
        ids = {s["id"] for s in keep}
        self.d["sources"] = keep
        for fid, entry in self.d["feature_map"].items():
            entry["sources"] = [s for s in entry["sources"] if s in ids]
            if not entry["sources"] and not entry.get("rationale"):
                entry["rationale"] = "No external source needed: test fixture."
        self.assertFails("minimum 40")

    def test_empty_required_field(self):
        sid = self.src(3)["id"]
        self.src(3)["limitations"] = "  "
        self.assertFails(f"{sid}.limitations")

    def test_missing_required_field(self):
        sid = self.src(4)["id"]
        del self.src(4)["decision"]
        self.assertFails(f"{sid}.decision")

    def test_duplicate_id(self):
        self.src(1)["id"] = self.src(0)["id"]
        self.assertFails("duplicate id")

    def test_bad_id_format(self):
        self.src(2)["id"] = "X-2"
        self.assertFails("X-2.id")

    # --- MG-583: four-digit IDs (lead range S990..S1009) accepted, five digits rejected ------
    def test_five_digit_id_rejected(self):
        self.src(2)["id"] = "S10000"
        self.assertFails("S10000.id")

    def test_four_digit_id_accepted(self):
        old = self.src(2)["id"]
        self.src(2)["id"] = "S1999"
        for e in self.d["feature_map"].values():
            if isinstance(e, dict) and old in (e.get("sources") or []):
                e["sources"] = ["S1999" if x == old else x for x in e["sources"]]
        self.save()
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_duplicate_doi(self):
        dois = [s for s in self.d["sources"] if s["doi"] != "none"]
        dois[1]["doi"] = dois[0]["doi"]
        self.assertFails("duplicate doi")

    def test_malformed_doi(self):
        s = next(s for s in self.d["sources"] if s["doi"] != "none")
        s["doi"] = "doi:10.1234"
        self.assertFails(f"{s['id']}.doi")

    def test_url_without_scheme(self):
        sid = self.src(5)["id"]
        self.src(5)["url"] = "www.example.org/paper"
        self.assertFails(f"{sid}.url")

    def test_url_with_whitespace(self):
        sid = self.src(6)["id"]
        self.src(6)["url"] = "https://example.org/a paper"
        self.assertFails(f"{sid}.url")

    def test_bad_access_date(self):
        sid = self.src(7)["id"]
        self.src(7)["access_date"] = "30/11/2026"
        self.assertFails(f"{sid}.access_date")

    def test_bad_verification_level(self):
        sid = self.src(8)["id"]
        self.src(8)["verification_level"] = "trust me"
        self.assertFails(f"{sid}.verification_level")

    def test_bad_category(self):
        sid = self.src(8)["id"]
        self.src(8)["category"] = "misc"
        self.assertFails(f"{sid}.category")

    def test_uncovered_feature(self):
        del self.d["feature_map"]["MG-200"]
        self.assertFails("MG-200")

    def test_unknown_feature_key(self):
        beyond = f"MG-{L.round6_planned_last() + 1:03d}"  # after the last Round 6 amendment of the id map
        self.d["feature_map"][beyond] = {"sources": [], "rationale": "No external source needed: x."}
        self.assertFails(beyond)

    def test_round3_informs_without_feature_map_entry(self):
        self.src(0)["informs"].append("MG-450")
        self.assertFails("MG-450")

    def test_round3_feature_map_without_informs(self):
        sid = self.src(0)["id"]
        self.d["feature_map"]["MG-451"] = {"sources": [sid]}
        self.assertFails("MG-451")

    def test_unknown_feature_in_informs(self):
        sid = self.src(0)["id"]
        self.src(0)["informs"].append("MG-136")
        self.assertFails("MG-136")

    # --- MG-304: Round 3 features may be informed (coverage stays MG-137..MG-301) -----------------
    def test_round3_feature_in_informs_accepted(self):
        self.src(0)["informs"].append("MG-580")
        self.d["feature_map"]["MG-580"] = {"sources": [self.src(0)["id"]]}  # Round 3 informs need a map entry
        self.src(1)["category"] = "hci"
        self.src(2)["category"] = "accessibility"
        self.src(3)["category"] = "daw-practice"
        self.save()
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_beyond_round6_feature_in_informs_rejected(self):  # Round 6 ends at its last id-map amendment id
        beyond = f"MG-{L.round6_planned_last() + 1:03d}"
        self.src(0)["informs"].append(beyond)
        self.assertFails(beyond)

    def test_round6_feature_in_informs_accepted(self):  # MG-644
        self.src(0)["informs"].append("MG-700")
        self.d["feature_map"]["MG-700"] = {"sources": [self.src(0)["id"]]}
        self.src(1)["category"] = "hci"
        self.src(2)["category"] = "accessibility"
        self.src(3)["category"] = "daw-practice"
        self.save()
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    # --- MG-582: Round 4 features may be informed like Round 3 ones ------------------------------
    def test_round4_feature_in_informs_accepted(self):
        self.src(0)["informs"].append("MG-583")
        self.d["feature_map"].setdefault("MG-583", {"sources": []})["sources"].append(self.src(0)["id"])
        self.src(1)["category"] = "hci"
        self.src(2)["category"] = "accessibility"
        self.src(3)["category"] = "daw-practice"
        self.save()
        r = self.run_check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_four_digit_source_id_accepted(self):  # MG-587: Round 4 sources use S1000+ ids
        self.src(0)["id"] = "S1999"
        self.save()
        r = self.run_check()
        self.assertNotIn("S1999.id: must match", r.stdout)

    def test_five_digit_source_id_rejected(self):
        self.src(0)["id"] = "S12345"
        self.assertFails("must match")

    def test_round4_informs_without_feature_map_entry(self):
        self.src(0)["informs"].append("MG-590")
        self.assertFails("MG-590")

    def test_feature_without_source_or_rationale(self):
        self.d["feature_map"]["MG-221"] = {"sources": [], "rationale": "seems fine"}
        self.assertFails("MG-221")

    def test_feature_references_missing_source(self):
        self.d["feature_map"]["MG-168"]["sources"].append("S999")
        self.assertFails("S999")

    def test_informs_inconsistent_with_map(self):
        s = self.src(0)
        fid = s["informs"][0]
        self.d["feature_map"][fid]["sources"] = [x for x in self.d["feature_map"][fid]["sources"] if x != s["id"]]
        if not self.d["feature_map"][fid]["sources"]:
            self.d["feature_map"][fid]["rationale"] = "No external source needed: fixture."
        self.assertFails("inconsistent")

    def test_clearance_claim_in_source(self):
        sid = self.src(9)["id"]
        self.src(9)["provenance_license"] = "Technique is cleared for use and safe."
        self.assertFails(f"{sid}.provenance_license")

    def test_wrong_schema_version(self):
        self.d["schema_version"] = 3
        self.assertFails("schema_version")

    # --- T014 Markdown register drift (FR-006) ------------------------------------------------
    def run_register(self, md_text):
        self.save()
        md = self.tmp / f"{self._testMethodName}.md"
        md.write_text(md_text, encoding="utf-8")
        return subprocess.run([sys.executable, "-I", str(TOOL), "--file", str(self.path), "--register", str(md)],
                              cwd=ROOT, capture_output=True, text=True, timeout=60)

    def test_register_markdown_in_sync(self):
        md = (ROOT / "docs" / "lab" / "engineering" / "research" / "source-register.md").read_text(encoding="utf-8")
        r = self.run_register(md)
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_register_markdown_missing_source(self):
        md = (ROOT / "docs" / "lab" / "engineering" / "research" / "source-register.md").read_text(encoding="utf-8")
        sid = self.src(10)["id"]
        r = self.run_register(md.replace(f"**{sid}**", "**removed**"))
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn(f"register.md: source {sid} missing", r.stdout)

    def test_register_markdown_unknown_source(self):
        md = (ROOT / "docs" / "lab" / "engineering" / "research" / "source-register.md").read_text(encoding="utf-8")
        r = self.run_register(md + "\n**S9998** invented entry\n")  # MG-583: S998 is now registered
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("S9998", r.stdout)

    def test_register_markdown_missing_feature(self):
        md = (ROOT / "docs" / "lab" / "engineering" / "research" / "source-register.md").read_text(encoding="utf-8")
        r = self.run_register(md.replace("| MG-250 |", "| removed |"))
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("MG-250", r.stdout)

    def test_missing_file_exit_2(self):
        r = self.run_check(self.tmp / "nope.json")
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    def test_invalid_json_exit_2(self):
        self.path.write_text("{not json", encoding="utf-8")
        r = self.run_check()
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn("ERROR", r.stdout)


if __name__ == "__main__":
    unittest.main(verbosity=2)
