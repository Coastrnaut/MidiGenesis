// Rhythm specialist role (MG-207). See include/midigenesis/orchestration/rhythm_specialist.h.
// The metrical grid is an original, simple instance of the nested-pulse hierarchy of Longuet-Higgins and Lee (S019);
// syncopation follows the weight-difference family surveyed by Gómez et al. (S022); grid positions and onset sets
// follow Toussaint (S021); syncopation is reported because of its role in groove (Witek et al., S020), without any
// perceptual claim. Weights, thresholds and the ranking formula are original; no groove template or recording is used.
#include "midigenesis/orchestration/rhythm_specialist.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/generators/math.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

RhythmError bad(std::string code, std::string message) { return RhythmError{std::move(code), std::move(message)}; }

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

std::string fmt2(double x) {
    const double r = std::round(x * 100.0) / 100.0;
    std::string s = std::to_string(r);
    return s.substr(0, s.find('.') + 3);
}

struct BarData {
    MetricGrid grid;
    std::set<int> positions;
    int onsets = 0;
    int offGrid = 0;
    std::vector<std::pair<int, int>> velocities;  // (position, velocity) per note
};

// Onsets of `t` in 0-based bar `bar0`.
BarData barData(const Composition& c, const Track& t, int bar0) {
    BarData d;
    const auto m = c.timeMap.meterAtBar(bar0);
    d.grid = metricGrid(m.numerator, m.denominator, c.timeMap.ppq());
    if (d.grid.positions <= 0 || d.grid.unit <= 0) return d;
    const Tick a = c.timeMap.barToTick(bar0), b = c.timeMap.barToTick(bar0 + 1);
    std::set<Tick> starts;
    for (const auto& n : t.notes) {
        if (n.start < a || n.start >= b) continue;
        const Tick in = n.start - a;
        const int pos = std::min(d.grid.positions - 1, static_cast<int>((in + d.grid.unit / 2) / d.grid.unit));
        d.velocities.push_back({pos, n.velocity});
        if (!starts.insert(n.start).second) continue;
        d.positions.insert(pos);
        if (in % d.grid.unit != 0) ++d.offGrid;
    }
    d.onsets = static_cast<int>(starts.size());
    return d;
}

BarProfile profileOf(const Composition& c, const Track& t, int bar0, int totalBars) {
    BarProfile p;
    const BarData d = barData(c, t, bar0);
    p.track = t.name;
    p.bar = bar0 + 1;
    p.meter = std::to_string(d.grid.numerator) + "/" + std::to_string(d.grid.denominator);
    p.onsets = d.onsets;
    p.positions.assign(d.positions.begin(), d.positions.end());
    p.offGrid = d.offGrid;
    if (d.grid.weights.empty()) return p;
    p.density = d.grid.numerator > 0 ? static_cast<double>(d.onsets) / d.grid.numerator : 0.0;
    // syncopation: onset at p, next stronger position q silent -> w(q) - w(p); the next bar's downbeat stands in
    double sum = 0;
    bool nextDownbeat = false, haveNext = bar0 + 1 < totalBars;
    if (haveNext) nextDownbeat = barData(c, t, bar0 + 1).positions.count(0) > 0;
    for (int pos : d.positions) {
        const int w = d.grid.weights[static_cast<std::size_t>(pos)];
        int q = -1;
        for (int k = pos + 1; k < d.grid.positions; ++k)
            if (d.grid.weights[static_cast<std::size_t>(k)] > w) {
                q = k;
                break;
            }
        if (q >= 0) {
            if (!d.positions.count(q)) sum += d.grid.weights[static_cast<std::size_t>(q)] - w;
        } else if (haveNext && w < 4 && !nextDownbeat) {
            sum += 4 - w;
        }
    }
    p.syncopation = d.positions.empty() ? 0.0 : round4(sum / static_cast<double>(d.positions.size()));
    double strong = 0, weak = 0;
    int ns = 0, nw = 0;
    for (const auto& [pos, vel] : d.velocities) {
        if (d.grid.weights[static_cast<std::size_t>(pos)] >= 2) {
            strong += vel;
            ++ns;
        } else {
            weak += vel;
            ++nw;
        }
    }
    p.accentAlignment = (ns > 0 && nw > 0) ? round4(strong / ns - weak / nw) : 0.0;
    p.density = round4(p.density);
    return p;
}

std::vector<Onset> onsetsIn(const Composition& c, const Track& t, int bar0, int bars) {
    std::vector<Onset> out;
    for (int b = bar0; b < bar0 + bars; ++b)
        for (int pos : barData(c, t, b).positions) out.push_back({b + 1, pos});
    return out;
}

}  // namespace

MetricGrid metricGrid(int numerator, int denominator, int ppq) {
    MetricGrid g;
    g.numerator = numerator;
    g.denominator = denominator;
    if (numerator < 1 || numerator > 32 || ppq < 4 || !(denominator == 2 || denominator == 4 || denominator == 8 || denominator == 16)) return g;
    g.unit = ppq / 4;
    const int pulse = 16 / denominator;  // sixteenths per denominator pulse
    g.positions = numerator * pulse;
    if (denominator <= 4) {
        g.groups.assign(static_cast<std::size_t>(numerator), 1);
    } else if (numerator % 3 == 0 && numerator > 3) {
        g.groups.assign(static_cast<std::size_t>(numerator / 3), 3);
    } else if (numerator <= 3) {
        g.groups = {numerator};
    } else if (numerator % 2 == 0) {
        g.groups.assign(static_cast<std::size_t>(numerator / 2), 2);
    } else {
        g.groups.assign(static_cast<std::size_t>((numerator - 3) / 2), 2);
        g.groups.push_back(3);
    }
    g.weights.assign(static_cast<std::size_t>(g.positions), 0);
    for (int i = 0; i < numerator; ++i) g.weights[static_cast<std::size_t>(i * pulse)] = 1;
    int start = 0;
    std::vector<int> starts;
    for (int size : g.groups) {
        starts.push_back(start);
        if (size == 1 && pulse >= 2) g.weights[static_cast<std::size_t>(start + pulse / 2)] = std::max(g.weights[static_cast<std::size_t>(start + pulse / 2)], 1);
        start += size * pulse;
    }
    for (int s : starts) g.weights[static_cast<std::size_t>(s)] = 2;
    if (starts.size() >= 4 && starts.size() % 2 == 0) g.weights[static_cast<std::size_t>(starts[starts.size() / 2])] = 3;
    g.weights[0] = 4;
    return g;
}

double onsetDistance(const std::vector<Onset>& a, const std::vector<Onset>& b) {
    std::set<Onset> sa(a.begin(), a.end()), sb(b.begin(), b.end()), u = sa;
    u.insert(sb.begin(), sb.end());
    if (u.empty()) return 0.0;
    std::size_t inter = 0;
    for (const auto& x : sa) inter += sb.count(x);
    return 1.0 - static_cast<double>(inter) / static_cast<double>(u.size());
}

RhythmReview reviewRhythm(const Snapshot& snapshot, const RhythmReviewOptions& options, const RoleContext& ctx) {
    RhythmReview rv;
    rv.provenance.role = kRhythmSpecialistRole;
    const Composition& c = snapshot.project.score;
    const int totalBars = std::max(1, c.totalBars());
    std::vector<const Track*> tracks;
    for (const auto& t : c.tracks)
        if (!t.notes.empty()) tracks.push_back(&t);
    std::map<std::string, std::vector<BarProfile>> byTrack;
    for (const auto& tr : c.tracks)  // every track is profiled; empty tracks have zero density
        for (int b = 0; b < totalBars; ++b) {
            const Track* t = &tr;
            byTrack[t->name].push_back(profileOf(c, *t, b, totalBars));
            rv.profiles.push_back(byTrack[t->name].back());
        }
    auto sectionOf = [&](int bar1) {
        const Section* s = detail::sectionAtBar(c, bar1 - 1);
        return s ? s->label : std::string();
    };
    auto add = [&](RhythmFinding f) {
        if (rv.findings.size() >= options.maxFindings) {
            rv.truncated = true;
            return;
        }
        rv.findings.push_back(std::move(f));
    };
    auto finding = [&](std::string code, const BarProfile& p, std::string text) {
        RhythmFinding f;
        f.code = std::move(code);
        f.bar = p.bar;
        f.track = p.track;
        f.section = sectionOf(p.bar);
        f.explanation = "Bar " + std::to_string(p.bar) + (f.section.empty() ? "" : " (" + f.section + ")") + ", " + p.track + " in " + p.meter + ": " + text;
        add(f);
    };
    for (const Track* t : tracks) {
        const auto& ps = byTrack[t->name];
        for (std::size_t i = 0; i < ps.size(); ++i) {
            const BarProfile& p = ps[i];
            if ((t->role == TrackRole::Drums || t->role == TrackRole::Bass) && p.onsets > 0 && (p.positions.empty() || p.positions.front() != 0))
                finding("rhythm.missing_downbeat", p, "the bar has " + std::to_string(p.onsets) + " onsets but none on the downbeat, which weakens the meter for a " +
                                                           roleName(t->role) + " part (intentional for anticipations).");
            if (p.offGrid > 0) finding("rhythm.off_grid", p, std::to_string(p.offGrid) + " onsets lie off the sixteenth grid (triplets or microtiming).");
            if (p.accentAlignment < -options.accentMargin)
                finding("rhythm.accent_against_meter", p, "weak positions are louder than strong ones by " + fmt2(-p.accentAlignment) +
                                                              " velocity on average, so the accents oppose the meter (intentional for displacement).");
            if (i > 0) {
                const BarProfile& q = ps[i - 1];
                if (q.density > 0 && p.density > 0 && sectionOf(q.bar) == sectionOf(p.bar)) {
                    const double ratio = p.density / q.density;
                    if (ratio > options.densityFactor || ratio < 1.0 / options.densityFactor)
                        finding("rhythm.density_jump", p, "density changes from " + fmt2(q.density) + " to " + fmt2(p.density) + " onsets per beat since bar " +
                                                               std::to_string(q.bar) + ".");
                }
            }
        }
    }
    // cross-track: coincidence and unison per section
    for (std::size_t i = 0; i < tracks.size(); ++i)
        for (std::size_t j = i + 1; j < tracks.size(); ++j) {
            const auto a = onsetsIn(c, *tracks[i], 0, totalBars), b = onsetsIn(c, *tracks[j], 0, totalBars);
            TrackPair tp;
            tp.a = tracks[i]->name;
            tp.b = tracks[j]->name;
            tp.coincidence = round4(1.0 - onsetDistance(a, b));
            rv.pairs.push_back(tp);
            for (const auto& s : c.sections) {
                if (s.bars < 2) continue;
                bool unison = true;
                for (int b0 = s.startBar; b0 < s.startBar + s.bars && unison && b0 < totalBars; ++b0) {
                    const auto& pa = byTrack[tp.a][static_cast<std::size_t>(b0)];
                    const auto& pb = byTrack[tp.b][static_cast<std::size_t>(b0)];
                    unison = !pa.positions.empty() && pa.positions == pb.positions;
                }
                if (!unison || s.startBar >= totalBars) continue;
                RhythmFinding f;
                f.code = "rhythm.unison";
                f.bar = s.startBar + 1;
                f.track = tp.a;
                f.section = s.label;
                f.explanation = "Bar " + std::to_string(s.startBar + 1) + ": " + tp.a + " and " + tp.b + " play identical onsets in every bar of section " + s.label +
                                " (" + std::to_string(s.bars) + " bars); a rhythmic unison, intentional for riffs, otherwise consider an interlocking part.";
                add(f);
            }
        }
    std::stable_sort(rv.findings.begin(), rv.findings.end(), [](const RhythmFinding& a, const RhythmFinding& b) {
        if (a.bar != b.bar) return a.bar < b.bar;
        if (a.track != b.track) return a.track < b.track;
        return a.code < b.code;
    });
    rv.summary = "Profiled " + std::to_string(tracks.size()) + " tracks over " + std::to_string(totalBars) + " bars: " + std::to_string(rv.findings.size()) +
                 " findings, " + std::to_string(rv.pairs.size()) + " track pairs.";
    if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rv.summary;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rv.findings.size() && i < 40; ++i) {
            Json o = Json::object();
            o["code"] = rv.findings[i].code;
            o["bar"] = rv.findings[i].bar;
            o["track"] = rv.findings[i].track;
            fs.push(o);
        }
        brief["findings"] = fs;
        rv.commentary = detail::providerCommentary(ctx, "rhythm specialist", brief, rv.provenance);
    }
    return rv;
}

Json rhythmReviewToJson(const RhythmReview& r) {
    Json j = Json::object();
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["truncated"] = r.truncated;
    j["provenance"] = provenanceToJson(r.provenance);
    Json ps = Json::array();
    for (const auto& p : r.profiles) {
        Json o = Json::object();
        o["track"] = p.track;
        o["bar"] = p.bar;
        o["meter"] = p.meter;
        o["onsets"] = p.onsets;
        Json pos = Json::array();
        for (int x : p.positions) pos.push(x);
        o["positions"] = pos;
        o["density"] = p.density;
        o["syncopation"] = p.syncopation;
        o["accent_alignment"] = p.accentAlignment;
        o["off_grid"] = p.offGrid;
        ps.push(o);
    }
    j["profiles"] = ps;
    Json pr = Json::array();
    for (const auto& p : r.pairs) {
        Json o = Json::object();
        o["a"] = p.a;
        o["b"] = p.b;
        o["coincidence"] = p.coincidence;
        pr.push(o);
    }
    j["pairs"] = pr;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["bar"] = f.bar;
        o["track"] = f.track;
        o["section"] = f.section;
        o["explanation"] = f.explanation;
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

RhythmResult proposeRhythms(const Snapshot& snapshot, const RhythmRequest& request, const RoleContext& ctx) {
    RhythmResult out;
    out.provenance.role = kRhythmSpecialistRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = bad(std::move(code), std::move(message));
        return out;
    };
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    if (request.candidates < 1 || request.candidates > kMaxRhythmCandidates) return fail("orch.rhythm.bad_request", "candidates must be 1..8");
    const mgl::TrackStmt* ts = detail::planTrack(base.plan, request.track);
    const Track* st = detail::trackByName(c, request.track);
    if (!ts || !st) return fail("orch.rhythm.bad_request", "the project has no track '" + request.track + "'");
    const auto sections = detail::planSections(base.plan);
    const auto ps = std::find_if(sections.begin(), sections.end(), [&](const detail::PlanSection& s) { return s.name == request.section; });
    const Section* sec = detail::sectionByLabel(c, request.section);
    if (ps == sections.end() || !sec) return fail("orch.rhythm.bad_request", "the plan has no section '" + request.section + "'");
    if (!request.partner.empty() && (request.partner == request.track || !detail::trackByName(c, request.partner)))
        return fail("orch.rhythm.bad_request", "the partner must be another existing track");
    if (!detail::engineIn(*ts, request.section)) return fail("orch.rhythm.bad_request", "track '" + request.track + "' does not play in section '" + request.section + "'");
    if (st->locked) return fail("orch.rhythm.locked", "track '" + request.track + "' is locked; only the user may unlock it");
    if (sec->locked) return fail("orch.rhythm.locked", "section '" + request.section + "' is locked; only the user may unlock it");

    const auto& registry = gen::GeneratorRegistry::builtin();
    auto compatible = [&](const gen::StrategyInfo& s) {
        return (s.category == "rhythm" || s.category == "groove") && std::find(s.roles.begin(), s.roles.end(), st->role) != s.roles.end();
    };
    std::vector<std::string> strategies;
    if (!request.strategies.empty()) {
        for (const auto& id : request.strategies) {
            auto info = registry.info(id);
            if (!info.ok() || !compatible(info.value()))
                return fail("orch.rhythm.bad_request", "strategy '" + id + "' is not a registered rhythm or groove strategy for role " + roleName(st->role));
            strategies.push_back(id);
        }
    } else {
        for (const auto& s : registry.list())
            if (compatible(s)) strategies.push_back(s.id);
        if (strategies.empty()) return fail("orch.rhythm.bad_request", "no rhythm or groove strategy supports role " + roleName(st->role));
        const std::size_t rot = static_cast<std::size_t>(ctx.seed % strategies.size());
        std::rotate(strategies.begin(), strategies.begin() + static_cast<std::ptrdiff_t>(rot), strategies.end());
    }

    const int bar0 = sec->startBar, bars = sec->bars;
    const auto current = onsetsIn(c, *st, bar0, bars);
    std::vector<Onset> partner;
    if (!request.partner.empty()) partner = onsetsIn(c, *detail::trackByName(c, request.partner), bar0, bars);
    const std::size_t maxAttempts = 4 * request.candidates;
    const std::string currentEngine = detail::engineIn(*ts, request.section).value_or("");
    for (std::size_t i = 0; i < maxAttempts && out.candidates.size() < request.candidates; ++i) {
        const std::string& id = strategies[i % strategies.size()];
        const std::uint64_t seed = ctx.seed + i / strategies.size();
        RhythmCandidate cand;
        cand.strategy = id;
        cand.seed = seed;
        if (currentEngine != id) {
            mgl::TxOp op;
            op.kind = mgl::TxOpKind::AdjustTrack;
            op.track = request.track;
            op.engine = id;
            cand.transaction.ops.push_back(op);
        }
        mgl::TxOp regen;
        regen.kind = mgl::TxOpKind::RegeneratePhrase;
        regen.track = request.track;
        regen.section = request.section;
        regen.seed = seed;
        cand.transaction.ops.push_back(regen);
        const std::string tag = id + " seed " + std::to_string(seed);
        const auto dry = detail::dryRun(base, cand.transaction);
        if (!dry.ok) {
            out.dropped.push_back(tag + ": " + dry.failure);
            continue;
        }
        const Track* rt = detail::trackByName(dry.project.score, request.track);
        cand.onsets = onsetsIn(dry.project.score, *rt, bar0, bars);
        if (cand.onsets.empty()) {
            out.dropped.push_back(tag + ": no onsets in the section");
            continue;
        }
        cand.distanceToCurrent = round4(onsetDistance(cand.onsets, current));
        if (cand.distanceToCurrent < kMinRhythmDistance) {
            out.dropped.push_back(tag + ": too close to the current rhythm");
            continue;
        }
        const bool tooClose = std::any_of(out.candidates.begin(), out.candidates.end(),
                                          [&](const RhythmCandidate& o) { return onsetDistance(cand.onsets, o.onsets) < kMinRhythmDistance; });
        if (tooClose) {
            out.dropped.push_back(tag + ": too close to an earlier candidate");
            continue;
        }
        int onsets = 0, offGrid = 0, syncBars = 0;
        double density = 0, sync = 0, accent = 0;
        const int total = std::max(1, dry.project.score.totalBars());
        for (int b = bar0; b < bar0 + bars; ++b) {
            const BarProfile p = profileOf(dry.project.score, *rt, b, total);
            onsets += p.onsets;
            offGrid += p.offGrid;
            density += p.density;
            accent += p.accentAlignment;
            if (p.onsets > 0) {
                sync += p.syncopation;
                ++syncBars;
            }
        }
        cand.onGridShare = onsets ? round4(1.0 - static_cast<double>(offGrid) / onsets) : 1.0;
        cand.density = round4(density / std::max(1, bars));
        cand.syncopation = syncBars ? round4(sync / syncBars) : 0.0;
        cand.accentAlignment = round4(accent / std::max(1, bars));
        if (!request.partner.empty()) cand.partnerCoincidence = round4(1.0 - onsetDistance(cand.onsets, partner));
        const double contrast = request.partner.empty() ? cand.distanceToCurrent : 1.0 - cand.partnerCoincidence;
        cand.score = round4(0.4 * cand.onGridShare + 0.3 * std::clamp(cand.accentAlignment / 40.0 + 0.5, 0.0, 1.0) + 0.3 * contrast);
        cand.transaction.baseRevision = snapshot.contentRevision;
        cand.rationale = "rhythm specialist: " + request.track + " in section " + request.section + " with " + id + " (seed " + std::to_string(seed) + "): " +
                         std::to_string(cand.onsets.size()) + " onsets, density " + fmt2(cand.density) + ", syncopation " + fmt2(cand.syncopation) + ", on-grid " +
                         fmt2(cand.onGridShare) + ", distance to current " + fmt2(cand.distanceToCurrent) +
                         (request.partner.empty() ? "" : ", coincidence with " + request.partner + " " + fmt2(cand.partnerCoincidence)) +
                         ". The engine applies to the whole track; only this section is regenerated.";
        out.candidates.push_back(std::move(cand));
    }
    for (std::size_t i = 0; i < out.candidates.size(); ++i)
        out.candidates[i].id = "rhythm-" + std::to_string(i + 1) + "-" + out.candidates[i].strategy + "-s" + std::to_string(out.candidates[i].seed);
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const RhythmCandidate& a, const RhythmCandidate& b) { return a.score > b.score; });
    if (out.candidates.empty()) out.error = bad("orch.rhythm.infeasible", "no distinct candidate within " + std::to_string(maxAttempts) + " attempts");
    return out;
}

ChangeRequest rhythmProposal(const Snapshot& snapshot, const RhythmCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kRhythmSpecialistRole, ChangeKind::Transaction);
    r.transaction = candidate.transaction;
    r.transaction.baseRevision = snapshot.contentRevision;
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
