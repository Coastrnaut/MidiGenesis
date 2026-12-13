// source-register (CTest governance.source_register_duplicates, governance.source_register_negative; RP-174, MG-854;
// record files since MG-1113 amendment 001): finds doubled, misplaced and damaged records in the research source
// register and merge damage in its Markdown view. The register is read by helpers/source_register.h; this check prints
// every problem that reader finds and adds its own: doubled DOI or arXiv number, similar titles, stray files, no header.
//   mg_repo_check source-register [--register PATH] [--markdown PATH] [--format text|json] [--strict] [--root DIR]
//   mg_repo_check source-register --unpack DIR [--register PATH]
//   mg_repo_check source-register --self-test | --plant DIR
//   --register PATH  register/ folder (default tools/repo_check/data/research/register), or a single sources.json
//   --markdown PATH  source-register.md (default tools/repo_check/data/research/source-register.md; union-merged view)
//   --unpack DIR     writes every record as its own indented file, sources/S001.json and feature-map/MG-137.json (the
//                    layout until the commit that header.json names), to read one record or to compare with that commit
// Output: one line per finding "<SEVERITY> <rule>: <detail>", then "source register: <E> errors, <W> warnings".
// Exit 0 no errors (warnings allowed unless --strict), 1 findings, 2 usage or I/O error ("ERROR usage: ..." or
// "ERROR io: ..." on stderr). Markdown-versus-JSON id drift is research-register's rule.
// The two temporary git repository cases run in tests/repo_check/r6-278/merge_driver.cmake (this program starts no process).
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>

#include "checks/register_util.h"

namespace mg::repo_check {
namespace {

using notetext::startsWith;

const char* kRegisterRel = "tools/repo_check/data/research/register";
const char* kMarkdownRel = "tools/repo_check/data/research/source-register.md";
const char* kResearchRel = "tools/repo_check/data/research";

// ---------------------------------------------------------------- report
struct Item {
    std::string severity, rule, detail;
};

struct Report {
    std::vector<Item> items;
    void add(std::string sev, std::string rule, std::string detail) {
        items.push_back({std::move(sev), std::move(rule), std::move(detail)});
    }
    std::size_t count(std::string_view sev) const {
        std::size_t n = 0;
        for (const auto& i : items) n += i.severity == sev ? 1 : 0;
        return n;
    }
    std::vector<std::string> lines() const {
        std::vector<std::string> out;
        for (const auto& i : items) out.push_back(i.severity + " " + i.rule + ": " + i.detail);
        return out;
    }
};

// ---------------------------------------------------------------- keys
std::string normDoi(const py::Value* v) {
    if (!v || !v->isStr()) return {};
    std::string s = py::lowerAscii(py::strip(v->str()));
    for (const char* p : {"https://doi.org/", "http://doi.org/", "https://dx.doi.org/", "http://dx.doi.org/", "doi:"})
        if (startsWith(s, p)) s = s.substr(std::string_view(p).size());
    s = notetext::rstripChars(py::strip(s), ".");
    static const std::set<std::string> noDoi = {"", "none", "n/a", "na", "-", "null"};
    if (noDoi.count(s) || !startsWith(s, "10.")) return {};
    return s;
}

std::string arxivId(const py::Value& entry) {
    std::string blob;
    bool first = true;
    for (const char* k : {"doi", "url", "venue", "verified_via"}) {
        const py::Value* v = entry.find(k);
        blob += (first ? "" : " ") + (v ? py::str(*v) : std::string());
        first = false;
    }
    static const std::regex neu(R"((?:arxiv\.org/(?:abs|pdf)/|10\.48550/arxiv\.|arxiv:)(\d{4}\.\d{4,5})(?:v\d+)?)",
                                std::regex::icase);
    static const std::regex old(R"((?:arxiv\.org/(?:abs|pdf)/|arxiv:)([a-z\-]+(?:\.[a-z]{2})?/\d{7})(?:v\d+)?)",
                                std::regex::icase);
    std::smatch m;
    if (std::regex_search(blob, m, neu) || std::regex_search(blob, m, old)) return py::lowerAscii(m[1].str());
    return {};
}

// NFKC + casefold for the characters a title can reasonably hold (plan Assumption A1).
void foldInto(std::u32string& out, char32_t c) {
    if (c >= 0xFF01 && c <= 0xFF5E) c -= 0xFEE0;  // fullwidth ASCII
    switch (c) {
        case 0x00A0: case 0x2000: case 0x2001: case 0x2002: case 0x2003: case 0x2004: case 0x2005: case 0x2006:
        case 0x2007: case 0x2008: case 0x2009: case 0x200A: case 0x202F: case 0x205F: case 0x3000: out += U' '; return;
        case 0x00AA: out += U'a'; return;
        case 0x00BA: out += U'o'; return;
        case 0x00B2: out += U'2'; return;
        case 0x00B3: out += U'3'; return;
        case 0x00B9: out += U'1'; return;
        case 0x00B5: out += 0x03BC; return;
        case 0x00BC: out += U"1⁄4"; return;
        case 0x00BD: out += U"1⁄2"; return;
        case 0x00BE: out += U"3⁄4"; return;
        case 0x00DF: out += U"ss"; return;
        case 0x0130: out += U"i̇"; return;
        case 0x0149: out += U"ʼn"; return;
        case 0x0178: out += 0x00FF; return;
        case 0x017F: out += U's'; return;
        case 0x03C2: out += 0x03C3; return;
        case 0xFB00: out += U"ff"; return;
        case 0xFB01: out += U"fi"; return;
        case 0xFB02: out += U"fl"; return;
        case 0xFB03: out += U"ffi"; return;
        case 0xFB04: out += U"ffl"; return;
        case 0xFB05: case 0xFB06: out += U"st"; return;
        default: break;
    }
    if (c >= 'A' && c <= 'Z') c += 32;
    else if (c >= 0xC0 && c <= 0xDE && c != 0xD7) c += 32;
    else if (c >= 0x0100 && c <= 0x0137 && c % 2 == 0) c += 1;
    else if (c >= 0x0139 && c <= 0x0148 && c % 2 == 1) c += 1;
    else if (c >= 0x014A && c <= 0x0177 && c % 2 == 0) c += 1;
    else if (c >= 0x0179 && c <= 0x017E && c % 2 == 1) c += 1;
    else if (c >= 0x0391 && c <= 0x03A9 && c != 0x03A2) c += 32;
    else if (c >= 0x0410 && c <= 0x042F) c += 32;
    else if (c >= 0x0400 && c <= 0x040F) c += 80;
    out += c;
}

std::string normTitle(const py::Value* t) {
    const std::string s = t && t->truthy() ? py::str(*t) : std::string();
    std::u32string folded;
    for (char32_t c : py::codepoints(s)) foldInto(folded, c);
    // re.sub(r"[^\w]+", " ", t) then " ".join(t.split())
    std::vector<std::string> words;
    std::string cur;
    for (char32_t c : folded) {
        if (regutil::wordChar(c)) {
            py::appendUtf8(cur, c);
        } else if (!cur.empty()) {
            words.push_back(cur);
            cur.clear();
        }
    }
    if (!cur.empty()) words.push_back(cur);
    return notetext::join(words, " ");
}

// ---------------------------------------------------------------- records
// Where a record is: a line of the file given with --register, or a file of the register folder and, in the record
// files, its line.
struct Loc {
    std::string file;
    long long line = 0;
};
std::string where(const Loc& l) {
    if (l.file.empty()) return "line " + std::to_string(l.line);
    return l.line ? l.file + " line " + std::to_string(l.line) : l.file;
}

// The records this check looks at: the header and the sources. (Doubled features are the reader's finding.)
struct Record {
    Loc loc;
    bool header = false;
    py::Value obj;
};

std::vector<Record> recordsFromLegacy(const std::string& text, Report& rep, const std::string& name) {
    std::string err;
    auto data = py::loads(text, &err);
    if (!data) {
        const auto j = sreg::splitJsonError(err);
        rep.add("ERROR", "sources.parse_error",
                name + " line " + std::to_string(j.line) + ": " + j.msg + " at column " + std::to_string(j.column));
        return {};
    }
    std::map<std::string, std::vector<long long>> idLines;
    static const std::regex idLine(R"re(^\s*"id":\s*"([^"]+)")re");
    long long n = 0;
    for (const auto& l : splitLines(text)) {
        ++n;
        std::smatch m;
        if (std::regex_search(l, m, idLine)) idLines[m[1].str()].push_back(n);
    }
    std::vector<Record> out;
    out.push_back({Loc{{}, 1}, true, py::Value::object()});
    std::map<std::string, std::size_t> seen;
    if (const py::Value* s = data->find("sources"); s && s->isArr())
        for (const auto& e : s->items()) {
            const py::Value* idv = e.isObj() ? e.find("id") : nullptr;
            const std::string key = idv && idv->isStr() ? idv->str() : std::string("\x01");
            const std::size_t k = seen[key]++;
            std::vector<long long> ln = idLines.count(key) ? idLines[key] : std::vector<long long>{0};
            out.push_back({Loc{{}, ln[std::min(k, ln.size() - 1)]}, false, e});
        }
    return out;
}

std::vector<Record> recordsFromFiles(const sreg::Files& files, Report& rep) {
    std::vector<Record> out;
    for (const auto& [path, raw] : files) {
        const bool record = path == sreg::kSources.name || path == sreg::kFeatures.name;
        const bool old = startsWith(path, sreg::kSources.oldFolder) || startsWith(path, sreg::kFeatures.oldFolder);
        if (record || old || path == ".gitattributes") continue;  // the reader's part
        if (path != "header.json" && path != "excluded.json") {
            rep.add("ERROR", "sources.bad_file",
                    path + " (expected header.json, excluded.json, sources.jsonl and feature-map.jsonl)");
            continue;
        }
        if (const std::string u = sreg::utf8Error(raw); !u.empty()) {
            rep.add("ERROR", "sources.parse_error", path + ": " + u);
            continue;
        }
        std::string_view body = raw;
        if (body.size() >= 3 && body.substr(0, 3) == "\xEF\xBB\xBF") body.remove_prefix(3);  // utf-8-sig
        std::string err;
        auto obj = py::loads(body, &err);
        if (!obj) {
            rep.add("ERROR", "sources.parse_error", path + ": " + sreg::splitJsonError(err).msg);
            continue;
        }
        if (path == "header.json") out.push_back({Loc{path, 0}, true, std::move(*obj)});
    }
    sreg::Records records = sreg::readRecords(files);
    for (const auto& p : records.problems) rep.add("ERROR", p.rule, p.detail);
    for (auto& r : records.sources) out.push_back({Loc{sreg::kSources.name, r.line}, false, std::move(r.value)});
    return out;
}

void checkRecords(const std::vector<Record>& recs, Report& rep) {
    const auto headers = std::count_if(recs.begin(), recs.end(), [](const Record& r) { return r.header; });
    if (headers != 1) rep.add("ERROR", "sources.header_count", std::to_string(headers) + " header records");
    static const std::regex sidRe(R"(S\d{3,4})");
    std::map<std::string, Loc> byId;
    std::map<std::string, std::pair<std::string, Loc>> byDoi, byArx, byTitle;
    for (const auto& r : recs) {
        if (r.header) continue;
        const py::Value* idv = r.obj.find("id");
        if (!(idv && idv->isStr() && std::regex_match(idv->str(), sidRe))) {
            rep.add("ERROR", "sources.bad_id",
                    (idv ? py::repr(*idv) : std::string("None")) + " at " + where(r.loc) + " (expected S followed by 3 or 4 digits)");
            continue;
        }
        const std::string sid = idv->str();
        if (byId.count(sid)) {
            rep.add("ERROR", "sources.duplicate_id", sid + " at lines " + std::to_string(byId[sid].line) + " and " + std::to_string(r.loc.line));
            continue;
        }
        byId[sid] = r.loc;
        if (const std::string d = normDoi(r.obj.find("doi")); !d.empty()) {
            if (byDoi.count(d)) {
                const auto& o = byDoi[d];
                rep.add("ERROR", "sources.duplicate_doi",
                        d + " in " + o.first + " (" + where(o.second) + ") and " + sid + " (" + where(r.loc) + ")");
            } else {
                byDoi[d] = {sid, r.loc};
            }
        }
        if (const std::string a = arxivId(r.obj); !a.empty()) {
            if (byArx.count(a)) {
                const auto& o = byArx[a];
                rep.add("ERROR", "sources.duplicate_arxiv",
                        a + " in " + o.first + " (" + where(o.second) + ") and " + sid + " (" + where(r.loc) + ")");
            } else {
                byArx[a] = {sid, r.loc};
            }
        }
        const std::string t = normTitle(r.obj.find("title"));
        const py::Value* yv = r.obj.find("year");
        const std::string year = py::strip(yv ? py::str(*yv) : std::string());
        const std::string key = t + '\x00' + year;
        if (!t.empty()) {
            if (byTitle.count(key)) {
                const auto& o = byTitle[key];
                rep.add("WARNING", "sources.similar_title",
                        "\"" + t + "\" (" + year + ") in " + o.first + " (" + where(o.second) + ") and " + sid + " (" + where(r.loc) + ")");
            } else {
                byTitle[key] = {sid, r.loc};
            }
        }
    }
}

void validateRegisterFiles(const sreg::Files& files, Report& rep) { checkRecords(recordsFromFiles(files, rep), rep); }

std::string lstripBom(const std::string& s) {
    std::string_view v = s;
    while (v.size() >= 3 && v.substr(0, 3) == "\xEF\xBB\xBF") v.remove_prefix(3);
    return std::string(v);
}

// A single sources.json: the form the planted trees of other checks use.
void validateRegisterText(const std::string& text, Report& rep, const std::string& name) {
    checkRecords(recordsFromLegacy(lstripBom(text), rep, name), rep);
}

// ---------------------------------------------------------------- markdown view
void validateMarkdownText(const std::string& text, Report& rep) {
    static const std::regex heading(R"(^(#{1,6})\s+(.*\S)\s*$)"), entryHead(R"(^\*\*(S\d{3,4})\*\*)"),
        field(R"(^- ([A-Z][A-Za-z /]+?)(?: \([^)]*\))?: )"), sep(R"(:?-{3,}:?)");
    std::map<std::string, long long> entries, entryFields, tableKeys, tableRows;
    std::map<std::pair<std::size_t, std::string>, long long> headings;
    std::string curEntry;
    bool haveEntry = false, inCode = false, inTable = false;
    std::size_t tableCols = 0;
    long long tableStart = 0, n = 0;
    for (const auto& raw : splitLines(lstripBom(text))) {
        ++n;
        const std::string line = notetext::rstripChars(raw, "\r");
        if (startsWith(line, "```")) {
            inCode = !inCode;
            continue;
        }
        if (inCode) continue;
        if (sreg::isMergeMarker(line)) {
            rep.add("ERROR", "register.conflict_marker", "line " + std::to_string(n));
            continue;
        }
        std::smatch h;
        if (std::regex_match(line, h, heading)) {
            haveEntry = false;
            const auto key = std::make_pair(h[1].str().size(), h[2].str());
            if (headings.count(key))
                rep.add("ERROR", "register.duplicate_heading",
                        "\"" + h[2].str() + "\" at lines " + std::to_string(headings[key]) + " and " + std::to_string(n));
            else
                headings[key] = n;
        }
        std::smatch m;
        if (std::regex_search(line, m, entryHead)) {
            const std::string sid = m[1].str();
            if (entries.count(sid))
                rep.add("ERROR", "register.duplicate_entry",
                        sid + " at lines " + std::to_string(entries[sid]) + " and " + std::to_string(n));
            else
                entries[sid] = n;
            curEntry = sid;
            haveEntry = true;
            entryFields.clear();
        }
        std::smatch f;
        if (haveEntry && std::regex_search(line, f, field)) {
            const std::string lab = py::strip(f[1].str());
            if (entryFields.count(lab))
                rep.add("ERROR", "register.duplicate_field", curEntry + " field \"" + lab + "\" at lines " +
                                                                 std::to_string(entryFields[lab]) + " and " + std::to_string(n));
            else
                entryFields[lab] = n;
        }
        if (startsWith(notetext::lstrip(line), "|")) {
            const auto c = notetext::cells(line);
            if (!inTable) {
                inTable = true;
                tableCols = c.size();
                tableKeys.clear();
                tableRows.clear();
                tableStart = n;
                continue;
            }
            bool allSep = true;
            for (const auto& x : c)
                if (!x.empty() && !std::regex_match(x, sep)) allSep = false;
            const std::string broken = "line " + std::to_string(n) + " has " + std::to_string(c.size()) +
                                       " cells, header at line " + std::to_string(tableStart) + " has " + std::to_string(tableCols);
            if (allSep && n == tableStart + 1) {
                if (c.size() != tableCols) rep.add("ERROR", "register.broken_row", broken);
                continue;
            }
            const std::string rs = notetext::rstripChars(line, " \t\n\r\x0b\x0c");
            if (rs.empty() || rs.back() != '|' || c.size() != tableCols) {
                rep.add("ERROR", "register.broken_row", broken);
                continue;
            }
            if (tableRows.count(line)) {
                rep.add("ERROR", "register.duplicate_row",
                        "line " + std::to_string(n) + " repeats line " + std::to_string(tableRows[line]));
                continue;
            }
            tableRows[line] = n;
            const std::string& k = c[0];
            if (tableKeys.count(k))
                rep.add("ERROR", "register.duplicate_row_key", k + " at lines " + std::to_string(tableKeys[k]) + " and " +
                                                                   std::to_string(n) + " (table at line " + std::to_string(tableStart) + ")");
            else
                tableKeys[k] = n;
        } else {
            inTable = false;
        }
    }
}

// ---------------------------------------------------------------- main
std::string nameOf(const fs::path& p) {
    fs::path q = p;
    if (!q.has_filename()) q = q.parent_path();
    const auto u = q.filename().u8string();
    return std::string(u.begin(), u.end());
}

fs::path stripTrailing(const fs::path& p) {
    fs::path q = p;
    while (!q.has_filename() && q.has_parent_path() && q.parent_path() != q) q = q.parent_path();
    return q;
}

std::string asPosix(const fs::path& p) {
    const auto u = p.generic_u8string();
    return std::string(u.begin(), u.end());
}

// Path.read_text(encoding="utf-8") with the OSError / UnicodeDecodeError text of the failure.
std::optional<std::string> readForIo(const fs::path& p, std::string* why) {
    std::error_code ec;
    if (!fs::exists(p, ec)) {
        *why = "[Errno 2] No such file or directory: " + sreg::pathRepr(p);
        return std::nullopt;
    }
    if (fs::is_directory(p, ec)) {
        *why = "[Errno 13] Permission denied: " + sreg::pathRepr(p);
        return std::nullopt;
    }
    std::ifstream in(p, std::ios::binary);
    const std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (const std::string u = sreg::utf8Error(raw); !u.empty()) {
        *why = u;
        return std::nullopt;
    }
    return py::readText(p);
}

int validate(const Context& ctx, std::ostream& out, std::ostream& err) {
    std::optional<fs::path> reg, md;
    std::string format = "text";
    bool strict = false;
    const auto& a = ctx.args;
    for (std::size_t i = 0; i < a.size(); ++i) {
        const std::string& x = a[i];
        auto value = [&](const char* opt) -> std::optional<std::string> {
            if (i + 1 >= a.size() || startsWith(a[i + 1], "--")) {
                err << "ERROR usage: argument " << opt << ": expected one argument\n";
                return std::nullopt;
            }
            return a[++i];
        };
        if (x == "--register" || x == "--markdown" || x == "--plant") {
            auto v = value(x.c_str());
            if (!v) return kExitError;
            if (x == "--register") reg = pathFromUtf8(*v);
            else if (x == "--markdown") md = pathFromUtf8(*v);
        } else if (x == "--format") {
            auto v = value("--format");
            if (!v) return kExitError;
            if (*v != "text" && *v != "json") {
                err << "ERROR usage: argument --format: invalid choice: " << py::reprString(*v)
                    << " (choose from text, json)\n";
                return kExitError;
            }
            format = *v;
        } else if (x == "--strict") {
            strict = true;
        } else {
            std::string rest;
            for (std::size_t j = i; j < a.size(); ++j) rest += (rest.empty() ? "" : " ") + a[j];
            err << "ERROR usage: unrecognized arguments: " << rest << "\n";
            return kExitError;
        }
    }
    if (!reg && !md) {
        reg = ctx.root / pathFromUtf8(kRegisterRel);
        md = ctx.root / pathFromUtf8(kMarkdownRel);
    }
    Report rep;
    std::error_code ec;
    if (reg && fs::is_directory(*reg, ec)) {
        const fs::path r = stripTrailing(*reg);
        const fs::path legacy = r.parent_path() / "sources.json";
        if (fs::exists(legacy, ec))
            rep.add("ERROR", "sources.legacy_file_present",
                    asPosix(legacy) + " exists beside " + nameOf(r) + "/ (remove it after migration)");
        validateRegisterFiles(sreg::readFiles(r), rep);
    } else if (reg) {
        std::string why;
        auto t = readForIo(*reg, &why);
        if (!t) {
            err << "ERROR io: " << why << "\n";
            return kExitError;
        }
        const std::string name = nameOf(*reg);
        validateRegisterText(*t, rep, name);
    }
    if (md) {
        std::string why;
        auto t = readForIo(*md, &why);
        if (!t) {
            err << "ERROR io: " << why << "\n";
            return kExitError;
        }
        validateMarkdownText(*t, rep);
    }
    const std::size_t errors = rep.count("ERROR"), warnings = rep.count("WARNING");
    if (format == "json") {
        py::Value doc = py::Value::object();
        doc.set("errors", py::Value::integer(static_cast<long long>(errors)));
        doc.set("warnings", py::Value::integer(static_cast<long long>(warnings)));
        py::Value findings = py::Value::array();
        for (const auto& i : rep.items) {
            py::Value o = py::Value::object();
            o.set("severity", py::Value::string(i.severity));
            o.set("rule", py::Value::string(i.rule));
            o.set("detail", py::Value::string(i.detail));
            findings.push(std::move(o));
        }
        doc.set("findings", std::move(findings));
        out << py::dumps(doc, 1, true) << "\n";
    } else {
        for (const auto& l : rep.lines()) out << l << "\n";
        out << "source register: " << errors << " errors, " << warnings << " warnings\n";
    }
    return errors || (strict && warnings) ? kExitDefects : kExitOk;
}

// ---------------------------------------------------------------- fixtures (the former --self-test of the script)
py::Value obj(std::initializer_list<std::pair<const char*, py::Value>> kv) {
    py::Value v = py::Value::object();
    for (const auto& [k, x] : kv) v.set(k, x);
    return v;
}
py::Value S(const std::string& s) { return py::Value::string(s); }
py::Value strList(std::initializer_list<const char*> xs) {
    py::Value v = py::Value::array();
    for (const char* x : xs) v.push(S(x));
    return v;
}

py::Value srcEntry(const std::string& id, std::initializer_list<std::pair<const char*, std::string>> kw) {
    py::Value e = py::Value::object();
    e.set("id", S(id));
    e.set("title", S("Title " + id));
    e.set("year", S("2020"));
    e.set("doi", S("none"));
    e.set("url", S("https://example.org/" + id));
    for (const auto& [k, v] : kw) e.set(k, S(v));
    return e;
}
// One line of sources.jsonl and of feature-map.jsonl.
std::string srcLine(const std::string& id, std::initializer_list<std::pair<const char*, std::string>> kw = {}) {
    return py::dumps(srcEntry(id, kw), -1, false) + "\n";
}
std::string featLine(const std::string& id) {
    return py::dumps(obj({{"id", S(id)}, {"sources", strList({"S001"})}, {"rationale", S("")}}), -1, false) + "\n";
}

struct Fixture {
    std::string name, text;
    std::vector<std::string> want;
};

std::vector<Fixture> fixtures() {
    std::vector<Fixture> f;
    f.push_back({"pos_md",
                 "# R\n\n## A\n\n**S001** X.\n\n- Claim: a\n- Decision: b\n\n**S002** Y.\n\n- Claim: c\n\n| Feature | Sources |\n|---|---|\n| MG-1 | S001 |\n| MG-2 | S002 |\n",
                 {}});
    f.push_back({"neg_md_dup_entry", "**S001** X.\n\n**S001** X again.\n", {"ERROR register.duplicate_entry: S001 at lines 1 and 3"}});
    f.push_back({"neg_md_dup_row", "| Feature | Sources |\n|---|---|\n| MG-1 | S001 |\n| MG-1 | S001 |\n",
                 {"ERROR register.duplicate_row: line 4 repeats line 3"}});
    f.push_back({"neg_md_row_key", "| Feature | Sources |\n|---|---|\n| MG-1 | S001 |\n| MG-1 | S001, S002 |\n",
                 {"ERROR register.duplicate_row_key: MG-1 at lines 3 and 4 (table at line 1)"}});
    f.push_back({"neg_md_broken", "| Feature | Sources |\n|---|---|\n| MG-1 | S001 | S002 |\n",
                 {"ERROR register.broken_row: line 3 has 3 cells, header at line 1 has 2"}});
    f.push_back({"neg_md_field", "**S001** X.\n\n- Decision: a\n- Decision: b\n",
                 {"ERROR register.duplicate_field: S001 field \"Decision\" at lines 3 and 4"}});
    f.push_back({"neg_md_heading", "## Totals\n\n## Totals\n", {"ERROR register.duplicate_heading: \"Totals\" at lines 1 and 3"}});
    return f;
}

// A register folder. Files not named have the clean content of cleanFiles(); an empty text removes the file.
struct DirFixture {
    std::string name;
    sreg::Files files;
    std::vector<std::string> want;
    bool refused = true;      // loadRegister() refuses it too
    bool prefixOnly = false;  // one finding that starts with want[0]
};

sreg::Files cleanFiles() {
    return {{"header.json", "{\"schema_version\": 2, \"access_date\": \"2026-11-30\"}\n"},
            {"excluded.json", "[]\n"},
            {"sources.jsonl", srcLine("S001") + srcLine("S002")},
            {"feature-map.jsonl", featLine("MG-612") + featLine("MG-613")}};
}

std::vector<DirFixture> dirFixtures() {
    std::vector<DirFixture> d;
    auto add = [&](const char* name, const sreg::Files& changed, std::vector<std::string> want, bool refused, bool prefixOnly = false) {
        DirFixture f{name, cleanFiles(), std::move(want), refused, prefixOnly};
        for (const auto& [path, text] : changed) {
            if (text.empty()) f.files.erase(path);
            else f.files[path] = text;
        }
        d.push_back(std::move(f));
    };
    const std::string s1 = srcLine("S001"), s2 = srcLine("S002"), s3 = srcLine("S003");
    // accepted
    add("dir_pos_clean", {}, {}, false);
    add("dir_pos_order_by_number",
        {{"sources.jsonl", srcLine("S999") + srcLine("S1000")}, {"feature-map.jsonl", featLine("MG-999") + featLine("MG-1000")}}, {}, false);
    add("dir_pos_crlf", {{"sources.jsonl", notetext::replaceAll(s1 + s2, "\n", "\r\n")}}, {}, false);
    // refused by the reader, so by every check that uses the register
    add("dir_neg_dup_id", {{"sources.jsonl", s1 + srcLine("S001", {{"title", "Other"}}) + s2}},
        {"ERROR sources.duplicate_id: S001 at sources.jsonl lines 1 and 2"}, true);
    add("dir_neg_dup_feature", {{"feature-map.jsonl", featLine("MG-612") + featLine("MG-613") + featLine("MG-612")}},
        {"ERROR sources.duplicate_id: MG-612 at feature-map.jsonl lines 1 and 3"}, true);
    add("dir_neg_order", {{"sources.jsonl", s1 + s3 + s2}},
        {"ERROR sources.wrong_order: sources.jsonl line 3: S002 comes after S003 (records are sorted by number)"}, true);
    add("dir_neg_feature_order", {{"feature-map.jsonl", featLine("MG-1000") + featLine("MG-999")}},
        {"ERROR sources.wrong_order: feature-map.jsonl line 2: MG-999 comes after MG-1000 (records are sorted by number)"}, true);
    add("dir_neg_parse", {{"sources.jsonl", s1 + "{\"id\": \"S002\",\n" + s3}}, {"ERROR sources.parse_error: sources.jsonl line 2: "},
        true, true);
    add("dir_neg_joined", {{"sources.jsonl", notetext::replaceAll(s1, "\n", "") + s2}},
        {"ERROR sources.parse_error: sources.jsonl line 1: Extra data"}, true, true);
    add("dir_neg_not_utf8", {{"sources.jsonl", s1 + "{\"id\": \"S002\", \"title\": \"\xFF\"}\n"}},
        {"ERROR sources.parse_error: sources.jsonl line 2: 'utf-8' codec can't decode byte 0xff in position 25: invalid start byte"}, true);
    add("dir_neg_marker", {{"sources.jsonl", s1 + "=======\n" + s2}}, {"ERROR sources.conflict_marker: sources.jsonl line 2"}, true);
    add("dir_neg_blank_line", {{"sources.jsonl", s1 + "\n" + s2}}, {"ERROR sources.blank_line: sources.jsonl line 2"}, true);
    add("dir_neg_bad_id", {{"sources.jsonl", s1 + srcLine("S12")}},
        {"ERROR sources.bad_record: sources.jsonl line 2: expected an object whose \"id\" is S and 3 or 4 digits"}, true);
    add("dir_neg_feature_bad_id", {{"feature-map.jsonl", "[]\n"}},
        {"ERROR sources.bad_record: feature-map.jsonl line 1: expected an object whose \"id\" is MG- and 3 or 4 digits"}, true);
    add("dir_neg_no_final_newline", {{"sources.jsonl", s1 + notetext::replaceAll(s2, "\n", "")}},
        {"ERROR sources.no_final_newline: sources.jsonl ends without a line end (the next record would join the last one)"}, true);
    add("dir_neg_old_sources", {{"sources/S003.json", s3}},
        {"ERROR sources.old_folder: sources/ holds files again (sources/S003.json); its records belong in sources.jsonl"}, true);
    add("dir_neg_old_feature_map", {{"feature-map/MG-614.json", "{\"sources\": []}\n"}},
        {"ERROR sources.old_folder: feature-map/ holds files again (feature-map/MG-614.json); its records belong in feature-map.jsonl"}, true);
    add("dir_neg_missing_file", {{"feature-map.jsonl", ""}}, {"ERROR sources.missing_file: feature-map.jsonl is missing"}, true);
    for (const auto* file : {&sreg::kSources, &sreg::kFeatures}) {
        const std::string name = file->name;
        add(file == &sreg::kSources ? "dir_neg_empty_sources" : "dir_neg_empty_feature_map", {},
            {"ERROR sources.no_records: " + name + " is empty (the register has records in both files)"}, true);
        d.back().files[name].clear();
    }
    add("dir_neg_no_header", {{"header.json", ""}}, {"ERROR sources.header_count: 0 header records"}, true);
    // found by this check only
    add("dir_neg_dup_doi",
        {{"sources.jsonl", srcLine("S001", {{"doi", "10.1525/MP.2001.19.1.1"}}) +
                               srcLine("S002", {{"doi", "https://doi.org/10.1525/mp.2001.19.1.1"}})}},
        {"ERROR sources.duplicate_doi: 10.1525/mp.2001.19.1.1 in S001 (sources.jsonl line 1) and S002 (sources.jsonl line 2)"}, false);
    add("dir_neg_dup_arxiv",
        {{"sources.jsonl", srcLine("S001", {{"url", "https://arxiv.org/abs/2008.01951v1"}}) +
                               srcLine("S002", {{"doi", "10.48550/arXiv.2008.01951"}})}},
        {"ERROR sources.duplicate_arxiv: 2008.01951 in S001 (sources.jsonl line 1) and S002 (sources.jsonl line 2)"}, false);
    add("dir_warn_title",
        {{"sources.jsonl", srcLine("S001", {{"title", "Tonal Pitch Space"}}) + srcLine("S002", {{"title", "Tonal pitch-space"}})}},
        {"WARNING sources.similar_title: \"tonal pitch space\" (2020) in S001 (sources.jsonl line 1) and S002 (sources.jsonl line 2)"}, false);
    add("dir_neg_bad_file", {{"S003.json", s3}},
        {"ERROR sources.bad_file: S003.json (expected header.json, excluded.json, sources.jsonl and feature-map.jsonl)"}, false);
    return d;
}

sreg::Files dirFiles(const std::string& name) {
    for (const auto& d : dirFixtures())
        if (d.name == name) return d.files;
    throw std::logic_error("no fixture " + name);
}

bool linesOk(const std::vector<std::string>& got, const std::vector<std::string>& want, bool prefixOnly) {
    if (prefixOnly) return got.size() == 1 && startsWith(got[0], want[0]);
    return got == want;
}

// ---------------------------------------------------------------- self-test and plant
struct Run {
    int exit = -1;
    std::vector<std::string> out, err;
    std::vector<std::string> findings() const {  // stdout lines without the summary line
        std::vector<std::string> f;
        for (const auto& l : out)
            if (!startsWith(l, "source register:")) f.push_back(l);
        return f;
    }
};

Run runArgs(const fs::path& root, std::vector<std::string> args) {
    Context c;
    c.root = root;
    c.args = std::move(args);
    std::ostringstream o, e;
    Run r;
    r.exit = validate(c, o, e);
    r.out = regutil::outputLines(o.str());
    r.err = regutil::outputLines(e.str());
    return r;
}

void writeFiles(const fs::path& dir, const sreg::Files& files) {
    for (const auto& [rel, b] : files) notetext::writeFile(dir, rel, b);
}

int unpack(const Context& ctx, const fs::path& out) {
    const auto reg = notetext::option(ctx.args, "--register");
    const sreg::Records records = sreg::readRecords(sreg::readFiles(reg ? pathFromUtf8(*reg) : ctx.root / pathFromUtf8(kRegisterRel)));
    for (const auto& p : records.problems) std::cerr << "ERROR " << p.rule << ": " << p.detail << "\n";
    if (!records.problems.empty()) return kExitDefects;
    auto write = [&](const char* folder, const std::string& id, const py::Value& v) {
        notetext::writeFile(out, folder + id + ".json", py::dumps(v, 2, false) + "\n");
    };
    for (const auto& r : records.sources) write(sreg::kSources.oldFolder, r.id, r.value);
    for (const auto& r : records.features) {
        py::Value v = r.value;
        v.erase("id");  // the old file name held it
        write(sreg::kFeatures.oldFolder, r.id, v);
    }
    std::cout << "source register unpack: " << records.sources.size() << " sources, " << records.features.size() << " features\n";
    return kExitOk;
}

// The four files of a loaded register in their one form: two indented files, two with one record per line.
sreg::Files canonicalFiles(const py::Value& reg) {
    sreg::Files out;
    py::Value head = py::Value::object();
    for (std::size_t i = 0; i < reg.keys().size(); ++i) {
        const auto& k = reg.keys()[i];
        if (k != "sources" && k != "feature_map" && k != "excluded") head.set(k, reg.values()[i]);
    }
    out["header.json"] = py::dumps(head, 2, false) + "\n";
    out["excluded.json"] = py::dumps(*reg.find("excluded"), 2, false) + "\n";
    for (const auto& s : reg.find("sources")->items()) out[sreg::kSources.name] += py::dumps(s, -1, false) + "\n";
    const py::Value& fm = *reg.find("feature_map");
    for (std::size_t i = 0; i < fm.keys().size(); ++i) {
        py::Value rec = py::Value::object();
        rec.set("id", S(fm.keys()[i]));
        for (std::size_t k = 0; k < fm.values()[i].keys().size(); ++k) rec.set(fm.values()[i].keys()[k], fm.values()[i].values()[k]);
        out[sreg::kFeatures.name] += py::dumps(rec, -1, false) + "\n";
    }
    return out;
}

int plant(const Context& ctx, const fs::path& out) {
    int n = 0;
    auto args = [&](const fs::path& dir, const std::string& json) {
        notetext::writeFile(dir, "args.json", json + "\n");
        ++n;
    };
    for (const auto& f : fixtures()) {
        const fs::path dir = out / f.name;
        notetext::writeFile(dir, "source-register.md", f.text);
        args(dir, R"(["--markdown", "{case}/source-register.md"])");
    }
    for (const auto& d : dirFixtures()) {
        const fs::path dir = out / d.name;
        writeFiles(dir / "register", d.files);
        args(dir, R"(["--register", "{case}/register"])");
    }
    writeFiles(out / "dir_warn_title_strict" / "register", dirFiles("dir_warn_title"));
    args(out / "dir_warn_title_strict", R"(["--register", "{case}/register", "--strict"])");
    writeFiles(out / "dir_legacy_beside" / "register", cleanFiles());
    notetext::writeFile(out / "dir_legacy_beside", "sources.json", "{}\n");
    args(out / "dir_legacy_beside", R"(["--register", "{case}/register"])");
    writeFiles(out / "dir_json_format" / "register", dirFiles("dir_neg_dup_doi"));
    args(out / "dir_json_format", R"(["--register", "{case}/register", "--format", "json"])");
    for (const auto& f : fixtures())
        if (f.name == "pos_md") {
            notetext::writeFile(out / "md_crlf", "source-register.md", notetext::replaceAll(f.text, "\n", "\r\n"));
            args(out / "md_crlf", R"(["--markdown", "{case}/source-register.md"])");
        }
    args(out / "missing_path", R"(["--register", "{case}/nope", "--markdown", "{case}/nope.md"])");
    args(out / "bad_argument", R"(["--format", "xml"])");
    // a legacy single-file register written from the live register (pretty-printed, id lines numbered)
    std::string err;
    if (auto reg = sreg::loadRegister(ctx.root / pathFromUtf8(kResearchRel), &err)) {
        notetext::writeFile(out / "legacy_live", "sources.json", py::dumps(*reg, 2, false));
        args(out / "legacy_live", R"(["--register", "{case}/sources.json"])");
        py::Value dup = *reg;
        auto& items = dup["sources"].items();
        items.push_back(items[3]);
        notetext::writeFile(out / "legacy_dup", "sources.json", py::dumps(dup, 2, false));
        args(out / "legacy_dup", R"(["--register", "{case}/sources.json"])");
    }
    std::cout << "source register plant: " << n << " cases written\n";
    return kExitOk;
}

int run(const Context& ctx) {
    if (auto out = notetext::option(ctx.args, "--plant")) return plant(ctx, pathFromUtf8(*out));
    if (auto out = notetext::option(ctx.args, "--unpack")) return unpack(ctx, pathFromUtf8(*out));
    return validate(ctx, std::cout, std::cerr);
}

void selfTest(Cases& cs, const Context& ctx) {
    int total = 0, passed = 0;
    auto record = [&](const std::string& name, bool ok, const std::string& why) {
        ++total;
        passed += ok ? 1 : 0;
        cs.expect(name, ok, why);
    };
    auto show = [](const std::vector<std::string>& v) { return notetext::join(v, " | "); };
    for (const auto& f : fixtures()) {
        Report rep;
        validateMarkdownText(f.text, rep);
        record("fixture " + f.name, rep.lines() == f.want, "got " + show(rep.lines()));
    }
    for (const auto& d : dirFixtures()) {
        Report rep;
        validateRegisterFiles(d.files, rep);
        record("fixture " + d.name, linesOk(rep.lines(), d.want, d.prefixOnly), "got " + show(rep.lines()));
    }
    {
        py::Value reg = obj({{"schema_version", py::Value::integer(2)}, {"sources", py::Value::array({srcEntry("S001", {}), srcEntry("S001", {})})}});
        Report rep;
        validateRegisterText(py::dumps(reg, 2, false), rep, "sources.json");
        record("single file doubled id", rep.lines() == std::vector<std::string>{"ERROR sources.duplicate_id: S001 at lines 5 and 12"},
               "got " + show(rep.lines()));
    }
    // live register (RealRegister)
    {
        const Run r = runArgs(ctx.root, {});
        static const std::regex last(R"(^source register: 0 errors, \d+ warnings$)");
        const bool ok = r.exit == kExitOk && !r.out.empty() && std::regex_match(r.out.back(), last);
        record("real register clean", ok, "exit " + std::to_string(r.exit));
        if (!r.out.empty()) std::cout << "source register live: " << r.out.back() << "\n";
    }
    // directory layout through the command line (DirectoryLayout)
    for (const auto& d : dirFixtures()) {
        TempTree t("sr");
        writeFiles(t.root() / "register", d.files);
        const Run r = runArgs(ctx.root, {"--register", utf8(t.root() / "register")});
        const auto got = r.findings();
        const bool linesGood = linesOk(got, d.want, d.prefixOnly);
        const int wantExit = d.want.empty() || startsWith(d.want[0], "WARNING") ? kExitOk : kExitDefects;
        std::string why;
        const bool refused = !sreg::loadRegister(t.root(), &why);
        record("other checks " + d.name, refused == d.refused && (!refused || !why.empty()), "loadRegister says: " + why);
        record("cli " + d.name, linesGood && r.exit == wantExit, "exit " + std::to_string(r.exit) + ", got " + show(got));
        if (d.name == "dir_warn_title") {
            const Run s = runArgs(ctx.root, {"--register", utf8(t.root() / "register"), "--strict"});
            record("cli strict warnings fail", s.exit == kExitDefects, "exit " + std::to_string(s.exit));
        }
        if (d.name == "dir_neg_dup_doi") {
            const Run j = runArgs(ctx.root, {"--register", utf8(t.root() / "register"), "--format", "json"});
            std::string joined = notetext::join(j.out, "\n"), err;
            auto doc = py::loads(joined, &err);
            const bool ok = j.exit == kExitDefects && doc && doc->isObj() && py::eq((*doc)["errors"], py::Value::integer(1)) &&
                            py::eq((*doc)["warnings"], py::Value::integer(0)) &&
                            (*doc)["findings"].items()[0]["rule"].str() == "sources.duplicate_doi";
            record("cli json format", ok, "exit " + std::to_string(j.exit));
        }
    }
    {
        TempTree t("srleg");
        writeFiles(t.root() / "register", cleanFiles());
        t.write("sources.json", "{}\n");
        const Run r = runArgs(ctx.root, {"--register", utf8(t.root() / "register")});
        static const std::regex want(R"(^ERROR sources\.legacy_file_present: .*/sources\.json exists beside register/ \(remove it after migration\)$)");
        const auto got = r.findings();
        record("cli legacy beside new", r.exit == kExitDefects && got.size() == 1 && std::regex_match(got[0], want), "got " + show(got));
    }
    // Markdown rules through files (Markdown)
    for (const auto& f : fixtures()) {
        TempTree t("srmd");
        t.write("x.md", f.text);
        const Run r = runArgs(ctx.root, {"--markdown", utf8(t.root() / "x.md")});
        record("cli markdown " + f.name, r.findings() == f.want && r.exit == (f.want.empty() ? kExitOk : kExitDefects),
               "got " + show(r.findings()));
        if (f.name == "pos_md") {
            t.write("crlf.md", notetext::replaceAll(f.text, "\n", "\r\n"));
            const Run c = runArgs(ctx.root, {"--markdown", utf8(t.root() / "crlf.md")});
            record("cli crlf is ignored", c.exit == kExitOk && c.findings().empty(), "got " + show(c.findings()));
        }
    }
    // usage and I/O errors (Usage)
    {
        TempTree t("sruse");
        const Run r = runArgs(ctx.root, {"--register", utf8(t.root() / "nope"), "--markdown", utf8(t.root() / "nope.md")});
        record("missing path is io error", r.exit == kExitError && !r.err.empty() && startsWith(r.err[0], "ERROR io: "),
               "exit " + std::to_string(r.exit));
        const Run b = runArgs(ctx.root, {"--format", "xml"});
        record("bad argument is usage error", b.exit == kExitError && !b.err.empty() && startsWith(b.err[0], "ERROR usage: "),
               "exit " + std::to_string(b.exit));
    }
    // register reader agreement and canonical files (Shim)
    {
        std::string err;
        const fs::path research = ctx.root / pathFromUtf8(kResearchRel);
        auto viaDir = sreg::loadRegister(research, &err);
        if (!viaDir) {
            record("reader research folder", false, err);
        } else {
            const std::string canon = py::dumps(*viaDir, 2, false);
            TempTree t("srshim");
            t.write("research/sources.json", canon);
            auto viaFile = sreg::loadRegister(t.root() / "research" / "sources.json", &err);
            auto viaParent = sreg::loadRegister(t.root() / "research", &err);
            auto viaReg = sreg::loadRegister(research / "register", &err);
            auto viaMissing = sreg::loadRegister(research / "sources.json", &err);
            auto same = [&](const std::optional<py::Value>& v) { return v && py::dumps(*v, 2, false) == canon; };
            bool keys = true;
            for (const char* k : {"schema_version", "access_date", "description", "sources", "feature_map", "excluded"})
                keys = keys && viaDir->find(k) != nullptr;
            record("reader paths agree", same(viaFile) && same(viaParent) && same(viaReg) && same(viaMissing) && keys,
                   "a reader path gives other data");
            // ids sorted numerically, at least 650
            std::vector<long long> nums;
            for (const auto& s : (*viaDir)["sources"].items()) nums.push_back(std::stoll(s["id"].str().substr(1)));
            record("reader order numeric", nums.size() >= 650 && std::is_sorted(nums.begin(), nums.end()),
                   std::to_string(nums.size()) + " sources");
            // written out again and read back, the register is the same
            const sreg::Files canonFiles = canonicalFiles(*viaDir);
            TempTree rt("srrt");
            writeFiles(rt.root() / "register", canonFiles);
            record("written register reads back", same(sreg::loadRegister(rt.root() / "register", &err)), "the register differs: " + err);
            // unpacked, every record is one file that holds it
            TempTree ut("srun");
            Context c;
            c.root = ctx.root;
            c.args = {"--register", utf8(research / "register"), "--unpack", utf8(ut.root())};
            const int unpacked = unpack(c, ut.root());
            const sreg::Files single = sreg::readFiles(ut.root());
            const py::Value& first = (*viaDir)["sources"].items()[0];
            const auto one = single.find("sources/" + first.find("id")->str() + ".json");
            record("unpack writes one file per record",
                   unpacked == kExitOk && single.size() == (*viaDir)["sources"].items().size() + (*viaDir)["feature_map"].keys().size() &&
                       one != single.end() && one->second == py::dumps(first, 2, false) + "\n",
                   std::to_string(single.size()) + " files");
            // committed files are in that one form (CRLF in a working copy tolerated)
            std::vector<std::string> bad;
            const sreg::Files onDisk = sreg::readFiles(research / "register");
            for (const auto& [rel, b] : canonFiles) {
                const auto it = onDisk.find(rel);
                if (it == onDisk.end() || notetext::replaceAll(it->second, "\r\n", "\n") != b) bad.push_back(rel);
            }
            record("committed files are canonical", bad.empty(), "not canonical: " + show(bad));
        }
    }
    std::cout << "source register selftest: " << passed << "/" << total << " cases passed\n";
}

}  // namespace

MG_REPO_CHECK(source_register, "source-register", "source register duplicates and union-merge damage (RP-174)", run,
              selfTest);

}  // namespace mg::repo_check
