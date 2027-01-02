// MG-768 (R6-103): the autonomous album loop. See include/midigenesis/composer/autonomous_album.h and
// specs/768-mg-768-autonomous-album-production-loop/contracts/auto-album.md.
#include "midigenesis/composer/autonomous_album.h"

#include "midigenesis/workspace/album_store.h"

#include <algorithm>
#include <memory>
#include <utility>

#include "midigenesis/analysis/album_duplicates.h"
#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/analysis/album_relations.h"
#include "midigenesis/analysis/album_sequence.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/autonomy_faults.h"
#include "midigenesis/orchestration/autonomy_stop.h"
#include "midigenesis/orchestration/task_dag.h"

namespace mg::composer {

namespace {

Status optionsError(const std::string& m) { return Status::fail("orch.auto.album.options", m); }

// A bible motif as notes at `ppq` (the conversion of the album analysis commands: onsets from the resolved motif, each
// note lasting until the next onset, the last one a quarter).
Result<analysis::AlbumMotifInput> motifNotes(const album::Motif& m, int ppq) {
    auto shape = album::motifShape(m);
    if (!shape.ok()) return Result<analysis::AlbumMotifInput>(shape.error());
    analysis::AlbumMotifInput in;
    in.name = m.name;
    const auto toTick = [ppq](const Rational& whole) { return static_cast<Tick>(whole.num * 4 * ppq / whole.den); };
    for (std::size_t i = 0; i < shape->pitches.size(); ++i) {
        Note n;
        n.start = toTick(shape->onsets[i]);
        n.duration = i + 1 < shape->pitches.size() ? toTick(shape->onsets[i + 1]) - n.start : static_cast<Tick>(ppq);
        if (n.duration <= 0) n.duration = 1;
        n.pitch = shape->pitches[i];
        in.notes.push_back(n);
    }
    return in;
}

void putItem(Json& items, const std::string& id, bool ok) { items[id] = ok; }

// Pass/fail items of the album checks (sequencing is measured only, not an item).
Json checkItems(const Json& r) {
    Json items = Json::object();
    for (const char* part : {"palette", "signature"}) {
        const Json& p = r["constraints"][std::string_view(part)];
        if (p["tracks"].isArray())
            for (const auto& t : p["tracks"].asArray()) {
                const std::string o = t["outcome"].asString();
                if (o == "pass" || o == "fail") putItem(items, std::string(part) + ":" + t["track"].asString(), o == "pass");
            }
    }
    if (r["duplicates"]["pairs"].isArray())
        for (const auto& p : r["duplicates"]["pairs"].asArray())
            putItem(items, "duplicate:" + p["a"].asString() + ":" + p["b"].asString(), p["verdict"].asString() != "flagged");
    if (r["motif_map"]["motifs"].isArray())
        for (const auto& m : r["motif_map"]["motifs"].asArray())
            if (m["status"].asString() == "searched")
                putItem(items, "motif:" + m["name"].asString(), m["coverage"]["verdict"].asString() != "within_chance");
    const Json& rel = r["relations"];
    if (rel["pairs"].isArray())
        for (const auto& p : rel["pairs"].asArray()) {
            const std::string pair = p["tracks"].asArray().size() == 2
                                         ? p["tracks"].asArray()[0].asString() + ":" + p["tracks"].asArray()[1].asString()
                                         : std::string("?");
            for (const char* f : {"key", "tempo"}) {
                const std::string o = p[std::string_view(f)]["outcome"].asString();
                if (o == "pass" || o == "fail") putItem(items, std::string("relation.") + f + ":" + pair, o == "pass");
            }
        }
    if (rel["seams"].isArray())
        for (const auto& s : rel["seams"].asArray()) {
            if (!s["metrics"].isObject() || s["tracks"].asArray().size() != 2) continue;
            const std::string pair = s["tracks"].asArray()[0].asString() + ":" + s["tracks"].asArray()[1].asString();
            for (const auto& [id, m] : s["metrics"].asObject()) {
                const std::string o = m["outcome"].asString();
                if (o == "pass" || o == "fail") putItem(items, "seam." + id + ":" + pair, o == "pass");
            }
        }
    return items;
}

int satisfiedCount(const Json& items) {
    int n = 0;
    for (const auto& [k, v] : items.asObject())
        if (v.asBool(false)) ++n;
    return n;
}

// Album score: more checks satisfied is better; ties: fewer located faults.
bool betterScore(int satA, std::size_t faultsA, int satB, std::size_t faultsB) {
    if (satA != satB) return satA > satB;
    return faultsA < faultsB;
}

bool sameFault(const orch::TaxonomyFault& a, const orch::TaxonomyFault& b) {
    return a.code == b.code && a.rawCode == b.rawCode && a.where.toJson().dump() == b.where.toJson().dump();
}

// Seam metric bands are held-out guards: reported and re-checked, never a repair target.
bool repairable(const orch::TaxonomyFault& f) { return f.rawCode.rfind("album.seam.", 0) != 0; }

std::string trackLabel(const std::string& id, const std::string& title) { return "track " + id + (title.empty() ? "" : " \"" + title + "\""); }

// MG-4262: what a track ended with: the last song loop whose song the album keeps, or the loop that made none.
struct TrackEnd {
    bool song = false;
    std::string code;  // why the loop stopped
    std::vector<std::string> warnings;
    std::vector<gen::EngineSwap> engineSwaps;
};

TrackEnd trackEnd(const orch::LoopRun& loop, bool song) {
    TrackEnd e{song, loop.outcome, loop.songWarnings(), loop.engineSwaps};
    if (!loop.steps.empty() && !loop.steps.back().code.empty()) e.code = loop.steps.back().code;
    return e;
}

}  // namespace

Status checkTrackPlans(const AlbumRunOptions& o) {
    std::string bad;
    for (std::size_t i = 0; i < o.trackPlans.size() && i < o.album.tracks.size(); ++i) {
        const auto error = orch::checkPlanText(o.trackPlans[i], o.seed, o.guardPadBass);
        if (!error) continue;
        bad += (bad.empty() ? "" : "; ") + trackLabel(o.album.tracks[i].id, o.album.tracks[i].title) +
               (error->line > 0 ? " (line " + std::to_string(error->line) + ")" : "") + ": [" + error->code + "] " + error->message;
    }
    if (bad.empty()) return okStatus();
    return Status::fail("orch.auto.loop.plan", bad + (bad.back() == '.' ? "" : ".") + " Nothing was written.");
}

Status validateAlbumRunOptions(const AlbumRunOptions& o) {
    if (o.maxAlbumPasses < 1 || o.maxAlbumPasses > 10) return optionsError("album passes must be 1..10");
    if (o.albumPatience < 1) return optionsError("album patience must be at least 1");
    if (o.trackPlans.size() != o.album.tracks.size())
        return optionsError("one plan per album track is needed (" + std::to_string(o.album.tracks.size()) + " tracks, " +
                            std::to_string(o.trackPlans.size()) + " plans)");
    if (o.provider != "offline" && o.provider != "mock") return Status::fail("orch.auto.provider_refused", "the album loop runs offline or on the mock only");
    auto known = [&](const std::string& id) {
        return std::any_of(o.album.tracks.begin(), o.album.tracks.end(), [&](const album::Track& t) { return t.id == id; });
    };
    for (const auto& id : o.lockedTracks)
        if (!known(id)) return optionsError("locked track '" + id + "' is not an album track");
    for (const auto& [id, s] : o.mockScripts)
        if (!known(id)) return optionsError("mock script for unknown track '" + id + "'");
    if (!o.mockScripts.empty() && o.provider != "mock") return optionsError("mock scripts need --provider mock");
    if (auto bad = orch::validateStopRules(o.stop)) return optionsError("stop rules: " + *bad);
    const auto& b = o.budget;
    const std::int64_t n = std::max<std::int64_t>(1, static_cast<std::int64_t>(o.album.tracks.size()));
    if (b.costMicros != 0 || b.requests < 0 || b.requests > 10000 || b.seconds < n || b.seconds > 604800 || b.evaluations < n)
        return Status::fail("orch.auto.budget_cap",
                            "the album budget must keep cost_micros = 0, requests 0..10,000, seconds tracks..604,800 and evaluations >= "
                            "the track count (offline and mock runs spend nothing)");
    return okStatus();
}

Json AlbumRepair::toJson() const {
    Json j = Json::object();
    j["pass"] = pass;
    j["track"] = track;
    j["code"] = code;
    j["accepted"] = accepted;
    j["reason"] = reason;
    j["branch"] = branch;
    return j;
}

Json AlbumRepair::resultJson() const {
    Json j = toJson();
    if (!code.empty())
        if (const orch::FailureCode* f = orch::failureCode(code)) j["name"] = f->meaning;
    auto score = [](int satisfied, std::int64_t faults) {
        Json s = Json::object();
        s["satisfied"] = satisfied;
        s["faults"] = faults;
        return s;
    };
    j["score_before"] = score(before.satisfied, static_cast<std::int64_t>(before.faults));
    if (after) {
        j["score_after"] = score(after->satisfied, static_cast<std::int64_t>(after->faults));
        j["score_difference"] = score(after->satisfied - before.satisfied,
                                      static_cast<std::int64_t>(after->faults) - static_cast<std::int64_t>(before.faults));
        j["kept"] = std::string(accepted ? "after" : "before");
    }
    return j;
}

Json AlbumRun::resultJson() const {
    Json j = toJson();
    Json rp = Json::array();
    for (const auto& r : repairs) rp.push(r.resultJson());
    j["repairs"] = rp;
    return j;
}

std::vector<std::string> AlbumRun::notes() const {
    std::vector<std::string> out;
    for (const auto& m : missingTracks)
        out.push_back(trackLabel(m.track, m.title) + " has no song (" + m.code + "); the album is saved without it");
    for (const auto& t : trackWarnings)
        for (const auto& w : t.warnings) out.push_back("track " + t.track + ": " + w);
    return out;
}

Json AlbumRun::toJson() const {
    Json j = Json::object();
    j["schema"] = kAlbumRunSchema;
    j["outcome"] = outcome;
    j["passes"] = passes;
    Json tr = Json::array();
    for (int r : trackRuns) tr.push(r);
    j["track_runs"] = tr;
    Json tb = Json::array();
    for (const auto& b : trackBranches) tb.push(b);
    j["track_branches"] = tb;
    if (!missingTracks.empty()) {  // MG-4262
        Json list = Json::array();
        for (const auto& m : missingTracks) list.push(Json(JsonObject{{"track", Json(m.track)}, {"title", Json(m.title)}, {"code", Json(m.code)}}));
        j["missing_tracks"] = list;
    }
    if (!trackWarnings.empty()) {
        Json list = Json::array();
        for (const auto& t : trackWarnings) {
            Json e = Json::object();
            e["track"] = t.track;
            Json texts = Json::array();
            for (const auto& w : t.warnings) texts.push(Json(w));
            e["warnings"] = texts;
            gen::addEngineSwapList(e, t.engineSwaps);  // without the number: E31 and E32 record this answer
            list.push(e);
        }
        j["track_warnings"] = list;
    }
    j["budget_split"] = budgetSplit;
    j["checks"] = checks;
    Json h = Json::array();
    for (const auto& s : held) h.push(s);
    j["held"] = h;
    Json rp = Json::array();
    for (const auto& r : repairs) rp.push(r.toJson());
    j["repairs"] = rp;
    j["branch"] = branch;
    j["final_revision"] = finalRevision;
    j["run"] = run;  // MG-1137: the N of auto-album/run-N (`auto log --album-run N`)
    j["log_run"] = logRun;
    j["evaluations"] = evaluations;
    j["provider_requests"] = providerRequests;
    j["cost_micros"] = 0;
    if (duplicateGuard) j["guard"] = *duplicateGuard ? "on" : "off";  // chore C57: only when given
    if (album) {  // MG-1111: only when the run stored its album
        Json a = Json::object();
        a["revision"] = album->token;
        a["number"] = static_cast<std::int64_t>(album->number);
        if (!album->notes.empty()) {  // MG-4154: only then, so other runs keep their bytes
            Json n = Json::array();
            for (const auto& s : album->notes) n.push(s);
            a["notes"] = std::move(n);
        }
        j["album"] = a;
    }
    return j;
}

Result<AlbumRunOptions> albumRunOptionsFromBrief(const Json& brief) {
    auto bad = [](const std::string& m) { return Result<AlbumRunOptions>::fail("orch.auto.album.brief", m); };
    if (!brief.isObject() || brief["schema"].asString() != kAlbumBriefSchema)
        return bad(std::string("the album brief must be an object with schema ") + kAlbumBriefSchema);
    for (const auto& [k, v] : brief.asObject())
        if (k != "schema" && k != "album" && k != "plans" && k != "locked" && k != "description")
            return bad("unknown album brief field '" + k + "' (album, plans, locked, description)");
    auto al = album::albumFromJson(brief["album"]);
    if (!al.ok()) return bad("album: " + al.error().code + " " + al.error().message);
    AlbumRunOptions o;
    o.album = al.value();
    const Json& plans = brief["plans"];
    if (!plans.isObject()) return bad("plans must be an object {track id: MGL plan text}");
    for (const auto& [k, v] : plans.asObject()) {
        if (!v.isString() || v.asString().empty()) return bad("plan of track '" + k + "' must be a non-empty MGL text");
        if (std::none_of(o.album.tracks.begin(), o.album.tracks.end(), [&](const album::Track& t) { return t.id == k; }))
            return bad("plan for unknown track '" + k + "'");
    }
    for (const auto& t : o.album.tracks) {
        if (!plans[t.id].isString()) return bad("track '" + t.id + "' has no plan");
        o.trackPlans.push_back(plans[t.id].asString());
    }
    if (brief.contains("locked")) {
        if (!brief["locked"].isArray()) return bad("locked must be an array of track ids");
        for (const auto& l : brief["locked"].asArray()) o.lockedTracks.insert(l.asString());
    }
    return o;
}

Result<std::map<std::string, orch::MockScript>> albumScriptsFromJson(const Json& j) {
    using R = Result<std::map<std::string, orch::MockScript>>;
    if (!j.isObject() || j["schema"].asString() != kAlbumScriptsSchema || !j["tracks"].isObject())
        return R::fail("orch.auto.album.scripts", std::string("the scripts file must be {\"schema\": \"") + kAlbumScriptsSchema + "\", \"tracks\": {...}}");
    std::map<std::string, orch::MockScript> out;
    for (const auto& [id, s] : j["tracks"].asObject()) {
        auto m = orch::mockScriptFromJson(s);
        if (!m.ok()) return R::fail("orch.auto.album.scripts", "track '" + id + "': " + m.error().message);
        out.emplace(id, std::move(m).take());
    }
    return out;
}

Result<Json> albumCheckReport(const album::Album& a, const std::vector<const Composition*>& scores, std::uint64_t seed,
                              bool duplicateGuard) {
    Json r = Json::object();
    auto cons = album::checkAlbumConstraints(a, scores);
    if (!cons.ok()) return Result<Json>(cons.error());
    r["constraints"] = album::albumChecksToJson(cons.value());
    int ppq = 480;
    for (const auto* c : scores)
        if (c) {
            ppq = c->timeMap.ppq();
            break;
        }
    std::vector<analysis::AlbumSongInput> songs;
    std::vector<analysis::SongInput> relSongs;
    std::vector<analysis::SeqTrack> seq;
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        songs.push_back({a.tracks[i].id, scores[i]});
        relSongs.push_back({a.tracks[i].id, scores[i]});
        seq.push_back({a.tracks[i].id, scores[i], a.tracks[i].energy});
    }
    std::vector<analysis::AlbumMotifInput> motifs;
    for (const auto& m : a.bible.motifs) {
        auto in = motifNotes(m, ppq);
        if (!in.ok()) return Result<Json>(in.error());
        motifs.push_back(std::move(in).take());
    }
    if (duplicateGuard) {
        auto dup = analysis::albumDuplicates(songs, motifs, a.repriseMarks);  // MG-3338: a wanted reprise is not repaired
        if (!dup.ok()) return Result<Json>(dup.error());
        r["duplicates"] = analysis::albumDuplicatesJson(dup.value());
    } else {
        Json off = Json::object();  // chore C57: --guard off, the MG-746 guard is not run
        off["guard"] = "off";
        r["duplicates"] = off;
    }
    auto map = analysis::albumMotifMap(songs, motifs);
    if (!map.ok()) return Result<Json>(map.error());
    r["motif_map"] = analysis::albumMotifMapJson(map.value());
    const album::RelationPlan plan = a.relations ? *a.relations : album::defaultRelationPlan(a.tracks.size());
    const std::string source = a.relations ? "album" : "default";
    auto rel = analysis::relationsReport(plan, source, relSongs);
    if (!rel.ok()) return Result<Json>(rel.error());
    r["relations"] = analysis::relationsReportToJson(rel.value());
    analysis::SeqOptions so;
    so.seed = seed;
    so.planSource = source;
    auto sq = analysis::albumSequence(seq, plan, nullptr, so);
    if (!sq.ok()) return Result<Json>(sq.error());
    r["sequence"] = analysis::albumSequenceJson(sq.value());
    r["items"] = checkItems(r);
    // fewer than 2 tracks: no pair exists, so the album-level relations, seams and duplicates are not applicable
    if (a.tracks.size() < 2) {
        Json na = Json::array();
        for (const char* part : {"duplicates", "relations", "seams"}) na.push(Json(part));
        r["not_applicable"] = na;
    }
    return r;
}

AutonomousAlbum::AutonomousAlbum(ws::WorkspaceService& song, orch::SessionService& sessions, orch::AutonomousMode& autonomy,
                                 orch::AutonomyLoop& loop, orch::DecisionLog* log, orch::DecisionLog* trackLog)
    : song_(&song), sessions_(&sessions), autonomy_(&autonomy), loop_(&loop), log_(log), trackLog_(trackLog) {}

Result<int> AutonomousAlbum::nextRunNumber() {
    auto b = song_->branches();
    if (!b.ok()) return Result<int>(b.error());
    int last = 0;
    const std::string prefix = kAlbumBranchPrefix;
    for (const auto& r : b.value()) {
        if (r.name.rfind(prefix, 0) != 0) continue;
        const std::string tail = r.name.substr(prefix.size());
        std::size_t k = 0;
        while (k < tail.size() && k < 6 && tail[k] >= '0' && tail[k] <= '9') ++k;
        if (k > 0 && (k == tail.size() || tail[k] == '/')) last = std::max(last, std::stoi(tail.substr(0, k)));
    }
    return last + 1;
}

Result<AlbumRun> AutonomousAlbum::run(const AlbumRunOptions& o) {
    using R = Result<AlbumRun>;
    if (auto v = validateAlbumRunOptions(o); !v.ok()) return R(v.error());
    auto nr = nextRunNumber();
    if (!nr.ok()) return R(nr.error());
    const int runNo = nr.value();
    const std::string base = kAlbumBranchPrefix + std::to_string(runNo);
    const std::size_t n = o.album.tracks.size();

    auto openSession = [&](const std::string& branch, const std::string& brief, std::uint64_t seed,
                           const orch::AutonomyLimits& limits) -> Result<ws::SessionId> {
        auto b = song_->createBranch(branch, ws::BranchKind::Draft, "main", ws::Actor::user());
        if (!b.ok()) return Result<ws::SessionId>(b.error());
        orch::DurableSessionConfig cfg;
        cfg.mode = ws::SessionMode::Autonomous;
        cfg.branch = branch;
        cfg.brief = brief;
        cfg.seed = seed;
        auto dag = orch::planSongDag({{"song", 1, 1}});
        if (!dag.ok()) return Result<ws::SessionId>(dag.error());
        auto created = sessions_->create(cfg, dag.value(), orch::TaskActor::user());
        if (!created.ok()) return Result<ws::SessionId>(created.error());
        const ws::SessionId id = created.value().record.id;
        auto started = autonomy_->start(id, limits, orch::AcceptancePolicy::StageValid, orch::TaskActor::user(), brief);
        if (!started.ok()) return Result<ws::SessionId>(started.error());
        return id;
    };

    AlbumRun run;
    run.run = runNo;  // MG-1137
    run.branch = base;
    run.duplicateGuard = o.duplicateGuard;
    const orch::AutonomyLimits albumLimits{o.budget.requests, o.budget.seconds, 0};
    auto albumSession = openSession(base, "studio auto album run " + std::to_string(runNo), o.seed, albumLimits);
    if (!albumSession.ok()) return R(albumSession.error());
    const ws::SessionId session = albumSession.value();
    if (log_) {
        auto b = log_->beginRun(session);
        if (!b.ok()) return R(b.error());
        run.logRun = b.value();
    }
    int seq = 0;
    auto record = [&](const std::string& kind, int iteration, Json evaluation, std::string reason = {}, std::string code = {},
                      std::string revisionOut = {}) -> Status {
        if (!log_) return okStatus();
        orch::LoopStep s;
        s.index = seq++;
        s.iteration = iteration;
        s.kind = kind;
        s.evaluation = std::move(evaluation);
        s.reason = std::move(reason);
        s.code = std::move(code);
        s.revisionOut = std::move(revisionOut);
        s.seed = o.seed;
        Json budget = Json::object();
        budget["evaluations"] = run.evaluations;
        budget["provider_requests"] = run.providerRequests;
        budget["cost_micros"] = 0;
        return log_->append(session, run.logRun, s, o.provider, budget);
    };

    // ---- 1. budget split ----
    struct Share {
        std::int64_t evaluations = 0, requests = 0, seconds = 0;
    };
    std::vector<Share> shares(n);
    Json split = Json::array();
    for (std::size_t i = 0; i < n; ++i) {
        const auto part = [&](std::int64_t total) {
            const std::int64_t each = total / static_cast<std::int64_t>(n);
            return i + 1 == n ? total - each * static_cast<std::int64_t>(n - 1) : each;
        };
        shares[i] = {part(o.budget.evaluations), part(o.budget.requests), part(o.budget.seconds)};
        Json s = Json::object();
        s["track"] = o.album.tracks[i].id;
        s["evaluations"] = shares[i].evaluations;
        s["requests"] = shares[i].requests;
        s["seconds"] = shares[i].seconds;
        s["cost_micros"] = 0;
        split.push(s);
    }
    run.budgetSplit = split;
    {
        Json ev = Json::object();
        ev["split"] = split;
        ev["tracks"] = static_cast<std::int64_t>(n);
        ev["album_budget"] = Json(JsonObject{{"evaluations", Json(o.budget.evaluations)}, {"requests", Json(o.budget.requests)},
                                             {"seconds", Json(o.budget.seconds)}, {"cost_micros", Json(0)}});
        if (o.duplicateGuard) ev["guard"] = *o.duplicateGuard ? "on" : "off";  // chore C57: only when given
        if (auto a = record("album_budget", 0, ev); !a.ok()) return R(a.error());
    }
    Json checks = Json::array();
    // MG-1111: the brief's album with each track naming the branch it ended on (track_branches, album order), committed
    // as the next album revision on top of the current head (append-only), as the person running the command.
    auto saveAlbum = [&]() -> Result<AlbumStored> {
        auto branches = song_->branches();
        if (!branches.ok()) return Result<AlbumStored>(branches.error());
        album::Album next = o.album;
        std::vector<std::string> notes;
        for (std::size_t i = 0; i < next.tracks.size() && i < run.trackBranches.size(); ++i) {
            if (run.trackBranches[i].empty()) {  // MG-4262: no song was made, so the album names none, not even the brief's older one
                next.tracks[i].branch.reset();
                next.tracks[i].song.reset();  // MG-4154: nor the values read from it
                continue;
            }
            std::optional<std::string> id;
            for (const auto& b : branches.value())
                if (b.name == run.trackBranches[i]) id = b.id.str();
            if (!id) return Result<AlbumStored>::fail("orch.auto.album.branch", "track branch " + run.trackBranches[i] + " not found");
            next.tracks[i].branch = *id;
            // MG-4154 (reading b): key, tempo and energy stay the plan; the song's own values and version are kept beside
            // them, as `studio album add-track` keeps them.
            auto snap = song_->snapshot(*id);
            if (!snap.ok()) return Result<AlbumStored>(snap.error());
            const auto& env = snap.value().envelope;
            auto values = album::songValuesOf(env.score, env.plan ? &*env.plan : nullptr, snap.value().revision.id.str());
            // Research reading 2: values the album cannot hold are not stored (never rounded or replaced); the run says so.
            if (values) {
                if (const std::string why = album::albumCannotHold(*values); !why.empty()) {
                    notes.push_back("track " + next.tracks[i].id + ": " + why + ", so its song values were not stored; album lists read them from the song");
                    values.reset();
                }
            }
            next.tracks[i].song = values;
        }
        ws::AlbumService albums(*song_);
        auto head = albums.head();
        if (!head.ok()) return Result<AlbumStored>(head.error());
        const std::string headToken = head.value() ? head.value()->token() : std::string();
        auto rev = albums.commit(next, headToken, "studio auto album run " + std::to_string(runNo), ws::Actor::user());
        if (!rev.ok()) return Result<AlbumStored>(rev.error());
        return AlbumStored{rev.value().token(), rev.value().number, std::move(notes)};
    };
    std::vector<TrackEnd> ends(n);  // MG-4262
    auto finish = [&](const std::string& reason) -> R {
        for (std::size_t i = 0; i < n; ++i) {
            const album::Track& t = o.album.tracks[i];
            if (!ends[i].song) {
                run.missingTracks.push_back({t.id, t.title, ends[i].code});
                run.trackBranches[i].clear();
            } else if (!ends[i].warnings.empty()) {
                run.trackWarnings.push_back({t.id, ends[i].warnings, ends[i].engineSwaps});
            }
        }
        const std::string outcome = reason == "satisfied" && !run.missingTracks.empty() ? std::string("tracks_missing") : reason;
        run.outcome = outcome;
        run.checks = checks;
        std::string all;
        for (const auto& b : run.trackBranches) {
            auto snap = song_->snapshot(b);
            all += (snap.ok() ? snap.value().revision.envelopeHash : std::string("-")) + "\n";
        }
        run.finalRevision = n == 0 ? std::string() : sha256Hex(all);
        if (n > 0) {
            auto saved = saveAlbum();
            if (!saved.ok()) return R(saved.error());
            run.album = saved.value();
        }
        Json ev = run.toJson();
        ev.mutObject().erase("checks");
        // MG-1111: the record keeps the album number only; the revision token hashes the workspace's branch ids, which
        // differ between workspaces, so the decision log stays byte-identical across reruns (as before MG-1111)
        if (ev.contains("album")) ev["album"].mutObject().erase("revision");
        if (auto a = record("album_stop", run.passes, ev, outcome, {}, run.finalRevision); !a.ok()) return R(a.error());
        return run;
    };
    if (n == 0) return finish("no_tracks");
    // album seconds: the album session's clock (AutonomousMode usage), so a stop never reads the wall clock
    auto albumSeconds = [&]() -> std::int64_t {
        auto u = autonomy_->usage(session);
        return u.ok() ? u.value().elapsedSeconds : 0;
    };

    // ---- 2. pass 0: the song loop per track ----
    std::vector<std::optional<Composition>> scores(n);
    std::vector<bool> produced(n, false);
    auto trackLoop = [&](std::size_t i, const std::string& branch, std::uint64_t seed, int pass, const Share& share,
                         orch::LoopRun& out) -> Status {
        const orch::AutonomyLimits limits{share.requests, std::max<std::int64_t>(1, share.seconds), 0};
        auto sid = openSession(branch, "album run " + std::to_string(runNo) + " track " + o.album.tracks[i].id, seed, limits);
        if (!sid.ok()) return Status(sid.error());
        orch::LoopOptions lo;
        std::unique_ptr<ai::ScriptedModelProvider> mock;
        const auto script = o.mockScripts.find(o.album.tracks[i].id);
        if (pass > 0 && script != o.mockScripts.end()) {
            mock = script->second.provider();
            lo = script->second.options(mock.get());
        } else {
            lo.planText = o.trackPlans[i];
        }
        lo.seed = seed;
        lo.guardPadBass = o.guardPadBass;
        lo.keyRecheck = o.keyRecheck;  // MG-4237
        orch::StopRules sr = o.stop;
        sr.evaluationBudget = static_cast<int>(std::max<std::int64_t>(1, share.evaluations));
        orch::RuleStopPolicy policy(sr);
        lo.stop = &policy;
        lo.maxIterations = sr.maxIterations;
        orch::TaxonomyLocator locator;
        lo.locator = &locator;
        lo.log = trackLog_;
        auto r = loop_->run(sid.value(), lo);
        if (!r.ok()) return Status(r.error());
        out = std::move(r).take();
        for (const auto& st : out.steps)  // MG-4237: never serialised
            if (!st.hint.empty()) run.keyHints.push_back(o.album.tracks[i].id + ", pass " + std::to_string(pass) + ", iteration " +
                                       std::to_string(st.iteration) + ": " + st.hint);
        return okStatus();
    };
    auto scoreOf = [&](const std::string& branch, const orch::LoopRun& lr) -> std::optional<Composition> {
        if (lr.staged.empty()) return std::nullopt;
        auto snap = song_->snapshot(branch);
        if (!snap.ok()) return std::nullopt;
        return snap.value().envelope.score;
    };
    for (std::size_t i = 0; i < n; ++i) {
        const std::string branch = base + "/" + o.album.tracks[i].id;
        orch::LoopRun lr;
        if (auto s = trackLoop(i, branch, o.seed, 0, shares[i], lr); !s.ok()) return R(s.error());
        run.evaluations += lr.evaluations;
        run.providerRequests += lr.providerRequests;
        run.trackRuns.push_back(lr.logRun);
        run.trackBranches.push_back(branch);
        scores[i] = scoreOf(branch, lr);
        ends[i] = trackEnd(lr, scores[i].has_value());
        Json ev = Json::object();
        ev["track"] = o.album.tracks[i].id;
        ev["branch"] = branch;
        ev["outcome"] = lr.outcome;
        ev["evaluations"] = lr.evaluations;
        ev["provider_requests"] = lr.providerRequests;
        ev["produced"] = scores[i].has_value();
        if (auto a = record("album_track", 0, ev, lr.outcome, {}, lr.finalRevision); !a.ok()) return R(a.error());
    }

    // ---- 3. album check ----
    auto ptrs = [&](const std::vector<std::optional<Composition>>& sc) {
        std::vector<const Composition*> v;
        for (const auto& c : sc) v.push_back(c ? &*c : nullptr);
        return v;
    };
    struct CheckState {
        Json report;
        std::vector<orch::TaxonomyFault> faults;
        int satisfied = 0;
    };
    auto check = [&](const std::vector<std::optional<Composition>>& sc) -> Result<CheckState> {
        auto rep = albumCheckReport(o.album, ptrs(sc), o.seed, o.duplicateGuard.value_or(true));
        if (!rep.ok()) return Result<CheckState>(rep.error());
        CheckState st;
        st.report = rep.value();
        st.faults = orch::classifyAlbum(st.report);
        st.satisfied = satisfiedCount(st.report["items"]);
        return st;
    };
    auto checkRecord = [&](int round, const CheckState& st) -> Status {
        Json ev = Json::object();
        ev["round"] = round;
        ev["items"] = st.report["items"];
        ev["satisfied"] = st.satisfied;
        Json fj = Json::array();
        for (const auto& f : st.faults) fj.push(f.toJson());
        ev["faults"] = fj;
        // MG-3062: the place of the album's own order among all orders (null with fewer than two measured songs)
        ev["sequence_percentile"] = st.report["sequence"]["current"]["percentile"];
        Json c = Json::object();
        c["round"] = round;
        c["items"] = st.report["items"];
        c["satisfied"] = st.satisfied;
        c["faults"] = fj;
        if (st.report["not_applicable"].isArray()) {
            ev["not_applicable"] = st.report["not_applicable"];
            c["not_applicable"] = st.report["not_applicable"];
        }
        checks.push(c);
        return record("album_check", round, ev);
    };
    auto first = check(scores);
    if (!first.ok()) return R(first.error());
    CheckState current = first.value();
    if (auto a = checkRecord(0, current); !a.ok()) return R(a.error());
    std::set<std::string> held;
    for (const auto& [id, ok] : current.report["items"].asObject())
        if (ok.asBool(false)) held.insert(id);
    run.held.assign(held.begin(), held.end());

    // ---- 4. passes ----
    int sinceImprovement = 0;
    for (int pass = 1;; ++pass) {
        // stop rules in order
        if (current.faults.empty()) return finish("satisfied");
        if (run.evaluations >= o.budget.evaluations) return finish("budget_evaluations");
        if (!o.mockScripts.empty() && run.providerRequests >= o.budget.requests) return finish("budget_requests");
        if (albumSeconds() >= o.budget.seconds) return finish("budget_seconds");
        if (sinceImprovement >= o.albumPatience) return finish("patience");
        if (pass > o.maxAlbumPasses) return finish("max_album_passes");
        {
            auto v = sessions_->load(session);
            if (!v.ok()) return R(v.error());
            if (v.value().record.status != ws::SessionStatus::Active) return finish("cancelled");
        }
        run.passes = pass;
        // locate
        const orch::TaxonomyFault* target = nullptr;
        for (const auto& f : current.faults)
            if (repairable(f)) {
                target = &f;
                break;
            }
        AlbumRepair rep;
        rep.pass = pass;
        rep.before = {current.satisfied, current.faults.size()};
        std::optional<std::size_t> idx;
        auto indexOf = [&](const std::string& id) -> std::optional<std::size_t> {
            for (std::size_t i = 0; i < n; ++i)
                if (o.album.tracks[i].id == id) return i;
            return std::nullopt;
        };
        if (target) {
            rep.code = target->code;
            if (target->where.kind == "album_seam") {
                if (!o.lockedTracks.count(target->where.seamB)) idx = indexOf(target->where.seamB);
                else if (!o.lockedTracks.count(target->where.seamA)) idx = indexOf(target->where.seamA);
                rep.track = idx ? o.album.tracks[*idx].id : target->where.seamB;
            } else {
                rep.track = target->where.track;
                if (!o.lockedTracks.count(target->where.track)) idx = indexOf(target->where.track);
            }
            Json lev = Json::object();
            lev["pass"] = pass;
            lev["fault"] = target->toJson();
            lev["track"] = rep.track;
            if (auto a = record("album_locate", pass, lev, {}, target->code); !a.ok()) return R(a.error());
        }
        if (!target || !idx) {
            // nothing repairable (only seam metric guards) or the target is locked
            rep.reason = "lock";
            if (!target) rep.reason = "not_better";
            run.repairs.push_back(rep);
            if (auto a = record("album_repair", pass, rep.toJson(), rep.reason, rep.code); !a.ok()) return R(a.error());
            ++sinceImprovement;
            continue;
        }
        // repair only the located track on a new branch; every other track keeps its branch and content
        const std::size_t i = *idx;
        rep.branch = base + "/" + o.album.tracks[i].id + "/p" + std::to_string(pass);
        const std::uint64_t seed = o.seed + 1000ULL * static_cast<std::uint64_t>(pass) + static_cast<std::uint64_t>(i);
        // the split governs pass 0; a repair may use what is left of the album budget
        Share share = shares[i];
        share.evaluations = o.budget.evaluations - run.evaluations;
        share.requests = std::max<std::int64_t>(0, o.budget.requests - run.providerRequests);
        share.seconds = std::max<std::int64_t>(1, o.budget.seconds - albumSeconds());
        orch::LoopRun lr;
        if (auto s = trackLoop(i, rep.branch, seed, pass, share, lr); !s.ok()) return R(s.error());
        run.evaluations += lr.evaluations;
        run.providerRequests += lr.providerRequests;
        auto candidate = scores;
        candidate[i] = scoreOf(rep.branch, lr);
        auto after = check(candidate);
        if (!after.ok()) return R(after.error());
        bool broken = false;
        for (const auto& h : held)
            if (!after.value().report["items"][h].asBool(false)) broken = true;
        const bool cleared = std::none_of(after.value().faults.begin(), after.value().faults.end(),
                                          [&](const orch::TaxonomyFault& f) { return sameFault(f, *target); });
        const bool improved = betterScore(after.value().satisfied, after.value().faults.size(), current.satisfied, current.faults.size());
        if (!candidate[i]) rep.reason = "not_better";
        else if (broken) rep.reason = "held_broken";
        else if (cleared || improved) rep.reason = "accepted";
        else rep.reason = "not_better";
        rep.accepted = rep.reason == "accepted";
        if (candidate[i]) rep.after = AlbumRepair::Score{after.value().satisfied, after.value().faults.size()};
        Json rev = rep.toJson();
        rev["outcome"] = lr.outcome;
        rev["seed"] = static_cast<std::int64_t>(seed);
        rev["satisfied_before"] = current.satisfied;
        rev["satisfied_after"] = after.value().satisfied;
        rev["located_cleared"] = cleared;
        if (auto a = record("album_repair", pass, rev, rep.reason, rep.code, lr.finalRevision); !a.ok()) return R(a.error());
        run.repairs.push_back(rep);
        if (rep.accepted) {
            scores = std::move(candidate);
            run.trackBranches[i] = rep.branch;
            ends[i] = trackEnd(lr, true);
            sinceImprovement = improved ? 0 : sinceImprovement + 1;
            current = after.value();
            if (auto a = checkRecord(pass, current); !a.ok()) return R(a.error());
        } else {
            ++sinceImprovement;
        }
    }
}

}  // namespace mg::composer
