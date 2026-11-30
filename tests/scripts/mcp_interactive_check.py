"""MCP stdio interactivity: the server must answer each request while stdin stays open (as real MCP clients do).

Usage: mcp_interactive_check.py EXE [ROOT]. Exits 0 when initialize and tools/list are answered within the timeout
without closing stdin; 1 otherwise.
"""
import json
import subprocess
import sys
import threading
import time

TIMEOUT = 15.0
NL = b"\n"


def main() -> int:
    args = [sys.argv[1]] + (["--root", sys.argv[2]] if len(sys.argv) > 2 else [])
    p = subprocess.Popen(args, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
    lines = []
    threading.Thread(target=lambda: [lines.append(l) for l in iter(p.stdout.readline, b"")], daemon=True).start()

    def send(msg):
        p.stdin.write(json.dumps(msg).encode("utf-8") + NL)
        p.stdin.flush()

    def wait_for(count):
        t0 = time.time()
        while len(lines) < count and time.time() - t0 < TIMEOUT:
            time.sleep(0.05)
        return len(lines) >= count

    try:
        send({"jsonrpc": "2.0", "id": 1, "method": "initialize",
              "params": {"protocolVersion": "2025-11-25", "capabilities": {}, "clientInfo": {"name": "check", "version": "1"}}})
        if not wait_for(1):
            print("FAIL: no reply to initialize while stdin is open")
            return 1
        send({"jsonrpc": "2.0", "method": "notifications/initialized"})
        send({"jsonrpc": "2.0", "id": 2, "method": "tools/list"})
        if not wait_for(2):
            print("FAIL: no reply to tools/list while stdin is open")
            return 1
        tools = json.loads(lines[1])["result"]["tools"]
        print(f"mcp_interactive: OK ({len(tools)} tools)")
        return 0
    finally:
        p.kill()


if __name__ == "__main__":
    sys.exit(main())
