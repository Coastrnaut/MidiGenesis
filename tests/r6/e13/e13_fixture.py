"""MG-778 synthetic recorded corpus for the E13 tests, shaped like the MG-286 cell/wire, MG-375 wire-tree and MG-642
stage schemas the R6-220 loader reads. Every count the tests expect is planted here and listed in EXPECTED."""
import hashlib
import json
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "runner"))
import entry_plant as EP  # noqa: E402

RUN = "ev/MG-286/real-claude-fixture"
TREE = "ev/MG-375/real-local-fixture"
SONG = "ev/MG-642/real-song-fixture"
AUDIT = "tests/fixtures/r6/e13/mock-session-audit.json"
PLAN_A = "MGL 1\nTEMPO 90\nSECTION A 2 BARS { TYPE verse }\n"
PLAN_B = "MGL 1\nTEMPO 120\nSECTION B 2 BARS { TYPE chorus }\n"

# (provider, class) -> calls, with_result, cap_stops, refusals, malformed, usage_incomplete
EXPECTED = {
    ("claude", "call:-"): (5, 4, 2, 1, 0, 1),
    ("claude", "cell:claude-direct-mgl"): (2, 2, 0, 0, 1, 1),
    ("claude", "cell:claude-tools"): (2, 2, 1, 1, 0, 0),
    ("local", "call:sub"): (3, 3, 1, 0, 0, 0),
    ("claude", "stage:claude"): (1, 1, 0, 0, 1, 1),
    ("local", "stage:qwen"): (1, 1, 0, 0, 0, 1),
}
CALL_CAP, CALL_WITH_RESULT = 3, 7  # pooled over call records: claude 2 of 4, local 1 of 3
SOURCES = {"fx-claude": {"cell": 4, "call": 5}, "fx-local": {"call": 3}, "fx-song": {"stage": 2}}


def sha(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def jl(rows) -> str:
    return "".join(json.dumps(r, sort_keys=True) + "\n" for r in rows)


def corpus_files(with_results=True) -> dict:
    files = {}
    base = {"model": "claude-fixture-model", "requests": 1, "repairs": 0, "input_tokens": 100, "output_tokens": 50,
            "reasoning_tokens": 0, "millis": 1000.0, "usd": 0.01, "midi_sha256": "ab" * 32}
    files[f"{RUN}/mgl/claude-direct-mgl_P001_2026.mgl"] = PLAN_A
    files[f"{RUN}/mgl/claude-tools_P001_2026.mgl"] = PLAN_B
    cells = [dict(base, arm="claude-direct-mgl", prompt="P001", seed=2026, status="ok", stop_reasons=["end_turn"],
                  mgl_sha256=sha(PLAN_A.encode())),
             dict(base, arm="claude-direct-mgl", prompt="P002", seed=2026, status="invalid_mgl",
                  stop_reasons=["end_turn"], mgl_sha256=None, input_tokens=None),
             dict(base, arm="claude-tools", prompt="P001", seed=2026, status="ok",
                  stop_reasons=["max_tokens", "end_turn"], mgl_sha256=sha(PLAN_B.encode())),
             dict(base, arm="claude-tools", prompt="P002", seed=2026, status="failed", stop_reasons=["refusal"],
                  mgl_sha256=None)]
    files[f"{RUN}/cells.jsonl"] = jl(cells)
    wire = []
    stops = ["max_tokens", "end_turn", "refusal", None, "max_tokens"]  # None: dispatched, no result recorded
    for i, stop in enumerate(stops, 1):
        cid = f"T/claude#{i}@2026-12-01T21:0{i}:00.000Z"
        wire.append({"event": "dispatch", "id": cid, "max_tokens": 8192, "model": "claude-fixture-model",
                     "provider": "claude", "utc": f"2026-12-01T21:0{i}:00.000Z"})
        if stop is not None and with_results:
            wire.append({"event": "result", "id": cid, "ok": True, "input_tokens": 10,
                         "output_tokens": 8192 if stop == "max_tokens" else 300, "reasoning_tokens": 0,
                         "response_model": "claude-fixture-model", "stop_reason": stop, "wall_ms": 900 + i,
                         "charged_usd": 0.02, "utc": f"2026-12-01T21:0{i}:09.000Z"})
    files[f"{RUN}/wire.jsonl"] = jl(wire)
    lw = []
    for i, stop in enumerate(["length", "stop", "stop"], 1):
        cid = f"T/local#{i}@2026-12-02T02:0{i}:00.000Z"
        lw.append({"event": "dispatch", "id": cid, "max_tokens": 16384, "model": "local-fixture-model",
                   "provider": "local", "utc": f"2026-12-02T02:0{i}:00.000Z"})
        if with_results:
            lw.append({"event": "result", "id": cid, "ok": True, "input_tokens": 20,
                       "output_tokens": 16384 if stop == "length" else 400, "reasoning_tokens": 0,
                       "response_model": "local-fixture-model", "stop_reason": stop, "wall_ms": 2000 + i,
                       "charged_usd": 0.0, "utc": f"2026-12-02T02:0{i}:30.000Z"})
    files[f"{TREE}/sub/wire.jsonl"] = jl(lw)
    files[f"{SONG}/preflight.json"] = json.dumps({"stages": [{"key": "plan", "lane": "claude"},
                                                             {"key": "melody", "lane": "qwen"}],
                                                  "claude_model": "claude-fixture-model",
                                                  "qwen_model": "local-fixture-model"})
    files[f"{SONG}/summary.json"] = json.dumps({"campaign_id": "fixture-campaign"})
    files[f"{SONG}/stages/plan.json"] = json.dumps({"usable": False})
    files[f"{SONG}/stages/melody.json"] = json.dumps({"usable": True})
    sources = {"schema": "midigenesis.r6.corpus_sources.v1", "sources": [
        {"id": "fx-claude", "kind": "mg286_run", "path": RUN, "provider": "claude", "date": "2026-12-01"},
        {"id": "fx-local", "kind": "wire_tree", "path": TREE, "provider": "local", "date": "2026-12-02"},
        {"id": "fx-song", "kind": "mg642_song", "path": SONG, "date": "2026-12-03"}],
        "scan_roots": ["ev/MG-286"],
        "default_output_caps": {"claude": {"tokens": 8192, "source": "fixture"},
                                "local": {"tokens": 16384, "source": "fixture"}}}
    files["scripts/experiments/corpus_sources.json"] = json.dumps(sources, indent=1)
    return files


# MG-947 (B2): the old tests run the pre-migration analysis from the oracle export (tests/evidence/entries/m7)
ORACLE = Path(os.environ["MG_R7_ORACLE"]) / "scripts" / "experiments" / "e13" if os.environ.get("MG_R7_ORACLE") else None


def plant(with_corpus=True, with_results=True, paper_figures=None) -> "EP.EntryRoot":
    files = {AUDIT: None}
    if ORACLE is not None:
        files["scripts/experiments/e13/analysis.py"] = (ORACLE / "analysis.py").read_text(encoding="utf-8")
    if with_corpus:
        files.update(corpus_files(with_results))
    else:  # the sources list without the recorded folders (a checkout without local evidence)
        files["scripts/experiments/corpus_sources.json"] = corpus_files()["scripts/experiments/corpus_sources.json"]
    if paper_figures is not None:
        files["scripts/experiments/e13/paper_figures.py"] = "FIGURES = " + repr(paper_figures) + "\n"
    return EP.EntryRoot("E13", files)
