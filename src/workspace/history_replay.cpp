// MG-2609: see include/midigenesis/workspace/history_replay.h.
#include "midigenesis/workspace/history_replay.h"

#include <algorithm>
#include <map>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/revision_graph.h"

namespace mg::ws {

namespace {

std::string firstProblem(const mgl::Replay& r) {
    for (const auto& d : r.diagnostics)
        if (d.severity == mgl::Severity::Error) return "[" + d.code + "] " + d.message;
    return "the plan gives no music";
}

void replayOne(const Snapshot& snap, ReplayedVersion& v) {
    const auto music = midi::writeSmf(midi::compositionToSmf(snap.envelope.score, midi::SmfExportVersion::V3));
    v.musicSha256 = sha256Hex(music);
    const PlanView plan = planViewOf(snap.envelope);
    if (plan.state != PlanState::Attached || plan.planText.empty()) {
        v.state = "not_replayable";
        v.reason = plan.state == PlanState::Detached ? "edited" : snap.revision.parents.empty() ? "initial" : "no_plan";
        return;
    }
    const mgl::StoredCompile how = mgl::storedCompile(snap.envelope.score.metadata);
    const mgl::Replay r = mgl::replayPlan(plan.planText, how.seed.value_or(1), how.engineMode, gen::EngineFamily::Declared, how.followChords,
                                          how.drumFeelPercent, how.songTheme, how.soundRules);
    if (!r.ok()) {
        v.state = "failed";
        v.reason = firstProblem(r);
        return;
    }
    v.replaySha256 = r.smfSha256;
    v.state = r.smfSha256 == v.musicSha256 ? "reproduced" : "differs";
    if (v.state == "differs") v.difference = mgl::firstEventDifference(music, r.smf);
}

Json sideJson(const std::optional<mgl::EventDifference::Side>& s) {
    if (!s) return Json();
    Json j = Json::object();
    j["tick"] = Json(static_cast<std::int64_t>(s->tick));
    j["event"] = s->text;
    return j;
}

Json namesJson(const std::vector<std::string>& names) {
    Json a = Json::array();
    for (const std::string& n : names) a.push(Json(n));
    return a;
}

}  // namespace

std::optional<std::string> recordedModel(const RevisionMetadata& m) {
    if (m.planOrigin) return m.planOrigin->model;
    if (m.provider) return m.provider->model;
    return std::nullopt;
}

std::optional<std::string> servedModel(WorkspaceService& service, const Snapshot& shown) {
    if (!shown.revision.planHash) return std::nullopt;
    auto graph = service.graph();
    if (!graph.ok()) return std::nullopt;
    const RevisionRecord* saver = &shown.revision;
    while (!saver->parents.empty()) {
        const RevisionRecord* parent = graph->node(saver->parents.front());
        if (!parent || parent->planHash != shown.revision.planHash) break;
        saver = parent;
    }
    auto meta = service.revisionMetadata(saver->id.str());
    return meta.ok() ? recordedModel(meta.value()) : std::nullopt;
}

Result<HistoryReplay> replayHistory(WorkspaceService& service, std::string_view branch, std::size_t limit) {
    auto head = service.snapshot(branch);
    if (!head.ok()) return head.error();
    auto graph = service.graph();
    if (!graph.ok()) return graph.error();
    std::vector<std::string> ids;
    for (const RevisionRecord* r = &head->revision; r; r = r->parents.empty() ? nullptr : graph->node(r->parents.front())) {
        ids.push_back(r->id.str());
        if (!r->parents.empty() && !graph->node(r->parents.front()))
            return Result<HistoryReplay>::fail("ws.service.revision", "the version before " + r->id.str() + " cannot be read");
    }
    if (ids.size() > limit)
        return Result<HistoryReplay>::fail("studio.replay.limit", "the history has " + std::to_string(ids.size()) + " versions; at most " +
                                                                      std::to_string(limit) + " are replayed in one call");
    std::reverse(ids.begin(), ids.end());
    HistoryReplay out;
    out.branch = head->branch.name;
    out.head = head->revision.id.str();
    for (const std::string& id : ids) {
        auto snap = service.snapshotAt(id);
        if (!snap.ok()) return snap.error();
        auto meta = service.revisionMetadata(id);
        if (!meta.ok()) return meta.error();
        ReplayedVersion v;
        v.revision = id;
        v.sequence = meta->sequence;
        v.operation = meta->operation;
        v.author = meta->author;
        v.authorType = meta->authorType == ActorKind::Agent ? "agent" : meta->authorType == ActorKind::System ? "system" : "user";
        v.model = recordedModel(meta.value());
        const auto known = std::find(out.builds.begin(), out.builds.end(), meta->build);
        v.build = static_cast<std::size_t>(known - out.builds.begin());
        if (known == out.builds.end()) out.builds.push_back(meta->build);
        replayOne(snap.value(), v);
        if (v.state != "not_replayable") out.replayedAny = true;
        if (!out.first && (v.state == "differs" || v.state == "failed")) out.first = out.versions.size();
        out.versions.push_back(std::move(v));
    }
    return out;
}

Json historyReplayJson(const HistoryReplay& h, const Toolchain& running) {
    Json j = Json::object();
    j["schema"] = "mg.studio.song_replay/1";
    j["outcome"] = std::string(h.first ? "differs" : h.replayedAny ? "reproduced" : "nothing_to_replay");
    j["branch"] = h.branch;
    j["head"] = h.head;
    std::map<std::string, std::int64_t> counts{{"reproduced", 0}, {"differs", 0}, {"failed", 0}, {"not_replayable", 0}};
    Json versions = Json::array();
    for (const ReplayedVersion& v : h.versions) {
        ++counts[v.state];
        Json o = Json::object();
        o["revision"] = v.revision;
        o["sequence"] = Json(v.sequence);
        o["operation"] = v.operation;
        o["author"] = v.author;
        o["author_type"] = v.authorType;
        o["model"] = v.model ? Json(*v.model) : Json();
        o["build"] = Json(static_cast<std::uint64_t>(v.build));
        o["state"] = v.state;
        if (!v.reason.empty()) o["reason"] = v.reason;
        o["music_sha256"] = v.musicSha256;
        o["replay_sha256"] = v.replaySha256 ? Json(*v.replaySha256) : Json();
        versions.push(o);
    }
    j["versions"] = versions;
    Json c = Json::object();
    for (const auto& [state, n] : counts) c[state] = Json(n);
    j["counts"] = c;
    Json builds = Json::array();
    bool dirty = false;
    for (const Toolchain& t : h.builds) {
        Json b = Json::object();
        b["toolchain"] = t.toJson();
        b["missing"] = namesJson(t.missing());
        b["differs_from_running"] = namesJson(t.differsFrom(running));
        builds.push(b);
        dirty = dirty || t.sourceCommit.ends_with("-dirty");
    }
    j["builds"] = builds;
    j["running"] = toolchainReport(running);
    Json first;
    if (h.first) {
        const ReplayedVersion& v = h.versions[*h.first];
        first = Json::object();
        first["revision"] = v.revision;
        first["sequence"] = Json(v.sequence);
        first["state"] = v.state;
        if (v.difference) {
            first["track"] = Json(static_cast<std::int64_t>(v.difference->track));
            first["track_name"] = v.difference->trackName;
            first["event"] = Json(static_cast<std::uint64_t>(v.difference->event));
            first["kept"] = sideJson(v.difference->recorded);
            first["replayed"] = sideJson(v.difference->replayed);
        }
    }
    j["first_difference"] = first;
    std::vector<std::string> open{
        "whether songs outside this history replay",
        "whether this song gives the same music on another machine: only the running build was used",
        "whether two songs or two results are alike or better: nothing is compared but a version with its own replay"};
    if (dirty) open.push_back("the source of a build whose commit ends in -dirty: it had changes that the commit does not hold");
    j["not_established"] = namesJson(open);
    return j;
}

}  // namespace mg::ws
