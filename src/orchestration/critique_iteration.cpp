// Critique iteration (MG-219). See include/midigenesis/orchestration/critique_iteration.h.
#include "midigenesis/orchestration/critique_iteration.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <optional>
#include <utility>

#include "midigenesis/ai/privacy.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

constexpr const char* kBasis =
    "These are measured symbolic deltas only: the finding load is the sum of |deviation| of the independent critic's findings on "
    "registered metrics (MG-216). A lower load means the material is closer to the typical values of those metrics; it is not "
    "a judgment of musical value. No audio was rendered or evaluated; accepted rounds are candidates for the user's own "
    "audition and approval.";

struct Measured {
    CriticReport report;
    IterationMeasure measure;
};

// MG-674: the instrument's verdict per brief field on one song (brief targets as the plan, the song as realised plan).
Result<Json> scoreVsBrief(const analysis::AdherenceTargets& brief, const Composition& song) {
    analysis::InstrumentPlan plan;
    plan.targets = brief;
    plan.realised = song;
    auto r = analysis::adherenceInstrumentJson(nullptr, plan, song);
    if (!r.ok()) return r.error();
    const Json& doc = r.value();
    return doc[std::string_view("score_vs_plan")];
}

bool stated(const analysis::AdherenceTargets& b, const std::string& field) {
    if (field == "tempo") return b.tempo.has_value();
    if (field == "metre") return b.metre.has_value();
    if (field == "key") return b.key.has_value();
    if (field == "length") return b.lengthBars.has_value();
    if (field == "sections") return b.sections.has_value();
    return false;
}

std::string fmt(double v) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.4f", v);
    return buf;
}

Json measureToJson(const IterationMeasure& m) {
    Json j = Json::object();
    j["findings"] = static_cast<std::int64_t>(m.findings);
    j["load"] = m.load;
    j["unknowns"] = static_cast<std::int64_t>(m.unknowns);
    j["revision"] = m.revision;
    return j;
}

}  // namespace

std::string iterationStopName(IterationStop s) {
    switch (s) {
        case IterationStop::None: return "none";
        case IterationStop::MaxRounds: return "max_rounds";
        case IterationStop::Stagnation: return "stagnation";
        case IterationStop::NoFindings: return "no_findings";
        case IterationStop::NoCandidate: return "no_candidate";
        case IterationStop::Budget: return "budget";
        case IterationStop::Time: return "time";
        case IterationStop::Cancelled: return "cancelled";
    }
    return "none";
}

double findingLoad(const CriticReport& report) {
    double load = 0;
    for (const auto& f : report.findings) load += std::abs(f.deviation);
    return load;
}

std::optional<std::string> validateIterationOptions(const IterationOptions& o) {
    if (o.maxRounds < 1 || o.maxRounds > kMaxIterationRounds) return "maxRounds must be 1..8";
    if (!std::isfinite(o.margin) || o.margin < 0) return "margin must be finite and >= 0";
    if (o.patience < 1 || o.patience > 3) return "patience must be 1..3";
    if (o.maxProviderCalls < 0 || o.maxProviderCalls > 8) return "maxProviderCalls must be 0..8";
    if (o.maxOutputTokens < 0 || o.maxOutputTokens > 16384) return "maxOutputTokens must be 0..16384";
    if (o.maxMillis < 0 || o.maxMillis > 600000) return "maxMillis must be 0..600000";
    if (o.revision.candidatesPerFinding < 1 || o.revision.candidatesPerFinding > kMaxRevisionCandidates) return "revision.candidatesPerFinding must be 1..8";
    if (o.revision.maxFindings < 1 || o.revision.maxFindings > kMaxRevisionFindings) return "revision.maxFindings must be 1..16";
    if (!std::isfinite(o.critic.flagThreshold) || o.critic.flagThreshold <= 0 || o.critic.flagThreshold > 1) return "critic.flagThreshold must be in (0, 1]";
    return std::nullopt;
}

std::string RecheckResult::message() const {
    std::string list;
    for (const auto& f : broken) list += (list.empty() ? "" : ", ") + f;
    return "the revision breaks satisfied brief constraint(s): " + list + "; nothing was committed";
}

Json RecheckResult::toJson() const {
    Json j = Json::object();
    Json fs = Json::array();
    for (const auto& f : fields) {
        Json o = Json::object();
        o["field"] = f.field;
        o["status"] = f.status;
        o["requested"] = f.requested;
        o["before"] = f.before;
        o["after"] = f.after;
        fs.push(o);
    }
    j["fields"] = fs;
    Json b = Json::array();
    for (const auto& f : broken) b.push(Json(f));
    j["broken"] = b;
    j["refused"] = refused();
    return j;
}

Result<RecheckResult> recheckBriefConstraints(const analysis::AdherenceTargets& brief, const Composition& before, const Composition& after) {
    auto b = scoreVsBrief(brief, before);
    if (!b.ok()) return b.error();
    auto a = scoreVsBrief(brief, after);
    if (!a.ok()) return a.error();
    const Json& sb = b.value();
    const Json& sa = a.value();
    RecheckResult out;
    for (const char* field : {"tempo", "metre", "key", "length", "sections"}) {
        BriefFieldStatus s;
        s.field = field;
        const Json& fb = sb[std::string_view(field)];
        const Json& fa = sa[std::string_view(field)];
        s.requested = fb["requested"].isString() ? fb["requested"].asString() : "";
        s.before = fb["actual"].isString() ? fb["actual"].asString() : "";
        s.after = fa["actual"].isString() ? fa["actual"].asString() : "";
        if (!stated(brief, field) || !fb["pass"].isBool() || !fa["pass"].isBool()) {
            s.status = "not_stated";
        } else {
            const bool was = fb["pass"].asBool(), is = fa["pass"].asBool();
            s.status = was ? (is ? "kept" : "broken") : (is ? "fixed" : "unsatisfied_before");
        }
        if (s.status == "broken") out.broken.push_back(s.field);
        out.fields.push_back(std::move(s));
    }
    return out;
}

Status recheckGate(const analysis::AdherenceTargets& brief, const Composition& before, const Composition& after) {
    auto r = recheckBriefConstraints(brief, before, after);
    if (!r.ok()) return r.error();
    if (r.value().refused()) return Error{kRecheckBrokenCode, r.value().message()};
    return okStatus();
}

IterationResult iterateCritique(const Snapshot& snapshot, const IterationOptions& o, const std::atomic<bool>* cancel) {
    IterationResult out;
    out.basis = kBasis;
    out.baseSequence = snapshot.sequence;
    out.baseRevision = snapshot.contentRevision;
    if (auto bad = validateIterationOptions(o)) {
        out.error = "orch.iter.bad_request: " + *bad;
        return out;
    }
    const auto t0 = std::chrono::steady_clock::now();
    auto elapsedMs = [&] { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count(); };
    const bool providerMode = o.provider != nullptr;
    auto budgetSpent = [&] { return out.providerCalls >= o.maxProviderCalls || out.outputTokens >= o.maxOutputTokens; };

    auto measure = [&](const mgl::Project& p) {
        RoleContext ctx;
        ctx.seed = o.seed;
        ctx.model = o.model;
        std::optional<ai::SongScopedProvider> scoped;  // MG-611/MG-179: the privacy layer withholds this song's track names
        if (providerMode && !budgetSpent()) {
            ctx.provider = &scoped.emplace(*o.provider, p.score);
            ctx.budget.maxCalls = 1;
            ctx.budget.maxOutputTokens = static_cast<int>(std::min<std::int64_t>(ctx.budget.maxOutputTokens, o.maxOutputTokens - out.outputTokens));
        }
        CriticInput in;
        in.score = p.score;
        in.constraints = snapshot.constraints;
        Measured m{critique(in, o.critic, ctx), {}};
        out.providerCalls += m.report.provenance.calls;
        if (m.report.provenance.usage.reported) out.outputTokens += m.report.provenance.usage.outputTokens;
        out.provenance.push_back(m.report.provenance);
        m.measure.findings = m.report.findings.size();
        m.measure.load = findingLoad(m.report);
        m.measure.unknowns = m.report.unknowns.size();
        m.measure.revision = mgl::revisionOf(p);
        return m;
    };

    mgl::Project current = snapshot.project;
    Measured cur = measure(current);
    out.initial = cur.measure;
    int stagnant = 0;
    auto stop = [&](IterationStop s, std::string detail) {
        out.stop = s;
        out.stopDetail = std::move(detail);
    };
    for (int r = 1;; ++r) {
        if (cancel && cancel->load()) {
            stop(IterationStop::Cancelled, "cancelled before round " + std::to_string(r));
            break;
        }
        if (o.maxMillis > 0 && elapsedMs() > o.maxMillis) {
            stop(IterationStop::Time, "time budget of " + std::to_string(o.maxMillis) + " ms reached before round " + std::to_string(r));
            break;
        }
        if (!cur.report.error.empty() || cur.report.findings.empty()) {
            stop(IterationStop::NoFindings, cur.report.error.empty() ? "the critic reports no finding" : cur.report.error);
            break;
        }
        if (providerMode && budgetSpent()) {
            stop(IterationStop::Budget, "provider budget spent (" + std::to_string(out.providerCalls) + " calls, " + std::to_string(out.outputTokens) +
                                            " output tokens)");
            break;
        }
        if (r > o.maxRounds) {
            stop(IterationStop::MaxRounds, std::to_string(o.maxRounds) + " round(s) run");
            break;
        }
        const Snapshot snap = buildSnapshot(current, snapshot.constraints, snapshot.sequence, snapshot.parent);
        RoleContext rctx;
        rctx.seed = o.seed + 100000ULL * static_cast<std::uint64_t>(r);
        const auto rev = proposeRevisions(snap, cur.report, o.revision, rctx);
        if (!rev.ok() || rev.candidates.empty()) {
            stop(IterationStop::NoCandidate, rev.ok() ? std::string("no revision candidate") : rev.error.code + ": " + rev.error.message);
            break;
        }
        const auto& cand = rev.candidates.front();
        IterationRound round;
        round.index = r;
        round.before = cur.measure;
        round.findingId = cand.findingId;
        round.metric = cand.metric;
        round.track = cand.track;
        round.bar = cand.bar;
        round.bars = cand.bars;
        round.seed = cand.seed;
        round.deviationBefore = cand.deviationBefore;
        round.deviationAfter = cand.deviationAfter;
        round.objectiveBefore = cand.objectiveBefore;
        round.objectiveAfter = cand.objectiveAfter;
        round.notesAdded = cand.notesAdded;
        round.notesRemoved = cand.notesRemoved;
        round.notesModified = cand.notesModified;
        round.transaction = cand.transaction;
        mgl::Project next = current;
        auto tx = cand.transaction;
        tx.baseRevision = mgl::revisionOf(next);
        const auto receipt = mgl::applyTransaction(next, tx);
        if (!receipt.ok) {
            round.after = cur.measure;
            round.reason = "rejected: the patch could not be applied";
            ++stagnant;
        } else {
            Measured after = measure(next);
            round.after = after.measure;
            std::string broken;  // MG-674: the re-check gate runs before a round can be accepted
            if (o.brief) {
                auto rc = recheckBriefConstraints(*o.brief, current.score, next.score);
                if (rc.ok()) {
                    round.recheck = rc.value().toJson();
                    for (const auto& f : rc.value().broken) broken += (broken.empty() ? "" : ", ") + f;
                } else {
                    broken = "re-check failed (" + rc.error().code + ")";
                }
            }
            const double drop = cur.measure.load - after.measure.load;
            const std::string loads = "finding load " + fmt(cur.measure.load) + " -> " + fmt(after.measure.load) + ", findings " +
                                      std::to_string(cur.measure.findings) + " -> " + std::to_string(after.measure.findings);
            if (!broken.empty()) {
                round.reason = "rejected, rolled back: recheck: breaks " + broken;
                ++stagnant;
            } else if (after.report.error.empty() && after.measure.load <= cur.measure.load - o.margin && after.measure.findings <= cur.measure.findings) {
                round.accepted = true;
                round.reason = "accepted: " + loads + " (drop " + fmt(drop) + " >= margin " + fmt(o.margin) + ")";
                current = std::move(next);
                cur = std::move(after);
                stagnant = 0;
                out.acceptedRounds.push_back(r);
            } else {
                round.reason = "rejected, rolled back: " + loads +
                               (after.measure.findings > cur.measure.findings ? " (more findings)" : " (drop below margin " + fmt(o.margin) + ")");
                ++stagnant;
            }
        }
        out.rounds.push_back(std::move(round));
        if (stagnant >= o.patience) {
            stop(IterationStop::Stagnation, std::to_string(stagnant) + " consecutive rejected round(s)");
            break;
        }
    }
    out.final = cur.measure;
    return out;
}

IterationProposal iterationProposal(const Snapshot& snapshot, const IterationResult& result, int round) {
    IterationProposal out;
    if (round < 1 || std::find(result.acceptedRounds.begin(), result.acceptedRounds.end(), round) == result.acceptedRounds.end()) {
        out.error = "orch.iter.bad_round";
        return out;
    }
    if (snapshot.contentRevision != result.baseRevision) {
        out.error = "orch.iter.not_reproducible";
        return out;
    }
    auto req = requestOn(snapshot, kRevisionSpecialistRole, ChangeKind::Transaction);
    std::string rounds;
    for (int k : result.acceptedRounds) {
        if (k > round) break;
        for (const auto& op : result.rounds[static_cast<std::size_t>(k - 1)].transaction.ops) req.transaction.ops.push_back(op);
        rounds += (rounds.empty() ? "" : ", ") + std::to_string(k);
    }
    req.transaction.baseRevision = snapshot.contentRevision;
    const auto& target = result.rounds[static_cast<std::size_t>(round - 1)];
    req.rationale = "critique iteration up to round " + std::to_string(round) + " (accepted rounds " + rounds + "): finding load " +
                    fmt(result.initial.load) + " -> " + fmt(target.after.load) + " (measured symbolic delta, not a quality judgment)";
    const auto dry = detail::dryRun(snapshot.project, req.transaction);
    if (!dry.ok || mgl::revisionOf(dry.project) != target.after.revision) {
        out.error = "orch.iter.not_reproducible";
        return out;
    }
    out.request = std::move(req);
    return out;
}

Json iterationResultToJson(const IterationResult& r) {
    Json j = Json::object();
    j["initial"] = measureToJson(r.initial);
    j["final"] = measureToJson(r.final);
    j["stop"] = iterationStopName(r.stop);
    j["stop_detail"] = r.stopDetail;
    j["provider_calls"] = r.providerCalls;
    j["output_tokens"] = r.outputTokens;
    j["basis"] = r.basis;
    j["error"] = r.error;
    j["base_sequence"] = static_cast<std::int64_t>(r.baseSequence);
    j["base_revision"] = r.baseRevision;
    Json acc = Json::array();
    for (int k : r.acceptedRounds) acc.push(k);
    j["accepted_rounds"] = acc;
    Json rounds = Json::array();
    for (const auto& x : r.rounds) {
        Json o = Json::object();
        o["index"] = x.index;
        o["before"] = measureToJson(x.before);
        o["after"] = measureToJson(x.after);
        o["finding"] = x.findingId;
        o["metric"] = x.metric;
        o["track"] = x.track;
        o["bar"] = x.bar;
        o["bars"] = x.bars;
        o["seed"] = static_cast<std::int64_t>(x.seed);
        o["deviation_before"] = x.deviationBefore;
        o["deviation_after"] = x.deviationAfter;
        Json ob = Json::object(), oa = Json::object();
        for (const auto& [k, v] : x.objectiveBefore) ob[k] = v;
        for (const auto& [k, v] : x.objectiveAfter) oa[k] = v;
        o["objectives_before"] = ob;
        o["objectives_after"] = oa;
        o["notes_added"] = x.notesAdded;
        o["notes_removed"] = x.notesRemoved;
        o["notes_modified"] = x.notesModified;
        o["transaction"] = mgl::transactionToJson(x.transaction);
        o["accepted"] = x.accepted;
        o["reason"] = x.reason;
        if (!x.recheck.isNull()) o["recheck"] = x.recheck;
        rounds.push(o);
    }
    j["rounds"] = rounds;
    Json prov = Json::array();
    for (const auto& p : r.provenance) prov.push(p.label());
    j["provenance"] = prov;
    return j;
}

}  // namespace mg::orch
