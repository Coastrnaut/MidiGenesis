"""MG-908 oracle: the Python side of the mg_evidence registry, selfcheck and transcript equivalence tests.

    python -I oracle.py registry check|order|reuse-key|write --root R [--registry F] [--entry Exx]
        prints what `mg_evidence registry ...` prints (pretty JSON on stdout, or "error: <message>" on stderr) and
        exits with the same code, computed by scripts/experiments/evidence.py itself.
    python -I oracle.py selfcheck-cases --exe MG_EVIDENCE --observer MG_REPO_CHECK --midigenesis X --studio-core Y --report F
        the MG-790 planted root, its clean run and the eight planted defects, each checked by `evidence.py selfcheck`
        and by `mg_evidence selfcheck` on separate copies; writes a JSON report of both documents per case.
"""
import json
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(REPO / "scripts" / "experiments"))
sys.path.insert(0, str(REPO / "tests" / "r6" / "pipeline" / "selfcheck"))
sys.path.insert(0, str(REPO / "tests" / "r6" / "runner"))
import oracle_evidence  # noqa: E402  (MG-964: the pre-MG-964 evidence.py; the repository's forwards to mg_evidence)
EV = oracle_evidence.load()


def option(args, name, default=None):
    return args[args.index(name) + 1] if name in args else default


def registry(args):
    verb = args[0]
    root = Path(option(args, "--root", ".")).resolve()
    path = Path(option(args, "--registry")).resolve() if option(args, "--registry") else root / EV.REGISTRY
    try:
        if verb == "write":
            text = EV.dumps(EV.generate(root))
            path.write_bytes(text.encode("utf-8"))
            doc = {"written": path.relative_to(root).as_posix() if path.is_relative_to(root) else path.as_posix(),
                   "sha256": EV.sha256(text.encode("utf-8")), "entries": len(json.loads(text)["entries"])}
        else:
            reg = EV.load_registry(path)
            if verb == "check":
                doc = EV.check(root, reg)
            elif verb == "order":
                doc = {"order": EV.order(reg)}
            else:
                only = option(args, "--entry")
                if only:
                    only = only.upper().replace("E-", "E")
                    if only not in {e["id"] for e in reg["entries"]}:
                        raise EV.Fail(EV.EXIT_USAGE, f"--entry {option(args, '--entry')}: not a registered entry")
                entries = []
                for e in reg["entries"]:
                    if only and e["id"] != only:
                        continue
                    key, why = EV.current_key(root, e["entry_sha256"])
                    ok, detail = EV.reuse_check(root, e["id"], key)
                    entries.append({"id": e["id"], "key": key, "why": why, "reusable": ok, "detail": detail})
                doc = {"entries": entries}
    except EV.Fail as f:
        sys.stderr.write(f"error: {f}\n")
        return f.code
    sys.stdout.buffer.write(EV.dumps(doc).encode("utf-8"))
    return 0


def normalized(doc):
    """The document with the outbound probe's failure detail and violation count reduced: the Python poller and the
    repository observer word and count endpoints differently (MG-908 FR-006); everything else must be equal."""
    if not isinstance(doc, dict):
        return doc
    doc = json.loads(json.dumps(doc))
    for c in doc.get("checks", []):
        if c.get("check") == "outbound_probe" and c.get("status") == "fail":
            c["detail"] = c["detail"].split(":", 1)[0]
            # the two samplers see a different number of the child's sockets; at least one violation either way
            c["observed"]["violations"] = min(1, c["observed"].get("violations", 0))
    return doc


def selfcheck_cases(args):
    import selfcheck_common as SC
    PP = SC.PP
    exe, observer, report = option(args, "--exe"), option(args, "--observer"), Path(option(args, "--report"))
    bins = {"midigenesis": option(args, "--midigenesis"), "midigenesis_studio_core": option(args, "--studio-core")}
    ledger = Path(bins["midigenesis"]).resolve().parent / ("mg_ledger.exe" if sys.platform == "win32" else "mg_ledger")
    rows = []
    with SC.planted(bins) as p:
        clean, r = SC.clean_run(p)
        if r.returncode or (r.doc or {}).get("selfcheck") != "pass":
            report.write_text(json.dumps({"error": f"clean run: exit {r.returncode} {r.stderr[-300:]}"}), encoding="utf-8")
            return 1
        experiments = p.root / "docs/lab/round6/experiments-r6.md"
        fixtures = p.root / "tests/fixtures/r6/manifest.json"
        swapped = p.tmp / "swapped"
        shutil.copytree(SC.bin_root(p), swapped)
        shutil.copyfile(ledger, swapped / "release" / PP.P.exe_name("midigenesis_studio_core"))

        def edit_json(path, change):
            doc = json.loads(path.read_text(encoding="utf-8"))
            change(doc)
            path.write_text(json.dumps(doc, indent=2), encoding="utf-8")

        def exclusion(run):
            log = run / "E-81" / "attempts.jsonl"
            n = len([ln for ln in log.read_text(encoding="utf-8").splitlines() if ln.strip()])
            with open(log, "a", encoding="utf-8") as fh:
                fh.write(json.dumps({"seq": n + 1, "kind": "exclusion", "reason": "planted"}) + "\n")
        none = lambda run: None  # noqa: E731
        cases = [("clean run", None, {}, none),
                 ("changed entry", "entry_hashes", {"root": (experiments, b"## E81", b"## E81 ")}, none),
                 ("changed fixture", "fixture_manifest", {"root": (fixtures, b'"set_sha256": "', b'"set_sha256": "0')}, none),
                 ("swapped binary", "evidence_build", {"bins_root": str(swapped)}, none),
                 ("result without MDE", "results_complete", {},
                  # MG-3478: a contrast result (census, check and by_construction results need no MDE in mg_evidence)
                  lambda run: edit_json(run / "E-81/result.json",
                                        lambda d: (d.update(weight="contrast"), d["primary"].pop("mde")))),
                 ("missing outcome", "results_complete", {},
                  lambda run: edit_json(run / "E-82/result.json", lambda d: d.pop("outcome"))),
                 ("unlisted exclusion", "attempt_logs", {}, exclusion),
                 ("stray output file", "outputs_declared", {},
                  lambda run: (run / "notes.txt").write_text("stray\n", encoding="utf-8")),
                 ("outbound attempt", "outbound_probe", {"probe": True}, none)]
        for k, (name, expected, opts, plant) in enumerate(cases):
            saved = None
            if "root" in opts:
                path, old, new = opts["root"]
                saved = path.read_bytes()
                path.write_bytes(saved.replace(old, new, 1))
            docs = {}
            try:
                for side in ("py", "cpp"):
                    run = p.tmp / f"d{k}{side}" / "run"
                    shutil.copytree(clean, run)
                    plant(run)
                    probe = SC.outbound_cmd(p) if opts.get("probe") else None
                    common = ["selfcheck", str(run), "--phase", "all", "--bin-root", opts.get("bins_root") or SC.bin_root(p)]
                    if side == "py":
                        res = SC.selfcheck(p, run, "all", *(["--test-probe-cmd", probe] if probe else []),
                                           bins_root=opts.get("bins_root"))
                        docs[side] = {"exit": res.returncode, "doc": res.doc}
                    else:
                        cmd = [exe, *common, "--root", str(p.root), "--observer", observer] + \
                            (["--probe-cmd", probe] if probe else [])
                        res = subprocess.run(cmd, capture_output=True, text=True, timeout=900, cwd=str(p.tmp))
                        try:
                            doc = json.loads(res.stdout)
                        except ValueError:
                            doc = None
                        probe_rec = json.loads((run / "selfcheck-probe.json").read_text(encoding="utf-8")) \
                            if (run / "selfcheck-probe.json").is_file() else None
                        docs[side] = {"exit": res.returncode, "doc": doc, "stderr": res.stderr[-300:], "probe": probe_rec}
            finally:
                if saved is not None:
                    opts["root"][0].write_bytes(saved)
            for side in docs.values():
                side["failed"] = sorted(c["check"] for c in (side["doc"] or {}).get("checks", []) if c["status"] == "fail")
                side["norm"] = json.dumps(normalized(side["doc"]), sort_keys=True)
            rows.append({"case": name, "expected": expected, **docs})
    report.write_text(json.dumps({"rows": rows}, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    return 0


def main(argv):
    if argv[:1] == ["registry"]:
        return registry(argv[1:])
    if argv[:1] == ["selfcheck-cases"]:
        return selfcheck_cases(argv[1:])
    sys.stderr.write("usage: oracle.py registry ...|selfcheck-cases ...\n")
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
