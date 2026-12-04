"""governance.r6_update_goldens_report (MG-651, spec User Story 3).

Runs scripts/update_goldens.py against a planted git repository and a planted build directory (the MCP class runs the
planted stdio server through --mcp-server; staleness is judged on the planted build binary):
  1. no --reason or an empty reason -> exit 2, nothing written;
  2. a dirty tree -> exit 2 naming the dirty path, nothing written;
  3. a build binary older than a tracked src/ file -> exit 2 naming the binary, nothing written;
  4. with a reason -> exit 0 and a JSON diff report (reason, revision, classes, per file old/new SHA-256, changed lines,
     added/removed/changed tools); a later tool addition reports exactly one changed catalogue line;
  5. an unknown class -> exit 2 listing the known classes.
Usage: python -I test_update_goldens.py --cmake <cmake>
"""
import argparse
import json
import os
import shutil
import sys
import time
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import goldens_common as g  # noqa: E402

NAME = "governance.r6_update_goldens_report"
SCRIPT = g.ROOT / "scripts" / "update_goldens.py"


def snapshot(repo):
    out = {}
    for dirpath, dirnames, files in os.walk(repo):
        dirnames[:] = [d for d in dirnames if d != ".git"]
        for f in files:
            p = Path(dirpath) / f
            out[p.relative_to(repo).as_posix()] = p.read_bytes()
    return out


def body(cmake):
    tmp = g.tempdir("mg651_upd_")
    try:
        repo = g.init_repo(tmp / "repo")
        (repo / "tests" / "cmake").mkdir(parents=True)
        shutil.copy(g.STDIO_SCRIPT, repo / "tests" / "cmake" / "mcp_stdio_test.cmake")
        interop = repo / "tests" / "fixtures" / "mcp" / "interop"
        interop.mkdir(parents=True)
        shutil.copy(g.HERE / "session.in.jsonl", interop / "session.in.jsonl")
        g.planted_header(repo / "include")
        (repo / "src").mkdir()
        (repo / "src" / "a.cpp").write_text("int a() { return 1; }\n", encoding="utf-8")
        (repo / "CMakeLists.txt").write_text("project(planted)\n", encoding="utf-8")
        g.commit_all(repo, "planted base")
        build = tmp / "build"
        (build / "Release").mkdir(parents=True)
        exe = build / "Release" / "midigenesis_mcp.exe"
        exe.write_bytes(b"planted binary (never run; staleness only)")
        future = time.time() + 3600
        os.utime(exe, (future, future))
        reg = g.write_registry(tmp / "reg.json")
        report = tmp / "report.json"

        def upd(*extra, registry=reg):
            argv = [sys.executable, "-I", SCRIPT, "--root", repo, "--build-dir", build, "--class", "mcp",
                    "--cmake", cmake, "--version", "9.9.9", "--report", report,
                    "--mcp-server", sys.executable + "|" + g.server_args(registry), *extra]
            return g.run(argv)

        base = snapshot(repo)
        # 1. reason required
        for extra in ((), ("--reason", ""), ("--reason", "   ")):
            rc, out, err = upd(*extra)
            g.check(rc == 2, f"missing/empty reason must exit 2, got {rc}: {out} {err}")
            g.check("reason" in (out + err).lower(), "refusal must name the missing reason")
            g.check(snapshot(repo) == base and not report.exists(), "a refusal must write nothing")
        # 5. unknown class
        rc, out, err = g.run([sys.executable, "-I", SCRIPT, "--root", repo, "--class", "nosuch", "--reason", "x"])
        g.check(rc == 2 and all(c in out + err for c in ("mcp", "regression", "journeys", "pins")),
                f"unknown class must exit 2 and list classes: {rc} {out} {err}")
        # 2. dirty tree
        (repo / "stray.txt").write_text("dirty\n", encoding="utf-8")
        rc, out, err = upd("--reason", "planted")
        g.check(rc == 2 and "stray.txt" in out + err, f"dirty tree must exit 2 naming the path: {rc} {out} {err}")
        (repo / "stray.txt").unlink()
        g.check(snapshot(repo) == base and not report.exists(), "dirty refusal must write nothing")
        # 3. stale build
        later = future + 60
        os.utime(repo / "src" / "a.cpp", (later, later))
        rc, out, err = upd("--reason", "planted")
        g.check(rc == 2 and "midigenesis_mcp" in out + err and "stale" in (out + err).lower(),
                f"stale build must exit 2 naming the binary: {rc} {out} {err}")
        g.check(snapshot(repo) == base and not report.exists(), "stale refusal must write nothing")
        os.utime(repo / "src" / "a.cpp", (time.time(), time.time()))
        # 4. with a reason: report
        rc, out, err = upd("--reason", "planted: first goldens")
        g.check(rc == 0, f"update with a reason must exit 0: {rc} {out} {err}")
        rep = json.loads(report.read_text(encoding="utf-8"))
        g.check(rep.get("schema") == "mg.goldens.report/1", f"report schema: {rep.get('schema')}")
        g.check(rep.get("reason") == "planted: first goldens", "report must carry the reason")
        g.check(rep.get("revision") == g.git(repo, "rev-parse", "HEAD"), "report must carry the revision")
        g.check(rep.get("classes") == ["mcp"], f"report classes: {rep.get('classes')}")
        files = {f["path"]: f for f in rep["files"]}
        cat = "tests/fixtures/mcp/interop/tools.catalog.txt"
        ses = "tests/fixtures/mcp/interop/session.expected.jsonl"
        g.check(set(files) == {cat, ses}, f"report files: {sorted(files)}")
        g.check(files[cat]["old_sha256"] is None and len(files[cat]["new_sha256"]) == 64, "new file hashes")
        g.check(files[cat]["new_sha256"] == g.sha256_file(repo / cat), "new_sha256 must match the written file")
        g.check(sorted(files[cat]["tools_added"]) == ["planted.alpha", "planted.beta", "planted.gamma"],
                f"tools_added: {files[cat]['tools_added']}")
        for f in rep["files"]:
            for key in ("old_sha256", "new_sha256", "changed_lines", "tools_added", "tools_removed", "tools_changed"):
                g.check(key in f, f"report entry lacks {key}")
        g.check(rep.get("changed_files") == 2, "changed_files count")
        g.commit_all(repo, "planted goldens\n\nRe-pin-cause: MG-651")
        report.unlink()
        # no change -> zero changed files
        rc, out, err = upd("--reason", "planted: no change")
        rep = json.loads(report.read_text(encoding="utf-8"))
        g.check(rc == 0 and rep["changed_files"] == 0 and rep["files"] == [], f"no-op update: {rc} {rep}")
        report.unlink()
        # one tool added -> one catalogue line, the session golden unchanged
        old_cat = (repo / cat).read_bytes()

        def add_delta(tools):
            t = dict(tools[0])
            t["name"] = "planted.delta"
            tools.append(t)

        reg_add = g.write_registry(tmp / "reg_add.json", add_delta)
        rc, out, err = upd("--reason", "planted: tool added", registry=reg_add)
        rep = json.loads(report.read_text(encoding="utf-8"))
        g.check(rc == 0 and [f["path"] for f in rep["files"]] == [cat], f"tool addition files: {rep['files']}")
        f = rep["files"][0]
        g.check(f["changed_lines"] == 1 and f["tools_added"] == ["planted.delta"] and not f["tools_removed"]
                and not f["tools_changed"], f"tool addition entry: {f}")
        g.check(f["old_sha256"] == __import__("hashlib").sha256(old_cat).hexdigest(), "old_sha256 of the catalogue")
    finally:
        g.rmtree(tmp)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--cmake", default="cmake")
    a = ap.parse_args()
    return g.main_wrapper(NAME, lambda: body(a.cmake))


if __name__ == "__main__":
    sys.exit(main())
