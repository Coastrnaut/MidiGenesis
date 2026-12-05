// qt-attribution (CTest governance.qt_attribution, MG-856, R6-281; was scripts/qt_attribution.py, owner decision OD-3,
// 2026-12-01 "Generate full page"): the complete Qt third-party attribution page of the Windows package.
//   mg_repo_check qt-attribution generate --qt-docs <Qt>/Docs/Qt-6.11.1 --package <install-prefix> [--out FILE]
//                                         [--qt-version V]
//   mg_repo_check qt-attribution check --package <install-prefix> [--attribution FILE] [--qt-docs DIR]
//   mg_repo_check qt-attribution --self-test | --plant DIR
// generate reads the deployed tree (every bin/Qt6*.dll, the FFmpeg DLLs Qt Multimedia deploys and every
// plugins/**/*.dll), maps each file to its Qt documentation module and writes one self-contained HTML page with every
// third-party attribution page of those modules from the installed Qt documentation (component, where Qt uses it,
// copyright notices, full license texts) plus an embedded JSON record (shipped files, modules, components, SHA-256 of
// each source page). An unknown Qt file or a source page without a license text refuses generation (nothing is
// written). check refuses a missing page, an uncovered shipped Qt file, a listed file that is not shipped, a missing
// module or component section, a component without license text and, with --qt-docs, a page added, removed or changed.
// The install step runs generate through cmake/qt_attribution.cmake (install(CODE)), so packaging needs no Python.
// Output is byte-identical to the former Python tool. Exit 0 no problems, 1 problems, 2 usage or unreadable input.
// License facts only; not legal advice.
#include <iostream>
#include <map>
#include <set>

#include "checks/release_util.h"

namespace mg::repo_check {
namespace {

namespace fs = std::filesystem;
using rel::ReleaseCase;

constexpr const char* kOutRel = "share/midigenesis/licenses/Qt-third-party-attributions.html";
constexpr const char* kSchema = "midigenesis.qt-attribution";

const std::map<std::string, std::string>& moduleNames() {
    static const std::map<std::string, std::string> m = {
        {"qtcore", "Qt Core"}, {"qtgui", "Qt GUI"}, {"qtwidgets", "Qt Widgets"}, {"qtnetwork", "Qt Network"},
        {"qtmultimedia", "Qt Multimedia"}, {"qtsql", "Qt SQL"}, {"qtsvg", "Qt SVG"}, {"qtopengl", "Qt OpenGL"},
        {"qtconcurrent", "Qt Concurrent"}, {"qtxml", "Qt XML"}, {"qtprintsupport", "Qt Print Support"}};
    return m;
}

std::string moduleName(const std::string& m) {
    const auto it = moduleNames().find(m);
    return it == moduleNames().end() ? m : it->second;
}

// bin/Qt6<Name>.dll -> (documentation module, module display name)
const std::map<std::string, std::pair<std::string, std::string>>& qtDlls() {
    static const std::map<std::string, std::pair<std::string, std::string>> m = {
        {"qt6core", {"qtcore", "Qt Core"}}, {"qt6gui", {"qtgui", "Qt GUI"}}, {"qt6widgets", {"qtwidgets", "Qt Widgets"}},
        {"qt6network", {"qtnetwork", "Qt Network"}}, {"qt6multimedia", {"qtmultimedia", "Qt Multimedia"}},
        {"qt6sql", {"qtsql", "Qt SQL"}}, {"qt6svg", {"qtsvg", "Qt SVG"}}, {"qt6opengl", {"qtopengl", "Qt OpenGL"}},
        {"qt6openglwidgets", {"qtopengl", "Qt OpenGL Widgets"}}, {"qt6concurrent", {"qtconcurrent", "Qt Concurrent"}},
        {"qt6xml", {"qtxml", "Qt XML"}}, {"qt6printsupport", {"qtprintsupport", "Qt Print Support"}}};
    return m;
}

// plugins/<directory>/<basename> -> documentation module ("*" = any plugin in that directory).
const std::map<std::pair<std::string, std::string>, std::string>& plugins() {
    static const std::map<std::pair<std::string, std::string>, std::string> m = {
        {{"platforms", "*"}, "qtgui"}, {{"generic", "*"}, "qtgui"}, {{"styles", "*"}, "qtwidgets"},
        {{"imageformats", "qgif"}, "qtgui"}, {{"imageformats", "qico"}, "qtgui"}, {{"imageformats", "qjpeg"}, "qtgui"},
        {{"imageformats", "qpng"}, "qtgui"}, {{"imageformats", "qsvg"}, "qtsvg"}, {{"iconengines", "qsvgicon"}, "qtsvg"},
        {{"multimedia", "ffmpegmediaplugin"}, "qtmultimedia"}, {{"multimedia", "windowsmediaplugin"}, "qtmultimedia"},
        {{"networkinformation", "*"}, "qtnetwork"}, {{"tls", "*"}, "qtnetwork"}, {{"sqldrivers", "qsqlite"}, "qtsql"}};
    return m;
}

struct InputError {
    std::string what;
};

// ^(avcodec|avformat|avutil|swresample|swscale)-\d+\.dll$ on a lower-cased name
bool ffmpegDll(const std::string& lower) {
    for (const char* p : {"avcodec-", "avformat-", "avutil-", "swresample-", "swscale-"}) {
        const std::string pre(p);
        if (lower.rfind(pre, 0) != 0 || lower.size() < pre.size() + 5) continue;
        if (lower.substr(lower.size() - 4) != ".dll") continue;
        const std::string digits = lower.substr(pre.size(), lower.size() - pre.size() - 4);
        if (!digits.empty() && std::all_of(digits.begin(), digits.end(), [](char c) { return c >= '0' && c <= '9'; })) return true;
    }
    return false;
}

std::vector<std::string> parts(const std::string& rel) {
    std::vector<std::string> out;
    std::size_t i = 0;
    while (true) {
        const auto j = rel.find('/', i);
        out.push_back(rel.substr(i, j == std::string::npos ? std::string::npos : j - i));
        if (j == std::string::npos) break;
        i = j + 1;
    }
    return out;
}

bool isQtFile(const std::string& rel) {
    const auto p = parts(rel);
    const std::string name = py::lowerAscii(p.back());
    const bool dll = name.size() >= 4 && name.substr(name.size() - 4) == ".dll";
    if (p.size() == 2 && p[0] == "bin") return (name.rfind("qt6", 0) == 0 && dll) || ffmpegDll(name);
    return p[0] == "plugins" && dll;
}

// sorted(posix paths of root.rglob("*.dll") that are Qt files); the glob is case-insensitive on Windows.
std::vector<std::string> shippedQtFiles(const fs::path& root) {
    std::vector<std::string> out;
    for (const auto& r : rel::walkRel(root)) {
        const std::string name = parts(r).back();
        const std::string cmp = rel::windowsHost() ? py::lowerAscii(name) : name;
        if (cmp.size() >= 4 && cmp.substr(cmp.size() - 4) == ".dll" && isQtFile(r)) out.push_back(r);
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::optional<std::pair<std::string, std::string>> classify(const std::string& rel) {
    const auto p = parts(rel);
    const std::string name = py::lowerAscii(p.back());
    if (p[0] == "bin") {
        if (ffmpegDll(name)) return std::make_pair(std::string("qtmultimedia"), std::string("Qt Multimedia (FFmpeg backend)"));
        const auto it = qtDlls().find(name.substr(0, name.size() - 4));
        if (it == qtDlls().end()) return std::nullopt;
        return it->second;
    }
    if (p[0] == "plugins" && p.size() == 3) {
        const std::string base = name.substr(0, name.size() - 4);
        auto it = plugins().find({p[1], base});
        if (it == plugins().end()) it = plugins().find({p[1], "*"});
        if (it != plugins().end()) return std::make_pair(it->second, moduleName(it->second) + " plugin");
    }
    return std::nullopt;
}

// ---- scanners that reproduce the Python regular expressions
// Length in bytes of the Python \s character at pos (0 when none).
std::size_t wsLen(std::string_view s, std::size_t pos) {
    if (pos >= s.size()) return 0;
    const auto c = static_cast<unsigned char>(s[pos]);
    int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
    if (pos + static_cast<std::size_t>(n) > s.size()) return 0;
    const auto cps = py::codepoints(s.substr(pos, static_cast<std::size_t>(n)));
    return !cps.empty() && py::isSpace(cps[0]) ? static_cast<std::size_t>(n) : 0;
}

std::size_t skipWs(std::string_view s, std::size_t pos) {
    while (std::size_t n = wsLen(s, pos)) pos += n;
    return pos;
}

// re.sub(r"<[^>]+>", "", s)
std::string stripTags(std::string_view s) {
    std::string out;
    std::size_t i = 0;
    while (i < s.size()) {
        if (s[i] == '<' && i + 1 < s.size() && s[i + 1] != '>') {
            const auto k = s.find('>', i + 1);
            if (k != std::string_view::npos) {
                i = k + 1;
                continue;
            }
        }
        out += s[i++];
    }
    return out;
}

bool isAlpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
bool isAlnum(char c) { return isAlpha(c) || (c >= '0' && c <= '9'); }

// Keep simple text markup; external links stay links, relative documentation links become plain text.
std::string sanitize(std::string_view fragment) {
    static const std::set<std::string> allowed = {"p", "pre", "ul", "ol", "li", "code", "b", "i", "em", "strong", "br", "a"};
    // 1. <span id="[^"]*"></span> removed
    std::string a;
    for (std::size_t i = 0; i < fragment.size();) {
        if (fragment.compare(i, 10, "<span id=\"") == 0) {
            const auto q = fragment.find('"', i + 10);
            if (q != std::string_view::npos && fragment.compare(q, 9, "\"></span>") == 0) {
                i = q + 9;
                continue;
            }
        }
        a += fragment[i++];
    }
    // 2. tags: <(/?)([A-Za-z][A-Za-z0-9]*)([^>]*)>
    std::string b;
    for (std::size_t i = 0; i < a.size();) {
        if (a[i] == '<') {
            std::size_t j = i + 1;
            const bool closing = j < a.size() && a[j] == '/';
            if (closing) ++j;
            if (j < a.size() && isAlpha(a[j])) {
                std::size_t e = j + 1;
                while (e < a.size() && isAlnum(a[e])) ++e;
                const auto k = a.find('>', e);
                if (k != std::string::npos) {
                    const std::string name = py::lowerAscii(std::string_view(a).substr(j, e - j));
                    const std::string attrs = a.substr(e, k - e);
                    if (allowed.count(name)) {
                        if (name == "a") {
                            if (closing) b += "</a>";
                            else {
                                std::string href;
                                for (std::size_t h = attrs.find("href=\""); h != std::string::npos; h = attrs.find("href=\"", h + 1)) {
                                    const std::size_t v = h + 6;
                                    std::size_t schemeEnd = std::string::npos;
                                    if (attrs.compare(v, 7, "http://") == 0) schemeEnd = v + 7;
                                    else if (attrs.compare(v, 8, "https://") == 0) schemeEnd = v + 8;
                                    if (schemeEnd == std::string::npos) continue;
                                    const auto q = attrs.find('"', schemeEnd);
                                    if (q == std::string::npos || q == schemeEnd) continue;
                                    href = attrs.substr(v, q - v);
                                    break;
                                }
                                b += href.empty() ? std::string("<a>") : "<a href=\"" + href + "\">";
                            }
                        } else {
                            b += "<" + std::string(closing ? "/" : "") + name + ">";
                        }
                    }
                    i = k + 1;
                    continue;
                }
            }
        }
        b += a[i++];
    }
    // 3. <a>(.*?)</a> -> inner text
    std::string c;
    std::size_t i = 0;
    while (i < b.size()) {
        const auto o = b.find("<a>", i);
        if (o == std::string::npos) break;
        const auto e = b.find("</a>", o + 3);
        if (e == std::string::npos) break;
        c += b.substr(i, o - i);
        c += b.substr(o + 3, e - o - 3);
        i = e + 4;
    }
    c += b.substr(i);
    return py::strip(c);
}

struct Component {
    std::string id, module, page, title, license, body, sha256;
};

// re.search(r"(?i)sources can be found|Project Homepage|upstream version", para)
bool nonLicensePara(const std::string& para) {
    return rel::findIcase(para, "sources can be found") != std::string::npos ||
           rel::findIcase(para, "project homepage") != std::string::npos ||
           rel::findIcase(para, "upstream version") != std::string::npos;
}

Component parsePage(const fs::path& path) {
    const std::string name = utf8(path.filename());
    const auto data = rel::readBytes(path);
    if (!data) throw InputError{name + ": cannot be read"};
    const std::string& text = *data;
    // <h1 class="title">(.*?)</h1>
    std::optional<std::string> title;
    if (const auto t = text.find("<h1 class=\"title\">"); t != std::string::npos) {
        const auto e = text.find("</h1>", t + 18);
        if (e != std::string::npos) title = text.substr(t + 18, e - t - 18);
    }
    // <div class="descr" id="details">(.*?)</div>\s*<!-- @@@
    std::optional<std::string> body;
    const std::string open = "<div class=\"descr\" id=\"details\">";
    for (auto o = text.find(open); o != std::string::npos && !body; o = text.find(open, o + 1)) {
        for (auto d = text.find("</div>", o + open.size()); d != std::string::npos; d = text.find("</div>", d + 1)) {
            const auto after = skipWs(text, d + 6);
            if (text.compare(after, 8, "<!-- @@@") == 0) {
                body = text.substr(o + open.size(), d - o - open.size());
                break;
            }
        }
    }
    if (!title || !body) throw InputError{name + ": no title or description block"};
    const std::string& content = *body;
    // findall(r"<pre[^>]*>(.*?)</pre>")
    bool anyText = false;
    for (std::size_t i = 0; i < content.size();) {
        const auto p = content.find("<pre", i);
        if (p == std::string::npos) break;
        const auto gt = content.find('>', p + 4);
        if (gt == std::string::npos) break;
        const auto e = content.find("</pre>", gt + 1);
        if (e == std::string::npos) {
            i = p + 1;
            continue;
        }
        if (!py::strip(std::string_view(content).substr(gt + 1, e - gt - 1)).empty()) anyText = true;
        i = e + 6;
    }
    if (!anyText) throw InputError{name + ": no license text"};
    // finditer(r"<p>((?:(?!</p>).)*)</p>\s*<pre")
    std::optional<std::string> license;
    for (std::size_t i = 0; i < content.size() && !license;) {
        const auto p = content.find("<p>", i);
        if (p == std::string::npos) break;
        const auto e = content.find("</p>", p + 3);
        if (e == std::string::npos) break;
        const auto after = skipWs(content, e + 4);
        if (content.compare(after, 4, "<pre") != 0) {
            i = p + 1;
            continue;
        }
        const std::string para = stripTags(std::string_view(content).substr(p + 3, e - p - 3));
        if (!nonLicensePara(para)) license = py::strip(rel::htmlUnescape(para));
        i = after + 4;
    }
    if (!license || license->empty()) throw InputError{name + ": no license statement followed by a license text"};
    Component c;
    c.title = py::strip(rel::htmlUnescape(stripTags(*title)));
    c.license = *license;
    c.body = sanitize(content);
    c.sha256 = rel::sha256Hex(text);
    return c;
}

// sorted(d.glob(f"{module}-attribution-*.html")) (case-insensitive on Windows, Path order)
std::vector<fs::path> modulePages(const fs::path& docs, const std::string& module) {
    const fs::path d = docs / pathFromUtf8(module);
    std::vector<std::string> names;
    std::error_code ec;
    if (!fs::is_directory(d, ec)) return {};
    const std::string pre = module + "-attribution-";
    for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string n = utf8(it->path().filename());
        const std::string cmp = rel::windowsHost() ? py::lowerAscii(n) : n;
        const std::string cpre = rel::windowsHost() ? py::lowerAscii(pre) : pre;
        if (cmp.size() >= cpre.size() + 5 && cmp.rfind(cpre, 0) == 0 && cmp.substr(cmp.size() - 5) == ".html") names.push_back(n);
    }
    rel::sortPathOrder(names);
    std::vector<fs::path> out;
    for (const auto& n : names) out.push_back(d / pathFromUtf8(n));
    return out;
}

std::string componentId(const std::string& module, const std::string& page) {
    const std::size_t start = module.size() + std::string("-attribution-").size();
    if (page.size() < start + 5) return module + "-";
    return module + "-" + page.substr(start, page.size() - start - 5);
}

struct Shipped {
    std::string path, qtModule, docModule;
};

std::string render(const std::string& v, const std::string& docsRel, const std::vector<Shipped>& shipped,
                   const std::vector<std::pair<std::string, int>>& modules, const std::vector<Component>& comps,
                   const py::Value& record) {
    const auto e = rel::htmlEscape;
    std::map<std::string, std::vector<const Component*>> byModule;
    for (const auto& c : comps) byModule[c.module].push_back(&c);
    std::vector<std::string> rows, mods, sections;
    for (const auto& s : shipped) {
        std::string links;
        for (const Component* c : byModule[s.docModule]) {
            if (!links.empty()) links += ", ";
            links += "<a href=\"#" + c->id + "\">" + e(c->title) + "</a>";
        }
        rows.push_back("<tr><td><code>" + e(s.path) + "</code></td><td>" + e(s.qtModule) + "</td><td>" +
                       (links.empty() ? std::string("none listed by Qt") : links) + "</td></tr>");
    }
    for (const auto& [m, pages] : modules) {
        const std::string note = pages ? std::to_string(pages) + " third-party component(s)"
                                       : std::string("the Qt documentation lists no third-party components for this module");
        mods.push_back("<li>" + e(moduleName(m)) + " (<code>" + e(m) + "</code>): " + note + "</li>");
    }
    for (const auto& c : comps)
        sections.push_back("<section class=\"component\" id=\"" + c.id + "\">\n<h3>" + e(c.title) + "</h3>\n" +
                           "<p class=\"meta\">" + e(moduleName(c.module)) + "; license: " + e(c.license) +
                           "; source page: <code>" + e(docsRel) + "/" + e(c.page) + "</code></p>\n" + c.body + "\n</section>");
    const std::string data = py::replaceAll(py::dumps(rel::sortKeys(record), 1), "</", "<\\/");
    const auto join = [](const std::vector<std::string>& v2) {
        std::string out;
        for (std::size_t i = 0; i < v2.size(); ++i) out += (i ? "\n" : "") + v2[i];
        return out;
    };
    const std::string ev = e(v);
    return "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n<meta charset=\"utf-8\">\n<title>Qt " + ev +
           " third-party attributions - MidiGenesis</title>\n<style>\n"
           "body { font-family: Segoe UI, Arial, sans-serif; max-width: 60rem; margin: 1rem auto; padding: 0 1rem; color: #1b1b1b; background: #fff; }\n"
           "table { border-collapse: collapse; width: 100%; } td, th { border: 1px solid #bbb; padding: .25rem .5rem; text-align: left; vertical-align: top; }\n"
           "pre { white-space: pre-wrap; background: #f4f4f4; padding: .5rem; font-size: .85rem; } section.component { border-top: 1px solid #bbb; margin-top: 1.5rem; }\n"
           ".meta { color: #444; font-size: .9rem; }\n</style>\n</head>\n<body>\n<h1>Qt " + ev +
           " third-party attributions</h1>\n<p>This page lists every third-party component that Qt " + ev +
           " documents for the Qt modules and plugins shipped in this\nMidiGenesis package, with the copyright notices and "
           "full license texts. It was generated from the deployed release\ntree and the Qt " + ev +
           " documentation installed with Qt (per-module \"attribution\" pages), without changes to the\nnotices or license "
           "texts. Qt itself is licensed under the LGPL version 3 (see\n<code>Qt-LICENSE-LGPL3-GPL3.txt</code> next to this "
           "file); FFmpeg under the LGPL 2.1 or later (see\n<code>FFmpeg-LGPL-2.1-or-later.txt</code>). The text taken from "
           "the Qt documentation is Copyright The Qt Company Ltd.\nand its contributors, licensed under the GNU Free "
           "Documentation License 1.3 (see <code>GNU-FDL-1.3.txt</code>).\nSee also <code>THIRD_PARTY_NOTICES.md</code> in "
           "the parent folder.</p>\n<h2>Shipped Qt files</h2>\n<table>\n<tr><th>File</th><th>Qt module</th><th>Third-party "
           "components in the module</th></tr>\n" + join(rows) + "\n</table>\n<h2>Modules</h2>\n<ul>\n" + join(mods) +
           "\n</ul>\n<h2>Components</h2>\n" + join(sections) +
           "\n<script type=\"application/json\" id=\"mg-qt-attribution\">\n" + data + "\n</script>\n</body>\n</html>\n";
}

struct Generated {
    std::size_t shipped = 0, modules = 0, components = 0;
    fs::path out;
};

// Throws InputError; writes nothing on refusal.
Generated generate(const std::string& docsArg, const std::string& packageArg, const std::string& outArg, std::string qtVersion) {
    const fs::path docs = rel::argPath(docsArg), package = rel::argPath(packageArg);
    std::error_code ec;
    if (!fs::is_directory(docs, ec)) throw InputError{"Qt documentation directory not found: " + rel::pyPathStr(docsArg)};
    if (!fs::is_directory(package, ec)) throw InputError{"package directory not found: " + rel::pyPathStr(packageArg)};
    if (qtVersion.empty()) {
        // re.match(r"Qt-(\d+\.\d+\.\d+)$", docs.name)
        const std::string n = rel::pyName(docsArg);
        bool ok = n.rfind("Qt-", 0) == 0;
        std::string v = ok ? n.substr(3) : "";
        int dots = 0, digitsRun = 0;
        for (char c : v) {
            if (c == '.') {
                if (digitsRun == 0) ok = false;
                ++dots;
                digitsRun = 0;
            } else if (c >= '0' && c <= '9') ++digitsRun;
            else ok = false;
        }
        if (!ok || dots != 2 || digitsRun == 0)
            throw InputError{"cannot read the Qt version from the documentation directory name; pass --qt-version"};
        qtVersion = v;
    }
    std::vector<Shipped> shipped;
    std::vector<std::string> unknown;
    for (const auto& r : shippedQtFiles(package)) {
        const auto c = classify(r);
        if (!c) unknown.push_back(r);
        else shipped.push_back({r, c->second, c->first});
    }
    if (!unknown.empty()) {
        std::string list;
        for (std::size_t i = 0; i < unknown.size(); ++i) list += (i ? ", " : "") + unknown[i];
        throw InputError{"no attribution mapping for shipped Qt file(s): " + list +
                         " (review and extend the mapping in tools/repo_check/checks/qt_attribution.cpp)"};
    }
    if (shipped.empty()) throw InputError{"no Qt DLLs or plugins found under " + rel::pyPathStr(packageArg)};
    std::set<std::string> modSet;
    for (const auto& s : shipped) modSet.insert(s.docModule);
    std::vector<std::pair<std::string, int>> modules;
    std::vector<Component> comps;
    for (const auto& m : modSet) {
        if (!fs::is_directory(docs / pathFromUtf8(m), ec))
            throw InputError{"no documentation for module " + m + " in " + rel::pyPathStr(docsArg)};
        const auto pages = modulePages(docs, m);
        modules.emplace_back(m, static_cast<int>(pages.size()));
        for (const auto& p : pages) {
            Component c = parsePage(p);
            const std::string pn = utf8(p.filename());
            c.id = componentId(m, pn);
            c.module = m;
            c.page = m + "/" + pn;
            comps.push_back(std::move(c));
        }
    }
    const std::string docsRel = "Docs/Qt-" + qtVersion;
    auto record = py::Value::object();
    record.set("schema", rel::str(kSchema));
    record.set("version", rel::num(1));
    record.set("qt_version", rel::str(qtVersion));
    record.set("docs", rel::str(docsRel));
    auto sh = py::Value::array();
    for (const auto& s : shipped) {
        auto o = py::Value::object();
        o.set("path", rel::str(s.path));
        o.set("qt_module", rel::str(s.qtModule));
        o.set("doc_module", rel::str(s.docModule));
        sh.push(o);
    }
    record.set("shipped", sh);
    auto mo = py::Value::object();
    for (const auto& [m, n] : modules) {
        auto o = py::Value::object();
        o.set("name", rel::str(moduleName(m)));
        o.set("pages", rel::num(n));
        mo.set(m, o);
    }
    record.set("modules", mo);
    auto co = py::Value::array();
    for (const auto& c : comps) {
        auto o = py::Value::object();
        o.set("id", rel::str(c.id));
        o.set("module", rel::str(c.module));
        o.set("page", rel::str(c.page));
        o.set("title", rel::str(c.title));
        o.set("license", rel::str(c.license));
        o.set("sha256", rel::str(c.sha256));
        co.push(o);
    }
    record.set("components", co);
    const fs::path out = outArg.empty() ? package / pathFromUtf8(kOutRel) : rel::argPath(outArg);
    py::writeText(out, render(qtVersion, docsRel, shipped, modules, comps, record));
    return {shipped.size(), modules.size(), comps.size(), out};
}

// The embedded record; InputError text as the Python tool.
py::Value readRecord(const std::string& text) {
    const std::string open = "<script type=\"application/json\" id=\"mg-qt-attribution\">";
    const auto o = text.find(open);
    std::optional<std::string> group;
    if (o != std::string::npos) {
        const auto start = skipWs(text, o + open.size());
        const auto close = text.find("</script>", start);
        if (close != std::string::npos) {
            // smallest group: up to the whitespace run right before the first </script>
            std::size_t end = close;
            while (end > start) {
                const unsigned char ch = static_cast<unsigned char>(text[end - 1]);
                if ((ch >= 0x09 && ch <= 0x0D) || (ch >= 0x1C && ch <= 0x20)) --end;
                else if (end - start >= 2 && ch == 0xA0 && static_cast<unsigned char>(text[end - 2]) == 0xC2) end -= 2;
                else break;
            }
            group = text.substr(start, end - start);
        }
    }
    if (!group) throw InputError{"no embedded attribution record"};
    std::string err;
    const auto rec = py::loads(py::replaceAll(*group, "<\\/", "</"), &err);
    if (!rec) throw InputError{"unreadable attribution record: " + err};
    const py::Value* schema = rec->isObj() ? rec->find("schema") : nullptr;
    if (!schema || !schema->isStr() || schema->str() != kSchema) throw InputError{"wrong attribution record schema"};
    return *rec;
}

std::vector<std::string> check(const std::string& packageArg, const std::string& attributionArg, const std::string& docsArg) {
    const fs::path package = rel::argPath(packageArg);
    const fs::path path = attributionArg.empty() ? package / pathFromUtf8(kOutRel) : rel::argPath(attributionArg);
    std::error_code ec;
    if (!fs::is_regular_file(path, ec))
        return {"missing " + (attributionArg.empty() ? std::string(kOutRel) : rel::pyName(attributionArg)) +
                ": run mg_repo_check qt-attribution generate (Qt-third-party-attributions.html)"};
    const std::string text = rel::universalNewlines(rel::readBytes(path).value_or(std::string()));
    py::Value record;
    try {
        record = readRecord(text);
    } catch (const InputError& e) {
        return {"Qt-third-party-attributions.html: " + e.what};
    }
    std::vector<std::string> problems;
    // listed = {s["path"]: s for s in record.get("shipped", [])}
    std::vector<std::string> order;
    std::map<std::string, py::Value> listed;
    const py::Value shippedV = record.get("shipped", py::Value::array());
    for (const auto& s : shippedV.items()) {
        const std::string p = s["path"].str();
        if (!listed.count(p)) order.push_back(p);
        listed[p] = s;
    }
    const auto actual = shippedQtFiles(package);
    const std::set<std::string> actualSet(actual.begin(), actual.end());
    for (const auto& r : actual)
        if (!listed.count(r)) problems.push_back("shipped Qt file not covered by the attribution page: " + r);
    std::vector<std::string> extra;
    for (const auto& [p, s] : listed)
        if (!actualSet.count(p)) extra.push_back(p);
    for (const auto& p : extra) problems.push_back("attribution page lists a file that is not shipped: " + p);
    const py::Value modules = record.get("modules", py::Value::object());
    for (const auto& p : order) {
        const py::Value& s = listed[p];
        const py::Value* dm = s.find("doc_module");
        if (!dm || !dm->isStr() || !modules.contains(dm->str()))
            problems.push_back("module " + rel::fmt(dm) + " of " + p + " missing from the attribution page");
    }
    const py::Value comps = record.get("components", py::Value::array());
    for (std::size_t i = 0; i < modules.keys().size(); ++i) {
        const std::string& m = modules.keys()[i];
        long long n = 0;
        for (const auto& c : comps.items()) {
            const py::Value* cm = c.find("module");
            if (cm && cm->isStr() && cm->str() == m) ++n;
        }
        const py::Value* pages = modules.values()[i].find("pages");
        if (!pages || !(pages->isInt() && pages->integer() == n))
            problems.push_back("module " + m + ": " + std::to_string(n) + " component(s) recorded, " + rel::fmt(pages) + " expected");
    }
    for (const auto& c : comps.items()) {
        const std::string id = c["id"].str();
        const std::string open = "<section class=\"component\" id=\"" + id + "\">";
        const auto o = text.find(open);
        const auto e = o == std::string::npos ? std::string::npos : text.find("</section>", o + open.size());
        if (o == std::string::npos || e == std::string::npos) {
            problems.push_back("component section missing: " + id);
            continue;
        }
        const std::string sec = text.substr(o + open.size(), e - o - open.size());
        bool hasText = false;
        for (auto p = sec.find("<pre>"); p != std::string::npos && !hasText; p = sec.find("<pre>", p + 1)) {
            const auto q = skipWs(sec, p + 5);
            if (q < sec.size()) hasText = true;
        }
        if (!hasText) problems.push_back("component " + id + " has no license text");
    }
    if (!docsArg.empty()) {
        const fs::path docs = rel::argPath(docsArg);
        std::map<std::string, py::Value> recorded;
        for (const auto& c : comps.items()) recorded[c["page"].str()] = c;
        for (const auto& m : modules.keys()) {
            std::set<std::string> names;
            for (const auto& p : modulePages(docs, m)) {
                const std::string pn = utf8(p.filename());
                const std::string key = m + "/" + pn;
                names.insert(key);
                const auto it = recorded.find(key);
                if (it == recorded.end()) problems.push_back("documentation page not in the attribution page: " + pn);
                else if (rel::sha256File(p).value_or("") != it->second["sha256"].str())
                    problems.push_back("documentation page changed since generation: " + pn);
            }
            for (const auto& [k, c] : recorded)
                if (k.rfind(m + "/", 0) == 0 && !names.count(k))
                    problems.push_back("attribution page records a documentation page that no longer exists: " + k);
        }
    }
    return problems;
}

std::string argValue(const std::vector<std::string>& args, const std::string& name) {
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i] == name) return args[i + 1];
    return "";
}

int run(const Context& ctx);

// ---- planted cases (the former tests/scripts/test_qt_attribution.py)
struct PageSpec {
    const char *module, *slug, *title, *usedIn, *copyright, *licenseName, *licenseText;
};

std::pair<std::string, std::string> page(const PageSpec& p) {
    const std::string name = std::string(p.module) + "-attribution-" + p.slug + ".html";
    return {name, std::string("<html><head><title>x</title></head><body><div class=\"sidebar\"></div>\n") +
                      "<h1 class=\"title\">" + p.title + "</h1>\n" + "<!-- $$$" + name + "-description -->\n<div class=\"descr\" id=\"details\">\n" +
                      "<span id=\"" + p.slug + "\"></span><p>" + p.usedIn + "</p>\n" +
                      "<p>The sources can be found in qtbase/src/3rdparty/" + p.slug + ".</p>\n" +
                      "<pre class=\"cpp plain\" translate=\"no\">\n " + p.copyright + "\n</pre>\n" +
                      "<p><a href=\"https://spdx.org/licenses/x.html\">" + p.licenseName + "</a>.</p>\n" +
                      "<pre class=\"cpp plain\" translate=\"no\">\n " + p.licenseText + "\n</pre>\n" + "</div>\n<!-- @@@" + name +
                      " -->\n</body></html>\n"};
}

const std::vector<PageSpec>& pageSpecs() {
    static const std::vector<PageSpec> v = {
        {"qtcore", "zlib", "Data Compression Library (zlib), version 1.3.2", "Used in Qt Core.",
         "Copyright (C) 1995-2024 Jean-loup Gailly and Mark Adler", "zlib License", "Zlib license text: altered versions must be marked."},
        {"qtcore", "md5", "MD5", "Used in Qt Core (QCryptographicHash).", "Written by Colin Plumb in 1993, no copyright is claimed.",
         "Public Domain", "Public domain dedication text."},
        {"qtgui", "libpng", "LibPNG, version 1.6.58", "Used in the qpng image plugin.",
         "Copyright (c) 1995-2026 The PNG Reference Library Authors", "libpng License", "PNG Reference Library License version 2 text."},
        {"qtsql", "sqlite", "SQLite, version 3.53.0", "Used in the SQLite plugin.", "The authors disclaim copyright to this source code.",
         "SQLite Blessing", "May you do good and not evil."},
        {"qtmultimedia", "ffmpeg", "FFmpeg, version 7.1.3", "Used in the FFmpeg media backend.", "Copyright (c) the FFmpeg developers",
         "GNU Lesser General Public License v2.1 or later", "LGPL 2.1 text placeholder."},
        {"qtsvg", "xsvg", "XSVG", "Used in Qt SVG.", "Copyright 2002 USC/Information Sciences Institute", "MIT License",
         "MIT permission notice text."},
        {"qtnetwork", "libpsl", "libpsl, version 0.21", "Used in Qt Network.", "Copyright (C) 2014-2024 Tim Ruehsen", "MIT License",
         "MIT permission notice text for libpsl."},
    };
    return v;
}

const std::vector<std::string>& shippedSpec() {
    static const std::vector<std::string> v = {
        "bin/Qt6Core.dll", "bin/Qt6Gui.dll", "bin/Qt6Widgets.dll", "bin/Qt6Sql.dll", "bin/Qt6Network.dll", "bin/Qt6Multimedia.dll",
        "bin/Qt6Svg.dll", "bin/Qt6OpenGL.dll", "bin/Qt6OpenGLWidgets.dll", "bin/avcodec-61.dll", "bin/avutil-59.dll",
        "plugins/platforms/qwindows.dll", "plugins/styles/qmodernwindowsstyle.dll", "plugins/sqldrivers/qsqlite.dll",
        "plugins/imageformats/qjpeg.dll", "plugins/imageformats/qsvg.dll", "plugins/iconengines/qsvgicon.dll",
        "plugins/multimedia/ffmpegmediaplugin.dll", "plugins/tls/qschannelbackend.dll",
        "plugins/networkinformation/qnetworklistmanager.dll", "plugins/generic/qtuiotouchplugin.dll"};
    return v;
}

const std::vector<std::string> kNotQt = {"bin/midigenesis.exe", "bin/midigenesis_ws.exe", "bin/midigenesis_mcp.exe", "bin/vcruntime140.dll"};
const std::string kDocs = "Docs/Qt-6.11.1";

void setup(const fs::path& d) {
    for (const char* m : {"qtcore", "qtgui", "qtsql", "qtmultimedia", "qtsvg", "qtnetwork", "qtwidgets", "qtopengl", "qtdoc"}) {
        std::error_code ec;
        fs::create_directories(d / pathFromUtf8(kDocs) / m, ec);
    }
    for (const auto& s : pageSpecs()) {
        const auto [n, t] = page(s);
        py::writeText(d / pathFromUtf8(kDocs) / s.module / pathFromUtf8(n), t);
    }
    py::writeText(d / pathFromUtf8(kDocs) / "qtdoc" / "licenses-used-in-qt.html", "<html>overview</html>");
    for (const auto& r : shippedSpec()) py::writeText(d / "pkg" / pathFromUtf8(r), "MZ");
    for (const auto& r : kNotQt) py::writeText(d / "pkg" / pathFromUtf8(r), "MZ");
}

void gen(const fs::path& d) { generate(utf8(d / pathFromUtf8(kDocs)), utf8(d / "pkg"), "", ""); }

std::string pageText(const fs::path& d) { return rel::readBytes(d / "pkg" / pathFromUtf8(kOutRel)).value_or(""); }

// (?<![A-Za-z])[A-Za-z]:\\ or (?<![A-Za-z])[A-Za-z]:/(?!/)
bool hasAbsolutePath(const std::string& s) {
    for (std::size_t i = 0; i + 2 < s.size(); ++i) {
        if (!isAlpha(s[i]) || s[i + 1] != ':') continue;
        if (i > 0 && isAlpha(s[i - 1])) continue;
        if (s[i + 2] == '\\') return true;
        if (s[i + 2] == '/' && !(i + 3 < s.size() && s[i + 3] == '/')) return true;
    }
    return false;
}

std::vector<ReleaseCase> cases() {
    const std::vector<std::string> genArgs = {"generate", "--qt-docs", "{dir}/" + kDocs, "--package", "{dir}/pkg"};
    const std::vector<std::string> checkArgs = {"check", "--package", "{dir}/pkg"};
    std::vector<ReleaseCase> v;
    v.push_back({"generates_complete_page", [](const fs::path& d, const fs::path&) { setup(d); }, genArgs, 0, {"wrote Qt-third-party-attributions.html"}, {},
                 [](const fs::path& d) -> std::string {
                     const std::string html = pageText(d);
                     for (const auto& s : pageSpecs())
                         for (const char* need : {s.title, s.copyright, s.licenseText})
                             if (html.find(need) == std::string::npos) return std::string("page lacks ") + need;
                     for (const auto& r : shippedSpec())
                         if (html.find(r) == std::string::npos) return "page lacks " + r;
                     for (const auto& r : kNotQt)
                         if (html.find(r) != std::string::npos) return "page lists " + r;
                     if (html.find("Qt OpenGL Widgets") == std::string::npos) return "no Qt OpenGL Widgets";
                     if (hasAbsolutePath(html)) return "absolute developer path in the page";
                     return "";
                 }});
    v.push_back({"check_passes_with_docs", [](const fs::path& d, const fs::path&) { setup(d); gen(d); },
                 {"check", "--package", "{dir}/pkg", "--qt-docs", "{dir}/" + kDocs}, 0, {"covered", "pages match the Qt documentation"}});
    v.push_back({"deterministic", [](const fs::path& d, const fs::path&) { setup(d); gen(d); py::writeText(d / "first.html", pageText(d)); },
                 genArgs, 0, {"wrote"}, {},
                 [](const fs::path& d) -> std::string {
                     return rel::readBytes(d / "first.html").value_or("x") == pageText(d) ? "" : "second generation differs";
                 }});
    v.push_back({"uncovered_plugin_fails_check",
                 [](const fs::path& d, const fs::path&) { setup(d); gen(d); py::writeText(d / "pkg/plugins/imageformats/qgif.dll", "MZ"); },
                 checkArgs, 1, {"plugins/imageformats/qgif.dll"}});
    v.push_back({"uncovered_qt_dll_fails_check",
                 [](const fs::path& d, const fs::path&) { setup(d); gen(d); py::writeText(d / "pkg/bin/Qt6Xml.dll", "MZ"); },
                 checkArgs, 1, {"bin/Qt6Xml.dll"}});
    v.push_back({"unknown_qt_file_refuses_generation",
                 [](const fs::path& d, const fs::path&) { setup(d); py::writeText(d / "pkg/bin/Qt6Quantum.dll", "MZ"); },
                 genArgs, 2, {"Qt6Quantum.dll"}, {},
                 [](const fs::path& d) -> std::string {
                     std::error_code ec;
                     return fs::exists(d / "pkg" / pathFromUtf8(kOutRel), ec) ? "page written despite refusal" : "";
                 }});
    v.push_back({"page_without_license_text_refuses_generation",
                 [](const fs::path& d, const fs::path&) {
                     setup(d);
                     const fs::path t = d / pathFromUtf8(kDocs) / "qtgui" / "qtgui-attribution-libpng.html";
                     std::string text = rel::readBytes(t).value_or("");
                     const auto a = text.find("<p><a href=");
                     const auto b = a == std::string::npos ? a : text.find("</pre>", a);
                     if (b != std::string::npos) text.erase(a, b + 6 - a);
                     py::writeText(t, text);
                 },
                 genArgs, 2, {"libpng"}});
    v.push_back({"removed_component_section_fails_check",
                 [](const fs::path& d, const fs::path&) {
                     setup(d);
                     gen(d);
                     std::string html = pageText(d);
                     const auto a = html.find("<section class=\"component\" id=\"qtgui-libpng\">");
                     const auto b = html.find("</section>", a);
                     html.erase(a, b + 10 - a);
                     py::writeText(d / "pkg" / pathFromUtf8(kOutRel), html);
                 },
                 checkArgs, 1, {"qtgui-libpng"}});
    v.push_back({"stale_page_fails_docs_check",
                 [](const fs::path& d, const fs::path&) {
                     setup(d);
                     gen(d);
                     const auto [n, t] = page({"qtcore", "pcre2", "PCRE2, version 10.47", "Used in Qt Core.",
                                               "Copyright (c) 1997-2025 University of Cambridge", "BSD 3-Clause", "BSD 3-clause text."});
                     py::writeText(d / pathFromUtf8(kDocs) / "qtcore" / pathFromUtf8(n), t);
                 },
                 {"check", "--package", "{dir}/pkg", "--qt-docs", "{dir}/" + kDocs}, 1, {"qtcore-attribution-pcre2.html"}});
    v.push_back({"missing_page_fails_check", [](const fs::path& d, const fs::path&) { setup(d); py::writeText(d / "pkg/bin/Qt6Xml.dll", "MZ"); },
                 checkArgs, 1, {"Qt-third-party-attributions.html"}});
    return v;
}

// ---- live repository rules (the former install-rule and guide tests)
// literal followed by a non-word character (Python \b after a word character)
bool hasToken(const std::string& text, const std::string& lit) {
    for (auto p = text.find(lit); p != std::string::npos; p = text.find(lit, p + 1)) {
        const std::size_t e = p + lit.size();
        if (e >= text.size() || !(isAlnum(text[e]) || text[e] == '_')) return true;
    }
    return false;
}

std::set<std::string> guideNames(const std::string& text) {
    // findall(r"\b(midigenesis(?:_[a-z_]+)?)\b")
    std::set<std::string> out;
    const auto word = [](char c) { return isAlnum(c) || c == '_' || static_cast<unsigned char>(c) >= 0x80; };
    std::size_t i = 0;
    while ((i = text.find("midigenesis", i)) != std::string::npos) {
        if (i > 0 && word(text[i - 1])) {
            ++i;
            continue;
        }
        std::size_t e = i + 11;
        std::size_t r = e;
        if (r < text.size() && text[r] == '_') {
            ++r;
            while (r < text.size() && ((text[r] >= 'a' && text[r] <= 'z') || text[r] == '_')) ++r;
        }
        if (r > e + 1 && (r >= text.size() || !word(text[r]))) {
            out.insert(text.substr(i, r - i));
            i = r;
        } else if (e >= text.size() || !word(text[e])) {
            out.insert("midigenesis");
            i = e;
        } else {
            ++i;
        }
    }
    return out;
}

void liveRules(Cases& c, const fs::path& repo) {
    const std::string rules = rel::readBytes(repo / "cmake" / "MidiGenesisInstall.cmake").value_or("");
    c.expect("install_rules_ship_mcp", hasToken(rules, "install(TARGETS midigenesis_mcp"));
    c.expect("install_rules_ship_ws", hasToken(rules, "install(TARGETS midigenesis_ws"));
    c.expect("install_rules_deploy_ws", hasToken(rules, "qt_generate_deploy_app_script(TARGET midigenesis_ws"));
    c.expect("install_rules_generate_page", rules.find("qt_attribution.cmake") != std::string::npos);
    c.expect("install_rules_no_python", rules.find("Python") == std::string::npos && rules.find("python") == std::string::npos);
    c.expect("install_rules_page_not_copied", rules.find("licenses-used-in-qt.html|Qt-third-party-attributions.html") == std::string::npos);
    c.expect("install_rules_vc_runtime_od2", rules.find("InstallRequiredSystemLibraries") != std::string::npos);
    // every program a user guide names is installed, required, launched and mapped by the SBOM (RP-178 F8-04)
    std::set<std::string> targets;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(repo / "src", ec), end; !ec && it != end; it.increment(ec)) {
        if (utf8(it->path().filename()) != "CMakeLists.txt") continue;
        const std::string t = rel::readBytes(it->path()).value_or("");
        for (auto p = t.find("add_executable(midigenesis"); p != std::string::npos; p = t.find("add_executable(midigenesis", p + 1)) {
            std::size_t s = p + 15, e = s + 11;
            while (e < t.size() && ((t[e] >= 'a' && t[e] <= 'z') || t[e] == '_')) ++e;
            if (e >= t.size() || !(isAlnum(t[e]) || t[e] == '_')) targets.insert(t.substr(s, e - s));
        }
    }
    std::set<std::string> named;
    for (const auto& g : gov::globExt(repo / "docs" / "guides", ".md")) {
        const auto n = guideNames(rel::readBytes(g).value_or(""));
        named.insert(n.begin(), n.end());
    }
    std::vector<std::string> programs;
    for (const auto& t : targets)
        if (named.count(t)) programs.push_back(t);
    c.expect("guides_name_ws_mcp", std::count(programs.begin(), programs.end(), "midigenesis_ws_mcp") == 1);
    c.expect("guides_name_visualhost", std::count(programs.begin(), programs.end(), "midigenesis_visualhost") == 1);
    const auto& req = rel::packageRequired();
    std::set<std::string> launched;
    for (const auto& l : rel::packageLaunchCommands()) launched.insert(l[0]);
    const auto& sb = rel::sbomRulePatterns();
    for (const auto& p : programs) {
        c.expect("installed_" + p, hasToken(rules, "install(TARGETS " + p), p);
        c.expect("required_" + p, std::count(req.begin(), req.end(), "bin/" + p + ".exe") == 1, p);
        c.expect("launched_" + p, launched.count(p + ".exe") == 1, p);
        c.expect("sbom_maps_" + p, std::count(sb.begin(), sb.end(), "bin/" + p + ".exe") == 1, p);
    }
    for (const char* p : {"midigenesis_ws_mcp", "midigenesis_visualhost"})
        c.expect(std::string("deployed_") + p, hasToken(rules, std::string("qt_generate_deploy_app_script(TARGET ") + p), p);
}

int run(const Context& ctx) {
    const auto cs = cases();
    if (const auto dir = gov::plantDir(ctx)) return rel::plantCases(cs, *dir, ctx.root, "qt-attribution");
    if (ctx.args.empty() || (ctx.args[0] != "generate" && ctx.args[0] != "check")) {
        std::cout << "usage: mg_repo_check qt-attribution generate --qt-docs DIR --package DIR [--out FILE] [--qt-version V]\n"
                     "       mg_repo_check qt-attribution check --package DIR [--attribution FILE] [--qt-docs DIR]\n";
        return kExitError;
    }
    const std::string package = argValue(ctx.args, "--package");
    if (package.empty()) {
        std::cout << "qt-attribution: --package is required\n";
        return kExitError;
    }
    try {
        if (ctx.args[0] == "generate") {
            const std::string docs = argValue(ctx.args, "--qt-docs");
            if (docs.empty()) {
                std::cout << "qt-attribution: --qt-docs is required\n";
                return kExitError;
            }
            const auto g = generate(docs, package, argValue(ctx.args, "--out"), argValue(ctx.args, "--qt-version"));
            std::cout << "wrote " << utf8(g.out.filename()) << ": " << g.shipped << " shipped Qt files, " << g.modules
                      << " modules, " << g.components << " components\n";
            return kExitOk;
        }
        const std::string docs = argValue(ctx.args, "--qt-docs");
        const auto problems = check(package, argValue(ctx.args, "--attribution"), docs);
        for (const auto& p : problems) std::cout << "FAIL: " << p << "\n";
        if (!problems.empty()) return kExitDefects;
        std::cout << "OK: " << shippedQtFiles(rel::argPath(package)).size() << " shipped Qt files covered"
                  << (docs.empty() ? "" : ", pages match the Qt documentation") << "\n";
        return kExitOk;
    } catch (const InputError& e) {
        std::cout << "ERROR: " << e.what << "\n";
        return kExitError;
    }
}

void selfTest(Cases& c, const Context& ctx) {
    // helper cases of release_util.h
    c.expect("fnmatch_star", rel::fnmatchcase("plugins/a/b.dll", "plugins/*/*.dll"));
    c.expect("fnmatch_no", !rel::fnmatchcase("bin/x.exe", "bin/*.dll"));
    c.expect("fnmatch_set", rel::fnmatchcase("a1", "a[0-9]") && !rel::fnmatchcase("ax", "a[!a-z]"));
    c.expect("sha1_abc", rel::sha1Hex("abc") == "a9993e364706816aba3e25717850c26c9cd0d89d");
    c.expect("sha1_empty", rel::sha1Hex("") == "da39a3ee5e6b4b0d3255bfef95601890afd80709");
    c.expect("html_escape", rel::htmlEscape("<a href=\"x\">'&") == "&lt;a href=&quot;x&quot;&gt;&#x27;&amp;");
    c.expect("html_unescape", rel::htmlUnescape("&copy; &ndash; &#9702; &amp;amp; &#x41; &unknown;") == "\xC2\xA9 \xE2\x80\x93 \xE2\x97\xA6 &amp; A &unknown;");
    rel::runCases(c, cases(), ctx.root, &run);
    liveRules(c, ctx.root);
    rel::checkPackageCases(c, ctx.root);
}

}  // namespace

namespace rel {
std::vector<std::string> qtAttributionProblems(const fs::path& package) { return check(utf8(package), "", ""); }
void plantQtFixture(const fs::path& dir) { setup(dir); }
void plantQtPage(const fs::path& dir) { gen(dir); }
}  // namespace rel

MG_REPO_CHECK(qt_attribution, "qt-attribution", "OD-3 Qt third-party attribution page (generate at install, check)", run, selfTest);

}  // namespace mg::repo_check
