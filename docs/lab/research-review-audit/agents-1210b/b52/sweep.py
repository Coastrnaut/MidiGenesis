"""MG-1031 final secret sweep (rulings 2026-12-10 sections 19, 37; b21 section 4). Read only.

Usage (python -I -B):
  sweep.py git REPO [--pathspec SPEC ...] [--lists tracked,untracked,ignored] [options]
  sweep.py dir PATH [options]
Options: --expect N (external count, repeat once per list in order), --placeholder RELPATH=COUNT,
         --key-sha256 HEX (repeatable), --require-clean (git), --test-skip-name-filter (tests only).

Every listing is filtered by name after it is made: any path with "holdout" in it (any case) is dropped and
counted, never printed, never opened. The kept list's holdout-name count must then be 0 (guard).
Exit: 0 pass; 1 usage or git error; 2 refused (0 files, count mismatch, guard); 3 matches outside placeholders.
Output: counts and relative paths only. A matched value is never printed, copied or written.
"""
import hashlib, os, re, subprocess, sys, zipfile

PATTERNS = {  # written so that this file does not match itself
    "sk-ant": re.compile(rb"sk-ant-[A-Za-z0-9_\-]{20,}"),
    "x-api-key": re.compile(rb"x-api-key[:]\s*[^\s\"']+", re.I),
    "bearer": re.compile(rb"Authorization[:]\s*Bearer\s+[^\s\"']+", re.I),
    "anthropic-env": re.compile(rb"ANTHROPIC_API_KEY\s*[=]\s*[\"']?[^\s\"']+"),
    "api_key-json": re.compile(rb"\"api_key\"\s*[:]\s*\"[^\"]+\""),
}
TOKEN = re.compile(rb"[A-Za-z0-9_\-.]{16,128}")
LISTS = {"tracked": [], "untracked": ["--others", "--exclude-standard"],
         "ignored": ["--others", "--ignored", "--exclude-standard"]}


def held(path):
    return "holdout" in path.lower()


def git(repo, args, z=True):
    env = dict(os.environ, GIT_OPTIONAL_LOCKS="0")  # never write the index
    cmd = ["git", "-C", repo, "-c", "core.quotepath=" + ("off" if z else "on")] + args
    r = subprocess.run(cmd, capture_output=True, env=env)
    if r.returncode:
        sys.exit(f"git failed (rc {r.returncode}); stderr not shown because it may name paths")
    return r.stdout


def git_list(repo, mode, specs):
    """Primary listing: -z, full names. Returns (kept, dropped_count)."""
    out = git(repo, ["ls-files", "-z", "--full-name"] + LISTS[mode] + ["--"] + specs)
    names = [n for n in out.decode("utf-8", "surrogateescape").split("\0") if n]
    kept = [n for n in names if not held(n)]
    return kept, len(names) - len(kept)


def git_independent(repo, mode, specs):
    """Independent count: second git call, line output with quoted paths, filtered by name."""
    out = git(repo, ["ls-files"] + LISTS[mode] + ["--"] + specs, z=False)
    return sum(1 for line in out.decode("utf-8", "replace").splitlines() if line and not held(line))


def dir_list(root):
    kept, dropped = [], 0
    for top, dirs, files in os.walk(root):
        dropped += sum(1 for d in dirs if held(d))
        dirs[:] = sorted(d for d in dirs if not held(d))  # prune before descending
        for f in sorted(files):
            rel = os.path.relpath(os.path.join(top, f), root).replace(os.sep, "/")
            if held(rel):
                dropped += 1
            else:
                kept.append(rel)
    return kept, dropped


def dir_independent(root):
    n, stack = 0, [root]
    while stack:
        with os.scandir(stack.pop()) as it:
            for e in it:
                if held(e.name):
                    continue
                if e.is_dir(follow_symlinks=False):
                    stack.append(e.path)
                elif e.is_file():
                    n += 1
    return n


def count_matches(data, key_hashes):
    n = sum(len(p.findall(data)) for p in PATTERNS.values())
    if key_hashes:
        n += sum(1 for t in TOKEN.findall(data) if hashlib.sha256(t).hexdigest() in key_hashes)
    return n


def scan(root, rel, key_hashes):
    """Returns (matches, zip_members_scanned, zip_members_dropped) or None if unreadable."""
    path = os.path.join(root, rel)
    try:
        with open(path, "rb") as fh:
            data = fh.read()
    except OSError:
        return None
    hits, members, dropped = 0, 0, 0
    if not rel.lower().endswith(".zip"):
        hits = count_matches(data, key_hashes)
    else:  # members only, so an excluded member's bytes are never matched
        try:
            with zipfile.ZipFile(path) as zf:
                for info in zf.infolist():
                    if info.is_dir():
                        continue
                    if held(info.filename):
                        dropped += 1
                        continue
                    hits += count_matches(zf.read(info), key_hashes)
                    members += 1
        except (zipfile.BadZipFile, OSError, RuntimeError):
            return None
    return hits, members, dropped


def main(argv):
    if len(argv) < 2 or argv[0] not in ("git", "dir"):
        sys.exit(__doc__)
    kind, target, rest = argv[0], argv[1], argv[2:]
    specs, lists, expects, places, keys = [], ["tracked"], [], {}, set()
    clean = skip_filter = False
    i = 0
    while i < len(rest):
        a = rest[i]
        if a in ("--require-clean", "--test-skip-name-filter"):
            clean |= a == "--require-clean"; skip_filter |= a == "--test-skip-name-filter"
            i += 1; continue
        if i + 1 >= len(rest):
            sys.exit(f"missing value for {a}")
        v = rest[i + 1]; i += 2
        if a == "--pathspec": specs.append(v)
        elif a == "--lists": lists = v.split(",")
        elif a == "--expect": expects.append(int(v))
        elif a == "--key-sha256": keys.add(v.lower())
        elif a == "--placeholder":
            p, _, c = v.rpartition("="); places[p] = int(c)
        else: sys.exit(f"unknown option {a}")
    if kind == "git":
        if any(m not in LISTS for m in lists):
            sys.exit("lists are tracked, untracked, ignored")
        root = git(target, ["rev-parse", "--show-toplevel"]).decode().strip()
        head = git(target, ["rev-parse", "HEAD"]).decode().strip()
        dirty = len([x for x in git(target, ["status", "--porcelain", "-z", "--untracked-files=no"]).split(b"\0") if x])
        print(f"repo HEAD {head}; tracked changes {dirty}; pathspec {specs or ['(whole repository)']}")
        if clean and dirty:
            print("REFUSED: tracked tree not clean"); return 2
        runs = [(m, *git_list(root, m, specs), git_independent(root, m, specs)) for m in lists]
    else:
        root = target
        if not os.path.isdir(root):
            sys.exit("not a directory")
        runs = [("dir", *dir_list(root), dir_independent(root))]
    if expects and len(expects) != len(runs):
        sys.exit("give one --expect per list")

    refused, total_bad = [], 0
    for k, (mode, kept, dropped, indep) in enumerate(runs):
        if skip_filter:  # test hook: put the dropped names back so the guard must fire
            kept = kept + ["holdout-name"] * dropped
        guard = sum(1 for p in kept if held(p))
        print(f"[{mode}] listed {len(kept)}; holdout-named excluded {dropped}; guard {guard}; independent {indep}")
        if guard:
            refused.append(f"{mode}: guard {guard} (holdout-named path in the listing; nothing scanned)")
            continue
        scanned = members = zdrop = 0
        hits = {}
        for rel in kept:
            r = scan(root, rel, keys)
            if r is None:
                continue
            scanned += 1; members += r[1]; zdrop += r[2]
            if r[0]:
                hits[rel] = r[0]
        exp = f"; expected {expects[k]}" if expects else ""
        print(f"[{mode}] scanned {scanned}; zip members scanned {members}, holdout-named excluded {zdrop}{exp}")
        if scanned == 0:
            refused.append(f"{mode}: 0 files scanned")
        if scanned != indep or (expects and scanned != expects[k]) or scanned != len(kept):
            refused.append(f"{mode}: count mismatch (scanned {scanned}, listed {len(kept)}, independent {indep}{exp})")
        for rel in sorted(hits):
            ok = places.get(rel) == hits[rel]
            print(f"[{mode}] {'placeholder' if ok else 'MATCH'} {rel} count {hits[rel]}")
            total_bad += 0 if ok else hits[rel]
        for rel in sorted(set(places) - set(hits)):
            if rel in kept:
                print(f"[{mode}] placeholder listed but no match: {rel}")
    for r in refused:
        print("REFUSED: " + r)
    if refused:
        return 2
    print(f"matches outside placeholders: {total_bad}")
    print("RESULT: " + ("PASS" if total_bad == 0 else "FAIL (send the paths to the lead; never the values)"))
    return 0 if total_bad == 0 else 3


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
