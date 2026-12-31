// Critique iteration (MG-219). See include/midigenesis/orchestration/critique_iteration.h.
#include "midigenesis/orchestration/critique_iteration.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <utility>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/theory/theory.h"
#include "specialists/specialist_util.h"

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

// ---- MG-4237: the scale_share_v2 key rule ----
double round6(double v) { return std::round(v * 1e6) / 1e6; }

std::vector<int> pitchClassSet(const KeySignature& k) {
    auto s = theory::findScale(k.scale);
    if (!s.ok()) return {};
    auto pcs = theory::scalePitchClasses(k.tonic, s.value());
    for (auto& x : pcs) x = ((x % 12) + 12) % 12;
    std::sort(pcs.begin(), pcs.end());
    pcs.erase(std::unique(pcs.begin(), pcs.end()), pcs.end());
    return pcs;
}

// The note time (duration) of pitched notes (every track but drums and percussion) whose pitch class is in `scale`,
// over the note time of all pitched notes, rounded to 6 decimals; nullopt without pitched note time or scale.
std::optional<double> scaleShare(const Composition& c, const std::vector<int>& scale) {
    if (scale.empty()) return std::nullopt;
    double in = 0, total = 0;
    for (const auto& t : c.tracks) {
        if (t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
        for (const auto& n : t.notes) {
            const int pc = ((n.pitch % 12) + 12) % 12;
            total += static_cast<double>(n.duration);
            if (std::binary_search(scale.begin(), scale.end(), pc)) in += static_cast<double>(n.duration);
        }
    }
    if (total <= 0) return std::nullopt;
    return round6(in / total);
}

std::string keyName(const KeySignature& k) { return analysis::adherenceKeyText(k); }

std::string declaredText(const Composition& c) { return c.keyDeclared ? keyName(c.key) : std::string("not declared"); }

std::string estimateText(const analysis::KeyVerdict& v) {
    if (v.status == "not_estimable") return "not estimable";
    if (v.reason == "tie") return "tie";
    return v.realisedText;
}

Json optionalNumber(const std::optional<double>& v) { return v ? Json(round6(*v)) : Json(); }

std::string shareText(const std::optional<double>& v) { return v ? fmt(*v) : std::string("not measurable"); }

// The decision of FR-002/FR-004/FR-011 for a key field that breaks under estimate_v1; fills `keyCheck`, returns true when
// the field is kept.
bool keepFlippedKey(const KeySignature& asked, const Composition& before, const Composition& after, Json& keyCheck, std::string& warning) {
    const analysis::KeyVerdict vb = analysis::keyVerdictNotesOnly(asked, before);
    const analysis::KeyVerdict va = analysis::keyVerdictNotesOnly(asked, after);
    const std::vector<int> scale = pitchClassSet(asked);
    const std::optional<double> sb = scaleShare(before, scale), sa = scaleShare(after, scale);
    const bool declared = before.keyDeclared && after.keyDeclared;
    const bool sameDeclared = declared && before.key == after.key;
    const bool askedDeclared = declared && after.key.tonic == asked.tonic && !scale.empty() && pitchClassSet(after.key) == scale;
    std::string reason;
    if (!declared) reason = "key_not_declared";
    else if (!sameDeclared && !askedDeclared) reason = "declared_key_changed";
    else if (!sb || !sa) reason = "share_not_measurable";
    else if (*sa < *sb) reason = "share_lowered";
    else reason = "declared_key_and_share_held";
    const bool kept = reason == "declared_key_and_share_held";
    Json k = Json::object();
    k["rule"] = keyRecheckRuleName(KeyRecheckRule::ScaleShareV2);
    k["asked"] = keyName(asked);
    k["estimate_before"] = estimateText(vb);
    k["estimate_after"] = estimateText(va);
    k["margin_before"] = optionalNumber(vb.margin);
    k["margin_after"] = optionalNumber(va.margin);
    k["scale_share_before"] = optionalNumber(sb);
    k["scale_share_after"] = optionalNumber(sa);
    k["declared_before"] = declaredText(before);
    k["declared_after"] = declaredText(after);
    k["outcome"] = kept ? "warning" : "rejected";
    k["reason"] = reason;
    keyCheck = std::move(k);
    if (kept)
        warning = "the key estimate moved from " + estimateText(vb) + " to " + estimateText(va) + ", but the declared key " + declaredText(after) +
                  (sameDeclared ? " is unchanged" : " is now the asked key") + " and the share of note time in " + keyName(asked) + " went from " + shareText(sb) + " to " + shareText(sa) +
                  "; the edit is kept";
    return kept;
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
    if (o.maxCollateralNotes != -1 && (o.maxCollateralNotes < 0 || o.maxCollateralNotes > 10000)) return "maxCollateralNotes must be -1 or 0..10000";
    if (!std::isfinite(o.newFindingSeverity) || (o.newFindingSeverity != -1.0 && (o.newFindingSeverity < 0 || o.newFindingSeverity > 1)))
        return "newFindingSeverity must be -1 or 0..1";
    return std::nullopt;
}

std::string keyRecheckRuleName(KeyRecheckRule r) { return r == KeyRecheckRule::EstimateV1 ? "estimate_v1" : "scale_share_v2"; }

std::optional<KeyRecheckRule> keyRecheckRuleFromFlag(std::string_view flag) {
    if (flag == "estimate-v1") return KeyRecheckRule::EstimateV1;
    if (flag == "scale-share-v2") return KeyRecheckRule::ScaleShareV2;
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
    if (!keyCheck.isNull()) j["key_check"] = keyCheck;  // MG-4237: only when the estimate left the asked key (scale_share_v2)
    if (!warnings.empty()) {
        Json w = Json::array();
        for (const auto& x : warnings) w.push(Json(x));
        j["warnings"] = w;
    }
    return j;
}

Result<RecheckResult> recheckBriefConstraints(const analysis::AdherenceTargets& brief, const Composition& before, const Composition& after,
                                              KeyRecheckRule rule) {
    auto b = analysis::scoreVsTargets(brief, before);
    if (!b.ok()) return b.error();
    auto a = analysis::scoreVsTargets(brief, after);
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
            // MG-4237: under scale_share_v2 a flipped estimate alone does not break the key field (FR-002..FR-005).
            // Under estimate_v1 the field stays broken and nothing recorded changes; when scale_share_v2 would have kept
            // it, the person is told the option (hint, never serialised; FR-012).
            if (s.status == "broken" && s.field == "key" && brief.key) {
                Json keyCheck;
                std::string warning;
                const bool keep = keepFlippedKey(*brief.key, before, after, keyCheck, warning);
                if (rule == KeyRecheckRule::ScaleShareV2) {
                    out.keyCheck = std::move(keyCheck);
                    if (keep) {
                        s.status = "kept_estimate_flipped";
                        out.warnings.push_back(std::move(warning));
                    }
                } else if (keep) {
                    out.hint = "the edit was refused only because the key estimate left " + keyName(*brief.key) +
                               ", while the declared key held and the share of note time in the asked scale did not fall; "
                               "--key-recheck scale-share-v2 keeps such an edit with a warning";
                }
            }
        }
        if (s.status == "broken") out.broken.push_back(s.field);
        out.fields.push_back(std::move(s));
    }
    if (out.broken != std::vector<std::string>{"key"}) out.hint.clear();  // MG-4237: only when the key alone broke
    return out;
}

Status recheckGate(const analysis::AdherenceTargets& brief, const Composition& before, const Composition& after, KeyRecheckRule rule) {
    auto r = recheckBriefConstraints(brief, before, after, rule);
    if (!r.ok()) return r.error();
    if (r.value().refused()) return Error{kRecheckBrokenCode, r.value().message()};
    return okStatus();
}

std::string iterationFindingKey(const CriticFinding& f) {
    return f.metric + "|" + f.track + "|" + std::to_string(f.bar) + "|" + std::to_string(f.bars);
}

RoundDecision decideIterationRound(const RoundDecisionInput& in) {
    RoundDecision d;
    std::set<std::string> before, after;
    if (in.before)
        for (const auto& f : in.before->findings) before.insert(iterationFindingKey(f));
    if (in.after)
        for (const auto& f : in.after->findings) after.insert(iterationFindingKey(f));
    for (const auto& k : before)
        if (!after.count(k)) d.resolved.push_back(k);
    if (in.newFindingSeverity >= 0 && in.after)
        for (const auto& f : in.after->findings) {
            const std::string k = iterationFindingKey(f);
            if (!before.count(k) && f.severity >= in.newFindingSeverity) d.newFindings.push_back(k);
        }
    const IterationMeasure& cur = in.beforeMeasure;
    const IterationMeasure& aft = in.afterMeasure;
    if (!in.brokenBrief.empty()) {
        d.reason = "rejected, rolled back: recheck: breaks " + in.brokenBrief;
        return d;
    }
    if (in.maxCollateralNotes >= 0 && in.collateral > in.maxCollateralNotes) {
        d.reason = "rejected, rolled back: collateral " + std::to_string(in.collateral) + " notes outside the finding > bound " +
                   std::to_string(in.maxCollateralNotes);
        return d;
    }
    if (!d.newFindings.empty()) {
        double sev = 0;
        for (const auto& f : in.after->findings)
            if (iterationFindingKey(f) == d.newFindings.front()) sev = f.severity;
        d.reason = "rejected, rolled back: new finding " + d.newFindings.front() + " (severity " + fmt(sev) + " >= " + fmt(in.newFindingSeverity) + ")";
        return d;
    }
    if (in.obligations)
        for (const auto& ob : *in.obligations)
            if (after.count(ob.finding)) {
                d.reason = "rejected, rolled back: breaks prior obligation " + ob.finding + " (resolved in round " + std::to_string(ob.round) + ")";
                return d;
            }
    const bool afterOk = !in.after || in.after->error.empty();
    const double drop = cur.load - aft.load;
    const std::string loads = "finding load " + fmt(cur.load) + " -> " + fmt(aft.load) + ", findings " + std::to_string(cur.findings) + " -> " +
                              std::to_string(aft.findings);
    if (afterOk && aft.load <= cur.load - in.margin && aft.findings <= cur.findings) {
        d.accepted = true;
        d.reason = "accepted: " + loads + " (drop " + fmt(drop) + " >= margin " + fmt(in.margin) + ")";
    } else {
        d.reason = "rejected, rolled back: " + loads + (aft.findings > cur.findings ? " (more findings)" : " (drop below margin " + fmt(in.margin) + ")");
    }
    return d;
}

int iterationCollateralNotes(const Composition& before, const Composition& after, const std::string& track, int bar, int bars) {
    const Tick a = before.timeMap.barToTick(std::max(0, bar - 1)), e = before.timeMap.barToTick(std::max(0, bar - 1) + std::max(1, bars));
    const OwnedBars window = ownedBars(before, a, e);  // MG-5404
    struct Where {
        std::string track;
        Note note;
    };
    auto index = [](const Composition& c) {
        std::map<StableId, Where> m;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) m[n.id] = {t.name, n};
        return m;
    };
    const auto mb = index(before), ma = index(after);
    auto outside = [&](const Where& w) { return !window.contains(w.note) || (!track.empty() && w.track != track); };
    auto same = [](const Note& x, const Note& y) {
        return x.start == y.start && x.duration == y.duration && x.pitch == y.pitch && x.velocity == y.velocity && x.articulation == y.articulation;
    };
    int n = 0;
    for (const auto& [id, w] : mb) {
        const auto it = ma.find(id);
        if (it == ma.end()) n += outside(w) ? 1 : 0;
        else if (!same(w.note, it->second.note) || w.track != it->second.track) n += (outside(w) || outside(it->second)) ? 1 : 0;
    }
    for (const auto& [id, w] : ma)
        if (!mb.count(id)) n += outside(w) ? 1 : 0;
    return n;
}

bool paretoNonDominated(const std::map<std::string, double>& chosen, const std::vector<std::map<std::string, double>>& all) {
    for (const auto& other : all) {
        if (&other == &chosen) continue;
        bool common = false, noWorse = true, better = false;
        for (const auto& [k, v] : chosen) {
            const auto it = other.find(k);
            if (it == other.end()) continue;
            common = true;
            if (it->second > v) noWorse = false;
            if (it->second < v) better = true;
        }
        if (common && noWorse && better) return false;
    }
    return true;
}

std::optional<int> minimalCandidateRound(const IterationResult& r) {
    auto r6 = [](double v) { return std::round(v * 1e6) / 1e6; };
    for (int k : r.acceptedRounds) {
        const auto& round = r.rounds[static_cast<std::size_t>(k - 1)];
        if (r6(round.after.load) == r6(r.final.load)) return k;
    }
    return std::nullopt;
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
            ctx.provider = &scoped.emplace(*o.provider, p.score, o.privateMarks);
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

    out.obligationsRecorded = o.keepObligations;
    out.newFindingsRecorded = o.newFindingSeverity >= 0;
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
        auto rev = proposeRevisions(snap, cur.report, o.revision, rctx);
        if (o.candidateHook) o.candidateHook(rev);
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
        if (o.recordPareto) {
            std::vector<std::map<std::string, double>> all;
            for (const auto& c : rev.candidates) all.push_back(c.objectiveAfter);
            round.paretoNonDominated = paretoNonDominated(all.front(), all);
            round.paretoCompared = static_cast<int>(all.size());
        }
        mgl::Project next = current;
        auto tx = cand.transaction;
        tx.baseRevision = mgl::revisionOf(next);
        const auto receipt = mgl::applyTransaction(next, tx);
        if (!receipt.ok) {
            round.after = cur.measure;
            round.reason = "rejected: the patch could not be applied";
            ++stagnant;
        } else {
            round.engineSwaps = receipt.engineSwaps;
            Measured after = measure(next);
            round.after = after.measure;
            std::string broken;  // MG-674: the re-check gate runs before a round can be accepted
            if (o.brief) {
                auto rc = recheckBriefConstraints(*o.brief, current.score, next.score, o.keyRecheck);  // MG-4237
                if (rc.ok()) {
                    round.recheck = rc.value().toJson();
                    for (const auto& f : rc.value().broken) broken += (broken.empty() ? "" : ", ") + f;
                } else {
                    broken = "re-check failed (" + rc.error().code + ")";
                }
            }
            if (o.maxCollateralNotes >= 0) round.collateral = iterationCollateralNotes(current.score, next.score, cand.track, cand.bar, cand.bars);
            RoundDecisionInput in;
            in.before = &cur.report;
            in.after = &after.report;
            in.beforeMeasure = cur.measure;
            in.afterMeasure = after.measure;
            in.margin = o.margin;
            in.brokenBrief = broken;
            in.collateral = round.collateral;
            in.maxCollateralNotes = o.maxCollateralNotes;
            in.newFindingSeverity = o.newFindingSeverity;
            in.obligations = o.keepObligations ? &out.obligations : nullptr;
            const RoundDecision d = decideIterationRound(in);
            round.reason = d.reason;
            round.newFindings = d.newFindings;
            if (d.accepted) {
                round.accepted = true;
                if (o.keepObligations)
                    for (const auto& k : d.resolved) out.obligations.push_back({k, r});
                current = std::move(next);
                cur = std::move(after);
                stagnant = 0;
                out.acceptedRounds.push_back(r);
            } else {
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
        gen::addEngineSwapList(o, x.engineSwaps);
        o["transaction"] = mgl::transactionToJson(x.transaction);
        o["accepted"] = x.accepted;
        o["reason"] = x.reason;
        if (!x.recheck.isNull()) o["recheck"] = x.recheck;
        if (x.collateral >= 0) o["collateral"] = x.collateral;  // MG-2379 fields only while their policy is on
        if (r.newFindingsRecorded) {
            Json nf = Json::array();
            for (const auto& k : x.newFindings) nf.push(Json(k));
            o["new_findings"] = nf;
        }
        if (x.paretoNonDominated) {
            o["pareto_non_dominated"] = *x.paretoNonDominated;
            o["pareto_compared"] = x.paretoCompared;
        }
        rounds.push(o);
    }
    j["rounds"] = rounds;
    Json prov = Json::array();
    for (const auto& p : r.provenance) prov.push(p.label());
    j["provenance"] = prov;
    if (r.obligationsRecorded) {
        Json obs = Json::array();
        for (const auto& ob : r.obligations) {
            Json x = Json::object();
            x["finding"] = ob.finding;
            x["round"] = ob.round;
            obs.push(x);
        }
        j["obligations"] = obs;
    }
    return j;
}

}  // namespace mg::orch
