// MG-4384: see write_check.h. Moved here from ws_cli.cpp (MG-4050 guardFacts and guardRecheck, MG-4114 nameDamageLines)
// so that midigenesis_ws_mcp runs the same check with the same words as midigenesis_ws.
#include "midigenesis/workspace_qt/write_check.h"

#include <optional>

#include "midigenesis/workspace/damage_context.h"
#include "midigenesis/workspace/service.h"

namespace mg::ws {

void nameDamageLines(WorkspaceStore& store, std::vector<std::string>& lines) {
    std::optional<DamageIndex> index;
    for (auto& line : lines) {
        for (const char* prefix : {"ws.blob.", "ws.envelope."}) {
            const auto at = line.find(prefix);
            if (at == std::string::npos) continue;
            if (!firstContentHash(line)) break;
            if (!index) index = DamageIndex::build(store);
            const auto end = line.find_first_of(" :", at);
            line = withDamageContext(*index, line.substr(at, end == std::string::npos ? std::string::npos : end - at), line);
            break;
        }
    }
}

WriteCheckFacts writeCheckFacts(SqliteWorkspaceStore& store) {
    WriteCheckFacts g;
    auto problems = store.integrityProblems();
    if (!problems.ok()) return g;
    g.problems = problems.value();
    auto svc = WorkspaceService::open(store);
    if (svc.ok()) {
        auto history = historyProblems(svc.value());
        g.problems.insert(g.problems.end(), history.begin(), history.end());
    }
    nameDamageLines(store, g.problems);
    g.integrity = g.problems.empty() ? IntegrityState::Ok : IntegrityState::Problems;
    return g;
}

Status recheckWithFacts(HealthGuardedStore& guard, const WriteCheckFacts& g) {
    auto st = guard.recheck(g.integrity);
    if (st.ok() || g.problems.empty() || st.error().code != "ws.health.corrupt") return st;
    return Status::fail(st.error().code, st.error().message + "; first problem: " + g.problems.front() + "; " + std::to_string(g.problems.size()) +
                                             " problem(s) in all. The song still opens read-only (info, history, export --revision R); export an "
                                             "intact version, or restore a backup into a new folder (midigenesis_ws restore BACKUP --into NEWDIR; "
                                             "in the studio File > Restore Backup as New Workspace)");
}

Status recheckBeforeWrite(HealthGuardedStore& guard, SqliteWorkspaceStore& store) { return recheckWithFacts(guard, writeCheckFacts(store)); }

}  // namespace mg::ws
