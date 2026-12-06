"""MCP end-to-end check (MG-201): drives the real midigenesis_mcp process the way an MCP host does (stdin kept open, one request
at a time, replies read as they arrive) through a realistic composing session in both protocol eras, offline.

Usage: mcp_end_to_end.py EXE [TRANSCRIPT_JSON]
Exits 0 and prints "mcp_end_to_end: OK (...)" when every step succeeds; 1 otherwise. This is a scripted protocol client, not a
model: it proves the server side of a session. Real-client evidence (Claude Code) is kept separately in
.autonomy/evidence/MG-201/real-client-session/.

Session (legacy 2025-11-25 after initialize): initialize, tools/list, resources/read (MGL guide), workspace.open_session,
list_projects, open_project, score.summary, evaluate.metrics, harmony.progression (compose an idea), generator.apply (regenerate
the lead into a candidate), evaluate.compare (analyze the revision), edit.apply on the candidate (revise: transpose the bass),
score.summary of the revision, export.midi of the revision (MThd header, SHA-256 checked), workspace.quota, permissions.status,
workspace.close_session. Then on the same process with per-request metadata (modern 2026-07-28): server/discover,
workspace.open_session, list/open, export.musicxml, close. Finally stdin is closed and the server must exit 0 promptly; the
workspace root must be unchanged (no file written) and stdout must have carried only JSON-RPC responses.
"""
import base64
import hashlib
import json
import os
import subprocess
import sys
import tempfile
import threading
import time
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tests" / "r6" / "runner"))
from tmpclean import cleanup_temp  # noqa: E402  (chore C11: temp folders removed, read-only files too)

TIMEOUT = 30.0
MODERN_META = {"io.modelcontextprotocol/protocolVersion": "2026-07-28", "io.modelcontextprotocol/clientCapabilities": {}}

# Original two-track study written for this test (C major, I-vi-IV-V, 8 bars).
PLAN = {
    "mgl_version": 1, "title": "End-to-end study", "tempos": [{"bpm": 108}], "key": {"tonic": "C", "mode": "major"},
    "meters": [{"numerator": 4, "denominator": 4}], "sections": [{"name": "A", "bars": 4}, {"name": "B", "bars": 4}],
    "harmonies": [{"name": "h", "bars": [["C"], ["Am"], ["F"], ["G"], ["C"], ["Am"], ["F"], ["G"]]}],
    "tracks": [
        {"name": "BASS", "engine": "bass_octave", "follow": {"kind": "harmony", "target": "h"}, "register": {"low": "C2", "high": "C3"}},
        {"name": "LEAD", "engine": "contour_arch", "follow": {"kind": "harmony", "target": "h"}, "register": {"low": "C4", "high": "C6"}},
    ],
}


class Client:
    def __init__(self, exe, root):
        self.p = subprocess.Popen([exe, "--root", root, "--grant", "candidate.write", "--grant", "export.render"],
                                  stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        self.lines = []
        self.stderr = []
        self.next_id = 1
        self.transcript = []
        threading.Thread(target=lambda: [self.lines.append(l) for l in iter(self.p.stdout.readline, b"")], daemon=True).start()
        threading.Thread(target=lambda: [self.stderr.append(l) for l in iter(self.p.stderr.readline, b"")], daemon=True).start()

    def send(self, msg):
        self.p.stdin.write(json.dumps(msg).encode("utf-8") + b"\n")
        self.p.stdin.flush()

    def request(self, method, params=None, modern=False):
        rid = self.next_id
        self.next_id += 1
        params = dict(params or {})
        if modern:
            params["_meta"] = MODERN_META
        want = len(self.lines) + 1
        t0 = time.time()
        self.send({"jsonrpc": "2.0", "id": rid, "method": method, "params": params})
        while len(self.lines) < want and time.time() - t0 < TIMEOUT:
            time.sleep(0.01)
        if len(self.lines) < want:
            raise RuntimeError(f"no reply to {method} within {TIMEOUT} s while stdin is open")
        reply = json.loads(self.lines[want - 1])
        if reply.get("id") != rid:
            raise RuntimeError(f"reply id {reply.get('id')} != {rid}")
        self.transcript.append({"era": "2026-07-28" if modern else "2025-11-25", "method": method,
                                "tool": params.get("name"), "ms": int((time.time() - t0) * 1000),
                                "ok": "result" in reply and not reply["result"].get("isError", False)})
        return reply

    def tool(self, name, args, modern=False):
        reply = self.request("tools/call", {"name": name, "arguments": args}, modern)
        if "error" in reply:
            raise RuntimeError(f"{name}: protocol error {reply['error']}")
        res = reply["result"]
        if res.get("isError"):
            raise RuntimeError(f"{name}: {res['content'][0]['text'][:300]}")
        return res["structuredContent"]


def snapshot(root):
    out = {}
    for d, _, files in os.walk(root):
        for f in files:
            p = os.path.join(d, f)
            with open(p, "rb") as h:
                out[os.path.relpath(p, root)] = hashlib.sha256(h.read()).hexdigest()
    return out


def run(exe, transcript_path):
    root = tempfile.mkdtemp(prefix="mg_mcp_e2e_")
    c = None
    try:
        with open(os.path.join(root, "study.mgl"), "w", encoding="utf-8", newline="\n") as f:
            json.dump(PLAN, f)
        before = snapshot(root)
        c = Client(exe, root)
        steps = 0

        # --- legacy era (2025-11-25) ---
        init = c.request("initialize", {"protocolVersion": "2025-11-25", "capabilities": {},
                                        "clientInfo": {"name": "mg-e2e", "version": "1"}})
        assert init["result"]["protocolVersion"] == "2025-11-25", init
        c.send({"jsonrpc": "2.0", "method": "notifications/initialized"})
        tools = {t["name"] for t in c.request("tools/list")["result"]["tools"]}
        assert {"workspace.open_session", "generator.apply", "edit.apply", "export.midi", "workspace.quota"} <= tools
        guide = c.request("resources/read", {"uri": "midigenesis://guide/mgl/v1"})["result"]["contents"][0]["text"]
        assert "mgl" in guide.lower()
        sid = c.tool("workspace.open_session", {})["session_id"]
        projects = c.tool("workspace.list_projects", {"session_id": sid})["projects"]
        pid = next(p["project_id"] for p in projects if p["name"] == "study.mgl")
        opened = c.tool("workspace.open_project", {"session_id": sid, "project_id": pid})
        rev = opened["revision"]
        t = {"session_id": sid, "project_id": pid}
        summary = c.tool("score.summary", t)
        assert {tr["name"] for tr in summary["tracks"]} == {"BASS", "LEAD"}, summary["tracks"]
        metrics = c.tool("evaluate.metrics", dict(t, limit=10))
        assert metrics["total"] >= 100 and len(metrics["items"]) == 10
        idea = c.tool("harmony.progression", {"seed": 11, "bars": 8, "style": "pop", "cadence": "authentic"})
        assert len(idea["steps"]) > 0
        comp = c.tool("generator.apply", dict(t, base_revision=rev, track="LEAD", strategy="contour_arch", seed=7, from_bar=1, to_bar=4))
        cand1 = comp["candidate_id"]
        cmp = c.tool("evaluate.compare", dict(t, candidate_b=cand1))
        assert "rows" in cmp
        patch = json.dumps({"mgl_patch": 1, "base_revision": comp["revision"],
                            "ops": [{"op": "adjust_track", "track": "BASS", "transpose": 2}]})
        revised = c.tool("edit.apply", dict(t, candidate_id=cand1, patch=patch))
        cand2 = revised["candidate_id"]
        assert revised["base_revision"] == comp["revision"] and not revised.get("project_changed", False)
        rsum = c.tool("score.summary", dict(t, candidate_id=cand2))
        assert rsum["revision"] == revised["revision"]
        midi = c.tool("export.midi", dict(t, candidate_id=cand2))
        data = base64.b64decode(midi["base64"])
        assert data[:4] == b"MThd" and hashlib.sha256(data).hexdigest() == midi["sha256"] and len(data) == midi["bytes"]
        assert midi["provenance"]["written_to_disk"] is False
        quota = c.tool("workspace.quota", {"session_id": sid})
        assert quota["session"]["calls_used"] >= 10
        audit = c.tool("permissions.status", {})
        assert "candidate.write" in audit["granted"] and "export.render" in audit["granted"] and audit["audit_total"] >= 12
        c.tool("workspace.close_session", {"session_id": sid})
        steps += 1

        # --- modern era (2026-07-28) on the same process ---
        disc = c.request("server/discover", {}, modern=True)
        assert "2026-07-28" in disc["result"]["supportedVersions"] and disc["result"]["resultType"] == "complete"
        sid2 = c.tool("workspace.open_session", {}, modern=True)["session_id"]
        pid2 = next(p["project_id"] for p in c.tool("workspace.list_projects", {"session_id": sid2}, modern=True)["projects"]
                    if p["name"] == "study.mgl")
        c.tool("workspace.open_project", {"session_id": sid2, "project_id": pid2}, modern=True)
        xml = c.tool("export.musicxml", {"session_id": sid2, "project_id": pid2}, modern=True)
        text = xml["xml"]
        assert "score-partwise" in text
        c.tool("workspace.close_session", {"session_id": sid2}, modern=True)
        steps += 1

        # --- end of input: the server exits promptly, wrote nothing, kept stdout pure ---
        c.p.stdin.close()
        code = c.p.wait(timeout=10)
        assert code == 0, f"exit {code}"
        time.sleep(0.1)
        for line in c.lines:
            msg = json.loads(line)
            assert msg.get("jsonrpc") == "2.0" and "id" in msg and (("result" in msg) != ("error" in msg)), line[:120]
        assert snapshot(root) == before, "the workspace root changed"
        calls = sum(1 for s in c.transcript if s["method"] == "tools/call")
        if transcript_path:
            with open(transcript_path, "w", encoding="utf-8", newline="\n") as f:
                json.dump({"kind": "automated scripted MCP client (not a model)", "server_args": ["--root", "<temp>", "--grant",
                           "candidate.write", "--grant", "export.render"], "steps": c.transcript,
                           "tool_calls": calls, "server_exit_code": code, "workspace_unchanged": True}, f, indent=1)
                f.write("\n")
        print(f"mcp_end_to_end: OK ({calls} tool calls in 2 eras, {len(c.transcript)} requests, exit 0, workspace unchanged)")
        return 0
    except Exception as e:  # report and fail
        import traceback
        print(f"FAIL: {e!r} at line {traceback.extract_tb(e.__traceback__)[-1].lineno}")
        if c:
            sys.stderr.write(b"".join(c.stderr[-20:]).decode("utf-8", "replace"))
        return 1
    finally:
        if c and c.p.poll() is None:
            c.p.kill()
            c.p.wait(timeout=10)
        cleanup_temp(root)


if __name__ == "__main__":
    sys.exit(run(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else None))
