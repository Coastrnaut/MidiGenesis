"""Complete Qt third-party attribution page for the Windows package (owner decision OD-3, 2026-12-01: "Generate full
page"). Standard library only, offline.

Usage:
  python -I scripts/qt_attribution.py generate --qt-docs <Qt>/Docs/Qt-6.11.1 --package <install-prefix> [--out FILE]
  python -I scripts/qt_attribution.py check --package <install-prefix> [--attribution FILE] [--qt-docs DIR]

generate: reads the deployed release tree (every bin/Qt6*.dll, the FFmpeg DLLs that Qt Multimedia deploys and every
plugins/**/*.dll), maps each file to its Qt documentation module, and writes one self-contained HTML page with every
third-party attribution page of those modules from the installed Qt documentation: component name and version, where
Qt uses it, the copyright notices and the full license texts. A machine-readable record (shipped files, modules,
components, SHA-256 of each source page) is embedded as JSON. An unknown Qt file, or a source page without a license
text, refuses generation (nothing is written), so a new module or plugin always needs a review.
Default output: <package>/share/midigenesis/licenses/Qt-third-party-attributions.html.

check: refuses a missing page, a shipped Qt DLL or plugin that the page does not list, a listed file that is not
shipped, a module whose components are missing, or a component section without license text. With --qt-docs it also
refuses a page that no longer matches the documentation (a page added, removed or changed).

Exit 0: no problems. Exit 1: problems. Exit 2: usage or unreadable input. License facts only; not legal advice.
"""
import argparse
import hashlib
import html
import json
import re
import sys
from pathlib import Path

OUT_REL = "share/midigenesis/licenses/Qt-third-party-attributions.html"
SCHEMA = "midigenesis.qt-attribution"

MODULE_NAMES = {
    "qtcore": "Qt Core", "qtgui": "Qt GUI", "qtwidgets": "Qt Widgets", "qtnetwork": "Qt Network",
    "qtmultimedia": "Qt Multimedia", "qtsql": "Qt SQL", "qtsvg": "Qt SVG", "qtopengl": "Qt OpenGL",
    "qtconcurrent": "Qt Concurrent", "qtxml": "Qt XML", "qtprintsupport": "Qt Print Support",
}
# bin/Qt6<Name>.dll -> (documentation module, module display name)
QT_DLLS = {
    "qt6core": ("qtcore", "Qt Core"), "qt6gui": ("qtgui", "Qt GUI"), "qt6widgets": ("qtwidgets", "Qt Widgets"),
    "qt6network": ("qtnetwork", "Qt Network"), "qt6multimedia": ("qtmultimedia", "Qt Multimedia"),
    "qt6sql": ("qtsql", "Qt SQL"), "qt6svg": ("qtsvg", "Qt SVG"), "qt6opengl": ("qtopengl", "Qt OpenGL"),
    "qt6openglwidgets": ("qtopengl", "Qt OpenGL Widgets"), "qt6concurrent": ("qtconcurrent", "Qt Concurrent"),
    "qt6xml": ("qtxml", "Qt XML"), "qt6printsupport": ("qtprintsupport", "Qt Print Support"),
}
# FFmpeg DLLs deployed with the Qt Multimedia FFmpeg backend.
FFMPEG_DLL = re.compile(r"^(avcodec|avformat|avutil|swresample|swscale)-\d+\.dll$", re.I)
# plugins/<directory>/<basename> -> documentation module ("*" = any plugin in that directory).
PLUGINS = {
    ("platforms", "*"): "qtgui", ("generic", "*"): "qtgui", ("styles", "*"): "qtwidgets",
    ("imageformats", "qgif"): "qtgui", ("imageformats", "qico"): "qtgui", ("imageformats", "qjpeg"): "qtgui",
    ("imageformats", "qpng"): "qtgui", ("imageformats", "qsvg"): "qtsvg", ("iconengines", "qsvgicon"): "qtsvg",
    ("multimedia", "ffmpegmediaplugin"): "qtmultimedia", ("multimedia", "windowsmediaplugin"): "qtmultimedia",
    ("networkinformation", "*"): "qtnetwork", ("tls", "*"): "qtnetwork", ("sqldrivers", "qsqlite"): "qtsql",
}
ALLOWED_TAGS = {"p", "pre", "ul", "ol", "li", "code", "b", "i", "em", "strong", "br", "a"}
NON_LICENSE_PARA = re.compile(r"sources can be found|Project Homepage|upstream version", re.I)


class InputError(Exception):
    pass


def is_qt_file(rel):
    parts = rel.split("/")
    name = parts[-1].lower()
    if len(parts) == 2 and parts[0] == "bin":
        return (name.startswith("qt6") and name.endswith(".dll")) or bool(FFMPEG_DLL.match(name))
    return parts[0] == "plugins" and name.endswith(".dll")


def shipped_qt_files(root):
    root = Path(root)
    return sorted(p.relative_to(root).as_posix() for p in root.rglob("*.dll") if p.is_file() and is_qt_file(p.relative_to(root).as_posix()))


def classify(rel):
    """(documentation module, Qt module display name) for a shipped Qt file, or None when unknown."""
    parts = rel.split("/")
    name = parts[-1].lower()
    if parts[0] == "bin":
        if FFMPEG_DLL.match(name):
            return ("qtmultimedia", "Qt Multimedia (FFmpeg backend)")
        return QT_DLLS.get(name[:-4])
    if parts[0] == "plugins" and len(parts) == 3:
        base = name[:-4]
        module = PLUGINS.get((parts[1], base)) or PLUGINS.get((parts[1], "*"))
        if module:
            return (module, MODULE_NAMES[module] + " plugin")
    return None


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def sanitize(fragment):
    """Keep simple text markup; external links stay links, relative documentation links become plain text."""
    fragment = re.sub(r"<span id=\"[^\"]*\"></span>", "", fragment)

    def tag(m):
        closing, name, attrs = m.group(1), m.group(2).lower(), m.group(3)
        if name not in ALLOWED_TAGS:
            return ""
        if name == "a":
            if closing:
                return "</a>"
            href = re.search(r"href=\"(https?://[^\"]+)\"", attrs)
            return f"<a href=\"{href.group(1)}\">" if href else "<a>"
        return f"<{closing}{name}>"

    fragment = re.sub(r"<(/?)([A-Za-z][A-Za-z0-9]*)([^>]*)>", tag, fragment)
    return re.sub(r"<a>(.*?)</a>", r"\1", fragment, flags=re.S).strip()


def parse_page(path):
    data = path.read_bytes()
    text = data.decode("utf-8")
    title = re.search(r"<h1 class=\"title\">(.*?)</h1>", text, re.S)
    body = re.search(r"<div class=\"descr\" id=\"details\">(.*?)</div>\s*<!-- @@@", text, re.S)
    if not title or not body:
        raise InputError(f"{path.name}: no title or description block")
    content = body.group(1)
    pres = re.findall(r"<pre[^>]*>(.*?)</pre>", content, re.S)
    if not pres or not any(p.strip() for p in pres):
        raise InputError(f"{path.name}: no license text")
    license_name = None
    for m in re.finditer(r"<p>((?:(?!</p>).)*)</p>\s*<pre", content, re.S):
        para = re.sub(r"<[^>]+>", "", m.group(1))
        if not NON_LICENSE_PARA.search(para):
            license_name = html.unescape(para).strip()
            break
    if not license_name:
        raise InputError(f"{path.name}: no license statement followed by a license text")
    return {"title": html.unescape(re.sub(r"<[^>]+>", "", title.group(1))).strip(), "license": license_name,
            "body": sanitize(content), "sha256": sha256_bytes(data)}


def module_pages(docs, module):
    d = Path(docs) / module
    return sorted(d.glob(f"{module}-attribution-*.html")) if d.is_dir() else []


def component_id(module, page_name):
    return module + "-" + page_name[len(module) + len("-attribution-"):-len(".html")]


def generate(docs, package, out=None, qt_version=None):
    docs, package = Path(docs), Path(package)
    if not docs.is_dir():
        raise InputError(f"Qt documentation directory not found: {docs}")
    if not package.is_dir():
        raise InputError(f"package directory not found: {package}")
    if not qt_version:
        m = re.match(r"Qt-(\d+\.\d+\.\d+)$", docs.name)
        if not m:
            raise InputError("cannot read the Qt version from the documentation directory name; pass --qt-version")
        qt_version = m.group(1)
    shipped, unknown = [], []
    for rel in shipped_qt_files(package):
        c = classify(rel)
        if c is None:
            unknown.append(rel)
        else:
            shipped.append({"path": rel, "qt_module": c[1], "doc_module": c[0]})
    if unknown:
        raise InputError("no attribution mapping for shipped Qt file(s): " + ", ".join(unknown) + " (review and extend scripts/qt_attribution.py)")
    if not shipped:
        raise InputError(f"no Qt DLLs or plugins found under {package}")
    modules = sorted({s["doc_module"] for s in shipped})
    components, module_counts = [], {}
    for module in modules:
        if not (docs / module).is_dir():
            raise InputError(f"no documentation for module {module} in {docs}")
        pages = module_pages(docs, module)
        module_counts[module] = len(pages)
        for p in pages:
            info = parse_page(p)
            components.append({"id": component_id(module, p.name), "module": module, "page": f"{module}/{p.name}", **info})
    record = {"schema": SCHEMA, "version": 1, "qt_version": qt_version, "docs": f"Docs/Qt-{qt_version}",
              "shipped": shipped, "modules": {m: {"name": MODULE_NAMES.get(m, m), "pages": module_counts[m]} for m in modules},
              "components": [{k: c[k] for k in ("id", "module", "page", "title", "license", "sha256")} for c in components]}
    out = Path(out) if out else package / OUT_REL
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(render(record, components), encoding="utf-8", newline="\n")
    return record, out


def render(record, components):
    e = html.escape
    v = record["qt_version"]
    by_module = {}
    for c in components:
        by_module.setdefault(c["module"], []).append(c)
    rows = []
    for s in record["shipped"]:
        links = ", ".join(f"<a href=\"#{c['id']}\">{e(c['title'])}</a>" for c in by_module.get(s["doc_module"], []))
        rows.append(f"<tr><td><code>{e(s['path'])}</code></td><td>{e(s['qt_module'])}</td><td>{links or 'none listed by Qt'}</td></tr>")
    mods = []
    for m, info in record["modules"].items():
        note = f"{info['pages']} third-party component(s)" if info["pages"] else "the Qt documentation lists no third-party components for this module"
        mods.append(f"<li>{e(info['name'])} (<code>{e(m)}</code>): {note}</li>")
    sections = []
    for c in components:
        sections.append(f"<section class=\"component\" id=\"{c['id']}\">\n<h3>{e(c['title'])}</h3>\n"
                        f"<p class=\"meta\">{e(MODULE_NAMES.get(c['module'], c['module']))}; license: {e(c['license'])}; source page: "
                        f"<code>{e(record['docs'])}/{e(c['page'])}</code></p>\n{c['body']}\n</section>")
    data = json.dumps(record, indent=1, sort_keys=True).replace("</", "<\\/")
    return f"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>Qt {e(v)} third-party attributions - MidiGenesis</title>
<style>
body {{ font-family: Segoe UI, Arial, sans-serif; max-width: 60rem; margin: 1rem auto; padding: 0 1rem; color: #1b1b1b; background: #fff; }}
table {{ border-collapse: collapse; width: 100%; }} td, th {{ border: 1px solid #bbb; padding: .25rem .5rem; text-align: left; vertical-align: top; }}
pre {{ white-space: pre-wrap; background: #f4f4f4; padding: .5rem; font-size: .85rem; }} section.component {{ border-top: 1px solid #bbb; margin-top: 1.5rem; }}
.meta {{ color: #444; font-size: .9rem; }}
</style>
</head>
<body>
<h1>Qt {e(v)} third-party attributions</h1>
<p>This page lists every third-party component that Qt {e(v)} documents for the Qt modules and plugins shipped in this
MidiGenesis package, with the copyright notices and full license texts. It was generated from the deployed release
tree and the Qt {e(v)} documentation installed with Qt (per-module "attribution" pages), without changes to the
notices or license texts. Qt itself is licensed under the LGPL version 3 (see
<code>Qt-LICENSE-LGPL3-GPL3.txt</code> next to this file); FFmpeg under the LGPL 2.1 or later (see
<code>FFmpeg-LGPL-2.1-or-later.txt</code>). The text taken from the Qt documentation is Copyright The Qt Company Ltd.
and its contributors, licensed under the GNU Free Documentation License 1.3 (see <code>GNU-FDL-1.3.txt</code>).
See also <code>THIRD_PARTY_NOTICES.md</code> in the parent folder.</p>
<h2>Shipped Qt files</h2>
<table>
<tr><th>File</th><th>Qt module</th><th>Third-party components in the module</th></tr>
{chr(10).join(rows)}
</table>
<h2>Modules</h2>
<ul>
{chr(10).join(mods)}
</ul>
<h2>Components</h2>
{chr(10).join(sections)}
<script type="application/json" id="mg-qt-attribution">
{data}
</script>
</body>
</html>
"""


def read_record(text):
    m = re.search(r"<script type=\"application/json\" id=\"mg-qt-attribution\">\s*(.*?)\s*</script>", text, re.S)
    if not m:
        raise InputError("no embedded attribution record")
    try:
        record = json.loads(m.group(1).replace("<\\/", "</"))
    except ValueError as err:
        raise InputError(f"unreadable attribution record: {err}")
    if record.get("schema") != SCHEMA:
        raise InputError("wrong attribution record schema")
    return record


def check(package, attribution=None, qt_docs=None):
    """Problems (list of strings) for an installed package tree; empty when the attribution page covers it."""
    package = Path(package)
    path = Path(attribution) if attribution else package / OUT_REL
    if not path.is_file():
        return [f"missing {OUT_REL if not attribution else path.name}: run scripts/qt_attribution.py generate (Qt-third-party-attributions.html)"]
    text = path.read_text(encoding="utf-8")
    try:
        record = read_record(text)
    except InputError as err:
        return [f"Qt-third-party-attributions.html: {err}"]
    problems = []
    listed = {s["path"]: s for s in record.get("shipped", [])}
    actual = shipped_qt_files(package)
    for rel in actual:
        if rel not in listed:
            problems.append(f"shipped Qt file not covered by the attribution page: {rel}")
    for rel in sorted(set(listed) - set(actual)):
        problems.append(f"attribution page lists a file that is not shipped: {rel}")
    modules = record.get("modules", {})
    for s in listed.values():
        if s.get("doc_module") not in modules:
            problems.append(f"module {s.get('doc_module')} of {s['path']} missing from the attribution page")
    comps = record.get("components", [])
    for m, info in modules.items():
        n = sum(1 for c in comps if c.get("module") == m)
        if n != info.get("pages"):
            problems.append(f"module {m}: {n} component(s) recorded, {info.get('pages')} expected")
    for c in comps:
        sec = re.search(r"<section class=\"component\" id=\"" + re.escape(c["id"]) + r"\">(.*?)</section>", text, re.S)
        if not sec:
            problems.append(f"component section missing: {c['id']}")
        elif not re.search(r"<pre>\s*\S", sec.group(1)):
            problems.append(f"component {c['id']} has no license text")
    if qt_docs:
        docs = Path(qt_docs)
        recorded = {c["page"]: c for c in comps}
        for m in modules:
            for p in module_pages(docs, m):
                key = f"{m}/{p.name}"
                if key not in recorded:
                    problems.append(f"documentation page not in the attribution page: {p.name}")
                elif sha256_bytes(p.read_bytes()) != recorded[key]["sha256"]:
                    problems.append(f"documentation page changed since generation: {p.name}")
            names = {f"{m}/{p.name}" for p in module_pages(docs, m)}
            for key in sorted(k for k in recorded if k.startswith(m + "/") and k not in names):
                problems.append(f"attribution page records a documentation page that no longer exists: {key}")
    return problems


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    g = sub.add_parser("generate")
    g.add_argument("--qt-docs", required=True)
    g.add_argument("--package", required=True)
    g.add_argument("--out")
    g.add_argument("--qt-version")
    c = sub.add_parser("check")
    c.add_argument("--package", required=True)
    c.add_argument("--attribution")
    c.add_argument("--qt-docs")
    a = ap.parse_args(argv)
    try:
        if a.cmd == "generate":
            record, out = generate(a.qt_docs, a.package, a.out, a.qt_version)
            print(f"wrote {out.name}: {len(record['shipped'])} shipped Qt files, {len(record['modules'])} modules, "
                  f"{len(record['components'])} components")
            return 0
        problems = check(a.package, a.attribution, a.qt_docs)
    except InputError as err:
        print("ERROR:", err)
        return 2
    for p in problems:
        print("FAIL:", p)
    if problems:
        return 1
    n = len(shipped_qt_files(a.package))
    print(f"OK: {n} shipped Qt files covered" + (", pages match the Qt documentation" if a.qt_docs else ""))
    return 0


if __name__ == "__main__":
    sys.exit(main())
