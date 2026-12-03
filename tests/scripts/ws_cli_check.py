"""MG-332 process test: the real midigenesis_ws executable against a real second session.

Usage: ws_cli_check.py WS_EXE LOCK_HOLDER_EXE LEGACY_CLI_EXE WORK_DIR [WS_MCP_EXE] [--program NAME]
(--program NAME: LOCK_HOLDER_EXE is a test runner started as `LOCK_HOLDER_EXE NAME ...`; the product exes are unchanged.)
Checks: create/info/history/export through the real program on a non-ASCII path; while workspace_lock_holder holds
the project, info reports "in use" and exits 0, a write command exits 7 and stores nothing; after release the write
succeeds; the legacy Qt-free CLI reads the exported .mgproj (`midigenesis analyze`). With WS_MCP_EXE, the
workspace-enabled MCP host lists the song tools (no approval tool), answers song.info, and refuses song.propose
without the launch grant. Prints "ws_cli_check: OK" on success; exits 1 with "FAIL ..." lines otherwise.
Standard library only; offline.
"""
import json
import shutil
import subprocess
import sys
from pathlib import Path

FAILS = []


def check(cond, what):
    if not cond:
        FAILS.append(what)
        print("FAIL " + what)


def run(args, stdin=None):
    p = subprocess.run(args, input=stdin, capture_output=True, timeout=120)
    return p.returncode, p.stdout.decode("utf-8", "replace"), p.stderr.decode("utf-8", "replace")


def cmd(name, params):
    return json.dumps({"schema": "mg.workspace.command/1", "command": name, "params": params}).encode("utf-8")


def mcp_session(exe, ws, extra, messages):
    p = subprocess.Popen([exe, "--workspace", str(ws)] + extra, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                         stderr=subprocess.PIPE)
    out, err = p.communicate(("\n".join(json.dumps(m) for m in messages) + "\n").encode("utf-8"), timeout=60)
    replies = {}
    for line in out.decode("utf-8", "replace").splitlines():
        try:
            msg = json.loads(line)
        except ValueError:
            continue
        if "id" in msg:
            replies[msg["id"]] = msg
    return p.returncode, replies, err.decode("utf-8", "replace")


def take_program(argv):
    """Removes `--program NAME` from argv (in place) and returns [NAME], or [] without it (runner program name)."""
    if "--program" not in argv:
        return []
    i = argv.index("--program")
    name = argv[i + 1:i + 2]
    del argv[i:i + 2]
    return name


def main() -> int:
    holder_program = take_program(sys.argv)
    ws_exe, holder_exe, legacy_exe, work = sys.argv[1], sys.argv[2], sys.argv[3], Path(sys.argv[4])
    mcp_exe = sys.argv[5] if len(sys.argv) > 5 else None
    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    # Non-ASCII paths through the real program (wide command line converted to UTF-8).
    uni = work / "Lied ü.mgworkspace"
    code, out, err = run([ws_exe, "create", str(uni), "--title", "Unicode song", "--json"])
    check(code == 0 and (uni / "workspace.lock").exists(), "create on a non-ASCII path: exit %d %s" % (code, err))
    code, out, _ = run([ws_exe, "info", str(uni), "--json"])
    check(code == 0 and json.loads(out)["workspace"]["title"] == "Unicode song", "info on a non-ASCII path")
    uexp = work / "Export é.mid"
    code, _, err = run([ws_exe, "export", str(uni), "--out", str(uexp)])
    check(code == 0 and uexp.is_file(), "export to a non-ASCII path: exit %d %s" % (code, err))

    # The lock holder test tool takes an ANSI command line, so the shared workspace uses an ASCII path.
    ws = work / "song.mgworkspace"
    code, out, err = run([ws_exe, "create", str(ws), "--title", "Process song", "--json"])
    check(code == 0 and json.loads(out)["ok"], "create exit %d %s" % (code, err))
    code, out, _ = run([ws_exe, "history", str(ws), "--json"])
    token = json.loads(out)["revisions"][0]["token"]

    holder = subprocess.Popen([holder_exe, *holder_program, str(ws)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    line = holder.stdout.readline().decode()
    check(line.startswith("holding"), "lock holder did not start: " + line)
    try:
        code, out, _ = run([ws_exe, "info", str(ws), "--json"])
        info = json.loads(out)
        check(code == 0 and info["inUse"] is True, "info while held: exit %d inUse %s" % (code, info.get("inUse")))
        check(info["holder"]["app"] == "MidiGenesis" and "pid" not in info["holder"], "holder description fields")
        code, out, _ = run([ws_exe, "command", str(ws), "--request", "-"],
                           cmd("branch.create", {"name": "while-held", "kind": "draft", "from": "main"}))
        check(code == 7 and json.loads(out)["error"]["code"] == "ws.cli.in_use", "write while held: exit %d" % code)
        code, out, _ = run([ws_exe, "command", str(ws), "--request", "-"], cmd("branch.list", {}))
        check(code == 0 and len(json.loads(out)["result"]["branches"]) == 1, "read command while held")
        if mcp_exe:
            code, _, err = run([mcp_exe, "--workspace", str(ws), "--grant-propose"], b"")
            check(code == 7, "MCP host with propose grant while held: exit %d %s" % (code, err))
    finally:
        holder.stdin.write(b"release\n")
        holder.stdin.flush()
        holder.wait(timeout=30)

    code, out, _ = run([ws_exe, "command", str(ws), "--request", "-"],
                       cmd("branch.create", {"name": "after", "kind": "draft", "from": "main"}))
    check(code == 0 and json.loads(out)["ok"], "write after release: exit %d" % code)

    code, out, err = run([ws_exe, "command", str(ws), "--request", "-"],
                         cmd("change.commit", {"branch": "main", "base": token, "kind": "manual_edit", "reason": "x"}))
    check(code == 7, "noop commit refused (exit %d)" % code)

    exported = work / "export.mgproj"  # ASCII: the legacy CLI reads an ANSI command line
    code, out, err = run([ws_exe, "export", str(ws), "--out", str(exported)])
    check(code == 0 and exported.is_file(), "export exit %d %s" % (code, err))
    code, out, err = run([legacy_exe, "analyze", str(exported)])
    check(code == 0, "legacy CLI reads the export: exit %d %s" % (code, err))
    code, out, err = run([legacy_exe, "--version"])
    check(code == 0 and out.startswith("midigenesis "), "legacy CLI version")

    if mcp_exe:
        init = {"jsonrpc": "2.0", "id": 1, "method": "initialize",
                "params": {"protocolVersion": "2025-11-25", "capabilities": {}, "clientInfo": {"name": "check", "version": "1"}}}
        msgs = [init, {"jsonrpc": "2.0", "method": "notifications/initialized"},
                {"jsonrpc": "2.0", "id": 2, "method": "tools/list"},
                {"jsonrpc": "2.0", "id": 3, "method": "tools/call", "params": {"name": "song.info", "arguments": {}}},
                {"jsonrpc": "2.0", "id": 4, "method": "tools/call", "params": {"name": "song.propose", "arguments": {}}}]
        code, replies, err = mcp_session(mcp_exe, ws, [], msgs)
        check(code == 0, "MCP host exit %d %s" % (code, err[-400:]))
        names = [t["name"] for t in replies.get(2, {}).get("result", {}).get("tools", [])]
        check("song.info" in names and "song.read" in names, "song tools listed: %s" % names)
        check(not any("approve" in n or "merge" in n for n in names), "no approval tool listed")
        r3 = replies.get(3, {}).get("result", {})
        check(r3 and not r3.get("isError"), "song.info answered: %s" % json.dumps(r3)[:300])
        r4 = replies.get(4, {})
        refused = ("error" in r4) or r4.get("result", {}).get("isError")
        check(bool(refused) and "candidate.write" in json.dumps(r4), "song.propose refused for the missing grant: %s" % json.dumps(r4)[:300])

        # With the launch grant on a free workspace: the host serves as the writer, exits 0 and releases the lock.
        code, replies, err = mcp_session(mcp_exe, ws, ["--grant-propose"], msgs[:3] + [msgs[4]])
        check(code == 0, "MCP host with propose grant exit %d %s" % (code, err[-400:]))
        r4 = replies.get(4, {})
        check("candidate.write" not in json.dumps(r4), "propose not refused for the grant when granted: %s" % json.dumps(r4)[:300])
        code, out, _ = run([ws_exe, "info", str(ws), "--json"])
        check(code == 0 and json.loads(out)["inUse"] is False, "lock released after the MCP host exits")

    if FAILS:
        return 1
    print("ws_cli_check: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
