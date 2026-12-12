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
import csv, hashlib, io, json, os, sys, zipfile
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
PART_PREFIX = "bundle.zip.part-"
HEX_DIGITS = "0123456789abcdef"


def part_number(name):
    """The number of a part file: 3 for "bundle.zip.part-03"; None for any other name, such as "bundle.zip.part-3a"."""
    digits = name[len(PART_PREFIX):]
    if name.startswith(PART_PREFIX) and digits.isdecimal():
        return int(digits)
    return None


def is_sha256(text):
    """True for exactly 64 lower-case hexadecimal characters."""
    return len(text) == 64 and all(character in HEX_DIGITS for character in text)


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


def parse_parts_line(line):
    """Read "whole <hex> <name> <n> bytes" or "part <hex> <name> <n> bytes"; None when the line is not like that."""
    fields = line.split(" ")
    if len(fields) != 5:
        return None
    kind, hexd, name, size, unit = fields
    name_is_one_word = name.split() == [name]
    if kind not in ("whole", "part") or unit != "bytes" or not name_is_one_word:
        return None
    if not is_sha256(hexd.lower()) or not size.isdecimal():
        return None
    return kind, (hexd.lower(), name, int(size))


def read_parts_list(path):
    """bundle.zip.parts.sha256: (whole (hex, name, bytes) or None, [(hex, name, bytes)], [bad lines])."""
    whole, parts, bad = None, [], []
    with open(path, encoding="utf-8") as f:
        for raw in f:
            line = raw.strip()
            parsed = parse_parts_line(line)
            if parsed is None:
                if line and not line.startswith("rejoin:"):
                    bad.append(line)
            elif parsed[0] == "whole":
                whole = parsed[1]
            else:
                parts.append(parsed[1])
    return whole, parts, bad


def read_sidecar(path):
    """bundle.zip.sha256: (hex or None, bytes or None)."""
    hexd = size = None
    with open(path, encoding="utf-8") as f:
        for raw in f:
            key, _, val = raw.strip().partition(" ")
            if key == "sha256" and is_sha256(val.strip().lower()):
                hexd = val.strip().lower()
            elif key == "bytes" and val.strip().isdigit():
                size = int(val.strip())
    return hexd, size


def part_root(rows, part):
    """tools/evidence/bundle.cpp partRoot: sha256 of the compact sorted JSON list of {path, size, sha256}."""
    lst = [{"path": r["path"], "size": r["size"], "sha256": r["sha256"]} for r in rows if r.get("part") == part]
    return hashlib.sha256(json.dumps(lst, sort_keys=True, separators=(",", ":"),
                                     ensure_ascii=False).encode("utf-8")).hexdigest()


def read_zip_manifest(zf, names, beside, rel, out):
    """The bundle-manifest.json inside the zip, or None (with a fault row) when it cannot be used."""
    if "bundle-manifest.json" not in names:
        out.append(("zip_no_manifest", rel))
        return None
    try:
        inner = zf.read("bundle-manifest.json")
        man = json.loads(inner.decode("utf-8-sig"))
    except (zipfile.BadZipFile, ValueError, OSError) as e:
        out.append(("zip_manifest_bad", rel, type(e).__name__))
        return None
    if beside is not None and beside != inner:
        out.append(("manifest_differs", rel, "bundle-manifest.json beside the zip differs from the one inside"))
    if not isinstance(man, dict) or man.get("schema") != BUNDLE_SCHEMA:
        found = man.get("schema") if isinstance(man, dict) else type(man).__name__
        out.append(("manifest_schema", rel, str(found)))
        return None
    return man


def check_unlisted(names, rows, rel, out):
    """One fault per zip entry the manifest does not list. Returns the count of holdout-named entries passed over."""
    skipped = 0
    for name in names:
        if name == "bundle-manifest.json" or name in rows:
            continue
        if blocked(name):
            skipped += 1
        else:
            out.append(("zip_unlisted", rel, name))
    return skipped


def check_zip_entry(zf, path, row, rel, out):
    """True when the zip entry has the size and sha256 its manifest row gives; otherwise a fault row and False."""
    h, n = hashlib.sha256(), 0
    try:
        with zf.open(path) as f:
            for chunk in iter(lambda: f.read(1 << 20), b""):
                h.update(chunk)
                n += len(chunk)
    except (zipfile.BadZipFile, OSError) as e:
        out.append(("zip_entry_unreadable", rel, path, type(e).__name__))
        return False
    if n != row.get("size"):
        out.append(("zip_size", rel, path, "expected %s" % row.get("size"), "got %d" % n))
        return False
    if h.hexdigest() != str(row.get("sha256", "")).lower():
        out.append(("zip_sha256", rel, path, "expected " + str(row.get("sha256"))[:12], "got " + h.hexdigest()[:12]))
        return False
    return True


def check_roots(man, rows, rel, out):
    """Recompute content_root and environment_root from the rows and compare them with the manifest."""
    for part in ("content", "environment"):
        try:
            got = part_root(list(rows.values()), part)
        except KeyError:
            out.append(("zip_root", rel, part + "_root", "a row lacks path, size or sha256"))
            continue
        if got != man.get(part + "_root"):
            out.append(("zip_root", rel, part + "_root", "expected " + str(man.get(part + "_root"))[:12],
                        "got " + got[:12]))


def verify_zip(stream, beside, rel, out):
    """Check a bundle zip against its own bundle-manifest.json; append fault rows to out. Returns (listed, ok, skipped)."""
    try:
        zf = zipfile.ZipFile(stream)
    except (zipfile.BadZipFile, OSError) as e:
        out.append(("zip_unreadable", rel, type(e).__name__))
        return 0, 0, 0
    with zf:
        names = zf.namelist()
        man = read_zip_manifest(zf, names, beside, rel, out)
        if man is None:
            return 0, 0, 0
        rows = OrderedDict()
        for r in man.get("files") or []:
            if isinstance(r, dict) and isinstance(r.get("path"), str):
                rows[r["path"]] = r  # a repeated path keeps its first position and its last row (bundle.cpp)
        skipped = check_unlisted(names, rows, rel, out)
        listed = ok = 0
        for path, r in rows.items():
            if blocked(path):
                skipped += 1
                continue
            listed += 1
            if path not in names:
                out.append(("zip_missing", rel, path))
            elif check_zip_entry(zf, path, r, rel, out):
                ok += 1
        check_roots(man, rows, rel, out)
    return listed, ok, skipped


class BundleCheck:
    """The check of one entry folder: its bundle files, the faults found and the counts for the summary row."""

    def __init__(self, folder, out_root):
        self.folder = folder
        self.rel = os.path.relpath(folder, out_root).replace(os.sep, "/")
        self.whole_path = os.path.join(folder, "bundle.zip")
        self.parts_list = os.path.join(folder, "bundle.zip.parts.sha256")
        self.sidecar = os.path.join(folder, "bundle.zip.sha256")
        self.have_whole = os.path.isfile(self.whole_path)
        self.part_paths = []   # the listed parts, in listed order
        self.parts_ok = True   # every listed part is present and matches, and no part is unlisted
        self.joined = None     # (sha256, bytes) of the parts read one after another, once computed
        self.faults = []
        self.checked = self.good = self.skipped = 0

    def fault(self, kind, *details):
        self.faults.append((kind, self.rel) + details)

    def parts_complete(self):
        return bool(self.part_paths) and all(os.path.isfile(p) for p in self.part_paths)

    def disk_parts(self):
        """The part files on disk in number order. Holdout names here were counted by walk."""
        names = [n for n in os.listdir(self.folder) if not blocked(n) and part_number(n) is not None]
        return sorted(names, key=part_number)

    def check_one_part(self, hexd, name, size):
        """Compare one listed part with the file on disk. Returns True when it matches."""
        self.checked += 1
        path = os.path.join(self.folder, name)
        if not os.path.isfile(path):
            self.fault("part_missing", name)
            return False
        got, n = stream_sha([path])
        if n != size:
            self.fault("part_size", name, "expected %d" % size, "got %d" % n)
            return False
        if got != hexd:
            self.fault("part_mismatch", name, "expected " + hexd[:12], "got " + got[:12])
            return False
        self.good += 1
        return True

    def check_parts(self, disk_parts):
        """Check bundle.zip.parts.sha256: its lines, each part, and the whole."""
        whole, parts, bad = read_parts_list(self.parts_list)
        for _ in bad:
            self.fault("parts_list_line", "unreadable line in bundle.zip.parts.sha256")
        listed_names = [name for _, name, _ in parts]
        numbers = [-1 if part_number(name) is None else part_number(name) for name in listed_names]
        if numbers != sorted(numbers):
            self.fault("parts_order", "listed parts are not in name order")
        for name in disk_parts:
            if name not in listed_names:
                self.fault("extra_part", name)
                self.parts_ok = False
        for hexd, name, size in parts:
            if blocked(name):
                self.skipped += 1
                self.parts_ok = False
            elif not self.check_one_part(hexd, name, size):
                self.parts_ok = False
        self.part_paths = [os.path.join(self.folder, n) for n in listed_names if not blocked(n)]
        if whole is None:
            self.fault("parts_no_whole", "no whole line in bundle.zip.parts.sha256")
        elif self.parts_complete():
            self.check_whole(whole)

    def check_whole(self, whole):
        """Compare the joined parts, and bundle.zip when it is there, with the "whole" line."""
        hexd, _, size = whole
        self.checked += 1
        self.joined = stream_sha(self.part_paths)
        if self.joined == (hexd, size):
            self.good += 1
        else:
            self.fault("whole_mismatch", "rejoined parts", "expected " + hexd[:12], "got " + self.joined[0][:12],
                       "bytes %d/%d" % (self.joined[1], size))
        if self.have_whole:
            self.checked += 1
            if stream_sha([self.whole_path]) == (hexd, size):
                self.good += 1
            else:
                self.fault("whole_mismatch", "bundle.zip", "expected " + hexd[:12])

    def check_sidecar(self):
        """Compare bundle.zip.sha256 with bundle.zip, or with the joined parts when there is no bundle.zip."""
        hexd, size = read_sidecar(self.sidecar)
        self.checked += 1
        if hexd is None:
            self.fault("sidecar_unreadable", "bundle.zip.sha256 has no sha256 line")
            return
        if self.have_whole:
            label, got = "bundle.zip", stream_sha([self.whole_path])
        elif self.parts_complete():
            label, got = "rejoined parts", self.joined or stream_sha(self.part_paths)
        else:
            self.fault("bundle_missing", "bundle.zip.sha256 present, no bundle.zip and no complete parts")
            return
        if got[0] != hexd or (size is not None and got[1] != size):
            self.fault("sidecar_mismatch", label, "expected " + hexd[:12], "got " + got[0][:12])
        else:
            self.good += 1

    def check_zip(self):
        """Check the zip's content against its manifest. Returns (entries listed, entries that match)."""
        beside_path = os.path.join(self.folder, "bundle-manifest.json")
        beside = read_bytes(beside_path) if os.path.isfile(beside_path) else None
        listed = ok = skipped = 0
        if self.have_whole:
            with open(self.whole_path, "rb") as f:
                listed, ok, skipped = verify_zip(f, beside, self.rel, self.faults)
        elif self.parts_ok and self.parts_complete():
            with JoinedParts(self.part_paths) as j:
                listed, ok, skipped = verify_zip(io.BufferedReader(j, 1 << 20), beside, self.rel, self.faults)
        elif beside is not None and not os.path.isfile(self.sidecar) and not os.path.isfile(self.parts_list):
            self.fault("bundle_missing", "bundle-manifest.json present, no bundle.zip, parts or sidecar")
        self.skipped += skipped
        return listed, ok

    def source(self):
        """Where the bundle's bytes came from, for the summary row."""
        if self.have_whole:
            return "whole"
        if self.part_paths:
            return "split"
        return "sidecar-only" if os.path.isfile(self.sidecar) else "none"


def check_bundle(folder, out_root):
    """One entry folder's bundle artefacts. Returns (summary row, fault rows, skipped holdout count)."""
    check = BundleCheck(folder, out_root)
    disk_parts = check.disk_parts()
    if os.path.isfile(check.parts_list):
        check.check_parts(disk_parts)
    elif disk_parts:
        check.fault("parts_unlisted",
                    "%d bundle.zip.part-NN files and no bundle.zip.parts.sha256" % len(disk_parts))
    if os.path.isfile(check.sidecar):
        check.check_sidecar()
    listed, ok = check.check_zip()
    summary = ("offline", check.rel, "bundle:" + check.source(), check.checked, check.good, listed, ok,
               len(check.faults))
    return summary, check.faults, check.skipped


def hash_table_rows(table, base):
    """Rows for a {file name: sha256} object of a run manifest; values that are not a sha256 are passed over."""
    rows = []
    if isinstance(table, dict):
        for name, h in table.items():
            if isinstance(h, str) and is_sha256(h.lower()):
                rows.append((name, [os.path.join(base, name)], h.lower()))
    return rows


def index_entry(section, name_field):
    """(name, sha256) from a manifest section that names an index file or folder, or None when a field is absent."""
    if not isinstance(section, dict):
        return None
    name, h = section.get(name_field), section.get("index_sha256")
    if isinstance(name, str) and isinstance(h, str):
        return name, h.lower()
    return None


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
    rows = hash_table_rows(man.get("raw_tables"), base)
    recorded = index_entry(man.get("recorded_inputs"), "index")
    if recorded:
        rows.append((recorded[0], [os.path.join(base, recorded[0])], recorded[1]))
    songs = index_entry(man.get("songs"), "folder")
    if songs:
        rows.append((songs[0] + "/index.csv", None, songs[1]))
    return rows + hash_table_rows(man.get("files_sha256"), base)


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
        if any(n in BUNDLE_NAMES or part_number(n) is not None for n in names):
            jobs.append(("bundle", root, out_root, root))
        entry_root = os.path.join(top, os.path.relpath(root, top).split(os.sep)[0]) if root != top else top
        for n in ("manifest.json", "runner-run.json"):
            if n in names:
                jobs.append(("manifest", os.path.join(root, n), out_root, entry_root))
    return jobs


def index_jobs(line, top, out_root, skipped):
    """Every index under one line: (line, index path, kind, rows to check, unlisted .mid files)."""
    jobs = []
    for idx in sorted(p for p in walk(top, skipped) if os.path.basename(p) in ("index.csv",) + SUMS_NAMES):
        rows, kind = read_index(idx, out_root)
        skipped[0] += sum(1 for r in rows if blocked(r[1]))
        listed = {os.path.normcase(os.path.abspath(r[1])) for r in rows}
        extra = []
        if kind == "index.csv":
            songs = [p for p in walk(os.path.dirname(idx)) if p.lower().endswith(".mid")]
            extra = sorted(p for p in songs if os.path.normcase(os.path.abspath(p)) not in listed)
        jobs.append((line, idx, kind, [r for r in rows if not blocked(r[1])], extra))
    return jobs


def index_report(job, out_root, pool):
    """Hash the files of one index. Returns its summary row, then one row per fault."""
    line, idx, kind, rows, extra = job
    present = [r for r in rows if os.path.isfile(r[1])]
    missing = [r for r in rows if not os.path.isfile(r[1])]
    got = list(pool.map(sha256, [r[1] for r in present], chunksize=8))
    bad = [(r, g) for r, g in zip(present, got) if g != r[2]]
    mids = [r for r in rows if r[0].lower().endswith(".mid")]
    rel = os.path.relpath(idx, out_root).replace(os.sep, "/")
    report = [("index", line, rel, kind, len(rows), len(mids), len(present),
               len(present) - len(bad), len(missing), len(extra))]
    for r, g in bad:
        report.append(("mismatch", rel, r[0], "expected " + r[2][:12], "got " + g[:12]))
    for r in missing:
        report.append(("missing", rel, r[0], "expected " + r[2][:12]))
    for p in extra:
        report.append(("extra_mid", rel, os.path.relpath(p, os.path.dirname(idx)).replace(os.sep, "/")))
    return report


def print_report(report, offline, skipped_count):
    """Print the table. Returns the number of fault rows."""
    print("\t".join(("kind", "line", "index", "type", "listed", "listed_mid", "present",
                     "match", "missing", "extra_mid")))
    if offline:
        print("\t".join(("offline", "path", "check", "checked", "ok", "zip_listed", "zip_ok", "faults")))
    faults = 0
    for row in report:
        faults += row[0] not in ("index", "offline", "info")
        print("\t".join(str(x) for x in row))
    print("\t".join(("skipped_blocked", str(skipped_count))))
    return faults


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    offline = "--offline" in argv
    argv = [a for a in argv if a != "--offline"]
    out_root = os.path.abspath(argv[0])
    lines = argv[1:] or (["rc1/offline"] if offline else LINES)
    jobs, off_jobs, report = [], [], []
    skipped = [0]  # a list, so that walk can add to the count
    for line in lines:
        top = os.path.join(out_root, line)
        if blocked(line):
            skipped[0] += 1
            continue
        if not os.path.isdir(top):
            report.append(("index", line, "-", "absent", 0, 0, 0, 0, 0, 0))
            continue
        jobs += index_jobs(line, top, out_root, skipped)
        if offline:
            off_jobs += offline_jobs(top, out_root)
    with ProcessPoolExecutor(max_workers=4) as pool:
        for job in jobs:
            report += index_report(job, out_root, pool)
        for summary, rows, skipped_names in pool.map(offline_job, off_jobs):
            report.append(summary)
            report.extend(rows)
            skipped[0] += skipped_names  # holdout names listed in a parts list, a zip or a run manifest
    return 1 if print_report(report, offline, skipped[0]) else 0


if __name__ == "__main__":
    sys.exit(main())
