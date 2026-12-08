"""research.r6_e13_loader_parity (MG-778, R6-046, User Story 2): E13's table counts equal the R6-220 loader's source
census, a dropped record is named (the falsifier), and the E13 code opens no file: every record comes from the loader."""
import ast
import importlib.util
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import e13_fixture as F  # noqa: E402

EP = F.EP
ANALYSIS_DIR = F.ORACLE  # MG-947 (B2): the pre-migration analysis from the oracle export
FILE_CALLS = {"open", "read_text", "read_bytes", "write_text", "write_bytes", "glob", "rglob", "iterdir", "listdir",
              "walk", "scandir", "load", "loads_file"}


def file_reads(source: str) -> list:
    """Calls that read the file system directly (json.load included), and any .autonomy text."""
    out = []
    for node in ast.walk(ast.parse(source)):
        if isinstance(node, ast.Call):
            f = node.func
            name = f.id if isinstance(f, ast.Name) else f.attr if isinstance(f, ast.Attribute) else None
            if name in FILE_CALLS and not (name == "load" and isinstance(f, ast.Attribute)
                                           and isinstance(f.value, ast.Name) and f.value.id == "corpus"):
                out.append(f"line {node.lineno}: {name}()")
        if isinstance(node, ast.Constant) and isinstance(node.value, str) and ".autonomy" in node.value:
            out.append(f"line {node.lineno}: names .autonomy")
    return out


def load_analysis():
    sys.path.insert(0, str(EP.REPO / "scripts" / "experiments"))
    spec = importlib.util.spec_from_file_location("e13_analysis", ANALYSIS_DIR / "analysis.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main(argv=None) -> int:
    a = EP.args(argv)
    c = EP.Checks("r6_e13_loader_parity")
    mod = load_analysis()
    import corpus

    with F.plant() as p:  # AC1: the registered run's parity block
        r, res = p.run(dev_bin=a.dev_bin)
        par = (res or {}).get("census_parity", {})
        c.expect(par.get("ok") is True and par.get("differences") == [], f"AC1 parity ok: {par} {r.stderr}")
        want = {sid: {k: [n, n] for k, n in sorted(kinds.items())} for sid, kinds in F.SOURCES.items()}
        c.expect(par.get("by_source") == want, f"AC1 per-source counts equal the census: {par.get('by_source')}")

        # AC2: a classification that drops one record is named and makes the outcome contrary
        cor = corpus.load(p.root)
        census = cor.census()
        records = list(cor.iter_records())
        full = mod.parity(mod.classify(records), census)
        c.expect(full["ok"], "the loader's own records are in parity")
        dropped = records[:]
        cap = next(i for i, x in enumerate(dropped) if x["kind"] == "call" and x["stop_reasons"] == ["max_tokens"])
        gone = dropped.pop(cap)
        broken = mod.parity(mod.classify(dropped), census)
        c.expect(not broken["ok"] and broken["differences"] == [
            {"source": gone["source"], "kind": "call", "table": F.SOURCES[gone["source"]]["call"] - 1,
             "census": F.SOURCES[gone["source"]]["call"]}], f"AC2 a dropped cap hit is named: {broken['differences']}")
        saved = mod.classify
        try:  # the analysis outcome on a drop: contrary
            mod.classify = lambda recs: saved([x for x in recs if x["id"] != gone["id"]])

            class Ctx:
                root, bin_dirs, out_dir = p.root, {}, p.tmp

                def check(self, *x):
                    pass

                def exclude(self, *x):
                    pass
            out = mod.analyze(Ctx())
            c.expect(out["outcome"] == "contrary" and "parity" in out["reason"], f"AC2 contrary: {out.get('reason')}")
        finally:
            mod.classify = saved

    # AC3: the E13 code reads no file itself; a planted read is detected
    found = {f.name: file_reads(f.read_text(encoding="utf-8")) for f in sorted(ANALYSIS_DIR.glob("*.py"))}
    c.expect(found and all(v == [] for v in found.values()), f"AC3 E13 code opens no file: {found}")
    c.expect("import corpus" in (ANALYSIS_DIR / "analysis.py").read_text(encoding="utf-8"),
             "AC3 E13 reads records through the R6-220 loader")
    planted = (ANALYSIS_DIR / "analysis.py").read_text(encoding="utf-8") + \
        "\n\ndef sneaky(p):\n    return open(p).read()\n\nX = '.autonomy/evidence/MG-286'\n"
    c.expect(len(file_reads(planted)) == 2, f"AC3 planted reads detected: {file_reads(planted)}")
    with tempfile.TemporaryDirectory() as td:
        root = Path(td)
        (root / "scripts/experiments/e13").mkdir(parents=True)
        (root / "scripts/experiments/e13/analysis.py").write_text(planted, encoding="utf-8")
        c.expect(corpus.single_reader_violations(root) == ["scripts/experiments/e13/analysis.py"],
                 "the loader's single-reader rule also flags the planted evidence path")
    c.expect(corpus.single_reader_violations(EP.REPO) == [], "repository: no scripts/experiments file names the evidence")
    return c.done()


if __name__ == "__main__":
    sys.exit(main())
