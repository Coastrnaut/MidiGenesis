// Variant jobs (MG-457). See include/midigenesis/orchestration/variant_jobs.h and
// specs/457-mg-457-candidate-generation-ui/contracts/variant-jobs.md.
#include "midigenesis/orchestration/variant_jobs.h"
#include "midigenesis/orchestration/proposal_detail.h"

#include <algorithm>
#include <chrono>
#include <map>
#include <set>

#include "midigenesis/core/engine_record.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/guided_mode.h"
#include "midigenesis/orchestration/parallel_roles.h"
#include "midigenesis/orchestration/refused_answer.h"
#include "midigenesis/orchestration/task_assignment.h"

namespace mg::orch {

namespace {

Error fail(const std::string& code, std::string message) { return Error{code, std::move(message)}; }

inline constexpr std::size_t kMaxEventsScanned = 200000;

bool validEngineLabel(std::string_view e) {
    if (e.empty() || e.size() > 32) return false;
    for (char c : e) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '.' || c == ':' || c == '-';
        if (!ok) return false;
    }
    return true;
}

const Track* trackByName(const Composition& c, std::string_view name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

Json specToJson(const VariantJobSpec& s, const std::string& actor) {
    Json j = Json::object();
    j["schema"] = kVariantJobSchema;
    j["task"] = s.task.str();
    j["count"] = s.count;
    j["baseSeed"] = static_cast<std::int64_t>(s.baseSeed);
    Json seeds = Json::array();
    for (int i = 0; i < s.count; ++i) seeds.push(static_cast<std::int64_t>(s.baseSeed + static_cast<std::uint64_t>(i)));
    j["seeds"] = seeds;
    Json tracks = Json::array();
    for (const auto& t : s.tracks) tracks.push(t);
    j["tracks"] = tracks;
    j["engine"] = s.engine;
    j["providerProfile"] = s.providerProfile;
    j["model"] = s.model;
    j["mock"] = s.mock;
    j["tokensPerVariant"] = s.tokensPerVariant;
    Json l = Json::object();
    l["maxRequests"] = s.limits.maxRequests;
    l["maxTokens"] = s.limits.maxTokens;
    l["maxSeconds"] = s.limits.maxSeconds;
    j["limits"] = l;
    if (s.steering.any()) j["steering"] = edit::steeringToJson(s.steering);
    j["actor"] = actor;
    return j;
}

Result<VariantJobSpec> specFromJson(const Json& j) {
    if (!j.isObject() || j["schema"].asString() != kVariantJobSchema) return fail("orch.variant.record", "not a variant job record");
    VariantJobSpec s;
    auto task = ws::TaskId::parse(j["task"].asString());
    if (!task.ok()) return fail("orch.variant.record", "job record names no valid task");
    s.task = task.value();
    s.count = static_cast<int>(j["count"].asInt(-1));
    s.baseSeed = static_cast<std::uint64_t>(j["baseSeed"].asInt(-1));
    if (!j["tracks"].isArray()) return fail("orch.variant.record", "job record has no track list");
    for (const auto& t : j["tracks"].asArray()) s.tracks.push_back(t.asString());
    s.engine = j["engine"].asString();
    s.providerProfile = j["providerProfile"].asString();
    s.model = j["model"].asString();
    s.mock = j["mock"].asBool();
    s.tokensPerVariant = j["tokensPerVariant"].asInt(-1);
    s.limits.maxRequests = j["limits"]["maxRequests"].asInt(-1);
    s.limits.maxTokens = j["limits"]["maxTokens"].asInt(-1);
    s.limits.maxSeconds = j["limits"]["maxSeconds"].asInt(-1);
    if (j["steering"].isObject()) {
        auto steering = edit::steeringFromJson(j["steering"]);
        if (!steering.ok()) return fail("orch.variant.record", steering.error().message);
        s.steering = steering.value();
    }
    if (auto v = validateVariantSpec(s); !v.ok()) return fail("orch.variant.record", "stored job record is invalid: " + v.error().message);
    return s;
}

Json resultToJson(const ws::EventId& job, const VariantResult& r) {
    Json j = Json::object();
    j["schema"] = kVariantResultSchema;
    j["job"] = job.str();
    j["index"] = r.index;
    j["seed"] = static_cast<std::int64_t>(r.seed);
    j["outcome"] = std::string(variantOutcomeName(r.outcome));
    if (!r.candidate.empty()) j["candidate"] = r.candidate;
    j["created"] = r.created;
    if (r.sameAs) j["sameAs"] = *r.sameAs;
    if (!r.code.empty()) j["code"] = r.code;
    if (!r.message.empty()) j["message"] = r.message;  // MG-3472
    j["requests"] = r.requests;
    j["tokens"] = r.tokens ? Json(*r.tokens) : Json(nullptr);
    j["countedTokens"] = r.countedTokens;
    j["elapsedMs"] = r.elapsedMs;
    // MG-1072: written only when set, so records without them stay byte-identical.
    if (r.distinctKey) j["distinct"] = *r.distinctKey;
    if (r.distinctAs) j["distinctAs"] = *r.distinctAs;
    return j;
}

std::optional<VariantOutcome> outcomeFromName(std::string_view n) {
    if (n == "stored") return VariantOutcome::Stored;
    if (n == "refused") return VariantOutcome::Refused;
    if (n == "failed") return VariantOutcome::Failed;
    if (n == "not_run") return VariantOutcome::NotRun;
    return std::nullopt;
}

Result<VariantResult> resultFromJson(const Json& j) {
    VariantResult r;
    r.index = static_cast<int>(j["index"].asInt(-1));
    r.seed = static_cast<std::uint64_t>(j["seed"].asInt(0));
    auto o = outcomeFromName(j["outcome"].asString());
    if (!o) return fail("orch.variant.record", "variant result with an unknown outcome");
    r.outcome = *o;
    r.candidate = j["candidate"].asString();
    r.created = j["created"].asBool();
    if (j.contains("sameAs")) r.sameAs = static_cast<int>(j["sameAs"].asInt());
    r.code = j["code"].asString();
    r.message = j["message"].asString();
    r.requests = j["requests"].asInt();
    if (j["tokens"].isInt()) r.tokens = j["tokens"].asInt();
    r.countedTokens = j["countedTokens"].asInt();
    r.elapsedMs = j["elapsedMs"].asInt();
    if (j.contains("distinct")) r.distinctKey = j["distinct"].asString();
    if (j.contains("distinctAs")) r.distinctAs = static_cast<int>(j["distinctAs"].asInt());
    if (r.outcome == VariantOutcome::Stored && r.candidate.empty()) return fail("orch.variant.record", "stored variant without candidate");
    return r;
}

// Builds the view of job `id` from the task's events (oldest first).
Result<VariantJobView> buildView(const ws::EventId& id, const std::vector<ws::EventRecord>& events) {
    VariantJobView v;
    bool found = false;
    for (const auto& e : events) {
        if (e.kind != kVariantJobEvent || e.id != id) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok()) return fail("orch.variant.record", "unreadable job record");
        auto spec = specFromJson(j.value());
        if (!spec.ok()) return spec.error();
        v.id = id;
        v.spec = spec.value();
        v.actor = j.value()["actor"].asString();
        v.at = e.createdAt;
        found = true;
    }
    if (!found) return fail("orch.variant.unknown_job", "no variant job " + id.str());
    v.rows.resize(static_cast<std::size_t>(v.spec.count));
    for (int i = 0; i < v.spec.count; ++i) {
        v.rows[static_cast<std::size_t>(i)].index = i;
        v.rows[static_cast<std::size_t>(i)].seed = v.spec.baseSeed + static_cast<std::uint64_t>(i);
    }
    bool started = false;
    const std::string idText = id.str();
    for (const auto& e : events) {
        if (e.kind != kVariantStartEvent && e.kind != kVariantResultEvent) continue;
        auto j = Json::parse(e.payload);
        if (!j.ok() || j.value()["job"].asString() != idText) continue;
        const auto index = j.value()["index"].asInt(-1);
        if (index < 0 || index >= v.spec.count) return fail("orch.variant.record", "variant record outside the job");
        auto& row = v.rows[static_cast<std::size_t>(index)];
        if (e.kind == kVariantStartEvent) {
            started = true;
            if (!row.result) row.state = VariantRowState::Interrupted;
            continue;
        }
        if (row.result) return fail("orch.variant.record", "two results for one variant");
        auto r = resultFromJson(j.value());
        if (!r.ok()) return r.error();
        if (r.value().index != index) return fail("orch.variant.record", "variant result index mismatch");
        row.result = r.value();
        switch (r.value().outcome) {
            case VariantOutcome::Stored: row.state = VariantRowState::Stored; break;
            case VariantOutcome::Refused: row.state = VariantRowState::Refused; break;
            case VariantOutcome::Failed: row.state = VariantRowState::Failed; break;
            case VariantOutcome::NotRun: row.state = VariantRowState::NotRun; break;
        }
    }
    bool missing = false, stopped = false;
    for (const auto& row : v.rows) {
        if (!row.result) {
            missing = true;
            continue;
        }
        v.usage.requests += row.result->requests;
        v.usage.countedTokens += row.result->countedTokens;
        v.usage.elapsedMs += row.result->elapsedMs;
        if (!row.result->tokens && row.result->outcome != VariantOutcome::NotRun) ++v.usage.unknownTokenVariants;
        if (row.result->outcome == VariantOutcome::NotRun) {
            stopped = true;
            if (v.stopCode.empty()) v.stopCode = row.result->code;
        }
    }
    if (missing)
        v.state = started ? VariantJobState::Interrupted : VariantJobState::Requested;
    else
        v.state = stopped ? VariantJobState::Stopped : VariantJobState::Complete;
    return v;
}

std::string limitWord(std::string_view code) {
    if (code == "limit.requests") return "request limit";
    if (code == "limit.tokens") return "token limit";
    if (code == "limit.time") return "time limit";
    if (code == "cancelled") return "cancelled";
    return std::string(code);
}

// The session view of a task; the read snapshot is closed before returning (no reader stays open across writes).
Result<SessionView> sessionOfTask(ws::WorkspaceService& song, SessionService& sessions, const ws::TaskId& task) {
    ws::SessionId session;
    {
        auto reader = song.store().read();
        if (!reader.ok()) return reader.error();
        auto row = reader.value()->task(task);
        if (!row.ok()) return row.error();
        if (!row.value()) return fail("orch.session.not_found", "no task " + task.str());
        session = row.value()->session;
    }
    return sessions.load(session);
}

// MG-1072: the distinctness key of a stored candidate version under the work scope (StableId); nullopt when unknown.
std::optional<std::string> keyOfCandidate(ws::WorkspaceService& song, const std::string& recordHash, const IngestScope& scope) {
    auto loaded = loadCandidate(song, recordHash);
    if (!loaded.ok()) return std::nullopt;
    return distinctKey(loaded.value().envelope.score, scope, TrackKeying::StableId);
}

// MG-1072: derives a missing key of stored rows for the view only (never writes).
void deriveKeys(ws::WorkspaceService& song, SessionService& sessions, VariantJobView& v) {
    std::optional<IngestScope> scope;
    for (auto& row : v.rows) {
        if (row.state != VariantRowState::Stored || !row.result || row.result->distinctKey) continue;
        if (!scope) {
            auto view = sessionOfTask(song, sessions, v.spec.task);
            if (!view.ok()) return;
            const auto* t = view.value().task(v.spec.task);
            if (!t) return;
            scope = ingestScopeOf(t->assignment);
        }
        row.result->distinctKey = keyOfCandidate(song, row.result->candidate, *scope);
    }
}

}  // namespace

std::string_view variantOutcomeName(VariantOutcome o) {
    switch (o) {
        case VariantOutcome::Stored: return "stored";
        case VariantOutcome::Refused: return "refused";
        case VariantOutcome::Failed: return "failed";
        case VariantOutcome::NotRun: return "not_run";
    }
    return "failed";
}

std::string_view variantRowStateName(VariantRowState s) {
    switch (s) {
        case VariantRowState::NotRunYet: return "not_run_yet";
        case VariantRowState::Interrupted: return "interrupted";
        case VariantRowState::Stored: return "stored";
        case VariantRowState::Refused: return "refused";
        case VariantRowState::Failed: return "failed";
        case VariantRowState::NotRun: return "not_run";
    }
    return "not_run_yet";
}

std::string_view variantJobStateName(VariantJobState s) {
    switch (s) {
        case VariantJobState::Requested: return "requested";
        case VariantJobState::Interrupted: return "interrupted";
        case VariantJobState::Complete: return "complete";
        case VariantJobState::Stopped: return "stopped";
    }
    return "requested";
}

std::size_t variantChoices(const Composition& song, const std::vector<std::string>& tracks) {
    std::set<std::string> groups;
    std::size_t single = 0;
    for (const auto& name : tracks) {
        const Track* t = trackByName(song, name);
        if (t && !t->group.empty()) groups.insert(t->group);
        else ++single;
    }
    return single + groups.size();
}

Status validateVariantSpec(const VariantJobSpec& s) {
    if (s.count < 1 || s.count > kMaxVariants) return fail("orch.variant.count", "the number of variants must be 1 to 8");
    if (s.baseSeed > kMaxVariantSeed - static_cast<std::uint64_t>(s.count - 1))
        return fail("orch.variant.seed", "the seed must be 0 to 2^53-1 for every variant (base + index)");
    if (s.tracks.empty() || s.tracks.size() > kMaxGroupedVariantTracks) return fail("orch.variant.tracks", "choose 1 to 8 tracks or groups of tracks");
    std::set<std::string> seen;
    for (const auto& t : s.tracks) {
        if (t.empty() || t.size() > kMaxTrackNameBytes) return fail("orch.variant.tracks", "track names are 1 to 64 bytes");
        if (!seen.insert(t).second) return fail("orch.variant.tracks", "track '" + t + "' is listed twice");
    }
    if (!validEngineLabel(s.engine)) return fail("orch.variant.engine", "the engine label is 1 to 32 characters a-z 0-9 _ . : -");
    if (s.model.size() > 128) return fail("orch.variant.engine", "the model label is limited to 128 bytes");
    if (!isValidProviderProfileId(s.providerProfile)) return fail("orch.variant.profile", "not a provider profile id");
    if (!s.providerBacked() && s.providerProfile != kOfflineProfile)
        return fail("orch.variant.profile", "the native engine runs offline (profile 'offline')");
    if (s.providerBacked() && s.providerProfile == kOfflineProfile)
        return fail("orch.variant.profile", "a provider engine needs a provider profile");
    if (s.limits.maxRequests < 0 || s.limits.maxRequests > kMaxVariantRequests) return fail("orch.variant.limits", "request limit 0..10000");
    if (s.limits.maxTokens < 0 || s.limits.maxTokens > kMaxVariantTokens) return fail("orch.variant.limits", "token limit 0..10^12");
    if (s.limits.maxSeconds < 0 || s.limits.maxSeconds > kMaxVariantSeconds) return fail("orch.variant.limits", "time limit 0..604800 seconds");
    if (s.tokensPerVariant < 0 || s.tokensPerVariant > kMaxTokensPerVariant)
        return fail("orch.variant.limits", "tokens per variant 0..10^9");
    return okStatus();
}

int VariantJobView::stored() const {
    int n = 0;
    for (const auto& r : rows)
        if (r.state == VariantRowState::Stored) ++n;
    return n;
}

std::vector<DistinctGroup> VariantJobView::distinctGroups() const {
    std::vector<DistinctGroup> out;
    for (const auto& r : rows) {
        if (r.state != VariantRowState::Stored || !r.result || !r.result->distinctKey) continue;
        auto it = std::find_if(out.begin(), out.end(), [&](const DistinctGroup& g) { return g.key == *r.result->distinctKey; });
        if (it == out.end()) out.push_back(DistinctGroup{*r.result->distinctKey, {r.index}});
        else it->members.push_back(r.index);
    }
    return out;
}

int VariantJobView::distinctCount() const { return static_cast<int>(distinctGroups().size()); }

int VariantJobView::unknownKeys() const {
    int n = 0;
    for (const auto& r : rows)
        if (r.state == VariantRowState::Stored && r.result && !r.result->distinctKey) ++n;
    return n;
}

int VariantJobView::remaining() const {
    int n = 0;
    for (const auto& r : rows)
        if (!r.result) ++n;
    return n;
}

std::string variantLimitsText(const VariantJobSpec& s) {
    std::string t = std::to_string(s.count) + (s.count == 1 ? " variant" : " variants") + ", seeds " + std::to_string(s.baseSeed) + ".." +
                    std::to_string(s.baseSeed + static_cast<std::uint64_t>(s.count - 1)) + ". ";
    if (!s.providerBacked()) {
        t += "Engine: offline native engine; no provider request is made, so request and token limits do not apply. ";
    } else {
        t += "Engine: " + s.engine + (s.mock ? " (mock)" : "") + ". Requests: at most " + std::to_string(s.limits.maxRequests) + ". ";
        t += "Tokens: " + (s.limits.maxTokens == 0 ? std::string("no limit") : "at most " + std::to_string(s.limits.maxTokens)) +
             " (unknown usage counts as " + std::to_string(s.tokensPerVariant) + " per variant). ";
    }
    t += "Time: " + (s.limits.maxSeconds == 0 ? std::string("no limit") : "at most " + std::to_string(s.limits.maxSeconds) + " s") + ".";
    return t;
}

std::string variantLimitsText(const VariantJobView& v) {
    const auto& s = v.spec;
    std::string t = std::to_string(v.stored()) + " of " + std::to_string(s.count) + " variants stored; ";
    t += std::to_string(v.remaining()) + " without result. ";
    if (!s.providerBacked()) {
        t += "Engine: offline native engine; no provider request is made. ";
    } else {
        t += "Requests " + std::to_string(v.usage.requests) + " of " + std::to_string(s.limits.maxRequests) + ". ";
        t += "Tokens counted " + std::to_string(v.usage.countedTokens) +
             (s.limits.maxTokens == 0 ? std::string(" (no limit)") : " of " + std::to_string(s.limits.maxTokens));
        if (v.usage.unknownTokenVariants > 0)
            t += "; usage unknown for " + std::to_string(v.usage.unknownTokenVariants) + " variant(s), counted at the reservation";
        t += ". ";
    }
    const std::int64_t seconds = (v.usage.elapsedMs + 999) / 1000;
    t += "Time " + std::to_string(seconds) + " s" + (s.limits.maxSeconds == 0 ? std::string(" (no limit)") : " of " + std::to_string(s.limits.maxSeconds) + " s") + ".";
    if (!v.stopCode.empty()) t += " Stopped: " + limitWord(v.stopCode) + ".";
    return t;
}

VariantGenerator nativeVariantGenerator() { return nativeVariantGenerator(NativeVariantOptions{}); }

VariantGenerator nativeVariantGenerator(const NativeVariantOptions& options) {
    return [options](const VariantWork& w) -> Result<VariantProduct> {
        Composition copy = w.base.envelope.score;
        edit::RegenSpec spec;
        for (const auto& name : w.tracks) {
            const Track* t = trackByName(copy, name);
            if (!t) return fail("orch.variant.tracks", "track '" + name + "' is not in the base version");
            spec.tracks.push_back(t->id);
        }
        if (w.scope.wholeSong) {
            spec.startBar = 0;
            spec.endBar = std::max(1, copy.totalBars());
        } else {
            spec.startBar = w.scope.fromBar - 1;
            spec.endBar = w.scope.toBar;
        }
        spec.seed = w.seed;
        spec.contextAware = options.contextAware;  // MG-1062 context mode (default: the basic arm)
        spec.motif = options.motif;
        spec.registerLow = options.registerLow;
        spec.registerHigh = options.registerHigh;
        spec.contextSection = options.contextSection;  // MG-3852
        spec.listen = options.listen;        // MG-3560
        spec.songMotif = options.songMotif;
        spec.steering = w.steering;  // MG-2582
        spec.guardPadBass = options.guardPadBass;  // MG-1544
        auto rep = edit::regenerateRegion(copy, spec);
        if (!rep.ok()) return rep.error();
        if (options.report) *options.report = rep.value();
        const NotePatch patch = patchBetween(w.base.envelope.score, copy);
        VariantProduct p;
        for (StableId id : spec.tracks)
            if (const auto record = copy.metadata.find(engineRecordKey(id)); record != copy.metadata.end()) p.engineRecords.insert(*record);
        for (const char* key : {gen::kPadBassGuardMetadata, gen::kPadBassRiffMetadata})  // MG-1544: stored only when it was asked for
            if (const auto set = copy.metadata.find(key); options.guardPadBass && set != copy.metadata.end()) p.engineRecords.insert(*set);
        std::string arm = options.contextAware ? " (native selective regeneration, context arm)." : " (native selective regeneration).";
        for (const auto& repair : rep.value().padBassRepairs) arm += " " + gen::padBassRepairText(repair) + ".";
        if (options.contextSection)  // MG-3852: the chosen section and the window read on its side (absent: unchanged)
            arm += " Context section " + std::to_string(rep.value().contextSection) + " read, ticks " + std::to_string(rep.value().contextWindowBegin) + "-" +
                   std::to_string(rep.value().contextWindowEnd) + ".";
        p.roleResult = roleResultDocument("Offline variant with seed " + std::to_string(w.seed) + arm, {}, patch);
        p.requests = 0;
        p.tokens = 0;
        return p;
    };
}

VariantJobService::VariantJobService(ws::WorkspaceService& song, SessionService& sessions, ws::IdGenerator& ids, Clock clock)
    : song_(&song), sessions_(&sessions), ids_(&ids), clock_(std::move(clock)) {}

ws::UtcTime VariantJobService::now() const { return clock_ ? clock_() : ws::utcNow(); }

Status VariantJobService::append(const ws::TaskId& task, const char* kind, const Json& payload) {
    auto tx = song_->store().write();
    if (!tx.ok()) return tx.error();
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kind, task.str(), payload.dump(), now()}); !s.ok()) return s;
    return tx.value()->commit();
}

Status VariantJobService::checkAllowed(const ws::TaskId& task) {
    if (song_->readOnly()) return fail("ws.service.read_only", "the project is open read-only; variants cannot be generated");
    auto view = sessionOfTask(*song_, *sessions_, task);
    if (!view.ok()) return view.error();
    const auto& rec = view.value().record;
    if (rec.status == ws::SessionStatus::Paused) return fail("orch.session.paused", "the session is paused; resume it first");
    if (rec.status == ws::SessionStatus::Interrupted)
        return fail("orch.session.interrupted", "the session was interrupted; resume it first");
    if (rec.status == ws::SessionStatus::Cancelled || rec.status == ws::SessionStatus::Completed)
        return fail("orch.session.closed", "the session is closed");
    const auto* t = view.value().task(task);
    if (!t) return fail("orch.session.not_found", "no task " + task.str());
    if (isFinalTaskState(t->state))
        return fail("orch.variant.task_final", "the task is " + std::string(taskStateName(t->state)) + "; it takes no new variants");
    return okStatus();
}

Result<VariantJobView> VariantJobService::request(const VariantJobSpec& spec, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.variant.not_permitted", "only the person requests variants");
    if (auto s = validateVariantSpec(spec); !s.ok()) return s.error();
    if (auto s = checkAllowed(spec.task); !s.ok()) return s.error();
    auto view = sessionOfTask(*song_, *sessions_, spec.task);
    if (!view.ok()) return view.error();
    const auto* t = view.value().task(spec.task);
    auto base = song_->snapshotAt(t->assignment.baseRevision.str());
    if (!base.ok()) return base.error();
    if (variantChoices(base.value().envelope.score, spec.tracks) > kMaxVariantTracks)
        return fail("orch.variant.tracks", "choose 1 to 8 tracks or groups of tracks; put tracks that belong together into one group");
    const auto& scopeTracks = t->assignment.scope.tracks;
    for (const auto& name : spec.tracks) {
        const Track* tr = trackByName(base.value().envelope.score, name);
        if (!tr) return fail("orch.variant.tracks", "track '" + name + "' does not exist in the task's base version");
        if (tr->locked) return fail("orch.variant.tracks", "track '" + name + "' is locked");
        if (!scopeTracks.empty() && std::find(scopeTracks.begin(), scopeTracks.end(), name) == scopeTracks.end())
            return fail("orch.variant.tracks", "track '" + name + "' is outside the task scope");
    }
    auto eid = ids_->next<ws::IdKind::Event>();
    if (!eid.ok()) return eid.error();
    {
        auto tx = song_->store().write();
        if (!tx.ok()) return tx.error();
        if (auto s = tx.value()->appendEvent(ws::EventRecord{eid.value(), kVariantJobEvent, spec.task.str(), specToJson(spec, actor.label()).dump(), now()});
            !s.ok())
            return s.error();
        if (auto s = tx.value()->commit(); !s.ok()) return s.error();
    }
    return load(eid.value());
}

Result<ws::TaskId> VariantJobService::taskOfJob(const ws::EventId& job) {
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto evs = reader.value()->events(kMaxEventsScanned);
    if (!evs.ok()) return evs.error();
    for (const auto& e : evs.value()) {
        if (e.id != job) continue;
        if (e.kind != kVariantJobEvent || !e.subject) return fail("orch.variant.unknown_job", job.str() + " is not a variant job");
        auto t = ws::TaskId::parse(*e.subject);
        if (!t.ok()) return fail("orch.variant.record", "job record with an invalid subject");
        return t.value();
    }
    return fail("orch.variant.unknown_job", "no variant job " + job.str());
}

Result<VariantJobView> VariantJobService::load(const ws::EventId& job, Status* whole) {
    auto task = taskOfJob(job);
    if (!task.ok()) return task.error();
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto evs = reader.value()->eventsFor(task.value().str());
    if (!evs.ok()) return evs.error();
    if (whole) *whole = reader.value()->whole();
    auto v = buildView(job, evs.value());
    reader.value().reset();  // no reader stays open while candidates are loaded
    if (!v.ok()) return v.error();
    deriveKeys(*song_, *sessions_, v.value());
    return v;
}

Result<std::vector<VariantJobView>> VariantJobService::list(const ws::TaskId& task) {
    auto reader = song_->store().read();
    if (!reader.ok()) return reader.error();
    auto evs = reader.value()->eventsFor(task.str());
    if (!evs.ok()) return evs.error();
    std::vector<VariantJobView> out;
    for (const auto& e : evs.value()) {
        if (e.kind != kVariantJobEvent) continue;
        auto v = buildView(e.id, evs.value());
        if (!v.ok()) return v.error();
        out.push_back(std::move(v).take());
    }
    reader.value().reset();
    for (auto& v : out) deriveKeys(*song_, *sessions_, v);
    return out;
}

Status VariantJobService::writeNotRun(const VariantJobView& job, const std::string& code) {
    for (const auto& row : job.rows) {
        if (row.result) continue;
        // An interrupted provider variant keeps its state for the person's decision (it may have been charged).
        if (row.state == VariantRowState::Interrupted && job.spec.providerBacked()) continue;
        VariantResult r;
        r.index = row.index;
        r.seed = row.seed;
        r.outcome = VariantOutcome::NotRun;
        r.code = code;
        r.tokens = 0;
        if (auto s = append(job.spec.task, kVariantResultEvent, resultToJson(job.id, r)); !s.ok()) return s;
    }
    return okStatus();
}

Status VariantJobService::cancelRemaining(const ws::EventId& job, const TaskActor& actor) {
    if (actor.kind != TaskActorKind::User) return fail("orch.variant.not_permitted", "only the person cancels variants");
    if (song_->readOnly()) return fail("ws.service.read_only", "the project is open read-only");
    auto v = load(job);
    if (!v.ok()) return v.error();
    return writeNotRun(v.value(), "cancelled");
}

Result<std::optional<VariantWork>> VariantJobService::next(const ws::EventId& job, const TaskActor& actor, const VariantRunOptions& options) {
    using R = Result<std::optional<VariantWork>>;
    if (actor.kind != TaskActorKind::User) return fail("orch.variant.not_permitted", "only the person runs variants");
    Status whole = okStatus();
    auto v = load(job, &whole);
    if (!v.ok()) return v.error();
    const auto& view = v.value();
    if (auto s = checkAllowed(view.spec.task); !s.ok()) return s.error();
    if (!whole.ok() && view.spec.providerBacked()) return whole.error();  // MG-5313: a variant that was sent may stand there
    const VariantRow* pick = nullptr;
    for (const auto& row : view.rows) {
        if (row.result) continue;
        if (row.state == VariantRowState::Interrupted && view.spec.providerBacked() && !options.acknowledgeCharged) continue;
        pick = &row;
        break;
    }
    if (!pick) return R(std::optional<VariantWork>{});
    const auto& spec = view.spec;
    std::string stop;
    if (options.cancelled && options.cancelled())
        stop = "cancelled";
    else if (spec.limits.maxSeconds > 0 && view.usage.elapsedMs >= spec.limits.maxSeconds * 1000)
        stop = "limit.time";
    else if (spec.providerBacked() && view.usage.requests >= spec.limits.maxRequests)
        stop = "limit.requests";
    else if (spec.limits.maxTokens > 0 && view.usage.countedTokens + spec.tokensPerVariant > spec.limits.maxTokens)
        stop = "limit.tokens";
    if (!stop.empty()) {
        if (auto s = writeNotRun(view, stop); !s.ok()) return s.error();
        return R(std::optional<VariantWork>{});
    }
    auto session = sessionOfTask(*song_, *sessions_, spec.task);
    if (!session.ok()) return session.error();
    const auto* t = session.value().task(spec.task);
    if (!t) return fail("orch.session.not_found", "no task " + spec.task.str());
    auto base = song_->snapshotAt(t->assignment.baseRevision.str());
    if (!base.ok()) return base.error();
    Json start = Json::object();
    start["schema"] = kVariantStartSchema;
    start["job"] = job.str();
    start["index"] = pick->index;
    start["seed"] = static_cast<std::int64_t>(pick->seed);
    if (auto s = append(spec.task, kVariantStartEvent, start); !s.ok()) return s.error();
    VariantWork w;
    w.job = job;
    w.index = pick->index;
    w.seed = pick->seed;
    w.rerun = pick->state == VariantRowState::Interrupted;
    w.base = std::move(base).take();
    w.scope = ingestScopeOf(t->assignment);
    w.tracks = spec.tracks;
    w.role = t->assignment.role;
    w.steering = spec.steering;
    w.remainingRequests = spec.providerBacked() ? spec.limits.maxRequests - view.usage.requests : 0;
    w.remainingTokens = spec.limits.maxTokens > 0 ? spec.limits.maxTokens - view.usage.countedTokens : -1;
    w.person = options.person;
    return R(std::optional<VariantWork>(std::move(w)));
}

// MG-4378: the notes of a model's answer that the song refused, and why, as an action keeps them (MG-4131).
Status VariantJobService::keepRefusedVariant(const VariantWork& work, const VariantJobSpec& spec, const VariantProduct& product, const Error& why) {
    RefusedAnswer kept = describeRefusedAnswer(work.base.envelope.score, product.roleResult, {IngestIssue{why.code, "", why.message}});
    kept.of = work.job.str();
    kept.task = spec.task;
    kept.title = "Vary";
    for (std::size_t i = 0; i < work.tracks.size(); ++i) kept.title += (i ? ", " : ": ") + work.tracks[i];
    if (!work.scope.wholeSong) kept.title += ", bars " + std::to_string(work.scope.fromBar) + "-" + std::to_string(work.scope.toBar);
    kept.model = product.servedModel.empty() ? spec.model : product.servedModel;
    kept.mock = spec.mock;
    return keepRefusedAnswer(*song_, *ids_, kept, now());
}

Result<VariantResult> VariantJobService::finish(const VariantWork& work, const Result<VariantProduct>& product, std::int64_t elapsedMs) {
    auto v = load(work.job);
    if (!v.ok()) return v.error();
    const auto& view = v.value();
    const auto& spec = view.spec;
    if (work.index < 0 || work.index >= spec.count) return fail("orch.variant.record", "variant index outside the job");
    if (view.rows[static_cast<std::size_t>(work.index)].result) return fail("orch.variant.record", "the variant already has a result");
    VariantResult r;
    r.index = work.index;
    r.seed = work.seed;
    r.elapsedMs = std::max<std::int64_t>(0, elapsedMs);
    if (!product.ok()) {
        r.outcome = VariantOutcome::Failed;
        r.code = product.error().code;
        if (!spec.providerBacked()) r.message = product.error().message;  // MG-3472: it names the locked track
        // A failed provider variant may still have sent its request: counted conservatively.
        r.requests = spec.providerBacked() ? 1 : 0;
        if (!spec.providerBacked()) r.tokens = 0;
    } else {
        const auto& p = product.value();
        r.requests = p.requests;
        r.tokens = p.tokens;
        auto ir = ingestRoleResultJson(work.base.envelope.score, work.scope, p.roleResult);
        if (ir.candidate)
            for (const auto& [key, value] : p.engineRecords) ir.candidate->metadata[key] = value;  // MG-2232
        if (ir.outcome == IngestOutcome::Quarantined) {
            r.outcome = VariantOutcome::Refused;
            r.code = ir.issues.empty() ? "ingest.refused" : ir.issues.front().code;
            auto patch = notePatchFromJson(p.roleResult["patch"]);
            r.message = refusalText(refusalReasons(work.base.envelope.score, patch.ok() ? &patch.value() : nullptr, ir.issues));  // MG-4131
        } else if (ir.outcome == IngestOutcome::Summarized || ir.patch.empty()) {
            r.outcome = VariantOutcome::Refused;
            r.code = "ingest.no_change";
            r.message = refusalText(refusalReasons(work.base.envelope.score, nullptr, {}));  // MG-4131: in words
        } else {
            CandidateStoreOptions opts;
            opts.requireTaskRow = true;
            if (work.person) opts.step = ws::PersonsStep{*work.person, work.job.str()};  // MG-4378
            auto stored = storeIngestedCandidate(*song_, *ids_, spec.task, withServedModel({work.role, spec.providerProfile, spec.model, spec.mock}, p.servedModel),
                                                 work.base, ir, now(), opts);
            if (!stored.ok()) {
                if (isStoringTrouble(stored.error())) return stored.error();
                // MG-4378: the song refused it. That is an outcome: a row without a result would be asked for again.
                r.outcome = VariantOutcome::Refused;
                r.code = stored.error().code;
                r.message = stored.error().message;
                if (spec.providerBacked())
                    if (auto s = keepRefusedVariant(work, spec, p, stored.error()); !s.ok()) return s.error();
            } else {
                // MG-455 links in the provider result path: the stated summary and the audit row of the request.
                auto trace = traceStoredResult(*song_, *ids_, stored.value(), ir, spec.providerBacked() ? RationaleSource::Result : RationaleSource::NativeEngine,
                                               p.auditSeq, now());
                if (!trace.ok()) return trace.error();
                r.outcome = VariantOutcome::Stored;
                r.candidate = stored.value().recordHash;
                r.created = stored.value().created;
                for (const auto& row : view.rows) {
                    if (row.index >= work.index || !row.result) continue;
                    if (row.result->outcome == VariantOutcome::Stored && row.result->candidate == r.candidate) {
                        r.sameAs = row.index;
                        break;
                    }
                }
                // MG-1072: the distinctness key of the stored version (work scope, stable ids) and the earliest earlier
                // stored index with the same key; a key that cannot be computed leaves both unset.
                r.distinctKey = keyOfCandidate(*song_, r.candidate, work.scope);
                if (r.distinctKey) {
                    for (const auto& row : view.rows) {
                        if (row.index >= work.index || !row.result || row.result->outcome != VariantOutcome::Stored) continue;
                        if (row.result->distinctKey == r.distinctKey) {
                            r.distinctAs = row.index;
                            break;
                        }
                    }
                }
            }
        }
    }
    r.countedTokens = r.tokens ? *r.tokens : spec.tokensPerVariant;
    if (auto s = append(spec.task, kVariantResultEvent, resultToJson(work.job, r)); !s.ok()) return s.error();
    return r;
}

Result<VariantJobView> VariantJobService::run(const ws::EventId& job, const VariantGenerator& generator, const TaskActor& actor,
                                              const VariantRunOptions& options) {
    if (!generator) return fail("orch.variant.engine", "no generator");
    for (int guard = 0; guard <= kMaxVariants; ++guard) {
        auto w = next(job, actor, options);
        if (!w.ok()) return w.error();
        if (!w.value()) break;
        const auto t0 = std::chrono::steady_clock::now();
        Result<VariantProduct> product = generator(*w.value());
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
        auto r = finish(*w.value(), product, static_cast<std::int64_t>(ms));
        if (!r.ok()) return r.error();
    }
    return load(job);
}

Result<RejectAllResult> VariantJobService::rejectAll(const ws::TaskId& task, const std::optional<ws::EventId>& job, const std::string& rationale,
                                                    const ws::Actor& caller) {
    // Read-only and actor refusals come first, before anything is read.
    if (auto s = rejectCandidatesAtomically(*song_, *ids_, {}, rationale, caller, now()); !s.ok()) return s.error();
    auto stored = listCandidates(*song_, task);
    if (!stored.ok()) return stored.error();
    std::vector<std::string> order;
    if (job) {
        auto v = load(*job);
        if (!v.ok()) return v.error();
        if (v.value().spec.task != task) return fail("orch.variant.unknown_job", job->str() + " is not a variant job of task " + task.str());
        for (const auto& row : v.value().rows)
            if (row.state == VariantRowState::Stored && row.result && std::find(order.begin(), order.end(), row.result->candidate) == order.end())
                order.push_back(row.result->candidate);
    } else {
        for (const auto& c : stored.value())
            if (std::find(order.begin(), order.end(), c.recordHash) == order.end()) order.push_back(c.recordHash);
    }
    // Newest patch decision per candidate of the task's session.
    std::map<std::string, DecisionChoice> decided;
    {
        auto session = sessionOfTask(*song_, *sessions_, task);
        if (!session.ok()) return session.error();
        auto rd = song_->store().read();
        if (!rd.ok()) return rd.error();
        auto ds = sessionDecisions(*rd.value(), session.value().record.id);
        if (!ds.ok()) return ds.error();
        for (const auto& d : ds.value())
            if (d.subject == DecisionSubject::Patch && !d.candidate.empty()) decided[d.candidate] = d.choice;
    }
    RejectAllResult out;
    std::vector<RejectionTarget> targets;
    for (const auto& hash : order) {
        auto rec = std::find_if(stored.value().begin(), stored.value().end(), [&](const StoredCandidate& c) { return c.recordHash == hash; });
        if (rec == stored.value().end()) return fail("cand.record", "candidate " + hash + " is not stored for task " + task.str());
        if (auto d = decided.find(hash); d != decided.end()) {
            out.skipped.push_back(RejectAllSkip{hash, d->second == DecisionChoice::Approve ? "approved" : d->second == DecisionChoice::Revise ? "revise" : "rejected"});
            continue;
        }
        auto disp = candidateDisposition(*song_, rec->record.candidateRevision);
        if (!disp.ok()) return disp.error();
        if (disp.value().rejected) {
            out.skipped.push_back(RejectAllSkip{hash, "already_rejected"});
            continue;
        }
        targets.push_back(RejectionTarget{rec->record.candidateRevision, rec->record.candidateHash, hash});
        out.rejected.push_back(hash);
    }
    if (targets.empty()) return out;
    if (auto s = rejectCandidatesAtomically(*song_, *ids_, targets, rationale, caller, now()); !s.ok()) return s.error();
    return out;
}

Result<std::vector<NearPair>> VariantJobService::binding(const ws::EventId& job) {
    auto v = load(job);
    if (!v.ok()) return v.error();
    BindingInput in;
    in.scope.tracks = v.value().spec.tracks;
    std::optional<std::string> baseRevision;
    for (const auto& row : v.value().rows) {
        if (row.state != VariantRowState::Stored || !row.result || row.result->candidate.empty()) continue;
        auto loaded = loadCandidate(*song_, row.result->candidate);
        if (!loaded.ok()) return loaded.error();
        const std::string rev = loaded.value().record.baseRevision.str();
        if (!baseRevision) {
            auto base = song_->snapshotAt(rev);
            if (!base.ok()) return base.error();
            baseRevision = rev;
            in.base = base.value().envelope.score;
            in.plan = base.value().envelope.plan;
            in.constraints = base.value().envelope.constraints;
        } else if (rev != *baseRevision) {
            continue;  // another base: never compared
        }
        in.variants.emplace_back(row.index, loaded.value().envelope.score);
        in.candidates.emplace_back(row.index, row.result->candidate);
    }
    if (!baseRevision) return std::vector<NearPair>{};
    auto view = sessionOfTask(*song_, *sessions_, v.value().spec.task);
    if (!view.ok()) return view.error();
    const auto* t = view.value().task(v.value().spec.task);
    if (!t) return fail("orch.variant.unknown_job", "the job's task is not in its session");
    const IngestScope scope = ingestScopeOf(t->assignment);
    if (scope.wholeSong) {
        int bars = 1;
        for (const auto& sec : in.base.sections) bars = std::max(bars, sec.startBar + sec.bars);
        for (const auto& tr : in.base.tracks)
            for (const auto& n : tr.notes) bars = std::max(bars, in.base.timeMap.tickToBar(n.start).bar + 1);
        in.scope.fromBar = 1;
        in.scope.toBar = bars;
    } else {
        in.scope.fromBar = scope.fromBar;
        in.scope.toBar = scope.toBar;
    }
    return variantBinding(in);
}

Result<VariantDifference> VariantJobService::difference(const VariantResult& stored) {
    if (stored.outcome != VariantOutcome::Stored || stored.candidate.empty())
        return fail("orch.variant.not_stored", "the variant has no stored candidate");
    auto loaded = loadCandidate(*song_, stored.candidate);
    if (!loaded.ok()) return loaded.error();
    const auto& rec = loaded.value().record;
    VariantDifference d;
    d.added = rec.evaluation.added;
    d.removed = rec.evaluation.removed;
    d.modified = rec.evaluation.modified;
    auto base = song_->snapshotAt(rec.baseRevision.str());
    if (!base.ok()) return base.error();
    const Composition& cand = loaded.value().envelope.score;
    const Composition& baseScore = base.value().envelope.score;
    auto touch = [&](const Composition& c, Tick tick) {
        const int bar = c.timeMap.tickToBar(tick).bar + 1;
        d.fromBar = d.fromBar == 0 ? bar : std::min(d.fromBar, bar);
        d.toBar = std::max(d.toBar, bar);
    };
    auto startOf = [](const Composition& c, StableId id) -> std::optional<Tick> {
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes)
                if (n.id == id) return n.start;
        return std::nullopt;
    };
    const auto& patch = loaded.value().patch;
    for (const auto& a : patch.add) touch(cand, a.start);
    for (const auto id : patch.remove)
        if (auto t = startOf(baseScore, id)) touch(baseScore, *t);
    for (const auto& m : patch.modify) {
        if (auto t = startOf(cand, m.id)) touch(cand, *t);
        else if (m.start) touch(cand, *m.start);
    }
    return d;
}

}  // namespace mg::orch
