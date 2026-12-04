"""MG-651 planted MCP stdio server for the structural golden tests (stdlib only, offline, never a real server).

Usage: python -I fake_mcp_server.py --registry planted_registry.json --version X --model-ref-sha HEX --schema-sha HEX
       [--verbose] [--drop TOOL] [--break MODE]
Reads JSON-RPC lines from stdin and answers in order on stdout (compact JSON, sorted keys, like the real server);
logs go to stderr. Methods: initialize, tools/list, resources/list, ping; anything else gets error -32601.
--drop omits one tool from tools/list; --break plants a protocol-shape fault: "nojsonrpc" (first reply lacks jsonrpc),
"both" (first reply has result and error), "extra" (one extra reply line at the end).
"""
import argparse
import json
import sys


def dump(obj) -> str:
    return json.dumps(obj, separators=(",", ":"), sort_keys=True, ensure_ascii=True)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--registry", required=True)
    ap.add_argument("--version", default="0.0.0")
    ap.add_argument("--model-ref-sha", default="0" * 64)
    ap.add_argument("--schema-sha", default="1" * 64)
    ap.add_argument("--verbose", action="store_true")
    ap.add_argument("--drop", default="")
    ap.add_argument("--break", dest="brk", default="")
    a = ap.parse_args()
    with open(a.registry, encoding="utf-8") as f:
        tools = [t for t in json.load(f)["tools"] if t["name"] != a.drop]
    tools.sort(key=lambda t: t["name"])
    server = {"name": "planted", "title": "Planted MCP server", "version": a.version}
    first = True
    out = sys.stdout.buffer
    sys.stderr.write("planted server: start\n")
    for raw in sys.stdin.buffer.read().decode("utf-8").splitlines():
        if not raw.strip():
            continue
        req = json.loads(raw)
        sys.stderr.write(f"planted server: {req.get('method')}\n")
        if "id" not in req:
            continue
        rid, method = req["id"], req.get("method")
        if method == "initialize":
            resp = {"result": {"capabilities": {"tools": {"listChanged": False}}, "protocolVersion": "2025-11-25",
                               "serverInfo": server}}
        elif method == "tools/list":
            resp = {"result": {"_meta": {"io.modelcontextprotocol/serverInfo": server}, "tools": tools}}
        elif method == "resources/list":
            resp = {"result": {"resources": [
                {"description": f"Planted guide (reference SHA-256 {a.model_ref_sha}).", "name": "guide",
                 "uri": "planted://guide"},
                {"description": f"Planted schema (SHA-256 {a.schema_sha}).", "name": "schema",
                 "uri": "planted://schema"}]}}
        elif method == "ping":
            resp = {"result": {}}
        else:
            resp = {"error": {"code": -32601, "message": "Method not found"}}
        resp["id"] = rid
        resp["jsonrpc"] = "2.0"
        if first and a.brk == "nojsonrpc":
            del resp["jsonrpc"]
        if first and a.brk == "both":
            resp["error"] = {"code": -1, "message": "planted"}
            resp.setdefault("result", {})
        first = False
        out.write((dump(resp) + "\n").encode("utf-8"))
    if a.brk == "extra":
        out.write((dump({"id": 999, "jsonrpc": "2.0", "result": {}}) + "\n").encode("utf-8"))
    sys.stderr.write("planted server: end\n")
    out.flush()
    return 0


if __name__ == "__main__":
    sys.exit(main())
