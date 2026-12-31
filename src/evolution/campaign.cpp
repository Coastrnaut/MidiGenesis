// MG-129 overnight composition campaign: checkpointed, resumable, measured. Pure C++20 (no Qt).
#include "midigenesis/evolution/campaign.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <map>
#include <set>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/campaign_guards.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

namespace mg::evo {

namespace {
namespace fs = std::filesystem;

std::string join(const std::string& dir, const std::string& a) { return pathToUtf8(pathFromUtf8(dir) / pathFromUtf8(a)); }
std::string join(const std::string& dir, const std::string& a, const std::string& b) { return pathToUtf8(pathFromUtf8(dir) / pathFromUtf8(a) / pathFromUtf8(b)); }

bool safeId(const std::string& id) {
    if (id.empty() || id.size() > 64 || id == "." || id == "..") return false;
    for (char ch : id) {
        bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.';
        if (!ok) return false;
    }
    return exporter::safeFileName(id) == id;
}

std::string utcNow() {
    const std::tm tm = platform::utcCalendar(std::time(nullptr));
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

std::string profileName(const CampaignJob& j) { return j.weightProfile.empty() ? j.request.preset : j.weightProfile; }

// MG-4138: the request as campaign.json and every result.json store it; version 2 has no job seed, so none is written.
Json storedRequest(const CampaignConfig& cfg, const CampaignJob& job) {
    Json r = exporter::requestToJson(job.request);
    if (cfg.version == 2) r.mutObject().erase("seed");
    return r;
}

Json jobResultToJson(const JobResult& r) {
    Json j = Json::object();
    j["id"] = r.id; j["bestMidiSha256"] = r.bestMidiSha256; j["bestScore"] = r.bestScore;
    j["generationsRun"] = r.generationsRun; j["stopReason"] = r.stopReason; j["wallSeconds"] = r.wallSeconds;
    j["guard"] = r.guard; j["flagged"] = r.flagged;
    if (r.status == "rejected") {  // MG-4180: only then, so every other checkpoint and report keeps its bytes
        j["status"] = r.status;
        Json codes = Json::array(); for (const auto& c : r.codes) codes.push(c); j["codes"] = codes;
    }
    return j;
}
JobResult jobResultFromJson(const Json& j) {
    JobResult r;
    r.id = j["id"].asString(); r.bestMidiSha256 = j["bestMidiSha256"].asString(); r.bestScore = j["bestScore"].asDouble();
    r.generationsRun = static_cast<int>(j["generationsRun"].asInt()); r.stopReason = j["stopReason"].asString(); r.wallSeconds = j["wallSeconds"].asDouble();
    r.guard = j["guard"].asString("on"); r.flagged = static_cast<int>(j["flagged"].asInt(0));
    r.status = j["status"].asString("done");  // MG-4180
    if (j["codes"].isArray()) for (const auto& c : j["codes"].asArray()) r.codes.push_back(c.asString());
    return r;
}
Json sessionToJson(const SessionUsage& s) {
    Json j = Json::object();
    j["startedUtc"] = s.startedUtc; j["wallSeconds"] = s.wallSeconds; j["cpuUserSeconds"] = s.cpuUserSeconds;
    j["cpuKernelSeconds"] = s.cpuKernelSeconds; j["cpuTimeSource"] = s.cpuTimeSource; j["jobsRun"] = s.jobsRun; j["stopReason"] = s.stopReason;
    return j;
}
SessionUsage sessionFromJson(const Json& j) {
    SessionUsage s;
    s.startedUtc = j["startedUtc"].asString(); s.wallSeconds = j["wallSeconds"].asDouble(); s.cpuUserSeconds = j["cpuUserSeconds"].asDouble();
    s.cpuKernelSeconds = j["cpuKernelSeconds"].asDouble(); s.cpuTimeSource = j["cpuTimeSource"].asString();
    s.jobsRun = static_cast<int>(j["jobsRun"].asInt()); s.stopReason = j["stopReason"].asString();
    return s;
}

Json checkpointBody(const CampaignCheckpoint& cp) {
    Json j = Json::object();
    j["schema"] = kCheckpointSchema;
    j["version"] = cp.version;
    j["configSha256"] = cp.configSha256;
    Json done = Json::array(); for (const auto& r : cp.completed) done.push(jobResultToJson(r)); j["completed"] = done;
    Json ses = Json::array(); for (const auto& s : cp.sessions) ses.push(sessionToJson(s)); j["sessions"] = ses;
    return j;
}

Status writeCheckpoint(const std::string& dir, const CampaignCheckpoint& cp) {
    Json body = checkpointBody(cp);
    body["integritySha256"] = sha256Hex(checkpointBody(cp).dump());
    return writeTextAtomic(join(dir, "checkpoint.json"), body.dump(1), false);
}

Result<CampaignCheckpoint> corrupt(const std::string& why) {
    return Result<CampaignCheckpoint>::fail("campaign.checkpoint_corrupt", "checkpoint rejected: " + why);
}

CampaignCheckpoint parseCheckpointUnchecked(const Json& j) {
    CampaignCheckpoint cp;
    cp.version = static_cast<int>(j["version"].asInt());
    cp.configSha256 = j["configSha256"].asString();
    for (const auto& r : j["completed"].asArray()) cp.completed.push_back(jobResultFromJson(r));
    for (const auto& s : j["sessions"].asArray()) cp.sessions.push_back(sessionFromJson(s));
    return cp;
}

void addTotals(CampaignReport& r) {
    r.totalWallSeconds = r.totalCpuUserSeconds = r.totalCpuKernelSeconds = 0;
    for (const auto& s : r.sessions) { r.totalWallSeconds += s.wallSeconds; r.totalCpuUserSeconds += s.cpuUserSeconds; r.totalCpuKernelSeconds += s.cpuKernelSeconds; }
}

double since(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}

Result<CampaignReport> execute(const CampaignConfig& cfg, const std::string& dir, CampaignCheckpoint cp, bool resumed, const CampaignOptions& opt) {
    using R = Result<CampaignReport>;
    const auto t0 = std::chrono::steady_clock::now();
    const ProcessTimes p0 = sampleProcessTimes();
    SessionUsage session;
    session.startedUtc = utcNow();
    session.cpuTimeSource = p0.source;
    session.stopReason = "running";
    auto measure = [&] {
        ProcessTimes p = sampleProcessTimes();
        session.wallSeconds = since(t0);
        session.cpuUserSeconds = std::max(0.0, p.userSeconds - p0.userSeconds);
        session.cpuKernelSeconds = std::max(0.0, p.kernelSeconds - p0.kernelSeconds);
    };
    const std::size_t sessionIndex = cp.sessions.size();
    cp.sessions.push_back(session);
    auto persist = [&]() -> Status {
        measure();
        cp.sessions[sessionIndex] = session;
        return writeCheckpoint(dir, cp);
    };
    if (auto st = persist(); !st) return st.error();

    std::set<std::string> done;
    for (const auto& r : cp.completed) done.insert(r.id);
    std::string stop = "complete";
    for (const auto& job : cfg.jobs) {
        if (done.count(job.id)) continue;
        if (opt.cancel && opt.cancel->load()) { stop = "cancelled"; break; }
        if (opt.maxJobs >= 0 && session.jobsRun >= opt.maxJobs) { stop = "max_jobs"; break; }
        if (cfg.timeBudgetSeconds > 0 && session.jobsRun > 0 && since(t0) > cfg.timeBudgetSeconds) { stop = "budget"; break; }

        const auto j0 = std::chrono::steady_clock::now();
        auto profile = analysis::weightProfileFor(profileName(job));
        if (!profile) return profile.error();
        const analysis::WeightProfile w = profile.value();
        // MG-671: every evaluated candidate goes through the campaign guard (recurrence ceiling + hard melody guards).
        const std::optional<double> ceiling = job.recurrenceCeiling ? job.recurrenceCeiling : cfg.recurrenceCeiling;
        CampaignGuard guard(cfg.guard, ceiling, job.recurrenceCeiling ? "job" : "campaign");
        ScoreFn score = guard.wrap([w](const std::vector<analysis::MetricResult>& m) { return analysis::compositeScore(m, w).score; });
        EvolutionConfig ec = cfg.evolution;
        ec.earlyNotes = cfg.earlyNotes.value_or(0);  // MG-5404
        ec.seed = job.evolutionSeed;
        ec.timeBudgetSeconds = 0;  // a per-job time budget would make results depend on machine speed
        EvolutionReport er = evolve(job.request, ec, score, opt.cancel);
        if (er.stopReason == "cancelled") { stop = "cancelled"; break; }  // partial job discarded, not checkpointed
        if (er.best.comp.tracks.empty()) {
            (void)persist();
            return R::fail("campaign.job_failed", "job '" + job.id + "' produced no candidate (" + er.stopReason + ")");
        }
        const CampaignGuardVerdict selected = campaignGuardVerdict(er.best.comp, analysis::computeMetrics(er.best.comp), ceiling);
        if (cfg.guard && selected.flagged) {  // reject and record: no repair, no fallback selection
            // MG-4180: the job is recorded as rejected (codes, guard block, no song) and the campaign goes on; a resume
            // skips it. Write faults below still stop the campaign.
            JobResult res;
            res.id = job.id;
            res.generationsRun = er.generationsRun;
            res.stopReason = er.stopReason;
            res.wallSeconds = since(j0);
            res.guard = "on";
            res.flagged = static_cast<int>(guard.flaggedTotal());
            res.status = "rejected";
            res.codes = selected.codes;
            Json rj = jobResultToJson(res);
            rj["guard"] = guard.toJson(er.best.id, selected);
            rj["schema"] = "midigenesis.campaign-job";
            rj["request"] = storedRequest(cfg, job);  // MG-4138: no request seed in version 2, also for a rejected job
            rj["evolutionSeed"] = job.evolutionSeed;
            rj["weightProfile"] = profileName(job);
            std::error_code dirErr;
            fs::create_directories(pathFromUtf8(join(dir, "jobs", job.id)), dirErr);
            if (auto st = writeTextAtomic(join(dir, "jobs", job.id) + "/result.json", rj.dump(1), false); !st) return st.error();
            cp.completed.push_back(res);
            done.insert(job.id);
            ++session.jobsRun;
            if (auto st = persist(); !st) return st.error();
            if (opt.onJobDone) opt.onJobDone(res, static_cast<int>(cp.completed.size()), static_cast<int>(cfg.jobs.size()));
            continue;
        }
        const auto bytes = midi::writeSmf(midi::compositionToSmf(er.best.comp));
        std::error_code fsErr;
        fs::create_directories(pathFromUtf8(join(dir, "jobs", job.id)), fsErr);
        if (auto st = midi::writeFileAtomic(join(dir, "jobs", job.id) + "/best.mid", bytes); !st) return st.error();
        JobResult res;
        res.id = job.id;
        res.bestMidiSha256 = sha256Hex(bytes);
        res.bestScore = er.best.score;
        res.generationsRun = er.generationsRun;
        res.stopReason = er.stopReason;
        res.wallSeconds = since(j0);
        res.guard = cfg.guard ? "on" : "off";
        res.flagged = static_cast<int>(guard.flaggedTotal());
        Json rj = jobResultToJson(res);
        rj["guard"] = guard.toJson(er.best.id, selected);
        rj["schema"] = "midigenesis.campaign-job";
        rj["request"] = storedRequest(cfg, job);
        rj["evolutionSeed"] = job.evolutionSeed;
        rj["weightProfile"] = profileName(job);
        rj["bestCandidateId"] = er.best.id;
        Json gens = Json::array(); for (double s : er.bestPerGeneration) gens.push(s); rj["bestPerGeneration"] = gens;
        Json lin = Json::array(); for (const auto& l : er.best.lineage) lin.push(l); rj["bestLineage"] = lin;
        gen::addEngineSwapList(rj, er.best.engineSwaps);  // MG-4274
        if (auto st = writeTextAtomic(join(dir, "jobs", job.id) + "/result.json", rj.dump(1), false); !st) return st.error();
        cp.completed.push_back(res);
        done.insert(job.id);
        ++session.jobsRun;
        if (auto st = persist(); !st) return st.error();
        if (opt.onJobDone) opt.onJobDone(res, static_cast<int>(cp.completed.size()), static_cast<int>(cfg.jobs.size()));
    }
    if (stop == "complete" && done.size() < cfg.jobs.size()) stop = "incomplete";
    session.stopReason = stop;
    if (auto st = persist(); !st) return st.error();

    CampaignReport rep;
    rep.name = cfg.name;
    rep.stopReason = stop;
    rep.status = stop == "complete" ? "complete" : "interrupted";
    rep.jobsTotal = static_cast<int>(cfg.jobs.size());
    for (const auto& r : cp.completed) {  // MG-4180: jobsCompleted counts jobs with a song; rejected ones are listed apart
        if (r.status == "rejected") ++rep.jobsRejected;
        else ++rep.jobsCompleted;
    }
    rep.jobsRunThisSession = session.jobsRun;
    rep.resumed = resumed;
    rep.session = session;
    rep.sessions = cp.sessions;
    rep.configSha256 = cp.configSha256;
    rep.notes = cfg.seedNotes;  // MG-4138
    std::map<std::string, JobResult> byId;
    for (const auto& r : cp.completed) byId[r.id] = r;
    for (const auto& job : cfg.jobs) {
        auto it = byId.find(job.id);
        if (it == byId.end()) continue;
        rep.jobs.push_back(it->second);
        if (it->second.status == "rejected") rep.rejected.push_back(it->second);  // MG-4180, in job order
    }
    addTotals(rep);
    if (auto st = writeTextAtomic(join(dir, "campaign_report.json"), reportToJson(rep).dump(1), false); !st) return st.error();
    return rep;
}
}  // namespace

// ---------------- config ----------------
Json campaignToJson(const CampaignConfig& cfg) {
    Json j = Json::object();
    j["schema"] = kCampaignSchema;
    j["version"] = cfg.version;  // MG-4138: 1 as before, or 2
    j["name"] = cfg.name;
    j["timeBudgetSeconds"] = cfg.timeBudgetSeconds;
    Json e = Json::object();
    e["population"] = cfg.evolution.population; e["generations"] = cfg.evolution.generations;
    e["survivors"] = cfg.evolution.selection.survivors; e["elites"] = cfg.evolution.selection.elites;
    e["diversityWeight"] = cfg.evolution.selection.diversityWeight; e["mutationRate"] = cfg.evolution.mutationRate;
    e["crossoverRate"] = cfg.evolution.crossoverRate; e["stagnationLimit"] = cfg.evolution.stagnationLimit;
    if (cfg.earlyNotes) e["earlyNotes"] = *cfg.earlyNotes;  // MG-5404: only when named, so older campaigns keep their hash
    j["evolution"] = e;
    Json jobs = Json::array();
    for (const auto& job : cfg.jobs) {
        Json o = Json::object();
        o["id"] = job.id; o["evolutionSeed"] = job.evolutionSeed; o["weightProfile"] = job.weightProfile;
        o["request"] = storedRequest(cfg, job);
        if (job.recurrenceCeiling) o["theme"] = themeJson(*job.recurrenceCeiling);  // MG-671: only when set
        jobs.push(o);
    }
    j["jobs"] = jobs;
    if (!cfg.guard) j["guard"] = false;  // MG-671: only when off, so older configs keep their hash
    if (cfg.recurrenceCeiling) j["theme"] = themeJson(*cfg.recurrenceCeiling);
    return j;
}

Result<CampaignConfig> campaignFromJson(const Json& j) {
    using R = Result<CampaignConfig>;
    if (!j.isObject() || j["schema"].asString() != kCampaignSchema) return R::fail("campaign.bad_schema", std::string("not a ") + kCampaignSchema + " document");
    // MG-4138: versions 1 and 2 (2 refuses a job seed); any other version is refused as before.
    const std::int64_t version = j.contains("version") ? j["version"].asInt() : kCampaignVersion;
    if (version != kCampaignVersion && version != 2) return R::fail("campaign.bad_version", "unsupported campaign version " + std::to_string(version));
    CampaignConfig cfg;
    cfg.version = static_cast<int>(version);
    cfg.name = j["name"].asString("campaign");
    cfg.timeBudgetSeconds = j["timeBudgetSeconds"].asDouble(0.0);
    const Json& e = j["evolution"];
    cfg.earlyNotes.reset();  // MG-5404
    if (e.isObject()) {
        if (e.contains("earlyNotes")) cfg.earlyNotes = static_cast<int>(e["earlyNotes"].asInt(-1));
        cfg.evolution.population = static_cast<int>(e["population"].asInt(cfg.evolution.population));
        cfg.evolution.generations = static_cast<int>(e["generations"].asInt(cfg.evolution.generations));
        cfg.evolution.selection.survivors = static_cast<int>(e["survivors"].asInt(cfg.evolution.selection.survivors));
        cfg.evolution.selection.elites = static_cast<int>(e["elites"].asInt(cfg.evolution.selection.elites));
        cfg.evolution.selection.diversityWeight = e["diversityWeight"].asDouble(cfg.evolution.selection.diversityWeight);
        cfg.evolution.mutationRate = e["mutationRate"].asDouble(cfg.evolution.mutationRate);
        cfg.evolution.crossoverRate = e["crossoverRate"].asDouble(cfg.evolution.crossoverRate);
        cfg.evolution.stagnationLimit = static_cast<int>(e["stagnationLimit"].asInt(cfg.evolution.stagnationLimit));
    }
    if (!j["jobs"].isArray()) return R::fail("campaign.no_jobs", "campaign has no 'jobs' array");
    for (const auto& o : j["jobs"].asArray()) {
        if (!o.isObject()) return R::fail("campaign.bad_job", "job entries must be objects");
        CampaignJob job;
        job.id = o["id"].asString();
        job.evolutionSeed = static_cast<std::uint64_t>(o["evolutionSeed"].asInt(1));
        job.weightProfile = o["weightProfile"].asString();
        if (o["request"].isObject()) {
            job.request = exporter::requestFromJson(o["request"]);
        } else {  // shorthand: preset/seed/form/title/tempo
            job.request.preset = o["preset"].asString("progressive_trance");
            job.request.seed = static_cast<std::uint64_t>(o["seed"].asInt(1));
            job.request.form = o["form"].asString();
            job.request.title = o["title"].asString(job.id);
            if (o.contains("tempo")) job.request.tempo = o["tempo"].asDouble();
            // MG-3844 new songs only: a stored campaign job without the key was written before the theme entry rule.
            job.request.themeBelowEntryEnergy = !o["themeEntryEnergy"].asBool(false);
        }
        // MG-4138: the evolution reseeds every candidate from evolutionSeed, so a job's seed has no effect.
        // A seed counts wherever it stands: the job's own `seed` (also beside a `request` object) and `request.seed`.
        std::vector<std::string> given;
        if (o.contains("seed")) given.push_back(std::to_string(static_cast<std::uint64_t>(o["seed"].asInt(1))));
        if (o["request"].isObject() && o["request"].contains("seed")) given.push_back(std::to_string(job.request.seed));
        const bool givesSeed = !given.empty();
        if (givesSeed && cfg.version == 2)
            return R::fail("campaign.seed_ignored", "job '" + job.id + "': campaign version 2 has no job seed; remove 'seed' (or request.seed): "
                                                    "evolutionSeed sets this job's songs");
        if (givesSeed)
            cfg.seedNotes.push_back("job '" + job.id + "': " + (given.size() == 1 ? "seed " + given[0] + " has" : "seeds " + given[0] + " and " + given[1] + " have") +
                                    " no effect; evolutionSeed " +
                                    std::to_string(job.evolutionSeed) + " sets this job's songs (campaign version 1)");
        auto jc = parseThemeCeiling(o["theme"], "job '" + job.id + "'");
        if (!jc) return jc.error();
        job.recurrenceCeiling = jc.value();
        cfg.jobs.push_back(std::move(job));
    }
    if (j.contains("guard")) {
        if (!j["guard"].isBool()) return R::fail("campaign.bad_guard", "'guard' must be true or false");
        cfg.guard = j["guard"].asBool(true);
    }
    auto cc = parseThemeCeiling(j["theme"], "campaign");
    if (!cc) return cc.error();
    cfg.recurrenceCeiling = cc.value();
    if (auto st = validateCampaign(cfg); !st) return st.error();
    return cfg;
}

Status validateCampaign(const CampaignConfig& cfg) {
    if (cfg.jobs.empty()) return Status::fail("campaign.no_jobs", "campaign has no jobs");
    std::set<std::string> ids;
    for (const auto& job : cfg.jobs) {
        if (!safeId(job.id)) return Status::fail("campaign.bad_job_id", "job id '" + job.id + "' must be 1-64 characters of [A-Za-z0-9._-]");
        if (!ids.insert(job.id).second) return Status::fail("campaign.duplicate_job", "duplicate job id '" + job.id + "'");
        if (!gen::findPreset(job.request.preset)) return Status::fail("campaign.bad_preset", "job '" + job.id + "': unknown preset '" + job.request.preset + "'");
        if (auto wp = analysis::weightProfileFor(profileName(job)); !wp && wp.error().code.rfind("range.", 0) == 0)
            return wp.error();  // MG-3706/3707: an ungated range profile is never a campaign target (no override)
        if (!analysis::weightProfileFor(profileName(job))) return Status::fail("campaign.bad_weights", "job '" + job.id + "': no weight profile '" + profileName(job) + "'");
        if (job.recurrenceCeiling && !(*job.recurrenceCeiling >= 0.0 && *job.recurrenceCeiling <= 1.0))
            return Status::fail("campaign.bad_theme", "job '" + job.id + "': theme.recurrenceCeiling must be in 0..1");
    }
    const auto& e = cfg.evolution;
    if (e.population < 1 || e.population > 10000 || e.generations < 0 || e.generations > 100000 || e.selection.survivors < 1 ||
        e.selection.elites < 0 || e.selection.elites > e.selection.survivors || e.stagnationLimit < 1 ||
        e.mutationRate < 0 || e.mutationRate > 1 || e.crossoverRate < 0 || e.crossoverRate > 1 ||
        cfg.earlyNotes.value_or(0) < 0 || cfg.earlyNotes.value_or(0) > kEarlyNotesRule)
        return Status::fail("campaign.bad_evolution", "evolution settings out of range");
    if (cfg.timeBudgetSeconds < 0) return Status::fail("campaign.bad_budget", "timeBudgetSeconds must be >= 0");
    if (cfg.recurrenceCeiling && !(*cfg.recurrenceCeiling >= 0.0 && *cfg.recurrenceCeiling <= 1.0))
        return Status::fail("campaign.bad_theme", "campaign: theme.recurrenceCeiling must be in 0..1");
    return okStatus();
}

std::string campaignConfigSha256(const CampaignConfig& cfg) { return sha256Hex(campaignToJson(cfg).dump()); }

// ---------------- measurement ----------------
ProcessTimes sampleProcessTimes() {
    const platform::CpuTimes c = platform::processCpuTimes();
    ProcessTimes t;
    t.userSeconds = c.userSeconds;
    t.kernelSeconds = c.kernelSeconds;
    t.source = c.source;
    return t;
}

// ---------------- checkpoint ----------------
Result<CampaignCheckpoint> loadCheckpoint(const std::string& dir) {
    std::error_code ec;
    const std::string path = join(dir, "checkpoint.json");
    if (!fs::exists(pathFromUtf8(path), ec)) return Result<CampaignCheckpoint>::fail("campaign.no_checkpoint", "no checkpoint.json in '" + dir + "'");
    auto text = readText(path, 64u * 1024u * 1024u);
    if (!text) return corrupt("unreadable: " + text.error().message);
    auto parsed = Json::parse(text.value());
    if (!parsed) return corrupt("not valid JSON (truncated?): " + parsed.error().message);
    Json j = parsed.value();
    if (!j.isObject() || j["schema"].asString() != kCheckpointSchema) return corrupt("wrong schema");
    if (j["version"].asInt() != kCampaignVersion) return corrupt("unsupported version " + std::to_string(j["version"].asInt()));
    if (!j["completed"].isArray() || !j["sessions"].isArray() || !j["configSha256"].isString()) return corrupt("missing fields");
    const std::string stored = j["integritySha256"].asString();
    CampaignCheckpoint cp = parseCheckpointUnchecked(j);
    if (stored.empty() || sha256Hex(checkpointBody(cp).dump()) != stored) return corrupt("integrity hash mismatch (edited or damaged)");
    std::set<std::string> ids;
    for (const auto& r : cp.completed) {
        const bool rejected = r.status == "rejected" && r.bestMidiSha256.empty();  // MG-4180: a rejected job has no song
        if (r.status != "done" && !rejected) return corrupt("invalid completed job entry '" + r.id + "'");
        if (!safeId(r.id) || !ids.insert(r.id).second || (!rejected && r.bestMidiSha256.size() != 64)) return corrupt("invalid completed job entry '" + r.id + "'");
    }
    return cp;
}

// ---------------- report ----------------
Json reportToJson(const CampaignReport& r) {
    Json j = Json::object();
    j["schema"] = kCampaignReportSchema;
    j["version"] = kCampaignVersion;
    j["name"] = r.name;
    j["status"] = r.status;
    j["stopReason"] = r.stopReason;
    j["jobsTotal"] = r.jobsTotal;
    j["jobsCompleted"] = r.jobsCompleted;
    j["jobsRunThisSession"] = r.jobsRunThisSession;
    if (r.jobsRejected > 0) {  // MG-4180: only then, so reports without a rejection keep their bytes
        j["jobsRejected"] = r.jobsRejected;
        Json rej = Json::array();
        for (const auto& x : r.rejected) {
            Json codes = Json::array(); for (const auto& c : x.codes) codes.push(c);
            rej.push(Json(JsonObject{{"id", Json(x.id)}, {"codes", codes}}));
        }
        j["rejected"] = rej;
    }
    j["resumed"] = r.resumed;
    j["configSha256"] = r.configSha256;
    j["session"] = sessionToJson(r.session);
    Json ses = Json::array(); for (const auto& s : r.sessions) ses.push(sessionToJson(s)); j["sessions"] = ses;
    Json tot = Json::object();
    tot["wallSeconds"] = r.totalWallSeconds; tot["cpuUserSeconds"] = r.totalCpuUserSeconds; tot["cpuKernelSeconds"] = r.totalCpuKernelSeconds;
    j["totals"] = tot;
    Json jobs = Json::array();
    double best = -1; std::string bestId;
    for (const auto& x : r.jobs) {
        jobs.push(jobResultToJson(x));
        if (x.status != "rejected" && x.bestScore > best) { best = x.bestScore; bestId = x.id; }  // MG-4180: done jobs only
    }
    j["jobs"] = jobs;
    if (!bestId.empty()) j["bestJob"] = Json(JsonObject{{"id", Json(bestId)}, {"score", Json(best)}});
    if (!r.notes.empty()) {  // MG-4138: only when there is a note, so other reports keep their keys
        Json notes = Json::array();
        for (const auto& n : r.notes) notes.push(n);
        j["notes"] = notes;
    }
    j["note"] = "Wall and CPU times are measured for this process on this machine (CPU = process user+kernel time). "
                "The engine runs on the CPU only; GPU usage is not measured. "
                "Scores are explained metric estimates, not aesthetic judgements.";
    return j;
}

// ---------------- run / resume ----------------
namespace {
// The campaign that the folder holds; nothing when it holds none. MG-5404: one that can't be read names no rule, so nothing may run.
Result<std::optional<CampaignConfig>> storedCampaign(const std::string& dir) {
    std::error_code ec;
    const std::string path = join(dir, "campaign.json");
    if (!fs::exists(pathFromUtf8(path), ec) && !ec) return std::optional<CampaignConfig>{};
    const auto text = readText(path, 16u * 1024u * 1024u);
    const auto json = text ? Json::parse(text.value()) : Result<Json>(text.error());
    auto cfg = json ? campaignFromJson(json.value()) : Result<CampaignConfig>(json.error());
    if (!cfg) return unreadCampaign(dir, cfg.error());
    return std::optional<CampaignConfig>(std::move(cfg).take());
}
}  // namespace

Error unreadCampaign(const std::string& dir, const Error& why) {
    return Error{"campaign.config_invalid", "campaign.json in '" + dir + "' can't be read (" + why.message +
                                                "), so it isn't known by which rules this campaign was started; nothing was run or changed. "
                                                "Put the file back or use a new directory"};
}

Result<CampaignReport> runCampaign(const CampaignConfig& given, const std::string& dir, const CampaignOptions& opt) {
    using R = Result<CampaignReport>;
    if (auto st = validateCampaign(given); !st) return st.error();
    CampaignConfig cfg = given;
    const auto stored = storedCampaign(dir);
    if (!stored) return stored.error();
    // MG-5404: the folder's campaign names the rule. Without that file its checkpoint tells whether it was started without a number,
    // so by the old rule. A new campaign gets today's.
    if (!cfg.earlyNotes && stored.value()) {
        cfg.earlyNotes = stored.value()->earlyNotes;
    } else if (!cfg.earlyNotes) {
        const auto cp = loadCheckpoint(dir);
        if (!cp || cp.value().configSha256 != campaignConfigSha256(cfg)) cfg.earlyNotes = kEarlyNotesRule;
    }
    std::error_code ec;
    fs::create_directories(pathFromUtf8(dir), ec);
    if (ec) return R::fail("io.mkdir", "cannot create campaign directory '" + dir + "': " + ec.message());
    const std::string sha = campaignConfigSha256(cfg);
    CampaignCheckpoint cp;
    cp.configSha256 = sha;
    bool resumed = false;
    auto existing = loadCheckpoint(dir);
    if (existing) {
        if (existing.value().configSha256 != sha)
            return R::fail("campaign.config_mismatch", "directory holds a checkpoint for a different campaign config (" + existing.value().configSha256.substr(0, 12) + " vs " + sha.substr(0, 12) + "); use a new directory");
        cp = existing.value();
        resumed = true;
    } else if (existing.error().code != "campaign.no_checkpoint") {
        return existing.error();
    } else if (stored.value() && campaignConfigSha256(*stored.value()) != sha) {
        return R::fail("campaign.config_mismatch", "directory already holds a different campaign.json; use a new directory");
    }
    if (!resumed) {
        if (auto st = writeTextAtomic(join(dir, "campaign.json"), campaignToJson(cfg).dump(1), false); !st) return st.error();
    }
    return execute(cfg, dir, cp, resumed, opt);
}

Result<CampaignReport> resumeCampaign(const std::string& dir, const CampaignOptions& opt) {
    using R = Result<CampaignReport>;
    std::error_code ec;
    const std::string cfgPath = join(dir, "campaign.json");
    if (!fs::exists(pathFromUtf8(cfgPath), ec)) return R::fail("campaign.no_campaign", "no campaign.json in '" + dir + "'");
    auto text = readText(cfgPath, 16u * 1024u * 1024u);
    if (!text) return R::fail("campaign.no_campaign", text.error().message);
    auto pj = Json::parse(text.value());
    if (!pj) return R::fail("campaign.config_invalid", "campaign.json: " + pj.error().message);
    auto cfg = campaignFromJson(pj.value());
    if (!cfg) return R::fail("campaign.config_invalid", "campaign.json: [" + cfg.error().code + "] " + cfg.error().message);
    const std::string sha = campaignConfigSha256(cfg.value());
    auto cp = loadCheckpoint(dir);
    CampaignCheckpoint start;
    start.configSha256 = sha;
    if (cp) {
        if (cp.value().configSha256 != sha)
            return R::fail("campaign.config_mismatch", "campaign.json no longer matches the checkpoint (config sha256 " + sha.substr(0, 12) + " vs " + cp.value().configSha256.substr(0, 12) + "); refusing to resume");
        std::set<std::string> ids;
        for (const auto& j : cfg.value().jobs) ids.insert(j.id);
        for (const auto& r : cp.value().completed)
            if (!ids.count(r.id)) return R::fail("campaign.checkpoint_corrupt", "checkpoint lists unknown job '" + r.id + "'");
        start = cp.value();
    } else if (cp.error().code != "campaign.no_checkpoint") {
        return cp.error();
    }
    return execute(cfg.value(), dir, start, true, opt);
}

}  // namespace mg::evo
