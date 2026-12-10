// Revision specialist role (MG-217). See include/midigenesis/orchestration/revision_specialist.h.
// Patches are typed MGL transactions defined by the project (MG-159 regenerate_phrase) applied through the MG-202
// approval path; variants are compared with the MG-274 Pareto ranking (Deb et al. 2002, register S111, as cited by
// MG-274). No external source is needed for the revision policy itself; thresholds are documented defaults.
#include "midigenesis/orchestration/revision_specialist.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <tuple>

#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/metric_registry.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

std::string fmt2(double x) {
    const double r = std::round(x * 100.0) / 100.0;
    std::string s = std::to_string(std::abs(r));
    s = s.substr(0, s.find('.') + 3);
    return (r < 0 ? "-" : "") + s;
}

std::map<std::string, double> objectiveValues(const std::vector<analysis::Objective>& objs, const std::vector<analysis::MetricValue>& values) {
    std::map<std::string, double> out;
    for (const auto& o : objs) {
        auto it = std::find_if(values.begin(), values.end(), [&](const analysis::MetricValue& v) { return v.id == o.metricId; });
        if (auto v = analysis::objectiveValue(o, it == values.end() ? nullptr : &*it)) out[o.metricId] = round4(*v);
    }
    return out;
}

double jaccardDistance(const std::vector<Note>& a, const std::vector<Note>& b) {
    std::set<std::pair<Tick, int>> ea, eb;
    for (const auto& n : a) ea.insert({n.start, n.pitch});
    for (const auto& n : b) eb.insert({n.start, n.pitch});
    std::set<std::pair<Tick, int>> u = ea;
    u.insert(eb.begin(), eb.end());
    if (u.empty()) return 0.0;
    std::size_t inter = 0;
    for (const auto& x : ea) inter += eb.count(x);
    return 1.0 - static_cast<double>(inter) / static_cast<double>(u.size());
}

}  // namespace

RevisionResult proposeRevisions(const Snapshot& snapshot, const CriticReport& critique, const RevisionRequest& request, const RoleContext& ctx) {
    RevisionResult out;
    out.provenance.role = kRevisionSpecialistRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = RevisionError{std::move(code), std::move(message)};
        return out;
    };
    if (!critique.error.empty()) return fail("orch.revision.bad_request", "the critique failed (" + critique.error + ")");
    if (request.maxFindings < 1 || request.maxFindings > kMaxRevisionFindings) return fail("orch.revision.bad_request", "maxFindings must be 1..16");
    if (request.candidatesPerFinding < 1 || request.candidatesPerFinding > kMaxRevisionCandidates)
        return fail("orch.revision.bad_request", "candidatesPerFinding must be 1..8");
    const auto& cs = request.constraints;
    if (!(cs.maxRegression >= 0) || !std::isfinite(cs.maxRegression)) return fail("orch.revision.bad_request", "maxRegression must be a finite value >= 0");
    // objectives
    if (cs.objectives.empty()) {
        for (const auto& m : critique.metrics)
            if (const auto* spec = analysis::findMetricSpec(m)) {
                analysis::Objective o;
                o.metricId = m;
                o.sense = analysis::ObjectiveSense::Target;
                o.low = spec->targetLow;
                o.high = spec->targetHigh;
                out.objectives.push_back(o);
            }
    } else {
        for (const auto& o : cs.objectives) {
            if (!analysis::findMetricSpec(o.metricId)) return fail("orch.revision.bad_request", "objective metric '" + o.metricId + "' is not registered");
            if (o.sense == analysis::ObjectiveSense::Target && !(o.low >= 0 && o.low <= o.high && o.high <= 1))
                return fail("orch.revision.bad_request", "objective '" + o.metricId + "' needs 0 <= low <= high <= 1");
            if (!(o.weight >= 0) || !std::isfinite(o.weight)) return fail("orch.revision.bad_request", "objective weights must be finite and >= 0");
        }
        out.objectives = cs.objectives;
    }
    if (critique.findings.empty()) return fail("orch.revision.no_findings", "the critique has no finding to revise");
    // findings to work on
    std::vector<const CriticFinding*> work;
    if (!request.findings.empty()) {
        for (const auto& id : request.findings) {
            auto it = std::find_if(critique.findings.begin(), critique.findings.end(), [&](const CriticFinding& f) { return f.id == id; });
            if (it == critique.findings.end()) return fail("orch.revision.bad_request", "the critique has no finding '" + id + "'");
            work.push_back(&*it);
        }
    } else {
        // the most severe findings that have a bar window (the critique is ordered by severity); track-wide ones are
        // listed as skipped and do not use up the bound
        for (const auto& f : critique.findings) {
            if (f.kind == "track") {
                out.skipped.push_back({f.id, "", "a track-wide finding has no bar window for a minimal patch"});
                continue;
            }
            if (work.size() < request.maxFindings) work.push_back(&f);
        }
    }
    if (work.size() > request.maxFindings) work.resize(request.maxFindings);

    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    const auto baseValues = analysis::computeAllMetrics(c);
    const auto before = objectiveValues(out.objectives, baseValues);
    const auto planSecs = detail::planSections(base.plan);
    auto skip = [&](const CriticFinding& f, std::string why) { out.skipped.push_back({f.id, "", std::move(why)}); };

    for (std::size_t fi = 0; fi < work.size(); ++fi) {
        const CriticFinding& f = *work[fi];
        if (f.kind == "track") {
            skip(f, "a track-wide finding has no bar window for a minimal patch");
            continue;
        }
        if (f.locked) {
            skip(f, "the region holds only locked material");
            continue;
        }
        // the track: the one holding most of the finding's notes (score order breaks ties)
        std::set<StableId> ids(f.noteIds.begin(), f.noteIds.end());
        const Track* tr = nullptr;
        std::size_t best = 0;
        for (const auto& t : c.tracks) {
            std::size_t k = 0;
            for (const auto& n : t.notes) k += ids.count(n.id);
            if (k > best) {
                best = k;
                tr = &t;
            }
        }
        if (!tr) {
            skip(f, "no track holds the finding's notes");
            continue;
        }
        if (std::find(cs.protectTracks.begin(), cs.protectTracks.end(), tr->name) != cs.protectTracks.end()) {
            skip(f, "track '" + tr->name + "' is protected by the user");
            continue;
        }
        if (tr->locked) {
            skip(f, "track '" + tr->name + "' is locked; only the user may unlock it");
            continue;
        }
        const int bar0 = f.bar - 1;
        const Section* sec = detail::sectionAtBar(c, bar0);
        if (!sec || bar0 + f.bars > sec->startBar + sec->bars) {
            skip(f, "the window crosses a section boundary or lies outside the sections");
            continue;
        }
        if (sec->locked) {
            skip(f, "section '" + sec->label + "' is locked; only the user may unlock it");
            continue;
        }
        const mgl::TrackStmt* ts = detail::planTrack(base.plan, tr->name);
        auto ps = std::find_if(planSecs.begin(), planSecs.end(), [&](const detail::PlanSection& s) { return s.name == sec->label; });
        if (ps == planSecs.end())  // MG-834: a plan section at the same bars (decompiled plans rename repeated labels)
            ps = std::find_if(planSecs.begin(), planSecs.end(),
                              [&](const detail::PlanSection& s) { return s.startBar == sec->startBar + 1 && s.bars == sec->bars; });
        const auto engine = ts && ps != planSecs.end() ? detail::engineIn(*ts, ps->name) : std::nullopt;
        if (!ts || ps == planSecs.end() || !engine || engine->empty()) {
            skip(f, "track '" + tr->name + "' has no planned engine in section '" + sec->label + "'");
            continue;
        }
        const int from = ps->startBar + (bar0 - sec->startBar);
        const int to = from + f.bars - 1;
        const Tick ws = c.timeMap.barToTick(bar0), we = c.timeMap.barToTick(bar0 + f.bars);
        auto windowNotes = [&](const Composition& comp) {
            std::vector<Note> v;
            if (const Track* t = detail::trackByName(comp, tr->name))
                for (const auto& n : t->notes)
                    if (n.start >= ws && n.start < we) v.push_back(n);
            return v;
        };
        auto outsideUnchanged = [&](const Composition& rc) {
            if (rc.tracks.size() != c.tracks.size()) return false;
            for (std::size_t i = 0; i < c.tracks.size(); ++i) {
                std::vector<std::tuple<Tick, int, Tick, int, int>> a, b;
                auto in = [&](const std::string& name, const Note& n) { return name == tr->name && n.start >= ws && n.start < we; };
                for (const auto& n : c.tracks[i].notes)
                    if (!in(c.tracks[i].name, n)) a.push_back({n.start, n.pitch, n.duration, n.velocity, static_cast<int>(n.articulation)});
                for (const auto& n : rc.tracks[i].notes)
                    if (!in(rc.tracks[i].name, n)) b.push_back({n.start, n.pitch, n.duration, n.velocity, static_cast<int>(n.articulation)});
                std::sort(a.begin(), a.end());
                std::sort(b.begin(), b.end());
                if (a != b) return false;
            }
            return true;
        };
        const auto current = windowNotes(c);
        std::vector<std::vector<Note>> kept;
        const std::size_t attempts = 4 * request.candidatesPerFinding;
        std::size_t accepted = 0;
        const auto kind = f.kind == "phrase" ? analysis::SliceKind::Phrase : analysis::SliceKind::Bar;
        for (std::size_t k = 0; k < attempts && accepted < request.candidatesPerFinding; ++k) {
            // generate and test: each attempt is a seeded regeneration of the window with the planned engine (no located
            // note repair); the checks below decide whether it is kept.
            // seeds depend on the finding's position in the critique, not on the selection, so a finding gets the same
            // attempts whether it is requested alone or chosen by severity
            const std::uint64_t pos = static_cast<std::uint64_t>(&f - critique.findings.data());
            const std::uint64_t seed = ctx.seed + 1000ULL * pos + k;
            const std::string tag = "seed " + std::to_string(seed);
            RevisionCandidate cand;
            cand.findingId = f.id;
            cand.metric = f.metric;
            cand.track = tr->name;
            cand.bar = f.bar;
            cand.bars = f.bars;
            cand.seed = seed;
            cand.deviationBefore = f.deviation;
            mgl::TxOp regen;
            regen.kind = mgl::TxOpKind::RegeneratePhrase;
            regen.track = tr->name;
            regen.from = from;
            regen.to = to;
            regen.seed = seed;
            cand.transaction.ops.push_back(regen);
            const auto dry = detail::dryRun(base, cand.transaction);
            if (!dry.ok) {
                out.rejected.push_back({f.id, tag, dry.failure});
                continue;
            }
            const Composition& rc = dry.project.score;
            if (!outsideUnchanged(rc)) {
                out.rejected.push_back({f.id, tag, "notes outside the window changed"});
                continue;
            }
            const auto win = windowNotes(rc);
            if (jaccardDistance(win, current) < kMinRevisionDistance) {
                out.rejected.push_back({f.id, tag, "the window is (almost) unchanged"});
                continue;
            }
            if (std::any_of(kept.begin(), kept.end(), [&](const std::vector<Note>& o) { return jaccardDistance(win, o) < kMinRevisionDistance; })) {
                out.rejected.push_back({f.id, tag, "too close to an accepted variant"});
                continue;
            }
            // the finding's own deviation must shrink
            analysis::LocalizationOptions lo;
            lo.kinds = {kind};
            auto loc = analysis::localizeMetric(rc, f.metric, lo);
            const analysis::MetricSlice* slice = nullptr;
            if (loc)
                for (const auto& s : loc->slices)
                    if (s.kind == kind && s.startBar == bar0 && s.endBar == bar0 + f.bars) slice = &s;
            if (!slice || slice->unknown) {
                out.rejected.push_back({f.id, tag, "the metric is unknown on the revised window"});
                continue;
            }
            cand.deviationAfter = round4(slice->deviation);
            if (std::abs(cand.deviationAfter) >= std::abs(f.deviation) - 1e-9) {
                out.rejected.push_back({f.id, tag, "does not reduce the deviation of " + f.metric + " (" + fmt2(f.deviation) + " -> " + fmt2(cand.deviationAfter) + ")"});
                continue;
            }
            // no guarded objective may regress beyond the tolerance
            const auto values = analysis::computeAllMetrics(rc);
            const auto after = objectiveValues(out.objectives, values);
            std::string regression;
            for (const auto& [id, b] : before) {
                auto it = after.find(id);
                if (it == after.end()) {
                    regression = "regresses " + id + " from " + fmt2(b) + " to unknown";
                    break;
                }
                if (it->second < b - cs.maxRegression - 1e-9) {
                    regression = "regresses " + id + " from " + fmt2(b) + " to " + fmt2(it->second) + " (limit " + fmt2(cs.maxRegression) + ")";
                    break;
                }
            }
            if (!regression.empty()) {
                out.rejected.push_back({f.id, tag, regression});
                continue;
            }
            cand.objectiveBefore = before;
            cand.objectiveAfter = after;
            const auto diff = mgl::diffProjects(base, dry.project);
            cand.notesAdded = static_cast<int>(diff.notesAdded.size());
            cand.notesRemoved = static_cast<int>(diff.notesRemoved.size());
            cand.notesModified = static_cast<int>(diff.notesModified.size());
            cand.transaction.baseRevision = snapshot.contentRevision;
            const std::string where = f.bars == 1 ? "bar " + std::to_string(f.bar) : "bars " + std::to_string(f.bar) + "-" + std::to_string(f.bar + f.bars - 1);
            cand.rationale = "revision specialist: " + tr->name + " " + where + " regenerated with the planned engine " + *engine + " (seed " + std::to_string(seed) +
                             ") for finding " + f.id + ": deviation " + fmt2(f.deviation) + " -> " + fmt2(cand.deviationAfter) + "; +" +
                             std::to_string(cand.notesAdded) + " -" + std::to_string(cand.notesRemoved) + " ~" + std::to_string(cand.notesModified) +
                             " notes, nothing else changed, no guarded objective regressed beyond " + fmt2(cs.maxRegression) + ".";
            kept.push_back(win);
            out.candidates.push_back(std::move(cand));
            ++accepted;
        }
    }
    for (std::size_t i = 0; i < out.candidates.size(); ++i)
        out.candidates[i].id = "rev-" + std::to_string(i + 1) + "-" + out.candidates[i].track + "-b" + std::to_string(out.candidates[i].bar) + "-s" +
                               std::to_string(out.candidates[i].seed);
    // compare variants: Pareto fronts (MG-274) over the guarded objective values, already on the common 0..1 scale,
    // so each objective is ranked as "more" of its objective value
    if (!out.candidates.empty() && !out.objectives.empty()) {
        std::vector<analysis::RankCandidate> rcs;
        for (const auto& cd : out.candidates) {
            analysis::RankCandidate r;
            r.id = cd.id;
            rcs.push_back(r);
        }
        analysis::RankingOptions ro;
        for (const auto& o : out.objectives) {
            analysis::Objective m = o;
            m.sense = analysis::ObjectiveSense::More;
            ro.objectives.push_back(m);
        }
        for (std::size_t i = 0; i < out.candidates.size(); ++i)
            for (const auto& o : out.objectives) {
                analysis::MetricValue v;
                v.id = o.metricId;
                auto it = out.candidates[i].objectiveAfter.find(o.metricId);
                if (it == out.candidates[i].objectiveAfter.end()) v.unknown = true;
                else v.value = it->second;
                rcs[i].metrics.push_back(v);
            }
        if (auto ranked = analysis::rankCandidates(rcs, ro)) {
            for (const auto& r : ranked->ranked) {
                out.candidates[r.index].front = r.front;
                out.candidates[r.index].preference = r.preferenceScore ? std::optional<double>(round4(*r.preferenceScore)) : std::nullopt;
            }
        }
    }
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const RevisionCandidate& a, const RevisionCandidate& b) {
        if (a.front != b.front) return a.front < b.front;
        const double pa = a.preference.value_or(-1), pb = b.preference.value_or(-1);
        if (pa != pb) return pa > pb;
        return std::abs(a.deviationAfter) < std::abs(b.deviationAfter);
    });
    if (out.candidates.empty())
        out.error = RevisionError{"orch.revision.infeasible", "no variant reduced a finding without a regression or a change outside its window"};
    return out;
}

ChangeRequest revisionProposal(const Snapshot& snapshot, const RevisionCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kRevisionSpecialistRole, ChangeKind::Transaction);
    r.transaction = candidate.transaction;
    r.transaction.baseRevision = snapshot.contentRevision;
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
