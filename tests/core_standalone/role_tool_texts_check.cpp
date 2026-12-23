// MG-4283: the description of every tool that the studio's own AI roles are offered is the recorded one, in both bindings and both content
// scopes. A text for other AI clients can change without changing a request of the studio. Qt-free; no provider is called.
//   role_tool_texts_check <role-tool-texts.tsv>
#include "mg_test_main.h"

#include <cstdio>
#include <exception>
#include <fstream>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mcp/role_tools.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/song_tools.h"
#include "midigenesis/workspace/service.h"

namespace {
using namespace mg;

using Key = std::pair<std::string, std::string>;  // tool, content scope
std::map<Key, std::string> recorded, seen;
int failures = 0;

void compare(const std::string& tool, orch::ContentScope scope, const std::string& text) {
    const Key key{tool, std::string(orch::contentScopeName(scope))};
    const std::string hash = sha256Hex(text);
    seen[key] = hash;
    const auto row = recorded.find(key);
    if (row != recorded.end() && row->second == hash) return;
    ++failures;
    std::fprintf(stderr, "FAIL %s (%s) is sent another text than recorded, %s: %s\n", tool.c_str(), key.second.c_str(), hash.c_str(), text.c_str());
}
}  // namespace

MG_TEST_MAIN_ARGS(role_tool_texts_check, int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        std::ifstream in(argv[1], std::ios::binary);
        for (std::string line; std::getline(in, line);) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty() || line[0] == '#') continue;
            const auto part = text::split(line, '\t');
            if (part.size() != 3) throw std::runtime_error("bad row: " + line);
            recorded[{part[0], part[1]}] = part[2];
        }

        const mcp::ToolRegistry registry = mcp::inAppRegistry();
        const auto resolve = mcp::registryToolResolver(registry);
        ws::MemoryWorkspaceStore store;
        ws::WorkspaceService song = ws::WorkspaceService::create(store, "song").take();
        for (const auto scope : {orch::ContentScope::LiteralNotes, orch::ContentScope::StatisticsOnly}) {
            for (const auto& spec : orch::songToolSpecs()) {  // the core song tools, the same in both bindings
                orch::SongToolTarget target;
                target.scope = scope;
                compare(spec.name, scope, orch::songClientTool(spec, target).definition.description);
            }
            for (const auto& set : orch::roleToolSets()) {
                mcp::RoleToolRun run;
                const auto tools = mcp::buildRoleClientTools(registry, set.role, song, run, scope);
                if (!tools.ok()) throw std::runtime_error(set.role + ": " + tools.error().message);
                for (const auto& tool : tools.value()) compare(tool.identity.handlerEntry, scope, tool.definition.description);
                for (const auto& listed : orch::roleToolEntries(set.role, orch::ToolBinding::Session)) {
                    const auto entry = orch::entryUnderScope(listed, scope);
                    if (const auto tool = entry ? resolve(*entry) : std::nullopt) compare(entry->tool, scope, tool->definition.description);
                }
            }
        }
        for (const auto& [key, hash] : recorded)
            if (!seen.count(key)) {
                ++failures;
                std::fprintf(stderr, "FAIL %s (%s) is recorded but no role is offered it\n", key.first.c_str(), key.second.c_str());
            }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "role_tool_texts_check: %s\n", e.what());
        return 1;
    }
    if (failures || seen.empty()) return 1;
    std::printf("role_tool_texts_check: OK, %zu texts\n", seen.size());
    return 0;
}
