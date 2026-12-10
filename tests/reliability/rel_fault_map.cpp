// MG-1092 US1: the fault map check. Reads tests/reliability/fault-map.tsv and the CTest test list of the build tree
// (`ctest -N` run in it), and refuses a map whose named test is not registered there, whose required acceptance id has
// no covered row, whose row is malformed, whose non-covered row has no reason, or whose review value is not `pending` or
// `confirmed:<reviewer>`. Rows ship `pending`: only an independent reviewer sets `confirmed:<name>`.
//   reliability_check fault_map <map.tsv> <ctest> <build dir>
//   reliability_check fault_map_planted <planted dir> <ctest> <build dir>   (each planted map must be refused, the
//     refusal naming the token before the first '.' of its file name)
#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <sstream>

#include "midigenesis/core/platform.h"
#include "rel_support.h"

namespace mgrel {
namespace {

const std::vector<std::string> kRequired = {"R8F40-AC01", "R8F40-AC02", "R8F40-AC03", "R8F40-AC04", "R8F40-MAL", "R8F40-PROC"};

std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) {
            out.push_back(cur);
            cur.clear();
        } else if (c != '\r') {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

std::optional<std::set<std::string>> registeredTests(const std::string& ctest, const std::string& buildDir) {
    mg::platform::CommandOptions o;
    o.workingDirectory = mg::pathFromUtf8(buildDir);
    const auto r = mg::platform::runCommand(ctest, {"-N"}, o);
    if (r.exitCode != 0) return std::nullopt;
    std::set<std::string> names;
    std::istringstream in(r.out);
    std::string line;
    while (std::getline(in, line)) {
        const auto hash = line.find("Test");
        const auto colon = line.find(": ");
        if (hash == std::string::npos || colon == std::string::npos || line.find('#') == std::string::npos) continue;
        std::string name = line.substr(colon + 2);
        while (!name.empty() && (name.back() == '\r' || name.back() == ' ')) name.pop_back();
        if (!name.empty()) names.insert(name);
    }
    return names;
}

struct MapCounts {
    std::map<std::string, int> byStatus, byReview;
    int rows = 0;
};

// Problems of one map, each naming the row id (or the uncovered acceptance id).
std::vector<std::string> checkMap(const fs::path& tsv, const std::set<std::string>& registered, MapCounts& counts) {
    std::vector<std::string> problems;
    std::istringstream in(readFile(tsv));
    std::string line;
    if (!std::getline(in, line) || split(line, '\t') != std::vector<std::string>{"id", "fault", "component", "acceptance", "tests", "status", "reason", "review"}) {
        problems.push_back("header: expected id, fault, component, acceptance, tests, status, reason, review");
        return problems;
    }
    std::set<std::string> ids, covered;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        const auto f = split(line, '\t');
        const std::string id = f.empty() ? "" : f[0];
        if (f.size() != 8) {
            problems.push_back(id + ": " + std::to_string(f.size()) + " columns, expected 8");
            continue;
        }
        ++counts.rows;
        const std::string& acceptance = f[3];
        const std::string& tests = f[4];
        const std::string& status = f[5];
        const std::string& reason = f[6];
        const std::string& review = f[7];
        if (id.empty() || !ids.insert(id).second) problems.push_back(id + ": empty or duplicate row id");
        if (f[1].empty() || f[2].empty() || acceptance.empty()) problems.push_back(id + ": fault, component and acceptance are required");
        if (status != "covered" && status != "gap" && status != "not_applicable") problems.push_back(id + ": status '" + status + "' is not covered, gap or not_applicable");
        if (status != "covered" && reason.empty()) problems.push_back(id + ": a " + status + " row needs a reason");
        if (review != "pending" && !(review.rfind("confirmed:", 0) == 0 && review.size() > 10)) problems.push_back(id + ": review '" + review + "' is not pending or confirmed:<reviewer>");
        ++counts.byStatus[status];
        ++counts.byReview[review.rfind("confirmed:", 0) == 0 ? "confirmed" : review];
        std::vector<std::string> named;
        if (!tests.empty())
            for (const auto& t : split(tests, ';'))
                if (!t.empty()) named.push_back(t);
        if (status == "covered" && named.empty()) problems.push_back(id + ": a covered row names no test");
        bool allRegistered = true;
        for (const auto& t : named)
            if (!registered.count(t)) {
                allRegistered = false;
                problems.push_back(id + ": test '" + t + "' is not registered in this build tree");
            }
        if (status == "covered" && !named.empty() && allRegistered) covered.insert(acceptance);
    }
    for (const auto& req : kRequired)
        if (!covered.count(req)) problems.push_back(req + ": no covered row with only registered tests");
    return problems;
}

}  // namespace

void faultMap(int argc, char** argv) {
    if (argc < 5) {
        expect(false, "usage: fault_map <map.tsv> <ctest> <build dir>");
        return;
    }
    const auto registered = registeredTests(argv[3], argv[4]);
    expect(registered.has_value() && !registered->empty(), "the CTest list of the build tree is readable");
    if (!registered) return;
    count("registered_tests", static_cast<long long>(registered->size()));
    MapCounts c;
    const auto problems = checkMap(mg::pathFromUtf8(argv[2]), *registered, c);
    for (const auto& p : problems) expect(false, "fault map: " + p);
    count("rows", c.rows);
    for (const auto& [k, v] : c.byStatus) count("status_" + k, v);
    for (const auto& [k, v] : c.byReview) count("review_" + k, v);
}

void faultMapPlanted(int argc, char** argv) {
    if (argc < 5) {
        expect(false, "usage: fault_map_planted <planted dir> <ctest> <build dir>");
        return;
    }
    const auto registered = registeredTests(argv[3], argv[4]);
    expect(registered.has_value() && !registered->empty(), "the CTest list of the build tree is readable");
    if (!registered) return;
    int maps = 0, refused = 0;
    std::error_code ec;
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(mg::pathFromUtf8(argv[2]), ec))
        if (e.path().extension() == ".tsv") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    for (const auto& p : files) {
        ++maps;
        const std::string file = mg::pathToUtf8(p.filename());
        const std::string token = file.substr(0, file.find('.'));
        MapCounts c;
        const auto problems = checkMap(p, *registered, c);
        bool named = false;
        for (const auto& pr : problems)
            if (pr.rfind(token + ":", 0) == 0) named = true;
        std::cout << file << ": " << (named ? "refused" : "NOT refused") << (problems.empty() ? "" : " (" + problems.front() + ")") << "\n";
        if (named) ++refused;
        expect(named, file + ": refused with " + token + " named");
    }
    count("planted_maps", maps);
    count("refused", refused);
    expect(maps == 5, "five planted maps present");
}

}  // namespace mgrel
