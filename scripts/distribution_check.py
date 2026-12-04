"""MG-299 distribution check (standard library only, offline).

Usage:
  python -I scripts/distribution_check.py [--root DIR] [--manifest PACKAGE_MANIFEST.json | --package DIR]
                                          [--sbom SBOM.spdx.json] [--report OUT.json]

Reads docs/licenses/{dependencies.json, THIRD_PARTY_NOTICES.md} and docs/lab/engineering/licenses-review/{distribution-claims.json,
packaging-review.md}
under --root (default: this checkout) and refuses:
  * a claim whose status is not verified / not-shipped / open-owner-decision / pending-human-validation /
    on-hold (an "unresolved" claim), a verified claim without existing evidence, a not-shipped claim without
    forbidden file patterns (unless it is an external service), an open decision missing from the review's
    '## Open owner decisions' list (and the reverse), a taken owner decision without a 'decided' date or missing
    from '## Decided owner decisions' (and the reverse), an on-hold claim without owner_decision and 'revisit',
    a human-validation claim marked anything but pending or verified-with-evidence
  * a runtime, optional or external-service dependency in dependencies.json with no claim
  * notices missing a claim's notice term, the LGPL relinking/source section or one of its statements, the
    written-offer section (owner decision OD-1, 2026-11-30) or one of its elements, notices containing an
    e-mail address, or notices claiming a written offer while the source-mechanism decision is open
With a package (--manifest from check_package.py, or --package DIR) it also refuses bundled optional assets
(the not-shipped patterns, case-insensitive, any depth), missing or empty license texts, packaged notices that
differ from the repository notices, and a shipped component family absent from the notices. With --sbom (SPDX
from sbom.py --package) every package file must be in the SBOM with the same SHA-256 and a concluded license.

Exit 0: no problems (open owner decisions, owner holds and pending human validation are reported, not failures).
Exit 1: problems. Exit 2: unreadable input or usage error. Never uses the network. License facts only;
not legal advice.
"""
import argparse
import fnmatch
import hashlib
import json
import re
import sys
from pathlib import Path, PurePosixPath

DEFAULT_ROOT = Path(__file__).resolve().parents[1]
LIC = Path("docs") / "licenses"
LICREV = Path("docs") / "lab" / "engineering" / "licenses-review"  # claim register and packaging review (docs cleanup 2026-12-03)
SCHEMA = "midigenesis.distribution-claims"
STATUSES = ("verified", "not-shipped", "open-owner-decision", "pending-human-validation", "on-hold")
DEP_SECTIONS = ("runtime", "optional_not_bundled", "external_services")

LGPL_HEADING = r"^##+ Qt and FFmpeg \(LGPL\): relinking and corresponding source[ \t]*$"
# (statement, pattern) - each must occur inside the LGPL section of THIRD_PARTY_NOTICES.md (case-insensitive).
LGPL_STATEMENTS = [
    ("dynamic linking", r"dynamically linked"),
    ("unmodified libraries", r"unmodified"),
    ("replaceable DLLs", r"replace the Qt and FFmpeg DLLs"),
    ("relinking", r"relink"),
    ("Qt version", r"Qt 6\.\d+\.\d+"),
    ("FFmpeg version", r"FFmpeg n\d+\.\d+(\.\d+)?"),
    ("license texts location", r"share/midigenesis/licenses"),
    ("Qt source location", r"https://download\.qt\.io"),
    ("FFmpeg source location", r"https://ffmpeg\.org"),
    ("corresponding-source mechanism status", r"corresponding-source mechanism"),
]
SOURCE_DECISION = "OD-1"
WRITTEN_OFFER_CLAIM = r"written offer (is|has been|are) (included|provided|enclosed|attached)"
# Owner decision OD-1 (2026-11-30): corresponding source is provided through a written offer. The notices must
# carry a section with this heading and every element below (case-insensitive, inside that section).
OFFER_HEADING = r"^##+ Written offer for corresponding source \(Qt and FFmpeg\)[ \t]*$"
OFFER_ELEMENTS = [
    ("offer duration", r"at least three years"),
    ("measured from the last distribution", r"last distribut\w+ of (the|this) binary"),
    ("any third party", r"any third party"),
    ("complete corresponding source", r"complete corresponding source"),
    ("exact Qt version", r"Qt 6\.\d+\.\d+"),
    ("exact FFmpeg version", r"FFmpeg n\d+\.\d+(\.\d+)?"),
    ("cost limit", r"cost of physically performing"),
    ("request channel", r"https://github\.com/Coastrnaut/MidiGenesis"),
    ("request by issue", r"\bissue\b"),
]
EMAIL_RE = r"[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}"

REQUIRED_TEXTS = [
    "share/midigenesis/LICENSE",
    "share/midigenesis/THIRD_PARTY_NOTICES.md",
    "share/midigenesis/licenses/Qt-LICENSE-LGPL3-GPL3.txt",
    "share/midigenesis/licenses/FFmpeg-LGPL-2.1-or-later.txt",
    "share/midigenesis/licenses/Qt-third-party-attributions.html",
    "share/midigenesis/licenses/GNU-FDL-1.3.txt",
]
PACKAGED_NOTICES = "share/midigenesis/THIRD_PARTY_NOTICES.md"
# Shipped component families (basename glob) and the term the notices must contain for them.
FAMILIES = [
    ("qt6*.dll", "Qt"), ("avcodec-*.dll", "FFmpeg"), ("avformat-*.dll", "FFmpeg"), ("avutil-*.dll", "FFmpeg"),
    ("swresample-*.dll", "FFmpeg"), ("swscale-*.dll", "FFmpeg"), ("qsqlite*.dll", "SQLite"),
    ("vcruntime140*.dll", "Visual C++"), ("msvcp140*.dll", "Visual C++"), ("concrt140*.dll", "Visual C++"),
]


class InputError(Exception):
    pass


def sha256_file(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def read_json(path, what):
    try:
        return json.loads(Path(path).read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        raise InputError(f"cannot read {what} {path}: {e}")


def read_text(path, what):
    try:
        return Path(path).read_text(encoding="utf-8")
    except OSError as e:
        raise InputError(f"cannot read {what} {path}: {e}")


def mentions(text, term):
    """Whole-word, case-insensitive: 'SQLite' is not satisfied by 'qsqlite', 'Qt' not by 'Qt6Core'."""
    return re.search(r"(?<![A-Za-z0-9])" + re.escape(term) + r"(?![A-Za-z0-9])", text, re.I) is not None


def section(text, heading_pattern):
    m = re.search(heading_pattern, text, re.M | re.I)
    if not m:
        return None
    end = text.find("\n## ", m.end())
    return text[m.end():] if end < 0 else text[m.end():end]


def review_decisions(review_text, heading="Open owner decisions"):
    body = section(review_text, r"^## " + re.escape(heading) + r"[ \t]*$")
    if body is None:
        return None
    return re.findall(r"^- \*\*(OD-\d+)\*\*", body, re.M)


def check_register(root, data, deps, notices, review_text, problems):
    if data.get("schema") != SCHEMA or data.get("version") != 1:
        problems.append(f"distribution-claims.json: schema must be {SCHEMA} version 1")
    claims = data.get("claims")
    if not isinstance(claims, list) or not claims:
        problems.append("distribution-claims.json: claims must be a non-empty list")
        return []
    seen, covered = set(), set()
    for c in claims:
        cid = c.get("id", "?")
        if not re.fullmatch(r"DC-\d+", str(cid)):
            problems.append(f"claim id '{cid}' must look like DC-NN")
        if cid in seen:
            problems.append(f"duplicate claim id {cid}")
        seen.add(cid)
        for field in ("component", "claim"):
            if not (isinstance(c.get(field), str) and c[field].strip()):
                problems.append(f"claim {cid}: '{field}' must be a non-empty string")
        status = c.get("status")
        if status not in STATUSES:
            problems.append(f"claim {cid}: status '{status}' is not one of {', '.join(STATUSES)} (unresolved claim)")
        evidence = c.get("evidence", [])
        if status == "verified" and not evidence:
            problems.append(f"claim {cid}: verified claim without evidence")
        for ev in evidence:
            if not (root / ev).is_file():
                problems.append(f"claim {cid}: evidence not found: {ev}")
        if status == "not-shipped" and not c.get("service") and not c.get("forbidden_patterns"):
            problems.append(f"claim {cid}: not-shipped claim needs forbidden_patterns (or service: true)")
        if status in ("open-owner-decision", "on-hold") and not re.fullmatch(r"OD-\d+", str(c.get("owner_decision", ""))):
            problems.append(f"claim {cid}: {status} claim needs owner_decision OD-n")
        if c.get("owner_decision") and status != "open-owner-decision" \
                and not re.fullmatch(r"\d{4}-\d{2}-\d{2}", str(c.get("decided", ""))):
            problems.append(f"claim {cid}: owner decision {c.get('owner_decision')} is taken but 'decided' (YYYY-MM-DD) is missing")
        if status == "on-hold" and not (isinstance(c.get("revisit"), str) and c["revisit"].strip()):
            problems.append(f"claim {cid}: on-hold claim needs a non-empty 'revisit' condition")
        if c.get("human_validation") and status not in ("pending-human-validation", "verified"):
            problems.append(f"claim {cid}: a human validation claim must be pending-human-validation or verified with evidence")
        for term in c.get("notice_terms", []):
            if not mentions(notices, term):
                problems.append(f"claim {cid}: notice term '{term}' not found in THIRD_PARTY_NOTICES.md")
        covered.update(c.get("dependencies", []))
    known = set()
    for sec in DEP_SECTIONS:
        for d in deps.get(sec, []):
            known.add(d.get("name"))
            if d.get("name") not in covered:
                problems.append(f"dependency '{d.get('name')}' ({sec}) has no distribution claim")
            elif sec == "runtime" and not any(d.get("name") in c.get("dependencies", []) and c.get("notice_terms")
                                              for c in claims):
                problems.append(f"runtime dependency '{d.get('name')}' has no claim with notice_terms (FR-009)")
    for c in claims:
        for name in c.get("dependencies", []):
            if name not in known:
                problems.append(f"claim {c.get('id')}: names unknown dependency '{name}'")
    listed = review_decisions(review_text)
    open_ids = {c.get("owner_decision"): c.get("id") for c in claims if c.get("status") == "open-owner-decision"}
    if listed is None:
        problems.append("packaging-review.md: section '## Open owner decisions' not found")
        listed = []
    for od, cid in open_ids.items():
        if od and od not in listed:
            problems.append(f"owner decision {od} (claim {cid}) is not listed under '## Open owner decisions' in packaging-review.md")
    for od in listed:
        if od not in open_ids:
            problems.append(f"packaging-review.md lists {od}, which has no open-owner-decision claim")
    taken = {c.get("owner_decision"): c.get("id") for c in claims
             if c.get("owner_decision") and c.get("status") != "open-owner-decision"}
    decided = review_decisions(review_text, "Decided owner decisions")
    if decided is None:
        if taken:
            problems.append("packaging-review.md: section '## Decided owner decisions' not found")
        decided = []
    for od, cid in taken.items():
        if od not in decided:
            problems.append(f"owner decision {od} (claim {cid}) is taken but not listed under '## Decided owner decisions' in packaging-review.md")
    for od in decided:
        if od not in taken:
            problems.append(f"packaging-review.md lists {od} as decided, but no claim records it as taken")
    return claims


def check_notices(notices, claims, problems):
    body = section(notices, LGPL_HEADING)
    if body is None:
        problems.append("THIRD_PARTY_NOTICES.md: LGPL section 'Qt and FFmpeg (LGPL): relinking and corresponding source' not found")
    else:
        for key, pattern in LGPL_STATEMENTS:
            if not re.search(pattern, body, re.I):
                problems.append(f"THIRD_PARTY_NOTICES.md: LGPL section lacks the statement: {key}")
    source_open = any(c.get("status") == "open-owner-decision" and c.get("owner_decision") == SOURCE_DECISION for c in claims)
    offer = section(notices, OFFER_HEADING)
    if source_open:
        if re.search(WRITTEN_OFFER_CLAIM, notices, re.I) or offer is not None:
            problems.append(f"THIRD_PARTY_NOTICES.md claims a written offer is provided while {SOURCE_DECISION} is open")
    elif offer is None:
        problems.append("THIRD_PARTY_NOTICES.md: written offer section 'Written offer for corresponding source (Qt and FFmpeg)' "
                        f"not found ({SOURCE_DECISION} decided: written offer)")
    else:
        for key, pattern in OFFER_ELEMENTS:
            if not re.search(pattern, offer, re.I):
                problems.append(f"THIRD_PARTY_NOTICES.md: written offer lacks the element: {key}")
    if re.search(EMAIL_RE, notices):
        problems.append("THIRD_PARTY_NOTICES.md contains an e-mail address; requests go through the GitHub repository")


def forbidden_patterns(claims):
    out = []
    for c in claims:
        if c.get("status") == "not-shipped":
            out += [(p.lower(), c.get("id")) for p in c.get("forbidden_patterns", [])]
    return out


def package_from_dir(pkg, patterns):
    files = []
    for p in sorted(x for x in pkg.rglob("*") if x.is_file()):
        rel = p.relative_to(pkg).as_posix()
        name = p.name.lower()
        # Never read a file that is itself refused (it may be a key file); its content is irrelevant.
        digest = None if any(fnmatch.fnmatchcase(name, pat) for pat, _ in patterns) else sha256_file(p)
        files.append({"path": rel, "bytes": p.stat().st_size, "sha256": digest})
    return files


def check_package(files, root, claims, notices, problems):
    patterns = forbidden_patterns(claims)
    by_path = {f["path"]: f for f in files}
    for f in files:
        name = PurePosixPath(f["path"]).name.lower()
        for pat, cid in patterns:
            if fnmatch.fnmatchcase(name, pat):
                problems.append(f"bundled optional/not-shipped asset {f['path']} (claim {cid}, pattern {pat})")
                break
    for rel in REQUIRED_TEXTS:
        f = by_path.get(rel)
        if f is None:
            problems.append(f"missing license text {rel}")
        elif not f.get("bytes"):
            problems.append(f"empty license text {rel}")
    f = by_path.get(PACKAGED_NOTICES)
    if f and f.get("sha256") and f["sha256"] != sha256_file(root / LIC / "THIRD_PARTY_NOTICES.md"):
        problems.append(f"{PACKAGED_NOTICES} differs from docs/licenses/THIRD_PARTY_NOTICES.md (stale notices)")
    missing = set()
    for f in files:
        name = PurePosixPath(f["path"]).name.lower()
        for pat, term in FAMILIES:
            if fnmatch.fnmatchcase(name, pat) and not mentions(notices, term):
                missing.add((term, f["path"]))
    for term, path in sorted(missing):
        problems.append(f"shipped {path} belongs to '{term}', which THIRD_PARTY_NOTICES.md does not mention")


def check_sbom(files, sbom, problems):
    entries = {}
    for f in sbom.get("files", []):
        name = f.get("fileName", "")
        if name.startswith("./package/"):
            sha = next((c.get("checksumValue") for c in f.get("checksums", []) if c.get("algorithm") == "SHA256"), None)
            entries[name[len("./package/"):]] = (sha, f.get("licenseConcluded"))
    paths = set()
    for f in files:
        rel = f["path"]
        paths.add(rel)
        if rel not in entries:
            problems.append(f"package file {rel} is not in the SBOM")
            continue
        sha, lic = entries[rel]
        if not lic or lic == "NOASSERTION":
            problems.append(f"SBOM concludes NOASSERTION for {rel}")
        if f.get("sha256") and sha != f["sha256"]:
            problems.append(f"SBOM SHA-256 for {rel} differs from the package")
    for rel in sorted(set(entries) - paths):
        problems.append(f"SBOM lists {rel}, which is not in the package")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("--root", type=Path, default=DEFAULT_ROOT)
    src = ap.add_mutually_exclusive_group()
    src.add_argument("--manifest", type=Path, help="package manifest from check_package.py --manifest")
    src.add_argument("--package", type=Path, help="installed package tree")
    ap.add_argument("--sbom", type=Path, help="SPDX 2.3 JSON from sbom.py --package")
    ap.add_argument("--report", type=Path, help="write a JSON report")
    a = ap.parse_args(argv)
    if a.sbom and not (a.manifest or a.package):
        print("error: --sbom needs --manifest or --package")
        return 2
    root = a.root.resolve()
    problems = []
    try:
        data = read_json(root / LICREV / "distribution-claims.json", "claim register")
        deps = read_json(root / LIC / "dependencies.json", "dependency manifest")
        notices = read_text(root / LIC / "THIRD_PARTY_NOTICES.md", "notices")
        review = read_text(root / LICREV / "packaging-review.md", "packaging review")
        claims = check_register(root, data, deps, notices, review, problems)
        check_notices(notices, claims, problems)
        files = None
        if a.manifest:
            man = read_json(a.manifest, "package manifest")
            files = man.get("files")
            if not isinstance(files, list):
                raise InputError(f"package manifest {a.manifest} has no files list")
        elif a.package:
            if not a.package.is_dir():
                raise InputError(f"package directory not found: {a.package}")
            files = package_from_dir(a.package, forbidden_patterns(claims))
        if files is not None:
            check_package(files, root, claims, notices, problems)
            if a.sbom:
                check_sbom(files, read_json(a.sbom, "SBOM"), problems)
    except InputError as e:
        print("error:", e)
        return 2
    counts = {s: sum(1 for c in claims if c.get("status") == s) for s in STATUSES}
    decisions = [{"id": c.get("owner_decision"), "claim": c.get("id"), "component": c.get("component")}
                 for c in claims if c.get("status") == "open-owner-decision"]
    pending = [{"claim": c.get("id"), "component": c.get("component")}
               for c in claims if c.get("status") == "pending-human-validation"]
    for p in problems:
        print("FAIL:", p)
    print(f"claims: {len(claims)} (" + ", ".join(f"{s} {n}" for s, n in counts.items()) + f"); "
          f"package files: {len(files) if files is not None else 'n/a'}; problems: {len(problems)}")
    print("OPEN OWNER DECISIONS (distribution stays on hold until decided):")
    for d in decisions:
        print(f"  {d['id']} ({d['claim']}): {d['component']}")
    holds = [{"id": c.get("owner_decision"), "claim": c.get("id"), "component": c.get("component"),
              "decided": c.get("decided"), "revisit": c.get("revisit")}
             for c in claims if c.get("status") == "on-hold"]
    print("OWNER HOLDS (decided: nothing is published until revisited):")
    for h in holds:
        print(f"  {h['id']} ({h['claim']}, decided {h['decided']}): {h['component']}; revisit: {h['revisit']}")
    print("PENDING HUMAN VALIDATION (never reported as passed without evidence):")
    for p in pending:
        print(f"  {p['claim']}: {p['component']}")
    if a.report:
        rep = {"schema": "midigenesis.distribution-report", "version": 1, "status_counts": counts,
               "open_owner_decisions": decisions, "owner_holds": holds, "pending_human_validation": pending,
               "package_files": len(files) if files is not None else None, "problems": problems}
        a.report.parent.mkdir(parents=True, exist_ok=True)
        a.report.write_text(json.dumps(rep, indent=2) + "\n", encoding="utf-8")
    return 0 if not problems else 1


if __name__ == "__main__":
    sys.exit(main())
