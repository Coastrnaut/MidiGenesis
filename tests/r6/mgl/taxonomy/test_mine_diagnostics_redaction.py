#!/usr/bin/env python3
"""MG-739 (R6-172) governance.r6_mgl_mine_diagnostics_redaction (standard library only, python -I).

A canary planted in a stage reason, a cell error or a P1 row makes `corpus.py taxonomy` refuse (exit 2) naming the
record and field, with no output written and the canary absent from stdout and stderr; the free message text of a
diagnostic line never reaches the outputs; the committed real-data report and table hold no canary, no MGL plan line
and no message text; corpus.py imports no network module. Exit 0 only when every check passes.
"""
import ast
import io
import json
import re
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import fixture as F  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[4] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

L = F.corpus
REPORT = F.REPO / "docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md"
TABLE = F.REPO / "docs/lab/engineering/rounds/round6/results/mgl-error-taxonomy.json"
MGL_LINE = re.compile(r"^\s*(MGL|COMPOSITION|TRACK|SECTION|THEME|HARMONY|KEY|TEMPO|METER)\b", re.M)


def run(argv):
    o, e = io.StringIO(), io.StringIO()
    with redirect_stdout(o), redirect_stderr(e):
        code = L.main(argv)
    return code, o.getvalue() + e.getvalue()


class Redaction(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg739r-"))
        self.out = self.tmp / "out"

    def tearDown(self):
        cleanup_temp(self.tmp)

    def test_canary_refused(self):  # US2-1, SC-003
        where = {"stage": ("stage:MG-642:fixture:S1.turn1.refused", "reasons[0]"),
                 "cell": ("cell:MG-286:local-llm:P001:1", "error"), "p1": ("p1:Q1", "plan")}
        for spot, (rid, field) in where.items():
            with self.subTest(spot=spot):
                root = F.make_root(self.tmp / spot, canary=spot)
                code, text = run(F.args(root, "--json", str(self.out / "t.json"), "--md", str(self.out / "t.md")))
                self.assertEqual(code, 2, text)
                self.assertIn(rid, text)
                self.assertIn(field, text)
                self.assertNotIn(F.CANARY, text)
                self.assertFalse(self.out.exists())

    def test_no_free_text(self):  # US2-2
        root = F.make_root(self.tmp / "clean")
        code, text = run(F.args(root, "--json", str(self.out / "t.json"), "--md", str(self.out / "t.md")))
        self.assertEqual(code, 0, text)
        for name in ("t.json", "t.md"):
            body = (self.out / name).read_text(encoding="utf-8")
            for leak in (F.FREE_TEXT, "unexpected Identifier", "RISE", "provider timeout", "unregistered planted code"):
                self.assertNotIn(leak, body, name)
            self.assertIsNone(MGL_LINE.search(body), name)
        codes = {c["code"]: c for c in json.loads((self.out / "t.json").read_text(encoding="utf-8"))["codes"]}
        self.assertEqual(codes["lint.range.role_gate"]["locators"], ["31:1", "33:1"])  # code and locator kept
        self.assertEqual(codes["mgl.sem.duplicate_name"]["locators"], ["lines 9-11"])

    def test_committed_report_clean(self):  # US2-3
        for p in (REPORT, TABLE):
            self.assertTrue(p.is_file(), p)
            body = p.read_text(encoding="utf-8")
            for c in L.CANARIES:
                self.assertNotIn(c, body, p.name)
            self.assertIsNone(MGL_LINE.search(body), p.name)
            for leak in ("REGISTER", "(hint:", "unexpected Identifier", "leaves the range"):
                self.assertNotIn(leak, body, p.name)

    def test_no_network_module(self):  # SC-005
        tree = ast.parse((F.REPO / "scripts/experiments/corpus.py").read_text(encoding="utf-8"))
        names = set()
        for n in ast.walk(tree):
            if isinstance(n, ast.Import):
                names |= {a.name.split(".")[0] for a in n.names}
            elif isinstance(n, ast.ImportFrom) and n.module:
                names.add(n.module.split(".")[0])
        self.assertFalse(names & {"socket", "urllib", "http", "ssl", "requests", "ftplib", "smtplib"}, names)


if __name__ == "__main__":
    res = unittest.main(exit=False, verbosity=1).result
    print("r6_mgl_mine_diagnostics_redaction: " + ("OK" if res.wasSuccessful() else "FAILED"))
    sys.exit(0 if res.wasSuccessful() else 1)
