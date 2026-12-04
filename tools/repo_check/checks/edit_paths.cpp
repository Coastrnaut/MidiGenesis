// edit-paths (CTest governance.edit_paths, governance.edit_paths_negative): the MG-336 edit-path inventory matches
// the tree. Port of scripts/edit_paths_check.py (MG-836, R6-260) with the same rules and messages.
// Reads docs/lab/engineering/rounds/round3/architecture/edit-paths.md (Kind | Edit path | Entry file | Entry symbol |
// Service operation | Actor): every entry file exists and contains its entry symbol; every service operation is one
// of OPERATIONS; every change kind named by changeKindName in src/workspace/service.cpp appears in the Kind column.
// Exit 0 "edit_paths_check: OK (<rows> paths, <kinds> change kinds)", 1 one 'ERROR ...' line each, 2 unreadable.
#include <iostream>
#include <map>
#include <regex>
#include <set>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kInventory = "docs/lab/engineering/rounds/round3/architecture/edit-paths.md";
constexpr const char* kService = "src/workspace/service.cpp";
const std::set<std::string> kOperations = {"commit", "restore", "createBranch", "checkpoint", "create",
                                           "promoteCandidate", "cleanupCandidates"};

std::string operationsRepr() {  // Python repr of sorted(OPERATIONS)
    std::string s = "[";
    bool first = true;
    for (const auto& o : kOperations) {
        s += (first ? "'" : ", '") + o + "'";
        first = false;
    }
    return s + "]";
}

std::vector<std::vector<std::string>> rows(std::string_view text) {
    std::vector<std::vector<std::string>> out;
    for (const auto& raw : splitLines(text)) {
        std::string line = trim(raw);
        if (line.empty() || line.front() != '|' || line.rfind("|---", 0) == 0) continue;
        while (!line.empty() && line.front() == '|') line.erase(line.begin());
        while (!line.empty() && line.back() == '|') line.pop_back();
        std::vector<std::string> cells;
        std::size_t start = 0;
        while (true) {
            const std::size_t bar = line.find('|', start);
            cells.push_back(trim(std::string_view(line).substr(start, bar - start)));
            if (bar == std::string::npos) break;
            start = bar + 1;
        }
        if (cells.size() != 6 || cells[0] == "Kind") continue;
        out.push_back(std::move(cells));
    }
    return out;
}

int run(const Context& ctx) {
    const auto inventory = readText(ctx.root / pathFromUtf8(kInventory));
    const auto service = readText(ctx.root / pathFromUtf8(kService));
    if (!inventory || !service) {
        std::cout << "cannot read: " << (inventory ? kService : kInventory) << "\n";
        return kExitError;
    }
    std::vector<std::string> errs;
    const auto table = rows(*inventory);
    if (table.empty()) errs.push_back(std::string("ERROR ") + kInventory + ": no inventory rows");
    std::map<std::string, std::string> cache;
    for (const auto& r : table) {
        const std::string& name = r[1];
        const std::string& rel = r[2];
        const std::string& symbol = r[3];
        const std::string& op = r[4];
        std::error_code ec;
        const fs::path path = ctx.root / pathFromUtf8(rel);
        if (!fs::is_regular_file(path, ec)) {
            errs.push_back("ERROR row '" + name + "': entry file " + rel + " does not exist");
            continue;
        }
        auto it = cache.find(rel);
        if (it == cache.end()) it = cache.emplace(rel, readText(path).value_or(std::string())).first;
        if (it->second.find(symbol) == std::string::npos)
            errs.push_back("ERROR row '" + name + "': symbol " + symbol + " not found in " + rel);
        if (!kOperations.count(op))
            errs.push_back("ERROR row '" + name + "': service operation " + op + " is not one of " + operationsRepr());
    }
    static const std::regex kindRe(R"re(case\s+ChangeKind::\w+:\s*return\s+"([a-z_]+)")re");
    std::set<std::string> kinds;
    for (std::sregex_iterator m(service->begin(), service->end(), kindRe), end; m != end; ++m) kinds.insert((*m)[1].str());
    if (kinds.empty()) errs.push_back(std::string("ERROR ") + kService + ": no change kinds found (changeKindName)");
    std::set<std::string> listed;
    for (const auto& r : table) listed.insert(r[0]);
    for (const auto& k : kinds)
        if (!listed.count(k)) errs.push_back("ERROR change kind " + k + " has no edit path in " + kInventory);
    for (const auto& e : errs) std::cout << e << "\n";
    if (!errs.empty()) return kExitDefects;
    std::cout << "edit_paths_check: OK (" << table.size() << " paths, " << kinds.size() << " change kinds)\n";
    return kExitOk;
}

// ---- planted cases (the former tests/scripts/test_edit_paths_check.py) ----

const char* kPlantService =
    "std::string_view changeKindName(ChangeKind k) {\n"
    "    switch (k) {\n"
    "        case ChangeKind::ManualEdit: return \"manual_edit\";\n"
    "        case ChangeKind::Undo: return \"undo\";\n"
    "    }\n"
    "    return \"manual_edit\";\n"
    "}\n";

const char* kPlantInventory =
    "# Edit paths\n"
    "\n"
    "| Kind | Edit path | Entry file | Entry symbol | Service operation | Actor |\n"
    "|---|---|---|---|---|---|\n"
    "| manual_edit | Studio note edit | src/workspace/document_bridge.cpp | DocumentBridge::edit | commit | user |\n"
    "| undo | Studio undo | src/workspace/document_bridge.cpp | DocumentBridge::undo | restore | user |\n";

std::string replaced(std::string s, std::string_view from, std::string_view to) {
    const auto pos = s.find(from);
    if (pos != std::string::npos) s.replace(pos, from.size(), to);
    return s;
}

void selfTest(Cases& c, const Context&) {
    const auto plant = [](TempTree& t) {
        t.write(kService, kPlantService);
        t.write("src/workspace/document_bridge.cpp",
                "Result<X> DocumentBridge::edit() {}\nResult<X> DocumentBridge::undo() {}\n");
        t.write(kInventory, kPlantInventory);
    };
    const auto runOn = [](const TempTree& t) {
        Context planted;
        planted.root = t.root();
        return runCaptured(&run, planted);
    };
    const auto fails = [&](const char* name, const TempTree& t, std::string_view needle) {
        const auto o = runOn(t);
        c.expect(name, o.exit == 1 && o.contains(needle), "expected exit 1 and an ERROR line naming " + std::string(needle));
    };
    {
        TempTree t("edit_clean");
        plant(t);
        const auto o = runOn(t);
        c.expect("clean-tree-passes", o.exit == 0 && o.contains("edit_paths_check: OK (2 paths, 2 change kinds)"),
                 "clean tree did not pass");
    }
    {
        TempTree t("edit_file");
        plant(t);
        t.write(kInventory, std::string(kPlantInventory) + "| manual_edit | Gone | src/gui/gone.cpp | gone | commit | user |\n");
        fails("missing-file", t, "src/gui/gone.cpp");
    }
    {
        TempTree t("edit_symbol");
        plant(t);
        t.write("src/workspace/document_bridge.cpp", "Result<X> DocumentBridge::edit() {}\n");
        fails("missing-symbol", t, "DocumentBridge::undo");
    }
    {
        TempTree t("edit_op");
        plant(t);
        t.write(kInventory, replaced(kPlantInventory, "| restore |", "| rewrite |"));
        fails("unknown-operation", t, "rewrite");
    }
    {
        TempTree t("edit_kind");
        plant(t);
        t.write(kService, replaced(kPlantService, "case ChangeKind::Undo: return \"undo\";",
                                   "case ChangeKind::Undo: return \"undo\";\n        case ChangeKind::Merge: return \"merge\";"));
        fails("uncovered-change-kind", t, "ERROR change kind merge");
    }
    {
        TempTree t("edit_unreadable");
        plant(t);
        t.remove(kService);
        c.expect("unreadable-service-exits-2", runOn(t).exit == 2, "missing service file did not exit 2");
    }
}

}  // namespace

MG_REPO_CHECK(edit_paths, "edit-paths", "MG-336 edit-path inventory matches the tree", run, selfTest);

}  // namespace mg::repo_check
