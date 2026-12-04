"""MG-612 acceptance: the Round 5 migration audit proves the Round 4 archive is byte-identical, the active plan carries
the owner's 32 entries, the provenance manifest matches the plan, and the ledger is in a valid state: pre-extend (611
records, Round 5 planned) or extended (643 records, prior records unchanged against the baseline, Round 5 identity equal
to manifest and plan). Every defect is planted in memory or in a temporary copy; tracked files are never written."""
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
import round5_migration_check as r5  # noqa: E402
import ledger as L  # noqa: E402

TOOL = ROOT / "scripts" / "round5_migration_check.py"


def pre_extend_ledger() -> dict:
    d = json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
    d["features"] = [f for f in d["features"] if int(f["id"][3:]) <= 611]
    d.pop("round5", None)
    d.pop("round6", None)  # MG-644: the live ledger may already declare Round 6 (MG-644..MG-827)
    d.pop("round6_amendments", None)  # Round 6 amendment rp178
    return d


def head() -> str:
    return subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()


def rec(d: dict, fid: str) -> dict:
    return next(f for f in d["features"] if f["id"] == fid)


class Fixture:
    cache = None

    @classmethod
    def load(cls):
        if cls.cache is None:
            src = subprocess.run(["git", "show", f"{r5.ROUND4_SOURCE_REV}:autocreator.md"], cwd=ROOT,
                                 capture_output=True)
            if src.returncode:
                raise unittest.SkipTest("Round 4 plan revision unavailable (full history needed)")
            man = json.loads((ROOT / r5.MANIFEST).read_text(encoding="utf-8"))
            pre = pre_extend_ledger()
            post, errs = L.plan_extend(pre, L.parse_spec(), man, head(), L.ROUNDS[5])
            if errs:
                raise AssertionError("; ".join(errs))
            cls.cache = {
                "pre": pre, "post": post, "manifest": man,
                "plans": [(n, (ROOT / p).read_text(encoding="utf-8")) for n, p in r5.DEFAULT_PLANS],
                "owner": (ROOT / r5.OWNER_PLAN).read_text(encoding="utf-8"),
                "archive": (ROOT / r5.ARCHIVE).read_bytes(), "source": src.stdout,
            }
        return copy.deepcopy(cls.cache)


class AuditTest(unittest.TestCase):
    def setUp(self):
        self.x = Fixture.load()
        self.ledger = self.x["pre"]
        self.baseline = None

    def audit(self):
        x = self.x
        return r5.audit(self.ledger, x["manifest"], x["plans"], x["owner"], x["archive"], x["source"],
                        baseline=self.baseline)

    def assertFails(self, *needles):
        r = self.audit()
        self.assertTrue(r.problems, "expected the audit to fail")
        text = "\n".join(r.problems)
        for n in needles:
            self.assertIn(n, text)
        return r

    def assertPasses(self):
        r = self.audit()
        self.assertEqual(r.problems, [], "\n".join(r.problems))
        return r

    def extended(self):
        self.ledger = self.x["post"]
        self.baseline = copy.deepcopy(self.x["pre"])

    def set_plan(self, name, text):
        self.x["plans"] = [(n, text if n == name else t) for n, t in self.x["plans"]]

    def plan(self, name):
        return dict(self.x["plans"])[name]

    # --- plan documents (FR-001..FR-003) ---
    def test_pre_extend_passes(self):
        r = self.assertPasses()
        info = "\n".join(r.info)
        self.assertIn("state: pre-extend", info)
        self.assertIn("round1 136, round2 165, round3 280, round4 30, round5 32", info)
        self.assertIn("archive: byte-identical", info)

    def test_archive_byte_drift(self):
        self.x["archive"] = self.x["archive"] + b"\n"
        self.assertFails("archive", "differs")

    def test_archive_single_character_drift(self):
        self.x["archive"] = self.x["archive"].replace(b"MG-600", b"MG-6OO", 1)
        self.assertFails("archive")

    def test_archive_checkout_line_endings_accepted(self):
        self.x["archive"] = self.x["archive"].replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        self.assertPasses()

    def test_active_entry_drift_from_owner_plan(self):
        a = self.plan("round5")
        i = a.index("#### MG-629 — ")
        j = a.index("**Scope:**", i)
        self.set_plan("round5", a[:j] + "**Scope:** Changed. " + a[j + len("**Scope:** "):])
        self.assertFails("MG-629", "owner plan")

    def test_active_prompt_block_drift(self):
        a = self.plan("round5")
        self.set_plan("round5", a.replace("/speckit-converge MG-633:", "/speckit-converge MG-6E3:", 1))
        self.assertFails("MG-633")

    def test_active_phase_drift(self):
        a = self.plan("round5")
        self.set_plan("round5", a.replace("### Phase — Album production", "### Phase — Album work", 1))
        self.assertFails("MG-629", "phase")

    def test_round5_id_missing_from_active_plan(self):
        a = self.plan("round5")
        start, end = a.index("#### MG-630 — "), a.index("#### MG-631 — ")
        self.set_plan("round5", a[:start] + a[end:])
        self.assertFails("MG-630", "missing")

    def test_round5_id_duplicated(self):
        a = self.plan("round5")
        start, end = a.index("#### MG-630 — "), a.index("#### MG-631 — ")
        self.set_plan("round5", a[:end] + a[start:end] + a[end:])
        self.assertFails("MG-630", "duplicate")

    def test_round4_entry_in_active_plan(self):
        a = self.plan("round5")
        self.set_plan("round5", a + "\n#### MG-611 — Role tool sets and tool-use prompting\n")
        self.assertFails("MG-611")

    def test_feature_index_row_missing(self):
        a = self.plan("round5")
        self.set_plan("round5", a.replace("| MG-640 | Song and album guide | pending |\n", "", 1))
        self.assertFails("MG-640", "index")

    def test_feature_index_row_name_drift(self):
        a = self.plan("round5")
        self.set_plan("round5", a.replace("| MG-640 | Song and album guide | pending |",
                                          "| MG-640 | Song guide | pending |", 1))
        self.assertFails("MG-640", "index")

    def test_owner_plan_entry_missing(self):
        owner = self.x["owner"]
        start, end = owner.index("#### MG-643 - "), len(owner)
        self.x["owner"] = owner[:start]
        self.assertFails("owner plan")

    def test_manifest_drift(self):
        rec(self.x["manifest"], "MG-618")["slug"] = "mg-618-renamed"
        self.assertFails("MG-618", "manifest")

    def test_manifest_header(self):
        self.x["manifest"]["cumulative_count"] = 644
        self.assertFails("cumulative_count")

    def test_manifest_record_not_pending(self):
        rec(self.x["manifest"], "MG-620")["state"] = "pass"
        self.assertFails("MG-620", "pending")

    # --- ledger states (FR-005, FR-009) ---
    def test_pre_extend_with_round5_block_fails(self):
        self.ledger["round5"] = copy.deepcopy(self.x["post"]["round5"])
        self.assertFails("round5")

    def test_pre_extend_with_partial_append_fails(self):
        self.ledger["features"].append(copy.deepcopy(self.x["post"]["features"][611]))
        self.assertFails("MG-612")

    def test_pre_extend_missing_record_fails(self):
        del self.ledger["features"][300]
        self.assertFails("MG-301")

    def test_pre_extend_without_round4_fails(self):
        del self.ledger["round4"]
        self.assertFails("round4")

    def test_extended_passes(self):
        self.extended()
        r = self.assertPasses()
        info = "\n".join(r.info)
        self.assertIn("state: extended", info)
        self.assertIn("historical: 611 records, 611 unchanged", info)
        self.assertIn("round5: 32 records match the manifest and the plan", info)

    def test_extended_without_baseline_fails(self):
        self.extended()
        self.baseline = None
        self.assertFails("baseline")

    def test_extended_digest_mismatch(self):
        self.extended()
        self.ledger["round5"]["baseline_records_sha256"] = "0" * 64
        self.assertFails("baseline_records_sha256")

    def test_extended_bad_revision(self):
        self.extended()
        self.ledger["round5"]["baseline_revision"] = "HEAD"
        self.assertFails("baseline_revision")

    def test_extended_tampered_historical_record(self):
        self.extended()
        rec(self.ledger, "MG-600")["scope"] += " (edited)"
        self.assertFails("MG-600", "scope")

    def test_extended_status_reset(self):
        self.extended()
        rec(self.ledger, "MG-590")["state"] = "pending"
        self.assertFails("MG-590", "reset")

    def test_extended_annotation_allowed(self):
        self.extended()
        rec(self.ledger, "MG-400")["next_action"] = "none (lead note)"
        r = self.assertPasses()
        self.assertTrue(any("MG-400 lead annotation only" in a for a in r.allowed), r.allowed)

    def test_extended_reappended(self):
        self.extended()
        self.ledger["features"] += copy.deepcopy(self.x["post"]["features"][611:])
        self.assertFails("MG-612", "duplicate")

    def test_extended_round5_identity_drift(self):
        self.extended()
        rec(self.ledger, "MG-625")["acceptance"] = "changed"
        self.assertFails("MG-625", "acceptance")

    def test_extended_round5_progress_allowed(self):
        self.extended()
        rec(self.ledger, "MG-613").update(state="in_progress", notes=["bound"], next_action="implement")
        self.assertPasses()

    def test_extended_round5_block_fields(self):
        self.extended()
        self.ledger["round5"]["historical_plan"] = "autocreator.md"
        self.assertFails("historical_plan")

    def test_extended_count_mismatch(self):
        self.extended()
        self.ledger["features"].pop()
        self.assertFails("MG-643")


class CliTest(unittest.TestCase):
    def setUp(self):
        self.x = Fixture.load()
        self.tmp = Path(tempfile.mkdtemp())

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    def write(self, name, obj):
        p = self.tmp / name
        p.write_text(json.dumps(obj), encoding="utf-8")
        return str(p)

    def cli(self, *args):
        return subprocess.run([sys.executable, "-I", str(TOOL), "check", "--no-validators", *args], cwd=ROOT,
                              capture_output=True, text=True, encoding="utf-8", errors="replace")

    def test_cli_pre_extend_ok(self):
        r = self.cli("--ledger", self.write("pre.json", self.x["pre"]))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"round5 migration: OK \(pre-extend\)")

    def test_cli_extended_ok_with_baseline_file(self):
        r = self.cli("--ledger", self.write("post.json", self.x["post"]),
                     "--baseline-ledger", self.write("base.json", self.x["pre"]))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"round5 migration: OK \(extended\)")

    def test_cli_tampered_exits_1(self):
        post = copy.deepcopy(self.x["post"])
        rec(post, "MG-020")["name"] = "Renamed"
        r = self.cli("--ledger", self.write("post.json", post), "--baseline-ledger", self.write("b.json", self.x["pre"]))
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("FAIL: MG-020", r.stdout)
        self.assertRegex(r.stdout, r"round5 migration: FAILED \(\d+ problems?\)")

    def test_cli_unreadable_exits_2(self):
        r = self.cli("--ledger", str(self.tmp / "missing.json"))
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    def test_cli_bad_source_revision_exits_2(self):
        r = self.cli("--round4-source-rev", "0" * 40)
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    def test_live_repository_passes(self):
        r = subprocess.run([sys.executable, "-I", str(TOOL), "check"], cwd=ROOT, capture_output=True, text=True,
                           encoding="utf-8", errors="replace")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
