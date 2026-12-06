"""MG-739 (R6-172) planted fixture root for the MGL diagnostic taxonomy tests (standard library only).

A small recorded corpus shaped like the loader's source kinds: an MG-286 run (a failed cell with a compiler-form error
after one repair, an accepted cell with its plan, a failed cell whose error has no code, one call), an MG-642 song (a
first-turn refusal with a registered and an unregistered lint code, its accepted retry, a revision refused by a lint
code, an MGL-text stage, one call), an MG-201-shaped session, a registry subset and P1-shaped refusal rows.
"""
import hashlib
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO = HERE.parents[3]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
import corpus  # noqa: E402

CANARY = corpus.CANARIES[0]
FREE_TEXT = "track 'ARP' REGISTER D6..D8 leaves the range"
PLAN = "MGL 1\nCOMPOSITION \"Fixture\"\nKEY C_MAJOR\nTEMPO 100\n"


def write(p: Path, text: str) -> None:
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_bytes(text.encode("utf-8"))


def jl(rows) -> str:
    return "".join(json.dumps(r, sort_keys=True) + "\n" for r in rows)


def calls(tag, provider, model):
    cid = f"{tag}#1@2026-12-02T01:00:00.000Z"
    return jl([{"event": "dispatch", "id": cid, "max_tokens": 8192, "model": model, "provider": provider,
                "utc": "2026-12-02T01:00:00.000Z"},
               {"event": "result", "id": cid, "ok": True, "input_tokens": 10, "output_tokens": 5, "stop_reason": "end_turn",
                "response_model": model, "utc": "2026-12-02T01:00:01.000Z", "wall_ms": 1000}])


def make_root(root: Path, canary=None) -> Path:
    """Build the fixture under root; canary in (None, 'stage', 'cell', 'p1') plants the canary string there."""
    root = Path(root)
    run = root / "ev/MG-286/real-qwen"
    write(run / "mgl/local-llm_P002_1.mgl", PLAN)
    base = {"model": "qwen/qwen3.8-27b", "requests": 2, "seed": 1, "arm": "local-llm", "stop_reasons": ["end_turn"]}
    err = "bench.real.invalid_plan: 21:79: error mgl.parse.unexpected_token: unexpected Identifier 'RISE' in block " \
          "[gen.bad_range] (hint: track items)"
    if canary == "cell":
        err += " " + CANARY
    write(run / "cells.jsonl", jl([
        dict(base, prompt="P001", status="failed", repairs=1, mgl_sha256=None, error=err),
        dict(base, prompt="P002", status="ok", repairs=0, mgl_sha256=hashlib.sha256(PLAN.encode()).hexdigest()),
        dict(base, prompt="P003", status="failed", repairs=0, mgl_sha256=None, error="provider timeout after 600 s")]))
    write(run / "wire.jsonl", calls("MG-286/local", "local", "qwen/qwen3.8-27b"))

    song = root / "ev/MG-642/real-song"
    write(song / "preflight.json", json.dumps({"claude_model": "claude-opus-5-5", "qwen_model": "qwen/qwen3.8-27b",
                                               "stages": [{"key": "S1", "lane": "claude"}, {"key": "S2", "lane": "claude"},
                                                          {"key": "S6", "lane": "qwen"}]}))
    write(song / "summary.json", json.dumps({"campaign_id": "fixture"}))
    reason = f"lint.range.role_gate | 33:1 | {FREE_TEXT}" + (f" {CANARY}" if canary == "stage" else "")
    write(song / "stages/S1.turn1.refused.json",
          json.dumps({"reasons": [reason, "lint.zz.not_registered | 2:1 | an unregistered planted code"],
                      "refused": True, "stage": "S1", "turn": 1}))
    write(song / "stages/S1.json", json.dumps({"ok": True, "rulesRun": ["lint.range.role_gate", "lint.names.duplicate"]}))
    write(song / "stages/S2.json", PLAN)
    write(song / "stages/S6.json", json.dumps({"revised": {"reason": f"lint.range.role_gate | 31:1 | {FREE_TEXT}",
                                                           "usable": False}}))
    write(song / "wire-claude.jsonl", calls("MG-642/claude", "claude", "claude-opus-5-5"))

    write(root / "ev/MG-201/session.json", json.dumps({"recorded": "2026-11-30", "session": {
        "session_id": "fixture-session", "subtype": "success", "num_turns": 3, "usage": {"input_tokens": 1},
        "modelUsage": {"claude-opus-5-5": {}}}}))

    write(root / "sources.json", json.dumps({"schema": corpus.SOURCES_SCHEMA, "sources": [
        {"id": "mg286-qwen", "kind": "mg286_run", "path": "ev/MG-286/real-qwen", "provider": "local", "date": "2026-12-02"},
        {"id": "mg642-real-song", "kind": "mg642_song", "path": "ev/MG-642/real-song", "date": "2026-12-03"},
        {"id": "mg201-real-client", "kind": "client_session", "path": "ev/MG-201/session.json", "provider": "claude",
         "date": "2026-11-30"}]}, indent=1))
    write(root / "registry.json", json.dumps({"schema": "fixture", "count": 3, "codes": [
        {"code": "lint.range.role_gate", "rule": "track_item", "severity": "error", "stage": "lint"},
        {"code": "mgl.parse.unexpected_token", "rule": "block", "severity": "error", "stage": "parse"},
        {"code": "mgl.sem.duplicate_name", "rule": "declaration", "severity": "error", "stage": "semantic"}]}, indent=1))
    row = "**refused**: `mgl.sem.duplicate_name` ×3 (lines 9-11), after 1 repair turn" + (f" {CANARY}" if canary == "p1" else "")
    write(root / "RESULTS.md", "# P1 fixture, 2026-12-03\n\n## Qwen (qwen/qwen3.8-27b, local)\n\n"
          "| run | plan | calls |\n|---|---|---|\n"
          f"| Q1 Ignition | {row} | 2 |\n| Q2 Long Watch | ok | 10 |\n\n## Findings\n\n| run | other |\n")
    return root


def args(root: Path, *extra):
    root = Path(root)
    return ["taxonomy", "--root", str(root), "--sources", str(root / "sources.json"), "--registry",
            str(root / "registry.json"), "--p1", str(root / "RESULTS.md"), *extra]
