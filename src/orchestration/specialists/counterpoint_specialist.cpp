// Counterpoint specialist role (MG-210). See include/midigenesis/orchestration/counterpoint_specialist.h.
// Rules follow the general two-voice species pedagogy (S001, Fux as edited by Mann); crossings and parallel perfects
// are avoided because they weaken the perceptual independence of voices (S002, Huron); two-voice tracks are separated
// by pitch continuity (S061). Thresholds are original defaults (spacing 19 and similar run 3 match the MG-229
// generator constants). Candidates come only from the registered counterpoint and canon strategies; no exercise,
// melody or artist style is copied.
#include "midigenesis/orchestration/counterpoint_specialist.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/generators/math.h"
#include "specialist_util.h"

namespace mg::orch {

namespace {

double round4(double x) { return std::round(x * 10000.0) / 10000.0; }

std::string fmt2(double x) {
    std::string s = std::to_string(std::round(x * 100.0) / 100.0);
    return s.substr(0, s.find('.') + 3);
}

bool isDrumTrack(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel; }

std::vector<Note> sorted(std::vector<Note> v) {
    std::sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}

// Highest number of notes sounding at one onset.
int maxPolyphony(const std::vector<Note>& notes) {
    int best = 0;
    for (const auto& n : notes) {
        int k = 0;
        for (const auto& m : notes)
            if (m.start <= n.start && m.end() > n.start) ++k;
        best = std::max(best, k);
    }
    return best;
}

// Continuity split of a track into two voices (spec Clarifications). Returns false on a third simultaneous voice.
bool splitVoices(const std::vector<Note>& input, std::vector<Note>& upper, std::vector<Note>& lower) {
    const auto notes = sorted(input);
    std::vector<Note> v[2];
    auto freeAt = [&](int i, Tick t) { return v[i].empty() || v[i].back().end() <= t; };
    auto last = [&](int i) { return v[i].back().pitch; };
    std::size_t k = 0;
    while (k < notes.size()) {
        std::size_t j = k;
        while (j < notes.size() && notes[j].start == notes[k].start) ++j;
        const Tick t = notes[k].start;
        if (j - k > 2) return false;
        if (j - k == 2) {
            if (!freeAt(0, t) || !freeAt(1, t)) return false;
            const Note& hi = notes[k + 1];
            const Note& lo = notes[k];
            auto cost = [&](int i, int p) { return v[i].empty() ? 0 : std::abs(last(i) - p); };
            const int straight = cost(0, hi.pitch) + cost(1, lo.pitch), swapped = cost(1, hi.pitch) + cost(0, lo.pitch);
            bool hiTo0 = straight < swapped;
            if (straight == swapped) hiTo0 = (v[0].empty() ? -1 : last(0)) >= (v[1].empty() ? -1 : last(1));
            v[hiTo0 ? 0 : 1].push_back(hi);
            v[hiTo0 ? 1 : 0].push_back(lo);
        } else {
            const Note& n = notes[k];
            const bool f0 = freeAt(0, t), f1 = freeAt(1, t);
            int to = 0;
            if (f0 && !f1) to = 0;
            else if (f1 && !f0) to = 1;
            else if (!f0 && !f1) return false;
            else if (v[0].empty() && v[1].empty()) to = 0;
            else if (v[0].empty() || v[1].empty()) {
                const int full = v[0].empty() ? 1 : 0;
                to = std::abs(last(full) - n.pitch) > 7 ? 1 - full : full;
            } else {
                to = std::abs(last(0) - n.pitch) <= std::abs(last(1) - n.pitch) ? 0 : 1;
            }
            v[to].push_back(n);
        }
        k = j;
    }
    auto mean = [](const std::vector<Note>& ns) {
        double s = 0;
        for (const auto& n : ns) s += n.pitch;
        return ns.empty() ? 0.0 : s / static_cast<double>(ns.size());
    };
    const bool zeroUp = mean(v[0]) >= mean(v[1]);
    upper = v[zeroUp ? 0 : 1];
    lower = v[zeroUp ? 1 : 0];
    return true;
}

// MG-2035: continuity split of a track into three voices (spec 2035 Clarifications). Notes starting together keep their
// pitch order across the voices; among the voices free at that moment the assignment with the smallest total leap from
// each voice's last pitch wins (a voice with no note yet costs nothing); ties go to the outer voices first. The voices
// are then named upper, middle and lower by mean pitch. Returns false when a note finds no free voice.
bool splitThreeVoices(const std::vector<Note>& input, std::vector<Note>& upper, std::vector<Note>& middle, std::vector<Note>& lower) {
    const auto notes = sorted(input);
    std::vector<Note> v[3];  // 0 upper, 1 middle, 2 lower (by intent; renamed by mean pitch at the end)
    // Candidate voice lists in tie order, per group size; notes of a group go highest first to the listed voices.
    static const std::vector<std::vector<int>> kOne = {{0}, {2}, {1}};
    static const std::vector<std::vector<int>> kTwo = {{0, 2}, {0, 1}, {1, 2}};
    static const std::vector<std::vector<int>> kThree = {{0, 1, 2}};
    std::size_t k = 0;
    while (k < notes.size()) {
        std::size_t j = k;
        while (j < notes.size() && notes[j].start == notes[k].start) ++j;
        const Tick t = notes[k].start;
        const std::size_t size = j - k;
        if (size > 3) return false;
        const auto& choices = size == 1 ? kOne : size == 2 ? kTwo : kThree;
        int best = -1;
        long bestCost = 0;
        for (std::size_t c = 0; c < choices.size(); ++c) {
            long cost = 0;
            bool free = true;
            for (std::size_t i = 0; i < size && free; ++i) {
                const int voice = choices[c][i];
                const Note& n = notes[j - 1 - i];  // highest first
                free = v[voice].empty() || v[voice].back().end() <= t;
                if (!v[voice].empty()) cost += std::abs(v[voice].back().pitch - n.pitch);
            }
            if (free && (best < 0 || cost < bestCost)) {
                best = static_cast<int>(c);
                bestCost = cost;
            }
        }
        if (best < 0) return false;
        for (std::size_t i = 0; i < size; ++i) v[choices[static_cast<std::size_t>(best)][i]].push_back(notes[j - 1 - i]);
        k = j;
    }
    auto mean = [](const std::vector<Note>& ns) {
        double s = 0;
        for (const auto& n : ns) s += n.pitch;
        return ns.empty() ? 0.0 : s / static_cast<double>(ns.size());
    };
    int order[3] = {0, 1, 2};
    std::stable_sort(std::begin(order), std::end(order), [&](int a, int b) { return mean(v[a]) > mean(v[b]); });
    upper = v[order[0]];
    middle = v[order[1]];
    lower = v[order[2]];
    return true;
}

bool isStrong(const Composition& c, Tick t) {
    const auto pos = c.timeMap.tickToBar(t);
    if (pos.tickInBar == 0) return true;
    const auto m = c.timeMap.meterAtBar(pos.bar);
    return m.numerator >= 4 && m.numerator % 2 == 0 && pos.tickInBar * 2 == c.timeMap.ticksPerBar(pos.bar);
}

// Index of the note of `voice` sounding at t, or -1.
int soundingAt(const std::vector<Note>& voice, Tick t) {
    for (std::size_t i = 0; i < voice.size(); ++i)
        if (voice[i].start <= t && voice[i].end() > t) return static_cast<int>(i);
    return -1;
}

struct PairInput {
    std::string id, upperTrack, lowerTrack;
    std::vector<Note> upper, lower;  // sorted
};

// Review of one voice pair under `style` (spec Clarifications); appends findings and returns the measures.
CpMeasures checkPair(const Composition& c, const PairInput& p, const CpStyle& style, std::vector<CpFinding>* findings) {
    CpMeasures m;
    auto add = [&](std::string code, Tick tick, int up, int lo, std::string text, bool allowed = false) {
        if (!allowed) ++m.violations;
        if (!findings) return;
        CpFinding f;
        f.code = std::move(code);
        f.allowed = allowed;
        f.severity = allowed ? FindingSeverity::Info : FindingSeverity::Warning;
        f.bar = detail::barOf(c, tick);
        f.pair = p.id;
        f.upper = p.upperTrack;
        f.lower = p.lowerTrack;
        f.tick = tick;
        f.pitches = {up, lo};
        const Section* s = detail::sectionAtBar(c, f.bar - 1);
        f.explanation = "Bar " + std::to_string(f.bar) + (s ? " (" + s->label + ")" : "") + ", " + p.id + ": " + text;
        findings->push_back(std::move(f));
    };
    std::set<Tick> onsetsU, onsetsL;
    for (const auto& n : p.upper) onsetsU.insert(n.start);
    for (const auto& n : p.lower) onsetsL.insert(n.start);
    std::set<Tick> onsets = onsetsU;
    onsets.insert(onsetsL.begin(), onsetsL.end());
    int prevU = -1, prevL = -1, run = 0, contrary = 0, bothMoving = 0;
    Tick firstDissonance = -1;
    for (Tick t : onsets) {
        const int ui = soundingAt(p.upper, t), li = soundingAt(p.lower, t);
        if (ui < 0 || li < 0) continue;
        const Note& u = p.upper[static_cast<std::size_t>(ui)];
        const Note& l = p.lower[static_cast<std::size_t>(li)];
        ++m.simultaneities;
        const int iv = u.pitch - l.pitch;
        const int ic = std::abs(iv) % 12;
        if (iv < 0) {
            ++m.crossings;
            add("cp.crossing", t, u.pitch, l.pitch,
                "the upper voice (" + std::to_string(u.pitch) + ") sounds below the lower voice (" + std::to_string(l.pitch) + ")" +
                    (style.allowCrossings ? "; crossings are allowed by the style." : "; the style does not allow crossings."),
                style.allowCrossings);
        }
        if (std::abs(iv) > style.maxSpacing)
            add("cp.spacing", t, u.pitch, l.pitch, "the voices are " + std::to_string(std::abs(iv)) + " semitones apart (style maximum " + std::to_string(style.maxSpacing) + ").");
        if (isCpDissonant(iv)) {
            ++m.dissonances;
            if (firstDissonance < 0) firstDissonance = t;
            const bool uStarts = u.start == t, lStarts = l.start == t;
            if (isStrong(c, t)) {
                if (style.strongDissonance != StrongDissonance::Free) {
                    bool prepared = false;
                    if (uStarts != lStarts) {
                        const auto& held = uStarts ? p.lower : p.upper;
                        const int hi = uStarts ? li : ui;
                        if (static_cast<std::size_t>(hi + 1) < held.size()) {
                            const int fall = held[static_cast<std::size_t>(hi)].pitch - held[static_cast<std::size_t>(hi + 1)].pitch;
                            prepared = fall == 1 || fall == 2;
                        }
                    }
                    if (style.strongDissonance == StrongDissonance::None || !prepared)
                        add("cp.strong_dissonance", t, u.pitch, l.pitch,
                            "dissonant interval class " + std::to_string(ic) + " on a strong beat" +
                                (style.strongDissonance == StrongDissonance::None ? " (the style allows none)." : " that is not a prepared suspension resolving down by step."));
                }
            } else if (style.weakStepwise) {
                auto stepwise = [](const std::vector<Note>& v, int i) {
                    const auto k = static_cast<std::size_t>(i);
                    const bool in = k == 0 || std::abs(v[k].pitch - v[k - 1].pitch) <= 2;
                    const bool out = k + 1 >= v.size() || std::abs(v[k + 1].pitch - v[k].pitch) <= 2;
                    return in && out;
                };
                if ((uStarts && !stepwise(p.upper, ui)) || (lStarts && !stepwise(p.lower, li)))
                    add("cp.weak_dissonance", t, u.pitch, l.pitch, "weak-beat dissonance (interval class " + std::to_string(ic) + ") entered or left by leap.");
            }
        }
        if (prevU >= 0) {
            const Note& pu = p.upper[static_cast<std::size_t>(prevU)];
            const Note& pl = p.lower[static_cast<std::size_t>(prevL)];
            const int du = u.pitch - pu.pitch, dl = l.pitch - pl.pitch;
            if (du != 0 && dl != 0) {
                ++bothMoving;
                if ((du > 0) == (dl > 0)) {
                    ++run;
                    const int pic = std::abs(pu.pitch - pl.pitch) % 12;
                    const bool parallel = pic == ic && (ic == 0 || ic == 7);
                    if (parallel) ++m.parallels;
                    if (parallel && style.forbidParallelPerfects)
                        add("cp.parallel_perfect", t, u.pitch, l.pitch, std::string("parallel ") + (ic == 0 ? "octaves or unisons" : "fifths") + " between the voices.");
                    if (run == style.maxSimilarRun + 1)
                        add("cp.similar_run", t, u.pitch, l.pitch, std::to_string(run) + " consecutive similar-motion steps (style maximum " + std::to_string(style.maxSimilarRun) + ").");
                } else {
                    ++contrary;
                    run = 0;
                }
            } else {
                run = 0;
            }
        }
        prevU = ui;
        prevL = li;
    }
    if (m.simultaneities > 0) {
        m.dissonanceShare = round4(static_cast<double>(m.dissonances) / m.simultaneities);
        if (static_cast<double>(m.dissonances) / m.simultaneities > style.maxDissonance + 1e-12)
            add("cp.dissonance_share", firstDissonance, 0, 0,
                fmt2(m.dissonanceShare) + " of the simultaneities are dissonant (style ceiling " + fmt2(style.maxDissonance) + ").");
    }
    m.contraryShare = bothMoving > 0 ? round4(static_cast<double>(contrary) / bothMoving) : 0.0;
    std::size_t only = 0;
    for (Tick t : onsets) only += (onsetsU.count(t) != onsetsL.count(t)) ? 1 : 0;
    m.rhythmicIndependence = onsets.empty() ? 0.0 : round4(static_cast<double>(only) / static_cast<double>(onsets.size()));
    return m;
}

CpError bad(std::string code, std::string message) { return CpError{std::move(code), std::move(message)}; }

Json styleToJson(const CpStyle& s) {
    Json j = Json::object();
    j["name"] = s.name;
    j["allow_crossings"] = s.allowCrossings;
    j["forbid_parallel_perfects"] = s.forbidParallelPerfects;
    j["strong_dissonance"] = strongDissonanceName(s.strongDissonance);
    j["weak_stepwise"] = s.weakStepwise;
    j["max_dissonance"] = s.maxDissonance;
    j["max_spacing"] = s.maxSpacing;
    j["max_similar_run"] = s.maxSimilarRun;
    return j;
}

Json measuresToJson(const CpMeasures& m) {
    Json j = Json::object();
    j["simultaneities"] = m.simultaneities;
    j["crossings"] = m.crossings;
    j["parallels"] = m.parallels;
    j["dissonances"] = m.dissonances;
    j["dissonance_share"] = m.dissonanceShare;
    j["contrary_share"] = m.contraryShare;
    j["rhythmic_independence"] = m.rhythmicIndependence;
    j["violations"] = m.violations;
    return j;
}

}  // namespace

std::string strongDissonanceName(StrongDissonance s) {
    switch (s) {
        case StrongDissonance::None: return "none";
        case StrongDissonance::Prepared: return "prepared";
        case StrongDissonance::Free: return "free";
    }
    return "prepared";
}

std::optional<CpStyle> counterpointStyle(const std::string& name) {
    if (name == "species") return CpStyle{};
    if (name == "free") {
        CpStyle s;
        s.name = "free";
        s.strongDissonance = StrongDissonance::Free;
        s.weakStepwise = false;
        s.maxDissonance = 0.5;
        s.maxSpacing = 24;
        s.maxSimilarRun = 5;
        return s;
    }
    return std::nullopt;
}

std::string validateStyle(const CpStyle& s) {
    if (!(s.maxDissonance >= 0.0 && s.maxDissonance <= 1.0)) return "the dissonance ceiling must be 0..1";
    if (s.maxSpacing < 1 || s.maxSpacing > 48) return "the maximum spacing must be 1..48 semitones";
    if (s.maxSimilarRun < 1 || s.maxSimilarRun > 64) return "the maximum similar-motion run must be 1..64";
    return {};
}

bool isCpDissonant(int semitones) {
    const int ic = std::abs(semitones) % 12;
    return ic == 1 || ic == 2 || ic == 5 || ic == 6 || ic == 10 || ic == 11;
}

CpReview analyseCounterpoint(const Snapshot& snapshot, const CpOptions& options, const RoleContext& ctx) {
    CpReview rv;
    rv.style = options.style;
    rv.provenance.role = kCounterpointSpecialistRole;
    const Composition& c = snapshot.project.score;
    if (auto e = validateStyle(options.style); !e.empty()) {
        rv.error = "orch.cp.bad_request";
        rv.summary = e;
        return rv;
    }
    for (const auto& name : options.tracks)
        if (!detail::trackByName(c, name)) {
            rv.error = "orch.cp.bad_request";
            rv.summary = "no track '" + name + "'";
            return rv;
        }
    auto wanted = [&](const Track& t) { return options.tracks.empty() || std::find(options.tracks.begin(), options.tracks.end(), t.name) != options.tracks.end(); };
    std::vector<PairInput> inputs;
    std::vector<const Track*> single;
    for (const auto& t : c.tracks) {
        if (!wanted(t) || t.notes.empty()) continue;
        if (isDrumTrack(t)) continue;
        const int poly = maxPolyphony(t.notes);
        if (poly == 1) {
            single.push_back(&t);
        } else if (poly == 2) {
            PairInput in;
            in.id = t.name + ":upper/" + t.name + ":lower";
            in.upperTrack = in.lowerTrack = t.name;
            if (splitVoices(t.notes, in.upper, in.lower)) inputs.push_back(std::move(in));
        } else if (std::vector<Note> up, mid, lo; poly == 3 && splitThreeVoices(t.notes, up, mid, lo)) {
            // MG-2035: a three-voice track is reviewed as three pairs: upper/middle, middle/lower, upper/lower.
            const std::pair<const char*, const std::vector<Note>*> voice[3] = {{"upper", &up}, {"middle", &mid}, {"lower", &lo}};
            for (const auto& [a, b] : {std::pair{0, 1}, std::pair{1, 2}, std::pair{0, 2}}) {
                PairInput in;
                in.id = t.name + ":" + voice[a].first + "/" + t.name + ":" + voice[b].first;
                in.upperTrack = in.lowerTrack = t.name;
                in.upper = sorted(*voice[a].second);
                in.lower = sorted(*voice[b].second);
                inputs.push_back(std::move(in));
            }
        } else if (!options.tracks.empty()) {
            CpFinding f;
            f.code = "cp.texture";
            f.bar = detail::barOf(c, sorted(t.notes).front().start);
            f.pair = t.name;
            f.upper = f.lower = t.name;
            f.explanation = "Bar " + std::to_string(f.bar) + ", " + t.name + ": " + std::to_string(poly) +
                            " notes sound at once; the counterpoint review covers up to three voices.";
            rv.findings.push_back(std::move(f));
        }
    }
    auto mean = [](const Track& t) {
        double s = 0;
        for (const auto& n : t.notes) s += n.pitch;
        return s / static_cast<double>(t.notes.size());
    };
    std::vector<PairInput> pairs;
    for (std::size_t a = 0; a < single.size(); ++a)
        for (std::size_t b = a + 1; b < single.size(); ++b) {
            const bool aUp = mean(*single[a]) >= mean(*single[b]);
            const Track* up = aUp ? single[a] : single[b];
            const Track* lo = aUp ? single[b] : single[a];
            PairInput in;
            in.id = up->name + "/" + lo->name;
            in.upperTrack = up->name;
            in.lowerTrack = lo->name;
            in.upper = sorted(up->notes);
            in.lower = sorted(lo->notes);
            pairs.push_back(std::move(in));
        }
    pairs.insert(pairs.end(), inputs.begin(), inputs.end());
    if (pairs.empty() && rv.findings.empty()) {
        rv.error = "orch.cp.no_voices";
        rv.summary = "No voice pair (two single-line tracks or a two- or three-voice track) to review.";
        return rv;
    }
    for (const auto& in : pairs) {
        CpPair pr;
        pr.id = in.id;
        pr.upper = in.upperTrack;
        pr.lower = in.lowerTrack;
        pr.split = in.upperTrack == in.lowerTrack;
        pr.measures = checkPair(c, in, options.style, &rv.findings);
        rv.pairs.push_back(pr);
    }
    std::stable_sort(rv.findings.begin(), rv.findings.end(), [](const CpFinding& a, const CpFinding& b) {
        if (a.bar != b.bar) return a.bar < b.bar;
        if (a.pair != b.pair) return a.pair < b.pair;
        return a.code < b.code;
    });
    if (rv.findings.size() > options.maxFindings) {
        rv.findings.resize(options.maxFindings);
        rv.truncated = true;
    }
    int warnings = 0;
    for (const auto& f : rv.findings) warnings += f.severity == FindingSeverity::Info ? 0 : 1;
    rv.summary = "Reviewed " + std::to_string(rv.pairs.size()) + " voice pairs under style " + options.style.name + ": " +
                 (warnings == 0 ? std::string("no violations") : std::to_string(warnings) + " violations") + ".";
    if (ctx.provider) {
        Json brief = Json::object();
        brief["summary"] = rv.summary;
        brief["style"] = options.style.name;
        Json fs = Json::array();
        for (std::size_t i = 0; i < rv.findings.size() && i < 40; ++i) {
            Json o = Json::object();
            o["code"] = rv.findings[i].code;
            o["bar"] = rv.findings[i].bar;
            o["pair"] = rv.findings[i].pair;
            fs.push(o);
        }
        brief["findings"] = fs;
        rv.commentary = detail::providerCommentary(ctx, "counterpoint specialist", brief, rv.provenance);
    }
    return rv;
}

Json counterpointReviewToJson(const CpReview& r) {
    Json j = Json::object();
    j["style"] = styleToJson(r.style);
    j["error"] = r.error;
    j["summary"] = r.summary;
    j["commentary"] = r.commentary;
    j["truncated"] = r.truncated;
    j["provenance"] = provenanceToJson(r.provenance);
    Json ps = Json::array();
    for (const auto& p : r.pairs) {
        Json o = Json::object();
        o["id"] = p.id;
        o["upper"] = p.upper;
        o["lower"] = p.lower;
        o["split"] = p.split;
        o["measures"] = measuresToJson(p.measures);
        ps.push(o);
    }
    j["pairs"] = ps;
    Json fs = Json::array();
    for (const auto& f : r.findings) {
        Json o = Json::object();
        o["code"] = f.code;
        o["severity"] = findingSeverityName(f.severity);
        o["allowed"] = f.allowed;
        o["bar"] = f.bar;
        o["pair"] = f.pair;
        o["upper"] = f.upper;
        o["lower"] = f.lower;
        o["tick"] = static_cast<std::int64_t>(f.tick);
        Json pp = Json::array();
        for (int x : f.pitches) pp.push(x);
        o["pitches"] = pp;
        o["explanation"] = f.explanation;
        fs.push(o);
    }
    j["findings"] = fs;
    return j;
}

CpResult proposeCounterpoint(const Snapshot& snapshot, const CpRequest& request, const RoleContext& ctx) {
    CpResult out;
    out.provenance.role = kCounterpointSpecialistRole;
    auto fail = [&](std::string code, std::string message) {
        out.error = bad(std::move(code), std::move(message));
        return out;
    };
    const mgl::Project& base = snapshot.project;
    const Composition& c = base.score;
    if (request.candidates < 1 || request.candidates > kMaxCpCandidates) return fail("orch.cp.bad_request", "candidates must be 1..8");
    if (auto e = validateStyle(request.style); !e.empty()) return fail("orch.cp.bad_request", e);
    const Track* tr = detail::trackByName(c, request.track);
    if (!tr) return fail("orch.cp.bad_request", "no track '" + request.track + "'");
    if (isDrumTrack(*tr)) return fail("orch.cp.bad_request", "track '" + tr->name + "' is a drum or percussion track");
    const mgl::TrackStmt* ts = detail::planTrack(base.plan, tr->name);
    if (!ts) return fail("orch.cp.bad_request", "the plan has no track '" + tr->name + "'");
    const auto sections = detail::planSections(base.plan);
    const bool known = std::any_of(sections.begin(), sections.end(), [&](const detail::PlanSection& s) { return s.name == request.section; });
    const Section* sec = detail::sectionByLabel(c, request.section);
    if (!known || !sec) return fail("orch.cp.bad_request", "the plan has no section '" + request.section + "'");
    if (!detail::engineIn(*ts, request.section)) return fail("orch.cp.bad_request", "track '" + tr->name + "' does not play in section '" + request.section + "'");
    for (const auto& o : ts->overrides)
        if (o.section == request.section && o.engine)
            return fail("orch.cp.bad_request", "a section override sets the engine of '" + tr->name + "' in '" + request.section + "'; remove it first");
    if (tr->locked) return fail("orch.cp.locked", "track '" + tr->name + "' is locked; only the user may unlock it");
    if (sec->locked) return fail("orch.cp.locked", "section '" + request.section + "' is locked; only the user may unlock it");

    const auto& registry = gen::GeneratorRegistry::builtin();
    auto compatible = [&](const gen::StrategyInfo& s) {
        return (s.category == "counterpoint" || s.category == "canon") && std::find(s.roles.begin(), s.roles.end(), tr->role) != s.roles.end();
    };
    std::vector<std::string> strategies;
    if (!request.strategies.empty()) {
        for (const auto& id : request.strategies) {
            auto info = registry.info(id);
            if (!info.ok() || !compatible(info.value())) return fail("orch.cp.bad_request", "strategy '" + id + "' is not a registered counterpoint or canon strategy for this track");
            strategies.push_back(id);
        }
    } else {
        for (const auto& s : registry.list())
            if (compatible(s)) strategies.push_back(s.id);
        if (strategies.empty()) return fail("orch.cp.bad_request", "no counterpoint or canon strategy supports the role of track '" + tr->name + "'");
        const std::size_t rot = static_cast<std::size_t>(ctx.seed % strategies.size());
        std::rotate(strategies.begin(), strategies.begin() + static_cast<std::ptrdiff_t>(rot), strategies.end());
    }

    const Tick s0 = c.timeMap.barToTick(sec->startBar), s1 = c.timeMap.barToTick(sec->startBar + sec->bars);
    const OwnedBars own = ownedBars(c, s0, s1);  // MG-5404
    auto sectionNotes = [&](const Composition& comp) {
        std::vector<Note> v;
        if (const Track* t = detail::trackByName(comp, tr->name))
            for (const auto& n : t->notes)
                if (own.contains(n)) v.push_back(n);
        return v;
    };
    auto distance = [](const std::vector<Note>& a, const std::vector<Note>& b) {
        std::set<std::pair<Tick, int>> ea, eb;
        for (const auto& n : a) ea.insert({n.start, n.pitch});
        for (const auto& n : b) eb.insert({n.start, n.pitch});
        std::set<std::pair<Tick, int>> u = ea;
        u.insert(eb.begin(), eb.end());
        if (u.empty()) return 0.0;
        std::size_t inter = 0;
        for (const auto& x : ea) inter += eb.count(x);
        return 1.0 - static_cast<double>(inter) / static_cast<double>(u.size());
    };
    const auto current = sectionNotes(c);
    const std::string currentEngine = detail::engineIn(*ts, request.section).value_or("");
    const std::size_t maxAttempts = 4 * request.candidates;
    for (std::size_t i = 0; i < maxAttempts && out.candidates.size() < request.candidates; ++i) {
        const std::string& id = strategies[i % strategies.size()];
        const std::uint64_t seed = ctx.seed + i / strategies.size();
        CpCandidate cand;
        cand.strategy = id;
        cand.seed = seed;
        if (currentEngine != id) {
            mgl::TxOp op;
            op.kind = mgl::TxOpKind::AdjustTrack;
            op.track = tr->name;
            op.engine = id;
            cand.transaction.ops.push_back(op);
        }
        mgl::TxOp regen;
        regen.kind = mgl::TxOpKind::RegeneratePhrase;
        regen.track = tr->name;
        regen.section = request.section;
        regen.seed = seed;
        cand.transaction.ops.push_back(regen);
        const std::string tag = id + " seed " + std::to_string(seed);
        const auto dry = detail::dryRun(base, cand.transaction);
        if (!dry.ok) {
            out.dropped.push_back(tag + ": " + dry.failure);
            continue;
        }
        const Composition& rc = dry.project.score;
        cand.notes = sectionNotes(rc);
        PairInput in;
        in.id = tr->name + ":upper/" + tr->name + ":lower";
        in.upperTrack = in.lowerTrack = tr->name;
        if (cand.notes.empty() || !splitVoices(cand.notes, in.upper, in.lower) || in.upper.empty() || in.lower.empty()) {
            out.dropped.push_back(tag + ": the section is not a two-voice texture");
            continue;
        }
        std::vector<CpFinding> problems;
        cand.measures = checkPair(rc, in, request.style, &problems);
        if (cand.measures.simultaneities < kMinCpSimultaneities) {
            out.dropped.push_back(tag + ": only " + std::to_string(cand.measures.simultaneities) + " simultaneities");
            continue;
        }
        if (cand.measures.violations > 0) {
            const auto first = std::find_if(problems.begin(), problems.end(), [](const CpFinding& f) { return !f.allowed; });
            out.dropped.push_back(tag + ": violates style " + request.style.name + " (" + first->code + ": " + first->explanation + ")");
            continue;
        }
        cand.distanceToCurrent = round4(distance(cand.notes, current));
        if (cand.distanceToCurrent < kMinCpDistance) {
            out.dropped.push_back(tag + ": too close to the current part");
            continue;
        }
        if (std::any_of(out.candidates.begin(), out.candidates.end(), [&](const CpCandidate& o) { return distance(cand.notes, o.notes) < kMinCpDistance; })) {
            out.dropped.push_back(tag + ": too close to an earlier candidate");
            continue;
        }
        const double control = request.style.maxDissonance > 0 ? std::clamp(1.0 - cand.measures.dissonanceShare / request.style.maxDissonance, 0.0, 1.0) : 1.0;
        cand.score = round4(0.4 * cand.measures.contraryShare + 0.3 * cand.measures.rhythmicIndependence + 0.3 * control);
        for (const auto& mv : analysis::computeExtendedMetrics(rc))
            if (mv.id == "voice.crossing_rate" || mv.id == "voice.parallel_perfect_rate") cand.metrics[mv.id] = round4(mv.value);
        cand.transaction.baseRevision = snapshot.contentRevision;
        cand.rationale = "counterpoint specialist: " + tr->name + " in section " + request.section + " with " + id + " (seed " + std::to_string(seed) +
                         ") under style " + request.style.name + ": " + std::to_string(cand.measures.simultaneities) + " simultaneities, " +
                         std::to_string(cand.measures.crossings) + " crossings (" + (request.style.allowCrossings ? "allowed" : "none allowed") + "), dissonance " +
                         fmt2(cand.measures.dissonanceShare) + " (ceiling " + fmt2(request.style.maxDissonance) + "), contrary motion " +
                         fmt2(cand.measures.contraryShare) + ", rhythmic independence " + fmt2(cand.measures.rhythmicIndependence) + ".";
        out.candidates.push_back(std::move(cand));
    }
    for (std::size_t i = 0; i < out.candidates.size(); ++i)
        out.candidates[i].id = "cp-" + std::to_string(i + 1) + "-" + out.candidates[i].strategy + "-s" + std::to_string(out.candidates[i].seed);
    std::stable_sort(out.candidates.begin(), out.candidates.end(), [](const CpCandidate& a, const CpCandidate& b) { return a.score > b.score; });
    if (out.candidates.empty())
        out.error = bad("orch.cp.infeasible", "no two-voice passage satisfied style " + request.style.name + " and was distinct within " + std::to_string(maxAttempts) + " attempts");
    return out;
}

ChangeRequest counterpointProposal(const Snapshot& snapshot, const CpCandidate& candidate) {
    ChangeRequest r = requestOn(snapshot, kCounterpointSpecialistRole, ChangeKind::Transaction);
    r.transaction = candidate.transaction;
    r.transaction.baseRevision = snapshot.contentRevision;
    r.rationale = candidate.rationale.size() > 2000 ? candidate.rationale.substr(0, 2000) : candidate.rationale;
    return r;
}

}  // namespace mg::orch
