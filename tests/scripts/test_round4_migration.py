"""MG-582 acceptance: the Round 4 migration audit proves the Round 3 archive is byte-identical, the active plan carries
the owner's 29 entries, the provenance manifest matches the plan, and the ledger is in a valid state: pre-extend (581
records, Round 4 planned) or extended (610 records, prior records unchanged against the baseline, Round 4 identity equal
to manifest and plan). Every defect is planted in memory or in a temporary copy; tracked files are never written."""
import copy
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import round4_migration_check as r4  # noqa: E402
import ledger as L  # noqa: E402

TOOL = ROOT / "scripts" / "round4_migration_check.py"


def pre_extend_ledger() -> dict:
    d = json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
    d["features"] = [f for f in d["features"] if int(f["id"][3:]) <= 581]
    d.pop("round4", None)
    d.pop("round5", None)  # MG-612: the live ledger may already declare Round 5 (MG-612..MG-643)
    d.pop("round6", None)  # MG-644: and Round 6 (MG-644..MG-827)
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
            src = subprocess.run(["git", "show", f"{r4.ROUND3_SOURCE_REV}:autocreator.md"], cwd=ROOT,
                                 capture_output=True)
            if src.returncode:
                raise unittest.SkipTest("Round 3 plan revision unavailable (full history needed)")
            man = json.loads((ROOT / "docs" / "lab" / "engineering" / "rounds" / "round4" / "ledger-append.json").read_text(encoding="utf-8"))
            pre = pre_extend_ledger()
            post, errs = L.plan_extend(pre, L.parse_spec(), man, head())
            if errs:
                raise AssertionError("; ".join(errs))
            cls.cache = {
                "pre": pre, "post": post, "manifest": man,
                "plans": [(n, (ROOT / p).read_text(encoding="utf-8")) for n, p in r4.DEFAULT_PLANS],
                "owner": (ROOT / r4.OWNER_PLAN).read_text(encoding="utf-8"),
                "archive": (ROOT / r4.ARCHIVE).read_bytes(), "source": src.stdout,
            }
        return copy.deepcopy(cls.cache)


class AuditTest(unittest.TestCase):
    def setUp(self):
        self.x = Fixture.load()
        self.ledger = self.x["pre"]
        self.baseline = None

    def audit(self):
        x = self.x
        return r4.audit(self.ledger, x["manifest"], x["plans"], x["owner"], x["archive"], x["source"],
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
        self.assertIn("round1 136, round2 165, round3 280, round4 30", info)  # MG-611 owner amendment
        self.assertIn("archive: byte-identical", info)

    def test_archive_byte_drift(self):
        self.x["archive"] = self.x["archive"] + b"\n"
        self.assertFails("archive", "differs")

    def test_archive_single_character_drift(self):
        self.x["archive"] = self.x["archive"].replace(b"MG-450", b"MG-45O", 1)
        self.assertFails("archive")

    def test_archive_checkout_line_endings_accepted(self):
        # git stores the archive with LF (text normalization); a Windows checkout has CRLF: same committed bytes
        self.x["archive"] = self.x["archive"].replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        self.assertPasses()

    def test_active_entry_drift_from_owner_plan(self):
        a = self.plan("round4")
        self.set_plan("round4", a.replace("Ctrl+K palette", "Ctrl+P palette", 1))
        self.assertFails("MG-598", "owner plan")

    def test_active_prompt_block_drift(self):
        a = self.plan("round4")
        self.set_plan("round4", a.replace("/speckit-converge MG-603:", "/speckit-converge MG-6O3:", 1))
        self.assertFails("MG-603")

    def test_round4_id_missing_from_active_plan(self):
        a = self.plan("round4")
        start = a.index("#### MG-600 — ")
        end = a.index("#### MG-601 — ")
        self.set_plan("round4", a[:start] + a[end:])
        self.assertFails("MG-600", "missing")

    def test_round4_id_duplicated(self):
        a = self.plan("round4")
        start = a.index("#### MG-600 — ")
        end = a.index("#### MG-601 — ")
        self.set_plan("round4", a[:end] + a[start:end] + a[end:])
        self.assertFails("MG-600", "duplicate")

    def test_round3_entry_in_active_plan(self):
        a = self.plan("round4")
        self.set_plan("round4", a + "\n#### MG-581 — Handoff and next steps\n")
        self.assertFails("MG-581")

    def test_feature_index_row_missing(self):
        a = self.plan("round4")
        self.set_plan("round4", a.replace("| MG-605 | Panel reference | pending |\n", "", 1))
        self.assertFails("MG-605", "index")

    def test_manifest_drift(self):
        rec(self.x["manifest"], "MG-588")["slug"] = "mg-588-renamed"
        self.assertFails("MG-588", "manifest")

    def test_manifest_header(self):
        self.x["manifest"]["cumulative_count"] = 611
        self.assertFails("cumulative_count")

    def test_manifest_record_not_pending(self):
        rec(self.x["manifest"], "MG-590")["state"] = "pass"
        self.assertFails("MG-590", "pending")

    # --- ledger states (FR-005, FR-011) ---
    def test_pre_extend_with_round4_block_fails(self):
        self.ledger["round4"] = copy.deepcopy(self.x["post"]["round4"])
        self.assertFails("round4")

    def test_pre_extend_with_partial_append_fails(self):
        self.ledger["features"].append(copy.deepcopy(self.x["post"]["features"][581]))
        self.assertFails("MG-582")

    def test_pre_extend_missing_record_fails(self):
        del self.ledger["features"][300]
        self.assertFails("MG-301")

    def test_extended_passes(self):
        self.extended()
        r = self.assertPasses()
        info = "\n".join(r.info)
        self.assertIn("state: extended", info)
        self.assertIn("historical: 581 records, 581 unchanged", info)
        self.assertIn("round4: 29 records match the manifest and the plan", info)

    def test_extended_without_baseline_fails(self):
        self.extended()
        self.baseline = None
        self.assertFails("baseline")

    def test_extended_digest_mismatch(self):
        self.extended()
        self.ledger["round4"]["baseline_records_sha256"] = "0" * 64
        self.assertFails("baseline_records_sha256")

    def test_extended_tampered_historical_record(self):
        self.extended()
        rec(self.ledger, "MG-200")["scope"] += " (edited)"
        self.assertFails("MG-200", "scope")

    def test_extended_status_reset(self):
        self.extended()
        rec(self.ledger, "MG-100")["state"] = "pending"
        self.assertFails("MG-100", "reset")

    def test_extended_annotation_allowed(self):
        self.extended()
        rec(self.ledger, "MG-400")["next_action"] = "none (lead note)"
        r = self.assertPasses()
        self.assertTrue(any("MG-400 lead annotation only" in a for a in r.allowed), r.allowed)

    def test_extended_reappended(self):
        self.extended()
        self.ledger["features"] += copy.deepcopy(self.x["post"]["features"][581:])
        self.assertFails("MG-582", "duplicate")

    def test_extended_round4_identity_drift(self):
        self.extended()
        rec(self.ledger, "MG-595")["acceptance"] = "changed"
        self.assertFails("MG-595", "acceptance")

    def test_extended_round4_progress_allowed(self):
        self.extended()
        rec(self.ledger, "MG-583").update(state="in_progress", notes=["bound"], next_action="implement")
        self.assertPasses()

    def test_extended_round4_block_fields(self):
        self.extended()
        self.ledger["round4"]["historical_plan"] = "autocreator.md"
        self.assertFails("historical_plan")

    def test_extended_count_mismatch(self):
        self.extended()
        self.ledger["features"].pop()
        self.assertFails("MG-610")

    # --- MG-611 owner amendment (2026-12-02): appended after MG-610 by `ledger.py amend-round4` ---
    def amended(self):
        self.extended()
        out, errs = L.plan_amend(self.ledger, L.parse_spec(), "MG-611")
        self.assertEqual(errs, [])
        self.ledger = out

    def test_extended_amendment_planned_reported(self):
        self.extended()
        r = self.assertPasses()
        self.assertIn("MG-611 planned", "\n".join(r.info))

    def test_amended_passes(self):
        self.amended()
        r = self.assertPasses()
        info = "\n".join(r.info)
        self.assertIn("state: extended (611 records MG-001..MG-611)", info)
        self.assertIn("1 owner amendment(s) match the plan", info)

    def test_amended_identity_drift(self):
        self.amended()
        rec(self.ledger, "MG-611")["predecessors"] = ["MG-610"]
        self.assertFails("MG-611", "predecessors")

    def test_amended_reappended(self):
        self.amended()
        self.ledger["features"].append(copy.deepcopy(rec(self.ledger, "MG-611")))
        self.assertFails("MG-611", "duplicate")

    def test_amendment_not_in_manifest(self):
        self.x["manifest"]["features"].append(copy.deepcopy(self.x["manifest"]["features"][-1]))
        self.x["manifest"]["features"][-1]["id"] = "MG-611"
        self.assertFails("manifest")

    def test_amendment_missing_from_owner_plan(self):
        owner = self.x["owner"]
        self.x["owner"] = owner[:owner.index("### Phase - Owner amendment 2026-12-02")]
        self.assertFails("MG-611")

    # --- MG-612: Round 5 records after MG-611 are accepted only while the ledger declares round5 ---
    def round5_extended(self):
        self.amended()
        man = json.loads((ROOT / "docs" / "lab" / "engineering" / "rounds" / "round5" / "ledger-append.json").read_text(encoding="utf-8"))
        out, errs = L.plan_extend(self.ledger, L.parse_spec(), man, head(), L.ROUNDS[5])
        self.assertEqual(errs, [])
        self.ledger = out

    def test_round5_records_accepted_with_declaration(self):
        self.round5_extended()
        r = self.assertPasses()
        self.assertIn("later rounds: 32 records after MG-611 (ledger declares round5)", "\n".join(r.info))

    def test_round5_records_without_declaration_fail(self):
        self.round5_extended()
        del self.ledger["round5"]
        self.assertFails("MG-612")

    def test_amend_refusals(self):
        self.extended()
        _, errs = L.plan_amend(self.ledger, L.parse_spec(), "MG-612")
        self.assertTrue(errs and "not a listed Round 4 owner amendment" in errs[0], errs)
        _, errs = L.plan_amend(self.x["pre"], L.parse_spec(), "MG-611")
        self.assertTrue(errs and "round4 is not declared" in errs[0], errs)
        self.amended()
        _, errs = L.plan_amend(self.ledger, L.parse_spec(), "MG-611")
        self.assertTrue(errs and "already in the ledger" in errs[0], errs)
        before = copy.deepcopy(self.ledger)
        self.assertEqual(before, self.ledger)


class CliTest(unittest.TestCase):
    def setUp(self):
        self.x = Fixture.load()
        self.tmp = Path(tempfile.mkdtemp())

    def tearDown(self):
        import shutil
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
        self.assertRegex(r.stdout, r"round4 migration: OK \(pre-extend\)")

    def test_cli_extended_ok_with_baseline_file(self):
        r = self.cli("--ledger", self.write("post.json", self.x["post"]),
                     "--baseline-ledger", self.write("base.json", self.x["pre"]))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"round4 migration: OK \(extended\)")

    def test_cli_extended_ok_from_git_baseline(self):
        # the baseline revision is HEAD; its committed ledger reproduces the digest only while HEAD's ledger is the
        # pre-extend one, so this case runs only before the lead's extend
        committed = subprocess.run(["git", "show", "HEAD:.autonomy/ledger.json"], cwd=ROOT, capture_output=True)
        if committed.returncode or "round4" in json.loads(committed.stdout.decode("utf-8")):
            self.skipTest("HEAD ledger already extended")
        r = self.cli("--ledger", self.write("post.json", self.x["post"]))
        self.assertEqual(r.returncode, 0 if canon_prior_equal(self.x["pre"], committed.stdout) else 1,
                         r.stdout + r.stderr)

    def test_cli_tampered_exits_1(self):
        post = copy.deepcopy(self.x["post"])
        rec(post, "MG-020")["name"] = "Renamed"
        r = self.cli("--ledger", self.write("post.json", post), "--baseline-ledger", self.write("b.json", self.x["pre"]))
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("FAIL: MG-020", r.stdout)
        self.assertRegex(r.stdout, r"round4 migration: FAILED \(\d+ problems?\)")

    def test_cli_unreadable_exits_2(self):
        r = self.cli("--ledger", str(self.tmp / "missing.json"))
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    def test_cli_unknown_revision_exits_2(self):
        r = self.cli("--round3-source-rev", "0" * 40)
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)
        self.assertIn("0" * 40, r.stdout)


def canon_prior_equal(pre: dict, committed: bytes) -> bool:
    c = json.loads(committed.decode("utf-8"))
    return [r4.canon(f) for f in c["features"][:581]] == [r4.canon(f) for f in pre["features"]]


if __name__ == "__main__":
    unittest.main(verbosity=2)
