// repin-cause (CTest governance.r6_repin_cause; MG-651, RP-170 P4; ported from scripts/repin_cause_check.py by MG-859,
// R6-284): every fixture re-pin states its cause.
//   cmake -DRANGE=A..B [-DREPO=DIR] [-DJSON=ON] -P cmake/repin_cause.cmake      (runs git, writes the dump)
//   mg_repo_check repin-cause --dump DIR [--json]
// A re-pin event is a modification (status M) of an existing fixture-class file in a non-merge commit. Fixture class:
// files under tests/fixtures/, *oracle*.json, names containing "sha256", regression/library_*.txt, corpus.json, and test
// sources (tracked files under tests/ outside tests/fixtures/) whose changed non-comment lines differ only in 16+ digit
// hex literals. Each event needs one cause:
//   product  the same commit changes src/**, include/** or a CMake file outside tests/;
//   trailer  a message line "Re-pin-cause: <MG-n | RP-n | 7-40 hex commit sha>" (any other value is malformed);
//   reason   the commit adds a reason entry to that fixture: a "reason" key or a line starting with "reason:" /
//            "reason=" (optionally after # or //); prose that merely contains the word does not count.
// Additions, deletions, renames and merge commits are not events. Exit 0: every event has a cause; 1: violations, one
// line each "repin: <sha12> <path>: no cause"; 2: usage error (bad range, not a git repository). Offline, read-only.
// Dump folder (written by the front end): shas.txt (rev-list --reverse --no-merges), <i>.status (diff-tree
// --name-status --no-renames --root), <i>.msg (log -1 --format=%B), <i>.patch (show --format= --unified=0 --no-color
// --no-renames) for the i-th commit (0-based), or error.txt with the usage error.
#include <iostream>
#include <regex>

#include "checks/golden_util.h"

namespace mg::repo_check {
namespace {

using goldenutil::startsWith;
using goldenutil::endsWith;

const std::regex kCauseValue("^(MG-\\d+|RP-\\d+|[0-9a-f]{7,40})$");
const std::regex kHex16("[0-9A-Fa-f]{16,}");
const std::regex kReason("([\"']reason[\"']\\s*:|^\\s*(#|//)?\\s*reason\\s*[:=])", std::regex::icase);
const std::regex kComment("^\\s*(//|#|/\\*|\\*|--|;)");
const std::regex kLibrary("(^|/)regression/library_[^/]*\\.txt$");

std::string baseName(const std::string& p) {
    const auto s = p.rfind('/');
    return s == std::string::npos ? p : p.substr(s + 1);
}

bool isProduct(const std::string& path) {
    const std::string name = baseName(path);
    if (startsWith(path, "src/") || startsWith(path, "include/")) return true;
    return (name == "CMakeLists.txt" || endsWith(name, ".cmake") || name == "CMakePresets.json") && !startsWith(path, "tests/");
}

bool isFixtureFile(const std::string& path) {
    const std::string name = baseName(path);
    return startsWith(path, "tests/fixtures/") || (name.find("oracle") != std::string::npos && endsWith(name, ".json")) ||
           name.find("sha256") != std::string::npos || std::regex_search(path, kLibrary) || name == "corpus.json";
}

bool isComment(const std::string& s) { return std::regex_search(s, kComment, std::regex_constants::match_continuous); }

// True when every changed non-comment line differs only in 16+ digit hex literals (strict RP-170 rule).
bool hexOnlyChange(const std::vector<std::string>& removed, const std::vector<std::string>& added) {
    std::vector<std::string> r, a;
    for (const auto& x : removed)
        if (!isComment(x)) r.push_back(x);
    for (const auto& x : added)
        if (!isComment(x)) a.push_back(x);
    if (r.empty() || a.empty() || r.size() != a.size()) return false;
    for (const auto* v : {&r, &a})
        for (const auto& x : *v)
            if (!std::regex_search(x, kHex16)) return false;
    const auto masked = [](std::vector<std::string> v) {
        for (auto& x : v) x = std::regex_replace(x, kHex16, "#");
        std::sort(v.begin(), v.end());
        return v;
    };
    return masked(r) == masked(a);
}

// Removed and added lines of one path's section of a commit patch.
void diffLines(const std::vector<std::string>& patch, const std::string& path, std::vector<std::string>& removed,
               std::vector<std::string>& added) {
    const std::string header = "diff --git a/" + path + " b/" + path;
    bool in = false;
    for (const auto& line : patch) {
        if (startsWith(line, "diff --git ")) {
            in = line == header;
            continue;
        }
        if (!in || startsWith(line, "---") || startsWith(line, "+++")) continue;
        if (startsWith(line, "-")) removed.push_back(line.substr(1));
        else if (startsWith(line, "+")) added.push_back(line.substr(1));
    }
}

struct Event {
    std::string commit, path;
    std::optional<std::string> cause;
    bool malformed = false;
};

std::vector<Event> eventsOf(const std::string& sha, const std::string& status, const std::string& message,
                            const std::string& patchText) {
    std::vector<std::pair<std::string, std::string>> changes;
    for (const auto& line : splitLines(status)) {
        const auto tab = line.find('\t');
        if (tab != std::string::npos) changes.emplace_back(line.substr(0, tab), line.substr(tab + 1));
    }
    std::vector<std::string> trailers;
    for (const auto& line : goldenutil::splitOn(message, '\n')) {
        if (!startsWith(line, "Re-pin-cause:")) continue;
        std::string v = line.substr(std::string_view("Re-pin-cause:").size());
        while (!v.empty() && (v.front() == ' ' || v.front() == '\t')) v.erase(0, 1);
        while (!v.empty() && (v.back() == ' ' || v.back() == '\t')) v.pop_back();
        trailers.push_back(v);
    }
    bool trailerOk = false;
    for (const auto& t : trailers) trailerOk = trailerOk || std::regex_match(t, kCauseValue);
    bool product = false;
    for (const auto& [st, p] : changes) product = product || isProduct(p);
    const auto patch = splitLines(patchText);
    std::vector<Event> out;
    for (const auto& [st, path] : changes) {
        if (st != "M") continue;
        bool candidate = isFixtureFile(path);
        std::vector<std::string> removed, added;
        bool haveDiff = false;
        if (!candidate && startsWith(path, "tests/")) {
            diffLines(patch, path, removed, added);
            haveDiff = true;
            candidate = hexOnlyChange(removed, added);
        }
        if (!candidate) continue;
        Event e{sha, path, std::nullopt, !trailers.empty() && !trailerOk};
        if (product) {
            e.cause = "product";
        } else if (trailerOk) {
            e.cause = "trailer";
        } else {
            if (!haveDiff) diffLines(patch, path, removed, added);
            for (const auto& x : added)
                if (std::regex_search(x, kReason)) e.cause = "reason";
        }
        out.push_back(e);
    }
    return out;
}

int run(const Context& ctx) {
    const auto dump = goldenutil::opt(ctx.args, "--dump");
    if (!dump) {
        std::cout << "repin: usage error: --dump DIR is required (run cmake -DRANGE=A..B -P cmake/repin_cause.cmake)\n";
        return kExitError;
    }
    const fs::path dir = pathFromUtf8(*dump);
    if (const auto err = goldenutil::readBytes(dir / "error.txt")) {
        std::cout << "repin: usage error: " << py::strip(*err) << "\n";
        return kExitError;
    }
    const auto shasText = goldenutil::readBytes(dir / "shas.txt");
    if (!shasText) {
        std::cout << "repin: usage error: no shas.txt in " << goldenutil::nativePath(dir) << "\n";
        return kExitError;
    }
    std::vector<Event> evs;
    int i = 0;
    for (const auto& sha : py::split(*shasText)) {
        const std::string n = std::to_string(i++);
        auto e = eventsOf(sha, goldenutil::readBytes(dir / (n + ".status")).value_or(""),
                          goldenutil::readBytes(dir / (n + ".msg")).value_or(""), goldenutil::readBytes(dir / (n + ".patch")).value_or(""));
        evs.insert(evs.end(), e.begin(), e.end());
    }
    std::vector<const Event*> bad;
    for (const auto& e : evs)
        if (!e.cause) bad.push_back(&e);
    if (goldenutil::flag(ctx.args, "--json")) {
        py::Value arr = py::Value::array();
        for (const auto& e : evs) {
            py::Value o = py::Value::object();
            o.set("commit", py::Value::string(e.commit));
            o.set("path", py::Value::string(e.path));
            o.set("cause", e.cause ? py::Value::string(*e.cause) : py::Value::null());
            o.set("malformed_trailer", py::Value::boolean(e.malformed));
            arr.push(o);
        }
        py::Value doc = py::Value::object();
        doc.set("events", arr);
        doc.set("violations", py::Value::integer(static_cast<long long>(bad.size())));
        std::cout << py::dumps(doc, 2, true) << "\n";
    }
    for (const auto* e : bad)
        std::cout << "repin: " << e->commit.substr(0, 12) << " " << e->path << ": no cause"
                  << (e->malformed ? " (malformed Re-pin-cause value)" : "") << "\n";
    std::cout << "repin: " << (bad.empty() ? "OK" : "FAIL") << " " << evs.size() << " re-pin event(s), " << bad.size()
              << " without a cause\n";
    return bad.empty() ? kExitOk : kExitDefects;
}

void selfTest(Cases& cs, const Context&) {
    const std::string h1(64, 'a'), h2(64, 'b');
    cs.expect("fixture_class", isFixtureFile("tests/fixtures/x/pins.json") && isFixtureFile("a/regression/library_v2.txt") &&
                                   isFixtureFile("x/corpus.json") && isFixtureFile("x/golden_oracle.json") &&
                                   !isFixtureFile("tests/check.cpp"));
    cs.expect("product", isProduct("src/a.cpp") && isProduct("cmake/x.cmake") && !isProduct("tests/x.cmake") &&
                             isProduct("CMakePresets.json"));
    cs.expect("hex_only", hexOnlyChange({"const char* k = \"" + h1 + "\";"}, {"const char* k = \"" + h2 + "\";"}) &&
                              !hexOnlyChange({"int a = 1;"}, {"int a = 2;"}));
    const std::string patch = "diff --git a/tests/fixtures/p.json b/tests/fixtures/p.json\n--- a/tests/fixtures/p.json\n"
                              "+++ b/tests/fixtures/p.json\n@@ -1 +1 @@\n-{\"x\": 1}\n+{\"x\": 2, \"reason\": \"r\"}\n";
    auto ev = eventsOf("0123456789abcdef", "M\ttests/fixtures/p.json\n", "msg\n", patch);
    cs.expect("reason_entry", ev.size() == 1 && ev[0].cause == std::optional<std::string>("reason"));
    ev = eventsOf("0123456789abcdef", "M\ttests/fixtures/p.json\n", "msg\n\nRe-pin-cause:\n", "");
    cs.expect("malformed_trailer", ev.size() == 1 && !ev[0].cause && ev[0].malformed);
    ev = eventsOf("0123456789abcdef", "M\ttests/fixtures/p.json\n", "msg\n\nRe-pin-cause: RP-170\n", "");
    cs.expect("trailer", ev.size() == 1 && ev[0].cause == std::optional<std::string>("trailer"));
    ev = eventsOf("0123456789abcdef", "A\ttests/fixtures/q.json\nD\ttests/fixtures/r.json\n", "msg\n", "");
    cs.expect("add_delete_not_events", ev.empty());
}

}  // namespace

MG_REPO_CHECK(repin_cause, "repin-cause", "every fixture re-pin states its cause (MG-651, RP-170 P4)", run, selfTest);

}  // namespace mg::repo_check
