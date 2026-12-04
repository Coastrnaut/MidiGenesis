#!/usr/bin/env python3
"""Replay the historic source-register merge conflicts against the one-file-per-entry layout (RP-174 port).

For every merge that RP-167 found conflicting on the research sources.json or source-register.md (list:
docs/lab/eng-support/rp167-data.json), the merge base and both parents are rebuilt as synthetic trees and merged
with `git merge-tree --write-tree --merge-base=<base> <ours> <theirs>`:
  S0  legacy single sources.json, default merge (control: must reproduce the historic conflict)
  S3  register/ layout as written by scripts/source_register.py (one file per entry), default merge
  M0  source-register.md, default merge (control)
  M1  source-register.md with merge=union (the .gitattributes rule)
Every clean result is validated with scripts/source_register_check.py; findings already present in either parent do
not count as new. A clean S3 merge "hides a duplicate" when its merged register holds a duplicate source id, DOI or
arXiv id (counted independently of the validator) and the validator reports no new error for it.

Synthetic objects go to out/source-register-replay/objects (the repository is an alternate; its object store is not
written). No network. Usage:
  python -I scripts/source_register_replay.py [--data PATH] [--out REPORT.json] [--limit N]
Exit 0 when S3 has at most 7 conflicts and no clean merge hides a duplicate, 1 otherwise, 2 on input errors.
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
import source_register as sr  # noqa: E402
import source_register_check as val  # noqa: E402

ROOT = HERE.parent
PATHS = {"sources.json": ("docs/research/sources.json", "docs/lab/engineering/research/sources.json"),
         "source-register.md": ("docs/research/source-register.md", "docs/lab/engineering/research/source-register.md")}
OUT = ROOT / "out" / "source-register-replay"
ENV = dict(os.environ)
MAX_S3_CONFLICTS = 7


def git(*args, ok=(0,)):
    r = subprocess.run(["git", *args], capture_output=True, cwd=ROOT, env=ENV)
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
    raw = f"{kind} {len(body)}".encode() + b"\0" + body
    sha = hashlib.sha1(raw).hexdigest()
    p = Path(ENV["GIT_OBJECT_DIRECTORY"]) / sha[:2] / sha[2:]
    if not p.exists():
        p.parent.mkdir(parents=True, exist_ok=True)
        tmp = p.with_suffix(".tmp")
        tmp.write_bytes(zlib.compress(raw, 1))
        os.replace(tmp, p)
    return sha


def mktree(files):
    top, sub = {}, collections.defaultdict(dict)
    for p, b in files.items():
        if "/" in p:
            d, n = p.split("/", 1)
            sub[d][n] = b
        else:
            top[p] = b
    ents = [(p.encode(), b"100644", _write_obj("blob", b)) for p, b in top.items()]
    ents += [(d.encode(), b"40000", mktree(fs)) for d, fs in sub.items()]
    ents.sort(key=lambda e: e[0] + (b"/" if e[1] == b"40000" else b""))
    return _write_obj("tree", b"".join(m + b" " + n + b"\0" + bytes.fromhex(s) for n, m, s in ents))


def read_obj(sha):
    p = Path(ENV["GIT_OBJECT_DIRECTORY"]) / sha[:2] / sha[2:]
    if p.exists():
        raw = zlib.decompress(p.read_bytes())
        return raw[raw.index(b"\x00") + 1:]
    kind = git("cat-file", "-t", sha)[1].decode().strip()
    return git("cat-file", kind, sha)[1]


def read_tree(tree, prefix=""):
    out, body, i = {}, read_obj(tree), 0
    while i < len(body):
        sp = body.index(b" ", i)
        nul = body.index(b"\x00", sp)
        mode, name, sha = body[i:sp], body[sp + 1:nul].decode(), body[nul + 1:nul + 21].hex()
        i = nul + 21
        if mode == b"40000":
            out.update(read_tree(sha, prefix + name + "/"))
        else:
            out[prefix + name] = read_obj(sha)
    return out


def merge(base, ours, theirs):
    rc, out = git("--attr-source=" + base, "merge-tree", "--write-tree", "--name-only", "--no-messages",
                  f"--merge-base={base}", ours, theirs, ok=(0, 1))
    ls = out.decode().splitlines()
    return rc == 1, ls[0], sorted({x for x in ls[1:] if x.strip()})


ATTR = b"register/** text eol=lf\nsource-register.md text eol=lf merge=union\n"


def register_files(blob):
    """Historic sources.json -> register/ tree via the production converter. Historic duplicate ids (which the legacy
    file could hold) get a '~N' file name so they stay visible to the validator instead of being collapsed."""
    data = json.loads(blob.decode("utf-8"))
    seen, srcs, dups = collections.Counter(), [], {}
    for e in data.get("sources", []):
        sid = str(e.get("id"))
        seen[sid] += 1
        if seen[sid] == 1:
            srcs.append(e)
        else:
            dups[f"register/sources/{sid}~{seen[sid]}.json"] = sr.dump_bytes(e)
    files = {f"register/{k}": v for k, v in sr.to_files({**data, "sources": srcs}).items()}
    files.update(dups)
    return files


def strip_register(files):
    return {k[len("register/"):]: v for k, v in files.items() if k.startswith("register/")}


def findings(obj, kind):
    rep = val.Report()
    if kind == "dir":
        val.validate_register_files(obj, rep)
    else:
        val.validate_markdown_text(obj, rep)
    return collections.Counter((i["severity"], i["rule"], re.sub(r"\b(?:lines?) [\d, and]+", "", i["detail"]))
                               for i in rep.items)


def new_findings(merged, parents, kind):
    p = collections.Counter()
    for t in parents:
        p |= findings(t, kind)
    return findings(merged, kind) - p


def independent_duplicates(files):
    """Duplicate source ids, DOIs and arXiv ids in a register tree, counted without the validator's rule engine."""
    ids, dois, arx = collections.Counter(), collections.Counter(), collections.Counter()
    for p, b in files.items():
        if not p.startswith("sources/"):
            continue
        try:
            e = json.loads(b)
        except ValueError:
            continue
        ids[e.get("id")] += 1
        d = val.norm_doi(e.get("doi"))
        if d:
            dois[d] += 1
        a = val.arxiv_id(e)
        if a:
            arx[a] += 1
    return {"id": sorted(k for k, n in ids.items() if n > 1), "doi": sorted(k for k, n in dois.items() if n > 1),
            "arxiv": sorted(k for k, n in arx.items() if n > 1)}


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--data", type=Path, default=ROOT / "docs/lab/eng-support/rp167-data.json")
    ap.add_argument("--out", type=Path, default=OUT / "replay.json")
    ap.add_argument("--limit", type=int, default=0)
    a = ap.parse_args(argv)
    try:
        data = json.loads(a.data.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        print(f"ERROR io: {e}", file=sys.stderr)
        return 2
    (OUT / "objects").mkdir(parents=True, exist_ok=True)
    common = Path(git("rev-parse", "--git-common-dir")[1].decode().strip())
    common = common if common.is_absolute() else (ROOT / common).resolve()
    ENV["GIT_OBJECT_DIRECTORY"] = str(OUT / "objects")
    ENV["GIT_ALTERNATE_OBJECT_DIRECTORIES"] = str(common / "objects")

    todo = [m for m in data["conflicts"]["conflicted_merges"]
            if any(f.endswith(("research/sources.json", "research/source-register.md")) for f in m["files"])]
    if a.limit:
        todo = todo[:a.limit]
    rows = []
    for i, m in enumerate(todo, 1):
        full = git("rev-parse", m["commit"])[1].decode().strip()
        parents = git("rev-list", "--parents", "-n", "1", full)[1].decode().split()[1:]
        bases = git("merge-base", "--all", parents[0], parents[1])[1].decode().split()
        base = bases[0]
        row = {"commit": m["commit"], "bases": len(bases)}
        if any(f.endswith("research/sources.json") for f in m["files"]):
            b0, b1, b2, res = (blob_at(r, "sources.json") for r in (base, parents[0], parents[1], full))
            r = row["sources"] = {}
            if None in (b0, b1, b2):
                r["skipped"] = "file missing on a side"
            else:
                t = [mktree({"sources.json": b}) for b in (b0, b1, b2)]
                r["S0"] = {"conflict": merge(*t)[0]}
                trees = [register_files(b) for b in (b0, b1, b2)]
                for tr in trees:
                    tr[".gitattributes"] = ATTR
                conflicted, tree, paths = merge(*(mktree(tr) for tr in trees))
                s3 = r["S3"] = {"conflict": conflicted}
                if conflicted:
                    s3["paths"] = paths
                    s3["add_add"] = sum(1 for p in paths if p not in trees[0])
                else:
                    mf = strip_register(read_tree(tree))
                    nf = new_findings(mf, [strip_register(tr) for tr in trees[1:]], "dir")
                    s3["new_errors"] = sorted({f"{k} {d}" for (s, k, d) in nf if s == "ERROR"})
                    s3["new_warnings"] = sorted({f"{k} {d}" for (s, k, d) in nf if s == "WARNING"})
                    dup = independent_duplicates(mf)
                    par = [independent_duplicates(strip_register(tr)) for tr in trees[1:]]
                    s3["new_duplicates"] = {k: sorted(set(v) - set(par[0][k]) - set(par[1][k])) for k, v in dup.items()}
                    s3["hidden_duplicate"] = any(s3["new_duplicates"].values()) and not s3["new_errors"]
                    if res is not None:
                        want = {e["id"] for e in json.loads(res.decode("utf-8")).get("sources", [])}
                        got = {json.loads(b)["id"] for p, b in mf.items() if p.startswith("sources/")}
                        s3["ids_equal_resolution"] = got == want
                        s3["ids_extra"], s3["ids_missing"] = sorted(got - want)[:5], sorted(want - got)[:5]
        if any(f.endswith("research/source-register.md") for f in m["files"]):
            b0, b1, b2 = (blob_at(r, "source-register.md") for r in (base, parents[0], parents[1]))
            r = row["md"] = {}
            if None in (b0, b1, b2):
                r["skipped"] = "file missing on a side"
            else:
                for arm, attr in (("M0", None), ("M1", ATTR)):
                    def fn(b):
                        return {"source-register.md": b, **({".gitattributes": attr} if attr else {})}
                    conflicted, tree, _ = merge(*(mktree(fn(b)) for b in (b0, b1, b2)))
                    r[arm] = {"conflict": conflicted}
                    if arm == "M1" and not conflicted:
                        merged = read_tree(tree)["source-register.md"].decode("utf-8")
                        nf = new_findings(merged, [b1.decode("utf-8"), b2.decode("utf-8")], "md")
                        r[arm]["new_errors"] = sorted({f"{k} {d}" for (s, k, d) in nf if s == "ERROR"})
        rows.append(row)
        print(f"[{i}/{len(todo)}] {m['commit']}", file=sys.stderr)

    src = [r["sources"] for r in rows if "sources" in r and "skipped" not in r["sources"]]
    md = [r["md"] for r in rows if "md" in r and "skipped" not in r["md"]]
    clean3 = [x["S3"] for x in src if not x["S3"]["conflict"]]
    clean_m1 = [x["M1"] for x in md if not x["M1"]["conflict"]]
    summ = {
        "data_revision": data.get("revision"), "merges": len(rows), "multi_base": sum(r["bases"] > 1 for r in rows),
        "sources_replayed": len(src), "md_replayed": len(md),
        "S0_conflicts": sum(x["S0"]["conflict"] for x in src),
        "S3_conflicts": sum(x["S3"]["conflict"] for x in src),
        "S3_conflicts_all_add_add": all(x["S3"].get("add_add") for x in src if x["S3"]["conflict"]),
        "S3_clean": len(clean3),
        "S3_clean_with_new_errors": sum(bool(x["new_errors"]) for x in clean3),
        "S3_clean_with_new_warnings": sum(bool(x["new_warnings"]) for x in clean3),
        "S3_clean_with_new_duplicates": sum(any(x["new_duplicates"].values()) for x in clean3),
        "S3_hidden_duplicates": sum(x["hidden_duplicate"] for x in clean3),
        "S3_ids_equal_resolution": sum(bool(x.get("ids_equal_resolution")) for x in clean3),
        "S3_ids_differ_from_resolution": [r["commit"] for r in rows if "sources" in r and "S3" in r["sources"]
                                          and not r["sources"]["S3"]["conflict"]
                                          and r["sources"]["S3"].get("ids_equal_resolution") is False],
        "M0_conflicts": sum(x["M0"]["conflict"] for x in md),
        "M1_conflicts": sum(x["M1"]["conflict"] for x in md),
        "M1_clean_with_new_errors": sum(bool(x["new_errors"]) for x in clean_m1),
    }
    a.out.parent.mkdir(parents=True, exist_ok=True)
    a.out.write_text(json.dumps({"summary": summ, "rows": rows}, indent=1) + "\n", encoding="utf-8", newline="\n")
    print(json.dumps(summ, indent=1))
    ok = summ["S3_conflicts"] <= MAX_S3_CONFLICTS and summ["S3_hidden_duplicates"] == 0
    print(f"source register replay: S3 {summ['S3_conflicts']}/{len(src)} conflicts (limit {MAX_S3_CONFLICTS}), "
          f"{summ['S3_hidden_duplicates']} hidden duplicates, M1 {summ['M1_conflicts']}/{len(md)} conflicts: "
          f"{'OK' if ok else 'FAIL'}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
