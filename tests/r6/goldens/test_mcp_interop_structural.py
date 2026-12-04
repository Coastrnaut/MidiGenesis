"""governance.r6_mcp_interop_structural (MG-651, spec User Story 1).

Drives tests/cmake/mcp_stdio_test.cmake against a planted registry served by fake_mcp_server.py:
  1. adding one tool changes exactly one line across all golden files (session goldens + shared catalogue);
  2. editing one tool's description changes exactly one line;
  3. comparison passes for matching output and fails for a missing, unknown or changed tool and for protocol-shape
     faults (missing jsonrpc, result and error together, an extra reply line);
  4. embedded header hashes are stored as @MODEL_REF_SHA@ / @SCHEMA_SHA@ and checked against the header constants;
     a model-reference edit (header and server together) changes no golden line.
Usage: python -I test_mcp_interop_structural.py --cmake <cmake>
"""
import argparse
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import goldens_common as g  # noqa: E402

NAME = "governance.r6_mcp_interop_structural"
SESSIONS = (("session", 4), ("session2", 2))


def write_goldens(cmake, out_dir, registry, header_dir, model_ref=g.MODEL_REF_A, schema=g.SCHEMA_A):
    out_dir.mkdir(parents=True, exist_ok=True)
    catalogs = []
    for name, _ in SESSIONS:
        cat = out_dir / f"{name}.catalog.tmp"
        rc, out, err = g.stdio_script(cmake, g.HERE / f"{name}.in.jsonl",
                                      g.server_args(registry, model_ref=model_ref, schema=schema),
                                      header_dir=header_dir, write_expected=out_dir / f"{name}.expected.jsonl",
                                      write_tools=cat)
        g.check(rc == 0, f"write mode failed for {name}: {out} {err}")
        catalogs.append(cat.read_bytes())
        cat.unlink()
    g.check(catalogs[0] == catalogs[1], "the two sessions produced different catalogues")
    (out_dir / "tools.catalog.txt").write_bytes(catalogs[0])


def compare(cmake, gold, registry, header_dir, extra=(), model_ref=g.MODEL_REF_A, schema=g.SCHEMA_A, session="session"):
    lines = dict(SESSIONS)[session]
    return g.stdio_script(cmake, g.HERE / f"{session}.in.jsonl",
                          g.server_args(registry, model_ref=model_ref, schema=schema, extra=extra),
                          header_dir=header_dir, expected=gold / f"{session}.expected.jsonl",
                          catalog=gold / "tools.catalog.txt", expect_lines=lines)


def body(cmake):
    tmp = g.tempdir("mg651_mcp_")
    try:
        inc = tmp / "include"
        g.planted_header(inc)
        reg = g.write_registry(tmp / "reg.json")

        def add_delta(tools):
            t = dict(tools[0])
            t["name"] = "planted.delta"
            t["title"] = "Planted delta"
            tools.append(t)

        def edit_beta(tools):
            next(t for t in tools if t["name"] == "planted.beta")["description"] = "Planted: edited description."

        def schema_gamma(tools):
            next(t for t in tools if t["name"] == "planted.gamma")["inputSchema"]["properties"]["scale"]["maximum"] = 3

        reg_add = g.write_registry(tmp / "reg_add.json", add_delta)
        reg_edit = g.write_registry(tmp / "reg_edit.json", edit_beta)
        reg_schema = g.write_registry(tmp / "reg_schema.json", schema_gamma)

        g1, g2, g3, g4 = tmp / "g1", tmp / "g2", tmp / "g3", tmp / "g4"
        write_goldens(cmake, g1, reg, inc)
        cat = g.read_lines(g1 / "tools.catalog.txt")
        g.check(len(cat) == 3 and cat == sorted(cat), f"catalogue must list 3 sorted tools: {cat}")
        sess = (g1 / "session.expected.jsonl").read_text(encoding="utf-8")
        g.check('"tools":"@TOOLS@"' in sess, "tools/list reply must store @TOOLS@")
        g.check("@MODEL_REF_SHA@" in sess and "@SCHEMA_SHA@" in sess, "resources reply must store the hash tokens")
        g.check(g.MODEL_REF_A not in sess and g.SCHEMA_A not in sess, "goldens must not copy the header hashes")
        g.check('"version":"@VERSION@"' in sess, "version must be masked")

        # 1. one tool added -> exactly one golden line
        write_goldens(cmake, g2, reg_add, inc)
        n = g.changed_lines_dirs(g1, g2)
        g.check(n == 1, f"adding one tool changed {n} golden lines (expected 1)")
        # 2. one description edited -> exactly one golden line
        write_goldens(cmake, g3, reg_edit, inc)
        n = g.changed_lines_dirs(g1, g3)
        g.check(n == 1, f"editing one description changed {n} golden lines (expected 1)")

        # 3. comparison
        for session, _ in SESSIONS:
            rc, out, err = compare(cmake, g1, reg, inc, session=session)
            g.check(rc == 0, f"matching output must pass ({session}): {out} {err}")
        negatives = [
            ((), reg_add, "added [planted.delta]"),
            (("--drop", "planted.beta"), reg, "removed [planted.beta]"),
            ((), reg_schema, "changed [planted.gamma]"),
            (("--break", "nojsonrpc"), reg, "lacks jsonrpc"),
            (("--break", "both"), reg, "exactly one of result/error"),
            (("--break", "extra"), reg, "expected 4 responses"),
        ]
        for extra, registry, needle in negatives:
            rc, out, err = compare(cmake, g1, registry, inc, extra=extra)
            g.check(rc != 0, f"comparison must fail for {extra or registry.name}")
            g.check(needle in out + err, f"failure for {extra or registry.name} must say '{needle}': {out} {err}")

        # 4. masked hashes are checked against the header constants
        other = "c" * 64
        rc, out, err = compare(cmake, g1, reg, inc, model_ref=other)
        g.check(rc != 0 and "line 3 differs" in out + err, f"a model-ref hash unlike the header must fail: {out} {err}")
        rc, out, err = compare(cmake, g1, reg, inc, schema=other)
        g.check(rc != 0, "a schema hash unlike the header must fail")
        # a model-reference edit (header constant and served hash change together) changes no golden line
        inc2 = tmp / "include2"
        g.planted_header(inc2, model_ref=other)
        write_goldens(cmake, g4, reg, inc2, model_ref=other)
        n = g.changed_lines_dirs(g1, g4)
        g.check(n == 0, f"a model-reference edit changed {n} golden lines (expected 0)")
        rc, out, err = compare(cmake, g1, reg, inc2, model_ref=other)
        g.check(rc == 0, f"goldens must pass after a model-reference edit: {out} {err}")
    finally:
        g.rmtree(tmp)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--cmake", default="cmake")
    a = ap.parse_args()
    return g.main_wrapper(NAME, lambda: body(a.cmake))


if __name__ == "__main__":
    sys.exit(main())
