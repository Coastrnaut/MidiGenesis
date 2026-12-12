// source-register (CTest governance.source_register_duplicates, governance.source_register_negative; RP-174; batch
// R6-278, MG-854): the duplicate-id and union-merge-damage validator of the research source register, ported from
// scripts/source_register_check.py with the same rules, messages, output streams and exit codes. Its 23 built-in
// fixtures and the non-git cases of tests/scripts/test_source_register_check.py are the self-test; the two temporary
// git repository cases run in tests/repo_check/r6-278/merge_driver.cmake (this program starts no process).
//   mg_repo_check source-register [--register PATH] [--markdown PATH] [--format text|json] [--strict] [--root DIR]
//   mg_repo_check source-register --self-test | --plant DIR
//   --register PATH  register/ folder (default tools/repo_check/data/research/register), or one file: a legacy
//                    sources.json or a JSON Lines sources.jsonl (told apart by content)
//   --markdown PATH  source-register.md (default tools/repo_check/data/research/source-register.md; union-merged view)
// Output: one line per finding "<SEVERITY> <rule>: <detail>", then "source register: <E> errors, <W> warnings".
// Exit 0 no errors (warnings allowed unless --strict), 1 findings, 2 usage or I/O error ("ERROR usage: ..." or
// "ERROR io: ..." on stderr). Markdown-versus-JSON id drift is research-register's rule.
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
struct Loc {
    bool isLine = true;
    long long line = 0;
    std::string path;
};
std::string where(const Loc& l) { return l.isLine ? "line " + std::to_string(l.line) : l.path; }
std::string locStr(const Loc& l) { return l.isLine ? std::to_string(l.line) : l.path; }
std::string pairStr(const Loc& a, const Loc& b) {
    if (a.isLine && b.isLine) return "at lines " + std::to_string(a.line) + " and " + std::to_string(b.line);
    return "at " + where(a) + " and " + where(b);
}

struct Record {
    Loc loc;
    std::string kind;
    py::Value obj;  // {"kind": ..., **entry}
};

py::Value withKind(const std::string& kind, const py::Value* entry, const std::string* feature = nullptr) {
    py::Value v = py::Value::object();
    v.set("kind", py::Value::string(kind));
    if (feature) v.set("feature", py::Value::string(*feature));
    if (entry && entry->isObj())
        for (std::size_t i = 0; i < entry->keys().size(); ++i) v.set(entry->keys()[i], entry->values()[i]);
    return v;
}

Record makeRecord(Loc loc, py::Value obj) {
    const py::Value* k = obj.find("kind");
    return Record{std::move(loc), k && k->isStr() ? k->str() : std::string(), std::move(obj)};
}

const std::regex& markers() {
    static const std::regex re(R"(^(<{7}|={7}|>{7}|\|{7})( |$))");
    return re;
}

// "MSG: line L column C (char P)" -> (MSG, L, C)
struct JsonErr {
    std::string msg;
    long long line = 0, col = 0;
};
JsonErr splitJsonErr(const std::string& e) {
    JsonErr j;
    const auto p = e.rfind(": line ");
    if (p == std::string::npos) {
        j.msg = e;
        return j;
    }
    j.msg = e.substr(0, p);
    std::istringstream in(e.substr(p + 7));
    std::string word;
    in >> j.line >> word >> j.col;
    return j;
}

std::vector<Record> recordsFromJsonl(const std::string& text, Report& rep, const std::string& name) {
    std::vector<Record> out;
    long long n = 0;
    for (const auto& raw : splitLines(text)) {
        ++n;
        const std::string line = notetext::rstripChars(raw, "\r");
        if (py::strip(line).empty()) {
            rep.add("ERROR", "sources.blank_line", name + " line " + std::to_string(n));
            continue;
        }
        if (std::regex_search(line, markers())) {
            rep.add("ERROR", "sources.conflict_marker", name + " line " + std::to_string(n));
            continue;
        }
        std::string err;
        auto rec = py::loads(line, &err);
        if (!rec) {
            const auto j = splitJsonErr(err);
            rep.add("ERROR", "sources.parse_error",
                    name + " line " + std::to_string(n) + ": " + j.msg + " at column " + std::to_string(j.col));
            continue;
        }
        const py::Value* k = rec->isObj() ? rec->find("kind") : nullptr;
        const std::string kind = k && k->isStr() ? k->str() : std::string();
        if (!(kind == "header" || kind == "source" || kind == "feature_map" || kind == "excluded")) {
            rep.add("ERROR", "sources.bad_record",
                    name + " line " + std::to_string(n) + ": expected an object with kind header|source|feature_map|excluded");
            continue;
        }
        out.push_back(makeRecord(Loc{true, n, {}}, std::move(*rec)));
    }
    if (!text.empty() && text.back() != '\n')
        rep.add("ERROR", "sources.no_final_newline", name + " ends without a newline (a union merge would join two records)");
    return out;
}

std::vector<Record> recordsFromLegacy(const std::string& text, Report& rep, const std::string& name) {
    std::string err;
    auto data = py::loads(text, &err);
    if (!data) {
        const auto j = splitJsonErr(err);
        rep.add("ERROR", "sources.parse_error",
                name + " line " + std::to_string(j.line) + ": " + j.msg + " at column " + std::to_string(j.col));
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
    py::Value head = py::Value::object();
    head.set("kind", py::Value::string("header"));
    if (data->isObj())
        for (std::size_t i = 0; i < data->keys().size(); ++i) {
            const auto& k = data->keys()[i];
            if (k != "sources" && k != "feature_map" && k != "excluded") head.set(k, data->values()[i]);
        }
    out.push_back(makeRecord(Loc{true, 1, {}}, std::move(head)));
    std::map<std::string, std::size_t> seen;
    if (const py::Value* s = data->find("sources"); s && s->isArr())
        for (const auto& e : s->items()) {
            const py::Value* idv = e.isObj() ? e.find("id") : nullptr;
            const std::string key = idv && idv->isStr() ? idv->str() : std::string("\x01");
            const std::size_t k = seen[key]++;
            std::vector<long long> ln = idLines.count(key) ? idLines[key] : std::vector<long long>{0};
            out.push_back(makeRecord(Loc{true, ln[std::min(k, ln.size() - 1)], {}}, withKind("source", &e)));
        }
    if (const py::Value* fm = data->find("feature_map"); fm && fm->truthy() && fm->isObj())
        for (std::size_t i = 0; i < fm->keys().size(); ++i)
            out.push_back(makeRecord(Loc{true, 0, {}}, withKind("feature_map", &fm->values()[i], &fm->keys()[i])));
    if (const py::Value* ex = data->find("excluded"); ex && ex->isArr())
        for (const auto& x : ex->items()) out.push_back(makeRecord(Loc{true, 0, {}}, withKind("excluded", &x)));
    return out;
}

std::string utf8Error(const std::string& raw) {
    for (std::size_t i = 0; i < raw.size();) {
        const unsigned char c = static_cast<unsigned char>(raw[i]);
        const int n = c < 0x80 ? 0 : (c >> 5) == 0x6 && c >= 0xC2 ? 1 : (c >> 4) == 0xE ? 2 : (c >> 3) == 0x1E && c <= 0xF4 ? 3 : -1;
        if (n < 0) {
            static const char* hex = "0123456789abcdef";
            return std::string("'utf-8' codec can't decode byte 0x") + hex[c >> 4] + hex[c & 15] + " in position " +
                   std::to_string(i) + ": invalid start byte";
        }
        for (int k = 1; k <= n; ++k)
            if (i + static_cast<std::size_t>(k) >= raw.size() ||
                (static_cast<unsigned char>(raw[i + static_cast<std::size_t>(k)]) >> 6) != 2) {
                static const char* hex = "0123456789abcdef";
                return std::string("'utf-8' codec can't decode byte 0x") + hex[c >> 4] + hex[c & 15] + " in position " +
                       std::to_string(i) + (i + static_cast<std::size_t>(k) >= raw.size() ? ": unexpected end of data"
                                                                                          : ": invalid continuation byte");
            }
        i += static_cast<std::size_t>(n) + 1;
    }
    return {};
}

using Files = std::map<std::string, std::string>;  // relative posix path -> raw bytes (sorted like sorted(files))

std::vector<Record> recordsFromFiles(const Files& files, Report& rep) {
    static const std::regex fileSource(R"(sources/(S\d{3,4})\.json)"), fileFeature(R"(feature-map/(MG-(?:\d{3}|[1-9]\d{3}))\.json)");  // four digits: chore 2026-12-09
    std::vector<Record> out;
    for (const auto& [path, raw] : files) {
        std::smatch ms, mf;
        const bool isS = std::regex_match(path, ms, fileSource), isF = std::regex_match(path, mf, fileFeature);
        if (path == ".gitattributes") continue;
        if (!(isS || isF || path == "header.json" || path == "excluded.json")) {
            rep.add("ERROR", "sources.bad_file",
                    path + " (expected header.json, excluded.json, sources/S<3-4 digits>.json or feature-map/MG-<3 digits>.json)");
            continue;
        }
        if (const std::string u = utf8Error(raw); !u.empty()) {
            rep.add("ERROR", "sources.parse_error", path + ": " + u);
            continue;
        }
        std::string_view body = raw;
        if (body.size() >= 3 && body.substr(0, 3) == "\xEF\xBB\xBF") body.remove_prefix(3);  // utf-8-sig
        std::string err;
        auto obj = py::loads(body, &err);
        if (!obj) {
            rep.add("ERROR", "sources.parse_error", path + ": " + splitJsonErr(err).msg);
            continue;
        }
        if (path == "header.json") {
            out.push_back(makeRecord(Loc{false, 0, path}, withKind("header", &*obj)));
        } else if (path == "excluded.json") {
            if (obj->isArr())
                for (const auto& x : obj->items()) out.push_back(makeRecord(Loc{false, 0, path}, withKind("excluded", &x)));
        } else if (isS) {
            const py::Value* id = obj->isObj() ? obj->find("id") : nullptr;
            if (!(id && id->isStr() && id->str() == ms[1].str()))
                rep.add("ERROR", "sources.id_mismatch", path + " holds id " + (id ? py::repr(*id) : std::string("None")));
            out.push_back(makeRecord(Loc{false, 0, path}, withKind("source", &*obj)));
        } else {
            const std::string f = mf[1].str();
            out.push_back(makeRecord(Loc{false, 0, path}, withKind("feature_map", &*obj, &f)));
        }
    }
    return out;
}

void checkRecords(const std::vector<Record>& recs, Report& rep) {
    std::vector<Loc> headers;
    for (const auto& r : recs)
        if (r.kind == "header") headers.push_back(r.loc);
    if (headers.size() != 1) {
        std::string detail = std::to_string(headers.size()) + " header records";
        if (!headers.empty()) {
            bool allLines = true;
            std::string locs;
            for (const auto& h : headers) {
                allLines = allLines && h.isLine;
                locs += (locs.empty() ? "" : ", ") + locStr(h);
            }
            detail += " at " + std::string(allLines ? "lines " : "") + locs;
        }
        rep.add("ERROR", "sources.header_count", detail);
    }
    static const std::regex sidRe(R"(S\d{3,4})");
    std::map<std::string, Loc> byId, byFeat;
    std::map<std::string, std::pair<std::string, Loc>> byDoi, byArx, byTitle;
    for (const auto& r : recs) {
        if (r.kind == "feature_map") {
            const py::Value* f = r.obj.find("feature");
            const std::string fk = f && f->isStr() ? f->str() : "\x01" + (f ? py::repr(*f) : std::string("None"));
            const std::string fs = f ? py::str(*f) : std::string("None");
            if (byFeat.count(fk)) rep.add("ERROR", "sources.duplicate_feature", fs + " " + pairStr(byFeat[fk], r.loc));
            else byFeat[fk] = r.loc;
            continue;
        }
        if (r.kind != "source") continue;
        const py::Value* idv = r.obj.find("id");
        if (!(idv && idv->isStr() && std::regex_match(idv->str(), sidRe))) {
            rep.add("ERROR", "sources.bad_id",
                    (idv ? py::repr(*idv) : std::string("None")) + " at " + where(r.loc) + " (expected S followed by 3 or 4 digits)");
            continue;
        }
        const std::string sid = idv->str();
        if (byId.count(sid)) {
            rep.add("ERROR", "sources.duplicate_id", sid + " " + pairStr(byId[sid], r.loc));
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

void validateRegisterFiles(const Files& files, Report& rep) { checkRecords(recordsFromFiles(files, rep), rep); }

std::string lstripBom(const std::string& s) {
    std::string_view v = s;
    while (v.size() >= 3 && v.substr(0, 3) == "\xEF\xBB\xBF") v.remove_prefix(3);
    return std::string(v);
}

void validateRegisterText(const std::string& text, Report& rep, const std::string* name) {
    const std::string stripped = lstripBom(text);
    const std::string lead = notetext::lstrip(stripped);
    bool legacy = false;
    if (startsWith(lead, "{") && stripped.find('\n') != std::string::npos) {
        const auto ls = splitLines(stripped);
        const std::string first = ls.empty() ? std::string() : notetext::rstripChars(ls[0], " \t\n\r\x0b\x0c");
        legacy = !(!first.empty() && first.back() == '}');
    }
    if (legacy) checkRecords(recordsFromLegacy(stripped, rep, name ? *name : "sources.json"), rep);
    else checkRecords(recordsFromJsonl(stripped, rep, name ? *name : "sources.jsonl"), rep);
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
        if (std::regex_search(line, markers())) {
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
Files readRegisterDir(const fs::path& root) {
    Files out;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        std::ifstream in(it->path(), std::ios::binary);
        std::string raw((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        out[relPosix(root, it->path())] = std::move(raw);
    }
    return out;
}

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
    if (const std::string u = utf8Error(raw); !u.empty()) {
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
        validateRegisterFiles(readRegisterDir(r), rep);
    } else if (reg) {
        std::string why;
        auto t = readForIo(*reg, &why);
        if (!t) {
            err << "ERROR io: " << why << "\n";
            return kExitError;
        }
        const std::string name = nameOf(*reg);
        validateRegisterText(*t, rep, &name);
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

py::Value srcEntry(const std::string& id, std::initializer_list<std::pair<const char*, std::string>> kw, bool kind) {
    py::Value e = py::Value::object();
    if (kind) e.set("kind", S("source"));
    e.set("id", S(id));
    e.set("title", S("Title " + id));
    e.set("year", S("2020"));
    e.set("doi", S("none"));
    e.set("url", S("https://example.org/" + id));
    for (const auto& [k, v] : kw) e.set(k, S(v));
    return e;
}
std::string srcLine(const std::string& id, std::initializer_list<std::pair<const char*, std::string>> kw = {}) {
    return py::dumps(srcEntry(id, kw, true), -1, false);
}
std::string srcFile(const std::string& id, std::initializer_list<std::pair<const char*, std::string>> kw = {}) {
    return py::dumps(srcEntry(id, kw, false), 2, false) + "\n";
}
std::string hdr(const std::string& date = "2026-11-30") {
    return py::dumps(obj({{"kind", S("header")}, {"schema_version", py::Value::integer(2)}, {"access_date", S(date)}}), -1, false);
}
std::string lines(std::initializer_list<std::string> xs) {
    std::string out;
    bool first = true;
    for (const auto& x : xs) {
        out += (first ? "" : "\n") + x;
        first = false;
    }
    return out + "\n";
}

struct Fixture {
    std::string name;
    bool markdown = false;
    std::string text;
    std::vector<std::string> want;
    bool prefixOnly = false;  // neg_joined: one line starting with want[0]
};

std::vector<Fixture> fixtures() {
    std::vector<Fixture> f;
    f.push_back({"pos_clean", false,
                 lines({hdr(), srcLine("S001", {{"doi", "10.1/a"}}), srcLine("S002", {{"url", "https://arxiv.org/abs/2101.00001v2"}}),
                        py::dumps(obj({{"kind", S("feature_map")}, {"feature", S("MG-1")}, {"sources", strList({"S001"})},
                                       {"rationale", S("")}}), -1, false)}),
                 {}});
    f.push_back({"neg_dup_id", false, lines({hdr(), srcLine("S001"), srcLine("S001", {{"title", "Other"}})}),
                 {"ERROR sources.duplicate_id: S001 at lines 2 and 3"}});
    f.push_back({"neg_dup_doi", false,
                 lines({hdr(), srcLine("S001", {{"doi", "10.1525/MP.2001.19.1.1"}}),
                        srcLine("S002", {{"doi", "https://doi.org/10.1525/mp.2001.19.1.1"}})}),
                 {"ERROR sources.duplicate_doi: 10.1525/mp.2001.19.1.1 in S001 (line 2) and S002 (line 3)"}});
    f.push_back({"neg_dup_arxiv", false,
                 lines({hdr(), srcLine("S001", {{"url", "https://arxiv.org/abs/2008.01951v1"}}),
                        srcLine("S002", {{"doi", "10.48550/arXiv.2008.01951"}})}),
                 {"ERROR sources.duplicate_arxiv: 2008.01951 in S001 (line 2) and S002 (line 3)"}});
    f.push_back({"warn_title", false,
                 lines({hdr(), srcLine("S001", {{"title", "Tonal Pitch Space"}}), srcLine("S002", {{"title", "Tonal pitch-space"}})}),
                 {"WARNING sources.similar_title: \"tonal pitch space\" (2020) in S001 (line 2) and S002 (line 3)"}});
    f.push_back({"neg_joined", false, hdr() + "\n" + srcLine("S001") + srcLine("S002") + "\n",
                 {"ERROR sources.parse_error: sources.jsonl line 2: Extra data"}, true});
    f.push_back({"neg_two_headers", false, lines({hdr(), hdr("2026-12-01"), srcLine("S001")}),
                 {"ERROR sources.header_count: 2 header records at lines 1, 2"}});
    f.push_back({"neg_dup_feature", false,
                 lines({hdr(), py::dumps(obj({{"kind", S("feature_map")}, {"feature", S("MG-9")}, {"sources", py::Value::array()}}), -1, false),
                        py::dumps(obj({{"kind", S("feature_map")}, {"feature", S("MG-9")}, {"sources", strList({"S001"})}}), -1, false)}),
                 {"ERROR sources.duplicate_feature: MG-9 at lines 2 and 3"}});
    f.push_back({"pos_md", true,
                 "# R\n\n## A\n\n**S001** X.\n\n- Claim: a\n- Decision: b\n\n**S002** Y.\n\n- Claim: c\n\n| Feature | Sources |\n|---|---|\n| MG-1 | S001 |\n| MG-2 | S002 |\n",
                 {}});
    f.push_back({"neg_md_dup_entry", true, "**S001** X.\n\n**S001** X again.\n", {"ERROR register.duplicate_entry: S001 at lines 1 and 3"}});
    f.push_back({"neg_md_dup_row", true, "| Feature | Sources |\n|---|---|\n| MG-1 | S001 |\n| MG-1 | S001 |\n",
                 {"ERROR register.duplicate_row: line 4 repeats line 3"}});
    f.push_back({"neg_md_row_key", true, "| Feature | Sources |\n|---|---|\n| MG-1 | S001 |\n| MG-1 | S001, S002 |\n",
                 {"ERROR register.duplicate_row_key: MG-1 at lines 3 and 4 (table at line 1)"}});
    f.push_back({"neg_md_broken", true, "| Feature | Sources |\n|---|---|\n| MG-1 | S001 | S002 |\n",
                 {"ERROR register.broken_row: line 3 has 3 cells, header at line 1 has 2"}});
    f.push_back({"neg_md_field", true, "**S001** X.\n\n- Decision: a\n- Decision: b\n",
                 {"ERROR register.duplicate_field: S001 field \"Decision\" at lines 3 and 4"}});
    f.push_back({"neg_md_heading", true, "## Totals\n\n## Totals\n", {"ERROR register.duplicate_heading: \"Totals\" at lines 1 and 3"}});
    return f;
}

struct DirFixture {
    std::string name;
    Files files;
    std::vector<std::string> want;
    bool parseError = false;  // one line starting with "ERROR sources.parse_error: sources/S001.json: "
};

std::vector<DirFixture> dirFixtures() {
    const std::string header = "{\"schema_version\": 2, \"access_date\": \"2026-11-30\"}\n";
    auto H = [&](Files f) {
        f["header.json"] = header;
        return f;
    };
    std::vector<DirFixture> d;
    d.push_back({"dir_pos_clean",
                 H({{"sources/S001.json", srcFile("S001", {{"doi", "10.1/a"}})},
                    {"sources/S002.json", srcFile("S002", {{"url", "https://arxiv.org/abs/2101.00001v2"}})},
                    {"feature-map/MG-612.json", "{\"sources\": [\"S001\"], \"rationale\": \"\"}\n"},
                    {"excluded.json", "[]\n"}}),
                 {}});
    d.push_back({"dir_neg_dup_id", H({{"sources/S001.json", srcFile("S001")}, {"sources/S002.json", srcFile("S001", {{"title", "Copied"}})}}),
                 {"ERROR sources.id_mismatch: sources/S002.json holds id 'S001'",
                  "ERROR sources.duplicate_id: S001 at sources/S001.json and sources/S002.json"}});
    d.push_back({"dir_neg_dup_doi",
                 H({{"sources/S001.json", srcFile("S001", {{"doi", "10.1525/MP.2001.19.1.1"}})},
                    {"sources/S002.json", srcFile("S002", {{"doi", "https://doi.org/10.1525/mp.2001.19.1.1"}})}}),
                 {"ERROR sources.duplicate_doi: 10.1525/mp.2001.19.1.1 in S001 (sources/S001.json) and S002 (sources/S002.json)"}});
    d.push_back({"dir_neg_dup_arxiv",
                 H({{"sources/S001.json", srcFile("S001", {{"url", "https://arxiv.org/abs/2008.01951v1"}})},
                    {"sources/S002.json", srcFile("S002", {{"doi", "10.48550/arXiv.2008.01951"}})}}),
                 {"ERROR sources.duplicate_arxiv: 2008.01951 in S001 (sources/S001.json) and S002 (sources/S002.json)"}});
    d.push_back({"dir_warn_title",
                 H({{"sources/S001.json", srcFile("S001", {{"title", "Tonal Pitch Space"}})},
                    {"sources/S002.json", srcFile("S002", {{"title", "Tonal pitch-space"}})}}),
                 {"WARNING sources.similar_title: \"tonal pitch space\" (2020) in S001 (sources/S001.json) and S002 (sources/S002.json)"}});
    d.push_back({"dir_neg_bad_file", H({{"sources/s003.json", srcFile("S003")}}),
                 {"ERROR sources.bad_file: sources/s003.json (expected header.json, excluded.json, sources/S<3-4 digits>.json or "
                  "feature-map/MG-<3 digits>.json)"}});
    d.push_back({"dir_neg_parse", H({{"sources/S001.json", "{\"id\": \"S001\",\n<<<<<<< ours\n"}}), {}, true});
    d.push_back({"dir_neg_no_header", Files{{"sources/S001.json", srcFile("S001")}}, {"ERROR sources.header_count: 0 header records"}});
    return d;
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

void writeFiles(const fs::path& dir, const Files& files) {
    for (const auto& [rel, b] : files) notetext::writeFile(dir, rel, b);
}

int plant(const Context& ctx, const fs::path& out) {
    int n = 0;
    auto args = [&](const fs::path& dir, const std::string& json) {
        notetext::writeFile(dir, "args.json", json + "\n");
        ++n;
    };
    for (const auto& f : fixtures()) {
        const fs::path dir = out / f.name;
        notetext::writeFile(dir, f.markdown ? "source-register.md" : "sources.jsonl", f.text);
        args(dir, f.markdown ? R"(["--markdown", "{case}/source-register.md"])" : R"(["--register", "{case}/sources.jsonl"])");
    }
    for (const auto& d : dirFixtures()) {
        const fs::path dir = out / d.name;
        writeFiles(dir / "register", d.files);
        args(dir, R"(["--register", "{case}/register"])");
    }
    const Files clean = dirFixtures()[0].files;
    writeFiles(out / "dir_warn_title_strict" / "register", dirFixtures()[4].files);
    args(out / "dir_warn_title_strict", R"(["--register", "{case}/register", "--strict"])");
    writeFiles(out / "dir_legacy_beside" / "register", clean);
    notetext::writeFile(out / "dir_legacy_beside", "sources.json", "{}\n");
    args(out / "dir_legacy_beside", R"(["--register", "{case}/register"])");
    writeFiles(out / "dir_json_format" / "register", dirFixtures()[2].files);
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
    // the 23 built-in fixtures
    for (const auto& f : fixtures()) {
        Report rep;
        if (f.markdown) validateMarkdownText(f.text, rep);
        else validateRegisterText(f.text, rep, nullptr);
        record("fixture " + f.name, linesOk(rep.lines(), f.want, f.prefixOnly), "got " + show(rep.lines()));
    }
    for (const auto& d : dirFixtures()) {
        Report rep;
        validateRegisterFiles(d.files, rep);
        const auto got = rep.lines();
        const bool ok = d.parseError ? got.size() == 1 && startsWith(got[0], "ERROR sources.parse_error: sources/S001.json: ")
                                     : got == d.want;
        record("fixture " + d.name, ok, "got " + show(got));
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
        const bool linesGood = d.parseError ? got.size() == 1 && startsWith(got[0], "ERROR sources.parse_error: sources/S001.json: ")
                                            : got == d.want;
        const int wantExit = d.want.empty() && !d.parseError ? kExitOk
                             : (!d.parseError && d.want.size() == 1 && startsWith(d.want[0], "WARNING")) ? kExitOk
                                                                                                         : kExitDefects;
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
        writeFiles(t.root() / "register", dirFixtures()[0].files);
        t.write("sources.json", "{}\n");
        const Run r = runArgs(ctx.root, {"--register", utf8(t.root() / "register")});
        static const std::regex want(R"(^ERROR sources\.legacy_file_present: .*/sources\.json exists beside register/ \(remove it after migration\)$)");
        const auto got = r.findings();
        record("cli legacy beside new", r.exit == kExitDefects && got.size() == 1 && std::regex_match(got[0], want), "got " + show(got));
    }
    // Markdown rules through files (Markdown)
    for (const auto& f : fixtures()) {
        if (!f.markdown) continue;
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
            // migration round trip: register -> files (schema 2) -> register
            TempTree rt("srrt");
            py::Value head = py::Value::object();
            for (std::size_t i = 0; i < viaDir->keys().size(); ++i) {
                const auto& k = viaDir->keys()[i];
                if (k != "sources" && k != "feature_map" && k != "excluded") head.set(k, viaDir->values()[i]);
            }
            auto dumpB = [](const py::Value& v) { return py::dumps(v, 2, false) + "\n"; };
            Files canonFiles;
            canonFiles["header.json"] = dumpB(head);
            canonFiles["excluded.json"] = dumpB(viaDir->find("excluded") ? (*viaDir)["excluded"] : py::Value::array());
            for (const auto& s : (*viaDir)["sources"].items()) canonFiles["sources/" + s["id"].str() + ".json"] = dumpB(s);
            const py::Value& fm = (*viaDir)["feature_map"];
            for (std::size_t i = 0; i < fm.keys().size(); ++i) canonFiles["feature-map/" + fm.keys()[i] + ".json"] = dumpB(fm.values()[i]);
            py::Value bumped = head;
            if (bumped.find("schema_version")) bumped.set("schema_version", py::Value::integer(2));
            Files moved = canonFiles;
            moved["header.json"] = dumpB(bumped);
            writeFiles(rt.root() / "register", moved);
            auto back = sreg::loadRegister(rt.root() / "register", &err);
            bool roundTrip = false;
            if (back && py::eq((*back)["schema_version"], py::Value::integer(2))) {
                py::Value b = *back;
                b.set("schema_version", (*viaDir)["schema_version"]);
                roundTrip = py::dumps(b, 2, false) == canon;
            }
            record("migration round trip", roundTrip, "register -> files -> register differs");
            // committed files are canonical (indent 2, final newline; CRLF tolerated)
            Files onDisk;
            for (const auto& [rel, p] : sreg::jsonFiles(research / "register")) {
                std::ifstream in(p, std::ios::binary);
                onDisk[rel] = notetext::replaceAll(std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()),
                                               "\r\n", "\n");
            }
            std::vector<std::string> bad;
            bool sameNames = onDisk.size() == canonFiles.size();
            for (const auto& [rel, b] : canonFiles) {
                auto it = onDisk.find(rel);
                if (it == onDisk.end()) sameNames = false;
                else if (it->second != b) bad.push_back(rel);
            }
            record("committed files are canonical", sameNames && bad.empty(),
                   bad.empty() ? "file names differ" : "not canonical: " + bad[0]);
        }
    }
    std::cout << "source register selftest: " << passed << "/" << total << " cases passed\n";
}

}  // namespace

MG_REPO_CHECK(source_register, "source-register", "source register duplicates and union-merge damage (RP-174)", run,
              selfTest);

}  // namespace mg::repo_check
