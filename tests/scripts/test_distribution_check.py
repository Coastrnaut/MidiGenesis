"""MG-299 acceptance: no unresolved distribution claims; packages cannot carry optional assets or lose license texts.

Runs scripts/distribution_check.py on the live repository documents and on temporary copies with one defect each.
Offline, standard library only.
"""
import hashlib
import importlib.util
import json
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "distribution_check.py"
LIC = Path("docs") / "licenses"
LICREV = Path("docs") / "lab" / "engineering" / "licenses-review"
REVIEW_DOCS = {"distribution-claims.json", "packaging-review.md"}


def lic_dir(name):
    return LICREV if name in REVIEW_DOCS else LIC
DOCS = ["distribution-claims.json", "dependencies.json", "THIRD_PARTY_NOTICES.md", "packaging-review.md"]

PACKAGE_FILES = [
    "bin/midigenesis.exe",
    "bin/midigenesis_studio.exe",
    "bin/Qt6Core.dll",
    "bin/Qt6Widgets.dll",
    "bin/avcodec-61.dll",
    "bin/swscale-8.dll",
    "bin/vcruntime140.dll",
    "bin/msvcp140.dll",
    "plugins/platforms/qwindows.dll",
    "plugins/sqldrivers/qsqlite.dll",
    "share/midigenesis/LICENSE",
    "share/midigenesis/README.md",
    "share/midigenesis/licenses/Qt-LICENSE-LGPL3-GPL3.txt",
    "share/midigenesis/licenses/FFmpeg-LGPL-2.1-or-later.txt",
    "share/midigenesis/licenses/Qt-third-party-attributions.html",
    "share/midigenesis/licenses/GNU-FDL-1.3.txt",
]


def load_tool():
    spec = importlib.util.spec_from_file_location("distribution_check", TOOL)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def sha(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def run(*args):
    r = subprocess.run([sys.executable, "-I", str(TOOL), *map(str, args)], capture_output=True, text=True, timeout=120)
    return r.returncode, r.stdout + r.stderr


class Fixture:
    """A temporary repository root holding copies of the license documents and every evidence file they cite."""

    def __init__(self):
        self.dir = Path(tempfile.mkdtemp(prefix="mg_dist_"))
        (self.dir / LIC).mkdir(parents=True)
        (self.dir / LICREV).mkdir(parents=True)
        for name in DOCS:
            shutil.copy2(ROOT / lic_dir(name) / name, self.dir / lic_dir(name) / name)
        claims = json.loads((ROOT / LICREV / "distribution-claims.json").read_text(encoding="utf-8"))
        for c in claims["claims"]:
            for ev in c.get("evidence", []):
                src = ROOT / ev
                if src.is_file():
                    dst = self.dir / ev
                    dst.parent.mkdir(parents=True, exist_ok=True)
                    shutil.copy2(src, dst)

    def path(self, name):
        return self.dir / lic_dir(name) / name

    def text(self, name):
        return self.path(name).read_text(encoding="utf-8")

    def write(self, name, text):
        self.path(name).write_text(text, encoding="utf-8")

    def claims(self):
        return json.loads(self.text("distribution-claims.json"))

    def write_claims(self, data):
        self.write("distribution-claims.json", json.dumps(data, indent=2))

    def package(self, extra=(), drop=(), empty=()):
        pkg = self.dir / "pkg"
        for rel in PACKAGE_FILES + list(extra):
            if rel in drop:
                continue
            p = pkg / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(b"" if rel in empty else ("synthetic " + rel).encode("utf-8"))
        notices = pkg / "share/midigenesis/THIRD_PARTY_NOTICES.md"
        notices.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(self.path("THIRD_PARTY_NOTICES.md"), notices)
        return pkg

    def manifest(self, pkg):
        files = sorted(p for p in pkg.rglob("*") if p.is_file())
        entries = [{"path": p.relative_to(pkg).as_posix(), "bytes": p.stat().st_size, "sha256": sha(p)} for p in files]
        out = self.dir / "manifest.json"
        out.write_text(json.dumps({"schema": "midigenesis.package-manifest", "version": 1, "files": entries}), encoding="utf-8")
        return out, entries

    def sbom(self, entries, mutate=None):
        files = [{"SPDXID": f"SPDXRef-File-{i}", "fileName": "./package/" + e["path"],
                  "checksums": [{"algorithm": "SHA256", "checksumValue": e["sha256"]}], "licenseConcluded": "MIT"}
                 for i, e in enumerate(entries)]
        files.append({"SPDXID": "SPDXRef-File-src", "fileName": "./src/core/project.cpp",
                      "checksums": [{"algorithm": "SHA256", "checksumValue": "0" * 64}], "licenseConcluded": "MIT"})
        if mutate:
            mutate(files)
        out = self.dir / "sbom.spdx.json"
        out.write_text(json.dumps({"spdxVersion": "SPDX-2.3", "files": files}), encoding="utf-8")
        return out

    def check(self, *extra):
        return run("--root", self.dir, *extra)


def reopen(fx, od):
    """Move owner decision `od` from the review's decided list back to its open list."""
    text = fx.text("packaging-review.md")
    head, decided = text.split("## Decided owner decisions", 1)
    decided = re.sub(r"^- \*\*" + re.escape(od) + r"\*\*.*\n(?:  .*\n)*", "", decided, count=1, flags=re.M)
    head = head.replace("## Open owner decisions\n", "## Open owner decisions\n\n- **%s** reopened\n" % od, 1)
    fx.write("packaging-review.md", head + "## Decided owner decisions" + decided)


def open_decision(d, fx, od="OD-3"):
    """Since OD-3 was decided (2026-12-01) no decision is open in the live register: reopen one in the fixture."""
    c = next(c for c in d["claims"] if c.get("owner_decision") == od)
    c["status"] = "open-owner-decision"
    c.pop("decided", None)
    reopen(fx, od)
    return c


class LiveRepository(unittest.TestCase):
    def test_committed_documents_have_no_unresolved_claim(self):
        code, out = run()
        self.assertEqual(code, 0, out)
        self.assertIn("problems: 0", out)
        self.assertIn("OPEN OWNER DECISIONS", out)
        self.assertIn("pending-human-validation", out)
        self.assertNotIn("FAIL", out)

    def test_clean_install_claim_is_pending(self):
        data = json.loads((ROOT / LICREV / "distribution-claims.json").read_text(encoding="utf-8"))
        human = [c for c in data["claims"] if c.get("human_validation")]
        self.assertTrue(human, "a clean-install claim must exist")
        for c in human:
            self.assertEqual(c["status"], "pending-human-validation", c["id"])

    def test_owner_decisions_2026_11_30_applied(self):
        data = json.loads((ROOT / LICREV / "distribution-claims.json").read_text(encoding="utf-8"))
        by_od = {c["owner_decision"]: c for c in data["claims"] if c.get("owner_decision")}
        self.assertEqual(by_od["OD-1"]["status"], "verified")   # written offer
        self.assertEqual(by_od["OD-4"]["status"], "on-hold")    # no tag, no release, no publication
        self.assertEqual(by_od["OD-3"]["status"], "verified")   # 2026-12-01: "Generate full page"
        self.assertEqual(by_od["OD-3"].get("decided"), "2026-12-01")
        self.assertEqual(by_od["OD-2"]["status"], "verified")   # VC++ runtime on the distributable list
        self.assertEqual(by_od["OD-5"]["status"], "verified")   # tested example named with its model-card licence
        for od in ("OD-1", "OD-2", "OD-4", "OD-5"):
            self.assertEqual(by_od[od].get("decided"), "2026-11-30", od)
        code, out = run()
        self.assertIn("OWNER HOLDS", out)
        self.assertIn("OD-4", out.split("OWNER HOLDS", 1)[1])

    def test_report_file(self):
        fx = Fixture()
        out = fx.dir / "report.json"
        code, text = fx.check("--report", out)
        self.assertEqual(code, 0, text)
        rep = json.loads(out.read_text(encoding="utf-8"))
        self.assertEqual(rep["schema"], "midigenesis.distribution-report")
        self.assertEqual(rep["problems"], [])
        self.assertEqual(rep["open_owner_decisions"], [])  # OD-3 decided 2026-12-01; OD-4 is a hold, not open
        self.assertTrue(rep["owner_holds"])
        self.assertEqual(sum(rep["status_counts"].values()), len(fx.claims()["claims"]))


class Register(unittest.TestCase):
    def mutate(self, fn):
        fx = Fixture()
        data = fx.claims()
        fn(data, fx)
        fx.write_claims(data)
        return fx.check()

    def assertRefused(self, result, needle):
        code, out = result
        self.assertEqual(code, 1, out)
        self.assertIn(needle, out)

    def test_unresolved_status(self):
        def f(d, _):
            d["claims"][0]["status"] = "unresolved"
        self.assertRefused(self.mutate(f), "status 'unresolved'")

    def test_unknown_status(self):
        def f(d, _):
            d["claims"][0]["status"] = "cleared"
        self.assertRefused(self.mutate(f), "status 'cleared'")

    def test_duplicate_id(self):
        def f(d, _):
            d["claims"][1]["id"] = d["claims"][0]["id"]
        self.assertRefused(self.mutate(f), "duplicate claim id")

    def test_verified_without_existing_evidence(self):
        def f(d, _):
            c = next(c for c in d["claims"] if c["status"] == "verified")
            c["evidence"] = ["docs/does-not-exist.log"]
        self.assertRefused(self.mutate(f), "evidence not found")

    def test_verified_without_any_evidence(self):
        def f(d, _):
            c = next(c for c in d["claims"] if c["status"] == "verified")
            c["evidence"] = []
        self.assertRefused(self.mutate(f), "verified claim without evidence")

    def test_not_shipped_without_patterns(self):
        def f(d, _):
            c = next(c for c in d["claims"] if c["status"] == "not-shipped" and not c.get("service"))
            c["forbidden_patterns"] = []
        self.assertRefused(self.mutate(f), "forbidden_patterns")

    def test_open_decision_not_listed_in_review(self):
        def f(d, fx):
            c = open_decision(d, fx)
            c["owner_decision"] = "OD-99"
        self.assertRefused(self.mutate(f), "OD-99")

    def test_open_decision_without_identifier(self):
        def f(d, fx):
            c = open_decision(d, fx)
            c.pop("owner_decision", None)
        self.assertRefused(self.mutate(f), "owner_decision")

    def test_review_lists_decision_without_open_claim(self):
        def f(_, fx):
            text = fx.text("packaging-review.md")
            text = text.replace("## Open owner decisions\n", "## Open owner decisions\n\n- **OD-77** orphan decision\n", 1)
            fx.write("packaging-review.md", text)
        self.assertRefused(self.mutate(f), "OD-77")

    def test_on_hold_without_revisit(self):
        def f(d, _):
            c = next(c for c in d["claims"] if c["status"] == "on-hold")
            c.pop("revisit", None)
        self.assertRefused(self.mutate(f), "revisit")

    def test_on_hold_without_owner_decision(self):
        def f(d, _):
            c = next(c for c in d["claims"] if c["status"] == "on-hold")
            c.pop("owner_decision", None)
        self.assertRefused(self.mutate(f), "owner_decision")

    def test_decided_owner_decision_without_date(self):
        def f(d, _):
            c = next(c for c in d["claims"] if c.get("owner_decision") and c["status"] != "open-owner-decision")
            c.pop("decided", None)
        self.assertRefused(self.mutate(f), "decided")

    def test_decided_owner_decision_not_listed_in_review(self):
        def f(_, fx):
            text = fx.text("packaging-review.md")
            head, decided = text.split("## Decided owner decisions", 1)
            decided = re.sub(r"^- \*\*OD-2\*\*.*\n(?:  .*\n)*", "", decided, count=1, flags=re.M)
            fx.write("packaging-review.md", head + "## Decided owner decisions" + decided)
        self.assertRefused(self.mutate(f), "OD-2")

    def test_review_lists_open_decision_as_decided(self):
        def f(d, fx):
            open_decision(d, fx)
            text = fx.text("packaging-review.md")
            text = text.replace("## Decided owner decisions\n", "## Decided owner decisions\n\n- **OD-3** wrongly decided\n", 1)
            fx.write("packaging-review.md", text)
        self.assertRefused(self.mutate(f), "OD-3")

    def test_uncovered_runtime_dependency(self):
        def f(_, fx):
            deps = json.loads(fx.text("dependencies.json"))
            deps["runtime"].append({"name": "Unreviewed Library", "license": "unknown"})
            fx.write("dependencies.json", json.dumps(deps))
        self.assertRefused(self.mutate(f), "Unreviewed Library")

    def test_runtime_dependency_without_notice_term(self):
        def f(d, fx):
            deps = json.loads(fx.text("dependencies.json"))
            deps["runtime"].append({"name": "Quiet Runtime", "license": "MIT"})
            fx.write("dependencies.json", json.dumps(deps))
            d["claims"].append({"id": "DC-90", "component": "Quiet Runtime", "claim": "shipped quietly",
                                "status": "open-owner-decision", "owner_decision": "OD-1",
                                "dependencies": ["Quiet Runtime"]})
        self.assertRefused(self.mutate(f), "Quiet Runtime")

    def test_uncovered_optional_dependency(self):
        def f(_, fx):
            deps = json.loads(fx.text("dependencies.json"))
            deps["optional_not_bundled"].append({"name": "Mystery Plugin", "status": "?"})
            fx.write("dependencies.json", json.dumps(deps))
        self.assertRefused(self.mutate(f), "Mystery Plugin")

    def test_uncovered_external_service(self):
        def f(_, fx):
            deps = json.loads(fx.text("dependencies.json"))
            deps["external_services"].append({"name": "Some Cloud API"})
            fx.write("dependencies.json", json.dumps(deps))
        self.assertRefused(self.mutate(f), "Some Cloud API")

    def test_clean_install_verified_without_evidence(self):
        def f(d, _):
            c = next(c for c in d["claims"] if c.get("human_validation"))
            c["status"] = "verified"
            c["evidence"] = []
        self.assertRefused(self.mutate(f), "verified claim without evidence")

    def test_clean_install_with_other_status(self):
        def f(d, _):
            c = next(c for c in d["claims"] if c.get("human_validation"))
            c["status"] = "not-shipped"
        self.assertRefused(self.mutate(f), "human validation")

    def test_notice_term_missing(self):
        def f(d, _):
            d["claims"][0].setdefault("notice_terms", []).append("Nonexistent Component 42")
        self.assertRefused(self.mutate(f), "Nonexistent Component 42")

    def test_wrong_schema(self):
        def f(d, _):
            d["schema"] = "other"
        self.assertRefused(self.mutate(f), "schema")


class Notices(unittest.TestCase):
    def setUp(self):
        self.tool = load_tool()

    def notices_case(self, transform, needle):
        fx = Fixture()
        fx.write("THIRD_PARTY_NOTICES.md", transform(fx.text("THIRD_PARTY_NOTICES.md")))
        code, out = fx.check()
        self.assertEqual(code, 1, out)
        self.assertIn(needle, out)

    def test_lgpl_heading_missing(self):
        self.notices_case(lambda t: re.sub(self.tool.LGPL_HEADING, "## Something else", t, flags=re.M | re.I),
                          "LGPL section")

    def test_each_lgpl_statement_required(self):
        for key, pattern in self.tool.LGPL_STATEMENTS:
            with self.subTest(statement=key):
                def strip(t, pattern=pattern):
                    m = re.search(self.tool.LGPL_HEADING, t, re.M | re.I)
                    end = t.find("\n## ", m.end())
                    end = len(t) if end < 0 else end
                    body = re.sub(pattern, "", t[m.end():end], flags=re.I)
                    return t[:m.end()] + body + t[end:]
                self.notices_case(strip, key)

    def test_written_offer_claimed_while_decision_open(self):
        fx = Fixture()
        data = fx.claims()
        c = next(c for c in data["claims"] if c.get("owner_decision") == self.tool.SOURCE_DECISION)
        c["status"] = "open-owner-decision"
        c.pop("evidence", None)
        fx.write_claims(data)
        reopen(fx, self.tool.SOURCE_DECISION)
        code, out = fx.check()
        self.assertEqual(code, 1, out)
        self.assertIn("written offer", out)

    # --- Owner decision OD-1 (2026-11-30): written offer for corresponding source ---

    def offer_bounds(self, t):
        m = re.search(self.tool.OFFER_HEADING, t, re.M | re.I)
        self.assertIsNotNone(m, "written-offer section missing from the committed notices")
        end = t.find("\n## ", m.end())
        return m, (len(t) if end < 0 else end)

    def test_written_offer_section_required(self):
        def drop(t):
            m, end = self.offer_bounds(t)
            return t[:m.start()] + t[end:]
        self.notices_case(drop, "written offer")

    def test_each_written_offer_element_required(self):
        for key, pattern in self.tool.OFFER_ELEMENTS:
            with self.subTest(element=key):
                def strip(t, pattern=pattern):
                    m, end = self.offer_bounds(t)
                    return t[:m.end()] + re.sub(pattern, "", t[m.end():end], flags=re.I) + t[end:]
                self.notices_case(strip, key)

    def test_email_address_refused(self):
        addr = "requests" + "@" + "example.org"
        self.notices_case(lambda t: t + f"\nSend requests to {addr}.\n", "e-mail address")

    def test_committed_offer_has_no_email_address(self):
        text = (ROOT / LIC / "THIRD_PARTY_NOTICES.md").read_text(encoding="utf-8")
        self.assertIsNone(re.search(self.tool.EMAIL_RE, text))
        self.assertIn("https://github.com/Coastrnaut/MidiGenesis", text)

    def test_runtime_dependency_absent_from_notices(self):
        self.notices_case(lambda t: re.sub(r"Visual C\+\+", "VCRT", t), "Visual C++")


class Package(unittest.TestCase):
    def assertRefused(self, result, needle):
        code, out = result
        self.assertEqual(code, 1, out)
        self.assertIn(needle, out)

    def test_complete_package_tree_passes(self):
        fx = Fixture()
        code, out = fx.check("--package", fx.package())
        self.assertEqual(code, 0, out)

    def test_complete_manifest_and_sbom_pass(self):
        fx = Fixture()
        man, entries = fx.manifest(fx.package())
        code, out = fx.check("--manifest", man, "--sbom", fx.sbom(entries))
        self.assertEqual(code, 0, out)
        self.assertIn("package files: %d" % len(entries), out)

    def test_bundled_optional_assets_refused(self):
        for rel in ["bin/libfluidsynth-3.dll", "bin/SDL3.dll", "bin/sndfile.dll", "bin/projectM-4.dll",
                    "bin/glew32.dll", "share/presets/idle.milk", "bin/soundfonts/FluidR3_GM.sf2",
                    "bin/models/qwen.gguf", "deep/nested/LIBFLUIDSYNTH-3.DLL", "bin/claude-api.txt"]:
            with self.subTest(file=rel):
                fx = Fixture()
                self.assertRefused(fx.check("--package", fx.package(extra=[rel])), "bundled")

    def test_bundled_asset_in_manifest_refused(self):
        fx = Fixture()
        man, _ = fx.manifest(fx.package(extra=["bin/glew32.dll"]))
        self.assertRefused(fx.check("--manifest", man), "glew32.dll")

    def test_missing_license_text_refused(self):
        fx = Fixture()
        self.assertRefused(fx.check("--package", fx.package(drop=["share/midigenesis/licenses/GNU-FDL-1.3.txt"])),
                           "GNU-FDL-1.3.txt")

    def test_empty_license_text_refused(self):
        fx = Fixture()
        rel = "share/midigenesis/licenses/Qt-LICENSE-LGPL3-GPL3.txt"
        self.assertRefused(fx.check("--package", fx.package(empty=[rel])), "empty")

    def test_stale_notices_in_package_refused(self):
        fx = Fixture()
        pkg = fx.package()
        (pkg / "share/midigenesis/THIRD_PARTY_NOTICES.md").write_text("old notices\n", encoding="utf-8")
        self.assertRefused(fx.check("--package", pkg), "differs from")

    def test_shipped_family_absent_from_notices(self):
        fx = Fixture()
        pkg = fx.package()
        # Every whole-word mention goes (row, license, sqlite.org); the 'qsqlite' driver name must not count.
        fx.write("THIRD_PARTY_NOTICES.md", re.sub(r"(?i)(?<![a-z])sqlite", "SQL-engine", fx.text("THIRD_PARTY_NOTICES.md")))
        self.assertIn("qsqlite", fx.text("THIRD_PARTY_NOTICES.md"))
        shutil.copy2(fx.path("THIRD_PARTY_NOTICES.md"), pkg / "share/midigenesis/THIRD_PARTY_NOTICES.md")
        self.assertRefused(fx.check("--package", pkg), "SQLite")

    def test_sbom_missing_file_refused(self):
        fx = Fixture()
        man, entries = fx.manifest(fx.package())
        sb = fx.sbom(entries, mutate=lambda files: files.pop(0))
        self.assertRefused(fx.check("--manifest", man, "--sbom", sb), "not in the SBOM")

    def test_sbom_noassertion_refused(self):
        fx = Fixture()
        man, entries = fx.manifest(fx.package())
        sb = fx.sbom(entries, mutate=lambda files: files[0].update(licenseConcluded="NOASSERTION"))
        self.assertRefused(fx.check("--manifest", man, "--sbom", sb), "NOASSERTION")

    def test_sbom_hash_mismatch_refused(self):
        fx = Fixture()
        man, entries = fx.manifest(fx.package())

        def bad(files):
            files[0]["checksums"] = [{"algorithm": "SHA256", "checksumValue": "f" * 64}]
        self.assertRefused(fx.check("--manifest", man, "--sbom", fx.sbom(entries, mutate=bad)), "SHA-256")

    def test_sbom_requires_package(self):
        fx = Fixture()
        code, out = fx.check("--sbom", fx.dir / "x.json")
        self.assertEqual(code, 2, out)

    def test_unreadable_manifest(self):
        fx = Fixture()
        bad = fx.dir / "bad.json"
        bad.write_text("{not json", encoding="utf-8")
        code, out = fx.check("--manifest", bad)
        self.assertEqual(code, 2, out)


if __name__ == "__main__":
    unittest.main(verbosity=2)
