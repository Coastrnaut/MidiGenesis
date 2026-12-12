// spec-readers (CTest governance.r8_spec_readers; MG-1003, Round 8 F02-a, master plan R8F02 step 1).
//
// Static census of the sources that name the Spec Kit folder `specs/`: every tracked file under tools/, cmake/, src/
// and tests/ (C++ and CMake sources), every CMakeLists.txt, .github/workflows, .specify/scripts and .claude/skills
// whose code (comments removed) contains `specs/` must be declared in tests/governance/repo_structure/spec_readers.json with a
// class (operational: reads the active tree today; historical: reads cited records through `mg_ledger spec-history`;
// speckit: the Spec Kit workflow; fixture: plants specs/ paths in a disposable test tree only) and a reason. A
// declaration whose file no longer names `specs/` is stale. Indirect readers (paths built from the ledger's
// `spec_path`) are found by MG-1006's dynamic read trace, so the list stays `complete: false` until then.
//   mg_repo_check spec-readers [--root DIR] [--files LIST] [--list REL]
// Output: `UNDECLARED <path>`, `STALE <path>`, `BAD <where>: <why>`, then `spec readers: FAILED (N problems)` (exit 1)
// or `spec readers: OK (N declared, ...)` (exit 0); `error: <reason>` (exit 2) when the list cannot be read.
// Read-only, portable standard C++20; no process start, no network; never reads out/.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kDefaultList = "tests/governance/repo_structure/spec_readers.json";
constexpr const char* kSchema = "mg.r8.spec_readers/1";
const std::set<std::string> kClasses = {"operational", "historical", "speckit", "fixture"};

bool endsWith(const std::string& s, const std::string& suf) {
    return s.size() >= suf.size() && s.compare(s.size() - suf.size(), suf.size(), suf) == 0;
}
bool startsWith(const std::string& s, const std::string& pre) { return s.rfind(pre, 0) == 0; }

enum class Lang { None, Cpp, Hash, Text };

Lang scanned(const std::string& p) {
    const std::string base = p.substr(p.find_last_of('/') == std::string::npos ? 0 : p.find_last_of('/') + 1);
    if (base == "CMakeLists.txt") return Lang::Hash;
    if (startsWith(p, ".github/workflows/")) return Lang::Hash;
    if (startsWith(p, ".specify/scripts/")) return endsWith(p, ".py") || endsWith(p, ".sh") ? Lang::Hash : Lang::Text;
    if (startsWith(p, ".claude/skills/")) return Lang::Text;
    if (startsWith(p, "tools/") || startsWith(p, "cmake/") || startsWith(p, "src/") || startsWith(p, "tests/")) {
        if (endsWith(p, ".cpp") || endsWith(p, ".h") || endsWith(p, ".hpp")) return Lang::Cpp;
        if (endsWith(p, ".cmake")) return Lang::Hash;
    }
    return Lang::None;
}

// The code part of a line: a comment start outside a string literal ends it (// for C++, # for CMake/YAML/scripts).
std::string codePart(const std::string& line, Lang lang) {
    if (lang == Lang::Text) return line;
    bool inStr = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (ch == '\\' && inStr) {
            ++i;
            continue;
        }
        if (ch == '"') inStr = !inStr;
        if (inStr) continue;
        if (lang == Lang::Cpp && ch == '/' && i + 1 < line.size() && (line[i + 1] == '/' || line[i + 1] == '*'))
            return line.substr(0, i);
        if (lang == Lang::Cpp && ch == '*' && trim(line.substr(0, i)).empty()) return {};  // block comment body
        if (lang == Lang::Hash && ch == '#') return line.substr(0, i);
    }
    return line;
}

bool namesSpecs(const std::string& text, Lang lang) {
    for (const std::string& l : splitLines(text))
        if (codePart(l, lang).find("specs/") != std::string::npos) return true;
    return false;
}

struct Result {
    int exit = kExitOk;
    std::vector<std::string> lines;
};

Result evaluate(const Context& ctx) {
    Result r;
    std::string listRel = kDefaultList;
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == "--list") listRel = ctx.args[i + 1];
    std::string err;
    const auto list = readJson(ctx.root / pathFromUtf8(listRel), &err);
    if (!list) {
        r.exit = kExitError;
        r.lines.push_back("error: cannot read " + listRel + ": " + err);
        return r;
    }
    std::vector<std::string> problems;
    auto bad = [&](const std::string& where, const std::string& why) { problems.push_back("BAD " + where + ": " + why); };
    if ((*list)["schema"].asString() != kSchema) bad(listRel, std::string("schema must be ") + kSchema);
    const bool complete = (*list)["complete"].asBool(false);
    const std::string after = (*list)["complete_after"].asString();
    if (!(*list)["complete"].isBool()) bad(listRel, "complete must be true or false");
    if (!complete && after.empty()) bad(listRel, "an incomplete list names the id that completes it (complete_after)");
    if (complete && !after.empty()) bad(listRel, "a complete list has no complete_after");

    std::map<std::string, std::string> declared;  // path -> class
    std::string prev;
    if (!(*list)["readers"].isArray()) {
        bad(listRel, "readers must be an array");
    } else {
        for (const mg::Json& d : (*list)["readers"].asArray()) {
            const std::string path = d["path"].asString();
            const std::string cls = d["class"].asString();
            if (path.empty()) {
                bad(listRel, "a reader without a path");
                continue;
            }
            if (!kClasses.count(cls)) bad(path, "class '" + cls + "' is not operational, historical, speckit or fixture");
            if (trim(d["reason"].asString()).empty()) bad(path, "empty reason");
            if (declared.count(path)) bad(path, "declared twice");
            if (!prev.empty() && path < prev) bad(path, "readers are not sorted by path");
            prev = path;
            declared[path] = cls;
        }
    }

    std::set<std::string> found;
    for (const std::string& p : listFiles(ctx.root, ctx.files)) {
        const Lang lang = scanned(p);
        if (lang == Lang::None) continue;
        const auto text = readText(ctx.root / pathFromUtf8(p));
        if (text && namesSpecs(*text, lang)) found.insert(p);
    }
    for (const std::string& p : found)
        if (!declared.count(p)) problems.push_back("UNDECLARED " + p);
    for (const auto& [p, cls] : declared)
        if (!found.count(p)) problems.push_back("STALE " + p + " (no longer names specs/ in code)");

    r.lines = problems;
    if (!problems.empty()) {
        r.lines.push_back("spec readers: FAILED (" + std::to_string(problems.size()) + " problems)");
        r.exit = kExitDefects;
        return r;
    }
    std::map<std::string, int> per;
    for (const auto& [p, cls] : declared) ++per[cls];
    std::string counts;
    for (const auto& [cls, n] : per) counts += (counts.empty() ? "" : ", ") + std::to_string(n) + " " + cls;
    r.lines.push_back("spec readers: OK (" + std::to_string(declared.size()) + " declared: " + counts +
                      (complete ? "; complete" : "; incomplete until " + after) + ")");
    return r;
}

int run(const Context& ctx) {
    const Result r = evaluate(ctx);
    for (const auto& l : r.lines) std::cout << l << "\n";
    std::cout.flush();
    return r.exit;
}

std::string listText(const std::vector<std::string>& entries, bool complete = false, const std::string& after = "MG-1006") {
    std::string s = std::string("{\"schema\":\"") + kSchema + "\",\"complete\":" + (complete ? "true" : "false") +
                    ",\"complete_after\":\"" + after + "\",\"readers\":[";
    for (std::size_t i = 0; i < entries.size(); ++i) s += (i ? "," : "") + entries[i];
    return s + "]}\n";
}
std::string reader(const std::string& path, const std::string& cls, const std::string& reason = "planted") {
    return "{\"path\":\"" + path + "\",\"class\":\"" + cls + "\",\"reason\":\"" + reason + "\"}";
}

void selfTest(Cases& c, const Context&) {
    TempTree t("spec_readers");
    auto runOn = [&]() {
        Context sub;
        sub.root = t.root();
        return runCaptured(&run, sub);
    };
    t.write("tools/a.cpp", "const char* p = \"specs/001-x/spec.md\";\n");
    t.write("tools/b.cpp", "// see specs/002-y/spec.md\nint x = 1;  // specs/ in a trailing comment\n");
    t.write("tests/c.cmake", "# specs/ only in a comment\nset(P \"specs/003\")\n");
    t.write("src/d.h", "/* header\n * specs/004 block comment body\n */\n");
    t.write("docs/e.cpp", "const char* p = \"specs/\";\n");  // outside the scanned roots
    t.write(kDefaultList, listText({reader("tests/c.cmake", "fixture"), reader("tools/a.cpp", "operational")}));
    const auto ok = runOn();
    c.expect("declared readers accepted, comments and unscanned roots ignored",
             ok.exit == kExitOk && ok.contains("spec readers: OK (2 declared: 1 fixture, 1 operational; incomplete "
                                               "until MG-1006)"));
    t.write("tools/new.cpp", "auto f = root / \"specs/\";\n");
    const auto undeclared = runOn();
    c.expect("new reader refused", undeclared.exit == kExitDefects && undeclared.contains("UNDECLARED tools/new.cpp"));
    t.remove("tools/new.cpp");
    t.write("tools/a.cpp", "int nothing = 0;\n");
    const auto stale = runOn();
    c.expect("stale declaration refused",
             stale.exit == kExitDefects && stale.contains("STALE tools/a.cpp (no longer names specs/ in code)"));
    t.write("tools/a.cpp", "const char* p = \"specs/001-x/spec.md\";\n");
    t.write(kDefaultList, listText({reader("tests/c.cmake", "fixture"), reader("tools/a.cpp", "guess")}));
    const auto cls = runOn();
    c.expect("unknown class refused", cls.exit == kExitDefects && cls.contains("BAD tools/a.cpp: class 'guess'"));
    t.write(kDefaultList, listText({reader("tests/c.cmake", "fixture"), reader("tools/a.cpp", "operational", " ")}));
    const auto reason = runOn();
    c.expect("empty reason refused", reason.exit == kExitDefects && reason.contains("BAD tools/a.cpp: empty reason"));
    t.write(kDefaultList, listText({reader("tools/a.cpp", "operational"), reader("tests/c.cmake", "fixture")}));
    const auto order = runOn();
    c.expect("unsorted list refused", order.exit == kExitDefects && order.contains("readers are not sorted by path"));
    t.write(kDefaultList, listText({reader("tests/c.cmake", "fixture"), reader("tools/a.cpp", "operational")}, false, ""));
    const auto open = runOn();
    c.expect("incomplete list without complete_after refused",
             open.exit == kExitDefects && open.contains("names the id that completes it"));
    t.remove(kDefaultList);
    const auto missing = runOn();
    c.expect("missing list is an input error", missing.exit == kExitError && missing.contains("error: cannot read"));
}

}  // namespace

MG_REPO_CHECK(spec_readers, "spec-readers",
              "MG-1003: every source that names specs/ is declared operational, historical, speckit or fixture",
              run, selfTest);

}  // namespace mg::repo_check
