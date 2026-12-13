// qt-free-core (CTest governance.qt_free_core, governance.qt_free_core_selftest): B6 Qt-free core include guard. Port of
// scripts/qt_free_core_check.py (MG-848, R6-272) with the same rules and messages.
//   mg_repo_check qt-free-core [--root DIR] [--self-test] [--plant DIR]
// Worktree builds no longer compile the Qt-free core tree (owner 2026-12-03, build change B6); gates and CI still do.
// This fast check keeps the MG-009 contract visible on every test run: no source or header that makes up mg_core may
// include a Qt header or a network header.
// Covered files: every source under src/<module>/ for each module of MG_CORE_MODULES in src/CMakeLists.txt (read from
// that file, so a new core module is covered at once; core, midi, theory, generators, analysis, evolution and export
// must be among them), plus every header under include/midigenesis/ except the directories that the MG_CORE_HEADERS
// filter in src/CMakeLists.txt excludes (qt, gui, workspace_qt).
// Refused includes (#include and __has_include, comments and string literals ignored):
//   Qt       <QString>, <QObject> (Q + capital, no extension), <QtCore/...>, any <Qt<Module>/...>, lower-case Qt
//            headers such as <qglobal.h>, "qobject.h" or "qobject" (q-names that do not resolve to a repository file),
//            ui_*.h, moc_*.cpp and *.moc generated files.
//   network  Winsock (winsock.h, winsock2.h, ws2tcpip.h, ws2def.h, mswsock.h), winhttp.h, wininet.h, http.h,
//            websocket.h, iphlpapi.h, windns.h, urlmon.h, POSIX sockets (sys/socket.h, netinet/, arpa/inet.h,
//            netdb.h), curl/, openssl/, boost/asio, asio, httplib.h, cpprest/, QtNetwork/.
// Exit 0 clean ("qt_free_core_check: OK ..."), 1 refused (one line per finding), 2 unreadable layout.
// The configure-time mg_core link check in src/CMakeLists.txt is a separate guard and is not touched by this check.
#include <cstdio>
#include <iostream>
#include <regex>
#include <set>
#include <tuple>

#include "checks/gov_text.h"

namespace mg::repo_check {
namespace {

using gov::Plant;

const char* const kRequired[] = {"core", "midi", "theory", "generators", "analysis", "evolution", "export"};
const std::set<std::string> kSuffixes = {".h", ".hpp", ".hh", ".hxx", ".inl", ".ipp", ".c", ".cc", ".cpp", ".cxx"};

struct LayoutError {
    std::string what;
};

struct Layout {
    std::vector<std::string> modules;
    std::vector<std::string> excluded;
};

Layout coreLayout(const fs::path& root) {
    const auto text = py::readText(root / "src" / "CMakeLists.txt");
    if (!text) throw LayoutError{"[Errno 2] No such file or directory: 'src/CMakeLists.txt'"};
    static const std::regex modulesRe(R"(set\(\s*MG_CORE_MODULES\s+([^)]*)\))");
    static const std::regex filterRe(R"re(list\(\s*FILTER\s+MG_CORE_HEADERS\s+EXCLUDE\s+REGEX\s+"/\(([^)]*)\)/"\s*\))re");
    std::smatch m;
    if (!std::regex_search(*text, m, modulesRe))
        throw LayoutError{"src/CMakeLists.txt: set(MG_CORE_MODULES ...) not found"};
    Layout l;
    l.modules = py::split(m[1].str());
    std::vector<std::string> missing;
    for (const char* req : kRequired)
        if (std::find(l.modules.begin(), l.modules.end(), req) == l.modules.end()) missing.push_back(req);
    if (!missing.empty()) {
        std::string s;
        for (std::size_t i = 0; i < missing.size(); ++i) s += (i ? ", " : "") + missing[i];
        throw LayoutError{"src/CMakeLists.txt: MG_CORE_MODULES lacks required module(s) " + s};
    }
    std::smatch h;
    if (!std::regex_search(*text, h, filterRe))
        throw LayoutError{"src/CMakeLists.txt: list(FILTER MG_CORE_HEADERS EXCLUDE REGEX \"/(...)/\") not found"};
    const std::string group = h[1].str();
    std::size_t start = 0;
    while (true) {
        const auto bar = group.find('|', start);
        const std::string part = group.substr(start, bar == std::string::npos ? std::string::npos : bar - start);
        if (!part.empty()) l.excluded.push_back(part);
        if (bar == std::string::npos) break;
        start = bar + 1;
    }
    std::error_code ec;
    for (const auto& mod : l.modules)
        if (!fs::is_directory(root / "src" / pathFromUtf8(mod), ec))
            throw LayoutError{"src/" + mod + ": core module directory listed in MG_CORE_MODULES does not exist"};
    return l;
}

std::vector<fs::path> coveredFiles(const fs::path& root, const Layout& l) {
    std::vector<fs::path> files;
    for (const auto& mod : l.modules)
        for (const auto& p : gov::rglobFiles(root / "src" / pathFromUtf8(mod)))
            if (kSuffixes.count(gov::suffix(p))) files.push_back(p);
    const fs::path inc = root / "include" / "midigenesis";
    for (const auto& p : gov::rglobFiles(inc)) {
        if (!kSuffixes.count(gov::suffix(p))) continue;
        const std::string r = relPosix(inc, p);
        const std::string first = r.substr(0, r.find('/'));
        if (std::find(l.excluded.begin(), l.excluded.end(), first) != l.excluded.end()) continue;
        files.push_back(p);
    }
    return files;
}

// TOKEN_RE substitution of the script: block comments, line comments, preprocessor lines (kept), raw strings,
// string and character literals; every non-newline character of a removed token becomes a space.
std::string stripCommentsAndStrings(const std::string& t) {
    std::string out = t;
    const std::size_t n = t.size();
    const auto blank = [&](std::size_t a, std::size_t b) {
        for (std::size_t k = a; k < b; ++k)
            if (out[k] != '\n') out[k] = ' ';
    };
    std::size_t i = 0;
    while (i < n) {
        const char c = t[i];
        // 1. block comment /* ... */ (needs its end)
        if (c == '/' && i + 1 < n && t[i + 1] == '*') {
            const auto e = t.find("*/", i + 2);
            if (e != std::string::npos) {
                blank(i, e + 2);
                i = e + 2;
                continue;
            }
        }
        // 2. line comment
        if (c == '/' && i + 1 < n && t[i + 1] == '/') {
            auto e = t.find('\n', i);
            if (e == std::string::npos) e = n;
            blank(i, e);
            i = e;
            continue;
        }
        // 3. preprocessor line at a line start ([ \t]* then #): kept
        if (i == 0 || t[i - 1] == '\n') {
            std::size_t k = i;
            while (k < n && (t[k] == ' ' || t[k] == '\t')) ++k;
            if (k < n && t[k] == '#') {
                auto e = t.find('\n', k);
                if (e == std::string::npos) e = n;
                i = e;
                continue;
            }
        }
        // 4. raw string R"delim( ... )delim"  (delim: up to 16 chars, no '(', whitespace or '"')
        if (c == 'R' && i + 1 < n && t[i + 1] == '"') {
            std::size_t k = i + 2;
            std::string delim;
            bool ok = false;
            while (k < n && delim.size() <= 16) {
                const char d = t[k];
                if (d == '(') {
                    ok = true;
                    break;
                }
                if (d == '"' || d == ' ' || d == '\t' || d == '\n' || d == '\r' || d == '\f' || d == '\v') break;
                delim += d;
                ++k;
            }
            if (ok && delim.size() <= 16) {
                const std::string close = ")" + delim + "\"";
                const auto e = t.find(close, k + 1);
                if (e != std::string::npos) {
                    blank(i, e + close.size());
                    i = e + close.size();
                    continue;
                }
            }
        }
        // 5./6. string and character literals on one line
        if (c == '"' || c == '\'') {
            std::size_t k = i + 1;
            bool closed = false;
            while (k < n) {
                if (t[k] == '\\' && k + 1 < n) {
                    k += 2;
                    continue;
                }
                if (t[k] == c) {
                    closed = true;
                    break;
                }
                if (t[k] == '\n' || t[k] == '\\') break;
                ++k;
            }
            if (closed) {
                blank(i, k + 1);
                i = k + 1;
                continue;
            }
        }
        ++i;
    }
    return out;
}

bool resolvesInRepo(const fs::path& root, const fs::path& src, const std::string& name) {
    std::error_code ec;
    const fs::path n = pathFromUtf8(name);
    return fs::is_regular_file(src.parent_path() / n, ec) || fs::is_regular_file(root / "include" / n, ec) ||
           fs::is_regular_file(root / "src" / n, ec);
}

std::string classify(const fs::path& root, const fs::path& src, const std::string& name) {
    static const std::regex net0(
        R"(^(winsock|winsock2|ws2tcpip|ws2def|mswsock|winhttp|wininet|http|websocket|iphlpapi|windns|urlmon)\.h$)",
        std::regex::icase);
    static const std::regex net1(R"(^(sys/socket\.h|arpa/inet\.h|netdb\.h|httplib\.h|asio\.hpp)$)");
    static const std::regex net2(R"(^(netinet|curl|openssl|asio|cpprest|QtNetwork)/)");
    static const std::regex net3(R"(^boost/asio)");
    static const std::regex qt[] = {
        std::regex(R"(^Q[A-Z][A-Za-z0-9]*$)"), std::regex(R"(^Qt[A-Z][A-Za-z0-9]*/)"),
        std::regex(R"(^Qt[A-Z][A-Za-z0-9]*$)"), std::regex(R"((^|/)ui_[A-Za-z0-9_]+\.h$)"),
        std::regex(R"((^|/)moc_[A-Za-z0-9_]+\.cpp$)"), std::regex(R"(\.moc$)")};
    static const std::regex qtLower(R"(^q[a-z0-9_]+(\.h)?$)");
    if (std::regex_search(name, net0)) return resolvesInRepo(root, src, name) ? std::string() : "network header";
    if (std::regex_search(name, net1) || std::regex_search(name, net2) || std::regex_search(name, net3))
        return "network header";
    for (const auto& re : qt)
        if (std::regex_search(name, re)) return "Qt header";
    if (std::regex_search(name, qtLower) && name != "queue" && !resolvesInRepo(root, src, name)) return "Qt header";
    return {};
}

struct Result {
    std::vector<std::string> findings;
    std::size_t files = 0;
    std::vector<std::string> dirs;
};

Result check(const fs::path& root) {
    const Layout l = coreLayout(root);
    const auto files = coveredFiles(root, l);
    static const std::regex includeRe(R"re(^\s*#\s*include\s*([<"])([^>"]+)[>"])re");
    static const std::regex hasIncludeRe(R"re(__has_include\s*\(\s*([<"])([^>"]+)[>"]\s*\))re");
    Result r;
    r.files = files.size();
    for (const auto& path : files) {
        const std::string text = stripCommentsAndStrings(gov::readUniversal(path));
        const auto lines = splitLines(text);
        for (std::size_t ln = 0; ln < lines.size(); ++ln) {
            const std::string& line = lines[ln];
            // Both patterns below need the literal "include"; skipping the other lines changes no result (MAC-TT-1:
            // the per-line regex searches were most of this check's time and of the repo_check self-test).
            if (line.find("include") == std::string::npos) continue;
            std::vector<std::string> hits;
            std::smatch m;
            if (std::regex_search(line, m, includeRe, std::regex_constants::match_continuous))
                hits.push_back(py::strip(m[2].str()));
            for (std::sregex_iterator it(line.begin(), line.end(), hasIncludeRe), end; it != end; ++it)
                hits.push_back(py::strip((*it)[2].str()));
            for (const auto& name : hits) {
                const std::string kind = classify(root, path, name);
                if (!kind.empty())
                    r.findings.push_back(relPosix(root, path) + ":" + std::to_string(ln + 1) + ": includes <" + name +
                                         "> (" + kind + "); mg_core must stay Qt- and network-free");
            }
        }
    }
    for (const auto& m : l.modules) r.dirs.push_back("src/" + m);
    std::string ex;
    for (std::size_t i = 0; i < l.excluded.size(); ++i) ex += (i ? ", " : "") + l.excluded[i];
    r.dirs.push_back("include/midigenesis (all except " + ex + ")");
    return r;
}

int run(const Context& ctx);

int runOn(const fs::path& root, bool quiet, std::vector<std::string>* findings) {
    Result r;
    try {
        r = check(root);
    } catch (const LayoutError& e) {
        if (!quiet) std::cout << "qt_free_core_check: layout error: " << e.what << "\n";
        return kExitError;
    }
    if (findings) *findings = r.findings;
    if (!r.findings.empty()) {
        if (!quiet) {
            for (const auto& f : r.findings) std::cout << "REFUSED " << f << "\n";
            std::cout << "qt_free_core_check: " << r.findings.size() << " finding(s)\n";
        }
        return kExitDefects;
    }
    if (!quiet) {
        std::string d;
        for (std::size_t i = 0; i < r.dirs.size(); ++i) d += (i ? "; " : "") + r.dirs[i];
        std::cout << "qt_free_core_check: covered " << d << "\n";
        std::cout << "qt_free_core_check: OK (" << r.files << " files, no Qt or network includes)\n";
    }
    return kExitOk;
}

// ---- planted cases (the self-test of the script: injections into a copy of the covered tree) ----

struct Mutation {
    enum class Kind { Append, Write, Replace } kind;
    std::string rel;   // repository-relative file
    std::string text;  // appended bytes (Append), file text (Write) or the old text (Replace)
    std::string to;    // Replace: new text
};

struct Case {
    std::string label;
    std::vector<Mutation> muts;
    int wantRc = 0;
    std::string wantText;  // a finding must contain it (and "(wantKind)" when given)
    std::string wantKind;
};

std::string firstFile(const fs::path& root, const std::string& relDir, const std::set<std::string>& suffixes) {
    for (const auto& p : gov::rglobFiles(root / pathFromUtf8(relDir)))
        if (suffixes.count(gov::suffix(p))) return relPosix(root, p);
    return relDir + "/<none>";
}

void copyCoveredTree(const fs::path& repo, const fs::path& dst, const Layout& l) {
    gov::copyFile(repo / "src" / "CMakeLists.txt", dst / "src" / "CMakeLists.txt");
    for (const auto& mod : l.modules) py::copyTree(repo / "src" / pathFromUtf8(mod), dst / "src" / pathFromUtf8(mod));
    py::copyTree(repo / "include" / "midigenesis", dst / "include" / "midigenesis");
}

std::vector<Case> cases(const fs::path& repo, const Layout& l) {
    std::vector<Case> out;
    out.push_back({"clean copy", {}, 0, "", ""});
    std::vector<std::tuple<std::string, std::string, std::string>> refused = {
        {"src/core", "#include <QString>", "Qt header"},
        {"src/midi", "#include <QtCore/QObject>", "Qt header"},
        {"src/theory", "  #  include <QtGui/QColor>", "Qt header"},
        {"src/generators", "#include <qglobal.h>", "Qt header"},
        {"src/analysis", "#include \"qobject\"", "Qt header"},
        {"src/evolution", "#include <QtNetwork/QTcpSocket>", "network header"},
        {"src/export", "#include <winsock2.h>", "network header"},
        {"src/export", "#include <curl/curl.h>", "network header"},
        {"src/core", "#include <sys/socket.h>", "network header"},
        {"src/midi", "#if __has_include(<QObject>)\n#endif", "Qt header"},
        {"src/theory", "#include \"ui_mainwindow.h\"", "Qt header"},
        {"src/generators", "#include <winhttp.h>  // comment after", "network header"},
    };
    for (const auto& mod : l.modules)
        if (std::find(std::begin(kRequired), std::end(kRequired), mod) == std::end(kRequired))
            refused.emplace_back("src/" + mod, "#include <QCoreApplication>", "Qt header");
    for (const auto& [dir, line, kind] : refused) {
        const std::string target = firstFile(repo, dir, kSuffixes);
        const std::string first = py::strip(line.substr(0, line.find('\n')));
        out.push_back({dir + " " + first, {{Mutation::Kind::Append, target, "\n" + line + "\n", ""}}, 1, target + ":", kind});
    }
    const std::string header = firstFile(repo, "include/midigenesis/core", {".h"});
    out.push_back({"include/midigenesis/core header", {{Mutation::Kind::Append, header, "\n#include <QVariant>\n", ""}}, 1,
                   header, ""});
    const std::string target = firstFile(repo, "src/core", {".cpp"});
    const std::string parent = target.substr(0, target.rfind('/'));
    Case allowed{"comments, literals, repo q-header, excluded dirs",
                 {{Mutation::Kind::Append, target,
                   "\n// #include <QString>\n/* #include <winsock2.h>\n#include <QObject> */\n"
                   "static const char* kMgSelfTest = \"#include <QtCore/QObject>\";\n"
                   "static const char* kMgSelfTestRaw = R\"x(\n#include <QWidget>\n)x\";\n"
                   "#include \"quantize_selftest.h\"\n",
                   ""},
                  {Mutation::Kind::Write, parent + "/quantize_selftest.h", "#pragma once\n", ""}},
                 0, "", ""};
    for (const auto& ex : l.excluded)
        allowed.muts.push_back({Mutation::Kind::Write, "include/midigenesis/" + ex + "/selftest_qt.h",
                                "#include <QObject>\n#include <QtNetwork/QNetworkReply>\n", ""});
    out.push_back(allowed);
    out.push_back({"MG_CORE_MODULES without core",
                   {{Mutation::Kind::Replace, "src/CMakeLists.txt", "set(MG_CORE_MODULES core midi", "set(MG_CORE_MODULES midi"}},
                   2, "", ""});
    out.push_back({"MG_CORE_MODULES with a missing directory",
                   {{Mutation::Kind::Replace, "src/CMakeLists.txt", "set(MG_CORE_MODULES core",
                     "set(MG_CORE_MODULES core ghostmodule"}},
                   2, "", ""});
    out.push_back({"restored copy", {}, 0, "", ""});
    return out;
}

// Applies the mutations; returns the undo list (original bytes, or "" plus created=true).
struct Undo {
    std::string rel;
    std::optional<std::string> original;  // nullopt: the file was created
};

std::optional<std::string> readBytes(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

std::vector<Undo> apply(const fs::path& root, const std::vector<Mutation>& muts) {
    std::vector<Undo> undo;
    for (const auto& m : muts) {
        const fs::path p = root / pathFromUtf8(m.rel);
        auto orig = readBytes(p);
        undo.push_back({m.rel, orig});
        if (m.kind == Mutation::Kind::Append) {
            py::writeText(p, orig.value_or(std::string()) + m.text);
        } else if (m.kind == Mutation::Kind::Write) {
            py::writeText(p, m.text);
        } else {
            std::string t = orig.value_or(std::string());
            const auto pos = t.find(m.text);
            if (pos != std::string::npos) t.replace(pos, m.text.size(), m.to);
            py::writeText(p, t);
        }
    }
    return undo;
}

void restore(const fs::path& root, const std::vector<Undo>& undo) {
    for (auto it = undo.rbegin(); it != undo.rend(); ++it) {
        const fs::path p = root / pathFromUtf8(it->rel);
        std::error_code ec;
        if (it->original) py::writeText(p, *it->original);
        else fs::remove(p, ec);
    }
}

std::string slug(const std::string& label) {
    std::string s;
    for (char c : label) s += gov::isIdent(c) && static_cast<unsigned char>(c) < 0x80 ? c : '_';
    return s;
}

void selfTest(Cases& c, const Context& ctx) {
    Layout l;
    try {
        l = coreLayout(ctx.root);
    } catch (const LayoutError& e) {
        c.expect("layout", false, e.what);
        return;
    }
    TempTree t("qt_free_core");
    copyCoveredTree(ctx.root, t.root(), l);
    for (const auto& cs : cases(ctx.root, l)) {
        const auto undo = apply(t.root(), cs.muts);
        std::vector<std::string> findings;
        const int rc = runOn(t.root(), true, &findings);
        bool lineOk = cs.wantText.empty();
        for (const auto& f : findings)
            if (f.find(cs.wantText) != std::string::npos &&
                (cs.wantKind.empty() || f.find("(" + cs.wantKind + ")") != std::string::npos))
                lineOk = true;
        std::string got;
        for (const auto& f : findings) got += "\n  " + f;
        c.expect(cs.label, rc == cs.wantRc && lineOk,
                 "rc=" + std::to_string(rc) + " (want " + std::to_string(cs.wantRc) + "), findings:" + got);
        // The excluded-directory files of the allowed case stay, as in the script (they never change a verdict).
        std::vector<Undo> keep;
        for (const auto& u : undo)
            if (u.rel.rfind("include/midigenesis/", 0) == 0 && u.rel.find("/selftest_qt.h") != std::string::npos) continue;
            else keep.push_back(u);
        restore(t.root(), keep);
    }
}

int writePlants(const Context& ctx, const fs::path& dir) {
    Layout l;
    try {
        l = coreLayout(ctx.root);
    } catch (const LayoutError& e) {
        std::cout << "qt_free_core_check: layout error: " << e.what << "\n";
        return kExitError;
    }
    std::error_code ec;
    fs::create_directories(dir, ec);
    int i = 0;
    std::string index;
    for (const auto& cs : cases(ctx.root, l)) {
        char buf[8];
        std::snprintf(buf, sizeof buf, "%02d", i++);
        const std::string name = std::string(buf) + "_" + slug(cs.label);
        const fs::path dest = dir / name;
        fs::remove_all(dest, ec);
        copyCoveredTree(ctx.root, dest, l);
        apply(dest, cs.muts);
        index += name + "\t" + cs.label + "\n";
    }
    py::writeText(dir / "index.tsv", index);
    std::cout << "qt-free-core: " << i << " planted cases written\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (const auto dir = gov::plantDir(ctx)) return writePlants(ctx, *dir);
    return runOn(ctx.root, false, nullptr);
}

}  // namespace

MG_REPO_CHECK(qt_free_core, "qt-free-core", "B6: no Qt or network include in any mg_core source or header", run, selfTest);

}  // namespace mg::repo_check
