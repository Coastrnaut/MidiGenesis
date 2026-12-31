// MG-682 (R6-037): located repair and resample revision arms at matched evaluation budget. Core module: no Qt, no I/O,
// no threads.
#include "midigenesis/orchestration/revision_arms.h"

#include <algorithm>
#include <tuple>

#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/engine_coverage.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/critique_iteration.h"
#include "midigenesis/orchestration/lock_check.h"

namespace mg::orch {
namespace {

struct Span {
    Tick s0 = 0, s1 = 0;
};

Result<Span> spanOf(const LocatedConstraint& c, const mgl::Document& plan) {
    if (c.fromBar < 1 || c.toBar < c.fromBar) return Result<Span>::fail("revision.bad_constraint", "bars must satisfy 1 <= from <= to");
    const mgl::TimelineResult tl = mgl::buildTimeline(plan);
    if (!tl.ok()) return Result<Span>::fail("revision.timeline", "the plan has no valid timeline");
    auto a = tl.timeline->barStart(c.fromBar);
    auto b = tl.timeline->barStart(c.toBar + 1);
    if (!a.ok() || !b.ok()) return Result<Span>::fail("revision.bad_constraint", "the bars lie outside the plan");
    return Span{a.value(), b.value()};
}

const Track* trackOf(const Composition& song, const std::string& name) {
    for (const auto& t : song.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

std::string firstErrorCode(const std::vector<mgl::Diagnostic>& ds) {
    for (const auto& d : ds)
        if (d.severity == mgl::Severity::Error) return d.code;
    return "refused";
}

// MG-4158: the plan must describe the start's time (resolution, tempos, metres), or no round can be placed in it.
bool sameTime(const TimeMap& a, const TimeMap& b) {
    const auto &ta = a.tempos(), &tb = b.tempos();
    const auto &ma = a.meters(), &mb = b.meters();
    return a.ppq() == b.ppq() &&
           std::equal(ta.begin(), ta.end(), tb.begin(), tb.end(),
                      [](const TempoChange& x, const TempoChange& y) { return x.tick == y.tick && x.microsPerQuarter == y.microsPerQuarter; }) &&
           std::equal(ma.begin(), ma.end(), mb.begin(), mb.end(),
                      [](const MeterChange& x, const MeterChange& y) { return x.bar == y.bar && x.numerator == y.numerator && x.denominator == y.denominator; });
}

// MG-4158: sha256 over every note of every track but `track` (the resample arm may change only that one).
std::string otherPartsHash(const Composition& song, const std::string& track) {
    std::vector<std::string> rows;
    for (const auto& t : song.tracks) {
        if (t.name == track) continue;
        for (const Note& n : t.notes)
            rows.push_back(t.name + "|" + std::to_string(n.id) + "|" + std::to_string(n.start) + "|" + std::to_string(n.duration) + "|" +
                           std::to_string(n.pitch) + "|" + std::to_string(n.velocity) + "|" + std::to_string(static_cast<int>(n.articulation)) +
                           "|" + (n.locked ? "1" : "0") + "|" + n.motifId);
    }
    std::sort(rows.begin(), rows.end());
    std::string all;
    for (const auto& r : rows) all += r + "\n";
    return sha256Hex(all);
}

// MG-4158: the resample candidate: the start with the unlocked notes of `track` replaced by that track's notes in `made`
// (new numbers from the start's counter); the track's bars now all come from the plan's engines.
mgl::Project takeTrack(const mgl::Project& start, const Composition& made, const std::string& track) {
    mgl::Project p = start;
    Track* t = nullptr;
    for (auto& x : p.score.tracks)
        if (x.name == track) t = &x;
    const Track* from = trackOf(made, track);
    if (!t || !from) return p;
    std::erase_if(t->notes, [](const Note& n) { return !n.locked; });
    for (Note n : from->notes) {
        n.id = p.score.allocateId();
        n.locked = false;
        t->notes.push_back(std::move(n));
    }
    t->sortEvents();
    mgl::setEngineBars(p.plan, p.score, *t, mgl::plannedEngineBars(p.plan, track));
    return p;
}

}  // namespace

std::string revisionArmName(RevisionArm a) { return a == RevisionArm::LocatedRepair ? "located_repair" : "resample"; }

Result<int> constraintDistance(const LocatedConstraint& c, const mgl::Document& plan, const Composition& song) {
    if (c.kind != "max_pitch" && c.kind != "min_pitch" && c.kind != "note_count")
        return Result<int>::fail("revision.bad_constraint", "unknown constraint kind '" + c.kind + "'");
    if ((c.kind != "note_count" && (c.bound < 0 || c.bound > 127)) || (c.kind == "note_count" && (c.lo < 0 || c.hi < c.lo)))
        return Result<int>::fail("revision.bad_constraint", "bad bound");
    auto span = spanOf(c, plan);
    if (!span.ok()) return span.error();
    const Track* t = trackOf(song, c.track);
    if (!t) return Result<int>::fail("revision.bad_constraint", "the song has no track '" + c.track + "'");
    const OwnedBars bars = ownedBars(song, span.value().s0, span.value().s1);  // MG-5404: a repair writes these notes
    int offending = 0, onsets = 0;
    for (const Note& n : t->notes) {
        if (!bars.contains(n)) continue;
        ++onsets;
        if ((c.kind == "max_pitch" && n.pitch > c.bound) || (c.kind == "min_pitch" && n.pitch < c.bound)) ++offending;
    }
    if (c.kind == "note_count") return std::max({0, c.lo - onsets, onsets - c.hi});
    return offending;
}

Result<std::string> spanHash(const LocatedConstraint& c, const mgl::Document& plan, const Composition& song) {
    auto span = spanOf(c, plan);
    if (!span.ok()) return span.error();
    const OwnedBars bars = ownedBars(song, span.value().s0, span.value().s1);  // MG-5404
    std::vector<std::string> rows;
    for (const auto& t : song.tracks)
        for (const Note& n : t.notes) {
            if (t.name == c.track && bars.contains(n)) continue;
            rows.push_back(t.name + "|" + std::to_string(n.start) + "|" + std::to_string(n.duration) + "|" + std::to_string(n.pitch) + "|" +
                           std::to_string(n.velocity) + "|" + std::to_string(static_cast<int>(n.articulation)) + "|" + (n.locked ? "1" : "0") +
                           "|" + n.motifId);
        }
    std::sort(rows.begin(), rows.end());
    std::string all;
    for (const auto& r : rows) all += r + "\n";
    return sha256Hex(all);
}

std::optional<std::string> validateArmOptions(const ArmOptions& o) {
    if (o.rounds < 1 || o.rounds > kMaxArmRounds) return "the round limit must be 1.." + std::to_string(kMaxArmRounds) + ", got " + std::to_string(o.rounds);
    return std::nullopt;
}

Json ArmRecord::json() const {
    JsonObject o;
    o["schema"] = Json(kRevisionArmSchema);
    o["arm"] = Json(arm);
    o["case"] = Json(caseId);
    o["budget"] = Json(budget);
    o["rounds_run"] = Json(roundsRun);
    o["evaluations"] = Json(evaluations);
    o["unused_rounds"] = Json(unusedRounds);
    o["initial_distance"] = Json(initialDistance);
    o["final_distance"] = Json(finalDistance);
    o["satisfied"] = Json(satisfied);
    o["refused"] = Json(refused);
    JsonArray rs;
    for (const auto& r : rounds) {
        JsonObject j;
        j["index"] = Json(r.index);
        j["seed"] = Json(static_cast<std::int64_t>(r.seed));
        j["distance"] = Json(r.distance);
        j["satisfied"] = Json(r.satisfied);
        j["accepted"] = Json(r.accepted);
        j["refusal"] = Json(r.refusal);
        j["recheck"] = r.recheck;
        j["hash_before"] = Json(r.hashBefore);
        j["hash_after"] = Json(r.hashAfter);
        Json round(std::move(j));
        gen::addEngineSwapList(round, r.engineSwaps);
        rs.push_back(std::move(round));
    }
    o["rounds"] = Json(std::move(rs));
    JsonArray cv;
    for (int d : curve) cv.push_back(Json(d));
    o["curve"] = Json(std::move(cv));
    return Json(std::move(o));
}

Result<ArmRecord> runArm(RevisionArm arm, const std::string& caseId, const mgl::Project& start, const LocatedConstraint& c,
                         const ArmOptions& o) {
    if (auto bad = validateArmOptions(o)) return Result<ArmRecord>::fail("revision.bad_options", *bad);
    const mgl::Document& plan = start.plan;
    const Composition& initial = start.score;  // MG-4158: the person's song, not a new realisation of the plan
    auto d0 = constraintDistance(c, plan, initial);
    if (!d0.ok()) return d0.error();
    if (std::none_of(plan.tracks.begin(), plan.tracks.end(), [&](const mgl::TrackStmt& t) { return t.name == c.track; }))
        return Result<ArmRecord>::fail("revision.start_mismatch", "the plan has no track '" + c.track + "'; the song's part does not come from this plan");
    if (const mgl::TimelineResult tl = mgl::buildTimeline(plan); !tl.ok() || !sameTime(tl.timeline->timeMap(), initial.timeMap))
        return Result<ArmRecord>::fail("revision.start_mismatch",
                                       "the song's resolution, tempo or metre no longer agree with the plan; nothing was revised");
    const gen::PadBassGuard guard = gen::padBassGuardOf(initial);  // MG-1544: the song's own setting

    ArmRecord rec;
    rec.arm = revisionArmName(arm);
    rec.caseId = caseId;
    rec.budget = o.rounds;
    rec.initialDistance = rec.finalDistance = d0.value();
    rec.satisfied = d0.value() == 0;
    mgl::Project best = start;
    int bestDistance = d0.value();

    if (arm == RevisionArm::LocatedRepair) {  // dry run: the track must play with an engine in every located bar
        mgl::Project probe = best;
        mgl::Transaction tx;
        tx.baseRevision = mgl::revisionOf(probe);
        mgl::TxOp op;
        op.kind = mgl::TxOpKind::RegeneratePhrase;
        op.track = c.track;
        op.from = c.fromBar;
        op.to = c.toBar;
        op.seed = o.seedBase;
        tx.ops.push_back(op);
        const mgl::TxReceipt r = mgl::applyTransaction(probe, tx);
        if (!r.ok) {
            rec.refused = "not_located:" + firstErrorCode(r.diagnostics);
            rec.unusedRounds = o.rounds;
            rec.best = std::move(best);
            return rec;
        }
    }

    for (int i = 1; i <= o.rounds; ++i) {
        if (o.stopOnSatisfied && bestDistance == 0) break;
        ArmRound round;
        round.index = i;
        round.seed = o.seedBase + static_cast<std::uint64_t>(i);
        std::optional<mgl::Project> cand;
        if (arm == RevisionArm::LocatedRepair) {
            mgl::Project p = best;
            mgl::Transaction tx;
            tx.baseRevision = mgl::revisionOf(p);
            mgl::TxOp op;
            op.kind = mgl::TxOpKind::RegeneratePhrase;
            op.track = c.track;
            op.from = c.fromBar;
            op.to = c.toBar;
            op.seed = round.seed;
            tx.ops.push_back(op);
            const mgl::TxReceipt r = mgl::applyTransaction(p, tx);
            round.engineSwaps = r.engineSwaps;
            if (r.ok) cand = std::move(p);
            else round.refusal = "tx:" + firstErrorCode(r.diagnostics);
        } else {
            mgl::CompileOptions rc;
            rc.seed = round.seed;
            rc.guardPadBass = guard.on;
            rc.oneNoteRiff = guard.oneNoteRiff;
            const mgl::CompileResult res = mgl::compile(plan, rc);
            if (res.ok()) {
                cand = takeTrack(best, *res.composition, c.track);  // MG-4158: only the located part
                for (auto& s : mgl::engineSwaps(res))
                    if (s.track == c.track) round.engineSwaps.push_back(std::move(s));
            }
            else round.refusal = "compile:" + firstErrorCode(res.diagnostics);
        }
        if (cand) {
            if (o.candidateHook) o.candidateHook(cand->score);
            if (arm == RevisionArm::LocatedRepair) {
                auto hb = spanHash(c, plan, best.score), ha = spanHash(c, plan, cand->score);
                round.hashBefore = hb.ok() ? hb.value() : std::string();
                round.hashAfter = ha.ok() ? ha.value() : std::string();
                if (round.hashBefore.empty() || round.hashBefore != round.hashAfter) round.refusal = "span_leak";
            } else if (otherPartsHash(best.score, c.track) != otherPartsHash(cand->score, c.track)) {
                round.refusal = "part_leak";
            }
            // MG-4158: the start's locks hold for every candidate (locked notes, tracks, sections, region locks, heard as before).
            if (round.refusal.empty() && !checkLocksBeforeSaving(initial, cand->score).ok()) round.refusal = "locked";
            auto dist = constraintDistance(c, plan, cand->score);
            if (dist.ok()) {
                round.distance = dist.value();
                round.satisfied = dist.value() == 0;
            }
            if (round.refusal.empty() && o.brief) {
                auto rc = recheckBriefConstraints(*o.brief, initial, cand->score, o.keyRecheck);  // MG-4237
                if (!rc.ok()) round.refusal = "recheck:" + rc.error().code;
                else {
                    round.recheck = rc.value().toJson();
                    if (rc.value().refused()) {
                        round.refusal = "recheck_broken";
                        round.hint = rc.value().hint;  // MG-4237: never serialised
                    }
                }
            }
            if (round.refusal.empty() && dist.ok() && dist.value() < bestDistance) {
                round.accepted = true;
                bestDistance = dist.value();
                best = std::move(*cand);
            }
        }
        rec.rounds.push_back(std::move(round));
        rec.curve.push_back(bestDistance);
    }
    rec.roundsRun = static_cast<int>(rec.rounds.size());
    rec.evaluations = rec.roundsRun;
    rec.unusedRounds = o.rounds - rec.roundsRun;
    rec.finalDistance = bestDistance;
    rec.satisfied = bestDistance == 0;
    rec.best = std::move(best);
    return rec;
}

Result<LocatedConstraint> locatedConstraintFromJson(const Json& j) {
    auto bad = [](const std::string& why) { return Result<LocatedConstraint>::fail("revision.constraint_json", why); };
    if (!j.isObject()) return bad("the constraint must be a JSON object");
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (k != "track" && k != "from_bar" && k != "to_bar" && k != "kind" && k != "bound" && k != "lo" && k != "hi")
            return bad("unknown field '" + k + "'");
    }
    if (!j["track"].isString() || !j["kind"].isString()) return bad("track and kind must be strings");
    for (const char* k : {"from_bar", "to_bar"})
        if (!j[k].isInt()) return bad(std::string(k) + " must be a whole number");
    for (const char* k : {"from_bar", "to_bar", "bound", "lo", "hi"})
        if (j[k].isInt() && (j[k].asInt() < -1000000 || j[k].asInt() > 1000000)) return bad(std::string(k) + " is out of range");
    LocatedConstraint c;
    c.track = j["track"].asString();
    c.kind = j["kind"].asString();
    c.fromBar = static_cast<int>(j["from_bar"].asInt());
    c.toBar = static_cast<int>(j["to_bar"].asInt());
    if (c.kind == "note_count") {
        if (!j["lo"].isInt() || !j["hi"].isInt() || j.contains("bound")) return bad("note_count takes whole numbers lo and hi and no bound");
        c.lo = static_cast<int>(j["lo"].asInt());
        c.hi = static_cast<int>(j["hi"].asInt());
    } else {
        if (!j["bound"].isInt() || j.contains("lo") || j.contains("hi")) return bad("a pitch kind takes a whole number bound and no lo or hi");
        c.bound = static_cast<int>(j["bound"].asInt());
    }
    return c;
}

Result<Json> compareArms(const ArmRecord& a, const ArmRecord& b) {
    if (a.caseId != b.caseId) return Result<Json>::fail("revision.case_mismatch", "the records are for different cases: " + a.caseId + ", " + b.caseId);
    if (a.budget != b.budget || a.evaluations != b.evaluations)
        return Result<Json>::fail("revision.budget_mismatch", "the arms ran at different budgets: " + std::to_string(a.budget) + "/" +
                                                                   std::to_string(a.evaluations) + " vs " + std::to_string(b.budget) + "/" +
                                                                   std::to_string(b.evaluations));
    JsonObject o;
    o["case"] = Json(a.caseId);
    o["budget"] = Json(a.budget);
    JsonObject curves;
    for (const ArmRecord* r : {&a, &b}) {
        JsonArray cv;
        for (int d : r->curve) cv.push_back(Json(d));
        curves[r->arm] = Json(std::move(cv));
    }
    o["curves"] = Json(std::move(curves));
    return Json(std::move(o));
}

}  // namespace mg::orch
