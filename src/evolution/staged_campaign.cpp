// MG-282 staged campaigns: per-job budgets, resumable stages, hash-chained checkpoint lineage and finalist export.
// Every stage reloads its inputs from the artifacts written by the previous stage, so an uninterrupted run and an
// interrupted-then-resumed run take exactly the same path. Pure C++20 (no Qt, no network).
#include "midigenesis/evolution/staged_campaign.h"
#include "midigenesis/evolution/campaign_guards.h"

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/evolution/campaign.h"
#include "midigenesis/evolution/critic_guided.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

namespace mg::evo {

namespace {
namespace fs = std::filesystem;

constexpr int kMaxJobs = 256;
constexpr int kMaxFinalists = 64;

std::string join(const std::string& dir, const std::string& rel) { return pathToUtf8(pathFromUtf8(dir) / pathFromUtf8(rel)); }
std::string jobRel(const std::string& id, const std::string& file) { return "jobs/" + id + "/" + file; }

bool safeId(const std::string& id) {
    if (id.empty() || id.size() > 64 || id == "." || id == "..") return false;
    for (char ch : id) {
        const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.';
        if (!ok) return false;
    }
    return exporter::safeFileName(id) == id;
}

std::string profileName(const StagedJob& j) { return j.weightProfile.empty() ? j.request.preset : j.weightProfile; }

Json budgetToJson(const JobBudget& b) {
    Json j = Json::object();
    j["population"] = b.population;
    j["generations"] = b.generations;
    j["refineProposals"] = b.refineProposals;
    j["maxNotes"] = static_cast<std::uint64_t>(b.maxNotes);
    j["wallSeconds"] = b.wallSeconds;
    return j;
}

Json entryBody(const LineageEntry& e) {
    Json j = Json::object();
    j["seq"] = e.seq;
    j["job"] = e.job;
    j["stage"] = e.stage;
    j["artifact"] = e.artifact;
    j["artifactSha256"] = e.artifactSha256;
    j["parentSha256"] = e.parentSha256;
    return j;
}
Json entryToJson(const LineageEntry& e) { Json j = entryBody(e); j["entrySha256"] = e.entrySha256; return j; }

Json jobResultToJson(const StagedJobResult& r) {
    Json j = Json::object();
    j["id"] = r.id;
    j["status"] = r.status;
    j["failure"] = r.failure;
    j["evolveScore"] = r.evolveScore;
    j["finalScore"] = r.finalScore;
    j["generationsRun"] = r.generationsRun;
    j["refineAccepted"] = r.refineAccepted;
    j["critiqueFindings"] = r.critiqueFindings;
    j["bestMidiSha256"] = r.bestMidiSha256;
    return j;
}
StagedJobResult jobResultFromJson(const Json& j) {
    StagedJobResult r;
    r.id = j["id"].asString();
    r.status = j["status"].asString();
    r.failure = j["failure"].asString();
    r.evolveScore = j["evolveScore"].asDouble();
    r.finalScore = j["finalScore"].asDouble();
    r.generationsRun = static_cast<int>(j["generationsRun"].asInt());
    r.refineAccepted = static_cast<int>(j["refineAccepted"].asInt());
    r.critiqueFindings = static_cast<int>(j["critiqueFindings"].asInt());
    r.bestMidiSha256 = j["bestMidiSha256"].asString();
    return r;
}

Json checkpointBody(const StagedCheckpoint& cp) {
    Json j = Json::object();
    j["schema"] = kStagedCheckpointSchema;
    j["version"] = kStagedCampaignVersion;
    j["configSha256"] = cp.configSha256;
    if (!cp.operatorsVersion.empty()) j["operatorsVersion"] = cp.operatorsVersion;  // so an older checkpoint keeps its hash
    j["sessions"] = cp.sessions;
    Json lin = Json::array(); for (const auto& e : cp.lineage) lin.push(entryToJson(e)); j["lineage"] = lin;
    Json jobs = Json::array(); for (const auto& r : cp.jobs) jobs.push(jobResultToJson(r)); j["jobs"] = jobs;
    return j;
}

Status writeCheckpoint(const std::string& dir, const StagedCheckpoint& cp) {
    Json body = checkpointBody(cp);
    body["integritySha256"] = sha256Hex(checkpointBody(cp).dump());
    return writeTextAtomic(join(dir, "checkpoint.json"), body.dump(1), false);
}

Result<std::string> fileSha(const std::string& path) {
    auto t = readText(path, 512u * 1024u * 1024u);
    if (!t) return t.error();
    return sha256Hex(t.value());
}

// Writes text atomically and returns its sha256.
Result<std::string> writeArtifact(const std::string& dir, const std::string& rel, const std::string& text) {
    std::error_code ec;
    fs::create_directories(pathFromUtf8(join(dir, rel)).parent_path(), ec);
    if (auto st = writeTextAtomic(join(dir, rel), text, false); !st) return st.error();
    return sha256Hex(text);
}

Result<Json> readJsonFile(const std::string& path) {
    auto t = readText(path, 64u * 1024u * 1024u);
    if (!t) return t.error();
    return Json::parse(t.value());
}

struct Session {
    const StagedCampaignConfig& cfg;
    std::string dir;
    StagedCheckpoint cp;
    const StagedOptions& opt;
};

LineageEntry appendEntry(StagedCheckpoint& cp, const std::string& job, const std::string& stage, const std::string& artifact, const std::string& sha) {
    LineageEntry e;
    e.seq = static_cast<int>(cp.lineage.size()) + 1;
    e.job = job;
    e.stage = stage;
    e.artifact = artifact;
    e.artifactSha256 = sha;
    e.parentSha256 = cp.lineage.empty() ? std::string() : cp.lineage.back().entrySha256;
    e.entrySha256 = sha256Hex(entryBody(e).dump());
    cp.lineage.push_back(e);
    return e;
}

analysis::WeightProfile profileOrDefault(const StagedJob& job) {
    auto p = analysis::weightProfileFor(profileName(job));
    return p ? p.value() : analysis::WeightProfile{};
}

ScoreFn scoreFor(const StagedJob& job) {
    const analysis::WeightProfile w = profileOrDefault(job);
    return [w](const Composition& c) { return analysis::compositeScore(analysis::computeMetrics(c), w).score; };
}

std::size_t noteCount(const Composition& c) { std::size_t n = 0; for (const auto& t : c.tracks) n += t.notes.size(); return n; }

// Result of one stage: either an artifact (stage name + path + text) or a job failure, or cancellation.
struct StageOutcome {
    bool cancelled = false;
    bool failed = false;
    std::string failure;
    std::string artifact;  // relative path
    std::string text;
    std::vector<std::uint8_t> midi;  // finalize: best.mid bytes
    StagedJobResult result;          // finalize / failure
    Json guard;                      // MG-671 guard block of a guard_rejected job
};

Result<Json> stageRecord(const std::string& dir, const StagedJob& job, const std::string& stage) {
    auto j = readJsonFile(join(dir, jobRel(job.id, stage + ".json")));
    if (!j) return Result<Json>::fail("campaign.artifact_mismatch", "stage record '" + stage + "' of job '" + job.id + "' is unreadable");
    return j.value();
}

Result<Composition> stageProject(const std::string& dir, const StagedJob& job, const std::string& stage, const Json& record) {
    const std::string path = join(dir, jobRel(job.id, stage + ".mgproj"));
    auto sha = fileSha(path);
    if (!sha || sha.value() != record["projectSha256"].asString())
        return Result<Composition>::fail("campaign.artifact_mismatch", "project of stage '" + stage + "' of job '" + job.id + "' differs from its record");
    return loadProject(path);
}

Result<StageOutcome> runStage(const StagedCampaignConfig& cfg, const std::string& dir, const StagedJob& job, CampaignStage stage, const std::atomic<bool>* cancel) {
    using R = Result<StageOutcome>;
    StageOutcome out;
    const std::string name = campaignStageName(stage);
    out.artifact = jobRel(job.id, name + ".json");
    const ScoreFn score = scoreFor(job);  // unguarded composite (finalize score)
    // MG-671: evolve and refine search with the campaign guard (recurrence ceiling + hard melody guards).
    const std::optional<double> ceiling = job.recurrenceCeiling ? job.recurrenceCeiling : cfg.recurrenceCeiling;
    const std::string ceilingSource = job.recurrenceCeiling ? "job" : "campaign";
    CampaignGuard guard(cfg.guard, ceiling, ceilingSource);
    const analysis::WeightProfile weights = profileOrDefault(job);
    const ScoreFn guarded = guard.wrap([weights](const std::vector<analysis::MetricResult>& m) { return analysis::compositeScore(m, weights).score; });
    Json rec = Json::object();
    rec["schema"] = "midigenesis.staged-stage";
    rec["job"] = job.id;
    rec["stage"] = name;
    switch (stage) {
        case CampaignStage::Evolve: {
            EvolutionConfig ec = cfg.evolution;
            ec.earlyNotes = cfg.earlyNotes.value_or(0);  // MG-5404
            ec.seed = job.seed;
            if (job.budget.population > 0) ec.population = job.budget.population;
            if (job.budget.generations > 0) ec.generations = job.budget.generations;
            ec.selection.survivors = std::min(ec.selection.survivors, ec.population);
            ec.selection.elites = std::min(ec.selection.elites, ec.selection.survivors);
            ec.timeBudgetSeconds = job.budget.wallSeconds;
            EvolutionReport er = evolve(job.request, ec, guarded, cancel);
            if (er.stopReason == "cancelled") { out.cancelled = true; return out; }
            if (er.best.comp.tracks.empty()) { out.failed = true; out.failure = "job_failed"; return out; }
            if (noteCount(er.best.comp) > job.budget.maxNotes) { out.failed = true; out.failure = "job_over_budget"; return out; }
            std::error_code ec2;
            fs::create_directories(pathFromUtf8(join(dir, "jobs/" + job.id)), ec2);
            const std::string proj = join(dir, jobRel(job.id, "evolve.mgproj"));
            if (auto st = saveProject(proj, er.best.comp); !st) return st.error();
            auto sha = fileSha(proj);
            if (!sha) return sha.error();
            rec["projectSha256"] = sha.value();
            rec["score"] = er.best.score;
            rec["generationsRun"] = er.generationsRun;
            rec["stopReason"] = er.stopReason;
            rec["population"] = ec.population;
            rec["generations"] = ec.generations;
            rec["notes"] = static_cast<std::uint64_t>(noteCount(er.best.comp));
            gen::addEngineSwapList(rec, er.best.engineSwaps);  // MG-4274
            rec["guard"] = guard.toJson(er.best.id, campaignGuardVerdict(er.best.comp, analysis::computeMetrics(er.best.comp), ceiling));
            break;
        }
        case CampaignStage::Critique: {
            auto er = stageRecord(dir, job, "evolve");
            if (!er) return er.error();
            auto c = stageProject(dir, job, "evolve", er.value());
            if (!c) return c.error();
            Critique cr = offlineCritique(c.value());
            rec["critique"] = critiqueToJson(cr);
            rec["findings"] = static_cast<int>(cr.findings.size());
            rec["provenance"] = "offline metric critic (no model, no provider call)";
            break;
        }
        case CampaignStage::Refine: {
            auto er = stageRecord(dir, job, "evolve");
            if (!er) return er.error();
            auto c = stageProject(dir, job, "evolve", er.value());
            if (!c) return c.error();
            auto crRec = stageRecord(dir, job, "critique");
            if (!crRec) return crRec.error();
            auto cr = critiqueFromJson(crRec.value()["critique"]);
            if (!cr) return R::fail("campaign.artifact_mismatch", "critique of job '" + job.id + "' is invalid: " + cr.error().message);
            Composition refined = c.value();
            int accepted = 0;
            std::string note = "refined";
            const OperatorPlan plan = critiqueToOperators(cr.value(), refined, cfg.earlyNotes.value_or(0));
            if (job.budget.refineProposals == 0) note = "skipped: refine budget 0";
            else if (plan.operators.empty()) note = "skipped: no usable critique finding";
            else {
                auto run = critiqueGuidedSearch(refined, plan, job.budget.refineProposals, job.seed, guarded, cancel);
                if (!run) return run.error();
                if (run->stopReason == "cancelled") { out.cancelled = true; return out; }
                accepted = run->accepted;
                refined = run->best;
            }
            const std::string proj = join(dir, jobRel(job.id, "refine.mgproj"));
            if (auto st = saveProject(proj, refined); !st) return st.error();
            auto sha = fileSha(proj);
            if (!sha) return sha.error();
            rec["projectSha256"] = sha.value();
            rec["accepted"] = accepted;
            rec["note"] = note;
            rec["guard"] = guard.toJson(job.id, campaignGuardVerdict(refined, analysis::computeMetrics(refined), ceiling));
            break;
        }
        case CampaignStage::Finalize: {
            auto er = stageRecord(dir, job, "evolve");
            auto crRec = stageRecord(dir, job, "critique");
            auto rf = stageRecord(dir, job, "refine");
            if (!er) return er.error();
            if (!crRec) return crRec.error();
            if (!rf) return rf.error();
            auto c = stageProject(dir, job, "refine", rf.value());
            if (!c) return c.error();
            out.midi = midi::writeSmf(midi::compositionToSmf(c.value()));
            out.result.id = job.id;
            out.result.status = "complete";
            out.result.evolveScore = er.value()["score"].asDouble();
            out.result.finalScore = score(c.value());
            // MG-671: the final result is checked once more; with the guard on a flagged result is not a finalist.
            const CampaignGuardVerdict fv = campaignGuardVerdict(c.value(), analysis::computeMetrics(c.value()), ceiling);
            CampaignGuard fg(cfg.guard, ceiling, ceilingSource);
            Json finalGuard = fg.toJson(job.id, fv);
            finalGuard["stagesFlaggedTotal"] = er.value()["guard"]["flaggedTotal"].asInt(0) + rf.value()["guard"]["flaggedTotal"].asInt(0);
            if (cfg.guard && fv.flagged) {
                out.failed = true;
                out.failure = "guard_rejected";
                out.guard = finalGuard;
                return out;
            }
            out.result.generationsRun = static_cast<int>(er.value()["generationsRun"].asInt());
            out.result.critiqueFindings = static_cast<int>(crRec.value()["findings"].asInt());
            out.result.refineAccepted = static_cast<int>(rf.value()["accepted"].asInt());
            out.result.bestMidiSha256 = sha256Hex(out.midi);
            rec = jobResultToJson(out.result);
            rec["schema"] = "midigenesis.staged-job";
            rec["request"] = exporter::requestToJson(job.request);
            rec["seed"] = static_cast<std::uint64_t>(job.seed);
            rec["weightProfile"] = profileName(job);
            rec["budget"] = budgetToJson(job.budget);
            rec["scoreNote"] = "composite metric score under the job's weight profile; not a measure of musical quality";
            rec["guard"] = finalGuard;
            out.artifact = jobRel(job.id, "result.json");
            break;
        }
    }
    out.text = rec.dump(1);
    return out;
}

// Number of lineage entries per job and whether the job is finished.
struct JobProgress { int stagesDone = 0; bool finished = false; };
std::map<std::string, JobProgress> progressOf(const StagedCheckpoint& cp) {
    std::map<std::string, JobProgress> m;
    for (const auto& e : cp.lineage) {
        auto& p = m[e.job];
        if (e.stage == "job_failed" || e.stage == "finalize") p.finished = true;
        else ++p.stagesDone;
    }
    return m;
}

Status verifyArtifacts(const std::string& dir, const StagedCheckpoint& cp, const std::string& job) {
    for (const auto& e : cp.lineage) {
        if (e.job != job) continue;
        auto sha = fileSha(join(dir, e.artifact));
        if (!sha || sha.value() != e.artifactSha256)
            return Status::fail("campaign.artifact_mismatch", "artifact '" + e.artifact + "' is missing or differs from lineage entry " + std::to_string(e.seq));
    }
    return okStatus();
}

Result<StagedReport> execute(const StagedCampaignConfig& cfg, const std::string& dir, StagedCheckpoint cp, bool resumed, const StagedOptions& opt) {
    ++cp.sessions;
    if (auto st = writeCheckpoint(dir, cp); !st) return st.error();
    StagedReport rep;
    rep.resumed = resumed;
    std::string stop = "complete";
    bool halt = false;
    for (const auto& job : cfg.jobs) {
        if (halt) break;
        auto prog = progressOf(cp)[job.id];
        if (prog.finished) continue;
        if (prog.stagesDone > 0)
            if (auto st = verifyArtifacts(dir, cp, job.id); !st) return st.error();
        const auto& stages = campaignStages();
        for (std::size_t s = static_cast<std::size_t>(prog.stagesDone); s < stages.size(); ++s) {
            if (opt.cancel && opt.cancel->load()) { stop = "cancelled"; halt = true; break; }
            if (opt.maxStages >= 0 && rep.stagesRunThisSession >= opt.maxStages) { stop = "max_stages"; halt = true; break; }
            auto o = runStage(cfg, dir, job, stages[s], opt.cancel);
            if (!o) return o.error();
            if (o->cancelled) { stop = "cancelled"; halt = true; break; }
            ++rep.stagesRunThisSession;
            LineageEntry e;
            if (o->failed) {
                StagedJobResult fr;
                fr.id = job.id;
                fr.status = "failed";
                fr.failure = o->failure;
                Json rec = jobResultToJson(fr);
                rec["schema"] = "midigenesis.staged-job";
                rec["budget"] = budgetToJson(job.budget);
                if (!o->guard.isNull()) rec["guard"] = o->guard;  // MG-671 guard_rejected
                auto sha = writeArtifact(dir, jobRel(job.id, "result.json"), rec.dump(1));
                if (!sha) return sha.error();
                e = appendEntry(cp, job.id, "job_failed", jobRel(job.id, "result.json"), sha.value());
                cp.jobs.push_back(fr);
            } else {
                if (!o->midi.empty())
                    if (auto st = midi::writeFileAtomic(join(dir, jobRel(job.id, "best.mid")), o->midi); !st) return st.error();
                auto sha = writeArtifact(dir, o->artifact, o->text);
                if (!sha) return sha.error();
                e = appendEntry(cp, job.id, campaignStageName(stages[s]), o->artifact, sha.value());
                if (stages[s] == CampaignStage::Finalize) cp.jobs.push_back(o->result);
            }
            if (auto st = writeCheckpoint(dir, cp); !st) return st.error();
            if (opt.onStage) opt.onStage(e);
            if (o->failed) break;
        }
    }
    const auto prog = progressOf(cp);
    bool allDone = true;
    for (const auto& job : cfg.jobs) { auto it = prog.find(job.id); if (it == prog.end() || !it->second.finished) allDone = false; }
    if (!halt && !allDone) stop = "incomplete";
    rep.stopReason = stop;
    rep.status = allDone ? "complete" : "interrupted";
    if (allDone) rep.stopReason = "complete";
    std::map<std::string, StagedJobResult> byId;
    for (const auto& r : cp.jobs) byId[r.id] = r;
    for (const auto& job : cfg.jobs) { auto it = byId.find(job.id); if (it != byId.end()) rep.jobs.push_back(it->second); }
    rep.lineage = cp.lineage;
    if (allDone) {
        bool anyComplete = std::any_of(cp.jobs.begin(), cp.jobs.end(), [](const StagedJobResult& r) { return r.status == "complete"; });
        if (anyComplete) {
            auto m = exportFinalists(dir, cfg.finalists);
            if (!m) return m.error();
            rep.finalists = m.value();
        }
    }
    Json rj = Json::object();
    rj["schema"] = "midigenesis.staged-campaign-report";
    rj["name"] = cfg.name;
    rj["status"] = rep.status;
    rj["stopReason"] = rep.stopReason;
    rj["resumed"] = rep.resumed;
    rj["stagesRunThisSession"] = rep.stagesRunThisSession;
    rj["sessions"] = cp.sessions;
    Json jobs = Json::array(); for (const auto& r : rep.jobs) jobs.push(jobResultToJson(r)); rj["jobs"] = jobs;
    rj["lineageHead"] = cp.lineage.empty() ? std::string() : cp.lineage.back().entrySha256;
    if (auto st = writeTextAtomic(join(dir, "campaign_report.json"), rj.dump(1), false); !st) return st.error();
    return rep;
}
}  // namespace

std::string campaignStageName(CampaignStage s) {
    switch (s) {
        case CampaignStage::Evolve: return "evolve";
        case CampaignStage::Critique: return "critique";
        case CampaignStage::Refine: return "refine";
        case CampaignStage::Finalize: return "finalize";
    }
    return "evolve";
}

const std::vector<CampaignStage>& campaignStages() {
    static const std::vector<CampaignStage> s = {CampaignStage::Evolve, CampaignStage::Critique, CampaignStage::Refine, CampaignStage::Finalize};
    return s;
}

// ---------------- config ----------------
Json stagedCampaignToJson(const StagedCampaignConfig& cfg) {
    Json j = Json::object();
    j["schema"] = kStagedCampaignSchema;
    j["version"] = kStagedCampaignVersion;
    j["name"] = cfg.name;
    j["finalists"] = cfg.finalists;
    Json ev = Json::object();
    ev["population"] = cfg.evolution.population;
    ev["generations"] = cfg.evolution.generations;
    ev["survivors"] = cfg.evolution.selection.survivors;
    ev["elites"] = cfg.evolution.selection.elites;
    ev["diversityWeight"] = cfg.evolution.selection.diversityWeight;
    ev["mutationRate"] = cfg.evolution.mutationRate;
    ev["crossoverRate"] = cfg.evolution.crossoverRate;
    ev["stagnationLimit"] = cfg.evolution.stagnationLimit;
    if (cfg.earlyNotes) ev["earlyNotes"] = *cfg.earlyNotes;  // MG-5404: only when named, so older campaigns keep their hash
    j["evolution"] = ev;
    Json jobs = Json::array();
    for (const auto& job : cfg.jobs) {
        Json o = Json::object();
        o["id"] = job.id;
        o["request"] = exporter::requestToJson(job.request);
        o["seed"] = static_cast<std::uint64_t>(job.seed);
        o["weightProfile"] = job.weightProfile;
        o["budget"] = budgetToJson(job.budget);
        if (job.recurrenceCeiling) o["theme"] = themeJson(*job.recurrenceCeiling);  // MG-671: only when set
        jobs.push(o);
    }
    j["jobs"] = jobs;
    if (!cfg.guard) j["guard"] = false;  // MG-671: only when off, so older configs keep their hash
    if (cfg.recurrenceCeiling) j["theme"] = themeJson(*cfg.recurrenceCeiling);
    return j;
}

Result<StagedCampaignConfig> stagedCampaignFromJson(const Json& j) {
    using R = Result<StagedCampaignConfig>;
    if (!j.isObject() || j["schema"].asString() != kStagedCampaignSchema) return R::fail("campaign.config_invalid", "not a staged campaign (schema)");
    if (j["version"].asInt() != kStagedCampaignVersion) return R::fail("campaign.config_invalid", "unsupported staged campaign version");
    if (!j["jobs"].isArray() || !j["evolution"].isObject()) return R::fail("campaign.config_invalid", "missing jobs or evolution");
    StagedCampaignConfig cfg;
    cfg.name = j["name"].asString();
    cfg.finalists = static_cast<int>(j["finalists"].asInt(3));
    const Json& ev = j["evolution"];
    cfg.earlyNotes.reset();  // MG-5404
    if (ev.contains("earlyNotes")) cfg.earlyNotes = static_cast<int>(ev["earlyNotes"].asInt(-1));
    cfg.evolution.population = static_cast<int>(ev["population"].asInt(20));
    cfg.evolution.generations = static_cast<int>(ev["generations"].asInt(10));
    cfg.evolution.selection.survivors = static_cast<int>(ev["survivors"].asInt(8));
    cfg.evolution.selection.elites = static_cast<int>(ev["elites"].asInt(2));
    cfg.evolution.selection.diversityWeight = ev["diversityWeight"].asDouble(0.3);
    cfg.evolution.mutationRate = ev["mutationRate"].asDouble(0.8);
    cfg.evolution.crossoverRate = ev["crossoverRate"].asDouble(0.3);
    cfg.evolution.stagnationLimit = static_cast<int>(ev["stagnationLimit"].asInt(3));
    for (const auto& o : j["jobs"].asArray()) {
        StagedJob job;
        job.id = o["id"].asString();
        job.request = exporter::requestFromJson(o["request"]);
        job.seed = static_cast<std::uint64_t>(o["seed"].asInt(1));
        job.weightProfile = o["weightProfile"].asString();
        const Json& b = o["budget"];
        job.budget.population = static_cast<int>(b["population"].asInt(0));
        job.budget.generations = static_cast<int>(b["generations"].asInt(0));
        job.budget.refineProposals = static_cast<int>(b["refineProposals"].asInt(40));
        job.budget.maxNotes = static_cast<std::size_t>(b["maxNotes"].asInt(200000));
        job.budget.wallSeconds = b["wallSeconds"].asDouble(0.0);
        auto jc = parseThemeCeiling(o["theme"], "job '" + job.id + "'");
        if (!jc) return R::fail("campaign.config_invalid", jc.error().message);
        job.recurrenceCeiling = jc.value();
        cfg.jobs.push_back(job);
    }
    if (j.contains("guard")) {
        if (!j["guard"].isBool()) return R::fail("campaign.config_invalid", "'guard' must be true or false");
        cfg.guard = j["guard"].asBool(true);
    }
    auto cc = parseThemeCeiling(j["theme"], "campaign");
    if (!cc) return R::fail("campaign.config_invalid", cc.error().message);
    cfg.recurrenceCeiling = cc.value();
    if (auto st = validateStagedCampaign(cfg); !st) return st.error();
    return cfg;
}

Status validateStagedCampaign(const StagedCampaignConfig& cfg) {
    auto bad = [](const std::string& m) { return Status::fail("campaign.config_invalid", m); };
    if (cfg.jobs.empty() || cfg.jobs.size() > static_cast<std::size_t>(kMaxJobs)) return bad("1..256 jobs are required");
    if (cfg.finalists < 1 || cfg.finalists > kMaxFinalists) return bad("finalists must be 1..64");
    if (cfg.evolution.population < 2 || cfg.evolution.generations < 1) return bad("evolution needs population >= 2 and generations >= 1");
    if (cfg.earlyNotes.value_or(0) < 0 || cfg.earlyNotes.value_or(0) > kEarlyNotesRule) return bad("evolution settings out of range");
    std::set<std::string> ids;
    for (const auto& job : cfg.jobs) {
        if (!safeId(job.id)) return bad("job id '" + job.id + "' must be 1-64 characters of [A-Za-z0-9._-]");
        if (!ids.insert(job.id).second) return bad("duplicate job id '" + job.id + "'");
        const auto& b = job.budget;
        if (b.population != 0 && (b.population < 2 || b.population > 256)) return bad("job '" + job.id + "': population must be 0 or 2..256");
        if (b.generations != 0 && (b.generations < 1 || b.generations > 1000)) return bad("job '" + job.id + "': generations must be 0 or 1..1000");
        if (b.refineProposals < 0 || b.refineProposals > kMaxCriticBudget) return bad("job '" + job.id + "': refineProposals must be 0..100000");
        if (b.maxNotes < 1 || b.maxNotes > 50'000'000) return bad("job '" + job.id + "': maxNotes must be 1..50000000");
        if (!(b.wallSeconds >= 0.0)) return bad("job '" + job.id + "': wallSeconds must be >= 0");
        if (auto wp = analysis::weightProfileFor(profileName(job)); !wp) {
            if (wp.error().code.rfind("range.", 0) == 0) return wp.error();  // MG-3706: no ungated range target
            return bad("job '" + job.id + "': unknown weight profile '" + profileName(job) + "'");
        }
        if (job.recurrenceCeiling && !(*job.recurrenceCeiling >= 0.0 && *job.recurrenceCeiling <= 1.0))
            return bad("job '" + job.id + "': theme.recurrenceCeiling must be in 0..1");
    }
    if (cfg.recurrenceCeiling && !(*cfg.recurrenceCeiling >= 0.0 && *cfg.recurrenceCeiling <= 1.0))
        return bad("campaign: theme.recurrenceCeiling must be in 0..1");
    return okStatus();
}

std::string stagedCampaignSha256(const StagedCampaignConfig& cfg) { return sha256Hex(stagedCampaignToJson(cfg).dump()); }

// ---------------- checkpoint ----------------
Result<StagedCheckpoint> loadStagedCheckpoint(const std::string& dir) {
    using R = Result<StagedCheckpoint>;
    auto corrupt = [](const std::string& why) { return R::fail("campaign.checkpoint_corrupt", "checkpoint rejected: " + why); };
    std::error_code ec;
    const std::string path = join(dir, "checkpoint.json");
    if (!fs::exists(pathFromUtf8(path), ec)) return R::fail("campaign.no_checkpoint", "no checkpoint.json in '" + dir + "'");
    auto text = readText(path, 64u * 1024u * 1024u);
    if (!text) return corrupt("unreadable");
    auto parsed = Json::parse(text.value());
    if (!parsed) return corrupt("not valid JSON (truncated?)");
    const Json j = parsed.value();
    if (!j.isObject() || j["schema"].asString() != kStagedCheckpointSchema) return corrupt("wrong schema");
    if (j["version"].asInt() != kStagedCampaignVersion) return corrupt("unsupported version");
    if (!j["lineage"].isArray() || !j["jobs"].isArray() || !j["configSha256"].isString()) return corrupt("missing fields");
    StagedCheckpoint cp;
    cp.configSha256 = j["configSha256"].asString();
    cp.operatorsVersion = j["operatorsVersion"].asString("");
    cp.sessions = static_cast<int>(j["sessions"].asInt());
    for (const auto& e : j["lineage"].asArray()) {
        LineageEntry x;
        x.seq = static_cast<int>(e["seq"].asInt());
        x.job = e["job"].asString();
        x.stage = e["stage"].asString();
        x.artifact = e["artifact"].asString();
        x.artifactSha256 = e["artifactSha256"].asString();
        x.parentSha256 = e["parentSha256"].asString();
        x.entrySha256 = e["entrySha256"].asString();
        cp.lineage.push_back(x);
    }
    for (const auto& r : j["jobs"].asArray()) cp.jobs.push_back(jobResultFromJson(r));
    const std::string stored = j["integritySha256"].asString();
    if (stored.empty() || sha256Hex(checkpointBody(cp).dump()) != stored) return corrupt("integrity hash mismatch (edited or damaged)");
    std::string parent;
    for (std::size_t i = 0; i < cp.lineage.size(); ++i) {
        const auto& e = cp.lineage[i];
        if (e.seq != static_cast<int>(i) + 1 || e.parentSha256 != parent || sha256Hex(entryBody(e).dump()) != e.entrySha256 || !safeId(e.job))
            return R::fail("campaign.lineage_broken", "lineage entry " + std::to_string(i + 1) + " does not chain to its parent");
        parent = e.entrySha256;
    }
    return cp;
}

// ---------------- run / resume ----------------
namespace {
// MG-1507: another operator set would write other notes than the stages already saved expect.
Status sameOperators(const StagedCheckpoint& cp) {
    if (cp.operatorsVersion == kMutationCatalogVersion) return okStatus();
    return Status::fail("campaign.operators_version",
                        "this campaign was started with " +
                            (cp.operatorsVersion.empty() ? std::string("an older set of variation operators") : "variation operators " + cp.operatorsVersion) +
                            ", which this version no longer has (it has " + kMutationCatalogVersion +
                            "); start the campaign again in a new folder; the songs made so far stay valid");
}
}  // namespace

Result<StagedReport> runStagedCampaign(const StagedCampaignConfig& given, const std::string& dir, const StagedOptions& opt) {
    if (auto st = validateStagedCampaign(given); !st) return st.error();
    StagedCampaignConfig cfg = given;
    std::error_code ec;
    if (fs::exists(pathFromUtf8(join(dir, "campaign.json")), ec) || ec) {  // MG-5404: the folder's campaign names the rule
        const auto json = readJsonFile(join(dir, "campaign.json"));
        const auto stored = json ? stagedCampaignFromJson(json.value()) : Result<StagedCampaignConfig>(json.error());
        if (!stored) return unreadCampaign(dir, stored.error());
        if (!cfg.earlyNotes) cfg.earlyNotes = stored.value().earlyNotes;
        if (cfg.earlyNotes.value_or(0) != stored.value().earlyNotes.value_or(0))
            return Result<StagedReport>::fail("campaign.config_mismatch", "the campaign in '" + dir + "' goes by another rule for early first notes; use a new directory");
    } else if (!cfg.earlyNotes) {  // a checkpoint alone tells whether it was started without a number; a new campaign gets today's
        const auto cp = loadStagedCheckpoint(dir);
        if (!cp || cp->configSha256 != stagedCampaignSha256(cfg)) cfg.earlyNotes = kEarlyNotesRule;
    }
    fs::create_directories(pathFromUtf8(dir), ec);
    const std::string sha = stagedCampaignSha256(cfg);
    StagedCheckpoint cp;
    bool resumed = false;
    if (fs::exists(pathFromUtf8(join(dir, "checkpoint.json")), ec)) {
        auto loaded = loadStagedCheckpoint(dir);
        if (!loaded) return loaded.error();
        if (loaded->configSha256 != sha) return Result<StagedReport>::fail("campaign.config_mismatch", "the checkpoint in '" + dir + "' belongs to a different campaign");
        if (auto st = sameOperators(loaded.value()); !st) return st.error();
        cp = loaded.value();
        resumed = true;
    } else {
        cp.configSha256 = sha;
        cp.operatorsVersion = kMutationCatalogVersion;
        if (auto st = writeTextAtomic(join(dir, "campaign.json"), stagedCampaignToJson(cfg).dump(1), false); !st) return st.error();
    }
    return execute(cfg, dir, std::move(cp), resumed, opt);
}

Result<StagedReport> resumeStagedCampaign(const std::string& dir, const StagedOptions& opt) {
    using R = Result<StagedReport>;
    auto j = readJsonFile(join(dir, "campaign.json"));
    if (!j) return R::fail("campaign.no_campaign", "no readable campaign.json in '" + dir + "'");
    auto cfg = stagedCampaignFromJson(j.value());
    if (!cfg) return cfg.error();
    auto cp = loadStagedCheckpoint(dir);
    if (!cp) return cp.error();
    if (cp->configSha256 != stagedCampaignSha256(cfg.value())) return R::fail("campaign.config_mismatch", "campaign.json does not match the checkpoint");
    if (auto st = sameOperators(cp.value()); !st) return st.error();
    return execute(cfg.value(), dir, cp.value(), true, opt);
}

// ---------------- finalists ----------------
Json finalistsToJson(const FinalistManifest& m) {
    Json j = Json::object();
    j["schema"] = kFinalistsSchema;
    j["version"] = kStagedCampaignVersion;
    j["configSha256"] = m.configSha256;
    j["note"] = m.note;
    Json arr = Json::array();
    for (const auto& f : m.finalists) {
        Json o = Json::object();
        o["rank"] = f.rank;
        o["job"] = f.job;
        o["score"] = f.score;
        o["midi"] = f.midi;
        o["midiSha256"] = f.midiSha256;
        o["lineageSeq"] = f.lineageSeq;
        arr.push(o);
    }
    j["finalists"] = arr;
    return j;
}

Result<FinalistManifest> exportFinalists(const std::string& dir, int k) {
    using R = Result<FinalistManifest>;
    if (k < 1 || k > kMaxFinalists) return R::fail("campaign.bad_config", "finalist count must be 1..64");
    auto cp = loadStagedCheckpoint(dir);
    if (!cp) return cp.error();
    std::vector<StagedJobResult> done;
    for (const auto& r : cp->jobs) if (r.status == "complete") done.push_back(r);
    if (done.empty()) return R::fail("campaign.no_finalists", "no completed job to export");
    std::stable_sort(done.begin(), done.end(), [](const StagedJobResult& a, const StagedJobResult& b) {
        if (a.finalScore != b.finalScore) return a.finalScore > b.finalScore;
        return a.id < b.id;
    });
    FinalistManifest m;
    m.configSha256 = cp->configSha256;
    m.note = "Ranked by composite metric score under each job's weight profile (descending, then job id); not a measure of musical quality.";
    std::error_code ec;
    fs::create_directories(pathFromUtf8(join(dir, "finalists")), ec);
    for (std::size_t i = 0; i < done.size() && static_cast<int>(i) < k; ++i) {
        const auto& r = done[i];
        auto bytes = readText(join(dir, jobRel(r.id, "best.mid")), 512u * 1024u * 1024u);
        if (!bytes || sha256Hex(bytes.value()) != r.bestMidiSha256)
            return R::fail("campaign.artifact_mismatch", "best.mid of job '" + r.id + "' is missing or differs from the checkpoint");
        Finalist f;
        f.rank = static_cast<int>(i) + 1;
        f.job = r.id;
        f.score = r.finalScore;
        f.midi = "finalists/" + std::to_string(f.rank) + "-" + r.id + ".mid";
        f.midiSha256 = r.bestMidiSha256;
        for (const auto& e : cp->lineage) if (e.job == r.id && e.stage == "finalize") f.lineageSeq = e.seq;
        const std::string& b = bytes.value();
        if (auto st = midi::writeFileAtomic(join(dir, f.midi), std::vector<std::uint8_t>(b.begin(), b.end())); !st) return st.error();
        m.finalists.push_back(f);
    }
    if (auto st = writeTextAtomic(join(dir, "finalists/finalists.json"), finalistsToJson(m).dump(1), false); !st) return st.error();
    return m;
}

}  // namespace mg::evo
