// MG-1057 (Round 8 F13-b): repair of one finding, refused inside protected scope. See findings_repair.h.
// Never modifies the input song; deterministic, offline, Qt-free.
#include "midigenesis/shell/findings_repair.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>

#include "midigenesis/core/project.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/state.h"

namespace mg::shell {

namespace {

struct Preview {
    StableId noteId = 0;
    Tick endTick = 0;
    std::string text;
};

std::optional<Preview> previewOf(const analysis::Finding& f) {
    if (!f.extra.isObject() || !f.extra.contains("repair")) return std::nullopt;
    const Json& p = f.extra["repair"];
    if (!p.isObject() || p["kind"].asString() != "set_end" || !p["note_id"].isInt() || !p["end_tick"].isInt()) return std::nullopt;
    if (p["note_id"].asInt() <= 0 || p["end_tick"].asInt() < 0) return std::nullopt;
    return Preview{static_cast<StableId>(p["note_id"].asInt()), static_cast<Tick>(p["end_tick"].asInt()), p["text"].asString()};
}

RepairResult refuse(const Composition& song, std::string code, std::string message, std::string scope = {}) {
    RepairResult r;
    r.status = "refused";
    r.code = std::move(code);
    r.message = std::move(message);
    r.scopeChange = std::move(scope);
    r.originalHash = songHash(song);
    return r;
}

std::string idList(const std::set<StableId>& ids) {
    std::string s;
    for (auto id : ids) s += (s.empty() ? "" : ", ") + std::to_string(id);
    return s;
}

// First differing field of two notes with the same id, "" when equal; `allowDuration` skips the duration.
std::string noteDiff(const Note& a, const Note& b, bool allowDuration) {
    if (a.start != b.start) return "start";
    if (!allowDuration && a.duration != b.duration) return "duration";
    if (a.pitch != b.pitch) return "pitch";
    if (a.velocity != b.velocity) return "velocity";
    if (a.articulation != b.articulation) return "articulation";
    if (a.locked != b.locked) return "locked";
    if (a.motifId != b.motifId) return "motif";
    return {};
}

std::string trackDiff(const Track& a, const Track& b) {
    if (a.id != b.id) return "id";
    if (a.name != b.name) return "name";
    if (a.role != b.role) return "role";
    if (a.channel != b.channel) return "channel";
    if (a.program != b.program) return "program";
    if (a.engine != b.engine) return "engine";
    if (a.locked != b.locked) return "locked";
    if (a.muted != b.muted) return "muted";
    if (a.solo != b.solo) return "solo";
    if (a.group != b.group) return "group";
    if (!(a.controls == b.controls)) return "controls";
    return {};
}

// FR-003: every difference must lie on the scope notes, and on them only in the duration when `durationOnly`
// (any field otherwise). Returns the first difference outside the scope, "" when none.
std::string outsideScope(const Composition& a, const Composition& b, const std::set<StableId>& scope, bool durationOnly) {
    Json ja = toJson(a), jb = toJson(b);
    for (const auto& [k, v] : ja.asObject()) {
        if (k == "tracks") continue;
        if (!jb.contains(k) || jb[k].dump() != v.dump()) return "song:" + k;
    }
    for (const auto& [k, v] : jb.asObject())
        if (k != "tracks" && !ja.contains(k)) return "song:" + k;
    if (a.tracks.size() != b.tracks.size()) return "song:tracks";
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        const Track &ta = a.tracks[i], &tb = b.tracks[i];
        if (auto d = trackDiff(ta, tb); !d.empty()) return "track:" + std::to_string(i) + " " + d;
        std::map<StableId, const Note*> nb;
        for (const auto& n : tb.notes) nb.emplace(n.id, &n);
        for (const auto& n : ta.notes) {
            auto it = nb.find(n.id);
            if (it == nb.end()) return "note:" + std::to_string(n.id) + " removed";
            const bool inScope = scope.count(n.id) > 0;
            const std::string d = noteDiff(n, *it->second, inScope);
            if (!d.empty() && !(inScope && !durationOnly)) return "note:" + std::to_string(n.id) + " " + d;
            if (!inScope && n.duration != it->second->duration) return "note:" + std::to_string(n.id) + " duration";
            nb.erase(it);
        }
        if (!nb.empty()) return "note:" + std::to_string(nb.begin()->first) + " added";
        if (ta.notes.size() != tb.notes.size()) return "track:" + std::to_string(i) + " notes";
    }
    return {};
}

// "note 17: end 3840 -> 1440" for each scope note whose end changed (other changed fields named too).
std::string diffText(const Composition& a, const Composition& b, const std::set<StableId>& scope) {
    std::map<StableId, const Note*> nb;
    for (const auto& t : b.tracks)
        for (const auto& n : t.notes) nb.emplace(n.id, &n);
    std::string out;
    for (const auto& t : a.tracks)
        for (const auto& n : t.notes) {
            if (!scope.count(n.id)) continue;
            auto it = nb.find(n.id);
            if (it == nb.end()) continue;
            std::string line;
            if (n.end() != it->second->end()) line = "end " + std::to_string(n.end()) + " -> " + std::to_string(it->second->end());
            if (n.pitch != it->second->pitch) line += (line.empty() ? "" : ", ") + std::string("pitch ") + std::to_string(n.pitch) + " -> " + std::to_string(it->second->pitch);
            if (n.start != it->second->start) line += (line.empty() ? "" : ", ") + std::string("start ") + std::to_string(n.start) + " -> " + std::to_string(it->second->start);
            if (n.velocity != it->second->velocity) line += (line.empty() ? "" : ", ") + std::string("velocity ") + std::to_string(n.velocity) + " -> " + std::to_string(it->second->velocity);
            if (!line.empty()) out += (out.empty() ? "" : "; ") + ("note " + std::to_string(n.id) + ": " + line);
        }
    return out;
}

// Lock and scope checks shared by both entry points; `song` and `copy` differ (no_change handled by the caller).
RepairResult checkCopy(const Composition& song, const Composition& copy, const std::set<StableId>& scope, bool durationOnly) {
    std::vector<std::string> locks = orch::lockViolations(song, copy, {});
    if (!locks.empty()) {
        std::sort(locks.begin(), locks.end());
        locks.erase(std::unique(locks.begin(), locks.end()), locks.end());
        std::string keys;
        for (const auto& k : locks) keys += (keys.empty() ? "" : ", ") + k;
        RepairResult r = refuse(song, "repair.locked", "the repair would change locked material: " + describeLockViolations(song, locks),
                                "release " + keys + " or exclude note " + idList(scope) + " from the repair");
        r.violatedLocks = std::move(locks);
        return r;
    }
    if (const std::string d = outsideScope(song, copy, scope, durationOnly); !d.empty())
        return refuse(song, "repair.outside_scope", "the repair changes " + d + ", outside the finding's notes " + idList(scope),
                      "limit the change to note " + idList(scope) + (durationOnly ? " (duration only)" : ""));
    RepairResult r;
    r.status = "repaired";
    r.originalHash = songHash(song);
    r.repairedHash = songHash(copy);
    r.diff = diffText(song, copy, scope);
    r.message = "repaired copy built; the song itself is unchanged";
    r.repaired = copy;
    return r;
}

std::set<StableId> scopeOf(const analysis::Finding& f) { return {f.location.noteIds.begin(), f.location.noteIds.end()}; }

}  // namespace

std::string songHash(const Composition& c) { return sha256Hex(toJson(c).dump()); }

RepairResult requestRepair(const Composition& song, const analysis::Finding& finding) {
    const auto preview = previewOf(finding);
    if (!preview) return refuse(song, "repair.unavailable", "finding " + finding.code + " carries no repair preview");
    const std::set<StableId> scope = scopeOf(finding);
    const Note* target = nullptr;
    std::size_t trackIndex = 0, noteIndex = 0;
    if (scope.count(preview->noteId))
        for (std::size_t ti = 0; ti < song.tracks.size() && !target; ++ti)
            for (std::size_t ni = 0; ni < song.tracks[ti].notes.size(); ++ni)
                if (song.tracks[ti].notes[ni].id == preview->noteId) {
                    target = &song.tracks[ti].notes[ni];
                    trackIndex = ti;
                    noteIndex = ni;
                    break;
                }
    if (!target)
        return refuse(song, "repair.no_target", "note " + std::to_string(preview->noteId) + " is not among the finding's notes in the song");
    if (preview->endTick <= target->start)
        return refuse(song, "repair.unavailable", "the preview end " + std::to_string(preview->endTick) + " is not after the note start");
    Composition copy = song;  // built in memory only; the input is never touched
    copy.tracks[trackIndex].notes[noteIndex].duration = preview->endTick - target->start;
    if (copy.tracks[trackIndex].notes[noteIndex].duration == target->duration)
        return refuse(song, "repair.no_change", "note " + std::to_string(preview->noteId) + " already ends at " + std::to_string(preview->endTick));
    return checkCopy(song, copy, scope, true);
}

RepairResult requestRepair(const Composition& song, const analysis::Finding& finding, const RepairRequester& who) {
    if (!who.role.empty()) {  // MG-3493: only a known role whose contract proposes changes may repair (unknown = refused)
        const orch::RoleProfile* profile = orch::findRoleProfile(who.role);
        if (!profile || !profile->proposesChanges)
            return refuse(song, kRepairNotPermitted,
                          profile ? "the " + who.role + " role only comments, so it may not repair the song"
                                  : "role " + who.role + " is not a known role, so it may not repair the song");
    }
    return requestRepair(song, finding);
}

RepairResult checkRepairScope(const Composition& original, const Composition& proposed, const analysis::Finding& finding) {
    if (songHash(original) == songHash(proposed)) return refuse(original, "repair.no_change", "the proposed song equals the original");
    return checkCopy(original, proposed, scopeOf(finding), previewOf(finding).has_value());
}

Json toJson(const RepairResult& r) {
    JsonArray locks;
    for (const auto& k : r.violatedLocks) locks.emplace_back(k);
    return Json(JsonObject{{"status", Json(r.status)},
                           {"code", Json(r.code)},
                           {"violated_locks", Json(std::move(locks))},
                           {"scope_change", Json(r.scopeChange)},
                           {"message", Json(r.message)},
                           {"original_hash", Json(r.originalHash)},
                           {"repaired_hash", Json(r.repairedHash)},
                           {"diff", Json(r.diff)}});
}

FindingAudition planFindingAudition(const Composition& song, const analysis::Finding& finding) {
    FindingAudition a;
    a.location = analysis::locationText(finding.location);
    const auto refused = [&](std::string code, std::string message) {
        a.status = "refused";
        a.code = std::move(code);
        a.message = std::move(message);
        a.text = "Cannot audition " + finding.code + " at " + a.location + ": " + a.message + " (" + a.code + "). Nothing was loaded.";
        return a;
    };
    if (finding.location.endTick <= finding.location.startTick)
        return refused("finding.no_location", "the finding has no place in the song to play");
    RepairResult r = requestRepair(song, finding);
    if (r.status != "repaired" || !r.repaired) return refused(r.code.empty() ? std::string("repair.unavailable") : r.code, r.message);
    a.status = "planned";
    a.repaired = std::move(r.repaired);
    a.diff = r.diff;
    a.startBar = song.timeMap.tickToBar(finding.location.startTick).bar + 1;
    a.lastBar = std::max(a.startBar, song.timeMap.tickToBar(finding.location.endTick - 1).bar + 1);
    a.text = "Auditioning " + finding.code + " at " + a.location + ": bars " + std::to_string(a.startBar) +
             (a.lastBar > a.startBar ? "-" + std::to_string(a.lastBar) : std::string()) + ", A before repair, B after repair (" + a.diff + ").";
    return a;
}

}  // namespace mg::shell
