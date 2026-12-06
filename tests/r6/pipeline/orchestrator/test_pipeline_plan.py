"""MG-786 governance.r6_pipeline_plan: the committed registry lists every preregistered entry exactly once and equals
its regeneration; planted registries with a missing, duplicated, not-preregistered, cost-mismatched or arm-carrying
entry give `selfcheck_failed`; a stale entry sha256 gives `entry_hash_mismatch` (and that entry is never run); the
dry-run plan of the planted three-entry registry equals plan-golden.json, byte-identical across invocations and
registry orders; a cycle or bad JSON exits 5, a missing registry 3, a bad option 2."""
import copy
import json
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import pipeline_plant as PP  # noqa: E402

NAME = "r6_pipeline_plan"
GOLDEN = PP.HERE / "plan-golden.json"
sys.path.insert(0, str(PP.REPO / "scripts" / "experiments"))
import evidence  # noqa: E402


def repository(f):
    import subprocess
    r = subprocess.run([sys.executable, "-I", str(PP.EVIDENCE), "check"], capture_output=True, text=True, timeout=300)
    doc = json.loads(r.stdout) if r.returncode == 0 else {}
    if r.returncode != 0 or doc.get("outcome") != "complete" or doc.get("entries") != doc.get("preregistered"):
        f.append(f"repository registry check: exit {r.returncode} {r.stdout} {r.stderr}")
    want = evidence.dumps(evidence.generate(PP.REPO)).encode("utf-8")
    have = (PP.REPO / evidence.REGISTRY).read_bytes().replace(b"\r\n", b"\n")
    if want != have:
        f.append("committed evidence_registry.json differs from its regeneration (run `evidence.py registry --write`)")
    reg = json.loads(have)
    if any(k in e for e in reg["entries"] for k in ("arm", "arms")) or any(e["cost"] != "offline" for e in reg["entries"]):
        f.append("the repository registry carries an optional-extension arm or a non-offline entry")


def planted(f, bins):
    dev = PP.dev_bin(bins)
    with PP.Pipeline(["E81", "E82", "E83"], {"E83": ["E81", "E82"]}, bins=bins) as p:
        base = p.registry()

        def variant(name, mutate, outcome, word):
            reg = copy.deepcopy(base)
            mutate(reg)
            p.write_registry(reg, "variant.json")
            r = p.run("check", "--registry", str(p.root / "variant.json"))
            if r.returncode != 0 or not r.doc or r.doc.get("outcome") != outcome or word not in json.dumps(r.doc):
                f.append(f"{name}: expected {outcome} naming {word}: exit {r.returncode} {r.stdout} {r.stderr}")

        variant("missing", lambda g: g["entries"].pop(2), "selfcheck_failed", "E83")
        variant("duplicate", lambda g: g["entries"].append(copy.deepcopy(g["entries"][0])), "selfcheck_failed", "E81")
        variant("not preregistered", lambda g: g["entries"].append(dict(copy.deepcopy(g["entries"][0]), id="E99")),
                "selfcheck_failed", "E99")
        variant("cost mismatch", lambda g: g["entries"][0].update(cost="paid"), "selfcheck_failed", "E81")
        variant("paid arm", lambda g: g["entries"][1].update(arms=[{"id": "claude-live", "cost": "paid"}]),
                "selfcheck_failed", "E82")
        variant("stale hash", lambda g: g["entries"][1].update(entry_sha256="0" * 64), "entry_hash_mismatch", "E82")
        # a stale hash in a run: the entry is not run, the others are
        reg = copy.deepcopy(base)
        reg["entries"][1]["entry_sha256"] = "0" * 64
        p.write_registry(reg, "stale.json")
        r = p.run("run-all", "--registry", str(p.root / "stale.json"), "--dev-bin", dev, "--out", str(p.tmp / "stale"))
        st = {e["id"]: e["status"] for e in (r.doc or {}).get("entries", [])}
        if r.returncode != 0 or r.doc.get("outcome") != "entry_hash_mismatch" or st != {
                "E81": "ran", "E82": "entry_hash_mismatch", "E83": "blocked_by"} or (p.tmp / "stale" / "E-82").exists():
            f.append(f"stale hash run: exit {r.returncode} {st} {r.stderr}")
        # tool failures: exit codes 5, 3, 2
        for name, text, code in (("cycle", None, 5), ("bad json", "{not json", 5)):
            path = p.root / f"{name.replace(' ', '_')}.json"
            if text is None:
                reg = copy.deepcopy(base)
                reg["entries"][0]["depends_on"] = ["E83"]
                p.write_registry(reg, path.name)
            else:
                path.write_text(text, encoding="utf-8")
            r = p.run("run-all", "--dry-run", "--registry", str(path))
            if r.returncode != code:
                f.append(f"{name}: exit {r.returncode}, expected {code}: {r.stderr}")
        r = p.run("check", "--registry", str(p.root / "no-such.json"))
        if r.returncode != 3:
            f.append(f"missing registry: exit {r.returncode}, expected 3")
        r = p.run("run-all", "--no-such-option")
        if r.returncode != 2:
            f.append(f"bad option: exit {r.returncode}, expected 2")
        # dry-run plan: golden, byte-identical, independent of registry order
        a = p.run("run-all", "--dry-run")
        b = p.run("run-all", "--dry-run", cwd=str(p.root))
        reg = copy.deepcopy(base)
        reg["entries"].reverse()
        p.write_registry(reg, "reversed.json")
        c = p.run("run-all", "--dry-run", "--registry", str(p.root / "reversed.json"))
        if a.returncode != 0 or a.stdout != b.stdout or a.stdout != c.stdout:
            f.append("dry-run plans differ between invocations or registry orders")
        golden = GOLDEN.read_bytes().replace(b"\r\n", b"\n").decode("utf-8") if GOLDEN.is_file() else None
        if "--write-golden" in sys.argv:
            GOLDEN.write_bytes(a.stdout.encode("utf-8"))
        elif a.stdout != golden:
            f.append("dry-run plan differs from plan-golden.json")
        if a.doc and a.doc.get("order") != ["E81", "E82", "E83"]:
            f.append(f"plan order: {a.doc.get('order')}")


def main():
    bins = PP.bins_from_args()
    f = []
    repository(f)
    planted(f, bins)
    return PP.report(NAME, f, "registry check, planted defects, golden plan")


if __name__ == "__main__":
    sys.exit(main())
