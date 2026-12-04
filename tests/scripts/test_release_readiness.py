"""MG-571: the release readiness gate reports one honest status per area, lists owner-pending real validation as
pending (never passed), keeps the release on HOLD whatever the area statuses, and rejects fake passes, mock evidence
labelled real, tags and a release candidate recorded as pass (written before the tool).

Every case runs on a synthetic temporary git repository; the live repository is never modified."""
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "release_readiness.py"
sys.path.insert(0, str(ROOT / "scripts"))
from ledger import REAL_GATES  # noqa: E402

GIT_ID = ["-c", "user.name=fixture", "-c", "user.email=fixture@example.invalid", "-c", "core.autocrlf=false",
          "-c", "commit.gpgsign=false"]

PACKAGING = """# Packaging review

## Open owner decisions

- **OD-3** Qt third-party attribution completeness: stays open.

## Decided owner decisions

- **OD-1** LGPL corresponding-source mechanism: **written offer**, requested by a repository issue.
- **OD-2** Visual C++ runtime redistribution: **verify, then ship**.
- **OD-4** Publication of a binary package: **hold for now**; no tag, no release, no publication.
- **OD-5** Local-model naming: **name as a tested example**.
"""

WORKFLOW = """name: windows-ci
jobs:
  build:
    steps:
      - name: Install Qt 6.8 (MSVC x64, cached)
        uses: jurplel/install-qt-action@v4
        with:
          version: '6.8.3'
"""


def git(root, *args):
    return subprocess.run(["git", *GIT_ID, *args], cwd=root, capture_output=True, text=True)


def sha(p: Path) -> str:
    return hashlib.sha256(p.read_bytes()).hexdigest()


def build_template(dst: Path):
    log = dst / ".autonomy" / "evidence" / "shared" / "run1" / "test-release.log"
    log.parent.mkdir(parents=True)
    log.write_bytes(b"100% tests passed, 0 tests failed\n")
    digest = sha(log)
    (dst / "README.md").write_text("fixture\n", encoding="utf-8", newline="\n")
    subprocess.run(["git", "init", "-q", "-b", "main"], cwd=dst, check=True)
    git(dst, "add", "-A")
    git(dst, "commit", "-q", "-m", "init fixture")
    rev = git(dst, "rev-parse", "HEAD").stdout.strip()
    feats = []
    for i in range(1, 582):
        fid = f"MG-{i:03d}"
        rv = ({"state": "not_applicable", "scope": REAL_GATES[fid], "evidence": [], "note": "not needed in fixture"}
              if fid in REAL_GATES else {"state": "not_applicable"})
        feats.append({"id": fid, "name": f"Feature {i}", "state": "pass", "source_revision": rev, "blocker": None,
                      "notes": [], "real_validation": rv,
                      "checks": [{"name": "test-release", "command": "ctest --preset windows-msvc-release",
                                  "exit_code": 0, "log": log.relative_to(dst).as_posix(), "log_sha256": digest,
                                  "kind": "native-windows", "run_id": "run1"}]})
    feats[9].update(state="blocked", blocker="Withdrawn by owner decision.", checks=[])
    feats[134].update(state="blocked", blocker="Release hold: clean machine install and owner authorization.",
                      checks=[])
    ledger = {"schema": "midigenesis.ledger", "version": 1, "updated_utc": "2026-12-01T00:00:00+00:00",
              "features": feats}
    (dst / ".autonomy" / "ledger.json").write_text(json.dumps(ledger, indent=1), encoding="utf-8", newline="\n")
    perf = dst / "docs" / "lab" / "engineering" / "rounds" / "round3" / "performance"
    perf.mkdir(parents=True)
    (perf / "gate-manifest.json").write_text(json.dumps({"schema": "mg.performance.gate.manifest.v1", "metrics": [],
                                                         "blockers": []}), encoding="utf-8", newline="\n")
    ci = dst / ".autonomy" / "evidence" / "MG-570" / "verify-MG-500-20261201T100000Z.json"
    ci.parent.mkdir(parents=True)
    ci.write_text(json.dumps({"schema": "midigenesis.gate-evidence", "version": 1, "feature": "MG-500",
                              "run_id": "20261201T100000Z", "source_revision": rev, "verdict": "verified",
                              "ci": {"run_id": 1, "conclusion": "success"}, "findings": []}),
                  encoding="utf-8", newline="\n")
    wf = dst / ".github" / "workflows"
    wf.mkdir(parents=True)
    (wf / "windows-ci.yml").write_text(WORKFLOW, encoding="utf-8", newline="\n")
    lic = dst / "docs" / "lab" / "engineering" / "licenses-review"
    lic.mkdir(parents=True)
    (lic / "packaging-review.md").write_text(PACKAGING, encoding="utf-8", newline="\n")
    git(dst, "add", "-A")
    git(dst, "commit", "-q", "-m", "record fixture")


class ReleaseReadinessTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.base = Path(tempfile.mkdtemp(prefix="mg_readiness_base_"))
        cls.template = cls.base / "repo"
        cls.template.mkdir()
        build_template(cls.template)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(cls.base, ignore_errors=True)

    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg_readiness_"))
        self.repo = self.tmp / "repo"
        shutil.copytree(self.template, self.repo)
        self.ledger_path = self.repo / ".autonomy" / "ledger.json"
        self.d = json.loads(self.ledger_path.read_text(encoding="utf-8"))

    def tearDown(self):
        shutil.rmtree(self.tmp, ignore_errors=True)

    # helpers ----------------------------------------------------------------------------------------------------
    def f(self, fid):
        return next(x for x in self.d["features"] if x["id"] == fid)

    def save(self):
        self.ledger_path.write_text(json.dumps(self.d, indent=1), encoding="utf-8", newline="\n")

    def run_tool(self, *args):
        return subprocess.run([sys.executable, "-I", str(TOOL), *args, "--root", str(self.repo)],
                              capture_output=True, text=True, encoding="utf-8")

    def verify(self):
        self.save()
        r = self.run_tool("verify")
        return r, r.stdout + r.stderr

    def area_line(self, out, key):
        line = next((ln for ln in out.splitlines() if ln.startswith(f"area {key}:")), None)
        self.assertIsNotNone(line, f"no area line for {key}:\n{out}")
        return line

    def report(self):
        self.save()
        r = self.run_tool("write")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        return json.loads((self.repo / "docs" / "lab" / "engineering" / "release" / "release-readiness.json").read_text(encoding="utf-8"))

    def assertRejected(self, rule, ident, *needles):
        r, out = self.verify()
        self.assertEqual(r.returncode, 1, out)
        self.assertNotIn("release readiness integrity: OK", out)  # the CTest pass expression cannot match
        line = next((ln for ln in out.splitlines() if f"[{rule}]" in ln and ident in ln), None)
        self.assertIsNotNone(line, f"expected [{rule}] finding for {ident}:\n{out}")
        for n in needles:
            self.assertIn(n, line)

    # US1 status per area ---------------------------------------------------------------------------------------
    def test_all_pass_is_go_but_release_hold(self):
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        for key in ("workspace", "provider", "performance", "accessibility", "faults", "journeys", "docs", "ci"):
            self.assertIn(": go", self.area_line(out, key))
        self.assertIn(": hold", self.area_line(out, "licensing"))  # MG-135 blocked by owner decision
        self.assertIn("release readiness: go; release: HOLD (OD-4)", out)
        self.assertNotIn("release: authorized", out.lower())

    def test_nine_areas_reported(self):
        rep = self.report()
        self.assertEqual([a["key"] for a in rep["areas"]],
                         ["workspace", "provider", "performance", "accessibility", "faults", "journeys", "docs", "ci",
                          "licensing"])

    def test_pending_feature_makes_area_pending(self):
        self.f("MG-560").update(state="pending", checks=[], source_revision=None)
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        line = self.area_line(out, "faults")
        self.assertIn(": pending", line)
        self.assertIn("MG-560", line)
        self.assertIn("release readiness: pending; release: HOLD (OD-4)", out)

    def test_failed_feature_makes_area_no_go(self):
        self.f("MG-330").update(state="failed", blocker="durability test failed", checks=[])
        self.f("MG-331").update(state="pending", checks=[])
        r, out = self.verify()
        line = self.area_line(out, "workspace")
        self.assertIn(": no-go", line)  # no-go wins over pending
        self.assertIn("MG-330", line)
        self.assertIn("release readiness: no-go; release: HOLD (OD-4)", out)

    def test_blocked_non_owner_feature_is_no_go(self):
        self.f("MG-470").update(state="blocked", blocker="external tool missing", checks=[])
        self.f("MG-481").update(state="blocked", blocker="external tool missing", checks=[])
        _, out = self.verify()
        self.assertIn(": no-go", self.area_line(out, "journeys"))

    def test_performance_blocker_is_no_go(self):
        p = self.repo / "docs" / "lab" / "engineering" / "rounds" / "round3" / "performance" / "gate-manifest.json"
        m = json.loads(p.read_text(encoding="utf-8"))
        m["blockers"] = ["No designated reference host: the 16.7 ms target cannot be claimed."]
        p.write_text(json.dumps(m), encoding="utf-8")
        _, out = self.verify()
        self.assertIn(": no-go", self.area_line(out, "performance"))
        self.assertIn("No designated reference host", out)

    def test_ci_refused_is_no_go(self):
        newer = self.repo / ".autonomy" / "evidence" / "MG-570" / "verify-MG-501-20261201T120000Z.json"
        newer.write_text(json.dumps({"schema": "midigenesis.gate-evidence", "run_id": "20261201T120000Z",
                                     "feature": "MG-501", "verdict": "refused",
                                     "ci": {"run_id": 2, "conclusion": "failure"},
                                     "findings": ["CI run concluded failure"]}), encoding="utf-8")
        _, out = self.verify()
        line = self.area_line(out, "ci")
        self.assertIn(": no-go", line)
        self.assertIn("refused", out)

    def test_older_ci_verdict_not_used(self):
        older = self.repo / ".autonomy" / "evidence" / "MG-570" / "verify-MG-400-20261130T100000Z.json"
        older.write_text(json.dumps({"schema": "midigenesis.gate-evidence", "run_id": "20261130T100000Z",
                                     "verdict": "refused", "findings": []}), encoding="utf-8")
        _, out = self.verify()
        self.assertIn(": go", self.area_line(out, "ci"))

    def test_no_ci_verdict_is_pending(self):
        shutil.rmtree(self.repo / ".autonomy" / "evidence" / "MG-570")
        _, out = self.verify()
        self.assertIn(": pending", self.area_line(out, "ci"))
        self.assertIn("no recorded CI verdict", out)

    def test_ci_qt_version_reported_as_context(self):
        rep = self.report()
        ci = next(a for a in rep["areas"] if a["key"] == "ci")
        self.assertTrue(any("6.8.3" in c for c in ci["context"]), ci)

    def test_unknown_area_id_rejected(self):
        self.d["features"] = [x for x in self.d["features"] if x["id"] != "MG-551"]
        self.assertRejected("RR1", "MG-551", "not in the ledger")

    def test_pass_without_checks_rejected(self):
        self.f("MG-541").update(checks=[])
        self.assertRejected("RR2", "MG-541", "no checks")

    def test_pass_without_native_check_rejected(self):
        self.f("MG-541")["checks"][0]["kind"] = "mock"
        self.assertRejected("RR2", "MG-541", "native")

    def test_nonzero_exit_rejected(self):
        self.f("MG-541")["checks"][0]["exit_code"] = 1
        self.assertRejected("RR2", "MG-541", "exit code")

    def test_changed_log_rejected(self):
        self.f("MG-541")["checks"][0]["log_sha256"] = "0" * 64
        self.assertRejected("RR2", "MG-541", "digest")

    def test_missing_log_rejected(self):
        self.f("MG-541")["checks"][0]["log"] = ".autonomy/evidence/none/missing.log"
        self.assertRejected("RR2", "MG-541", "missing")

    def test_pass_without_revision_rejected(self):
        self.f("MG-541")["source_revision"] = None
        self.assertRejected("RR2", "MG-541", "source revision")

    def test_missing_ledger_is_input_error(self):
        self.ledger_path.unlink()
        r = self.run_tool("verify")
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    def test_unreadable_manifest_is_input_error(self):
        (self.repo / "docs" / "lab" / "engineering" / "rounds" / "round3" / "performance" / "gate-manifest.json").write_text("{", encoding="utf-8")
        self.save()
        r = self.run_tool("verify")
        self.assertEqual(r.returncode, 2, r.stdout + r.stderr)

    # US2 owner-pending ------------------------------------------------------------------------------------------
    def test_owner_pending_listed_not_passed(self):
        self.f("MG-540")["real_validation"] = {"state": "pending", "scope": REAL_GATES["MG-540"], "evidence": [],
                                               "note": "owner action: Narrator walkthrough"}
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        self.assertIn(": go", self.area_line(out, "accessibility"))  # engineering status unchanged
        line = next(ln for ln in out.splitlines() if ln.startswith("owner-pending") and "MG-540" in ln)
        self.assertIn("pending", line)
        self.assertIn("Narrator walkthrough", line)
        rep = self.report()
        acc = next(a for a in rep["areas"] if a["key"] == "accessibility")
        self.assertEqual([o["id"] for o in acc["owner_pending"]], ["MG-540"])
        self.assertGreaterEqual(rep["owner_pending"], 1)
        self.assertNotIn("MG-540", json.dumps(rep.get("owner_passed", [])))

    def test_real_pass_with_mock_kind_rejected(self):
        ev = self.repo / ".autonomy" / "evidence" / "MG-541" / "scan.json"
        ev.parent.mkdir(parents=True)
        ev.write_text(json.dumps({"tool": "scanner"}), encoding="utf-8")
        self.f("MG-541")["real_validation"] = {"state": "pass", "scope": REAL_GATES["MG-541"], "note": "x",
                                               "evidence": [{"kind": "mock-run",
                                                             "path": ".autonomy/evidence/MG-541/scan.json",
                                                             "sha256": sha(ev)}]}
        self.assertRejected("RR3", "MG-541")

    def test_real_pass_with_mock_marker_rejected(self):
        ev = self.repo / ".autonomy" / "evidence" / "MG-375" / "real.json"
        ev.parent.mkdir(parents=True)
        ev.write_text(json.dumps({"provider": "mock", "model": "x"}), encoding="utf-8")
        self.f("MG-375")["real_validation"] = {"state": "pass", "scope": REAL_GATES["MG-375"], "note": "x",
                                               "evidence": [{"kind": "real-model",
                                                             "path": ".autonomy/evidence/MG-375/real.json",
                                                             "sha256": sha(ev)}]}
        self.assertRejected("RR3", "MG-375", "mock")

    def test_real_pass_missing_evidence_rejected(self):
        self.f("MG-375")["real_validation"] = {"state": "pass", "scope": REAL_GATES["MG-375"], "note": "x",
                                               "evidence": [{"kind": "real-model",
                                                             "path": ".autonomy/evidence/MG-375/none.json",
                                                             "sha256": "0" * 64}]}
        self.assertRejected("RR3", "MG-375", "missing")

    def test_real_pass_changed_evidence_rejected(self):
        ev = self.repo / ".autonomy" / "evidence" / "MG-375" / "real.json"
        ev.parent.mkdir(parents=True)
        ev.write_text(json.dumps({"provider": "local", "model": "x"}), encoding="utf-8")
        self.f("MG-375")["real_validation"] = {"state": "pass", "scope": REAL_GATES["MG-375"], "note": "x",
                                               "evidence": [{"kind": "real-model",
                                                             "path": ".autonomy/evidence/MG-375/real.json",
                                                             "sha256": "1" * 64}]}
        self.assertRejected("RR3", "MG-375", "digest")

    def test_real_pass_with_real_evidence_accepted(self):
        ev = self.repo / ".autonomy" / "evidence" / "MG-496" / "real.json"
        ev.parent.mkdir(parents=True)
        ev.write_text(json.dumps({"provider": "local", "model": "fixture-model"}), encoding="utf-8")
        self.f("MG-496")["real_validation"] = {"state": "pass", "scope": REAL_GATES["MG-496"], "note": "x",
                                               "evidence": [{"kind": "real-model",
                                                             "path": ".autonomy/evidence/MG-496/real.json",
                                                             "sha256": sha(ev)}]}
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)

    # US3 release hold -------------------------------------------------------------------------------------------
    def test_tag_rejected(self):
        git(self.repo, "tag", "v0.1.0")
        self.assertRejected("RR4", "v0.1.0", "tag")

    def test_release_candidate_pass_rejected(self):
        self.f("MG-135").update(state="pass", blocker=None, checks=self.f("MG-005")["checks"])
        self.assertRejected("RR4", "MG-135", "release")

    def test_owner_decisions_parsed(self):
        rep = self.report()
        self.assertEqual([x["id"] for x in rep["owner_decisions"]["open"]], ["OD-3"])
        self.assertEqual([x["id"] for x in rep["owner_decisions"]["decided"]], ["OD-1", "OD-2", "OD-4", "OD-5"])
        self.assertEqual(rep["release"]["decision"], "HOLD")
        self.assertIn("OD-4", rep["release"]["reason"])
        lic = next(a for a in rep["areas"] if a["key"] == "licensing")
        self.assertEqual(lic["status"], "hold")
        self.assertIn("OD-3", json.dumps(lic))

    def test_wrapped_owner_decision_bullet(self):
        p = self.repo / "docs" / "lab" / "engineering" / "licenses-review" / "packaging-review.md"
        p.write_text(PACKAGING.replace("completeness: stays open.",
                                       "completeness: confirm the page\n  covers the deployed modules; stays open.\n"
                                       "  Options: ship pages or accept on counsel advice."), encoding="utf-8")
        rep = self.report()
        od3 = rep["owner_decisions"]["open"][0]
        self.assertEqual(od3["id"], "OD-3")
        self.assertIn("covers the deployed modules", od3["text"])
        self.assertEqual(len(rep["owner_decisions"]["open"]), 1)

    def test_missing_packaging_review_is_input_error(self):
        (self.repo / "docs" / "lab" / "engineering" / "licenses-review" / "packaging-review.md").unlink()
        self.save()
        self.assertEqual(self.run_tool("verify").returncode, 2)

    # US4 committed report ---------------------------------------------------------------------------------------
    def test_write_check_and_stale(self):
        self.report()
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("release readiness report: OK", r.stdout)
        md = (self.repo / "docs" / "lab" / "engineering" / "release" / "release-readiness.md").read_text(encoding="utf-8")
        self.assertIn("HOLD", md)
        self.f("MG-560").update(state="pending", checks=[])
        self.d["updated_utc"] = "2026-12-02T00:00:00+00:00"
        self.save()
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 1)
        self.assertIn("STALE", r.stdout)

    def test_check_without_report(self):
        r = self.run_tool("check")
        self.assertEqual(r.returncode, 1)
        self.assertIn("STALE", r.stdout)

    # MG-610 Round 4 area ----------------------------------------------------------------------------------------
    def extend_round4(self, amendment=True):
        model = self.f("MG-005")
        last = 611 if amendment else 610
        for i in range(582, last + 1):
            fid = f"MG-{i:03d}"
            rv = ({"state": "pending", "scope": REAL_GATES[fid], "evidence": [], "note": "owner action"}
                  if fid in REAL_GATES else {"state": "not_applicable"})
            self.d["features"].append({"id": fid, "name": f"Feature {i}", "state": "pass",
                                       "source_revision": model["source_revision"], "blocker": None, "notes": [],
                                       "real_validation": rv, "checks": [dict(model["checks"][0])]})
        self.d["round4"] = {"baseline_count": 581, "new_count": 29, "plan": "autocreator.md"}

    def test_round4_area_absent_without_declaration(self):
        rep = self.report()
        self.assertNotIn("round4", [a["key"] for a in rep["areas"]])
        self.assertEqual(rep["errors"], [])

    def test_round4_area_present_with_owner_subgates(self):
        self.extend_round4()
        rep = self.report()
        area = next(a for a in rep["areas"] if a["key"] == "round4")
        self.assertEqual(area["features"], 30)  # MG-582..MG-611 with the owner amendment
        self.assertEqual(area["status"], "go")
        self.assertEqual({x["id"] for x in area["owner_pending"]}, {"MG-607", "MG-608", "MG-609"})
        self.assertIn("MG-582..MG-611", area["title"])
        self.assertEqual(rep["release"]["decision"], "HOLD")

    def test_round4_pending_member_makes_area_pending(self):
        self.extend_round4()
        for fid in ("MG-607", "MG-609", "MG-610"):
            self.f(fid).update(state="pending", checks=[], source_revision=None)
        r, out = self.verify()
        self.assertEqual(r.returncode, 0, out)
        line = self.area_line(out, "round4")
        self.assertIn(": pending", line)
        self.assertIn("MG-607, MG-609, MG-610", line)
        self.assertIn("release readiness: pending; release: HOLD (OD-4)", out)

    def test_round4_area_without_amendment_ends_at_610(self):
        self.extend_round4(amendment=False)
        area = next(a for a in self.report()["areas"] if a["key"] == "round4")
        self.assertEqual(area["features"], 29)
        self.assertIn("MG-582..MG-610", area["title"])

    # cross-cutting ----------------------------------------------------------------------------------------------
    def test_report_makes_no_quality_claim(self):
        rep = self.report()
        self.assertIn("no claim", rep["quality_claim"].lower())

    def test_tool_is_offline_and_never_publishes(self):
        src = TOOL.read_text(encoding="utf-8")
        for mod in ("urllib", "http.client", "socket", "requests"):
            self.assertNotIn(f"import {mod}", src)
        for cmd in ('"push"', '"tag"', "gh release", '"release", "create"'):
            self.assertNotIn(cmd, src)


if __name__ == "__main__":
    unittest.main(verbosity=2)
