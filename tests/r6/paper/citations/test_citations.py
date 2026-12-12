"""MG-663 (R6-086) tests for the citation integrity check (scripts/experiments/citations.py).

usage: python -I tests/r6/paper/citations/test_citations.py recount|cache|keys|pins [--update-golden]

pins (chore C41): source_commit in the record and `evidence.py release pins` on a planted git root.

Each group runs offline: socket connect/create_connection/getaddrinfo are patched to record and raise, and every run
on the real paper hashes docs/lab/paper/ before and after. Fixture cache files are written into a temporary directory
(deterministic bytes, so line-ending conversion of the checkout cannot change a recorded sha256).
"""
import contextlib
import hashlib
import importlib.util
import io
import json
import os
import re
import shutil
import socket
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
SCRIPT = REPO / "scripts" / "experiments" / "citations.py"
FIXTURE = HERE / "fixtures" / "paper"
GOLDEN = HERE / "report-golden.json"
REAL_PAPER = REPO / "docs" / "lab" / "paper"
RULE = REAL_PAPER / "tools" / "integrate.py"

sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

CACHE_BYTES = {name: ("%PDF-1.4\n% mg663 fixture " + name.split("/")[-1].split(".")[0] + "\n").encode()
               for name in ("alpha.pdf", "beta.pdf", "sub/delta.pdf")}
ESCAPE_BYTES = b"%PDF-1.4\n% mg663 fixture evil\n"

NETWORK_ATTEMPTS = []


def _blocked(*args, **kwargs):
    NETWORK_ATTEMPTS.append(repr(args)[:80])
    raise OSError("network blocked by MG-663 test")


class _GuardedSocket(socket.socket):
    def connect(self, *a, **k):  # noqa: D401
        return _blocked(*a, **k)

    def connect_ex(self, *a, **k):
        return _blocked(*a, **k)


@contextlib.contextmanager
def network_guard():
    saved = (socket.socket, socket.create_connection, socket.getaddrinfo)
    socket.socket = _GuardedSocket
    socket.create_connection = _blocked
    socket.getaddrinfo = _blocked
    try:
        yield
    finally:
        socket.socket, socket.create_connection, socket.getaddrinfo = saved


def load_script():
    if not SCRIPT.exists():
        raise AssertionError(f"missing {SCRIPT.relative_to(REPO)}")
    sys.dont_write_bytecode = True
    spec = importlib.util.spec_from_file_location("mg663_citation_integrity", SCRIPT)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def tree_hash(root):
    out = {}
    for p in sorted(Path(root).rglob("*")):
        if p.is_file():
            out[p.relative_to(root).as_posix()] = hashlib.sha256(p.read_bytes()).hexdigest()
    return out


def sha(b):
    return hashlib.sha256(b).hexdigest()


class Base(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.mod = load_script()

    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg663-"))
        self.addCleanup(cleanup_temp, self.tmp)

    def run_check(self, *args, paper=None, pdf=None, out=None):
        """Run main(argv) in-process with the network guard; returns (exit code, report or None, stdout)."""
        out = out or (self.tmp / "out")
        argv = ["--paper-dir", str(paper or FIXTURE), "--out-dir", str(out), "--rule-file", str(RULE)]
        argv += ["--pdf-dir", str(pdf or (self.tmp / "no-cache"))]
        argv += list(args)
        before = len(NETWORK_ATTEMPTS)
        buf, err = io.StringIO(), io.StringIO()
        with network_guard(), contextlib.redirect_stdout(buf), contextlib.redirect_stderr(err):
            try:
                code = self.mod.main(argv)
            except SystemExit as e:  # argparse usage errors
                code = e.code
        self.assertEqual(len(NETWORK_ATTEMPTS), before, "the check attempted a network connection")
        rep = None
        jp = Path(out) / "citation-integrity.json"
        if code == 0:
            rep = json.loads(jp.read_text(encoding="utf-8"))
            self.assertTrue((Path(out) / "citation-integrity.md").exists())
        self.stdout, self.stderr = buf.getvalue(), err.getvalue()
        return code, rep

    def copy_fixture(self):
        dst = self.tmp / "paper"
        shutil.copytree(FIXTURE, dst)
        return dst

    def make_cache(self, skip=(), flip=None):
        cache = self.tmp / "cache"
        for name, data in CACHE_BYTES.items():
            if name in skip:
                continue
            p = cache / name
            p.parent.mkdir(parents=True, exist_ok=True)
            if name == flip:
                data = data[:-2] + bytes([data[-2] ^ 1]) + data[-1:]
            p.write_bytes(data)
        (self.tmp / "escape.pdf").write_bytes(ESCAPE_BYTES)  # outside the cache dir; must never be opened
        return cache


# ---------------------------------------------------------------------------------------------------- recount
class RecountTests(Base):
    PARITY = [  # (review record, expected countable) - pins integrate.countable; fails if its behaviour changes
        ({"identity": "ok", "locator_checked": "yes", "finding_accurate": "yes", "verdict": "supports"}, True),
        ({"identity": "OK (matches)", "locator_checked": "Yes, p. 4", "finding_accurate": "yes", "verdict": "Supports"},
         True),
        ({"identity": "wrong work", "locator_checked": "yes", "finding_accurate": "yes", "verdict": "supports"}, False),
        ({"identity": "ok", "locator_checked": "no", "finding_accurate": "yes", "verdict": "supports"}, False),
        ({"identity": "ok", "locator_checked": "yes", "finding_accurate": "no", "verdict": "supports"}, False),
        ({"identity": "ok", "locator_checked": "yes", "finding_accurate": "yes", "verdict": "partial"}, False),
        ({"identity": "ok", "locator_checked": "yes", "finding_accurate": "yes", "verdict": "weak"}, False),
        ({"identity": "ok", "locator_checked": "yes", "finding_accurate": "yes", "verdict": "supports in part"}, False),
        (None, False),
    ]

    def test_parity_with_paper_rule(self):
        rule = self.mod.load_rule(str(RULE))
        for rec, want in self.PARITY:
            self.assertIs(bool(rule.countable(rec)), want, rec)

    def test_rule_is_loaded_not_copied(self):
        src = SCRIPT.read_text(encoding="utf-8")
        self.assertNotIn("def countable", src)
        self.assertIn("spec_from_file_location", src)

    def test_fixture_recount(self):
        code, rep = self.run_check()
        self.assertEqual(code, 0, self.stderr)
        rc = rep["result"]["checks"]["recount"]
        self.assertEqual(rc["status"], "pass", rc["differences"])
        self.assertEqual(rc["recomputed"]["counted_links"], 3)
        self.assertEqual(rc["recomputed"]["links_total"], 8)
        v = rc["recomputed"]["verdicts"]
        self.assertEqual(v, {"contrary": 1, "counted": 3, "not_counted": 2, "partial": 1, "rejected": 1,
                             "unreviewed": 1})
        self.assertEqual(rc["sources_md_counted"], 3)
        self.assertEqual(rc["per_reason"], {"C01-R1": 1, "C01-R2": 1, "C02-R1": 1})
        uses = {(u["reason"], u["work_key"], u["n"]): u["verdict"] for u in rc["uses"]}
        self.assertEqual(uses[("C01-R1", "doi:10.1000/beta", 1)], "partial")  # verdict: partial is not counted
        self.assertEqual(uses[("C01-R1", "doi:10.1000/alpha", 1)], "counted")
        self.assertEqual(uses[("C01-R1", "doi:10.1000/alpha", 2)], "not_counted")  # duplicate counted once
        self.assertEqual(uses[("C01-R1", "doi:10.1000/gamma", 1)], "unreviewed")
        self.assertEqual(uses[("C01-R2", "arxiv:2401.00001", 1)], "not_counted")  # abstract_only
        self.assertEqual(uses[("C01-R2", "doi:10.1000/delta", 1)], "counted")  # later round overrides
        self.assertEqual(rc["provenance_gated"], {"counted": 2, "evidence_register_verified_links": 2, "match": True})
        self.assertEqual(rc["orphan_reviews"], [{"reason": "C02-R1", "work_key": "doi:10.1000/orphan"}])
        self.assertEqual(rc["reference"], {"brief": 366, "current": 3, "difference": -363})

    def test_planted_summary_mismatch(self):
        paper = self.copy_fixture()
        sj = json.loads((paper / "sources.json").read_text(encoding="utf-8"))
        sj["summary"]["counted_links"] = 4
        sj["summary"]["verdicts"]["partial"] = 0
        (paper / "sources.json").write_text(json.dumps(sj), encoding="utf-8")
        code, rep = self.run_check(paper=paper)
        self.assertEqual(code, 0)
        rc = rep["result"]["checks"]["recount"]
        self.assertEqual(rc["status"], "fail")
        fields = {d["field"]: (d["recorded"], d["recomputed"]) for d in rc["differences"]}
        self.assertEqual(fields["counted_links"], (4, 3))
        self.assertEqual(fields["verdicts.partial"], (0, 1))
        self.assertEqual(rep["result"]["outcome"], "fail")
        self.assertIn("counted_links: recorded 4, recomputed 3",
                      (self.tmp / "out" / "citation-integrity.md").read_text(encoding="utf-8"))

    def test_counting_rule_violation_would_show(self):
        """A link that fails the rule but is recorded as counted makes the recount fail (failure line, case 1)."""
        paper = self.copy_fixture()
        sj = json.loads((paper / "sources.json").read_text(encoding="utf-8"))
        sj["summary"]["counted_links"] = 4  # as if the partial link had been counted
        sj["summary"]["verdicts"]["counted"] = 4
        sj["summary"]["verdicts"]["partial"] = 0
        (paper / "sources.json").write_text(json.dumps(sj), encoding="utf-8")
        md = (paper / "SOURCES.md").read_text(encoding="utf-8").replace("counted links: 3", "counted links: 4")
        (paper / "SOURCES.md").write_text(md, encoding="utf-8")
        code, rep = self.run_check(paper=paper)
        rc = rep["result"]["checks"]["recount"]
        self.assertEqual(rc["status"], "fail")
        self.assertIn("sources_md.counted_links", {d["field"] for d in rc["differences"]})

    def test_real_paper_recount(self):
        before = tree_hash(REAL_PAPER)
        code, rep = self.run_check(paper=REAL_PAPER)
        self.assertEqual(code, 0, self.stderr)
        self.assertEqual(tree_hash(REAL_PAPER), before, "the check changed docs/lab/paper/")
        rc = rep["result"]["checks"]["recount"]
        recorded = json.loads((REAL_PAPER / "sources.json").read_text(encoding="utf-8"))["summary"]
        if rc["recomputed"]["counted_links"] == recorded["counted_links"] and rc["status"] == "pass":
            self.assertEqual(rc["differences"], [])
        else:
            self.assertEqual(rc["status"], "fail")
            self.assertTrue(rc["differences"], "values differ but no difference is listed")
        self.assertEqual(rc["reference"]["brief"], 366)
        self.assertEqual(rc["reference"]["current"], recorded["counted_links"])
        self.assertEqual(rc["reference"]["difference"], recorded["counted_links"] - 366)
        print(f"  real paper: recomputed {rc['recomputed']['counted_links']} counted links, recorded "
              f"{recorded['counted_links']}, brief 366; recount {rc['status']}")

    def test_exit_codes(self):
        code, _ = self.run_check("--no-such-option")
        self.assertEqual(code, 2)
        code, _ = self.run_check(out=FIXTURE / "out")  # out dir inside the paper dir
        self.assertEqual(code, 2)
        self.assertFalse((FIXTURE / "out").exists())
        paper = self.copy_fixture()
        (paper / "sources.json").unlink()
        self.assertEqual(self.run_check(paper=paper)[0], 3)
        self.assertIn("sources.json", self.stderr)
        paper2 = self.tmp / "p2"
        shutil.copytree(FIXTURE, paper2)
        (paper2 / "evidence" / "literature" / "C01.json").write_text("{not json", encoding="utf-8")
        self.assertEqual(self.run_check(paper=paper2)[0], 4)
        argv_rule = self.tmp / "norule.py"
        argv_rule.write_text("X = 1\n", encoding="utf-8")
        out = self.tmp / "o3"
        buf = io.StringIO()
        with network_guard(), contextlib.redirect_stdout(buf), contextlib.redirect_stderr(io.StringIO()):
            code = self.mod.main(["--paper-dir", str(FIXTURE), "--out-dir", str(out), "--rule-file", str(argv_rule)])
        self.assertEqual(code, 4)
        with network_guard(), contextlib.redirect_stdout(buf), contextlib.redirect_stderr(io.StringIO()):
            code = self.mod.main(["--paper-dir", str(FIXTURE), "--out-dir", str(out), "--rule-file",
                                  str(self.tmp / "missing.py")])
        self.assertEqual(code, 3)

    def test_fixture_unchanged(self):
        before = tree_hash(FIXTURE)
        self.run_check()
        self.assertEqual(tree_hash(FIXTURE), before)


# ---------------------------------------------------------------------------------------------------- cache
class CacheTests(Base):
    def records(self, rep):
        return {r["work_key"]: r for r in rep["result"]["checks"]["cache_hashes"]["records"]}

    def test_all_verified(self):
        cache = self.make_cache()
        code, rep = self.run_check(pdf=cache)
        ch = rep["result"]["checks"]["cache_hashes"]
        self.assertEqual(ch["status"], "pass")
        self.assertEqual(ch["counts"]["hash-verified"], 3)
        recs = self.records(rep)
        self.assertNotIn("doi:10.1000/alpha", recs)  # verified records are counted, not listed
        self.assertEqual(recs["doi:10.1000/gamma"]["status"], "name-only")
        self.assertEqual(recs["doi:10.1000/eta"]["status"], "file absent")  # ../escape.pdf never opened
        self.assertEqual(ch["counts"]["not-cached"], 5)

    def test_changed_byte_is_hash_mismatch(self):
        cache = self.make_cache(flip="beta.pdf")
        code, rep = self.run_check(pdf=cache)
        self.assertEqual(code, 0)
        ch = rep["result"]["checks"]["cache_hashes"]
        self.assertEqual(ch["status"], "fail")
        r = self.records(rep)["doi:10.1000/beta"]
        self.assertEqual(r["status"], "hash-mismatch")
        self.assertEqual(r["recorded"], [sha(CACHE_BYTES["beta.pdf"])])
        self.assertNotEqual(r["recomputed"], sha(CACHE_BYTES["beta.pdf"]))
        self.assertEqual(rep["result"]["outcome"], "fail")
        self.assertIn("cache_hashes fail", self.stdout)

    def test_cache_absent_is_not_failure(self):
        code, rep = self.run_check(pdf=self.tmp / "nowhere")
        self.assertEqual(code, 0)
        ch = rep["result"]["checks"]["cache_hashes"]
        self.assertEqual(ch["status"], "absent")
        self.assertIn("cache absent", (self.tmp / "out" / "citation-integrity.md").read_text(encoding="utf-8"))
        self.assertNotEqual(rep["result"]["checks"]["keys"]["status"], "absent")  # other checks still decide
        self.assertEqual(rep["result"]["outcome"], rep["result"]["checks"]["keys"]["status"])

    def test_missing_file_is_listed_not_failure(self):
        cache = self.make_cache(skip=("sub/delta.pdf",))
        code, rep = self.run_check(pdf=cache)
        ch = rep["result"]["checks"]["cache_hashes"]
        self.assertEqual(ch["status"], "pass")
        self.assertEqual(self.records(rep)["doi:10.1000/delta"]["status"], "file absent")
        self.assertEqual(ch["counts"]["hash-verified"], 2)

    def test_first_existing_pdf_dir_wins(self):
        cache = self.make_cache()
        code, rep = self.run_check("--pdf-dir", str(cache), pdf=self.tmp / "missing-first")
        self.assertEqual(rep["result"]["checks"]["cache_hashes"]["counts"]["hash-verified"], 3)

    def test_default_cache_folder_is_one(self):
        self.assertEqual([Path(d).relative_to(REPO).as_posix() for d in self.mod.DEFAULT_PDF_DIRS], ["docs/lab/pdf"])

    def test_real_paper_without_cache(self):
        before = tree_hash(REAL_PAPER)
        code, rep = self.run_check(paper=REAL_PAPER, pdf=self.tmp / "no-cache-here")
        self.assertEqual(code, 0, self.stderr)
        self.assertEqual(rep["result"]["checks"]["cache_hashes"]["status"], "absent")
        self.assertEqual(tree_hash(REAL_PAPER), before)


# ---------------------------------------------------------------------------------------------------- keys
class KeysTests(Base):
    def ids(self, rep):
        return {(i["kind"], i["id"]): i for i in rep["result"]["checks"]["keys"]["identifiers"]}

    def test_fixture_identifiers(self):
        code, rep = self.run_check()
        self.assertEqual(code, 0)
        k = rep["result"]["checks"]["keys"]
        self.assertEqual(k["status"], "fail")
        self.assertEqual(rep["result"]["outcome"], "fail")
        ids = self.ids(rep)
        self.assertEqual(ids[("doi", "10.9999/nowhere")]["status"], "missing")
        self.assertEqual(ids[("doi", "10.9999/nowhere")]["lines"], [9])
        self.assertEqual(ids[("doi", "10.2000/system")]["status"], "exempt")
        self.assertIn("compared system", ids[("doi", "10.2000/system")]["reason"])
        self.assertEqual(ids[("doi", "10.1000/epsilon")]["status"], "exempt")
        self.assertEqual(ids[("doi", "10.1000/bibonly")]["status"], "register-gap")
        self.assertEqual(ids[("doi", "10.1000/registeronly")]["status"], "bib-gap")
        self.assertEqual(ids[("key", "Ghost2019ghost")]["status"], "missing")
        self.assertEqual(ids[("key", "Zeta2023zeta")]["status"], "ok")
        # normalisation: URL prefix, upper case, bold markers, trailing period; one entry with all lines
        self.assertEqual(ids[("doi", "10.1000/alpha")], {"kind": "doi", "id": "10.1000/alpha", "lines": [3, 9],
                                                          "status": "ok"})
        self.assertEqual(ids[("doi", "10.1000/delta")]["status"], "ok")
        self.assertEqual(ids[("arxiv", "2401.00001")]["status"], "ok")
        self.assertEqual(k["counts"], {"bib-gap": 1, "exempt": 2, "missing": 2, "ok": 6, "register-gap": 1})

    def test_empty_manuscript_passes(self):
        paper = self.copy_fixture()
        (paper / "manuscript.md").write_text("# Nothing cited\n", encoding="utf-8")
        code, rep = self.run_check(paper=paper)
        k = rep["result"]["checks"]["keys"]
        self.assertEqual((k["status"], k["identifiers"]), ("pass", []))
        self.assertEqual(rep["result"]["outcome"], "pass")

    def test_golden_report(self):
        cache = self.make_cache()
        code, rep = self.run_check(pdf=cache)
        got = self.mod.golden_view(rep)
        if "--update-golden" in sys.argv:
            GOLDEN.write_text(json.dumps(got, indent=1, sort_keys=True, ensure_ascii=False) + "\n", encoding="utf-8")
        want = json.loads(GOLDEN.read_text(encoding="utf-8"))
        self.assertEqual(got, want, "fixture report differs from report-golden.json")

    def test_real_paper_identifiers(self):
        before = tree_hash(REAL_PAPER)
        code, rep = self.run_check(paper=REAL_PAPER)
        self.assertEqual(code, 0, self.stderr)
        self.assertEqual(tree_hash(REAL_PAPER), before)
        k = rep["result"]["checks"]["keys"]
        bad = [i for i in k["identifiers"] if i["status"] in ("missing", "bib-gap", "register-gap")]
        self.assertEqual(k["status"], "fail" if bad else "pass")
        md = (self.tmp / "out" / "citation-integrity.md").read_text(encoding="utf-8")
        for i in bad:
            self.assertTrue(i["lines"])
            self.assertIn(i["id"], md)
        print(f"  real paper: {sum(k['counts'].values())} identifiers, unresolved {len(bad)}; keys {k['status']}")

    def test_no_network_modules_and_no_secrets(self):
        src = SCRIPT.read_text(encoding="utf-8")
        for mod in ("socket", "urllib", "http", "ssl", "ftplib", "smtplib", "subprocess", "requests"):
            self.assertIsNone(re.search(rf"^\s*(import|from)\s+{mod}\b", src, re.M), mod)
        self.assertNotIn("os.environ", src)
        code, rep = self.run_check()
        text = json.dumps(rep)
        self.assertNotRegex(text, r"(?i)(api[_-]?key|bearer|password|sk-ant-)")


class PinTests(Base):
    """C41: the record names its source commit, and `evidence.py release pins` verifies every pinned input sha256
    against a candidate tree (planted git root only): a fresh record passes, a stale one fails."""
    EVIDENCE = REPO / "scripts" / "experiments" / "evidence.py"
    REL = "docs/lab/engineering/rounds/round6/evidence-release"

    def git(self, *args):
        import subprocess  # the test drives git; citations.py itself never imports subprocess
        p = subprocess.run(["git", "-C", str(self.root), *args], capture_output=True, text=True, timeout=120)
        self.assertEqual(p.returncode, 0, p.stderr)
        return p.stdout.strip()

    def setUp(self):
        super().setUp()
        self.root = self.tmp / "root"
        shutil.copytree(FIXTURE, self.root / "docs/lab/paper")
        self.git("init", "-q")
        self.git("-c", "user.name=mg", "-c", "user.email=mg@example.invalid", "add", "-A")
        self.commit("planted paper")

    def commit(self, msg):
        self.git("-c", "user.name=mg", "-c", "user.email=mg@example.invalid", "commit", "-q", "-am", msg)
        return self.git("rev-parse", "HEAD")

    def generate(self):
        code, rep = self.run_check(paper=self.root / "docs/lab/paper", out=self.root / self.REL)
        self.assertEqual(code, 0)
        return rep

    def pins(self, *extra):
        import subprocess
        p = subprocess.run([sys.executable, "-I", str(self.EVIDENCE), "release", "pins", "--root", str(self.root),
                            "--release", str(self.root / self.REL), *extra], capture_output=True, text=True,
                           timeout=300)
        doc = json.JSONDecoder().raw_decode(p.stdout.lstrip())[0] if p.stdout.strip() else {}
        return p.returncode, doc

    def test_fresh_record_passes(self):
        head = self.git("rev-parse", "HEAD")
        rep = self.generate()
        self.assertEqual(rep["run"]["source_commit"], head)
        self.assertIn(head, (self.root / self.REL / "citation-integrity.md").read_text(encoding="utf-8"))
        for extra in ((), ("--commit", head)):
            code, doc = self.pins(*extra)
            self.assertEqual((code, doc.get("outcome"), doc.get("records")), (0, "verified", 1), doc)
            self.assertEqual(doc["inputs"], len(rep["inputs"]))

    def test_stale_record_fails_until_regenerated(self):
        old = self.git("rev-parse", "HEAD")
        self.generate()
        bib = self.root / "docs/lab/paper/bibliography.bib"
        bib.write_text(bib.read_text(encoding="utf-8") + "\n% drift after the record\n", encoding="utf-8")
        new = self.commit("drift")
        for extra in ((), ("--commit", new)):
            code, doc = self.pins(*extra)
            self.assertEqual((code, doc.get("outcome")), (5, "defects"), doc)
            self.assertEqual([(d["code"], "bibliography.bib" in d["detail"]) for d in doc["defects"]],
                             [("stale_input", True)])
        self.assertEqual(self.pins("--commit", old)[0], 0)  # the record verifies against the tree it was made from
        self.generate()
        self.assertEqual(self.pins("--commit", new)[0], 0)

    def test_record_without_source_commit_fails(self):
        self.generate()
        p = self.root / self.REL / "citation-integrity.json"
        rep = json.loads(p.read_text(encoding="utf-8"))
        del rep["run"]["source_commit"]
        p.write_text(json.dumps(rep), encoding="utf-8")
        code, doc = self.pins()
        self.assertEqual((code, [d["code"] for d in doc.get("defects", [])]), (5, ["no_source_commit"]), doc)


GROUPS = {"recount": RecountTests, "cache": CacheTests, "keys": KeysTests, "pins": PinTests}


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) != 1 or args[0] not in GROUPS:
        print(__doc__)
        return 2
    group = args[0]
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(GROUPS[group])
    res = unittest.TextTestRunner(stream=sys.stdout, verbosity=2).run(suite)
    name = {"recount": "r6_citations_recount", "cache": "r6_citations_cache_hashes", "keys": "r6_citations_keys",
            "pins": "r6_citations_source_pins"}[group]
    if res.wasSuccessful() and not NETWORK_ATTEMPTS:
        print(f"{name}: OK {res.testsRun} tests; network attempts 0")
        return 0
    print(f"{name}: FAIL ({len(res.failures)} failures, {len(res.errors)} errors, network attempts "
          f"{len(NETWORK_ATTEMPTS)})")
    return 1


if __name__ == "__main__":
    sys.exit(main())
