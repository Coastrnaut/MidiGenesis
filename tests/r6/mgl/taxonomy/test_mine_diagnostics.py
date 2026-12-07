#!/usr/bin/env python3
"""MG-739 (R6-172) governance.r6_mgl_mine_diagnostics (standard library only, python -I).

Runs `corpus.py taxonomy` on the planted fixture root (fixture.py): every loader record counted once (with
diagnostics, without, unreadable) plus the P1 rows; turn kinds and next-turn dispositions; registry join and the
unregistered block; byte-identical reruns equal to the committed taxonomy.json; `--check`; a missing listed source is
refused (exit 2, nothing written). `--write` regenerates the committed taxonomy.json. Exit 0 only when every check passes.
"""
import io
import json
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
COMMITTED = HERE / "taxonomy.json"


def run(argv):
    o, e = io.StringIO(), io.StringIO()
    with redirect_stdout(o), redirect_stderr(e):
        code = L.main(argv)
    return code, o.getvalue(), e.getvalue()


class Taxonomy(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg739-"))
        self.root = F.make_root(self.tmp / "root")
        self.out = self.tmp / "out"

    def tearDown(self):
        cleanup_temp(self.tmp)

    def doc(self):
        code, _, err = run(F.args(self.root, "--json", str(self.out / "t.json"), "--md", str(self.out / "t.md")))
        self.assertEqual(code, 0, err)
        return json.loads((self.out / "t.json").read_text(encoding="utf-8"))

    def test_every_record_counted(self):  # US1-1, SC-001
        d = self.doc()
        rec = d["records"]
        loader = len(list(L.load(self.root, self.root / "sources.json").iter_records()))
        self.assertEqual(rec["loader_records"], loader)
        self.assertEqual(rec["total"], loader + 2)  # plus two P1 rows
        self.assertEqual(sum(rec["by_class"].values()), rec["total"])
        self.assertEqual(rec["by_class"], {"with_diagnostics": 4, "without_diagnostics": 7, "unreadable": 1})
        self.assertEqual(rec["unreadable"], ["stage:MG-642:fixture:S2"])
        self.assertEqual(rec["uncoded_error_strings"], 1)
        for key in ("by_source", "by_grade", "by_provider"):
            self.assertEqual(sum(sum(c.values()) for c in rec[key].values()), rec["total"], key)
        self.assertIn("unbindable:status_failed", rec["by_grade"])  # unbindable records are read and counted
        self.assertEqual(rec["by_grade"]["unbindable:status_failed"]["with_diagnostics"], 1)

    def test_turns_and_removal(self):  # US1-2
        codes = {c["code"]: c for c in self.doc()["codes"]}
        gate = codes["lint.range.role_gate"]
        self.assertEqual(gate["first"], {"claude": 1})
        self.assertEqual(gate["repair"], {"local": 1})
        self.assertEqual((gate["removed"], gate["kept"], gate["no_next_turn"]), (1, 0, 1))
        self.assertEqual((gate["removal_rate"], gate["n_removal"]), (1.0, 1))
        tok = codes["mgl.parse.unexpected_token"]
        self.assertEqual((tok["first"], tok["repair"]), ({}, {"local": 1}))
        self.assertIsNone(tok["removal_rate"])
        self.assertEqual(tok["n_removal"], 0)
        dup = codes["mgl.sem.duplicate_name"]
        self.assertEqual((dup["repair"], dup["occurrences"], dup["no_next_turn"]), ({"local": 3}, 3, 3))
        self.assertNotIn("gen.bad_range", codes)  # a bracketed tag is message text
        self.assertNotIn("bench.real.invalid_plan", codes)  # a wrapper prefix is not a code
        self.assertNotIn("lint.names.duplicate", codes)  # rulesRun names are not diagnostics

    def test_registry_join(self):  # US1-3, US1-4, SC-004
        d = self.doc()
        codes = {c["code"]: c for c in d["codes"]}
        self.assertEqual((codes["lint.range.role_gate"]["stage"], codes["lint.range.role_gate"]["production"],
                          codes["lint.range.role_gate"]["family"]), ("lint", "track_item", "lint.range"))
        self.assertEqual(codes["mgl.parse.unexpected_token"]["family"], "mgl.parse")
        reg = {c["code"] for c in json.loads((self.root / "registry.json").read_text())["codes"]}
        self.assertTrue(set(codes) <= reg)
        un = {c["code"]: c for c in d["unregistered"]}
        self.assertEqual(list(un), ["lint.zz.not_registered"])
        for k in ("stage", "production", "severity", "family"):
            self.assertNotIn(k, un["lint.zz.not_registered"])
        self.assertEqual(un["lint.zz.not_registered"]["removed"], 1)
        self.assertNotIn("lint.zz", d["families"])
        md = (self.out / "t.md").read_text(encoding="utf-8")
        self.assertIn("`lint.zz.not_registered`", md.split("## Unregistered codes")[1])

    def test_deterministic_and_committed(self):  # US1-5, SC-002
        self.doc()
        first = [(self.out / n).read_bytes() for n in ("t.json", "t.md")]
        other = F.make_root(self.tmp / "root2")
        code, _, err = run(F.args(other, "--json", str(self.out / "u.json"), "--md", str(self.out / "u.md")))
        self.assertEqual(code, 0, err)
        self.assertEqual(first, [(self.out / n).read_bytes() for n in ("u.json", "u.md")])
        self.assertEqual(first[0], COMMITTED.read_bytes().replace(b"\r\n", b"\n"),
                         "taxonomy.json is stale: python -I tests/r6/mgl/taxonomy/test_mine_diagnostics.py --write")
        code, out, _ = run(F.args(self.root, "--json", str(self.out / "t.json"), "--md", str(self.out / "t.md"), "--check"))
        self.assertEqual((code, out.strip()), (0, "taxonomy: equal"))
        (self.out / "t.md").write_text("changed\n", encoding="utf-8")
        code, out, _ = run(F.args(self.root, "--json", str(self.out / "t.json"), "--md", str(self.out / "t.md"), "--check"))
        self.assertEqual(code, 1)
        self.assertIn("differs", out)

    def test_missing_source_refused(self):  # US1-6
        (self.root / "ev/MG-201/session.json").unlink()
        code, _, err = run(F.args(self.root, "--json", str(self.out / "t.json")))
        self.assertEqual(code, 2)
        self.assertIn("refused", err)
        self.assertFalse(self.out.exists())


if __name__ == "__main__":
    if sys.argv[1:] == ["--write"]:
        tmp = Path(tempfile.mkdtemp(prefix="mg739-"))
        try:
            sys.exit(L.main(F.args(F.make_root(tmp / "root"), "--json", str(COMMITTED))))
        finally:
            cleanup_temp(tmp)
    res = unittest.main(exit=False, verbosity=1).result
    print("r6_mgl_mine_diagnostics: " + ("OK" if res.wasSuccessful() else "FAILED"))
    sys.exit(0 if res.wasSuccessful() else 1)
