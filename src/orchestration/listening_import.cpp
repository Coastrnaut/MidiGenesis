// Listening-sheet import (MG-632). See include/midigenesis/orchestration/listening_import.h.
#include "midigenesis/orchestration/listening_import.h"

#include <set>

#include "midigenesis/orchestration/candidate_store.h"

namespace mg::orch {

namespace {
Error fail(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }
}  // namespace

std::string listeningReason(const std::string& packageId, int trial) { return "blind listening " + packageId + " trial " + std::to_string(trial); }

Result<ListeningImport> importListeningSheet(ws::WorkspaceService& song, ws::IdGenerator& ids, const pref::LoopPackage& package,
                                             const pref::ListeningSheet& sheet, const TaskActor& actor, ws::UtcTime at) {
    // Validate everything before the first write.
    if (actor.kind != TaskActorKind::User) return fail("orch.listening.actor", "only the person imports their own listening sheet");
    if (sheet.provenance != pref::kProvenanceOwnerRun)
        return fail("orch.listening.synthetic", "only an owner-run sheet is imported; synthetic sheets are never counted as owner listening");
    if (sheet.packageId != package.id || sheet.choices.size() != package.trials.size())
        return fail("pref.loop.sheet", "the sheet does not belong to this package");
    if (sheet.rated() == 0) return fail("orch.listening.empty", "the sheet has no rated trial");
    if (song.readOnly()) return fail("ws.service.read_only", "the workspace is read-only; nothing was imported");
    std::optional<ws::TaskId> task;
    for (const auto& v : package.variants) {
        auto c = loadCandidate(song, v.id);
        if (!c.ok()) return c.error();
        if (task && *task != c.value().record.task) return fail("orch.preference.task", "every variant must be a candidate of the same task");
        task = c.value().record.task;
    }
    auto active = activePreferences(song, *task);
    if (!active.ok()) return active.error();
    std::set<std::string> done;
    for (const auto& r : active.value()) done.insert(r.reason);

    ListeningImport out;
    out.task = *task;
    for (std::size_t i = 0; i < package.trials.size(); ++i) {
        const auto c = sheet.choices[i];
        if (c == pref::SheetChoice::None) {
            ++out.unrated;
            continue;
        }
        const auto& t = package.trials[i];
        const std::string reason = listeningReason(package.id, t.trial);
        if (done.count(reason)) {
            ++out.skipped;
            continue;
        }
        PreferenceInput in;
        in.first = t.a;
        in.second = t.b;
        in.choice = c == pref::SheetChoice::A ? PreferenceChoice::First : (c == pref::SheetChoice::B ? PreferenceChoice::Second : PreferenceChoice::NoPreference);
        in.reason = reason;
        auto r = recordPreference(song, ids, in, actor, at);
        if (!r.ok()) return r.error();  // earlier choices stay stored; a re-run skips them
        out.records.push_back(r.value().id);
        ++out.recorded;
    }
    return out;
}

}  // namespace mg::orch
