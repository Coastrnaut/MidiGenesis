// sbom (CTest governance.sbom, MG-856, R6-281; was scripts/sbom.py, MG-133): SPDX 2.3 SBOM generator and release-hold
// check.
//   mg_repo_check sbom [--root DIR] [--package DIR] [--out FILE] [--created ISO-8601-UTC]
//   mg_repo_check sbom --self-test | --plant DIR
// Inputs: docs/licenses/dependencies.json (runtime dependencies and build tools), the repository's own MIT source (src,
// include, plugins, cmake, scripts, top-level CMake files) and, with --package, every shipped file hashed (SHA-1 and
// SHA-256) and mapped to a license. A shipped file without a rule (unknown DLL, model weights, SoundFont, debug file) or
// a source file with third-party license text is UNRESOLVED: the SBOM records NOASSERTION and the command exits 1
// (HOLD DISTRIBUTION until the owner reviews the component and a rule plus notice are added). The document is
// byte-identical to the former Python output for the same inputs and --created. License facts only; not legal advice.
#include <cctype>
#include <chrono>
#include <cstdio>
#include <optional>
#include <iostream>
#include <map>
#include <set>

#include "checks/release_util.h"

namespace mg::repo_check {
namespace {

namespace fs = std::filesystem;
using rel::ReleaseCase;
fs::path gRepo;  // root of the last run (the determinism case re-runs with it)

const std::vector<std::string> kSourceDirs = {"src", "include", "plugins", "cmake", "scripts"};
const std::vector<std::string> kSourceTop = {"CMakeLists.txt", "CMakePresets.json", "LICENSE"};
const std::string kMsRedist = "LicenseRef-MSVC-Redistributable";
const std::string kSqlite = "blessing";  // SPDX id; Qt 6.11.1 docs list SQLite 3.53.0 under the SQLite Blessing

struct PackageMeta {
    std::string name, license, download, supplier, comment;
};
const std::map<std::string, PackageMeta>& packages() {
    static const std::map<std::string, PackageMeta> m = {
        {"midigenesis", {"MidiGenesis", "MIT", "NOASSERTION", "Organization: MidiGenesis contributors", ""}},
        {"qt", {"Qt", "LGPL-3.0-only", "https://download.qt.io/official_releases/qt/", "Organization: The Qt Company", ""}},
        {"ffmpeg",
         {"FFmpeg (as bundled by Qt Multimedia)", "LGPL-2.1-or-later", "https://ffmpeg.org", "NOASSERTION",
          "FFmpeg shared libraries deployed with Qt Multimedia (Qt's LGPL build); unmodified. Qt's attribution page also lists "
          "BSD-2/BSD-3/ISC/MIT parts and statically linked zlib."}},
        {"sqlite", {"SQLite (inside Qt qsqlite driver)", kSqlite, "https://sqlite.org", "NOASSERTION",
                    "Statically contained in plugins/sqldrivers/qsqlite.dll."}},
        {"msvc", {"Microsoft Visual C++ Redistributable", kMsRedist, "NOASSERTION", "Organization: Microsoft Corporation", ""}},
    };
    return m;
}

struct Rule {
    std::string pattern, key, license;
};
// (glob on the lower-cased POSIX path relative to the package root, package key, concluded license). First match wins.
// Keep in sync with docs/licenses/THIRD_PARTY_NOTICES.md and review-register.md.
const std::vector<Rule>& rules() {
    static const std::vector<Rule> r = {
        {"bin/midigenesis.exe", "midigenesis", "MIT"},
        {"bin/midigenesis_studio.exe", "midigenesis", "MIT"},
        {"bin/midigenesis_ws.exe", "midigenesis", "MIT"},
        {"bin/midigenesis_mcp.exe", "midigenesis", "MIT"},
        {"bin/midigenesis_ws_mcp.exe", "midigenesis", "MIT"},
        {"bin/midigenesis_visualhost.exe", "midigenesis", "MIT"},
        {"bin/extensions/sample_extension/sample_extension.exe", "midigenesis", "MIT"},
        {"bin/extensions/sample_extension/extension.json", "midigenesis", "MIT"},
        {"share/midigenesis/license", "midigenesis", "MIT"},
        {"share/midigenesis/readme.md", "midigenesis", "MIT"},
        {"share/midigenesis/third_party_notices.md", "midigenesis", "MIT"},
        // License texts copied from the developer's Qt installation (MG-133); the Qt attribution page is generated from
        // the Qt documentation pages (GFDL) quoting each component's notices and license texts (OD-3, 2026-12-01).
        {"share/midigenesis/licenses/qt-license-lgpl3-gpl3.txt", "qt", "LGPL-3.0-only"},
        {"share/midigenesis/licenses/gnu-fdl-1.3.txt", "qt", "GFDL-1.3-no-invariants-only"},
        {"share/midigenesis/licenses/qt-third-party-attributions.html", "qt", "GFDL-1.3-no-invariants-only"},
        {"share/midigenesis/licenses/ffmpeg-lgpl-2.1-or-later.txt", "ffmpeg", "LGPL-2.1-or-later"},
        {"bin/qt.conf", "qt", "LGPL-3.0-only"},
        {"bin/qt6*.dll", "qt", "LGPL-3.0-only"},
        {"plugins/sqldrivers/qsqlite.dll", "qt", "LGPL-3.0-only AND " + kSqlite},
        {"plugins/*/*.dll", "qt", "LGPL-3.0-only"},
        {"translations/qt_*.qm", "qt", "LGPL-3.0-only"},
        {"bin/avcodec-*.dll", "ffmpeg", "LGPL-2.1-or-later"},
        {"bin/avformat-*.dll", "ffmpeg", "LGPL-2.1-or-later"},
        {"bin/avutil-*.dll", "ffmpeg", "LGPL-2.1-or-later"},
        {"bin/swresample-*.dll", "ffmpeg", "LGPL-2.1-or-later"},
        {"bin/swscale-*.dll", "ffmpeg", "LGPL-2.1-or-later"},
        {"bin/vcruntime140*.dll", "msvc", kMsRedist},
        {"bin/msvcp140*.dll", "msvc", kMsRedist},
        {"bin/concrt140.dll", "msvc", kMsRedist},
    };
    return r;
}
// Never mapped, even if a rule above would match: weights, SoundFonts, samples, debug symbols.
const std::vector<std::string> kForbidden = {"*.onnx", "*.safetensors", "*.gguf", "*.ckpt", "*.pt",  "*.pth", "*.h5",
                                             "*.tflite", "*.sf2", "*.sf3", "*.sfz", "*.dls", "*.pdb", "*.ilk"};
const std::set<std::string> kSpdxIds = {"GFDL-1.3-no-invariants-only", "blessing", "MIT", "BSD-3-Clause", "PSF-2.0",
                                        "GPL-2.0-only", "LGPL-3.0-only", "LGPL-2.1-or-later"};

// re.sub(r"[^A-Za-z0-9.\-]+", "-", text).strip("-")
std::string spdxRef(std::string_view text) {
    std::string out;
    bool run = false;
    for (char c : text) {
        const bool keep = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-';
        if (keep) {
            out += c;
            run = false;
        } else if (!run) {
            out += '-';
            run = true;
        }
    }
    std::size_t b = 0, e = out.size();
    while (b < e && out[b] == '-') ++b;
    while (e > b && out[e - 1] == '-') --e;
    return out.substr(b, e - b);
}

std::string cpSlice(std::string_view s, std::size_t n) { return py::cpPrefix(s, n); }

// ---- FOREIGN_LICENSE (third-party license text inside our own source), on decoded text
std::size_t wsAt(std::string_view s, std::size_t pos) {
    if (pos >= s.size()) return 0;
    const auto c = static_cast<unsigned char>(s[pos]);
    int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;
    if (pos + static_cast<std::size_t>(n) > s.size()) return 0;
    const auto cps = py::codepoints(s.substr(pos, static_cast<std::size_t>(n)));
    return !cps.empty() && py::isSpace(cps[0]) ? static_cast<std::size_t>(n) : 0;
}
// \s+ at pos: end position or npos
std::size_t wsPlus(std::string_view s, std::size_t pos) {
    if (pos == std::string::npos) return pos;
    std::size_t n = wsAt(s, pos);
    if (!n) return std::string::npos;
    pos += n;
    while ((n = wsAt(s, pos))) pos += n;
    return pos;
}
std::size_t lit(std::string_view s, std::size_t pos, std::string_view l) {
    if (pos == std::string::npos || s.compare(pos, l.size(), l) != 0) return std::string::npos;
    return pos + l.size();
}
std::size_t litWs(std::string_view s, std::size_t pos, std::string_view l) { return wsPlus(s, lit(s, pos, l)); }
bool wordAt(std::string_view s, std::size_t pos) {
    if (pos >= s.size()) return false;
    const auto c = static_cast<unsigned char>(s[pos]);
    if (c < 0x80) return std::isalnum(c) != 0 || c == '_';
    return wsAt(s, pos) == 0;
}

// Leftmost match of FOREIGN_LICENSE; the matched text when found.
std::optional<std::string> foreignLicense(std::string_view s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        if ((static_cast<unsigned char>(s[i]) & 0xC0) == 0x80) continue;
        std::size_t e = std::string::npos;
        // GNU\s+(Lesser\s+|Library\s+|Affero\s+)?General\s+Public
        if (const std::size_t g = litWs(s, i, "GNU"); g != std::string::npos) {
            for (const char* q : {"Lesser", "Library", "Affero"}) {
                const std::size_t a = litWs(s, g, q);
                const std::size_t r = lit(s, litWs(s, a, "General"), "Public");
                if (r != std::string::npos) {
                    e = r;
                    break;
                }
            }
            if (e == std::string::npos) e = lit(s, litWs(s, g, "General"), "Public");
        }
        if (e == std::string::npos) e = lit(s, litWs(s, i, "Apache"), "License");
        if (e == std::string::npos) e = lit(s, litWs(s, i, "Mozilla"), "Public");
        if (e == std::string::npos) {
            const std::size_t a = lit(s, litWs(s, i, "Copyright"), "(");
            if (a != std::string::npos && a < s.size() && (s[a] == 'c' || s[a] == 'C')) e = lit(s, a + 1, ")");
        }
        if (e == std::string::npos) e = lit(s, litWs(s, litWs(s, i, "All"), "rights"), "reserved");
        if (e == std::string::npos) {
            // SPDX-License-Identifier:\s*(?!MIT\b), with the backtracking of \s*
            const std::size_t a = lit(s, i, "SPDX-License-Identifier:");
            if (a != std::string::npos) {
                std::vector<std::size_t> ends = {a};
                std::size_t p = a;
                while (const std::size_t n = wsAt(s, p)) ends.push_back(p += n);
                for (auto it = ends.rbegin(); it != ends.rend(); ++it) {
                    const bool mit = s.compare(*it, 3, "MIT") == 0 && !wordAt(s, *it + 3);
                    if (!mit) {
                        e = *it;
                        break;
                    }
                }
            }
        }
        if (e != std::string::npos) return std::string(s.substr(i, e - i));
    }
    return std::nullopt;
}

// ---- SPDX builder
struct Builder {
    std::vector<py::Value> pkgs, files, relationships;
    std::vector<std::vector<std::size_t>> pkgFiles;  // file indexes per package
    std::vector<std::pair<std::string, std::string>> unresolved;
    std::map<std::string, py::Value> extracted;
    std::set<std::string> ids;

    std::string newId(const std::string& prefix, const std::string& text) {
        const std::string base = cpSlice("SPDXRef-" + prefix + "-" + spdxRef(text), 200);
        std::string sid = base;
        int n = 2;
        while (ids.count(sid)) sid = base + "-" + std::to_string(n++);
        ids.insert(sid);
        return sid;
    }
    void addExtracted(const std::string& ref, const std::string& name, const std::string& text) {
        auto o = py::Value::object();
        o.set("licenseId", rel::str(ref));
        o.set("name", rel::str(name));
        o.set("extractedText", rel::str(text));
        extracted.emplace(ref, o);
    }
    std::string useLicense(const std::string& expr) {
        // findall(r"LicenseRef-[A-Za-z0-9.\-]+")
        std::size_t p = 0;
        while ((p = expr.find("LicenseRef-", p)) != std::string::npos) {
            std::size_t e = p + 11;
            while (e < expr.size() && (std::isalnum(static_cast<unsigned char>(expr[e])) || expr[e] == '.' || expr[e] == '-')) ++e;
            if (e == p + 11) {
                ++p;
                continue;
            }
            const std::string ref = expr.substr(p, e - p);
            if (!extracted.count(ref)) {
                if (ref == kMsRedist)
                    addExtracted(ref, "Microsoft Visual C++ Redistributable terms",
                                 "Microsoft Visual C++ runtime files redistributed under the Microsoft Visual Studio license terms for "
                                 "distributable code (see the Visual Studio license and its redistribution list).");
                else addExtracted(ref, ref, ref);
            }
            p = e;
        }
        return expr;
    }
    std::string freeTextLicense(const std::string& text) {
        std::string token = text.substr(0, text.find(' '));
        std::size_t b = 0, e = token.size();
        const auto strip = [](char c) { return c == '(' || c == ')' || c == ',' || c == ';'; };
        while (b < e && strip(token[b])) ++b;
        while (e > b && strip(token[e - 1])) --e;
        token = token.substr(b, e - b);
        if (kSpdxIds.count(token)) return token;
        const std::string ref = "LicenseRef-" + cpSlice(spdxRef(text), 60);
        if (!extracted.count(ref)) addExtracted(ref, cpSlice(text, 120), text);
        return ref;
    }
    std::size_t addPackage(const std::string& key, const py::Value& name, const py::Value& version, const std::string& license,
                           const std::string& download, const std::string& supplier = "", const std::string& comment = "",
                           const std::string& purpose = "") {
        auto p = py::Value::object();
        p.set("SPDXID", rel::str(newId("Package", key)));
        p.set("name", name);
        p.set("versionInfo", version.truthy() ? version : rel::str("NOASSERTION"));
        p.set("downloadLocation", rel::str(download));
        p.set("filesAnalyzed", py::Value::boolean(false));
        p.set("licenseConcluded", rel::str(useLicense(license)));
        p.set("licenseDeclared", rel::str(useLicense(license)));
        p.set("copyrightText", rel::str("NOASSERTION"));
        if (!supplier.empty()) p.set("supplier", rel::str(supplier));
        if (!purpose.empty()) p.set("primaryPackagePurpose", rel::str(purpose));
        if (!comment.empty()) p.set("comment", rel::str(comment));
        pkgs.push_back(p);
        pkgFiles.emplace_back();
        return pkgs.size() - 1;
    }
    std::string id(std::size_t pkg) const { return pkgs[pkg]["SPDXID"].str(); }
    void addFile(const std::string& bytes, const std::string& name, const std::string& license, std::optional<std::size_t> owner,
                 const std::string& comment = "") {
        auto f = py::Value::object();
        f.set("SPDXID", rel::str(newId("File", name)));
        f.set("fileName", rel::str(name));
        auto s1 = py::Value::object();
        s1.set("algorithm", rel::str("SHA1"));
        s1.set("checksumValue", rel::str(rel::sha1Hex(bytes)));
        auto s2 = py::Value::object();
        s2.set("algorithm", rel::str("SHA256"));
        s2.set("checksumValue", rel::str(rel::sha256Hex(bytes)));
        f.set("checksums", py::Value::array({s1, s2}));
        f.set("licenseConcluded", rel::str(useLicense(license)));
        f.set("licenseInfoInFiles", py::Value::array({rel::str("NOASSERTION")}));
        f.set("copyrightText", rel::str("NOASSERTION"));
        if (!comment.empty()) f.set("comment", rel::str(comment));
        files.push_back(f);
        if (owner) {
            pkgs[*owner].set("filesAnalyzed", py::Value::boolean(true));
            pkgFiles[*owner].push_back(files.size() - 1);
            relate(id(*owner), "CONTAINS", f["SPDXID"].str());
        }
    }
    void relate(const std::string& a, const std::string& kind, const std::string& b) {
        auto r = py::Value::object();
        r.set("spdxElementId", rel::str(a));
        r.set("relationshipType", rel::str(kind));
        r.set("relatedSpdxElement", rel::str(b));
        relationships.push_back(r);
    }
};

std::string projectVersion(const fs::path& root) {
    // re.search(r"project\(\s*MidiGenesis\s+VERSION\s+([0-9.]+)")
    const auto t = py::readText(root / "CMakeLists.txt");
    if (!t) return "NOASSERTION";
    const std::string& s = *t;
    for (auto p = s.find("project("); p != std::string::npos; p = s.find("project(", p + 1)) {
        std::size_t q = p + 8;
        while (const std::size_t n = wsAt(s, q)) q += n;
        q = litWs(s, litWs(s, q, "MidiGenesis"), "VERSION");
        if (q == std::string::npos) continue;
        std::size_t e = q;
        while (e < s.size() && ((s[e] >= '0' && s[e] <= '9') || s[e] == '.')) ++e;
        if (e > q) return s.substr(q, e - q);
    }
    return "NOASSERTION";
}

std::vector<std::string> sourceFiles(const fs::path& root) {
    std::vector<std::string> out;
    std::error_code ec;
    for (const auto& d : kSourceDirs)
        for (const auto& r : rel::walkRel(root / d)) {
            if (("/" + r + "/").find("/__pycache__/") != std::string::npos) continue;
            out.push_back(d + "/" + r);
        }
    for (const auto& t : kSourceTop)
        if (fs::is_regular_file(root / t, ec)) out.push_back(t);
    std::sort(out.begin(), out.end());
    return out;
}

std::optional<std::pair<std::string, std::string>> matchRule(const std::string& relPath) {
    const std::string low = py::lowerAscii(relPath);
    for (const auto& f : kForbidden)
        if (rel::fnmatchcase(low, f)) return std::nullopt;
    for (const auto& r : rules())
        if (rel::fnmatchcase(low, r.pattern)) return std::make_pair(r.key, r.license);
    return std::nullopt;
}

std::string verificationCode(const Builder& b, const std::vector<std::size_t>& fl) {
    std::vector<std::string> sums;
    for (std::size_t i : fl)
        for (const auto& c : b.files[i]["checksums"].items())
            if (c["algorithm"].str() == "SHA1") {
                sums.push_back(c["checksumValue"].str());
                break;
            }
    std::sort(sums.begin(), sums.end());
    std::string joined;
    for (const auto& s : sums) joined += s;
    return rel::sha1Hex(joined);
}

struct BuildError {
    std::string what;
};

py::Value build(const fs::path& root, const std::optional<fs::path>& packageDir, const std::string& created, Builder& b) {
    const auto depsText = py::readText(root / "docs" / "licenses" / "dependencies.json");
    if (!depsText) throw BuildError{"cannot read docs/licenses/dependencies.json"};
    std::string err;
    const auto depsOpt = py::loads(*depsText, &err);
    if (!depsOpt) throw BuildError{"unreadable docs/licenses/dependencies.json: " + err};
    const py::Value& deps = *depsOpt;
    const std::string version = projectVersion(root);
    std::map<std::string, py::Value> runtime;
    const py::Value runtimeList = deps.get("runtime", py::Value::array());
    for (const auto& d : runtimeList.items()) runtime[py::str(d["name"])] = d;
    std::string vendored;
    const py::Value vendoredList = deps.get("vendored_code", py::Value::array());
    for (const auto& v : vendoredList.items()) {
        if (!vendored.empty()) vendored += "; ";
        vendored += py::str(v["name"]);
    }
    const auto& mg = packages().at("midigenesis");
    const std::size_t src = b.addPackage("midigenesis-source", rel::str("MidiGenesis"), rel::str(version), "MIT", "NOASSERTION", mg.supplier,
                                         "Original MidiGenesis source, MIT (LICENSE). Vendored algorithms are original implementations: " + vendored,
                                         "SOURCE");
    b.relate("SPDXRef-DOCUMENT", "DESCRIBES", b.id(src));
    for (const auto& r : sourceFiles(root)) {
        const std::string bytes = rel::readBytes(root / pathFromUtf8(r)).value_or("");
        const std::string text = rel::universalNewlines(rel::decodeReplace(bytes));
        const auto foreign = r != "LICENSE" ? foreignLicense(text) : std::nullopt;
        if (foreign) {
            b.unresolved.emplace_back(r, "third-party license text in source: '" + *foreign + "'");
            b.addFile(bytes, "./" + r, "NOASSERTION", src, "UNRESOLVED: third-party license text found");
        } else {
            b.addFile(bytes, "./" + r, "MIT", src);
        }
    }
    const py::Value toolList = deps.get("build_tools", py::Value::array());
    for (const auto& t : toolList.items()) {
        const std::string name = py::str(t["name"]);
        const std::string lic = b.freeTextLicense(py::str(t["license"]));
        const py::Value scope = t.get("scope", rel::str(""));
        const std::size_t tp = b.addPackage("tool-" + name, t["name"], t.get("verified"), lic, "NOASSERTION", "",
                                            "Not shipped. Scope: " + py::str(scope));
        b.relate(b.id(tp), scope.isStr() && scope.str() == "build" ? "BUILD_TOOL_OF" : "DEV_TOOL_OF", b.id(src));
    }
    const py::Value qtVerV = runtime.count("Qt") ? runtime["Qt"].get("verified", rel::str("NOASSERTION")) : rel::str("NOASSERTION");
    const std::string qtVer = py::str(qtVerV);
    std::map<std::string, std::size_t> made;
    const auto runtimePkg = [&](const std::string& key) -> std::size_t {
        if (made.count(key)) return made[key];
        const PackageMeta& meta = packages().at(key);
        py::Value ver;
        if (key == "qt") ver = qtVerV;
        else if (key == "msvc")
            ver = runtime.count("Microsoft Visual C++ Redistributable") ? runtime["Microsoft Visual C++ Redistributable"].get("verified") : py::Value();
        else if (key == "ffmpeg") ver = rel::str("7.1.3 (as shipped with Qt " + qtVer + ")");
        else if (key == "sqlite") ver = rel::str("3.53.0 (as shipped with Qt " + qtVer + ")");
        else ver = rel::str(version);
        std::string comment = meta.comment;
        if (key == "qt" && runtime.count("Qt")) {
            std::string mods;
            const py::Value modules = runtime["Qt"].get("modules", py::Value::array());
            for (const auto& m : modules.items()) mods += (mods.empty() ? "" : ", ") + py::str(m);
            comment = "Modules linked: " + mods + ". " + py::str(runtime["Qt"].get("license", rel::str("")));
        }
        std::size_t pkg;
        if (key == "midigenesis") {
            pkg = b.addPackage("midigenesis-binary", rel::str(meta.name + " (binary package)"), ver, meta.license, meta.download, meta.supplier, "",
                               "APPLICATION");
            b.relate("SPDXRef-DOCUMENT", "DESCRIBES", b.id(pkg));
            b.relate(b.id(pkg), "GENERATED_FROM", b.id(src));
        } else {
            pkg = b.addPackage(key, rel::str(meta.name), ver, meta.license, meta.download, meta.supplier, comment, "LIBRARY");
            b.relate(b.id(src), key == "qt" || key == "msvc" ? "DEPENDS_ON" : "OTHER", b.id(pkg));
        }
        made[key] = pkg;
        return pkg;
    };
    runtimePkg("qt");
    runtimePkg("msvc");
    if (packageDir) {
        auto fl = rel::walkRel(*packageDir);
        std::sort(fl.begin(), fl.end());
        for (const auto& r : fl) {
            const std::string bytes = rel::readBytes(*packageDir / pathFromUtf8(r)).value_or("");
            const auto hit = matchRule(r);
            if (!hit) {
                b.unresolved.emplace_back(r, "shipped file has no license mapping");
                b.addFile(bytes, "./package/" + r, "NOASSERTION", std::nullopt, "UNRESOLVED: no license mapping; hold distribution until reviewed");
            } else {
                const std::size_t owner = runtimePkg(hit->first);
                const std::string& l = hit->second;
                if (l.size() >= kSqlite.size() && l.compare(l.size() - kSqlite.size(), kSqlite.size(), kSqlite) == 0) runtimePkg("sqlite");
                b.addFile(bytes, "./package/" + r, l, owner);
            }
        }
    }
    for (std::size_t i = 0; i < b.pkgs.size(); ++i) {
        if (b.pkgFiles[i].empty()) continue;
        auto pvc = py::Value::object();
        pvc.set("packageVerificationCodeValue", rel::str(verificationCode(b, b.pkgFiles[i])));
        b.pkgs[i].set("packageVerificationCode", pvc);
        auto hf = py::Value::array();
        for (std::size_t f : b.pkgFiles[i]) hf.push(b.files[f]["SPDXID"]);
        b.pkgs[i].set("hasFiles", hf);
    }
    const auto both = py::Value::array({py::Value::array(b.pkgs), py::Value::array(b.files)});
    const std::string digest = rel::sha256Hex(py::dumps(rel::sortKeys(both))).substr(0, 32);
    auto doc = py::Value::object();
    doc.set("spdxVersion", rel::str("SPDX-2.3"));
    doc.set("dataLicense", rel::str("CC0-1.0"));
    doc.set("SPDXID", rel::str("SPDXRef-DOCUMENT"));
    doc.set("name", rel::str("MidiGenesis-" + version + (packageDir ? "-package" : "-source")));
    doc.set("documentNamespace", rel::str("https://spdx.org/spdxdocs/midigenesis-" + version + "-" + digest));
    auto ci = py::Value::object();
    ci.set("created", rel::str(created));
    ci.set("creators", py::Value::array({rel::str("Tool: midigenesis-sbom.py-1")}));
    ci.set("comment", rel::str("License facts only; not legal advice."));
    doc.set("creationInfo", ci);
    doc.set("packages", py::Value::array(b.pkgs));
    doc.set("files", py::Value::array(b.files));
    doc.set("relationships", py::Value::array(b.relationships));
    auto ex = py::Value::array();
    for (const auto& [k, v] : b.extracted) ex.push(v);
    doc.set("hasExtractedLicensingInfos", ex);
    return doc;
}

std::string nowUtc() {
    using namespace std::chrono;
    const auto now = floor<seconds>(system_clock::now());
    const auto day = floor<days>(now);
    const year_month_day ymd{day};
    const hh_mm_ss hms{now - day};
    char buf[40];
    std::snprintf(buf, sizeof buf, "%04d-%02u-%02uT%02d:%02d:%02dZ", static_cast<int>(ymd.year()), static_cast<unsigned>(ymd.month()),
                  static_cast<unsigned>(ymd.day()), static_cast<int>(hms.hours().count()), static_cast<int>(hms.minutes().count()),
                  static_cast<int>(hms.seconds().count()));
    return buf;
}

std::string argValue(const std::vector<std::string>& args, const std::string& name) {
    for (std::size_t i = 0; i + 1 < args.size(); ++i)
        if (args[i] == name) return args[i + 1];
    return "";
}

int sbom(const Context& ctx) {
    gRepo = ctx.root;
    const std::string packageArg = argValue(ctx.args, "--package");
    std::string outArg = argValue(ctx.args, "--out");
    if (outArg.empty()) outArg = "sbom.spdx.json";
    std::optional<fs::path> packageDir;
    if (!packageArg.empty()) {
        std::error_code ec;
        if (!fs::is_directory(rel::argPath(packageArg), ec)) {
            std::cout << "error: package directory not found: " << rel::pyPathStr(packageArg) << "\n";
            return kExitError;
        }
        packageDir = rel::argPath(packageArg);
    }
    std::string created = argValue(ctx.args, "--created");
    if (created.empty()) created = nowUtc();
    Builder b;
    py::Value doc;
    try {
        doc = build(ctx.root, packageDir, created, b);
    } catch (const BuildError& e) {
        std::cout << "error: " << e.what << "\n";
        return kExitError;
    }
    rel::writeTextPlatform(rel::argPath(outArg), py::dumps(doc, 2) + "\n");
    std::cout << "SBOM " << rel::pyPathStr(outArg) << ": " << b.pkgs.size() << " packages, " << b.files.size() << " files, "
              << b.unresolved.size() << " unresolved\n";
    if (!b.unresolved.empty()) {
        std::cout << "UNRESOLVED (no license mapping or failed review):\n";
        for (const auto& [item, why] : b.unresolved) std::cout << "  " << item << ": " << why << "\n";
        std::cout << "HOLD DISTRIBUTION: resolve every item above (owner review, notice entry, license rule) or remove it from the package.\n";
        return kExitDefects;
    }
    std::cout << "No unresolved items: every inventoried file maps to a license rule. License facts only; this does not clear "
                 "notice/source-offer obligations (see docs/lab/engineering/licenses-review/review-register.md).\n";
    return kExitOk;
}

// ---- planted cases (the former tests/scripts/test_sbom.py)
const std::string kCreated = "2026-01-01T00:00:00Z";
const std::vector<std::pair<std::string, std::string>> kMapped = {
    {"bin/Qt6Core.dll", "LGPL-3.0-only"},
    {"bin/Qt6Widgets.dll", "LGPL-3.0-only"},
    {"plugins/platforms/qwindows.dll", "LGPL-3.0-only"},
    {"plugins/multimedia/ffmpegmediaplugin.dll", "LGPL-3.0-only"},
    {"translations/qt_de.qm", "LGPL-3.0-only"},
    {"bin/avcodec-61.dll", "LGPL-2.1-or-later"},
    {"bin/avutil-59.dll", "LGPL-2.1-or-later"},
    {"bin/swresample-5.dll", "LGPL-2.1-or-later"},
    {"bin/swscale-8.dll", "LGPL-2.1-or-later"},
    {"bin/vcruntime140.dll", "LicenseRef-MSVC-Redistributable"},
    {"bin/vcruntime140_1.dll", "LicenseRef-MSVC-Redistributable"},
    {"bin/msvcp140.dll", "LicenseRef-MSVC-Redistributable"},
    {"bin/concrt140.dll", "LicenseRef-MSVC-Redistributable"},
    {"bin/midigenesis.exe", "MIT"},
    {"bin/midigenesis_studio.exe", "MIT"},
    {"bin/extensions/sample_extension/sample_extension.exe", "MIT"},
    {"bin/extensions/sample_extension/extension.json", "MIT"},
    {"share/midigenesis/LICENSE", "MIT"},
    {"share/midigenesis/THIRD_PARTY_NOTICES.md", "MIT"},
};

void makeTree(const fs::path& d, const std::vector<std::string>& paths) {
    for (const auto& r : paths) py::writeText(d / "pkg" / pathFromUtf8(r), "synthetic " + r);
}
std::vector<std::string> mappedPaths() {
    std::vector<std::string> v;
    for (const auto& m : kMapped) v.push_back(m.first);
    return v;
}

std::optional<py::Value> loadDoc(const fs::path& d) {
    const auto t = rel::readBytes(d / "sbom.spdx.json");
    if (!t) return std::nullopt;
    return py::loads(*t);
}
const py::Value* fileByName(const py::Value& doc, const std::string& name) {
    for (const auto& f : doc["files"].items())
        if (f["fileName"].str() == name) return &f;
    return nullptr;
}

int run(const Context& ctx);

std::string requiredFields(const fs::path& d) {
    const auto docO = loadDoc(d);
    if (!docO) return "no SBOM";
    const py::Value& doc = *docO;
    if (doc["spdxVersion"].str() != "SPDX-2.3" || doc["dataLicense"].str() != "CC0-1.0" || doc["SPDXID"].str() != "SPDXRef-DOCUMENT") return "header";
    if (doc["documentNamespace"].str().rfind("https://", 0) != 0) return "namespace";
    if (doc["creationInfo"]["created"].str() != kCreated || doc["creationInfo"]["creators"].items().empty()) return "creationInfo";
    std::set<std::string> ids;
    std::size_t n = 0;
    for (const auto& p : doc["packages"].items()) {
        for (const char* key : {"SPDXID", "name", "downloadLocation", "filesAnalyzed", "licenseConcluded", "licenseDeclared", "copyrightText"})
            if (!p.contains(key)) return std::string("package lacks ") + key;
        ids.insert(p["SPDXID"].str());
        ++n;
    }
    for (const auto& f : doc["files"].items()) {
        for (const char* key : {"SPDXID", "fileName", "checksums", "licenseConcluded", "copyrightText"})
            if (!f.contains(key)) return std::string("file lacks ") + key;
        ids.insert(f["SPDXID"].str());
        ++n;
    }
    if (ids.size() != n) return "SPDXIDs not unique";
    bool describes = false;
    for (const auto& x : doc["relationships"].items()) {
        if (x["spdxElementId"].str() == "SPDXRef-DOCUMENT" && x["relationshipType"].str() == "DESCRIBES") describes = true;
        if (!ids.count(x["relatedSpdxElement"].str()) && x["relatedSpdxElement"].str() != "SPDXRef-DOCUMENT") return "dangling relationship";
    }
    if (!describes) return "no DESCRIBES";
    std::set<std::string> declared;
    for (const auto& e : doc["hasExtractedLicensingInfos"].items()) declared.insert(e["licenseId"].str());
    const std::string text = py::dumps(doc["packages"]) + py::dumps(doc["files"]);
    for (auto p = text.find("LicenseRef-"); p != std::string::npos; p = text.find("LicenseRef-", p + 1)) {
        std::size_t e = p + 11;
        while (e < text.size() && (std::isalnum(static_cast<unsigned char>(text[e])) || text[e] == '.' || text[e] == '-')) ++e;
        if (!declared.count(text.substr(p, e - p))) return "undeclared " + text.substr(p, e - p);
    }
    std::set<std::string> names;
    for (const auto& p : doc["packages"].items()) names.insert(py::str(p["name"]));
    return names.count("Qt") && names.count("FFmpeg (as bundled by Qt Multimedia)") ? "" : "package names";
}

std::vector<ReleaseCase> cases() {
    const std::vector<std::string> pkgArgs = {"--created", kCreated, "--package", "{dir}/pkg", "--out", "{dir}/sbom.spdx.json"};
    std::vector<ReleaseCase> v;
    v.push_back({"mapped_package_tree_passes", [](const fs::path& d, const fs::path&) { makeTree(d, mappedPaths()); }, pkgArgs, 0, {"0 unresolved"}, {},
                 [](const fs::path& d) -> std::string {
                     const auto doc = loadDoc(d);
                     if (!doc) return "no SBOM";
                     for (const auto& [r, lic] : kMapped) {
                         const py::Value* f = fileByName(*doc, "./package/" + r);
                         if (!f) return "missing " + r;
                         if ((*f)["licenseConcluded"].str() != lic) return "license of " + r;
                         std::string s1, s256;
                         for (const auto& c : (*f)["checksums"].items()) (c["algorithm"].str() == "SHA1" ? s1 : s256) = c["checksumValue"].str();
                         if (s256 != rel::sha256Hex("synthetic " + r) || s1.empty()) return "checksums of " + r;
                     }
                     return "";
                 }});
    v.push_back({"sqlite_driver_carries_sqlite_notice", [](const fs::path& d, const fs::path&) { makeTree(d, {"plugins/sqldrivers/qsqlite.dll"}); },
                 pkgArgs, 0, {"0 unresolved"}, {},
                 [](const fs::path& d) -> std::string {
                     const auto doc = loadDoc(d);
                     const py::Value* f = doc ? fileByName(*doc, "./package/plugins/sqldrivers/qsqlite.dll") : nullptr;
                     if (!f) return "missing qsqlite";
                     const std::string l = (*f)["licenseConcluded"].str();
                     return l.find("LGPL-3.0-only") != std::string::npos && l.find("blessing") != std::string::npos ? "" : "license " + l;
                 }});
    v.push_back({"unknown_dll_holds_distribution",
                 [](const fs::path& d, const fs::path&) {
                     auto p = mappedPaths();
                     p.push_back("bin/mystery.dll");
                     makeTree(d, p);
                 },
                 pkgArgs, 1, {"UNRESOLVED", "bin/mystery.dll", "HOLD DISTRIBUTION"}, {},
                 [](const fs::path& d) -> std::string {
                     const auto doc = loadDoc(d);
                     const py::Value* f = doc ? fileByName(*doc, "./package/bin/mystery.dll") : nullptr;
                     return f && (*f)["licenseConcluded"].str() == "NOASSERTION" ? "" : "mystery.dll not NOASSERTION";
                 }});
    int k = 0;
    for (const char* r : {"bin/models/weights/model.safetensors", "bin/soundfonts/General.sf2", "bin/models/x.onnx", "bin/models/manifests/candidates.json"}) {
        const std::string rr(r);
        v.push_back({"never_mapped_" + std::to_string(++k), [rr](const fs::path& d, const fs::path&) { makeTree(d, {"bin/midigenesis.exe", rr}); }, pkgArgs,
                     1, {rr}});
    }
    v.push_back({"spdx_required_fields", [](const fs::path& d, const fs::path&) { makeTree(d, mappedPaths()); }, pkgArgs, 0, {"0 unresolved"}, {},
                 &requiredFields});
    v.push_back({"repository_mode_lists_mit_source", [](const fs::path&, const fs::path&) {}, {"--created", kCreated, "--out", "{dir}/sbom.spdx.json"}, 0,
                 {"0 unresolved"}, {},
                 [](const fs::path& d) -> std::string {
                     const auto doc = loadDoc(d);
                     if (!doc) return "no SBOM";
                     std::map<std::string, std::string> decl;
                     for (const auto& p : (*doc)["packages"].items()) decl[py::str(p["name"])] = p["licenseDeclared"].str();
                     if (decl["MidiGenesis"] != "MIT" || decl["Qt"] != "LGPL-3.0-only") return "declared licenses";
                     const py::Value* f = fileByName(*doc, "./src/core/random.cpp");
                     return f && (*f)["licenseConcluded"].str() == "MIT" ? "" : "src/core/random.cpp not MIT";
                 }});
    v.push_back({"foreign_license_text_in_source",
                 [](const fs::path& d, const fs::path& repo) {
                     gov::copyFile(repo / "docs/licenses/dependencies.json", d / "repo/docs/licenses/dependencies.json");
                     gov::copyFile(repo / "LICENSE", d / "repo/LICENSE");
                     py::writeText(d / "repo/src/ok.cpp", "int ok() { return 1; }\n");
                     py::writeText(d / "repo/src/copied.cpp", "// licensed under the GNU General Public License v3\n");
                 },
                 {"--root", "{dir}/repo", "--created", kCreated, "--out", "{dir}/sbom.spdx.json"}, 1, {"src/copied.cpp"}, {"src/ok.cpp"}});
    v.push_back({"output_is_deterministic", [](const fs::path& d, const fs::path&) { makeTree(d, mappedPaths()); }, pkgArgs, 0, {"0 unresolved"}, {},
                 [](const fs::path& d) -> std::string {
                     const std::string first = rel::readBytes(d / "sbom.spdx.json").value_or("a");
                     Context c2;
                     c2.root = gRepo;
                     c2.args = {"--created", kCreated, "--package", utf8(d / "pkg"), "--out", utf8(d / "second.json")};
                     runCaptured(&run, c2);
                     return rel::readBytes(d / "second.json").value_or("b") == first ? "" : "second SBOM differs";
                 }});
    return v;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return rel::plantCases(cases(), *dir, ctx.root, "sbom");
    return sbom(ctx);
}

void selfTest(Cases& c, const Context& ctx) {
    c.expect("foreign_gpl", foreignLicense("x GNU  Lesser\nGeneral Public y").value_or("") == "GNU  Lesser\nGeneral Public");
    c.expect("foreign_spdx_backtrack", foreignLicense("SPDX-License-Identifier: MIT").value_or("") == "SPDX-License-Identifier:");
    c.expect("foreign_spdx_tight_mit", !foreignLicense("SPDX-License-Identifier:MIT"));
    c.expect("foreign_copyright", foreignLicense("Copyright (C) 2020").value_or("") == "Copyright (C)");
    c.expect("foreign_none", !foreignLicense("Copyright 2020 GNU General"));
    c.expect("spdx_ref", spdxRef("--Visual Studio 2026 (MSVC)--") == "Visual-Studio-2026-MSVC");
    rel::runCases(c, cases(), ctx.root, &run);
}

}  // namespace

namespace rel {
const std::vector<std::string>& sbomRulePatterns() {
    static const std::vector<std::string> v = [] {
        std::vector<std::string> out;
        for (const auto& r : rules()) out.push_back(r.pattern);
        return out;
    }();
    return v;
}
}  // namespace rel

MG_REPO_CHECK(sbom, "sbom", "MG-133 SPDX 2.3 SBOM of the repository and the installed package (release hold)", run, selfTest);

}  // namespace mg::repo_check
