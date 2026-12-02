"""MG-133 SPDX 2.3 SBOM generator and release-hold check (standard library only).

Usage:
  python -I scripts/sbom.py [--out sbom.spdx.json]                       repository SBOM
  python -I scripts/sbom.py --package build/stage --out sbom.spdx.json   repository + installed package

Inputs:
  * docs/licenses/dependencies.json  runtime dependencies and build tools (facts, versions, licenses)
  * the repository's own MIT source (src, include, plugins, cmake, scripts, top-level CMake files)
  * models/manifests/*.json          model/SoundFont manifests; any bundled or file-bearing entry that is
                                     not approved is unresolved
  * --package DIR (optional)         every shipped file, hashed (SHA-1 + SHA-256) and mapped to a license

Every shipped file must match a license rule below; anything that does not (unknown DLLs, model weights,
SoundFonts, debug files, ...) is reported as UNRESOLVED, the SBOM records it as NOASSERTION, and the script
exits 1: HOLD DISTRIBUTION until the owner reviews the component and a rule plus notice are added.
Source files containing third-party license text are unresolved for the same reason.

This tool records license facts only and is not legal advice.
"""
import argparse
import datetime
import fnmatch
import hashlib
import json
import re
import sys
from pathlib import Path

DEFAULT_ROOT = Path(__file__).resolve().parents[1]
SOURCE_DIRS = ["src", "include", "plugins", "cmake", "scripts"]
SOURCE_TOP = ["CMakeLists.txt", "CMakePresets.json", "LICENSE"]
# Phrases that indicate third-party license text inside our own source tree (written so this file
# does not match itself). The project LICENSE file is the only expected hit.
FOREIGN_LICENSE = re.compile(
    r"GNU\s+(Lesser\s+|Library\s+|Affero\s+)?General\s+Public|Apache\s+License|Mozilla\s+Public"
    r"|Copyright\s+\([cC]\)|All\s+rights\s+reserved|SPDX-License-" r"Identifier:\s*(?!MIT\b)",
)

MS_REDIST = "LicenseRef-MSVC-Redistributable"
SQLITE = "blessing"  # SPDX id; Qt 6.11.1 docs (qtsql-attribution-sqlite) list SQLite 3.53.0 under the SQLite Blessing
EXTRACTED = {
    MS_REDIST: ("Microsoft Visual C++ Redistributable terms",
                "Microsoft Visual C++ runtime files redistributed under the Microsoft Visual Studio license "
                "terms for distributable code (see the Visual Studio license and its redistribution list)."),
}

# Packages that shipped files belong to. Qt and the VC++ runtime are enriched from dependencies.json.
PACKAGES = {
    "midigenesis": {"name": "MidiGenesis", "license": "MIT", "download": "NOASSERTION",
                    "supplier": "Organization: MidiGenesis contributors"},
    "qt": {"name": "Qt", "license": "LGPL-3.0-only", "download": "https://download.qt.io/official_releases/qt/",
           "supplier": "Organization: The Qt Company"},
    "ffmpeg": {"name": "FFmpeg (as bundled by Qt Multimedia)", "license": "LGPL-2.1-or-later",
               "download": "https://ffmpeg.org", "supplier": "NOASSERTION",
               "comment": "FFmpeg shared libraries deployed with Qt Multimedia (Qt's LGPL build); unmodified. Qt's "
                          "attribution page also lists BSD-2/BSD-3/ISC/MIT parts and statically linked zlib."},
    "sqlite": {"name": "SQLite (inside Qt qsqlite driver)", "license": SQLITE, "download": "https://sqlite.org",
               "supplier": "NOASSERTION", "comment": "Statically contained in plugins/sqldrivers/qsqlite.dll."},
    "msvc": {"name": "Microsoft Visual C++ Redistributable", "license": MS_REDIST, "download": "NOASSERTION",
             "supplier": "Organization: Microsoft Corporation"},
}

# (glob on the lower-cased POSIX path relative to the package root, package key, concluded license).
# First match wins. Keep in sync with docs/licenses/THIRD_PARTY_NOTICES.md and review-register.md.
RULES = [
    ("bin/midigenesis.exe", "midigenesis", "MIT"),
    ("bin/midigenesis_studio.exe", "midigenesis", "MIT"),
    ("bin/midigenesis_ws.exe", "midigenesis", "MIT"),
    ("bin/midigenesis_mcp.exe", "midigenesis", "MIT"),
    ("bin/extensions/sample_extension/sample_extension.exe", "midigenesis", "MIT"),
    ("bin/extensions/sample_extension/extension.json", "midigenesis", "MIT"),
    ("bin/models/manifests/*.json", "midigenesis", "MIT"),
    ("bin/models/profiles/*.json", "midigenesis", "MIT"),
    ("share/midigenesis/license", "midigenesis", "MIT"),
    ("share/midigenesis/readme.md", "midigenesis", "MIT"),
    ("share/midigenesis/third_party_notices.md", "midigenesis", "MIT"),
    # License texts copied from the developer's Qt installation (MG-133); the Qt attribution page is generated from the
    # Qt documentation pages (GFDL) quoting each component's notices and license texts (OD-3, 2026-12-01).
    ("share/midigenesis/licenses/qt-license-lgpl3-gpl3.txt", "qt", "LGPL-3.0-only"),
    ("share/midigenesis/licenses/gnu-fdl-1.3.txt", "qt", "GFDL-1.3-no-invariants-only"),
    ("share/midigenesis/licenses/qt-third-party-attributions.html", "qt", "GFDL-1.3-no-invariants-only"),
    ("share/midigenesis/licenses/ffmpeg-lgpl-2.1-or-later.txt", "ffmpeg", "LGPL-2.1-or-later"),
    ("bin/qt.conf", "qt", "LGPL-3.0-only"),
    ("bin/qt6*.dll", "qt", "LGPL-3.0-only"),
    ("plugins/sqldrivers/qsqlite.dll", "qt", "LGPL-3.0-only AND " + SQLITE),
    ("plugins/*/*.dll", "qt", "LGPL-3.0-only"),
    ("translations/qt_*.qm", "qt", "LGPL-3.0-only"),
    ("bin/avcodec-*.dll", "ffmpeg", "LGPL-2.1-or-later"),
    ("bin/avformat-*.dll", "ffmpeg", "LGPL-2.1-or-later"),
    ("bin/avutil-*.dll", "ffmpeg", "LGPL-2.1-or-later"),
    ("bin/swresample-*.dll", "ffmpeg", "LGPL-2.1-or-later"),
    ("bin/swscale-*.dll", "ffmpeg", "LGPL-2.1-or-later"),
    ("bin/vcruntime140*.dll", "msvc", MS_REDIST),
    ("bin/msvcp140*.dll", "msvc", MS_REDIST),
    ("bin/concrt140.dll", "msvc", MS_REDIST),
]
# Never mapped, even if a rule above would match: weights, SoundFonts, samples, debug symbols.
FORBIDDEN = ["*.onnx", "*.safetensors", "*.gguf", "*.ckpt", "*.pt", "*.pth", "*.h5", "*.tflite",
             "*.sf2", "*.sf3", "*.sfz", "*.dls", "*.pdb", "*.ilk"]

SPDX_IDS = {"GFDL-1.3-no-invariants-only", "blessing", "MIT", "BSD-3-Clause", "PSF-2.0", "GPL-2.0-only", "LGPL-3.0-only", "LGPL-2.1-or-later"}


def sha(path, algo):
    h = hashlib.new(algo)
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def spdx_ref(text):
    return re.sub(r"[^A-Za-z0-9.\-]+", "-", text).strip("-")


class Builder:
    def __init__(self):
        self.packages, self.files, self.relationships, self.unresolved = [], [], [], []
        self.extracted = {}
        self.ids = set()

    def new_id(self, prefix, text):
        base = f"SPDXRef-{prefix}-{spdx_ref(text)}"[:200]
        sid, n = base, 2
        while sid in self.ids:
            sid, n = f"{base}-{n}", n + 1
        self.ids.add(sid)
        return sid

    def use_license(self, expr):
        for ref in re.findall(r"LicenseRef-[A-Za-z0-9.\-]+", expr):
            if ref not in self.extracted:
                name, text = EXTRACTED.get(ref, (ref, ref))
                self.extracted[ref] = {"licenseId": ref, "name": name, "extractedText": text}
        return expr

    def free_text_license(self, text):
        """Map a dependencies.json free-text license to an SPDX id or a LicenseRef carrying the text."""
        token = text.split(" ", 1)[0].strip("(),;")
        if token in SPDX_IDS:
            return token
        ref = "LicenseRef-" + spdx_ref(text)[:60]
        if ref not in self.extracted:
            self.extracted[ref] = {"licenseId": ref, "name": text[:120], "extractedText": text}
        return ref

    def add_package(self, key, name, version, license_expr, download, supplier=None, comment=None, purpose=None):
        p = {"SPDXID": self.new_id("Package", key), "name": name, "versionInfo": version or "NOASSERTION",
             "downloadLocation": download, "filesAnalyzed": False,
             "licenseConcluded": self.use_license(license_expr), "licenseDeclared": self.use_license(license_expr),
             "copyrightText": "NOASSERTION"}
        if supplier:
            p["supplier"] = supplier
        if purpose:
            p["primaryPackagePurpose"] = purpose
        if comment:
            p["comment"] = comment
        self.packages.append(p)
        return p

    def add_file(self, path, name, license_expr, owner, comment=None):
        f = {"SPDXID": self.new_id("File", name), "fileName": name,
             "checksums": [{"algorithm": "SHA1", "checksumValue": sha(path, "sha1")},
                           {"algorithm": "SHA256", "checksumValue": sha(path, "sha256")}],
             "licenseConcluded": self.use_license(license_expr),
             "licenseInfoInFiles": ["NOASSERTION"], "copyrightText": "NOASSERTION"}
        if comment:
            f["comment"] = comment
        self.files.append(f)
        if owner is not None:
            owner["filesAnalyzed"] = True
            owner.setdefault("_files", []).append(f)
            self.relate(owner["SPDXID"], "CONTAINS", f["SPDXID"])
        return f

    def relate(self, a, kind, b):
        self.relationships.append({"spdxElementId": a, "relationshipType": kind, "relatedSpdxElement": b})


def project_version(root):
    cm = root / "CMakeLists.txt"
    if cm.exists():
        m = re.search(r"project\(\s*MidiGenesis\s+VERSION\s+([0-9.]+)", cm.read_text(encoding="utf-8"))
        if m:
            return m.group(1)
    return "NOASSERTION"


def source_files(root):
    out = []
    for d in SOURCE_DIRS:
        base = root / d
        if base.is_dir():
            out += [p for p in base.rglob("*") if p.is_file() and "__pycache__" not in p.parts]
    out += [root / t for t in SOURCE_TOP if (root / t).is_file()]
    return sorted(out, key=lambda p: p.relative_to(root).as_posix())


def match_rule(rel):
    low = rel.lower()
    if any(fnmatch.fnmatchcase(low, pat) for pat in FORBIDDEN):
        return None
    for pat, key, lic in RULES:
        if fnmatch.fnmatchcase(low, pat):
            return key, lic
    return None


def verification_code(files):
    joined = "".join(sorted(next(c["checksumValue"] for c in f["checksums"] if c["algorithm"] == "SHA1") for f in files))
    return {"packageVerificationCodeValue": hashlib.sha1(joined.encode("ascii")).hexdigest()}


def build(root, package_dir, created):
    b = Builder()
    deps = json.loads((root / "docs" / "licenses" / "dependencies.json").read_text(encoding="utf-8"))
    version = project_version(root)
    runtime = {d["name"]: d for d in deps.get("runtime", [])}

    # (b) repository MIT source
    src_pkg = b.add_package("midigenesis-source", "MidiGenesis", version, "MIT", "NOASSERTION",
                            PACKAGES["midigenesis"]["supplier"], purpose="SOURCE",
                            comment="Original MidiGenesis source, MIT (LICENSE). Vendored algorithms are original "
                                    "implementations: " + "; ".join(v["name"] for v in deps.get("vendored_code", [])))
    b.relate("SPDXRef-DOCUMENT", "DESCRIBES", src_pkg["SPDXID"])
    for p in source_files(root):
        rel = p.relative_to(root).as_posix()
        text = p.read_text(encoding="utf-8", errors="replace")
        foreign = rel != "LICENSE" and FOREIGN_LICENSE.search(text)
        if foreign:
            b.unresolved.append((rel, f"third-party license text in source: '{foreign.group(0)}'"))
            b.add_file(p, "./" + rel, "NOASSERTION", src_pkg, comment="UNRESOLVED: third-party license text found")
        else:
            b.add_file(p, "./" + rel, "MIT", src_pkg)

    # (a) dependencies.json: build/development tools (not shipped); runtime entries are emitted below.
    for t in deps.get("build_tools", []):
        tp = b.add_package("tool-" + t["name"], t["name"], t.get("verified"), b.free_text_license(t["license"]),
                           "NOASSERTION", comment="Not shipped. Scope: " + t.get("scope", ""))
        b.relate(tp["SPDXID"], "BUILD_TOOL_OF" if t.get("scope") == "build" else "DEV_TOOL_OF", src_pkg["SPDXID"])

    # Runtime packages: Qt and VC++ always (declared dependencies), FFmpeg/SQLite only when shipped.
    qt_ver = runtime.get("Qt", {}).get("verified", "NOASSERTION")
    made = {}

    def runtime_pkg(key):
        if key in made:
            return made[key]
        meta = dict(PACKAGES[key])
        ver = {"qt": qt_ver, "msvc": runtime.get("Microsoft Visual C++ Redistributable", {}).get("verified"),
               # As shipped with Qt 6.11.1: FFmpeg version from the DLL version strings ("n7.1.3", "LGPL version
               # 2.1 or later", no gpl/nonfree configure flags); SQLite version from Qt's qtsql attribution page.
               "ffmpeg": "7.1.3 (as shipped with Qt " + qt_ver + ")", "sqlite": "3.53.0 (as shipped with Qt " + qt_ver + ")",
               "midigenesis": version}.get(key)
        comment = meta.get("comment")
        if key == "qt" and "Qt" in runtime:
            comment = f"Modules linked: {', '.join(runtime['Qt'].get('modules', []))}. {runtime['Qt'].get('license', '')}"
        if key == "midigenesis":
            pkg = b.add_package("midigenesis-binary", meta["name"] + " (binary package)", ver, meta["license"],
                                meta["download"], meta["supplier"], purpose="APPLICATION")
            b.relate("SPDXRef-DOCUMENT", "DESCRIBES", pkg["SPDXID"])
            b.relate(pkg["SPDXID"], "GENERATED_FROM", src_pkg["SPDXID"])
        else:
            pkg = b.add_package(key, meta["name"], ver, meta["license"], meta["download"], meta["supplier"], comment,
                                purpose="LIBRARY")
            b.relate(src_pkg["SPDXID"], "DEPENDS_ON" if key in ("qt", "msvc") else "OTHER", pkg["SPDXID"])
        made[key] = pkg
        return pkg

    runtime_pkg("qt")
    runtime_pkg("msvc")

    # models/manifests: nothing unapproved may be bundled or carry files.
    for mf in sorted((root / "models" / "manifests").glob("*.json")) if (root / "models" / "manifests").is_dir() else []:
        data = json.loads(mf.read_text(encoding="utf-8"))
        for e in data.get("entries", []) + data.get("soundfonts", []):
            status = (e.get("approval") or {}).get("status")
            if (e.get("bundled") or e.get("files")) and status != "approved":
                b.unresolved.append((f"{mf.relative_to(root).as_posix()}:{e.get('name')}",
                                     f"manifest entry is bundled/has files but approval is '{status}'"))

    # (c) installed package tree
    if package_dir is not None:
        files = sorted((p for p in package_dir.rglob("*") if p.is_file()), key=lambda p: p.relative_to(package_dir).as_posix())
        for p in files:
            rel = p.relative_to(package_dir).as_posix()
            hit = match_rule(rel)
            if hit is None:
                b.unresolved.append((rel, "shipped file has no license mapping"))
                b.add_file(p, "./package/" + rel, "NOASSERTION", None,
                           comment="UNRESOLVED: no license mapping; hold distribution until reviewed")
            else:
                key, lic = hit
                owner = runtime_pkg(key)
                if lic.endswith(SQLITE):
                    runtime_pkg("sqlite")
                b.add_file(p, "./package/" + rel, lic, owner)

    for pkg in b.packages:
        fl = pkg.pop("_files", None)
        if fl:
            pkg["packageVerificationCode"] = verification_code(fl)
            pkg["hasFiles"] = [f["SPDXID"] for f in fl]

    digest = hashlib.sha256(json.dumps([b.packages, b.files], sort_keys=True).encode("utf-8")).hexdigest()[:32]
    doc = {
        "spdxVersion": "SPDX-2.3",
        "dataLicense": "CC0-1.0",
        "SPDXID": "SPDXRef-DOCUMENT",
        "name": f"MidiGenesis-{version}" + ("-package" if package_dir is not None else "-source"),
        "documentNamespace": f"https://spdx.org/spdxdocs/midigenesis-{version}-{digest}",
        "creationInfo": {"created": created, "creators": ["Tool: midigenesis-sbom.py-1"],
                         "comment": "License facts only; not legal advice."},
        "packages": b.packages,
        "files": b.files,
        "relationships": b.relationships,
        "hasExtractedLicensingInfos": [b.extracted[k] for k in sorted(b.extracted)],
    }
    return doc, b.unresolved


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    ap.add_argument("--root", type=Path, default=DEFAULT_ROOT, help="repository root (default: this checkout)")
    ap.add_argument("--package", type=Path, help="installed package tree to inventory (e.g. build/stage)")
    ap.add_argument("--out", type=Path, default=Path("sbom.spdx.json"), help="SPDX JSON output path")
    ap.add_argument("--created", help="creation timestamp (ISO 8601 UTC); default: now")
    a = ap.parse_args(argv)
    if a.package is not None and not a.package.is_dir():
        print(f"error: package directory not found: {a.package}")
        return 2
    created = a.created or datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    doc, unresolved = build(a.root.resolve(), a.package.resolve() if a.package else None, created)
    a.out.parent.mkdir(parents=True, exist_ok=True)
    a.out.write_text(json.dumps(doc, indent=2, sort_keys=False) + "\n", encoding="utf-8")
    print(f"SBOM {a.out}: {len(doc['packages'])} packages, {len(doc['files'])} files, {len(unresolved)} unresolved")
    if unresolved:
        print("UNRESOLVED (no license mapping or failed review):")
        for item, why in unresolved:
            print(f"  {item}: {why}")
        print("HOLD DISTRIBUTION: resolve every item above (owner review, notice entry, license rule) or remove it from the package.")
        return 1
    print("No unresolved items: every inventoried file maps to a license rule. License facts only; "
          "this does not clear notice/source-offer obligations (see docs/licenses/review-register.md).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
