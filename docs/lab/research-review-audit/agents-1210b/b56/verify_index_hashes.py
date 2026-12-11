"""b56: re-hash paid-run song files against their own indexes (T6 C13 / XC-10).

Hash-only and read-only. Reads index.csv (columns path, sha256, plan_path, plan_sha256
only) and SHA256SUMS-style files ("<hex> *<path>"); never opens result files or song
content beyond hashing. Any path containing "holdout" is skipped and never walked.

Run below normal priority, at most 4 hash workers (children inherit the priority):
  cmd //c "start /belownormal /wait /b python -I -B verify_index_hashes.py C:/GIT/MidiGenesis-out [line ...]"
A line is a folder relative to the out root; every index under it is checked.
Output: one TSV row per index, then one row per fault. Exit 0 if no fault, 1 otherwise.

Offline entry folders (b56 extension; run only after the quiet window):
  python -I -B verify_index_hashes.py C:/GIT/MidiGenesis-out --offline [line ...]   (default line rc1/offline)
With --offline every folder under a line is also checked for, as mg_evidence (3190b5597) and the lead write them:
  - bundle.zip.parts.sha256 ("whole <hex> bundle.zip <n> bytes", "part <hex> <name> <n> bytes"): each part's size and
    sha256, no unlisted part on disk, then the whole sha256 and size of the parts streamed in name order (the joined
    file is never written);
  - bundle.zip.sha256 ("sha256 <hex>", "bytes <n>"): against bundle.zip on disk, else against the streamed parts;
  - bundle.zip (whole or rejoined in memory as a seekable stream): bundle-manifest.json inside equals the copy beside
    it, schema midigenesis.r6.bundle_manifest.v1, every listed entry present with its size and sha256 (zip CRC
    checked), no unlisted entry, content_root and environment_root recomputed (tools/evidence/bundle.cpp partRoot);
  - run manifest.json (tools/evidence/run.cpp, run_render.cpp): raw_tables files, recorded_inputs.index and its
    index_sha256, songs.index_sha256 when its folder resolves under the entry or the out root (else an info row);
    runner-run.json files_sha256.
Zip entries are hashed only, never parsed. Any name containing "holdout" (folder, file, part or zip entry) is skipped,
never opened and never printed; the run prints only their count (row "skipped_blocked").
"""
import csv, hashlib, io, json, os, re, sys, zipfile
from collections import OrderedDict
from concurrent.futures import ProcessPoolExecutor

LINES = ["rp031/stage1", "rp031/stage2", "rc1-supp/songs", "rc1-supp/runner",
         "midi/M0", "midi/M1"] + [f"midi/M1c-{i}" for i in range(1, 11)] + [
         "midi/M2", "midi/M3", "midi/M4", "midi/M5a", "midi/M6a", "midi/T1-s2",
         "midi/T1-s3", "midi/T1b-L1", "midi/T2", "midi/briefs", "midi/runner"]
SUMS_NAMES = ("SHA256SUMS",)


def blocked(p):
    return "holdout" in p.lower()


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def walk(top, skipped=None):
    """Files under top; holdout-named folders are pruned before descending and counted in skipped[0]."""
    for root, dirs, files in os.walk(top):
        keep = [d for d in dirs if not blocked(d)]
        if skipped is not None:
            skipped[0] += len(dirs) - len(keep) + sum(1 for n in files if blocked(n))
        dirs[:] = keep
        for name in files:
            if not blocked(name):
                yield os.path.join(root, name)


def read_index(path, out_root):
    """Return (rows, kind); rows are (listed_path, resolved_path, expected_hash)."""
    base = os.path.dirname(path)
    rows = []
    if os.path.basename(path) == "index.csv":
        with open(path, newline="", encoding="utf-8") as f:
            for r in csv.DictReader(f):
                for pk, hk in (("path", "sha256"), ("plan_path", "plan_sha256")):
                    p, h = (r.get(pk) or "").strip(), (r.get(hk) or "").strip().lower()
                    if p and h:
                        rows.append((p, os.path.join(base, p), h))
        return rows, "index.csv"
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            h, _, p = line.partition(" ")
            p = p.lstrip(" *")
            cand = os.path.join(base, p)
            if not os.path.exists(cand):
                cand = os.path.join(out_root, p)
            rows.append((p, cand, h.lower()))
    return rows, "SHA256SUMS"


# ---- offline entry folders (b56 extension) ----

BUNDLE_SCHEMA = "midigenesis.r6.bundle_manifest.v1"
PART_RE = re.compile(r"^bundle\.zip\.part-(\d+)$")
HEX64 = re.compile(r"^[0-9a-f]{64}$")


def read_bytes(path):
    with open(path, "rb") as f:
        return f.read()


def stream_sha(paths):
    """sha256 and byte count of the files read one after another (the rejoined stream; nothing is written)."""
    h, n = hashlib.sha256(), 0
    for path in paths:
        with open(path, "rb") as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
                n += len(chunk)
    return h.hexdigest(), n


class JoinedParts(io.RawIOBase):
    """The parts as one read-only seekable stream, so zipfile can read a split bundle without a joined copy."""

    def __init__(self, paths):
        self.files = [open(p, "rb") for p in paths]
        self.starts, total = [], 0
        for f in self.files:
            self.starts.append(total)
            total += os.fstat(f.fileno()).st_size
        self.size, self.pos = total, 0

    def readable(self):
        return True

    def seekable(self):
        return True

    def tell(self):
        return self.pos

    def seek(self, offset, whence=0):
        base = {0: 0, 1: self.pos, 2: self.size}[whence]
        self.pos = max(0, base + offset)
        return self.pos

    def readinto(self, buf):
        done, want = 0, len(buf)
        while done < want and self.pos < self.size:
            i = max(k for k, st in enumerate(self.starts) if st <= self.pos)
            f = self.files[i]
            f.seek(self.pos - self.starts[i])
            got = f.readinto(memoryview(buf)[done:want])
            if not got:
                break
            done += got
            self.pos += got
        return done

    def close(self):
        for f in self.files:
            f.close()
        super().close()


def read_parts_list(path):
    """bundle.zip.parts.sha256: (whole (hex, name, bytes) or None, [(hex, name, bytes)], [bad lines])."""
    whole, parts, bad = None, [], []
    with open(path, encoding="utf-8") as f:
        for raw in f:
            line = raw.strip()
            m = re.match(r"^(whole|part) ([0-9a-fA-F]{64}) (\S+) (\d+) bytes$", line)
            if m:
                rec = (m.group(2).lower(), m.group(3), int(m.group(4)))
                if m.group(1) == "whole":
                    whole = rec
                else:
                    parts.append(rec)
            elif line and not line.startswith("rejoin:"):
                bad.append(line)
    return whole, parts, bad


def read_sidecar(path):
    """bundle.zip.sha256: (hex or None, bytes or None)."""
    hexd = size = None
    with open(path, encoding="utf-8") as f:
        for raw in f:
            key, _, val = raw.strip().partition(" ")
            if key == "sha256" and HEX64.match(val.strip().lower()):
                hexd = val.strip().lower()
            elif key == "bytes" and val.strip().isdigit():
                size = int(val.strip())
    return hexd, size


def part_root(rows, part):
    """tools/evidence/bundle.cpp partRoot: sha256 of the compact sorted JSON list of {path, size, sha256}."""
    lst = [{"path": r["path"], "size": r["size"], "sha256": r["sha256"]} for r in rows if r.get("part") == part]
    return hashlib.sha256(json.dumps(lst, sort_keys=True, separators=(",", ":"),
                                     ensure_ascii=False).encode("utf-8")).hexdigest()


def verify_zip(stream, beside, rel, out):
    """Check a bundle zip against its own bundle-manifest.json; append fault rows to out. Returns (listed, ok, skipped)."""
    skipped = 0
    try:
        zf = zipfile.ZipFile(stream)
    except (zipfile.BadZipFile, OSError) as e:
        out.append(("zip_unreadable", rel, type(e).__name__))
        return 0, 0, 0
    with zf:
        names = zf.namelist()
        if "bundle-manifest.json" not in names:
            out.append(("zip_no_manifest", rel))
            return 0, 0, 0
        try:
            inner = zf.read("bundle-manifest.json")
            man = json.loads(inner.decode("utf-8-sig"))
        except (zipfile.BadZipFile, ValueError, OSError) as e:
            out.append(("zip_manifest_bad", rel, type(e).__name__))
            return 0, 0, 0
        if beside is not None and beside != inner:
            out.append(("manifest_differs", rel, "bundle-manifest.json beside the zip differs from the one inside"))
        if not isinstance(man, dict) or man.get("schema") != BUNDLE_SCHEMA:
            out.append(("manifest_schema", rel, str(man.get("schema") if isinstance(man, dict) else type(man).__name__)))
            return 0, 0, 0
        rows = OrderedDict()
        for r in man.get("files") or []:
            if isinstance(r, dict) and isinstance(r.get("path"), str):
                rows[r["path"]] = r  # a repeated path keeps its first position and its last row (bundle.cpp)
        for n in names:
            if n != "bundle-manifest.json" and n not in rows:
                if blocked(n):
                    skipped += 1
                else:
                    out.append(("zip_unlisted", rel, n))
        listed = ok = 0
        for path, r in rows.items():
            if blocked(path):
                skipped += 1
                continue
            listed += 1
            if path not in names:
                out.append(("zip_missing", rel, path))
                continue
            h, n = hashlib.sha256(), 0
            try:
                with zf.open(path) as f:
                    for chunk in iter(lambda: f.read(1 << 20), b""):
                        h.update(chunk)
                        n += len(chunk)
            except (zipfile.BadZipFile, OSError) as e:
                out.append(("zip_entry_unreadable", rel, path, type(e).__name__))
                continue
            if n != r.get("size"):
                out.append(("zip_size", rel, path, "expected %s" % r.get("size"), "got %d" % n))
            elif h.hexdigest() != str(r.get("sha256", "")).lower():
                out.append(("zip_sha256", rel, path, "expected " + str(r.get("sha256"))[:12], "got " + h.hexdigest()[:12]))
            else:
                ok += 1
        for part in ("content", "environment"):
            try:
                got = part_root(list(rows.values()), part)
            except KeyError:
                out.append(("zip_root", rel, part + "_root", "a row lacks path, size or sha256"))
                continue
            if got != man.get(part + "_root"):
                out.append(("zip_root", rel, part + "_root", "expected " + str(man.get(part + "_root"))[:12],
                            "got " + got[:12]))
    return listed, ok, skipped


def check_bundle(folder, out_root):
    """One entry folder's bundle artefacts. Returns (summary row, fault rows, skipped holdout count)."""
    rel = os.path.relpath(folder, out_root).replace(os.sep, "/")
    names = [n for n in os.listdir(folder) if not blocked(n)]  # holdout names here were counted by walk
    skipped = 0
    faults, checked, good = [], 0, 0
    whole_path = os.path.join(folder, "bundle.zip")
    have_whole = os.path.isfile(whole_path)
    disk_parts = sorted((n for n in names if PART_RE.match(n)), key=lambda n: int(PART_RE.match(n).group(1)))
    part_paths, parts_ok, joined = [], True, None
    plist = os.path.join(folder, "bundle.zip.parts.sha256")
    if os.path.isfile(plist):
        whole, parts, bad = read_parts_list(plist)
        for line in bad:
            faults.append(("parts_list_line", rel, "unreadable line in bundle.zip.parts.sha256"))
        listed_names = [p[1] for p in parts]
        if listed_names != sorted(listed_names, key=lambda n: int(PART_RE.match(n).group(1)) if PART_RE.match(n) else -1):
            faults.append(("parts_order", rel, "listed parts are not in name order"))
        for n in disk_parts:
            if n not in listed_names:
                faults.append(("extra_part", rel, n))
                parts_ok = False
        for hexd, name, size in parts:
            if blocked(name):
                skipped += 1
                parts_ok = False
                continue
            checked += 1
            p = os.path.join(folder, name)
            if not os.path.isfile(p):
                faults.append(("part_missing", rel, name))
                parts_ok = False
                continue
            got, n = stream_sha([p])
            if n != size:
                faults.append(("part_size", rel, name, "expected %d" % size, "got %d" % n))
                parts_ok = False
            elif got != hexd:
                faults.append(("part_mismatch", rel, name, "expected " + hexd[:12], "got " + got[:12]))
                parts_ok = False
            else:
                good += 1
        part_paths = [os.path.join(folder, n) for n in listed_names if not blocked(n)]
        if whole is None:
            faults.append(("parts_no_whole", rel, "no whole line in bundle.zip.parts.sha256"))
        elif all(os.path.isfile(p) for p in part_paths) and part_paths:
            checked += 1
            joined = stream_sha(part_paths)
            if joined != (whole[0], whole[2]):
                faults.append(("whole_mismatch", rel, "rejoined parts", "expected " + whole[0][:12],
                               "got " + joined[0][:12], "bytes %d/%d" % (joined[1], whole[2])))
            else:
                good += 1
            if have_whole:
                checked += 1
                if stream_sha([whole_path]) != (whole[0], whole[2]):
                    faults.append(("whole_mismatch", rel, "bundle.zip", "expected " + whole[0][:12]))
                else:
                    good += 1
    elif disk_parts:
        faults.append(("parts_unlisted", rel, "%d bundle.zip.part-NN files and no bundle.zip.parts.sha256" % len(disk_parts)))
    side = os.path.join(folder, "bundle.zip.sha256")
    if os.path.isfile(side):
        hexd, size = read_sidecar(side)
        checked += 1
        if hexd is None:
            faults.append(("sidecar_unreadable", rel, "bundle.zip.sha256 has no sha256 line"))
        elif have_whole:
            got = stream_sha([whole_path])
            if got[0] != hexd or (size is not None and got[1] != size):
                faults.append(("sidecar_mismatch", rel, "bundle.zip", "expected " + hexd[:12], "got " + got[0][:12]))
            else:
                good += 1
        elif part_paths and all(os.path.isfile(p) for p in part_paths):
            got = joined or stream_sha(part_paths)
            if got[0] != hexd or (size is not None and got[1] != size):
                faults.append(("sidecar_mismatch", rel, "rejoined parts", "expected " + hexd[:12], "got " + got[0][:12]))
            else:
                good += 1
        else:
            faults.append(("bundle_missing", rel, "bundle.zip.sha256 present, no bundle.zip and no complete parts"))
    beside_path = os.path.join(folder, "bundle-manifest.json")
    beside = read_bytes(beside_path) if os.path.isfile(beside_path) else None
    zl = zok = 0
    if have_whole:
        with open(whole_path, "rb") as f:
            zl, zok, zs = verify_zip(f, beside, rel, faults)
    elif part_paths and parts_ok and all(os.path.isfile(p) for p in part_paths):
        with JoinedParts(part_paths) as j:
            zl, zok, zs = verify_zip(io.BufferedReader(j, 1 << 20), beside, rel, faults)
    else:
        zs = 0
        if beside is not None and not os.path.isfile(side) and not os.path.isfile(plist):
            faults.append(("bundle_missing", rel, "bundle-manifest.json present, no bundle.zip, parts or sidecar"))
    source = "whole" if have_whole else ("split" if part_paths else ("sidecar-only" if os.path.isfile(side) else "none"))
    summary = ("offline", rel, "bundle:" + source, checked, good, zl, zok, len(faults))
    return summary, faults, skipped + zs


def run_manifest_rows(path):
    """(listed path, resolved candidates, expected hex) from a run manifest.json or runner-run.json."""
    base = os.path.dirname(path)
    try:
        with open(path, encoding="utf-8-sig") as f:
            man = json.load(f)
    except (ValueError, OSError):
        return None
    if not isinstance(man, dict):
        return []
    rows = []
    for name, h in (man.get("raw_tables") or {}).items() if isinstance(man.get("raw_tables"), dict) else []:
        if isinstance(h, str) and HEX64.match(h.lower()):
            rows.append((name, [os.path.join(base, name)], h.lower()))
    rec = man.get("recorded_inputs")
    if isinstance(rec, dict) and isinstance(rec.get("index"), str) and isinstance(rec.get("index_sha256"), str):
        rows.append((rec["index"], [os.path.join(base, rec["index"])], rec["index_sha256"].lower()))
    songs = man.get("songs")
    if isinstance(songs, dict) and isinstance(songs.get("folder"), str) and isinstance(songs.get("index_sha256"), str):
        rows.append((songs["folder"] + "/index.csv", None, songs["index_sha256"].lower()))
    files = man.get("files_sha256")
    if isinstance(files, dict):
        for name, h in files.items():
            if isinstance(h, str) and HEX64.match(h.lower()):
                rows.append((name, [os.path.join(base, name)], h.lower()))
    return rows


def check_run_manifest(path, out_root, entry_root):
    rel = os.path.relpath(path, out_root).replace(os.sep, "/")
    rows = run_manifest_rows(path)
    if rows is None:
        return ("offline", rel, "manifest:unreadable", 0, 0, 0, 0, 1), [("manifest_unreadable", rel)], 0
    faults, info, skipped, good = [], [], 0, 0
    checked = 0
    for listed, cands, h in rows:
        if blocked(listed):
            skipped += 1
            continue
        if cands is None:  # songs folder: recorded relative to the repo root of the run
            cands = [os.path.join(entry_root, listed), os.path.join(out_root, listed)]
            hit = next((c for c in cands if os.path.isfile(c)), None)
            if hit is None:
                info.append(("info", rel, listed, "songs index not under the entry or out root; not checked"))
                continue
            cands = [hit]
        checked += 1
        p = cands[0]
        if not os.path.isfile(p):
            faults.append(("manifest_missing", rel, listed, "expected " + h[:12]))
            continue
        got = sha256(p)
        if got != h:
            faults.append(("manifest_mismatch", rel, listed, "expected " + h[:12], "got " + got[:12]))
        else:
            good += 1
    return ("offline", rel, "manifest", checked, good, 0, 0, len(faults)), faults + info, skipped


def offline_job(job):
    kind, path, out_root, entry_root = job
    if kind == "bundle":
        return check_bundle(path, out_root)
    return check_run_manifest(path, out_root, entry_root)


BUNDLE_NAMES = ("bundle.zip", "bundle.zip.sha256", "bundle.zip.parts.sha256", "bundle-manifest.json")


def offline_jobs(top, out_root):
    """Bundle folders and run manifests under top (holdout names were already counted by walk)."""
    jobs = []
    for root, dirs, files in os.walk(top):
        dirs[:] = sorted(d for d in dirs if not blocked(d))
        names = [n for n in files if not blocked(n)]
        if any(n in BUNDLE_NAMES or PART_RE.match(n) for n in names):
            jobs.append(("bundle", root, out_root, root))
        entry_root = os.path.join(top, os.path.relpath(root, top).split(os.sep)[0]) if root != top else top
        for n in ("manifest.json", "runner-run.json"):
            if n in names:
                jobs.append(("manifest", os.path.join(root, n), out_root, entry_root))
    return jobs


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    offline = "--offline" in argv
    argv = [a for a in argv if a != "--offline"]
    out_root = os.path.abspath(argv[0])
    lines = argv[1:] or (["rc1/offline"] if offline else LINES)
    jobs, report, skipped = [], [], [0]
    off_jobs = []
    for line in lines:
        top = os.path.join(out_root, line)
        if blocked(line):
            skipped[0] += 1
            continue
        if not os.path.isdir(top):
            report.append(("index", line, "-", "absent", 0, 0, 0, 0, 0, 0))
            continue
        for idx in sorted(p for p in walk(top, skipped)
                          if os.path.basename(p) in ("index.csv",) + SUMS_NAMES):
            rows, kind = read_index(idx, out_root)
            skipped[0] += sum(1 for r in rows if blocked(r[1]))
            listed = {os.path.normcase(os.path.abspath(r[1])) for r in rows}
            extra = []
            if kind == "index.csv":
                extra = sorted(p for p in walk(os.path.dirname(idx))
                               if p.lower().endswith(".mid")
                               and os.path.normcase(os.path.abspath(p)) not in listed)
            jobs.append((line, idx, kind, [r for r in rows if not blocked(r[1])], extra))
        if offline:
            off_jobs += offline_jobs(top, out_root)
    with ProcessPoolExecutor(max_workers=4) as pool:
        for line, idx, kind, rows, extra in jobs:
            present = [r for r in rows if os.path.isfile(r[1])]
            missing = [r for r in rows if not os.path.isfile(r[1])]
            got = list(pool.map(sha256, [r[1] for r in present], chunksize=8))
            bad = [(r, g) for r, g in zip(present, got) if g != r[2]]
            mids = [r for r in rows if r[0].lower().endswith(".mid")]
            rel = os.path.relpath(idx, out_root).replace(os.sep, "/")
            report.append(("index", line, rel, kind, len(rows), len(mids), len(present),
                           len(present) - len(bad), len(missing), len(extra)))
            for r, g in bad:
                report.append(("mismatch", rel, r[0], "expected " + r[2][:12], "got " + g[:12]))
            for r in missing:
                report.append(("missing", rel, r[0], "expected " + r[2][:12]))
            for p in extra:
                report.append(("extra_mid", rel, os.path.relpath(p, os.path.dirname(idx)).replace(os.sep, "/")))
        for summary, rows, sk in pool.map(offline_job, off_jobs):
            report.append(summary)
            report.extend(rows)
            skipped[0] += sk  # holdout names listed in a parts list, a zip or a run manifest
    print("\t".join(("kind", "line", "index", "type", "listed", "listed_mid", "present",
                     "match", "missing", "extra_mid")))
    if offline:
        print("\t".join(("offline", "path", "check", "checked", "ok", "zip_listed", "zip_ok", "faults")))
    faults = 0
    for row in report:
        faults += row[0] not in ("index", "offline", "info")
        print("\t".join(str(x) for x in row))
    print("\t".join(("skipped_blocked", str(skipped[0]))))
    return 1 if faults else 0


if __name__ == "__main__":
    sys.exit(main())
