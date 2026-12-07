#!/usr/bin/env python3
"""MG-664 (R6-220) governance.r6_corpus_census (standard library only, python -I).

Regenerates the source census from the committed recorded evidence through the corpus loader and requires it to equal
docs/lab/engineering/rounds/round6/results/corpus-census.json byte for byte (CRLF-normalised). Checks the X8 counts
(accepted plans 54, 55, 46, 28; 183; read back from the X8 Inputs table), 0 hash mismatches, unique record identities,
the A4 statement, the output-cap section with its RT-C12-1 verdict, no MG-286 cell on P031..P040 and the holdout hash;
requires a difference when one evidence file of a temporary source copy is changed; and checks that no record or
census field carries a request id, idempotency key, reply text or prompt text. Prints "corpus census: OK".
"""
import io
import json
import re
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

X8 = REPO / "docs" / "lab" / "paper" / "exp" / "x8-results.md"
EXPECTED = {"claude-direct-mgl": 54, "claude-tools": 55, "local-llm": 46, "local-llm-tools": 28}
CORPUS = None


def corpus():
    global CORPUS
    if CORPUS is None:
        CORPUS = L.load()
    return CORPUS


def x8_plan_counts() -> dict:
    out = {}
    for line in X8.read_text(encoding="utf-8").splitlines():
        m = re.match(r"^\| (claude-direct-mgl|claude-tools|local-llm|local-llm-tools) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \|$", line)
        if m and m.group(1) not in out:
            out[m.group(1)] = int(m.group(5))  # "Plan sha256 = record"
    return out


class Census(unittest.TestCase):
    def test_committed_equals_regenerated(self):
        committed = (REPO / L.CENSUS_FILE).read_bytes().replace(b"\r\n", b"\n")
        self.assertEqual(L.dumps(corpus().census()).encode("utf-8"), committed,
                         "census differs from the files on disk; run corpus.py census --check for the fields")

    def test_x8_counts(self):
        cen = corpus().census()
        self.assertEqual(x8_plan_counts(), EXPECTED)
        self.assertEqual(cen["accepted_plans"]["by_arm"], EXPECTED)
        self.assertEqual(cen["accepted_plans"]["total"], 183)
        self.assertEqual(cen["hash_mismatches"], [])

    def test_unique_and_labelled(self):
        ids = [r["id"] for r in corpus().records]
        self.assertEqual(len(ids), len(set(ids)))
        for r in corpus().records:
            token = r["model"] or ("offline" if r["arm"] == "offline" else "unrecorded-model")
            self.assertEqual(r["label"], f"recorded {token} {r['date']}")
            self.assertRegex(r["date"] or "", r"^2026-\d\d-\d\d$")
            self.assertIn(r["grade"], ("bindable", "unbindable"))
            if r["grade"] == "unbindable":
                self.assertTrue(r["reason"] in L.REASONS or r["reason"].startswith("status_"), r["reason"])

    def test_a4_outputcaps_prompts(self):
        cen = corpus().census()
        self.assertEqual(cen["a4"]["cells"], cen["a4"]["sharing_mgl_sha256_with_claude_direct_mgl"] + len(cen["a4"]["not_sharing"]))
        self.assertGreater(cen["a4"]["cells"], 0)
        for prov in ("claude", "local"):
            oc = cen["output_caps"][prov]
            self.assertIn(oc["verdict_rt_c12_1"], ("upheld", "not_upheld", "undetermined"))
            self.assertLessEqual(oc["share_lower"], oc["share_upper"])
        pc = cen["prompt_checks"]
        self.assertEqual(pc["holdout_prompts_used_by_mg286"], [])
        self.assertTrue(pc["holdout_hash_ok"])
        self.assertEqual(pc["holdout_sha256_lf"], pc["holdout_sha256_preregistered"])
        self.assertEqual(cen["sidecars"]["prompt_attributes.json"]["pin_ok"], True)
        self.assertEqual(cen["sidecars"]["holdout_attributes.json"]["pin_ok"], True)

    def test_privacy(self):
        text = L.dumps(corpus().census()) + "".join(json.dumps(r) for r in corpus().records)
        self.assertNotIn("request_id", text)
        self.assertNotIn('"key"', text)
        self.assertNotIn("req_011", text)
        prompts = json.loads((REPO / L.TUNING_PROMPTS).read_text(encoding="utf-8"))["prompts"]
        for p in prompts:
            self.assertNotIn(p["text"], text)
        self.assertNotIn("MGL 1\\nCOMPOSITION", text)

    def test_planted_evidence_change(self):
        src = json.loads((REPO / L.SOURCES_FILE).read_text(encoding="utf-8"))
        tmp = Path(tempfile.mkdtemp(prefix="mg664-census-"))
        try:
            one = next(s for s in src["sources"] if s["kind"] == "client_session")
            (tmp / one["path"]).parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(REPO / one["path"], tmp / one["path"])
            mini = dict(src, sources=[one], scan_roots=[], prompt_sets=None, frozen={})
            (tmp / "sources.json").write_text(json.dumps(mini), encoding="utf-8")
            before = L.load(root=tmp, sources_path=tmp / "sources.json").census()
            out_path = tmp / "census.json"
            out_path.write_text(L.dumps(before), encoding="utf-8")
            args = ["census", "--check", str(out_path), "--root", str(tmp), "--sources", str(tmp / "sources.json")]
            o, e = io.StringIO(), io.StringIO()
            with redirect_stdout(o), redirect_stderr(e):
                self.assertEqual(L.main(args), 0)
            p = tmp / one["path"]
            p.write_bytes(p.read_bytes().replace(b'"num_turns": 8', b'"num_turns": 9'))
            with redirect_stdout(o), redirect_stderr(e):
                self.assertEqual(L.main(args), 1)
            self.assertIn("sources", o.getvalue())
        finally:
            cleanup_temp(tmp)


if __name__ == "__main__":
    missing = L.missing_local_sources()
    if missing:  # owner 2026-12-05: recorded evidence is local only (not in git)
        print(f"corpus census: SKIPPED (local evidence not available: {len(missing)} recorded source(s), first {missing[0]})")
        sys.exit(0)
    res = unittest.main(exit=False, verbosity=1).result
    if res.wasSuccessful():
        print("corpus census: OK")
        sys.exit(0)
    sys.exit(1)
