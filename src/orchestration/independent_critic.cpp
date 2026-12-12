// Independent critic role (MG-216). See include/midigenesis/orchestration/independent_critic.h.
// Findings are MG-272 metric localizations of registered symbolic metrics whose families cite their own register
// sources (melody, harmony, rhythm, expression: S001, S002, S003, S004, S006, S007, S009, S010, S018, S020, S023, S035,
// S036 as mapped for MG-216); the critic adds no new measure. It renders and hears no audio; every statement is a
// measured value with its slice, typical value and confidence; unknown metrics are reported, never scored.
#include "midigenesis/orchestration/independent_critic.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <set>

#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/orchestration/role_tool_session.h"
#include "specialists/specialist_util.h"

namespace mg::orch {

namespace {

std::string fmt2(double x) {
    const double r = std::round(x * 100.0) / 100.0;
    std::string s = std::to_string(std::abs(r));
    s = s.substr(0, s.find('.') + 3);
    return (r < 0 ? "-" : "") + s;
}

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

evo::CritiqueArea areaOf(analysis::MetricCategory c) {
    switch (c) {
        case analysis::MetricCategory::Harmony: return evo::CritiqueArea::Harmony;
        case analysis::MetricCategory::Melody: return evo::CritiqueArea::Melody;
        case analysis::MetricCategory::Rhythm: return evo::CritiqueArea::Rhythm;
        case analysis::MetricCategory::Expression: return evo::CritiqueArea::Expression;
        case analysis::MetricCategory::Arrangement:
        case analysis::MetricCategory::LongForm: return evo::CritiqueArea::Arrangement;
    }
    return evo::CritiqueArea::Melody;
}

std::string roleFor(evo::CritiqueArea a) {
    switch (a) {
        case evo::CritiqueArea::Melody: return "melody_specialist";
        case evo::CritiqueArea::Rhythm: return "rhythm_specialist";
        case evo::CritiqueArea::Harmony: return "harmony_specialist";
        case evo::CritiqueArea::Arrangement: return "orchestrator";
        case evo::CritiqueArea::Expression: return "expression_specialist";
    }
    return "lead_composer";
}

const char* const kListeningWords[] = {"heard", "hear ", "hearing", "listen", "sounds ", "sounded", "audible", "by ear", "to my ear", "i played it"};

}  // namespace

CriticInput criticInputFrom(const Snapshot& snapshot) {
    CriticInput in;
    in.score = snapshot.project.score;
    in.constraints = snapshot.constraints;
    return in;
}

bool claimsListening(const std::string& text) {
    const std::string l = detail::lower(text) + " ";
    return std::any_of(std::begin(kListeningWords), std::end(kListeningWords), [&](const char* w) { return l.find(w) != std::string::npos; });
}

std::vector<std::string> defaultCriticMetrics() { return evo::defaultOfflineCriticMetrics(); }

CriticReport critique(const CriticInput& input, const CriticOptions& options, const RoleContext& ctx) {
    CriticReport rp;
    rp.provenance.role = kIndependentCriticRole;
    rp.basis = "Symbolic score metrics only: no audio was rendered or listened to, and no statement here is a judgement of taste or quality.";
    const Composition& c = input.score;
    rp.metrics = options.metrics.empty() ? defaultCriticMetrics() : options.metrics;
    auto bad = [&](std::string why) {
        rp.error = "orch.critic.bad_options";
        rp.summary = std::move(why);
        return rp;
    };
    if (!(options.flagThreshold > 0 && options.flagThreshold <= 1)) return bad("the flag threshold must lie in (0, 1]");
    if (options.maxFindings < 1 || options.maxFindings > kMaxCriticFindings) return bad("maxFindings must be 1..64");
    if (input.context.size() > kMaxCriticContext) return bad("at most 8 explicit context entries");
    for (const auto& s : input.context)
        if (s.size() > kMaxCriticContextBytes) return bad("an explicit context entry exceeds 2000 bytes");
    std::set<std::string> uniq;
    for (const auto& m : rp.metrics) {
        if (!analysis::findMetricSpec(m)) return bad("'" + m + "' is not a registered metric");
        if (!uniq.insert(m).second) return bad("metric '" + m + "' is listed twice");
    }
    rp.inputs = {"score", "intent constraints"};
    if (!input.context.empty()) rp.inputs.push_back("explicit context (" + std::to_string(input.context.size()) + ")");
    rp.context = input.context;
    const bool anyNote = std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return !t.notes.empty(); });
    if (!anyNote) {
        rp.error = "orch.critic.empty_score";
        rp.summary = "The score has no notes; there is nothing to measure.";
        return rp;
    }
    struct Cand {
        CriticFinding f;
        std::size_t metricOrder, sliceOrder;
    };
    std::vector<Cand> cands;
    for (std::size_t mi = 0; mi < rp.metrics.size(); ++mi) {
        const std::string& id = rp.metrics[mi];
        const auto* spec = analysis::findMetricSpec(id);
        analysis::LocalizationOptions lo;
        lo.flagThreshold = options.flagThreshold;
        auto loc = analysis::localizeMetric(c, id, lo);
        if (!loc) {
            rp.unknowns.push_back({id, "cannot be localized: [" + loc.error().code + "] " + loc.error().message});
            continue;
        }
        if (loc->global.unknown) {
            rp.unknowns.push_back({id, "unknown on this score: " + loc->global.explanation});
            continue;
        }
        for (std::size_t k = 0; k < loc->flagged.size(); ++k) {
            const auto& fl = loc->flagged[k];
            const auto& s = loc->slices[fl.slice];
            if (s.unknown) continue;
            CriticFinding f;
            f.area = areaOf(spec->category);
            f.metric = id;
            f.kind = analysis::sliceKindName(s.kind);
            f.bar = s.startBar + 1;
            f.bars = std::max(1, s.endBar - s.startBar);
            f.trackIndex = s.kind == analysis::SliceKind::Track ? s.track : -1;
            if (f.trackIndex >= 0 && f.trackIndex < static_cast<int>(c.tracks.size())) f.track = c.tracks[static_cast<std::size_t>(f.trackIndex)].name;
            f.value = round4(s.value);
            f.deviation = round4(s.deviation);
            f.typical = round4(s.value - s.deviation);
            f.severity = round4(std::clamp(fl.confidence, 0.0, 1.0));
            f.confidence = round4(s.confidence);
            for (std::size_t n = 0; n < s.noteIds.size() && n < 32; ++n) f.noteIds.push_back(s.noteIds[n]);
            f.id = id + "@" + f.kind + std::to_string(s.index);
            if (f.id.size() > evo::kMaxFindingId) f.id = f.id.substr(0, evo::kMaxFindingId);
            // locked: a locked track, or a region whose notes are all locked, or a bar inside a locked section
            if (f.trackIndex >= 0) {
                f.locked = c.tracks[static_cast<std::size_t>(f.trackIndex)].locked;
            } else {
                bool allLocked = !s.noteIds.empty();
                std::set<StableId> ids(s.noteIds.begin(), s.noteIds.end());
                for (const auto& t : c.tracks)
                    for (const auto& n : t.notes)
                        if (ids.count(n.id) && !n.locked && !t.locked) allLocked = false;
                const Section* sec = detail::sectionAtBar(c, s.startBar);
                f.locked = allLocked || (sec && sec->locked && s.endBar <= sec->startBar + sec->bars);
            }
            f.suggestedRole = roleFor(f.area);
            const std::string where = f.kind == "track" ? "Track " + f.track + " (bars " + std::to_string(f.bar) + "-" + std::to_string(f.bar + f.bars - 1) + ")"
                                      : f.bars == 1     ? "Bar " + std::to_string(f.bar)
                                                        : "Bars " + std::to_string(f.bar) + "-" + std::to_string(f.bar + f.bars - 1);
            f.text = where + ": " + id + " measures " + fmt2(f.value) + " against a typical " + fmt2(f.typical) + " for " + f.kind + " slices (deviation " +
                     fmt2(f.deviation) + ", confidence " + fmt2(f.confidence) + ")" + (f.locked ? "; the material is locked" : "") + ".";
            if (f.text.size() > evo::kMaxFindingText) f.text.resize(evo::kMaxFindingText);
            f.suggestion = fl.suggestion.size() > evo::kMaxFindingText ? fl.suggestion.substr(0, evo::kMaxFindingText) : fl.suggestion;
            cands.push_back({std::move(f), mi, k});
        }
    }
    std::stable_sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) {
        if (a.f.severity != b.f.severity) return a.f.severity > b.f.severity;
        if (a.metricOrder != b.metricOrder) return a.metricOrder < b.metricOrder;
        return a.sliceOrder < b.sliceOrder;
    });
    std::set<std::string> ids;
    for (auto& cd : cands) {
        if (!ids.insert(cd.f.id).second) continue;
        if (rp.findings.size() >= options.maxFindings) {
            rp.truncated = true;
            break;
        }
        rp.findings.push_back(std::move(cd.f));
    }
    rp.summary = std::to_string(rp.findings.size()) + " localized findings from " + std::to_string(rp.metrics.size() - rp.unknowns.size()) + " of " +
                 std::to_string(rp.metrics.size()) + " metrics" + (rp.unknowns.empty() ? "" : " (" + std::to_string(rp.unknowns.size()) + " unknown)") + "." +
                 (rp.findings.empty() ? " No slice deviates beyond the threshold; this does not show that the piece has no problems." : "");
    // MG-1227: the diff request quotes the plan, so statistics only asks for the commentary instead.
    const bool quotePlan = !options.planMgl.empty() && !(ctx.tools && ctx.tools->policy().contentScope == ContentScope::StatisticsOnly);
    if (ctx.provider && quotePlan) {
        // MG-625: ask for an MGL statement diff citing the findings as facts (lab K6); checked, never applied.
        rp.diffRequested = true;
        std::vector<CriticFact> facts;
        for (std::size_t i = 0; i < rp.findings.size() && i < 24; ++i) {
            const auto& f = rp.findings[i];
            facts.push_back(CriticFact{"F" + std::to_string(i + 1),
                                       f.text + " [" + f.metric + " " + std::to_string(f.value) + ", typical " + std::to_string(f.typical) + "]", true});
        }
        const ProviderAnswer ans = askProvider(*ctx.provider, criticDiffRequest(options.planMgl, options.planRevision, facts, options.locks, ctx.model, 800),
                                               ctx.budget, rp.provenance, ctx.tools.get());
        std::string why;
        if (!ans.ok) {
            why = ans.failure;
        } else {
            auto chk = checkCriticDiff(ans.data, options.planMgl, options.planRevision, facts, options.locks);
            bool listened = false;
            for (const auto& ch : chk.changes) listened = listened || claimsListening(ch.expected);
            if (chk.ok && listened) {
                chk.ok = false;
                chk.reasons.push_back("a change claims listening to audio");
            }
            if (chk.ok) {
                rp.diff = std::move(chk.changes);
                rp.diffCheck = checkCriticDiffClaims(rp.diff, critiqueFactsFromScore(input.score, rp));  // MG-747
            }
            else {
                rp.diffReasons = chk.reasons;
                why = "critic diff not used: " + (chk.reasons.empty() ? std::string("invalid") : chk.reasons.front());
            }
        }
        if (!why.empty()) {
            if (rp.diffReasons.empty()) rp.diffReasons.push_back(why);
            rp.provenance.source = ProvenanceSource::Offline;
            rp.provenance.fallbackReason = why;
        }
    } else if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rp.summary;
        brief["basis"] = rp.basis;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rp.findings.size() && i < 24; ++i) {
            Json o = Json::object();
            o["metric"] = rp.findings[i].metric;
            o["bar"] = rp.findings[i].bar;
            o["bars"] = rp.findings[i].bars;
            o["track"] = rp.findings[i].track;
            o["deviation"] = rp.findings[i].deviation;
            fs.push(o);
        }
        brief["findings"] = fs;
        if (!input.context.empty()) {
            Json cx = Json::array();
            for (const auto& s : input.context) cx.push(s.substr(0, 400));
            brief["context"] = cx;
        }
        std::string text = detail::providerCommentary(ctx, "independent critic", brief, rp.provenance);
        if (!text.empty() && claimsListening(text)) {
            text.clear();
            rp.provenance.source = ProvenanceSource::Offline;
            rp.provenance.fallbackReason = "commentary claims listening to audio";
        }
        rp.commentary = text;
        if (!text.empty()) {  // MG-747: the guard marks contradicted and unsupported statements; it never removes any
            try {
                rp.commentaryCheck.check = checkCritique(text, critiqueFactsFromScore(input.score, rp));
                rp.commentaryCheck.marked = markCritique(text, rp.commentaryCheck.check);
                rp.commentaryCheck.state = "checked";
            } catch (const std::exception& e) {  // advisory: a guard failure never blocks or drops the commentary
                rp.commentaryCheck = CommentaryCheck{};
                rp.commentaryCheck.state = "unchecked";
                rp.commentaryCheck.marked = text;
                rp.commentaryCheck.reason = e.what();
            }
        }
    }
    return rp;
}

Json criticReportToJson(const CriticReport& r) {
    Json j = Json::object();
    j["error"] = r.error;
    j["basis"] = r.basis;
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    if (r.diffRequested) {  // MG-625: only when a diff was asked for, so earlier reports serialize the same
        Json d = Json::array();
        for (const auto& c : r.diff) {
            Json o = Json::object();
            o["op"] = c.op;
            o["statement"] = c.statement;
            if (!c.newText.empty()) o["new"] = c.newText;
            Json ev = Json::array();
            for (const auto& e : c.evidence) ev.push(e);
            o["evidence"] = ev;
            o["expected"] = c.expected;
            d.push(o);
        }
        j["diff"] = d;
        Json why = Json::array();
        for (const auto& s : r.diffReasons) why.push(s);
        j["diffReasons"] = why;
        if (!r.diffCheck.empty()) {  // MG-747: only when a diff was accepted
            Json dc = Json::array();
            for (std::size_t i = 0; i < r.diffCheck.size(); ++i) {
                Json o = Json::object();
                o["change"] = static_cast<std::int64_t>(i);
                o["outcome"] = r.diffCheck[i].outcome;
                o["counts"] = critiqueCountsJson(r.diffCheck[i].counts);
                Json labels = Json::array();
                for (const auto& m : r.diffCheck[i].matches) labels.push(m.label);
                o["labels"] = labels;
                dc.push(o);
            }
            j["diff_check"] = dc;
        }
    }
    if (!r.commentaryCheck.state.empty()) {  // MG-747: only with commentary, so earlier reports serialise the same
        Json cc = Json::object();
        cc["state"] = r.commentaryCheck.state;
        cc["outcome"] = r.commentaryCheck.check.outcome;
        cc["counts"] = critiqueCountsJson(r.commentaryCheck.check.counts);
        auto ms = Json::parse(critiqueMatchesJson(r.commentaryCheck.check.matches));
        cc["matches"] = ms.ok() ? ms.value() : Json::array();
        cc["marked"] = r.commentaryCheck.marked;
        cc["reason"] = r.commentaryCheck.reason;
        j["commentary_check"] = cc;
    }
    j["truncated"] = r.truncated;
    j["provenance"] = provenanceToJson(r.provenance);
    Json ms = Json::array();
    for (const auto& m : r.metrics) ms.push(m);
    j["metrics"] = ms;
    Json in = Json::array();
    for (const auto& s : r.inputs) in.push(s);
    j["inputs"] = in;
    Json cx = Json::array();
    for (const auto& s : r.context) cx.push(s);
    j["context"] = cx;
    Json us = Json::array();
    for (const auto& u : r.unknowns) {
        Json o = Json::object();
        o["metric"] = u.metric;
        o["reason"] = u.reason;
        us.push(o);
    }
    j["unknowns"] = us;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["id"] = f.id;
        o["area"] = evo::critiqueAreaName(f.area);
        o["metric"] = f.metric;
        o["kind"] = f.kind;
        o["bar"] = f.bar;
        o["bars"] = f.bars;
        o["track"] = f.track;
        o["value"] = f.value;
        o["typical"] = f.typical;
        o["deviation"] = f.deviation;
        o["severity"] = f.severity;
        o["confidence"] = f.confidence;
        Json ids = Json::array();
        for (auto id : f.noteIds) ids.push(static_cast<std::int64_t>(id));
        o["note_ids"] = ids;
        o["locked"] = f.locked;
        o["suggested_role"] = f.suggestedRole;
        o["text"] = f.text;
        o["suggestion"] = f.suggestion;
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

evo::Critique toCritique(const CriticReport& r) {
    evo::Critique out;
    out.source = evo::CritiqueSource::Offline;
    for (const auto& f : r.findings) {
        if (out.findings.size() >= evo::kMaxCritiqueFindings) break;
        evo::CritiqueFinding e;
        e.id = f.id;
        e.area = f.area;
        e.track = f.trackIndex;
        e.startBar = f.bar - 1;
        e.bars = f.bars;
        e.severity = f.severity;
        e.metric = f.metric;
        e.text = f.text;
        out.findings.push_back(std::move(e));
    }
    return out;
}

}  // namespace mg::orch
