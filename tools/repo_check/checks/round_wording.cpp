// round-wording (MG-1184 inventory and allow-list; MG-1185 no-growth check). Lists every place a tracked text file or a
// tracked path still names a round, classes each match and, with --check, fails when an area has more live matches
// than the committed ratchet allows.
//
//   mg_repo_check round-wording --inventory [--out FILE]        one row per (file, line, word) and per (path, word)
//   mg_repo_check round-wording --summary                       live counts per area, then the total
//   mg_repo_check round-wording --write-baseline FILE           the summary as a tab-separated file (with the commit)
//   mg_repo_check round-wording --check [--ratchet FILE] [--base REV]   exit 1 when an area is over its ratchet
//   mg_repo_check round-wording --lower-ratchet [--ratchet FILE]        lowers ratchet values that are now lower
//   common options: [--root DIR] [--files FILE] [--allow-list FILE ...] [--ledger-tool PATH]
//
// Matching uses plain string search only (no regular expressions), ignoring upper and lower case:
//   - the whole words of docs/lab/history-words/research-terms.txt: the characters just before and after the word are
//     not letters, digits or underscores;
//   - the joined prefixes of engineering-joined-terms.txt (r6_, round5_, ...): the character before is not a letter or
//     digit.
// A match is `kept` when an allow-list row covers it (file, folder, or a kept name that contains the match on the same
// line, or a `manifest-path` row: one exact file path (no trailing /, space or glob character) that covers only a line
// of tests/fixtures/pins-manifest.json reading `"path": "<value>"` or `"glob": "<value>"` (a trailing comma allowed);
// the same text in any other file, and every other line of the manifest, stay checked) or the file is a registration path (read from `mg_ledger registration-paths`, or from the same ledger function
// in process when no --ledger-tool is given), `other-meaning` when it lies inside a phrase of
// engineering-other-meanings.txt on the same line ("round-trip", "round(" ...), and `live` otherwise.
// The allow-list in force is the union of research-allow-list.tsv and engineering-allow-list.tsv; --allow-list
// (repeatable) replaces them. Exit codes: 0 completed (inventory) or passed (check), 1 check failed, 2 bad input.
// Reads only; writes only --out, --write-baseline or the ratchet file of --lower-ratchet. Paths holding the holdout
// folder name are dropped before anything is read.
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "ledger/process.h"
#include "ledger/repath.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

const char* const kWordsDir = "docs/lab/history-words/";
const char* const kHoldoutName = "r6-holdout";
// The one file whose path fields a `manifest-path` row can cover (owner decision 90, Codex 2026-12-14 11:43 EST).
const char* const kPinsManifest = "tests/fixtures/pins-manifest.json";

// The published reasons (folder README plus the spellings research's allow-list already uses).
const std::set<std::string> kReasons = {
    "literature-review-round", "dated-record", "registration", "kept-name",  "frozen-name",
    "hash-pinned",             "hash-pin",     "gated-spec-path", "gated-spec", "this-inventory",
    "parked",                  "dated-block",  "frozen-record", "check-name"};

bool isWordChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}
bool isAlnum(char c) { return isWordChar(c) && c != '_'; }

std::string lowerAscii(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return s;
}

struct Span {
    size_t begin = 0, end = 0;
};

struct Terms {
    std::vector<std::string> whole, joined, other;
};

// One occurrence of a term in a lowercased text.
struct Hit {
    std::string term;
    Span span;
};

std::vector<Hit> findHits(const std::string& low, const Terms& t) {
    std::vector<Hit> hits;
    for (const auto& w : t.whole)
        for (size_t p = low.find(w); p != std::string::npos; p = low.find(w, p + 1)) {
            const size_t e = p + w.size();
            if ((p == 0 || !isWordChar(low[p - 1])) && (e >= low.size() || !isWordChar(low[e])))
                hits.push_back({w, {p, e}});
        }
    for (const auto& j : t.joined)
        for (size_t p = low.find(j); p != std::string::npos; p = low.find(j, p + 1))
            if (p == 0 || !isAlnum(low[p - 1])) hits.push_back({j, {p, p + j.size()}});
    return hits;
}

// True when span lies inside an occurrence of phrase in low.
bool inside(const std::string& low, const std::string& phrase, Span s) {
    if (phrase.empty()) return false;
    for (size_t p = low.find(phrase); p != std::string::npos; p = low.find(phrase, p + 1))
        if (p <= s.begin && s.end <= p + phrase.size()) return true;
    return false;
}

struct AllowRow {
    std::string kind, value, reason, file;
    std::string low;  // lowercased value (name rows)
    bool used = false;
};

struct Row {
    std::string area, path;
    long line = 0;
    std::string kind, term, cls, reason;
};

struct Options {
    enum class Mode { None, Inventory, Summary, Baseline, Check, Lower } mode = Mode::None;
    std::optional<std::string> out, baseline, ratchet, base, ledgerTool;
    std::vector<std::string> allowLists;
};

std::string area(const std::string& path) {
    const size_t s1 = path.find('/');
    if (s1 == std::string::npos) return path;
    const std::string top = path.substr(0, s1);
    if (top != "tests" && top != "docs") return top;
    const size_t s2 = path.find('/', s1 + 1);
    if (s2 == std::string::npos) return top;
    const std::string second = path.substr(0, s2);
    if (path.rfind("docs/lab/engineering/", 0) == 0) return "docs/lab/engineering";
    return second;
}

bool endsWith(const std::string& s, const std::string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}

std::string baseName(const std::string& p) {
    const size_t s = p.rfind('/');
    return s == std::string::npos ? p : p.substr(s + 1);
}

bool isCmake(const std::string& lowPath) {
    return endsWith(lowPath, ".cmake") || baseName(lowPath) == "cmakelists.txt";
}

// First match wins (spec FR-003). The test-name and label rules apply to CMake lines.
std::string lineKind(const std::string& path, const std::string& line) {
    const std::string lp = lowerAscii(path);
    if (isCmake(lp)) {
        if (line.find("add_test(") != std::string::npos) return "test-name";
        for (size_t p = line.find("NAME"); p != std::string::npos; p = line.find("NAME", p + 1))
            if ((p == 0 || !isWordChar(line[p - 1])) && (p + 4 >= line.size() || !isWordChar(line[p + 4])))
                return "test-name";
        if (line.find("LABELS") != std::string::npos) return "label";
    }
    if (baseName(lp) == "cmakepresets.json") return "preset";
    if (lp.compare(0, 18, ".github/workflows/") == 0) return "workflow";
    if (isCmake(lp)) return "cmake";
    for (const char* s : {".py", ".ps1", ".sh"})
        if (endsWith(lp, s)) return "script";
    if (endsWith(lp, ".md")) return "doc";
    for (const char* s : {".json", ".tsv", ".csv", ".txt"})
        if (endsWith(lp, s)) return "data";
    return "identifier";
}

std::optional<std::vector<std::string>> readList(const fs::path& p) {
    const auto text = readText(p);
    if (!text) return std::nullopt;
    std::vector<std::string> out;
    std::istringstream in(*text);
    for (std::string l; std::getline(in, l);) {
        if (!l.empty() && l.back() == '\r') l.pop_back();
        l = std::string(trim(l));
        if (l.empty() || l[0] == '#') continue;
        out.push_back(lowerAscii(l));
    }
    return out;
}

std::vector<std::string> splitTabs(const std::string& l) {
    std::vector<std::string> cols;
    size_t a = 0;
    for (size_t p; (p = l.find('\t', a)) != std::string::npos; a = p + 1) cols.push_back(l.substr(a, p - a));
    cols.push_back(l.substr(a));
    return cols;
}

// Reads one allow-list file; appends one message per problem to errors.
void readAllowList(const fs::path& p, const std::string& label, std::vector<AllowRow>& rows,
                   std::vector<std::string>& errors) {
    const auto text = readText(p);
    if (!text) {
        errors.push_back("cannot read allow-list " + label);
        return;
    }
    // A `name` row in an engineering-owned list must be the last part of a file or folder row of the same file
    // (spec FR-005). Research's list follows its RP-233 contract, where a name row is a bare kept string.
    const bool research = baseName(label).rfind("research-", 0) == 0;
    std::vector<AllowRow> mine;
    std::set<std::pair<std::string, std::string>> seen;
    std::istringstream in(*text);
    long n = 0;
    for (std::string l; std::getline(in, l);) {
        ++n;
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (std::string(trim(l)).empty() || l[0] == '#') continue;
        auto cols = splitTabs(l);
        if (cols.size() >= 1 && cols[0] == "kind") continue;  // header
        const std::string where = label + ":" + std::to_string(n);
        while (cols.size() < 3) cols.push_back("");
        AllowRow r{std::string(trim(cols[0])), std::string(trim(cols[1])), std::string(trim(cols[2])), label, "", false};
        bool ok = true;
        if (r.kind != "file" && r.kind != "folder" && r.kind != "name" && r.kind != "manifest-path") {
            errors.push_back(where + ": unknown kind '" + r.kind + "'");
            ok = false;
        }
        if (r.value.empty()) {
            errors.push_back(where + ": empty value");
            ok = false;
        }
        if (r.reason.empty()) {
            errors.push_back(where + ": empty reason");
            ok = false;
        } else if (!kReasons.count(r.reason)) {
            errors.push_back(where + ": unknown reason '" + r.reason + "'");
            ok = false;
        }
        if (ok && r.kind == "folder" && r.value.back() != '/') {
            errors.push_back(where + ": folder value must end in /");
            ok = false;
        }
        if (ok && r.kind == "manifest-path" &&
            (r.value.back() == '/' || r.value.find_first_of("\" *?[]{}") != std::string::npos)) {
            errors.push_back(where + ": manifest-path value must be one exact file path (no folder, space or glob character)");
            ok = false;
        }
        if (ok && !seen.insert({r.kind, r.value}).second) {
            errors.push_back(where + ": duplicate row " + r.kind + " " + r.value);
            ok = false;
        }
        if (ok) {
            r.low = lowerAscii(r.value);
            mine.push_back(r);
        }
    }
    if (!research) {
        for (const auto& r : mine) {
            if (r.kind != "name" || r.reason == "check-name") continue;  // a check's name is not a file
            bool paired = false;
            for (const auto& q : mine) {
                if (q.kind == "name") continue;
                std::string v = q.value;
                if (!v.empty() && v.back() == '/') v.pop_back();
                if (baseName(v) == r.value) paired = true;
            }
            if (!paired)
                errors.push_back(label + ": name row '" + r.value + "' is not the last part of a file or folder row");
        }
    }
    rows.insert(rows.end(), mine.begin(), mine.end());
}

struct Inventory {
    std::vector<Row> rows;
    std::vector<AllowRow> allow;
    std::set<std::string> registration;
};

std::optional<std::string> gitTop(const fs::path& root) {
    auto r = mgledger::runGit(root, {"rev-parse", "--show-toplevel"});
    if (r.rc != 0) return std::nullopt;
    std::string s = r.out;
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back();
    return s;
}

// Returns false (after printing the reason) when the registration paths cannot be read.
bool readRegistration(const Context& ctx, const Options& o, std::set<std::string>& reg) {
    const auto top = gitTop(ctx.root);
    if (!top) {
        std::cout << "round-wording: not a git checkout: " << utf8(ctx.root) << "\n";
        return false;
    }
    std::vector<std::string> list;
    if (o.ledgerTool) {
        auto r = mgledger::runProgram(*o.ledgerTool, {"--root", *top, "registration-paths"}, ctx.root);
        if (r.rc != 0) {
            std::cout << "round-wording: " << *o.ledgerTool << " registration-paths failed (exit " << r.rc << ")\n";
            return false;
        }
        std::istringstream in(r.out);
        for (std::string l; std::getline(in, l);) {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            if (!l.empty()) list.push_back(l);
        }
    } else {
        list = mgledger::registrationPaths(pathFromUtf8(*top), "HEAD");
    }
    if (list.empty()) {
        std::cout << "round-wording: the registration path list is empty\n";
        return false;
    }
    reg.insert(list.begin(), list.end());
    return true;
}

std::optional<std::vector<std::string>> trackedFiles(const Context& ctx) {
    std::vector<std::string> files;
    if (ctx.files) {
        files = listFiles(ctx.root, ctx.files);
    } else {
        auto r = mgledger::runGit(ctx.root, {"ls-files", "-z"});
        if (r.rc != 0) return std::nullopt;
        std::string cur;
        std::set<std::string> s;
        for (char c : r.out + std::string(1, '\0')) {
            if (c == '\0') {
                if (!cur.empty()) s.insert(cur);
                cur.clear();
            } else {
                cur.push_back(c);
            }
        }
        files.assign(s.begin(), s.end());
    }
    files.erase(std::remove_if(files.begin(), files.end(),
                               [](const std::string& f) { return f.find(kHoldoutName) != std::string::npos; }),
                files.end());
    return files;
}

// The value of a `"path": "..."` or `"glob": "..."` line of the pins manifest (trailing comma allowed), else empty.
std::string manifestFieldValue(const std::string& line) {
    std::string s(trim(line));
    if (!s.empty() && s.back() == ',') s.pop_back();
    for (const char* key : {"\"path\": \"", "\"glob\": \""}) {
        const std::string k = key;
        if (s.size() > k.size() + 1 && s.compare(0, k.size(), k) == 0 && s.back() == '"') {
            const std::string v = s.substr(k.size(), s.size() - k.size() - 1);
            if (v.find('"') == std::string::npos) return v;
        }
    }
    return "";
}

// Classes one hit: "live", "other-meaning" or "kept" (with reason).
std::pair<std::string, std::string> classify(const std::string& low, Span s, const Terms& t,
                                             std::vector<AllowRow*>& names) {
    for (AllowRow* r : names)
        if (inside(low, r->low, s)) {
            r->used = true;
            return {"kept", r->reason};
        }
    for (const auto& ph : t.other)
        if (inside(low, ph, s)) return {"other-meaning", "-"};
    return {"live", "-"};
}

int rank(const std::string& cls) { return cls == "live" ? 2 : cls == "other-meaning" ? 1 : 0; }

// Builds the inventory; returns an exit code (0 ok, 2 bad input).
int buildInventory(const Context& ctx, const Options& o, Inventory& inv) {
    std::vector<std::string> errors;
    Terms t;
    const fs::path dir = ctx.root / pathFromUtf8(kWordsDir);
    const std::pair<const char*, std::vector<std::string>*> termFiles[] = {
        {"research-terms.txt", &t.whole}, {"engineering-joined-terms.txt", &t.joined},
        {"engineering-other-meanings.txt", &t.other}};
    for (const auto& [name, dst] : termFiles) {
        auto l = readList(dir / name);
        if (!l || l->empty())
            errors.push_back(std::string("cannot read term file ") + kWordsDir + name);
        else
            *dst = *l;
    }
    std::vector<std::string> lists = o.allowLists;
    if (lists.empty())
        for (const char* n : {"research-allow-list.tsv", "engineering-allow-list.tsv"})
            lists.push_back(std::string(kWordsDir) + n);
    for (const auto& l : lists) {
        fs::path p = pathFromUtf8(l);
        if (p.is_relative()) p = ctx.root / p;
        readAllowList(p, l, inv.allow, errors);
    }
    if (!errors.empty()) {
        for (const auto& e : errors) std::cout << "round-wording: " << e << "\n";
        return kExitError;
    }
    if (!readRegistration(ctx, o, inv.registration)) return kExitError;
    const auto files = trackedFiles(ctx);
    if (!files) {
        std::cout << "round-wording: git ls-files failed in " << utf8(ctx.root) << "\n";
        return kExitError;
    }
    std::vector<AllowRow*> names;
    std::map<std::string, AllowRow*> manifestPaths;
    for (auto& r : inv.allow) {
        if (r.kind == "name") names.push_back(&r);
        if (r.kind == "manifest-path") manifestPaths[r.value] = &r;
    }

    for (const auto& path : *files) {
        // file-level cover: registration, then a file row, then the longest folder row
        std::string keptReason;
        if (inv.registration.count(path)) keptReason = "registration";
        AllowRow* best = nullptr;
        for (auto& r : inv.allow) {
            if (r.kind == "file" && r.value == path) {
                best = &r;
                break;
            }
            if (r.kind == "folder" && path.compare(0, r.value.size(), r.value) == 0 &&
                (!best || r.value.size() > best->value.size()))
                best = &r;
        }
        if (keptReason.empty() && best) keptReason = best->reason;
        const std::string ar = area(path);

        // path rows (line 0)
        const std::string lowPath = lowerAscii(path);
        std::map<std::string, Row> pathRows;
        for (const auto& h : findHits(lowPath, t)) {
            auto [cls, reason] = keptReason.empty() ? classify(lowPath, h.span, t, names)
                                                    : std::pair<std::string, std::string>{"kept", keptReason};
            if (!keptReason.empty() && best) best->used = true;
            const size_t slash = path.rfind('/');
            const std::string kind =
                (slash != std::string::npos && h.span.begin <= slash) ? "folder" : "file-name";
            auto it = pathRows.find(h.term);
            if (it == pathRows.end())
                pathRows[h.term] = Row{ar, path, 0, kind, h.term, cls, reason};
            else if (rank(cls) > rank(it->second.cls)) {
                it->second.cls = cls;
                it->second.reason = reason;
            }
        }
        for (auto& [k, r] : pathRows) inv.rows.push_back(r);

        // line rows
        const auto text = readText(ctx.root / pathFromUtf8(path));
        if (!text) continue;
        if (text->substr(0, 8000).find('\0') != std::string::npos) continue;  // binary
        const std::string lowText = lowerAscii(*text);
        bool any = false;
        for (const auto& w : t.whole)
            if (lowText.find(w) != std::string::npos) any = true;
        for (const auto& w : t.joined)
            if (lowText.find(w) != std::string::npos) any = true;
        if (!any) continue;
        size_t a = 0;
        long n = 0;
        while (a <= text->size()) {
            size_t e = text->find('\n', a);
            if (e == std::string::npos) e = text->size();
            ++n;
            std::string line = text->substr(a, e - a);
            if (!line.empty() && line.back() == '\r') line.pop_back();
            const std::string low = lowText.substr(a, line.size());
            AllowRow* field = nullptr;  // a manifest-path row naming this line's path field
            if (keptReason.empty() && path == kPinsManifest && !manifestPaths.empty()) {
                const auto it = manifestPaths.find(manifestFieldValue(line));
                if (it != manifestPaths.end()) field = it->second;
            }
            std::map<std::string, Row> lineRows;
            for (const auto& h : findHits(low, t)) {
                auto [cls, reason] = !keptReason.empty() ? std::pair<std::string, std::string>{"kept", keptReason}
                                     : field             ? std::pair<std::string, std::string>{"kept", field->reason}
                                                         : classify(low, h.span, t, names);
                if (field) field->used = true;
                if (!keptReason.empty() && best) best->used = true;
                auto it = lineRows.find(h.term);
                if (it == lineRows.end())
                    lineRows[h.term] = Row{ar, path, n, lineKind(path, line), h.term, cls, reason};
                else if (rank(cls) > rank(it->second.cls)) {
                    it->second.cls = cls;
                    it->second.reason = reason;
                }
            }
            for (auto& [k, r] : lineRows) inv.rows.push_back(r);
            if (e >= text->size()) break;
            a = e + 1;
        }
    }
    std::sort(inv.rows.begin(), inv.rows.end(), [](const Row& x, const Row& y) {
        if (x.path != y.path) return x.path < y.path;
        if (x.line != y.line) return x.line < y.line;
        return x.term < y.term;
    });
    return kExitOk;
}

struct AreaCount {
    std::set<std::pair<std::string, long>> liveLines, allLines;
    std::set<std::string> liveFiles, livePaths, allPaths;
};

std::map<std::string, AreaCount> countAreas(const std::vector<Row>& rows) {
    std::map<std::string, AreaCount> m;
    for (const auto& r : rows) {
        auto& c = m[r.area];
        if (r.line == 0) {
            c.allPaths.insert(r.path);
            if (r.cls == "live") c.livePaths.insert(r.path);
        } else {
            c.allLines.insert({r.path, r.line});
            if (r.cls == "live") {
                c.liveLines.insert({r.path, r.line});
                c.liveFiles.insert(r.path);
            }
        }
    }
    return m;
}

std::string summaryText(const std::vector<Row>& rows) {
    std::ostringstream s;
    size_t tl = 0, tf = 0, tp = 0, td = 0, tdp = 0;
    for (const auto& [a, c] : countAreas(rows)) {
        s << a << " live_lines=" << c.liveLines.size() << " live_files=" << c.liveFiles.size()
          << " live_paths=" << c.livePaths.size() << " distinct_lines=" << c.allLines.size()
          << " distinct_paths=" << c.allPaths.size() << "\n";
        tl += c.liveLines.size();
        tf += c.liveFiles.size();
        tp += c.livePaths.size();
        td += c.allLines.size();
        tdp += c.allPaths.size();
    }
    s << "total live_lines=" << tl << " live_files=" << tf << " live_paths=" << tp << " distinct_lines=" << td
      << " distinct_paths=" << tdp << "\n";
    return s.str();
}

std::string inventoryText(const std::vector<Row>& rows) {
    std::ostringstream s;
    s << "area\tpath\tline\tkind\tterm\tclass\treason\n";
    for (const auto& r : rows)
        s << r.area << "\t" << r.path << "\t" << r.line << "\t" << r.kind << "\t" << r.term << "\t" << r.cls << "\t"
          << r.reason << "\n";
    return s.str();
}

// ---- MG-1185: the ratchet ----

struct Ratchet {
    std::vector<std::string> comments;
    std::vector<std::string> order;
    std::map<std::string, std::pair<long, long>> values;  // area -> (live_lines, live_paths)
};

bool parseCount(const std::string& s, long& v) {
    if (s.empty() || s.size() > 9) return false;
    for (char c : s)
        if (c < '0' || c > '9') return false;
    v = std::stol(s);
    return true;
}

// Rows `area<TAB>live_lines<TAB>live_paths`; the four-column baseline form (`area lines files paths`) is accepted
// too, so a --write-baseline file can serve as the first ratchet. `#` lines, the `area` header and `total` skipped.
bool parseRatchet(const std::string& text, const std::string& label, Ratchet& r, std::vector<std::string>& errors) {
    std::istringstream in(text);
    long n = 0;
    const size_t before = errors.size();
    for (std::string l; std::getline(in, l);) {
        ++n;
        if (!l.empty() && l.back() == '\r') l.pop_back();
        if (l.empty()) continue;
        if (l[0] == '#') {
            r.comments.push_back(l);
            continue;
        }
        const auto c = splitTabs(l);
        if (c[0] == "area" || c[0] == "total") continue;
        long lines = 0, paths = 0;
        bool ok = (c.size() == 3 && parseCount(c[1], lines) && parseCount(c[2], paths)) ||
                  (c.size() == 4 && parseCount(c[1], lines) && parseCount(c[3], paths));
        if (!ok) {
            errors.push_back(label + ":" + std::to_string(n) + ": bad ratchet row (area, live_lines, live_paths as "
                                                               "whole numbers >= 0)");
            continue;
        }
        if (r.values.count(c[0])) {
            errors.push_back(label + ":" + std::to_string(n) + ": duplicate area " + c[0]);
            continue;
        }
        r.order.push_back(c[0]);
        r.values[c[0]] = {lines, paths};
    }
    return errors.size() == before;
}

std::string ratchetText(const Ratchet& r) {
    std::ostringstream s;
    for (const auto& c : r.comments) s << c << "\n";
    for (const auto& a : r.order) s << a << "\t" << r.values.at(a).first << "\t" << r.values.at(a).second << "\n";
    return s.str();
}

std::string relTo(const fs::path& root, const fs::path& p) {
    std::error_code ec;
    const fs::path rel = fs::relative(p, root, ec);
    if (ec || rel.empty()) return {};
    const std::string s = utf8(rel);
    if (s.rfind("..", 0) == 0) return {};
    return s;
}

int runCheck(const Context& ctx, const Options& o, const Inventory& inv, const fs::path& ratchetPath) {
    std::vector<std::string> errors;
    Ratchet r;
    const auto text = readText(ratchetPath);
    if (!text) {
        std::cout << "round-wording: cannot read ratchet " << utf8(ratchetPath) << "\n";
        return kExitError;
    }
    if (!parseRatchet(*text, utf8(ratchetPath), r, errors)) {
        for (const auto& e : errors) std::cout << "round-wording: " << e << "\n";
        return kExitError;
    }
    std::string base = "HEAD";
    if (o.base)
        base = *o.base;
    else if (const char* env = std::getenv("MG_ROUND_RATCHET_BASE"); env && *env)
        base = env;

    bool fail = false;
    // the base rule: no value rises against the base's ratchet file
    const std::string rel = relTo(ctx.root, ratchetPath);
    if (!rel.empty()) {
        auto g = mgledger::runGit(ctx.root, {"show", base + ":./" + rel});
        Ratchet b;
        std::vector<std::string> berr;
        if (g.rc == 0 && parseRatchet(g.out, base + ":" + rel, b, berr)) {
            for (const auto& a : r.order) {
                const auto [nl, np] = r.values.at(a);
                const auto it = b.values.find(a);
                const long ol = it == b.values.end() ? 0 : it->second.first;
                const long op = it == b.values.end() ? 0 : it->second.second;
                if (nl > ol) {
                    std::cout << "ratchet values only go down: " << a << " " << ol << " -> " << nl << "\n";
                    fail = true;
                }
                if (np > op) {
                    std::cout << "ratchet values only go down: " << a << " paths " << op << " -> " << np << "\n";
                    fail = true;
                }
            }
        }
    }
    // changed files first in the listing
    std::set<std::string> changed;
    if (auto d = mgledger::runGit(ctx.root, {"diff", "--name-only", "--relative", base}); d.rc == 0) {
        std::istringstream in(d.out);
        for (std::string l; std::getline(in, l);) {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            if (!l.empty()) changed.insert(l);
        }
    }
    const auto counts = countAreas(inv.rows);
    std::set<std::string> areas;
    for (const auto& [a, c] : counts) areas.insert(a);
    for (const auto& a : r.order) areas.insert(a);
    bool anyLive = false, allZero = true;
    for (const auto& a : areas) {
        const auto it = counts.find(a);
        const long nl = it == counts.end() ? 0 : static_cast<long>(it->second.liveLines.size());
        const long np = it == counts.end() ? 0 : static_cast<long>(it->second.livePaths.size());
        const auto rv = r.values.find(a);
        const long al = rv == r.values.end() ? 0 : rv->second.first;
        const long ap = rv == r.values.end() ? 0 : rv->second.second;
        if (al != 0 || ap != 0) allZero = false;
        if (nl || np) anyLive = true;
        const bool over = nl > al || np > ap;
        if (nl > al) std::cout << a << " lines=" << nl << " allowed=" << al << "\n";
        if (np > ap) std::cout << a << " paths=" << np << " allowed=" << ap << "\n";
        if (over) {
            fail = true;
            std::vector<std::string> first, rest;
            for (const auto& row : inv.rows) {
                if (row.area != a || row.cls != "live") continue;
                const std::string s = row.path + ":" + std::to_string(row.line) + ": " + row.term;
                (changed.count(row.path) ? first : rest).push_back(s);
            }
            for (const auto& s : first) std::cout << "  " << s << "\n";
            for (const auto& s : rest) std::cout << "  " << s << "\n";
        }
        if (nl < al) std::cout << "ratchet can be lowered: " << a << " " << al << " -> " << nl << "\n";
        if (np < ap) std::cout << "ratchet can be lowered: " << a << " paths " << ap << " -> " << np << "\n";
    }
    for (const auto& row : inv.allow)
        if (!row.used) std::cout << "stale allow-list row: " << row.kind << " " << row.value << "\n";
    if (allZero && !anyLive) std::cout << "0 live round matches\n";
    std::cout << "round wording: " << (fail ? "FAIL" : "OK") << "\n";
    return fail ? kExitDefects : kExitOk;
}

int runLower(const Inventory& inv, const fs::path& ratchetPath) {
    std::vector<std::string> errors;
    Ratchet r;
    const auto text = readText(ratchetPath);
    if (!text || !parseRatchet(*text, utf8(ratchetPath), r, errors)) {
        std::cout << "round-wording: cannot read ratchet " << utf8(ratchetPath) << "\n";
        for (const auto& e : errors) std::cout << "round-wording: " << e << "\n";
        return kExitError;
    }
    const auto counts = countAreas(inv.rows);
    for (const auto& a : r.order) {
        auto& v = r.values.at(a);
        const auto it = counts.find(a);
        const long nl = it == counts.end() ? 0 : static_cast<long>(it->second.liveLines.size());
        const long np = it == counts.end() ? 0 : static_cast<long>(it->second.livePaths.size());
        if (nl < v.first) {
            std::cout << "lowered: " << a << " " << v.first << " -> " << nl << "\n";
            v.first = nl;
        }
        if (np < v.second) {
            std::cout << "lowered: " << a << " paths " << v.second << " -> " << np << "\n";
            v.second = np;
        }
    }
    if (!writeText(ratchetPath, ratchetText(r))) {
        std::cout << "round-wording: cannot write " << utf8(ratchetPath) << "\n";
        return kExitError;
    }
    return kExitOk;
}

bool parseOptions(const std::vector<std::string>& args, Options& o) {
    using M = Options::Mode;
    auto setMode = [&](M m) {
        if (o.mode != M::None && o.mode != m) return false;
        o.mode = m;
        return true;
    };
    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& a = args[i];
        const bool hasValue = i + 1 < args.size();
        if (a == "--inventory") {
            if (!setMode(M::Inventory)) return false;
        } else if (a == "--summary") {
            if (!setMode(M::Summary)) return false;
        } else if (a == "--check") {
            if (!setMode(M::Check)) return false;
        } else if (a == "--lower-ratchet") {
            if (!setMode(M::Lower)) return false;
        } else if (a == "--write-baseline" && hasValue) {
            if (!setMode(M::Baseline)) return false;
            o.baseline = args[++i];
        } else if (a == "--out" && hasValue) {
            o.out = args[++i];
        } else if (a == "--ratchet" && hasValue) {
            o.ratchet = args[++i];
        } else if (a == "--base" && hasValue) {
            o.base = args[++i];
        } else if (a == "--ledger-tool" && hasValue) {
            o.ledgerTool = args[++i];
        } else if (a == "--allow-list" && hasValue) {
            o.allowLists.push_back(args[++i]);
        } else {
            std::cout << "round-wording: unknown or incomplete option " << a << "\n";
            return false;
        }
    }
    if (o.mode == M::None) {
        std::cout << "round-wording: give one of --inventory, --summary, --write-baseline FILE, --check, "
                     "--lower-ratchet\n";
        return false;
    }
    if (o.out && o.mode != M::Inventory) return false;
    if ((o.ratchet || o.base) && o.mode != M::Check && o.mode != M::Lower) return false;
    if (o.base && o.mode != M::Check) return false;
    return true;
}

fs::path resolveIn(const fs::path& root, const std::string& s) {
    fs::path p = pathFromUtf8(s);
    return p.is_relative() ? root / p : p;
}

int run(const Context& ctx) {
    Options o;
    if (!parseOptions(ctx.args, o)) {
        std::cout << "round-wording: bad option combination\n";
        return kExitError;
    }
    Inventory inv;
    if (int rc = buildInventory(ctx, o, inv); rc != kExitOk) return rc;
    using M = Options::Mode;
    switch (o.mode) {
        case M::Inventory: {
            const std::string t = inventoryText(inv.rows);
            if (o.out) {
                if (!writeText(resolveIn(ctx.root, *o.out), t)) return kExitError;
            } else {
                std::cout << t;
            }
            return kExitOk;
        }
        case M::Summary:
            std::cout << summaryText(inv.rows);
            return kExitOk;
        case M::Baseline: {
            std::string sha = "unknown";
            if (auto g = mgledger::runGit(ctx.root, {"rev-parse", "HEAD"}); g.rc == 0) {
                sha = g.out;
                while (!sha.empty() && (sha.back() == '\n' || sha.back() == '\r')) sha.pop_back();
            }
            std::ostringstream s;
            s << "# commit " << sha << "\narea\tlive_lines\tlive_files\tlive_paths\n";
            size_t tl = 0, tf = 0, tp = 0;
            for (const auto& [a, c] : countAreas(inv.rows)) {
                s << a << "\t" << c.liveLines.size() << "\t" << c.liveFiles.size() << "\t" << c.livePaths.size()
                  << "\n";
                tl += c.liveLines.size();
                tf += c.liveFiles.size();
                tp += c.livePaths.size();
            }
            s << "total\t" << tl << "\t" << tf << "\t" << tp << "\n";
            return writeText(resolveIn(ctx.root, *o.baseline), s.str()) ? kExitOk : kExitError;
        }
        case M::Check:
        case M::Lower: {
            const fs::path rp =
                resolveIn(ctx.root, o.ratchet.value_or(std::string(kWordsDir) + "engineering-ratchet.tsv"));
            return o.mode == M::Check ? runCheck(ctx, o, inv, rp) : runLower(inv, rp);
        }
        case M::None:
            break;
    }
    return kExitError;
}

void selfTest(Cases& cases, const Context&) {
    Terms t{{"round", "r6"}, {"r6_", "round_"}, {"round-trip", "round("}};
    auto terms = [&](const std::string& s) {
        std::vector<std::string> out;
        for (const auto& h : findHits(lowerAscii(s), t)) out.push_back(h.term);
        std::sort(out.begin(), out.end());
        return out;
    };
    cases.expect("whole-word", terms("See Round 6 here") == std::vector<std::string>{"round"});
    cases.expect("not-inside-word", terms("surround rounded r67 ar6").empty());
    cases.expect("joined", terms("r6_stats and xr6_no") == std::vector<std::string>{"r6_"});
    cases.expect("joined-after-dot", terms("governance.r6_x") == std::vector<std::string>{"r6_"});
    cases.expect("path", terms("tests/r6/a.cmake") == std::vector<std::string>{"r6"});
    std::vector<AllowRow*> none;
    const std::string line = "use a round-trip test";
    const auto h = findHits(line, t);
    cases.expect("other-meaning", h.size() == 1 && classify(line, h[0].span, t, none).first == "other-meaning");
    cases.expect("area-tests", area("tests/r6/x.cmake") == "tests/r6" && area("tests/a.cmake") == "tests");
    cases.expect("area-docs", area("docs/lab/engineering/x.md") == "docs/lab/engineering" &&
                                  area("docs/lab/notes/x.md") == "docs/lab" && area("CMakeLists.txt") == "CMakeLists.txt");
    cases.expect("kind", lineKind("tests/a.cmake", "add_test(NAME x)") == "test-name" &&
                             lineKind("x/CMakePresets.json", "r6") == "preset" && lineKind("a.md", "x") == "doc");
}

}  // namespace

MG_REPO_CHECK(round_wording, "round-wording",
              "round wording inventory, allow-list and no-growth ratchet (MG-1184, MG-1185)", run, selfTest);

}  // namespace mg::repo_check
