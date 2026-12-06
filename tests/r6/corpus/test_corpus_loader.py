#!/usr/bin/env python3
"""MG-664 (R6-220) governance.r6_corpus_loader (standard library only, python -I).

Runs the recorded-plan corpus loader (scripts/experiments/corpus.py) on a temporary fixture tree shaped like the MG-286
cell, plan, wire and result schemas, with planted defects:
  - an identical duplicate (collapsed and counted), a conflicting duplicate (refused, exit 2, nothing yielded),
  - a plan file whose bytes differ from the cell's mgl_sha256 (graded mgl_sha256_mismatch, listed in the census),
  - an unknown source kind and a missing source path (refused, exit 2, nothing yielded);
checks record labels and grades; checks the frozen prompt attribute sidecars (counts, byte regeneration by the rule,
sha256 pins, a planted hand edit, the holdout file hash against preregistration v1); and checks the single-reader rule
(no scripts/experiments file other than the loader names .autonomy/evidence, with a planted violation).
Prints "corpus loader: OK" when every check passes.
"""
import hashlib
import io
import json
import shutil
import sys
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[2]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
import corpus as L  # noqa: E402
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

RUN = "ev/MG-286/real-claude-20261201T2103Z"


def sha(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def write(p: Path, text: str) -> None:
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(text.encode("utf-8"))


def jl(rows) -> str:
    return "".join(json.dumps(r, sort_keys=True) + "\n" for r in rows)


def make_tree(root: Path) -> dict:
    """A small recorded run: 2 accepted LLM cells, 1 failed cell, 1 A4 cell, 3 calls (one without a result)."""
    plan_a = "MGL 1\nCOMPOSITION \"A\"\nKEY D_MINOR\nTEMPO 66\n"
    plan_b = "MGL 1\nCOMPOSITION \"B\"\nKEY G_MAJOR\nTEMPO 112\n"
    run = root / RUN
    write(run / "mgl" / "claude-direct-mgl_P001_2026.mgl", plan_a)
    write(run / "mgl" / "claude-tools_P001_2026.mgl", plan_b)
    base = {"model": "claude-opus-5-5", "real": True, "mock": False, "requests": 2, "repairs": 1, "input_tokens": 100,
            "output_tokens": 50, "reasoning_tokens": 0, "millis": 1000.0, "stop_reasons": ["end_turn", "end_turn"],
            "midi_sha256": "ab" * 32, "usd": 0.01}
    cells = [dict(base, arm="claude-direct-mgl", prompt="P001", seed=2026, status="ok", mgl_sha256=sha(plan_a.encode())),
             dict(base, arm="A4", prompt="P001", seed=2026, status="ok", mgl_sha256=sha(plan_a.encode()), requests=0),
             dict(base, arm="claude-tools", prompt="P001", seed=2026, status="ok", mgl_sha256=sha(plan_b.encode())),
             dict(base, arm="claude-tools", prompt="P002", seed=2026, status="failed", mgl_sha256=None)]
    write(run / "cells.jsonl", jl(cells))
    d1 = {"event": "dispatch", "id": "T/claude#1@2026-12-01T21:00:00.000Z", "max_tokens": 8192, "model": "claude-opus-5-5",
          "provider": "claude", "target": "T/claude", "utc": "2026-12-01T21:00:00.000Z"}
    r1 = {"event": "result", "id": d1["id"], "input_tokens": 10, "output_tokens": 9000, "ok": True, "reasoning_tokens": 0,
          "request_id": "req_x", "response_model": "claude-opus-5-5", "stop_reason": "max_tokens", "utc": "2026-12-01T21:00:09.000Z",
          "wall_ms": 9000, "charged_usd": 0.1}
    d2 = dict(d1, id="T/claude#2@2026-12-01T21:01:00.000Z", utc="2026-12-01T21:01:00.000Z", max_tokens=4096)
    r2 = dict(r1, id=d2["id"], output_tokens=4096, request_id="req_y")
    d3 = dict(d1, id="T/claude#3@2026-12-01T21:02:00.000Z", utc="2026-12-01T21:02:00.000Z")
    write(run / "wire.jsonl", jl([d1, r1, d2, r2, d3]))
    write(run / "result.json", json.dumps({"wire": {"results": [r1]}}))
    sources = {"schema": L.SOURCES_SCHEMA,
               "sources": [{"id": "fx-claude", "kind": "mg286_run", "path": RUN, "provider": "claude", "date": "2026-12-01"}],
               "scan_roots": ["ev/MG-286"],
               "default_output_caps": {"claude": {"tokens": 8192, "source": "fixture"}, "local": {"tokens": 16384, "source": "fixture"}}}
    write(root / "sources.json", json.dumps(sources, indent=1))
    return {"plan_a": plan_a, "cells": cells, "r1": r1}


def run_cli(argv) -> tuple:
    out, err = io.StringIO(), io.StringIO()
    with redirect_stdout(out), redirect_stderr(err):
        rc = L.main(argv)
    return rc, out.getvalue(), err.getvalue()


class FixtureTree(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="mg664-"))
        self.info = make_tree(self.tmp)

    def tearDown(self):
        cleanup_temp(self.tmp)

    def load(self):
        return L.load(root=self.tmp, sources_path=self.tmp / "sources.json")

    def test_clean_tree(self):
        c = self.load()
        ids = [r["id"] for r in c.records]
        self.assertEqual(len(ids), len(set(ids)))
        cells = {r["id"]: r for r in c.iter_records("cell")}
        self.assertEqual(len(cells), 4)
        ok = cells["cell:MG-286:claude-direct-mgl:P001:2026"]
        self.assertEqual((ok["grade"], ok["reason"], ok["plan_sha256_ok"]), ("bindable", None, True))
        self.assertEqual(ok["label"], "recorded claude-opus-5-5 2026-12-01")
        self.assertEqual(cells["cell:MG-286:claude-tools:P002:2026"]["reason"], "status_failed")
        a4 = cells["cell:MG-286:A4:P001:2026"]
        self.assertEqual(a4["reason"], "a4_refinement_not_replayable")
        self.assertEqual(a4["shares_plan_with"], "cell:MG-286:claude-direct-mgl:P001:2026")
        calls = {r["id"]: r for r in c.iter_records("call")}
        self.assertEqual(len(calls), 3)
        self.assertEqual(calls["call:T/claude#3@2026-12-01T21:02:00.000Z"]["reason"], "no_result")
        self.assertEqual(calls["call:T/claude#1@2026-12-01T21:00:00.000Z"]["label"], "recorded claude-opus-5-5 2026-12-01")
        cen = c.census()
        self.assertEqual(cen["accepted_plans"]["by_arm"], {"claude-direct-mgl": 1, "claude-tools": 1})
        self.assertEqual(cen["hash_mismatches"], [])
        # the result.json copy of call #1 is an identical duplicate view
        self.assertEqual(cen["sources"]["fx-claude"]["duplicates_collapsed"], 1)
        self.assertEqual(cen["a4"]["sharing_mgl_sha256_with_claude_direct_mgl"], 1)
        oc = cen["output_caps"]["claude"]
        self.assertEqual((oc["cap_stops"], oc["at_or_above_default"], oc["censored_below_default"], oc["calls_with_result"]),
                         (2, 1, 1, 2))
        self.assertEqual(oc["verdict_rt_c12_1"], "upheld")
        for r in c.records:  # FR-012: minimised fields
            self.assertNotIn("request_id", r)

    def test_planted_identical_duplicate(self):
        run = self.tmp / RUN
        rows = (run / "cells.jsonl").read_text(encoding="utf-8")
        first = rows.splitlines()[0]
        (run / "cells.jsonl").write_text(rows + first + "\n", encoding="utf-8")
        c = self.load()
        self.assertEqual(sum(1 for r in c.records if r["id"] == "cell:MG-286:claude-direct-mgl:P001:2026"), 1)
        self.assertEqual(c.census()["sources"]["fx-claude"]["duplicates_collapsed"], 2)

    def test_planted_conflicting_duplicate(self):
        run = self.tmp / RUN
        r1 = dict(self.info["r1"], output_tokens=1)
        (run / "result.json").write_text(json.dumps({"wire": {"results": [r1]}}), encoding="utf-8")
        with self.assertRaises(L.ConflictingDuplicate) as cm:
            self.load()
        self.assertIn("call:T/claude#1@", str(cm.exception))
        rc, out, err = run_cli(["records", "--root", str(self.tmp), "--sources", str(self.tmp / "sources.json")])
        self.assertEqual(rc, 2)
        self.assertEqual(out, "")
        self.assertIn("corpus: refused:", err)

    def test_planted_hash_mismatch(self):
        plan = self.tmp / RUN / "mgl" / "claude-direct-mgl_P001_2026.mgl"
        plan.write_bytes(plan.read_bytes() + b"SECTION X 4 BARS\n")
        c = self.load()
        r = next(r for r in c.records if r["id"] == "cell:MG-286:claude-direct-mgl:P001:2026")
        self.assertEqual((r["grade"], r["reason"], r["plan_sha256_ok"]), ("unbindable", "mgl_sha256_mismatch", False))
        cen = c.census()
        self.assertEqual(cen["hash_mismatches"], [RUN + "/mgl/claude-direct-mgl_P001_2026.mgl"])
        self.assertEqual(cen["accepted_plans"]["by_arm"], {"claude-tools": 1})
        self.assertEqual(sum(1 for x in c.records if x["id"] == r["id"]), 1)

    def test_planted_unknown_source(self):
        s = json.loads((self.tmp / "sources.json").read_text(encoding="utf-8"))
        s["sources"].append({"id": "mystery", "kind": "chat_export", "path": RUN, "date": "2026-12-01"})
        (self.tmp / "sources.json").write_text(json.dumps(s), encoding="utf-8")
        with self.assertRaises(L.UnknownSource) as cm:
            self.load()
        self.assertIn("mystery", str(cm.exception))
        rc, out, err = run_cli(["records", "--root", str(self.tmp), "--sources", str(self.tmp / "sources.json")])
        self.assertEqual((rc, out), (2, ""))
        self.assertIn("mystery", err)

    def test_missing_source_path(self):
        s = json.loads((self.tmp / "sources.json").read_text(encoding="utf-8"))
        s["sources"][0]["path"] = "ev/MG-286/real-gone"
        (self.tmp / "sources.json").write_text(json.dumps(s), encoding="utf-8")
        with self.assertRaises(L.UnknownSource):
            self.load()

    def test_unlisted_real_dir(self):
        (self.tmp / "ev/MG-286/real-other").mkdir(parents=True)
        self.assertEqual(self.load().census()["unlisted_recorded_dirs"], ["ev/MG-286/real-other"])


class Sidecars(unittest.TestCase):
    def test_counts(self):
        tun = json.loads((REPO / L.TUNING_SIDECAR).read_text(encoding="utf-8"))
        hol = json.loads((REPO / L.HOLDOUT_SIDECAR).read_text(encoding="utf-8"))
        self.assertEqual([p["id"] for p in tun["prompts"]], [f"P{i:03d}" for i in range(1, 31)])
        self.assertEqual([p["id"] for p in hol["prompts"]], [f"P{i:03d}" for i in range(31, 41)])
        self.assertEqual(sum(1 for p in tun["prompts"] if p["key_tonic"]), 30)
        self.assertEqual({p["id"]: p["metre"]["value"] for p in tun["prompts"] if p["metre"]}, {"P021": "6/8", "P028": "7/8"})
        self.assertEqual(sum(1 for p in hol["prompts"] if p["key_tonic"]), 10)
        for doc in (tun, hol):
            for p in doc["prompts"]:
                for k in ("tempo", "key_tonic", "mode", "metre", "genre"):
                    if p[k] is not None:
                        self.assertIn(p[k]["source"], ("text", "hint"), (p["id"], k))
                self.assertEqual(p["key_tonic"]["source"], "text")
        self.assertTrue(hol["holdout_hash_ok"])

    def test_regenerates_and_pins(self):
        rc, out, err = run_cli(["attributes", "--check"])
        self.assertEqual(rc, 0, out + err)

    def test_planted_hand_edit(self):
        tmp = Path(tempfile.mkdtemp(prefix="mg664-side-"))
        try:
            for rel in (L.TUNING_SIDECAR, L.HOLDOUT_SIDECAR, L.SOURCES_FILE, L.TUNING_PROMPTS, L.HOLDOUT_PROMPTS, L.PREREG):
                (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(REPO / rel, tmp / rel)
            p = tmp / L.TUNING_SIDECAR
            p.write_text(p.read_text(encoding="utf-8").replace('"6/8"', '"3/4"'), encoding="utf-8")
            rc, out, err = run_cli(["attributes", "--check", "--root", str(tmp)])
            self.assertEqual(rc, 1)
            self.assertIn("prompt_attributes.json", out + err)
        finally:
            cleanup_temp(tmp)

    def test_holdout_hash_mismatch_detected(self):
        self.assertTrue(L.holdout_hash_ok(REPO))
        tmp = Path(tempfile.mkdtemp(prefix="mg664-hold-"))
        try:
            for rel in (L.HOLDOUT_PROMPTS, L.PREREG):
                (tmp / rel).parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(REPO / rel, tmp / rel)
            h = tmp / L.HOLDOUT_PROMPTS
            h.write_bytes(h.read_bytes().replace(b"nocturne", b"nocturno"))
            self.assertFalse(L.holdout_hash_ok(tmp))
        finally:
            cleanup_temp(tmp)


class SingleReader(unittest.TestCase):
    def test_repository(self):
        self.assertEqual(L.single_reader_violations(REPO), [])

    def test_planted_reader(self):
        tmp = Path(tempfile.mkdtemp(prefix="mg664-scan-"))
        try:
            (tmp / "scripts/experiments").mkdir(parents=True)
            shutil.copyfile(REPO / "scripts/experiments/corpus.py", tmp / "scripts/experiments/corpus.py")
            write(tmp / "scripts/experiments/e13/mine.py", 'open("C:/GIT/MidiGenesis/.autonomy/evidence/MG-286/x/cells.jsonl")\n')
            write(tmp / "scripts/experiments/e02/split.py", 'p = os.path.join(root, ".autonomy", "evidence")\n')
            write(tmp / "scripts/experiments/e07/ok.py", "import corpus\n")
            self.assertEqual(L.single_reader_violations(tmp), ["scripts/experiments/e02/split.py", "scripts/experiments/e13/mine.py"])
        finally:
            cleanup_temp(tmp)


if __name__ == "__main__":
    res = unittest.main(exit=False, verbosity=1).result
    if res.wasSuccessful():
        print("corpus loader: OK")
        sys.exit(0)
    sys.exit(1)
