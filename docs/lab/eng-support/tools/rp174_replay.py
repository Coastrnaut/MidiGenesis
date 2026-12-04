"""RP-174 replay: would the historic source-register merge conflicts survive the proposed layout?

For every merge that RP-167 found conflicting on the research sources.json (117) or source-register.md (91)
(list: docs/lab/eng-support/rp167-data.json, revision fc24fa1b3e), rebuild single-file trees for the merge base and
both parents and replay them with `git merge-tree --write-tree --merge-base=<base> <ours> <theirs>`:

  sources.json arms
    S0 legacy pretty JSON, default merge                (control: must reproduce the RP-167 conflict)
    S1 sources.jsonl + merge=union                      (proposed)
    S2 sources.jsonl, default merge                     (JSON Lines without the union driver)
    S3 one file per entry (sources/<id>.json ...), default merge
  source-register.md arms
    M0 default merge (control)                          M1 merge=union (proposed)

Attributes come from a .gitattributes inside each synthetic tree (`git --attr-source=<base tree>`). Synthetic
objects go to out/eng-support/rp174/objects (GIT_OBJECT_DIRECTORY with the repository as alternate), so the repository
object store is untouched. Every clean merged result is checked with rp174_validate.py; findings already present in
either parent are not counted as new. No network. Writes out/eng-support/rp174/replay.json (gitignored).

Usage: python -I docs/lab/eng-support/tools/rp174_replay.py [--data docs/lab/eng-support/rp167-data.json] [--limit N]
"""
import argparse
import collections
import hashlib
import json
import os
import re
import subprocess
import sys
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import rp174_layout as layout  # noqa: E402
import rp174_validate as val  # noqa: E402

PATHS = {"sources.json": ("docs/research/sources.json", "docs/lab/engineering/research/sources.json"),
         "source-register.md": ("docs/research/source-register.md", "docs/lab/engineering/research/source-register.md")}
ROOT = Path(subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True, cwd=HERE).stdout.strip())
OUT = ROOT / "out" / "eng-support" / "rp174"
ENV = dict(os.environ)


def git(*args, inp=None, ok=(0,)):
    r = subprocess.run(["git", *args], input=inp, capture_output=True, cwd=ROOT, env=ENV)
    if r.returncode not in ok:
        raise RuntimeError(f"git {' '.join(args[:3])}: rc {r.returncode}: {r.stderr.decode('utf-8', 'replace')[:300]}")
    return r.returncode, r.stdout


def blob_at(rev, key):
    for p in PATHS[key]:
        rc, out = git("cat-file", "-p", f"{rev}:{p}", ok=(0, 128))
        if rc == 0:
            return out
    return None


def _write_obj(kind, body):
    """Write a loose object straight into the scratch object directory (fast path; same bytes git would write)."""
    raw = f"{kind} {len(body)}".encode() + b"\0" + body
    sha = hashlib.sha1(raw).hexdigest()
    p = Path(ENV["GIT_OBJECT_DIRECTORY"]) / sha[:2] / sha[2:]
    if not p.exists():
        p.parent.mkdir(parents=True, exist_ok=True)
        tmp = p.with_suffix(".tmp")
        tmp.write_bytes(zlib.compress(raw, 1))
        os.replace(tmp, p)
    return sha


def hobj(data):
    return _write_obj("blob", data)


def mktree(files):
    """files: {path: bytes}; nested paths supported (dir/name). Entries sorted the way git sorts tree entries."""
    top, sub = {}, collections.defaultdict(dict)
    for p, b in files.items():
        if "/" in p:
            d, n = p.split("/", 1)
            sub[d][n] = b
        else:
            top[p] = b
    ents = [(p.encode(), b"100644", hobj(b)) for p, b in top.items()]
    ents += [(d.encode(), b"40000", mktree(fs)) for d, fs in sub.items()]
    ents.sort(key=lambda e: e[0] + (b"/" if e[1] == b"40000" else b""))
    body = b"".join(mode + b" " + name + b"\0" + bytes.fromhex(sha) for name, mode, sha in ents)
    return _write_obj("tree", body)


def merge(base, ours, theirs):
    rc, out = git("--attr-source=" + base, "merge-tree", "--write-tree", "--name-only", "--no-messages",
                  f"--merge-base={base}", ours, theirs, ok=(0, 1))
    lines = out.decode().splitlines()
    return rc == 1, lines[0], sorted(set(x for x in lines[1:] if x.strip()))


def read_obj(sha):
    """Read an object from the scratch store (merge-tree writes its results there); fall back to git."""
    p = Path(ENV["GIT_OBJECT_DIRECTORY"]) / sha[:2] / sha[2:]
    if p.exists():
        raw = zlib.decompress(p.read_bytes())
        return raw[raw.index(b"\x00") + 1:]
    return _git_raw(sha)


def _git_raw(sha):
    kind = git("cat-file", "-t", sha)[1].decode().strip()
    return git("cat-file", kind, sha)[1]


def read_tree_files(tree, prefix=""):
    out = {}
    body = read_obj(tree)
    i = 0
    while i < len(body):
        sp = body.index(b" ", i)
        nul = body.index(b"\x00", sp)
        mode, name = body[i:sp], body[sp + 1:nul].decode()
        sha = body[nul + 1:nul + 21].hex()
        i = nul + 21
        if mode == b"40000":
            out.update(read_tree_files(sha, prefix + name + "/"))
        else:
            out[prefix + name] = read_obj(sha)
    return out


# ---- layouts
ATTR_UNION = {"sources.jsonl": b"sources.jsonl merge=union\n", "md": b"source-register.md merge=union\n"}


def legacy_files(b):
    return {"sources.json": b}


def jsonl_files(b, union):
    t = layout.dumps_jsonl(json.loads(b.decode("utf-8"))).encode("utf-8")
    f = {"sources.jsonl": t}
    if union:
        f[".gitattributes"] = ATTR_UNION["sources.jsonl"]
    return f


def perfile_files(b):
    d = json.loads(b.decode("utf-8"))
    f, seen = {}, collections.Counter()
    head = {k: v for k, v in d.items() if k not in layout.SPECIAL}
    f["header.json"] = (json.dumps(head, ensure_ascii=False, indent=2) + "\n").encode()
    for e in d.get("sources", []):
        sid = str(e.get("id"))
        seen[sid] += 1
        name = sid if seen[sid] == 1 else f"{sid}~{seen[sid]}"
        f[f"sources/{name}.json"] = (json.dumps(e, ensure_ascii=False, indent=2) + "\n").encode()
    for fid, v in (d.get("feature_map") or {}).items():
        f[f"feature-map/{fid}.json"] = (json.dumps(v, ensure_ascii=False, indent=2) + "\n").encode()
    if d.get("excluded"):
        f["excluded.json"] = (json.dumps(d["excluded"], ensure_ascii=False, indent=2) + "\n").encode()
    return f


def perfile_to_jsonl(files):
    head = json.loads(files.get("header.json", b"{}"))
    srcs = [json.loads(b) for p, b in sorted(files.items(), key=lambda kv: _idkey(kv[0])) if p.startswith("sources/")]
    fmap = {p[len("feature-map/"):-5]: json.loads(b) for p, b in sorted(files.items()) if p.startswith("feature-map/")}
    exc = json.loads(files["excluded.json"]) if "excluded.json" in files else []
    return layout.dumps_jsonl({**head, "sources": srcs, "feature_map": fmap, "excluded": exc})


def _idkey(p):
    m = re.search(r"S(\d+)", p)
    return (int(m.group(1)) if m else 0, p)


def findings(text, kind):
    """kind: reg (single-file text), dir ({path: bytes}), md."""
    rep = val.Report()
    if kind == "dir":
        val.validate_register_files(text, rep)
    else:
        (val.validate_register_text if kind == "reg" else val.validate_markdown_text)(text, rep)
    # line numbers differ between versions: compare findings without them
    return collections.Counter((i["severity"], i["rule"], re.sub(r"\b(?:lines?|line) [\d, and]+", "", i["detail"])) for i in rep.items)


def new_findings(merged, parents, kind):
    m = findings(merged, kind)
    p = collections.Counter()
    for t in parents:
        p |= findings(t, kind)
    return m - p


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", default=str(ROOT / "docs/lab/eng-support/rp167-data.json"))
    ap.add_argument("--limit", type=int, default=0)
    a = ap.parse_args()
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "objects").mkdir(exist_ok=True)
    common = Path(git("rev-parse", "--git-common-dir")[1].decode().strip())
    if not common.is_absolute():
        common = (ROOT / common).resolve()
    ENV["GIT_OBJECT_DIRECTORY"] = str(OUT / "objects")
    ENV["GIT_ALTERNATE_OBJECT_DIRECTORIES"] = str(common / "objects")

    data = json.load(open(a.data, encoding="utf-8"))
    merges = data["conflicts"]["conflicted_merges"]
    rows = []
    todo = [m for m in merges if any(f.endswith("research/sources.json") or f.endswith("research/source-register.md") for f in m["files"])]
    if a.limit:
        todo = todo[:a.limit]
    for i, m in enumerate(todo, 1):
        full = git("rev-parse", m["commit"])[1].decode().strip()
        parents = git("rev-list", "--parents", "-n", "1", full)[1].decode().split()[1:]
        bases = git("merge-base", "--all", parents[0], parents[1])[1].decode().split()
        row = {"commit": m["commit"], "bases": len(bases), "rp167_files": [f for f in m["files"] if "research/source" in f]}
        base = bases[0]
        if any(f.endswith("sources.json") for f in m["files"]):
            b0, b1, b2, res = (blob_at(r, "sources.json") for r in (base, parents[0], parents[1], full))
            r = row["sources"] = {}
            if None in (b0, b1, b2):
                r["skipped"] = "file missing on a side"
            else:
                arms = {"S0": legacy_files, "S1": lambda b: jsonl_files(b, True), "S2": lambda b: jsonl_files(b, False), "S3": perfile_files}
                for arm, fn in arms.items():
                    t0, t1, t2 = (mktree(fn(b)) for b in (b0, b1, b2))
                    conflicted, tree, paths = merge(t0, t1, t2)
                    r[arm] = {"conflict": conflicted, "paths": len(paths)}
                    if arm == "S3" and conflicted:
                        base_files = set(fn(b0))
                        r[arm]["add_add"] = sum(1 for p in paths if p not in base_files)
                        r[arm]["examples"] = paths[:3]
                    if not conflicted and arm in ("S1", "S3"):
                        mf = read_tree_files(tree)
                        if arm == "S1":
                            merged = mf["sources.jsonl"].decode("utf-8")
                            nf = new_findings(merged, [layout.dumps_jsonl(json.loads(b.decode("utf-8"))) for b in (b1, b2)], "reg")
                        else:
                            mf.pop(".gitattributes", None)
                            merged = perfile_to_jsonl(mf)
                            nf = new_findings(mf, [fn(b) for b in (b1, b2)], "dir")
                        r[arm]["new_findings"] = sorted({f"{s} {k}" for (s, k, _) in nf.elements()})
                        r[arm]["new_errors"] = sum(c for (s, _, _), c in nf.items() if s == "ERROR")
                        r[arm]["new_warnings"] = sum(c for (s, _, _), c in nf.items() if s == "WARNING")
                        if res is not None:
                            want = {e["id"] for e in json.loads(res.decode("utf-8")).get("sources", [])}
                            got_ids = [rr["id"] for rr in layout.loads_jsonl(merged)["sources"]]
                            got = set(got_ids)
                            r[arm]["ids_equal_resolution"] = got == want
                            r[arm]["ids_extra"] = sorted(got - want)[:5]
                            r[arm]["ids_missing"] = sorted(want - got)[:5]
                            r[arm]["dup_ids"] = len(got_ids) - len(got)
        if any(f.endswith("source-register.md") for f in m["files"]):
            b0, b1, b2, res = (blob_at(r, "source-register.md") for r in (base, parents[0], parents[1], full))
            r = row["md"] = {}
            if None in (b0, b1, b2):
                r["skipped"] = "file missing on a side"
            else:
                for arm, attr in (("M0", None), ("M1", ATTR_UNION["md"])):
                    def fn(b):
                        f = {"source-register.md": b}
                        if attr:
                            f[".gitattributes"] = attr
                        return f
                    t0, t1, t2 = (mktree(fn(b)) for b in (b0, b1, b2))
                    conflicted, tree, paths = merge(t0, t1, t2)
                    r[arm] = {"conflict": conflicted}
                    if not conflicted and arm == "M1":
                        merged = read_tree_files(tree)["source-register.md"].decode("utf-8")
                        nf = new_findings(merged, [b1.decode("utf-8"), b2.decode("utf-8")], "md")
                        r[arm]["new_errors"] = sum(c for (s, _, _), c in nf.items() if s == "ERROR")
                        r[arm]["new_findings"] = sorted({f"{s} {k}" for (s, k, _) in nf.elements()})
                        r[arm]["crlf_mixed"] = (b"\r\n" in b1) != (b"\r\n" in b2)
        rows.append(row)
        print(f"[{i}/{len(todo)}] {m['commit']}", file=sys.stderr)

    def tally(key, arm, field="conflict"):
        xs = [r[key][arm] for r in rows if key in r and arm in r[key]]
        return sum(1 for x in xs if x.get(field)), len(xs)

    summ = {"revision": data.get("revision"), "merges": len(rows),
            "multi_base": sum(1 for r in rows if r["bases"] > 1),
            "sources_skipped": sum(1 for r in rows if "sources" in r and "skipped" in r["sources"]),
            "md_skipped": sum(1 for r in rows if "md" in r and "skipped" in r["md"])}
    for arm in ("S0", "S1", "S2", "S3"):
        c, n = tally("sources", arm)
        summ[f"sources_{arm}_conflict"] = [c, n]
    for arm in ("S1", "S3"):
        xs = [r["sources"][arm] for r in rows if "sources" in r and arm in r["sources"] and not r["sources"][arm]["conflict"]]
        summ[f"sources_{arm}_clean"] = len(xs)
        summ[f"sources_{arm}_clean_with_new_errors"] = sum(1 for x in xs if x.get("new_errors"))
        summ[f"sources_{arm}_clean_with_new_warnings_only"] = sum(1 for x in xs if not x.get("new_errors") and x.get("new_warnings"))
        summ[f"sources_{arm}_clean_with_dup_ids"] = sum(1 for x in xs if x.get("dup_ids"))
        summ[f"sources_{arm}_ids_equal_resolution"] = sum(1 for x in xs if x.get("ids_equal_resolution"))
        summ[f"sources_{arm}_rules"] = dict(collections.Counter(f for x in xs for f in x.get("new_findings", [])))
    c, n = tally("sources", "S3", "add_add")
    summ["sources_S3_conflict_with_add_add"] = [c, n]
    for arm in ("M0", "M1"):
        c, n = tally("md", arm)
        summ[f"md_{arm}_conflict"] = [c, n]
    xs = [r["md"]["M1"] for r in rows if "md" in r and "M1" in r["md"] and not r["md"]["M1"]["conflict"]]
    summ["md_M1_clean"] = len(xs)
    summ["md_M1_clean_with_new_errors"] = sum(1 for x in xs if x.get("new_errors"))
    summ["md_M1_rules"] = dict(collections.Counter(f for x in xs for f in x.get("new_findings", [])))
    summ["md_M1_crlf_mixed"] = sum(1 for x in xs if x.get("crlf_mixed"))
    json.dump({"summary": summ, "rows": rows}, open(OUT / "replay.json", "w", encoding="utf-8"), indent=1)
    print(json.dumps(summ, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
