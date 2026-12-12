"""Track A pinned file helper (standard library only). Run with `python3 -I` (Linux, Mac) or `py -3 -I` (Windows).

  ta_files.py binroot MANIFEST DIR         every `sha256 size path` line of MANIFEST against DIR; no extra file (I-W1)
  ta_files.py manifest DIR                 DIR/MANIFEST.sha256 checked; no missing and no extra file (H-3, H-4)
  ta_files.py eol LSFILES.txt              `git ls-files --eol` output: lines whose index and work-tree EOL differ
  ta_files.py pack BASE LIST OUT.tar       tar of the folders named in LIST (one path per line, relative to BASE)
  ta_files.py unpack TAR SHA256 DEST       check the tar's sha256, extract regular files, check the inner index
  ta_files.py index DEST                   check an unpacked folder against its inner index again (H-5, after a leg)
  ta_files.py songs A B [--smf SMF.py]     two songs folders: index.csv rows, every listed file, note-level check
  ta_files.py nowire DIR...                count wire*.jsonl files below each DIR (must be 0)
  ta_files.py call --out FILE [--params-file F] [--prompt TUNING PID] -- EXE ARG...
                                           run EXE with no shell; @PARAMS and @PROMPT in ARG are replaced; stdout bytes
                                           go to FILE, stderr to FILE.err, argv (prompt text hidden) and rc to FILE.run.json

Exit 0 ok, 1 a failed check, 2 usage or input. A file missing on either side is always a failure.
"""
import csv
import hashlib
import io
import json
import os
import subprocess
import sys
import tarfile

INDEX = "TRACKA-INDEX.sha256"
SONG_INDEX = ("file", "kind", "experiment", "arm", "unit", "seed", "model", "sha256", "command")  # run_experiment.py
SMF_SHA256 ="11a4395b6999052390a98563d2a970699e166e79aa138544814c9b96f104baf8"  # scripts/experiments/smf.py @ 3190b5597


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def files_below(top):  # relative POSIX paths of regular files; a link is refused
    out = []
    for d, dirs, names in os.walk(top):
        dirs.sort()
        for n in dirs + names:
            if os.path.islink(os.path.join(d, n)):
                sys.exit(f"error: link refused: {os.path.join(d, n)}")
        out += [os.path.relpath(os.path.join(d, n), top).replace(os.sep, "/") for n in sorted(names)]
    return out


def is_hash_line(line):
    head = line.split(None, 1)[0] if line.strip() else ""
    return len(head) == 64 and all(c in "0123456789abcdefABCDEF" for c in head)


def report(problems, ok_text):
    for p in problems:
        print("FAIL:", p)
    print(ok_text if not problems else f"{len(problems)} problem(s)")
    return 1 if problems else 0


def binroot(manifest, top):
    want = {}
    for line in open(manifest, encoding="utf-8"):
        if is_hash_line(line):  # a header or comment line is skipped
            digest, _size, path = line.strip().split(None, 2)
            want[path.replace("\\", "/")] = digest.lower()
    have = set(files_below(top))
    problems = [f"missing {p}" for p in sorted(set(want) - have)] + [f"extra {p}" for p in sorted(have - set(want))]
    problems += [f"sha256 {p}" for p in sorted(set(want) & have) if sha256(os.path.join(top, p)) != want[p]]
    return report(problems, f"ok: {len(want)} files, 0 extra, 0 missing")


def manifest(top):
    want = {}
    for line in open(os.path.join(top, "MANIFEST.sha256"), encoding="utf-8"):
        if is_hash_line(line):  # a header or comment line is skipped
            digest, path = line.strip().split(None, 1)
            want[path.lstrip("*").replace("\\", "/")] = digest.lower()  # sha256sum text or binary (*) marker
    have = set(files_below(top)) - {"MANIFEST.sha256"}
    problems = [f"missing {p}" for p in sorted(set(want) - have)] + [f"extra {p}" for p in sorted(have - set(want))]
    problems += [f"sha256 {p}" for p in sorted(set(want) & have) if sha256(os.path.join(top, p)) != want[p]]
    return report(problems, f"ok: {len(want)} files")


def eol(listing):
    bad = []
    for line in open(listing, encoding="utf-8"):
        cols = line.split()
        if len(cols) >= 2 and cols[0].startswith("i/") and cols[0][2:] != cols[1][2:]:
            bad.append(line.rstrip("\n"))
    return report(bad, "ok: index and work tree EOL equal for every file")


def pack(base, listing, out):
    folders = [x.strip().replace("\\", "/") for x in open(listing, encoding="utf-8") if x.strip()]
    # the names are checked before any folder is opened; a holdout name stops the pack with nothing walked
    bad = [f for f in folders if "holdout" in f.lower() or os.path.isabs(f) or ".." in f.split("/")
           or not os.path.isdir(os.path.join(base, f))]
    if bad:
        return report([f"refused folder {f}" for f in bad], "")
    paths = [f"{f}/{p}" for f in folders for p in files_below(os.path.join(base, f))]
    holdout = [p for p in paths if "holdout" in p.lower()]
    if holdout:
        return report([f"refused path {p}" for p in holdout], "")
    print(f"holdout paths: 0; folders {len(folders)}; files {len(paths)}")  # checked before anything is written
    lines = [f"{sha256(os.path.join(base, p))}  {os.path.getsize(os.path.join(base, p))}  {p}" for p in paths]
    index = ("\n".join(lines) + "\n").encode("utf-8")
    with tarfile.open(out, "w", format=tarfile.PAX_FORMAT) as t:
        for name, data in [(INDEX, index)] + [(p, None) for p in paths]:
            info = tarfile.TarInfo(name)
            info.size = len(data) if data is not None else os.path.getsize(os.path.join(base, name))
            info.mtime, info.mode = 0, 0o644
            src = io.BytesIO(data) if data is not None else open(os.path.join(base, name), "rb")
            t.addfile(info, src)
            src.close()
    print(f"tar sha256 {sha256(out)}  {out}")
    return 0


def unpack(tar, digest, dest):
    if sha256(tar) != digest.lower():
        return report(["tar sha256 differs"], "")
    if os.path.exists(dest) and os.listdir(dest):
        return report(["DEST is not empty"], "")
    with tarfile.open(tar) as t:
        for m in t.getmembers():
            parts = m.name.split("/")
            if not m.isfile() or m.name.startswith("/") or ".." in parts or ":" in m.name:
                return report([f"refused member {m.name}"], "")
            target = os.path.join(dest, *parts)
            os.makedirs(os.path.dirname(target), exist_ok=True)
            with t.extractfile(m) as src, open(target, "wb") as f:
                f.write(src.read())
    return check_index(dest)


def check_index(dest):
    want = {}
    for line in open(os.path.join(dest, INDEX), encoding="utf-8"):
        digest_, _size, path = line.rstrip("\n").split("  ", 2)
        want[path] = digest_
    have = set(files_below(dest)) - {INDEX}
    problems = [f"missing {p}" for p in sorted(set(want) - have)] + [f"extra {p}" for p in sorted(have - set(want))]
    problems += [f"sha256 {p}" for p in sorted(set(want) & have) if sha256(os.path.join(dest, p)) != want[p]]
    return report(problems, f"ok: {len(want)} files")


def read_index(folder):
    path = os.path.join(folder, "index.csv")
    if not os.path.isfile(path):
        return None
    with open(path, newline="", encoding="utf-8") as f:
        rows = csv.DictReader(f)
        if tuple(rows.fieldnames or ()) != SONG_INDEX:
            sys.exit(f"error: {path}: header is not {','.join(SONG_INDEX)}")
        return {r["file"]: r for r in rows}


def load_smf(path):
    if sha256(path) != SMF_SHA256:
        sys.exit("error: smf.py is not the 3190b5597 file")
    import importlib.util
    spec = importlib.util.spec_from_file_location("smf_3190b5597", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def songs(a, b, smf_path):
    ia, ib = read_index(a), read_index(b)
    if ia is None or ib is None:
        return report([f"index.csv missing in {a if ia is None else b}"], "")
    smf = load_smf(smf_path) if smf_path else None
    problems, notes_only = [], 0
    for name in sorted(set(ia) | set(ib)):
        if name not in ia or name not in ib:
            problems.append(f"row only on one side: {name}")
            continue
        for col in ("kind", "experiment", "arm", "unit", "seed", "model"):
            if ia[name][col] != ib[name][col]:
                problems.append(f"{name}: {col} {ia[name][col]!r} != {ib[name][col]!r}")
        if ia[name]["command"] != ib[name]["command"]:
            print(f"note: {name}: command column differs (reported, paths)")
        pa, pb = os.path.join(a, name), os.path.join(b, name)
        if not os.path.isfile(pa) or not os.path.isfile(pb):
            problems.append(f"file missing: {name}")
            continue
        sa, sb = sha256(pa), sha256(pb)
        if sa != ia[name]["sha256"] or sb != ib[name]["sha256"]:
            problems.append(f"{name}: a file differs from its own index row")
        if sa == sb:
            continue
        if smf is None or not name.lower().endswith(".mid"):
            problems.append(f"{name}: sha256 differs")
            continue
        x, y = smf.read(open(pa, "rb").read()), smf.read(open(pb, "rb").read())
        same = (x["format"], x["ppq"]) == (y["format"], y["ppq"]) and all(
            f(x) == f(y) for f in (smf.notes, smf.tempo_map, smf.metre_map))
        first = smf.first_difference(open(pa, "rb").read(), open(pb, "rb").read())
        if same:
            notes_only += 1
            print(f"finding: {name}: bytes differ, notes, tempo and metre equal; first event difference {first}")
        else:
            problems.append(f"{name}: notes, tempo or metre differ; first event difference {first}")
    print(f"rows {len(set(ia) | set(ib))}; byte-different with equal notes: {notes_only}")
    return report(problems, "ok")


def nowire(dirs):
    found = [os.path.join(d, p) for d in dirs if os.path.isdir(d) for p in files_below(d)
             if os.path.basename(p).startswith("wire") and p.endswith(".jsonl")]
    return report([f"wire log {p}" for p in found], "ok: 0 wire logs")


def call(argv):
    out, params, prompt, pid = None, None, None, None
    while argv and argv[0] != "--":
        if argv[0] == "--out":
            out, argv = argv[1], argv[2:]
        elif argv[0] == "--params-file":
            params, argv = open(argv[1], encoding="utf-8").read().strip(), argv[2:]
        elif argv[0] == "--prompt":
            pid = argv[2]
            doc = json.load(open(argv[1], encoding="utf-8"))
            prompt = next(p["text"] for p in doc["prompts"] if p["id"] == pid)
            argv = argv[3:]
        else:
            return 2
    cmd = [params if a == "@PARAMS" else prompt if a == "@PROMPT" else a for a in argv[1:]]
    if out is None or not cmd or None in cmd:
        return 2
    proc = subprocess.run(cmd, capture_output=True, stdin=subprocess.DEVNULL)
    open(out, "wb").write(proc.stdout)
    open(out + ".err", "wb").write(proc.stderr)
    shown = [f"<prompt {pid}>" if a == "@PROMPT" else a for a in argv[1:]]
    json.dump({"argv": shown, "rc": proc.returncode}, open(out + ".run.json", "w", encoding="utf-8"), indent=1)
    return proc.returncode


def main(argv):
    cmd, args = (argv[0], argv[1:]) if argv else ("", [])
    if cmd == "binroot" and len(args) == 2:
        return binroot(*args)
    if cmd == "manifest" and len(args) == 1:
        return manifest(*args)
    if cmd == "eol" and len(args) == 1:
        return eol(*args)
    if cmd == "pack" and len(args) == 3:
        return pack(*args)
    if cmd == "unpack" and len(args) == 3:
        return unpack(*args)
    if cmd == "index" and len(args) == 1:
        return check_index(*args)
    if cmd == "songs" and len(args) in (2, 4):
        return songs(args[0], args[1], args[3] if len(args) == 4 and args[2] == "--smf" else None)
    if cmd == "nowire" and args:
        return nowire(args)
    if cmd == "call":
        return call(args)
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
