// Genre specialist role (MG-215). See include/midigenesis/orchestration/genre_specialist.h.
// Targets come only from the MG-250 catalog profiles (generic conventions; no artist, work or recording) and the
// MG-261/264/265 advisory, uncalibrated style ranges; style expectations are culture and style dependent (S018 tonal
// expectations across cultures; S020 groove responses depend on style), so targets are conventions to state and
// check, never quality or authenticity. Adaptation uses the profile's registered strategies through MGL transactions
// and a tempo plan revision; exceptions are explicit records; imitation requests are refused.
#include "midigenesis/orchestration/genre_specialist.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <set>
#include <tuple>

#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/generators/genre_profiles.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/song.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

std::string fmt2(double x) {
    std::string s = std::to_string(std::round(x * 100.0) / 100.0);
    return s.substr(0, s.find('.') + 3);
}

std::string bpmText(double bpm) {
    const double r = std::round(bpm * 10.0) / 10.0;
    std::string s = std::to_string(r);
    s = s.substr(0, s.find('.') + 2);
    if (s.size() > 2 && s.substr(s.size() - 2) == ".0") s.resize(s.size() - 2);
    return s;
}

// Values within `tol` of a range bound count as inside (tempo maps store microseconds per quarter, so a BPM read back
// may differ from the written one by a rounding step); returns the deviation with that tolerance applied.
double inRangeTolerance(double deviation, double tol = 1e-4) { return deviation <= tol ? 0.0 : deviation; }

std::string meterText(int n, int d) { return std::to_string(n) + "/" + std::to_string(d); }

bool isCore(const std::string& id) { return id == "tempo" || id == "meter" || id == "key_mode" || id == "harmonic_rhythm" || id.rfind("role:", 0) == 0; }

std::string metricStyleFor(const gen::GenreProfile& p) {
    const auto names = analysis::styleNames();
    if (std::find(names.begin(), names.end(), p.preset.id) != names.end()) return p.preset.id;
    if (p.family == "classical") return "common_practice";
    if (p.family == "popular") return "pop_rock";
    if (p.family == "electronic") return "electronic";
    return {};
}

// Core targets (tempo, meter, key mode, harmonic rhythm, roles) of a composition against a profile.
std::vector<GenreTarget> coreTargets(const Composition& c, const gen::GenreProfile& p) {
    std::vector<GenreTarget> out;
    const std::string src = "genre profile " + p.preset.id;
    {
        GenreTarget t;
        t.id = "tempo";
        t.source = src;
        t.expected = bpmText(p.preset.tempoMin) + "-" + bpmText(p.preset.tempoMax) + " BPM";
        std::string act;
        double dev = 0.0;  // soft range: the largest relative distance of any tempo outside the range
        const auto& tempos = c.timeMap.tempos();
        for (const auto& tc : tempos) {
            act += (act.empty() ? "" : ", ") + bpmText(tc.bpm());
            dev = std::max(dev, inRangeTolerance(gen::tempoRangeDeviation(p.preset, tc.bpm())));
        }
        t.actual = tempos.empty() ? "unknown" : act + " BPM";
        t.status = tempos.empty() ? "unknown" : dev <= 0 ? "met" : "missed";
        t.deviation = dev;
        t.penalty = gen::softRangePenalty(dev);
        t.soft = true;
        out.push_back(t);
    }
    {
        GenreTarget t;
        t.id = "meter";
        t.source = src;
        t.expected = meterText(p.meterNumerator, p.meterDenominator);
        std::string act;
        bool ok = true;
        for (const auto& m : c.timeMap.meters()) {
            act += (act.empty() ? "" : ", ") + meterText(m.numerator, m.denominator);
            ok = ok && m.numerator == p.meterNumerator && m.denominator == p.meterDenominator;
        }
        t.actual = c.timeMap.meters().empty() ? "unknown" : act;
        t.status = c.timeMap.meters().empty() ? "unknown" : ok ? "met" : "missed";
        t.penalty = t.status == "missed" ? 1.0 : 0.0;
        out.push_back(t);
    }
    {
        GenreTarget t;
        t.id = "key_mode";
        t.source = src;
        t.expected = p.preset.defaultKey.scale;
        t.actual = c.key.scale;
        t.status = c.key.scale.empty() ? "unknown" : c.key.scale == p.preset.defaultKey.scale ? "met" : "missed";
        t.penalty = t.status == "missed" ? 1.0 : 0.0;
        out.push_back(t);
    }
    {
        GenreTarget t;
        t.id = "harmonic_rhythm";
        t.source = src;
        t.soft = true;
        t.expected = std::to_string(p.preset.barsPerChord) + " bars per chord (" + fmt2(0.5 * p.preset.barsPerChord) + ".." + fmt2(2.0 * p.preset.barsPerChord) + ")";
        double sum = 0;
        int n = 0;
        for (const auto& ch : c.chords) {
            const int bar = c.timeMap.tickToBar(ch.start).bar;
            const Tick len = c.timeMap.ticksPerBar(bar);
            if (len <= 0 || ch.duration <= 0) continue;
            sum += static_cast<double>(ch.duration) / static_cast<double>(len);
            ++n;
        }
        if (n == 0) {
            t.actual = "unknown (no chords)";
            t.status = "unknown";
        } else {
            const double mean = sum / n;
            t.actual = fmt2(mean) + " bars per chord";
            t.deviation = inRangeTolerance(gen::rangeDeviation(mean, 0.5 * p.preset.barsPerChord, 2.0 * p.preset.barsPerChord), 1e-9);
            t.penalty = gen::softRangePenalty(t.deviation);
            t.status = t.deviation <= 0 ? "met" : "missed";
        }
        out.push_back(t);
    }
    std::vector<TrackRole> seen;
    for (const auto& rs : p.preset.roles) {
        if (std::find(seen.begin(), seen.end(), rs.role) != seen.end()) continue;
        seen.push_back(rs.role);
        GenreTarget t;
        t.id = "role:" + roleName(rs.role);
        t.source = src;
        t.expected = "a " + roleName(rs.role) + " track with notes";
        std::vector<std::string> names;
        for (const auto& tr : c.tracks)
            if (tr.role == rs.role && !tr.notes.empty()) names.push_back(tr.name);
        t.tracks = names;
        t.actual = names.empty() ? "none" : std::to_string(names.size()) + " track(s)";
        t.status = names.empty() ? "missed" : "met";
        t.penalty = names.empty() ? 1.0 : 0.0;
        out.push_back(t);
    }
    return out;
}

// Advisory engine targets: every score track whose role the profile lists with a strategy.
std::vector<GenreTarget> engineTargets(const mgl::Project& proj, const gen::GenreProfile& p) {
    std::vector<GenreTarget> out;
    for (const auto& tr : proj.score.tracks) {
        auto rs = std::find_if(p.preset.roles.begin(), p.preset.roles.end(), [&](const gen::RoleSpec& r) { return r.role == tr.role && !r.strategy.empty(); });
        if (rs == p.preset.roles.end()) continue;
        GenreTarget t;
        t.id = "engine:" + tr.name;
        t.source = "genre profile " + p.preset.id + " (" + roleName(tr.role) + " strategy)";
        t.advisory = true;
        t.expected = rs->strategy;
        const mgl::TrackStmt* ts = detail::planTrack(proj.plan, tr.name);
        t.actual = ts ? ts->engine.value_or("") : tr.engine;
        if (t.actual.empty()) t.actual = "(none)";
        t.status = t.actual == t.expected ? "met" : "missed";
        t.tracks = {tr.name};
        out.push_back(t);
    }
    return out;
}

GenreMatch scoreOf(const std::vector<GenreTarget>& targets, const gen::GenreProfile& p) {
    GenreMatch m;
    m.profile = p.preset.id;
    m.family = p.family;
    double credit = 0.0;  // soft ranges: a missed range target keeps 1 - penalty of its credit
    for (const auto& t : targets) {
        if (!isCore(t.id)) continue;
        if (t.status == "met") {
            ++m.met;
            credit += 1.0;
        } else if (t.status == "missed") {
            ++m.missed;
            credit += 1.0 - std::clamp(t.penalty, 0.0, 1.0);
        } else if (t.status == "unknown") {
            ++m.unknown;
        }
    }
    m.score = m.met + m.missed > 0 ? std::round(credit / (m.met + m.missed) * 10000.0) / 10000.0 : 0.0;
    return m;
}

std::string trim(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    return s.substr(i);
}

// Intent exceptions: hard tempo, meter and key constraints that conflict with the profile target.
std::vector<GenreException> intentExceptions(const std::vector<IntentConstraint>& cs, const gen::GenreProfile& p) {
    std::vector<GenreException> out;
    for (const auto& ic : cs) {
        if (!ic.hard) continue;
        const std::string v = detail::lower(trim(ic.value));
        std::string target, expected;
        if (ic.kind == ConstraintKind::Tempo) {
            char* end = nullptr;
            const double bpm = std::strtod(v.c_str(), &end);
            if (end == v.c_str() || bpm <= 0) continue;
            if (inRangeTolerance(gen::tempoRangeDeviation(p.preset, bpm)) <= 0) continue;
            target = "tempo";
            expected = bpmText(p.preset.tempoMin) + "-" + bpmText(p.preset.tempoMax) + " BPM";
        } else if (ic.kind == ConstraintKind::Meter) {
            if (v == meterText(p.meterNumerator, p.meterDenominator) || v.find('/') == std::string::npos) continue;
            target = "meter";
            expected = meterText(p.meterNumerator, p.meterDenominator);
        } else if (ic.kind == ConstraintKind::Key) {
            const bool hasMode = v.find("major") != std::string::npos || v.find("minor") != std::string::npos;
            if (!hasMode || v.find(p.preset.defaultKey.scale) != std::string::npos) continue;
            target = "key_mode";
            expected = p.preset.defaultKey.scale;
        } else {
            continue;
        }
        GenreException e;
        e.target = target;
        e.origin = "intent";
        e.owner = ic.owner.empty() ? std::string(kUserAuthor) : ic.owner;
        e.reason = "hard intent constraint '" + ic.id + "' (" + ic.value + ") takes precedence over " + expected;
        out.push_back(e);
    }
    return out;
}

const char* const kImitationPhrases[] = {"in the style of", "style of", "sounds like", "sound like", "imitate", "imitation of", "cover of",
                                         "copy of", "like the song", "like the band"};

}  // namespace

std::optional<std::string> artistReference(const std::string& text) {
    const std::string l = detail::lower(text);
    for (const char* p : kImitationPhrases)
        if (l.find(p) != std::string::npos) return std::string(p);
    return std::nullopt;
}

std::vector<GenreMatch> rankGenreProfiles(const Snapshot& snapshot) {
    std::vector<GenreMatch> out;
    for (const auto& p : gen::genreProfiles()) out.push_back(scoreOf(coreTargets(snapshot.project.score, p), p));
    std::stable_sort(out.begin(), out.end(), [](const GenreMatch& a, const GenreMatch& b) { return a.score > b.score; });
    return out;
}

GenreReview analyseGenre(const Snapshot& snapshot, const GenreOptions& options, const RoleContext& ctx) {
    GenreReview rv;
    rv.provenance.role = kGenreSpecialistRole;
    if (auto ref = artistReference(options.styleHint)) {
        rv.error = "orch.genre.artist_reference";
        rv.summary = "The style hint refers to an artist or a work (\"" + *ref + "\"); only catalog genre profiles are used, never imitation.";
        return rv;
    }
    for (const auto& e : options.exceptions)
        if (trim(e.reason).empty()) {
            rv.error = "orch.genre.bad_exception";
            rv.summary = "The exception for '" + e.target + "' has no reason; every exception must state why.";
            return rv;
        }
    const Composition& c = snapshot.project.score;
    auto add = [&](std::string code, FindingSeverity sev, int bar, std::string target, std::vector<std::string> tracks, std::string text) {
        GenreFinding f;
        f.code = std::move(code);
        f.severity = sev;
        f.bar = bar;
        f.target = std::move(target);
        f.tracks = std::move(tracks);
        f.explanation = "Bar " + std::to_string(bar) + (f.target.empty() ? "" : " (" + f.target + ")") + ": " + text;
        rv.findings.push_back(std::move(f));
    };
    const auto ranking = rankGenreProfiles(snapshot);
    for (std::size_t i = 0; i < ranking.size() && i < kMaxGenreRanking; ++i) rv.ranking.push_back(ranking[i]);
    std::optional<gen::GenreProfile> profile;
    if (!options.profile.empty()) {
        auto p = gen::findGenreProfile(options.profile);
        if (!p.ok()) {
            rv.error = "orch.genre.unknown_profile";
            rv.summary = "'" + options.profile + "' is not a catalog genre profile.";
            return rv;
        }
        profile = p.value();
        rv.selection = "request";
    } else {
        for (const auto& ic : snapshot.constraints) {
            if (ic.kind != ConstraintKind::Genre) continue;
            auto p = gen::findGenreProfile(detail::lower(trim(ic.value)));
            if (p.ok() && !profile) {
                profile = p.value();
                rv.selection = "intent";
            } else if (!p.ok()) {
                add("genre.unknown_profile", FindingSeverity::Info, 1, "", {}, "the genre intent constraint '" + ic.id + "' names no catalog profile; it is ignored.");
            }
        }
        if (!profile && !ranking.empty()) {
            profile = gen::findGenreProfile(ranking.front().profile).value();
            rv.selection = "best_match";
        }
    }
    if (!profile) {
        rv.error = "orch.genre.no_profile";
        rv.summary = "The genre catalog is empty.";
        return rv;
    }
    const gen::GenreProfile& p = *profile;
    rv.profile = p.preset.id;
    rv.family = p.family;
    rv.metricStyle = metricStyleFor(p);
    rv.targets = coreTargets(c, p);
    for (auto& t : engineTargets(snapshot.project, p)) rv.targets.push_back(std::move(t));
    if (!rv.metricStyle.empty()) {
        const auto values = analysis::computeAllMetrics(c);
        for (const auto& st : analysis::styleTargets()) {
            if (st.style != rv.metricStyle) continue;
            GenreTarget t;
            t.id = "metric:" + st.metricId;
            t.advisory = true;
            t.soft = true;
            t.source = "style " + st.style + ": " + st.rationale;
            t.expected = "[" + fmt2(st.low) + ", " + fmt2(st.high) + "]";
            auto it = std::find_if(values.begin(), values.end(), [&](const analysis::MetricValue& v) { return v.id == st.metricId; });
            if (it == values.end() || it->unknown) {
                t.actual = "unknown";
                t.status = "unknown";
            } else {
                t.actual = fmt2(it->value);
                const auto fit = analysis::interpretMetric(*it, st.style);
                t.status = fit == analysis::TargetFit::Within ? "met" : fit == analysis::TargetFit::Unknown ? "unknown" : "missed";
                if (t.status == "missed") {
                    // MG-661: soft range - relative distance outside the style range and its soft penalty
                    t.deviation = inRangeTolerance(gen::rangeDeviation(it->value, st.low, st.high), 1e-9);
                    t.penalty = gen::softRangePenalty(t.deviation);
                    analysis::LocalizationOptions lo;
                    lo.kinds = {analysis::SliceKind::Bar};
                    if (auto loc = analysis::localizeMetric(c, st.metricId, lo))
                        for (std::size_t k = 0; k < loc->flagged.size() && t.bars.size() < 3; ++k) t.bars.push_back(loc->slices[loc->flagged[k].slice].startBar + 1);
                }
            }
            rv.targets.push_back(std::move(t));
        }
        // MG-661 (R6-049): human-referenced bands of the metric style, cited and soft; none when no band exists.
        const analysis::StyleBandSet& bands = options.styleBands ? *options.styleBands : analysis::builtinStyleBands();
        const auto diag = analysis::diagnoseStyleBands(values, rv.metricStyle, bands);
        for (const auto& e : diag.entries) {
            GenreTarget t;
            t.id = "band:" + e.metricId;
            t.advisory = true;
            t.soft = true;
            t.source = "human reference " + e.sourceKey + " (" + e.measure + ", " + e.locator + "); " + analysis::kStyleBandSoftLabel;
            t.expected = "[" + fmt2(e.low) + ", " + fmt2(e.high) + "]";
            t.actual = e.known ? fmt2(e.value) : "unknown";
            t.status = !e.known ? "unknown" : e.status == analysis::TargetFit::Within ? "met" : "missed";
            t.deviation = e.deviation;
            t.penalty = e.penalty;
            rv.targets.push_back(std::move(t));
        }
    }
    // exceptions: intent first, then request; the first exception of a target wins
    std::vector<GenreException> all = intentExceptions(snapshot.constraints, p);
    all.insert(all.end(), options.exceptions.begin(), options.exceptions.end());
    std::set<std::string> excepted;
    for (const auto& e : all) {
        auto t = std::find_if(rv.targets.begin(), rv.targets.end(), [&](const GenreTarget& x) { return x.id == e.target; });
        if (t == rv.targets.end()) {
            add("genre.unused_exception", FindingSeverity::Info, 1, e.target, {}, "the exception names no target of profile " + p.preset.id + "; it is not applied.");
            continue;
        }
        if (!excepted.insert(e.target).second) continue;
        t->status = "excepted";
        t->exception = e.reason;
        rv.exceptions.push_back(e);
        add("genre.exception", FindingSeverity::Info, t->bars.empty() ? 1 : t->bars.front(), t->id, t->tracks,
            "excepted by " + e.owner + " (" + e.origin + "): " + e.reason + ". Expected " + t->expected + ", measured " + t->actual + ".");
    }
    for (const auto& t : rv.targets)
        if (t.status == "missed") {
            // soft ranges: a range target slightly outside its range is a note, further out a warning, never a rejection
            const bool range = t.deviation > 0;
            const bool warn = !t.advisory && (!range || t.deviation > gen::kSoftRangeWarnDeviation);
            const std::string soft = range ? " " + fmt2(100.0 * t.deviation) + "% outside the range (soft target, penalty " + fmt2(t.penalty) + ")" : "";
            add("genre.target_missed", warn ? FindingSeverity::Warning : FindingSeverity::Info, t.bars.empty() ? 1 : t.bars.front(), t.id, t.tracks,
                p.preset.id + " expects " + t.expected + "; measured " + t.actual + soft + " (" + t.source + ").");
        }
    std::stable_sort(rv.findings.begin(), rv.findings.end(), [](const GenreFinding& a, const GenreFinding& b) {
        if (a.bar != b.bar) return a.bar < b.bar;
        if (a.code != b.code) return a.code < b.code;
        return a.target < b.target;
    });
    const GenreMatch m = scoreOf(rv.targets, p);
    rv.summary = "Profile " + p.preset.id + " (" + rv.selection + "): " + std::to_string(m.met) + " of " + std::to_string(m.met + m.missed) +
                 " core targets met, " + std::to_string(rv.exceptions.size()) + " exceptions; targets are catalog conventions, not quality.";
    if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rv.summary;
        Json ts = Json::array();
        for (const auto& t : rv.targets) {
            if (!isCore(t.id) && t.status != "missed") continue;
            Json o = Json::object();
            o["target"] = t.id;
            o["status"] = t.status;
            o["expected"] = t.expected;
            ts.push(o);
        }
        brief["targets"] = ts;
        std::string text = detail::providerCommentary(ctx, "genre specialist", brief, rv.provenance);
        if (!text.empty() && artistReference(text)) {
            text.clear();
            rv.provenance.source = ProvenanceSource::Offline;
            rv.provenance.fallbackReason = "commentary references an artist or work";
        }
        rv.commentary = text;
    }
    return rv;
}

Json genreReviewToJson(const GenreReview& r) {
    Json j = Json::object();
    j["error"] = r.error;
    j["profile"] = r.profile;
    j["family"] = r.family;
    j["metric_style"] = r.metricStyle;
    j["selection"] = r.selection;
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["provenance"] = provenanceToJson(r.provenance);
    Json rk = Json::array();
    for (const auto& m : r.ranking) {
        Json o = Json::object();
        o["profile"] = m.profile;
        o["family"] = m.family;
        o["score"] = m.score;
        o["met"] = m.met;
        o["missed"] = m.missed;
        o["unknown"] = m.unknown;
        rk.push(o);
    }
    j["ranking"] = rk;
    Json ts = Json::array();
    for (const auto& t : r.targets) {
        Json o = Json::object();
        o["id"] = t.id;
        o["expected"] = t.expected;
        o["actual"] = t.actual;
        o["status"] = t.status;
        o["source"] = t.source;
        o["advisory"] = t.advisory;
        Json bs = Json::array();
        for (int b : t.bars) bs.push(b);
        o["bars"] = bs;
        Json tr = Json::array();
        for (const auto& x : t.tracks) tr.push(x);
        o["tracks"] = tr;
        o["exception"] = t.exception;
        o["deviation"] = t.deviation;
        o["penalty"] = t.penalty;
        o["soft"] = t.soft;
        ts.push(o);
    }
    j["targets"] = ts;
    Json es = Json::array();
    for (const auto& e : r.exceptions) {
        Json o = Json::object();
        o["target"] = e.target;
        o["reason"] = e.reason;
        o["owner"] = e.owner;
        o["origin"] = e.origin;
        es.push(o);
    }
    j["exceptions"] = es;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["bar"] = f.bar;
        o["target"] = f.target;
        Json tr = Json::array();
        for (const auto& x : f.tracks) tr.push(x);
        o["tracks"] = tr;
        o["explanation"] = f.explanation;
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

GenreResult proposeGenre(const Snapshot& snapshot, const GenreRequest& request, const RoleContext& ctx) {
    GenreResult out;
    out.provenance.role = kGenreSpecialistRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = GenreError{std::move(code), std::move(message)};
        return out;
    };
    if (auto ref = artistReference(request.styleHint))
        return fail("orch.genre.artist_reference", "the style hint refers to an artist or a work (\"" + *ref + "\"); only catalog genre profiles are used");
    if (request.candidates < 1 || request.candidates > kMaxGenreCandidates) return fail("orch.genre.bad_request", "candidates must be 1..8");
    auto prof = gen::findGenreProfile(request.profile);
    if (!prof.ok()) return fail("orch.genre.bad_request", "'" + request.profile + "' is not a catalog genre profile");
    for (const auto& t : request.targets)
        if (t != "tempo" && t != "engines") return fail("orch.genre.bad_request", "unknown adaptation target '" + t + "' (tempo, engines)");
    const bool wantTempo = request.targets.empty() || std::find(request.targets.begin(), request.targets.end(), "tempo") != request.targets.end();
    const bool wantEngines = request.targets.empty() || std::find(request.targets.begin(), request.targets.end(), "engines") != request.targets.end();
    GenreOptions o;
    o.profile = request.profile;
    o.exceptions = request.exceptions;
    const GenreReview rv = analyseGenre(snapshot, o);
    if (rv.error == "orch.genre.bad_exception") return fail("orch.genre.bad_request", rv.summary);
    if (!rv.error.empty()) return fail("orch.genre.bad_request", rv.summary);
    for (const auto& f : rv.findings)
        if (f.code == "genre.unused_exception") return fail("orch.genre.bad_request", "the exception for '" + f.target + "' names no target of profile " + request.profile);
    const gen::GenreProfile& p = prof.value();
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    const std::uint64_t planSeed = c.seed != 0 ? c.seed : 1;
    std::vector<std::string> honoured;
    for (const auto& e : rv.exceptions) honoured.push_back(e.target);
    auto keysOf = [](const Track& t) {
        std::vector<std::tuple<Tick, int, Tick, int, int>> v;
        for (const auto& n : t.notes) v.push_back({n.start, n.pitch, n.duration, n.velocity, static_cast<int>(n.articulation)});
        std::sort(v.begin(), v.end());
        return v;
    };
    for (const auto& t : rv.targets) {
        if (t.status == "excepted") {
            out.dropped.push_back(t.id + ": excepted (" + t.exception + ")");
            continue;
        }
        if (t.status != "missed") continue;
        if (t.id == "tempo" || t.id.rfind("engine:", 0) == 0) continue;
        std::string owner = "advisory convention, reported only";
        if (t.id == "meter" || t.id == "key_mode") owner = "changing the metre or key rewrites the piece (lead composer)";
        else if (t.id == "harmonic_rhythm") owner = "harmonic rhythm belongs to the harmony specialist";
        else if (t.id.rfind("role:", 0) == 0) owner = "adding a track belongs to the orchestrator";
        out.dropped.push_back(t.id + ": out of scope (" + owner + ")");
    }
    // tempo
    const GenreTarget* tempo = nullptr;
    for (const auto& t : rv.targets)
        if (t.id == "tempo") tempo = &t;
    if (wantTempo && tempo && tempo->status == "missed") {
        mgl::Document plan = base.plan;
        auto clampBpm = [&](double b) { return std::clamp(b, p.preset.tempoMin, p.preset.tempoMax); };
        std::string before, after;
        if (plan.tempos.empty()) {
            const double cur = c.timeMap.tempos().empty() ? 120.0 : c.timeMap.tempos().front().bpm();
            mgl::TempoStmt ts;
            ts.bpm = clampBpm(cur);
            plan.tempos.push_back(ts);
            before = bpmText(cur);
            after = bpmText(ts.bpm);
        } else {
            for (auto& ts : plan.tempos) {
                before += (before.empty() ? "" : ", ") + bpmText(ts.bpm);
                ts.bpm = clampBpm(ts.bpm);
                after += (after.empty() ? "" : ", ") + bpmText(ts.bpm);
            }
        }
        const auto dry = detail::planDryRun(base, plan, planSeed);
        if (!dry.ok) {
            out.dropped.push_back("tempo: " + dry.failure);
        } else {
            const Composition& rc = dry.project.score;
            bool inRange = !rc.timeMap.tempos().empty();
            for (const auto& tc : rc.timeMap.tempos()) inRange = inRange && inRangeTolerance(gen::tempoRangeDeviation(p.preset, tc.bpm())) <= 0;
            bool same = rc.tracks.size() == c.tracks.size();
            for (std::size_t i = 0; same && i < c.tracks.size(); ++i) same = keysOf(c.tracks[i]) == keysOf(rc.tracks[i]);
            if (!inRange) out.dropped.push_back("tempo: the revised plan does not bring every tempo into range");
            else if (!same) out.dropped.push_back("tempo: recompiling the plan would change notes");
            else {
                GenreCandidate cand;
                cand.target = "tempo";
                cand.before = before + " BPM";
                cand.after = after + " BPM";
                cand.seed = planSeed;
                cand.kind = ChangeKind::PlanRevision;
                cand.plan = std::move(plan);
                cand.honoredExceptions = honoured;
                cand.score = scoreOf(coreTargets(rc, p), p).score;
                cand.rationale = "genre specialist: tempo " + cand.before + " -> " + cand.after + " to reach the " + p.preset.id + " range " + tempo->expected +
                                 "; every note unchanged" + (honoured.empty() ? "" : "; exceptions honoured: " + std::to_string(honoured.size())) + ".";
                out.candidates.push_back(std::move(cand));
            }
        }
    }
    // engines
    const auto& registry = gen::GeneratorRegistry::builtin();
    const auto planSecs = detail::planSections(base.plan);
    for (const auto& t : rv.targets) {
        if (!wantEngines || t.id.rfind("engine:", 0) != 0 || t.status != "missed") continue;
        if (out.candidates.size() >= request.candidates) {
            out.dropped.push_back(t.id + ": candidate limit reached");
            continue;
        }
        const std::string name = t.id.substr(7);
        const Track* tr = detail::trackByName(c, name);
        const mgl::TrackStmt* ts = detail::planTrack(base.plan, name);
        if (!tr || !ts) {
            out.dropped.push_back(t.id + ": the plan has no track '" + name + "'");
            continue;
        }
        if (tr->locked) {
            out.dropped.push_back(t.id + ": track '" + name + "' is locked; only the user may unlock it");
            continue;
        }
        if (std::any_of(ts->overrides.begin(), ts->overrides.end(), [](const mgl::SectionOverride& ov) { return ov.engine.has_value(); })) {
            out.dropped.push_back(t.id + ": a section override sets the engine of '" + name + "'; remove it first");
            continue;
        }
        auto info = registry.info(t.expected);
        if (!info.ok() || std::find(info.value().roles.begin(), info.value().roles.end(), tr->role) == info.value().roles.end()) {
            out.dropped.push_back(t.id + ": strategy '" + t.expected + "' is not registered for the " + roleName(tr->role) + " role");
            continue;
        }
        GenreCandidate cand;
        cand.target = t.id;
        cand.track = name;
        cand.strategy = t.expected;
        cand.before = t.actual;
        cand.after = t.expected;
        cand.seed = ctx.seed;
        cand.kind = ChangeKind::Transaction;
        mgl::TxOp set;
        set.kind = mgl::TxOpKind::AdjustTrack;
        set.track = name;
        set.engine = t.expected;
        cand.transaction.ops.push_back(set);
        for (const auto& s : planSecs) {
            if (!detail::engineIn(*ts, s.name)) continue;
            mgl::TxOp regen;
            regen.kind = mgl::TxOpKind::RegeneratePhrase;
            regen.track = name;
            regen.section = s.name;
            regen.seed = ctx.seed;
            cand.transaction.ops.push_back(regen);
        }
        const auto dry = detail::dryRun(base, cand.transaction);
        if (!dry.ok) {
            out.dropped.push_back(t.id + ": " + dry.failure);
            continue;
        }
        const Composition& rc = dry.project.score;
        bool others = rc.tracks.size() == c.tracks.size();
        for (std::size_t i = 0; others && i < c.tracks.size(); ++i)
            if (c.tracks[i].name != name) others = keysOf(c.tracks[i]) == keysOf(rc.tracks[i]);
        const mgl::TrackStmt* rts = detail::planTrack(dry.project.plan, name);
        if (!others) {
            out.dropped.push_back(t.id + ": notes of other tracks changed");
            continue;
        }
        if (!rts || rts->engine.value_or("") != t.expected) {
            out.dropped.push_back(t.id + ": the plan engine is not the profile strategy after the change");
            continue;
        }
        const auto after = engineTargets(dry.project, p);
        int met = 0;
        for (const auto& a : after) met += a.status == "met" ? 1 : 0;
        cand.score = after.empty() ? 0 : std::round(static_cast<double>(met) / after.size() * 10000.0) / 10000.0;
        cand.honoredExceptions = honoured;
        cand.transaction.baseRevision = snapshot.contentRevision;
        cand.rationale = "genre specialist: " + name + " switches from " + cand.before + " to the " + p.preset.id + " strategy " + cand.after +
                         " (regenerated in every section it plays, seed " + std::to_string(ctx.seed) + "); other tracks unchanged" +
                         (honoured.empty() ? "" : "; exceptions honoured: " + std::to_string(honoured.size())) + ".";
        out.candidates.push_back(std::move(cand));
    }
    if (out.candidates.size() > request.candidates) out.candidates.resize(request.candidates);
    for (std::size_t i = 0; i < out.candidates.size(); ++i) {
        const auto& cd = out.candidates[i];
        out.candidates[i].id = "genre-" + std::to_string(i + 1) + "-" + (cd.track.empty() ? std::string("tempo") : cd.track) + "-s" + std::to_string(cd.seed);
    }
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const GenreCandidate& a, const GenreCandidate& b) { return a.score > b.score; });
    if (out.candidates.empty())
        out.error = GenreError{"orch.genre.infeasible", "no adaptation remains for profile " + request.profile + " (excepted, locked, already met or out of scope)"};
    return out;
}

ChangeRequest genreProposal(const Snapshot& snapshot, const GenreCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kGenreSpecialistRole, candidate.kind);
    if (candidate.kind == ChangeKind::PlanRevision) {
        r.plan = candidate.plan;
        r.seed = candidate.seed;
    } else {
        r.transaction = candidate.transaction;
        r.transaction.baseRevision = snapshot.contentRevision;
    }
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
