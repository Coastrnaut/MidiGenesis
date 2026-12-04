"""MG-644 negative suite for scripts/round6_migration_check.py: the Round 5 archive, the six plan documents, the Round 6
active plan and its feature index, the plan entries against the proposal, the R6 <-> MG id map and its freeze
reference, the append manifest, the ledger before and after the extend (prior records unchanged) and the Round 6 path
rules; the Round 6 amendment rp178 (MG-828..MG-835, `ledger.py amend-round6`): frozen id map plus amendment pairs,
the amendment manifest and the amended ledger state. Every case mutates in-memory copies; no repository file is
written."""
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
import ledger as L  # noqa: E402
import round6_migration_check as r6  # noqa: E402
import round5_migration_check as r5  # noqa: E402

TOOL = ROOT / "scripts" / "round6_migration_check.py"
LAST = L.round6_planned_last()  # MG-835 with rp178 only; later amendments of the id map (cpptools, ...) extend it
N6 = LAST - 643  # Round 6 records including every amendment
NA = LAST - 827  # amendment records


def pre_extend_ledger() -> dict:
    d = json.loads((ROOT / ".autonomy" / "ledger.json").read_text(encoding="utf-8"))
    d["features"] = [f for f in d["features"] if int(f["id"][3:]) <= 643]
    d.pop("round6", None)
    d.pop("round6_amendments", None)  # Round 6 amendment rp178
    if int(str(d.get("current", "MG-001"))[3:]) > 643:
        d["current"] = "MG-643"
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
            src = subprocess.run(["git", "show", f"{r6.ROUND5_SOURCE_REV}:autocreator.md"], cwd=ROOT,
                                 capture_output=True)
            if src.returncode:
                raise unittest.SkipTest("Round 5 plan revision unavailable (full history needed)")
            man = json.loads((ROOT / r6.MANIFEST).read_text(encoding="utf-8"))
            pre = pre_extend_ledger()
            post, errs = L.plan_extend(pre, L.parse_spec(), man, head(), L.ROUNDS[6])
            if errs:
                raise AssertionError("; ".join(errs))
            aman = json.loads((ROOT / r6.AMEND_MANIFEST).read_text(encoding="utf-8"))
            amans, amended = {}, post
            for a in L.ROUND6_AMENDMENT_LIST:  # every amendment of the id map, in order
                amans[a["name"]] = json.loads((ROOT / a["manifest"]).read_text(encoding="utf-8"))
                amended, errs = L.plan_amend6(amended, L.parse_spec(), amans[a["name"]], head(), a["name"])
                if errs:
                    raise AssertionError("; ".join(errs))
            cls.cache = {
                "pre": pre, "post": post, "amended": amended, "manifest": man, "amend_manifest": aman, "amend_manifests": amans,
                "id_map": json.loads((ROOT / r6.ID_MAP).read_text(encoding="utf-8")),
                "proposal": json.loads((ROOT / r6.PROPOSAL).read_text(encoding="utf-8")),
                "experiments": (ROOT / r6.EXPERIMENTS).read_bytes(),
                "plans": [(n, (ROOT / p).read_text(encoding="utf-8")) for n, p in r6.DEFAULT_PLANS],
                "round6_plan": (ROOT / r6.ROUND6_PLAN).read_text(encoding="utf-8"),
                "archive": (ROOT / r6.ARCHIVE).read_bytes(), "source": src.stdout,
                "paths": r6.path_texts(ROOT),
            }
        return copy.deepcopy(cls.cache)


class AuditTest(unittest.TestCase):
    def setUp(self):
        self.x = Fixture.load()
        self.ledger = self.x["pre"]
        self.baseline = None

    def audit(self):
        x = self.x
        return r6.audit(self.ledger, x["manifest"], x["id_map"], x["proposal"], x["experiments"], x["plans"],
                        x["round6_plan"], x["archive"], x["source"], baseline=self.baseline, paths=x["paths"],
                        amend_manifest={**x["amend_manifests"], "rp178": x["amend_manifest"]})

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

    def amended(self):
        self.ledger = self.x["amended"]
        self.baseline = copy.deepcopy(self.x["pre"])

    def set_plan(self, name, text):
        self.x["plans"] = [(n, text if n == name else t) for n, t in self.x["plans"]]

    def plan(self, name):
        return dict(self.x["plans"])[name]

    # --- US1: archive and plan documents ---
    def test_pre_extend_passes(self):  # US4-1
        r = self.assertPasses()
        info = "\n".join(r.info)
        self.assertIn("state: pre-extend", info)
        self.assertIn(f"round1 136, round2 165, round3 280, round4 30, round5 32, active {N6}", info)

    def test_archive_byte_drift(self):  # US1-1, US1-4
        self.x["archive"] = self.x["archive"].replace(b"Round 5", b"Round five", 1)
        self.assertFails("archive", "byte-identical")

    def test_archive_single_character_drift(self):
        a = bytearray(self.x["archive"])
        a[-2] = ord("X")
        self.x["archive"] = bytes(a)
        self.assertFails("archive")

    def test_archive_checkout_line_endings_accepted(self):
        self.x["archive"] = self.x["archive"].replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        self.assertPasses()

    def test_round6_id_missing_from_active_plan(self):  # US1-2
        text = self.plan("active").replace("#### MG-700 — ", "#### MG-70x — ")
        self.set_plan("active", text)
        self.assertFails("MG-700")

    def test_round6_id_duplicated(self):
        a = self.plan("active")
        block = r6.entry_blocks(a)["MG-700"]
        self.set_plan("active", a + "\n\n" + block + "\n")
        self.assertFails("MG-700")

    def test_active_entry_drift(self):  # US1-4
        a = self.plan("active")
        block = r6.entry_blocks(a)["MG-700"]
        self.set_plan("active", a.replace(block, block.replace("**Scope:** ", "**Scope:** Drifted. ", 1)))
        self.assertFails("MG-700 plan: active entry differs from")

    def test_round6_plan_stale_against_proposal(self):
        self.x["proposal"]["features"][3]["scope"] = "Changed by research."
        self.assertFails("round6-plan.md", "differs from a fresh render")

    def test_feature_index_row_missing(self):
        self.set_plan("active", self.plan("active").replace("| MG-700 |", "| MG-7000 |", 1))
        self.assertFails("MG-700 index")

    def test_feature_index_row_name_drift(self):
        a = self.plan("active")
        name = rec(self.x["manifest"], "MG-700")["name"]
        self.set_plan("active", a.replace(f"| MG-700 | {name} |", "| MG-700 | Other name |", 1))
        self.assertFails("MG-700 index: row name differs")

    def test_round5_entry_in_active_plan(self):  # US1-3
        a = self.plan("active")
        block = r6.entry_blocks(self.plan("round5"))["MG-620"]
        self.set_plan("active", a + "\n\n" + block + "\n")
        self.assertFails("MG-620")

    # --- US3: id map ---
    def test_id_map_bijection_passes(self):  # US3-1
        r = self.assertPasses()
        self.assertIn(f"id map: {N6} R6 ids <-> {N6} MG ids (184 frozen, {NA} amended)", "\n".join(r.info))

    def test_id_map_duplicate_mg(self):  # US3-3
        self.x["id_map"]["features"][5]["mg"] = self.x["id_map"]["features"][4]["mg"]
        self.assertFails("id map", self.x["id_map"]["features"][4]["mg"])

    def test_id_map_missing_r6(self):
        gone = self.x["id_map"]["features"].pop(7)["r6"]
        self.assertFails("id map", gone)

    def test_id_map_differs_from_proposal_order(self):
        f = self.x["id_map"]["features"]
        f[10]["mg"], f[11]["mg"] = f[11]["mg"], f[10]["mg"]
        self.assertFails("id map", "map differently from the frozen extend mapping")

    def test_freeze_sha_mismatch(self):  # US3-2
        self.x["experiments"] = self.x["experiments"] + b"\nedited\n"
        self.assertFails("experiments_r6_sha256", "freeze reference")

    def test_freeze_sha_crlf_checkout_accepted(self):
        self.x["experiments"] = self.x["experiments"].replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        self.assertPasses()

    # --- manifest ---
    def test_manifest_header(self):
        self.x["manifest"]["new_count"] = 183
        self.assertFails("manifest new_count")

    def test_manifest_record_not_pending(self):
        rec(self.x["manifest"], "MG-650")["state"] = "pass"
        self.assertFails("MG-650 manifest")

    def test_manifest_notes_differ_from_id_map(self):
        rec(self.x["manifest"], "MG-650")["notes"] = ["R6 id: R6-999"]
        self.assertFails("MG-650 notes")

    def test_manifest_identity_drift(self):
        rec(self.x["manifest"], "MG-650")["scope"] = "drifted"
        self.assertFails("MG-650 scope")

    # --- US4: ledger states ---
    def test_pre_extend_with_round6_block_fails(self):
        self.ledger["round6"] = copy.deepcopy(self.x["post"]["round6"])
        self.assertFails("ledger")

    def test_pre_extend_without_round5_fails(self):
        del self.ledger["round5"]
        self.assertFails("round5: not declared")

    def test_extended_passes(self):  # US2-1, US4-2
        self.extended()
        r = self.assertPasses()
        self.assertIn("state: extended", "\n".join(r.info))

    def test_extended_without_baseline_fails(self):
        self.extended()
        self.baseline = None
        self.assertFails("baseline")

    def test_extended_digest_mismatch(self):  # US4-3
        self.extended()
        self.ledger["round6"]["baseline_records_sha256"] = "0" * 64
        self.assertFails("baseline_records_sha256")

    def test_extended_tampered_historical_record(self):  # US4-3, SC-005
        self.extended()
        rec(self.ledger, "MG-020")["name"] = "Renamed"
        self.assertFails("MG-020")

    def test_extended_round6_identity_drift(self):
        self.extended()
        rec(self.ledger, "MG-700")["slug"] = "other"
        self.assertFails("MG-700 slug")

    def test_extended_round6_progress_allowed(self):
        self.extended()
        f = rec(self.ledger, "MG-700")
        f["state"], f["next_action"] = "in_progress", "implementing"
        self.assertPasses()

    def test_extended_block_fields(self):
        self.extended()
        self.ledger["round6"]["historical_plan"] = "autocreator.md"
        self.assertFails("round6 historical_plan")

    def test_extended_count_mismatch(self):
        self.extended()
        self.ledger["features"].pop()
        self.assertFails("MG-827")

    # --- Round 6 amendment rp178 (MG-828..MG-835) ---
    def test_plan_render_uses_frozen_id_map_not_mg_order(self):
        r = self.assertPasses()
        info = "\n".join(r.info)
        self.assertIn(f"{N6} entries equal a fresh render of the proposal (frozen id map, {NA} amended)", info)
        self.assertIn("deferred:", info)
        self.assertIn("MG-769, MG-827", info)
        # mg_order would renumber the frozen ids: the audit never derives MG ids from it
        mapping, errs = r6.boot.assign_ids(self.x["proposal"])
        self.assertEqual(errs, [])
        frozen = {e["r6"]: e["mg"] for e in self.x["id_map"]["features"]}
        self.assertTrue(any(mapping[k] != frozen[k] for k in frozen))

    def test_amended_passes(self):
        self.amended()
        r = self.assertPasses()
        info = "\n".join(r.info)
        self.assertIn(f"state: amended ({LAST} records MG-001..MG-{LAST:03d}; amendment rp178 MG-828..MG-835", info)
        self.assertIn(f"round6: {N6} records match the manifests", info)

    def test_amended_progress_allowed(self):
        self.amended()
        f = rec(self.ledger, "MG-830")
        f["state"], f["next_action"] = "in_progress", "implementing"
        self.assertPasses()

    def test_amended_identity_drift(self):
        self.amended()
        rec(self.ledger, "MG-830")["scope"] = "drifted"
        self.assertFails("MG-830 scope")

    def test_amended_notes_drift(self):
        self.amended()
        rec(self.ledger, "MG-831")["notes"] = rec(self.ledger, "MG-831")["notes"][:-1]
        self.assertFails("MG-831 notes")

    def test_amended_missing_block(self):
        self.amended()
        del self.ledger["round6_amendments"]
        self.assertFails("round6_amendments")

    def test_amended_partial(self):
        self.amended()
        self.ledger["features"].pop()
        self.assertFails(f"MG-{LAST:03d}")

    def test_amended_frozen_record_tampered(self):
        self.amended()
        rec(self.ledger, "MG-700")["slug"] = "other"
        self.assertFails("MG-700 slug")

    def test_amendment_pair_drift_in_id_map(self):
        f = self.x["id_map"]["features"]
        a = next(e for e in f if e["r6"] == "R6-252")
        b = next(e for e in f if e["r6"] == "R6-253")
        a["mg"], b["mg"] = b["mg"], a["mg"]
        self.assertFails("id map: amended R6-252 maps to MG-829, expected MG-828")

    def test_amended_id_map_entry_drift(self):
        next(e for e in self.x["id_map"]["features"] if e["r6"] == "R6-255")["theme"] = "T99"
        self.assertFails("amended entry R6-255 differs from the proposal")

    def test_amended_id_map_batch_drift_allowed(self):
        next(e for e in self.x["id_map"]["features"] if e["r6"] == "R6-255")["batch"] = 99
        self.assertPasses()

    def test_new_proposal_feature_without_mg_id(self):
        extra = copy.deepcopy(self.x["proposal"]["features"][-1])
        extra["id"] = "R6-299"
        self.x["proposal"]["features"].append(extra)
        self.x["proposal"]["mg_order"].append("R6-299")
        self.x["proposal"]["new_count"] += 1
        self.x["proposal"]["cumulative_count"] += 1
        self.assertFails("R6-299")

    def test_amend_manifest_header_and_drift(self):
        self.x["amend_manifest"]["new_count"] = 7
        self.assertFails("amendment manifest new_count")
        self.x = Fixture.load()
        rec(self.x["amend_manifest"], "MG-833")["name"] = "Renamed"
        self.assertFails("MG-833 name")

    def test_amend_manifest_missing(self):
        self.x["amend_manifest"] = None
        self.assertFails("amendment manifest")

    def test_amended_entry_drift_against_round6_plan(self):
        a = self.plan("active")
        block = r6.entry_blocks(a)["MG-832"]
        self.set_plan("active", a.replace(block, block.replace("**Scope:** ", "**Scope:** Drifted. ", 1)))
        self.assertFails("MG-832 plan: active entry differs from")

    # --- US4-4: path rules ---
    def test_paths_clean(self):
        r = self.assertPasses()
        self.assertIn("paths:", "\n".join(r.info))

    def test_retired_path_flagged(self):
        name = r6.ACTIVE
        self.x["paths"]["texts"][name] += "\nSee docs/round6/results/E-01.\n"
        self.assertFails("retired path docs/round6/")

    def test_retired_rule_text_allowed(self):
        name = r6.ACTIVE
        self.x["paths"]["texts"][name] += "\nA check finds no reference to the retired docs/round6/ path.\n"
        self.assertPasses()

    def test_wrong_active_plan_path_flagged(self):
        name = r6.ACTIVE
        self.x["paths"]["texts"][name] += "\nRead autocreator.md and docs/autocreator.md.\n"
        self.assertFails("autocreator.md")

    def test_engineering_output_under_research_flagged(self):
        name = r6.ROUND6_PLAN
        self.x["paths"]["texts"][name] += "\nWrite docs/lab/round6/evidence-build.json.\n"
        self.assertFails("docs/lab/round6/evidence-build.json")

    def test_engineering_output_file_misplaced(self):
        self.x["paths"]["files"].add("docs/lab/round6/id-map.json")
        self.assertFails("docs/lab/round6/id-map.json")


def round5_baseline(x: dict) -> dict:
    """The ledger at round5.baseline_revision, as round5_migration_check.py reads it. Not derived from the current
    ledger: its first 611 records may carry allowed historical changes (a re-gated real_validation evidence digest)
    that the audit reports as allowed but that are not in the baseline digest."""
    rev = x["pre"]["round5"]["baseline_revision"]
    g = subprocess.run(["git", "show", f"{rev}:.autonomy/ledger.json"], cwd=ROOT, capture_output=True)
    if g.returncode:
        raise unittest.SkipTest(f"git history unavailable (round5 baseline {rev[:10]})")
    return json.loads(g.stdout.decode("utf-8"))


class Round5ScopeTest(unittest.TestCase):
    """US4-2: the Round 5 audit reads the Round 5 archive and sets aside the Round 6 records."""

    def test_round5_audit_on_round6_extended_copy(self):
        x = Fixture.load()
        base5 = round5_baseline(x)
        rv = r5.audit(x["post"], json.loads((ROOT / r5.MANIFEST).read_text(encoding="utf-8")),
                      [(n, (ROOT / p).read_text(encoding="utf-8")) for n, p in r5.DEFAULT_PLANS],
                      (ROOT / r5.OWNER_PLAN).read_text(encoding="utf-8"), (ROOT / r5.ARCHIVE).read_bytes(),
                      subprocess.run(["git", "show", f"{r5.ROUND4_SOURCE_REV}:autocreator.md"], cwd=ROOT,
                                     capture_output=True).stdout, baseline=base5)
        self.assertEqual(rv.problems, [], "\n".join(rv.problems))
        self.assertIn("later rounds: 184 records after MG-643", "\n".join(rv.info))

    def test_round5_audit_on_amended_copy(self):
        x = Fixture.load()
        base5 = round5_baseline(x)
        rv = r5.audit(x["amended"], json.loads((ROOT / r5.MANIFEST).read_text(encoding="utf-8")),
                      [(n, (ROOT / p).read_text(encoding="utf-8")) for n, p in r5.DEFAULT_PLANS],
                      (ROOT / r5.OWNER_PLAN).read_text(encoding="utf-8"), (ROOT / r5.ARCHIVE).read_bytes(),
                      subprocess.run(["git", "show", f"{r5.ROUND4_SOURCE_REV}:autocreator.md"], cwd=ROOT,
                                     capture_output=True).stdout, baseline=base5)
        self.assertEqual(rv.problems, [], "\n".join(rv.problems))
        self.assertIn(f"later rounds: {N6} records after MG-643", "\n".join(rv.info))
        self.assertEqual(dict(r5.DEFAULT_PLANS)["round5"], "docs/lab/engineering/rounds/archive/autocreator-round5.md")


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
        self.assertRegex(r.stdout, r"round6 migration: OK \(pre-extend\)")

    def test_cli_extended_ok_with_baseline_file(self):
        r = self.cli("--ledger", self.write("post.json", self.x["post"]),
                     "--baseline-ledger", self.write("base.json", self.x["pre"]))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"round6 migration: OK \(extended\)")

    def test_cli_amended_ok(self):
        r = self.cli("--ledger", self.write("amended.json", self.x["amended"]),
                     "--baseline-ledger", self.write("base.json", self.x["pre"]))
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertRegex(r.stdout, r"round6 migration: OK \(amended\)")

    def test_cli_tampered_exits_1(self):
        post = copy.deepcopy(self.x["post"])
        rec(post, "MG-020")["name"] = "Renamed"
        r = self.cli("--ledger", self.write("post.json", post), "--baseline-ledger", self.write("b.json", self.x["pre"]))
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        self.assertIn("FAIL: MG-020", r.stdout)
        self.assertRegex(r.stdout, r"round6 migration: FAILED \(\d+ problems?\)")

    def test_cli_unreadable_exits_2(self):
        r = self.cli("--ledger", str(self.tmp / "missing.json"))
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    def test_cli_bad_source_revision_exits_2(self):
        r = self.cli("--round5-source-rev", "0" * 40)
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    def test_live_repository_passes(self):
        r = subprocess.run([sys.executable, "-I", str(TOOL), "check"], cwd=ROOT, capture_output=True, text=True,
                           encoding="utf-8", errors="replace")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main(verbosity=2)
