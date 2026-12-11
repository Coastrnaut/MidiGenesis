"""b56: planted offline-entry fixtures for verify_index_hashes.py --offline (synthetic bytes only).

  python -I -B make_fixtures.py OUT_DIR [good|all]

Builds OUT_DIR/rc1/offline/ with
  E90/          whole bundle.zip + bundle-manifest.json + bundle.zip.sha256, run folder E-90 (good)
  E91-r2/       split bundle (3 parts) + bundle.zip.parts.sha256 + bundle.zip.sha256, no bundle.zip (good)
  E92-r2/       as E91-r2, then one byte of part-01 flipped (all only)
  E93-r2/       as E91-r2, then listed part-02 deleted (all only)
  a folder whose name contains the blocked word, holding a parts list with wrong hashes: must be skipped,
  counted and never printed
The bundle layout follows tools/evidence/bundle.cpp (3190b5597): content/<rel>, environment/raw/<rel> for files under
recorded/, environment/environment.json, bundle-manifest.json (pretty, sorted keys) inside and beside the zip.
"""
import hashlib, json, os, sys, zipfile

PART_SIZE = 4096
BLOCKED_DIR = "hold" + "out-placeholder"


def sha(b):
    return hashlib.sha256(b).hexdigest()


def read_bytes(path):
    with open(path, "rb") as f:
        return f.read()


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def run_folder(entry, run):
    """Write a small run folder; return {rel: bytes} relative to the entry folder."""
    raw = json.dumps({"rows": list(range(50))}).encode()
    rec = b"".join(b'{"seq": %d, "ok": true}\n' % i for i in range(40))
    result = json.dumps({"outcome": "planted"}, indent=2).encode()
    files = {run + "/raw.json": raw, run + "/recorded/index.jsonl": rec, run + "/result.json": result,
             run + "/filler.bin": bytes((i * 7) % 251 for i in range(9000))}
    man = {"entry": run, "outcome": "planted", "raw_tables": {"raw.json": sha(raw)},
           "recorded_inputs": {"index": "recorded/index.jsonl", "index_sha256": sha(rec), "count": 40},
           "songs": {"folder": "out/experiments/" + run + "/songs", "index_sha256": "0" * 64, "count": 0}}
    files[run + "/manifest.json"] = (json.dumps(man, indent=2, sort_keys=True) + "\n").encode()
    files[run + "/runner-run.json"] = json.dumps({"files_sha256": {
        "manifest.json": sha(files[run + "/manifest.json"]), "result.json": sha(result)}}).encode()
    for rel, data in files.items():
        write(os.path.join(entry, rel), data)
    return files


def part_root(rows, part):
    lst = [{"path": r["path"], "size": r["size"], "sha256": r["sha256"]} for r in rows if r["part"] == part]
    return sha(json.dumps(lst, sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode())


def bundle(entry, files):
    entries = {}
    for rel, data in files.items():
        if rel.split("/")[-2:-1] == ["recorded"]:
            entries["environment/raw/" + rel] = data
        else:
            entries["content/" + rel] = data
    entries["environment/environment.json"] = json.dumps({"host": "fixture", "python": None}).encode()
    rows = [{"path": n, "part": n.split("/")[0], "size": len(d), "sha256": sha(d)} for n, d in sorted(entries.items())]
    man = {"schema": "midigenesis.r6.bundle_manifest.v1", "run_id": os.path.basename(entry), "files": rows,
           "content_root": part_root(rows, "content"), "environment_root": part_root(rows, "environment")}
    entries["bundle-manifest.json"] = (json.dumps(man, indent=2, sort_keys=True) + "\n").encode()
    zpath = os.path.join(entry, "bundle.zip")
    with zipfile.ZipFile(zpath, "w", zipfile.ZIP_STORED) as z:
        for n in sorted(entries):
            z.writestr(zipfile.ZipInfo(n, (2026, 12, 10, 0, 0, 0)), entries[n])
    write(os.path.join(entry, "bundle-manifest.json"), entries["bundle-manifest.json"])
    data = read_bytes(zpath)
    write(os.path.join(entry, "bundle.zip.sha256"),
          ("sha256 %s\nbytes %d\nmtime 2026-12-10 00:00:00 EST\nnot in git: planted fixture\n" % (sha(data), len(data))).encode())
    return zpath, data


def split(entry, zpath, data):
    lines = ["whole %s bundle.zip %d bytes" % (sha(data), len(data))]
    for i in range(0, len(data), PART_SIZE):
        name = "bundle.zip.part-%02d" % (i // PART_SIZE)
        chunk = data[i:i + PART_SIZE]
        write(os.path.join(entry, name), chunk)
        lines.append("part %s %s %d bytes" % (sha(chunk), name, len(chunk)))
    lines.append("rejoin: cat bundle.zip.part-* > bundle.zip  (parts in name order; check the whole sha256 above)")
    write(os.path.join(entry, "bundle.zip.parts.sha256"), ("\n".join(lines) + "\n").encode())
    os.remove(zpath)


def entry(base, name, run, split_it):
    e = os.path.join(base, name)
    files = run_folder(e, run)
    zpath, data = bundle(e, files)
    if split_it:
        split(e, zpath, data)
    return e


def build(out, which="all"):
    base = os.path.join(out, "rc1", "offline")
    entry(base, "E90", "E-90", False)
    entry(base, "E91-r2", "E-91", True)
    if which == "all":
        e = entry(base, "E92-r2", "E-92", True)
        p = os.path.join(e, "bundle.zip.part-01")
        b = bytearray(read_bytes(p))
        b[100] ^= 0xFF
        write(p, bytes(b))
        e = entry(base, "E93-r2", "E-93", True)
        os.remove(os.path.join(e, "bundle.zip.part-02"))
    ph = os.path.join(base, BLOCKED_DIR)
    write(os.path.join(ph, "bundle.zip.part-00"), b"placeholder")
    write(os.path.join(ph, "bundle.zip.parts.sha256"),
          ("whole %s bundle.zip 1 bytes\npart %s bundle.zip.part-00 1 bytes\n" % ("f" * 64, "e" * 64)).encode())


if __name__ == "__main__":
    build(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else "all")
